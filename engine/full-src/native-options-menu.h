#pragma once
// r607: the title's OPTIONS screen (mode 5) as native code: enter 26764 (25F04, 78ADC := 0, 2B520 + 2FF90), frame 2774C =
// 2B698 (12D74, 2A898 pad repeat, the options list, the sound screen 0xE with the 2B354 sliders, the screen-position screen 0xF,
// 2B4D8 vibration), check 24AFC (Triangle = cancel 2B5EC + 30030; Cross on item 6 = keep; 10-frame countdown GP+57C, then
// 2A2C8(1) -> 28734 -> mode 2). Every game decision, value range and write (working words, primary AND backup bytes 0x52..0x57 /
// 0x570 / 0x571) is the original, checked by r607-options-check. 2B698 is shared with the in-game pause menu (775F8 != 5): only
// the mode 5 path is ported, any other mode refuses. Presentation leaves are returned as calls (pc of the original callee):
// 1A044 text {id, y}, 19F44 option {id, y, value, current, dim, x}, 19ECC option {id, y, value, current}, 4CDD0/4CD3C menu
// sound {0, kind}, 2B10C corner {a0..a5}, 1120C display offset apply, slider {which, y, value, active} (2B354's eight 19780
// glyphs), and the audio leaves 4C770 {channel, value, 0x80} / 4C810 {mode}, which this file also applies to NativeAudioOptions
// (the sound engine's manager volume +5C and system +A4, read back by 4C7CC / 4C830).
// Not modeled: 2B488 string widths (x positions; the caller passes them, the PC lays out its own text), 78AFC frame clock (only
// compared when a vibration pad was removed: no vibration pad exists natively, 78D55 = 0).
#include "native-save-menu.h"
#include "levelsetup_prefix.h"
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
// Sound engine volumes as 4C770 / 4C810 left them: manager 0/1/2 +5C (128 at manager creation 4AE5C) and system +A4.
struct NativeAudioOptions {
    bool known=false;
    std::array<std::uint32_t,3> volume{{128,128,128}};
    std::uint32_t mode=0;
};
// 4C770(channel, value, 0x80): (value << 7) / 0x80 unsigned, clamped to 0x80. 4C810(mode).
inline void native_audio_set_volume(NativeAudioOptions& a,std::uint32_t channel,std::int32_t value){
    const auto v=(std::uint32_t(value)<<7)/0x80u;if(channel<3)a.volume[channel]=v<0x81u?v:0x80u;}
inline constexpr std::uint32_t native_options_option4=0x19ECC,native_options_corner=0x2B10C,native_options_display=0x1120C,
    native_options_volume=0x4C770,native_options_sound_mode=0x4C810,native_options_slider=0x2B354;
