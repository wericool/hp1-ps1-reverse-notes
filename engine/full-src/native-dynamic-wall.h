#pragma once
#include "native-dynamic-floor.h"
#include "native-wall-observation.h"
#include "native-wall-tail.h"
namespace hp1native {
// Original 0x44AB8: the actor-model branch of the wall query 0x44068 (the static terrain branch is 0x443A8/0x444E0). For every
// normal-list actor T with A0&0x20, a nonzero X or Z scale and wall/floor/ceiling faces within +-4096 of the probe, the executing
// actor's current and previous probe are moved into the model's local space (yaw about Y via the 0x6C940 sine table, then the
// three model scales), every face is tested exactly like the original (plane distance vs the collision radius, the four/three edge
// planes with the 5/4 slack rule) and each accepted face adds its pushout to the accumulator 0x44068 keeps at sp40.
// All arithmetic keeps the original 32-bit wrap; a division that would execute `break` refuses. Nothing is invented.
struct NativeDynamicWallAcc {
    bool contact=false;
    std::int32_t actor_id=-1,face=-1;            // acc+4 / acc+0xC: the LAST accepted face
    std::int32_t sum_x=0,sum_z=0,count=0,pen=0;  // acc+0x1C / +0x24 / +0x28 / +0x2C
    std::uint8_t surface=0;                      // face byte 1 of the last accepted face
};
inline bool query_native_dynamic_wall_core(const std::vector<NativeDynamicCandidateData>& candidates,const std::int16_t* sineTable,
    const TerrainWallQuery& q,NativeDynamicWallAcc& out,std::string& error){
    using namespace dynamic_floor_detail;
    const auto fail=[&](const std::string& why){error=why;return false;};
    if(!sineTable){return fail("Dynamic wall sine table unavailable");}
    const unsigned filterMask=(q.actor_flags&0x08000000u)?0x10u:0x20u;
    NativeDynamicWallAcc acc;
    for(const auto& candidate:candidates){
        if(!candidate.total){continue;}
        if(!candidate.faces){return fail("Dynamic wall candidate has no face payload");}
        std::int32_t maxScale=candidate.scale[0];
        if(maxScale<candidate.scale[1]){maxScale=candidate.scale[1];}
        if(maxScale<candidate.scale[2]){maxScale=candidate.scale[2];}
        if(maxScale==0){continue;}
        if(maxScale<0){maxScale=sub(0,maxScale);}
        std::int32_t lo=0;
        if(!divide(std::int32_t(std::uint32_t(q.radius)<<12),maxScale,lo)){return fail("Dynamic wall radius division traps");}
        const std::int32_t dx5=sub(q.position[0],candidate.position[0]),dz=sub(q.position[2],candidate.position[2]);
        std::int32_t y=add(add(q.position[1],q.vertical_offset),sub(0,candidate.position[1]));
        std::int32_t yPrev=add(add(q.previous[1],q.vertical_offset),sub(0,candidate.position[1]));
        const std::int32_t pdx=sub(q.previous[0],candidate.position[0]),pdz=sub(q.previous[2],candidate.position[2]);
        const std::int32_t angle=sub(0,sra(candidate.yaw_word,12));
        std::int32_t x,z,xPrev,zPrev;
        if(std::int16_t(angle)!=0){
            const std::int32_t sine=sineTable[std::size_t(angle&0xfff)];
            const std::int32_t cosine=sineTable[std::size_t((std::int32_t(std::int16_t(angle))+1024)&0xfff)];
            x=add(mul(dz,sine),mul(dx5,cosine));
            z=sub(mul(dz,cosine),mul(dx5,sine));
            xPrev=add(mul(pdz,sine),mul(pdx,cosine));
            zPrev=sub(mul(pdz,cosine),mul(pdx,sine));
        }else{
            // Original 0x44C70 branch: previous local position is the CURRENT one (kept exactly).
            x=std::int32_t(std::uint32_t(dx5)<<12);z=std::int32_t(std::uint32_t(dz)<<12);xPrev=x;zPrev=z;
        }
        const std::int32_t scaleX=candidate.scale[0],scaleY=candidate.scale[1],scaleZ=candidate.scale[2];
        if(scaleX!=0x1000){
            if(!divide(x,scaleX,x)||!divide(xPrev,scaleX,xPrev)){return fail("Dynamic wall X scale division traps");}
        }else{x=sra(x,12);xPrev=sra(xPrev,12);}
        if(scaleY!=0){
            if(!divide(std::int32_t(std::uint32_t(y)<<12),scaleY,y)||!divide(std::int32_t(std::uint32_t(yPrev)<<12),scaleY,yPrev)){return fail("Dynamic wall Y scale division traps");}
        }else{y=0;yPrev=0;}
        if(scaleZ!=0x1000){
            if(!divide(z,scaleZ,z)||!divide(zPrev,scaleZ,zPrev)){return fail("Dynamic wall Z scale division traps");}
        }else{z=sra(z,12);zPrev=sra(zPrev,12);}
        const std::int32_t dX=sub(x,xPrev),dY=sub(y,yPrev),dZ=sub(z,zPrev);
        const std::int32_t radiusSquared=mul(lo,lo);
        for(unsigned index=0;index<candidate.total;++index){
            const std::uint8_t* face=candidate.faces+std::size_t(index)*32;
            if(face[1]&filterMask){continue;}
            const std::int32_t nx=s8(face[2])*32,ny=s8(face[3])*32,nz=s8(face[4])*32;
            if(!(q.interaction_flags&0x100u)&&!(ny<2049)){continue;}
            if(nx==0&&nz==0){continue;}
            if(add(add(mul(dX,nx),mul(dY,ny)),mul(dZ,nz))>0){continue;}
            const std::int32_t d=sub(sra(add(add(mul(x,nx),mul(y,ny)),mul(z,nz)),12),s16(face[6],face[7]));
            if(d<sub(0,lo)){continue;}
            if(!(d<lo)){continue;}
            const unsigned edges=(face[0]&1u)?4u:3u;
            const std::int32_t slack=sub(0,sra(add(std::int32_t(std::uint32_t(d)<<2),d),2));
            const std::int32_t remaining=sub(radiusSquared,mul(d,d));
            unsigned passed=0;
            for(unsigned edge=0;edge<edges;++edge){
                const std::uint8_t* e=face+6*edge;
                const std::int32_t value=sub(sra(add(add(mul(s8(e[8])*32,x),mul(s8(e[9])*32,y)),mul(s8(e[10])*32,z)),12),s16(e[12],e[13]));
                if(value<0){
                    if(value<slack){break;}
                    if(remaining<mul(value,value)){break;}
                }
                ++passed;
            }
            if(passed!=edges){continue;}
            const std::int32_t yaw=sra(candidate.yaw_word,12);
            const std::int32_t sineB=sineTable[std::size_t(yaw&0xfff)];
            const std::int32_t cosineB=sineTable[std::size_t((yaw+1024)&0xfff)];
            const std::int32_t pen=sra(mul(sub(lo,d),maxScale),12);
            const std::int32_t along=sra(add(mul(nz,sineB),mul(nx,cosineB)),12);
            const std::int32_t across=sra(sub(mul(nz,cosineB),mul(nx,sineB)),12);
            acc.contact=true;acc.actor_id=candidate.actor_id;acc.face=std::int32_t(index);acc.surface=face[1];
            acc.pen=add(acc.pen,pen);acc.count=add(acc.count,1);
            acc.sum_x=add(acc.sum_x,sra(mul(along,pen),12));
            acc.sum_z=add(acc.sum_z,sra(mul(across,pen),12));
            if(q.actor_flags&0x100000u){out=acc;error.clear();return true;} // 0x4519C: the first accepted face ends the whole pass
        }
    }
    out=acc;error.clear();return true;
}
// Candidate payloads from the observed wall domain (same sources as the dynamic floor: owned level model payload + live actor state).
inline bool build_native_dynamic_wall_candidates(const CastleHubLevelRecords& level,const NpcFloorDomainPoolObservation& pool,
    const std::vector<NativeActorVmSnapshot>& states,const std::vector<std::int32_t>& ids,std::vector<NativeDynamicCandidateData>& out,std::string& error){
    const auto fail=[&](const std::string& why){error=why;return false;};
    std::vector<NativeDynamicCandidateData> next;
    for(const auto id:ids){
        const auto it=std::find_if(pool.normal_actors.begin(),pool.normal_actors.end(),[&](const auto& a){return a.actor_id==id;});
        if(it==pool.normal_actors.end()||id<0||std::size_t(id)>=states.size()){return fail("Dynamic wall candidate actor is not in the observed pool");}
        const auto& actor=*it;const auto& snapshot=states[std::size_t(id)];
        if(!snapshot.known||!actor.position_observed||!actor.scales_observed){return fail("Dynamic wall candidate state unknown");}
        for(unsigned b=4;b<8;++b){if(!snapshot.state.rotation_known[b]){return fail("Dynamic wall candidate yaw word unknown");}}
        if(actor.model_index<0||std::size_t(actor.model_index)>=level.models.size()){return fail("Dynamic wall candidate model index invalid");}
        const auto& model=level.models[std::size_t(actor.model_index)];
        const auto half=[&](unsigned off){return unsigned(model.raw_header[off])|(unsigned(model.raw_header[off+1])<<8);};
        if(model.raw_header.size()<0x68){return fail("Dynamic wall model header too short");}
        const unsigned total=half(0x5c)+half(0x5e)+half(0x60);
        if(!total){continue;}
        if(model.bound_data.size!=std::uint64_t(total)*32||model.bound_data.offset>level.dpsx.size()||level.dpsx.size()-model.bound_data.offset<model.bound_data.size){return fail("Dynamic wall model collision payload is not the counted face array");}
        const std::uint32_t facePointer=std::uint32_t(model.raw_header[0x64])|(std::uint32_t(model.raw_header[0x65])<<8)|(std::uint32_t(model.raw_header[0x66])<<16)|(std::uint32_t(model.raw_header[0x67])<<24);
        if(facePointer!=0&&facePointer!=model.bound_data.offset){return fail("Dynamic wall model face pointer differs from payload offset");}
        NativeDynamicCandidateData data;data.actor_id=id;data.position=actor.position;
        data.scale={actor.scale[0],actor.scale[1],actor.scale[2]};data.yaw_word=std::int32_t(snapshot.state.rotation_words[1]);
        data.faces=level.dpsx.data()+model.bound_data.offset;data.total=total;
        next.push_back(data);
    }
    out=std::move(next);error.clear();return true;
}
// Original 0x44068 tail after BOTH branches (static accumulator sp10, actor-model accumulator sp40). `dynamicSlot` is the live slot of
// the dynamic dominant actor (for the surface byte only the face is needed). Cross-actor attach side effects (E+0x164 & T+0xA4 and
// T+0x164 & E+0xA4: +9C bit 0x04000000 and the +0xE0 link, also on T) are not composed: the caller passes them through `attachBits`
// and a nonzero value refuses here instead of being skipped.
inline bool apply_native_wall_tail_with_dynamic(const NativeActorCameraBindProfile& source,const SourceAngleTable& angles,
    const TerrainWallContacts& contacts,const NativeDynamicWallAcc& dynamic,bool attachBits,const hp1_native::gameplay::ActorState& before,
    const NativeActorCollisionSnapshot& old,hp1_native::gameplay::ActorState& after,NativeActorCollisionSnapshot& out,std::string& error){
    if(!source.ready()||old.actor_id<0||!old.owner_token.owner||!old.owner_token.generation||(old.known_bytes>>44)||contacts.contacts.size()>4096){error="Wall tail current source/receipt owner unavailable";return false;}
    auto next=old;auto actor=before;
    const auto write=[&](unsigned at,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){next.bytes[at+b]=std::uint8_t(value>>(8*b));next.known_bytes|=std::uint64_t{1}<<(at+b);}};
    const bool staticHit=!contacts.contacts.empty()&&contacts.penetration_sum!=0;
    const bool dynamicHit=dynamic.contact&&dynamic.count!=0&&dynamic.pen!=0;
    std::int64_t sumX=0,sumZ=0,count=0;
    std::uint32_t flags=0;
    if(staticHit||dynamicHit){
        if((old.known_bytes&0xc0u)!=0xc0u){error="Wall flags source unknown";return false;}
        flags=std::uint32_t(old.bytes[6])|(std::uint32_t(old.bytes[7])<<8);
    }
    if(staticHit){
        if(contacts.dominant_contact<0||std::size_t(contacts.dominant_contact)>=contacts.contacts.size()){error="Wall dominant source unknown";return false;}
        count=std::int64_t(contacts.contacts.size());sumX+=contacts.correction_sum[0];sumZ+=contacts.correction_sum[2];
        if(!dynamicHit){write(30,1,contacts.contacts[std::size_t(contacts.dominant_contact)].surface);flags|=4u;}
    }
    if(dynamicHit){
        if(attachBits){error="Wall dynamic attach (E+0x164&T+0xA4 / T+0x164&E+0xA4) not composed";return false;}
        sumX+=dynamic.sum_x;sumZ+=dynamic.sum_z;count+=dynamic.count;
        write(30,1,dynamic.surface);flags|=8u;
    }
    if(staticHit||dynamicHit){
        // 0x44108: +6|=4 and the static surface only while the dynamic branch did not collide; a dynamic hit sets +6|=8 and its own surface.
        write(6,2,flags);
        if(!(before.flags&0x100000u)){
            std::int32_t angle=0;
            if(!source_atan2(angles,std::int32_t(sumX),std::int32_t(sumZ),angle)){error="Wall source atan2 domain unavailable";return false;}
            write(36,2,0u-std::uint32_t(angle));
            for(unsigned axis:{0u,2u}){
                const auto total=axis==0?sumX:sumZ;
                const auto delta=std::uint32_t(std::int32_t(total)/std::int32_t(count));
                const auto value=std::uint32_t(before.position_q12[axis])+delta;std::memcpy(&actor.position_q12[axis],&value,4);
            }
        }
    }else{write(36,2,0xffffu);write(30,1,14);}
    after=actor;out=next;error.clear();return true;
}
// Post-actor camera floor (flag 0x8000 with real 0x40000): native-post-static-floor.h with the actor-model contacts merged by the 0x42CC8
// plan. As for the static contacts, the above-probe group is ignored while moving (dynamic too); rollback/response are unchanged.
inline bool plan_native_post_floor_with_dynamic(const NativeActorCameraBindProfile& source,
    const SourceAngleTable& angles,const std::array<std::int32_t,3>* previous,
    const hp1_native::gameplay::ActorState& before,const TerrainVerticalContacts& contacts,const NativeDynamicContacts& dynamic,
    const NativeActorCollisionSnapshot& old,hp1_native::gameplay::ActorState& after,
    NativeActorCollisionSnapshot& out,std::string& error){
    const bool motion=(before.flags&0x40000u)!=0;
    const bool rollback=motion&&!contacts.floor_below_probe.found&&!dynamic.below.found&&!(before.flags_a0&0x100u);
    if(rollback&&!previous){error="Post floor rollback requires actual previous X/Z";return false;}
    auto selected=contacts;auto selectedDynamic=dynamic;
    if(motion){selected.floor_above_probe.found=false;selectedDynamic.above.found=false;}
    auto planA0=before.flags_a0;
    if(motion&&!contacts.floor_below_probe.found&&!dynamic.below.found)planA0|=0x100u;
    NativeActorCollisionSnapshot collision;
    if(!plan_native_floor_contacts(source,before.flags&~0x40000u,planA0,before.position_q12,selected,selectedDynamic,old,collision,error))return false;
    auto actor=before;
    if(rollback){
        const auto signedBits=[](std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;};
        const auto dx=signedBits(std::uint32_t((*previous)[0])-std::uint32_t(before.position_q12[0]));
        const auto dz=signedBits(std::uint32_t((*previous)[2])-std::uint32_t(before.position_q12[2]));
        std::int32_t angle=0;
        if(!source_atan2(angles,dx,dz,angle)){error="Post floor rollback source angle unavailable";return false;}
        const auto write=[&](unsigned at,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){collision.bytes[at+b]=std::uint8_t(value>>(8*b));collision.known_bytes|=std::uint64_t{1}<<(at+b);}};
        if((collision.known_bytes&0xc0u)!=0xc0u){error="Post floor rollback collision flags unknown";return false;}
        auto flags=(std::uint32_t(collision.bytes[6])|(std::uint32_t(collision.bytes[7])<<8));flags=(flags&0xfffdu)|5u;
        if(collision.bytes[4]==14)flags&=0xfffcu;
        write(36,2,0u-std::uint32_t(angle));write(6,2,flags);
        actor.position_q12[0]=(*previous)[0];actor.position_q12[2]=(*previous)[2];
    }
    after=actor;out=collision;error.clear();return true;
}
}
