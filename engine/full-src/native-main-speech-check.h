#pragma once
#include "native-pc-session.h"
#include "native-window-input.h"
#include "native-world-renderer.h"
#include "door_program_site.h"
#include <chrono>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <cmath>
namespace hp1native {
// Opt-in observer of actual Main/steady_clock. Own-HWND messages only; no
// Session::advance call, source state writes, fake clock or injected PCM.
class NativeMainSpeechCheck {
    using Clock=std::chrono::steady_clock;
    enum class Phase {Boot,WaitVoice,PauseRequest,PauseWait,ResumeRequest,ResumeWait,FocusRequest,FocusWait,
        FocusResumeRequest,FocusResumeWait,WaitEnd,WaitSecond,MenuRequest,MenuWait,RestartRequest,RunBookLevel,WalkRequest,Walk,ReleaseWalk,
        WaitLabel,TalkNeutral,TalkRequest,TalkHeld,TalkRelease,WaitTalk,WaitTalkEnd,CrossRequest,CrossHeld,CrossRelease,AfterCross,RightRequest,Right,RightRelease,WaitSecondUnlock,
        DirectionRequest,Direction,DirectionRelease,DirectionRest,Survey,DoorApproach,DoorRelease,DoorNeutral,FinalMenuRequest,FinalMenuWait,Close,Done};
    Phase phase_=Phase::Boot;
    std::filesystem::path root_,out_;std::ofstream trace_,actions_,interaction_,approach_;
    Clock::time_point began_=Clock::now(),phase_time_=Clock::now(),progress_time_=Clock::now();
    unsigned checks_=0,starts_=0,menus_=0;bool frozen_=false,sample_set_=false,pause_ok_=false,focus_ok_=false,level_ok_=false;
    std::uint64_t frozen_frame_=0,frozen_clock_=0,frozen_rng_=0,samples_=0,voice_=0,first_owner_=0,book_owner_=0;
    std::uint64_t last_starts_=0,last_ends_=0,final_starts_=0,final_ends_=0,final_processed_=0,final_significant_=0,resumes_=0;
    bool walked_=false,control_lock_seen_=false;std::uint64_t walk_begin_=0,walk_updates_=0;std::array<std::int32_t,3> walk_position_{};
    std::array<bool,256> walk_desired_{},walk_posted_{};bool walk_w_observed_=false,walk_moved_=false;
    unsigned walk_unblocked_updates_=0;
    std::uint64_t label_update_=0,cross_begin_=0,cross_end_=0,right_begin_=0,right_end_=0,second_unlock_=0,direction_begin_=0,direction_end_=0;
    std::array<std::int32_t,3> label_position_{},right_position_{},direction_position_{};
    unsigned direction_index_=0;std::int32_t cross_min_y_=0,cross_max_y_=0;
    bool actions_ok_=false;unsigned action_updates_=0;
    bool square_pressed_=false,square_released_=false,talk_entered_=false,talk_ok_=false;
    bool talk_neutral_=false,talk_source_ready_=false;
    std::uint64_t talk_begin_=0,talk_pressed_at_=0,talk_baseline_starts_=0,talk_baseline_ends_=0,talk_end_=0,talk_ends_=0,talk_voice_=0;
    std::size_t npc_before_cursor_=0;std::uint32_t npc_slot_=0;unsigned interaction_updates_=0;
    const std::array<unsigned,3> direction_keys_{{'A','S','W'}};
    const std::array<unsigned,3> direction_masks_{{0x80,0x40,0x10}};
    std::array<std::int32_t,3> final_position_{};
    std::ofstream door_trace_;std::array<bool,256> door_desired_{},door_posted_{};
    std::array<std::int32_t,3> door_start_position_{};std::uint64_t door_begin_=0,door_ready_=0,door_neutral_=0;
    std::uint32_t door_script_=0,door_destination_=0,door_label_q12_=0,door_name_id_=0,door_runtime_=0,door_slot_=0,door_prompt_=0;
    unsigned door_unblocked_=0;bool door_key_seen_=false,door_moved_=false,door_ok_=false;
    void prepare_door(){
        CastleHubLevelRecords records;LevelRecordsError detail;DoorProgramSite site;std::string error;
        require(load_castle_hub_records(root_/"extracted/archive/T1L1M001.WAD",records,&detail)==LevelRecordsStatus::Ok&&records.actors.size()>28&&
            discover_door_program_site(records,site,error)==DoorProgramSiteStatus::Present,"door UI route derives its target from the current source WAD");
        const auto& carrier=records.actors[28];
        require(carrier.script_index==site.bank_script&&carrier.parameters.size()>=8&&carrier.parameters[0]>0&&carrier.parameters[3]>=4096,"source Door carrier destination and label admitted");
        door_script_=site.child_script;door_destination_=std::uint32_t(carrier.parameters[0]);door_label_q12_=std::uint32_t(carrier.parameters[3]);door_name_id_=(door_label_q12_>>12)-1;
    }
    NativeActorVmSnapshot selected_door(const NativePcSession& session){
        NativeActorUpdateOrder order;std::string error;if(!session.world()->snapshot_actor_update_order(order,error)){throw std::runtime_error(error);}
        NativeActorVmSnapshot result;unsigned found=0;
        for(const auto& member:order.normal){NativeActorVmSnapshot item;if(!session.world()->snapshot_actor_vm(root_/"extracted/disc/EURO1.GAM",member.record_index,item,error)){continue;}
            if(item.entry.script_index!=door_script_||item.state.local_count<7||item.state.local_kind[3]!=hp1_native::gameplay::ValueKind::Integer||item.state.local_kind[6]!=hp1_native::gameplay::ValueKind::Integer||
               std::uint32_t(item.state.locals[3])!=door_destination_||std::uint32_t(item.state.locals[6])!=door_label_q12_){continue;}
            result=std::move(item);++found;
        }
        if(found!=1){throw std::runtime_error("Actual Main source target must identify one live Door");}return result;
    }
    const char* action_phase_name()const noexcept{
        switch(phase_){case Phase::TalkNeutral:return "talk-neutral";case Phase::TalkHeld:return "square";case Phase::WaitTalk:return "wait-talk";case Phase::WaitTalkEnd:return "talk";
        case Phase::CrossHeld:return "cross";case Phase::AfterCross:return "after-cross";case Phase::Right:return "right";case Phase::WaitSecondUnlock:return "wait-second-unlock";
        case Phase::Direction:return direction_index_==0?"A":direction_index_==1?"S":"W";case Phase::DirectionRest:return "direction-rest";case Phase::Survey:return "survey";default:return "transition";}
    }
    void primary_script(const NativeActorVmSnapshot& pose){
        std::ofstream words(out_/"primary-script.words",std::ios::binary);words.write(reinterpret_cast<const char*>(pose.script_words.data()),std::streamsize(pose.script_words.size()*4));
        std::ofstream meta(out_/"primary-script.json");meta<<"{\"record\":"<<pose.record_index<<",\"slot\":"<<pose.slot<<",\"script\":"<<pose.entry.script_index<<",\"entry_word\":"<<pose.entry.word_offset<<",\"cursor\":"<<pose.state.cursor<<",\"words\":"<<pose.script_words.size()<<",\"local_count\":"<<pose.state.local_count<<"}\n";
    }
    void actor_survey(const NativePcSession& session){
        NativeActorUpdateOrder order;std::string error;
        if(!session.world()->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        std::ofstream file(out_/"actors.jsonl");
        for(unsigned special=0;special<2;++special)for(const auto& member:special?order.special:order.normal){
            NativeActorVmSnapshot pose;
            if(!session.world()->snapshot_actor_vm(root_/"extracted/disc/EURO1.GAM",member.record_index,pose,error)){
                file<<"{\"record\":"<<member.record_index<<",\"special\":"<<special<<",\"known\":false}\n";continue;
            }
            std::string name;bool nameKnown=false;
            if(pose.state.debug_name_bound&&pose.state.debug_name_offset<pose.script_words.size()*4){
                const auto end=std::min(pose.script_words.size()*4,pose.state.debug_name_offset+64);
                for(auto at=pose.state.debug_name_offset;at<end;++at){const auto c=unsigned((pose.script_words[at/4]>>(8*(at%4)))&255u);
                    if(!c){nameKnown=true;break;}if(c<32||c>126||c=='"'||c=='\\'){name.clear();break;}name.push_back(char(c));
                }
            }
            if(!nameKnown)name.clear();
            file<<"{\"record\":"<<member.record_index<<",\"slot\":"<<member.slot<<",\"special\":"<<special<<",\"known\":true,\"script\":"<<pose.entry.script_index<<",\"cursor\":"<<pose.state.cursor<<",\"name_known\":"<<nameKnown<<",\"name\":\""<<name<<"\",\"name_offset\":"<<pose.state.debug_name_offset<<",\"position\":["<<pose.state.position_q12[0]<<','<<pose.state.position_q12[1]<<','<<pose.state.position_q12[2]<<"],\"flags\":"<<pose.state.flags<<",\"flags_a0\":"<<pose.state.flags_a0<<",\"a4\":"<<pose.state.field_a4<<",\"waypoint14\":"<<pose.state.waypoint_field_14<<"}\n";
        }
    }
    void require(bool ok,const std::string& why){++checks_;if(!ok)throw std::runtime_error("Main speech check: "+why);}
    static void post(HWND window,UINT message,WPARAM key=0,LPARAM extra=0){if(!PostMessageW(window,message,key,extra))throw std::runtime_error("Own speech-check window message failed");}
    static void tap(HWND window,unsigned key){post(window,WM_KEYDOWN,key);post(window,WM_KEYUP,key,LPARAM(0xc0000000u));}
    static void menu(HWND window){tap(window,VK_ESCAPE);tap(window,VK_DOWN);tap(window,VK_DOWN);tap(window,VK_RETURN);}
    NativeActorVmSnapshot player(const NativePcSession& session)const{
        const auto& pools=*session.world()->actor_pools();NativeActorUpdateOrder order;std::string error;
        if(pools.shared_words[9][0]!=0x78a30||!pools.shared_words[9][1]||!session.world()->snapshot_actor_update_order(order,error))throw std::runtime_error("Speech check lacks current primary binding");
        const NativeActorUpdateMember* found=nullptr;
        for(const auto& member:order.normal){if(member.slot==pools.shared_words[9][1]){if(found)throw std::runtime_error("Ambiguous native primary binding");found=&member;}}
        if(!found)throw std::runtime_error("Native primary binding lacks live membership");
        NativeActorVmSnapshot pose;if(!session.world()->snapshot_actor_vm(root_/"extracted/disc/EURO1.GAM",found->record_index,pose,error))throw std::runtime_error(error);return pose;
    }
    NativeActorVmSnapshot scene_actor(const NativePcSession& session,std::uint32_t record,std::uint32_t script)const{
        NativeActorVmSnapshot pose;std::string error;
        if(!session.world()->snapshot_actor_vm(root_/"extracted/disc/EURO1.GAM",record,pose,error))throw std::runtime_error(error);
        if(!pose.known||pose.special||pose.entry.script_index!=script)throw std::runtime_error("Interaction test actor/source binding changed");
        return pose;
    }
    void trace_interaction(const NativePcSession& session,const NativeActorVmSnapshot& primary){
        const auto npc=scene_actor(session,22,16),door=scene_actor(session,1,0);
        const auto* raw=session.world()->primary_input();const auto& globals=*session.world()->actor_globals();
        const auto* progress=session.world()->gameplay_progress();bool bit83=false;
        if(!progress||!hp1_native::gameplay::progress_bit(*progress,83,bit83))throw std::runtime_error("Interaction test lacks typed progress83");
        const auto audio=session.native_speech_status();const auto& window=*session.world()->dialogue_window();
        ++interaction_updates_;
        if(raw&&(raw->pressed&0x8000u))square_pressed_=true;
        if(raw&&(raw->pressed&0x8000u)&&(globals.values[8]&0x8000u)&&primary.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&primary.state.locals[58]<=0)talk_source_ready_=true;
        if(raw&&(raw->released&0x8000u))square_released_=true;
        if(window.active&&window.owner_ctx==npc.slot&&audio.starts>talk_baseline_starts_)talk_entered_=true;
        interaction_<<"{\"update\":"<<session.completed_frames()<<",\"phase\":\""<<action_phase_name()<<"\",\"held\":"<<(raw?raw->held:0)<<",\"pressed\":"<<(raw?raw->pressed:0)<<",\"released\":"<<(raw?raw->released:0)<<",\"global8\":"<<globals.values[8]<<",\"global54\":"<<globals.values[54]<<",\"global4\":"<<globals.values[4]<<",\"global12\":"<<globals.values[12]<<",\"nesting\":"<<globals.script_frame_counter<<",\"primary_local58\":["<<unsigned(primary.state.local_kind[58])<<','<<primary.state.locals[58]<<"],\"primary_local63\":"<<primary.state.locals[63]<<",\"npc_slot\":"<<npc.slot<<",\"npc_cursor\":"<<npc.state.cursor<<",\"npc_local3\":"<<npc.state.locals[3]<<",\"npc_local27\":["<<unsigned(npc.state.local_kind[27])<<','<<npc.state.locals[27]<<"],\"npc_stack\":[";
        for(std::size_t i=0;i<npc.state.stack_size;++i){if(i)interaction_<<',';interaction_<<'['<<unsigned(npc.state.stack_kind[i])<<','<<npc.state.stack[i]<<']';}
        interaction_<<"],\"door_cursor\":"<<door.state.cursor<<",\"door_local10\":["<<unsigned(door.state.local_kind[10])<<','<<door.state.locals[10]<<"],\"progress83\":"<<bit83<<",\"dialogue_active\":"<<int(window.active)<<",\"dialogue_owner\":"<<window.owner_ctx<<",\"dialogue_close\":"<<window.close_flag<<",\"voice_revision\":"<<window.native_voice_revision<<",\"starts\":"<<audio.starts<<",\"ends\":"<<audio.natural_ends<<",\"sample\":"<<audio.lanes[0].sample<<",\"live\":"<<audio.device.live_voices<<"}\n";
        if(interaction_updates_%30==0)interaction_.flush();
    }
    void capture(RendererD3D11& renderer,const char* name){
        std::vector<std::uint8_t> pixels;std::uint32_t width=0,height=0;std::string error;
        if(!renderer.readback_rgba(pixels,width,height,error))throw std::runtime_error(error);
        std::ofstream f(out_/name,std::ios::binary);f.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));
        std::ofstream metadata(out_/(std::string(name)+".json"));metadata<<"{\"width\":"<<width<<",\"height\":"<<height<<"}\n";
    }
    bool freeze(const NativePcSession& session,const NativeTextSpeechStatus& audio){
        const auto& lane=audio.lanes[0];
        if(!lane.known||!lane.native.paused)throw std::runtime_error("Main speech did not pause its owned voice");
        if(!frozen_){frozen_=true;sample_set_=false;frozen_frame_=session.completed_frames();frozen_clock_=session.actor_clock()->value;frozen_rng_=session.process_snapshot()->native_random.draws;phase_time_=Clock::now();}
        if(session.completed_frames()!=frozen_frame_||session.actor_clock()->value!=frozen_clock_||session.process_snapshot()->native_random.draws!=frozen_rng_)throw std::runtime_error("Game state advanced while speech host was paused/unfocused");
        const auto elapsed=Clock::now()-phase_time_;
        if(elapsed>std::chrono::milliseconds(200)&&!sample_set_){samples_=lane.native.samples_played;sample_set_=true;}
        if(sample_set_&&lane.native.samples_played!=samples_)throw std::runtime_error("Actual paused PCM sample position moved after settling");
        return elapsed>std::chrono::milliseconds(800);
    }
public:
    NativeMainSpeechCheck(const std::filesystem::path& root,const std::filesystem::path& output):root_(root),out_(output){
        if(std::filesystem::exists(out_))throw std::runtime_error("Main speech check needs fresh output");
        std::filesystem::create_directories(out_);trace_.open(out_/"events.jsonl");actions_.open(out_/"actions.jsonl");interaction_.open(out_/"interaction.jsonl");approach_.open(out_/"approach.jsonl");
        door_trace_.open(out_/"door.jsonl");
    }
    std::filesystem::path preferences()const{return out_/"preferences.cfg";}
    void before_messages(HWND window){
        if(Clock::now()-began_>std::chrono::seconds(300))throw std::runtime_error("Main native-speech real-clock watchdog300s");
        switch(phase_){
        case Phase::Boot:post(window,WM_SETFOCUS);tap(window,VK_RETURN);phase_=Phase::WaitVoice;break;
        case Phase::PauseRequest:tap(window,VK_ESCAPE);frozen_=false;phase_=Phase::PauseWait;break;
        case Phase::ResumeRequest:tap(window,VK_ESCAPE);phase_=Phase::ResumeWait;break;
        case Phase::FocusRequest:post(window,WM_KEYDOWN,'W');post(window,WM_KILLFOCUS);frozen_=false;phase_=Phase::FocusWait;break;
        case Phase::FocusResumeRequest:post(window,WM_SETFOCUS);phase_=Phase::FocusResumeWait;break;
        case Phase::MenuRequest:menu(window);phase_=Phase::MenuWait;break;
        case Phase::RestartRequest:tap(window,VK_RETURN);phase_=Phase::RunBookLevel;break;
        case Phase::WalkRequest:post(window,WM_KEYDOWN,'W');walk_desired_['W']=walk_posted_['W']=true;phase_=Phase::Walk;break;
        case Phase::Walk:
            for(const auto key:{'W','A','S','D'}){if(walk_desired_[unsigned(key)]!=walk_posted_[unsigned(key)]){
                post(window,walk_desired_[unsigned(key)]?WM_KEYDOWN:WM_KEYUP,unsigned(key),walk_desired_[unsigned(key)]?0:LPARAM(0xc0000000u));walk_posted_[unsigned(key)]=walk_desired_[unsigned(key)];
            }}break;
        case Phase::ReleaseWalk:
            for(const auto key:{'W','A','S','D'}){if(walk_posted_[unsigned(key)]){post(window,WM_KEYUP,unsigned(key),LPARAM(0xc0000000u));walk_posted_[unsigned(key)]=false;}}
            walk_desired_.fill(false);phase_=Phase::RunBookLevel;break;
        case Phase::TalkRequest:post(window,WM_KEYDOWN,'X');phase_=Phase::TalkHeld;break;
        case Phase::TalkRelease:post(window,WM_KEYUP,'X',LPARAM(0xc0000000u));phase_=Phase::WaitTalk;break;
        case Phase::CrossRequest:post(window,WM_KEYDOWN,VK_SPACE);phase_=Phase::CrossHeld;break;
        case Phase::CrossRelease:post(window,WM_KEYUP,VK_SPACE,LPARAM(0xc0000000u));phase_=Phase::AfterCross;break;
        case Phase::RightRequest:post(window,WM_KEYDOWN,'D');phase_=Phase::Right;break;
        case Phase::RightRelease:post(window,WM_KEYUP,'D',LPARAM(0xc0000000u));phase_=Phase::WaitSecondUnlock;break;
        case Phase::DirectionRequest:post(window,WM_KEYDOWN,direction_keys_[direction_index_]);phase_=Phase::Direction;break;
        case Phase::DirectionRelease:post(window,WM_KEYUP,direction_keys_[direction_index_],LPARAM(0xc0000000u));phase_=Phase::DirectionRest;break;
        case Phase::DoorApproach:
            for(const auto key:{'W','A','S','D'}){if(door_desired_[unsigned(key)]!=door_posted_[unsigned(key)]){
                post(window,door_desired_[unsigned(key)]?WM_KEYDOWN:WM_KEYUP,unsigned(key),door_desired_[unsigned(key)]?0:LPARAM(0xc0000000u));door_posted_[unsigned(key)]=door_desired_[unsigned(key)];
            }}break;
        case Phase::DoorRelease:
            for(const auto key:{'W','A','S','D'}){if(door_posted_[unsigned(key)]){post(window,WM_KEYUP,unsigned(key),LPARAM(0xc0000000u));door_posted_[unsigned(key)]=false;}}
            door_desired_.fill(false);phase_=Phase::DoorNeutral;break;
        case Phase::FinalMenuRequest:menu(window);phase_=Phase::FinalMenuWait;break;
        case Phase::Close:post(window,WM_CLOSE);phase_=Phase::Done;break;
        default:break;
        }
    }
    void started(const NativePcSession& session){
        ++starts_;const auto audio=session.native_speech_status();book_owner_=audio.device.owner;
        require(session.completed_frames()==1&&audio.enabled&&!audio.starts&&!audio.device.live_voices,"real cold session enables native speech before its first update");
        require(session.world()->dialogue_window()->native_voice_revision==0,"new lifetime has no old speech event");
        if(starts_==1)first_owner_=book_owner_;else require(book_owner_!=first_owner_,"NewGame has distinct native output ownership");
        last_starts_=last_ends_=0;
    }
    void stopped(const NativeTextSpeechStatus& audio){
        if(phase_!=Phase::MenuWait&&phase_!=Phase::FinalMenuWait)return;
        ++menus_;require(audio.device.live_voices==0&&audio.prepared==audio.destructions,"MainMenu actually destroys every owned speech voice");
        if(menus_==1)require(audio.natural_ends>=1&&audio.cancellations>=1,"natural completion and interrupted speech remain distinct");
        else require(talk_ok_&&audio.natural_ends>=talk_ends_,"actual Square conversation and subsequent speech ended naturally before final teardown");
    }
    void updated(const NativePcSession& session){
        if(phase_==Phase::DoorApproach||phase_==Phase::DoorNeutral){
            const auto pose=player(session),target=selected_door(session);const auto* pad=session.world()->primary_input();const auto& globals=*session.world()->actor_globals();
            const bool blocked=globals.values[4]||globals.values[12]||globals.script_frame_counter||pose.state.locals[63]||session.world()->dialogue_window()->active;
            if(!blocked&&phase_==Phase::DoorApproach){++door_unblocked_;}if(pad&&pad->held&0xf0u){door_key_seen_=true;}if(pose.state.position_q12!=door_start_position_){door_moved_=true;}
            door_trace_<<"{\"update\":"<<session.completed_frames()<<",\"phase\":"<<unsigned(phase_)<<",\"held\":"<<(pad?pad->held:0)<<",\"pressed\":"<<(pad?pad->pressed:0)<<",\"released\":"<<(pad?pad->released:0)<<",\"position\":["<<pose.state.position_q12[0]<<','<<pose.state.position_q12[1]<<','<<pose.state.position_q12[2]<<"],\"door_position\":["<<target.state.position_q12[0]<<','<<target.state.position_q12[1]<<','<<target.state.position_q12[2]<<"],\"door_record\":"<<target.record_index<<",\"door_slot\":"<<target.slot<<",\"blocked\":"<<blocked<<",\"camera_yaw\":"<<(pad?pad->pad.camera_yaw:0)<<",\"labels\":[";
            bool first=true;for(const auto& label:session.source_view_snapshot()->labels.visible){if(!first){door_trace_<<',';}first=false;door_trace_<<'['<<label.runtime<<','<<label.string_id<<']';}door_trace_<<"]}\n";
        }
        if(session.scene_activations()&&phase_==Phase::Walk){
            const auto pose=player(session),npc=scene_actor(session,22,16);const auto& globals=*session.world()->actor_globals();const auto& text=*session.world()->dialogue_window();const auto* pad=session.world()->primary_input();
            const bool locked=globals.values[4]||globals.values[12]||globals.script_frame_counter||pose.state.locals[63];
            if(!locked&&!text.active){++walk_unblocked_updates_;}
            const auto& labels=session.source_view_snapshot()->labels;
            const bool prompt=std::any_of(labels.visible.begin(),labels.visible.end(),[](const auto& label){return label.runtime==22&&label.string_id==0;});
            approach_<<"{\"update\":"<<session.completed_frames()<<",\"position\":["<<pose.state.position_q12[0]<<','<<pose.state.position_q12[1]<<','<<pose.state.position_q12[2]<<"],\"npc_position\":["<<npc.state.position_q12[0]<<','<<npc.state.position_q12[1]<<','<<npc.state.position_q12[2]<<"],\"npc_pc\":"<<npc.state.cursor<<",\"held\":"<<(pad?pad->held:0)<<",\"pressed\":"<<(pad?pad->pressed:0)<<",\"released\":"<<(pad?pad->released:0)<<",\"camera_yaw\":"<<(pad?pad->pad.camera_yaw:0)<<",\"lock\":"<<locked<<",\"dialogue\":"<<unsigned(text.active)<<",\"prompt\":"<<prompt<<",\"cooldown\":"<<pose.state.locals[58]<<"}\n";
        }
        if(!session.scene_activations()||phase_<Phase::TalkNeutral||phase_>Phase::Survey)return;
        const auto pose=player(session);const auto* input=session.world()->primary_input();const auto& globals=*session.world()->actor_globals();
        trace_interaction(session,pose);
        ++action_updates_;
        if(phase_==Phase::CrossHeld||phase_==Phase::AfterCross){cross_min_y_=std::min(cross_min_y_,pose.state.position_q12[1]);cross_max_y_=std::max(cross_max_y_,pose.state.position_q12[1]);}
        actions_<<"{\"update\":"<<session.completed_frames()<<",\"phase\":"<<unsigned(phase_)<<",\"phase_name\":\""<<action_phase_name()<<"\",\"script\":"<<pose.entry.script_index<<",\"cursor\":"<<pose.state.cursor<<",\"position\":["<<pose.state.position_q12[0]<<','<<pose.state.position_q12[1]<<','<<pose.state.position_q12[2]<<"],\"held\":"<<(input?input->held:0)<<",\"pressed\":"<<(input?input->pressed:0)<<",\"released\":"<<(input?input->released:0)<<",\"global4\":"<<globals.values[4]<<",\"global12\":"<<globals.values[12]<<",\"nesting\":"<<globals.script_frame_counter<<",\"local63\":"<<pose.state.locals[63]<<",\"flags\":"<<pose.state.flags<<",\"flags_a0\":"<<pose.state.flags_a0;
        if(phase_==Phase::CrossHeld||phase_==Phase::AfterCross){
            actions_<<",\"locals\":[";const auto count=std::min(pose.state.local_count,pose.state.locals.size());
            for(std::size_t i=0;i<count;++i){if(i)actions_<<',';actions_<<"["<<unsigned(pose.state.local_kind[i])<<','<<pose.state.locals[i]<<']';}actions_<<']';
        }
        actions_<<"}\n";
    }
    void observe(HWND window,NativePcSession* session,const NativeWindowInputState& input,const NativeMenu& current,
        bool blocked,const NativeWorldRenderer& world,RendererD3D11& renderer,const std::string& error){
        if(blocked)throw std::runtime_error("Actual Main native speech barrier: "+error);
        if(!session){
            if(phase_==Phase::MenuWait||phase_==Phase::FinalMenuWait){
                require(current.screen==MenuScreen::Main&&renderer.mesh_residency()[0]==0,"MainMenu destroys game GPU residency too");
                phase_=phase_==Phase::MenuWait?Phase::RestartRequest:Phase::Close;
            }
            return;
        }
        const auto audio=session->native_speech_status();const auto& lane=audio.lanes[0];
        if(audio.failed)throw std::runtime_error("Native speech owner failed during actual Main");
        if(Clock::now()-progress_time_>std::chrono::seconds(10)){
            progress_time_=Clock::now();
            std::printf("MAIN_SPEECH_PROGRESS phase=%u update=%llu scene_updates=%llu starts=%llu ends=%llu live=%zu\n",unsigned(phase_),
                static_cast<unsigned long long>(session->completed_frames()),static_cast<unsigned long long>(session->scene_completed_frames()),
                static_cast<unsigned long long>(audio.starts),static_cast<unsigned long long>(audio.natural_ends),audio.device.live_voices);std::fflush(stdout);
        }
        if(audio.starts!=last_starts_||audio.natural_ends!=last_ends_){
            trace_<<"{\"session\":"<<starts_<<",\"seconds\":"<<std::chrono::duration<double>(Clock::now()-began_).count()<<",\"update\":"<<session->completed_frames()<<",\"scene\":\""<<session->world()->entry()->filename<<"\",\"starts\":"<<audio.starts<<",\"natural_ends\":"<<audio.natural_ends<<",\"cancellations\":"<<audio.cancellations<<",\"sample\":"<<lane.sample<<",\"live\":"<<audio.device.live_voices<<"}\n"<<std::flush;
            last_starts_=audio.starts;last_ends_=audio.natural_ends;
        }
        switch(phase_){
        case Phase::WaitVoice:
            if(lane.known&&lane.native.buffer_started&&lane.native.samples_played){
                require(lane.sample==0&&lane.rate==22050&&lane.pcm_frames==150528&&audio.device.master_volume==0,"actual first English speech on muted native device");
                require(lane.native.playback_admitted&&lane.processing_observed,"real source start and native processing observer");
                voice_=lane.id.native.value;capture(renderer,"book-speech.rgba");phase_=Phase::PauseRequest;
            }
            break;
        case Phase::PauseWait:
            if(freeze(*session,audio)){require(current.active()&&audio.paused&&audio.starts==1&&lane.id.native.value==voice_,"menu pause retains same voice without replay");pause_ok_=true;phase_=Phase::ResumeRequest;}
            break;
        case Phase::ResumeWait:
            if(!current.active()&&lane.known&&lane.native.samples_played>samples_&&session->completed_frames()>frozen_frame_){require(!audio.paused&&audio.starts==1&&lane.id.native.value==voice_,"resume continues same clip and real game clock");phase_=Phase::FocusRequest;}
            break;
        case Phase::FocusWait:
            if(freeze(*session,audio)){require(!input.focused&&!input.keys['W']&&audio.paused,"focus loss releases held input and freezes speech");focus_ok_=true;phase_=Phase::FocusResumeRequest;}
            break;
        case Phase::FocusResumeWait:
            if(input.focused&&lane.known&&lane.native.samples_played>samples_&&session->completed_frames()>frozen_frame_){require(!audio.paused&&!input.keys['W']&&audio.starts==1,"focus resume retains clip without stuck input");phase_=Phase::WaitEnd;}
            break;
        case Phase::WaitEnd:
            if(audio.natural_ends){require(audio.last_finished_sample==0&&audio.processed_frames>0&&audio.significant_samples>0,"first text voice completes through actual native processing/stream-end");phase_=Phase::WaitSecond;}
            break;
        case Phase::WaitSecond:
            if(audio.starts>=2&&lane.known&&lane.native.buffer_started){require(lane.sample==42,"original book requests the next real speech sample");phase_=Phase::MenuRequest;}
            break;
        case Phase::RunBookLevel:
            if(session->scene_activations()&&!walked_){
                if(!session->scene_completed_frames())break;
                const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
                const bool locked=globals.values[4]||globals.values[12]||pose.state.locals[63]||globals.script_frame_counter;
                if(locked)control_lock_seen_=true;
                else if(control_lock_seen_){walk_begin_=session->completed_frames();walk_position_=pose.state.position_q12;phase_=Phase::WalkRequest;}
                break;
            }
            if(session->scene_activations()&&audio.natural_ends>=16&&audio.starts>=16&&!audio.device.live_voices&&!session->world()->dialogue_window()->active){
                const auto* a=session->last_activation();
                require(a&&a->native_pcm_audio_replacement&&!a->native_silent_audio_replacement&&a->old_device.owner==book_owner_&&a->old_device.voices_ever_submitted==13,"actual book transition after thirteen genuine voice lifetimes");
                require(a->new_device.owner!=book_owner_&&a->new_device.live_voices==0&&a->new_device.master_volume==0,"scene output/master transfer is distinct and quiescent");
                require(world.stats().draw_calls>0&&session->world()->entry()->filename=="T1L1M001.WAD","same actual Main renders first level and speaks its dialogue");
                require(audio.cancellations==0&&audio.natural_ends>=14&&audio.starts>=14,"book and first-level dialogue progress by genuine ends without forced cancellation");
                final_starts_=audio.starts;final_ends_=audio.natural_ends;final_processed_=audio.processed_frames;final_significant_=audio.significant_samples;resumes_=session->asl_resumptions();
                require(resumes_>0,"native speech path also exercised real suspended host ASL slices");
                capture(renderer,"level-speech.rgba");level_ok_=true;phase_=Phase::WaitLabel;
            }
            break;
        case Phase::Walk:{
            const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
            const auto& labels=session->source_view_snapshot()->labels;
            const bool prompt=std::any_of(labels.visible.begin(),labels.visible.end(),[](const auto& label){return label.runtime==22&&label.string_id==0;});
            const bool blocked=globals.values[4]||globals.values[12]||globals.script_frame_counter||pose.state.locals[63]||session->world()->dialogue_window()->active;
            const bool ready=prompt&&!blocked&&
                !session->world()->dialogue_window()->active&&pose.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&pose.state.locals[58]<=0;
            if(input.keys['W']&&session->world()->primary_input()&&(session->world()->primary_input()->held&0x10)){walk_w_observed_=true;}
            if(pose.state.position_q12!=walk_position_){walk_moved_=true;}
            if(!ready&&walk_unblocked_updates_>180){actor_survey(*session);capture(renderer,"approach-refusal.rgba");throw std::runtime_error("Main observer live-NPC approach exhausted180 unblocked source updates");}
            if(session->completed_frames()>=walk_begin_+2){
                walk_desired_.fill(false);
                if(!blocked&&!prompt){
                    const auto npc=scene_actor(*session,22,16);const auto* pad=session->world()->primary_input();
                    if(!pad||!pad->pad_known){throw std::runtime_error("Actual Main NPC approach lacks source camera/input");}
                    const double dx=double(npc.state.position_q12[0])-pose.state.position_q12[0],dz=double(npc.state.position_q12[2])-pose.state.position_q12[2];
                    const std::array<std::array<char,2>,8> directions{{{{'W',0}},{{'W','A'}},{{'A',0}},{{'A','S'}},{{'S',0}},{{'S','D'}},{{'D',0}},{{'D','W'}}}};
                    unsigned best=0;double score=-1e100;
                    for(unsigned i=0;i<8;++i){const double angle=(double(pad->pad.camera_yaw)+512*i)*6.283185307179586/4096.0;const double dot=std::sin(angle)*dx+std::cos(angle)*dz;if(dot>score){score=dot;best=i;}}
                    for(const auto key:directions[best]){if(key){walk_desired_[unsigned(key)]=true;}}
                }
            }
            if(ready&&session->completed_frames()>=walk_begin_+2){
                require(walk_w_observed_,"own-window W reaches actual primary input");
                require(walk_moved_,"actual movement approaches original dialogue trigger without source state edits");
                walk_updates_=session->completed_frames()-walk_begin_;walked_=true;phase_=Phase::ReleaseWalk;
            }
            break;
        }
        case Phase::WaitLabel:{
            const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();const auto& labels=session->source_view_snapshot()->labels;
            if(audio.natural_ends>=16&&!labels.visible.empty()&&!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!pose.state.locals[63]&&pose.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&pose.state.locals[58]<=0){
                require(!labels.frame_open&&labels.pending.empty()&&labels.project_calls&&labels.label_calls,"native-audio Main presents completed original projected labels after genuine introductory speech");
                require(!session->world()->dialogue_window()->active,"original dialogue window closed without forced flags");
                const auto npc=scene_actor(*session,22,16);npc_slot_=npc.slot;npc_before_cursor_=npc.state.cursor;
                std::ofstream labelFile(out_/"source-labels.jsonl",std::ios::app);
                for(const auto& label:labels.visible)labelFile<<"{\"update\":"<<session->completed_frames()<<",\"runtime\":"<<label.runtime<<",\"string_id\":"<<label.string_id<<",\"x\":"<<label.x<<",\"y\":"<<label.y<<"}\n";
                // LabelStage records run_actor_quantum_impl(index), the VM
                // record index. Dialogue owner_ctx instead records before.slot.
                require(std::any_of(labels.visible.begin(),labels.visible.end(),[&](const auto& label){return label.runtime==npc.record_index&&label.string_id==0;}),"presented source Talk To label belongs to the actual guarded NPC record");
                label_update_=talk_begin_=session->completed_frames();label_position_=pose.state.position_q12;cross_min_y_=cross_max_y_=label_position_[1];
                talk_baseline_starts_=audio.starts;talk_baseline_ends_=audio.natural_ends;
                primary_script(pose);
                capture(renderer,talk_neutral_?"world-label-native-speech.rgba":"world-label-before-neutral.rgba");phase_=talk_neutral_?Phase::TalkRequest:Phase::TalkNeutral;
            }
            break;
        }
        case Phase::TalkNeutral:
            require(audio.starts==talk_baseline_starts_&&audio.natural_ends==talk_baseline_ends_&&!audio.device.live_voices&&!session->world()->dialogue_window()->active,"neutral source-ready prompt does not start a conversation by itself");
            if(session->completed_frames()>=talk_begin_+30){talk_neutral_=true;phase_=Phase::WaitLabel;}
            break;
        case Phase::TalkHeld:
            if(session->completed_frames()>talk_begin_){
                require(input.keys['X']&&(session->world()->primary_input()->held&0x8000u)&&square_pressed_,"own-window X produces genuine Square held and pressed input");
                talk_pressed_at_=session->completed_frames();
                phase_=Phase::TalkRelease;
            }
            break;
        case Phase::WaitTalk:
            if(session->completed_frames()>talk_begin_+30)throw std::runtime_error("No matching NPC voice within30 original updates of source-ready Square press");
            if(session->completed_frames()<=talk_pressed_at_)break;
            if(audio.starts>talk_baseline_starts_&&lane.known&&lane.native.buffer_started&&session->world()->dialogue_window()->active){
                const auto npc=scene_actor(*session,22,16);
                require(square_released_&&!input.keys['X'],"Square release reaches original input without a stuck interaction key");
                require(talk_neutral_&&talk_source_ready_&&talk_entered_&&session->world()->dialogue_window()->owner_ctx==npc_slot_&&npc.slot==npc_slot_&&npc.state.cursor!=npc_before_cursor_,"source-ready Square after neutral control starts the original NPC VM and its actual owned dialogue");
                require(audio.cancellations==0,"Square speech started without cancelling original speech");
                talk_voice_=lane.id.native.value;capture(renderer,"square-conversation.rgba");phase_=Phase::WaitTalkEnd;
            }
            break;
        case Phase::WaitTalkEnd:{
            const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
            if(audio.natural_ends>talk_baseline_ends_&&!audio.device.live_voices&&!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!pose.state.locals[63]&&!session->world()->dialogue_window()->active){
                require(audio.starts==audio.natural_ends&&audio.cancellations==0&&talk_voice_!=0,"all actual Square conversation voices ended naturally before source control release");
                talk_ok_=true;talk_end_=cross_begin_=session->completed_frames();talk_ends_=audio.natural_ends;
                capture(renderer,"after-square-conversation.rgba");phase_=Phase::CrossRequest;
            }
            break;
        }
        case Phase::CrossHeld:
            if(session->completed_frames()>cross_begin_){require(input.keys[VK_SPACE]&&(session->world()->primary_input()->held&0x4000u),"ordinary Main receives cross through mapped Win32 input");cross_end_=session->completed_frames();phase_=Phase::CrossRelease;}
            break;
        case Phase::AfterCross:
            if(session->completed_frames()>=cross_end_+90){require(!input.keys[VK_SPACE],"cross released for later movement");right_begin_=session->completed_frames();right_position_=player(*session).state.position_q12;phase_=Phase::RightRequest;}
            break;
        case Phase::Right:
            if(session->completed_frames()>=right_begin_+45){
                require(input.keys['D']&&(session->world()->primary_input()->held&0x20u),"actual native-audio Main receives held D");
                require(player(*session).state.position_q12!=right_position_,"directional movement resumes after natural initial dialogue release");
                right_end_=session->completed_frames();capture(renderer,"right-native-speech.rgba");phase_=Phase::RightRelease;
            }
            break;
        case Phase::WaitSecondUnlock:{
            if(session->completed_frames()<=right_end_)break;
            const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
            if(audio.natural_ends>=talk_ends_&&!audio.device.live_voices&&!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!pose.state.locals[63]&&!session->world()->dialogue_window()->active){
                require(!input.keys['D']&&!(session->world()->primary_input()->held&0x20u),"later source dialogue restores control with released input");
                second_unlock_=direction_begin_=session->completed_frames();direction_position_=pose.state.position_q12;phase_=Phase::DirectionRequest;
            }
            break;
        }
        case Phase::Direction:
            if(session->completed_frames()>=direction_begin_+60){
                require(input.keys[direction_keys_[direction_index_]]&&(session->world()->primary_input()->held&direction_masks_[direction_index_]),"actual directional key reaches source input");
                require(player(*session).state.position_q12!=direction_position_,"actual directional movement changes player pose");
                direction_end_=session->completed_frames();phase_=Phase::DirectionRelease;
            }
            break;
        case Phase::DirectionRest:
            if(session->completed_frames()>=direction_end_+30){
                require(!input.keys[direction_keys_[direction_index_]]&&session->world()->primary_input()->held==0,"direction release reaches neutral source sample");
                if(++direction_index_==direction_keys_.size()){actions_ok_=true;phase_=Phase::Survey;}
                else{direction_begin_=session->completed_frames();direction_position_=player(*session).state.position_q12;phase_=Phase::DirectionRequest;}
            }
            break;
        case Phase::Survey:{
            const auto& globals=*session->world()->actor_globals();
            if(!audio.device.live_voices&&!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!session->world()->dialogue_window()->active){
                final_starts_=audio.starts;final_ends_=audio.natural_ends;final_processed_=audio.processed_frames;final_significant_=audio.significant_samples;resumes_=session->asl_resumptions();
                final_position_=player(*session).state.position_q12;actor_survey(*session);
                capture(renderer,"after-native-speech-actions.rgba");prepare_door();door_begin_=session->completed_frames();door_start_position_=final_position_;phase_=Phase::DoorApproach;
            }
            break;
        }
        case Phase::DoorApproach:{
            if(door_unblocked_>900){throw std::runtime_error("Actual Main finite source Door UI approach exhausted900 unlocked updates");}
            const auto pose=player(*session),target=selected_door(*session);const auto* pad=session->world()->primary_input();const auto& globals=*session->world()->actor_globals();const auto& labels=session->source_view_snapshot()->labels;
            const bool blocked=globals.values[4]||globals.values[12]||globals.script_frame_counter||pose.state.locals[63]||session->world()->dialogue_window()->active;
            door_desired_.fill(false);bool name=false;std::uint32_t hint=0;
            for(const auto& label:labels.visible){if(label.runtime!=target.record_index){continue;}if(label.string_id==door_name_id_&&!label.text.empty()){name=true;}if(label.string_id==8||label.string_id==9){hint=label.string_id;}}
            if(name&&hint&&!blocked){
                require(door_key_seen_&&door_moved_,"own-window WASD reaches the real source Door position");
                require(!labels.frame_open&&labels.pending.empty()&&labels.label_calls&&labels.project_calls,"actual Main publishes the complete original Door name and use/locked labels");
                door_runtime_=target.record_index;door_slot_=target.slot;door_prompt_=hint;door_ready_=session->completed_frames();capture(renderer,"door-world-labels.rgba");phase_=Phase::DoorRelease;
            }else if(!blocked){
                if(!pad||!pad->pad_known){throw std::runtime_error("Actual Main door route lacks current source camera/input");}
                const double dx=double(target.state.position_q12[0])-pose.state.position_q12[0],dz=double(target.state.position_q12[2])-pose.state.position_q12[2];
                const std::array<std::array<char,2>,8> directions{{{{'W',0}},{{'W','A'}},{{'A',0}},{{'A','S'}},{{'S',0}},{{'S','D'}},{{'D',0}},{{'D','W'}}}};unsigned best=0;double score=-1e100;
                for(unsigned i=0;i<8;++i){const double angle=(double(pad->pad.camera_yaw)+512*i)*6.283185307179586/4096.0;const double dot=std::sin(angle)*dx+std::cos(angle)*dz;if(dot>score){score=dot;best=i;}}
                for(const auto key:directions[best]){if(key){door_desired_[unsigned(key)]=true;}}
            }
            break;
        }
        case Phase::DoorNeutral:{
            const auto* pad=session->world()->primary_input();const auto& globals=*session->world()->actor_globals();
            if(session->completed_frames()>=door_ready_+6&&!audio.device.live_voices&&!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!session->world()->dialogue_window()->active){
                require(pad&&pad->held==0&&!input.keys['W']&&!input.keys['A']&&!input.keys['S']&&!input.keys['D'],"Door UI route releases every posted movement key through real Main input");
                require(session->scene_activations()==1,"Door UI observation preserves the genuine source interaction gate without requesting a transition");
                door_neutral_=session->completed_frames();door_ok_=true;final_starts_=audio.starts;final_ends_=audio.natural_ends;final_processed_=audio.processed_frames;final_significant_=audio.significant_samples;resumes_=session->asl_resumptions();final_position_=player(*session).state.position_q12;
                capture(renderer,"door-neutral.rgba");phase_=Phase::FinalMenuRequest;
            }
            break;
        }
        default:break;
        }
        (void)window;
    }
    void finish(){
        require(phase_==Phase::Done&&starts_==2&&menus_==2&&pause_ok_&&focus_ok_&&walked_&&level_ok_&&actions_ok_&&talk_ok_&&square_pressed_&&square_released_&&talk_neutral_&&talk_source_ready_&&door_ok_,"all real Main speech lifecycle, actual Square conversation, subsequent actions and source Door UI completed");
        std::ofstream door(out_/"DOOR-RESULT.json");door<<"{\"completed\":true,\"actual_Main\":true,\"native_PCM\":true,\"own_HWND_input\":true,\"source_carrier\":28,\"destination_q12\":"<<door_destination_<<",\"caption_id\":"<<door_name_id_<<",\"prompt_id\":"<<door_prompt_<<",\"runtime\":"<<door_runtime_<<",\"slot\":"<<door_slot_<<",\"begin_update\":"<<door_begin_<<",\"ready_update\":"<<door_ready_<<",\"neutral_update\":"<<door_neutral_<<",\"unblocked_updates\":"<<door_unblocked_<<",\"transition_requested\":false,\"second_scene_accepted\":false}\n";
        std::ofstream talk(out_/"TALK-RESULT.json");talk<<"{\"Square_pressed\":true,\"Square_released\":true,\"original_NPC_conversation\":true,\"source_unlock_after_native_EOS\":true,\"npc_slot\":"<<npc_slot_<<",\"baseline_starts\":"<<talk_baseline_starts_<<",\"baseline_ends\":"<<talk_baseline_ends_<<",\"ends_after_conversation\":"<<talk_ends_<<",\"first_native_voice\":"<<talk_voice_<<",\"begin_update\":"<<talk_begin_<<",\"unlock_update\":"<<talk_end_<<",\"interaction_updates\":"<<interaction_updates_<<"}\n";
        std::ofstream result(out_/"RESULT.json");result<<"{\"checks\":"<<checks_<<",\"failures\":0,\"starts\":2,\"menu_returns\":2,\"book_native_voices\":13,\"native_starts_second_session\":"<<final_starts_<<",\"native_ends_second_session\":"<<final_ends_<<",\"processed_frames\":"<<final_processed_<<",\"significant_samples\":"<<final_significant_<<",\"host_ASL_resumes\":"<<resumes_<<",\"walk_updates\":"<<walk_updates_<<",\"label_update\":"<<label_update_<<",\"right_end\":"<<right_end_<<",\"second_unlock\":"<<second_unlock_<<",\"action_updates\":"<<action_updates_<<",\"cross_min_y\":"<<cross_min_y_<<",\"cross_max_y\":"<<cross_max_y_<<",\"final_position\":["<<final_position_[0]<<','<<final_position_[1]<<','<<final_position_[2]<<"],\"host_budget\":2048,\"real_seconds\":"<<std::chrono::duration<double>(Clock::now()-began_).count()<<",\"Main_PCM_playback\":true,\"master_muted\":true,\"acoustic_accepted\":false,\"physical_input_accepted\":false}\n";
        std::cout<<"SUMMARY checks="<<checks_<<" failures=0 actual_Main_loop=1 real_steady_clock=1 original_scripts=1 starts=2 menu_returns=2 native_book_voices=13 native_ends_second_session="<<final_ends_<<" host_ASL_resumes="<<resumes_<<" walk_updates="<<walk_updates_<<" label_update="<<label_update_<<" right_end="<<right_end_<<" second_unlock="<<second_unlock_<<" action_updates="<<action_updates_<<" cross_min_y="<<cross_min_y_<<" cross_max_y="<<cross_max_y_<<" Main_PCM_playback=1 master_muted=1 acoustic_accepted=0 physical_input_accepted=0\n";
    }
};
}
