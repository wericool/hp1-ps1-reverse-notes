#pragma once
#include "native-main-transfig-practice.h"
#include "native-main-source-door-route.h"
#include "native-main-cloak-attic.h"
#include <fstream>
namespace hp1native {
// Upper141 original statue/lift/portal and Hedwig trigger. Keyboard only.
class NativeMainCloak {
    NativeMainSourceDoorRoute portrait_;NativeMainCloakAttic attic_route_;
    NativeMainTransfigPractice statue_;NativeMainLibraryCheck navigation_;
    bool enabled_=false,boarded_=false,top_=false,landed_=false,door_used_=false,portal_=false,triggered_=false;
    bool parcel_=false,resume_=false;
    unsigned mask_=0,step_=0;std::vector<std::array<std::int32_t,3>> upper_,hedwig_;
    std::optional<std::uint64_t> last_,control_,attic_,attic_control_,parcel_complete_,parcel_control_;std::ofstream trace_;
public:
    NativeMainCloak(const std::filesystem::path& out,bool enabled):portrait_(out,enabled&&std::getenv("HP1_CLOAK_PORTRAIT_CHECK")),attic_route_(out,enabled&&std::getenv("HP1_CLOAK_ATTIC_CHECK")),statue_(out,enabled,132,25,{{14336,26500}}),enabled_(enabled){
        if(!enabled_)return;
        parcel_=std::getenv("HP1_CLOAK_PARCEL_CHECK")!=nullptr;
        resume_=portrait_.enabled()||attic_route_.enabled();
        const auto read=[&](const char* key,auto& points){const auto path=std::getenv(key);if(!path)throw std::runtime_error("Cloak input path required");std::ifstream f(path);std::string line;if(!std::getline(f,line)||line!="x,y,z")throw std::runtime_error("Cloak input CSV header differs");while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream r(line);std::array<std::int32_t,3> v;if(!(r>>v[0]>>v[1]>>v[2]))throw std::runtime_error("Cloak input CSV row differs");points.push_back(v);}if(points.empty()||points.size()>256)throw std::runtime_error("Cloak input path extent differs");};
        read("HP1_CLOAK_UPPER_PATH",upper_);read("HP1_CLOAK_HEDWIG_PATH",hedwig_);
        trace_.open(out/"cloak141.csv");if(!trace_)throw std::runtime_error("Cloak trace unavailable");trace_<<"update,x,y,z,locked,input,statue_done,boarded,top,landed,door_used,portal,step,floor,type,support,table_y,hedwig_cursor,hedwig_auto,parcel97,triggered,control,health,peeves_cursor,race_cursor,attic,attic_control,parcel_complete,parcel_control\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return attic_route_.enabled()?attic_route_.done():portrait_.enabled()?portrait_.done():parcel_?parcel_complete_&&parcel_control_&&last_&&*last_>=*parcel_control_+90:triggered_&&control_&&last_&&*last_>=*control_+90;}
    bool destination_matches(const NativePcSession& s)const noexcept{return attic_route_.enabled()?attic_route_.destination_matches(s):portrait_.enabled()?portrait_.destination_matches(s):triggered_&&s.world()&&s.world()->entry()&&s.world()->entry()->filename=="T1L4M001.WAD"&&s.scene_activations()==0&&s.scene_completed_frames()>=120;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam){
        if(attic_route_.enabled()&&portal_)return attic_route_.input(s,gam);
        if(portrait_.enabled()&&portal_)return portrait_.input(s,gam);
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=s.world();if(!w||!w->entry()||w->entry()->filename!="T1L4M001.WAD"||s.scene_activations())throw std::runtime_error("Unexpected cloak story scene;preserve source state");
        const auto* pools=w->actor_pools();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* text=w->dialogue_window();const auto* progress=w->gameplay_progress();const auto* save=w->progress();NativeActorUpdateOrder order;std::string error;
        if(!pools||!g||!pad||!pad->pad_known||!text||!progress||!save||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Cloak current source owners unavailable: "+error);
        const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});NativeActorVmSnapshot player,table,hedwig;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||player.state.local_count<=63||!w->snapshot_actor_vm(gam,133,table,error)||table.entry.script_index!=26)throw std::runtime_error("Cloak actual player/table unavailable: "+error);
        bool cloak=false,auto1672=false,learned=false;if(!hp1_native::gameplay::progress_bit(*progress,97,cloak)||!hp1_native::gameplay::progress_bit(*progress,1672,auto1672)||!hp1_native::gameplay::progress_bit(*progress,101,learned)||!learned)throw std::runtime_error("Cloak original progress unavailable");
        const bool owl_live=w->snapshot_actor_vm(gam,16,hedwig,error)&&hedwig.entry.script_index==7;if(!owl_live&&!auto1672)throw std::runtime_error("Original cloak Hedwig absent before source completion");
        bool lower_done=statue_.done();
        if(resume_){bool done1729=false,done1730=false;NativeActorVmSnapshot old_statue;if(!cloak||!auto1672||!hp1_native::gameplay::progress_bit(*progress,1729,done1729)||!done1729||!hp1_native::gameplay::progress_bit(*progress,1730,done1730)||!done1730||!w->snapshot_actor_vm(gam,132,old_statue,error)||old_statue.entry.script_index!=25||old_statue.state.local_count!=82||old_statue.state.locals[46]!=4096)throw std::runtime_error("Cloak continuation existing source progress differs");lower_done=true;if(u==1)std::cout<<"PC_MAIN_CLOAK_EXISTING_PROGRESS update="<<u<<" lower_statue1729=1 lower_table1730=1 parcel97=1 source_fields_forced=0\n";}
        const auto& p=player.state.position_q12;const auto& q=table.state.position_q12;const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||text->active||player.state.locals[63];
        const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Cloak real floor unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Cloak lift support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        const bool contact=(type&3)==2&&pool.base+support*pool.stride==table.slot&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
        if(lower_done&&contact&&!boarded_){boarded_=true;std::cout<<"PC_MAIN_CLOAK_TABLE_BOARDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
        if(boarded_&&contact&&!top_&&std::hypot(double(q[0])-14848,double(q[2])-28800)<350&&std::abs(q[1]-15360)<250){top_=true;std::cout<<"PC_MAIN_CLOAK_TABLE_UPPER update="<<u<<" y="<<q[1]<<" source_fields_forced=0\n";}
        if(top_&&!landed_&&(type&3)==1&&std::abs(p[1]-13321)<500&&std::abs(p[1]-floor)<200&&g->values[16]<=0&&p[2]>31500){landed_=true;step_=0;std::cout<<"PC_MAIN_CLOAK_UPPER_LANDED update="<<u<<" floor="<<floor<<" source_fields_forced=0\n";}
        if(door_used_&&!portal_&&p[2]>53500&&p[2]<59500&&std::abs(p[1]-13321)<1000){portal_=true;step_=0;std::cout<<"PC_MAIN_CLOAK_INTERNAL_WARP update="<<u<<" original_wp222=1 source_fields_forced=0\n";}
        if(portal_&&owl_live&&hedwig.state.cursor!=2636&&!triggered_){triggered_=true;std::cout<<"PC_MAIN_CLOAK_HEDWIG_TRIGGER update="<<u<<" cursor="<<hedwig.state.cursor<<" source_fields_forced=0\n";}
        NativeActorVmSnapshot peeves,race;
        if(((!w->snapshot_actor_vm(gam,9,peeves,error)||peeves.entry.script_index!=7)&&!cloak)||!w->snapshot_actor_vm(gam,24,race,error)||race.entry.script_index!=7)throw std::runtime_error("Cloak original Peeves intro/race unavailable");
        if(parcel_&&triggered_&&!attic_&&p[0]>90000&&p[2]>100000&&p[1]>15000){attic_=u;std::cout<<"PC_MAIN_CLOAK_ATTIC_ENTRY update="<<u<<" peeves_cursor="<<peeves.state.cursor<<" source_fields_forced=0\n";}
        if(parcel_&&triggered_&&cloak&&!parcel_complete_){parcel_complete_=u;std::cout<<"PC_MAIN_CLOAK_PARCEL_SCENE_COMPLETE update="<<u<<" source_bit97=1 cloak_reward_unproven=1 source_fields_forced=0\n";}
        if(parcel_complete_){if(locked)parcel_control_.reset();else if(!parcel_control_){parcel_control_=u;std::cout<<"PC_MAIN_CLOAK_PARCEL_CONTROL update="<<u<<" source_fields_forced=0\n";}}
        if(attic_){if(locked)attic_control_.reset();else if(!attic_control_){attic_control_=u;std::cout<<"PC_MAIN_CLOAK_ATTIC_CONTROL update="<<u<<" race_cursor="<<race.state.cursor<<" source_fields_forced=0\n";}}
        if(triggered_){if(locked||!auto1672)control_.reset();else if(!control_){control_=u;std::cout<<"PC_MAIN_CLOAK_HEDWIG_CONTROL update="<<u<<" parcel97="<<cloak<<" source_fields_forced=0\n";}}
        if(u>=120&&!lower_done)mask_=statue_.input(s,gam,player,locked);
        else if(parcel_&&triggered_&&!attic_&&!parcel_complete_&&!locked){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{10378,60986},pad->pad.camera_yaw,u);}
        else if(u>=120&&!locked&&!triggered_){
            std::array<std::int32_t,2> goal;
            if(!top_)goal={q[0],q[2]};
            else if(!landed_)goal={14336,32768};
            else{
                const auto& path=portal_?hedwig_:upper_;while(step_<path.size()&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][2])<250&&std::abs(p[1]-path[step_][1])<500)++step_;
                if(step_<path.size())goal={path[step_][0],path[step_][2]};
                else if(portal_)goal={10303,60928};
                else{NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,176,door,error)||door.entry.script_index!=44||door.state.local_count<21||door.state.locals[3]!=0||door.state.locals[4]!=24*4096)throw std::runtime_error("Original cloak Door24 unavailable");goal={door.state.locals[15],door.state.locals[16]};if(std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<2500&&u%45<2){door_used_=true;mask_=1u<<4;}}
            }
            navigation_.reset_route_steering();mask_|=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
        }
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Cloak health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<lower_done<<','<<boarded_<<','<<top_<<','<<landed_<<','<<door_used_<<','<<portal_<<','<<step_<<','<<floor<<','<<type<<','<<support<<','<<q[1]<<','<<hedwig.state.cursor<<','<<auto1672<<','<<cloak<<','<<triggered_<<','<<bool(control_)<<','<<health<<','<<peeves.state.cursor<<','<<race.state.cursor<<','<<bool(attic_)<<','<<bool(attic_control_)<<','<<bool(parcel_complete_)<<','<<bool(parcel_control_)<<'\n';trace_.flush();
        if(!health||u>6000)throw std::runtime_error("Cloak ordinary input death/budget boundary");
        return mask_;
    }
};
}
