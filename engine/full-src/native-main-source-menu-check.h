#include "native-mode-camera-return.h"
#include "native-modal-primary-input.h"
#pragma once
#include "native-pc-session.h"
#include "native-pause-release.h"
#include "native-sdk-pad-window.h"
#include "renderer_d3d11.h"
#include <windows.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
namespace hp1native {
// Own-HWND test input only. No game field, frame clock or source state writes.
class NativeMainSourceMenuCheck {
    enum class Phase {WaitGame,Opening,Paused,DownHeld,FocusEnter,FocusHold,FocusResume,Holding,Closing,Resumed,SaveOpening,SaveHeld,SaveClosing,SaveResumed,CrossHeld,CrossRelease,Done};
    Phase phase_=Phase::WaitGame;
    std::filesystem::path out_;
    std::chrono::steady_clock::time_point began_=std::chrono::steady_clock::now();
    std::uint64_t pause_frame_=0,down_frame_=0,resume_frame_=0,actor_frame_=0,actor_clock_=0;
    NativeAudioVoiceId paused_clock_;std::vector<std::pair<NativeAudioVoiceId,std::uint64_t>> paused_menu_;
    bool focus_checked_=false;NativeSourceAudioOutputSnapshot focus_voices_;NativeSourceAudioRuntimeSnapshot focus_runtime_;std::chrono::steady_clock::time_point focus_at_;
    std::uint64_t cross_ordinal_=0,cross_room_=0,cross_audio_=0,cross_prefix_=0,cross_tail_=0;unsigned cross_checks_=0;
    unsigned held_irq_=0,checks_=0;int prior_page_=0;bool captured_=false,menu_playing_=false;
    void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("Source menu input check: ")+why);}
    static void key(HWND window,unsigned code,bool down){if(!PostMessageW(window,down?WM_KEYDOWN:WM_KEYUP,code,down?0:LPARAM(0xc0000000u)))throw std::runtime_error("Source menu own-window input enqueue failed");}
