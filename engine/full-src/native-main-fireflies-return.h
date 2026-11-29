#pragma once
#include "native-main-library-check.h"
#include "native-main-route-save.h"
#include <fstream>
namespace hp1native {
class NativeMainFirefliesReturn {
    std::ofstream trace_;std::filesystem::path output_;bool requested_=false,onward_=false,jar_seen_=false,jar_consumed_=false;
    std::array<bool,3> dialogue_seen_{};std::uint64_t voice_revision_=0;
    std::optional<std::uint64_t> arrived_,hub_arrived_,control_,last_;
public:
    NativeMainFirefliesReturn(const std::filesystem::path& out,bool enabled):output_(out){if(enabled){trace_.open(out/"fireflies-return.csv");trace_<<"update,scene,scene_frames,x,y,z,walking,locked,snape_live,snape_cursor,snape3,snape27,snape31,scalar323,jar4\n";if(!trace_)throw std::runtime_error("Fireflies return trace unavailable");}}
    bool done()const noexcept{return control_&&last_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& session)const{const auto* w=session.world();return done()&&w&&w->entry()&&w->entry()->filename=="T1L3M001.WAD"&&session.scene_activations()==2;}
    void observe_request(const NativePcSession& session){
        const auto* w=session.world();if(!w||!w->entry()||w->entry()->filename!="T1L3M003.WAD")throw std::runtime_error("Return request needs original M133");
        if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==134&&!requested_){requested_=true;std::cout<<"PC_MAIN_FIREFLIES_RETURN_REQUEST update="<<session.completed_frames()<<" target=134 return_site="<<r->source_return_site<<" source_fields_forced=0\n";}
    }
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();last_=u;const auto* w=session.world();std::string error;
        if(!requested_||!w||!w->entry())throw std::runtime_error("Return lacks actual observed134 request/world");
        const auto& scene=w->entry()->filename;const bool hub=scene=="T1L3M001.WAD";
        if((!hub&&(scene!="T1L3M004.WAD"||session.scene_activations()!=1))||(hub&&(!onward_||session.scene_activations()!=2)))throw std::runtime_error("Unexpected actual Fireflies return scene/activation: "+scene);
        if(!hub&&!arrived_){arrived_=u;std::cout<<"PC_MAIN_FIREFLIES_CLASSROOM_RETURNED update="<<u<<" scene="<<scene<<" source_fields_forced=0\n";}
        if(hub&&!hub_arrived_){hub_arrived_=u;std::cout<<"PC_MAIN_FIREFLIES_HUB_RETURNED update="<<u<<" scene="<<scene<<" source_fields_forced=0\n";}
        NativeActorUpdateOrder order;NativeActorVmSnapshot player,snape;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        const bool walking=m!=order.normal.end()&&w->snapshot_actor_vm(gam,m->record_index,player,error)&&player.state.local_count>63;
        const bool snapeLive=!hub&&w->snapshot_actor_vm(gam,47,snape,error)&&snape.entry.script_index==20;
        const auto* g=w->actor_globals();const auto* progress=w->gameplay_progress();if(!g||!progress||!progress->ready||!w->dialogue_window())throw std::runtime_error("Return current source progression/locks unknown");
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||w->dialogue_window()->active||(walking&&player.state.locals[63]);
        bool jar=false;if(!hp1_native::gameplay::progress_bit(*progress,4,jar))throw std::runtime_error("Return jar source bit unavailable");
        const auto* text=w->dialogue_window();
        if(!hub){
            if(jar)jar_seen_=true;
            if(jar_seen_&&!jar&&!jar_consumed_){jar_consumed_=true;std::cout<<"PC_MAIN_FIREFLIES_SNAPE_JAR_CONSUMED update="<<u<<" source4=0 scalar321="<<int(progress->scalars[321])<<" scalar322="<<int(progress->scalars[322])<<" scalar323="<<int(progress->scalars[323])<<" source_fields_forced=0\n";}
            if(text->native_voice_revision&&text->native_voice_revision!=voice_revision_){voice_revision_=text->native_voice_revision;constexpr unsigned samples[]={23,26,29};for(unsigned i=0;i<3;++i)if(text->voice_sample==samples[i])dialogue_seen_[i]=true;std::cout<<"PC_MAIN_FIREFLIES_SNAPE_DIALOGUE update="<<u<<" sample="<<text->voice_sample<<" owner="<<text->owner_ctx<<" source_fields_forced=0\n";}
            if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==131&&!onward_){
                if(!jar_consumed_||!dialogue_seen_[0]||!dialogue_seen_[1]||!dialogue_seen_[2])throw std::runtime_error("Onward131 lacks actual Jar consumption/three original Snape dialogue cues");
                onward_=true;if(!export_native_route_save(session,output_/"classroom-onward-save",error))throw std::runtime_error("Actual Snape onward progress checkpoint: "+error);
                std::cout<<"PC_MAIN_FIREFLIES_SNAPE_ONWARD_REQUEST update="<<u<<" target=131 return_site="<<r->source_return_site<<" source_fields_forced=0\n";
                if(const auto* history=w->actor_quanta())for(auto it=history->rbegin();it!=history->rend();++it)if(it->result.opcode==0x201){std::cout<<"PC_MAIN_FIREFLIES_ONWARD_PRODUCER actor="<<it->record_index<<" instruction_word="<<it->result.instruction_word<<" sequence="<<it->sequence<<" source_fields_forced=0\n";break;}
            }
        }
        const auto& p=player.state.position_q12;
        if(hub&&walking&&!locked&&session.scene_completed_frames()>=120&&w->source_visibility()&&w->source_visibility()->camera_present&&!control_){control_=u;std::cout<<"PC_MAIN_FIREFLIES_HANDIN_HUB_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" scalar321="<<int(progress->scalars[321])<<" scalar322="<<int(progress->scalars[322])<<" scalar323="<<int(progress->scalars[323])<<" jar4="<<jar<<" handin_accepted=1 source_fields_forced=0\n";}
        trace_<<u<<','<<scene<<','<<session.scene_completed_frames()<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<walking<<','<<locked<<','<<snapeLive<<','<<snape.state.cursor<<','<<snape.state.locals[3]<<','<<snape.state.locals[27]<<','<<snape.state.locals[31]<<','<<int(progress->scalars[323])<<','<<jar<<'\n';trace_.flush();
        if(arrived_&&u>*arrived_+3000)throw std::runtime_error("Original Snape hand-in/onward did not return control within observation budget");
        return 0;
    }
};
}
