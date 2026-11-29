#pragma once
#include "native-main-gpu-pause-check.h"
namespace hp1native {
//Diagnostic HWND input only. Every transition is observed from actual owners.
class NativeMainGpuOptionsCheck {
 enum class Phase {Wait,Opening,Ready,Held,Released,Resume,Done};Phase phase_=Phase::Wait;
 std::filesystem::path out_;std::chrono::steady_clock::time_point began_=std::chrono::steady_clock::now();
 unsigned action_=0,key_=0,checks_=0;std::uint64_t cpu_=0,actor_=0,clock_=0,resume_=0;std::uint32_t time_=0,irq_=0;
 NativeOptionsState saved_;std::array<bool,2> captured_{};
 void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("GPU options Main check: ")+why);}
 void key(HWND w,unsigned code,bool down){require(PostMessageW(w,down?WM_KEYDOWN:WM_KEYUP,code,down?0:LPARAM(0xc0000000u))!=0,"own HWND input queued");}
 std::uint32_t played(const NativePcSession& s){const auto& p=*s.world()->progress();std::uint32_t v=0;for(unsigned j=0;j<4;++j){require(p.primary_known[0x56c+j],"actual played time known");v|=std::uint32_t(p.primary[0x56c+j])<<(8*j);}return v;}
 void check_action(const NativePcSession& s){const auto* p=s.pause_menu();
  switch(action_){
  case 0:require(p&&p->pause_page==5,"Up selects Options");break;
  case 1:require(p&&p->pause_open&&p->cursor==2,"Cross enters Options");break;
  case 3:require(p&&p->cursor==4,"Down reaches Sound");break;
  case 4:require(p&&p->cursor==14,"Cross enters Sound");break;
  case 5:require(p&&p->sound_mode==(saved_.sound_mode+1)%3,"Right changes sound mode");break;
  case 7:require(p&&p->effects==std::max(0,int(saved_.effects)-16),"Left changes effects volume");break;
  case 9:require(p&&p->cursor==4,"Sound returns to options");break;
  case 11:require(p&&p->cursor==15,"Cross enters Center Screen");break;
  case 12:require(p&&p->screen_x>saved_.screen_x&&p->screen_x<=24,"held Right moves screen within original bounds");std::cout<<"GPU_OPTIONS_MAIN_SCREEN_MOVE from="<<saved_.screen_x<<" to="<<p->screen_x<<" source_held_frames=actual\n";break;
  case 14:require(p&&p->effects==saved_.effects&&p->music==saved_.music&&p->sound_mode==saved_.sound_mode&&p->screen_x==saved_.screen_x&&p->screen_y==saved_.screen_y,"Triangle restores all saved options");break;
  case 16:require(p&&!p->pause_open,"Exit release returns to base pause");break;
  case 17:require(!p,"Start resumes game");break;
  default:break;
  }
 }
