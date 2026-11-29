#pragma once
#include "native-main-library-check.h"
namespace hp1native {
// Ordinary-input consumer of the actual saved post-library hub. Flight is not
// simulated by this caller; original delivery/pickup scripts own their state.
class NativeMainHubBroomCheck {
    NativeMainLibraryCheck navigation_;
    std::optional<std::uint64_t> last_,picked_,delivered_,settled_,pressed_;
    unsigned mask_=0,attempts_=0;bool started_=false,broom_seen_=false;
    std::uint32_t broom_record_=0;std::uint16_t delivery_slot_=0;
public:
    bool done()const noexcept{return settled_&&last_&&*last_>=*settled_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry()||world->entry()->filename!="T1L1M001.WAD"||session.scene_activations()!=0||
           !world->snapshot_actor_update_order(order,error))throw std::runtime_error("Broom continuation requires the genuine loaded M001 hub: "+error);
        const auto* progress=world->gameplay_progress();bool owned=false,delivery=false;
        if(!progress||!hp1_native::gameplay::progress_bit(*progress,2,owned))throw std::runtime_error("Original broom ownership bit unavailable");
        if(!started_){if(owned)throw std::runtime_error("Broom continuation needs an actual initially uncollected broom");started_=true;
            std::cout<<"PC_MAIN_HUB_BROOM_START update="<<update<<" ownership_bit=2 initially_clear=1 source_fields_forced=0\n";}
        const auto primary=world->actor_pools()->shared_words[9][1];
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
        NativeActorVmSnapshot player,parent,broom;bool broom_live=false;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Actual broom-route player unavailable: "+error);
        if(world->snapshot_actor_vm(gam,3,parent,error)){
            if(parent.entry.script_index!=3||!parent.state.progress_slot_c2)throw std::runtime_error("Original Hedwig delivery source identity unavailable");
            if(delivery_slot_&&delivery_slot_!=parent.state.progress_slot_c2)throw std::runtime_error("Hedwig delivery auto bit changed");
            delivery_slot_=parent.state.progress_slot_c2;
        }else if(!delivery_slot_)throw std::runtime_error("Original Hedwig parent unavailable before delivery");
        if(!hp1_native::gameplay::progress_bit(*progress,delivery_slot_,delivery))throw std::runtime_error("Hedwig delivery actual auto bit unavailable");
        for(const auto& m:order.normal){
            if(m.record_index<world->static_actor_receipts()->size())continue;
            NativeActorVmSnapshot candidate;
            if(!world->snapshot_actor_vm(gam,m.record_index,candidate,error))throw std::runtime_error("Dynamic broom witness unavailable: "+error);
            // entry.word_offset is the current resume cursor, not the birth
            // template. The source broom has exactly nine locals and owns bit2
            // through local4; the delivery parent has fourteen locals.
            if(candidate.entry.script_index!=3||candidate.state.local_count!=9||candidate.state.locals[4]!=2*4096)continue;
            if(broom_live)throw std::runtime_error("Original broom template has ambiguous live instances");
            broom=candidate;broom_live=true;
        }
        if(broom_live&&!broom_seen_){broom_seen_=true;broom_record_=broom.record_index;
            std::cout<<"PC_MAIN_HUB_BROOM_APPEARED update="<<update<<" record="<<broom_record_<<" resume_word="<<broom.entry.word_offset<<" source_fields_forced=0\n";}
        if(broom_live&&broom_record_!=broom.record_index)throw std::runtime_error("Original broom instance changed before observation completed");
        if(owned&&!picked_){if(!broom_seen_)throw std::runtime_error("Broom ownership changed without its actual spawned instance witness");picked_=update;
            std::cout<<"PC_MAIN_HUB_BROOM_PICKED update="<<update<<" bit=2 actual_progress=1 physical_present="<<broom_live<<" source_fields_forced=0\n";}
        if(delivery&&!delivered_){delivered_=update;std::cout<<"PC_MAIN_HUB_BROOM_DELIVERED update="<<update<<" progress_slot="<<delivery_slot_<<" actual_progress=1\n";}
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        const auto& p=player.state.position_q12;
        if(update%30==0)std::cout<<"PC_MAIN_HUB_BROOM_PROGRESS update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]
            <<" locked="<<locked<<" delivery="<<delivery<<" owned="<<owned<<" live="<<broom_live<<" broom_cursor="<<(broom_live?broom.state.cursor:0)<<'\n';
        if(picked_&&delivered_&&!locked&&!settled_){settled_=update;std::cout<<"PC_MAIN_HUB_BROOM_CONTROL_RESUMED update="<<update<<'\n';}
        if(update>1800)throw std::runtime_error("Original broom handoff did not finish within bounded ordinary input");
        if(locked||!pad||!pad->pad_known||owned||!broom_live)return 0;
        const auto& target=broom.state.position_q12;
        if(std::hypot(double(p[0])-target[0],double(p[2])-target[2])>180)
            return mask_=navigation_.steer_route_input(p,{target[0],target[2]},pad->pad.camera_yaw,update);
        const auto& labels=session.source_view_snapshot()->labels.visible;
        const bool prompt=std::any_of(labels.begin(),labels.end(),[&](const auto& x){return x.runtime==broom_record_&&x.string_id==1;});
        if(prompt&&attempts_<3&&(!pressed_||update>*pressed_+90)){pressed_=update;++attempts_;return mask_=1u<<4;}
        return 0;
    }
};
}
