#pragma once
// r607: the PC front end = original mode 6, the load menu (GP+E84 == 1), run before any scene exists. Mode 6 enter 26864:
// 25F04 (front-end keys: primary[1] := 1, [2] := 0, [4..5] := 0, [3] := 3), 4C6AC (sound pause), GP+584 := 1, E98/E94/E9C and
// 78ADC := 0, 26734 (264F4: loads the front-end background scene 1,0,0,3 -- NOT done: cosmetic, the PC draws its own backdrop),
// 267BC (78475 := 1, E8C := 0, E84 != 0 -> 3407C(0x100, 0), 7D324 := -1, 7D358 := 0, 30C54), 25D18 (title images), fade 2A2C8.
// Frame (2777C + check 25104): 318B8 then 24D34 on the newly pressed pad, the same native-save-menu.h code as the in-game screen.
// Its front-end game-data calls act on THIS image (one CRT-cleared progress image, as the original's 0x811A0 block):
//   3407C(slot, 0) fresh new-game reset (0x100 = all slot images), 33AE0(arg) 33AE0 exactly (16F48(0,0x37,0) = clear flag bit
//   0x80 of primary[0x27B]), 25F70 default keys, 33C34 load apply (+ 339F8), 2A2C8 fade (cosmetic). Finished = 24CA4 wrote
//   77600: 3 -> mode 3 enter (the caller cold-loads primary's scene tuple), 2 -> the title (not ported: the PC reopens mode 6),
//   13 -> bonus mode (not ported: refused). No title screen (mode 2) or attract demo (mode 4) exists natively.
#include "native-save-screen.h"
#include "native-options-menu.h"
#include "native-front-end-title.h"
#include "native-story-menu-plan.h"
#include "crt_save_data.h"
#include "selected_save_startup.h"
#include "mode_progression.h"
#include "native-loading-caller.h"
#include <fstream>
#include <algorithm>
namespace hp1native {
struct NativeFrontEnd {
    bool presentation_clock_known=false;std::uint32_t presentation_clock=0; // projection of the one native callback owner
    OwnedCrtSaveData crt;                        // the boot CRT clear the whole game image comes from
    SelectedProgressImage progress;SelectedSaveSlots slots;
    NativeSceneTransitionProfile transition_profile;NativeSceneTransitionGlobals globals;
    SelectedProgressResetProfile reset_profile;
    NativeSaveMenuState menu;
    std::uint64_t sequence=0;
    NativeLoadingCallerSnapshot loading_caller; // actual opt-in caller prefix before its17754
    std::uint32_t gp_584=0;
    bool loaded=false;                           // 33C34 ran (a saved game was loaded into the image)
    ModeProgressionState mode_state;             // GP+330..338 (16D58 cursors): the EXE's initial data; modes 2 / 6 only copy 334/336 into 330/332
    SelectedProgressImage scene_image;           // the image 26734 / 264F4 loads the background scene from (after 25F04, before 267BC)
    std::uint32_t next_mode=0;                   // 77600 once 24CA4 finished the screen; 0 while open
    std::uint64_t opens=0;
    // Mode 5 (the title's options screen, native-options-menu.h). No native title: the PC opens it from the load menu
    // (native_front_end_open_options = title item 1) and its mode-2 exit returns to the load menu, as Back does.
    std::uint32_t screen=6;                      // 6 load menu, 5 options, 2 title (item 84)
    NativeOptionsState options;
    NativeAudioOptions audio;                    // sound engine volumes: boot 100CC / 33C34 / options (4C770, 4C810)
    std::uint32_t previous_held=0;
    // Item 84: the title (mode 2, native-front-end-title.h). title = the front end opened on it; its exits (load menu Back,
    // options exit) then return to it as the original's 77600 := 2 does. backdrop = 12660's words, all front-end screens.
    bool title=false;
    NativeTitleState title_state;
    NativeFrontEndBackdrop backdrop;
    NativeFrontEndFade fade;                     // item 85
    // Item 220: mode 13 (the load menu's exit when 339F8 set 7BA38: a save with primary[0x27B] & 0x80). 268E4 keeps the saved
    // story location bytes primary[0xA] / [0xB] / [0xC] / [0xD] in 7BA70 / 7BA90 / 7BA58 (halfword) / 7B548; 28734 writes them
    // back into primary[1] / [2] / [4..5] / [3] when the exit fade ended. m13_target = 77600 chosen by 25508 (3 or 6), 0 = none.
    std::uint8_t story_ba70=0,story_ba90=0,story_b548=0;std::uint16_t story_ba58=0;
    std::uint32_t m13_target=0;
};
// Where the PC front end opens: the load menu (r607 items 70..83, probes / checks), the title after boot (mode 1 enter 26398:
// 78AF4 := 0, 79458 := 1 -> 80 frames before the items), or the title again (pause Quit Game: 77600 := 2).
enum class NativeFrontEndEntry { LoadMenu,TitleBoot,Title };
namespace front_end_detail {
inline void put(SelectedProgressImage& p,unsigned at,std::uint8_t v){p.primary[at]=v;p.primary_known.set(at);}
// 3407C(a0, 0): the fresh new-game branch (selected_save_startup.h), a0 = slot or 0x100 (every slot image).
inline bool new_game_slot(NativeFrontEnd& f,std::uint32_t a0,std::uint32_t a1,std::string& error){
    if(a1!=0){error="Front-end 3407C keep-progress branch (A1 != 0) not recovered";return false;}
    SelectedSaveStartupCall call;call.sequence=++f.sequence;call.slot_selector=a0;
    call.slot_index_known=true;call.slot_index=a0==0x100?0:a0;
    SelectedProgressImage next;SelectedSaveSlots slots;SelectedSaveStartupResult receipt;
    if(!execute_selected_save_new_game(f.reset_profile,call,f.progress,f.slots,next,slots,receipt,error))return false;
    f.progress=std::move(next);f.slots=std::move(slots);return true;
}
// 33AE0(arg): 7BA38 / 7D2E0 / 7C798 / 7B608 := 0, 7A4A4[0..5] / 7D328 / 7C6C4 / 7C7B0 [6] := 0; arg != 0: 16F48(0,0x37,0), then
// primary[0x572 + i] := 0 and the word primary[0x544 + 4i] := 0 for i < 6. Words without a native consumer (7C798, 7B608, the
// three word arrays) live with the other summary globals.
inline bool reset_tables(NativeSceneTransitionGlobals& globals,SelectedProgressImage& progress,std::uint32_t arg,std::string& error){
    auto g=globals;auto p=progress;
    g.summary_flags.fill(0);for(auto& table:g.summary_tables)table.fill(0);g.summary_tables_known=true;
    g.word_7ba38=g.word_7d2e0=0;g.known_7ba38=g.known_7d2e0=true;g.summary.fill(0);g.summary_known.fill(1);
    if(arg!=0){
        if(!p.primary_known[0x27b]){error="Front-end 33AE0 flag byte unknown";return false;}
        put(p,0x27b,std::uint8_t(p.primary[0x27b]&~0x80u));
        for(unsigned i=0;i<6;++i){put(p,0x572+i,0);for(unsigned b=0;b<4;++b)put(p,0x544+4*i+b,0);}
    }
    globals=g;progress=std::move(p);return true;
}
inline bool reset_tables(NativeFrontEnd& f,std::uint32_t arg,std::string& error){
    return reset_tables(f.globals,f.progress,arg,error);
}
// 25F70.
inline void default_keys(SelectedProgressImage& p){
    put(p,1,1);put(p,2,1);put(p,4,7);put(p,5,0);put(p,3,0);
    put(p,6,1);put(p,7,1);put(p,8,7);put(p,9,0);put(p,0xa,1);put(p,0xb,1);put(p,0xc,7);put(p,0xd,0);
}
// 33C34: slot (7D324) -> primary -> backup, 26008, 77814/77818 + volumes (options backend), 77848/7784A (rewritten by 264F4),
// 33AE0(0) unless E8C, 339F8.
inline bool load_apply(NativeFrontEnd& f,std::uint32_t keep,std::string& error){
    if(f.menu.slot<0||f.menu.slot>2){error="Front-end load slot unknown";return false;}
    auto saved=f;
    if(!native_save_apply_slot(saved.slots,std::size_t(saved.menu.slot),saved.progress,error))return false;
    if(keep==0&&!reset_tables(saved,0,error))return false;
    if(!native_progress_summary_339f8(saved.progress,saved.globals,error))return false;
    // 33C34's 4C770(0/1, [0x52]) / 4C770(2, [0x53]) / 4C810([0x54]) on the loaded primary.
    if(!native_audio_options_from_primary(saved.progress,saved.audio,error))return false;
    // 33CF0..33D08: 77814 / 77818 := LB primary 0x55 / 0x56 (the display offset 1120C applies).
    if(!saved.progress.primary_known.test(0x55)||!saved.progress.primary_known.test(0x56)){error="Screen offset primary 0x55 / 0x56 unknown";return false;}
    saved.options.screen_x=std::int8_t(saved.progress.primary[0x55]);saved.options.screen_y=std::int8_t(saved.progress.primary[0x56]);
    saved.loaded=true;f=std::move(saved);return true;
}
inline bool apply(NativeFrontEnd& f,const NativeSaveMenuResult& calls,std::string& error){
    for(const auto& c:calls.calls){
        switch(c.pc){
        case native_menu_text:case native_menu_line:case native_menu_option:case native_menu_sound:case native_menu_sound_play:
        case native_menu_slot_list:case native_menu_front_end_exit:break;
        case native_menu_new_game_slot:if(!new_game_slot(f,c.a[0],c.a[1],error))return false;break;
        case native_menu_reset_tables:if(!reset_tables(f,c.a[0],error))return false;break;
        case native_menu_default_options:default_keys(f.progress);break;
        case native_menu_load_apply:if(!load_apply(f,c.a[0],error))return false;break;
        default:error="Front-end load menu call not recovered: "+std::to_string(c.pc);return false;
        }
    }
    return true;
}
// 267BC (E84 != 0) + 30C54 on the menu words.
inline bool open_menu(NativeFrontEnd& f,std::string& error){
    auto& m=f.menu;m=NativeSaveMenuState{};m.gp_e84=1;   // E98 / E94 / E9C := 0 with the fresh words
    m.flag_475=1;m.gp_e8c=0;
    if(!new_game_slot(f,0x100,0,error))return false;
    m.slot=-1;m.slot_d358=0;
    m.choice_938=m.choice_93c=m.choice_95c=m.choice_934=0;m.state=0;
    m.gp_e64=m.gp_e74=m.gp_e78=m.gp_e80=0;m.finished=0;m.gp_e90=1;
    f.loaded=false;f.next_mode=0;++f.opens;return true;
}
// 26864 on the image: 25F04 for mode 6, GP+584 := 1, E98/E94/E9C/78ADC := 0, 267BC + 30C54.
// 25F04 with 775F8 == 6 (the halfword [4..5] is 1 / 2 / 3 only in modes 11 / 12 / 14).
inline void mode6_keys(SelectedProgressImage& p){put(p,1,1);put(p,2,0);put(p,4,0);put(p,5,0);put(p,3,3);}
inline bool enter(NativeFrontEnd& f,std::string& error){
    mode6_keys(f.progress);
    f.scene_image=f.progress;
    f.gp_584=1;f.globals.mode_78adc=0;f.globals.known_78adc=true;
    f.screen=6;f.fade.start_in();               // 26734 / 268C4: 2A2C8(2)
    return open_menu(f,error);
}
// 26458 (header of native-front-end-title.h) on the image. 25F04 with 775F8 == 2 writes the mode-6 key bytes. hooks = the
// background world's process for 25D18's words; without one (no world yet / dropped) they wait for the session's reset.
inline bool title_enter(NativeFrontEnd& f,const NativeFrontEndHooks* hooks,std::string& error){
    if(!new_game_slot(f,0x100,0,error))return false;
    mode6_keys(f.progress);
    f.scene_image=f.progress;
    f.globals.mode_78adc=0;f.globals.known_78adc=true;
    if(hooks&&!native_front_end_backdrop_reset(f.backdrop,*hooks,error))return false;
    // Actual264B4 after the first title's26734/25D18: retain this process
    // word for later mode2 entries. Their earlier264F4 must read the prior
    // value,not borrow the clear that follows their own background return.
    f.globals.word_79448=0;f.globals.known_79448=true; //actual264B0, before264B4
    f.globals.word_7944c=0;f.globals.known_7944c=true;
    auto& t=f.title_state;
    if(t.boot_79458){t.boot_79458=0;t.delay_1e5c=0x50;}
    f.gp_584=0;                                  // 26048 (7D36C == 1: no 4C6F8)
    t.fading=false;t.next_77600=0;++t.enters;
    f.fade.start_in();                           // 26734 -> 264F4: 2A2C8(2)
    f.screen=2;f.next_mode=0;f.loaded=false;return true;
}
// Item 220: mode 13 enter 268E4 on the loaded image. 111CC(77808) / 7B608 / 25D18 / 5B5F8 / 15CBC / 2D3A4 have no native
// consumer here. 268E4 first moves the story location primary[0xA] / [0xB] / [0xD] / [0xC] into primary[1] / [2] / [3] /
// halfword [4..5] and keeps those in 7BA70 / 7BA90 / 7B548 / 7BA58; 25F04 (775F8 == 13: halfword 0) then writes the mode-6 key
// bytes, so 26734 builds the same front-end scene T1I0M000 as mode 6 (NATIVE: the running mode-6 background world stays).
// 78ADC := 0 (8ADC), 77610 := 0, 26734 -> 2A2C8(2) fade in.
inline bool enter13(NativeFrontEnd& f,std::string& error){
    auto& p=f.progress;
    for(unsigned at:{0xau,0xbu,0xcu,0xdu,0x578u})if(!p.primary_known[at]){error="Front-end mode 13 story location byte unknown";return false;}
    f.story_ba70=p.primary[0xa];f.story_ba90=p.primary[0xb];f.story_b548=p.primary[0xd];f.story_ba58=p.primary[0xc];
    mode6_keys(p);
    f.scene_image=f.progress;
    f.globals.mode_78adc=0;f.globals.known_78adc=true;
    f.m13_target=0;f.screen=13;f.next_mode=0;f.fade.start_in();return true;
}
// A screen's exit to mode 2: the title when the front end has one, else (no native title) the load menu as before.
inline bool to_title(NativeFrontEnd& f,const NativeFrontEndHooks* hooks,std::string& error){
    return f.title?title_enter(f,hooks,error):enter(f,error);
}
}
// Mode 6 enter on a fresh process image.
inline bool native_front_end_open(const std::filesystem::path& gam,NativeFrontEnd& out,std::string& error,
    NativeFrontEndEntry entry=NativeFrontEndEntry::LoadMenu,const std::uint32_t* presentationClock=nullptr){
    NativeFrontEnd f;CrtSaveDataProfile crtProfile;
    if(presentationClock){f.presentation_clock_known=true;f.presentation_clock=*presentationClock;f.title_state.clock_78afc=*presentationClock;f.options.clock_78afc=*presentationClock;}
    if(!prepare_crt_save_data(gam,crtProfile,error)||!initialize_crt_save_data(crtProfile,{1,1},f.crt,error)||
       !prepare_native_scene_transition(gam,f.transition_profile,error)||
       !initialize_native_scene_transition_globals(f.transition_profile,f.crt.snapshot(),2,f.globals,error)||
       !prepare_selected_progress_reset(gam,f.reset_profile,error))return false;
    f.progress=f.crt.snapshot().progress;f.slots=f.crt.snapshot().slots;f.sequence=2;
    // Boot 106F0 / mode 1 enter 26398: 3418C default options (primary 0x52..0x57 / 0x570 / 0x571, engine volumes, 77814 / 77818).
    native_options_defaults(f.progress,f.audio,f.options.screen_x,f.options.screen_y);
    {   // GP+330..339 initial data (EURO1.GAM: runtime address = file offset + 0xF800); nothing before mode 6 changes 334/336.
        std::ifstream exe(gam,std::ios::binary);std::array<unsigned char,10> raw{};exe.seekg(0x77928-0xf800);
        if(!exe.read(reinterpret_cast<char*>(raw.data()),std::streamsize(raw.size()))){error="Front-end 16D58 cursor data unavailable";return false;}
        for(unsigned i=0;i<5;++i)f.mode_state.slots[i]=std::uint16_t(raw[2*i]|(raw[2*i+1]<<8));
        f.mode_state.known_slots=0x1f;
    }
    if(entry==NativeFrontEndEntry::LoadMenu){if(!front_end_detail::enter(f,error))return false;}
    else{
        f.title=true;f.title_state.item_78af4=0;f.title_state.boot_79458=entry==NativeFrontEndEntry::TitleBoot?1:0;
        if(!front_end_detail::title_enter(f,nullptr,error))return false;
    }
    out=std::move(f);error.clear();return true;
}
// One mode 2 frame: 26E54 then 24418 on the newly pressed pad (78E38). The background world's frame (27028) follows in the caller.
inline bool native_front_end_title_step(NativeFrontEnd& f,std::uint32_t pressed,NativeSaveMenuResult& out,std::string& error,
    const NativeFrontEndHooks* hooks=nullptr,const std::function<bool()>& background_frame={}){
    out.calls.clear();
    if(f.screen!=2||!f.title){error="Title step without the title screen";return false;}
    auto next=f;auto& t=next.title_state;
    const auto call=[&](std::uint32_t pc,std::array<std::uint32_t,6> a={}){out.calls.push_back({pc,a});};
    pressed&=0xffffu;
    next.fade.tick();                            // the 789CC callback of this frame
    t.fading=next.fade.callback_789cc!=0;t.fade_done=next.fade.done_bd8;
    // 26E54.
    if(t.delay_1e5c)--t.delay_1e5c;
    pressed&=~0xc00u;                            // L1 / R1 belong to 10268's cheat sequences (not ported)
    if(next.presentation_clock_known)t.clock_78afc=next.presentation_clock;else ++t.clock_78afc;
    if(!native_progress_summary_339f8(next.progress,next.globals,error))return false;
    if(t.delay_1e5c==0){
        call(native_menu_title_option,{144,0xba,0,t.item_78af4,0x190});
        call(native_menu_title_option,{135,0xce,1,t.item_78af4,0x190});
    }
    if(!native_front_end_backdrop(next.backdrop,2,t.fading,pressed,hooks,error))return false;
    call(native_title_backdrop);call(native_title_logo,{t.clock_78afc});
    call(native_menu_text,{68,0xec});
    //26E54's27028 completes BEFORE Main invokes check24418.
    if(background_frame&&!background_frame())return false;
    // 24418.
    bool done=false;
    if(!native_title_check(t,pressed,hooks,next.backdrop.known,out,done,error))return false;
    if(t.fading&&!t.fade_done&&next.fade.callback_789cc==0)next.fade.start_out();   // Cross: 2A2C8(1)
    if(done){
        if(t.next_77600==4||t.next_77600==10){error="Title next mode not ported: "+std::to_string(t.next_77600);return false;}
        if(t.item_78af4==0){if(!front_end_detail::enter(next,error))return false;}   // 7847C := 1 (E84), mode 6 (26864)
        else if(t.item_78af4==1){                                                   // mode 5 (26764)
            front_end_detail::mode6_keys(next.progress);next.globals.mode_78adc=0;next.globals.known_78adc=true;
            next.options=NativeOptionsState{};next.options.mode=5;if(next.presentation_clock_known)next.options.clock_78afc=next.presentation_clock;
            if(!native_options_open(next.options,next.progress,next.audio,error))return false;
            next.screen=5;next.fade.start_in();     // 26764: 26734 / 2679C 2A2C8(2)
        }else{error="Title item "+std::to_string(t.item_78af4)+" (mode 12) not ported";return false;}
    }
    f=std::move(next);error.clear();return true;
}
// One mode 6 frame: 318B8 then 24D34 (the original's frame / check handlers) on the newly pressed pad bits (78E38 layout).
// PC entry to mode 5 from the load menu (title item 1: 7847C := 0, 775F8 := 5). 26764: 25F04 (mode 5: the same key bytes as mode 6),
// 78ADC := 0, 26734 (background scene: the PC keeps the running one), 2B520, 25D18 (title words / images: not modelled, cosmetic),
// 2A2C8(2) fade-in (cosmetic).
inline bool native_front_end_open_options(NativeFrontEnd& f,std::string& error){
    if(f.next_mode!=0||f.screen!=6){error="Options open only from the open load menu (the title opens them itself)";return false;}
    auto next=f;
    front_end_detail::mode6_keys(next.progress);
    next.globals.mode_78adc=0;next.globals.known_78adc=true;
    next.options=NativeOptionsState{};next.options.mode=5;if(next.presentation_clock_known)next.options.clock_78afc=next.presentation_clock;
    if(!native_options_open(next.options,next.progress,next.audio,error))return false;
    next.screen=5;next.fade.start_in();f=std::move(next);error.clear();return true;
}
// One mode 5 frame: 2B698 then 24AFC on the pad words (78E08 pressed, 78E04 released, 78E10 held; 78D90 direction = the held
// d-pad bits: NATIVE POLICY, the PC has no 0x131CC stick poll here). Finished -> mode 2 -> the PC reopens the load menu (26864).
// vibration_pad: 78D55 as the pad driver leaves it -- NATIVE POLICY, 1 while an XInput controller (it can rumble) is connected.
inline bool native_front_end_options_step(NativeFrontEnd& f,std::uint32_t held,NativeSaveMenuResult& out,std::string& error,
    bool vibration_pad=false,const NativeFrontEndHooks* hooks=nullptr){
    out.calls.clear();
    if(f.screen!=5){error="Options step without the options screen";return false;}
    auto next=f;auto& o=next.options;
    o.vibration_pad=vibration_pad?1:0;
    o.held=held&0xffffu;o.pressed=o.held&~f.previous_held;o.released=f.previous_held&~o.held;o.direction=o.held&0xf0u;
    if(next.presentation_clock_known)o.clock_78afc=next.presentation_clock;else ++o.clock_78afc;
    NativeSaveMenuResult frame,check;bool finished=false;
    if(!native_options_frame(o,next.progress,next.audio,frame,error)||!native_options_check(o,next.progress,next.audio,check,finished,error))return false;
    next.previous_held=o.held;next.fade.tick();
    if(!native_front_end_backdrop(next.backdrop,5,false,o.pressed,hooks,error))return false;   // 12660 (2774C): sky scroll
    out.calls=std::move(frame.calls);out.calls.insert(out.calls.end(),check.calls.begin(),check.calls.end());
    if(finished&&!front_end_detail::to_title(next,hooks,error))return false;
    f=std::move(next);error.clear();return true;
}
inline bool native_front_end_step(NativeFrontEnd& f,std::uint32_t pressed,NativeSaveMenuBackend& storage,NativeSaveMenuResult& out,
    std::string& error,const NativeFrontEndHooks* hooks=nullptr){
    out.calls.clear();
    if(f.next_mode!=0){error="Front-end load menu already finished";return false;}
    if(f.screen!=6){error="Front-end load menu step while another screen is open";return false;}
    auto next=f;NativeSaveMenuResult frame,input;
    next.menu.pad=pressed&0xffffu;next.menu.pause_789cc=0;next.menu.pad_words_cleared=false;
    if(!native_save_menu_frame(next.menu,next.slots,next.progress,storage,frame,error)||!front_end_detail::apply(next,frame,error))return false;
    next.menu.bonus_7ba38=next.globals.known_7ba38?next.globals.word_7ba38:0;
    if(!native_save_menu_input(next.menu,next.slots,next.progress,input,error)||!front_end_detail::apply(next,input,error))return false;
    next.fade.tick();
    if(!native_front_end_backdrop(next.backdrop,6,false,pressed,hooks,error))return false;   // 12660 (2777C): sky scroll
    out.calls=std::move(frame.calls);out.calls.insert(out.calls.end(),input.calls.begin(),input.calls.end());
    const bool exited=std::any_of(input.calls.begin(),input.calls.end(),[](const NativeSaveMenuCall& c){return c.pc==native_menu_front_end_exit;});
    if(exited){
        const auto mode=next.menu.mode_77600;
        if(mode==2){if(!front_end_detail::to_title(next,hooks,error))return false;}   // Back -> the title (or mode 6 without one)
        else if(mode==3)next.next_mode=3;
        else if(mode==13){if(!front_end_detail::enter13(next,error))return false;}   // item 220
        else{error="Front-end next mode not ported: "+std::to_string(mode);return false;}
    }
    f=std::move(next);error.clear();return true;
}
// Item 220: one mode 13 frame on the newly pressed pad (78E38). Frame 277AC: 12660 (mode 13: sky scroll and strips), then with 78DE4 == 2
// (the PC pad) two 11D4C picture tiles (ids 501 / 502 at y 24 / 120; 502 greyed while 7BA38 == 0) and two 19D98 texts
// [7D350]+0x234 (141) / +0x23C (143) at x 290, y 72 / 168, shade 0x80 for the cursor row (primary[0x578] = 82998: 0 / 1) and
// 0x40 for the other; 19E98 text +0x2B4 (173) at y 220; 339F8; the world frame (27028, the caller). Check 25508:
// no fade running (789CC == 0): Cross (0x4000) with cursor 0 -> 77600 := 3, cursor 1 with 7BA38 != 0 -> 77600 := 12 (not ported:
// refused), cursor 1 with 7BA38 == 0 -> nothing; Triangle (0x1000) -> 7847C := 1, 77600 := 6; each with 2A2C8(1) and the menu
// sound 4CDD0(0, 1 / 2) + 4CD3C. Up (0x10) with cursor 1 -> cursor 0, Down (0x40) with cursor 0 -> cursor 1, sound 4CDD0(0, 0).
// While the fade runs: 28734 (BD8) -> primary[1] / [2] / [4..5] / [3] := 7BA70 / 7BA90 / 7BA58 / 7B548, 775F8 := 77600, done.
inline constexpr std::uint32_t native_menu_image=0x11D4C,native_menu_text_xy=0x19D98;   // image {id, y, shade, greyed}
inline bool native_front_end_mode13_step(NativeFrontEnd& f,std::uint32_t pressed,NativeSaveMenuResult& out,std::string& error,
    const NativeFrontEndHooks* hooks=nullptr,const std::function<bool()>& background_frame={}){
    out.calls.clear();
    if(f.screen!=13){error="Front-end mode 13 step while another screen is open";return false;}
    auto next=f;auto& p=next.progress;pressed&=0xffffu;
    const auto call=[&](std::uint32_t pc,std::array<std::uint32_t,6> a={}){out.calls.push_back({pc,a});};
    const auto sound=[&](std::uint32_t kind){call(native_menu_sound,{0,kind});call(native_menu_sound_play);};
    next.fade.tick();                            // the 789CC callback of this frame (as the title step)
    const bool fading=next.fade.callback_789cc!=0;
    if(!native_front_end_backdrop(next.backdrop,13,fading,pressed,hooks,error))return false;
    if(!p.primary_known[0x578]){error="Front-end mode 13 cursor byte unknown";return false;}
    const std::uint32_t cursor=p.primary[0x578];
    if(!next.globals.known_7ba38){error="Front-end mode 13 global 7BA38 unknown";return false;}
    const auto draw=plan_native_story_draw(2,cursor,next.globals.word_7ba38);
    for(const auto& row:draw.pictures)call(native_menu_image,{row.clut_y,row.screen_y,row.shade,row.semi});
    for(const auto& label:draw.labels.calls){
        if(label.pc==native_menu_text_xy)call(label.pc,{label.a[0],label.a[1],label.a[2],label.arg6});
        else out.calls.push_back(label);
    }
    if(!native_progress_summary_339f8(next.progress,next.globals,error))return false;
    //277AC's27028 completes AFTER frame339F8 but BEFORE check25508.
    if(background_frame&&!background_frame())return false;
    // 25508.
    const auto check=plan_native_story_check(next.fade.callback_789cc,next.fade.done_bd8,pressed,cursor,next.globals.word_7ba38,next.m13_target);
    if(check.fade){
        if(check.next==12){error="Front-end next mode not ported: 12";return false;}
        next.m13_target=check.next;next.fade.start_out();
    }else if(check.cursor!=cursor)front_end_detail::put(p,0x578,check.cursor);
    for(const auto& s:check.sounds)sound(s.kind);
    if(check.restore&&next.m13_target){
        front_end_detail::put(p,1,next.story_ba70);front_end_detail::put(p,2,next.story_ba90);
        front_end_detail::put(p,4,std::uint8_t(next.story_ba58));front_end_detail::put(p,5,std::uint8_t(next.story_ba58>>8));
        front_end_detail::put(p,3,next.story_b548);
        if(next.m13_target==3)next.next_mode=3;
        else if(!front_end_detail::enter(next,error))return false;   // Triangle: back to the load menu (mode 6, 26864)
        next.m13_target=0;
    }
    f=std::move(next);error.clear();return true;
}
}
