#pragma once
#include "native-main-library-check.h"
#include "native-main-route-save.h"
#include <fstream>
namespace hp1native {
class NativeMainSourceDoorRoute {
    struct Step { std::string kind; int x,y,z,record,wx,wz; };
    NativeMainLibraryCheck nav_;
    std::vector<Step> path_;
    std::ofstream trace_;
    std::filesystem::path output_;
    void checkpoint(const NativePcSession& session,const char* name,unsigned minimum_frames=30){
        if(!std::getenv("HP1_MAIN_ROUTE_SAVE_CHECKPOINTS"))return;
        std::string error;
        if(!export_native_route_save(session,output_/name,error,minimum_frames))throw std::runtime_error(error);
    }
    bool enabled_,book_=false,returned_=false,was_locked_=false;
    std::size_t step_=0,attempt_=0;
    std::size_t ground_begin_=0,ground_end_=0,door89_=0;
    std::size_t upper83_=0,token16_begin_=0,token16_end_=0,door81_=0;
    bool picked_key88_=false,saved_door89_=false,picked_key82_=false,saved_door83_=false;
    bool picked_key80_=false,saved_door81_=false;
    bool chase_route_=false,requested_chase_=false,saved_chase_entry_=false;
    std::ofstream chase_trace_;
    int previous_chase_state_=-1;
    std::uint64_t chase_started_=0;
    int previous_keys_=-1;
    unsigned mask_=0;
    std::uint64_t last_=0,changed_=0,control_=0,jump_until_=0;
public:
    NativeMainSourceDoorRoute(const std::filesystem::path& out,bool enabled):output_(out),enabled_(enabled) {
        if(!enabled)return;
        std::ifstream in(std::getenv("HP1_SOURCE_DOOR_ROUTE_CSV"));
        std::string line;std::getline(in,line);
        while(std::getline(in,line)){
            std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);Step s;
            if(!(row>>s.kind>>s.x>>s.y>>s.z>>s.record>>s.wx>>s.wz))throw std::runtime_error("M142 invalid route");
            path_.push_back(s);
        }
        if(path_.empty())throw std::runtime_error("M142 missing route");
        const auto ground=std::find_if(path_.begin(),path_.end(),[](const Step& entry){return entry.kind=="ground89";});
        if(ground!=path_.end()){
            const auto shelf=std::find_if(ground,path_.end(),[](const Step& entry){return entry.kind!="ground89";});
            const auto door=std::find_if(shelf,path_.end(),[](const Step& entry){return entry.kind=="door"&&entry.record==89;});
            if(ground==path_.begin()||(ground-1)->kind!="door"||(ground-1)->record!=107||door==path_.end())
                throw std::runtime_error("M142 ground route must connect doors 107 and 89");
            ground_begin_=std::size_t(ground-path_.begin());ground_end_=std::size_t(shelf-path_.begin());
            door89_=std::size_t(door-path_.begin());
        }
        const auto upper=std::find_if(path_.begin(),path_.end(),[](const Step& entry){return entry.kind=="upper83";});
        if(upper!=path_.end())upper83_=std::size_t(upper-path_.begin());
        const auto token=std::find_if(path_.begin(),path_.end(),[](const Step& entry){return entry.kind=="token16_begin";});
        if(token!=path_.end()){
            const auto end=std::find_if(token,path_.end(),[](const Step& entry){return entry.kind=="token16_end";});
            const auto door=std::find_if(end,path_.end(),[](const Step& entry){return entry.kind=="door"&&entry.record==81;});
            if(token==path_.begin()||(token-1)->record!=218||end==path_.end()||door==path_.end())
                throw std::runtime_error("M142 token 16 detour must connect doors 51 and 81");
            token16_begin_=std::size_t(token-path_.begin());token16_end_=std::size_t(end-path_.begin());door81_=std::size_t(door-path_.begin());
        }
        chase_route_=path_.back().kind=="chase_entry";
        if(chase_route_){
            chase_trace_.open(out/"chase.csv");
            chase_trace_<<"update,scene_update,entrance,scalar40,bit160,intro_cursor,chase_cursor,camera_cursor,hub_cursor,window,input\n";
        }
        trace_.open(out/"mirror.csv");
        trace_<<"update,scene,activations,scene_update,step,kind,actor,x,y,z,raw_40,cam,locked,window,input,cursor,mirror_cursor,checkpoint,health,key,cloak_timer,bit9,bit160,request,gate_cursor,gate_local16,raw_13c,guard_x,guard_z,guard_cursor,attempt,scene31_child,return_control_updates\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return chase_route_ ? chase_started_ && last_-chase_started_>=120 : returned_&&control_&&last_-control_>=120;}
    bool destination_matches(const NativePcSession& s)const noexcept{return done()&&s.world()&&s.world()->entry()&&s.world()->entry()->filename==(chase_route_?"T1L4M004.WAD":"T1L4M002.WAD")&&s.scene_activations()==(chase_route_?1:2);}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam) {
        const auto u=s.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;
        const auto* w=s.world();if(!w||!w->entry())throw std::runtime_error("M142 no world");
        const auto* pools=w->actor_pools(); const auto* gp=w->gameplay_progress();const auto* g=w->actor_globals();const auto* pad=w->primary_input();const auto* win=w->dialogue_window();const auto* save=w->progress();
        if(!pools||!gp||!g||!pad||!win||!save)throw std::runtime_error("M142 missing source");
        bool cloak=false,bit160=false;
        if(!hp1_native::gameplay::progress_bit(*gp,9,cloak)||!hp1_native::gameplay::progress_bit(*gp,160,bit160)||!cloak)throw std::runtime_error("M142 cloak provenance differs");
        const std::string scene=w->entry()->filename;const auto activ=s.scene_activations();const auto entrance=unsigned(gp->scalars[0]);const auto* req=w->scene_transition_request();
        if(std::getenv("HP1_TRACE_WORDS"))
            std::cout<<"M142_TRACE_SAMPLE update="<<u<<" scene="<<scene<<" activation="<<activ<<'\n';
        const auto request=req&&req->handler_effects_complete?int(req->target):-1;
        const auto& goal=path_[std::min(step_,path_.size()-1)];
        unsigned health=0;for(unsigned i=0;i<4;i++){health|=unsigned(save->primary[0x560+i])<<(i*8);}
        int x=0,y=0,z=0,cursor=-1,mirror=-1,door=-1,dyaw=0,yaw=0,zone=0;bool locked=true;int gx=0,gz=0,gcur=-1;
        const auto cur=[&](unsigned rec){NativeActorVmSnapshot a;std::string e;return w->snapshot_actor_vm(gam,rec,a,e)?int(a.state.cursor):-1;};
        if(chase_route_){
            if(!bit160)throw std::runtime_error("M144 route requires the post-mirror flag");
            if(scene=="T1L4M004.WAD"){
                if(!requested_chase_||activ!=1||entrance!=5)
                    throw std::runtime_error("M144 entry differs from doorway 139 request");
                const int state=gp->scalars[40];
                if(!saved_chase_entry_ && s.scene_completed_frames()>=1 && state==0){
                    checkpoint(s,"chase-entry-save",1);
                    saved_chase_entry_=true;
                }
                if(previous_chase_state_==0&&state==1){
                    chase_started_=u;
                    checkpoint(s,"chase-start-save");
                }
                previous_chase_state_=state;
                if(win->active&&!win->delay_5c9&&u%45<2)mask_=1u<<4;
                chase_trace_<<u<<','<<s.scene_completed_frames()<<','<<entrance<<','<<state<<','<<bit160
                    <<','<<cur(21)<<','<<cur(3)<<','<<cur(1)<<','<<cur(2)<<','<<unsigned(win->active)<<','<<mask_<<std::endl;
                if(!health||s.scene_completed_frames()>3500)throw std::runtime_error("M144 chase boundary; see chase.csv");
                return mask_;
            }
            if(scene!="T1L4M002.WAD"||activ||(u<=1&&entrance!=8))
                throw std::runtime_error("M144 route expected the post-mirror corridor");
            if(request==144&&entrance==5&&goal.kind=="chase_entry")requested_chase_=true;
        }
        int scene31Child=-1;
        if(scene=="T1L1M007.WAD"){
            if(activ!=1||entrance!=8)throw std::runtime_error("M142 unexpected book entry");
            book_=true;cursor=cur(6);if(s.scene_completed_frames()>150&&u%45<2)mask_=1u<<4;
        }else if(scene=="T1L4M002.WAD"){
            if(activ&&(!book_||activ!=2||entrance!=8||!bit160))throw std::runtime_error("M142 unexpected return");
            if(activ==2)returned_=true;
            NativeActorUpdateOrder order;std::string e;
            if(!w->snapshot_actor_update_order(order,e))throw std::runtime_error(e);
            auto it=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==pools->shared_words[9][1];});
            NativeActorVmSnapshot player;
            if(it==order.normal.end()||!w->snapshot_actor_vm(gam,it->record_index,player,e)||player.state.local_count<=63)throw std::runtime_error("M142 walking owner unavailable");
            const auto& p=player.state.position_q12;x=p[0];y=p[1];z=p[2];
            const auto at=std::size_t(it->slot-pools->normal.base);
            yaw=std::int32_t(callback_read(pools->normal.bytes,at+0x40,4));zone=int(callback_read(pools->normal.bytes,at+0x13c,4));
            cursor=player.state.cursor;mirror=cur(190);
            const int keys=int(gp->scalars[30]);
            // Placed keys and doors own these automatic progress slots
            // in the European M142. The first update may load a previously
            // collected or spent key. Read the same bits as their ASL entries.
            bool key78Collected=false,key80Collected=false,key82Collected=false,key88Collected=false;
            bool door81Opened=false,door83Opened=false,door89Opened=false;
            if(!hp1_native::gameplay::progress_bit(*gp,1813,key78Collected)||
               !hp1_native::gameplay::progress_bit(*gp,1815,key80Collected)||
               !hp1_native::gameplay::progress_bit(*gp,1816,door81Opened)||
               !hp1_native::gameplay::progress_bit(*gp,1817,key82Collected)||
               !hp1_native::gameplay::progress_bit(*gp,1818,door83Opened)||
               !hp1_native::gameplay::progress_bit(*gp,1819,key88Collected)||
               !hp1_native::gameplay::progress_bit(*gp,1820,door89Opened))
                throw std::runtime_error("M142 missing automatic progress slots");
            if(previous_keys_<0&&key88Collected)picked_key88_=true;
            if(!picked_key88_&&previous_keys_==0&&keys==1&&std::hypot(double(x-124928),double(z-112640))<=1024&&std::abs(y-6144)<=1024){
                picked_key88_=true;
                checkpoint(s,"key88-save");
            }
            if(!picked_key82_&&previous_keys_==0&&keys==1&&key82Collected&&
               std::hypot(double(x-28672),double(z-8192))<=1200&&std::abs(y-1442)<=1400){
                picked_key82_=true;
                checkpoint(s,"key82-save");
            }
            if(!picked_key80_&&previous_keys_==0&&keys==1&&key80Collected&&
               std::hypot(double(x-47104),double(z-120832))<=1200&&std::abs(y-4538)<=1400){
                picked_key80_=true;
                checkpoint(s,"key80-save");
            }
            previous_keys_=keys;
            NativeActorVmSnapshot guard;
            if(w->snapshot_actor_vm(gam,6,guard,e)){gx=guard.state.position_q12[0];gz=guard.state.position_q12[2];gcur=guard.state.cursor;}
            if(!activ&&step_>14&&path_[14].kind=="watch"&&std::hypot(double(x-67584),double(z-8192))<1400){
                std::cout<<"M142_ROUTE_RETURN update="<<u<<" previous_step="<<step_<<" next_step=8\n";
                step_=8;changed_=u;++attempt_;return 0;
            }
            if(!activ&&step_>14&&step_<80&&goal.record!=217&&std::hypot(double(x-96256),double(z-26624))<1300&&
               path_[14].kind=="watch"&&u>changed_+24){step_=14;changed_=u;trace_<<std::flush;return 0;}
            if(goal.record){door=cur(goal.record);NativeActorVmSnapshot d;if(w->snapshot_actor_vm(gam,goal.record,d,e)&&d.state.local_count>16)dyaw=int(d.state.locals[16]);}
            locked=g->values[4]||g->values[12]||g->script_frame_counter||win->active||player.state.locals[63];
            // A cutscene can carry Harry along the planned walk. Resume from
            // a reached waypoint without walking back or skipping an interaction.
            if(!activ&&was_locked_&&!locked&&step_<path_.size()&&goal.kind=="walk"){
                for(auto next=step_+1;next<path_.size()&&path_[next].kind=="walk";++next){
                    const auto& reached=path_[next];
                    if(std::hypot(double(x-reached.x),double(z-reached.z))<310&&std::abs(y-reached.y)<640){
                        std::cout<<"M142_ROUTE_RESUME update="<<u<<" previous_step="<<step_<<" reached_step="<<next<<'\n';
                        step_=next;changed_=u;was_locked_=false;return 0;
                    }
                }
            }
            was_locked_=locked;
            if(returned_){if(locked)control_=0;else if(!control_)control_=u;}
            else if(u>=120&&step_<path_.size()){
                const double dist=std::hypot(double(x-goal.x),double(z-goal.z));bool advanced=false;
                if(goal.kind=="watch"){static const int patrolChoices[][2]={{104700,12160},{102528,13100},{118000,16128},{109800,16128},{98000,16384},{106800,12160}}; const auto& c=patrolChoices[attempt_%6];advanced=std::hypot(double(gx-c[0]),double(gz-c[1]))<700;}
                else if(goal.kind=="door"){advanced=std::hypot(double(x-goal.wx),double(z-goal.wz))<3500;}
                else if(goal.kind=="cloak"){advanced=g->values[41]>0&&dist<750&&std::abs(y-goal.y)<640;}
                else if(goal.kind=="key"){
                    // These original owners persist even after a key has been spent.
                    switch(goal.record){
                    case 78: advanced=key78Collected; break;
                    case 80: advanced=key80Collected; break;
                    case 82: advanced=key82Collected; break;
                    case 88: advanced=key88Collected; break;
                    default: throw std::runtime_error("M142 unrecognized key record");
                    }
                }
                else if(goal.kind=="chase_entry"){advanced=false;}
                else if(goal.kind=="mirror"){advanced=mirror>18;}
                else if(goal.kind=="running_jump"){advanced=dist<550&&std::abs(y-goal.y)<350;}
                else advanced=dist<310&&std::abs(y-goal.y)<640;
                if(advanced){
                    if(goal.kind=="door"&&goal.record==89&&!saved_door89_){
                        checkpoint(s,"door89-save");saved_door89_=true;
                    }
                    if(goal.kind=="door"&&goal.record==83&&!saved_door83_){
                        checkpoint(s,"door83-save");saved_door83_=true;
                    }
                    if(goal.kind=="door"&&goal.record==81&&!saved_door81_){
                        checkpoint(s,"door81-save");saved_door81_=true;
                    }
                    ++step_;
                    if(goal.kind=="door"&&goal.record==209&&upper83_&&key82Collected&&(keys>0||door83Opened)){
                        std::cout<<"M142_KEY82_UPPER_ROUTE update="<<u<<" key="<<keys<<'\n';
                        step_=upper83_;
                    }
                    if(token16_begin_&&step_==token16_begin_){
                        if(!key80Collected||(!keys&&!door81Opened))step_=token16_end_+1;
                        else std::cout<<"M142_TOKEN16_TO_DOOR81 update="<<u<<" key="<<keys<<'\n';
                    }else if(token16_end_&&step_==token16_end_+1)step_=door81_;
                    if(ground_begin_&&step_==ground_begin_){
                        if(!door89Opened&&(!picked_key88_||!keys))step_=ground_end_;
                        else std::cout<<"M142_GROUND_TO_DOOR89 update="<<u<<" key="<<keys<<'\n';
                    }else if(ground_end_&&step_==ground_end_)step_=door89_;
                    changed_=u;
                }
                else if(!locked&&goal.kind!="watch"){
                    nav_.reset_route_steering();mask_=nav_.steer_route_input(p,{goal.x,goal.z},pad->pad.camera_yaw,u);
                    if((goal.kind=="door"||goal.kind=="chase_entry")&&dist<1750&&u%30<2)mask_|=1u<<4;
                    if((goal.kind=="jump"||goal.kind=="key")&&u%30<7)mask_|=1u<<5;
                    if(goal.kind=="running_jump"){
                        // Steer continuously to the landing. Press jump while
                        // still on the high shelf, crossing the take-off line.
                        const double dx=goal.x-goal.wx,dz=goal.z-goal.wz;
                        const bool onLaunchShelf=step_&&std::abs(y-path_[step_-1].y)<=192;
                        if((y>=goal.y+800||onLaunchShelf)&&u>jump_until_+30&&
                           std::hypot(double(x-goal.wx),double(z-goal.wz))<900&&
                           (x-goal.wx)*dx+(z-goal.wz)*dz>=0){
                            jump_until_=u+5;
                            std::cout<<"M142_RUNNING_JUMP update="<<u<<" x="<<x<<" y="<<y<<" z="<<z<<'\n';
                        }
                        if(u<=jump_until_)mask_|=1u<<5;
                    }
                }
            }
            if(locked&&win->active&&win->choice&&!win->delay_5c9&&u%45<2)mask_=1u<<4;
            if(!activ){
                // Record 191 handles scene 31. Its D9 at bank 11 word 117 creates
                // ActualCutScene (54:1148). A script cursor alone cannot prove this.
                const auto parent=std::find_if(order.normal.begin(),order.normal.end(),
                    [](const auto& member){return member.record_index==191;});
                if(parent!=order.normal.end()){
                    const auto& pool=pools->normal;
                    const auto findChild=[&](const auto& members){
                        for(const auto& member:members){
                            const auto link=std::size_t(member.slot-pool.base)+0xd8;
                            if(!callback_bytes_known(pool.bytes,pool.byte_known,link,4)||
                               callback_read(pool.bytes,link,4)!=parent->slot)continue;
                            NativeActorVmSnapshot child,owner;
                            if(w->snapshot_actor_vm(gam,member.record_index,child,e)&&
                               child.entry.script_index==54&&child.entry.word_offset==1148&&
                               w->snapshot_actor_vm(gam,191,owner,e)&&owner.entry.script_index==11&&
                               owner.state.local_count&&owner.state.locals[0]==31*4096)
                                return int(member.record_index);
                        }
                        return -1;
                    };
                    scene31Child=findChild(order.normal);
                    if(scene31Child<0)scene31Child=findChild(order.hosted);
                }
            }
        }else throw std::runtime_error("M142 unexpected map "+scene);
        trace_<<u<<','<<scene<<','<<activ<<','<<s.scene_completed_frames()<<','<<step_<<','<<goal.kind<<','<<goal.record<<','<<x<<','<<y<<','<<z<<','<<yaw<<','<<pad->pad.camera_yaw<<','<<locked<<','<<unsigned(win->active)<<','<<mask_<<','<<cursor<<','<<mirror<<','<<entrance<<','<<health<<','<<unsigned(gp->scalars[30])<<','<<g->values[41]<<','<<cloak<<','<<bit160<<','<<request<<','<<door<<','<<dyaw<<','<<zone<<','<<gx<<','<<gz<<','<<gcur<<','<<attempt_<<','<<scene31Child<<','<<(returned_&&control_?u-control_:0)<<'\n';trace_.flush();
        if(!health||(!activ&&!locked&&u>changed_+2200)||u>18000)throw std::runtime_error("M142 route boundary; see mirror.csv");
        return mask_;
    }
};
}
