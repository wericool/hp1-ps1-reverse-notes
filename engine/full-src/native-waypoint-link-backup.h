#pragma once
#include <iostream>
#include "native-actor-reference.h"
#include "native-pose-restore.h"
#include "dpsx_load_prefix.h"
#include <cstring>
#include <map>
#include <memory>
namespace hp1native {
// DF/E0 preserve an opaque source waypoint-link word, never dereference it.
// The current executing1C value includes earlier ASL changes; E0 updates that
// staged typed value for common writeback. Only DF publishes staged raw148.
inline bool copy_native_waypoint_link(ActorPoolBootstrapSnapshot& pool,std::uint32_t slot,
    hp1_native::gameplay::ActorState& actor,bool restore){
    auto& region=pool.normal;
    if(!pool.known||region.byte_known.size()!=region.bytes.size()||region.stride!=364||slot<region.base||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size()){return false;}
    const auto at=std::size_t(slot-region.base);const auto source=at+(restore?0x148:0x1c);
    if(!callback_bytes_known(region.bytes,region.byte_known,source,4)){return false;}
    if(restore){actor.link_field_1c=callback_read(region.bytes,source,4);}
    else{for(unsigned b=0;b<4;++b){region.bytes[at+0x148+b]=std::uint8_t(actor.link_field_1c>>(8*b));region.byte_known[at+0x148+b]=1;}}
    return true;
}
//33 checks next==0 yielding raw1/0;34..38 source fullword reads at owned current waypoint+20/1C/10/14/18.
inline bool read_native_waypoint_word(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint32_t link,std::uint16_t selector,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)||selector<32||selector>41||link<scene.base){return false;}
    const auto offset=std::uint64_t(link)-scene.base;
    const auto found=std::find_if(level.waypoints.begin(),level.waypoints.end(),[&](const auto& waypoint){return waypoint.offset==offset;});
    if(found==level.waypoints.end()||offset+36>scene.bytes.size()){return false;}
    const unsigned field=selector>=39?8+2*(selector-39):selector==32?4:selector==33?0:selector==34?0x20:selector==35?0x1c:0x10+4*(selector-36);
    const unsigned bytes=selector>=39?2:4;
    if(!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(offset)+field,bytes)){return false;}
    const auto bits=callback_read(scene.bytes,std::size_t(offset)+field,bytes);if(selector>=39){out=(bits<0x8000u?std::int32_t(bits):std::int32_t(bits)-65536)*4096;}else if(selector==32||selector==33){out=bits==0?1:0;}else{std::memcpy(&out,&bits,4);}return true;
}
// Getter153/3D960 counts from executing actor+14 through NULL; it never wraps
// through the current cursor or reads the unused waypoint pose fields.
inline bool count_native_waypoints(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint32_t head,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    std::uint32_t count=0;std::size_t visited=0;
    while(head){
        if(visited++>=level.waypoints.size()||head<scene.base){return false;}
        const auto offset=std::uint64_t(head)-scene.base;
        if(offset+36>scene.bytes.size()||std::count_if(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})!=1){return false;}
        const auto at=std::size_t(offset);
        if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)){return false;}
        head=callback_read(scene.bytes,at,4);count+=4096u;
    }
    std::memcpy(&out,&count,4);return true;
}
// r607 item 179: read table 0x76750[173] = 0x3DB60: v0 = actor+14; count 4096 per `v0 = *v0` step until v0 == actor+1C, i.e. the
// index of the CURRENT waypoint in the actor's chain (0 when +14 == +1C, including both NULL). The original never ends when +1C
// is not in the chain; that case refuses here.
inline bool index_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint32_t head,std::uint32_t current,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    std::uint32_t count=0;std::size_t visited=0;
    while(head!=current){
        if(!head||visited++>=level.waypoints.size()||head<scene.base){return false;}
        const auto offset=std::uint64_t(head)-scene.base;
        if(offset+36>scene.bytes.size()||std::count_if(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})!=1){return false;}
        const auto at=std::size_t(offset);
        if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)){return false;}
        head=callback_read(scene.bytes,at,4);count+=4096u;
    }
    std::memcpy(&out,&count,4);return true;
}
// r607: source 0x3ABA8 (ASL 0x78): walk actor+14 through NULL; d = 4534C(waypoint+0x10, actor+0x34); the first strictly smaller
// UNSIGNED d (initial 0xFFFFFFFF) stores the waypoint into actor+1C. An empty chain leaves +1C unchanged.
// 163/3AC90 shares this traversal with78, using root X/Z and45424 (Y=0).
inline bool nearest_native_waypoint_to(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor,std::array<std::int32_t,3> target,bool horizontal){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    if(horizontal)target[1]=0;
    std::uint32_t head=actor.waypoint_field_14,best=0xffffffffu,chosen=actor.link_field_1c;std::size_t visited=0;
    while(head){
        if(visited++>=level.waypoints.size()||head<scene.base){return false;}
        const auto offset=std::uint64_t(head)-scene.base;
        if(offset+36>scene.bytes.size()||std::count_if(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})!=1){return false;}
        const auto at=std::size_t(offset);
        if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)||!callback_bytes_known(scene.bytes,scene.known_bytes,at+0x10,4)||!callback_bytes_known(scene.bytes,scene.known_bytes,at+0x18,4)||(!horizontal&&!callback_bytes_known(scene.bytes,scene.known_bytes,at+0x14,4))){return false;}
        std::array<std::int32_t,3> point{};
        for(unsigned axis=0;axis<3;++axis){if(horizontal&&axis==1)continue;const auto bits=callback_read(scene.bytes,at+0x10+4*axis,4);std::memcpy(&point[axis],&bits,4);}
        const auto d=std::uint32_t(hp1_native::gameplay::squared_distance_q12(point,target));
        if(d<best){best=d;chosen=head;}
        head=callback_read(scene.bytes,at,4);
    }
    actor.link_field_1c=chosen;return true;
}
inline bool nearest_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor){
    return nearest_native_waypoint_to(scene,level,actor,actor.position_q12,false);
}
// 79/3AD0C uses the same 4534C distance as 78, but excludes the tail.
// Validate the whole traversal before publishing +1C; an invalid native chain refuses.
inline bool farthest_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor,std::uint32_t tail){
    auto head=actor.waypoint_field_14;
    if(head==tail)return true;
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx))return false;
    std::uint32_t best=0,chosen=actor.link_field_1c;std::size_t visited=0;
    while(head!=tail){
        if(!head||visited++>=level.waypoints.size()||head<scene.base)return false;
        const auto offset=std::uint64_t(head)-scene.base;
        if(offset+36>scene.bytes.size()||std::count_if(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})!=1)return false;
        const auto at=std::size_t(offset);
        if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)||!callback_bytes_known(scene.bytes,scene.known_bytes,at+0x10,12))return false;
        std::array<std::int32_t,3> point{};
        for(unsigned axis=0;axis<3;++axis){const auto bits=callback_read(scene.bytes,at+0x10+4*axis,4);std::memcpy(&point[axis],&bits,4);}
        const auto distance=std::uint32_t(hp1_native::gameplay::squared_distance_q12(point,actor.position_q12));
        if(best<distance){best=distance;chosen=head;}
        head=callback_read(scene.bytes,at,4);
    }
    actor.link_field_1c=chosen;return true;
}
// r607: source 0x3A928 (ASL 0x16F). w = actor+1C, n = w->next or actor+14 when NULL; box x in [min(w.x,n.x), max], z likewise
// (+0x10 / +0x18 words, SIGNED); actor +34 then +3C are clamped low bound first, high bound second. A NULL/foreign w refuses.
inline bool clamp_native_waypoint_segment(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    const auto record=[&](std::uint32_t link,std::size_t& at){
        if(link<scene.base){return false;}const auto offset=std::uint64_t(link)-scene.base;
        if(offset+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})){return false;}
        at=std::size_t(offset);return callback_bytes_known(scene.bytes,scene.known_bytes,at,4)&&callback_bytes_known(scene.bytes,scene.known_bytes,at+0x10,12);
    };
    std::size_t w=0,n=0;if(!record(actor.link_field_1c,w)){return false;}
    auto next=callback_read(scene.bytes,w,4);if(!next){next=actor.waypoint_field_14;}
    if(!record(next,n)){return false;}
    const auto word=[&](std::size_t at){return std::int32_t(callback_read(scene.bytes,at,4));};
    auto lowX=word(w+0x10),highX=word(n+0x10),highZ=word(w+0x18),lowZ=word(n+0x18);
    if(highX<lowX){std::swap(lowX,highX);}
    if(highZ<lowZ){std::swap(lowZ,highZ);}
    auto& x=actor.position_q12[0];auto& z=actor.position_q12[2];
    if(x<lowX){x=lowX;}if(highX<x){x=highX;}
    if(z<lowZ){z=lowZ;}if(highZ<z){z=highZ;}
    return true;
}
// r607 item 195: actor +0x18 (last waypoint) of a NORMAL (364) or SPECIAL (200) pool actor: 0x3A5D0 (ASL 0x73) and the reverse
// step read lw +0x18 of a0 whatever the pool (the waypoint words +14/+18/+1C are in the common actor header).
inline bool read_native_actor_last_waypoint18(const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot,std::uint32_t& out){
    for(const auto* region:{&pools.normal,&pools.special}){
        const unsigned stride=region==&pools.normal?364u:200u;
        if(region->stride!=stride||region->bytes.size()!=region->byte_known.size()||slot<region->base||(slot-region->base)%stride||std::uint64_t(slot-region->base)+stride>region->bytes.size())continue;
        const auto at=std::size_t(slot-region->base)+0x18;
        if(!callback_bytes_known(region->bytes,region->byte_known,at,4))return false;
        out=callback_read(region->bytes,at,4);return true;
    }
    return false;
}
inline bool step_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor,bool reverse,const ActorPoolBootstrapSnapshot* pools=nullptr,std::uint32_t slot=0){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    const auto admitted=[&](std::uint32_t link){
        if(link<scene.base){return false;}const auto at=std::uint64_t(link)-scene.base;
        return at+36<=scene.bytes.size()&&std::any_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==at;});
    };
    if(!admitted(actor.link_field_1c)){return false;}
    const auto at=std::size_t(actor.link_field_1c-scene.base)+(reverse?4u:0u);
    if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)){return false;}
    const auto next=callback_read(scene.bytes,at,4);auto result=next;
    if(!next){
        if(!reverse){result=actor.waypoint_field_14;}
        else{
            // actor18 is the canonical current pool word, NOT an invented VM default.
            if(!pools||!pools->known||pools->generation!=scene.heap_generation)return false;
            if(!read_native_actor_last_waypoint18(*pools,slot,result))return false;
        }
    }
    if(result&&!admitted(result)){return false;}
    actor.link_field_1c=result;return true;
}
// r607: source 0x3A5D0 (ASL 0x73): actor+1C := actor+18. +18 is the canonical pool word (as in the 0x160 reverse step); a nonzero
// value must be a waypoint record of the current scene.
inline bool last_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor,
    const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx))return false;
    if(!pools.known||pools.generation!=scene.heap_generation)return false;
    std::uint32_t last=0;if(!read_native_actor_last_waypoint18(pools,slot,last)){std::cout<<"WAYPOINT73_REFUSAL stage=read18 slot="<<slot<<"\n";return false;}
    if(last){if(last<scene.base){std::cout<<"WAYPOINT73_REFUSAL stage=base last="<<last<<"'+bs+'n";return false;}const auto at=std::uint64_t(last)-scene.base;
        if(at+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==at;})){std::cout<<"WAYPOINT73_REFUSAL stage=record at="<<at<<"'+bs+'n";return false;}}
    actor.link_field_1c=last;return true;
}
inline bool advance_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor){return step_native_waypoint(scene,level,actor,false);}
inline bool retreat_native_waypoint(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,hp1_native::gameplay::ActorState& actor,const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot){return step_native_waypoint(scene,level,actor,true,&pools,slot);}
// Source 0x384A4 (ASL 0xF6): executing actor pose := waypoint at actor+0x1C. Angles +24/28/2C are the three
// signed halves at wp+8/A/C shifted left 12, position +34/38/3C and the opaque +40 word are wp+10/14/18/1C.
// Rotation changes are only admitted with a proof receipt (same rule as pose restore/copy).
struct NativeWaypointPoseLoader {
    static bool load(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,std::uint32_t slot,
        ActorPoolBootstrapSnapshot& pools,hp1_native::gameplay::ActorState& actor,NativePoseRestoreReceipt& receipt){
        auto& r=pools.normal;
        if(!pools.known||!pools.generation||r.stride!=364||r.bytes.size()!=r.byte_known.size()||slot<r.base||(slot-r.base)%364||std::uint64_t(slot-r.base)+364>r.bytes.size()){return false;}
        if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)||actor.link_field_1c<scene.base){return false;}
        const auto offset=std::uint64_t(actor.link_field_1c)-scene.base;
        if(offset+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})){return false;}
        const auto o=std::size_t(offset);
        for(std::size_t b=0;b<0x20;++b){if(b>=8&&b<0xE&&scene.known_bytes[o+b]!=1){return false;}if(b>=0x10&&scene.known_bytes[o+b]!=1){return false;}}
        auto next=actor;NativePoseRestoreReceipt proof;proof.slot_=slot;proof.generation_=pools.generation;
        for(unsigned i=0;i<3;++i){
            const auto half=callback_read(scene.bytes,o+8+2*i,2);
            const auto angle=std::uint32_t(std::int32_t(half<0x8000u?std::int32_t(half):std::int32_t(half)-65536)*4096);
            next.rotation_words[i]=angle;
            for(unsigned b=0;b<4;++b){next.rotation_known[4*i+b]=1;proof.angular_[4*i+b]=std::uint8_t(angle>>(8*b));proof.known_[4*i+b]=1;}
            const auto position=std::uint32_t(callback_read(scene.bytes,o+0x10+4*i,4));std::memcpy(&next.position_q12[i],&position,4);
        }
        const auto at=std::size_t(slot-r.base);const auto extra=std::uint32_t(callback_read(scene.bytes,o+0x1C,4));
        for(unsigned b=0;b<4;++b){r.bytes[at+0x40+b]=std::uint8_t(extra>>(8*b));r.byte_known[at+0x40+b]=1;}
        proof.ready_=true;actor=std::move(next);receipt=proof;return true;
    }
};
inline bool inside_native_waypoint_rectangle(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,const hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx)){return false;}
    const auto locate=[&](std::uint32_t link,std::size_t& at){if(link<scene.base){return false;}const auto offset=std::uint64_t(link)-scene.base;if(offset+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==offset;})){return false;}at=std::size_t(offset);return true;};
    std::size_t current=0,next=0;if(!locate(actor.link_field_1c,current)||!callback_bytes_known(scene.bytes,scene.known_bytes,current,4)){return false;}
    const auto link=callback_read(scene.bytes,current,4);if(!locate(link?link:actor.waypoint_field_14,next)){return false;}
    const auto read=[&](std::size_t at,std::int32_t& value){if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)){return false;}const auto bits=callback_read(scene.bytes,at,4);std::memcpy(&value,&bits,4);return true;};
    std::int32_t x0=0,x1=0,z0=0,z1=0;if(!read(current+0x10,x0)||!read(current+0x18,z0)||!read(next+0x10,x1)||!read(next+0x18,z1)){return false;}
    out=x>=std::min(x0,x1)&&x<=std::max(x0,x1)&&z>=std::min(z0,z1)&&z<=std::max(z0,z1)?1:0;return true;
}
//205/3A9E4 scans PAIRS: after each outside rectangle, actor1C := next.next
// (each NULL next wraps through actor14). All reads use the current scene view.
inline bool clamp_native_waypoint_rectangles(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    hp1_native::gameplay::ActorState& actor,std::int32_t radius,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx))return false;
    const auto signedBits=[](std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;};
    const auto sra=[&](std::uint32_t bits,unsigned shift){return signedBits((bits>>shift)|((bits&0x80000000u)?(~std::uint32_t(0)<<(32-shift)):0u));};
    const auto read=[&](std::uint32_t link,unsigned field,std::uint32_t& word){
        if(link<scene.base)return false;
        const auto at=std::uint64_t(link)-scene.base;
        if(at+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==at;})||
           !callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(at)+field,4))return false;
        word=callback_read(scene.bytes,std::size_t(at)+field,4);return true;
    };
    const auto initial=actor.link_field_1c;auto current=initial;std::uint32_t best=0;
    const auto radiusBits=std::uint32_t(radius);auto limit=sra(std::uint32_t(std::uint64_t(radiusBits)*radiusBits),12);
    const auto x=actor.position_q12[0],z=actor.position_q12[2];auto bestX=x,bestZ=z;
    for(std::size_t visited=0;visited<level.waypoints.size();++visited){
        std::uint32_t next=0,x0bits=0,z0bits=0,x1bits=0,z1bits=0;
        if(!read(current,0,next))return false;
        if(!next)next=actor.waypoint_field_14;
        if(!read(current,0x10,x0bits)||!read(current,0x18,z0bits)||!read(next,0x10,x1bits)||!read(next,0x18,z1bits))return false;
        const auto x0=signedBits(x0bits),x1=signedBits(x1bits),z0=signedBits(z0bits),z1=signedBits(z1bits);
        const auto minX=std::min(x0,x1),maxX=std::max(x0,x1),minZ=std::min(z0,z1),maxZ=std::max(z0,z1);
        if(x>=minX&&x<=maxX&&z>=minZ&&z<=maxZ){actor.link_field_1c=current;out=4096;return true;}
        const auto closestX=std::max(minX,std::min(x,maxX)),closestZ=std::max(minZ,std::min(z,maxZ));
        const auto dx=std::uint32_t(sra(std::uint32_t(x)-std::uint32_t(closestX),6));
        const auto dz=std::uint32_t(sra(std::uint32_t(z)-std::uint32_t(closestZ),6));
        const auto distance=signedBits(std::uint32_t(std::uint64_t(dx)*dx)+std::uint32_t(std::uint64_t(dz)*dz));
        if(distance<limit){best=current;bestX=closestX;bestZ=closestZ;limit=distance;}
        std::uint32_t afterPair=0;if(!read(next,0,afterPair))return false;
        current=afterPair?afterPair:actor.waypoint_field_14;
        if(current==initial){
            if(best){actor.link_field_1c=best;actor.position_q12[0]=bestX;actor.position_q12[2]=bestZ;out=4096;}
            else{out=0;}
            return true;
        }
    }
    return false; // Nonreturning malformed chain; no partial actor/result publication.
}
//1F5/3A81C -> 3A6A4: starting at the CURRENT waypoint (actor+0x1C), test the rectangle spanned by the waypoint and its link (NULL link wraps
// through actor+0x14); outside -> actor+0x1C := link.link (NULL wraps through actor+0x14) and repeat until the cursor is back at the
// starting waypoint. Found -> result 4096 and actor+0x1C stays on that waypoint; none -> result 0 and the cursor is restored.
inline bool search_native_waypoint_rectangle(const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
    if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,level.dpsx))return false;
    const auto signedBits=[](std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;};
    const auto read=[&](std::uint32_t link,unsigned field,std::uint32_t& word){
        if(link<scene.base)return false;
        const auto at=std::uint64_t(link)-scene.base;
        if(at+36>scene.bytes.size()||std::none_of(level.waypoints.begin(),level.waypoints.end(),[&](const auto& w){return w.offset==at;})||
           !callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(at)+field,4))return false;
        word=callback_read(scene.bytes,std::size_t(at)+field,4);return true;
    };
    const auto initial=actor.link_field_1c;auto current=initial;
    for(std::size_t visited=0;visited<=level.waypoints.size();++visited){
        std::uint32_t next=0,x0bits=0,z0bits=0,x1bits=0,z1bits=0;
        if(!read(current,0,next))return false;
        if(!next)next=actor.waypoint_field_14;
        if(!read(current,0x10,x0bits)||!read(current,0x18,z0bits)||!read(next,0x10,x1bits)||!read(next,0x18,z1bits))return false;
        const auto x0=signedBits(x0bits),x1=signedBits(x1bits),z0=signedBits(z0bits),z1=signedBits(z1bits);
        if(x>=std::min(x0,x1)&&x<=std::max(x0,x1)&&z>=std::min(z0,z1)&&z<=std::max(z0,z1)){actor.link_field_1c=current;out=4096;return true;}
        std::uint32_t afterPair=0;if(!read(next,0,afterPair))return false;
        current=afterPair?afterPair:actor.waypoint_field_14;
        if(current==initial){actor.link_field_1c=initial;out=0;return true;}
    }
    return false; // Nonreturning chain (the original would loop forever): no partial publication.
}
struct QuantumActorWaypointLinkBackup {
    QuantumActorReferences* actors;
    const DpsxLoadPrefixSnapshot* scene=nullptr;const CastleHubLevelRecords* level=nullptr;
    NativePoseRestoreReceipt* pose_receipt=nullptr;
    // Staged waypoint word patches (scene byte offset -> raw word), owned by the quantum transaction. ASL op 0x40 selectors 36..38
    // write the CURRENT waypoint position; the scene bytes themselves are never mutated: every waypoint reader below goes
    // through view(), which applies the patches to a lazily built copy of the scene snapshot.
    std::map<std::uint32_t,std::uint8_t>* overlay=nullptr; // scene byte offset -> byte
    mutable std::shared_ptr<DpsxLoadPrefixSnapshot> patched=nullptr;
    const DpsxLoadPrefixSnapshot& view()const{
        if(!overlay||overlay->empty()){return *scene;}
        if(!patched){
            auto copy=std::make_shared<DpsxLoadPrefixSnapshot>(*scene);
            for(const auto& patch:*overlay){
                if(patch.first>=copy->bytes.size()||copy->bytes.size()!=copy->known_bytes.size()){continue;}
                copy->bytes[patch.first]=patch.second;copy->known_bytes[patch.first]=1;
            }
            patched=std::move(copy);
        }
        return *patched;
    }
    // Writes `width` (2 or 4) little-endian bytes at current-waypoint+field into the staged overlay.
    static bool store_field(void* user,const hp1_native::gameplay::ActorState& actor,unsigned field,unsigned width,std::uint32_t value){
        if(!user||(width!=2&&width!=4)||field+width>36){return false;}
        auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!self.overlay||
           !lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.scene->heap_generation!=lease.generation){return false;}
        const auto& scene=*self.scene;
        if(!scene.known||!scene.heap_generation||scene.bytes.size()!=scene.known_bytes.size()||!same_native_scene_image(scene.original_bytes,self.level->dpsx)||actor.link_field_1c<scene.base){return false;}
        const auto offset=std::uint64_t(actor.link_field_1c)-scene.base;
        const auto found=std::find_if(self.level->waypoints.begin(),self.level->waypoints.end(),[&](const auto& waypoint){return waypoint.offset==offset;});
        if(found==self.level->waypoints.end()||offset+36>scene.bytes.size()){return false;}
        for(unsigned b=0;b<width;++b){(*self.overlay)[std::uint32_t(offset+field+b)]=std::uint8_t(value>>(8*b));}
        self.patched.reset();
        return true;
    }
    static bool word_reference(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t& token,std::uint32_t& origin){
        if(!user||!actor.link_field_1c){return false;}
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);
        if(!self.actors||!self.actors->world||self.actors->world->pools!=self.actors->pools){return false;}
        std::int32_t next=0;std::uint32_t waypointOrigin=0;
        if(!reference(user,actor,next,waypointOrigin)||next<=0){return false;}
        token=next;origin=native_waypoint_word_origin;return true;
    }
    static bool or_word(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t mask){
        if(!user){return false;}auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.actors->bank||!self.scene||!self.level||!self.overlay||
           !lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.actors->world->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx)){return false;}
        std::uint32_t address=0;
        if(!encode_native_waypoint_word(*self.actors->bank,self.view(),*self.level,lease.generation,lease.pool,token,origin,address)||address<self.scene->base){return false;}
        const auto at=std::size_t(address-self.scene->base);const auto& scene=self.view();
        if(!callback_bytes_known(scene.bytes,scene.known_bytes,at,4)){return false;}
        const auto value=callback_read(scene.bytes,at,4)|mask;
        // Clone the transaction overlay first: even allocation failure cannot
        // leave a partly staged word. Original scene bytes remain immutable.
        auto patched=*self.overlay;
        for(unsigned b=0;b<4;++b){patched[std::uint32_t(at+b)]=std::uint8_t(value>>(8*b));}
        *self.overlay=std::move(patched);self.patched.reset();return true;
    }
    static bool store_word(void* user,hp1_native::gameplay::ActorState& actor,std::uint16_t selector,std::uint32_t value){
        // Write table 0x76490: selectors 34/35 -> current waypoint +0x20/+0x1C (0x3C628/0x3C634), 36..38 -> +0x10/+0x14/+0x18.
        if(selector<34||selector>38){return false;}
        const auto field=selector==34?0x20u:selector==35?0x1cu:0x10u+4u*unsigned(selector-36);
        return store_field(user,actor,field,4,value);
    }
    static bool store_word_e0(void* user,hp1_native::gameplay::ActorState& actor,std::uint16_t selector,std::uint32_t value){
        // 0x3E11C: base = caller+0xE0 (pool word), then the write table 0x76490 selector 34..38 on THAT actor's current waypoint (+0x1C).
        if(!user||selector<34||selector>38){return false;}
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);
        if(!self.actors||!self.actors->pools){return false;}
        const auto& pool=self.actors->pools->snapshot().normal;const auto caller=self.actors->caller;
        if(pool.stride!=364||caller<pool.base||(caller-pool.base)%364||std::uint64_t(caller-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size()){return false;}
        const auto at=std::size_t(caller-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe0,4)){return false;}
        const auto target=callback_read(pool.bytes,at+0xe0,4);
        if(!target||target<pool.base||(target-pool.base)%364||std::uint64_t(target-pool.base)+364>pool.bytes.size()){return false;}
        hp1_native::gameplay::ActorState other;
        if(target==caller){other.link_field_1c=actor.link_field_1c;}
        else{const auto t=std::size_t(target-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,t+0x1c,4)){return false;}other.link_field_1c=callback_read(pool.bytes,t+0x1c,4);}
        const auto field=selector==34?0x20u:selector==35?0x1cu:0x10u+4u*unsigned(selector-36);
        return store_field(user,other,field,4,value);
    }
    static bool store_half(void* user,hp1_native::gameplay::ActorState& actor,std::uint16_t field,std::uint16_t value){
        return store_field(user,actor,field,2,value);
    }
    static bool load_pose(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user){return false;}auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!self.pose_receipt||!lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.scene->heap_generation!=lease.generation){return false;}
        return NativeWaypointPoseLoader::load(self.view(),*self.level,self.actors->caller,NativeActorFramePrefixAccess::pools(*self.actors->pools),actor,*self.pose_receipt);
    }
    static bool rectangle(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        // Read-only test: the caller is a SUBJECT (normal lease, or a completed special200 actor, e.g. op 0x1BB from a special script).
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation||self.actors->world->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx)){return false;}
        return inside_native_waypoint_rectangle(self.view(),*self.level,actor,x,z,out);
    }
    static bool clamp_rectangle(void* user,hp1_native::gameplay::ActorState& actor,std::int32_t radius,std::int32_t& out){
        if(!user)return false;
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.scene||!self.level||
           !qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation||
           self.actors->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx))return false;
        return clamp_native_waypoint_rectangles(self.view(),*self.level,actor,radius,out);
    }
    static bool search_rectangle(void* user,hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
        if(!user)return false;
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.scene||!self.level||
           !qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation||
           self.actors->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx))return false;
        return search_native_waypoint_rectangle(self.view(),*self.level,actor,x,z,out);
    }
    static bool reference(void* user,const hp1_native::gameplay::ActorState& actor,std::int32_t& token,std::uint32_t& origin){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.scene||!self.level||!lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.actors->world->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx)){return false;}
        return issue_native_waypoint(*self.actors->bank,self.view(),*self.level,lease.generation,lease.pool,actor.link_field_1c,token,origin);
    }
    static bool store(void* user,hp1_native::gameplay::ActorState& actor,std::int32_t token,std::uint32_t origin){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->bank||!self.scene||!self.level||!lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.actors->world->pools->snapshot().map_identity!=dynamic_scene_identity(self.level->dpsx)){return false;}
        std::uint32_t raw=0;if(!encode_native_waypoint(*self.actors->bank,self.view(),*self.level,lease.generation,lease.pool,token,origin,raw)){return false;}actor.link_field_1c=raw;return true;
    }
    static bool advance(void* user,hp1_native::gameplay::ActorState& actor){
        // r607: the caller may be a normal OR special actor (0x3A5DC only touches actor+1C and scene waypoint records).
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation){return false;}
        return advance_native_waypoint(self.view(),*self.level,actor);
    }
    static bool nearest(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation){return false;}
        return nearest_native_waypoint(self.view(),*self.level,actor);
    }
    static bool nearest_root(void* user,hp1_native::gameplay::ActorState& actor,const hp1_native::gameplay::PlayerFieldReadService& root){
        if(!user)return false;
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation))return false;
        // Original empty chain reads neither root nor scene nor old cursor.
        if(!actor.waypoint_field_14)return true;
        if(!root.read||!self.scene||!self.level||self.scene->heap_generation!=generation)return false;
        std::array<std::int32_t,3> target{};
        if(!root.read(root.user,1,actor,target[0])||!root.read(root.user,3,actor,target[2]))return false;
        return nearest_native_waypoint_to(self.view(),*self.level,actor,target,true);
    }
    static bool farthest(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user)return false;
        const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation))return false;
        const auto& pools=self.actors->pools->snapshot();std::uint32_t tail=0;
        if(!pools.known||pools.generation!=generation||!read_native_actor_last_waypoint18(pools,self.actors->caller,tail))return false;
        if(actor.waypoint_field_14==tail)return true;
        if(!self.scene||!self.level||self.scene->heap_generation!=generation)return false;
        return farthest_native_waypoint(self.view(),*self.level,actor,tail);
    }
    static bool clamp_segment(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation){return false;}
        return clamp_native_waypoint_segment(self.view(),*self.level,actor);
    }
    static bool to_last(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0; // r607 item 199: normal OR special caller (as read())
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation){std::cout<<"WAYPOINT73_REFUSAL stage=lease caller="<<self.actors->caller<<"\n";return false;}
        return last_native_waypoint(self.view(),*self.level,actor,self.actors->pools->snapshot(),self.actors->caller);
    }
    static bool retreat(void* user,hp1_native::gameplay::ActorState& actor){
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!self.scene||!self.level||!lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)||self.scene->heap_generation!=lease.generation){return false;}
        return retreat_native_waypoint(self.view(),*self.level,actor,self.actors->pools->snapshot(),self.actors->caller);
    }
    static bool read(void* user,const hp1_native::gameplay::ActorState& actor,std::uint16_t selector,std::int32_t& out){
        // r607: the caller may be a normal OR special actor (0x3C8F0 selectors 32..41/153 read actor+14/+1C and scene waypoint records).
        if(!user){return false;}const auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);std::uint64_t generation=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||!self.scene||!self.level||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,generation)||self.scene->heap_generation!=generation){return false;}
        if(selector==153){return count_native_waypoints(self.view(),*self.level,actor.waypoint_field_14,out);}
        if(selector==173){return index_native_waypoint(self.view(),*self.level,actor.waypoint_field_14,actor.link_field_1c,out);} // r607 item 179
        return read_native_waypoint_word(self.view(),*self.level,actor.link_field_1c,selector,out);
    }
    static bool copy(void* user,hp1_native::gameplay::ActorState& actor,bool restore){
        if(!user){return false;}auto& self=*static_cast<QuantumActorWaypointLinkBackup*>(user);NativeActorReferenceLease lease;
        if(!self.actors||!self.actors->world||!self.actors->pools||!lease_native_actor_subject(*self.actors->world,self.actors->caller,lease)){return false;}
        return copy_native_waypoint_link(NativeActorFramePrefixAccess::pools(*self.actors->pools),self.actors->caller,actor,restore);
    }
};
}
