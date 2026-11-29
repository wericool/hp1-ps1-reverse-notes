#include "game_strings.h"
#include <algorithm>
#include <fstream>
#include <new>
#include <utility>

namespace hp1_native::text { namespace {
GameStringsStatus fail(GameStringsStatus status,std::size_t id,std::size_t offset,GameStringsError* error) {
    if(error)*error={status,id,offset};
    return status;
}
std::uint32_t little32(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
}
GameStringsStatus parse_game_strings(const std::uint8_t* bytes,std::size_t size,
                                    GameStrings& table,GameStringsError* error) noexcept {
    if(!bytes)return fail(GameStringsStatus::InvalidArgument,0,0,error);
    if(size>max_game_strings_bytes)return fail(GameStringsStatus::TooLarge,0,0,error);
    try {
        GameStrings candidate;candidate.source_bytes=size;std::size_t offset=0;
        for(std::size_t id=0;id<game_string_count;++id) {
            if(size-offset<4)return fail(GameStringsStatus::TruncatedLength,id,offset,error);
            const std::size_t start=offset;
            const std::uint32_t length=little32(bytes+offset);offset+=4;
            if(length<2||(length&1)||length/2>max_input_words)
                return fail(GameStringsStatus::InvalidLength,id,start,error);
            if(length>size-offset)return fail(GameStringsStatus::TruncatedPayload,id,start,error);
            auto& entry=candidate.entries[id];entry.file_offset=start;entry.payload_bytes=length;
            entry.glyphs.reserve(length/2);bool terminated=false;
            for(std::size_t i=0;i<length;i+=2) {
                const std::uint16_t word=std::uint16_t(bytes[offset+i])|(std::uint16_t(bytes[offset+i+1])<<8);
                if(terminated&&word)return fail(GameStringsStatus::NonzeroPadding,id,offset+i,error);
                if(!word)terminated=true;
                entry.glyphs.push_back(word);
            }
            if(!terminated)return fail(GameStringsStatus::Unterminated,id,start,error);
            offset+=length;
        }
        if(std::any_of(bytes+offset,bytes+size,[](std::uint8_t b){return b!=0;}))
            return fail(GameStringsStatus::TrailingData,game_string_count,offset,error);
        candidate.trailing_zero_bytes=size-offset;
        table=std::move(candidate);if(error)*error={};return GameStringsStatus::Ok;
    } catch(const std::bad_alloc&){return fail(GameStringsStatus::AllocationFailure,0,0,error);}
      catch(...){return fail(GameStringsStatus::InvalidArgument,0,0,error);}
}
GameStringsStatus load_game_strings(const std::filesystem::path& path,GameStrings& table,
                                   GameStringsError* error) noexcept {
    try {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file)return fail(GameStringsStatus::IoFailure,0,0,error);
        const auto end=file.tellg();if(end<0)return fail(GameStringsStatus::IoFailure,0,0,error);
        if(static_cast<std::uint64_t>(end)>max_game_strings_bytes)return fail(GameStringsStatus::TooLarge,0,0,error);
        std::vector<std::uint8_t> data(static_cast<std::size_t>(end));file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size())))
            return fail(GameStringsStatus::IoFailure,0,0,error);
        if(data.empty())return fail(GameStringsStatus::TruncatedLength,0,0,error);
        return parse_game_strings(data.data(),data.size(),table,error);
    } catch(const std::bad_alloc&){return fail(GameStringsStatus::AllocationFailure,0,0,error);}
      catch(...){return fail(GameStringsStatus::IoFailure,0,0,error);}
}
DecodeStatus decode_game_string(const GameStrings& table,std::size_t string_id,
                                const Options& options,Decoded& output) noexcept {
    if(string_id>=game_string_count)return DecodeStatus::InvalidArgument;
    const auto& words=table.entries[string_id].glyphs;
    return decode(words.data(),words.size(),options,output);
}
}
