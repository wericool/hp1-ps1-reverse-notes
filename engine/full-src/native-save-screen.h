#pragma once
// r607: ASL 0x1EC (0x41F88), the save point opening the save screen in game:
//   if primary[1..2] == episode 1 level 9: primary[0x572 + 7D2E0] := 3, if 7D2E0 < 5 primary[0x573 + 7D2E0] := 1, then 339F8
//   (the progression summary pass: primary[0x27B] bit 7 -> primary[0x572] / 7BA38 := 1 if 0; 7D2E0 := last nonzero index;
//   2 -> 3 in primary[0x572..0x577] and the summary 7A4A4; summary := max);
//   7847C (GP+E84) := 0 (in-game save, not the front-end load menu); 77610 := 2 (the frame driver runs 318B8 + 24D34 instead of
//   the process step); 2FF90 copies the current volumes into the option bytes; 4C6AC pauses the three sound managers;
//   267BC: 78475 := 1, E8C := 0, then (E84 == 0) E8C := 1 when primary[1..2] is episode 1 level 9 and 75F8 == 3; 30C54 resets the
//   screen words (state 0, choices, GP+E64/E74/E78/E80, 78474, GP+E90 := 1; its 5F600 card sync has no PC counterpart).
// 2FF90 hybrid rule: the native audio has no volume path other than the game's option bytes primary[0x52..0x54] (no options menu
// yet), so "current volume" IS those bytes: they are copied into the checkpoint image (backup) as 2FF90 does; the volume globals
// (7BA84/7BA8C/7B5B8/7B5BC/7C86C/7C870) are audio backend state. Pausing the sound managers is the caller's (audio backend).
#include "native-save-menu.h"
#include "native-scene-transition.h"
namespace hp1native {
// 339F8 exactly (same order as plan_native_scene_transition_prefix's copy of it, which stays untouched).
inline bool native_progress_summary_339f8(SelectedProgressImage& progress,NativeSceneTransitionGlobals& globals,std::string& error){
    auto next=progress;auto shared=globals;
    const auto read=[&](unsigned at,std::uint32_t& value){if(!next.primary_known[at])return false;value=next.primary[at];return true;};
    const auto put=[&](unsigned at,std::uint32_t value){next.primary[at]=std::uint8_t(value);next.primary_known.set(at);};
    std::uint32_t flags=0,current=0;
    if(!read(0x27b,flags)){error="Progression summary flags unknown";return false;}
    if(flags&128){
        if(!read(0x572,current)){error="Progression summary completion byte unknown";return false;}
        if(!current)put(0x572,1);
        if(!shared.known_7ba38){error="Progression summary global 7BA38 unknown";return false;}
        if(!shared.word_7ba38)shared.word_7ba38=1;
    }
    shared.word_7d2e0=0;shared.known_7d2e0=true;
    for(unsigned i=0;i<6;++i){
        if(!read(0x572+i,current)||shared.summary_known[i]!=1){error="Progression summary byte unknown";return false;}
        if(current)shared.word_7d2e0=i;
        if(current==2||shared.summary[i]==2){current=3;put(0x572+i,3);shared.summary[i]=3;shared.summary_known[i]=1;}
        if(shared.summary[i]<current){shared.summary[i]=std::uint8_t(current);shared.summary_known[i]=1;}
    }
    progress=std::move(next);globals=shared;error.clear();return true;
}
//30C54 after the platform card-idle boundary. Preserve every field the
//original does not store (including E68,slot selection and retained options).
inline void initialize_native_save_menu_30c54(NativeSaveMenuState& m)noexcept{
    m.choice_938=m.choice_93c=m.choice_95c=m.choice_934=0;m.state=0;
    m.gp_e64=m.gp_e74=m.gp_e78=m.gp_e80=0;m.finished=0;m.gp_e90=1;
}
struct NativeSaveScreenOpen {bool pause_audio=false;};
inline bool native_open_save_screen_1ec(SelectedProgressImage& progress,NativeSceneTransitionGlobals& globals,std::uint32_t mode_75f8,
    NativeSaveMenuState& menu,NativeSaveScreenOpen& out,std::string& error){
    auto p=progress;auto g=globals;auto m=menu;
    if(!p.primary_known[1]||!p.primary_known[2]){error="Save screen episode/level unknown";return false;}
    const bool hub=p.primary[1]==1&&p.primary[2]==9;
    if(hub){
        if(!g.known_7d2e0){error="Save screen 7D2E0 unknown";return false;}
        const auto index=g.word_7d2e0;
        if(index>=native_save_slot_bytes-0x573){error="Save screen 7D2E0 outside the progress image";return false;}
        p.primary[0x572+index]=3;p.primary_known.set(0x572+index);
        if(std::int32_t(index)<5){p.primary[0x573+index]=1;p.primary_known.set(0x573+index);}
        if(!native_progress_summary_339f8(p,g,error))return false;
    }
    m.gp_e84=0;m.control_77610=2;
    for(unsigned at=0x52;at<=0x54;++at){                                   // 2FF90 (see the hybrid rule above)
        if(!p.primary_known[at]){error="Save screen option volume bytes unknown";return false;}
        p.backup[at]=p.primary[at];p.backup_known.set(at);
    }
    m.flag_475=1;m.gp_e8c=0;                                               // 267BC
    if(hub&&mode_75f8==3)m.gp_e8c=1;
    initialize_native_save_menu_30c54(m);
    progress=std::move(p);globals=g;menu=m;out.pause_audio=true;error.clear();return true;
}
}
