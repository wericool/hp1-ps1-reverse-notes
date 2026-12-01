#pragma once
// Native port of the original world-text WINDOW state machine, WITHOUT drawing:
//  - 0x52F44 boot projection, 0x52804 start (line split via the existing recovered wrap_original),
//  - 0x52FA8 per-frame update for the subset "no speech, no choice, no button page skip",
//  - 0x30498 letterbox counter [0x789B0] (the dialogue window is frozen until it reaches 32).
// Struct offsets are the original ones (0x7C0E8 dialogue, 0x7BA98 narration). Rendering calls (0x1A070,
// 0x19704 print/measure for drawing, 0x19F44/0x34450 prompt effects, 0x533A8 choice UI) are presentation
// only and are replaced by the native text renderer. Anything outside the proven subset REFUSES by name.
// r607 item 157: +5C0 / +5C4 / +5C8 ARE written by the ASL starters before 0x52804 (0xF2 0x52CA4 / 0x1E0 0x52D54: +5C0 = 4096,
// +5C4 = 0; 0x107 0x52DB4 / 0x167 0x52E0C: +5C0 = 0, +5C4 = 1, +5C8 = 0; narration 0xE8 / 0x1DF: +5C0 = +5C4 = 0). The caller sets
// them (native_text_prompt_words) before native_text_start. The choice UI 0x533A8 is ported in native_text_update (logic only;
// its two option icons 0x19F44 and the 0x4CDD0 / 0x4CD3C menu-move sound 9 are presentation).
#include "recovered_text.h"
#include "native-letterbox-packets.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
struct NativeTextWindow {
    bool layout_known=false;
    std::uint16_t source_x=0,source_y=0; // actual52804 stores +5A4/+5A6
    bool booted=false,dialogue=false; // dialogue: struct 0x7C0E8, otherwise narration 0x7BA98
    std::int8_t active=0;             // struct+0 (signed byte read by the AE predicate)
    std::uint8_t line_count=0,first_line=0,page_lines=0; // +1,+2,+3
    std::uint16_t close_flag=4096;    // +5A8 (boot 4096, start 0, finish sets nonzero)
    std::uint16_t press_latch=0;      // +5AA
    std::uint16_t pad_mask=0;         // +5AC
    std::uint32_t speech_group=0;     // +5B0
    std::int32_t speech_id=-1;        // +5B4
    std::uint32_t speech_countdown=0; // +5B8
    std::int32_t word_5c0=0;          // +5C0
    std::int16_t choice=0;            // +5C4 choice flag (Yes / No prompt)
    std::uint8_t choice_index=0;      // +5C8 selected option (0 = first, 1 = second)
    std::int16_t timer=0;             // +5C6
    std::uint8_t delay_5c9=0;         // +5C9
    std::uint32_t owner_ctx=0;        // +5CC
    // NATIVE voice model (replaces the audio-manager voice of 0x525EC/0x526EC/0x5279C): +5B4 stays -1 when no voice plays,
    // otherwise 0 (channel) while voice_frames_left > 0. The duration is supplied by the caller (NativeTextEnv::voice_frames).
    bool voice_active=false;std::uint32_t voice_sample=0;std::int32_t voice_frames_left=0;
    std::uint64_t native_voice_revision=0; // Windows event identity, never a source group/channel
    std::vector<std::vector<std::uint16_t>> lines; // +4+160*i glyph words (no NUL)
};
struct NativeTextStartEffects {
    bool scene_scalar_write=false;std::uint32_t scene_scalar_q12=0; // '$dd' prefix, dialogue window only
    bool narration_cancelled=false;                                  // '*' prefix on the narration window
    bool speech_start=false;std::uint32_t speech_sample=0; // explicit '#', including before narration '*'
};
enum class NativeTextVoiceObservation {Pending,Playing,Finished,Stopped};
struct NativeTextEnv {
    bool presentation_clock_known=false,mode_known=false;
    std::uint32_t presentation_clock=0,source_mode=0;
    bool modal_counter_known=false;std::uint32_t modal_counter=0; // actual789AC at52804
    std::uint32_t letterbox=0;     // [0x789B0]
    std::uint16_t batch_7ba6c=0;   // previous frame's final batch count
    std::uint32_t pad_78e10=0;     // source LW[0x78E10], including direction flags
    bool french_rule=false;        // [0x7D320]==1
    bool russian=false;
    // Voice clip length in logic-frame units (same unit as [0x7BA6C]) for bank 4 sample `sample`; false = unknown (refuse).
    bool (*voice_frames)(void* user,std::uint32_t sample,std::uint32_t& frames)=nullptr;void* voice_user=nullptr;
    bool native_speech=false;
    bool (*voice_observation)(void*,bool dialogue,std::uint64_t,NativeTextVoiceObservation&)=nullptr;
    void* observation_user=nullptr;
};
enum class NativeTextStep {Idle,Closed,Frozen,Counting,PageAdvanced,Finished};
struct NativeTextDrawObservation {
    bool draw_prompt=false;
    bool reached=false,layout_known=false,dialogue=false,choice=false,prompt_unresolved=false;
    std::uint16_t x=0,y=0;std::uint8_t choice_index=0;
    std::vector<std::vector<std::uint16_t>> lines;
};
inline bool observe_native_text_draw(const NativeTextWindow& w,NativeTextDrawObservation& out,std::string& error){
    if(std::size_t(w.first_line)+w.page_lines>w.lines.size()){error="World text draw page outside actual line owner";return false;}
    NativeTextDrawObservation next;next.reached=true;next.layout_known=w.layout_known;next.dialogue=w.dialogue;next.choice=w.choice!=0;next.choice_index=w.choice_index;
    next.prompt_unresolved=out.prompt_unresolved;next.draw_prompt=out.draw_prompt;
    next.x=w.source_x;next.y=std::uint16_t(std::uint32_t(w.source_y)+std::int32_t((int(w.choice?2:3)-int(w.page_lines))*15/2));
    for(unsigned n=0;n<w.page_lines;++n){auto line=w.lines[std::size_t(w.first_line)+n];line.push_back(0);next.lines.push_back(std::move(line));}
    out=std::move(next);return true;
}
inline void native_text_boot(NativeTextWindow& w,bool dialogue){ // source 0x52F44 (plus BSS-zero policy for never-written fields)
    w=NativeTextWindow{};w.booted=true;w.dialogue=dialogue;w.close_flag=4096;w.speech_id=-1;
}
inline NativeTextWindow native_text_booted(bool dialogue){NativeTextWindow w;native_text_boot(w,dialogue);return w;}
// The words each ASL starter writes before 0x52804 (see the header note). Returns false for a handler that is not a starter.
inline bool native_text_prompt_words(NativeTextWindow& w,std::uint32_t handler){
    {static const bool dbg=std::getenv("HP1_LOG_CHOICE")!=nullptr;if(dbg)std::printf("TEXT_PROMPT handler=%X dialogue=%d\n",unsigned(handler),int(w.dialogue));}
    if(handler==0x52CA4||handler==0x52D54){w.word_5c0=4096;w.choice=0;return true;}
    if(handler==0x52DB4||handler==0x52E0C){w.word_5c0=0;w.choice=1;w.choice_index=0;return true;}
    if(handler==0x52C58||handler==0x52CF4){w.word_5c0=0;w.choice=0;return true;}
    return false;
}
// 0x533A8 choice UI (only when +5C4 != 0), reading the HELD pad word [0x78E10]: left (0x80) with +5C8 == 0 -> +5C8 = 1, right (0x20)
// with +5C8 != 0 -> +5C8 = 0 (each with the menu sound 9, presentation), square (0x8000) with +5A8 == 0 -> +5A8 = +5C8 ? 8192 : 4096,
// the first option also stopping the voice (5279C: +5B4 != -1 -> stop; native voice model fields cleared, the PC voice backend
// is not stopped here - presentation).
inline void native_text_choice_ui(NativeTextWindow& w,std::uint32_t held){
    if(w.choice==0)return;
    {static const bool dbg=std::getenv("HP1_LOG_CHOICE")!=nullptr;static unsigned n=0;if(dbg&&(held||++n%60==1))std::printf("TEXT_CHOICE held=%u index=%u close=%u\n",unsigned(held),unsigned(w.choice_index),unsigned(w.close_flag));}
    if((held&0x80u)&&w.choice_index==0)w.choice_index=1;
    if((held&0x20u)&&w.choice_index!=0)w.choice_index=0;
    if((held&0x8000u)&&w.close_flag==0){
        if(w.choice_index)w.close_flag=8192;
        else{w.close_flag=4096;if(w.speech_id!=-1){w.speech_id=-1;w.speech_countdown=0;w.voice_active=false;w.voice_frames_left=0;}}
    }
}
inline bool native_text_start(NativeTextWindow& w,const std::vector<std::uint16_t>& glyphs,const NativeTextEnv& env,
    std::uint32_t owner_ctx,NativeTextStartEffects& fx,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!w.booted)return refuse("World text window not booted (0x52F44)");
    if(glyphs.empty()||glyphs.back()!=0)return refuse("World text string is not NUL terminated");
    std::size_t at=0;
    NativeTextStartEffects effects;
    bool voiceStarts=false;std::uint32_t voiceSample=0;std::uint32_t voiceFrames=0;
    if(glyphs[at]=='#'){ // 0x52580: hex id (value = acc*16 + (c>=0x3A?c-0x37:c-0x30)), consumes '#', the digits and one terminator glyph
        std::size_t n=0;std::uint32_t id=0;
        while(at+1+n<glyphs.size()){
            const auto c=glyphs[at+1+n];
            const bool digit=(c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f');
            if(!digit)break;
            id=(id<<4)|std::uint32_t(c>=0x3A?c-0x37:c-0x30);++n;
        }
        if(at+1+n>=glyphs.size()||n+2>=glyphs.size())return refuse("Voice prefix runs past the string");
        if(!env.voice_frames||!env.voice_frames(env.voice_user,id,voiceFrames))return refuse("Voice clip duration unknown for this sample (voice start 0x525EC not composed)");
        voiceStarts=true;voiceSample=id;at+=n+2;
        effects.speech_start=true;effects.speech_sample=id;
    }
    if(glyphs[at]=='$'){
        if(at+3>=glyphs.size())return refuse("World text '$' prefix truncated");
        if(w.dialogue){
            const auto d1=std::int32_t(glyphs[at+1]),d2=std::int32_t(glyphs[at+2]);
            effects.scene_scalar_write=true;
            effects.scene_scalar_q12=std::uint32_t(((d1-48)*10-48+d2))<<12; // 0x52900..0x52918
        }
        at+=3;
    }
    if(!w.dialogue&&glyphs[at]=='*'){ // 0x52924: narration cancel, returns before any layout
        if(env.native_speech&&voiceStarts){w.voice_active=true;w.voice_sample=voiceSample;w.voice_frames_left=0;w.speech_id=-1;}
        w.active=0;effects.narration_cancelled=true;fx=effects;error.clear();return true;
    }
    std::array<std::uint8_t,hp1_native::text::glyph_count> advance{};
    for(std::size_t i=0;i<advance.size();++i){const auto* m=hp1_native::text::glyph_metric(std::uint16_t(i),env.russian);if(!m)return refuse("World text glyph metric unavailable");advance[i]=m->advance;}
    hp1_native::text::OriginalWrap wrapped;
    const auto st=hp1_native::text::wrap_original(glyphs.data()+at,glyphs.size()-at,advance,env.french_rule,wrapped);
    if(st!=hp1_native::text::DecodeStatus::Ok)return refuse("World text wrap_original refused the string");
    if(wrapped.lines.empty()||wrapped.lines.size()>9)return refuse("World text line count outside 1..9");
    NativeTextWindow next=w;
    next.source_x=std::uint16_t(wrapped.lines.size()==1?(512u-wrapped.final_scanned_width)>>1:30u);
    next.layout_known=w.dialogue||env.modal_counter_known;
    next.source_y=std::uint16_t(w.dialogue||env.modal_counter!=0?206u:225u);
    next.lines.clear();for(const auto& l:wrapped.lines)next.lines.push_back(l.glyphs);
    next.active=1;next.line_count=std::uint8_t(next.lines.size());next.first_line=0;
    next.close_flag=0;next.press_latch=0;next.pad_mask=std::uint16_t(env.pad_78e10&0xF008u);next.delay_5c9=20;next.owner_ctx=owner_ctx;
    next.page_lines=next.choice?2:3;if(next.line_count<next.page_lines)next.page_lines=next.line_count;
    std::uint32_t timer=30;for(unsigned i=0;i<next.page_lines;++i)timer+=3u*std::uint32_t(next.lines[i].size());
    next.timer=std::int16_t(timer);
    if(voiceStarts){next.voice_active=true;next.voice_sample=voiceSample;next.voice_frames_left=env.native_speech?0:std::int32_t(voiceFrames);next.speech_id=env.native_speech?-1:0;}
    else if(!env.native_speech){next.voice_active=false;next.speech_id=-1;} // legacy diagnostic model; original no-'#' preserves speech
    w=std::move(next);fx=effects;error.clear();return true;
}
// 0x52FA8 update. Returns false (with reason) for any branch outside the proven subset.
inline bool native_text_update(NativeTextWindow& w,const NativeTextEnv& env,NativeTextStep& step,std::string& error,NativeTextDrawObservation* drawing=nullptr){
    if(drawing)*drawing={};
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!w.booted)return refuse("World text window not booted");
    {static const bool dbg=std::getenv("HP1_LOG_CHOICE")!=nullptr;static unsigned n2=0;if(dbg&&w.dialogue&&(env.pad_78e10||++n2%30==1))std::printf("TEXT_UPDATE pad=%u active=%d close=%u letterbox=%u choice=%d timer=%d\n",unsigned(env.pad_78e10),int(w.active),unsigned(w.close_flag),unsigned(env.letterbox),int(w.choice),int(w.timer));}
    if(w.active==0){step=NativeTextStep::Idle;error.clear();return true;}
    if(w.close_flag){w.active=0;step=NativeTextStep::Closed;error.clear();return true;}         // 0x52FD0..0x52FE0
    if(w.speech_countdown||w.speech_group)return refuse("World text speech retry/group state (0x5B8/0x5B0) is not composed");
    // Voice time passes every frame, also while the dialogue update is frozen by the bars.
    if(!env.native_speech&&w.voice_active)w.voice_frames_left-=std::int32_t(env.batch_7ba6c);
    if(env.letterbox<32&&w.dialogue){w.close_flag=0;w.press_latch=0;step=NativeTextStep::Frozen;error.clear();return true;} // 0x53040: sh zero [0x7C690],[0x7C692]    // 0x5301C: dialogue waits for the bars
    bool speechPlaying=false; // 0x526EC result: query of the voice channel
    if(env.native_speech&&w.native_voice_revision){
        NativeTextVoiceObservation observed;
        if(!env.voice_observation||!env.voice_observation(env.observation_user,w.dialogue,w.native_voice_revision,observed))return refuse("Native text voice observation lacks matching committed event");
        speechPlaying=observed==NativeTextVoiceObservation::Pending||observed==NativeTextVoiceObservation::Playing;
        w.voice_active=speechPlaying;w.speech_id=observed==NativeTextVoiceObservation::Playing?0:-1;w.voice_frames_left=0;
        if(speechPlaying)w.timer=0; // Pending holds the window; it is NOT observed playback.
    }else if(w.voice_active){
        if(w.voice_frames_left>0){speechPlaying=true;w.timer=0;} // 0x5306C..0x530B4: request update then timer := 0
        else{w.voice_active=false;w.speech_id=-1;}
    }
    if(w.word_5c0<0)return refuse("World text +5C0 negative branch (0x7C960 compare) is not composed");
    if(w.delay_5c9){w.press_latch=0;--w.delay_5c9;}
    else if(drawing&&w.dialogue&&(w.word_5c0>0||w.choice!=0)){
        // Actual5311C..5319C: mask0x10 (BIT4), then dialogue globals and mode3.
        // This is BEFORE page advance; even its finish path can emit a prompt.
        if(!env.mode_known||(env.source_mode==3&&!env.presentation_clock_known))drawing->prompt_unresolved=true;
        else drawing->draw_prompt=env.source_mode==3&&(env.presentation_clock&0x10u)!=0;
    }
    // Button read [0x78AFC]&0x10 is not supplied; the timer path below is the only one taken. A latched
    // press with +5C0>0 would page-skip: not composable without the input owner.
    if(w.press_latch&&w.word_5c0>0)return refuse("World text button page-skip path needs the input owner");
    const auto advancePage=[&]()->bool{ // 0x531E8
        const int remaining=int(w.line_count)-int(w.first_line);
        if(int(w.page_lines)>=remaining){ // 0x5329C finish
            w.close_flag=w.timer>0?w.press_latch:std::uint16_t(4096);w.timer=0;step=NativeTextStep::Finished;return true;
        }
        w.first_line=std::uint8_t(w.first_line+w.page_lines);w.press_latch=0;
        if(w.timer<=0){
            const int rest=int(w.line_count)-int(w.first_line);
            if(rest<int(w.page_lines))w.page_lines=std::uint8_t(rest);
            w.timer=30;
            for(unsigned i=0;i<w.page_lines;++i){
                const auto index=std::size_t(w.first_line)+i;
                if(index>=w.lines.size())return false;
                std::uint32_t width=0; // 0x19704: sum of glyph advances
                for(const auto g:w.lines[index]){const auto* m=hp1_native::text::glyph_metric(g,env.russian);if(!m)return false;width+=m->advance;}
                w.timer=std::int16_t(std::uint32_t(std::uint16_t(w.timer))+2u*width);
            }
        }
        // Falls into the draw path (block_39): the timer is decremented in the SAME update (0x53364..0x53384).
        if(drawing&&!observe_native_text_draw(w,*drawing,error))return false;
        if(w.timer>0)w.timer=std::int16_t(std::uint16_t(w.timer)-env.batch_7ba6c);
        step=NativeTextStep::PageAdvanced;return true;
    };
    // Every draw path (0x532D0 .. 0x53388) ends in the choice UI 0x533A8; the finish path (0x5329C -> 0x53390) skips it.
    if(w.timer>0){ // 0x531C0 -> 0x532D0 .. 0x53364: counting (drawing omitted)
        if(drawing&&!observe_native_text_draw(w,*drawing,error))return false;
        w.timer=std::int16_t(std::uint16_t(w.timer)-env.batch_7ba6c);step=NativeTextStep::Counting;native_text_choice_ui(w,env.pad_78e10);error.clear();return true;
    }
    if(w.choice!=0){if(drawing&&!observe_native_text_draw(w,*drawing,error))return false;step=NativeTextStep::Counting;native_text_choice_ui(w,env.pad_78e10);error.clear();return true;} // 0x531D0 -> 0x532E0: no page change
    if(speechPlaying){if(drawing&&!observe_native_text_draw(w,*drawing,error))return false;step=NativeTextStep::Counting;native_text_choice_ui(w,env.pad_78e10);error.clear();return true;} // s0!=0: draw path only
    if(!advancePage())return refuse("World text page advance failed (glyph metric/line index)");
    if(step==NativeTextStep::PageAdvanced)native_text_choice_ui(w,env.pad_78e10);
    error.clear();return true;
}
}
