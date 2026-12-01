#pragma once
#include "native-main-gpu-pause-check.h"
#include "native-save-storage.h"
#include "native-main-memorychest141-approach.h"
namespace hp1native {
// Optional Main-owned HWND keyboard route. Reads actual owners;never opens a
// save screen directly or writes an actor,progress,clock or transition field.
class NativeMainGpuMemoryChestCheck {
    enum class Phase {Wait,Move,Settle,Interact,Ready,Held,Released,Saving,Resume,Done};
    Phase phase_=Phase::Wait;std::filesystem::path out_;std::chrono::steady_clock::time_point began_=std::chrono::steady_clock::now();
    unsigned checks_=0,stable_=0,action_=0,key_=0,write_frames_=0;std::uint64_t seen_=UINT64_MAX,cpu_=0,actor_=0,resume_=0,write_seen_=UINT64_MAX;
    std::uint32_t clock_=0,time_=0,irq_=0;bool irq_known_=false,captured_=false;SelectedSaveSlots initial_;std::vector<std::uint8_t> initial_bytes_;
    std::optional<NativeMainMemoryChest141Approach> m141_;
    unsigned held_directions_=0;
    void directions(HWND w,const std::array<unsigned,4>& codes,unsigned next){
        for(unsigned i=0;i<codes.size();++i)if(((held_directions_^next)>>i)&1u)key(w,codes[i],(next>>i)&1u);
        held_directions_=next;
    }
    void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("Main MemoryChest check: ")+why);}
    std::vector<std::uint8_t> bytes(){std::ifstream f(out_/"working.sav",std::ios::binary);require(bool(f),"isolated save available");return {std::istreambuf_iterator<char>(f),{}};}
    void key(HWND w,unsigned code,bool down){require(PostMessageW(w,down?WM_KEYDOWN:WM_KEYUP,code,down?0:LPARAM(0xc0000000u))!=0,"own HWND key queued");}
    std::uint32_t played(const NativePcSession& s){const auto& p=*s.world()->progress();std::uint32_t value=0;for(unsigned j=0;j<4;++j){require(p.primary_known[0x56c+j],"actual played time known");value|=std::uint32_t(p.primary[0x56c+j])<<(8*j);}return value;}
    std::array<std::int32_t,3> pose(const NativePcSession& s,const std::filesystem::path& gam,bool* controlled=nullptr){
        NativeActorUpdateOrder order;NativeActorVmSnapshot a;std::string error;const auto* w=s.world();require(w->actor_pools()&&w->snapshot_actor_update_order(order,error),"current actor order");const auto primary=w->actor_pools()->shared_words[9][1];const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});require(primary&&found!=order.normal.end()&&w->snapshot_actor_vm(gam,found->record_index,a,error),"actual primary snapshot");
        if(controlled){const auto* g=w->actor_globals();const auto* d=w->dialogue_window();*controlled=g&&d&&a.state.local_count>63&&!g->values[4]&&!g->values[12]&&!g->script_frame_counter&&!a.state.locals[63]&&!d->active;}return a.state.position_q12;
    }