struct NativeOptionsState {
    std::int8_t cursor=0;                  // 7C6B8
    std::int8_t row=0;                     // 789A4 (sound screen row)
    std::int8_t pause_page=0,pause_open=0; // 7C6BC, 7C83C (pause menu only)
    std::uint8_t vibration_pad=0;          // 78D55
    std::uint8_t repeat_left=0,repeat_right=0; // GP+D18, D19 (2A898)
    std::int16_t effects=0,music=0;        // 7B5BC (row 1 Sound Effect Volume, primary 0x52, managers 0/1), 7C86C (row 2 Music Volume, 0x53, manager 2)
    std::int16_t effects_saved=0,music_saved=0; // 7B5B8, 7C870
    std::int16_t sound_pitch=0;            // 7B5CE
    std::uint16_t gp_d14=0;                // GP+D14
    std::uint32_t mode=5;                  // 775F8
    std::uint32_t controller=2;            // 78DE4
    std::uint32_t vibration_seen=0;        // 7D304
    std::uint32_t clock_7ba80=0,clock_78afc=0;
    std::uint32_t fade_789cc=0;            // 789CC
    std::int32_t exit_timer=0;             // GP+57C = 77B74
    std::uint32_t pressed=0,released=0,held=0,direction=0; // 78E08, 78E04, 78E10, 78D90
    std::uint32_t pad_78e14=0,pad_78e2c=0,pad_78e34=0,pad_78e38=0; // the other words 12D74 clears
    std::int32_t motor=0,motor_step=0;     // 78DF8, 78DFC
    std::uint32_t word_78e0c=0;
    std::uint32_t sound_id=0,sound_volume=0; // 7B5C0, 7B5D0
    std::uint32_t vibration=0,vibration_saved=0;   // 7D314, 7D310 (primary 0x57)
    std::uint32_t toggle_571=0,toggle_571_saved=0; // 7C858, 7C854 (primary 0x571)
    std::uint32_t toggle_570=0,toggle_570_saved=0; // 7D2FC, 7D300 (primary 0x570)
    std::int32_t sound_mode=0,sound_mode_saved=0;  // 7BA8C, 7BA84 (primary 0x54)
    std::int32_t screen_x=0,screen_y=0;            // 77814, 77818 (primary 0x55 / 0x56)
    std::int32_t screen_x_saved=0,screen_y_saved=0;// GP+CB4, CB8
    std::int32_t repeat_left_count=0,repeat_right_count=0; // GP+D1C, D20
    std::uint32_t gp_d54=0,gp_d58=0;
    std::uint32_t mode_77600=0;
    std::uint32_t mode_78adc=0,word_7944c=0; // pause Quit Game -> Yes: 78ADC := 8 (24790: 2A2C8(1), 77600 := 2 title), 7944C := 1
    std::array<std::uint32_t,4> widths{};  // 2B488 widths of strings 134, 153, 122, 189 (x positions only)
};
namespace options_detail {
struct Run {
    NativeOptionsState& s;SelectedProgressImage& p;NativeAudioOptions& audio;NativeSaveMenuResult& out;
    void call(std::uint32_t pc,std::array<std::uint32_t,6> a={}){out.calls.push_back({pc,a});}
    void sound(std::uint32_t kind,std::uint32_t volume=0x7f){s.sound_id=9;s.sound_pitch=-1;s.sound_volume=volume;call(native_menu_sound,{0,kind});call(native_menu_sound_play);}
    void text(std::uint32_t id,std::uint32_t y){call(native_menu_text,{id,y});}
    void option(std::uint32_t id,std::uint32_t y,std::uint32_t value,std::uint32_t current,std::uint32_t dim,std::uint32_t x){
        call(native_menu_option,{id,y,value,current,dim,x});}
    void option4(std::uint32_t id,std::uint32_t y,std::uint32_t value,std::uint32_t current){call(native_options_option4,{id,y,value,current});}
    void both(unsigned at,std::uint8_t v){p.primary[at]=v;p.primary_known.set(at);p.backup[at]=v;p.backup_known.set(at);}
    void volume(std::uint32_t channel,std::int16_t value){native_audio_set_volume(audio,channel,value);
        call(native_options_volume,{channel,std::uint32_t(std::int32_t(value)),0x80});}
    void sound_mode(std::int32_t mode){audio.mode=std::uint32_t(mode);call(native_options_sound_mode,{std::uint32_t(mode)});}
    bool vib()const{return s.vibration_pad!=0||s.vibration_seen!=0;}
    // 12D74.
    void clear_pad(){s.held=s.pad_78e14=s.pressed=s.released=s.direction=s.pad_78e2c=s.pad_78e38=s.pad_78e34=0;}
    // 2A898: held-direction repeat counters, D18/D19 = counter >= 6 and odd, or a fresh left/right press.
    void repeat(){
        s.repeat_left_count=(s.direction&0x80)?s.repeat_left_count+1:0;
        s.repeat_right_count=(s.direction&0x20)?s.repeat_right_count+1:0;
        s.repeat_left=(s.repeat_left_count>=6&&(s.repeat_left_count&1))?1:0;
        s.repeat_right=(s.repeat_right_count>=6&&(s.repeat_right_count&1))?1:0;
        if(s.pressed&0x80)s.repeat_left=1;
        if(s.pressed&0x20)s.repeat_right=1;
    }
    // 2B354: a +-0x10 step per repeat, clamped 0..0x7F; returns "changed". Draws eight glyphs (one slider call here).
    bool slider(std::int16_t& v,std::uint32_t which,std::uint32_t y,bool active){
        bool changed=false;
        if(active){
            if(s.repeat_right&&v<0x7f){v=std::int16_t(std::uint16_t(v)+0x10);changed=true;}
            if(v>=0x80)v=0x7f;
            if(s.repeat_left&&v>0){v=std::int16_t(std::uint16_t(v)-0x10);changed=true;}
            if(v<0)v=0;
        }
        call(native_options_slider,{which,y,std::uint32_t(std::int32_t(v)),active?1u:0u});
        return changed;
    }
    // 2B4D8.
    void motor(){if(s.vibration){s.motor_step=-4;s.motor=0xff;}else{s.motor_step=0;s.motor=0;}}
    // 30030: the sound screen's saved values back (cancel).
    void restore_sound(){
        s.sound_mode=s.sound_mode_saved;both(0x54,std::uint8_t(s.sound_mode));
        s.effects=s.effects_saved;both(0x52,std::uint8_t(s.effects));
        s.music=s.music_saved;both(0x53,std::uint8_t(s.music));
        volume(2,s.music);volume(0,s.effects);volume(1,s.effects);sound_mode(s.sound_mode);
    }
    // 2B5EC: every working value back to what 2B520 saved (Triangle = cancel).
    void cancel(){
        s.motor_step=0;s.motor=0;
        s.vibration=s.vibration_saved;both(0x57,std::uint8_t(s.vibration));
        s.toggle_570=s.toggle_570_saved;both(0x570,std::uint8_t(s.toggle_570));
        s.toggle_571=s.toggle_571_saved;both(0x571,std::uint8_t(s.toggle_571));
        restore_sound();
        s.screen_x=s.screen_x_saved;both(0x55,std::uint8_t(s.screen_x));
        s.screen_y=s.screen_y_saved;both(0x56,std::uint8_t(s.screen_y));
        call(native_options_display);
    }
};
inline bool known(const SelectedProgressImage& p,std::initializer_list<unsigned> at){
    for(const auto a:at)if(!p.primary_known.test(a))return false;
    return true;}
}
// 4C770 x3 / 4C810 from primary 0x52 / 0x53 / 0x54 (LB, signed): the boot (100CC) and 33C34 load apply.
inline bool native_audio_options_from_primary(const SelectedProgressImage& p,NativeAudioOptions& a,std::string& error){
    if(!options_detail::known(p,{0x52,0x53,0x54})){error="Sound volume bytes primary 0x52..0x54 unknown";return false;}
    NativeAudioOptions next;next.known=true;
    native_audio_set_volume(next,0,std::int8_t(p.primary[0x52]));native_audio_set_volume(next,1,std::int8_t(p.primary[0x52]));
    native_audio_set_volume(next,2,std::int8_t(p.primary[0x53]));next.mode=std::uint32_t(std::int32_t(std::int8_t(p.primary[0x54])));
    a=next;error.clear();return true;
}
// 3418C (boot 106F0 and mode 1 enter 26398): default options into primary (not backup) and the engine; 77814 / 77818 := 0.
inline void native_options_defaults(SelectedProgressImage& p,NativeAudioOptions& a,std::int32_t& screenX,std::int32_t& screenY){
    const auto put=[&](unsigned at,std::uint8_t v){p.primary[at]=v;p.primary_known.set(at);};
    put(0x54,1);put(0x52,0x7f);put(0x53,0x7f);put(0x57,0);put(0x570,0);put(0x571,0);
    screenX=0;put(0x55,0);screenY=0;put(0x56,0);
    a.known=true;native_audio_set_volume(a,0,0x7f);native_audio_set_volume(a,1,0x7f);native_audio_set_volume(a,2,0x7f);a.mode=1;
}
// 2B520 (+ 2FF90): working and saved copies from primary 0x55..0x57 / 0x570 / 0x571 and from the sound engine.
inline bool native_options_open(NativeOptionsState& s,SelectedProgressImage& p,const NativeAudioOptions& audio,std::string& error){
    if(!options_detail::known(p,{0x55,0x56,0x57,0x570,0x571})){error="Options bytes primary 0x55..0x57 / 0x570 / 0x571 unknown";return false;}
    if(!audio.known){error="Sound engine volumes unknown";return false;}
    auto n=s;auto q=p;
    n.cursor=1;n.pause_open=0;n.pause_page=6;
    n.vibration_saved=n.vibration=q.primary[0x57];
    n.toggle_570_saved=n.toggle_570=q.primary[0x570];
    n.toggle_571_saved=n.toggle_571=q.primary[0x571];
    n.screen_x=n.screen_x_saved=std::int8_t(q.primary[0x55]);
    n.screen_y=n.screen_y_saved=std::int8_t(q.primary[0x56]);
    // 2FF90: 4C830 / 4C7CC(0, 0x80) / 4C7CC(2, 0x80), each stored as a signed byte into primary + backup and widened back.
    NativeAudioOptions a=audio;NativeSaveMenuResult none;options_detail::Run r{n,q,a,none};
    const auto mode=std::int8_t(audio.mode),effects=std::int8_t((audio.volume[0]*0x80u)>>7),music=std::int8_t((audio.volume[2]*0x80u)>>7);
    r.both(0x54,std::uint8_t(mode));n.sound_mode_saved=n.sound_mode=mode;
    r.both(0x52,std::uint8_t(effects));n.effects_saved=n.effects=effects;
    r.both(0x53,std::uint8_t(music));n.music_saved=n.music=music;
    n.exit_timer=0;n.word_78e0c=0;n.motor=0;n.motor_step=0;n.gp_d14=std::uint16_t(n.gp_d14|0x100);
    s=n;p=std::move(q);error.clear();return true;
}
// 2B698: mode 5 (title options) and the in-game pause menu (775F8 != 5: 7C83C == 0 the Paused list 7C6BC 5 Options / 6 Continue /
// 7 Quit Game, 0x11 the quit confirmation; 7C83C == 1 the same option pages as the title).
inline bool native_options_frame(NativeOptionsState& state,SelectedProgressImage& progress,NativeAudioOptions& audio,
    NativeSaveMenuResult& out,std::string& error){
    out.calls.clear();
    if(!options_detail::known(progress,{0x52,0x53,0x54,0x55,0x56,0x57,0x570,0x571})){error="Options bytes unknown";return false;}
    auto s=state;auto p=progress;auto a=audio;NativeSaveMenuResult o;options_detail::Run r{s,p,a,o};
    const auto finish=[&]{state=s;progress=std::move(p);audio=a;out=std::move(o);error.clear();return true;};
    std::uint32_t dim=4;
    const auto& w=s.widths;
    const std::int8_t first=(s.vibration_pad||s.vibration_seen)?1:2;
    if(s.cursor<first)s.cursor=first;
    if(s.mode==5&&(s.fade_789cc||s.exit_timer))r.clear_pad();
    const std::uint32_t top=s.mode==5?0x1e:0x14;   // var_s3
    r.repeat();
    if(s.controller==0){
        s.vibration_pad=0;s.vibration_seen=0;s.clock_7ba80=s.clock_78afc;r.text(127,0xa0);r.text(128,0xb4);return finish();}
    if(s.controller==1){
        s.vibration_pad=0;s.vibration_seen=0;s.clock_7ba80=s.clock_78afc;r.text(193,0xa0);return finish();}
    if(s.cursor!=1){s.word_78e0c=0;s.motor_step=0;s.motor=0;}
    const std::int8_t c0=s.cursor;
    if(s.mode!=5&&s.pause_open==0){
        r.text(140,0x36);                                          // "Paused"
        if(s.pause_page<8){
            r.option4(135,0xaa,5,std::uint32_t(std::int32_t(s.pause_page)));   // Options
            r.option4(150,0xbc,6,std::uint32_t(std::int32_t(s.pause_page)));   // Continue
            r.option4(147,0xce,7,std::uint32_t(std::int32_t(s.pause_page)));   // Quit Game
            if(s.pressed&0x10){s.pause_page=s.pause_page>=6?std::int8_t(std::uint8_t(s.pause_page)-1):7;r.sound(0);}
            if(s.pressed&0x40){s.pause_page=s.pause_page>=7?5:std::int8_t(std::uint8_t(s.pause_page)+1);r.sound(0);}
            if(s.pressed&0x4000){
                r.sound(1);
                if(s.pause_page==5){s.pause_open=1;s.gp_d14=std::uint16_t(s.gp_d14&0xfeffu);}
                else if(s.pause_page==6){r.clear_pad();s.pad_78e38|=8;}   // 27028 sees Start: the pause ends
                else if(s.pause_page==7){s.gp_d54=0;s.pause_page=0x11;}
                s.pressed=0;return finish();
            }
        }else if(s.pause_page==0x11){
            r.text(3,0xaa);r.text(202,0xbc);                       // "Are you sure" / "you want to Quit?"
            s.gp_d58=0;
            if((s.pressed&0x4000)||(s.pressed&8)){
                r.sound(1);
                if(s.gp_d54){s.mode_78adc=8;s.word_7944c=1;}
                else{s.pause_page=7;s.pad_78e38&=~0x4000u;}
            }
            r.option(201,0xce,1,s.gp_d54,1,0xe0);r.option(126,0xce,0,s.gp_d54,0,0x120);   // Yes / No
            if(s.pressed&0xa0){r.sound(0);s.gp_d54^=1;return finish();}
        }
        return finish();   // the motor / 7D304 tail and the closing title belong to the option pages only
    }else if(c0<first+10){
        s.gp_d54=0;
        if(c0>=8)s.cursor=first;
        std::uint32_t base4=0x3e;
        if(s.exit_timer==0){
            std::uint32_t y=0x3e;
            if(r.vib()){y=0x50;r.option(156,0x50,1,std::uint32_t(std::int32_t(s.cursor)),1,0xf8);}
            const auto cur=std::uint32_t(std::int32_t(s.cursor));
            r.option(155,y+0x12,2,cur,1,0xf8);r.option(154,y+0x24,3,cur,1,0xf8);r.option(186,y+0x36,4,cur,1,0xf8);
            r.option(9,y+0x48,5,cur,1,0xf8);r.option(36,y+0x5a,6,cur,1,0xf8);
            if(s.cursor==1&&r.vib()){
                dim=0;
                if(s.pressed&0xa0){s.vibration^=1;r.both(0x57,std::uint8_t(s.vibration));r.motor();r.sound(0);dim=0;}
            }
            if(r.vib()){r.option(134,0x50,1,s.vibration,dim,0x10e);r.option(132,0x50,0,s.vibration,dim,w[0]+0x118);}
            std::uint32_t dim2=4;
            if(s.cursor==2){
                if(s.pressed&0xa0){s.toggle_571^=1;r.both(0x571,std::uint8_t(s.toggle_571));r.sound(0);}
                dim2=0;
            }
            std::uint32_t y2=0x50;
            if(r.vib()){base4=0x50;y2=0x62;}
            r.option(153,y2,1,s.toggle_571,dim2,0x10e);r.option(129,y2,0,s.toggle_571,dim2,w[1]+0x118);
            std::uint32_t dim3=4;
            if(s.cursor==3){
                if(s.pressed&0xa0){s.toggle_570^=1;r.both(0x570,std::uint8_t(s.toggle_570));r.sound(0);}
                dim3=0;
            }
            r.option(153,base4+0x24,1,s.toggle_570,dim3,0x10e);r.option(129,base4+0x24,0,s.toggle_570,dim3,w[1]+0x118);
        }
        if((s.pressed&0x1000)&&s.mode!=5){r.sound(2);r.cancel();}   // pause options: Triangle = 2B5EC (24AFC does it in mode 5)
        const auto c=std::uint8_t(s.cursor);
        if(std::uint32_t(c)-1u>=3u){
            if((s.pressed&0x4000)&&std::int8_t(c)!=6){s.cursor=std::int8_t(c+10);r.sound(1);s.row=0;}
            else if((s.released&0x4000)&&s.cursor==6&&s.mode!=5){s.cursor=std::int8_t(std::uint8_t(s.cursor)+10);s.row=0;}  // Exit -> 0x10
        }
        if(s.pressed&0x10){
            s.cursor=std::int8_t(std::uint8_t(s.cursor)-1);r.sound(0);
            if(s.cursor<first)s.cursor=6;
            else if(s.cursor==1&&!s.vibration_pad&&!s.vibration_seen)s.cursor=std::int8_t(std::uint8_t(s.cursor)-1);
        }
        if(s.pressed&0x40){
            s.cursor=std::int8_t(std::uint8_t(s.cursor)+1);r.sound(0);
            bool over=s.cursor>6;
            if(s.cursor==1){if(!s.vibration_pad&&!s.vibration_seen)s.cursor=std::int8_t(std::uint8_t(s.cursor)+1);over=s.cursor>6;}
            if(over)s.cursor=first;
        }
        if(!(s.pressed&0x50)&&s.cursor==1&&!s.vibration_pad&&!s.vibration_seen)s.cursor=std::int8_t(std::uint8_t(s.cursor)-1);
        if(s.exit_timer==0)r.text(std::uint32_t(std::uint8_t(s.cursor))-1u<3u?12u:174u,0xec);
    }else{
        if(c0==0xf){
            r.text(10,0x78);r.text(174,0xec);
            if((s.held&0x80)&&s.screen_x>=-0x17)--s.screen_x;
            if((s.held&0x20)&&s.screen_x<0x18)++s.screen_x;
            if((s.held&0x10)&&s.screen_y>=-0xf)--s.screen_y;
            if((s.held&0x40)&&s.screen_y<0x10)++s.screen_y;
            r.both(0x55,std::uint8_t(s.screen_x));r.both(0x56,std::uint8_t(s.screen_y));
            r.call(native_options_corner,{0,0,0x1a,0x7f,0,0});
            r.call(native_options_corner,{0x1e2,0,0x1a,0x7f,0,0});o.calls.back().arg6=1;
            r.call(native_options_corner,{0,0xdf,0x1a,0x7f,0,0});o.calls.back().arg6=2;
            r.call(native_options_corner,{0x1e2,0xdf,0x1a,0x7f,0,0});o.calls.back().arg6=3;
            r.call(native_options_display);
            if(s.pressed&0x4000){s.cursor=std::int8_t(std::uint8_t(s.cursor)-10);r.sound(1);}
        }
        if(s.cursor==0xe){
            const auto row=std::uint32_t(std::int32_t(s.row));
            r.option(185,0x64-top,0,row,1,0xe0);r.option(184,0x78-top,1,row,1,0xe0);r.option(124,0x8c-top,2,row,1,0xe0);
            r.option4(152,0xaa-top,3,row);
            r.text(s.row==3?174u:12u,0xec);
            if(s.row==0){
                if(s.pressed&0x80){--s.sound_mode;r.sound(0);}
                if(s.pressed&0x20){++s.sound_mode;r.sound(0);}
                if(s.sound_mode>=3)s.sound_mode=0;
                dim=0;
                if(s.sound_mode<0)s.sound_mode=2;
                r.both(0x54,std::uint8_t(s.sound_mode));r.sound_mode(s.sound_mode);
            }
            const auto mode=std::uint32_t(s.sound_mode);
            r.option(122,0x64-top,0,mode,dim,0xf8);r.option(189,0x64-top,1,mode,dim,w[2]+0x102);
            r.option(31,0x64-top,2,mode,dim,w[2]+(w[3]+0x10c));
            if(s.row==1){
                const bool changed=r.slider(s.effects,0,0x78-top,true);r.both(0x52,std::uint8_t(s.effects));
                if(s.repeat_left||s.repeat_right){r.volume(0,s.effects);r.volume(1,s.effects);if(changed)r.sound(0);}
            }else r.slider(s.effects,0,0x78-top,false);
            if(s.row==2){
                const bool changed=r.slider(s.music,1,0x8c-top,true);r.both(0x53,std::uint8_t(s.music));
                if(s.repeat_left||s.repeat_right){r.volume(2,s.music);if(changed)r.sound(0,std::uint32_t(std::int32_t(s.music)));}
            }else r.slider(s.music,1,0x8c-top,false);
            if(s.pressed&0x4000){
                if(s.row==3){s.cursor=std::int8_t(std::uint8_t(s.cursor)-10);r.sound(1);}
                else if(s.row<3){s.row=3;r.sound(1);}
            }
            if((s.pressed&0x10)&&s.cursor!=0xb){
                r.volume(0,s.effects);r.volume(1,s.effects);r.volume(2,s.music);
                s.row=s.row==0?3:std::int8_t(std::uint8_t(s.row)-1);r.sound(0);
            }
            if((s.pressed&0x40)&&s.cursor!=0xb){
                r.volume(0,s.effects);r.volume(1,s.effects);r.volume(2,s.music);
                s.row=std::int8_t(std::uint8_t(s.row)+1);r.sound(0);
                if(s.row>=4)s.row=0;
            }
        }else if(s.cursor==0x10&&s.mode!=5){   // back to the Paused list
            r.sound(1);s.pause_open=0;s.cursor=first;s.gp_d14=std::uint16_t(s.gp_d14|0x100);
        }
        if(s.pressed&0x1000){
            if(s.cursor==0xe){r.restore_sound();s.pressed=0;s.cursor=std::int8_t(std::uint8_t(s.cursor)-10);}
            if(s.cursor==0xf){
                s.cursor=std::int8_t(std::uint8_t(s.cursor)-10);s.pressed=0;
                s.screen_x=s.screen_x_saved;r.both(0x55,std::uint8_t(s.screen_x));
                s.screen_y=s.screen_y_saved;r.both(0x56,std::uint8_t(s.screen_y));
                r.call(native_options_display);
            }
            r.sound(2);
        }
    }
    if(s.motor!=0){
        if(s.motor_step>0)s.motor_step=-0xff;
        s.motor+=s.motor_step;
        if(s.motor<0)s.motor=0;
    }
    if(s.vibration_pad==0&&s.vibration_seen!=0){
        if(s.clock_7ba80+10u<s.clock_78afc)s.vibration_seen=0;
    }else{s.clock_7ba80=s.clock_78afc;s.vibration_seen=s.vibration_pad;}
    if(s.mode!=5)r.text(140,0x36);
    else if(s.cursor!=0xe)r.text(135,0x30);
    return finish();
}
// 24AFC. finished = the countdown reached 2A2C8(1); the original then waits for the fade (789CC, 28734) and sets 775F8 := 2,
// 77600 := 2. The fade is cosmetic: the PC treats its start as its end, as the load menu's exit does.
inline bool native_options_check(NativeOptionsState& state,SelectedProgressImage& progress,NativeAudioOptions& audio,
    NativeSaveMenuResult& out,bool& finished,std::string& error){
    out.calls.clear();finished=false;
    if(state.fade_789cc){error="Options check with a running fade (789CC) not composed";return false;}
    auto s=state;auto p=progress;auto a=audio;NativeSaveMenuResult o;options_detail::Run r{s,p,a,o};
    if((s.pressed&0x1000)&&s.cursor<0xb&&s.exit_timer==0){s.exit_timer=10;r.sound(2);r.cancel();}
    if((s.released&0x4000)&&s.cursor==6&&s.exit_timer==0){r.sound(1);s.exit_timer=10;}
    if(s.exit_timer>=2){
        --s.exit_timer;
        if(s.exit_timer==1){r.call(native_menu_front_end_exit,{1});finished=true;}   // then 28734 -> 775F8 := 2, 77600 := 2
    }
    state=s;progress=std::move(p);audio=a;out=std::move(o);error.clear();return true;
}
// r607 item 89: the pause gates of 27028 at 2743C (mode 3, Start newly pressed): 2834C (28734 = GP+BD8 != 0 and GP+BDC < 0: the
// scene fade-in finished), 77610 != 2 (no save screen), signed byte 7C0E8 == 0 (the dialogue window is not open), primary byte 3
// (82423) != 3, 789B0 == 0 (no letterbox bars). Unknown words refuse the pause (counted by the caller).
// NATIVE POLICY: the native new game / load start skips mode 3's entry fade 2A2C8(2), leaving BD8 / BDC at the cleared 0 / 0; with
// no fade callback running (789CC == 0) the fade counts as finished. While a callback runs, 2834C decides exactly.
inline bool native_pause_fade_ready_2834c(std::uint32_t bd8,std::uint32_t bdc){return bd8!=0&&std::int32_t(bdc)<0;}
struct NativePauseGates {
    bool fade_known=false,primary3_known=false;
    std::uint32_t bd8=0,bdc=0,callback_789cc=0,control_77610=0,letterbox_789b0=0;
    std::int8_t dialogue_7c0e8=0;std::uint8_t primary3=0;
};
// 0 = allowed, else the first failing gate: 1 fade, 2 save screen, 3 dialogue, 4 primary[3], 5 letterbox, 6 unknown.
inline unsigned native_pause_gate_2743c(const NativePauseGates& g){
    if(!g.fade_known||!g.primary3_known)return 6;
    if(g.callback_789cc!=0&&!native_pause_fade_ready_2834c(g.bd8,g.bdc))return 1;
    if(g.control_77610==2)return 2;
    if(g.dialogue_7c0e8!=0)return 3;
    if(g.primary3==3)return 4;
    if(g.letterbox_789b0!=0)return 5;
    return 0;
}
}
