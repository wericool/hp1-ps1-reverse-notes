#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard caller only. Original Doorway6 owns WP91 -> WP90 transfer.
class NativeMainHagridRoute {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_;
    std::optional<std::uint64_t> last_,talk_,control_,forest_control_;
    bool fireseed_=false;
    unsigned mask_=0,phase_=0,step_=0;
public:
    NativeMainHagridRoute(const std::filesystem::path& out,bool enabled,bool fireseed=false):fireseed_(fireseed){if(enabled){trace_.open(out/"hagrid-route.csv");if(!trace_)throw std::runtime_error("Hagrid route trace unavailable");trace_<<"update,phase,step,x,y,z,locked,text,hagrid_cursor,hagrid13,hagrid31,input\n";}}
    bool done()const noexcept{const auto& end=fireseed_?forest_control_:control_;return last_&&end&&*last_>=*end+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();
        if(fireseed_&&world&&world->entry()&&world->entry()->filename=="T1L2M003.WAD"&&session.scene_activations()==1){
            NativeActorUpdateOrder target_order;NativeActorVmSnapshot target_player;std::string target_error;
            if(!world->actor_pools()||!world->snapshot_actor_update_order(target_order,target_error))throw std::runtime_error("Forest target order unavailable: "+target_error);
            const auto slot=world->actor_pools()->shared_words[9][1];const auto actor=std::find_if(target_order.normal.begin(),target_order.normal.end(),[&](const auto& a){return a.slot==slot;});
            if(actor!=target_order.normal.end()&&world->snapshot_actor_vm(gam,actor->record_index,target_player,target_error)&&target_player.state.local_count>63){
                const auto* globals=world->actor_globals();
                if(!globals->values[4]&&!globals->values[12]&&!globals->script_frame_counter&&!target_player.state.locals[63]&&!world->dialogue_window()->active&&session.scene_completed_frames()>=120&&!forest_control_){forest_control_=update;std::cout<<"PC_MAIN_FIRESEED_ENTRY_CONTROL update="<<update<<" record="<<actor->record_index<<" pos="<<target_player.state.position_q12[0]<<','<<target_player.state.position_q12[1]<<','<<target_player.state.position_q12[2]<<" original_target=123 source_fields_forced=0\n";}
            }
            if(update>6500)throw std::runtime_error("Original forest target entry budget exhausted");
            return 0;
        }
        NativeActorUpdateOrder order;NativeActorVmSnapshot player,hagrid;std::string error;
        if(!world||!world->entry()||world->entry()->filename!="T1L2M002.WAD"||session.scene_activations()!=0||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Hagrid route actual M122 world/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Hagrid route primary unavailable: "+error);
        if(!world->snapshot_actor_vm(gam,5,hagrid,error)||hagrid.entry.script_index!=4||hagrid.state.local_count<=57)throw std::runtime_error("Original Hagrid binding unavailable: "+error);
        const auto& p=player.state.position_q12;const auto* g=world->actor_globals();const auto* text=world->dialogue_window();const auto* pad=world->primary_input();
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||text->active;
        if(!phase_&&p[0]<60000){phase_=1;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_HAGRID_INTERNAL_TRANSFER update="<<update<<" original_waypoint=91 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        const double distance=std::hypot(double(p[0])-hagrid.state.position_q12[0],double(p[2])-hagrid.state.position_q12[2]);
        if(phase_&&distance<6500&&text->active&&hagrid.state.locals[31]&&!talk_){talk_=update;std::cout<<"PC_MAIN_HAGRID_DIALOGUE update="<<update<<" cursor="<<hagrid.state.cursor<<" local13="<<hagrid.state.locals[13]<<" string="<<hagrid.state.locals[31]/4096<<" source_fields_forced=0\n";}
        if(talk_&&!locked&&!control_){control_=update;std::cout<<"PC_MAIN_HAGRID_RETURNED_CONTROL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        static constexpr std::array<std::array<std::int32_t,2>,15> approach{{{{91904,52992}},{{90880,52992}},{{90368,53504}},{{89856,53504}},{{88832,54528}},{{87808,54528}},{{87296,55040}},{{86784,55040}},{{86272,55552}},{{85248,55552}},{{84736,56064}},{{76544,56064}},{{73472,59136}},{{72960,59136}},{{68864,63232}}}};
        static constexpr std::array<std::array<std::int32_t,2>,14> grounds{{{{50944,69376}},{{51456,69888}},{{51456,70400}},{{52992,71936}},{{52992,72960}},{{53504,73472}},{{53504,73984}},{{54016,74496}},{{54016,75008}},{{54528,75520}},{{54528,76032}},{{55040,76544}},{{55040,77568}},{{55552,78080}}}};
        if(fireseed_&&control_&&phase_==1){phase_=2;step_=0;navigation_.reset_route_steering();}
        static constexpr std::array<std::array<std::int32_t,2>,38> gate{{{{55552,76032}},{{54016,76032}},{{49920,80128}},{{48384,80128}},{{47872,80640}},{{45312,80640}},{{41728,84224}},{{36096,84224}},{{35584,84736}},{{34048,84736}},{{33536,84224}},{{32000,84224}},{{28416,80640}},{{28416,80128}},{{17664,69376}},{{17664,68352}},{{17152,67840}},{{17152,67328}},{{16640,66816}},{{16640,66304}},{{16128,65792}},{{16128,65280}},{{15616,64768}},{{15616,64256}},{{15104,63744}},{{15104,62720}},{{14592,62208}},{{14592,61696}},{{14080,61184}},{{14080,60672}},{{13568,60160}},{{13568,59648}},{{13056,59136}},{{13056,58624}},{{12544,58112}},{{12544,57088}},{{9984,54528}},{{9984,51968}}}};
        if(update>=120&&!locked&&(!talk_||(fireseed_&&control_))&&pad&&pad->pad_known){
            if(phase_==2){
                if(step_<gate.size()){const auto& goal=gate[step_];const auto d=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);if(d<380){++step_;navigation_.reset_route_steering();}else{if(d<1200)navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}}
                else{NativeActorVmSnapshot door;if(!world->snapshot_actor_vm(gam,8,door,error)||door.entry.script_index!=6||door.state.locals[0]!=123*4096)throw std::runtime_error("Original Gargoyle Gate target binding unavailable");navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{10240,50800},pad->pad.camera_yaw,update);}
            }else{
            const auto count=phase_?grounds.size():approach.size();const auto* path=phase_?grounds.data():approach.data();
            if(step_<count){const auto& goal=path[step_];const auto d=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);if(d<380){++step_;navigation_.reset_route_steering();}else{if(d<1200)navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}}
            else if(!phase_){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{67000,63488},pad->pad.camera_yaw,update);}
            else if(distance>1800){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{hagrid.state.position_q12[0],hagrid.state.position_q12[2]-1200},pad->pad.camera_yaw,update);}
            else if(update%45==0)mask_=1u<<4;
            }
        }
        if(update%60==0)std::cout<<"PC_MAIN_HAGRID_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" locked="<<locked<<" hagrid_cursor="<<hagrid.state.cursor<<" local13="<<hagrid.state.locals[13]<<" local31="<<hagrid.state.locals[31]<<" source_fields_forced=0\n";
        trace_<<update<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<unsigned(text->active)<<','<<hagrid.state.cursor<<','<<hagrid.state.locals[13]<<','<<hagrid.state.locals[31]<<','<<mask_<<'\n';trace_.flush();
        if(update>6500)throw std::runtime_error("Original Hagrid route input budget exhausted; source state retained");
        return mask_;
    }
};
}
