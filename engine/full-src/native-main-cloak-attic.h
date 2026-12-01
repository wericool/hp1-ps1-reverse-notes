#pragma once
#include "native-main-transfig-practice.h"
#include "native-main-peeves-race.h"
#include <fstream>
namespace hp1native {
// Upper-room source statue/lift and actual Doorway21 -> waypoint112.
class NativeMainCloakAttic {
    NativeMainPeevesRace race_input_;
    NativeMainTransfigPractice statue_;NativeMainLibraryCheck navigation_;bool enabled_=false,boarded_=false,top_=false,landed_=false,used_=false,race_started_=false,saw_lock_=false;
    unsigned mask_=0;std::optional<std::uint64_t> last_,warp_,control_;std::ofstream trace_;
public:
    NativeMainCloakAttic(const std::filesystem::path& out,bool enabled):race_input_(out,enabled&&std::getenv("HP1_CLOAK_RACE_CHECK")),statue_(out,enabled,134,25,{{12800,61500}},"upper-statue.csv"),enabled_(enabled){if(enabled_){trace_.open(out/"cloak-attic.csv");if(!trace_)throw std::runtime_error("Attic input trace unavailable");trace_<<"update,x,y,z,locked,input,statue_done,boarded,top,landed,door_used,warp,floor,type,support,table_x,table_y,table_z,race_cursor,race_started,race_local5,control,health\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return race_input_.enabled()?race_input_.done():warp_&&control_&&last_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return bool(warp_)&&s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L4M001.WAD"&&s.scene_activations()==0&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(done())return 0;
        const auto* w=s.world();if(!w||!w->entry()||w->entry()->filename!="T1L4M001.WAD"||s.scene_activations())throw std::runtime_error("Unexpected original attic scene");
        const auto* pools=w->actor_pools();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* text=w->dialogue_window();const auto* save=w->progress();NativeActorUpdateOrder order;std::string error;
        if(!pools||!g||!pad||!pad->pad_known||!text||!save||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Attic current source owners unavailable");
        const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});NativeActorVmSnapshot player,table,race;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63||!w->snapshot_actor_vm(gam,135,table,error)||table.entry.script_index!=26)throw std::runtime_error("Attic actual player/lift unavailable: "+error);
        const bool raceKnown=w->snapshot_actor_vm(gam,24,race,error)&&race.entry.script_index==7&&race.state.local_count>=6;
        // The race observer checks the winning script and the spawned cloak once Peeves retires.
        if(!raceKnown&&!race_input_.active())throw std::runtime_error("Attic original Peeves unavailable before race");
        bool statue_done=statue_.done();if(race_input_.enabled()){const auto* progress=w->gameplay_progress();NativeActorVmSnapshot completed;bool a=false,b=false;if(!progress||!hp1_native::gameplay::progress_bit(*progress,1731,a)||!a||!hp1_native::gameplay::progress_bit(*progress,1732,b)||!b||!w->snapshot_actor_vm(gam,134,completed,error)||completed.entry.script_index!=25||completed.state.local_count!=82||completed.state.locals[46]!=4096)throw std::runtime_error("Peeves saved upper statue/table progress differs");statue_done=true;}
        const auto& p=player.state.position_q12;const auto& q=table.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Attic real floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Attic actual support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        const bool contact=(type&3)==2&&pool.base+support*pool.stride==table.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
        if(statue_done&&contact&&!boarded_){boarded_=true;std::cout<<"PC_MAIN_ATTIC_TABLE_BOARDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
        if(boarded_&&contact&&!top_&&std::hypot(double(q[0])-10369,double(q[2])-58873)<350&&std::abs(q[1]-20992)<250){top_=true;std::cout<<"PC_MAIN_ATTIC_TABLE_UPPER update="<<u<<" table_y="<<q[1]<<" source_fields_forced=0\n";}
        if(top_&&!landed_&&(type&3)==1&&floor>20000&&p[2]>61000&&std::abs(p[1]-floor)<200&&g->values[16]<=0){landed_=true;std::cout<<"PC_MAIN_ATTIC_HIGH_LANDING update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
        if(top_&&!warp_){NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,25,door,error)||door.entry.script_index!=11||door.state.local_count<17||door.state.locals[0]!=0||door.state.locals[1]!=21*4096)throw std::runtime_error("Original automatic attic Doorway21 unavailable");if(!used_&&locked&&std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<2000&&std::abs(p[1]-door.state.position_q12[1])<2500){used_=true;std::cout<<"PC_MAIN_ATTIC_AUTO_DOOR_ENTER update="<<u<<" door_cursor="<<door.state.cursor<<" source_floor="<<floor<<" source_fields_forced=0\n";}}
        if(used_&&!warp_&&p[0]>85000&&p[2]>120000&&p[1]>16000&&p[1]<19000){warp_=u;std::cout<<"PC_MAIN_ATTIC_SOURCE_WARP update="<<u<<" destination_wp112=1 source_fields_forced=0\n";}
        if(warp_&&raceKnown){saw_lock_=saw_lock_||locked;if(race.state.cursor!=1006&&!race_started_){race_started_=true;std::cout<<"PC_MAIN_ATTIC_RACE_ENTERED update="<<u<<" cursor="<<race.state.cursor<<" source_fields_forced=0\n";}if(locked)control_.reset();else if(saw_lock_&&race_started_&&!control_){control_=u;std::cout<<"PC_MAIN_ATTIC_RACE_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        if(race_input_.enabled()&&(race_input_.active()||(warp_&&control_)))mask_=race_input_.input(s,gam,player,locked,order);
        else if(!statue_done)mask_=statue_.input(s,gam,player,locked);
        else if(!locked&&!warp_){
            std::array<std::int32_t,2> goal;
            if(!top_)goal={q[0],q[2]};else if(!landed_)goal={10240,62464};
            else{NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,25,door,error)||door.entry.script_index!=11||door.state.local_count<17||door.state.locals[0]!=0||door.state.locals[1]!=21*4096)throw std::runtime_error("Original upper Doorway21 unavailable");goal={door.state.locals[11],door.state.locals[12]};if(std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<2500&&u%45<2){used_=true;mask_=1u<<4;}}
            navigation_.reset_route_steering();mask_|=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
        }
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Attic health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<statue_done<<','<<boarded_<<','<<top_<<','<<landed_<<','<<used_<<','<<bool(warp_)<<','<<floor<<','<<type<<','<<support<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<(raceKnown?std::to_string(race.state.cursor):"")<<','<<race_started_<<','<<(raceKnown?std::to_string(race.state.locals[5]):"")<<','<<bool(control_)<<','<<health<<'\n';trace_.flush();
        if(!health||u>7500)throw std::runtime_error("Attic ordinary input death/budget boundary");
        return mask_;
    }
};
}
