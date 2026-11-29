#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Optional keyboard caller. Original actors own doors, terrain and scene requests.
class NativeMainFireseedsReturn {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,started_,control_;
    unsigned phase_=0,step_=0,mask_=0;
    std::uint64_t report_=0,moved_=0;
    std::array<std::int32_t,3> anchor_{};
public:
    NativeMainFireseedsReturn(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"fireseeds-return.csv");if(!trace_)throw std::runtime_error("Return trace unavailable");trace_<<"update,scene,activation,phase,step,x,y,z,health,locked,input\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Return world/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end())return 0;
        if(!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Return primary unavailable: "+error);
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto* save=world->progress();if(!save)throw std::runtime_error("Return progress unavailable");std::uint32_t health=0;
        for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Return health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        bool seeds=false,quest=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),94,seeds)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),3,quest)||!seeds||!quest)throw std::runtime_error("Return requires genuinely collected Fire Seeds");
        const bool origin=world->entry()->filename=="T1L2M006.WAD"&&session.scene_activations()==0;
        const bool target=world->entry()->filename=="T1L2M003.WAD"&&session.scene_activations()==1;
        if(!origin&&!target)throw std::runtime_error("Unexpected source return destination");
        if(!started_){if(update<120||locked)return 0;if(!origin||world->gameplay_progress()->scalars[0]!=21)throw std::runtime_error("Return requires source checkpoint21");started_=update;moved_=update;anchor_=p;std::cout<<"PC_MAIN_FIRESEEDS_RETURN_STARTED update="<<update<<" source_fields_forced=0\n";}
        if(target){if(!locked&&session.scene_completed_frames()>=120&&!control_){control_=update;std::cout<<"PC_MAIN_FIRESEEDS_RETURN_EXIT update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" original_target=123 source_fields_forced=0\n";}}
        else if(!locked&&pad&&pad->pad_known){
            auto steer=[&](std::array<std::int32_t,2> goal){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);};
            if(phase_==0){
                if(p[0]<90000&&p[1]<20000){phase_=1;step_=0;std::cout<<"PC_MAIN_FIRESEEDS_RETURN_INTERNAL_DOOR update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
                else {
                    std::optional<NativeActorVmSnapshot> door;
                    for(const auto& a:order.normal){NativeActorVmSnapshot candidate;if(!world->snapshot_actor_vm(gam,a.record_index,candidate,error))throw std::runtime_error(error);if(candidate.entry.script_index==34&&candidate.state.local_count>24&&candidate.state.locals[4]==19*4096){if(door)throw std::runtime_error("Ambiguous original high door");door=candidate;}}
                    if(!door||door->state.locals[8])throw std::runtime_error("Original unlocked return door unavailable");
                    const auto& l=door->state.locals;
                    if(p[0]>=l[17]&&p[0]<=l[19]&&p[2]>=l[18]&&p[2]<=l[20]&&std::abs(p[1]-door->state.position_q12[1])<819){if(update%45<2)mask_=1u<<4;else if(update%45<16)steer({112640,45500});}
                    else steer({112640,47104});
                }
            }else{
                static constexpr std::array<std::int32_t,2> path[]={
                    {78000,30720},{74000,30720},{70656,30720},{67584,30720},{63744,30464},{63232,30464},{63232,30976},{62208,30976},{62208,47872},{62720,47872},{62720,55552},{63232,55552},{67328,55552},{68352,55552},{68352,54016},{84224,54016},{84224,58624},{83712,58624},{83712,59136},{83200,59136},{83200,59648},{82688,59648},{82688,72448},{83200,72448},{83200,76032},{83712,76032},{83712,79104},
                    {83968,83000},{85000,86016},{87808,88832},{87296,92928},{87808,94976},{88832,98560},{89856,103168},{89856,104320},{88704,104320},{88704,104448},{88192,104448},{88192,105856},{88192,106496},{88832,108032},{89216,108032},{89216,108672},{90240,108672},{90240,108544},{90752,108544},{90880,109312},{89856,110336},{89856,114432},{90368,114944},{102144,114944},{103168,113920},{106240,113920},{106752,113408},{111360,113408},{111872,112896},{112384,112896},{114432,110848},{114944,111360},{114944,114944},{115456,115456},{115456,119040},{116480,120064},{116480,123136},{116736,125000},{116736,126500}};
                if(step_<std::size(path)){const auto& goal=path[step_];if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<400){++step_;navigation_.reset_route_steering();}else steer(goal);}
                else if(update%45<2)mask_=1u<<4;
            }
        }
        if(locked||std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>120||std::abs(p[1]-anchor_[1])>70){moved_=update;anchor_=p;}
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_FIRESEEDS_RETURN_PROGRESS update="<<update<<" scene="<<world->entry()->filename<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" health="<<health<<" locked="<<locked<<" source_fields_forced=0\n";}
        trace_<<update<<','<<world->entry()->filename<<','<<session.scene_activations()<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<health<<','<<locked<<','<<mask_<<'\n';trace_.flush();
        if(health<32768)throw std::runtime_error("Return encountered damage; preserve first source contact");
        if(!locked&&!target&&update>moved_+300)throw std::runtime_error("Return input stopped moving; preserve original collision evidence");
        if(update>12000)throw std::runtime_error("Original return remains unfinished");
        return mask_;
    }
};
}