public:
 explicit NativeMainGpuOptionsCheck(std::filesystem::path out):out_(std::move(out)){}
 void before_messages(HWND window,NativePcSession* s,unsigned up,unsigned down,unsigned left,unsigned right){
  if(phase_==Phase::Done||!s||s->front_end()||!s->world())return;
  require(std::chrono::steady_clock::now()-began_<std::chrono::seconds(240),"bounded real-window route");
  const auto* cpu=s->world()->source_cpu_frame();if(!cpu||!cpu->published)return;NativeSourceAudioRuntimeSnapshot audio;std::string error;require(s->world()->source_audio_runtime_snapshot(audio,error),"actual source audio available");
  if(s->pause_menu()&&phase_!=Phase::Opening){const auto& p=*s->pause_menu();require(s->completed_frames()==actor_&&s->actor_clock()->value==clock_&&played(*s)==time_&&audio.irq_counter==irq_,"world and audio IRQ remain game-paused");require(audio.sound_mode_known&&audio.manager_volume_known[0]&&audio.manager_volume_known[1]&&audio.manager_volume_known[2]&&audio.sound_mode==std::uint32_t(p.sound_mode)&&audio.manager_volumes[0]==std::uint32_t(p.effects)&&audio.manager_volumes[1]==std::uint32_t(p.effects)&&audio.manager_volumes[2]==std::uint32_t(p.music),"actual separate source managers/mode follow options");}
  switch(phase_){
  case Phase::Wait:if(s->completed_frames()>=30){key(window,VK_RETURN,true);phase_=Phase::Opening;}break;
  case Phase::Opening:if(s->pause_menu()){key(window,VK_RETURN,false);saved_=*s->pause_menu();actor_=s->completed_frames();clock_=s->actor_clock()->value;time_=played(*s);irq_=audio.irq_counter;cpu_=cpu->ordinal;phase_=Phase::Ready;}break;
  case Phase::Ready:if(cpu->ordinal>=cpu_+3){const unsigned keys[]{up,VK_SPACE,down,down,VK_SPACE,right,down,left,VK_SPACE,VK_SPACE,down,VK_SPACE,right,VK_SPACE,'E',down,VK_SPACE,VK_RETURN};require(action_<std::size(keys),"bounded action list");key_=keys[action_];key(window,key_,true);cpu_=cpu->ordinal;phase_=Phase::Held;}break;
  case Phase::Held:if(cpu->ordinal>cpu_){key(window,key_,false);cpu_=cpu->ordinal;phase_=Phase::Released;}break;
  case Phase::Released:if(cpu->ordinal>=cpu_+2){check_action(*s);++action_;cpu_=cpu->ordinal;if(action_==18){resume_=s->completed_frames();phase_=Phase::Resume;}else phase_=Phase::Ready;}break;
  case Phase::Resume:if(s->completed_frames()>=resume_+4){require(!s->pause_menu()&&s->actor_clock()->value>clock_&&played(*s)>time_&&audio.irq_counter>irq_,"actual world and source IRQ resume after options");phase_=Phase::Done;}break;
  case Phase::Done:break;
  }
 }
 void observe(const NativePcSession* s,RendererD3D11& renderer){
  if(!s||!s->pause_menu()||phase_!=Phase::Ready)return;
  const auto* cpu=s->world()->source_cpu_frame();const auto* gpu=renderer.source_game_frame();
  if(!cpu||!cpu->published||!gpu||gpu->cpu_ordinal!=cpu->ordinal||cpu->ordinal<cpu_+2||s->presentation_pending())return;
  const auto cursor=s->pause_menu()->cursor;unsigned which;if(cursor==14&&action_==5)which=0;else if(cursor==15&&action_==12)which=1;else return;if(captured_[which])return;
  require(cpu->menu_checked&&(which?cpu->menu_sprites==4:cpu->menu_glyphs>=16),"actual source slider/corner packets");
  std::vector<std::uint8_t> rgba,source;std::uint32_t w=0,h=0;std::string error;require(renderer.readback_rgba(rgba,w,h,error)&&renderer.readback_source_display(source,error),"actual completed window/source readback");
  const unsigned vw=std::min(w,h*4/3),vh=std::min(h,w*3/4),l=(w-vw)/2,t=(h-vh)/2;unsigned mismatch=0;for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){const bool in=x>=l&&x<l+vw&&y>=t&&y<t+vh;unsigned at=0;if(in){const auto sx=unsigned((double(x-l)+0.5)*512/vw),sy=unsigned((double(y-t)+0.5)*256/vh);at=(sy*512+sx)*4;}for(unsigned c=0;c<3;++c)mismatch+=rgba[(std::size_t(y)*w+x)*4+c]!=(in?source[at+c]:0);}require(!mismatch,"entire actual Main window equals source options scanout");
  const auto name=which?"center":"sound";std::ofstream file(out_/(std::string(name)+".rgba"),std::ios::binary);file.write(reinterpret_cast<const char*>(rgba.data()),std::streamsize(rgba.size()));std::ofstream meta(out_/(std::string(name)+".rgba.json"));meta<<"{\"width\":"<<w<<",\"height\":"<<h<<"}\n";require(bool(file)&&bool(meta),"actual page evidence written");captured_[which]=true;
 }
 void finish(){require(phase_==Phase::Done&&captured_[0]&&captured_[1],"complete real-window Sound/Center/Cancel/Exit/resume route");std::cout<<"GPU_OPTIONS_MAIN_OWNER checks="<<checks_<<" failures=0 own_window_keyboard=1 sound_and_center_scanout=1 source_manager_volumes_and_mode=1 actors_and_IRQ_frozen_then_resumed=1 source_fields_forced=0 whole_game_frame_completed=0\n";}
};
}
