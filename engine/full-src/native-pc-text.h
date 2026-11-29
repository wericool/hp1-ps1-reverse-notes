#pragma once
// r607: PC wording for the 204 global game strings (ENGLISH.BIN), presentation only. The language heap (19418/194AC, 0x7D350
// table, string 27 copied into the save image by 182AC) keeps the ORIGINAL file so every heap address/frontier stays exact; the
// PC file (extracted/localization/pc-ui/en/ENGLISH.BIN: memory card / controller texts reworded for save files / PC input)
// is used only where native code SHOWS a string. English only. Missing PC file = original wording (cosmetic fallback).
#include "game_strings.h"
#include <bitset>
#include <filesystem>
#include <string>
namespace hp1native {
struct NativePcText {
    bool loaded=false;
    hp1_native::text::GameStrings strings;
    std::bitset<hp1_native::text::game_string_count> changed;
};
inline std::filesystem::path default_native_pc_text_path(const std::filesystem::path& archive_root){
    return archive_root.parent_path()/"localization"/"pc-ui"/"en"/"ENGLISH.BIN";
}
// Admits the PC file only if it is the same 204-record structure and every reworded string decodes with the English font
// (no glyph the game cannot draw). On refusal out is unchanged.
inline bool load_native_pc_text(const std::filesystem::path& path,const hp1_native::text::GameStrings& original,NativePcText& out,std::string& error){
    NativePcText next;
    if(hp1_native::text::load_game_strings(path,next.strings)!=hp1_native::text::GameStringsStatus::Ok){error="PC text file unavailable or not 204 records";return false;}
    for(std::size_t i=0;i<hp1_native::text::game_string_count;++i){
        if(next.strings.entries[i].glyphs==original.entries[i].glyphs)continue;
        next.changed.set(i);
        hp1_native::text::Decoded decoded;
        if(hp1_native::text::decode_game_string(next.strings,i,hp1_native::text::Options{},decoded)!=hp1_native::text::DecodeStatus::Ok){
            error="PC text string "+std::to_string(i)+" has a glyph the English font cannot show";return false;
        }
    }
    next.loaded=true;out=std::move(next);error.clear();return true;
}
// The strings to SHOW: PC wording when loaded, else the original heap strings.
inline const hp1_native::text::GameStrings& native_display_strings(const NativePcText& pc,const hp1_native::text::GameStrings& original)noexcept{
    return pc.loaded?pc.strings:original;
}
inline hp1_native::text::DecodeStatus decode_native_display_string(const NativePcText& pc,const hp1_native::text::GameStrings& original,
    std::size_t id,const hp1_native::text::Options& options,hp1_native::text::Decoded& out)noexcept{
    return hp1_native::text::decode_game_string(native_display_strings(pc,original),id,options,out);
}
}
