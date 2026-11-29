#pragma once
#include "front_end_heap.h"
#include "audio_engine_bootstrap.h"
#include <functional>
#include <stdexcept>
#include <utility>

namespace hp1native {
class NativeAudioRoomBankProfile {
    bool ready_=false;
    friend bool prepare_native_audio_room_bank(const std::filesystem::path&,NativeAudioRoomBankProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_audio_room_bank(const std::filesystem::path& gam,NativeAudioRoomBankProfile& out,std::string& error){
    FrontEndHeapProfile original;
    if(!prepare_front_end_heap(gam,original,error))return false;
    NativeAudioRoomBankProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeAudioRoomBankStore {
    std::uint32_t pc=0,address=0,value=0;
    unsigned width=4;
};
struct NativeAudioRoomBankChild {
    std::uint32_t pc=0,target=0;
    std::array<std::uint32_t,4> arguments{};
    std::uint32_t fifth_argument=0;
    bool has_fifth_argument=false;
};
struct NativeAudioRoomBankPlan {
    // Unpublished transaction copies of the caller's current disjoint regions.
    // This kernel is not a second running authority for headers/transport/RAM.
    std::vector<AudioEngineRegion> regions;
    std::vector<NativeAudioRoomBankStore> writes;
    std::vector<NativeAudioRoomBankChild> children;
    std::uint64_t sequence=0;
    std::uint32_t requested_mask=0;
    bool returned=false,wrapper_executed=false;
};
// The child operates on this unpublished transaction. Its false return leaves
// the caller's regions and output untouched. No ready/done return is invented.
using NativeAudioRoomBankChildRunner=std::function<bool(const NativeAudioRoomBankChild&,
    NativeAudioRoomBankPlan&,std::uint32_t& returned,std::string&)>;

// Whole4C87C wrapper and4CAD8 parent control flow. The caller must bind the
// real788A0 auxiliary,78890 header3,78874 transfer record,788A8 buffer and7C6EC
// source-view word from their existing owners. Child4A740(selector1) and4AB98
// retain explicit typed continuations; their disc/upload bodies are not implied
// by a successful parent plan. No writes publish until the owning caller joins
// all changed regions and their aliases into the real audio graph.
inline bool plan_native_audio_room_bank(const NativeAudioRoomBankProfile& profile,std::uint64_t sequence,
    bool use_wrapper,std::uint32_t mask,const std::vector<AudioEngineRegion>& regions,
    const NativeAudioRoomBankChildRunner& run_child,NativeAudioRoomBankPlan& out,std::string& error){
    if(!profile.ready()||!sequence||sequence==UINT64_MAX){error="Room bank requires qualified source and epoch";return false;}
    try{
        for(std::size_t i=0;i<regions.size();++i){
            const auto& a=regions[i];
            if(a.bytes.size()!=a.known.size()||std::uint64_t(a.coordinate)+a.bytes.size()>UINT32_MAX)
                throw std::out_of_range("Room bank region bounds/mask differ");
            for(std::size_t j=0;j<i;++j){const auto& b=regions[j];
                if(!a.bytes.empty()&&!b.bytes.empty()&&a.coordinate<std::uint64_t(b.coordinate)+b.bytes.size()&&
                   b.coordinate<std::uint64_t(a.coordinate)+a.bytes.size())
                    throw std::out_of_range("Room bank regions alias; bind each existing authority once");
            }
        }
        NativeAudioRoomBankPlan next;next.regions=regions;next.sequence=sequence;next.wrapper_executed=use_wrapper;
        const auto locate=[&](std::uint32_t address)->std::pair<std::size_t,std::size_t>{
            for(std::size_t i=0;i<next.regions.size();++i){const auto& r=next.regions[i];
                if(address>=r.coordinate&&std::uint64_t(address)+4<=std::uint64_t(r.coordinate)+r.bytes.size())
                    return {i,address-r.coordinate};
            }
            throw std::out_of_range("Room bank consumed word outside current bound owner");
        };
        const auto read=[&](std::uint32_t address){
            const auto at=locate(address);const auto& r=next.regions[at.first];std::uint32_t value=0;
            for(unsigned b=0;b<4;++b){if(r.known.at(at.second+b)!=1)throw std::out_of_range("Room bank consumed unknown source word");
                value|=std::uint32_t(r.bytes.at(at.second+b))<<(8*b);}
            return value;
        };
        const auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){
            const auto at=locate(address);auto& r=next.regions[at.first];
            next.writes.push_back({pc,address,value});
            for(unsigned b=0;b<4;++b){r.bytes.at(at.second+b)=std::uint8_t(value>>(8*b));r.known.at(at.second+b)=1;}
        };
        const auto child=[&](NativeAudioRoomBankChild call,std::uint32_t& result){
            next.children.push_back(call);
            if(!run_child){error="Room bank child not composed: "+std::to_string(call.target);return false;}
            return run_child(call,next,result,error);
        };
        const auto add=[](std::uint32_t base,std::uint32_t offset){
            if(std::uint64_t(base)+offset>UINT32_MAX)throw std::out_of_range("Room bank source coordinate overflow");
            return base+offset;
        };
        if(use_wrapper)mask=1u<<(read(0x7c6ec)&31u); //4C894 SLLV, including indices>=32.
        next.requested_mask=mask;
        const auto auxiliary=read(0x788a0);
        if(auxiliary){
            const auto current_mask=read(auxiliary);
            if(current_mask==0){
                const auto header=read(0x78890),available_mask=read(add(auxiliary,4));
                if(header&&mask!=1){
                    // Original scans bits1..15 and advances the packed record
                    // cursor only for available bits. A mask may name many bits.
                    std::uint32_t cursor=12;
                    for(unsigned bit=1;bit<16;++bit){
                        const auto selected=1u<<bit;
                        if(mask&selected&available_mask){
                            const auto record=add(read(0x788a0),cursor);
                            const auto count=read(add(record,4));
                            if(count){
                                store(0x4cb68,header,count);
                                const auto table=read(record),service=read(0x78874),buffer=read(0x788a8);
                                store(0x4cb78,add(header,12),table);
                                store(0x4cb7c,add(service,0x54),buffer);
                                store(0x4cb84,add(service,0x4c),0x4000);
                                store(0x4cb8c,add(service,4),2);
                                store(0x4cb90,add(service,12),1);
                                NativeAudioRoomBankChild call;call.pc=0x4cba4;call.target=0x4a740;
                                call.arguments={{service,1,header,read(add(record,12))}};
                                call.has_fifth_argument=true;call.fifth_argument=read(add(record,8));
                                std::uint32_t returned=0;
                                if(!child(call,returned))return false;
                                if(!returned){store(0x4cbb4,header,0);store(0x4cbbc,add(header,12),0);}
                            }
                            break;
                        }
                        if(available_mask&selected)cursor+=16;
                    }
                    const auto service=read(0x78874);
                    store(0x4cbe4,add(service,0x64),mask);
                    const auto count=read(header),pointer=read(0x788a0);
                    store(0x4cc00,pointer,count?UINT32_MAX:mask);
                }
            }else if(current_mask==UINT32_MAX){
                NativeAudioRoomBankChild call;call.pc=0x4cc08;call.target=0x4ab98;call.arguments[0]=read(0x78874);
                std::uint32_t returned=0;if(!child(call,returned))return false;
                if(!returned){
                    const auto service=read(0x78874),pointer=read(0x788a0);
                    store(0x4cc28,pointer,read(add(service,0x64)));
                }
            }else if(read(read(0x788a0))!=mask){
                const auto header=read(0x78890);
                if(header){store(0x4cc54,header,0);store(0x4cc58,add(header,12),0);}
                store(0x4cc64,read(0x788a0),0);
            }
        }
        next.returned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
