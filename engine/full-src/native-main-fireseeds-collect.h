#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Optional ordinary-input caller; original terrain, plant/seed scripts and flags own gameplay.
class NativeMainFireseedsCollect {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,started_,near_,cast_,control_;
    bool release_=false;
    std::uint64_t moved_at_=0,report_at_=0;
    std::array<std::int32_t,3> anchor_{};
    unsigned step_=0,phase_=0,mask_=0;
public:
    NativeMainFireseedsCollect(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"fireseeds-collect.csv");if(!trace_)throw std::runtime_error("Fire Seeds collection trace unavailable");trace_<<"update,phase,step,x,y,z,floor,health,locked,g4,g12,frame_owner,player63,plant_cursor,plant16,plant17,plant24,seed_x,seed_y,seed_z,seed_cursor,seed_parent,collected94,collected3,input,vertical,player12\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();std::string error;NativeActorUpdateOrder order;NativeActorVmSnapshot player,plant,seed;
        if(!world||!world->entry()||world->entry()->filename!="T1L2M006.WAD"||session.scene_activations()!=0||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Original M126 collection world unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Original Fire Seeds primary unavailable: "+error);
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& pos=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto& pool=world->actor_pools()->normal;const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe4,8)||callback_read(pool.bytes,at+0xe4,4)!=player.slot+0xe8)throw std::runtime_error("Original collection primary floor alias unavailable");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto* save=world->progress();
        if(!save||!(save->primary_known[0x560]&&save->primary_known[0x561]&&save->primary_known[0x562]&&save->primary_known[0x563]))throw std::runtime_error("Original collection health unavailable");
        std::uint32_t health_bits=0;for(unsigned b=0;b<4;++b)health_bits|=std::uint32_t(save->primary[0x560+b])<<(b*8);const auto health=std::int32_t(health_bits);
        bool collected=false,quest=false,intro=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),94,collected)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),3,quest)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),1175,intro))throw std::runtime_error("Original collection progress unavailable");
        const bool plant_live=world->snapshot_actor_vm(gam,7,plant,error)&&plant.entry.script_index==6&&plant.state.local_count>24;
        const bool seed_live=world->snapshot_actor_vm(gam,121,seed,error)&&seed.entry.script_index==6;
        std::uint32_t parent=0;
        if(seed_live){const auto offset=std::size_t(seed.slot-pool.base)+0xd8;if(!callback_bytes_known(pool.bytes,pool.byte_known,offset,4))throw std::runtime_error("Original seed parent unknown");parent=callback_read(pool.bytes,offset,4);}
        if(!started_){
            if(update<120||locked)return 0;
            if(world->gameplay_progress()->scalars[0]!=21||!intro||pos[1]<23000||pos[0]<105000)throw std::runtime_error("Collection caller requires original checkpoint21 after introduction");
            started_=update;moved_at_=update;anchor_=pos;std::cout<<"PC_MAIN_FIRESEEDS_COLLECTION_STARTED update="<<update<<" source_checkpoint=21 pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" source_fields_forced=0\n";
        }
        if(collected&&quest&&!locked&&!control_){control_=update;std::cout<<"PC_MAIN_FIRESEEDS_COLLECTED update="<<update<<" original94=1 original3=1 health="<<health<<" source_fields_forced=0\n";}
        static constexpr std::array<unsigned,0> takeoffs{};
        static constexpr std::array<std::int32_t,3> path[]={{112896,50560,25609},{118422,53125,25609},{123905,52585,25600},{127770,54400,25600},{131865,52249,25600},{134195,56217,25600},{135424,60416,25600},{136707,64514,25600},{141260,66840,25600},{145531,64880,25600},{147020,60227,25600},{147379,55083,25600},{147200,50944,25609},{147200,43264,25663},{146688,43264,25629},{146688,38656,25609},{146176,38656,25609},{146176,38144,25609},{145664,38144,25609},{145664,37632,25609},{140544,37632,25609},{140544,37120,25609},{140032,37120,25609},{140032,36608,25609},{135681,36605,25600},{130816,36608,25609},{130816,36096,25609},{124672,36096,25609},{124672,35584,25609},{124160,35584,25609},{124160,35072,25609},{123648,35072,25609},{123648,26368,25970},{123136,26368,25979},{123136,25344,26466},{122112,25344,26492},{122112,21248,26905},{120064,20224,26801},{119040,19712,26833},{114944,15104,26846},{115456,12032,27941},{115968,9472,27941},{123136,6912,26899},{124672,6912,26899},{128256,11520,26836},{130816,12032,27233},{129280,16640,27890},{129280,17152,27870},{128768,17152,27862},{128768,21760,27908}};
        const bool playing=plant_live&&plant.state.locals[24]!=0&&plant.state.locals[16]==0;
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!world->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error))throw std::runtime_error("Original Fireseed spell target unavailable: "+error);
        if(!control_&&playing){
            const auto& l=plant.state.locals;
            if(release_)release_=false;
            else if(l[17]>=0&&l[17]<5*4096){
                const auto angle=std::int32_t(std::uint32_t(l[18])<<7),first=std::int32_t(std::uint32_t(l[25])<<7),second=std::int32_t(std::uint32_t(l[25]+0x10000)<<7);
                const auto a=std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(angle,first))),b=std::abs(std::int64_t(hp1_native::gameplay::angle_difference_q12(angle,second)));
                if(std::min(a,b)<std::int64_t(l[0])*64){const auto symbol=l[6+unsigned(l[17]>>12)]>>12;if(symbol<0||symbol>3)throw std::runtime_error("Original Fireseed sequence symbol outside four source choices");static constexpr unsigned buttons[]={1u<<6,1u<<7,1u<<4,1u<<5};mask_=buttons[symbol];release_=true;std::cout<<"PC_MAIN_FIRESEEDS_PLANT_SYMBOL update="<<update<<" score="<<l[17]<<" symbol="<<symbol<<" angle="<<angle<<" first="<<first<<" ordinary_button="<<mask_<<" source_fields_forced=0\n";}
            }
        }else if(!control_&&!locked&&pad&&pad->pad_known){
            if(!phase_){
                if(plant_live&&std::hypot(double(pos[0])-plant.state.position_q12[0],double(pos[2])-plant.state.position_q12[2])<2000&&std::abs(pos[1]-plant.state.position_q12[1])<1800){phase_=1;near_=update;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_PLANT_APPROACH update="<<update<<" plant_cursor="<<plant.state.cursor<<" source_fields_forced=0\n";}
                else if(step_<std::size(path)){const auto& goal=path[step_];const auto distance=std::hypot(double(pos[0])-goal[0],double(pos[2])-goal[1]);const bool takeoff=std::find(std::begin(takeoffs),std::end(takeoffs),step_)!=std::end(takeoffs);const bool jumped=takeoff&&distance<1500&&pos[1]-floor>200&&g->values[16]>0;
                    if(jumped||(distance<(takeoff?160:500)&&pos[1]>=goal[2]-600&&std::abs(pos[1]-floor)<150)){if(jumped)std::cout<<"PC_MAIN_FIRESEEDS_SOURCE_JUMP_STARTED update="<<update<<" step="<<step_<<" vertical="<<g->values[16]<<" source_fields_forced=0\n";++step_;navigation_.reset_route_steering();if(takeoff&&step_<std::size(path))mask_=navigation_.steer_route_input(pos,{path[step_][0],path[step_][1]},pad->pad.camera_yaw,update);}
                    else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(pos,{goal[0],goal[1]},pad->pad.camera_yaw,update);}}
            }else if(seed_live&&!parent){phase_=2;navigation_.reset_route_steering();mask_=navigation_.steer_route_input(pos,{seed.state.position_q12[0],seed.state.position_q12[2]},pad->pad.camera_yaw,update);}
            else if(plant_live){const auto& q=plant.state.position_q12;if(std::hypot(double(pos[0])-q[0],double(pos[2])-q[2])>1000){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(pos,{q[0],q[2]},pad->pad.camera_yaw,update);}
                else if(near_&&update>*near_+120){
                    const auto desired=int(std::lround(std::atan2(double(q[0])-pos[0],double(q[2])-pos[2])*4096/6.283185307179586))&4095;const auto yaw=int((player.state.rotation_words[1]>>12)&4095);const auto difference=std::abs(((desired-yaw+2048)&4095)-2048);
                    if(cast_&&update<*cast_+45)mask_=1u<<5;else if(cast_&&update<*cast_+120)mask_=0;else if(target==plant.slot&&difference<128){cast_=update;mask_=1u<<5;std::cout<<"PC_MAIN_FIRESEEDS_PLANT_CAST update="<<update<<" target="<<target<<" source_fields_forced=0\n";}else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(pos,{q[0],q[2]},pad->pad.camera_yaw,update);}
                }else if(update%45<2)mask_=1u<<4;}
        }
        if(locked||std::hypot(double(pos[0])-anchor_[0],double(pos[2])-anchor_[2])>120||std::abs(pos[1]-anchor_[1])>70){moved_at_=update;anchor_=pos;}
        if(update>=report_at_){report_at_=update+60;std::cout<<"PC_MAIN_FIRESEEDS_COLLECTION_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" floor="<<floor<<" health="<<health<<" plant_cursor="<<(plant_live?plant.state.cursor:0)<<" locked="<<locked<<" source_fields_forced=0\n";}
        const auto& q=seed.state.position_q12;
        trace_<<update<<','<<phase_<<','<<step_<<','<<pos[0]<<','<<pos[1]<<','<<pos[2]<<','<<floor<<','<<health<<','<<locked<<','<<g->values[4]<<','<<g->values[12]<<','<<g->script_frame_counter<<','<<player.state.locals[63]<<','<<(plant_live?plant.state.cursor:0)<<','<<(plant_live?plant.state.locals[16]:-1)<<','<<(plant_live?plant.state.locals[17]:-1)<<','<<(plant_live?plant.state.locals[24]:-1)<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<(seed_live?seed.state.cursor:0)<<','<<parent<<','<<collected<<','<<quest<<','<<mask_<<','<<g->values[16]<<','<<player.state.locals[12]<<'\n';trace_.flush();
        if(health<32768)throw std::runtime_error("Original high route touched damaging terrain; preserve first source contact");
        if(health<=0||update>9000)throw std::runtime_error("Original Fire Seeds collection remains unfinished; preserve actual source state");
        if(!phase_&&!locked&&update>moved_at_+300)throw std::runtime_error("Original high route stopped moving; preserve actual collision/rock state");
        if(near_&&!control_&&update>*near_+1200)throw std::runtime_error("Original Fireseed interaction needs next source input; preserve actual minigame state");
        return mask_;
    }
};
}
