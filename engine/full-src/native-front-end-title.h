#pragma once
// r607 item 84: the TITLE (mode 2) and the front-end backdrop 12660 as native code.
// Mode 2 enter 26458: 7D40C := 1, 3407C(0x100, 0), 25F04, 78ADC := 0, 26734 (background scene: the PC keeps the running one),
// 2D3A4 (HUD panel words: no front-end reader, not modelled), 77610 := 0, 25D18 (title words below + images: the PC view's),
// 1E50 / 1E54 := 0, 79458 != 0 (set by the boot mode 1 enter 26398 only) -> 79458 := 0, GP+1E5C (79454) := 0x50, 5B5F8(0) (VSync
// wait), 26048 (GP+584 := 0; 7D36C is 1 after mode 1, so no 4C6F8), 7D40C := 0.
// Frame 26E54 (78DE4 == 2, a supported pad: texts 127 / 128 / 193 never show): GP+1E5C counts down; 78D90 & 0xC00 drops L1 / R1
// from 78E38 and feeds 10268 (cheat sequences: not ported); 77620 & 2 debug (0 natively); 339F8; while GP+1E5C == 0 the two
// 19F04 items {144 Start Game, y 0xBA, 0} / {135 Options, y 0xCE, 1} with the cursor 78AF4; 12660; 169A4 (the logo, PC view);
// 1A044 {68 copyright, y 0xEC}; 27028 (the background world's frame, LAST: it sees this frame's [0x7B584]).
// Check 24418: GP+1E5C != 0 -> nothing. A running fade (789CC) waits for 28734, then 77600 4 -> demo, 10 -> mode 10, else by
// 78AF4: 0 -> 7847C := 1, mode 6; 1 -> mode 5; 2 -> mode 12. Otherwise idle (78AFC - 77608 >= 3001) -> attract demo; else Cross
// (78E38 & 0x4000) -> [0x7B584] := 0x6000, 77608 := clock, 4CDD0(0, 1) + 4CD3C, 2A2C8(1), 77600 := 3. Without a fade: Up (0x10)
// with 78AF4 > 0 -> sound 0, 78AF4 - 1; then Down (0x40) with 78AF4 == 0 -> sound 0, 78AF4 + 1 (both 77608 := clock).
// NATIVE POLICY: the fade is cosmetic, its end is the next frame (as the options / load menu exits); no attract demo exists natively,
// so the idle branch only restarts the idle clock (counted); 4 / 10 / 12 never arise and refuse.
#include "native-save-menu.h"
#include <array>
#include <cstdint>
#include <functional>
#include <string>
namespace hp1native {
inline constexpr std::uint32_t native_menu_title_option=0x19F04,native_title_backdrop=0x12660,native_title_logo=0x169A4,
    native_title_fade=0x2A2C8;
// The background world's process owner: 5D1D8 draws and the [0x7B584] stores (ASL word 167 of the title scene).
struct NativeFrontEndHooks {
    std::function<bool(std::uint32_t&)> random;
    std::function<bool(std::uint32_t pc,std::uint32_t value)> store_7b584;
};
// 12660's words (7BA54 scroll, 7B588 bolt timer, 7B58C thunder timer, 7C7DC flash sequence, 7C820 / 7C824 bolt position).
struct NativeFrontEndBackdrop {
    std::uint32_t scroll_7ba54=0;
    std::int32_t timer_7b588=0x64,thunder_7b58c=0,state_7c7dc=0,x_7c820=0x80,y_7c824=0x40;
    bool lightning=false;          // 12828: FORKLIGT (218 x 128, additive) drawn this frame at (7C820, 7C824)
    bool known=false;              // 25D18 ran on the background world's process (positions drawn, 7B584 reset)
    std::uint64_t bolts=0,flashes=0,thunders=0;
};
// Item 85: the front-end fade (789CC callback, GP+BDC phase, BE0 step, BD8 done). 2A2C8(1) = fade-out 2879C (phase 0 += 0x20
// while BD8 == 0; phase > 2 * step + 0x100 -> 28760: BD8 := 1, 789CC stays, black). 2A2C8(2) = fade-in 2A230 (phase 0x12F -= 0x20;
// phase <= -2 * step -> 28740: BD8 := 1, 789CC := 0). 284F4 draws the phase before the step (native: black at min(phase,256)/256).
struct NativeFrontEndFade {
    std::uint32_t callback_789cc=0;
    std::int32_t phase_bdc=0,step_be0=0x20,draw=-1;
    bool done_bd8=true;
    void start_out(){callback_789cc=0x2879c;phase_bdc=0;step_be0=0x20;done_bd8=false;}
    void start_in(){callback_789cc=0x2a230;phase_bdc=0x12f;step_be0=0x20;done_bd8=false;}
    // One callback tick (the main loop's 789CC call).
    void tick(){
        if(!callback_789cc){draw=-1;return;}
        draw=phase_bdc;
        if(callback_789cc==0x2879c){
            if(!done_bd8)phase_bdc=std::int32_t(std::uint32_t(phase_bdc)+std::uint32_t(step_be0));
            if(step_be0*2+0x100<phase_bdc)done_bd8=true;
        }else{
            phase_bdc=std::int32_t(std::uint32_t(phase_bdc)-std::uint32_t(step_be0));
            if(!(-2*step_be0<phase_bdc)){done_bd8=true;callback_789cc=0;}
        }
    }
};
// Item 86: the title logo 169A4 = a 16 x 16 grid of POLY_GT4 (UK_TEXT.IMG at VRAM 0x200,0x100, CLUT 5D218(0x200, 0x1FF)).
// 16534 builds 17 x 17 SVECTORs (x = -0x780 + 0xF0 * col, y = -0x3E8 + 0x7D * row, z = 0); 16588 loads the identity matrix
// 77908 with TR = R * (78EDC = 0, -0x190, 0x800) and RotTransPers 5E3A4 each one into the sxy table (GP+18F4, row stride 17),
// then squashes sy := (sy >> 1) + (sy >> 3). Flat: no wave. 1697C shades a vertex 0xFF when col + row == (78AFC & 0xFF), else
// 0x80: a diagonal glint sweeping the logo for 33 of every 256 frames. 16870's 0x908 table (sine shades) has no reader here.
// NATIVE PC VIEW: RTPS with the title world's H = 256, OFX / OFY = 256 / 205 (the scene projection), so sx = 256 + IR1 / 8.
struct NativeTitleLogoQuad {
    std::array<std::uint32_t,4> xy{};           // xy0..xy3 = (c,r) (c+1,r) (c,r+1) (c+1,r+1)
    std::array<std::uint8_t,4> shade{};
    std::uint8_t u0=0,u1=0,v0=0,v1=0;
    std::uint16_t tpage=0;
};
inline std::uint8_t native_title_logo_shade(std::uint32_t col,std::uint32_t row,std::uint32_t clock){return (col+row)==(clock&0xffu)?0xff:0x80;}
inline std::int16_t native_title_logo_squash(std::int16_t sy){return std::int16_t((sy>>1)+(sy>>3));}
// 16534 + 16588 (the PC's RTPS: identity rotation, z = 0x800 so H / SZ = 1 / 8).
inline void native_title_logo_vertices(std::array<std::uint32_t,289>& sxy){
    for(std::int32_t row=0;row<17;++row)for(std::int32_t col=0;col<17;++col){
        const std::int32_t x=-0x780+0xf0*col,y=-0x3e8+0x7d*row-0x190;
        const auto sx=std::int16_t(256+(x>>3)),sy0=std::int16_t(205+(y>>3));
        const auto sy=native_title_logo_squash(sy0);
        sxy[std::size_t(row*17+col)]=std::uint32_t(std::uint16_t(sx))|(std::uint32_t(std::uint16_t(sy))<<16);
    }
}
// 169A4's primitives from the sxy table (row stride 17) and the clock 78AFC.
inline void native_title_logo_quads(const std::array<std::uint32_t,289>& sxy,std::uint32_t clock,std::array<NativeTitleLogoQuad,256>& out){
    for(std::uint32_t row=0;row<16;++row)for(std::uint32_t col=0;col<16;++col){
        auto& q=out[row*16+col];
        q.xy={sxy[row*17+col],sxy[row*17+col+1],sxy[(row+1)*17+col],sxy[(row+1)*17+col+1]};
        q.shade={native_title_logo_shade(col,row,clock),native_title_logo_shade(col+1,row,clock),native_title_logo_shade(col,row+1,clock),native_title_logo_shade(col+1,row+1,clock)};
        q.u0=std::uint8_t((28*col)&0x7f);q.u1=std::uint8_t((28*col+28)&0x7f);if(q.u1<q.u0)q.u1=std::uint8_t(q.u1+0x80);
        q.v0=std::uint8_t(10*row);q.v1=std::uint8_t(10*row+10);
        q.tpage=std::uint16_t((((14*col+0x200)&0x3ffu)>>6)|0x90u);
    }
}
struct NativeTitleState {
    std::uint32_t item_78af4=0;    // 0 Start Game, 1 Options
    std::uint8_t delay_1e5c=0;     // GP+1E5C = 79454
    std::uint8_t boot_79458=0;
    std::uint32_t next_77600=0;
    bool fading=false;             // 789CC != 0 (a fade callback runs)
    bool fade_done=false;          // GP+BD8 = 28734's answer
    std::uint32_t clock_78afc=0,idle_77608=0;
    std::uint64_t idle_restarts=0,enters=0;
};
namespace title_detail {
// 6AC1C: 12660's flash sequence (low halfwords, stride 4); -1 ends it.
inline constexpr std::array<std::int16_t,11> flash_sequence{{2,1,0,1,2,255,255,255,1,255,-1}};
}
// 25D18's words: 7B588 := 0x64, 7B58C := 0, 7C7DC := 0, [0x7B584] := 0, 7C820 := (rand & 0xFF) + 0x80, 7C824 := (rand & 0x7F) + 0x40.
inline bool native_front_end_backdrop_reset(NativeFrontEndBackdrop& b,const NativeFrontEndHooks& hooks,std::string& error){
    auto next=b;next.timer_7b588=0x64;next.thunder_7b58c=0;next.state_7c7dc=0;
    std::uint32_t x=0,y=0;
    if(!hooks.store_7b584(0x25d50,0)||!hooks.random(x)||!hooks.random(y)){error="25D18 needs the background process (random, 0x7B584)";return false;}
    next.x_7c820=std::int32_t(x&0xffu)+0x80;next.y_7c824=std::int32_t(y&0x7fu)+0x40;next.known=true;
    b=next;error.clear();return true;
}
// 12660 on this frame's words: mode = 775F8, fading = 789CC, pressed = 78E38. The scroll always advances; the lightning runs in
// modes 2 / 0xB without a fade, and only on a known background process (no world = no reader of 0x7B584, no lightning).
inline bool native_front_end_backdrop(NativeFrontEndBackdrop& b,std::uint32_t mode,bool fading,std::uint32_t pressed,
    const NativeFrontEndHooks* hooks,std::string& error){
    b.lightning=false;b.scroll_7ba54+=2;
    if(fading||(mode!=2&&mode!=0xb)||!hooks||!b.known){error.clear();return true;}
    const auto draw=[&](std::uint32_t& v){if(hooks->random(v))return true;error="12660 random draw refused";return false;};
    const auto store=[&](std::uint32_t pc,std::uint32_t v){if(hooks->store_7b584(pc,v))return true;error="12660 [0x7B584] store refused";return false;};
    std::uint32_t r=0;
    if(b.thunder_7b58c!=0&&--b.thunder_7b58c==0){
        if(!draw(r))return false;
        r&=0x3fu;
        if(!store(0x1271c,r<0x16?0x3000u:r<0x2b?0x2000u:0x1000u))return false;
        ++b.thunders;
    }
    const auto s=b.state_7c7dc;
    if(s==0){
        if(b.timer_7b588)--b.timer_7b588;
        // Any other newly pressed button (not Cross / Up / Down) brings a far bolt near (6 <= timer < 0x96 -> 5).
        if(mode!=0xb&&!(pressed&0x4050u)&&pressed&&b.timer_7b588<0x96&&b.timer_7b588>=6)b.timer_7b588=5;
        if(b.timer_7b588==3){
            if(!draw(r)||!store(0x1280c,(r&0x3fu)<0x20?0x5000u:0x4000u)||!draw(r))return false;
            b.thunder_7b58c=std::int32_t(r&0x3fu)+0x1e;++b.flashes;
        }
        if(b.timer_7b588==2||b.timer_7b588==3){b.lightning=true;++b.bolts;}
        if(b.timer_7b588==0){
            b.state_7c7dc=1;
            if(!draw(r))return false;
            b.timer_7b588=std::int32_t(r&0x3fu)+0x96;
            if(!draw(r))return false;
            b.x_7c820=std::int32_t(r&0xffu)+0x80;
            if(!draw(r))return false;
            b.y_7c824=std::int32_t(r&0x7fu)+0x40;
        }
    }else if(s==0xff)b.state_7c7dc=0;
    else if(s<1)b.state_7c7dc=0xff;
    else{
        if(std::size_t(s)>=title_detail::flash_sequence.size()){error="12660 flash sequence outside 6AC1C";return false;}
        b.state_7c7dc=s+1;if(title_detail::flash_sequence[std::size_t(s)]==-1)b.state_7c7dc=0xff;
    }
    error.clear();return true;
}

// 24418 on the title words (pressed = 78E38). done = 28734 reported the fade's end: the caller switches by next_77600 / item_78af4.
// store_7b584: hooks with a known backdrop (the background scene reads it), else the store has no reader.
inline bool native_title_check(NativeTitleState& t,std::uint32_t pressed,const NativeFrontEndHooks* hooks,bool backdrop_known,
    NativeSaveMenuResult& out,bool& done,std::string& error){
    done=false;
    const auto call=[&](std::uint32_t pc,std::array<std::uint32_t,6> a={}){out.calls.push_back({pc,a});};
    const auto sound=[&](std::uint32_t kind){call(native_menu_sound,{0,kind});call(native_menu_sound_play);};
    if(t.delay_1e5c){error.clear();return true;}
    if(t.fading){                                // 28734: BD8
        if(t.fade_done){t.fading=false;done=true;}
        error.clear();return true;
    }
    if(t.clock_78afc-t.idle_77608>=3001){t.idle_77608=t.clock_78afc;++t.idle_restarts;}   // no native attract demo
    else if(pressed&0x4000u){
        if(hooks&&backdrop_known&&!hooks->store_7b584(0x244d8,0x6000)){error="24418 [0x7B584] store refused";return false;}
        t.idle_77608=t.clock_78afc;sound(1);call(native_title_fade,{1});t.next_77600=3;t.fading=true;t.fade_done=false;
    }
    if(!t.fading){
        if((pressed&0x10u)&&t.item_78af4>0){sound(0);--t.item_78af4;t.idle_77608=t.clock_78afc;}
        if((pressed&0x40u)&&t.item_78af4==0){sound(0);++t.item_78af4;t.idle_77608=t.clock_78afc;}
    }
    error.clear();return true;
}
}
