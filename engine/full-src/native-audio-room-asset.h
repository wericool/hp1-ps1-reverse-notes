#pragma once
#include "audio_bank_load_prefix.h"
#include "audio_sample_transfer.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace hp1native {
// Immutable provenance of one real room-file open, not another running bank.
// Header/table readiness and the actual SPU bytes remain in their existing owners.
struct NativeAudioRoomAsset {
    bool known=false;
    std::uint64_t prefix_generation=0,headers_generation=0,image_generation=0;
    std::uint32_t mask=0,table_coordinate=0,sample_target=0,file_offset=0,declared_bytes=0;
    std::vector<std::array<std::uint8_t,20>> descriptors;
    std::shared_ptr<const std::vector<std::uint8_t>> image;
};
inline bool capture_native_audio_room_asset(const AudioBankLoadPrefixSnapshot& prefix,
    const AudioEngineRegion& header,std::uint64_t headers_generation,std::uint64_t image_generation,
    std::uint32_t mask,std::uint32_t end_position,std::uint32_t file_offset,std::uint32_t length,
    std::uint32_t target,std::shared_ptr<const std::vector<std::uint8_t>> image,
    NativeAudioRoomAsset& out,std::string& error){
    try{
        const auto& layout=prefix.original_layout;const auto& raw=layout.declared_chunk;
        const auto word=[](const std::vector<std::uint8_t>& bytes,std::size_t at){
            if(at>bytes.size()||bytes.size()-at<4)throw std::out_of_range("Room asset original word truncated");
            return std::uint32_t(bytes[at])|(std::uint32_t(bytes[at+1])<<8)|
                (std::uint32_t(bytes[at+2])<<16)|(std::uint32_t(bytes[at+3])<<24);
        };
        const auto current=[&](const AudioEngineRegion& region,std::uint32_t address){
            if(region.bytes.size()!=region.known.size()||address<region.coordinate||
               std::uint64_t(address-region.coordinate)+4>region.bytes.size())
                throw std::out_of_range("Room asset current field outside owner");
            const auto at=address-region.coordinate;
            for(unsigned b=0;b<4;++b)if(region.known[at+b]!=1)throw std::logic_error("Room asset current field unknown");
            return word(region.bytes,at);
        };
        if(!prefix.known||!prefix.generation||!headers_generation||prefix.headers_generation!=headers_generation||!image_generation||!image||
           !layout.auxiliary_count||!prefix.auxiliary_coordinate_known||mask==0||mask==1||mask==UINT32_MAX||
           prefix.auxiliary_coordinate!=std::uint64_t(prefix.chunk.coordinate)+layout.auxiliary.offset||
           std::uint64_t(layout.auxiliary.offset)+layout.auxiliary.size>raw.size())
            throw std::logic_error("Room asset lacks current XSPS/file provenance");
        const auto auxiliary=layout.auxiliary.offset,available=word(raw,std::size_t(auxiliary)+4);
        std::uint64_t record=std::uint64_t(auxiliary)+12;
        for(unsigned bit=1;bit<16;++bit){
            const auto selected=1u<<bit;
            if(mask&selected&available){
                if(record+16>std::uint64_t(auxiliary)+layout.auxiliary.size)
                    throw std::out_of_range("Room asset selected auxiliary record truncated");
                const auto count=word(raw,std::size_t(record)+4);
                const auto table=std::uint64_t(auxiliary)+12+16ull*layout.auxiliary_count+word(raw,std::size_t(record));
                const auto coordinate=std::uint64_t(prefix.chunk.coordinate)+table;
                const auto position=std::uint64_t(end_position)+word(raw,std::size_t(record)+8);
                if(!count||coordinate>UINT32_MAX||table+20ull*count>std::uint64_t(auxiliary)+layout.auxiliary.size||
                   position!=file_offset||word(raw,std::size_t(record)+12)!=length||!length||!target||
                   std::uint64_t(file_offset)+length>image->size()||std::uint64_t(target)+length>UINT32_MAX||
                   current(header,header.coordinate)!=count||current(header,header.coordinate+12)!=coordinate||
                   current(prefix.chunk,prefix.chunk.coordinate+std::uint32_t(record))!=coordinate||
                   current(prefix.chunk,prefix.chunk.coordinate+std::uint32_t(record)+8)!=file_offset)
                    throw std::logic_error("Room asset actual open/header/relocation differs from original record");
                NativeAudioRoomAsset next;next.known=true;next.prefix_generation=prefix.generation;
                next.headers_generation=headers_generation;next.image_generation=image_generation;next.mask=mask;
                next.table_coordinate=std::uint32_t(coordinate);next.sample_target=target;
                next.file_offset=file_offset;next.declared_bytes=length;next.image=std::move(image);
                next.descriptors.resize(count);
                for(unsigned i=0;i<count;++i)std::copy_n(raw.begin()+std::size_t(table)+20ull*i,20,next.descriptors[i].begin());
                out=std::move(next);error.clear();return true;
            }
            if(available&selected)record+=16;
        }
        throw std::logic_error("Room asset requested mask has no source auxiliary bank");
    }catch(const std::exception& failure){error=failure.what();return false;}
}
struct NativeAudioRoomSample {std::uint32_t target=0,length=0,rate=0;};
inline bool select_native_audio_room_sample(const NativeAudioRoomAsset& asset,
    const AudioBankLoadPrefixSnapshot& prefix,const AudioEngineRegion& header,
    std::uint64_t headers_generation,std::uint64_t image_generation,std::uint32_t active_mask,
    const AudioSampleBackendSnapshot& backend,unsigned index,NativeAudioRoomSample& out,std::string& error){
    try{
        const auto word=[](const std::uint8_t* b){return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);};
        const auto current=[&](const AudioEngineRegion& r,std::uint64_t address,unsigned n){
            if(r.bytes.size()!=r.known.size()||address<r.coordinate||address-r.coordinate+n>r.bytes.size())
                throw std::out_of_range("Room sample current field outside owner");
            const auto at=std::size_t(address-r.coordinate);
            for(unsigned b=0;b<n;++b)if(r.known[at+b]!=1)throw std::logic_error("Room sample current field unknown");
            return r.bytes.data()+at;
        };
        if(!asset.known||!asset.image||!prefix.known||asset.prefix_generation!=prefix.generation||
           asset.headers_generation!=headers_generation||asset.image_generation!=image_generation||
           active_mask!=asset.mask||active_mask==0||active_mask==UINT32_MAX||index>=asset.descriptors.size()||
           !prefix.auxiliary_coordinate_known||word(current(prefix.chunk,prefix.auxiliary_coordinate,4))!=active_mask||
           word(current(header,header.coordinate,4))!=asset.descriptors.size()||
           word(current(header,std::uint64_t(header.coordinate)+12,4))!=asset.table_coordinate||
           !backend.known||backend.sample_bytes.size()!=backend.sample_known.size())
            throw std::logic_error("Room sample requires same completed current bank/file epochs");
        std::uint64_t cumulative=0;
        for(unsigned n=0;n<index;++n){const auto& raw=asset.descriptors[n];if(!(raw[9]&0x40))cumulative+=word(raw.data()+16)&0xfffffu;}
        const auto& raw=asset.descriptors[index];const auto length=word(raw.data()+16)&0xfffffu;
        const auto target=std::uint64_t(asset.sample_target)+cumulative,position=std::uint64_t(asset.file_offset)+cumulative;
        const auto* descriptor=current(prefix.chunk,std::uint64_t(asset.table_coordinate)+20ull*index,20);
        const unsigned pitch=unsigned(raw[4])|(unsigned(raw[5])<<8);const auto rate=(std::uint64_t(pitch)*44100u)>>12;
        if((raw[9]&0x40)||!length||length%16||!rate||cumulative+length>asset.declared_bytes||
           target+length>backend.sample_bytes.size()||position+length>asset.image->size()||
           word(descriptor)!=(length>>4)*28u||word(descriptor+16)!=target||
           descriptor[4]!=raw[4]||descriptor[5]!=raw[5]||!(descriptor[9]&0x40))
            throw std::logic_error("Room sample original length/pitch or relocated descriptor differs");
        for(unsigned n=0;n<length;++n)if(backend.sample_known[std::size_t(target)+n]!=1||
            backend.sample_bytes[std::size_t(target)+n]!=asset.image->at(std::size_t(position)+n))
            throw std::logic_error("Room sample SPU byte unknown or differs from retained WAD");
        out={std::uint32_t(target),length,std::uint32_t(rate)};error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
