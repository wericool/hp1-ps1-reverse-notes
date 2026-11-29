#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include <fstream>
namespace hp1native {
// Input-only continuation: original Books57/58, timer54 and Door160/own22.
class NativeMainDadaSecondRoom {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    unsigned leg_=0;bool launched_=false,course_only_=false;
    std::optional<std::uint64_t> timer_success_,door_press_,arrival_,control_;
public:
    NativeMainDadaSecondRoom(const std::filesystem::path& out,bool enabled){if(enabled){course_only_=std::getenv("HP1_DADA_COURSE_ONLY")!=nullptr;trace_.open(out/"dada-second-room.csv");if(!trace_)throw std::runtime_error("DADA second-room trace unavailable");trace_<<"update,leg,x,y,z,input,locked,book,bx,by,bz,ready,launched,floor,support,vertical,timer_cursor,timer_remaining,timer_end,timer_signal,timer_success,door_used,arrival\n";}}
    bool done()const noexcept{return course_only_&&timer_success_&&arrival_&&last_>=*arrival_+90;}
    std::uint64_t last_=0;
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,
        const NativeActorVmSnapshot& player,const NativeActorUpdateOrder& order,bool locked){
        last_=session.completed_frames();const auto u=last_;const auto* w=session.world();const auto* pad=w->primary_input();const auto* g=w->actor_globals();
        const auto& p=player.state.position_q12;const auto& pools=*w->actor_pools();const auto& pool=pools.normal;
        std::string error;NativeActorVmSnapshot timer;std::int32_t timer_signal=0;
        if(!w->snapshot_actor_vm(gam,54,timer,error)||timer.entry.script_index!=24||timer.state.local_count<32)throw std::runtime_error("DADA original timer54 unavailable: "+error);
        if(!read_native_actor_signal_word(pools,timer.slot,timer_signal,0x160))throw std::runtime_error("DADA original timer signal unavailable");
        if(!timer_success_&&timer.state.locals[4]==8192&&timer.state.locals[0]>0&&timer.state.cursor>=788&&timer.state.cursor<946){timer_success_=u;std::cout<<"PC_MAIN_DADA_TIMER_SUCCESS update="<<u<<" cursor="<<timer.state.cursor<<" remaining="<<timer.state.locals[0]<<" source_fields_forced=0\n";}
        if(timer_success_&&!arrival_&&p[0]>82000&&p[0]<90000&&p[2]>25000&&p[2]<45000){
            arrival_=u;navigation_.reset_route_steering();std::cout<<"PC_MAIN_DADA_COURSE_CLASSROOM_ARRIVAL update="<<u<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" timer_source_warp=1 door_used="<<bool(door_press_)<<" source_fields_forced=0\n";
        }
        unsigned mask=0,record=0,support=65535;bool ready=false;std::int32_t floor=0;std::array<std::int32_t,3> q{};
        const auto child_of=[&](const NativeActorVmSnapshot& book,std::uint32_t slot,NativeActorVmSnapshot& child){
            const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
            return found!=order.normal.end()&&w->snapshot_actor_vm(gam,found->record_index,child,error)&&child.entry.script_index==23&&child.state.local_count==0&&child.script_words.size()==207&&child.script_words[204]==0xe9&&
                callback_bytes_known(pool.bytes,pool.byte_known,std::size_t(child.slot-pool.base)+0xd8,4)&&callback_read(pool.bytes,std::size_t(child.slot-pool.base)+0xd8,4)==book.slot;
        };
        if(arrival_){
            if(locked)control_.reset();else if(!control_)control_=u;
            if(!course_only_&&!locked&&pad&&pad->pad_known){
                const std::array<std::int32_t,2> target{{83968,30000}};navigation_.reset_route_steering();mask=navigation_.steer_route_input(p,target,pad->pad.camera_yaw,u);
                if(std::hypot(double(p[0])-target[0],double(p[2])-target[1])<900)mask=u%45<2?1u<<4:0;
            }
        }else if(!locked&&pad&&pad->pad_known){
            std::array<std::int32_t,2> goal{};bool wait=false;
            if(leg_<3){
                static constexpr unsigned books[]={57,58,57};
                static constexpr std::array<std::int32_t,2> from[]={{{76800,119500}},{{76800,114688}},{{79872,108544}}};
                static constexpr std::array<std::int32_t,2> to[]={{{76800,114688}},{{79872,108544}},{{80136,104056}}};
                record=books[leg_];NativeActorVmSnapshot book,child;
                if(!w->snapshot_actor_vm(gam,record,book,error)||book.entry.script_index!=23)throw std::runtime_error("DADA second-room original book unavailable: "+error);
                q=book.state.position_q12;const auto link=std::size_t(book.slot-pool.base)+0xdc;
                if(callback_bytes_known(pool.bytes,pool.byte_known,link,4))ready=child_of(book,callback_read(pool.bytes,link,4),child);
                const auto at=std::size_t(player.slot-pool.base);
                if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("DADA second-room actual floor unavailable");
                floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);
                bool standing=false;
                if((type&3)==2){
                    if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("DADA second-room support unknown");
                    support=callback_read(pool.bytes,at+0xf0,2);NativeActorVmSnapshot surface;
                    standing=child_of(book,pool.base+support*pool.stride,surface)&&std::abs(p[1]-floor)<200&&g->values[16]<=0;
                    if(standing){std::cout<<"PC_MAIN_DADA_SECOND_BOOK_LANDED update="<<u<<" leg="<<leg_<<" book="<<record<<" collision_child_slot="<<surface.slot<<" support="<<support<<" floor="<<floor<<" source_fields_forced=0\n";++leg_;launched_=false;navigation_.reset_route_steering();wait=true;}
                }
                if(!standing){
                    goal=from[leg_];const bool aligned=std::hypot(double(p[0])-goal[0],double(p[2])-goal[1])<220;
                    if(!launched_&&aligned&&ready&&std::abs(q[0]-to[leg_][0])<700&&std::abs(q[2]-to[leg_][1])<700&&q[1]<=p[1]+2048){launched_=true;std::cout<<"PC_MAIN_DADA_SECOND_BOOK_LAUNCH update="<<u<<" leg="<<leg_<<" book="<<record<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" book_pos="<<q[0]<<','<<q[1]<<','<<q[2]<<" source_fields_forced=0\n";}
                    if(launched_)goal=to[leg_];else if(aligned)wait=true;
                }
            }else if(!timer_success_)goal={79872,96256};
            else{
                NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,160,door,error)||door.entry.script_index!=55||door.state.locals[4]!=22*4096)throw std::runtime_error("DADA original exit Door160 absent: "+error);
                goal={door.state.locals[15],door.state.locals[16]};
                if(p[0]>=door.state.locals[17]&&p[0]<=door.state.locals[19]&&p[2]>=door.state.locals[18]&&p[2]<=door.state.locals[20]){
                    std::int32_t signal=0;if(!read_native_actor_signal_word(pools,door.slot,signal,0x160))throw std::runtime_error("DADA exit actual lock unknown");
                    if(signal&0x1000)throw std::runtime_error("DADA exit remains locked after timer success");
                    const auto angle=std::uint32_t(player.state.rotation_words[1]-door.state.rotation_words[1])&0xffffffu;
                    if(std::min(angle,0x1000000u-angle)<=0x400000u)goal={door.state.position_q12[0],door.state.position_q12[2]};
                    else{wait=true;mask=u%45<2?1u<<4:0;if(mask&&!door_press_){door_press_=u;std::cout<<"PC_MAIN_DADA_COURSE_DOOR_USE update="<<u<<" original_door160=1 source_fields_forced=0\n";}}
                }
            }
            if(!wait){navigation_.reset_route_steering();mask=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,u);}
        }
        trace_<<u<<','<<leg_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<mask<<','<<locked<<','<<record<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<ready<<','<<launched_<<','<<floor<<','<<support<<','<<g->values[16]<<','<<timer.state.cursor<<','<<timer.state.locals[0]<<','<<timer.state.locals[4]<<','<<timer_signal<<','<<bool(timer_success_)<<','<<bool(door_press_)<<','<<bool(arrival_)<<'\n';trace_.flush();return mask;
    }
};
}