public:
    explicit NativeMainSourceMenuCheck(std::filesystem::path out):out_(std::move(out)){}
    bool holding_focus_loss()const noexcept{return phase_==Phase::FocusEnter||phase_==Phase::FocusHold;}
    void before_messages(HWND window,NativePcSession* session,unsigned downKey){
        if(phase_==Phase::Done)return;
        if(std::chrono::steady_clock::now()-began_>std::chrono::seconds(180))throw std::runtime_error("Source menu input check timed out");
        if(!session||session->front_end()||!session->world())return;
        NativeSourceAudioRuntimeSnapshot runtime;std::string error;
        if(!session->world()->source_audio_runtime_snapshot(runtime,error))return;
        const auto* pause=session->pause_menu();const auto frame=runtime.published_frames;
        switch(phase_){
        case Phase::WaitGame:
            if(session->completed_frames()>=30){key(window,VK_RETURN,true);phase_=Phase::Opening;std::cout<<"SOURCE_MENU_INPUT action=Start_down source_frame="<<frame<<'\n';}
            break;
        case Phase::Opening:
            if(pause){key(window,VK_RETURN,false);phase_=Phase::Paused;pause_frame_=frame;actor_frame_=session->completed_frames();actor_clock_=session->actor_clock()->value;prior_page_=pause->pause_page;
                paused_clock_=runtime.clock_voice;NativeSourceAudioOutputSnapshot started;require(session->world()->source_audio_output_snapshot(started,error),"actual menu voice cursor at opening");
                for(const auto& voice:started.voices)if(!voice.clock&&!voice.stream&&voice.prepared.bank==0)paused_menu_.push_back({voice.prepared.native_voice,voice.prepared.native.samples_played});
                std::cout<<"SOURCE_MENU_INPUT action=pause_opened source_frame="<<frame<<" actor_frame="<<actor_frame_<<'\n';}
            break;
        case Phase::Paused:
            if(frame>=pause_frame_+4){
                NativeSourceAudioOutputSnapshot output;require(session->world()->source_audio_output_snapshot(output,error),"actual paused native graph available");
                for(const auto& voice:output.voices)if(!voice.clock&&!voice.stream&&voice.prepared.bank==0&&voice.prepared.native.playback_admitted&&!voice.prepared.native.paused&&!voice.prepared.native.source_pitch_zero)
                    for(const auto& old:paused_menu_)if(old.first.owner==voice.prepared.native_voice.owner&&old.first.value==voice.prepared.native_voice.value&&voice.prepared.native.samples_played>old.second)menu_playing_=true;
                require(menu_playing_,"pause-immune bank0 PCM actually advances while game is paused");
                if(const auto* input=session->source_modal_primary_input()){
                    require(input->returned&&input->control==1&&input->before.visited==input->after.visited&&input->before.last_ordinal==input->after.last_ordinal,"actual27724 updates source input without changing actor visitation metadata");
                    const auto* process=session->process_snapshot();
                    require(process&&!process->step_open&&!process->loop_open&&process->batch_index_7ba6c==input->batch_index,"paused input consumes retained batch without actor/process admission");
                    std::cout<<"SOURCE_MODAL_PRIMARY_INPUT_OWNER checks=2 failures=0 calls="<<input->total_calls<<" retained_batch="<<input->batch_index<<" actor_metadata_unchanged=1 source_fields_forced=0\n";
                    const auto* camera=session->world()->source_mode_camera_return();
                    require(camera&&camera->returned&&!camera->actor_path&&camera->source_call==0x2772c&&camera->source_return==0x27734&&camera->modal_calls>0,"actual paused27724 returns through camera2772C");
                    require(camera->actor_quantum==session->actor_clock()->last_quantum&&camera->after.quantum==camera->before.quantum,"camera source return never advances the paused actor quantum");
                    std::cout<<"SOURCE_MODE_CAMERA_OWNER checks=2 failures=0 calls="<<camera->total_calls<<" actor_calls="<<camera->actor_calls<<" modal_calls="<<camera->modal_calls<<" actor_epochs_forced=0\n";

                }
                held_irq_=runtime.irq_counter;
                if(std::getenv("HP1_SOURCE_PAUSE_RELEASE_INPUT_CHECK")){
                    require(pause&&pause->pause_page==6,"actual Continue selected before Cross hold");
                    key(window,VK_SPACE,true);phase_=Phase::CrossHeld;break;
                }
                if(std::getenv("HP1_SOURCE_AUDIO_FOCUS_INPUT_CHECK")&&!focus_checked_){
                    require(PostMessageW(window,WM_KILLFOCUS,0,0)!=0,"own HWND focus loss posted");phase_=Phase::FocusEnter;break;
                }
                key(window,downKey,true);down_frame_=frame;phase_=Phase::DownHeld;
                std::cout<<"SOURCE_MENU_INPUT action=Down_down source_frame="<<frame<<" IRQ="<<held_irq_<<" menu_PCM_advancing=1\n";
            }
            break;
        case Phase::CrossHeld:{
            const auto* r=session->source_pause_release();if(!r||r->returned)break;
            const auto* room=session->world()->source_room_bank_frame();const auto* prefix=session->source_main_pad_prefix();const auto* pad=session->source_pad_window();
            require(room&&prefix&&pad,"modal receipt has actual mode owners");
            if(!cross_ordinal_){cross_ordinal_=r->ordinal;cross_room_=room->frames;cross_audio_=frame;cross_prefix_=prefix->total_polls;cross_tail_=pad->completed_windows;}
            require(r->ordinal==cross_ordinal_&&room->frames==cross_room_&&frame==cross_audio_&&prefix->total_polls==cross_prefix_&&pad->completed_windows==cross_tail_,"Cross wait retains one CPU/room/audio/prefix/tail epoch");
            require(session->completed_frames()==actor_frame_&&session->actor_clock()->value==actor_clock_,"Cross wait retains paused actors");++cross_checks_;
            if(r->iterations>=5){key(window,VK_SPACE,false);phase_=Phase::CrossRelease;}
            break;
        }
        case Phase::CrossRelease:{
            const auto* r=session->source_pause_release();if(!r||!r->returned)break;
            require(r->ordinal==cross_ordinal_&&!(r->held&0x4000)&&r->polls==r->iterations+1&&r->waits==r->iterations&&r->iterations>=6,"real released input completes final inner VSync");
            require(!pause&&session->source_pad_window()->modal.closed,"actual Continue returned after closing modal window");
            resume_frame_=frame;phase_=Phase::Resumed;
            std::cout<<"SOURCE_PAUSE_RELEASE_INPUT_OWNER checks="<<cross_checks_<<" failures=0 ordinal="<<r->ordinal<<" polls="<<r->polls<<" iterations="<<r->iterations<<" waits="<<r->waits<<" own_window_keyboard=1 same_mode=1 source_fields_forced=0\n";
            break;
        }
        case Phase::FocusEnter:{
            NativeSourceAudioOutputSnapshot output;require(session->world()->source_audio_output_snapshot(output,error),"actual whole graph at focus loss");
            bool all=true;for(const auto& voice:output.voices)all=all&&voice.prepared.native.paused;
            if(!all)break;
            focus_voices_=std::move(output);focus_runtime_=runtime;focus_at_=std::chrono::steady_clock::now();phase_=Phase::FocusHold;
            std::cout<<"SOURCE_FOCUS_INPUT action=frozen source_frame="<<frame<<" voices="<<focus_voices_.voices.size()<<'\n';break;
        }
        case Phase::FocusHold:
            if(std::chrono::steady_clock::now()-focus_at_>=std::chrono::milliseconds(160)){
                NativeSourceAudioOutputSnapshot output;require(session->world()->source_audio_output_snapshot(output,error),"retained native graph while unfocused");
                require(runtime.published_frames==focus_runtime_.published_frames&&runtime.tick==focus_runtime_.tick&&runtime.irq_counter==focus_runtime_.irq_counter,"focus loss freezes source frames/tick/IRQ without source writes");
                require(output.voices.size()==focus_voices_.voices.size(),"focus loss retains all source native voices");unsigned zero=0,menu=0;
                for(const auto& old:focus_voices_.voices){const auto found=std::find_if(output.voices.begin(),output.voices.end(),[&](const auto& voice){return voice.prepared.native_voice.owner==old.prepared.native_voice.owner&&voice.prepared.native_voice.value==old.prepared.native_voice.value;});
                    require(found!=output.voices.end(),"same native ID retained through focus pause");const auto& a=old.prepared;const auto& b=found->prepared;
                    require(b.native.paused&&b.native.samples_played==a.native.samples_played&&b.processing.envelope_frames==a.processing.envelope_frames&&b.native.source_pitch_zero==a.native.source_pitch_zero,"actual cursor/envelope frozen independently of source pitch0");
                    if(b.native.source_pitch_zero){++zero;}
                    if(!found->clock&&!found->stream&&b.bank==0){++menu;}
                }
                require(zero&&menu,"focus probe includes game-paused source voices AND pause-immune menu voice");
                require(PostMessageW(window,WM_SETFOCUS,0,0)!=0,"own HWND focus regain posted");phase_=Phase::FocusResume;
                std::cout<<"SOURCE_FOCUS_INPUT action=resume_posted source_frame="<<frame<<" frozen_zero_voices="<<zero<<" frozen_menu_voices="<<menu<<'\n';
            }
            break;
        case Phase::FocusResume:{
            NativeSourceAudioOutputSnapshot output;require(session->world()->source_audio_output_snapshot(output,error),"retained graph after focus regain");
            bool all=true;for(const auto& voice:output.voices)all=all&&!voice.prepared.native.paused;if(!all)break;
            require(session->pause_menu()!=nullptr,"focus resume preserves original GAME pause");
            for(const auto& old:focus_voices_.voices){const auto found=std::find_if(output.voices.begin(),output.voices.end(),[&](const auto& voice){return voice.prepared.native_voice.owner==old.prepared.native_voice.owner&&voice.prepared.native_voice.value==old.prepared.native_voice.value;});require(found!=output.voices.end()&&found->prepared.native.source_pitch_zero==old.prepared.native.source_pitch_zero,"focus resume preserves SAME voice/source pitch0 state");}
            focus_checked_=true;key(window,downKey,true);down_frame_=frame;phase_=Phase::DownHeld;
            std::cout<<"SOURCE_FOCUS_INPUT_OWNER failures=0 actual_WM_focus=1 same_native_IDs=1 cursors_and_envelopes_frozen=1 game_pause_preserved=1 source_fields_forced=0\n";break;
        }
        case Phase::DownHeld:
            // With the source SDK receiver, this host key first arrives in
            // the current tail's open window and is consumed by the following
            // mode. Retain the one-frame expectation for legacy direct input.
            if(frame>down_frame_+(session->source_pad_window()?2u:0u)){require(pause&&pause->pause_page!=prior_page_,"real options selection changed from keyboard direction");key(window,downKey,false);phase_=Phase::Holding;}
            break;
        case Phase::Holding:
            if(frame>=pause_frame_+18){
                require(pause!=nullptr,"original pause remains open");require(session->completed_frames()==actor_frame_&&session->actor_clock()->value==actor_clock_,"game actors and clock stayed frozen while audio mode iterations continued");
                require(runtime.irq_counter==held_irq_,"actual native source clock IRQ stayed frozen during game pause");
                key(window,VK_RETURN,true);phase_=Phase::Closing;
                std::cout<<"SOURCE_MENU_INPUT action=Start_resume source_frame="<<frame<<" actor_frame="<<actor_frame_<<" IRQ="<<held_irq_<<'\n';
            }
            break;
        case Phase::Closing:
            if(!pause){key(window,VK_RETURN,false);resume_frame_=frame;phase_=Phase::Resumed;}
            break;
        case Phase::Resumed:
            if(frame>=resume_frame_+8){require(!pause&&session->completed_frames()>actor_frame_,"game updates resumed after original pause control return");require(runtime.irq_counter>held_irq_,"SAME native source clock IRQ resumed");require(runtime.clock_voice.owner==paused_clock_.owner&&runtime.clock_voice.value==paused_clock_.value,"source clock retained SAME native ID across game pause");phase_=Phase::Done;
                std::cout<<"SOURCE_MENU_INPUT action=resumed source_frame="<<frame<<" actor_frame="<<session->completed_frames()<<" IRQ="<<runtime.irq_counter<<" game_fields_forced=0\n";}
            if(phase_==Phase::Done&&std::getenv("HP1_SOURCE_AUDIO_SAVE_INPUT_CHECK")){
                require(session->diagnostic_open_save_screen(error),"explicit diagnostic calls genuine1EC save-screen producer");pause_frame_=frame;phase_=Phase::SaveOpening;
                std::cout<<"SOURCE_SAVE_AUDIO_INPUT diagnostic_open=1 source_frame="<<frame<<'\n';
            }
            break;
        case Phase::SaveOpening:
            if(session->world()->save_menu()&&frame>pause_frame_+4){held_irq_=runtime.irq_counter;pause_frame_=frame;actor_frame_=session->completed_frames();phase_=Phase::SaveHeld;}
            break;
        case Phase::SaveHeld:
            if(frame>=pause_frame_+10){require(session->world()->save_menu()!=nullptr,"diagnostic save screen remains open");require(runtime.irq_counter==held_irq_&&session->completed_frames()==actor_frame_,"save screen pauses source clock and actors while source audio continues");key(window,'E',true);phase_=Phase::SaveClosing;}
            break;
        case Phase::SaveClosing:
            if(!session->world()->save_menu()){key(window,'E',false);resume_frame_=frame;phase_=Phase::SaveResumed;}
            break;
        case Phase::SaveResumed:
            if(frame>=resume_frame_+8){require(runtime.irq_counter>held_irq_&&session->completed_frames()>actor_frame_,"save-screen source resume restores same running world");phase_=Phase::Done;std::cout<<"SOURCE_SAVE_AUDIO_OWNER checks=3 failures=0 diagnostic_open=1 real_keyboard_close=1 actors_and_IRQ_frozen_then_resumed=1 source_fields_forced=0\n";}
            break;
        case Phase::Done:break;
        }
    }
    void observe(const NativePcSession* session,RendererD3D11& renderer){
        if(captured_||!session||!session->pause_menu()||!session->pause_screen()||session->pause_screen()->calls.empty())return;
        std::vector<std::uint8_t> pixels;std::uint32_t width=0,height=0;std::string error;
        require(renderer.readback_rgba(pixels,width,height,error),"actual composed pause screen readback");
        std::ofstream file(out_/"pause.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));
        std::ofstream meta(out_/"pause.rgba.json");meta<<"{\"width\":"<<width<<",\"height\":"<<height<<"}\n";
        require(bool(file)&&bool(meta),"pause capture saved");captured_=true;
    }
    void finish(){require(phase_==Phase::Done&&captured_&&menu_playing_,"complete own-window input, pause sound and resume cycle");std::cout<<"SOURCE_MENU_INPUT_OWNER checks="<<checks_<<" failures=0 own_window_keyboard=1 actors_frozen=1 menu_PCM_advancing=1 clock_IRQ_frozen_and_resumed=1 source_fields_forced=0 manual_acoustic_acceptance=not_claimed\n";}
};
}
