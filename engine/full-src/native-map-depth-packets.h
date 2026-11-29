#pragma once
#include "native-map-depth-projection.h"
#include "native-rigid-actor-order.h"
#include "native-ordering-frame.h"
#include <stdexcept>

namespace hp1native {
class NativeMapDepthPacketsProfile {
    bool ready_=false;
    friend bool prepare_native_map_depth_packets(const std::filesystem::path&,NativeMapDepthPacketsProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_map_depth_packets(const std::filesystem::path& gam,NativeMapDepthPacketsProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x565ec-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned at=0x565ec;at<0x56ea8;++at){const auto byte=file.get();if(byte<0){error="Map depth packets source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;}
    if(hash!=7893408128933123450ull){error="Map depth packets original source differs";return false;}
    NativeMapDepthPacketsProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeMapDepthFace {
    std::array<std::uint16_t,4> indices{};std::uint32_t control=0;std::bitset<12> known;
};
struct NativeMapDepthPacketsInput {
    std::vector<NativeMapDepthProjectedVertex> vertices;
    std::vector<std::uint8_t> xy_known,depth_known,colour_known;
    std::vector<NativeMapDepthFace> faces;std::uint32_t face_base=0;
    std::vector<std::array<std::uint8_t,12>> descriptors,descriptor_known;
    NativeOrderingTable table;std::uint32_t table_base=0;
    std::uint32_t backing_base=0,cursor=0;bool cursor_known=false;
    std::vector<std::uint8_t> backing,backing_known;
};
struct NativeMapDepthPacketWrite {std::uint32_t pc=0,address=0,value=0;};
struct NativeMapDepthPacketsPlan {
    NativeOrderingTable table;
    std::vector<std::uint8_t> backing,known;
    std::vector<std::uint32_t> controls;
    std::vector<NativeMapDepthPacketWrite> writes;
    std::uint32_t cursor=0,near_count=0;
    unsigned emitted=0,culled=0,plain=0,fog_gouraud=0,fog_textured=0;
};
// Entire565EC..56EA8 observable writes. One source face can emit a textured
// primitive and an additional Gouraud/draw-mode or textured fog packet.
// Unlike5804C, the quad path does NOT reject a common clip mask. Preserve
// that source asymmetry, including all-near quads deferred to the caller.
// The caller must authenticate actual scene/scratch/OT/arena ownership.
inline bool plan_native_map_depth_packets(const NativeMapDepthPacketsProfile& profile,const NativeMapDepthPacketsInput& in,
    NativeMapDepthPacketsPlan& out,std::string& error){
    try{
        const auto fail=[](const char* s){throw std::runtime_error(s);};
        if(!profile.ready()||!in.cursor_known||in.faces.empty()||in.faces.size()>65535||in.cursor%4||in.backing_base%4||
           in.cursor<in.backing_base||in.backing_base<0x88744||std::uint64_t(in.backing_base)+in.backing.size()>0x200000||
           in.backing.size()!=in.backing_known.size()||in.vertices.size()!=in.xy_known.size()||in.vertices.size()!=in.depth_known.size()||
           in.vertices.size()!=in.colour_known.size()||in.descriptors.size()!=in.descriptor_known.size()||in.table_base%4||
           !in.table_base||std::uint64_t(in.table_base)+4096>0x200000||in.face_base%4||in.face_base<0x88744||
           std::uint64_t(in.face_base)+12ull*in.faces.size()>0x200000)fail("Map depth packet current spans/cursor/face/table owner unavailable");
        const auto disjoint=[](std::uint32_t a,std::uint64_t an,std::uint32_t b,std::uint64_t bn){return std::uint64_t(a)+an<=b||std::uint64_t(b)+bn<=a;};
        if(!disjoint(in.face_base,12ull*in.faces.size(),in.backing_base,in.backing.size())||
           !disjoint(in.table_base,4096,in.backing_base,in.backing.size())||!disjoint(in.face_base,12ull*in.faces.size(),in.table_base,4096))
            fail("Map depth packet aliased face/table/backing spans unqualified");
        NativeMapDepthPacketsPlan next;next.table=in.table;next.backing=in.backing;next.known=in.backing_known;next.cursor=in.cursor;
        const auto write=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){
            if(address<in.backing_base||std::uint64_t(address-in.backing_base)+4>next.backing.size())fail("Map depth packet write outside current backing");
            for(unsigned j=0;j<4;++j){next.backing[address-in.backing_base+j]=std::uint8_t(value>>(8*j));next.known[address-in.backing_base+j]=1;}
            next.writes.push_back({pc,address,value});
        };
        const auto grey=[](std::uint32_t byte){return byte|(byte<<8)|(byte<<16);};
        for(unsigned faceIndex=0;faceIndex<in.faces.size();++faceIndex){
            const auto& face=in.faces[faceIndex];for(unsigned j=8;j<12;++j)if(!face.known.test(j))fail("Map depth face control unknown");
            const auto flags=face.control>>24;const bool quad=flags&8u;const unsigned count=quad?4:3;
            std::array<std::uint32_t,4> xy{},colours{},depth{};std::uint32_t common=63,any=0;
            for(unsigned j=0;j<count;++j){const auto v=face.indices[j];
                if(!face.known.test(2*j)||!face.known.test(2*j+1)||v>=in.vertices.size()||!in.depth_known[v])fail("Map depth face depth/index unavailable");
                depth[j]=in.vertices[v].depth_clip;common&=depth[j];any|=depth[j];}
            next.controls.push_back(face.control);
            if(!quad&&(common&63u)){++next.culled;continue;}
            if(any&16u){next.controls.back()|=0x100000u;++next.near_count;
                next.writes.push_back({quad?0x566f4u:0x56b24u,in.face_base+12*faceIndex+8,next.controls.back()});continue;}
            for(unsigned j=0;j<count;++j){const auto v=face.indices[j];if(!in.xy_known[v])fail("Map depth face XY unknown");xy[j]=in.vertices[v].xy;}
            if(!(flags&4u)){
                const auto area=native_actor_face_area({xy[0],0},{xy[1],0},{xy[2],0});
                if((!quad&&area<0)||(quad&&area<0&&native_actor_face_area({xy[3],0},{xy[1],0},{xy[2],0})>0)){++next.culled;continue;}
            }
            const auto cursor=next.cursor;
            const auto put=[&](std::uint32_t pc,unsigned offset,std::uint32_t value){write(pc,cursor+offset,value);};
            const auto get=[&](unsigned offset){const auto address=cursor+offset;
                if(address<in.backing_base||std::uint64_t(address-in.backing_base)+4>next.backing.size())fail("Map depth packet read outside current backing");
                std::uint32_t value=0;for(unsigned j=0;j<4;++j){const auto at=address-in.backing_base+j;if(next.known[at]!=1)fail("Map depth packet consumed staged byte unknown");value|=std::uint32_t(next.backing[at])<<(8*j);}return value;};
            for(unsigned j=0;j<count;++j)put((quad?0x56770u:0x56b7cu)+4*j,8+12*j,xy[j]);
            std::uint32_t codeAnd=0xffffffffu;
            for(unsigned j=0;j<count;++j){const auto v=face.indices[j];if(!in.colour_known[v])fail("Map depth face colour/CODE unknown");colours[j]=in.vertices[v].colour;codeAnd&=colours[j];}
            const bool fog=!(flags&0x20u)&&(codeAnd>>24)!=255;
            if(fog){
                if(quad){put(0x56808,0x3c,grey(colours[0]>>24)|0x3a000000u);put(0x5680c,0x44,grey(colours[1]>>24));put(0x56838,0x4c,grey(colours[2]>>24));put(0x5683c,0x54,grey(colours[3]>>24));}
                else{put(0x56bf8,0x30,grey(colours[0]>>24)|0x32000000u);put(0x56c10,0x38,grey(colours[1]>>24));put(0x56c28,0x40,grey(colours[2]>>24));}
            }
            if(flags&0x40u)for(unsigned j=0;j<count;++j)colours[j]=grey(colours[j]>>25);
            colours[0]=(colours[0]&0xffffffu)|((quad?0x3cu:0x34u)|((flags&0x20u)>>4)|(fog?2u:0u))<<24;
            if(quad){put(0x568ac,4,colours[0]);put(0x568b4,0x10,colours[1]);put(0x568bc,0x1c,colours[2]);put(0x568c4,0x28,colours[3]);}
            else{put(0x56c80,4,colours[0]);put(0x56c84,0x10,colours[1]);put(0x56c88,0x1c,colours[2]);}
            const auto descriptor=face.control&65535u;
            if(descriptor>=in.descriptors.size())fail("Map depth descriptor outside current owner");
            for(unsigned j=0;j<(quad?12u:10u);++j)if(!in.descriptor_known[descriptor][j])fail("Map depth consumed descriptor unknown");
            const auto word=[&](unsigned at){const auto& d=in.descriptors[descriptor];return std::uint32_t(d[at])|(std::uint32_t(d[at+1])<<8)|(std::uint32_t(d[at+2])<<16)|(std::uint32_t(d[at+3])<<24);};
            if(quad){put(0x568d8,0x0c,word(0));put(0x568dc,0x18,word(4));put(0x568ec,0x30,word(8)>>16);put(0x568f4,0x24,word(8)&65535u);}
            else{put(0x56cac,0x0c,word(0));put(0x56cb0,0x18,word(4));put(0x56cb8,0x24,word(8)&65535u);}
            auto maximum=depth[0];for(unsigned j=1;j<count;++j)if(native_cell_detail::s32(maximum)<native_cell_detail::s32(depth[j]))maximum=depth[j];
            auto bucket=native_frustum_detail::sar(maximum,13);if(bucket>=256)bucket=(bucket>>3)+224;
            const auto layer=(face.control>>16)&3u;if(layer)bucket=layer&2u?512u:bucket+512u;
            if(flags&0x12u){++bucket;if(flags&0x10u)bucket+=3;}
            if(bucket>=1024||!next.table.known.test(bucket))fail("Map depth OT bucket/head unavailable");
            const auto old=next.table.words[bucket];const auto baseBytes=quad?52u:40u;unsigned advance=baseBytes;
            const auto tableWrite=[&](std::uint32_t pc,std::uint32_t head){next.table.words[bucket]=head;next.table.known.set(bucket);next.writes.push_back({pc,in.table_base+4*bucket,head});};
            if(!fog){
                put(quad?0x56aa4:0x56e4c,0,(old&0xffffffu)|((quad?12u:9u)<<24));
                tableWrite(quad?0x56ab4:0x56e60,(old&0xff000000u)|(cursor&0xffffffu));++next.plain;
            }else if(!(face.control&0x40000u)){
                if(quad){put(0x56960,0x48,xy[1]);put(0x56964,0x40,xy[0]);put(0x56968,0x50,xy[2]);put(0x5696c,0x58,xy[3]);put(0x56978,0x38,0xe1000640u);
                    put(0x56994,0,(old&0xffffffu)|0x0c000000u);put(0x569b0,0x34,(cursor&0xffffffu)|0x09000000u);tableWrite(0x569bc,(old&0xff000000u)|((cursor&0xffffffu)+0x34));advance=0x5c;
                }else{put(0x56d2c,0x3c,xy[1]);put(0x56d30,0x34,xy[0]);put(0x56d34,0x44,xy[2]);put(0x56d40,0x2c,0xe1000640u);
                    put(0x56d5c,0,(old&0xffffffu)|0x09000000u);put(0x56d78,0x28,(cursor&0xffffffu)|0x07000000u);tableWrite(0x56d84,(old&0xff000000u)|((cursor&0xffffffu)+0x28));advance=0x48;
                }++next.fog_gouraud;
            }else{
                if(quad){put(0x56960,0x48,xy[1]);put(0x569c8,0x60,xy[3]);const auto last=get(0x54),first=get(0x3c);
                    put(0x569d4,0x5c,last);put(0x569d8,0x3c,xy[0]);const auto third=get(0x4c);put(0x569e0,0x54,xy[2]);put(0x569e4,0x50,third);put(0x569f0,0x38,first|0x3e000000u);
                    put(0x56a04,0x64,get(0x30));put(0x56a08,0x58,get(0x24));put(0x56a18,0x40,(get(0x0c)&65535u)|0x3fe00000u);put(0x56a30,0x4c,(get(0x18)&0xff9fffffu)|0x00400000u);
                    put(0x56a4c,0,(old&0xffffffu)|0x0c000000u);put(0x56a68,0x34,(cursor&0xffffffu)|0x0c000000u);tableWrite(0x56a74,(old&0xff000000u)|((cursor&0xffffffu)+0x34));advance=0x68;
                }else{put(0x56d2c,0x3c,xy[1]);const auto first=get(0x30);put(0x56d94,0x30,xy[0]);const auto third=get(0x40);put(0x56d9c,0x48,xy[2]);put(0x56da0,0x44,third);put(0x56dac,0x2c,first|0x36000000u);
                    put(0x56dbc,0x4c,get(0x24));put(0x56dcc,0x34,(get(0x0c)&65535u)|0x3fe00000u);put(0x56de4,0x40,(get(0x18)&0xff9fffffu)|0x00400000u);
                    put(0x56e00,0,(old&0xffffffu)|0x09000000u);put(0x56e1c,0x28,(cursor&0xffffffu)|0x09000000u);tableWrite(0x56e28,(old&0xff000000u)|((cursor&0xffffffu)+0x28));advance=0x50;
                }++next.fog_textured;
            }
            next.cursor+=advance;++next.emitted;
        }
        write(0x56e74,next.cursor,next.near_count);out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
