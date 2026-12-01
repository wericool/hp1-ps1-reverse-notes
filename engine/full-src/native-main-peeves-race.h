#pragma once
#include "native-main-library-check.h"
#include "native-actor-contact-halves.h"
#include "native-main-peeves-wall.h"
#include <fstream>
namespace hp1native {
// Ordinary route input; live source Peeves/timers/judging remain authoritative.
class NativeMainPeevesRace {
    NativeMainLibraryCheck navigation_;NativeMainPeevesWall wall_;bool enabled_=false,active_=false,probe_=false,middle_=false;
    unsigned mask_=0,step_=0;std::vector<std::array<std::int32_t,3>> path_;
    std::vector<std::array<std::int32_t,3>> west_path_;
    std::optional<std::uint64_t> last_,route_end_,reward_,control_,step_progress_;
    unsigned observed_step_=0;
    std::optional<std::array<std::int32_t,3>> previous_position_,unstick_anchor_;
    std::optional<std::uint64_t> stationary_,unstick_until_;std::ofstream trace_,player_trace_;
    std::optional<std::uint64_t> middle_entry_,middle_warp_,middle_control_;
    std::optional<std::uint64_t> west_started_;
    std::optional<std::uint32_t> cloak_record_;
    enum class Retry { Initial, PeevesFirst, Lost, BothFinished, Reset, Running, Verified };
    bool check_retry_=false;
    Retry retry_=Retry::Initial;
    std::array<std::int32_t,3> retry_player_{},retry_racer_{};
    std::vector<std::vector<std::uint16_t>> retry_lines_;
    bool west_=false;unsigned west_walk_prefix_=0,west_air_from_=2048;
public:
    NativeMainPeevesRace(const std::filesystem::path& out,bool enabled):wall_(out,enabled&&std::getenv("HP1_PEEVES_WEST_PATH")),enabled_(enabled){
        if(!enabled_)return;
        check_retry_=std::getenv("HP1_PEEVES_RETRY_CHECK")!=nullptr;
        probe_=std::getenv("HP1_PEEVES_ROUTE_PROBE")!=nullptr;
        middle_=std::getenv("HP1_PEEVES_MIDDLE_DOOR")!=nullptr;
        const auto name=std::getenv("HP1_PEEVES_RACE_PATH");if(!name)throw std::runtime_error("Peeves input path required");std::ifstream f(name);std::string row;if(!std::getline(f,row)||row!="x,y,z")throw std::runtime_error("Peeves path header differs");while(std::getline(f,row)){std::replace(row.begin(),row.end(),',',' ');std::istringstream in(row);std::array<std::int32_t,3> v;if(!(in>>v[0]>>v[1]>>v[2]))throw std::runtime_error("Peeves input path row differs");path_.push_back(v);}if(path_.empty()||path_.size()>2048)throw std::runtime_error("Peeves input path extent differs");
        if(const auto* west_name=std::getenv("HP1_PEEVES_WEST_PATH")){west_=true;middle_=true;std::ifstream wf(west_name);if(!std::getline(wf,row)||row!="x,y,z")throw std::runtime_error("Peeves west path header differs");while(std::getline(wf,row)){std::replace(row.begin(),row.end(),',',' ');std::istringstream in(row);std::array<std::int32_t,3> v;if(!(in>>v[0]>>v[1]>>v[2]))throw std::runtime_error("Peeves west path row differs");west_path_.push_back(v);}if(west_path_.empty()||west_path_.size()>2048)throw std::runtime_error("Peeves west path extent differs");}
        if(west_){if(const auto* count=std::getenv("HP1_PEEVES_WEST_WALK_PREFIX"))west_walk_prefix_=std::stoul(count);if(west_walk_prefix_>west_path_.size())throw std::runtime_error("Peeves west walking prefix outside input path");if(const auto* from=std::getenv("HP1_PEEVES_WEST_AIR_FROM"))west_air_from_=std::stoul(from);if(west_air_from_>2048)throw std::runtime_error("Peeves west air input range invalid");}
        trace_.open(out/"peeves-race.csv");if(!trace_)throw std::runtime_error("Peeves race trace unavailable");trace_<<"update,x,y,z,locked,input,step,floor,type,support,peeves_x,peeves_y,peeves_z,peeves_cursor,local5,local31,end_phase,reward9,route_end,health,unstick,air_input,timer44_phase,judge21_cursor,finish_word84_known,finish_word84,player_field14,peeves_local33,cloak_record,cloak_cursor,cloak_x,cloak_y,cloak_z,after_reward_control\n";
        player_trace_.open(out/"peeves-player.csv");if(!player_trace_)throw std::runtime_error("Peeves player trace unavailable");player_trace_<<"update,cursor,yaw,camera_yaw,held,pressed,vertical,global59,stick_magnitude,velocity_x,velocity_z,flags,flags_a0";for(unsigned i=0;i<64;++i)player_trace_<<",local"<<i;player_trace_<<'\n';
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return active_;}
    bool done()const noexcept{if(check_retry_)return retry_==Retry::Verified;return last_&&(middle_&&!west_?middle_warp_&&middle_control_&&*last_>=*middle_control_+90:probe_?(!west_||west_started_)&&route_end_&&*last_>=*route_end_+90:reward_&&control_&&*last_>=*control_+90);}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked,const NativeActorUpdateOrder& order){
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;active_=true;if(done())return 0;
        const auto* w=s.world();const auto* pools=w->actor_pools();const auto* pad=w->primary_input();const auto* g=w->actor_globals();const auto* text=w->dialogue_window();const auto* progress=w->gameplay_progress();const auto* save=w->progress();NativeActorVmSnapshot peeves,timer;std::string error;
        if(!pools||!pad||!pad->pad_known||!g||!text||!progress||!save)throw std::runtime_error("Peeves live source owners unavailable");
        bool reward=false;if(!hp1_native::gameplay::progress_bit(*progress,9,reward))throw std::runtime_error("Peeves late reward9 unknown");
        const bool npc=w->snapshot_actor_vm(gam,24,peeves,error)&&peeves.entry.script_index==7&&peeves.state.local_count>31;
        const bool timerKnown=w->snapshot_actor_vm(gam,44,timer,error)&&timer.entry.script_index==7&&timer.state.local_count>0;
        NativeActorVmSnapshot judge,cloak;
        const bool judgeKnown=w->snapshot_actor_vm(gam,21,judge,error)&&judge.entry.script_index==7;
        bool cloakKnown=false;
        if(!reward&&(!npc||!timerKnown||cloak_record_)){
            // D9 at script 7 word 847 creates PeevesChaseCloak at word 1593.
            // VM entry.word_offset changes as the actor runs; qualify the immutable birth instead.
            for(const auto& member:order.normal){
                if(cloak_record_&&member.record_index!=*cloak_record_)continue;
                const auto* birth=w->dynamic_actor_birth(member.record_index,member.slot);
                if(!birth||birth->script_index!=7||birth->word_offset!=1593)continue;
                if(cloakKnown||!w->snapshot_actor_vm(gam,member.record_index,cloak,error)||cloak.entry.script_index!=7)
                    throw std::runtime_error("Ambiguous or unreadable live Peeves cloak");
                cloakKnown=true;
            }
            if(!cloakKnown)throw std::runtime_error("Peeves race actors retired without their live cloak");
            const auto& shared=cloak.script_words.words();
            if(shared.size()<=84||shared[84]!=4096)throw std::runtime_error("Peeves cloak lacks the original player-win result");
            if(!cloak_record_){
                cloak_record_=cloak.record_index;
                std::cout<<"PC_MAIN_PEEVES_WIN_CLOAK update="<<u<<" finish_word84="<<shared[84]<<" record="<<*cloak_record_<<" birth=1593 source_fields_forced=0\n";
            }
        }
        const auto& p=player.state.position_q12;const auto& pool=pools->normal;const auto at=std::size_t(player.slot-pool.base);if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))throw std::runtime_error("Peeves actual support unknown");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));const auto type=callback_read(pool.bytes,at+0xee,2);unsigned support=65535;if((type&3)==2){if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("Peeves dynamic support unknown");support=callback_read(pool.bytes,at+0xf0,2);}
        const bool relocated=previous_position_&&std::hypot(std::hypot(double(p[0])-(*previous_position_)[0],double(p[2])-(*previous_position_)[2]),double(p[1])-(*previous_position_)[1])>8192;
        bool expected_retry=false;
        if(check_retry_&&judgeKnown&&npc&&peeves.state.local_count>33&&judge.script_words.words().size()>84&&!reward){
            const auto result=judge.script_words.words()[84];
            const auto latch=peeves.state.locals[33];
            const auto cursor=peeves.state.cursor;
            const auto& racer=peeves.state.position_q12;
            if(retry_==Retry::Initial&&result==8192&&latch==4096)retry_=Retry::PeevesFirst;
            if(retry_==Retry::PeevesFirst&&cursor==1272&&latch==4096)retry_=Retry::Lost;
            if(retry_==Retry::Lost&&result==4096&&latch==4096)retry_=Retry::BothFinished;
            if(retry_>=Retry::Lost&&text->active&&text->lines!=retry_lines_){
                retry_lines_=text->lines;
                std::cout<<"PC_MAIN_PEEVES_RETRY_DIALOGUE update="<<u<<" owner="<<text->owner_ctx<<" cursor="<<cursor<<" glyphs=";
                for(const auto& line:text->lines){
                    for(auto glyph:line)std::cout<<glyph<<',';
                    std::cout<<'/';
                }
                std::cout<<'\n';
            }
            // Script 7 resets the judge and returns both racers to their source start positions.
            if(retry_==Retry::BothFinished&&relocated&&result==0&&latch==4096&&locked&&cursor==1369&&
               racer==std::array<std::int32_t,3>{96256,18944,124802}&&
               p==std::array<std::int32_t,3>{91136,17417,124736}){
                expected_retry=true;
                retry_=Retry::Reset;
                step_=static_cast<unsigned>(path_.size());
                navigation_.reset_route_steering();
                std::cout<<"PC_MAIN_PEEVES_RETRY_RESET update="<<u<<" source_fields_forced=0\n";
            }
            if(retry_==Retry::Reset&&cursor==1060&&!locked&&latch==0&&result==0){
                retry_=Retry::Running;
                retry_player_=p;
                retry_racer_=racer;
                std::cout<<"PC_MAIN_PEEVES_RETRY_START update="<<u<<" source_fields_forced=0\n";
            }
            if(retry_==Retry::Running&&cursor==1060&&!locked&&latch==0&&result==0&&
               std::hypot(double(p[0])-retry_player_[0],double(p[2])-retry_player_[2])>=512&&
               std::hypot(double(racer[0])-retry_racer_[0],double(racer[2])-retry_racer_[2])>=256){
                retry_=Retry::Verified;
                std::cout<<"PC_MAIN_PEEVES_RETRY_MOVING update="<<u<<" source_fields_forced=0\n";
            }
        }
        bool expected_middle=false;
        if(middle_&&!middle_warp_){
            NativeActorVmSnapshot door;if(!w->snapshot_actor_vm(gam,20,door,error)||door.entry.script_index!=11||door.state.local_count<17||door.state.locals[0]!=0||door.state.locals[1]!=18*4096)throw std::runtime_error("Original middle Doorway18 unavailable");
            if(!middle_entry_&&locked&&door.state.cursor==280&&std::hypot(double(p[0])-door.state.position_q12[0],double(p[2])-door.state.position_q12[2])<2500&&std::abs(p[1]-door.state.position_q12[1])<2500){middle_entry_=u;std::cout<<"PC_MAIN_PEEVES_MIDDLE_ENTER update="<<u<<" door_record=20 door_cursor="<<door.state.cursor<<" source_fields_forced=0\n";}
            if(middle_entry_&&!middle_warp_&&relocated&&std::hypot(double(p[0])-34816,double(p[2])-120832)<1000&&std::abs(p[1]-23552)<1600){middle_warp_=u;expected_middle=true;std::cout<<"PC_MAIN_PEEVES_MIDDLE_WARP update="<<u<<" destination_wp48=1 pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        }
        if(middle_warp_){
            if(locked)middle_control_.reset();else if(!middle_control_){middle_control_=u;std::cout<<"PC_MAIN_PEEVES_MIDDLE_CONTROL update="<<u<<" source_fields_forced=0\n";}
            if(west_&&!west_started_&&middle_control_){path_.swap(west_path_);step_=0;observed_step_=0;route_end_.reset();step_progress_=u;stationary_.reset();unstick_until_.reset();navigation_.reset_route_steering();west_started_=u;std::cout<<"PC_MAIN_PEEVES_WEST_INPUT update="<<u<<" points="<<path_.size()<<" source_fields_forced=0\n";}
        }
        const auto moved=previous_position_?std::hypot(double(p[0])-(*previous_position_)[0],double(p[2])-(*previous_position_)[2]):1000;previous_position_=p;
        if(locked||moved>8||std::abs(p[1]-floor)>200||g->values[16]>0)stationary_.reset();else if(!stationary_)stationary_=u;
        if(unstick_until_&&(u>=*unstick_until_||step_!=observed_step_||std::hypot(double(p[0])-(*unstick_anchor_)[0],double(p[2])-(*unstick_anchor_)[2])>300)){unstick_until_.reset();stationary_.reset();}
        if(!unstick_until_&&stationary_&&u>=*stationary_+12){unstick_until_=u+12;unstick_anchor_=p;}
        if(reward&&!reward_){reward_=u;std::cout<<"PC_MAIN_PEEVES_SOURCE_REWARD update="<<u<<" source_bit9=1 source_fields_forced=0\n";}
        if(reward_){if(locked)control_.reset();else if(!control_)control_=u;}
        if(check_retry_&&retry_>=Retry::Reset){
            if(retry_==Retry::Running&&!locked&&!west_path_.empty()){
                const auto& first=west_path_.front(); // Original eastern route saved by the west-path swap.
                mask_=navigation_.steer_route_input(p,{first[0],first[2]},pad->pad.camera_yaw,u);
            }
        }else if(cloakKnown&&!locked){
            const auto& target=cloak.state.position_q12;
            // The original type-4 pair contact runs the pickup and its animation.
            // Walk into the actual actor; its type-8 message grants progress bit 9.
            navigation_.reset_route_steering();
            if(p[0]!=target[0]||p[2]!=target[2])mask_=navigation_.steer_route_input(p,{target[0],target[2]},pad->pad.camera_yaw,u);
        }else if(!locked&&!reward_&&(!middle_warp_||west_started_)){
            while(step_<path_.size()){
                const auto& point=path_[step_];const bool final=step_+1==path_.size();const auto distance=std::hypot(double(p[0])-point[0],double(p[2])-point[2]);
                bool passed=false;if(step_&&!final){const auto& prev=path_[step_-1];const double dx=double(point[0])-prev[0],dz=double(point[2])-prev[2],length=std::hypot(dx,dz),rx=double(p[0])-point[0],rz=double(p[2])-point[2];passed=length>0&&rx*dx+rz*dz>=0&&std::abs(rx*dz-rz*dx)<700*length;}
                // At a turn, source inertia may already put the player along the
                // outgoing beam without crossing the incoming segment's plane.
                // Accept only its short, grounded corridor; never skip a gap.
                if(!final&&std::abs(p[1]-floor)<200&&g->values[16]<=0){const auto& next=path_[step_+1];const double dx=double(next[0])-point[0],dz=double(next[2])-point[2],length=std::hypot(dx,dz),rx=double(p[0])-point[0],rz=double(p[2])-point[2],along=length?((rx*dx+rz*dz)/length):-1;passed=passed||(length>0&&length<=2048&&along>=0&&along<=length+350&&std::abs(rx*dz-rz*dx)<700*length);}
                if(std::abs(p[1]-point[1])>=500||(!passed&&distance>=(final?500:350))||(final&&(std::abs(p[1]-floor)>=200||g->values[16]>0)))break;
                ++step_;
            }
            if(step_<path_.size()){if(observed_step_!=step_){unstick_until_.reset();stationary_.reset();navigation_.reset_route_steering();}else if(!unstick_until_)navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{path_[step_][0],path_[step_][2]},pad->pad.camera_yaw,u);}
            else if(!route_end_){route_end_=u;std::cout<<"PC_MAIN_PEEVES_INPUT_PATH_END update="<<u<<" probe="<<probe_<<" reward9="<<reward<<" pos="<<p[0]<<','<<p[1]<<','<<p[2]<<" source_fields_forced=0\n";}
        }else if((!middle_warp_||west_started_)&&text->active&&text->choice&&text->delay_5c9==0)mask_=u%45<2?1u<<4:0;
        if(!cloak_record_&&west_started_&&step_<west_walk_prefix_&&(mask_&15u))mask_|=1u<<8; // Ordinary Shift / partial source stick.
        bool air_input=false;
        if(!cloak_record_&&west_started_&&step_>=west_walk_prefix_&&step_>=west_air_from_&&step_<path_.size()&&!locked&&!reward_&&player.state.locals[12]==40960&&((type&3)==0||std::abs(p[1]-floor)>200||g->values[16]>0)){
            // Input planning only: source velocities and gravity predict time to
            // the target floor; ordinary direction keys correct horizontal drift.
            const double vy=g->values[16],dy=double(p[1])-path_[step_][1],discriminant=vy*vy+40*dy;
            if(discriminant>=0){const double time=(vy+std::sqrt(discriminant))/20;if(time>0){const double ticks=std::clamp(time,1.,90.);double ex=std::clamp((double(path_[step_][0])-p[0])/ticks,-340.,340.)-g->values[15],ez=std::clamp((double(path_[step_][2])-p[2])/ticks,-340.,340.)-g->values[17];if(std::abs(ex)<10)ex=0;if(std::abs(ez)<10)ez=0;navigation_.reset_route_steering();mask_=(ex||ez)?navigation_.steer_route_input(p,{p[0]+std::int32_t(std::lround(ex*128)),p[2]+std::int32_t(std::lround(ez*128))},pad->pad.camera_yaw,u):0;air_input=true;}}
        }
        if(!cloak_record_&&west_started_){if(const auto wall_mask=wall_.input(s,gam,player,locked,(type&3)!=0&&std::abs(p[1]-floor)<200&&g->values[16]<=0))mask_=*wall_mask;if(wall_.active()&&!wall_.done())step_progress_=u;}
        std::uint32_t health=0;for(unsigned b=0;b<4;++b){if(!save->primary_known[0x560+b])throw std::runtime_error("Peeves health unknown");health|=std::uint32_t(save->primary[0x560+b])<<(8*b);}
        if(!step_progress_||locked||observed_step_!=step_){step_progress_=u;observed_step_=step_;}
        const auto& q=peeves.state.position_q12;trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<floor<<','<<type<<','<<support<<','<<q[0]<<','<<q[1]<<','<<q[2]<<','<<peeves.state.cursor<<','<<(npc?peeves.state.locals[5]:0)<<','<<(npc?peeves.state.locals[31]:0)<<','<<(timerKnown?timer.state.locals[0]:0)<<','<<reward<<','<<bool(route_end_)<<','<<health<<','<<bool(unstick_until_)<<','<<air_input;
        // Keep the historical end_phase column (timer 44/local 0). Actor 21
        // writes the actual result to shared script 7 word 84 at 2454/2473/2480.
        const auto& words=(judgeKnown?judge.script_words:cloak.script_words).words();
        const bool resultKnown=(judgeKnown||cloakKnown)&&words.size()>84;
        trace_<<',';
        if(timerKnown)trace_<<timer.state.locals[0];
        trace_<<',';
        if(judgeKnown)trace_<<judge.state.cursor;
        trace_<<','<<resultKnown<<',';
        if(resultKnown)trace_<<words[84];
        trace_<<',';
        // ASL 1C selector 14 reads the low byte of root actor +A0.
        if(callback_bytes_known(pool.bytes,pool.byte_known,at+0xa0,1))trace_<<(pool.bytes[at+0xa0]&2u);
        trace_<<',';
        if(npc&&peeves.state.local_count>33)trace_<<peeves.state.locals[33];
        if(cloakKnown)trace_<<','<<cloak.record_index<<','<<cloak.state.cursor<<','<<cloak.state.position_q12[0]<<','<<cloak.state.position_q12[1]<<','<<cloak.state.position_q12[2];
        else trace_<<",,,,,";
        trace_<<','<<bool(control_);
        trace_<<'\n';trace_.flush();
        std::int32_t yaw=0;if(player.state.local_count<64||!hp1_native::gameplay::read_rotation_field(player.state,5,yaw))throw std::runtime_error("Peeves primary heading/locals unknown");player_trace_<<u<<','<<player.state.cursor<<','<<yaw<<','<<pad->pad.camera_yaw<<','<<pad->held<<','<<pad->pressed<<','<<g->values[16]<<','<<g->values[59]<<','<<g->values[6]<<','<<g->values[15]<<','<<g->values[17]<<','<<player.state.flags<<','<<player.state.flags_a0;for(unsigned i=0;i<64;++i)player_trace_<<','<<player.state.locals[i];player_trace_<<'\n';player_trace_.flush();
        if(relocated&&!expected_middle&&!expected_retry)throw std::runtime_error("Peeves source relocation outside current route;preserve actual state");
        if(!cloak_record_&&(!middle_warp_||west_started_)&&step_<path_.size()&&!locked&&step_progress_&&u>*step_progress_+240)throw std::runtime_error("Peeves input route stopped progressing;preserve actual source state");
        if(!health||u>7500)throw std::runtime_error("Peeves ordinary input death/budget boundary");
        return mask_;
    }
};
}
