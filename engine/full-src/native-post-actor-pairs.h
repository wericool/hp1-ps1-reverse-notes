#pragma once
#include <iostream>
#include "native-actor-camera-bind.h"
#include "actor-frame-callback-leaves.h"
#include "trop_load.h"
#include "actor_update_order.h"
#include "camera_pose.h"
#include <cstring>
namespace hp1native {
struct NativePostActorPassSnapshot {
    bool known=false,active=false,native_workspace=false;
    std::uint64_t generation=0,sequence=0,process_id=0;
    std::uint32_t next_source_pc=0,pairs=0;bool dirty_rebuilt=false;
};
// Full34EB0 category/cell broadphase. Uses SAME8-byte auxiliary backing;
// source raw slots stay diagnostic identities, never host pointers.
inline bool native_rebuild_actor_pairs(const NativeActorCameraBindProfile& profile,
    const NativeActorUpdateOrder& order,const SelectedProgressImage& raw,
    const DpsxLoadPrefixSnapshot& scene,const ScenePostloopSnapshot& cells,
    ActorPoolBootstrapSnapshot& pools,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!pools.known||!order.known||order.generation!=pools.generation||order.map_identity!=pools.map_identity||order.world_revision<pools.last_sequence||
       pools.normal.stride!=364||pools.normal.bytes.size()!=std::uint64_t(pools.normal.count)*364||pools.normal.byte_known.size()!=pools.normal.bytes.size()||order.normal.size()+order.hosted.size()!=pools.normal_used||pools.shared_words[10][0]!=0x78a34||
       pools.auxiliary.stride!=8||pools.auxiliary.bytes.size()!=std::uint64_t(pools.auxiliary.count)*8||pools.auxiliary.byte_known.size()!=pools.auxiliary.bytes.size())return refuse("Pair rebuild current source/order/auxiliary unavailable");
    if(!order.normal.empty()&&!raw.raw_known){return refuse("Pair category mask unknown");}
    auto next=pools;next.auxiliary_cursor=0;
    const auto read=[&](std::uint32_t slot,unsigned off,std::uint32_t& value){
        if(slot<next.normal.base||(slot-next.normal.base)%364){return false;}
        const auto at=std::size_t(slot-next.normal.base)+off;
        if(!callback_bytes_known(next.normal.bytes,next.normal.byte_known,at,4)){return false;}
        value=callback_read(next.normal.bytes,at,4);return true;
    };
    const auto write=[&](std::uint32_t slot,unsigned off,std::uint32_t value){
        const auto at=std::size_t(slot-next.normal.base)+off;
        for(unsigned b=0;b<4;++b){next.normal.bytes[at+b]=std::uint8_t(value>>(8*b));next.normal.byte_known[at+b]=1;}
    };
    const auto category=[&](std::uint32_t slot,bool& accepted,std::uint32_t& a4){
        accepted=false;
        if(!read(slot,0xa4,a4)){return false;}
        if((a4&raw.raw_789b8)!=a4){return true;}
        std::uint32_t value=0;
        if(!read(slot,0x164,value)){return false;}
        if((value&raw.raw_789b8)!=value){return true;}
        if(!read(slot,0x168,value)){return false;}
        accepted=(value&raw.raw_789b8)==value;return true;
    };
    const auto cell=[&](std::uint32_t slot,std::uint8_t& value){
        if(std::uint64_t(scene.base)+scene.map.header>UINT32_MAX||!scene.known||!scene.map.present||!cells.known||!cells.map_allocated||cells.map_header!=scene.base+scene.map.header||
           !callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(scene.map.header)+16,4))return false;
        std::uint32_t x=0,z=0;if(!read(slot,0x34,x)||!read(slot,0x3c,z)){return false;}
        const auto sra=[](std::uint32_t v){return(v>>12)|((v&0x80000000u)?0xfff00000u:0u);};
        const auto width=callback_read(scene.bytes,std::size_t(scene.map.header)+16,4);
        const auto index=sra(x)+width*sra(z);
        if(index>=cells.bytes.size()||cells.known_bytes.size()!=cells.bytes.size()||!cells.known_bytes[index]){return false;}
        value=cells.bytes[index];return true;
    };
    std::uint32_t total=0;
    for(std::size_t i=0;i<order.normal.size();++i){
        const auto a=order.normal[i].slot;std::uint32_t flags=0,a4=0,a0=0;
        if(!read(a,0x9c,flags)){return refuse("Pair subject flags unknown");}write(a,0x9c,flags&0xbfffffffu);
        bool accepted=false;if(!category(a,accepted,a4)){return refuse("Pair subject category bytes unknown");}if(accepted)continue;
        if(!read(a,0xa0,a0)){return refuse("Pair subject A0 unknown");}if(!(a0&4)||(flags&4))continue;
        // r607 item 204: the subject cell is only compared when neither A4 has bits 0/1 (pure byte read, no side effect): read it then.
        std::uint8_t acell=0;bool acellKnown=false;
        for(std::size_t j=0;j<i;++j){
            const auto other=order.normal[j].slot;std::uint32_t other4=0,other0=0,otherFlags=0;
            if(!category(other,accepted,other4)){return refuse("Pair peer category bytes unknown");}if(accepted)continue;
            if(!read(other,0xa0,other0)){return refuse("Pair peer A0 unknown");}if(!(other0&4))continue;
            if(!read(other,0x9c,otherFlags)){return refuse("Pair peer flags unknown");}if(otherFlags&4)continue;
            if(!((a4|other4)&3)){
                if(!acellKnown){if(!cell(a,acell)){std::uint32_t x=0,z=0;const bool xk=read(a,0x34,x),zk=read(a,0x3c,z);std::cout<<"PAIR_CELL_REFUSAL record="<<order.normal[i].record_index<<" slot="<<a<<" x="<<(xk?std::to_string(std::int32_t(x)):std::string("?"))<<" z="<<(zk?std::to_string(std::int32_t(z)):std::string("?"))<<" cells="<<cells.bytes.size()<<"\n";return refuse("Pair subject actual cell map unavailable");}acellKnown=true;}
                std::uint8_t otherCell=0;if(!cell(other,otherCell)){return refuse("Pair peer actual cell map unavailable");}if(acell!=otherCell)continue;}
            std::uint32_t value=0;bool match=false;
            if(!read(a,0x164,value)){return refuse("Pair subject164 unknown");}match=(value&other4)!=0;
            if(!match){if(!read(a,0x168,value)){return refuse("Pair subject168 unknown");}match=(value&other4)!=0;}
            if(!match){if(!read(other,0x164,value)){return refuse("Pair peer164 unknown");}match=(value&a4)!=0;}
            if(!match){if(!read(other,0x168,value)){return refuse("Pair peer168 unknown");}match=(value&a4)!=0;}
            if(!match)continue;
            if(total<next.auxiliary.count){
                if(!read(a,0x9c,flags)){return refuse("Pair flags unavailable");}write(a,0x9c,flags|0x40000000u);write(other,0x9c,otherFlags|0x40000000u);
                const auto at=std::size_t(total)*8;
                for(unsigned b=0;b<4;++b){next.auxiliary.bytes[at+b]=std::uint8_t(a>>(8*b));next.auxiliary.bytes[at+4+b]=std::uint8_t(other>>(8*b));next.auxiliary.byte_known[at+b]=next.auxiliary.byte_known[at+4+b]=1;}
            }
            ++total;
        }
    }
    next.auxiliary_cursor=std::min(total,next.auxiliary.count);pools=std::move(next);error.clear();return true;
}
// r607: 361FC..3649C second-pass support ride. The rider stands on the actor whose pool index is collision+8 (u16):
// support flags A0|=01000000(|02000000 if rider 9C&800); if rider A0&2: support 9C|=00400000(|00800000), A0|=40 if rider 9C&40000;
// rider position += support (pos - previous); if the support yaw changed, the rider X/Z offset is rotated by -previous yaw then
// +current yaw with the SDK rsin5FC78/rcos5FBD8 table; rider previous = (previous + current)>>1 (arithmetic), rider yaw += yaw delta (&FFFFFF).
namespace post_ride_detail {
inline std::int32_t sra(std::uint32_t raw,unsigned shift){std::int32_t v;std::memcpy(&v,&raw,4);return v>>shift;}
inline std::array<std::uint32_t,2> sdk(const SourceCameraTables& tables,std::int32_t angle){
    const auto magnitude=angle<0?0u-std::uint32_t(angle):std::uint32_t(angle);const auto pair=tables.sdk_sine_cosine[magnitude&4095u];
    return {std::uint32_t(angle<0?-std::int32_t(pair[0]):std::int32_t(pair[0])),std::uint32_t(std::int32_t(pair[1]))};
}
}
inline bool native_post_actor_ride(const SourceCameraTables& tables,ActorPoolBootstrapSnapshot& next,std::size_t at,std::string& error){
    auto& r=next.normal;
    const auto rd=[&](std::size_t o,std::uint32_t& v){if(!callback_bytes_known(r.bytes,r.byte_known,o,4))return false;v=callback_read(r.bytes,o,4);return true;};
    const auto wr=[&](std::size_t o,std::uint32_t v){for(unsigned b=0;b<4;++b){r.bytes[o+b]=std::uint8_t(v>>(8*b));r.byte_known[o+b]=1;}};
    if(!callback_bytes_known(r.bytes,r.byte_known,at+0xf0,2)){error="Post ride support index unknown";return false;}
    const auto index=callback_read(r.bytes,at+0xf0,2);
    if(index>=r.count||std::size_t(index+1)*364>r.bytes.size()){error="Post ride support outside the normal pool index="+std::to_string(index);return false;}
    const auto st=std::size_t(index)*364;std::uint32_t v=0,riderFlags=0,riderA0=0;
    if(!rd(st+0xa0,v)||!rd(at+0x9c,riderFlags)){error="Post ride support/rider flags unknown";return false;}
    v|=0x01000000u;wr(st+0xa0,v);if(riderFlags&0x800u){v|=0x02000000u;wr(st+0xa0,v);}
    if(!rd(at+0xa0,riderA0)){error="Post ride rider A0 unknown";return false;}if(!(riderA0&2u))return true;
    if(!rd(st+0x9c,v)||!rd(at+0x9c,riderFlags)){error="Post ride support 9C unknown";return false;}
    v|=0x00400000u;wr(st+0x9c,v);if(!rd(at+0x9c,riderFlags)){error="Post ride rider 9C unknown";return false;}if(riderFlags&0x800u){v|=0x00800000u;wr(st+0x9c,v);}
    if(!rd(at+0x9c,riderFlags)){error="Post ride rider 9C unknown";return false;}
    if(riderFlags&0x40000u){if(!rd(st+0xa0,v)){error="Post ride support A0 unknown";return false;}v|=0x40u;wr(st+0xa0,v);}
    if(!rd(at+0xa0,riderA0)){error="Post ride rider A0 unknown";return false;}if(!(riderA0&2u))return true;
    std::array<std::uint32_t,3> pos{},support{},supportPrevious{};
    for(unsigned axis=0;axis<3;++axis)if(!rd(at+0x34+4*axis,pos[axis])||!rd(st+0x34+4*axis,support[axis])||!rd(st+0x54+4*axis,supportPrevious[axis])){error="Post ride position unknown";return false;}
    for(unsigned axis=0;axis<3;++axis){pos[axis]+=support[axis]-supportPrevious[axis];}
    // the original stores X/Y/Z before the yaw test; re-read the support pose after (support may be the rider itself)
    for(unsigned axis=0;axis<3;++axis){wr(at+0x34+4*axis,pos[axis]);if(!rd(st+0x34+4*axis,support[axis])){error="Post ride position unknown";return false;}}
    std::uint32_t yaw=0,previousYaw=0;if(!rd(st+0x28,yaw)||!rd(st+0x48,previousYaw)){error="Post ride support yaw unknown";return false;}
    if(yaw==previousYaw)return true;
    using post_ride_detail::sra;using post_ride_detail::sdk;
    const auto back=sdk(tables,sra((0u-previousYaw)<<4,16));
    std::uint32_t dx=pos[0]-support[0],dz=pos[2]-support[2];
    const auto localX=std::uint32_t(sra(dz*back[0]+dx*back[1],12)),localZ=std::uint32_t(sra(dz*back[1]-dx*back[0],12));
    const auto turn=sdk(tables,sra(yaw<<4,16));
    dx=std::uint32_t(sra(localZ*turn[0]+localX*turn[1],12));dz=std::uint32_t(sra(localZ*turn[1]-localX*turn[0],12));
    std::uint32_t supportX=0,supportZ=0;if(!rd(st+0x34,supportX)){error="Post ride position unknown";return false;}
    pos[0]=supportX+dx;wr(at+0x34,pos[0]);if(!rd(st+0x3c,supportZ)){error="Post ride position unknown";return false;}pos[2]=supportZ+dz;wr(at+0x3c,pos[2]);
    std::uint32_t prev=0;
    if(!rd(at+0x54,prev)){error="Post ride previous unknown";return false;}wr(at+0x54,std::uint32_t(sra(prev+pos[0],1)));
    std::uint32_t y=0;if(!rd(at+0x58,prev)||!rd(at+0x38,y)){error="Post ride previous unknown";return false;}wr(at+0x58,std::uint32_t(sra(prev+y,1)));
    if(!rd(at+0x5c,prev)){error="Post ride previous unknown";return false;}
    std::uint32_t riderYaw=0;if(!rd(st+0x28,yaw)||!rd(st+0x48,previousYaw)||!rd(at+0x28,riderYaw)){error="Post ride yaw unknown";return false;}
    wr(at+0x28,(riderYaw+(yaw-previousYaw))&0xffffffu);wr(at+0x5c,std::uint32_t(sra(prev+pos[2],1)));
    return true;
}
//35FF8..36158 first pass /36164..364AC second pass. Required geometry
// callees remain explicit refusals until their current resource path is bound.
inline bool native_post_actor_normal_gates(const NativeActorCameraBindProfile& profile,
    const NativeActorUpdateOrder& order,std::uint32_t category,bool first,
    ActorPoolBootstrapSnapshot& pools,std::string& error,void* geometry_user=nullptr,
    bool (*geometry)(void*,const NativeActorUpdateMember&,ActorPoolBootstrapSnapshot&,std::string&)=nullptr,
    const SourceCameraTables* ride_tables=nullptr,std::vector<std::uint32_t>* ridden=nullptr){
    if(!profile.ready()||!pools.known||!order.known||order.generation!=pools.generation||order.map_identity!=pools.map_identity||order.world_revision<pools.last_sequence||order.normal.size()+order.hosted.size()!=pools.normal_used){error="Post normal current source/order unavailable";return false;}
    auto next=pools;
    for(const auto& m:order.normal){
        if(m.slot<next.normal.base||(m.slot-next.normal.base)%364){error="Post normal slot unavailable";return false;}
        const auto at=std::size_t(m.slot-next.normal.base);
        if(!callback_bytes_known(next.normal.bytes,next.normal.byte_known,at+0x9c,8)){error="Post normal flags unknown";return false;}
        auto flags=callback_read(next.normal.bytes,at+0x9c,4);const auto beforeA0=callback_read(next.normal.bytes,at+0xa0,4);
        if(first){flags&=0xff3fffffu;const auto a0=beforeA0&0xfcffffffu;
            for(unsigned b=0;b<4;++b){next.normal.bytes[at+0x9c+b]=std::uint8_t(flags>>(8*b));next.normal.bytes[at+0xa0+b]=std::uint8_t(a0>>(8*b));}
        }
        if((beforeA0&0x18000u)==0x18000u||(beforeA0&0x880u)==0x880u)continue;
        if(category){
            if(!callback_bytes_known(next.normal.bytes,next.normal.byte_known,at+0xa4,4)){error="Post normal category unknown";return false;}
            const auto a4=callback_read(next.normal.bytes,at+0xa4,4);
            if(!(category&a4)&&a4)continue;
        }
        if(!(flags&0x48000u))continue;
        if(!first){
            if(!callback_bytes_known(next.normal.bytes,next.normal.byte_known,at+0xe4,4)||callback_read(next.normal.bytes,at+0xe4,4)!=m.slot+0xe8||!callback_bytes_known(next.normal.bytes,next.normal.byte_known,at+0xee,2)){error="Post second-pass collision binding unknown";return false;}
            if(!(callback_read(next.normal.bytes,at+0xee,2)&2))continue;
            if(ride_tables&&ride_tables->ready){if(!native_post_actor_ride(*ride_tables,next,at,error))return false;if(ridden)ridden->push_back(m.record_index);continue;}
        }
        if(first&&geometry){if(!geometry(geometry_user,m,next,error))return false;continue;}
        error="Post normal requires current geometry actor="+std::to_string(m.record_index)+" flags9c="+std::to_string(flags);return false;
    }
    pools=std::move(next);error.clear();return true;
}

}
