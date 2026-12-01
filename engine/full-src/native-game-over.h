#pragma once
// r607 item 103: GAME OVER (mode 8) as native code.
// Request: ASL 0xBE (3ADE0) with save word 0x560 == 0 sets 0x78ADC := 2; the gameplay check 24790 then runs 2A2C8(1) (fade out)
// and 77600 := 8, so the main loop enters mode 8 once the fade ended.
// Enter 269C4: the primary progress image 0x82420 is restored from the level-entry backup 0x829A0 (0x580 bytes) keeping word
// +0x56C (play time); word +0x560 is raised to 0x6000 when (unsigned) below it; 7B78 := 0, 111CC(77808), 11C44 loads
// GAMEOVER.IMG (512 x 256, 15-bit) to VRAM (512, 256), 17754(0, 0, 999, 3) (T0I0M999: the mode-8 scene tuple), 78AE0 := result,
// 2A2C8(2) (fade in), 77608 := 78AFC.
// Check 2516C every frame (pressed = 78E38): Left (0x80) with GP+580 != 0 -> GP+580 := 0, Right (0x20) with GP+580 == 0 ->
// GP+580 := 1, each with 77608 := 78AFC and the menu sound 4CDD0(0, 0) + 4CD3C (request id 9, channel -1, volume 0x7F).
// Draw: 78DE4 == 0 -> texts 127 / 128 at y 100 / 120 (1A044); 78DE4 == 1 -> text 193 at y 100; otherwise 19D98 options
// "Continue" (string [7D350]+0x258 = 150) at x 120 and "Quit Game" (+0x24C = 147) at x 300, y 205, shade 0xA0 for the chosen
// one, 0x40 for the other; then 11D4C draws the GAMEOVER image (16, 0, 512 x 256, 128).
// With no fade running (789CC == 0): Cross (0x4000) -> 2A2C8(1) + 4CDD0(0, 1) + 4CD3C. While the fade runs: 28734 reports its end,
// then GP+580 == 0 -> 775F8 := 3, 77600 := 3 (mode 3 enter = the level reloads from the restored image), GP+580 == 1 ->
// 775F8 := 2, 77600 := 2 (title) with 2A2C8(1).
// NATIVE POLICY (presentation): the PC draws GAMEOVER.IMG itself and the 2A2C8 fades are a fixed 16-frame black ramp; the
// This legacy adapter skips T0I0M999. The source entry MUST load that WAD;
// absence of a mode8 map reader does not make loader/resource effects optional.
#include "levelsetup_prefix.h"
#include "native-save-menu.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
inline constexpr std::uint32_t native_menu_option_xy=0x19D98;   // {string id, y, shade, x}
inline constexpr std::uint32_t native_game_over_fade_frames=16;
struct NativeGameOverState {
    bool active=false;
    std::uint32_t gp_580=0;                 // 0 Continue, 1 Quit Game
    std::uint32_t clock_77608=0,clock_78afc=0;
    std::uint32_t controller_78de4=2;       // the PC always has a supported pad (2)
    bool fading_out=false;                  // 2A2C8(1) after Cross
    std::uint32_t fade_in=0,fade_out=0;     // presentation ramps (frames left / done)
    std::uint32_t next_mode=0;              // 77600 once the fade ended: 3 continue, 2 title
    std::uint64_t frames=0;
};
// 269C4 on the progress image. False (nothing changed) when the image or the kept play-time word is unknown.
inline bool native_game_over_restore_269c4(SelectedProgressImage& image,std::string& error){
    // The whole backup is copied with its knowledge mask (unknown bytes stay unknown, as the LevelSetup copy that made it).
    if(!image.observed){error="Game over 269C4: progress image not observed";return false;}
    for(unsigned i=0;i<4;++i)if(!image.primary_known[0x56c+i]){error="Game over 269C4: play time word unknown";return false;}
    auto next=image;
    const auto keep=[&](unsigned at){return std::uint32_t(image.primary[at])|(std::uint32_t(image.primary[at+1])<<8)|
        (std::uint32_t(image.primary[at+2])<<16)|(std::uint32_t(image.primary[at+3])<<24);};
    const std::uint32_t playTime=keep(0x56c);
    next.primary=image.backup;next.primary_known=image.backup_known;
    const auto put=[&](unsigned at,std::uint32_t v){for(unsigned i=0;i<4;++i){next.primary[at+i]=std::uint8_t(v>>(8*i));next.primary_known.set(at+i);}};
    put(0x56c,playTime);
    for(unsigned i=0;i<4;++i)if(!next.primary_known[0x560+i]){error="Game over 269C4: backup word 0x560 unknown";return false;}
    const std::uint32_t lives=std::uint32_t(next.primary[0x560])|(std::uint32_t(next.primary[0x561])<<8)|
        (std::uint32_t(next.primary[0x562])<<16)|(std::uint32_t(next.primary[0x563])<<24);
    if(lives<0x6000u)put(0x560,0x6000u);
    image=next;error.clear();return true;
}
inline void native_game_over_enter(NativeGameOverState& s,std::uint32_t clock){
    s=NativeGameOverState{};s.active=true;s.clock_78afc=clock;s.clock_77608=clock;s.fade_in=native_game_over_fade_frames;
}
// One 2516C frame. pressed = newly pressed PS1 digital bits (78E38).
inline void native_game_over_step(NativeGameOverState& s,std::uint32_t pressed,NativeSaveMenuResult& calls,const std::uint32_t* presentationClock=nullptr){
    calls.calls.clear();++s.frames;if(presentationClock)s.clock_78afc=*presentationClock;else ++s.clock_78afc;
    const auto call=[&](std::uint32_t pc,std::array<std::uint32_t,6> a){calls.calls.push_back({pc,a});};
    if(s.fade_in)--s.fade_in;
    const auto sound=[&](std::uint32_t kind){call(native_menu_sound,{0,kind});call(native_menu_sound_play,{});};
    if((pressed&0x80)&&s.gp_580!=0){s.gp_580=0;s.clock_77608=s.clock_78afc;sound(0);}
    if((pressed&0x20)&&s.gp_580==0){s.gp_580=1;s.clock_77608=s.clock_78afc;sound(0);}
    if(s.controller_78de4==0){call(native_menu_text,{127,100});call(native_menu_text,{128,120});}
    else if(s.controller_78de4==1){call(native_menu_text,{193,100});}
    else{
        call(native_menu_option_xy,{150,205,s.gp_580==0?0xa0u:0x40u,120});
        call(native_menu_option_xy,{147,205,s.gp_580==1?0xa0u:0x40u,300});
    }
    if(!s.fading_out){
        if(pressed&0x4000){s.fading_out=true;s.fade_out=0;sound(1);}
        return;
    }
    if(++s.fade_out<native_game_over_fade_frames)return;   // 28734: the fade ended
    s.next_mode=s.gp_580==0?3u:2u;
}
// Presentation: black overlay alpha 0..1 (fade in after enter, fade out after Cross).
inline float native_game_over_black(const NativeGameOverState& s){
    if(s.fading_out)return std::min(1.0f,float(s.fade_out)/float(native_game_over_fade_frames));
    return float(s.fade_in)/float(native_game_over_fade_frames);
}
}
