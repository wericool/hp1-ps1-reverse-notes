#pragma once
#include "native-pc-session.h"
#include "renderer_d3d11.h"
#include "native-graphics-game-frame.h"
#include <windows.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace hp1native {
// Opt-in own-HWND input and read-only observations; no source-state writes.
class NativeMainGpuPauseCheck {
 enum class Phase {Wait,Opening,Holding,Down,Closing,Resumed,Done};
 Phase phase_=Phase::Wait;
 std::filesystem::path out_;
 std::chrono::steady_clock::time_point began_=std::chrono::steady_clock::now();
 std::uint64_t frame_=0,actor_=0,clock_=0,cpu_=0;std::uint32_t time_=0,irq_=0;
 int page_=0;unsigned checks_=0;bool captured_=false;
 void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("GPU pause input check: ")+why);}
 void key(HWND window,unsigned code,bool down){require(PostMessageW(window,down?WM_KEYDOWN:WM_KEYUP,code,down?0:LPARAM(0xc0000000u))!=0,"own HWND input posted");}
 std::uint32_t played(const NativePcSession& s){const auto& p=*s.world()->progress();std::uint32_t value=0;for(unsigned j=0;j<4;++j){require(p.primary_known[0x56c+j],"played time known");value|=std::uint32_t(p.primary[0x56c+j])<<(8*j);}return value;}
public:
 explicit NativeMainGpuPauseCheck(std::filesystem::path out):out_(std::move(out)){}
 void before_messages(HWND window,NativePcSession* s,unsigned downKey){
  if(phase_==Phase::Done||!s||s->front_end()||!s->world())return;
  require(std::chrono::steady_clock::now()-began_<std::chrono::seconds(180),"bounded keyboard cycle");
  NativeSourceAudioRuntimeSnapshot r;std::string error;require(s->world()->source_audio_runtime_snapshot(r,error),"actual audio runtime available");const auto* pause=s->pause_menu();
  switch(phase_){
  case Phase::Wait:if(s->completed_frames()>=30){key(window,VK_RETURN,true);phase_=Phase::Opening;}break;
  case Phase::Opening:if(pause){key(window,VK_RETURN,false);phase_=Phase::Holding;frame_=r.published_frames;actor_=s->completed_frames();clock_=s->actor_clock()->value;time_=played(*s);irq_=r.irq_counter;page_=pause->pause_page;cpu_=s->world()->source_cpu_frame()->ordinal;}break;
  case Phase::Holding:if(r.published_frames>=frame_+4){
   const auto* cpu=s->world()->source_cpu_frame();require(pause&&cpu&&cpu->published&&cpu->hud_control==1&&cpu->menu_checked&&cpu->menu_labels==4&&cpu->menu_glyphs>0&&cpu->ordinal>cpu_,"real published control1 pause packets");
   require(s->completed_frames()==actor_&&s->actor_clock()->value==clock_&&played(*s)==time_,"pause freezes actors clock and played time");require(r.irq_counter==irq_,"actual game-pause audio IRQ frozen");
   key(window,downKey,true);frame_=r.published_frames;phase_=Phase::Down;
  }break;
  case Phase::Down:if(r.published_frames>frame_){require(pause&&pause->pause_page!=page_,"keyboard changes actual menu selection");key(window,downKey,false);key(window,VK_RETURN,true);phase_=Phase::Closing;}break;
  case Phase::Closing:if(!pause){key(window,VK_RETURN,false);frame_=r.published_frames;phase_=Phase::Resumed;}break;
  case Phase::Resumed:if(r.published_frames>=frame_+4){require(!pause&&s->completed_frames()>actor_&&s->actor_clock()->value>clock_&&played(*s)>time_,"real world resumed");require(r.irq_counter>irq_,"actual audio IRQ resumed");phase_=Phase::Done;}break;
  case Phase::Done:break;
  }
 }
 void observe(const NativePcSession* s,RendererD3D11& renderer){
  if(captured_||!s||!s->pause_menu())return;
  const auto* cpu=s->world()->source_cpu_frame();const auto* gpu=renderer.source_game_frame();
  //1150C flips scanout before drawing the opposite buffer. Let both actual
  //physical buffers receive paused packets before capturing the display.
  if(!cpu||!cpu->menu_checked||!cpu->published||!gpu||gpu->cpu_ordinal!=cpu->ordinal||s->presentation_pending()||cpu->ordinal<cpu_+3||phase_!=Phase::Holding)return;
  std::vector<std::uint8_t> rgba,source;std::uint32_t w=0,h=0;std::string error;
  require(renderer.readback_rgba(rgba,w,h,error),"actual window readback");require(renderer.readback_source_display(source,error),"completed source display readback");
  const unsigned vw=std::min(w,h*4/3),vh=std::min(h,w*3/4),left=(w-vw)/2,top=(h-vh)/2;unsigned mismatch=0;
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){const bool in=x>=left&&x<left+vw&&y>=top&&y<top+vh;unsigned at=0;if(in){const auto sx=unsigned((double(x-left)+0.5)*512/vw),sy=unsigned((double(y-top)+0.5)*256/vh);at=(sy*512+sx)*4;}for(unsigned c=0;c<3;++c)mismatch+=rgba[(std::size_t(y)*w+x)*4+c]!=(in?source[at+c]:0);}
  require(!mismatch,"entire Main window equals source GPU pause scanout");
  std::ofstream file(out_/"gpu-pause.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(rgba.data()),std::streamsize(rgba.size()));std::ofstream meta(out_/"gpu-pause.rgba.json");meta<<"{\"width\":"<<w<<",\"height\":"<<h<<"}\n";require(bool(file)&&bool(meta),"window evidence written");captured_=true;
 }
 void finish(){require(phase_==Phase::Done&&captured_,"complete actual window pause and resume cycle");std::cout<<"GPU_PAUSE_MAIN_OWNER checks="<<checks_<<" failures=0 own_window_keyboard=1 native_menu_scanout=1 actors_clock_time_frozen=1 audio_IRQ_frozen_and_resumed=1 source_fields_forced=0 whole_game_frame_completed=0\n";}
};
}
