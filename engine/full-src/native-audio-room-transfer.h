#pragma once
#include "native-audio-room-bank.h"
#include <algorithm>
#include <cstring>

namespace hp1native {
namespace native_audio_room_detail {
// These accesses describe already-owned native audio regions. They do not
// execute instructions, synthesize unknown bytes or create an emulated RAM.
class Memory {
    NativeAudioRoomBankPlan& plan_;
    std::pair<std::size_t,std::size_t> locate(std::uint32_t address,unsigned width)const{
        for(std::size_t i=0;i<plan_.regions.size();++i){const auto& r=plan_.regions[i];
            if(address>=r.coordinate&&std::uint64_t(address)+width<=std::uint64_t(r.coordinate)+r.bytes.size())return {i,address-r.coordinate};}
        throw std::out_of_range("Room transfer access outside bound current audio owner");
    }
public:
    explicit Memory(NativeAudioRoomBankPlan& plan):plan_(plan){}
    std::uint32_t read(std::uint32_t address,unsigned width=4)const{
        const auto at=locate(address,width);const auto& r=plan_.regions.at(at.first);std::uint32_t value=0;
        for(unsigned b=0;b<width;++b){if(r.known.at(at.second+b)!=1)throw std::out_of_range("Room transfer consumed unknown source byte");
            value|=std::uint32_t(r.bytes.at(at.second+b))<<(8*b);}
        return value;
    }
    void store(std::uint32_t pc,std::uint32_t address,std::uint32_t value,unsigned width=4){
        const auto at=locate(address,width);auto& r=plan_.regions.at(at.first);
        plan_.writes.push_back({pc,address,value,width});
        for(unsigned b=0;b<width;++b){r.bytes.at(at.second+b)=std::uint8_t(value>>(8*b));r.known.at(at.second+b)=1;}
    }
    static std::int32_t signed_word(std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;}
};
inline bool call_leaf(std::uint32_t pc,std::uint32_t target,std::array<std::uint32_t,4> arguments,
    NativeAudioRoomBankPlan& plan,const NativeAudioRoomBankChildRunner& leaf,std::uint32_t& returned,std::string& error,
    bool fifth=false,std::uint32_t extra=0){
    NativeAudioRoomBankChild call;call.pc=pc;call.target=target;call.arguments=arguments;call.has_fifth_argument=fifth;call.fifth_argument=extra;
    plan.children.push_back(call);
    if(!leaf){error="Room transfer native child not composed: "+std::to_string(target);return false;}
    return leaf(call,plan,returned,error);
}
}
// Exact4A740 selector1, the branch called by4CAD8. Existing selector0 bank
// uploads remain in audio_bank_load_prefix.cpp. The file, SPU arena and queue
// calls below must join their existing owners; a leaf seam is not completion.
// Failure may change only the caller's unpublished plan, which must be discarded.
inline bool execute_native_audio_room_upload(const NativeAudioRoomBankProfile& source,const NativeAudioRoomBankChild& input,
    NativeAudioRoomBankPlan& plan,const NativeAudioRoomBankChildRunner& leaf,std::uint32_t& returned,std::string& error){
    if(!source.ready()||input.target!=0x4a740||input.arguments[1]!=1||!input.has_fifth_argument){
        error="Room upload requires source4A740 selector1 and actual fifth argument";return false;
    }
    try{
        using namespace native_audio_room_detail;Memory m(plan);
        const auto service=input.arguments[0],header=input.arguments[2],length=input.arguments[3],position=input.fifth_argument;
        const auto engine=m.read(0x78798);
        if(!engine){returned=0;error.clear();return true;}
        const auto prior=m.read(engine+0xb4);std::uint32_t result=0;
        if(prior){
            if(!call_leaf(0x4a900,0x46bbc,{{0x7879c,prior,0,0}},plan,leaf,result,error))return false;
            m.store(0x4a910,m.read(0x78798)+0xb4,0);
        }
        if(!call_leaf(0x4a91c,0x46b88,{{0x7879c,length,0,0}},plan,leaf,result,error))return false;
        const auto current_engine=m.read(0x78798),allocation=result;
        m.store(0x4a930,current_engine+0xb4,allocation);
        if(!allocation){returned=0;error.clear();return true;}
        if(!call_leaf(0x4a93c,0x47148,{{current_engine+0x148,m.read(service+0x54),m.read(service+0x4c),0}},plan,leaf,result,error))return false;
        if(Memory::signed_word(result)<=0){returned=0;error.clear();return true;}
        const auto file=result;
        m.store(0x4a94c,service+8,0);m.store(0x4a954,service,file);
        if(!call_leaf(0x4a950,0x47134,{{file,0,0,0}},plan,leaf,result,error))return false;
        const auto capacity=m.read(service+0x4c);
        m.store(0x4a95c,service+0x10,length);m.store(0x4a964,service+0x5c,result);
        m.store(0x4a968,service+0x20,0);m.store(0x4a96c,service+0x24,0);m.store(0x4a970,service+0x34,0);
        m.store(0x4a974,service+0x14,position);m.store(0x4a978,service+0x58,allocation);
        m.store(0x4a97c,service+0x38,0);m.store(0x4a980,service+0x2c,0);m.store(0x4a98c,service+0x3c,0);
        const auto first=std::min(capacity,length);
        if(!call_leaf(0x4a9a0,0x47694,{{service,m.read(service+0x14),0,first}},plan,leaf,result,error))return false;
        const auto old_position=m.read(service+0x14),old_remaining=m.read(service+0x10);
        m.store(0x4a9b4,service+0x28,first);m.store(0x4a9c0,service+0x14,old_position+first);m.store(0x4a9c4,service+0x10,old_remaining-first);
        auto count=m.read(header);m.store(0x4a9d0,header+8,0);m.store(0x4a9d8,header+4,0);
        std::uint32_t total=0;
        for(std::uint32_t i=0;i<count;++i){
            auto record=m.read(header+12)+20u*i;
            if(!(m.read(record+8,2)&0x4000)){
                const auto raw_length=m.read(record+16);
                m.store(0x4aa0c,record+16,allocation+total);
                record=m.read(header+12)+20u*i;const auto bytes=raw_length&0xfffff;
                m.store(0x4aa2c,record,(bytes>>4)*28);
                record=m.read(header+12)+20u*i;const auto adsr=m.read(record+14,2);
                total+=bytes;
                if((adsr&31)<4)m.store(0x4aa58,record+14,adsr|4,2);
                record=m.read(header+12)+20u*i;
                if(m.read(record+10,2)){
                    const auto sustain=m.read(record+12,2);
                    if(((sustain>>8)&127)<32)m.store(0x4aa94,record+12,sustain|0x2000,2);
                }
                record=m.read(header+12)+20u*i;m.store(0x4aab0,record+8,m.read(record+8,2)|0x4000,2);
            }
            count=m.read(header);
        }
        returned=header;error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
// Complete4AB98 asynchronous continuation. Busy returns -1, completion returns0.
// Copied-byte events, stream-read completions and queue drain state must come
// from the real typed leaves; none are changed here merely to finish a bank.
inline bool execute_native_audio_room_poll(const NativeAudioRoomBankProfile& source,const NativeAudioRoomBankChild& input,
    NativeAudioRoomBankPlan& plan,const NativeAudioRoomBankChildRunner& leaf,std::uint32_t& returned,std::string& error){
    if(!source.ready()||input.target!=0x4ab98){error="Room poll requires qualified4AB98 caller";return false;}
    try{
        using namespace native_audio_room_detail;Memory m(plan);const auto service=input.arguments[0];returned=UINT32_MAX;
        if(!service){error.clear();return true;}
        auto pending=m.read(service+0x24);const auto allocation=m.read(service+0x58);
        if(allocation&&Memory::signed_word(pending)>0x2000)pending=0x2000;
        std::uint32_t result=0;
        if(pending&&allocation){
            if(!call_leaf(0x4ac04,0x46e14,{{m.read(0x78798),service,m.read(service+0x54)+m.read(service+0x2c),
                allocation+m.read(service+0x38)}},plan,leaf,result,error,true,pending))return false;
            const auto offset=m.read(service+0x38),left=m.read(service+0x24);
            m.store(0x4ac18,service+0x38,offset+pending);
            const auto buffer_offset=m.read(service+0x2c);
            m.store(0x4ac24,service+0x24,left-pending);m.store(0x4ac2c,service+0x2c,buffer_offset+pending);
        }
        if(m.read(service+0x58)){
            const auto engine=m.read(0x78798);
            if(m.read(engine+0x158)!=m.read(engine+0x15c)){error.clear();return true;}
            if(m.read(service+0x20)<m.read(service+0x28)){error.clear();return true;}
            const auto remaining=m.read(service+0x10);
            m.store(0x4ac78,service+0x20,0);m.store(0x4ac80,service+0x2c,0);
            if(remaining){
                const auto next=std::min(remaining,m.read(service+0x4c));
                if(!call_leaf(0x4aca4,0x47694,{{service,m.read(service+0x14),0,next}},plan,leaf,result,error))return false;
                const auto position=m.read(service+0x14),left=m.read(service+0x10);
                m.store(0x4acb4,service+0x28,next);m.store(0x4acc0,service+0x14,position+next);m.store(0x4acc8,service+0x10,left-next);
                error.clear();return true;
            }
        }else if(Memory::signed_word(m.read(service+0x24))<Memory::signed_word(m.read(service+0x20))){error.clear();return true;}
        if(!call_leaf(0x4ace8,0x4724c,{{m.read(service),0,0,0}},plan,leaf,result,error))return false;
        returned=0;error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
// Native parent -> native selector1/poll composition. The remaining boundary
// is exclusively the existing arena/file/stream-queue implementations.
inline bool plan_native_audio_room_bank_with_transfer(const NativeAudioRoomBankProfile& source,std::uint64_t sequence,
    bool wrapper,std::uint32_t mask,const std::vector<AudioEngineRegion>& regions,
    const NativeAudioRoomBankChildRunner& native_leaf,NativeAudioRoomBankPlan& out,std::string& error){
    const auto child=[&](const NativeAudioRoomBankChild& call,NativeAudioRoomBankPlan& plan,std::uint32_t& result,std::string& why){
        if(call.target==0x4a740)return execute_native_audio_room_upload(source,call,plan,native_leaf,result,why);
        if(call.target==0x4ab98)return execute_native_audio_room_poll(source,call,plan,native_leaf,result,why);
        why="Unexpected room bank continuation";return false;
    };
    return plan_native_audio_room_bank(source,sequence,wrapper,mask,regions,child,out,error);
}
}
