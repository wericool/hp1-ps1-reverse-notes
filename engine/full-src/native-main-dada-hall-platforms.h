#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
// Input-only platform traversal and the original132 request at Door169/own14.
class NativeMainDadaHallPlatforms {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,started_,cast_,lit_,far_,door_,control_;
    unsigned mask_=0,approach_=0,return_=0,hop_=0;bool enabled_=false,requested_=false,aligned_=true;std::uint32_t flare_=0;
public:
    NativeMainDadaHallPlatforms(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"dada-hall-platforms.csv");if(!trace_)throw std::runtime_error("DADA hall platform trace unavailable");trace_<<"update,x,y,z,locked,input,approach,hop,target,timer,flare,floor_type,floor,support,contact,request132,scene_activation\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(started_);}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& session)const noexcept{return requested_&&session.world()&&session.world()->entry()&&session.world()->entry()->filename=="T1L3M002.WAD"&&session.scene_activations()==1&&session.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();const auto* w=session.world();if(!w||!w->entry())return 0;
        const auto* request=w->scene_transition_request();if(request&&request->handler_effects_complete&&request->target==132&&!requested_){requested_=true;std::cout<<"PC_MAIN_DADA_CURSES_SOURCE_REQUEST update="<<u<<" target132=1 source_fields_forced=0\n";}
        if(last_==u){return mask_;}
        last_=u;mask_=0;if(!u||done()){return 0;}
        if(!started_)started_=u;
        const bool origin=w->entry()->filename=="T1L3M001.WAD"&&session.scene_activations()==0,target_scene=w->entry()->filename=="T1L3M002.WAD"&&session.scene_activations()==1;
        if(!origin&&!target_scene)throw std::runtime_error("Unexpected original DADA onward scene");
        NativeActorUpdateOrder order;NativeActorVmSnapshot player;std::string error;
        if(!w->actor_pools()||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA platforms current actor order unavailable: "+error);
        const auto slot=w->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
        if(member==order.normal.end()||!w->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("DADA platforms actual primary unavailable: "+error);
        const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();if(!g||!text||!pad||!pad->pad_known)throw std::runtime_error("DADA platform source controls unavailable");
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        if(target_scene){
            if(!requested_)throw std::runtime_error("Curse room activation lacks observed source request");
            if(locked)control_.reset();else if(session.scene_completed_frames()>=120&&!control_){control_=u;std::cout<<"PC_MAIN_DADA_CURSES_CONTROL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<",0,"<<approach_<<','<<hop_<<",0,0,"<<flare_<<",0,0,65535,0,1,1\n";trace_.flush();return 0;
        }
        NativeActorVmSnapshot platform;
        if(!w->snapshot_actor_vm(gam,69,platform,error)||platform.entry.script_index!=27||platform.state.local_count<12)throw std::runtime_error("Original DADAPlatforms69 unavailable: "+error);
        const auto& pool=w->actor_pools()->normal;
        std::uint32_t selected=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[59],g->value_origin[59],selected,error))throw std::runtime_error("DADA hall actual target unavailable: "+error);
        if(platform.state.locals[2]>0&&!lit_){lit_=u;std::cout<<"PC_MAIN_DADA_HALL_PLATFORMS_REVEALED update="<<u<<" timer="<<platform.state.locals[2]<<" source_fields_forced=0\n";}
        if(cast_&&!flare_){for(const auto& a:order.normal){NativeActorVmSnapshot child;
            if(w->snapshot_actor_vm(gam,a.record_index,child,error)&&child.entry.script_index==61&&child.script_words.size()==286){
                const auto at=std::size_t(child.slot-pool.base)+0xd8;
                if(callback_bytes_known(pool.bytes,pool.byte_known,at,4)&&callback_read(pool.bytes,at,4)==platform.slot){flare_=a.record_index;std::cout<<"PC_MAIN_DADA_HALL_FLARE update="<<u<<" record="<<flare_<<" platform_parent=69 source_fields_forced=0\n";}
            }
        }}
        unsigned floor_type=0,support=65535;std::int32_t floor=0;bool contact=false;
        const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("DADA hall actual floor unavailable");
        floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));floor_type=callback_read(pool.bytes,at+0xee,2);
        if((floor_type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("DADA hall dynamic support unavailable");support=callback_read(pool.bytes,at+0xf0,2);}
        static constexpr std::array<std::int32_t,2> hops[]={{{43640,70262}},{{40960,73600}},{{40960,77824}},{{45056,79872}}};
        if(lit_&&hop_<std::size(hops)&&(floor_type&3)==2){
            const auto support_slot=pool.base+support*pool.stride;const auto a=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& v){return v.slot==support_slot;});NativeActorVmSnapshot body;
            if(a!=order.normal.end()&&w->snapshot_actor_vm(gam,a->record_index,body,error)&&body.entry.script_index==27&&body.state.local_count==4&&body.state.position_q12[0]==hops[hop_][0]&&body.state.position_q12[2]==hops[hop_][1]){
                const auto link=std::size_t(body.slot-pool.base)+0xd8;
                contact=callback_bytes_known(pool.bytes,pool.byte_known,link,4)&&callback_read(pool.bytes,link,4)==platform.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
                if(contact){std::cout<<"PC_MAIN_DADA_HALL_PLATFORM_LANDED update="<<u<<" step="<<hop_<<" child="<<body.record_index<<" floor="<<floor<<" support="<<support<<" source_fields_forced=0\n";++hop_;aligned_=false;navigation_.reset_route_steering();}
            }
        }
        if(!locked){
            // Select/cast within the source target range, then return up the
            // original stair ramp before launching onto the floating bodies.
            static constexpr std::array<std::int32_t,2> approach[]={{{43008,62000}},{{43008,65000}},{{43640,67500}}};
            if(approach_<std::size(approach)&&std::hypot(double(p[0])-approach[approach_][0],double(p[2])-approach[approach_][1])<300){++approach_;navigation_.reset_route_steering();}
            if(approach_<std::size(approach)){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,approach[approach_],pad->pad.camera_yaw,u);}
            else if(cast_&&u<*cast_+45)mask_=1u<<5;
            else if(cast_&&!lit_&&u<*cast_+140)mask_=0;
            else if(!lit_){
                if(cast_)throw std::runtime_error("Target-selected hall cast did not reveal source platforms");
                if(selected==platform.slot){cast_=u;mask_=1u<<5;std::cout<<"PC_MAIN_DADA_HALL_CAST update="<<u<<" target="<<selected<<" source_fields_forced=0\n";}
                else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{platform.state.position_q12[0],platform.state.position_q12[2]},pad->pad.camera_yaw,u);}
            }else if(return_<1){
                // Original terrain has a raised stone here (floor1878), near the first body.
                static constexpr std::array<std::int32_t,2> back[]={{{47104,67800}}};
                if(std::hypot(double(p[0])-back[return_][0],double(p[2])-back[return_][1])<250){++return_;navigation_.reset_route_steering();if(return_==1)std::cout<<"PC_MAIN_DADA_HALL_REACHED_LAUNCH_STONE update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" timer="<<platform.state.locals[2]<<" source_fields_forced=0\n";}
                if(return_<1){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,back[return_],pad->pad.camera_yaw,u);}
            }else if(hop_<std::size(hops)){
                if(platform.state.locals[2]<=0)throw std::runtime_error("Original hall platform light expired before crossing");
                auto goal=hops[hop_];
                if(!aligned_&&hop_){goal=hops[hop_-1];if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<220){aligned_=true;goal=hops[hop_];}}
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(contact)mask_=0;
            }else if(!far_){
                const std::array<std::int32_t,2> goal{{43008,85000}};
                if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<350&&std::abs(p[1]-floor)<200&&(floor_type&3)==1){far_=u;std::cout<<"PC_MAIN_DADA_HALL_FAR_ALCOVE update="<<u<<" source_fields_forced=0\n";}
                else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);}
            }else{
                NativeActorVmSnapshot door;
                if(!w->snapshot_actor_vm(gam,169,door,error)||door.entry.script_index!=55||door.state.locals[3]!=132*4096||door.state.locals[4]!=14*4096)throw std::runtime_error("Original curse door169 unavailable: "+error);
                auto goal=std::array<std::int32_t,2>{{door.state.locals[15],door.state.locals[16]}};
                if(p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                    std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160)||signal&0x1000)throw std::runtime_error("Original curse entry door lock unavailable/locked");
                    const auto delta=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xffffffu;
                    if(std::min(delta,0x1000000u-delta)<=0x400000u)goal={door.state.position_q12[0],door.state.position_q12[2]};
                    else{mask_=u%45<2?1u<<4:0;if(mask_&&!door_){door_=u;std::cout<<"PC_MAIN_DADA_CURSES_DOOR_USE update="<<u<<" ordinary_square=1 source_fields_forced=0\n";}trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<approach_<<','<<hop_<<','<<selected<<','<<platform.state.locals[2]<<','<<flare_<<','<<floor_type<<','<<floor<<','<<support<<','<<contact<<','<<requested_<<",0\n";trace_.flush();return mask_;}
                }
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            }
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<approach_<<','<<hop_<<','<<selected<<','<<platform.state.locals[2]<<','<<flare_<<','<<floor_type<<','<<floor<<','<<support<<','<<contact<<','<<requested_<<",0\n";trace_.flush();
        if(u>*started_+2500){throw std::runtime_error("Original DADA hall platform input budget reached");}return mask_;
    }
};
}
