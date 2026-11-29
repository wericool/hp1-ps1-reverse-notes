#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
class NativeMainTransfigExit {
    NativeMainLibraryCheck navigation_;bool enabled_=false,active_=false,boarded_=false,top_=false,landed_=false,requested_=false,interlude_=false,returned_=false;
    unsigned mask_=0,step_=0;std::optional<std::uint64_t> last_,arrival_,control_;std::ofstream trace_;
public:
    NativeMainTransfigExit(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"transfig-exit.csv");if(!trace_)throw std::runtime_error("Transfiguration exit trace unavailable");trace_<<"update,scene,x,y,z,locked,input,step,boarded,top,landed,floor,type,support,table_x,table_y,table_z,table_cursor,request138,health\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return active_;}
    bool done()const noexcept{return arrival_&&control_&&last_&&*last_>=*arrival_+120&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return returned_&&s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L4M001.WAD"&&s.scene_activations()==2&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;active_=true;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("Transfiguration exit world unavailable");
        const auto scene=w->entry()->filename;const bool origin=scene=="T1L8M001.WAD"&&s.scene_activations()==0,interlude=scene=="T1L3M008.WAD"&&s.scene_activations()==1,target=scene=="T1L4M001.WAD"&&s.scene_activations()==2;
        if(!origin&&!interlude&&!target)throw std::runtime_error("Unexpected original Transfiguration exit scene");
        if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==138&&!requested_){if(!landed_)throw std::runtime_error("Transfiguration exit request without actual high landing");requested_=true;std::cout<<"PC_MAIN_TRANSFIG_EXIT_REQUEST update="<<u<<" target138=1 source_fields_forced=0\n";}
        const auto* receipt=s.last_activation();
        const bool source_entry=receipt&&receipt->activated&&receipt->filename==scene&&receipt->source_save34224&&receipt->source_pad12d74&&receipt->source_actor_clock10110;
        if(interlude&&!requested_){if(!landed_||!source_entry)throw std::runtime_error("House points lacks actual source entry receipt");requested_=true;std::cout<<"PC_MAIN_TRANSFIG_EXIT_REQUEST_RECEIPT update="<<u<<" target138=1 request_edge_not_sampled=1 source_fields_forced=0\n";}
        if(target&&!returned_){if(!interlude_||!source_entry)throw std::runtime_error("House points return lacks actual source entry receipt");returned_=true;std::cout<<"PC_MAIN_TRANSFIG_HOUSE_POINTS_RETURN_RECEIPT update="<<u<<" target141=1 request_edge_not_sampled=1 source_fields_forced=0\n";}
        if(interlude){if(!requested_)throw std::runtime_error("House points activation lacks original138 request");if(!interlude_){interlude_=true;std::cout<<"PC_MAIN_TRANSFIG_HOUSE_POINTS_ENTER update="<<u<<" source_fields_forced=0\n";}if(const auto* r=w->scene_transition_request();r&&r->handler_effects_complete&&r->target==141&&!returned_){returned_=true;std::cout<<"PC_MAIN_TRANSFIG_HOUSE_POINTS_REQUEST update="<<u<<" target141=1 source_fields_forced=0\n";}}
        const auto* pools=w->actor_pools();const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* pad=w->primary_input();const auto* save=w->progress();NativeActorUpdateOrder order;std::string error;
        if(!pools||!g||!text||!pad||!pad->pad_known||!save||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Transfiguration exit source owners unavailable: "+error);
        const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});NativeActorVmSnapshot player;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Transfiguration exit actual walking player unavailable: "+error);
        const auto& p=player.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Transfiguration lift actual floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Transfiguration lift support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        NativeActorVmSnapshot table;
        if(target){if(!returned_||!interlude_)throw std::runtime_error("Transfiguration exit activation lacks source request");if(!arrival_){arrival_=u;std::cout<<"PC_MAIN_TRANSFIG_EXIT_ACTIVATED update="<<u<<" source_fields_forced=0\n";}if(locked)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_TRANSFIG_EXIT_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        else if(origin){
            if(!w->snapshot_actor_vm(gam,64,table,error)||table.entry.script_index!=24)throw std::runtime_error("Original FloatingTable64 unavailable: "+error);
            const auto& q=table.state.position_q12;const bool contact=(type&3)==2&&pool.base+support*pool.stride==table.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
            if(contact&&!boarded_){boarded_=true;std::cout<<"PC_MAIN_TRANSFIG_TABLE_BOARDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
            if(contact&&boarded_&&!top_&&std::hypot(double(q[0])-58880,double(q[2])-30203)<350&&std::abs(q[1]-5120)<250){top_=true;std::cout<<"PC_MAIN_TRANSFIG_TABLE_TOP update="<<u<<" y="<<q[1]<<" source_fields_forced=0\n";}
            if(top_&&!landed_&&(type&3)==1&&p[1]>5000&&p[2]<28400&&std::abs(p[1]-floor)<200&&g->values[16]<=0){landed_=true;std::cout<<"PC_MAIN_TRANSFIG_HIGH_LANDING update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
            if(!locked){
                std::array<std::int32_t,2> goal;
                if(!boarded_){if(!step_&&std::hypot(double(p[0])-62000,double(p[2])-32000)<250)++step_;goal=step_?std::array<std::int32_t,2>{q[0],q[2]}:std::array<std::int32_t,2>{62000,32000};}
                else if(!top_)goal={q[0],q[2]};
                else if(!landed_)goal={59392,27500};
                else{NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,46,door,error)||door.entry.script_index!=14||door.state.local_count<17||door.state.locals[0]!=138*4096||door.state.locals[1]!=4096)throw std::runtime_error("Original high Doorway138 unavailable: "+error);goal={door.state.locals[11],door.state.locals[12]};if(std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<3000&&u%45<2)mask_=1u<<4;}
                navigation_.reset_route_steering();mask_|=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            }
        }
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Transfiguration exit health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        const auto& q=table.state.position_q12;trace_<<u<<','<<scene<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<boarded_<<','<<top_<<','<<landed_<<','<<floor<<','<<type<<','<<support<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<table.state.cursor<<','<<requested_<<','<<health<<'\n';trace_.flush();
        if(!health||u>9000)throw std::runtime_error("Transfiguration exit ordinary input death/budget boundary");
        return mask_;
    }
};
}
