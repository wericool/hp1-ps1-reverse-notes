#include "progress_rebind.h"
namespace hp1native {
bool rebind_selected_progress(const ModeProgressionProfile& profile,const ModeProgressionInput& caller,
    const SelectedProgressImage& source,std::uint64_t sequence,OwnedSelectedProgressImage& out,
    hp1_native::gameplay::ProgressState& progress,hp1_native::gameplay::ProgressAllocation& allocation,
    ModeProgressionResult& mode,std::string& error){
    error.clear();
    if(!source.generation||!sequence||sequence<=source.last_sequence||
       !source.primary_known[2]||!source.primary_known[4]||!source.primary_known[5]){
        error="Progress rebind current source/key/order unavailable";return false;
    }
    auto input=caller;
    //16D58's two episode reads use the same current immutable save snapshot.
    input.episode_first_known=input.episode_second_known=input.level_known=true;
    input.episode_first=input.episode_second=source.primary[2];
    input.saved_level=std::uint16_t(source.primary[4])|std::uint16_t(source.primary[5])<<8;
    ModeProgressionResult selected;
    if(!execute_mode_progression(profile,input,selected,error))return false;
    if(!bind_selected_progress_after_mode(selected,source,sequence,out,progress,allocation,error))return false;
    mode=selected;return true;
}
bool bind_selected_progress_after_mode(const ModeProgressionResult& selected,const SelectedProgressImage& source,
    std::uint64_t sequence,OwnedSelectedProgressImage& out,hp1_native::gameplay::ProgressState& progress,
    hp1_native::gameplay::ProgressAllocation& allocation,std::string& error){
    if(!source.generation||!sequence||sequence<=source.last_sequence){error="Progress observation source/order unavailable";return false;}
    if(!selected.returned||(selected.state.known_slots&31)!=31||
       (selected.state.slots[4]&7)){
        error="Progress rebind selected row/cursor knowledge unavailable";return false;
    }
    const auto row=0x3f8u+unsigned(selected.state.slots[4])/8;
    if(row+7>source.primary.size()){
        error="Progress rebind selected episode bank outside source save";return false;
    }
    hp1_native::gameplay::ProgressState typed;
    for(unsigned i=0;i<typed.scalars.size();++i){
        if(!source.primary_known[0x59+i]){error="Progress rebind scalar byte unknown";return false;}
        const auto value=source.primary[0x59+i];
        typed.scalars[i]=std::int8_t(value<=127?int(value):int(value)-256);
    }
    for(unsigned i=0;i<typed.general_bits.size();++i){
        if(!source.primary_known[0x275+i]){error="Progress rebind general bit byte unknown";return false;}
        typed.general_bits[i]=source.primary[0x275+i];
    }
    for(unsigned i=0;i<typed.episode_bits.size();++i){
        if(!source.primary_known[row+i]){error="Progress rebind episode bit byte unknown";return false;}
        typed.episode_bits[i]=source.primary[row+i];
    }
    typed.ready=true;
    auto observation=source;observation.episode_row_bits=selected.state.slots[4];
    observation.row_known=true;observation.last_sequence=sequence;
    // This is a new typed observation after ALL canonical bytes were read,
    // not a flag override to pass the raw loader's admission checks.
    observation.observed=true;
    auto owned=out;
    if(!observe_selected_progress_image(observation,typed,owned,error))return false;
    hp1_native::gameplay::ProgressAllocation cursors;
    cursors.previous_scalar=selected.state.slots[0];cursors.previous_bit=selected.state.slots[1];
    cursors.current_scalar=selected.state.slots[2];cursors.current_bit=selected.state.slots[3];
    if(cursors.previous_scalar>=typed.scalars.size()||cursors.current_scalar>=typed.scalars.size()||
       cursors.previous_bit>=typed.general_bits.size()*8||cursors.current_bit>=typed.general_bits.size()*8){
        error="Progress rebind native allocation cursor bounds unavailable";return false;
    }
    cursors.ready=true;out=owned;progress=typed;allocation=cursors;error.clear();return true;
}
}
