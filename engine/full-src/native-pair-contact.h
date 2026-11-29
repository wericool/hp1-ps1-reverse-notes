#pragma once
#include "native-distance12c.h"
#include "native-actor-motion3d.h"
#include "native-actor-reference.h"
#include "source_angles.h"
#include "dpsx_load_prefix.h"
#include "word_arena.h"
namespace hp1native {
// r607: read-only sources of the animated 0x45600 sphere path: the current scene image (clip + frame tables) and the word arena
// (the actor's +0x118 collision table entries written by ASL 0xC4).
// bone: the 0x5396C local point of bone/group `bone` for the actor at `slot` (the same sampler as ASL 0xC5); optional.
struct NativePairSphereSources {const DpsxLoadPrefixSnapshot* scene=nullptr;const WordArenaSnapshot* arena=nullptr;
    void* bone_user=nullptr;bool (*bone)(void*,std::uint32_t slot,std::uint32_t bone,std::array<std::int32_t,3>& local,std::string& error)=nullptr;};
struct NativePairSphere {std::array<std::int32_t,3> center{};std::int32_t radius=0;};
struct NativePairPatch {std::uint32_t slot=0;unsigned offset=0,width=0;std::uint32_t value=0;};
enum class NativePairOutcome { Gated,Far,Separated,Overlap };
struct NativePairPlan {NativePairOutcome outcome=NativePairOutcome::Gated;std::vector<NativePairPatch> patches;unsigned sphere_a=0,sphere_b=0;};
using NativePairSphereProvider=bool(*)(void*,const ActorPoolBootstrapSnapshot&,std::uint32_t,unsigned,NativePairSphere&,std::string&);
inline std::int32_t pair_signed(std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;}
inline std::int32_t pair_sra(std::uint32_t bits,unsigned shift){return pair_signed((bits>>shift)|((bits&0x80000000u)?(~std::uint32_t(0)<<(32-shift)):0u));}
//457FC exact scalar/order layer. Caller authenticates current normal lifetimes;
//45600 sphere acquisition is the original separate service boundary.
inline bool plan_native_actor_pair(const ActorPoolBootstrapSnapshot& pools,std::uint32_t first,std::uint32_t second,
    const SourceAngleTable& angles,const NativeDistance12CProfile& roots,void* sphereUser,NativePairSphereProvider sphere,
    NativePairPlan& out,std::string& error){
    const auto& r=pools.normal;
    const auto valid=[&](std::uint32_t slot){return slot>=r.base&&(slot-r.base)%364==0&&std::uint64_t(slot-r.base)+364<=r.bytes.size();};
    if(!pools.known||!pools.generation||r.stride!=364||r.bytes.size()!=r.byte_known.size()||!valid(first)||!valid(second)||first==second){error="Pair normal storage unavailable";return false;}
    const auto read=[&](std::uint32_t slot,unsigned field,unsigned width,std::uint32_t& word){const auto at=std::size_t(slot-r.base)+field;if(field+width>364||!callback_bytes_known(r.bytes,r.byte_known,at,width)){error="Pair field unknown offset="+std::to_string(field);return false;}word=callback_read(r.bytes,at,width);return true;};
    NativePairPlan plan;std::uint32_t a0=0,aFlags=0,b0=0,bFlags=0;
    const auto gated=[](std::uint32_t value){return (value&0x18000u)==0x18000u||(value&0x880u)==0x880u;};
    if(!read(first,0xa0,4,a0))return false;
    if(gated(a0)){out=std::move(plan);error.clear();return true;}
    if(!read(first,0x9c,4,aFlags))return false;
    if(aFlags&4u){out=std::move(plan);error.clear();return true;}
    if(!read(second,0xa0,4,b0))return false;
    if(gated(b0)){out=std::move(plan);error.clear();return true;}
    if(!read(second,0x9c,4,bFlags))return false;
    if(bFlags&4u){out=std::move(plan);error.clear();return true;}
    std::array<std::int32_t,3> aPosition{},bPosition{};
    for(unsigned axis=0;axis<3;++axis){std::uint32_t a=0,b=0;if(!read(first,0x34+4*axis,4,a)||!read(second,0x34+4*axis,4,b))return false;aPosition[axis]=pair_signed(a);bPosition[axis]=pair_signed(b);}
    if(std::uint32_t(hp1_native::gameplay::squared_distance_q12(aPosition,bPosition))>4096u){plan.outcome=NativePairOutcome::Far;out=std::move(plan);error.clear();return true;}
    std::uint32_t extraA=0,extraB=0;
    if(!read(first,0x116,2,extraA))return false;
    if(extraA>=32||!sphere){error="Pair sphere producer/count unsupported";return false;}
    std::vector<NativePairSphere> aSpheres(extraA+1);
    for(unsigned i=0;i<aSpheres.size();++i)if(!sphere(sphereUser,pools,first,i,aSpheres[i],error))return false;
    if(!read(second,0x116,2,extraB))return false;
    if(extraB>=32){error="Pair second sphere count exceeds original workspace";return false;}
    plan.outcome=NativePairOutcome::Separated;
    for(unsigned b=0;b<=extraB;++b){
        NativePairSphere bs;if(!sphere(sphereUser,pools,second,b,bs,error))return false;
        for(int a=int(extraA);a>=0;--a){const auto& as=aSpheres[unsigned(a)];
            const auto radiusBits=std::uint32_t(as.radius)+std::uint32_t(bs.radius);
            const auto distance=hp1_native::gameplay::squared_distance_q12(as.center,bs.center);
            const auto threshold=pair_sra(std::uint32_t(std::uint64_t(radiusBits)*radiusBits),12);
            if(distance>=threshold)continue;
            plan.outcome=NativePairOutcome::Overlap;plan.sphere_a=unsigned(a);plan.sphere_b=b;
            std::uint32_t aResponse=0,bResponse=0,aCategory=0,bCategory=0;
            if(!read(first,0x168,4,aResponse)||!read(second,0xa4,4,bCategory)||!read(second,0x168,4,bResponse)||!read(first,0xa4,4,aCategory))return false;
            const bool moveA=(aResponse&bCategory)!=0,moveB=(bResponse&aCategory)!=0;
            const auto patch=[&](std::uint32_t slot,unsigned field,unsigned width,std::uint32_t value){plan.patches.push_back({slot,field,width,value});};
            const auto angle=[&](const NativePairSphere& from,const NativePairSphere& to,std::uint32_t& value){std::int32_t raw=0;if(!source_atan2(angles,pair_signed(std::uint32_t(from.center[0])-std::uint32_t(to.center[0])),pair_signed(std::uint32_t(from.center[2])-std::uint32_t(to.center[2])),raw)){error="Pair original angle unavailable";return false;}value=std::uint32_t(raw)&4095u;return true;};
            if(moveA||moveB){
                std::int32_t root=0;if(!native_sqrt_q12_word(roots,std::uint32_t(distance),root)){error="Pair original square root unavailable";return false;}
                auto amount=pair_signed(radiusBits-std::uint32_t(root));if(moveA&&moveB)amount=pair_sra(std::uint32_t(amount),1);if(amount>300)amount=300;
                std::uint32_t direction=0;
                if(moveA&&moveB&&!angle(as,bs,direction))return false;
                const auto response=[&](std::uint32_t slot,bool reverse){std::uint32_t old=0;if(!read(slot,0x130,2,old))return false;
                    const auto oldSigned=old<32768?std::int32_t(old):std::int32_t(old)-65536;
                    if(oldSigned<amount){
                        if(!(moveA&&moveB)&&!angle(reverse?bs:as,reverse?as:bs,direction))return false;
                        const auto actual=(moveA&&moveB&&reverse)?(direction+2048u)&4095u:direction;
                        patch(slot,0x130,2,std::uint32_t(amount));patch(slot,0x132,2,actual);
                    }return true;};
                if(moveA&&!response(first,false))return false;
                if(moveB&&!response(second,true))return false;
            }
            std::uint32_t notifyA=0,notifyB=0;
            if(!read(first,0x164,4,notifyA)||!read(second,0x164,4,notifyB))return false;
            if(notifyA&bCategory){patch(first,0xe0,4,second);patch(first,0x154,1,b);patch(first,0x9c,4,aFlags|0x04000000u);}
            if(notifyB&aCategory){patch(second,0xe0,4,first);patch(second,0x154,1,unsigned(a));patch(second,0x9c,4,bFlags|0x04000000u);}
            out=std::move(plan);error.clear();return true; // FIRST overlap returns the entire source routine.
        }
    }
    out=std::move(plan);error.clear();return true;
}
//45600 base sphere and unanimated fallback. Extra animated/bone producers must
//be restored from actual clip/frame resources; never synthesize their spheres.
inline bool native_pair_base_sphere(void* user,const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot,unsigned index,
    NativePairSphere& out,std::string& error){
    const auto& r=pools.normal;const auto at=std::size_t(slot-r.base);
    const auto read=[&](unsigned field,unsigned width,std::uint32_t& value){if(!callback_bytes_known(r.bytes,r.byte_known,at+field,width)){error="Pair sphere field unknown offset="+std::to_string(field);return false;}value=callback_read(r.bytes,at+field,width);return true;};
    std::uint32_t animation=0;if(index){if(!read(0x138,4,animation))return false;}
    if(index&&animation){
        // r607: 0x45624.. clip A = +138, frames = A+1C, f = frames[+13C]. A NULL f with A+20 != 0 is the 0x5396C bone path (refused);
        // a NULL f with A+20 == 0 would dereference NULL (refused). Otherwise local = s16 f[24*index + 18/20/22], center = R(+64)*local
        // + position, radius = UNSIGNED half +2 of the +118 table entry index-1 (the 0xC4 radius).
        if(!user){error="Pair animated sphere producer45600 sources unavailable";return false;}
        const auto& src=*static_cast<const NativePairSphereSources*>(user);
        if(!src.scene||!src.arena||!src.scene->known||src.scene->bytes.size()!=src.scene->known_bytes.size()||!src.arena->known||src.arena->bytes.size()!=src.arena->byte_known.size()){error="Pair animated sphere sources unknown";return false;}
        const auto sceneRead=[&](std::uint32_t address,unsigned width,std::uint32_t& value){
            if(address<src.scene->base||std::uint64_t(address-src.scene->base)+width>src.scene->bytes.size()||!callback_bytes_known(src.scene->bytes,src.scene->known_bytes,address-src.scene->base,width)){error="Pair animated sphere clip/frame bytes unavailable";return false;}
            value=callback_read(src.scene->bytes,address-src.scene->base,width);return true;};
        std::uint32_t flag=0,frames=0,frameIndex=0,total=0,frame=0,table=0,entry=0;
        if(!sceneRead(animation+0x20,4,flag)||!sceneRead(animation+0x1c,4,frames)||!sceneRead(animation+8,4,total)||!read(0x13c,4,frameIndex))return false;
        if(frameIndex>=total){error="Pair animated sphere frame index outside the clip";return false;}
        if(!read(0x118,4,table))return false;
        const auto entryAt=std::uint64_t(table)+4ull*(index-1);
        if(entryAt<src.arena->base||entryAt-src.arena->base+4>src.arena->bytes.size()||!callback_bytes_known(src.arena->bytes,src.arena->byte_known,std::size_t(entryAt-src.arena->base),4)){error="Pair animated sphere collision table entry unavailable";return false;}
        entry=callback_read(src.arena->bytes,std::size_t(entryAt-src.arena->base),4);
        if(!sceneRead(frames+4*frameIndex,4,frame))return false;
        std::array<std::int32_t,3> local{};
        if(!frame){
            if(!flag){error="Pair animated sphere NULL frame table";return false;}
            // 0x45664: bone = byte 0 of the same table entry, local = 0x5396C(actor, bone).
            if(!src.bone){error="Pair animated sphere bone producer 0x5396C unavailable";return false;}
            if(!src.bone(src.bone_user,slot,entry&0xffu,local,error)){error="Pair animated sphere 0x5396C: "+error;return false;}
        }else for(unsigned i=0;i<3;++i){std::uint32_t word=0;if(!sceneRead(frame+24*index+18+2*i,2,word))return false;local[i]=word<=32767?std::int32_t(word):std::int32_t(word)-65536;}
        std::array<std::int16_t,9> matrix{};
        for(unsigned i=0;i<9;++i){std::uint32_t word=0;if(!read(0x64+2*i,2,word))return false;matrix[i]=std::int16_t(word<=32767?std::int32_t(word):std::int32_t(word)-65536);}
        auto center=native_apply_matrix_lv(matrix,local);
        for(unsigned i=0;i<3;++i){std::uint32_t word=0;if(!read(0x34+4*i,4,word))return false;center[i]=pair_signed(std::uint32_t(center[i])+word);}
        out.center=center;out.radius=std::int32_t(entry>>16);error.clear();return true;
    }
    std::array<std::int16_t,9> matrix{};std::array<std::int32_t,3> local{};
    for(unsigned i=0;i<9;++i){std::uint32_t word=0;if(!read(0x64+2*i,2,word))return false;matrix[i]=std::int16_t(word<=32767?std::int32_t(word):std::int32_t(word)-65536);}
    for(unsigned i=0;i<3;++i){std::uint32_t word=0;if(!read(0x11c+2*i,2,word))return false;local[i]=word<=32767?std::int32_t(word):std::int32_t(word)-65536;}
    auto center=native_apply_matrix_lv(matrix,local);
    for(unsigned i=0;i<3;++i){std::uint32_t word=0;if(!read(0x34+4*i,4,word))return false;center[i]=pair_signed(std::uint32_t(center[i])+word);}
    std::uint32_t radius=0;if(!read(0x122,2,radius))return false;
    out.center=center;out.radius=radius<=32767?std::int32_t(radius):std::int32_t(radius)-65536;error.clear();return true;
}
}
