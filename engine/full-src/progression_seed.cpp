#include "progression_seed.h"
#include "mode_progression.h"
namespace hp1native {
namespace {bool is_digit(wchar_t c){return c>=L'0'&&c<=L'9';}}
ProgressionSeedIndex derive_progression_seed_index(const std::filesystem::path& map) {
    ProgressionSeedIndex out;
    const auto refuse=[&out](const char* reason){ out.derived=false; out.reason=reason; return out; };
    const std::wstring stem=map.stem().wstring();
    std::wstring extension=map.extension().wstring();
    for(auto& c:extension) if(c>=L'a'&&c<=L'z') c=static_cast<wchar_t>(c-(L'a'-L'A'));
    if(extension!=L".WAD")
        return refuse("map archive name does not carry the original .WAD extension");
    // Original26638..26648 prints the name with format7799C "T%1dL%1dM%03d"
    // (779AC/779BC/779CC are the B/S/I siblings of the same routine).
    if(stem.size()<7||stem[0]!=L'T')
        return refuse("map archive name does not carry the original T<chapter><kind><index>M<map> shape");
    std::size_t i=1;
    const std::size_t chapter_start=i;
    while(i<stem.size()&&is_digit(stem[i]))++i;
    if(i-chapter_start!=1||i>=stem.size())
        return refuse("map archive chapter is not the original one-digit field");
    const wchar_t kind=stem[i++];
    if(kind!=L'L'&&kind!=L'B'&&kind!=L'S'&&kind!=L'I')
        return refuse("map archive kind is not one of the original L/B/S/I selectors");
    const std::size_t index_start=i;
    while(i<stem.size()&&is_digit(stem[i]))++i;
    if(i-index_start!=1||i>=stem.size()||stem[i]!=L'M')
        return refuse("map archive index is not the original one-digit field followed by M");
    ++i;
    const std::size_t number_start=i;
    std::uint32_t number=0;
    while(i<stem.size()&&is_digit(stem[i])) { number=number*10+static_cast<std::uint32_t>(stem[i]-L'0'); ++i; }
    if(i-number_start<1||i-number_start>3||i!=stem.size())
        return refuse("map archive number is not the original one-to-three digit field");
    const auto index=static_cast<std::uint32_t>(stem[index_start]-L'0');
    out.derived=true;
    out.saved_episode=index;
    out.saved_level=number;
    return out;
}

bool prepare_fresh_progression_seed(const std::filesystem::path& original_executable,
    std::uint32_t saved_episode,std::uint32_t saved_level,
    hp1_native::gameplay::ProgressState& progress,
    hp1_native::gameplay::ProgressAllocation& allocation,std::string& error) {
    error.clear();
    // This API is the existing native direct fresh gameplay policy (mode3).
    // It does not claim the original frontend selected that mode. Other modes
    // use the complete kernel with their actual retained state and observations.
    if(saved_episode>255||saved_level>65535){error="Fresh progression save key exceeds source field width";return false;}
    ModeProgressionProfile profile;
    if(!prepare_mode_progression(original_executable,profile,error)){return false;}
    ModeProgressionInput input;input.mode_known=true;input.current_mode=3;
    input.current_table_matches_shipped_observed=true;
    input.episode_first_known=true;input.episode_second_known=true;input.level_known=true;
    input.episode_first=std::uint8_t(saved_episode);input.episode_second=input.episode_first;
    input.saved_level=std::uint16_t(saved_level);
    ModeProgressionResult result;
    if(!execute_mode_progression(profile,input,result,error)){return false;}
    // The exact source kernel succeeds on an absent row with zero cursors.
    // This fresh gameplay adapter retains its separate bounded admission policy:
    // no missing-row direct start until frontend/retained-state composition exists.
    if(!(result.written_slots&16)&&saved_episode!=9){
        error="Fresh direct gameplay admission: progression row absent for episode "+std::to_string(saved_episode)+" level "+std::to_string(saved_level);
        return false;
    }
    const auto scalar=result.state.slots[2],bit=result.state.slots[3];
    if(scalar>=progress.scalars.size()||bit>=progress.general_bits.size()*8){
        error="Fresh direct gameplay progression cursors exceed native payload bounds";return false;
    }
    hp1_native::gameplay::initialize_fresh_progress(progress,allocation,scalar,bit);
    return true;
}
} // namespace hp1native
