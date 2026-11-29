#pragma once
#include "audio_bank_load_prefix.h"
#include "audio_menu_bank.h"
#include <array>
namespace hp1native {
struct NativeSoundDescriptorSelection {
    std::uint32_t coordinate=0,stride=0,count=0;
    std::array<std::uint8_t,20> bytes{},known{};
};
// Source4BC00..4BC54 descriptor calculation; copied bytes retain knowledge.
// No logical binding, stream-buffer acquisition or backend resource is created.
inline bool select_native_sound_descriptor_region(const AudioBankHeadersSnapshot& headers,
    bool payload_known,std::uint64_t headers_generation,std::uint64_t heap_generation,const AudioEngineRegion& chunk,unsigned bank,unsigned kind,std::int32_t sample,
    NativeSoundDescriptorSelection& out,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    const auto span=[](const AudioEngineRegion& r,std::size_t at,std::size_t bytes){return r.bytes.size()==r.known.size()&&at<=r.bytes.size()&&bytes<=r.bytes.size()-at;};
    const auto read=[&](const AudioEngineRegion& r,std::size_t at,std::uint32_t& value){
        if(!span(r,at,4)){return false;}std::uint32_t word=0;
        for(unsigned b=0;b<4;++b){if(r.known[at+b]!=1)return false;word|=std::uint32_t(r.bytes[at+b])<<(8*b);}value=word;return true;
    };
    if(!headers.known||!payload_known||!headers.generation||headers.generation!=headers_generation||
       !headers.heap_generation||headers.heap_generation!=heap_generation||bank>=headers.headers.size()||headers.table.coordinate!=0x78884)return refuse("Sound descriptor current header/prefix lifetime unavailable");
    std::uint32_t headerCoordinate=0;if(!read(headers.table,bank*4,headerCoordinate))return refuse("Sound descriptor selected table word unknown");
    NativeSoundDescriptorSelection next;
    if(!headerCoordinate||kind>1){out=next;error.clear();return true;}
    const auto& header=headers.headers[bank];
    if(header.coordinate!=headerCoordinate||!read(header,0,next.count))return refuse("Sound descriptor header owner/count unavailable");
    const auto bits=std::uint32_t(sample)&65535u;const auto index=bits<32768?std::int32_t(bits):std::int32_t(bits)-65536;
    if(std::uint32_t(index)>=next.count){out=next;error.clear();return true;}
    std::uint32_t table=0;if(!read(header,12,table))return refuse("Sound descriptor base unknown");
    next.stride=kind==0?20:16;const auto raw=std::uint64_t(table)+std::uint64_t(std::uint32_t(index))*next.stride;
    if(raw>UINT32_MAX||raw<chunk.coordinate||!span(chunk,std::size_t(raw-chunk.coordinate),next.stride))return refuse("Sound descriptor outside SAME retained bank payload");
    next.coordinate=std::uint32_t(raw);const auto at=std::size_t(raw-chunk.coordinate);
    for(unsigned b=0;b<next.stride;++b){if(chunk.known[at+b]>1)return refuse("Sound descriptor knowledge invalid");next.bytes[b]=chunk.bytes[at+b];next.known[b]=chunk.known[at+b];}
    out=next;error.clear();return true;
}
inline bool select_native_sound_descriptor(const AudioBankHeadersSnapshot& headers,
    const AudioBankLoadPrefixSnapshot& prefix,unsigned bank,unsigned kind,std::int32_t sample,
    NativeSoundDescriptorSelection& out,std::string& error){
    return select_native_sound_descriptor_region(headers,prefix.known,prefix.headers_generation,prefix.heap_generation,prefix.chunk,bank,kind,sample,out,error);
}
inline bool select_native_menu_sound_descriptor(const AudioBankHeadersSnapshot& headers,
    const AudioMenuBankSnapshot& menu,std::int32_t sample,NativeSoundDescriptorSelection& out,std::string& error){
    return select_native_sound_descriptor_region(headers,menu.known&&menu.loader_returned&&menu.heap_rewound,
        menu.headers_generation,menu.heap_generation,menu.chunk,0,0,sample,out,error);
}

}
