#include "crt_save_data.h"
#include "front_end_heap.h"
#include <fstream>
#include <iterator>
namespace hp1native {
bool prepare_crt_save_data(const std::filesystem::path& gam,CrtSaveDataProfile& out,std::string& error){
    error.clear();FrontEndHeapProfile source;
    if(!prepare_front_end_heap(gam,source,error))return false;
    try{
        std::ifstream file(gam,std::ios::binary);
        if(!file){error="CRT save data source unavailable";return false;}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
        auto word=[&](std::size_t offset){return std::uint32_t(bytes.at(offset))|
            std::uint32_t(bytes.at(offset+1))<<8|std::uint32_t(bytes.at(offset+2))<<16|
            std::uint32_t(bytes.at(offset+3))<<24;};
        constexpr std::array<std::uint32_t,9> expected{{0x3c020008,0x24428ad4,0x3c030009,
            0x24638744,0xac400000,0x24420004,0x0043082b,0x1420fffc,0x00000000}};
        if(word(0x10)!=0x5b2d0){error="CRT save data entry differs";return false;}
        for(unsigned i=0;i<expected.size();++i)if(word(0x5b2d0-0xf800+4*i)!=expected[i]){
            error="CRT save data clear instructions differ";return false;
        }
        auto addiu=[](std::uint32_t base,std::uint32_t immediate){
            const auto value=immediate&0xffffu;
            return base+std::uint32_t(value<0x8000u?std::int32_t(value):std::int32_t(value)-65536);
        };
        CrtSaveDataProfile next;
        next.begin_=addiu(0x80000,expected[1]);next.end_=addiu(0x90000,expected[3]);
        if(next.begin_!=0x78ad4||next.end_!=0x88744||((next.end_-next.begin_)&3)){
            error="CRT save data signed bounds differ";return false;
        }
        next.ready_=true;out=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool initialize_crt_save_data(const CrtSaveDataProfile& profile,const CrtSaveDataCall& call,
    OwnedCrtSaveData& out,std::string& error){
    error.clear();
    if(!profile.ready_||!call.generation||!call.sequence||out.state_.known){
        error="CRT save data native initialization/source/generation/order unavailable";return false;
    }
    auto covered=[&](std::uint32_t address,std::uint32_t length){
        return address>=profile.begin_&&std::uint64_t(address)+length<=profile.end_;
    };
    if(!covered(0x813a0,3*0x580)||!covered(0x82420,2*0x580)||
       !covered(0x7ba68,4)||!covered(0x78adc,4)){
        error="CRT save data owned fields outside original clear";return false;
    }
    CrtSaveDataSnapshot next;
    // These assignments ARE the native producer, not invented observation of
    // an uninitialized preimage. The source always overwrites the owned regions.
    for(unsigned i=0;i<3;++i){next.slots.bytes[i].fill(0);next.slots.known[i].set();}
    next.progress.primary.fill(0);next.progress.backup.fill(0);
    next.progress.primary_known.set();next.progress.backup_known.set();
    next.progress.dirty_7ba68=0;next.progress.dirty_known=true;
    next.raw_78adc=0;next.raw_78adc_known=true;
    //789B8 is before the clear. Its zero-valued storage is not a known CRT write.
    next.progress.raw_known=false;next.progress.observed=false;next.progress.row_known=false;
    next.progress.generation=next.slots.generation=next.generation=call.generation;
    next.progress.last_sequence=next.slots.last_sequence=next.last_sequence=call.sequence;
    next.source_clear_begin=profile.begin_;next.source_clear_end=profile.end_;
    next.owned_bytes_cleared=5*0x580+8;next.known=true;
    out.state_=next;return true;
}
}
