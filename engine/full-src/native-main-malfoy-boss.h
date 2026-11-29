#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Observe M006's original introduction after a real menu Load. No forced
// locks, animation completion, dialogue closure or boss state.
class NativeMainMalfoyBoss {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_,exit_trace_;
    std::optional<std::uint64_t> last_,control_,won_,exit_press_,arrival_;
    std::uint32_t held_=0;
    std::int32_t health_=-1;
    std::int32_t player_health_=-1;
    unsigned mask_=0;
    bool saw_lock_=false,fight_=false,follow_exit_=false,exit_request_=false;
public:
    explicit NativeMainMalfoyBoss(const std::filesystem::path& output,bool enabled,bool fight=false,bool follow_exit=false):fight_(fight),follow_exit_(follow_exit){
        if(enabled&&follow_exit_){exit_trace_.open(output/"malfoy-exit.csv");if(!exit_trace_)throw std::runtime_error("Malfoy exit trace open failed");
            exit_trace_<<"update,x,y,z,g4,g12,script_frames,player_l63,text_active,input\n";}
        if(enabled){trace_.open(output/"malfoy-boss.csv");if(!trace_)throw std::runtime_error("Malfoy boss trace open failed");
            trace_<<"update,x,y,z,locked,g4,g12,script_frames,player_l63,text_active,text_owner,boss_cursor,boss_l20,boss_l21,boss_l22,phase,health,held,candidate,cx,cy,cz,target,win60,input,boss_x,boss_y,boss_z,health_max,candidate_flight,player_health,player_max,frog,dodge\n";}
    }
    bool done()const noexcept{return follow_exit_?arrival_&&last_&&*last_>=*arrival_+30:fight_?won_&&last_&&*last_>=*won_+90:control_&&last_&&*last_>=*control_+30;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        if(fight_&&session.game_over()&&session.game_over()->active)
            throw std::runtime_error("Ordinary Malfoy fight reached the original Game Over; source progress was not forced");
        // A source cutscene can own the final walk through this door. Observe
        // its real request even during repeated presentation of the same world
        // update; a Square edge is not required for a source automatic exit.
        if(follow_exit_&&won_&&!exit_request_&&session.world()&&session.world()->entry()&&session.world()->entry()->filename=="T1L1M006.WAD"){
            const auto* request=session.world()->scene_transition_request();
            if(request&&request->handler_effects_complete&&request->target==138){exit_request_=true;
                std::cout<<"PC_MAIN_MALFOY_EXIT_SOURCE_REQUEST update="<<session.completed_frames()<<" target="<<request->target<<" source_fields_forced=0\n";}
        }
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorVmSnapshot player,boss;
        if(follow_exit_&&world&&world->entry()&&world->entry()->filename!="T1L1M006.WAD"){
            if(!won_||(!exit_press_&&!exit_request_)||session.scene_activations()!=1)throw std::runtime_error("Malfoy destination lacks original victory and source door request/input");
            if(!arrival_&&session.scene_completed_frames()>=30&&world->source_visibility()->camera_present){arrival_=update;
                std::cout<<"PC_MAIN_MALFOY_EXIT_ARRIVAL update="<<update<<" scene="<<world->entry()->filename<<" scene_frames="<<session.scene_completed_frames()<<" source_fields_forced=0\n";}
            return 0;
        }
        if(follow_exit_&&won_)return exit_input(session,gam);
        if(!world||!world->entry()||world->entry()->filename!="T1L1M006.WAD"||session.scene_activations()!=0||
           !world->snapshot_actor_vm(gam,1,player,error)||player.entry.script_index!=1||
           !world->snapshot_actor_vm(gam,5,boss,error)||boss.entry.script_index!=3||boss.state.local_count<30)
            throw std::runtime_error("Actual Malfoy boss scene/player/controller unavailable: "+error);
        bool skulls=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),267,skulls)||!skulls)
            throw std::runtime_error("Actual Malfoy boss Load lost double-skull267 progress");
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        saw_lock_=saw_lock_||locked;
        if(locked&&!fight_)control_.reset();
        else if(saw_lock_&&update>=120&&!control_){control_=update;
            std::cout<<"PC_MAIN_MALFOY_BOSS_CONTROL update="<<update<<" boss_cursor="<<boss.state.cursor<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        bool win=false;if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),60,win))throw std::runtime_error("Malfoy boss result60 unavailable");
        if(fight_&&win&&!control_&&!won_)throw std::runtime_error("Fight caller requires an unfinished60 save; completed M006 save is not a live victory continuation");
        if(fight_&&win&&!won_){won_=update;std::cout<<"PC_MAIN_MALFOY_BOSS_WON update="<<update<<" source60=1 source_fields_forced=0\n";}
        const auto& words=boss.script_words.words();if(words.size()<=89)throw std::runtime_error("Malfoy actual shared boss parameters unavailable");
        // Shared word87 is the maximum; actual remaining health is local27
        // (source hit handler1244..1267), retained through all three phases.
        const auto health=boss.state.locals[27];
        if(fight_&&control_&&health!=health_){std::cout<<"PC_MAIN_MALFOY_BOSS_HEALTH update="<<update<<" phase="<<words[86]<<" health="<<health<<" previous="<<health_<<" source_fields_forced=0\n";health_=health;}
        const auto* save=world->progress();if(!save)throw std::runtime_error("Malfoy actual player health image unavailable");
        const auto save_word=[&](unsigned at){std::uint32_t v=0;for(unsigned i=0;i<4;++i){if(at+i>=save->primary.size()||!save->primary_known[at+i])throw std::runtime_error("Malfoy player health byte unknown");v|=std::uint32_t(save->primary[at+i])<<(8*i);}return std::int32_t(v);};
        const auto player_health=save_word(0x560),player_max=save_word(0x564);
        if(fight_&&player_health!=player_health_){std::cout<<"PC_MAIN_MALFOY_PLAYER_HEALTH update="<<update<<" health="<<player_health<<" previous="<<player_health_<<" source_fields_forced=0\n";player_health_=player_health;}
        std::uint32_t held=0,target=0,candidate=UINT32_MAX,frog=UINT32_MAX;std::array<std::int32_t,3> point{},frog_point{},danger{};bool candidate_flight=false,dodge=false;
        if(fight_&&control_&&!won_&&!locked){
            NativeActorUpdateOrder order;if(!world->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
            double frog_distance=1e100,danger_distance=1e100;
            for(const auto& a:order.normal){NativeActorVmSnapshot item;
                if(!world->snapshot_actor_vm(gam,a.record_index,item,error)||(item.state.flags&0x01000000u))continue;
                if(item.entry.script_index==30&&player_health<player_max){const auto& q=item.state.position_q12;const auto distance=std::hypot(double(q[0])-p[0],double(q[2])-p[2]);
                    if(distance<frog_distance){frog_distance=distance;frog=a.record_index;frog_point=q;}}
                if(item.entry.script_index==20&&item.state.local_count>9&&item.state.locals[0]&&item.state.locals[8]&&!item.state.locals[9]&&item.state.locals[1]>=1024){
                    std::array<std::int32_t,3> q{{item.state.locals[2]+item.state.locals[5],0,item.state.locals[4]+item.state.locals[7]}};
                    const auto distance=std::hypot(double(q[0])-p[0],double(q[2])-p[2]);if(distance<3000&&distance<danger_distance){danger_distance=distance;danger=q;dodge=true;}}
            }
            if(g->values[89]){NativeActorVmSnapshot item;
                if(g->value_kind[89]!=hp1_native::gameplay::ValueKind::ActorReference||
                   !world->snapshot_actor_reference(g->values[89],g->value_origin[89],held,error))throw std::runtime_error("Malfoy actual held cracker reference unavailable: "+error);
                const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==held;});
                if(found==order.normal.end()||!world->snapshot_actor_vm(gam,found->record_index,item,error)||item.entry.script_index!=29)
                    throw std::runtime_error("Malfoy held G89 is not the actual cracker pickup actor");
                // Close the distance while the source pickup/ready animation
                // runs. A distant return gives Malfoy time to dodge its arc.
                const auto* pad=world->primary_input();
                const auto& b=boss.state.position_q12;
                if(pad&&pad->pad_known&&std::hypot(double(p[0])-b[0],double(p[2])-b[2])>1700){
                    constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                    const auto angle=std::atan2(double(b[0])-p[0],9700.-p[2])*4096/6.283185307179586;
                    const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));mask_=directions[unsigned(direction)&7u];
                }else if((update-*control_)%16<2)mask_=1u<<5;
            }else{
                double best=1e100;
                for(const auto& a:order.normal){NativeActorVmSnapshot item;
                    if(!world->snapshot_actor_vm(gam,a.record_index,item,error)||item.entry.script_index!=20||item.state.local_count<12||
                       item.state.locals[0]||item.state.locals[9]||(item.state.flags&0x01000000u)||
                       ((item.state.flags&0x40000000u)&&!item.state.locals[8]))continue;
                    auto goal=item.state.position_q12;const bool airborne=item.state.locals[8]!=0;
                    if(airborne){
                        // The flight is not catchable (source local8). Stand
                        // beside its predicted landing, then run into the
                        // grounded cracker with real G6 movement nonzero.
                        goal[0]=item.state.locals[2]+item.state.locals[5];goal[2]=item.state.locals[4]+item.state.locals[7];
                        goal[0]+=goal[0]>34500?1800:-1800;
                    }
                    // These are ordinary input goals inside the arena, not
                    // replacement projectile/player coordinates.
                    goal[0]=std::clamp(goal[0],27000,42300);goal[2]=std::clamp(goal[2],9600,14600);
                    const auto distance=std::hypot(double(goal[0])-p[0],double(goal[2])-p[2])-(airborne?0.:2000.);
                    if(distance<best){best=distance;candidate=a.record_index;point=goal;candidate_flight=airborne;}
                }
                const auto* pad=world->primary_input();if(pad&&pad->pad_known){
                    std::array<std::int32_t,2> goal;
                    if(candidate!=UINT32_MAX)goal={point[0],point[2]};
                    else goal={34500+((update/60)%2?700:-700),13200};
                    if(frog!=UINT32_MAX)goal={frog_point[0],frog_point[2]};
                    constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                    const auto angle=std::atan2(double(goal[0])-p[0],double(goal[1])-p[2])*4096/6.283185307179586;
                    const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));mask_=directions[unsigned(direction)&7u];
                }
            }
            if(dodge){const auto* pad=world->primary_input();if(pad&&pad->pad_known){
                constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
                // Dodge across the arena's wide X axis; the source boss
                // constrains Harry's Z lane to9420..14825.
                double dx=double(p[0])-danger[0];if(std::abs(dx)<300)dx=p[0]<34500?-3000.:3000.;
                if(p[0]<29000)dx=3000.;else if(p[0]>40600)dx=-3000.;
                const auto angle=std::atan2(dx,0.)*4096/6.283185307179586;
                const auto direction=std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0));mask_=directions[unsigned(direction)&7u];
            }}
            if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)
                world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
        }
        if(fight_&&held!=held_){std::cout<<"PC_MAIN_MALFOY_CRACKER_HELD update="<<update<<" slot="<<held<<" previous="<<held_<<" source_fields_forced=0\n";held_=held;navigation_.reset_route_steering();}
        trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<text->active<<','<<text->owner_ctx<<','<<boss.state.cursor;
        for(unsigned i:{20u,21u,22u})trace_<<','<<boss.state.locals[i];
        trace_<<','<<words[86]<<','<<health<<','<<held<<','<<candidate<<','<<point[0]<<','<<point[1]<<','<<point[2]<<','<<target<<','<<win<<','<<mask_;
        for(auto v:boss.state.position_q12)trace_<<','<<v;
        trace_<<','<<words[87]<<','<<candidate_flight<<','<<player_health<<','<<player_max<<','<<frog<<','<<dodge<<'\n';if(!trace_)throw std::runtime_error("Malfoy boss trace write failed");
        if(update>(fight_?10000u:3000u))throw std::runtime_error("Original Malfoy boss route exhausted its ordinary input budget");
        return mask_;
    }
