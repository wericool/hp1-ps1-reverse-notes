#pragma once
#include "native-main-library-check.h"
#include "native-main-fireflies-final-trolls.h"
#include "native-main-fireflies-return.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
// Input-only continuation from the real two-troll progress checkpoint.
class NativeMainFirefliesDungeon {
    std::filesystem::path output_;bool entrance_frog_done_=false,entrance_frog_only_=false;std::optional<std::uint64_t> entrance_frog_at_;NativeMainFirefliesReturn classroom_return_;NativeMainFirefliesFinalTrolls final_trolls_;NativeMainLibraryCheck navigation_;std::ofstream trace_,key_trace_;
    std::optional<std::uint64_t> last_,press_,crossed_,jump_,far_done_,key_cast_,key_drop_,key_collected_,jar_collected_;unsigned mask_=0,step_=0,door_stage_=0,cauldron_record_=9,last_cauldron_=13,climb_=0;bool ride_done_=false;std::array<std::int32_t,3> ride_player_{},ride_cauldron_{};
public:
    NativeMainFirefliesDungeon(const std::filesystem::path& out,bool enabled):output_(out),classroom_return_(out,enabled),final_trolls_(out,enabled){if(enabled){entrance_frog_only_=std::getenv("HP1_FIREFLIES_ENTRANCE_FROG_ONLY")!=nullptr;if(const char* last=std::getenv("HP1_FIREFLIES_CAULDRON_LAST")){last_cauldron_=unsigned(std::stoul(last));if(last_cauldron_<9||last_cauldron_>13)throw std::runtime_error("Cauldron target outside actual sequence");}trace_.open(out/"fireflies-dungeon.csv");trace_<<"update,x,y,z,yaw,input,step,locked,door_cursor,door_local8,door_signal,door_yaw,pressed,crossed,door_record,lever_cursor,lever_state,lever_bit1583,platform6_y,platform6_state,cauldron9_x,cauldron9_y,cauldron9_z,floor,support_index,floor_type,vertical,cauldron_record,lever66_bit,door21_lock,observed_cauldron,airborne,lever67_bit,platform8_bit,route_stage,climb_target,target_y\n";key_trace_.open(out/"fireflies-key.csv");key_trace_<<"update,x,y,z,input,locked,target,cage_x,cage_y,cage_z,cage_cursor,cage_phase,key_live,key_x,key_y,key_z,scalar30,casting,dropped,collected,g4,g12,player63\n";if(!trace_||!key_trace_)throw std::runtime_error("Fireflies dungeon trace unavailable");}}
    bool done()const noexcept{return ride_done_;}
    bool destination_matches(const NativePcSession& session)const{const auto* w=session.world();return w&&w->entry()&&done()&&(classroom_return_.done()?classroom_return_.destination_matches(session):(session.scene_activations()==0&&w->entry()->filename=="T1L3M003.WAD"));}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        if(session.game_over())throw std::runtime_error("Original Game Over reached; dungeon input route failed, retain evidence");
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();std::string error;
        if(w&&w->entry()&&(w->entry()->filename=="T1L3M004.WAD"||w->entry()->filename=="T1L3M001.WAD")){mask_=classroom_return_.input(session,gam);if(classroom_return_.done())ride_done_=true;return mask_;}
        if(door_stage_==14)classroom_return_.observe_request(session);
        if(!w||!w->entry()||w->entry()->filename!="T1L3M003.WAD")throw std::runtime_error("Fireflies dungeon requires M133");
        NativeActorUpdateOrder order;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const auto primary=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        NativeActorVmSnapshot player,door;const unsigned doorRecord=door_stage_==14?190:door_stage_==12?189:door_stage_==0?186:door_stage_==1?192:door_stage_>=6?187:183,own=door_stage_==14?13:door_stage_==12?23:door_stage_==0?20:door_stage_==1?26:door_stage_>=6?21:17;bool advanced=false;
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error)||!w->snapshot_actor_vm(gam,doorRecord,door,error)||door.entry.script_index!=54||door.state.locals[4]!=std::int32_t(own*4096))throw std::runtime_error("Actual Harry/door20 unavailable: "+error);
        bool a=false,b=false;if(!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1554,a)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1555,b)||!a||!b)throw std::runtime_error("Dungeon continuation requires genuine two-troll progress");
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto& p=player.state.position_q12;
        const bool locked=g->values[4]||g->values[12]||g->script_frame_counter||player.state.locals[63]||w->dialogue_window()->active;
        if(door_stage_==0&&!entrance_frog_done_){
            bool collected=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1559,collected))throw std::runtime_error("Entrance frog source progress unavailable");
            const auto* progress=w->progress();std::uint32_t health=0;if(!progress)throw std::runtime_error("Entrance source health absent");
            for(unsigned b=0;b<4;++b){if(!progress->primary_known[0x560+b])throw std::runtime_error("Entrance source health unknown");health|=std::uint32_t(progress->primary[0x560+b])<<(8*b);}
            if(collected&&health>=8192&&!entrance_frog_at_&&u>=150){
                entrance_frog_at_=u;if(!export_native_route_save(session,output_/"entrance-frog-save",error))throw std::runtime_error("Entrance frog actual checkpoint: "+error);
                std::cout<<"PC_MAIN_FIREFLIES_ENTRANCE_FROG_COLLECTED update="<<u<<" health="<<health<<" source1559=1 source_fields_forced=0\n";
            }
            if(entrance_frog_at_){
                if(!locked&&u>=*entrance_frog_at_+90){entrance_frog_done_=true;navigation_.reset_route_steering();if(entrance_frog_only_)ride_done_=true;std::cout<<"PC_MAIN_FIREFLIES_ENTRANCE_FROG_READY update="<<u<<" health="<<health<<" source_fields_forced=0\n";}
                return 0;
            }
            if(health>=8192||collected){entrance_frog_done_=true;navigation_.reset_route_steering();}
            else{
                NativeActorVmSnapshot frog;if(!w->snapshot_actor_vm(gam,107,frog,error)||frog.entry.script_index!=16)throw std::runtime_error("Entrance original frog absent: "+error);
                if(u>=150&&!locked&&pad&&pad->pad_known){const auto& f=frog.state.position_q12;mask_=navigation_.steer_route_input(p,{f[0],f[2]},pad->pad.camera_yaw,u);}
                if(u%60==3)std::cout<<"PC_MAIN_FIREFLIES_ENTRANCE_FROG_APPROACH update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" frog="<<frog.state.position_q12[0]<<','<<frog.state.position_q12[1]<<','<<frog.state.position_q12[2]<<" health="<<health<<" source_fields_forced=0\n";
                if(u>1300)throw std::runtime_error("Entrance frog ordinary-input budget reached");
                return mask_;
            }
        }
        std::int32_t signal=0;if(!read_native_actor_signal_word(*w->actor_pools(),door.slot,signal,0x160))throw std::runtime_error("Dungeon door source lock unavailable");
        if((door_stage_<2||door_stage_==3||door_stage_==6||door_stage_==12)&&press_&&!locked&&!crossed_){
            const auto& d=door.state.position_q12;const double dx=door.state.locals[15]-d[0],dz=door.state.locals[16]-d[2];
            const double length=std::hypot(dx,dz);if(length<1)throw std::runtime_error("Original door frontpoint degenerate");
            const double side=((double(p[0])-d[0])*dx+(double(p[2])-d[2])*dz)/length;
            const std::array<std::int32_t,2> destination=door_stage_==12?std::array<std::int32_t,2>{{17989,112576}}:door_stage_==0?std::array<std::int32_t,2>{{96256,124928}}:door_stage_==1?std::array<std::int32_t,2>{{34816,9216}}:door_stage_==6?std::array<std::int32_t,2>{{98304,92160}}:std::array<std::int32_t,2>{{60032,56960}};
            if(std::hypot(double(p[0])-destination[0],double(p[2])-destination[1])<5000){std::cout<<"PC_MAIN_FIREFLIES_INTERNAL_DOOR_CROSSED update="<<u<<" door_record="<<doorRecord<<" own="<<own<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" signed_front_distance="<<side<<" source_fields_forced=0\n";
                if(door_stage_<2){++door_stage_;step_=0;press_.reset();navigation_.reset_route_steering();advanced=true;}
                else{door_stage_=door_stage_==12?13:door_stage_==6?7:4;step_=0;press_.reset();navigation_.reset_route_steering();advanced=true;}
            }
        }
        if((door_stage_<2||door_stage_==3||door_stage_==6||door_stage_==12||door_stage_==14)&&u>=150&&!locked&&!crossed_&&!advanced&&pad&&pad->pad_known){
            const std::array<std::int32_t,2> front{{door.state.locals[15],door.state.locals[16]}};
            const std::array<std::int32_t,2> goal=step_==0?(door_stage_==14?std::array<std::int32_t,2>{{28500,113459}}:door_stage_==12?std::array<std::int32_t,2>{{83500,30000}}:door_stage_==0?std::array<std::int32_t,2>{{27629,77028}}:door_stage_==1?std::array<std::int32_t,2>{{96256,116000}}:door_stage_==6?std::array<std::int32_t,2>{{28000,20500}}:std::array<std::int32_t,2>{{41000,24000}}):front;
            const auto distance=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1]);
            if(step_==0&&distance<350){step_=1;navigation_.reset_route_steering();}
            mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            if(step_==1&&p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                if(signal&0x1000)throw std::runtime_error("Current door remains source field27 locked");
                const auto angle=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xFFFFFFu;
                if(std::min(angle,0x1000000u-angle)<=0x400000u){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{door.state.position_q12[0],door.state.position_q12[2]},pad->pad.camera_yaw,u);}
                else{mask_=u%45<2?1u<<4:0;if(mask_&&!press_){press_=u;std::cout<<"PC_MAIN_FIREFLIES_INTERNAL_DOOR_USE door_record="<<doorRecord<<" update="<<u<<" source_fields_forced=0\n";}}
            }
        }
        NativeActorVmSnapshot lever,platform;bool leverBit=false;
        if(door_stage_==2){
            if(!w->snapshot_actor_vm(gam,166,lever,error)||lever.entry.script_index!=18||!w->snapshot_actor_vm(gam,6,platform,error)||platform.entry.script_index!=5||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1583,leverBit))throw std::runtime_error("Original TrollLever/platform unavailable: "+error);
            if(leverBit&&!door.state.locals[8]&&!(signal&0x1000)&&!crossed_){bool far=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1552,far))throw std::runtime_error("Far lever source progress unavailable");bool third=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1553,third))throw std::runtime_error("Third lever source progress unavailable");bool upperUnlocked=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1549,upperUnlocked))throw std::runtime_error("Upper door source progress unavailable");door_stage_=third&&(w->gameplay_progress()->scalars[30]||upperUnlocked)?8:far?6:3;step_=0;press_.reset();navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_LEVER166_DONE update="<<u<<" source1583=1 platform_y="<<platform.state.position_q12[1]<<" door17_unlocked=1 source_fields_forced=0\n";}
            if(!locked&&!advanced&&!crossed_&&pad&&pad->pad_known){
                static constexpr std::array<std::int32_t,2> path[]={{{39000,14500}},{{39000,21500}},{{39901,28000}}};
                if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
                const auto goal=step_<std::size(path)?path[step_]:path[std::size(path)-1];mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(step_>=std::size(path)&&p[0]>=39234&&p[0]<=40930&&p[2]>=27199&&p[2]<=29699)mask_=u%45<2?1u<<4:0;
            }
        }
        NativeActorVmSnapshot cauldron;unsigned observedCauldron=0;std::int32_t floor=0;unsigned support=65535,floorType=0;
        if(door_stage_==4){observedCauldron=cauldron_record_;
            if(!w->snapshot_actor_vm(gam,cauldron_record_,cauldron,error)||cauldron.entry.script_index!=6)throw std::runtime_error("First actual bobbing cauldron unavailable");
            const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(player.slot-pool.base);
            if((!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2)))throw std::runtime_error("Actual player floor/support unavailable");
            floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));floorType=callback_read(pool.bytes,at+0xee,2);support=65535;if((floorType&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Actual dynamic support index unknown");support=callback_read(pool.bytes,at+0xf0,2);}
            const auto index=(cauldron.slot-pool.base)/pool.stride;const auto& c=cauldron.state.position_q12;
            if(!crossed_&&(floorType&3)==2&&support==index&&std::abs(p[1]-floor)<200){crossed_=u;ride_player_=p;ride_cauldron_=c;std::cout<<"PC_MAIN_FIREFLIES_CAULDRON_LANDED update="<<u<<" source_actor="<<cauldron_record_<<" support_index="<<support<<" source_fields_forced=0\n";}
            if(crossed_&&u>=*crossed_+90){
                const double moved=std::hypot(double(p[0])-ride_player_[0],double(p[2])-ride_player_[2]);
                const double error=std::hypot(double(p[0]-ride_player_[0])-(c[0]-ride_cauldron_[0]),double(p[2]-ride_player_[2])-(c[2]-ride_cauldron_[2]));
                if((floorType&3)!=2||support!=index||moved<256||error>300)throw std::runtime_error("First cauldron did not retain original support and carry Harry");
                std::cout<<"PC_MAIN_FIREFLIES_CAULDRON_RIDE_DONE update="<<u<<" source_actor="<<cauldron_record_<<" moved="<<moved<<" relative_error="<<error<<" ordinary_input_released=1 source_fields_forced=0\n";
                if(cauldron_record_==last_cauldron_){if(last_cauldron_<13)ride_done_=true;else{door_stage_=5;step_=0;crossed_.reset();jump_.reset();navigation_.reset_route_steering();advanced=true;}}
                else{++cauldron_record_;step_=1;crossed_.reset();jump_.reset();navigation_.reset_route_steering();advanced=true;}
            }
            if(cauldron_record_>9&&p[0]<63500&&p[1]>4800&&!locked){cauldron_record_=9;step_=0;crossed_.reset();jump_.reset();navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_CAULDRON_RESPAWN update="<<u<<" original_player_pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
            if(door_stage_==4&&!locked&&!advanced&&!crossed_&&pad&&pad->pad_known){
                const std::int32_t predictedZ=c[2]+(cauldron.state.locals[9]>c[2]?1000:-1000);
                if(step_==0){
                    if(std::hypot(double(p[0])-63100,double(p[2])-57344)<200){step_=1;navigation_.reset_route_steering();}
                    else mask_=navigation_.steer_route_input(p,{63100,57344},pad->pad.camera_yaw,u);
                }
                if(step_==1&&std::abs(predictedZ-p[2])<600){step_=2;navigation_.reset_route_steering();std::cout<<"PC_MAIN_FIREFLIES_CAULDRON_APPROACH update="<<u<<" target_z="<<predictedZ<<" source_fields_forced=0\n";}
                if(step_==2){
                    if(g->values[16]>0&&!jump_)jump_=u;
                    std::int32_t aimZ=predictedZ;
                    if(jump_){
                        // Input prediction only: the game owns jump velocity,
                        // gravity, actor pose and actual contact/landing.
                        const double v=g->values[16],h=double(p[1])-c[1];
                        const double remaining=std::clamp((v+std::sqrt(std::max(0.0,v*v+40*h)))/20.0,0.0,32.0);
                        aimZ=c[2]+std::int32_t(std::lround(remaining*cauldron.state.locals[0]))*(cauldron.state.locals[9]>c[2]?1:-1);
                    }
                    mask_=navigation_.steer_route_input(p,{c[0],aimZ},pad->pad.camera_yaw,u);
                }
            }
        }
        bool lever66Bit=false;std::int32_t door21Lock=-1;
        if(door_stage_==5){
            NativeActorVmSnapshot farLever,farDoor;
            if(!w->snapshot_actor_vm(gam,66,farLever,error)||farLever.entry.script_index!=18||!w->snapshot_actor_vm(gam,187,farDoor,error)||farDoor.entry.script_index!=54||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1552,lever66Bit)||!read_native_actor_signal_word(*w->actor_pools(),farDoor.slot,door21Lock,0x160))throw std::runtime_error("Far original lever/door unavailable");
            bool platform7=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1547,platform7))throw std::runtime_error("Platform7 source progress unavailable");
            if(lever66Bit&&platform7&&farDoor.state.locals[8]==0&&!(door21Lock&0x1000)&&!far_done_)far_done_=u;
            if(far_done_&&!locked&&u>=*far_done_+90){ride_done_=true;std::cout<<"PC_MAIN_FIREFLIES_LEVER66_DONE update="<<u<<" source1552=1 source1547=1 door21_unlocked=1 control_returned=1 source_fields_forced=0\n";}
            if(!locked&&!advanced&&!ride_done_&&!far_done_&&pad&&pad->pad_known){
                if(step_==0&&p[0]>91000){step_=1;navigation_.reset_route_steering();}
                const std::array<std::int32_t,2> goal=step_==0?std::array<std::int32_t,2>{{91800,p[2]}}:std::array<std::int32_t,2>{{94119,56607}};
                mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(step_==1&&p[0]>=92837&&p[0]<=95890&&p[2]>=55872&&p[2]<=57437&&std::hypot(double(p[0])-94119,double(p[2])-56607)<500)mask_=u%45<2?1u<<4:0;
            }
        }
        bool lever67Bit=false,platform8Bit=false;
        if(door_stage_==7){
            NativeActorVmSnapshot lastLever,lastPlatform;
            if(!w->snapshot_actor_vm(gam,67,lastLever,error)||lastLever.entry.script_index!=18||!w->snapshot_actor_vm(gam,8,lastPlatform,error)||lastPlatform.entry.script_index!=5||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1553,lever67Bit)||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),1548,platform8Bit))throw std::runtime_error("Original third lever/platform unavailable");
            if(lever67Bit&&platform8Bit&&!far_done_)far_done_=u;
            if(far_done_&&!locked&&u>=*far_done_+90){
                std::uint32_t target=0;if(lastPlatform.state.local_kind[10]!=hp1_native::gameplay::ValueKind::ActorReference||!w->snapshot_actor_reference(lastPlatform.state.locals[10],lastPlatform.state.local_script[10],target,error))throw std::runtime_error("Platform8 original door binding unavailable");
                const auto bound=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==target;});if(bound==order.normal.end())throw std::runtime_error("Platform8 bound door no longer live");
                door_stage_=10;step_=0;far_done_.reset();crossed_.reset();navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_LEVER67_DONE update="<<u<<" source1553=1 source1548=1 bound_door_record="<<bound->record_index<<" control_returned=1 source_fields_forced=0\n";
            }
            if(!locked&&!advanced&&!ride_done_&&!far_done_&&pad&&pad->pad_known){
                static constexpr std::array<std::int32_t,2> path[]={{{100500,92000}},{{101000,86500}},{{101379,83000}}};
                if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
                const auto goal=step_<std::size(path)?path[step_]:path[std::size(path)-1];mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(step_>=std::size(path)&&p[0]>=100672&&p[0]<=102303&&p[2]>=82074&&p[2]<=84060)mask_=u%45<2?1u<<4:0;
            }
        }
        if(door_stage_==10){
            NativeActorVmSnapshot cage,key;
            if(!w->snapshot_actor_vm(gam,34,cage,error)||cage.entry.script_index!=12)throw std::runtime_error("Original BBCage unavailable");
            const bool keyLive=w->snapshot_actor_vm(gam,35,key,error)&&key.entry.script_index==12;
            const auto count=int(w->gameplay_progress()->scalars[30]);
            const auto keyPosition=keyLive?key.state.position_q12:std::array<std::int32_t,3>{{117822,5538,88587}};
            const auto distance=std::hypot(double(p[0])-keyPosition[0],double(p[2])-keyPosition[2]);
            const auto& c=cage.state.position_q12;std::uint32_t target=0;
            if(g->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference&&!w->snapshot_actor_reference(g->values[59],g->value_origin[59],target,error))throw std::runtime_error("BBCage actual spell target unavailable: "+error);
            if(count&&!key_collected_){key_collected_=u;std::cout<<"PC_MAIN_FIREFLIES_BBKEY_COLLECTED update="<<u<<" scalar30="<<count<<" source_fields_forced=0\n";}
            if(key_collected_&&!locked&&u>=*key_collected_+90){ride_done_=true;std::cout<<"PC_MAIN_FIREFLIES_BBKEY_READY update="<<u<<" scalar30="<<count<<" control_returned=1 source_fields_forced=0\n";}
            if(!key_cast_&&cage.state.locals[5]>0){key_cast_=u;std::cout<<"PC_MAIN_FIREFLIES_BBCAGE_CAST_STARTED update="<<u<<" source_phase="<<cage.state.locals[5]<<" source_fields_forced=0\n";}
            if(!key_collected_&&pad&&pad->pad_known){
                if(key_cast_&&!key_drop_){
                    const std::array<std::int32_t,2> goal{{120061,91323}};
                    const auto gap=std::hypot(double(c[0])-goal[0],double(c[2])-goal[1]);
                    if(gap<600&&c[1]>keyPosition[1]+1200){key_drop_=u;mask_=1u<<7;std::cout<<"PC_MAIN_FIREFLIES_BBCAGE_DROP update="<<u<<" pos="<<c[0]<<','<<c[1]<<','<<c[2]<<" ordinary_triangle=1 source_fields_forced=0\n";}
                    else{
                        if(gap>250){constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};const auto angle=std::atan2(double(goal[0])-c[0],double(goal[1])-c[2])*4096/6.283185307179586;mask_=directions[unsigned(std::int32_t(std::lround((angle-pad->pad.camera_yaw)/512.0)))&7u];}
                        if(c[1]<keyPosition[1]+1800)mask_|=1u<<5;
                    }
                }else if(key_drop_&&cage.state.locals[5]>0){if(u>*key_drop_+30&&(u-*key_drop_)%32<2)mask_=1u<<7;}
                else if(!locked&&!advanced){
                    if(key_drop_){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{keyPosition[0],keyPosition[2]},pad->pad.camera_yaw,u);}
                    else if(distance<2500){
                        if(target==cage.slot)mask_=1u<<5;
                        else{navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{c[0],c[2]},pad->pad.camera_yaw,u);}
                    }else{
                        static constexpr std::array<std::int32_t,2> path[]={{{103000,90000}},{{110000,90000}},{{116000,88587}}};
                        if(step_<std::size(path)&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<350){++step_;navigation_.reset_route_steering();}
                        const auto goal=step_<std::size(path)?path[step_]:std::array<std::int32_t,2>{{keyPosition[0],keyPosition[2]}};mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                    }
                }
            }
            key_trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<mask_<<','<<locked<<','<<target<<','<<c[0]<<','<<c[1]<<','<<c[2]<<','<<cage.state.cursor<<','<<cage.state.locals[5]<<','<<keyLive<<','<<keyPosition[0]<<','<<keyPosition[1]<<','<<keyPosition[2]<<','<<count<<','<<bool(key_cast_)<<','<<bool(key_drop_)<<','<<bool(key_collected_)<<','<<g->values[4]<<','<<g->values[12]<<','<<player.state.locals[63]<<'\n';key_trace_.flush();
        }
        if(door_stage_==13){
            bool collected=false;if(!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),4,collected))throw std::runtime_error("Jar source progress unavailable");
            if(collected&&!jar_collected_){jar_collected_=u;std::cout<<"PC_MAIN_FIREFLIES_JAR_COLLECTED update="<<u<<" source4=1 source_fields_forced=0\n";}
            if(jar_collected_&&!locked&&u>=*jar_collected_+90){door_stage_=14;step_=0;press_.reset();crossed_.reset();navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_JAR_READY update="<<u<<" source4=1 control_returned=1 source_fields_forced=0\n";}
            if(!collected&&!locked&&!advanced&&pad&&pad->pad_known){NativeActorVmSnapshot jar;if(!w->snapshot_actor_vm(gam,87,jar,error)||jar.entry.script_index!=22)throw std::runtime_error("Original FireflyJar87 absent: "+error);const auto& j=jar.state.position_q12;mask_=navigation_.steer_route_input(p,{j[0],j[2]},pad->pad.camera_yaw,u);}
        }
        if(door_stage_==9){
            NativeActorVmSnapshot upperDoor;
            if(!w->snapshot_actor_vm(gam,40,upperDoor,error)||upperDoor.entry.script_index!=14)throw std::runtime_error("Original upper TrollDoor absent");
            if(std::hypot(double(p[0])-75747,double(p[2])-22591)<5000&&!crossed_){crossed_=u;std::cout<<"PC_MAIN_FIREFLIES_UPPER_DOOR_CROSSED update="<<u<<" source_fields_forced=0\n";}
            if(crossed_&&!locked&&u>=*crossed_+90){door_stage_=11;step_=0;crossed_.reset();navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_UPPER_DOOR_READY update="<<u<<" source_fields_forced=0\n";}
            if(!locked&&!advanced&&!crossed_&&pad&&pad->pad_known){
                const auto& d=upperDoor.state.position_q12;
                const std::array<std::int32_t,2> goal{{upperDoor.state.locals[12],upperDoor.state.locals[13]}};
                navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
                if(p[0]>=upperDoor.state.locals[14]&&p[0]<=upperDoor.state.locals[16]&&p[2]>=upperDoor.state.locals[15]&&p[2]<=upperDoor.state.locals[17]&&std::abs(p[1]-d[1])<819){
                    if(!step_)step_=unsigned(u);
                    const auto angle=std::uint32_t(player.state.rotation_words[1]-upperDoor.state.rotation_words[1])&0xFFFFFFu;
                    if(std::min(angle,0x1000000u-angle)<=0x400000u){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{d[0],d[2]},pad->pad.camera_yaw,u);}
                    else mask_=u%45<2?1u<<4:0;
                }
            }
            if(!crossed_&&step_&&u>=step_+120&&!locked){ride_done_=true;std::cout<<"PC_MAIN_FIREFLIES_UPPER_DOOR_INSPECT update="<<u<<" transition_accepted=0 source_fields_forced=0\n";}
            if(u%60==3){const auto sequence=int(w->gameplay_progress()->scalars[30]);std::cout<<"PC_MAIN_FIREFLIES_UPPER_DOOR_STATE update="<<u<<" cursor="<<upperDoor.state.cursor<<" player_yaw="<<(player.state.rotation_words[1]>>12)<<" door_yaw="<<(upperDoor.state.rotation_words[1]>>12)<<" timer="<<upperDoor.state.locals[5]<<" linked_troll="<<upperDoor.state.locals[19]<<" sequence="<<sequence<<" input="<<mask_<<" locked="<<locked<<" source_fields_forced=0\n";}
        }
        unsigned climbTarget=0;std::int32_t climbY=0;
        if(door_stage_==8){
            static constexpr unsigned targets[]={16,17,18,6,7,8};climbTarget=targets[std::min(climb_,unsigned(std::size(targets)-1))];NativeActorVmSnapshot platformTarget;
            if(!w->snapshot_actor_vm(gam,climbTarget,platformTarget,error))throw std::runtime_error("Original climb platform absent: "+error);
            const auto& q=platformTarget.state.position_q12;climbY=q[1];const auto& pool=w->actor_pools()->normal;const auto at=std::size_t(player.slot-pool.base);
            if((!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2)))throw std::runtime_error("Climb actual floor/support unavailable");
            floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));floorType=callback_read(pool.bytes,at+0xee,2);support=65535;if((floorType&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Actual dynamic support index unknown");support=callback_read(pool.bytes,at+0xf0,2);}
            const auto targetIndex=(platformTarget.slot-pool.base)/pool.stride;
            const bool actualDynamicSupport=(floorType&3)==2&&support==targetIndex;
            const bool close=((climb_>=3&&actualDynamicSupport)||std::hypot(double(p[0])-q[0],double(p[2])-q[2])<600)&&p[1]>=q[1]-200&&std::abs(p[1]-floor)<150&&g->values[16]<=0;
            const bool actualSupport=(climb_<3&&bool(floorType&1))||actualDynamicSupport;
            if(step_&&close&&actualSupport&&!crossed_){std::cout<<"PC_MAIN_FIREFLIES_CLIMB_LANDED update="<<u<<" platform="<<climbTarget<<" player_y="<<p[1]<<" floor="<<floor<<" support="<<support<<" source_fields_forced=0\n";
                if(++climb_==std::size(targets))crossed_=u;
                navigation_.reset_route_steering();advanced=true;
            }
            if(crossed_&&!locked&&u>=*crossed_+90){door_stage_=9;crossed_.reset();step_=0;navigation_.reset_route_steering();advanced=true;std::cout<<"PC_MAIN_FIREFLIES_UPPER_PLATFORM_READY update="<<u<<" player_y="<<p[1]<<" source_fields_forced=0\n";}
            if(!locked&&!advanced&&!crossed_&&pad&&pad->pad_known){
                const std::array<std::int32_t,2> goal=step_?std::array<std::int32_t,2>{{q[0],q[2]}}:std::array<std::int32_t,2>{{27813,22000}};
                if(!step_&&std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<350){step_=1;navigation_.reset_route_steering();}
                // Landing animation can hold the source pose for many frames.
                // Keep aiming at the next platform without treating that hold
                // as an obstacle and cycling through unrelated directions.
                navigation_.reset_route_steering();
                mask_=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);
            }
        }
        if(door_stage_==11){mask_=final_trolls_.input(session,gam);if(final_trolls_.done()){door_stage_=12;step_=0;press_.reset();crossed_.reset();navigation_.reset_route_steering();}}
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<(player.state.rotation_words[1]>>12)<<','<<mask_<<','<<step_<<','<<locked<<','<<door.state.cursor<<','<<door.state.locals[8]<<','<<signal<<','<<(door.state.rotation_words[1]>>12)<<','<<bool(press_)<<','<<bool(crossed_)<<','<<doorRecord<<','<<lever.state.cursor<<','<<lever.state.locals[5]<<','<<leverBit<<','<<platform.state.position_q12[1]<<','<<platform.state.locals[5]<<','<<cauldron.state.position_q12[0]<<','<<cauldron.state.position_q12[1]<<','<<cauldron.state.position_q12[2]<<','<<floor<<','<<support<<','<<floorType<<','<<g->values[16]<<','<<cauldron_record_<<','<<lever66Bit<<','<<door21Lock<<','<<observedCauldron<<','<<bool(jump_)<<','<<lever67Bit<<','<<platform8Bit<<','<<door_stage_<<','<<climbTarget<<','<<climbY<<'\n';trace_.flush();
        if(u>6500)throw std::runtime_error("Fireflies dungeon keyboard budget reached; retain original state");
        return mask_;
    }
};
}
