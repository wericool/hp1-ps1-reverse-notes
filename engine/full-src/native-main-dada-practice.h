#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Ordinary input after the source lesson and practice introduction have ended.
// A bounded observation is not the original practical completion criterion.
class NativeMainDadaPractice {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> started_,cast_,flare_,lit_,far_;
    unsigned mask_=0,step_=0,casts_=0;std::uint64_t last_=0;bool enabled_=false;
public:
    NativeMainDadaPractice(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"dada-practice.csv");if(!trace_)throw std::runtime_error("DADA practical trace unavailable");trace_<<"update,x,y,z,locked,input,step,target,charge,spell_mask,platform_cursor,platform_timer,platform_flags,flare,lit,casts\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(started_);}
    bool done()const noexcept{return enabled_&&started_&&last_>=*started_+1200;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,const NativeActorUpdateOrder& order,bool locked){
        last_=session.completed_frames();const auto u=last_;mask_=0;if(!started_){started_=u;std::cout<<"PC_MAIN_DADA_PRACTICE_STARTED update="<<u<<" source_fields_forced=0\n";}
        const auto* w=session.world();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto& p=player.state.position_q12;
        std::string error;NativeActorVmSnapshot platform;
        if(!w->snapshot_actor_vm(gam,78,platform,error)||platform.entry.script_index!=27||platform.state.local_count<12)throw std::runtime_error("Original DADAPlatforms78 unavailable: "+error);
        if(platform.state.locals[2]>0&&!lit_){lit_=u;std::cout<<"PC_MAIN_DADA_PLATFORM_REVEALED update="<<u<<" timer="<<platform.state.locals[2]<<" source_fields_forced=0\n";}
        std::uint32_t target=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference)w->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error);
        for(const auto& member:order.normal){NativeActorVmSnapshot child;
            if(w->snapshot_actor_vm(gam,member.record_index,child,error)&&child.entry.script_index==61&&child.script_words.size()==286&&!flare_){
                const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(child.slot-pool.base)+0xd8;
                if(!callback_bytes_known(pool.bytes,pool.byte_known,at,4)||callback_read(pool.bytes,at,4)!=platform.slot)throw std::runtime_error("DADA flare original platform parent differs");
                flare_=u;std::cout<<"PC_MAIN_DADA_FLARE_BORN update="<<u<<" record="<<member.record_index<<" platform_parent="<<platform.record_index<<" source_fields_forced=0\n";
            }
        }
        if(!locked&&pad&&pad->pad_known){
            const std::array<std::int32_t,2> stand{{120700,23500}};
            if(!step_&&std::hypot(double(p[0])-stand[0],double(p[2])-stand[1])<350){step_=1;navigation_.reset_route_steering();}
            if(!step_){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,stand,pad->pad.camera_yaw,u);}
            else if(cast_&&u<*cast_+45)mask_=1u<<5;
            else if(cast_&&u<*cast_+140)mask_=0;
            else if(!lit_&&target!=platform.slot){
                // Original SpellTarget49 selects only targets in its source cone.
                // Reaching stand does not establish Harry's final facing.
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{platform.state.position_q12[0],platform.state.position_q12[2]},pad->pad.camera_yaw,u);
            }
            else if(!lit_){
                if(casts_>=3)throw std::runtime_error("Ordinary DADA casts did not reveal the source platforms; retain evidence");
                cast_=u;++casts_;mask_=1u<<5;std::cout<<"PC_MAIN_DADA_PRACTICE_CAST update="<<u<<" target="<<target<<" spell_mask="<<g->values[61]<<" ordinary_cross=1 source_fields_forced=0\n";
            }else if(p[2]>9000){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{120700,8500},pad->pad.camera_yaw,u);}
            else if(!far_){far_=u;std::cout<<"PC_MAIN_DADA_PRACTICE_FAR_SIDE update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<target<<','<<player.state.locals[39]<<','<<g->values[61]<<','<<platform.state.cursor<<','<<platform.state.locals[2]<<','<<platform.state.field_a4<<','<<bool(flare_)<<','<<bool(lit_)<<','<<casts_<<'\n';trace_.flush();return mask_;
    }
};
}
