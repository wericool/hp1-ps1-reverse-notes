#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard only, after the original Fire Seeds exit. Original NPC owns hut request.
class NativeMainHagridReturn {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,started_,control_;
    unsigned step_=0,mask_=0,activation_=0;
    std::uint64_t report_=0,moved_=0;
    std::array<std::int32_t,3> anchor_{};
public:
    NativeMainHagridReturn(const std::filesystem::path& out,bool enabled){if(enabled){trace_.open(out/"hagrid-return.csv");if(!trace_)throw std::runtime_error("Hagrid return trace unavailable");trace_<<"update,scene,activation,step,x,y,z,health,locked,npc_cursor,npc3,npc13,input\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,npc;std::string error;
        if(!world||!world->entry()||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Hagrid return world unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end())return 0;
        if(!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Hagrid return primary unavailable: "+error);
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto* save=world->progress();if(!save)throw std::runtime_error("Hagrid return progress unavailable");std::uint32_t health=0;
        for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Hagrid return health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        bool seeds=false,quest=false,delivered=false;
        if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),94,seeds)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),3,quest)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),91,delivered))throw std::runtime_error("Hagrid return source progress unavailable");
        if(!started_&&(!seeds||!quest||delivered))throw std::runtime_error("Hagrid return requires collected, undelivered seeds");
        const auto scene=world->entry()->filename;
        const bool forest=scene=="T1L2M003.WAD"&&session.scene_activations()==0;
        const bool grounds=scene=="T1L2M002.WAD"&&session.scene_activations()==1;
        const bool hut=scene=="T1L2M004.WAD"&&session.scene_activations()==2;
        const bool returned=scene=="T1L2M002.WAD"&&session.scene_activations()==3;
        if(!forest&&!grounds&&!hut&&!returned)throw std::runtime_error("Unexpected original Hagrid return destination");
        if(!started_){if(update<120||locked)return 0;if(!forest)throw std::runtime_error("Hagrid return must begin at actual forest exit save");started_=update;moved_=update;anchor_=p;std::cout<<"PC_MAIN_HAGRID_RETURN_STARTED update="<<update<<" checkpoint="<<world->gameplay_progress()->scalars[0]<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        if(activation_!=session.scene_activations()){activation_=session.scene_activations();step_=0;moved_=update;anchor_=p;navigation_.reset_route_steering();std::cout<<"PC_MAIN_HAGRID_RETURN_SCENE update="<<update<<" scene="<<scene<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        auto steer=[&](std::array<std::int32_t,2> goal){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);};
        if(returned){if(!locked&&session.scene_completed_frames()>=120&&!control_){if(!seeds||quest||!delivered)throw std::runtime_error("Original delivery flags incomplete after hut return");control_=update;std::cout<<"PC_MAIN_HAGRID_DELIVERY_CONTROL update="<<update<<" original91=1 original3=0 original94=1 source_fields_forced=0\n";}}
        else if(hut){/* Original cutscene owns delivery and the return request. */}
        else if(!locked&&pad&&pad->pad_known){
            if(forest){
                static constexpr std::array<std::int32_t,2> path[]={{25000,20480},{31000,17000}};
                if(step_<std::size(path)){const auto& q=path[step_];if(std::hypot(double(p[0])-q[0],double(p[2])-q[1])<400)++step_;else steer(q);}
                else {
                    std::optional<NativeActorVmSnapshot> door;
                    for(const auto& a:order.normal){NativeActorVmSnapshot v;if(!world->snapshot_actor_vm(gam,a.record_index,v,error))throw std::runtime_error(error);if(v.entry.script_index==36&&v.state.local_count>24&&v.state.locals[3]==122*4096){if(door)throw std::runtime_error("Ambiguous original grounds door");door=v;}}
                    if(!door)throw std::runtime_error("Original grounds door unavailable");
                    const auto& l=door->state.locals;
                    if(p[0]>=l[17]&&p[0]<=l[19]&&p[2]>=l[18]&&p[2]<=l[20]){if(update%45<2)mask_=1u<<4;else if(update%45<16)steer({31000,12000});}
                    else steer({31000,14336});
                }
            }else{
                const bool npc_live=world->snapshot_actor_vm(gam,20,npc,error)&&npc.entry.script_index==9&&npc.state.local_count>33;
                if(!npc_live)throw std::runtime_error("Original seed-return Hagrid unavailable: "+error);
                static constexpr std::array<std::int32_t,2> path[]={
                    {9984,54528},{12544,57088},{12544,58112},{13056,58624},{13056,59136},{13568,59648},{13568,60160},{14080,60672},{14080,61184},{14592,61696},{14592,62208},{15104,62720},{15104,63744},{15616,64256},{15616,64768},{16128,65280},{16128,65792},{16640,66304},{16640,66816},{17152,67328},{17152,67840},{17664,68352},{17664,69376},{28416,80128},{28416,80640},{32000,84224},{33536,84224},{34048,84736},{35584,84736},{36096,84224},{41728,84224},{41000,85947}};
                if(step_<std::size(path)){const auto& q=path[step_];if(std::hypot(double(p[0])-q[0],double(p[2])-q[1])<400)++step_;else steer(q);}
                else if(std::hypot(double(p[0])-npc.state.position_q12[0],double(p[2])-npc.state.position_q12[2])>1200)steer({npc.state.position_q12[0],npc.state.position_q12[2]});
                else if(update%45<2)mask_=1u<<4;
            }
        }
        if(locked||std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>120||std::abs(p[1]-anchor_[1])>70){moved_=update;anchor_=p;}
        if(update>=report_){report_=update+60;std::cout<<"PC_MAIN_HAGRID_RETURN_PROGRESS update="<<update<<" scene="<<scene<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" health="<<health<<" locked="<<locked<<" source_fields_forced=0\n";}
        trace_<<update<<','<<scene<<','<<session.scene_activations()<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<health<<','<<locked<<','<<npc.state.cursor<<','<<(npc.state.local_count>13?npc.state.locals[3]:-1)<<','<<(npc.state.local_count>13?npc.state.locals[13]:-1)<<','<<mask_<<'\n';trace_.flush();
        if(health==0||health>32768)throw std::runtime_error("Hagrid return primary died or health is outside its source range");
        if(!locked&&!hut&&!returned&&update>moved_+400)throw std::runtime_error("Hagrid return needs next ordinary interaction; preserve source state");
        if(update>9000)throw std::runtime_error("Hagrid return unfinished");
        return mask_;
    }
};
}
