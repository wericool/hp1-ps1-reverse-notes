#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Input-only observer for the original HerbologyTestBunny and SproutTestRoom.
class NativeMainHerbologyCast {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,cast_,game_,won_,returned_,complete_;
    std::optional<NativeActorVmSnapshot> last_bunny_;
    unsigned mask_=0,phase_=0,casts_=0,exit_step_=0;
    bool release_=false,castle_=false;
    unsigned castle_step_=0;
    std::optional<std::uint64_t> castle_control_;
public:
    NativeMainHerbologyCast(const std::filesystem::path& output,bool enabled,bool castle=false):castle_(castle){
        if(enabled){trace_.open(output/"herbology-cast.csv");if(!trace_)throw std::runtime_error("Herbology cast trace open failed");
            trace_<<"update,x,y,z,target,cursor,g4,g12,script_frames,player63,dialogue,input,shared54,progress108,bunny_live";
            for(unsigned i=0;i<65;++i){trace_<<",l"<<i;}
            trace_<<'\n';}
    }
    bool done()const noexcept{const auto& end=castle_?castle_control_:complete_;return end&&last_&&*last_>=*end+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;NativeActorVmSnapshot player,bunny,teacher;
        if(castle_&&world&&world->entry()&&world->entry()->filename=="T1L1M001.WAD"){
            if(!complete_||session.scene_activations()!=1||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Incendio castle arrival lacks original practical/door transition: "+error);
            const auto slot=world->actor_pools()->shared_words[9][1];
            const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
            if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Incendio castle actual primary unavailable: "+error);
            const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
            const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
            if(!locked&&session.scene_completed_frames()>=120&&!castle_control_){castle_control_=update;
                std::cout<<"PC_MAIN_HERBOLOGY_CASTLE_CONTROL update="<<update<<" pos="<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<" original_scene_transition=1 source_fields_forced=0\n";}
            if(update>6500)throw std::runtime_error("Original Incendio castle control input budget exhausted");
            return 0;
        }
        if(!world||!world->entry()||world->entry()->filename!="T1L2M001.WAD"||session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Incendio practical current source scene/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)
            throw std::runtime_error("Incendio practical actual primary unavailable: "+error);
        const bool bunny_live=world->snapshot_actor_vm(gam,30,bunny,error)&&bunny.entry.script_index==23&&bunny.state.local_count==65&&bunny.script_words.size()==1419&&
           (bunny.script_words[1136]&65535)==0x42&&bunny.script_words[475]==0x8000&&bunny.script_words[480]==0x40000044;
        if(bunny_live)last_bunny_=bunny;
        else if(won_&&last_bunny_)bunny=*last_bunny_; // Read-only victory preimage, not a live actor or a world write.
        else throw std::runtime_error("Original HerbologyTestBunny template/sequence unavailable: "+error);
        bool learned=false,passed=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),103,learned)||!learned||
           !hp1_native::gameplay::progress_bit(*world->gameplay_progress(),108,passed))throw std::runtime_error("Original Incendio practical progress unavailable");
        if((!world->snapshot_actor_vm(gam,26,teacher,error)||teacher.entry.script_index!=22)&&!passed)
            throw std::runtime_error("Original SproutTestRoom unavailable before practical completion: "+error);
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;const auto& b=bunny.state.position_q12;const auto& l=bunny.state.locals;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
        if(bunny.script_words[54]&&!won_){won_=update;std::cout<<"PC_MAIN_HERBOLOGY_BUNNY_WON update="<<update<<" shared54="<<bunny.script_words[54]<<" source_fields_forced=0\n";}
        if(won_&&!returned_&&std::hypot(double(p[0])-22528,double(p[2])-26624)<1800&&std::abs(std::int64_t(p[1])-1024)<1800){
            returned_=update;std::cout<<"PC_MAIN_HERBOLOGY_PRACTICAL_RETURN update="<<update<<" original_waypoint=71 source_fields_forced=0\n";}
        if(returned_&&!locked&&!complete_){complete_=update;std::cout<<"PC_MAIN_HERBOLOGY_PRACTICAL_DONE update="<<update<<" original108="<<passed<<" locks_clear=1 source_fields_forced=0\n";}
        if(update>(castle_?6500u:4500u))throw std::runtime_error("Original Incendio practical input budget exhausted; source state retained");
        if(castle_&&complete_&&update>=*complete_+90&&!locked){
            static constexpr std::array<std::array<std::int32_t,2>,3> path{{{{30720,26624}},{{30720,17000}},{{30720,10700}}}};
            if(castle_step_<path.size()){
                if(std::hypot(double(p[0])-path[castle_step_][0],double(p[2])-path[castle_step_][1])<180){++castle_step_;navigation_.reset_route_steering();}
                else mask_=navigation_.steer_route_input(p,path[castle_step_],pad->pad.camera_yaw,update);
            }else{
                NativeActorVmSnapshot door;bool found=false;
                for(const auto& actor:order.normal){NativeActorVmSnapshot candidate;
                    if(!world->snapshot_actor_vm(gam,actor.record_index,candidate,error))continue;
                    if(candidate.entry.script_index==58&&candidate.state.local_count>20&&candidate.state.locals[3]==454656&&
                       std::hypot(double(candidate.state.position_q12[0])-30720,double(candidate.state.position_q12[2])-10240)<100){
                        if(found)throw std::runtime_error("Original Hogwarts front entrance ambiguous");
                        door=std::move(candidate);found=true;
                    }
                }
                if(!found)throw std::runtime_error("Original Hogwarts front entrance unavailable");
                std::int32_t dyaw=0,pyaw=0;
                if(!hp1_native::gameplay::read_rotation_field(door.state,5,dyaw)||!hp1_native::gameplay::read_rotation_field(player.state,5,pyaw))throw std::runtime_error("Original castle entrance yaw unknown");
                const auto& dl=door.state.locals;const bool inside=p[0]>=dl[17]&&p[0]<=dl[19]&&p[2]>=dl[18]&&p[2]<=dl[20];
                if(!inside||std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(dyaw,pyaw)))<=0x400000)
                    mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,update);
                else if(update%45<2){mask_=1u<<4;std::cout<<"PC_MAIN_HERBOLOGY_CASTLE_DOOR_PRESS update="<<update<<" slot="<<door.slot<<" ordinary_square=1 source_fields_forced=0\n";}
            }
        }else if(!won_&&l[39]){
            if(!game_){game_=update;release_=true;std::cout<<"PC_MAIN_HERBOLOGY_BUNNY_GAME update="<<update<<" original_source=1091,389,491 source_fields_forced=0\n";}
            if(release_)release_=false;
            else if(l[32]>=0&&l[32]<5*4096){
                const auto angle=std::int32_t(std::uint32_t(l[33])<<7),first=std::int32_t(std::uint32_t(l[40])<<7),second=std::int32_t(std::uint32_t(l[40]+0x10000)<<7);
                const auto a=std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(angle,first))),c=std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(angle,second)));
                const auto window=std::int64_t(l[0])*128;
                if(std::min(a,c)<window/2){const auto symbol=l[6+unsigned(l[32]>>12)]>>12;
                    if(symbol<0||symbol>3)throw std::runtime_error("Original Herbology sequence symbol outside buffer54");
                    static constexpr std::array<unsigned,4> buttons{{1u<<6,1u<<7,1u<<4,1u<<5}};
                    mask_=buttons[std::size_t(symbol)];release_=true;
                    std::cout<<"PC_MAIN_HERBOLOGY_BUNNY_SYMBOL update="<<update<<" score="<<l[32]<<" symbol="<<symbol<<" angle="<<angle<<" first="<<first<<" ordinary_button="<<mask_<<'\n';
                }
            }
        }else if(won_&&!returned_&&!locked){
            NativeActorVmSnapshot controller,door;
            if(!world->snapshot_actor_vm(gam,28,controller,error)||controller.entry.script_index!=23||controller.state.local_count<1||
               controller.state.local_kind[0]!=hp1_native::gameplay::ValueKind::ActorReference)
                throw std::runtime_error("Original bunny door controller reference unavailable: "+error);
            std::uint32_t doorSlot=0;if(!world->snapshot_actor_reference(controller.state.locals[0],controller.state.local_script[0],doorSlot,error))throw std::runtime_error(error);
            const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==doorSlot;});
            if(found==order.normal.end()||!world->snapshot_actor_vm(gam,found->record_index,door,error))
                throw std::runtime_error("Original bunny controller door owner unavailable: "+error);
            // The nearby iterator first selects SproutTestRoom. Its success
            // callback129 resolves the actual exit door at WP67 into local22.
            // Wait for that original message/lookup; never invent the binding.
            if(door.entry.script_index==22){
                if(door.state.local_count<=22||door.state.local_kind[22]!=hp1_native::gameplay::ValueKind::ActorReference){return 0;}
                if(!world->snapshot_actor_reference(door.state.locals[22],door.state.local_script[22],doorSlot,error))throw std::runtime_error(error);
                const auto exit=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==doorSlot;});
                if(exit==order.normal.end()||!world->snapshot_actor_vm(gam,exit->record_index,door,error))throw std::runtime_error("Original Sprout success door reference unavailable: "+error);
            }
            if(door.entry.script_index!=58)throw std::runtime_error("Original Sprout success target is not its source door");
            const auto& d=door.state.position_q12;
            std::int32_t dyaw=0,pyaw=0;
            if(!hp1_native::gameplay::read_rotation_field(door.state,5,dyaw)||!hp1_native::gameplay::read_rotation_field(player.state,5,pyaw))throw std::runtime_error("Original practical door yaw unknown");
            const auto& dl=door.state.locals;
            const bool inside=p[0]>=dl[17]&&p[0]<=dl[19]&&p[2]>=dl[18]&&p[2]<=dl[20];
            if(exit_step_&&inside){
                // Interaction is source-owned rectangle + facing. Do not make
                // reaching an arbitrary tiny navigation point a prerequisite.
                if(std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(dyaw,pyaw)))>0x400000){
                    if(update%45<2){mask_=1u<<4;std::cout<<"PC_MAIN_HERBOLOGY_PRACTICAL_DOOR_PRESS update="<<update<<" door_slot="<<doorSlot<<" ordinary_square=1 source_fields_forced=0\n";}
                }else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{d[0],d[2]},pad->pad.camera_yaw,update);}
            }else{
                const std::array<std::int32_t,2> goal=exit_step_?std::array<std::int32_t,2>{{d[0],d[2]+350}}:std::array<std::int32_t,2>{{d[0],d[2]+5500}};
                if(!exit_step_&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<300){exit_step_=1;navigation_.reset_route_steering();}
                else{if(exit_step_&&std::hypot(double(p[0])-d[0],double(p[2])-d[2])<2500)navigation_.reset_route_steering();
                    mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}
            }
        }else if(!won_&&!game_&&!locked&&update>=120){
            const std::array<std::int32_t,2> stand{{b[0],b[2]+3500}};
            if(!phase_&&std::hypot(double(p[0])-stand[0],double(p[2])-stand[1])<400){phase_=1;navigation_.reset_route_steering();}
            if(!phase_)mask_=navigation_.steer_route_input(p,stand,pad->pad.camera_yaw,update);
            else if(cast_&&update<*cast_+45)mask_=1u<<5;
            else if(cast_&&update<*cast_+120)mask_=0;
            else if(target==bunny.slot){if(casts_>=3)throw std::runtime_error("Original target-selected Incendio casts did not start the bunny source handler");cast_=update;++casts_;mask_=1u<<5;
                std::cout<<"PC_MAIN_HERBOLOGY_BUNNY_CAST update="<<update<<" target="<<target<<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" ordinary_cross=1 source_fields_forced=0\n";}
            else mask_=navigation_.steer_route_input(p,{b[0],b[2]},pad->pad.camera_yaw,update);
        }
        if(update%60==0)std::cout<<"PC_MAIN_HERBOLOGY_CAST_PROGRESS update="<<update<<" player="<<p[0]<<','<<p[1]<<','<<p[2]<<" target="<<target<<" cursor="<<bunny.state.cursor<<" score="<<l[32]<<" active="<<l[39]<<" locked="<<locked<<" progress108="<<passed<<'\n';
        trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<target<<','<<bunny.state.cursor<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<unsigned(text->active)<<','<<mask_<<','<<bunny.script_words[54]<<','<<passed<<','<<bunny_live;
        for(unsigned i=0;i<65;++i){trace_<<','<<l[i];}
        trace_<<'\n';trace_.flush();return mask_;
    }
};
}
