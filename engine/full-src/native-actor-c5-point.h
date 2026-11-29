#pragma once
#include "native-actor-camera-bind.h"
#include "native-actor-motion3d.h"
#include "actor-frame-callback-leaves.h"
#include "actor_animation_context.h"
#include "dpsx_load_prefix.h"
#include "level_records.h"
#include "native-actor-animation-context.h"
#include <iostream>
#include <cstring>
#include "native-c5-supplemental.h"
namespace hp1native {
struct NativeC5PointPlan {SourceActorMatrix matrix;std::array<std::uint32_t,3> point{};bool padding_written=false;std::uint16_t padding=0;};
// r607: 34554..3463C actor matrix scale. The test is (sx|sy|sz)==4096 (an OR, not three equalities). Otherwise column c of the
// 13E0C rotation becomes IR = clamp16(floor(M[r][c]*s_c/4096)) via MVMVA sf=1 with IR=(s,0,0)/(0,s,0)/(0,0,s); the last SWC2 of IR3
// also writes its sign-extension into the matrix padding halfword (actor+0x76). Oracle: r607-c5-scale-check.
inline bool native_scale_actor_matrix(std::uint32_t scaleXY,std::uint16_t scaleZ,std::array<std::int16_t,9>& rotation,std::uint16_t& padding){
    const std::uint32_t sx=scaleXY&0xffffu,sy=scaleXY>>16;
    if((sx|sy|std::uint32_t(scaleZ))==4096u)return false;
    const std::int32_t scale[3]{std::int16_t(sx),std::int16_t(sy),std::int16_t(scaleZ)};
    std::int32_t last=0;
    for(unsigned column=0;column<3;++column)for(unsigned row=0;row<3;++row){
        const auto product=std::int64_t(rotation[3*row+column])*scale[column];
        auto value=product>=0?product/4096:-((-product+4095)/4096);
        value=std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,value));
        rotation[3*row+column]=std::int16_t(value);if(column==2&&row==2)last=std::int32_t(value);
    }
    padding=last<0?0xffffu:0u;return true;
}
//Field81/82/83 at3D14C/3D15C/3D16C read the point produced by C5.
inline bool read_native_actor_c5_point(const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>& known,
    std::size_t actor,std::int32_t selector,std::int32_t& out){
    if(selector<81||selector>83||actor>bytes.size()||364>bytes.size()-actor)return false;
    const auto at=actor+0x124+4*unsigned(selector-81);
    if(!callback_bytes_known(bytes,known,at,4))return false;
    const auto value=callback_read(bytes,at,4);std::memcpy(&out,&value,4);return true;
}
//394B4 compressed-key lane with source5396C supplemental translations. No clock update, render mesh or
//invented pose cache. Profile already fingerprints the ENTIRE original GAM.
inline bool plan_native_actor_c5_point(const NativeActorCameraBindProfile& profile,const PlayerPoseTables& tables,
    const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,
    const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>& known,std::size_t actor,
    const hp1_native::gameplay::ActorState& pending,const OwnedActorAnimationContext* context,bool knownAbsent,
    std::uint32_t rawGroup,NativeC5PointPlan& out,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!scene.known||!same_native_scene_image(scene.original_bytes,level.dpsx)||bytes.size()!=known.size()||actor>bytes.size()||364>bytes.size()-actor)return refuse("C5 current qualified scene/actor extent unavailable");
    if(context){
        if(context->allocation!=ActorAnimationContextAllocation::OwnedPresent)return refuse("C5 current context allocation unavailable");
    }else if(!knownAbsent)return refuse("C5 context absence not observed");
    if(!callback_bytes_known(bytes,known,actor+0x138,8)||!callback_bytes_known(bytes,known,actor+0xd0,6))return refuse("C5 base/frame/scales unknown");
    for(auto value:pending.rotation_known)if(value!=1)return refuse("C5 pending rotation unknown");
    const auto raw=callback_read(bytes,actor+0x138,4),frame=callback_read(bytes,actor+0x13c,4),group=rawGroup>>12;
    if(raw<scene.base)return refuse("C5 base animation is not a current scene resource");
    const auto offset=raw-scene.base;
    std::array<std::int32_t,3> local{};
    // r607 item 218: 0x394B4 selects the lane: clip+0x20 (stored key count) != 0 AND frames(clip+0x1C)[frame] == 0 -> 0x5396C
    // (compressed keys, supplemental translations); otherwise (3951C) the cached frame entry: point = signed halfwords at
    // entry + group*24 + 18 / 20 / 22 (no layer blending; the same 24-byte entry layout as the item 30 pair-sphere frame path).
    {
        std::uint32_t count=0,table=0,entry=0;
        if(!native_c5_source_read(scene,std::uint64_t(raw)+0x20,4,count)||!native_c5_source_read(scene,std::uint64_t(raw)+0x1c,4,table)||
           !native_c5_source_read(scene,std::uint64_t(table)+4ull*frame,4,entry))return refuse("C5 clip key count / frame table entry unknown");
        if(!count||entry){
            if(!entry)return refuse("C5 frame-table lane with a NULL frame entry");
            for(unsigned axis=0;axis<3;++axis){std::uint32_t half=0;
                if(!native_c5_source_read(scene,std::uint64_t(entry)+std::uint64_t(group)*24+18+2*axis,2,half))return refuse("C5 frame-table point unknown");
                local[axis]=native_c5_signed_half(half);}
        }else if(!sample_native_c5_compressed(scene,level,offset,frame,group,context,local,error))return false;
    }
    LevelSourcePose pose;pose.position=pending.position_q12;
    for(unsigned axis=0;axis<3;++axis)pose.rotation[axis]=std::uint16_t(pending.rotation_words[axis]>>12);
    NativeC5PointPlan next;if(!prepare_player_world_matrix(pose,tables,next.matrix,error))return false;
    next.padding_written=native_scale_actor_matrix(callback_read(bytes,actor+0xd0,4),std::uint16_t(callback_read(bytes,actor+0xd4,2)),next.matrix.rotation,next.padding);
    //Bounded source oracle qualifies no-MAC-overflow; do not generalize silently.
    for(unsigned row=0;row<3;++row){std::int64_t highSum=0,lowSum=0;
        for(unsigned column=0;column<3;++column){const auto value=std::int64_t(local[column]);const auto high=value>=0?value/32768:-((-value)/32768);const auto low=value-high*32768;highSum+=next.matrix.rotation[3*row+column]*high;lowSum+=next.matrix.rotation[3*row+column]*low;}
        if(highSum<INT32_MIN||highSum>INT32_MAX||lowSum<INT32_MIN||lowSum>INT32_MAX)return refuse("C5 ApplyMatrixLV MAC overflow outside recovered domain");
    }
    const auto transformed=native_apply_matrix_lv(next.matrix.rotation,local);
    for(unsigned axis=0;axis<3;++axis)next.point[axis]=std::uint32_t(pose.position[axis])+std::uint32_t(transformed[axis]);
    out=next;error.clear();return true;
}
struct QuantumActorPointC5 {
    const NativeActorCameraBindProfile* profile;const PlayerPoseTables* tables;
    const DpsxLoadPrefixSnapshot* scene;const CastleHubLevelRecords* level;
    const NativeLocalReferenceWorld* world;OwnedActorPoolBootstrap* pools;
    const NativeActorAnimationContextBank* contexts;std::uint32_t runtime,slot;
    unsigned applied=0;std::string refusal;
    static bool apply(void* user,const hp1_native::gameplay::ActorState& pending,std::uint32_t group)noexcept try {
        if(!user)return false;
        auto& self=*static_cast<QuantumActorPointC5*>(user);NativeActorReferenceLease lease;
        if(!self.profile||!self.tables||!self.scene||!self.level||!self.world||!self.pools||!self.contexts||self.world->pools!=self.pools||
           !lease_native_actor_reference(*self.world,self.slot,lease)||lease.owner!=self.runtime){self.refusal="C5 current actor/world lease unavailable";return false;}
        const auto& current=self.pools->snapshot();const auto at=std::size_t(self.slot-current.normal.base);
        const bool absent=native_context_pointer_matches(current,self.slot,false);OwnedActorAnimationContext observed;const OwnedActorAnimationContext* context=nullptr;
        if(!absent){if(!snapshot_native_actor_animation_context(*self.world,*self.contexts,self.runtime,self.slot,observed,self.refusal))return false;context=&observed;}
        NativeC5PointPlan plan;
        if(!plan_native_actor_c5_point(*self.profile,*self.tables,*self.scene,*self.level,current.normal.bytes,current.normal.byte_known,at,pending,context,absent,group,plan,self.refusal))return false;
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        const auto put=[&](unsigned field,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){region.bytes[at+field+b]=std::uint8_t(value>>(8*b));region.byte_known[at+field+b]=1;}};
        for(unsigned i=0;i<9;++i)put(0x64+2*i,2,std::uint16_t(plan.matrix.rotation[i]));
        if(plan.padding_written)put(0x76,2,plan.padding);
        for(unsigned i=0;i<3;++i){put(0x78+4*i,4,std::uint32_t(plan.matrix.translation[i]));put(0x124+4*i,4,plan.point[i]);}
        ++self.applied;
        std::cout<<"ACTOR_C5_POINT staged=1 record="<<self.runtime<<" group="<<(group>>12)<<" x="<<plan.point[0]<<" y="<<plan.point[1]<<" z="<<plan.point[2]<<"\n";
        return true;
    }catch(...){return false;}
};
}
