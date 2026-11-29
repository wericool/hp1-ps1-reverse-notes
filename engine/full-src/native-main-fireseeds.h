#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Keyboard-only caller. Potion, Puffskein AI and updraft are original owners.
class NativeMainFireseeds {
    NativeMainLibraryCheck navigation_;
    std::ofstream trace_,upper_trace_,high_trace_;
    bool continue_=false,lever_goal_=false,high_goal_=false;
    std::optional<std::uint64_t> last_,healed_,awakened_,vent_,launched_,plateau_,upper_vent_,upper_launch_,grown_once_,grown_twice_,high_vent_,high_launch_,control_;
    unsigned mask_=0,phase_=0,step_=0,potion_slot_=0;
    std::uint64_t next_report_=0,moved_at_=0;
    std::array<std::int32_t,3> anchor_{};
public:
    NativeMainFireseeds(const std::filesystem::path& out,bool enabled,bool continuation=false,bool lever_goal=false,bool high_goal=false):continue_(continuation),lever_goal_(lever_goal),high_goal_(high_goal){if(enabled){if(high_goal){high_trace_.open(out/"fireseeds-high.csv");if(!high_trace_)throw std::runtime_error("Fire Seeds high trace unavailable");high_trace_<<"update,phase,step,x,y,z,floor,locked,health,puff_x,puff_y,puff_z,puff_cursor,puff_mode,group,scale,vent_active,bush22,bush23,vertical,input\n";}if(continuation){upper_trace_.open(out/"fireseeds-upper.csv");if(!upper_trace_)throw std::runtime_error("Fire Seeds upper trace unavailable");upper_trace_<<"update,phase,step,x,y,z,floor,locked,health,puff_x,puff_y,puff_z,puff_cursor,puff_mode,vent_active,vertical,input\n";}trace_.open(out/"fireseeds.csv");if(!trace_)throw std::runtime_error("Fire Seeds trace unavailable");trace_<<"update,phase,step,x,y,z,locked,health,puff_x,puff_y,puff_z,puff_cursor,puff_mode,vent_active,vertical,input\n";}}
    bool done()const noexcept{return last_&&control_&&*last_>=*control_+90;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();if(last_==update)return mask_;last_=update;mask_=0;if(!update||done())return 0;
        const auto* world=session.world();NativeActorUpdateOrder order;NativeActorVmSnapshot player,puff,hole,potion;std::string error;
        if(!world||!world->entry()||world->entry()->filename!="T1L2M006.WAD"||session.scene_activations()!=0||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Fire Seeds actual M126 world/order unavailable: "+error);
        const auto primary=world->actor_pools()->shared_words[9][1];const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        if(member==order.normal.end()||!world->snapshot_actor_vm(gam,member->record_index,player,error)||player.state.local_count<=63)throw std::runtime_error("Fire Seeds actual primary unavailable: "+error);
        const auto& pool=world->actor_pools()->normal;const auto offset=std::size_t(player.slot-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,offset+0xe4,8)||callback_read(pool.bytes,offset+0xe4,4)!=player.slot+0xe8)throw std::runtime_error("Fire Seeds actual primary floor alias unavailable");
        const auto source_floor=std::int32_t(callback_read(pool.bytes,offset+0xe8,4));
        const auto* g=world->actor_globals();const auto* pad=world->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto* save=world->progress();if(!save)throw std::runtime_error("Fire Seeds canonical health unavailable");
        const auto word=[&](unsigned at){std::uint32_t v=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[at+b])throw std::runtime_error("Fire Seeds health unknown");v|=std::uint32_t(save->primary[at+b])<<(8*b);}return std::int32_t(v);};
        const auto health=word(0x560),maximum=word(0x564);
        if(!world->snapshot_actor_vm(gam,9,hole,error)||hole.entry.script_index!=8||hole.state.local_count<12)throw std::runtime_error("Original first updraft binding unavailable: "+error);
        bool active=false;if(!world->gameplay_progress()||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),hole.state.progress_slot_c2,active))throw std::runtime_error("Original updraft progress unavailable");
        const bool puff_live=world->snapshot_actor_vm(gam,15,puff,error)&&puff.entry.script_index==8&&puff.state.local_count>33;
        if(!puff_live&&!active)throw std::runtime_error("Original first Puffskein unavailable: "+error);
        const auto& q=puff.state.position_q12;
        if(active&&!vent_){vent_=update;std::cout<<"PC_MAIN_FIRESEEDS_UPDRAFT_ACTIVE update="<<update<<" source_slot="<<hole.state.progress_slot_c2<<" source_fields_forced=0\n";}
        if(!healed_&&world->gameplay_progress()->scalars[0]==17){
            // Let the original primary entry apply the saved checkpoint first.
            if(update<120||locked)return 0;
            bool used=false;if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),1180,used)||!used||health!=maximum||p[1]<8000||p[2]>100000)throw std::runtime_error("Restored source checkpoint17 upper-route preconditions differ");
            healed_=update;phase_=active?4:3;step_=active?7:8;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_RESTORED_UPPER_PATH update="<<update<<" source_checkpoint=17 health="<<health<<" source_fields_forced=0\n";
        }
        if(!healed_){
            if(!potion_slot_){if(!world->snapshot_actor_vm(gam,113,potion,error)||potion.entry.script_index!=21||!potion.state.progress_slot_c2)throw std::runtime_error("Original HealthPotion binding unavailable: "+error);potion_slot_=potion.state.progress_slot_c2;}
            bool consumed=false;if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),potion_slot_,consumed))throw std::runtime_error("Original potion bit unknown");
            if(consumed&&health==maximum){healed_=update;phase_=1;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_HEALED update="<<update<<" health="<<health<<" source_slot="<<potion_slot_<<" source_fields_forced=0\n";}
        }
        static constexpr std::array<std::array<std::int32_t,2>,7> potion_path{{{{116480,123136}},{{116480,120064}},{{115456,119040}},{{115456,115456}},{{114944,114944}},{{114944,111360}},{{114432,110848}}}};
        static constexpr std::array<std::array<std::int32_t,2>,13> takeoff_path{{{{114432,110848}},{{112384,112896}},{{111872,112896}},{{111360,113408}},{{106752,113408}},{{106240,113920}},{{103168,113920}},{{102144,114944}},{{90368,114944}},{{89856,114432}},{{89856,110336}},{{90880,109312}},{{90880,108800}}}};
        static constexpr std::array<std::array<std::int32_t,2>,40> puff_path{{{{89856,104704}},{{89856,103168}},{{88832,102144}},{{88832,98560}},{{88320,98048}},{{88320,97024}},{{87808,96512}},{{87808,94976}},{{87296,94464}},{{87296,92928}},{{87808,92416}},{{87808,88832}},{{88832,87808}},{{93440,87808}},{{93952,88320}},{{94464,88320}},{{94976,88832}},{{96000,88832}},{{96512,89344}},{{97024,89344}},{{97536,89856}},{{98048,89856}},{{98560,90368}},{{99072,90368}},{{99584,90880}},{{100096,90880}},{{100608,91392}},{{101632,91392}},{{102144,91904}},{{103680,91904}},{{105216,93440}},{{105728,93440}},{{106240,93952}},{{107264,93952}},{{107776,94464}},{{108288,94464}},{{108800,94976}},{{109312,94976}},{{110848,96512}},{{112384,96512}}}};
        // Lead around the original paired waypoint rectangles10..23.
        static constexpr std::array<std::array<std::int32_t,2>,7> vent_path{{{{112384,96512}},{{106240,88064}},{{104000,86016}},{{98000,89600}},{{98000,86016}},{{85000,86016}},{{83968,88064}}}};
        static constexpr std::array<std::array<std::int32_t,3>,12> stairs{{{{90752,108544,762}},{{90240,108544,2000}},{{90240,108672,2000}},{{89216,108672,2000}},{{89216,108032,4064}},{{88832,108032,4064}},{{88192,106496,4064}},{{88192,105856,4787}},{{88192,104448,4787}},{{88704,104448,6955}},{{88704,104320,6955}},{{89856,104320,6955}}}};
        static constexpr std::array<std::int32_t,3> upper_path[]={{83712,79104,13320},{83712,76032,13251},{83200,76032,13175},{83200,72448,13103},{82688,72448,13022},{82688,59648,13348},{83200,59648,13319},{83200,59136,13414},{83712,59136,13429},{83712,58624,13475},{84224,58624,13408},{84224,54016,13320},{68352,54016,13320},{68352,55552,13320},{67328,55552,14869},{63232,55552,13320},{62720,55552,13320},{62720,47872,13103},{62208,47872,13022},{62208,30976,13320},{63232,30976,13320},{63232,30464,13320},{63744,30464,13320},{63744,23296,13411}};
        static constexpr std::array<std::int32_t,2> upper_lure[]={{63612,23265},{65000,28000},{65000,35000},{61500,35000},{61500,41000},{61500,55000},{59392,55296}};
        NativeActorVmSnapshot upper_puff,upper_hole;bool upper_active=false,upper_puff_live=false;
        if(continue_){
            if(!world->snapshot_actor_vm(gam,31,upper_hole,error)||upper_hole.entry.script_index!=8||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),upper_hole.state.progress_slot_c2,upper_active))throw std::runtime_error("Original second updraft binding unavailable: "+error);
            upper_puff_live=world->snapshot_actor_vm(gam,30,upper_puff,error)&&upper_puff.entry.script_index==8&&upper_puff.state.local_count>33;
            if(!upper_puff_live&&!upper_active)throw std::runtime_error("Original upper Puffskein unavailable: "+error);
            if(upper_active&&!upper_vent_){upper_vent_=update;if(phase_==6){phase_=7;step_=0;navigation_.reset_route_steering();}std::cout<<"PC_MAIN_FIRESEEDS_SECOND_VENT_ACTIVE update="<<update<<" source_slot="<<upper_hole.state.progress_slot_c2<<" source_fields_forced=0\n";}
        }
        NativeActorVmSnapshot high_hole,bush22,bush23;bool high_active=false;std::int32_t puff_group=-1,puff_scale=0;
        if(high_goal_){
            if(!world->snapshot_actor_vm(gam,24,high_hole,error)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),high_hole.state.progress_slot_c2,high_active))throw std::runtime_error("Original group2 vent binding unavailable: "+error);
            if(!world->snapshot_actor_vm(gam,22,bush22,error)||!world->snapshot_actor_vm(gam,23,bush23,error))throw std::runtime_error("Original food bushes unavailable: "+error);
            if(upper_puff_live&&update>=120){
                const auto* refs=world->word_arena_references();const auto* arena=world->actor_arena();
                if(upper_puff.script_words.size()<=37||!refs||!arena||refs->world_generation!=arena->generation)throw std::runtime_error("Original Puff group arena unavailable");
                const auto token=upper_puff.script_words[37];const auto index=upper_puff.state.locals[21]/4096;
                if(!token||token>refs->handles.size()||index<0)throw std::runtime_error("Original Puff group token unavailable");
                const auto& handle=refs->handles[token-1];const auto coordinate=(handle.buffer.raw_coordinate()&0x1fffffffu)+index*4;
                if(handle.released||std::uint32_t(index)>=handle.buffer.words()||coordinate<arena->base||!callback_bytes_known(arena->bytes,arena->byte_known,coordinate-arena->base,4))throw std::runtime_error("Original Puff group cell unknown");
                puff_group=std::int32_t(callback_read(arena->bytes,coordinate-arena->base,4));
                const auto at=std::size_t(upper_puff.slot-pool.base)+0xd2;
                if(!callback_bytes_known(pool.bytes,pool.byte_known,at,2))throw std::runtime_error("Original Puff scale unknown");
                puff_scale=std::int16_t(callback_read(pool.bytes,at,2));
            }
            if(high_active&&!high_vent_){high_vent_=update;if(phase_>=9&&phase_<=11){phase_=12;step_=0;navigation_.reset_route_steering();}std::cout<<"PC_MAIN_FIRESEEDS_THIRD_VENT_ACTIVE update="<<update<<" source_slot="<<high_hole.state.progress_slot_c2<<" source_fields_forced=0\n";}
        }
        const auto follow=[&](const auto& path){
            if(step_>=std::size(path))return false;
            const auto& goal=path[step_];const auto distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(distance<350){++step_;navigation_.reset_route_steering();}
            else{if(distance<1200)navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}
            return true;
        };
        if(update>=120&&!locked&&pad&&pad->pad_known&&!control_){
            if(!phase_){if(!follow(potion_path)){if(std::hypot(double(p[0])-114688,double(p[2])-110592)>650){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{114688,110592},pad->pad.camera_yaw,update);}else if(update%45<2)mask_=1u<<4;}}
            else if(phase_==1){
                if(!follow(takeoff_path)){phase_=2;step_=0;navigation_.reset_route_steering();}
            }else if(phase_==2){
                if(step_>=stairs.size()||(p[1]>6500&&p[2]<105000)){phase_=3;step_=1;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_UPPER_PATH update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
                else{const auto& goal=stairs[step_];const auto distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
                    if(distance<140&&p[1]>=goal[2]-600){++step_;navigation_.reset_route_steering();}
                    else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{goal[0],goal[1]},pad->pad.camera_yaw,update);}}
            }else if(phase_==3){
                if(std::hypot(double(p[0])-q[0],double(p[2])-q[2])<2400){phase_=4;step_=1;awakened_=update;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_PUFF_APPROACH update="<<update<<" cursor="<<puff.state.cursor<<" source_fields_forced=0\n";}
                else follow(puff_path);
            }else if(phase_==4){
                if(!active&&puff_live&&std::hypot(double(p[0])-q[0],double(p[2])-q[2])>6500)mask_=0;
                else {
                    const bool corner_wait=!active&&step_<vent_path.size()&&std::hypot(double(p[0])-vent_path[step_][0],double(p[2])-vent_path[step_][1])<350&&
                        ((step_==1&&q[2]>92500)||(step_==2&&q[2]>90000)||(step_==3&&q[0]>103000));
                    if(active&&p[1]>=13312&&!launched_){launched_=update;std::cout<<"PC_MAIN_FIRESEEDS_UPDRAFT_EXIT update="<<update<<" source_fields_forced=0\n";}
                    if(!corner_wait&&!follow(vent_path)){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{83968,launched_?78000:80896},pad->pad.camera_yaw,update);}
                }
                if(active&&p[1]>=12500&&p[2]<82000&&std::abs(p[1]-source_floor)<200){plateau_=update;mask_=0;std::cout<<"PC_MAIN_FIRESEEDS_FIRST_PLATEAU update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";if(continue_){phase_=5;step_=0;navigation_.reset_route_steering();}else control_=update;}
            }else if(phase_==5){
                const auto& u=upper_puff.state.position_q12;
                if(upper_active&&(!high_goal_||high_active)&&p[0]<64000&&p[2]<45000&&p[1]>12000){phase_=high_goal_?12:7;step_=high_goal_?0:2;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_RESTORED_SECOND_VENT_PATH update="<<update<<" source_fields_forced=0\n";}
                else if((!upper_active||high_goal_)&&std::hypot(double(p[0])-u[0],double(p[2])-u[2])<2200){phase_=high_goal_?9:6;step_=high_goal_?0:1;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_SECOND_PUFF_APPROACH update="<<update<<" cursor="<<upper_puff.state.cursor<<" source_fields_forced=0\n";}
                else if(step_<std::size(upper_path)){const auto& goal=upper_path[step_];if(std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<500&&p[1]>=goal[2]-600){++step_;navigation_.reset_route_steering();}else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{goal[0],goal[1]},pad->pad.camera_yaw,update);}}
            }else if(phase_==6){
                const auto& u=upper_puff.state.position_q12;
                if(std::hypot(double(p[0])-u[0],double(p[2])-u[2])<=3000){if(!follow(upper_lure)){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{59392,55296},pad->pad.camera_yaw,update);}}
            }else if(phase_==7){
                if(p[1]>=17408&&!upper_launch_){upper_launch_=update;std::cout<<"PC_MAIN_FIRESEEDS_SECOND_WIND_EXIT update="<<update<<" source_fields_forced=0\n";}
                static constexpr std::array<std::int32_t,2> return_path[]={{61500,55000},{61500,39000},{60416,34816}};
                if(upper_launch_||!follow(return_path)){const std::array<std::int32_t,2> goal=upper_launch_?std::array<std::int32_t,2>{58000,34816}:std::array<std::int32_t,2>{60416,34816};navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);}
                if(upper_launch_&&p[0]<59000&&p[1]>=16500&&std::abs(p[1]-source_floor)<200){mask_=0;std::cout<<"PC_MAIN_FIRESEEDS_SECOND_PLATEAU update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";if(lever_goal_){phase_=8;step_=0;navigation_.reset_route_steering();}else control_=update;}
            }else if(phase_==8){
                NativeActorVmSnapshot lever,threshold;
                if(!world->snapshot_actor_vm(gam,25,lever,error)||lever.entry.script_index!=14||!world->snapshot_actor_vm(gam,29,threshold,error)||threshold.entry.script_index!=18)throw std::runtime_error("Original lever/threshold binding unavailable: "+error);
                bool pulled=false,fired=false;
                if(!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),lever.state.progress_slot_c2,pulled)||!hp1_native::gameplay::progress_bit(*world->gameplay_progress(),threshold.state.progress_slot_c2,fired))throw std::runtime_error("Original lever/threshold progress unavailable");
                if(pulled&&fired){control_=update;mask_=0;std::cout<<"PC_MAIN_FIRESEEDS_LEVER_COMPLETE update="<<update<<" lever_slot="<<lever.state.progress_slot_c2<<" threshold_slot="<<threshold.state.progress_slot_c2<<" source_fields_forced=0\n";}
                else if(p[0]>=49282&&p[0]<=53506&&p[2]>=32898&&p[2]<=37122){if(update%45<2)mask_=1u<<4;}
                else {navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{52428,34816},pad->pad.camera_yaw,update);}
            }else if(phase_==9||phase_==10||phase_==11){
                const auto& u=upper_puff.state.position_q12;
                if(puff_group>=4096&&!grown_once_){grown_once_=update;phase_=10;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_FIRST_FOOD update="<<update<<" group="<<puff_group<<" scale="<<puff_scale<<" source_fields_forced=0\n";}
                if(puff_group>=8192&&!grown_twice_){grown_twice_=update;phase_=11;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_SECOND_FOOD update="<<update<<" group="<<puff_group<<" scale="<<puff_scale<<" source_fields_forced=0\n";}
                static constexpr std::array<std::int32_t,2> first_food[]={{65000,26000},{65000,29000},{70000,29000}};
                static constexpr std::array<std::int32_t,2> second_food[]={{68000,31000},{67500,35500}};
                static constexpr std::array<std::int32_t,2> third_vent[]={{66000,33000},{67000,31000},{67584,30720}};
                if(std::hypot(double(p[0])-u[0],double(p[2])-u[2])<=(puff_group>=8192?5000:puff_group>=4096?4000:3000)){
                    if(phase_==9)follow(first_food);else if(phase_==10)follow(second_food);else follow(third_vent);
                }
            }else if(phase_==12){
                if(p[1]>=17408&&!high_launch_){high_launch_=update;std::cout<<"PC_MAIN_FIRESEEDS_THIRD_WIND_EXIT update="<<update<<" source_fields_forced=0\n";}
                const std::array<std::int32_t,2> goal=high_launch_?std::array<std::int32_t,2>{74000,30720}:std::array<std::int32_t,2>{70656,30720};
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);
                if(high_launch_&&p[0]>73000&&p[1]>=16500&&std::abs(p[1]-source_floor)<200){phase_=13;step_=0;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIRESEEDS_DOOR_PLATEAU update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            }else if(phase_==13){
                if(p[0]>105000&&p[1]>23000&&p[2]>40000&&p[2]<60000){control_=update;mask_=0;std::cout<<"PC_MAIN_FIRESEEDS_HIGH_AREA_CONTROL update="<<update<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
                else {NativeActorVmSnapshot door;if(!world->snapshot_actor_vm(gam,123,door,error)||door.entry.script_index!=34||door.state.local_count<=24||door.state.locals[8])throw std::runtime_error("Original unlocked high door unavailable: "+error);
                    if(p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]&&std::abs(p[1]-door.state.position_q12[1])<819){if(update%45<2)mask_=1u<<4;else if(update%45<16){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{81000,30720},pad->pad.camera_yaw,update);}}
                    else {navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{79872,30720},pad->pad.camera_yaw,update);}}
            }
        }
        if(high_goal_){const auto& u=upper_puff.state.position_q12;high_trace_<<update<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<source_floor<<','<<locked<<','<<health<<','<<u[0]<<','<<u[1]<<','<<u[2]<<','<<upper_puff.state.cursor<<','<<(upper_puff_live?upper_puff.state.locals[14]:-1)<<','<<puff_group<<','<<puff_scale<<','<<high_active<<','<<bush22.state.cursor<<','<<bush23.state.cursor<<','<<g->values[16]<<','<<mask_<<'\n';high_trace_.flush();}
        if(continue_){const auto& u=upper_puff.state.position_q12;upper_trace_<<update<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<source_floor<<','<<locked<<','<<health<<','<<u[0]<<','<<u[1]<<','<<u[2]<<','<<upper_puff.state.cursor<<','<<(upper_puff_live?upper_puff.state.locals[14]:-1)<<','<<upper_active<<','<<g->values[16]<<','<<mask_<<'\n';upper_trace_.flush();}
        if(locked||!moved_at_||std::hypot(double(p[0])-anchor_[0],double(p[2])-anchor_[2])>100||std::abs(p[1]-anchor_[1])>50){moved_at_=update;anchor_=p;}
        if((phase_==2||phase_==3||phase_==5||phase_==7||phase_==12||phase_==13)&&!locked&&update>moved_at_+300)throw std::runtime_error("Ordinary stair input stopped moving; preserve source collision/pose evidence");
        if(update>=next_report_){next_report_=update+60;std::cout<<"PC_MAIN_FIRESEEDS_PROGRESS update="<<update<<" phase="<<phase_<<" step="<<step_<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" health="<<health<<" puff="<<q[0]<<','<<q[1]<<','<<q[2]<<" cursor="<<puff.state.cursor<<" vent="<<active<<" locked="<<locked<<'\n';}
        trace_<<update<<','<<phase_<<','<<step_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<health<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<puff.state.cursor<<','<<(puff_live?puff.state.locals[14]:-1)<<','<<active<<','<<g->values[16]<<','<<mask_<<'\n';trace_.flush();
        if(health<=0||update>(continue_?9000u:4500u))throw std::runtime_error("Original Fire Seeds input trial ended without first plateau; source state retained");
        return mask_;
    }
};
}
