#pragma once
#include "audio_bank_headers.h"
#include "audio_bank_load_prefix.h"
namespace hp1native {
struct NativeSoundBankSelection {
    std::uint32_t header_coordinate=0,raw_return=0;
    std::uint16_t sample_bits=0;
    bool source_refused=false,request_fields_written=false,remapped=false;
    bool remap_mask_known=false;
    std::uint32_t remap_mask=0;
};
// A borrowed current global view, never another owner of788A0 or7C6EC.
// Context derives pointer from SAME stream_globals; missing current index is
// permitted only when the source result is independent of all32 index bits.
struct NativeSoundRemapView {
    bool pointer_known=false,index_known=false;
    std::uint32_t pointer=0,index=0;
};
// Exact4CDD0 selection; false means unsupported/unknown, true+raw_return0 is
// source refusal (including genuine NULL/count0). No request/global writes here.
inline bool select_native_sound_bank(const AudioBankHeadersSnapshot& headers,unsigned bank,
    std::int32_t rawId,NativeSoundBankSelection& out,std::string& error,
    const AudioBankLoadPrefixSnapshot* prefix=nullptr,const NativeSoundRemapView* view=nullptr){
    const auto refuse=[&](const char* why){error=why;return false;};
    const auto read=[](const AudioEngineRegion& r,std::uint32_t address,unsigned width,std::uint32_t& value){
        if(r.bytes.size()!=r.known.size()||address<r.coordinate)return false;
        const auto at=std::uint64_t(address)-r.coordinate;
        if(at+width>r.bytes.size())return false;
        value=0;for(unsigned b=0;b<width;++b){if(r.known[std::size_t(at)+b]!=1)return false;value|=std::uint32_t(r.bytes[std::size_t(at)+b])<<(8*b);}return true;
    };
    if(!headers.known||!headers.generation||!headers.heap_generation||bank>=headers.headers.size()||headers.table.coordinate!=0x78884)return refuse("Sound bank current header table unavailable");
    NativeSoundBankSelection next;
    if(!read(headers.table,headers.table.coordinate+bank*4,4,next.header_coordinate))return refuse("Sound bank selected table word unknown");
    std::uint32_t sample=std::uint32_t(rawId)&65535u;
    if(std::uint32_t(rawId)>>16){
        next.remapped=true;
        if(!view||!view->pointer_known)return refuse("Sound bank current remap pointer unavailable");
        const auto sourceFail=[&](){next.source_refused=true;out=next;error.clear();return true;};
        if(!view->pointer)return sourceFail();
        if(!prefix||!prefix->known||!prefix->generation||prefix->heap_generation!=headers.heap_generation||
           prefix->headers_generation!=headers.generation||!prefix->auxiliary_coordinate_known||prefix->auxiliary_coordinate!=view->pointer)
            return refuse("Sound bank remap is not SAME current retained bank metadata");
        if(!read(prefix->chunk,view->pointer,4,next.remap_mask))return refuse("Sound bank current remap mask unknown");
        next.remap_mask_known=true;
        if(next.remap_mask==0xffffffffu||next.remap_mask==0)return sourceFail();
        // A known zero mask annihilates EVERY SLLV result; no guessed index0.
        if(!view->index_known)return refuse("Sound bank current7C6EC index unknown for active remap");
        if(!(next.remap_mask&(1u<<(view->index&31))))return sourceFail();
        std::uint32_t table=0;
        if(!read(prefix->chunk,view->pointer+8u,4,table))return refuse("Sound bank remap byte-table pointer unknown");
        const auto address=table+((std::uint32_t(rawId)&65535u)<<4)+view->index;
        if(!read(prefix->chunk,address,1,sample))return refuse("Sound bank remap byte outside current known metadata");
        // Source LBU compared with32bit -1 can NEVER match; FF is sample255.
    }
    next.sample_bits=std::uint16_t(sample);next.request_fields_written=true;
    if(next.header_coordinate){
        const auto& header=headers.headers[bank];
        if(header.coordinate!=next.header_coordinate||!read(header,header.coordinate,4,next.raw_return))return refuse("Sound bank selected header owner/word unavailable");
    }
    next.source_refused=!next.raw_return;out=next;error.clear();return true;
}
}
