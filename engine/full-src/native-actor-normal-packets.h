#pragma once
#include "native-rigid-actor-order.h"
#include "native-ordering-frame.h"
#include <stdexcept>
namespace hp1native {
struct NativeActorNormalFace {
    std::array<std::uint16_t,4> indices{};std::uint16_t texture=0,flags=0;
    std::bitset<12> known; // source face+8..+19;first8normal words are not read
};
struct NativeActorNormalPacketInput {
    std::vector<NativeRigidProjectedVertex> vertices;std::vector<std::uint8_t> vertex_known;
    std::vector<std::uint32_t> colours;std::vector<std::uint8_t> colour_known;
    std::vector<NativeActorNormalFace> faces;
    std::vector<std::array<std::uint8_t,12>> descriptors,descriptor_known;
    std::uint32_t source_scene_owner=0,source_actor_slot=0,source_record=0;std::uint64_t source_process=0,source_sequence=0;
    NativeOrderingTable table;std::uint32_t cursor=0,capacity=0,word_134=0,fade_ir0=0;
    bool cursor_known=false,word_134_known=false,fade_known=false;
};
struct NativeActorNormalPacketWrite {std::uint32_t offset=0,value=0;unsigned width=0;};
struct NativeActorNormalPacketPlan {
    NativeOrderingTable table;std::vector<NativeActorNormalPacketWrite> writes;
    std::vector<NativeActorFaceKeyPlan> keys;
    std::uint32_t cursor=0,high_water=0,fade_pattern=0;
    unsigned emitted=0,shadow_packets=0,black_clut_packets=0;bool hidden=false;
};
// Complete normal2183C..21DD8 writer,including source speculative writes and
// linked fading packets. A0bit10 uses a separate earlier pass;caller must prove
// it reached this normal branch. RGB/XY/depth are qualified producer inputs,
// never derived from a host mesh or invented lighting defaults here.
inline bool plan_native_actor_normal_packets(const NativeRigidActorOrderProfile& profile,const NativeActorNormalPacketInput& in,
    NativeActorNormalPacketPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!in.cursor_known||!in.word_134_known||(in.cursor&3u)||in.cursor<0x88744u||std::uint64_t(in.cursor)+in.capacity>0x200000u)return fail("Actor packets require source profile/current bounded arena and fade gate");
    try{NativeActorNormalPacketPlan next;next.table=in.table;next.cursor=in.cursor;
        if(!in.word_134){next.hidden=true;out=std::move(next);error.clear();return true;}
        if(!in.fade_known||in.faces.empty()||in.faces.size()>0xffffffu||in.vertices.size()!=in.vertex_known.size()||in.colours.size()!=in.colour_known.size()||in.descriptors.size()!=in.descriptor_known.size())return fail("Actor normal packet producer inputs unavailable");
        const auto shade=((in.fade_ir0&0xff0u)^0xff0u)>>4;next.fade_pattern=(0xff000000u|shade|(shade<<8)|(shade<<16))+1u;
        const auto emit=[&](unsigned offset,unsigned width,std::uint32_t value){const auto at=std::uint64_t(next.cursor-in.cursor)+offset;if(at+width>in.capacity)throw std::runtime_error("Actor speculative/packet store exceeds SAME arena");next.writes.push_back({std::uint32_t(at),value,width});next.high_water=std::max(next.high_water,std::uint32_t(at+width));};
        for(const auto& face:in.faces){if(!face.known.test(10)||!face.known.test(11))return fail("Actor face flags unknown");const bool quad=face.flags&0x800u,two_sided=face.flags&0x400u;const unsigned count=quad?4u:3u;NativeActorFaceKeyInput key;key.flags=face.flags;key.flags_known=true;key.known.set();
            for(unsigned i=0;i<count;++i){if(!face.known.test(2*i)||!face.known.test(2*i+1)||face.indices[i]>=in.vertices.size()||!in.vertex_known[face.indices[i]])return fail("Actor face projected XY/depth unknown");key.vertices[i]=in.vertices[face.indices[i]];}
            const auto area=native_actor_face_area(key.vertices[0],key.vertices[1],key.vertices[2]);const bool culled=!two_sided&&(!quad?area<=0:area<0&&native_actor_face_area(key.vertices[3],key.vertices[1],key.vertices[2])>0);
            // Quad rejection executes the XY0 store in its branch delay slot.
            if(culled){if(quad){emit(8,4,key.vertices[0].xy);}next.keys.push_back({});continue;}
            // Original stores allXY BEFORE rejecting zero-depth faces.
            for(unsigned i=0;i<count;++i)emit(8+12*i,4,key.vertices[i].xy);
            NativeActorFaceKeyPlan selected;if(!plan_native_actor_face_key(profile,key,selected,error))return false;next.keys.push_back(selected);if(!selected.emits)continue;
            const auto bucket=selected.bucket;if(bucket>=1024||!next.table.known.test(bucket))return fail("Actor packet current OT head unknown/outside owner");
            if(!face.known.test(8)||!face.known.test(9))return fail("Actor source texture word unknown");
            // The source wraps its BYTE descriptor offset to16bits,not the
            // descriptor index. Preserve crossings between adjacent12byte rows.
            const unsigned descriptor=(unsigned(face.texture)*12u)&65535u;
            const auto read=[&](unsigned off,unsigned n){std::uint32_t v=0;for(unsigned j=0;j<n;++j){const auto at=descriptor+off+j,row=at/12,col=at%12;if(row>=in.descriptors.size()||!in.descriptor_known[row][col])throw std::runtime_error("Actor consumed descriptor byte unknown/outside source");v|=std::uint32_t(in.descriptors[row][col])<<(8*j);}return v;};
            const auto uv0=read(0,4),uv1=read(4,4),uv2=read(8,2),uv3=quad?read(10,2):0;
            if(quad){emit(12,4,uv0);emit(24,4,uv1);emit(36,2,uv2);emit(48,2,uv3);}else{emit(36,2,uv2);emit(12,4,uv0);emit(24,4,uv1);}
            std::array<std::uint32_t,4> colours{};for(unsigned i=0;i<count;++i){if(face.flags&0x4000u)colours[i]=0x00808080u;else{const auto index=face.indices[i];if(index>=in.colours.size()||!in.colour_known[index])return fail("Actor consumed RGB producer word unknown");colours[i]=in.colours[index];}}
            for(unsigned i=1;i<count;++i)emit(4+12*i,4,colours[i]);
            auto command=colours[0]|(quad?0x3c000000u:0x34000000u)|((face.flags&0x2000u)<<12);const bool extra=!(face.flags&0x2000u)&&next.fade_pattern;const auto old=next.table.words[bucket];const auto packet=next.cursor;
            if(!extra){const unsigned bytes=quad?52u:40u;emit(4,4,command);emit(0,4,old|((bytes/4-1)<<24));next.table.words[bucket]=packet;next.cursor+=bytes;}
            else{command|=0x02000000u;const auto dark=(next.fade_pattern-1)&0xffffffu;emit(4,4,command);
                if(quad&&(face.flags&4u)){emit(56,4,0x2e000000u|dark);for(unsigned i=0;i<4;++i)emit(60+8*i,4,key.vertices[i].xy);emit(64,4,uv0);emit(72,4,uv1);emit(80,2,uv2);emit(88,2,uv3);emit(66,2,0x3fe0);emit(74,2,((uv1>>16)&0xff9fu)|0x40u);emit(0,4,old|0x0c000000u);emit(52,4,0x09000000u|packet);next.table.words[bucket]=packet+52;next.cursor+=92;++next.black_clut_packets;}
                else{const unsigned base=quad?52u:40u;emit(base+4,4,0xe1000640u);emit(base+8,4,(quad?0x2a000000u:0x22000000u)|dark);for(unsigned i=0;i<count;++i)emit(base+12+4*i,4,key.vertices[i].xy);emit(0,4,old|((quad?12u:9u)<<24));emit(base,4,((quad?6u:5u)<<24)|packet);next.table.words[bucket]=packet+base;next.cursor+=quad?80u:64u;}
                ++next.shadow_packets;
            }
            if(std::uint64_t(next.cursor-in.cursor)>in.capacity)return fail("Actor linked packet extent exceeds current source arena");
            ++next.emitted;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