public:
    explicit NativeMainGpuMemoryChestCheck(std::filesystem::path out):out_(std::move(out)){std::string error;require(read_native_save_file(out_/"working.sav",initial_,error)==NativeSaveFileStatus::Ok,"valid original checkpoint");initial_bytes_=bytes();
        if(std::getenv("HP1_SOURCE_GPU_MEMORYCHEST_M141")){
            require(NativeMainMemoryChest141Approach::checkpoint(initial_.bytes[0],2),"valid post-cloak M141 source slot at entrance 2");
            m141_.emplace(out_);
        }
    }
    bool done()const noexcept{return phase_==Phase::Done;}
    bool m141_complete()const noexcept{return m141_.has_value()&&done()&&captured_;}
    void before_messages(HWND window,NativePcSession* s,unsigned forward,unsigned left,unsigned back,unsigned right,const std::filesystem::path& gam){
        if(done())return;
        require(std::chrono::steady_clock::now()-began_<std::chrono::seconds(m141_?600:180),"bounded ordinary keyboard save route");
        if(!s||s->front_end()||!s->world())return;
        require(s->world()->entry()->filename==(m141_?"T1L4M001.WAD":"T1L1M004.WAD"),"actual source checkpoint scene");const auto* cpu=s->world()->source_cpu_frame();if(!cpu||!cpu->published)return;
        const auto* menu=s->world()->save_menu();
        if(menu&&phase_!=Phase::Interact){require(s->completed_frames()==actor_&&s->actor_clock()->value==clock_&&played(*s)==time_,"actual save holds actors/clock/time");if(irq_known_){NativeSourceAudioRuntimeSnapshot r;std::string error;require(s->world()->source_audio_runtime_snapshot(r,error)&&r.irq_counter==irq_,"source save audio IRQ remains paused");}if(menu->state==18&&write_seen_!=cpu->ordinal){write_seen_=cpu->ordinal;++write_frames_;}}
        switch(phase_){
        case Phase::Wait:
            if(m141_){
                if(seen_!=cpu->ordinal&&s->completed_frames()>=10){
                    seen_=cpu->ordinal;
                    bool interact=false;
                    const auto next=m141_->input(*s,gam,interact);
                    directions(window,{forward,left,back,right},next);
                    if(interact){key(window,'X',true);cpu_=cpu->ordinal;phase_=Phase::Interact;}
                }
                break;
            }
            if(seen_!=cpu->ordinal){seen_=cpu->ordinal;bool controlled=false;const auto p=pose(*s,gam,&controlled);stable_=s->completed_frames()>=120&&controlled?stable_+1:0;if(stable_>=30){require(p[0]==28672&&p[2]==83968,"original checkpoint spawn");key(window,forward,true);phase_=Phase::Move;std::cout<<"MEMORYCHEST_MAIN_WALK_START update="<<s->completed_frames()<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" own_window_keyboard=1\n";}}break;
        case Phase::Move:if(pose(*s,gam)[2]>=85240){key(window,forward,false);cpu_=cpu->ordinal;phase_=Phase::Settle;}break;
        case Phase::Settle:if(cpu->ordinal>=cpu_+3){key(window,'X',true);phase_=Phase::Interact;}break;
        case Phase::Interact:
            if(m141_&&!menu&&cpu->ordinal>cpu_+180)throw std::runtime_error("MemoryChest151 source 1EC did not open after Square");
            if(menu){key(window,'X',false);actor_=s->completed_frames();clock_=s->actor_clock()->value;time_=played(*s);cpu_=cpu->ordinal;phase_=Phase::Ready;std::cout<<"MEMORYCHEST_MAIN_NATURAL_OPEN update="<<actor_<<" diagnostic_open_used=0 own_window_keyboard=1\n";}break;
        case Phase::Ready:if(cpu->ordinal>=cpu_+3){if(!irq_known_){NativeSourceAudioRuntimeSnapshot r;std::string error;require(s->world()->source_audio_runtime_snapshot(r,error),"actual paused audio available");irq_=r.irq_counter;irq_known_=true;}require(menu,"save menu remains open");const unsigned keys[]{VK_SPACE,left,VK_SPACE};require(action_<std::size(keys),"bounded save action list");key_=keys[action_];key(window,key_,true);cpu_=cpu->ordinal;phase_=Phase::Held;}break;
        case Phase::Held:if(cpu->ordinal>cpu_){key(window,key_,false);cpu_=cpu->ordinal;phase_=Phase::Released;}break;
        case Phase::Released:if(cpu->ordinal>=cpu_+2){require(menu,"save selection did not exit early");if(action_==0)require(menu->state==4&&!menu->choice_938,"Cross opens original overwrite question with No");if(action_==1)require(menu->state==4&&menu->choice_938==1,"keyboard Left selects Yes");++action_;cpu_=cpu->ordinal;phase_=action_==3?Phase::Saving:Phase::Ready;}break;
        case Phase::Saving:if(!menu){require(write_frames_==1&&bytes()!=initial_bytes_,"exactly one observed source write frame and changed file");SelectedSaveSlots saved;std::string error;require(read_native_save_file(out_/"working.sav",saved,error)==NativeSaveFileStatus::Ok&&native_save_slot_valid(saved.bytes[0]),"valid real written save");require(saved.bytes[0]!=initial_.bytes[0]&&saved.bytes[1]==initial_.bytes[1]&&saved.bytes[2]==initial_.bytes[2],"only selected slot changes");if(m141_)require(NativeMainMemoryChest141Approach::checkpoint(saved.bytes[0],26),"M141 book151 wrote checkpoint26 and retained bits9/97");
            resume_=s->completed_frames();phase_=Phase::Resume;}break;
        case Phase::Resume:if(s->completed_frames()>=resume_+4){NativeSourceAudioRuntimeSnapshot r;std::string error;require(s->world()->source_audio_runtime_snapshot(r,error)&&r.irq_counter>irq_&&played(*s)>time_&&s->actor_clock()->value>clock_,"actual game and source IRQ resume after keyboard save");phase_=Phase::Done;}break;
        case Phase::Done:break;
        }
    }
    void observe(const NativePcSession* s,RendererD3D11& renderer){
        if(captured_||phase_!=Phase::Ready||action_||!s||!s->world()->save_menu())return;
        const auto* cpu=s->world()->source_cpu_frame();const auto* gpu=renderer.source_game_frame();if(!cpu||!cpu->published||!cpu->save_menu_checked||cpu->save_menu_sprites!=3||cpu->ordinal<cpu_+3||!gpu||gpu->cpu_ordinal!=cpu->ordinal||s->presentation_pending())return;
        std::vector<std::uint8_t> rgba,source;std::uint32_t w=0,h=0;std::string error;require(renderer.readback_rgba(rgba,w,h,error)&&renderer.readback_source_display(source,error),"actual Main and native save scanout readback");
        const unsigned vw=std::min(w,h*4/3),vh=std::min(h,w*3/4),l=(w-vw)/2,t=(h-vh)/2;unsigned mismatch=0;for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){const bool in=x>=l&&x<l+vw&&y>=t&&y<t+vh;unsigned at=0;if(in){const auto sx=unsigned((double(x-l)+0.5)*512/vw),sy=unsigned((double(y-t)+0.5)*256/vh);at=(sy*512+sx)*4;}for(unsigned c=0;c<3;++c)mismatch+=rgba[(std::size_t(y)*w+x)*4+c]!=(in?source[at+c]:0);}require(!mismatch,"whole Main window equals source save scanout");
        std::ofstream f(out_/"save-window.rgba",std::ios::binary);f.write(reinterpret_cast<const char*>(rgba.data()),std::streamsize(rgba.size()));std::ofstream meta(out_/"save-window.rgba.json");meta<<"{\"width\":"<<w<<",\"height\":"<<h<<"}\n";std::ofstream native(out_/"save-scanout.rgba",std::ios::binary);native.write(reinterpret_cast<const char*>(source.data()),std::streamsize(source.size()));require(bool(f)&&bool(meta)&&bool(native),"actual keyboard save image evidence written");captured_=true;
    }
    void finish(){require(done()&&captured_,"complete natural own-HWND keyboard save route");std::cout<<"MEMORYCHEST_MAIN_OWNER checks="<<checks_<<" failures=0 own_window_keyboard=1 natural1EC=1 diagnostic_open_used=0 window_matches_source=1 one_write=1 other_slots_preserved=1 actors_time_IRQ_pause_resume=1 source_fields_forced=0 whole_game_frame_completed=0\n";}
};
}
