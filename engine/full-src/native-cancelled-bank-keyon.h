#pragma once
#include "audio_resource_manager.h"
namespace hp1native {
struct NativeCancelledBankKeyon {
    std::uint32_t physical=0,logical=0,index=0;
};
// A freshly allocated physical voice was started and stopped before47D78.
// Absence of a host voice alone is not authority: require the original stores.
inline bool qualify_cancelled_bank_keyon(const AudioEngineRegion& before_engine,
    const AudioEngineRegion& before_pool,const AudioEngineRegion& engine,const AudioEngineRegion& pool,
    const std::vector<AudioResourceManagerWrite>& writes,std::size_t first,unsigned index,
    NativeCancelledBankKeyon& out){
    if(index>=24||first>writes.size()||before_engine.coordinate!=engine.coordinate||before_pool.coordinate!=pool.coordinate)return false;
    const auto read=[](const AudioEngineRegion& r,unsigned address,std::uint32_t& value){
        if(address<r.coordinate||std::uint64_t(address-r.coordinate)+4>r.bytes.size()||r.known.size()!=r.bytes.size())return false;
        value=0;for(unsigned j=0;j<4;++j){const auto at=address-r.coordinate+j;if(!r.known[at])return false;value|=std::uint32_t(r.bytes[at])<<(8*j);}return true;
    };
    const auto physical=pool.coordinate+index*84,base=engine.coordinate,mask=1u<<index;
    std::uint32_t previous_active=0,active=0,keyon=0,keyoff=0,state=0,logical=0;
    if(!read(before_engine,base+0x20,previous_active)||
       !read(engine,base+0x20,active)||!read(engine,base+0x24,keyon)||!read(engine,base+0x28,keyoff)||
       !read(pool,physical+0x10,state)||!read(pool,physical+8,logical)||!logical||
       (previous_active&mask)||!(active&mask)||(keyon&mask)||!(keyoff&mask)||state!=1)return false;
    //47F28 acquires from engine+8 and OVERWRITES the physical state at
    //47FB0. An untouched free slot's old state may be unknown; the source
    //never reads it. Prove real prior free-list ownership instead of zero.
    std::uint32_t head=0,previous=base+8;std::array<bool,24> seen{};bool free=false;
    if(!read(before_engine,base+8,head))return false;
    while(head){
        if(head<before_pool.coordinate||(head-before_pool.coordinate)%84||(head-before_pool.coordinate)/84>=24)return false;
        const auto slot=(head-before_pool.coordinate)/84;std::uint32_t backlink=0;
        if(seen[slot]||!read(before_pool,head+4,backlink)||backlink!=previous)return false;
        seen[slot]=true;if(head==physical){free=true;break;}
        previous=head;if(!read(before_pool,head,head))return false;
    }
    if(!free)return false;
    unsigned step=0;
    for(std::size_t n=first;n<writes.size();++n){const auto& w=writes[n];if(w.width!=4)continue;
        if(step==0&&w.source_address==0x47FA4&&w.coordinate==physical+8&&w.value==logical)++step;
        else if(step==1&&w.source_address==0x47FB0&&w.coordinate==physical+0x10&&w.value==0xFFFFFFFFu)++step;
        else if(step==2&&w.source_address==0x48094&&w.coordinate==physical+0x10&&w.value==1)++step;
        else if(step==3&&w.source_address==0x480C4&&w.coordinate==base+0x24&&(w.value&mask))++step;
        else if(step==4&&w.source_address==0x480F8&&w.coordinate==base+0x24&&!(w.value&mask))++step;
        else if(step==5&&w.source_address==0x48108&&w.coordinate==base+0x28&&(w.value&mask))++step;
        else if(step>=3&&((w.coordinate==physical+8)||(w.coordinate==physical+0x10)))return false;
        //480C4/480F8 update a SHARED bitset. Another slot's start/stop
        //preserves this bit; it is not another start of this physical owner.
        //Require it to remain set until OUR480F8, then remain cleared.
        else if(step>=4&&w.coordinate==base+0x24&&bool(w.value&mask)!=(step==4))return false;
        else if(step>=6&&w.coordinate==base+0x28&&!(w.value&mask))return false;
    }
    if(step!=6)return false;
    out={physical,logical,index};return true;
}
}
