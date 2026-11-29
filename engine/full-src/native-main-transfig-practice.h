#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include "native-main-transfig-exit.h"
#include <fstream>
namespace hp1native {
// Optional input for the original statue rhythm; no writes to source actors.
class NativeMainTransfigPractice {
    NativeMainTransfigExit exit_;
    unsigned target_record_=63,target_script_=23;std::array<std::int32_t,2> approach_point_{{61500,32000}};
    NativeMainLibraryCheck navigation_;bool enabled_=false,started_=false,beat_=false;
    unsigned step_=0,mask_=0,beats_=0;std::optional<std::uint64_t> last_,cast_,rhythm_,success_,control_;
    std::optional<std::array<std::int32_t,3>> previous_;std::ofstream trace_;
public:
    NativeMainTransfigPractice(const std::filesystem::path& out,bool enabled,unsigned target_record=63,unsigned target_script=23,std::array<std::int32_t,2> approach_point={{61500,32000}},const char* trace_name="transfig-practice.csv"):exit_(out,enabled&&std::getenv("HP1_TRANSFIG_EXIT_CHECK")),target_record_(target_record),target_script_(target_script),approach_point_(approach_point),enabled_(enabled){if(enabled_){trace_.open(out/trace_name);if(!trace_)throw std::runtime_error("Transfiguration practice trace unavailable");trace_<<"update,x,y,z,locked,input,step,target,cursor,phase,angle,judged,remaining,beats,cast,rhythm,success,control,points,health,floor,floor_type,vertical,speed\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return started_;}
    bool done()const noexcept{return exit_.enabled()?exit_.done():control_&&last_&&*last_>=*control_+90;}
    bool leaving(const NativePcSession& s)const noexcept{return exit_.enabled()&&s.scene_activations()!=0;}
    bool destination_matches(const NativePcSession& s)const noexcept{return exit_.enabled()?exit_.destination_matches(s):s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L8M001.WAD"&&s.scene_activations()==0;}
    unsigned destination_input(const NativePcSession& s,const std::filesystem::path& gam){return exit_.input(s,gam);}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        if(exit_.enabled()&&(exit_.active()||(control_&&s.completed_frames()>=*control_+90)))return exit_.input(s,gam);
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;started_=true;
        const auto* w=s.world();const auto* pools=w->actor_pools();const auto* pad=w->primary_input();const auto* g=w->actor_globals();const auto* save=w->progress();NativeActorVmSnapshot target;std::string error;
        if(!pools||!pad||!pad->pad_known||!g||!save||!w->snapshot_actor_vm(gam,target_record_,target,error)||target.entry.script_index!=target_script_||target.state.local_count!=82)throw std::runtime_error("Original configured practice statue unavailable: "+error);
        const auto& p=player.state.position_q12;const auto& v=target.state.locals;
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Avifors cast actual floor unavailable");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto floor_type=callback_read(pool.bytes,at+0xee,2);
        const auto speed=previous_?std::hypot(double(p[0])-(*previous_)[0],double(p[2])-(*previous_)[2]):0;previous_=p;
        const bool grounded=std::abs(p[1]-floor)<200&&g->values[16]<=0;
        const auto distance=std::hypot(double(p[0])-target.state.position_q12[0],double(p[2])-target.state.position_q12[2]);
        std::uint32_t selected=0;if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[59],g->value_origin[59],selected,error))throw std::runtime_error("Transfiguration current selected target unavailable");
        const bool playing=cast_&&target.state.cursor<1082&&v[37]!=0;
        if(playing&&!rhythm_){rhythm_=u;std::cout<<"PC_MAIN_TRANSFIG_STATUE_RHYTHM update="<<u<<" cursor="<<target.state.cursor<<" source_fields_forced=0\n";}
        if(v[46]==4096&&!success_){if(!rhythm_)throw std::runtime_error("Statue transformed without observed source rhythm");success_=u;std::cout<<"PC_MAIN_TRANSFIG_STATUE_TRANSFORMED update="<<u<<" source_local46=4096 source_fields_forced=0\n";}
        if(success_){if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_TRANSFIG_STATUE_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(playing){
            // Original script23 words386..408: strict angular window and
            // local38==0; source checks actual Cross bit at words380..383.
            const auto lower=std::int64_t(0x400000)-((std::int64_t(0x180000)*v[1])>>12);
            const auto upper=std::int64_t(0x400000)+((std::int64_t(0x200000)*v[1])>>12);
            if(v[38]!=0)beat_=false;
            else if(!beat_&&v[37]>lower&&v[37]<upper){mask_=1u<<5;beat_=true;++beats_;std::cout<<"PC_MAIN_TRANSFIG_STATUE_BEAT update="<<u<<" beat="<<beats_<<" angle="<<v[37]<<" source_fields_forced=0\n";}
        }else if(cast_){if(u<*cast_+12)mask_=1u<<5;else if(u>*cast_+180)throw std::runtime_error("Ordinary Avifors cast did not start source rhythm");}
        else if(!locked){
            const std::array<std::int32_t,2> route[]={approach_point_,{{target.state.position_q12[0],target.state.position_q12[2]}}};
            while(step_<std::size(route)&&std::hypot(double(p[0])-route[step_][0],double(p[2])-route[step_][1])<250)++step_;
            const auto goal=step_<std::size(route)?route[step_]:std::array<std::int32_t,2>{target.state.position_q12[0],target.state.position_q12[2]};
            if(selected==target.slot&&distance<3500&&grounded&&speed<60){cast_=u;mask_=1u<<5;std::cout<<"PC_MAIN_TRANSFIG_STATUE_CAST update="<<u<<" target_record="<<target_record_<<" source_fields_forced=0\n";}
            else if(distance<3500&&(!grounded||selected==target.slot))mask_=0;
            else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);}
        }
        auto word=[&](unsigned at){std::uint32_t n=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[at+i])throw std::runtime_error("Transfiguration practice save word unknown");n|=std::uint32_t(save->primary[at+i])<<(8*i);}return n;};
        const auto health=word(0x560),points=word(0x3d8)/4096;
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<selected<<','<<target.state.cursor<<','<<v[46]<<','<<v[37]<<','<<v[38]<<','<<v[5]<<','<<beats_<<','<<bool(cast_)<<','<<bool(rhythm_)<<','<<bool(success_)<<','<<bool(control_)<<','<<points<<','<<health<<','<<floor<<','<<floor_type<<','<<g->values[16]<<','<<speed<<'\n';trace_.flush();
        if(!health||u>6500)throw std::runtime_error("Transfiguration statue input death/budget boundary");
        return mask_;
    }
};
}
