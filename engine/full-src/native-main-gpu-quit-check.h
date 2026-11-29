#pragma once
#include "native-main-gpu-pause-check.h"
namespace hp1native {
// Optional diagnostic: ordinary keys posted to this Main HWND, read-only owners.
class NativeMainGpuQuitCheck {
 enum class Phase {Wait,Opening,Ready,Held,Released,Returning,Done};Phase phase_=Phase::Wait;
 std::filesystem::path out_;std::chrono::steady_clock::time_point began_=std::chrono::steady_clock::now();
 std::uint64_t cpu_=0,actor_=0,clock_=0,front_frames_=0;std::uint32_t irq_=0;unsigned action_=0,key_=0,checks_=0;
 NativeSourceAudioRuntimeSnapshot audio_,title_audio_;bool released_=false,captured_=false,title_seen_=false;
 void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("GPU Quit Main check: ")+why);}
 void key(HWND w,unsigned code,bool down){require(PostMessageW(w,down?WM_KEYDOWN:WM_KEYUP,code,down?0:LPARAM(0xc0000000u))!=0,"own HWND key queued");}
 void check_action(const NativePcSession& s){const auto* p=s.pause_menu();require(p&&!s.quit_requested(),"unconfirmed Quit keeps the same game session");
  if(action_==0)require(p->pause_page==7,"Down selects Quit Game");
  if(action_==1||action_==3)require(p->pause_page==0x11&&!p->gp_d54&&!p->mode_78adc,"confirmation defaults to No");
  if(action_==2)require(p->pause_page==7&&!p->mode_78adc,"No cancels Quit without mode8");
  if(action_==4)require(p->pause_page==0x11&&p->gp_d54&&!p->mode_78adc,"Left selects Yes without quitting early");
 }
public:
 explicit NativeMainGpuQuitCheck(std::filesystem::path out):out_(std::move(out)){}
 bool done()const{return phase_==Phase::Done;}
 void before_messages(HWND window,NativePcSession* s,unsigned down,unsigned left){
  if(done())return;
  require(std::chrono::steady_clock::now()-began_<std::chrono::seconds(180),"bounded Quit/title route");
  if(phase_==Phase::Returning){if(!released_){key(window,VK_SPACE,false);released_=true;}return;}
  if(!s||s->front_end()||!s->world())return;
  const auto* cpu=s->world()->source_cpu_frame();if(!cpu||!cpu->published)return;
  if(s->pause_menu()&&phase_!=Phase::Opening){NativeSourceAudioRuntimeSnapshot r;std::string error;require(s->world()->source_audio_runtime_snapshot(r,error),"actual source audio snapshot");require(s->completed_frames()==actor_&&s->actor_clock()->value==clock_&&r.irq_counter==irq_,"confirmation keeps actors and audio game-paused");}
  switch(phase_){
  case Phase::Wait:if(s->completed_frames()>=30){key(window,VK_RETURN,true);phase_=Phase::Opening;}break;
  case Phase::Opening:if(s->pause_menu()){key(window,VK_RETURN,false);actor_=s->completed_frames();clock_=s->actor_clock()->value;std::string error;require(s->world()->source_audio_runtime_snapshot(audio_,error),"paused source audio owner");irq_=audio_.irq_counter;cpu_=cpu->ordinal;phase_=Phase::Ready;}break;
  case Phase::Ready:if(cpu->ordinal>=cpu_+3){const unsigned keys[]{down,VK_SPACE,VK_SPACE,VK_SPACE,left,VK_SPACE};require(action_<std::size(keys),"bounded Quit action list");key_=keys[action_];key(window,key_,true);cpu_=cpu->ordinal;phase_=action_==5?Phase::Returning:Phase::Held;}break;
  case Phase::Held:if(cpu->ordinal>cpu_){key(window,key_,false);cpu_=cpu->ordinal;phase_=Phase::Released;}break;
  case Phase::Released:if(cpu->ordinal>=cpu_+2){check_action(*s);++action_;cpu_=cpu->ordinal;phase_=Phase::Ready;}break;
  case Phase::Returning:case Phase::Done:break;
  }
 }
 void observe(const NativePcSession* game,const NativePcSession* front,RendererD3D11& renderer){
  if(phase_!=Phase::Returning||!front||!front->front_end()||front->front_end()->screen!=2)return;
  require(!game&&front->world(),"Quit replaced the game with an actual title session");
  NativeSourceAudioRuntimeSnapshot r;std::string error;
  // A new title owner has not admitted audio until its first actual source frame.
  if(!front->world()->source_audio_runtime_snapshot(r,error))return;
  if(!title_seen_){title_audio_=r;front_frames_=r.published_frames;title_seen_=true;}
  require(r.clock_voice.owner==title_audio_.clock_voice.owner&&r.clock_voice.value==title_audio_.clock_voice.value,"title keeps its admitted source clock voice");
  if(r.published_frames<front_frames_+20)return;
  require(r.irq_counter>title_audio_.irq_counter,"actual source IRQ advances on returned title");
  std::vector<std::uint8_t> rgba;std::uint32_t w=0,h=0;require(renderer.readback_rgba(rgba,w,h,error),"actual rendered title readback");require(w&&h&&rgba.size()==std::size_t(w)*h*4,"title dimensions valid");
  std::ofstream f(out_/"quit-title.rgba",std::ios::binary);f.write(reinterpret_cast<const char*>(rgba.data()),std::streamsize(rgba.size()));std::ofstream meta(out_/"quit-title.rgba.json");meta<<"{\"width\":"<<w<<",\"height\":"<<h<<"}\n";require(bool(f)&&bool(meta),"actual title evidence written");
  captured_=true;phase_=Phase::Done;
 }
 void finish(){require(done()&&captured_&&action_==5,"No/Yes and actual title return completed");std::cout<<"GPU_QUIT_MAIN_OWNER checks="<<checks_<<" failures=0 own_window_keyboard=1 No_keeps_game=1 Yes_returns_title=1 title_source_clock_stable=1 title_IRQ_advances=1 prior_clock="<<audio_.clock_voice.value<<" title_clock="<<title_audio_.clock_voice.value<<" source_fields_forced=0 whole_game_frame_completed=0\n";}
};
}
