#pragma once
#include "native-texture-effect-boot.h"
namespace hp1native {
struct NativeTextureEffectStepReceipt {
    static constexpr std::uint32_t source_entry=0x2344c;
    bool known=false,executed=false;
    std::uint64_t sequence=0,ordinal=0,total_steps=0;
    std::uint32_t records=0,first=0,end=0,changed_descriptors=0;
    std::vector<NativeTextureEffectBootReceipt::Store> writes;
};
struct NativeTextureEffectStepPlan {
    std::vector<std::uint8_t> bytes;
    std::vector<std::array<std::uint8_t,12>> descriptors;
    NativeTextureEffectStepReceipt receipt;
};
// Original2344C retail record paths:1/2 scroll and8 frame/ping-pong animation.
// These cover every record in the59 scene assets. Other source record paths
// refuse explicitly until their own drawing/colour callees are composed.
inline bool plan_native_texture_effect_step(const NativeTextureEffectBootProfile& source,std::uint64_t sequence,
    std::uint32_t base,std::uint32_t auxiliary,std::uint32_t auxiliary_bytes,std::uint32_t count,std::uint32_t descriptor_offset,
    const std::vector<std::uint8_t>& bytes,const std::vector<std::array<std::uint8_t,12>>& descriptors,
    NativeTextureEffectStepPlan& out,std::string& error){
    if(!source.ready()||!sequence||sequence==UINT64_MAX||!base||std::uint64_t(base)+bytes.size()>UINT32_MAX||
       auxiliary>bytes.size()||auxiliary_bytes>bytes.size()-auxiliary||count>auxiliary_bytes/4||
       std::uint64_t(base)+descriptor_offset+12ull*descriptors.size()>UINT32_MAX){
        error="Texture update requires qualified source, actual auxiliary owner and shared descriptor table";return false;
    }
    try{
        NativeTextureEffectStepPlan next;next.bytes=bytes;next.descriptors=descriptors;
        auto& r=next.receipt;r.sequence=sequence;r.records=count;r.first=base+auxiliary;
        const std::size_t limit=std::size_t(auxiliary)+auxiliary_bytes;std::size_t cursor=auxiliary;
        const auto read=[&](std::size_t at,unsigned width){
            if(at<auxiliary||at>limit||width>limit-at)throw std::out_of_range("Effect update auxiliary read outside actual owner");
            std::uint32_t value=0;for(unsigned b=0;b<width;++b)value|=std::uint32_t(next.bytes[at+b])<<(8*b);return value;
        };
        const auto store=[&](std::uint32_t pc,std::size_t at,std::uint32_t value){
            if(at<auxiliary||at>=limit)throw std::out_of_range("Effect update byte write outside actual owner");
            r.writes.push_back({pc,base+std::uint32_t(at),value,1});next.bytes[at]=std::uint8_t(value);
        };
        const auto dr=[&](std::size_t index,unsigned offset,unsigned width){
            if(index>=next.descriptors.size()||offset+width>12)throw std::out_of_range("Effect descriptor read outside current shared table");
            std::uint32_t v=0;for(unsigned b=0;b<width;++b)v|=std::uint32_t(next.descriptors[index][offset+b])<<(8*b);return v;
        };
        const auto dw=[&](std::uint32_t pc,std::size_t index,unsigned offset,std::uint32_t value,unsigned width){
            if(index>=next.descriptors.size()||offset+width>12)throw std::out_of_range("Effect descriptor write outside current shared table");
            r.writes.push_back({pc,base+descriptor_offset+std::uint32_t(index*12+offset),value,width});
            for(unsigned b=0;b<width;++b)next.descriptors[index][offset+b]=std::uint8_t(value>>(8*b));
        };
        for(std::uint32_t record=0;record<count;++record){
            const auto kind=read(cursor+2,1);std::size_t length=4;
            if(kind==1||kind==2){
                const auto group=read(cursor+3,1),first=read(cursor,2);
                const auto raw=read(cursor+6,1);const int signed_scroll=raw<128?int(raw):int(raw)-256;
                const std::uint32_t t1=read(cursor+7,1)+std::uint32_t(signed_scroll),t0=t1+read(cursor+4,1);
                for(unsigned n=group;;--n){
                    const auto index=std::size_t(first)+n;
                    dw(0x238b0,index,11,t1,1);dw(0x238b8,index,5,t0,1);dw(0x238c4,index,9,t1,1);dw(0x238c8,index,1,t0,1);
                    if(!n)break;
                }
                const auto old=read(cursor+6,1),speed=read(cursor+5,1),period=read(cursor+4,1);
                if(kind==1){const auto value=old-speed;store(0x238f4,cursor+6,value);if((value&128)!=0)store(0x2390c,cursor+6,period);}
                else{const auto value=old+speed;store(0x23930,cursor+6,value);const int signed_value=(value&255)<128?int(value&255):int(value&255)-256;
                    if(int(period)<signed_value)store(0x23938,cursor+6,value-period);}
                length=8;
            }else if(kind==8){
                const auto delay=read(cursor+7,1);
                if(delay)store(0x23e1c,cursor+7,delay-1);
                else{
                    store(0x23b60,cursor+7,read(cursor+4,1));
                    const auto old=read(cursor+6,1),frames=read(cursor+5,1);
                    if(read(cursor+8,1)){
                        if(read(cursor+9,1)){
                            if(old)store(0x23b88,cursor+6,old-1);
                            else{store(0x23b8c,cursor+6,1);store(0x23b94,cursor+9,0);}
                        }else{store(0x23ba4,cursor+6,old+1);
                            if(((old+1)&255)==frames){store(0x23bb4,cursor+6,old-1);store(0x23bbc,cursor+9,1);}}
                    }else{store(0x23bcc,cursor+6,old+1);if(((old+1)&255)==frames)store(0x23bdc,cursor+6,0);}
                    const auto frame=read(cursor+6,1),group=read(cursor+3,1),first=read(cursor,2),threshold=read(cursor+20,1);
                    const auto pointer=read(cursor+24,4);
                    if(pointer<base)throw std::out_of_range("Effect frame list precedes actual TPSX owner");
                    const auto frames_at=std::size_t(pointer-base);
                    for(unsigned n=group;;--n){
                        const auto target=std::size_t(first)+n;
                        if(frame){
                            const auto src=read(frames_at+2*frame,2);
                            dw(0x23c40,target,6,dr(src,6,2),2);dw(0x23c4c,target,2,dr(src,2,2),2);
                            if(n<=threshold){
                                dw(0x23c6c,target,10,dr(src,10,2),2);dw(0x23c78,target,8,dr(src,8,2),2);
                                dw(0x23c84,target,4,dr(src,4,2),2);dw(0x23c90,target,0,dr(src,0,2),2);
                            }else{
                                dw(0x23c9c,target,10,dr(src,8,1),1);dw(0x23ca8,target,8,dr(src,10,1),1);
                                dw(0x23cb4,target,4,dr(src,0,1),1);dw(0x23cc0,target,0,dr(src,4,1),1);
                                dw(0x23ccc,target,11,dr(src,11,1),1);dw(0x23cd8,target,9,dr(src,9,1),1);
                                dw(0x23ce4,target,5,dr(src,5,1),1);dw(0x23cf0,target,1,dr(src,1,1),1);
                            }
                        }else{
                            dw(0x23d48,target,6,read(frames_at,2),2);dw(0x23d54,target,2,read(cursor+10,2),2);
                            if(n<=threshold){
                                dw(0x23d74,target,10,read(cursor+12,2),2);dw(0x23d80,target,8,read(cursor+14,2),2);
                                dw(0x23d8c,target,4,read(cursor+16,2),2);dw(0x23d98,target,0,read(cursor+18,2),2);
                            }else{
                                dw(0x23da4,target,10,read(cursor+14,1),1);dw(0x23db0,target,8,read(cursor+12,1),1);
                                dw(0x23dbc,target,4,read(cursor+18,1),1);dw(0x23dc8,target,0,read(cursor+16,1),1);
                                dw(0x23dd4,target,11,read(cursor+13,1),1);dw(0x23de0,target,9,read(cursor+15,1),1);
                                dw(0x23dec,target,5,read(cursor+17,1),1);dw(0x23df8,target,1,read(cursor+19,1),1);
                            }
                        }
                        if(!n)break;
                    }
                }
                const auto frames=read(cursor+5,1);length=28+2*frames+((frames&1)?2:0);
            }else if(kind==6||kind==7||kind==9||kind==10||kind==11){
                error="Texture update drawing/colour record path not composed: "+std::to_string(kind);return false;
            } // Source unsupported dispatch values simply advance the record header.
            if(cursor>limit||length>limit-cursor)throw std::out_of_range("Texture update record exceeds actual auxiliary extent");
            cursor+=length;
        }
        for(std::size_t n=0;n<descriptors.size();++n)if(next.descriptors[n]!=descriptors[n])++r.changed_descriptors;
        r.end=base+std::uint32_t(cursor);r.known=r.executed=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
