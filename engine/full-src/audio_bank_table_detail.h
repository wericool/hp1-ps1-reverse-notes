#pragma once
#include "audio_bank_load_prefix.h"
// Internal data-only leaf. Caller must qualify known extents and owner phase.
// It cannot manufacture a private upload/transfer readiness capability.
namespace hp1native::detail {
inline void mutate_audio_bank_table(AudioEngineRegion& header,AudioEngineRegion& chunk,
    std::uint32_t count,std::uint32_t table_coordinate,std::uint32_t sample_target,
    std::vector<AudioBankMetadataWrite>& writes){
    auto word=[](const AudioEngineRegion& r,std::size_t at){return std::uint32_t(r.bytes[at])|(std::uint32_t(r.bytes[at+1])<<8)|(std::uint32_t(r.bytes[at+2])<<16)|(std::uint32_t(r.bytes[at+3])<<24);};
        auto put=[&](AudioEngineRegion& r,std::size_t at,std::uint32_t value,std::uint32_t pc,unsigned width=4){
            for(unsigned j=0;j<width;++j){r.bytes[at+j]=std::uint8_t(value>>(8*j));r.known[at+j]=1;}
            writes.push_back({pc,r.coordinate+std::uint32_t(at),value,std::uint8_t(width)});
        };
        // Actual4A7F8 then4A800 branch delay, including count0.
        put(header,8,0,0x4A7F8);put(header,4,0,0x4A800);
        std::uint32_t cumulative=0;
        for(std::uint32_t j=0;j<count;++j){
            const auto at=std::size_t(table_coordinate-chunk.coordinate)+std::size_t(j)*20;
            const auto raw=word(chunk,at+16),length=raw&0xFFFFFu;
            put(chunk,at+16,sample_target+cumulative,0x4A824);
            put(chunk,at,(length>>4)*28u,0x4A844);
            const auto half=[&](std::size_t pos){return std::uint32_t(chunk.bytes[pos])|(std::uint32_t(chunk.bytes[pos+1])<<8);};
            const auto flags=half(at+14);
            // Cumulative addition is the4A868 branch delay, independent of flags.
            cumulative+=length;
            if((flags&0x1Fu)<4)put(chunk,at+14,flags|4u,0x4A870,2);
            if(half(at+10)){
                const auto controls=half(at+12);
                if(((controls>>8)&0x7Fu)<32u)put(chunk,at+12,controls|0x2000u,0x4A8AC,2);
            }
        }
}
}
