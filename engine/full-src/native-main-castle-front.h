#pragma once
#include "native-main-library-check.h"
#include "native-main-castle-skulls.h"
#include <fstream>
namespace hp1native {
// Source note71/72 directs the player to Hagrid through the castle front door.
// Ordinary walking/Square and spell input only. Source portal actors own the
// internal transfers; controller18 owns the double-skull continuation.
class NativeMainCastleFrontCheck {
    NativeMainLibraryCheck navigation_;
    NativeMainCastleSkulls skulls_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,pressed_,arrival_;
    unsigned mask_=0,phase_=0,step_=0,attempts_=0;
    std::uint64_t next_report_=0;
    bool hall_only_=false;
    inline static constexpr std::array<std::array<std::int32_t,2>,16> west_{{
        {{33283,52866}},{{32065,54599}},{{30339,55299}},{{27327,55618}},
        {{22781,55042}},{{21692,53698}},{{20924,48641}},{{19904,45504}},
        {{19849,42720}},{{16448,39232}},{{14080,40960}},{{9216,38144}},
        {{7168,34176}},{{6528,29440}},{{6144,26000}},{{6144,24576}}}};
    // Candidate turns sampled from the original434D0 static floor layers;
    // movement still uses actual source wall/floor/actor contacts at runtime.
    inline static constexpr std::array<std::array<std::int32_t,2>,12> east_{{
        {{87808,61184}},{{87808,62720}},{{89344,64256}},{{89344,66816}},
        {{90368,67840}},{{92416,67840}},{{92928,68352}},{{94976,68352}},
        {{98560,71936}},{{98560,73984}},{{100096,75520}},{{100352,75776}}}};
    inline static constexpr std::array<std::array<std::int32_t,2>,9> front_{{
        {{115968,28416}},{{112896,28416}},{{111872,27392}},{{109312,27392}},
        {{108800,26880}},{{105216,26880}},{{102144,23808}},{{104000,14000}},
        {{105000,10800}}}};
public:
    explicit NativeMainCastleFrontCheck(const std::filesystem::path& output,bool enabled,bool hall_only=false):skulls_(output,enabled&&!hall_only),hall_only_(hall_only){
        if(enabled){trace_.open(output/"castle-front.csv");if(!trace_)throw std::runtime_error("Castle front trace open failed");
            trace_<<"update,phase,step,x,y,z,locked,g4,g12,script_frames,text_active,input\n";}
    }
    bool done()const noexcept{return arrival_&&last_&&*last_>=*arrival_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;
        if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;
        if(!world||!world->entry())throw std::runtime_error("Castle front source world unavailable");
        if(world->entry()->filename!="T1L1M001.WAD"){
            if(!skulls_.completed()||session.scene_activations()!=1)throw std::runtime_error("Castle exit lacks actual double-skull completion witness");
            if(!arrival_&&session.scene_completed_frames()>=30&&world->source_visibility()->camera_present){arrival_=update;
                std::cout<<"PC_MAIN_CASTLE_GROUNDS_ARRIVAL update="<<update<<" scene="<<world->entry()->filename<<" source_controller=18 source_target=116 scene_frames="<<session.scene_completed_frames()<<" source_fields_forced=0\n";}
            return 0;
        }
        if(session.scene_activations()!=0||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Castle front actual M001 actor order unavailable: "+error);
        bool learned=false,note=false,finished=false;const auto* progress=world->gameplay_progress();
        if(!progress||!hp1_native::gameplay::progress_bit(*progress,100,learned)||!learned||!hp1_native::gameplay::progress_bit(*progress,294,note)||!note||!hp1_native::gameplay::progress_bit(*progress,60,finished)||(finished&&!skulls_.completed()))
            throw std::runtime_error("Castle grounds requires genuine learned100/read-note294 and unfinished60");
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});NativeActorVmSnapshot player;
        if(!primary||member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error))throw std::runtime_error("Castle front actual player unavailable: "+error);
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(phase_==0&&std::hypot(double(p[0])-88064,double(p[2])-57344)<2200&&std::abs(std::int64_t(p[1])-5120)<2000){
            phase_=1;step_=attempts_=0;pressed_.reset();navigation_.reset_route_steering();
            std::cout<<"PC_MAIN_CASTLE_INTERNAL_PORTAL update="<<update<<" original_waypoint=268 source_fields_forced=0\n";
        }
        if(phase_==1&&pressed_&&std::hypot(double(p[0])-116736,double(p[2])-28672)<2200&&std::abs(std::int64_t(p[1])-5120)<2000){
            phase_=2;step_=attempts_=0;pressed_.reset();navigation_.reset_route_steering();
            std::cout<<"PC_MAIN_CASTLE_FRONT_HALL_PORTAL update="<<update<<" original_waypoint=94 source_fields_forced=0\n";
        }
        if(phase_==1&&p[0]<50000)throw std::runtime_error("Ordinary route re-entered the internal portal; source world left unchanged");
        // Source NPC response can walk Harry off the upper landing. Continue
        // from the actual lower hall instead of attempting to climb back.
        if(phase_==2&&step_<7&&p[1]<2000&&p[2]<24000){step_=7;navigation_.reset_route_steering();
            std::cout<<"PC_MAIN_CASTLE_LOWER_HALL update="<<update<<" source_fields_forced=0\n";}
        if(update>=next_report_){next_report_=update+30;std::cout<<"PC_MAIN_CASTLE_FRONT_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<'\n';}
        if(hall_only_&&phase_==2&&locked)arrival_.reset();
        if(hall_only_&&phase_==2&&!locked&&!arrival_){arrival_=update;
            std::cout<<"PC_MAIN_CASTLE_HALL_CONTROL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(update>6000)throw std::runtime_error("Original castle front route did not finish within ordinary input budget");
        if(!hall_only_&&phase_==2&&step_>=front_.size())mask_=skulls_.input(session,gam,player);
        else if(!(hall_only_&&phase_==2)&&update>=120&&!locked&&pad&&pad->pad_known){
            const auto count=phase_==2?front_.size():phase_==1?east_.size():west_.size();
            if(step_<count){const auto& target=phase_==2?front_[step_]:phase_==1?east_[step_]:west_[step_];
                if(std::hypot(double(p[0])-target[0],double(p[2])-target[1])<450){++step_;navigation_.reset_route_steering();}
                else mask_=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,update);
            }else if(attempts_<4&&(!pressed_||update>*pressed_+120)){
                if(phase_==1){bool found=false;
                    for(const auto& a:order.normal){NativeActorVmSnapshot door;if(!world->snapshot_actor_vm(gam,a.record_index,door,error))continue;
                        if(door.entry.script_index==49&&door.state.local_count>6&&door.state.locals[3]==0&&door.state.locals[5]==0&&door.state.locals[6]==151552&&
                           std::hypot(double(door.state.position_q12[0])-100352,double(door.state.position_q12[2])-75776)<100){
                            if(found)throw std::runtime_error("Actual upper internal door ambiguous");
                            found=true;
                        }}
                    if(!found)throw std::runtime_error("Actual upper internal door to sourceWP94 unavailable");
                }
                pressed_=update;++attempts_;mask_=1u<<4;
                std::cout<<"PC_MAIN_CASTLE_FRONT_INTERACT update="<<update<<" phase="<<phase_<<" ordinary_square=1 source_fields_forced=0\n";
            }
        }
        trace_<<update<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<unsigned(text->active)<<','<<mask_<<'\n';
        if(!trace_)throw std::runtime_error("Castle front trace write failed");
        return mask_;
    }
};
}
