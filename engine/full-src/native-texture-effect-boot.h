#pragma once
#include "front_end_heap.h"
#include <array>
#include <vector>
#include <stdexcept>
namespace hp1native {
class NativeTextureEffectBootProfile {
    bool ready_=false;
    friend bool prepare_native_texture_effect_boot(const std::filesystem::path&,NativeTextureEffectBootProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_texture_effect_boot(const std::filesystem::path& gam,NativeTextureEffectBootProfile& out,std::string& error){
    FrontEndHeapProfile original;if(!prepare_front_end_heap(gam,original,error))return false;
    NativeTextureEffectBootProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeTextureEffectBootReceipt {
    bool returned=false;
    std::uint64_t sequence=0;
    std::uint32_t records=0,first=0,end=0,relocation_before=0,relocation_after=0;
    struct Store {std::uint32_t pc=0,address=0,value=0,width=0;};
    std::vector<Store> writes;
    std::vector<std::uint8_t> diagnostics;
};
// Whole231CC against the actual TPSX payload and its1812C descriptor table.
// European source23290/23358/233A0 read7D368, not the US7D34C address.
// All modifications are staged, preserving the caller on bounded-data refusal.
inline bool plan_native_texture_effect_boot(const NativeTextureEffectBootProfile& source,std::uint64_t sequence,
    std::uint32_t base,std::uint32_t auxiliary,std::uint32_t auxiliary_bytes,std::uint32_t count,
    std::uint32_t descriptors,std::uint32_t descriptor_count,bool relocation_known,std::uint32_t relocation,
    const std::vector<std::uint8_t>& before,std::vector<std::uint8_t>& out,NativeTextureEffectBootReceipt& receipt,std::string& error){
    if(!source.ready()||!sequence||sequence==UINT64_MAX||!base||std::uint64_t(base)+before.size()>UINT32_MAX||
       auxiliary>before.size()||auxiliary_bytes>before.size()-auxiliary||count>auxiliary_bytes/4){
        error="Texture effect boot requires source, owned payload/auxiliary records and epoch";return false;
    }
    try{
        auto bytes=before;NativeTextureEffectBootReceipt next;next.sequence=sequence;next.records=count;
        next.first=base+auxiliary;next.relocation_before=relocation;std::size_t cursor=auxiliary,limit=std::size_t(auxiliary)+auxiliary_bytes;
        const auto need=[&](std::size_t at,std::size_t size){if(at>bytes.size()||size>bytes.size()-at)throw std::out_of_range("Effect source read/write outside owned TPSX");};
        const auto read=[&](std::size_t at,unsigned width){need(at,width);std::uint32_t value=0;for(unsigned b=0;b<width;++b)value|=std::uint32_t(bytes[at+b])<<(8*b);return value;};
        const auto store=[&](std::uint32_t pc,std::size_t at,std::uint32_t value,unsigned width){need(at,width);next.writes.push_back({pc,base+std::uint32_t(at),value,width});for(unsigned b=0;b<width;++b)bytes[at+b]=std::uint8_t(value>>(8*b));};
        const auto descriptor=[&](std::uint32_t index){if(index>=descriptor_count)throw std::out_of_range("Effect descriptor index outside actual1812C table");const auto at=std::size_t(descriptors)+std::size_t(index)*12;need(at,12);return at;};
        for(std::uint32_t n=0;n<count;++n){
            if(cursor>limit||4>limit-cursor)throw std::out_of_range("Effect record outside owned auxiliary extent");
            const auto kind=read(cursor+2,1);std::size_t length=4;
            if(kind==1||kind==2)length=8;
            else if(kind==7)length=12+2*read(cursor+10,1);
            else if(kind==9)length=524;
            else if(kind==6||kind==8||kind==10||kind==11){
                if(!relocation_known)throw std::runtime_error("Effect branch consumed unknown77B08 relocation flag");
                if(kind==6){if(relocation)store(0x23324,cursor+20,base+std::uint32_t(cursor)+24,4);length=24+8*read(cursor+5,1);}
                else if(kind==8){
                    if(relocation){
                        const auto d=descriptor(read(cursor,2));store(0x23360,cursor+24,base+std::uint32_t(cursor)+28,4);
                        store(0x23380,cursor+28,read(d+6,2),2);store(0x233b4,cursor+10,read(d+2,2),2);
                        store(0x233c0,cursor+12,read(d+10,2),2);store(0x233cc,cursor+14,read(d+8,2),2);
                        store(0x233d8,cursor+16,read(d+4,2),2);store(0x233e4,cursor+18,read(d,2),2);
                    }
                    const auto entries=read(cursor+5,1);length=28+2*entries+((entries&1)?2:0);
                }else{
                    const auto entries=read(cursor+8,1);
                    if(relocation){
                        store(0x2326c,cursor+12,base+std::uint32_t(cursor)+16,4);
                        for(unsigned entry=0;entry<entries;++entry){
                            const auto at=cursor+16+8*entry,d=descriptor(read(at,2));
                            store(0x232a4,at,read(d+6,2),2);store(0x232b4,at+2,read(d+2,2),2);
                            store(0x232c4,at+6,read(d+8,1),1);store(0x232d4,at+7,read(d+5,1),1);store(0x232e4,at+4,read(d+10,2),2);
                        }
                    }
                    length=16+8*entries;
                }
            }else next.diagnostics.push_back(std::uint8_t(kind)); // original5B508 diagnostic, then advance4
            if(length>limit-cursor)throw std::out_of_range("Effect record body exceeds owned auxiliary extent");
            cursor+=length;
        }
        next.end=base+std::uint32_t(cursor);next.relocation_after=0;next.writes.push_back({0x23440,0x77b08,0,4});next.returned=true;
        out=std::move(bytes);receipt=std::move(next);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
