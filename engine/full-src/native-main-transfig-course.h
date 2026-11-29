#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Opt-in ordinary input only. Actual support authenticates each platform.
class NativeMainTransfigCourse {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    bool enabled_=false,requested_=false;unsigned mask_=0,approach_=0,platform_=0;
    std::optional<std::uint64_t> last_,warp_,arrival_;
public:
    NativeMainTransfigCourse(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"transfig-course.csv");if(!trace_)throw std::runtime_error("Transfiguration course trace unavailable");trace_<<"update,scene,x,y,z,locked,input,approach,platform,floor,type,support,contact,timer_cursor,timer0,timer1,timer4,vertical,health,teacher_cursor,request181\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return last_&&arrival_&&*last_>=*arrival_+120;}
    bool destination_matches(const NativePcSession& s)const noexcept{return requested_&&s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L8M001.WAD"&&s.scene_activations()==1&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("Transfiguration source world unavailable");
        if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==181&&!requested_){requested_=true;std::cout<<"PC_MAIN_TRANSFIG_SOURCE_REQUEST update="<<u<<" target181=1 source_fields_forced=0\n";}
        if(w->entry()->filename=="T1L8M001.WAD"&&s.scene_activations()==1){if(!requested_)throw std::runtime_error("Transfiguration lesson lacks actual source request");if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_TRANSFIG_LESSON_ACTIVATED update="<<u<<" source_fields_forced=0\n";}return 0;}
        if(w->entry()->filename!="T1L4M002.WAD"||s.scene_activations())throw std::runtime_error("Unexpected Transfiguration course scene");
        const auto* pools=w->actor_pools();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* text=w->dialogue_window();const auto* save=w->progress();NativeActorUpdateOrder order;std::string error;
        if(!pools||!g||!pad||!pad->pad_known||!text||!save||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Transfiguration course source owners unavailable: "+error);
        const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});NativeActorVmSnapshot player,timer,teacher;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63||!w->snapshot_actor_vm(gam,3,timer,error)||timer.entry.script_index!=3||timer.state.local_count<5||!w->snapshot_actor_vm(gam,133,teacher,error)||teacher.entry.script_index!=35)throw std::runtime_error("Transfiguration original player/timer/teacher unavailable: "+error);
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Transfiguration actual floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Transfiguration support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Transfiguration health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        if(!health)throw std::runtime_error("Transfiguration course reached actual death");
        if(!warp_&&p[0]>50000&&p[2]>90000){warp_=u;approach_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_TRANSFIG_INTERNAL_WARP update="<<u<<" platforms="<<platform_<<" source_fields_forced=0\n";}
        static constexpr unsigned records[]={43,46,47,48,49,64,65,66};bool contact=false;
        if(platform_<std::size(records)){
            NativeActorVmSnapshot body;if(!w->snapshot_actor_vm(gam,records[platform_],body,error)||body.entry.script_index!=17)throw std::runtime_error("Transfiguration original collapsing support unavailable: "+error);
            contact=(type&3)==2&&pool.base+support*pool.stride==body.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
            if(contact){std::cout<<"PC_MAIN_TRANSFIG_PLATFORM_LANDED update="<<u<<" record="<<records[platform_]<<" floor="<<floor<<" source_fields_forced=0\n";++platform_;navigation_.reset_route_steering();}
        }
        if(!locked){
            std::array<std::int32_t,2> goal;
            if(!warp_){
                static constexpr std::array<std::int32_t,2> entry[]={{{6144,55296}},{{4096,52224}}};
                while(approach_<std::size(entry)&&std::hypot(double(p[0])-entry[approach_][0],double(p[2])-entry[approach_][1])<260)++approach_;
                if(approach_<std::size(entry))goal=entry[approach_];
                else if(platform_<5){NativeActorVmSnapshot body;if(!w->snapshot_actor_vm(gam,records[platform_],body,error))throw std::runtime_error("Transfiguration next platform unavailable");goal={body.state.position_q12[0],body.state.position_q12[2]};}
                else{goal={6144,18432};if(p[2]<22000){NativeActorVmSnapshot door;bool found=false;for(const auto& a:order.normal){NativeActorVmSnapshot d;if(w->snapshot_actor_vm(gam,a.record_index,d,error)&&d.entry.script_index==50&&d.state.local_count>20&&d.state.locals[4]==30*4096){if(found)throw std::runtime_error("Transfiguration internal door ambiguous");found=true;door=std::move(d);}}if(!found)throw std::runtime_error("Transfiguration actual Door30 unavailable");goal={door.state.locals[15],door.state.locals[16]};mask_=u%40<2?1u<<4:0;}}
            }else{
                static constexpr std::array<std::int32_t,2> lower[]={{{59392,92160}},{{59392,88064}}};
                while(approach_<std::size(lower)&&std::hypot(double(p[0])-lower[approach_][0],double(p[2])-lower[approach_][1])<260)++approach_;
                if(approach_<std::size(lower))goal=lower[approach_];
                else if(platform_<std::size(records)){if(platform_<5)throw std::runtime_error("Source warp skipped unobserved initial platforms");NativeActorVmSnapshot body;if(!w->snapshot_actor_vm(gam,records[platform_],body,error))throw std::runtime_error("Transfiguration lower support unavailable");goal={body.state.position_q12[0],body.state.position_q12[2]};}
                else{goal={51324,69377};if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<2500)mask_=u%40<2?1u<<4:0;}
            }
            navigation_.reset_route_steering();mask_|=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
        }else if(text->active&&text->choice&&text->delay_5c9==0)mask_=u%40<2?1u<<4:0;
        trace_<<u<<','<<w->entry()->filename<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<approach_<<','<<platform_<<','<<floor<<','<<type<<','<<support<<','<<contact<<','<<timer.state.cursor<<','<<timer.state.locals[0]<<','<<timer.state.locals[1]<<','<<timer.state.locals[4]<<','<<g->values[16]<<','<<health<<','<<teacher.state.cursor<<','<<requested_<<'\n';trace_.flush();
        if(u>3000)throw std::runtime_error("Transfiguration course ordinary input budget reached");
        return mask_;
    }
};
}
