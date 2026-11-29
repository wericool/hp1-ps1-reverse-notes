#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary input from the independently loaded, genuinely learned DADA save.
class NativeMainDadaOnward {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,seen_,complete_,control_;
    unsigned mask_=0,step_=0;bool enabled_=false;unsigned scalar_=0;
    std::optional<NativeActorVmSnapshot> last_npc_;std::optional<unsigned> conversation_bit_;
public:
    NativeMainDadaOnward(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"dada-onward.csv");if(!trace_)throw std::runtime_error("DADA onward trace unavailable");trace_<<"update,x,y,z,locked,input,step,npc_cursor,npc_x,npc_y,npc_z,scalar,scalar_value,dialogue,seen,complete,npc_live,conversation_bit,conversation_done\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;std::string error;bool learned=false;
        if(!w||!w->entry()||w->entry()->filename!="T1L3M001.WAD"||session.scene_activations()||!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),102,learned)||!learned||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA onward requires actual M131 and saved102: "+error);
        NativeActorVmSnapshot player,npc;const auto slot=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("DADA onward actual primary unavailable: "+error);
        const bool npc_live=std::any_of(order.normal.begin(),order.normal.end(),[](const auto& a){return a.record_index==140;});
        if(npc_live){
            if(!w->snapshot_actor_vm(gam,140,npc,error)||npc.entry.script_index!=2||npc.state.local_count<27||npc.state.locals[1]!=102*4096||npc.state.locals[4]!=59*4096)throw std::runtime_error("Original post-DADA Hermione140 unavailable: "+error);
            last_npc_=npc;
        }else if(seen_&&last_npc_){npc=*last_npc_;} // Trace retains the last live sample; npc_live is exported.
        else{throw std::runtime_error("Original post-DADA Hermione absent before the observed scene");}
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("DADA onward source controls unavailable");
        const auto& p=player.state.position_q12;const auto& q=npc.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        if(npc.state.locals[26]<0||npc.state.locals[26]%4096||unsigned(npc.state.locals[26]/4096)>=w->gameplay_progress()->scalars.size())throw std::runtime_error("Post-DADA Hermione scalar reference differs");
        scalar_=unsigned(npc.state.locals[26]/4096);const auto value=w->gameplay_progress()->scalars[scalar_];
        if(text->active&&npc.state.cursor!=1739&&!seen_){seen_=u;std::cout<<"PC_MAIN_DADA_ONWARD_HERMIONE_SCENE update="<<u<<" scalar="<<scalar_<<" source_fields_forced=0\n";}
        if(!conversation_bit_&&npc.state.locals[16]>0&&npc.state.locals[16]%4096==0)conversation_bit_=unsigned(npc.state.locals[16]/4096);
        bool conversation_done=false;if(conversation_bit_&&!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),*conversation_bit_,conversation_done))throw std::runtime_error("Post-DADA Hermione source completion bit unavailable");
        if(seen_&&conversation_done&&!complete_){complete_=u;std::cout<<"PC_MAIN_DADA_ONWARD_CONVERSATION_PROGRESS update="<<u<<" bit="<<*conversation_bit_<<" value=1 source_fields_forced=0\n";}
        if(complete_){if(locked||npc_live)control_.reset();else if(!control_)control_=u;}
        else if(u>=120&&!locked){
            static constexpr std::array<std::int32_t,2> hall[]={{{45056,27443}},{{40192,27392}},{{31488,27392}},{{31488,25344}},{{26624,25344}},{{22528,27392}},{{18432,27392}},{{12288,27392}}};
            if(step_<std::size(hall)&&std::hypot(double(p[0])-hall[step_][0],double(p[2])-hall[step_][1])<300){++step_;navigation_.reset_route_steering();}
            const auto goal=step_<std::size(hall)?hall[step_]:std::array<std::int32_t,2>{{q[0],q[2]+700}};
            navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(step_>=std::size(hall)&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<250)mask_=u%45<2?1u<<4:0;
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<npc.state.cursor<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<scalar_<<','<<int(value)<<','<<unsigned(text->active)<<','<<bool(seen_)<<','<<bool(complete_)<<','<<npc_live<<','<<(conversation_bit_?*conversation_bit_:0)<<','<<conversation_done<<'\n';trace_.flush();
        if(u>3200){throw std::runtime_error("Post-DADA Hermione input budget reached; retain source state");}
        return mask_;
    }
};
}
