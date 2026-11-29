#pragma once
#include "native-main-library-check.h"
#include "native-main-transfig-practice.h"
#include <fstream>
namespace hp1native {
// Original lesson symbol windows, keyboard edges only; no walking assumption.
class NativeMainTransfigLesson {
    NativeMainTransfigPractice practice_;
    bool enabled_=false,pressed_=false,seen_=false;unsigned mask_=0;
    std::optional<std::uint64_t> last_,learned_,control_;std::ofstream trace_;
public:
    NativeMainTransfigLesson(const std::filesystem::path& out,bool enabled):practice_(out,enabled&&std::getenv("HP1_TRANSFIG_PRACTICE_CHECK")),enabled_(enabled){if(enabled_){trace_.open(out/"transfig-lesson.csv");if(!trace_)throw std::runtime_error("Transfiguration lesson trace unavailable");trace_<<"update,teacher_cursor,teacher19,g82,learner,cursor,symbol,window,input,held,pressed,batch,ordinal,learned101,walking,locked,health,x,y,z,primary_script,g4,g12";for(unsigned i=0;i<47;++i)trace_<<",local"<<i;trace_<<'\n';}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return practice_.enabled()?practice_.done():control_&&last_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return practice_.enabled()?practice_.destination_matches(s):bool(learned_)&&s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L8M001.WAD"&&s.scene_activations()==0&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        if(practice_.leaving(s))return practice_.destination_input(s,gam);
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry()||w->entry()->filename!="T1L8M001.WAD"||s.scene_activations())throw std::runtime_error("Transfiguration lesson source scene changed");
        const auto* pools=w->actor_pools();const auto* progress=w->gameplay_progress();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* text=w->dialogue_window();const auto* save=w->progress();NativeActorUpdateOrder order;std::string error;
        if(!pools||!progress||!g||!pad||!pad->known||!text||!save||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Transfiguration lesson source owners unavailable: "+error);
        bool learned=false;if(!hp1_native::gameplay::progress_bit(*progress,101,learned))throw std::runtime_error("Transfiguration original learned101 unknown");
        NativeActorVmSnapshot teacher,learner,player;bool found=false;unsigned record=0;
        if(!w->snapshot_actor_vm(gam,44,teacher,error)||teacher.entry.script_index!=12||teacher.state.local_count<28)throw std::runtime_error("Original TransfigTeacher unavailable: "+error);
        for(const auto& a:order.normal){NativeActorVmSnapshot v;if(w->snapshot_actor_vm(gam,a.record_index,v,error)&&v.entry.script_index==11&&v.state.local_count==47&&v.script_words.size()==4201&&v.script_words[2975]==0xe5&&v.script_words[4200]==0xb3){if(found)throw std::runtime_error("Transfiguration learning actor ambiguous");found=true;record=a.record_index;learner=std::move(v);}}
        const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||(walking&&player.state.locals[63]);
        const auto symbol=found?learner.state.locals[13]>>12:0;const bool window=found&&std::int64_t(learner.state.locals[8])>std::int64_t(learner.state.locals[7])-learner.state.locals[15]-0x4000;
        if(found&&!seen_){seen_=true;std::cout<<"PC_MAIN_TRANSFIG_LEARNER_STARTED update="<<u<<" record="<<record<<" source_fields_forced=0\n";}
        if(learned&&!learned_){if(!seen_)throw std::runtime_error("Avifors was already learned before observed lesson");learned_=u;std::cout<<"PC_MAIN_TRANSFIG_AVIFORS_LEARNED update="<<u<<" progress101=1 source_fields_forced=0\n";}
        if(learned_){if(locked||!walking)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_TRANSFIG_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        if(found&&!learned){if(!window)pressed_=false;else if(!pressed_&&symbol>=1&&symbol<=4){static constexpr unsigned masks[]={1u<<6,1u<<7,1u<<4,1u<<5};mask_=masks[symbol-1];pressed_=true;}}
        else if(practice_.enabled()&&(practice_.active()||(control_&&u>=*control_+90)))mask_=practice_.input(s,gam,player,locked);
        else if(text->active&&text->choice&&text->delay_5c9==0)mask_=u%40<2?1u<<4:0;
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Transfiguration lesson health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        trace_<<u<<','<<teacher.state.cursor<<','<<teacher.state.locals[19]<<','<<g->values[82]<<','<<record<<','<<learner.state.cursor<<','<<symbol<<','<<window<<','<<mask_<<','<<pad->held<<','<<pad->pressed<<','<<pad->batch_index<<','<<pad->ordinal<<','<<learned<<','<<walking<<','<<locked<<','<<health<<','<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<','<<player.entry.script_index<<','<<g->values[4]<<','<<g->values[12];for(unsigned i=0;i<47;++i)trace_<<','<<(found?learner.state.locals[i]:0);trace_<<'\n';trace_.flush();
        if(!health||u>9000)throw std::runtime_error("Transfiguration lesson ordinary input budget/death boundary");
        return mask_;
    }
};
}