private:
    unsigned exit_input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();const auto* world=session.world();std::string error;NativeActorVmSnapshot player;
        bool win=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),60,win)||!win||
           !world->snapshot_actor_vm(gam,1,player,error)||player.entry.script_index!=1)
            throw std::runtime_error("Post-Malfoy exit lost actual victory/player: "+error);
        // Malfoy and his guards are legitimately unlinked after their source
        // escape. No live boss snapshot is required to walk Harry to the door.
        const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(!locked&&pad&&pad->pad_known){
            const std::array<std::int32_t,2> goal{{34816,p[2]>10500?10000:7400}};
            if(std::hypot(double(p[0])-34816,double(p[2])-7400)<450){
                NativeActorVmSnapshot door;if(!world->snapshot_actor_vm(gam,6,door,error)||door.entry.script_index!=4||
                   door.state.local_count<1||door.state.locals[0]!=565248)throw std::runtime_error("Actual M006 exit door138 unavailable");
                if(!exit_press_||update>*exit_press_+120){exit_press_=update;mask_=1u<<4;
                    std::cout<<"PC_MAIN_MALFOY_EXIT_INTERACT update="<<update<<" source_door=138 ordinary_square=1 source_fields_forced=0\n";}
            }else mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);
        }
        exit_trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<unsigned(text->active)<<','<<mask_<<'\n';
        if(!exit_trace_)throw std::runtime_error("Malfoy exit trace write failed");
        if(update>10000)throw std::runtime_error("Original post-Malfoy exit exhausted its ordinary input budget");
        return mask_;
    }
};
}
