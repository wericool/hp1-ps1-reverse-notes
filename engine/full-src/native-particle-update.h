#pragma once
#include "particle_boot.h"
#include <new>
#include <utility>
namespace hp1native {
struct NativeParticleUpdateReceipt {unsigned visited=0,unlinked=0,draws=0;};
// Original4F8FC scalar particle update; no guest CPU in runtime. Input snapshot
// and published outputs are unchanged on refusal. Draw/owner callbacks belong
// to the caller's PRIVATE candidate world/process: a late refusal must discard
// that candidate, including consumed RNG draws. Do not pass a live RNG owner.
template<class OwnerWord,class Draw>
inline bool project_native_particle_update(const ParticleBootSnapshot& pool,std::uint32_t categoryMask,
    const OwnerWord& ownerRead,const Draw& drawCall,ParticleBootSnapshot& out,
    NativeParticleUpdateReceipt& receipt,std::string& error){
    try{
    const auto fail=[&](const char* text){error=text;return false;};
    if(!pool.known||!pool.generation||std::uint64_t(pool.allocation_base)+pool.records.size()*68!=pool.heap_frontier)
        return fail("Particle4F8FC pool identity/category mask owner unavailable");
    auto next=pool;bool ok=true;unsigned draws=0,unlinked=0,visited=0;
    std::vector<bool> seen(pool.records.size(),false);
    const auto index=[&](std::uint32_t address)->int{
        if(address<pool.allocation_base||(address-pool.allocation_base)%68)return -1;
        const auto i=(address-pool.allocation_base)/68;return i<pool.records.size()?int(i):-1;};
    const auto get=[&](ParticleLiveRecord& r,unsigned at,unsigned width)->std::uint32_t{
        std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(!r.known.test(at+b)){ok=false;return 0;}value|=std::uint32_t(r.bytes[at+b])<<(8*b);}return value;};
    const auto put=[&](ParticleLiveRecord& r,unsigned at,unsigned width,std::uint32_t value){
        for(unsigned b=0;b<width;++b){r.bytes[at+b]=std::uint8_t(value>>(8*b));r.known.set(at+b);}};
    const auto sext8=[](std::uint32_t v){return std::int32_t(std::int8_t(v&0xffu));};
    const auto sext16=[](std::uint32_t v){return std::int32_t(std::int16_t(v&0xffffu));};
    const auto draw=[&](std::uint32_t& value){++draws;return drawCall(value);};
    auto cursor=pool.active_head;
    while(cursor&&ok){
        const auto at=index(cursor);
        if(at<0||seen[std::size_t(at)])return fail("Particle4F8FC active chain outside owned allocation or cyclic");
        seen[std::size_t(at)]=true;++visited;
        auto& p=next.records[std::size_t(at)];
        if(get(p,0x37,1)==0&&ok){
            const auto following=get(p,0,4),previous=get(p,4,4);if(!ok)break;
            if((following&&index(following)<0)||(previous&&index(previous)<0))return fail("Particle4F8FC link outside owned allocation");
            if(following)put(next.records[std::size_t(index(following))],4,4,previous);
            if(previous)put(next.records[std::size_t(index(previous))],0,4,following);else next.active_head=following;
            put(p,4,4,0);put(p,0,4,next.free_head);next.free_head=cursor;++unlinked;cursor=following;continue;
        }
        const auto owner=get(p,8,4);std::uint32_t category=0;
        if(!ok)break;
        if(owner&&categoryMask){
            if(!ownerRead(owner,0xa4,category))return fail("Particle4F8FC owner category byte unknown/outside actor pools");
            if((categoryMask&category)==0&&category!=0){cursor=get(p,0,4);continue;}
        }
        const auto life=get(p,0x37,1);if(life!=255)put(p,0x37,1,life-1u);
        const auto flags=get(p,0x14,4);if(!ok)break;
        if(owner&&(flags&0x40000u)){
            for(unsigned word=0;word<4;++word){std::uint32_t value=0;
                if(!ownerRead(owner,0x34+4*word,value))return fail("Particle4F8FC owner pose bytes unknown/outside actor pools");
                put(p,0x18+4*word,4,value);}
        }else{
            if(flags&0x10000000u){
                put(p,0x18,4,get(p,0x18,4)+std::uint32_t(sext16(get(p,0x28,2))));put(p,0x1c,4,get(p,0x1c,4)+std::uint32_t(sext16(get(p,0x2a,2))));
                put(p,0x20,4,get(p,0x20,4)+std::uint32_t(sext16(get(p,0x2c,2))));
            }
            if(flags&0x8000000u){
                const auto a=sext8(get(p,0x2e,1)),b=sext8(get(p,0x2f,1)),c=sext8(get(p,0x30,1));
                put(p,0x28,2,(get(p,0x28,2)+std::uint32_t(a))&0xffffu);put(p,0x2a,2,(get(p,0x2a,2)+std::uint32_t(b))&0xffffu);put(p,0x2c,2,(get(p,0x2c,2)+std::uint32_t(c))&0xffffu);
            }
            const auto spread=std::int32_t(get(p,0x24,4));
            if(!ok)break;
            if(spread){
                const auto modulus=std::int32_t(std::uint32_t(spread)<<1);std::uint32_t r1=0,r2=0;
                if(!modulus)return fail("Particle4F8FC original BREAK: zero random modulus");
                if(!draw(r1))return fail("Particle4F8FC process random refused");
                put(p,0x18,4,get(p,0x18,4)+(std::uint32_t(std::int32_t(r1)%modulus)-std::uint32_t(spread)));
                if(!draw(r2))return fail("Particle4F8FC process random refused");
                put(p,0x20,4,get(p,0x20,4)+(std::uint32_t(std::int32_t(r2)%modulus)-std::uint32_t(spread)));
            }
        }
        if(sext16(get(p,0x3a,2))!=0){
            put(p,0x38,2,(get(p,0x38,2)+get(p,0x3a,2))&0xffffu);
            if(!(-sext16(get(p,0x3a,2))<std::int32_t(get(p,0x38,2))))put(p,0x37,1,0);
        }
        put(p,0x3c,2,(get(p,0x3c,2)+get(p,0x3e,2))&0xfffu);
        put(p,0x41,1,(get(p,0x41,1)+1u)&0xffu);
        if(!(get(p,0x41,1)<(flags&7u)))put(p,0x41,1,0);
        if(get(p,0x40,1)){put(p,0x40,1,get(p,0x40,1)-1u);}
        else if(flags&0x4000000u){
            const std::int32_t delta[3]={sext8(get(p,0x34,1)),sext8(get(p,0x35,1)),sext8(get(p,0x36,1))};
            std::int32_t sum[3];bool stay=false;
            for(unsigned c=0;c<3;++c){
                sum[c]=std::int32_t(get(p,0x31+c,1))+delta[c];const auto s=sext16(std::uint32_t(sum[c]));
                put(p,0x31+c,1,s>0?(s<255?std::uint32_t(sum[c]):255u):0u);
            }
            for(unsigned c=0;c<3;++c)if(-delta[c]<sext16(std::uint32_t(sum[c])))stay=true;
            if(!stay)put(p,0x37,1,0);
        }
        if(!ok)break;
        cursor=get(p,0,4);
    }
    if(!ok)return fail("Particle4F8FC consumed record byte unknown");
    out=std::move(next);receipt={visited,unlinked,draws};error.clear();return true;
    }catch(const std::bad_alloc&){error="Particle4F8FC private allocation refused";return false;}
}
}
