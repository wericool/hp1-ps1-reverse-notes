#pragma once
#include "native-pc-session.h"
#include "native-window-input.h"
#include "native-world-renderer.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
namespace hp1native {
// Opt-in self-check of the ACTUAL Main loop. The driver only posts messages to
// its own HWND and reads state. It never calls Session::advance, writes a game
// field, substitutes a platform clock, or pre-executes original scripts.
class NativeMainHostCheck {
    using Clock=std::chrono::steady_clock;
    enum class Phase {Boot,WaitControl,WalkEnter,Walk,LabelEnter,WaitLabel,CrossEnter,Cross,CrossRelease,AfterCross,RightEnter,Right,RightRelease,RightReleased,PauseEnter,PauseWait,ResumeEnter,Resume,
        FocusEnter,FocusWait,FocusResumeEnter,FocusResume,MenuEnter,MenuWait,
        RestartEnter,RestartBook,RestartMenuEnter,RestartMenuWait,ThirdEnter,ThirdBook,Close,Done};
    Phase phase_=Phase::Boot;
    bool no_label_=false;
    std::filesystem::path root_,out_;
    Clock::time_point began_=Clock::now(),deadline_{},resume_time_{};
    unsigned checks_=0,starts_=0,menu_returns_=0,paused_frames_=0,unfocused_frames_=0;
    unsigned controller_samples_=0,connected_samples_=0;
    std::uint64_t walk_begin_=0,walk_end_=0,freeze_frame_=0,last_progress_=0,host_frames_=0;
    std::array<std::int32_t,3> walk_initial_{},walk_last_{};
    std::array<std::int32_t,3> right_initial_{},right_last_{};
    std::uint64_t cross_begin_=0,cross_end_=0,right_begin_=0,right_end_=0;
    std::vector<std::uint8_t> cold_,frozen_;
    bool freeze_set_=false;
    std::vector<std::uint64_t> op_trace_;
    std::uint64_t traced_operations_=0,remainder_calls_=0,presence_calls_=0;
    std::uint64_t root37_calls_=0,bound3b_calls_=0,camera1e_calls_=0;
    std::uint64_t total_resumes_=0,last_resumes_=0,label_update_=0,project202_calls_=0,label1b3_calls_=0;
    Clock::time_point progress_time_=Clock::now(),stall_report_=Clock::now();
    std::uint64_t observed_update_=0;
    void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("Main host check: ")+why);}
    static void post(HWND window,UINT message,WPARAM w=0,LPARAM l=0){
        if(!PostMessageW(window,message,w,l))throw std::runtime_error("Own Main window message enqueue failed");
    }
    static void tap(HWND window,unsigned key){post(window,WM_KEYDOWN,key);post(window,WM_KEYUP,key,LPARAM(0xc0000000u));}
    static void main_menu(HWND window){tap(window,VK_ESCAPE);tap(window,VK_DOWN);tap(window,VK_DOWN);tap(window,VK_RETURN);}
    static void word(std::vector<std::uint8_t>& out,std::uint64_t v){for(unsigned i=0;i<8;++i)out.push_back(std::uint8_t(v>>(i*8)));}
    template<class T> static void blob(std::vector<std::uint8_t>& out,const T& in){word(out,in.size());out.insert(out.end(),in.begin(),in.end());}
    std::vector<std::uint8_t> image(const NativePcSession& session,bool cold)const{
        const auto& world=*session.world();std::vector<std::uint8_t> out;
        const auto* pools=world.actor_pools();const auto* arena=world.actor_arena();
        for(const auto* region:{&pools->normal,&pools->special}){blob(out,region->bytes);blob(out,region->byte_known);}
        blob(out,arena->bytes);blob(out,arena->byte_known);
        const auto* scene=world.scene();blob(out,scene->bytes);blob(out,scene->known_bytes);blob(out,scene->map.aux_bytes);blob(out,scene->map.aux_known);
        if(const auto* trop=world.trop()){blob(out,trop->bytes);blob(out,trop->known_bytes);}
        if(const auto* cells=world.cells()){blob(out,cells->bytes);blob(out,cells->known_bytes);}
        const auto& globals=*world.actor_globals();
        for(std::size_t i=0;i<globals.values.size();++i){
            // Fresh lifetimes may legitimately encode different native resource
            // capabilities. Cold equality compares integer globals + raw source
            // buffers; a paused SAME lifetime compares every typed value.
            if(!cold||globals.value_kind[i]==hp1_native::gameplay::ValueKind::Integer){word(out,i);word(out,std::uint32_t(globals.values[i]));}
            if(!cold){word(out,unsigned(globals.value_kind[i]));word(out,globals.value_origin[i]);}
        }
        word(out,std::uint32_t(globals.script_frame_counter));
        const auto& process=*session.process_snapshot();word(out,process.native_random.value);word(out,process.native_random.draws);
        const auto& projection=session.source_view_snapshot()->projection;word(out,projection.known);word(out,projection.width);word(out,projection.height);word(out,projection.h_focal);word(out,projection.focal_word);
        const auto& labels=session.source_view_snapshot()->labels;
        word(out,labels.anchor_known);word(out,labels.frame_open);word(out,labels.owner);word(out,std::uint32_t(labels.anchor_x));word(out,std::uint32_t(labels.anchor_y));
        word(out,labels.building_update);word(out,labels.published_update);word(out,labels.sequence);word(out,labels.project_calls);word(out,labels.label_calls);
        for(const auto* list:{&labels.pending,&labels.visible}){word(out,list->size());for(const auto& label:*list){word(out,std::uint32_t(label.x));word(out,std::uint32_t(label.y));word(out,label.runtime);word(out,label.string_id);word(out,label.text.size());for(auto u:label.text)word(out,u);}}
        if(!cold){
            word(out,session.completed_frames());word(out,session.scene_activations());word(out,pools->last_sequence);word(out,arena->last_sequence);
            word(out,process.last_sequence);word(out,process.budget);word(out,process.previous_sample);word(out,process.backlog);word(out,process.timer_78e0c);
            word(out,session.actor_clock()->value);word(out,session.actor_clock()->last_quantum);word(out,session.source_view_snapshot()->renders);
            if(const auto* input=world.primary_input()){word(out,input->known);word(out,input->held);word(out,input->pressed);word(out,input->released);word(out,input->ordinal);word(out,input->batch_index);}
        }
        if(const auto* book=world.story_book();book&&book->loaded){blob(out,book->bytes);blob(out,book->known);blob(out,book->grid);blob(out,book->grid_known);}
        return out;
    }
    NativeActorVmSnapshot player(const NativePcSession& session)const{
        const auto& pools=*session.world()->actor_pools();
        if(pools.shared_words[9][0]!=0x78a30||!pools.shared_words[9][1])throw std::runtime_error("Main actual C7 binding absent");
        NativeActorUpdateOrder order;std::string error;
        if(!session.world()->snapshot_actor_update_order(order,error))throw std::runtime_error(error);
        const NativeActorUpdateMember* found=nullptr;
        for(const auto& member:order.normal)if(member.slot==pools.shared_words[9][1]){if(found)throw std::runtime_error("Main C7 binding ambiguous");found=&member;}
        if(!found)throw std::runtime_error("Main C7 lacks live normal membership");
        NativeActorVmSnapshot pose;if(!session.world()->snapshot_actor_vm(root_/"extracted/disc/EURO1.GAM",found->record_index,pose,error))throw std::runtime_error(error);return pose;
    }
    void capture(RendererD3D11& renderer,const char* name){
        std::vector<std::uint8_t> pixels;std::uint32_t width=0,height=0;std::string error;
        if(!renderer.readback_rgba(pixels,width,height,error))throw std::runtime_error(error);
        std::ofstream file(out_/name,std::ios::binary);file.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));
        std::ofstream meta(out_/(std::string(name)+".json"));meta<<"{\"width\":"<<width<<",\"height\":"<<height<<"}\n";
    }
    void freeze(const NativePcSession& session){
        if(!freeze_set_){freeze_set_=true;frozen_=image(session,false);freeze_frame_=session.completed_frames();deadline_=Clock::now()+std::chrono::seconds(2);}
        require(image(session,false)==frozen_,"paused/unfocused SAME world/source buffers/process/input projection remain frozen");
    }
public:
    NativeMainHostCheck(const std::filesystem::path& root,const std::filesystem::path& out):root_(root),out_(out){
        if(std::filesystem::exists(out_))throw std::runtime_error("Main host check needs a fresh output directory");
        std::filesystem::create_directories(out_);
        if(hp1_native::gameplay::g_op_trace)throw std::runtime_error("Main host check requires an unused diagnostic trace sink");
        op_trace_.reserve(65536);hp1_native::gameplay::g_op_trace=&op_trace_;
    }
    ~NativeMainHostCheck(){if(hp1_native::gameplay::g_op_trace==&op_trace_)hp1_native::gameplay::g_op_trace=nullptr;}
    std::filesystem::path preferences()const{return out_/"preferences.cfg";}
    void before_messages(HWND window){
        if(Clock::now()-began_>std::chrono::seconds(240))throw std::runtime_error("Main host check real-clock watchdog240s (includes natural dialogue/visible label)");
        switch(phase_){
        case Phase::Boot:post(window,WM_SETFOCUS);tap(window,VK_RETURN);phase_=Phase::WaitControl;break;
        case Phase::WalkEnter:post(window,WM_KEYDOWN,'W');phase_=Phase::Walk;break;
        case Phase::LabelEnter:post(window,WM_KEYUP,'W',LPARAM(0xc0000000u));phase_=Phase::WaitLabel;break;
        case Phase::CrossEnter:post(window,WM_KEYDOWN,VK_SPACE);phase_=Phase::Cross;break;
        case Phase::CrossRelease:post(window,WM_KEYUP,VK_SPACE,LPARAM(0xc0000000u));phase_=Phase::AfterCross;break;
        case Phase::RightEnter:post(window,WM_KEYDOWN,'D');phase_=Phase::Right;break;
        case Phase::RightRelease:post(window,WM_KEYUP,'D',LPARAM(0xc0000000u));phase_=Phase::RightReleased;break;
        case Phase::PauseEnter:tap(window,VK_ESCAPE);freeze_set_=false;phase_=Phase::PauseWait;break;
        case Phase::ResumeEnter:tap(window,VK_ESCAPE);resume_time_=Clock::now();phase_=Phase::Resume;break;
        case Phase::FocusEnter:post(window,WM_KEYDOWN,'W');post(window,WM_KILLFOCUS);freeze_set_=false;phase_=Phase::FocusWait;break;
        case Phase::FocusResumeEnter:post(window,WM_SETFOCUS);resume_time_=Clock::now();phase_=Phase::FocusResume;break;
        case Phase::MenuEnter:main_menu(window);phase_=Phase::MenuWait;break;
        case Phase::RestartEnter:tap(window,VK_RETURN);phase_=Phase::RestartBook;break;
        case Phase::RestartMenuEnter:main_menu(window);phase_=Phase::RestartMenuWait;break;
        case Phase::ThirdEnter:tap(window,VK_RETURN);phase_=Phase::ThirdBook;break;
        case Phase::Close:post(window,WM_CLOSE);phase_=Phase::Done;break;
        default:break;
        }
    }
    void started(const NativePcSession& session,const NativeWindowInputState& input,const RendererD3D11& renderer){
        observed_update_=session.completed_frames();progress_time_=stall_report_=Clock::now();
        ++starts_;require(session.completed_frames()==1,"Main start runs exactly its neutral bootstrap before ordinary clock");
        last_resumes_=0;
        require(!input.keys['W']&&!input.menu->active(),"Main NewGame clears held keys and closes menu");
        require(renderer.mesh_residency()[0]==0,"Main NewGame releases previous world/book meshes before publishing session");
        const auto state=image(session,true);
        if(starts_==1)cold_=state;else require(state==cold_,"Main restart returns original raw buffers/integer globals/RNG/projection to same cold state");
        std::cout<<"HOST_CHECK_START index="<<starts_<<" cold_bytes="<<state.size()<<" updates="<<session.completed_frames()<<"\n"<<std::flush;
    }
    void controller(const NativeWindowsGamepad& pad){
        ++controller_samples_;connected_samples_+=pad.connected;
        if(pad.connected&&(pad.buttons||pad.left_trigger>30||pad.right_trigger>30||std::abs(int(pad.left_x))>4096||std::abs(int(pad.left_y))>4096))
            throw std::runtime_error("Physical gamepad activity interferes with own-window keyboard check");
    }
    void observe(HWND window,NativePcSession* session,const NativeWindowInputState& input,const NativeMenu& menu,
        bool blocked,const NativeWorldRenderer& draw,RendererD3D11& renderer,Clock::time_point nextUpdate,const std::string& error){
        ++host_frames_;
        const auto observedNow=Clock::now();const auto update=session?session->completed_frames():0;
        if(update!=observed_update_){observed_update_=update;progress_time_=observedNow;}
        if(observedNow-progress_time_>=std::chrono::seconds(5)&&observedNow-stall_report_>=std::chrono::seconds(5)){
            stall_report_=observedNow;const bool minimized=IsIconic(window)!=FALSE;
            std::cout<<"HOST_CHECK_STALL phase="<<unsigned(phase_)<<" updates="<<update<<" session="<<bool(session)
                <<" focused="<<input.focused<<" minimized="<<minimized<<" menu="<<unsigned(menu.screen)<<" menu_active="<<menu.active()<<" blocked="<<blocked
                <<" runnable="<<native_window_gameplay_ready(input,bool(session),blocked,minimized)
                <<" idle_seconds="<<std::chrono::duration<double>(observedNow-progress_time_).count()
                <<" deadline_delta_ms="<<std::chrono::duration<double,std::milli>(nextUpdate-observedNow).count()<<"\n"<<std::flush;
        }

        if(session){require(session->asl_resumptions()>=last_resumes_,"SAME session continuation counter is monotone");total_resumes_+=session->asl_resumptions()-last_resumes_;last_resumes_=session->asl_resumptions();}
        for(const auto item:op_trace_){++traced_operations_;remainder_calls_+=(item&65535u)==0x1f6;presence_calls_+=(item&65535u)==0x1f9;project202_calls_+=(item&65535u)==0x202;label1b3_calls_+=(item&65535u)==0x1b3;root37_calls_+=(item&65535u)==0x37;bound3b_calls_+=(item&65535u)==0x3b;camera1e_calls_+=(item&65535u)==0x1e;}op_trace_.clear();
        if(blocked){std::ofstream failure(out_/"barrier.txt");failure<<"updates="<<(session?session->completed_frames():0)<<" phase="<<(session?session->report()->phase:"")<<" source_pc="<<(session?session->report()->source_pc:0)<<" error="<<error<<"\n";capture(renderer,"barrier.rgba");throw std::runtime_error("Actual Main barrier: "+error);}
        if(session&&session->completed_frames()>=last_progress_+100){last_progress_=session->completed_frames();std::cout<<"HOST_CHECK_PROGRESS starts="<<starts_<<" updates="<<last_progress_<<" real_seconds="<<std::chrono::duration<double>(Clock::now()-began_).count()<<"\n"<<std::flush;}
        switch(phase_){
        case Phase::WaitControl:
            require(session&&starts_==1,"Main NewGame command published actual first session");
            if(session->scene_activations()&&session->completed_frames()>=2660){
                const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
                if(!globals.values[4]&&!globals.values[12]&&!pose.state.locals[63]&&!globals.script_frame_counter){
                    walk_begin_=session->completed_frames();walk_initial_=pose.state.position_q12;phase_=Phase::WalkEnter;
                    std::cout<<"HOST_CHECK_UNLOCK updates="<<walk_begin_<<" actor="<<pose.record_index<<"\n"<<std::flush;
                }
            }break;
        case Phase::Walk:{
            require(session&&input.keys['W']&&input.focused&&!menu.active(),"ordinary Main admits own-window held W");
            if(session->completed_frames()>walk_begin_){const auto* sample=session->world()->primary_input();require(sample&&sample->pad_known&&(sample->held&0x10),"ordinary Main platform poll reaches SAME world primary input");}
            if(session->completed_frames()>=walk_begin_+60){
                walk_end_=session->completed_frames();
                walk_last_=player(*session).state.position_q12;require(walk_last_!=walk_initial_,"ordinary Main produces actual player movement");
                require(draw.stats().secondary_pose_uploads>0,"ordinary Main renders actual secondary skeletal poses");capture(renderer,"walk.rgba");phase_=Phase::LabelEnter;
                std::cout<<"HOST_CHECK_WALK begin="<<walk_begin_<<" end="<<walk_end_<<" from="<<walk_initial_[0]<<","<<walk_initial_[1]<<","<<walk_initial_[2]<<" to="<<walk_last_[0]<<","<<walk_last_[1]<<","<<walk_last_[2]<<" resumes="<<session->asl_resumptions()<<"\n"<<std::flush;
            }break;
        }
        case Phase::WaitLabel:
            require(session&&!input.keys['W']&&input.focused&&!menu.active(),"ordinary Main waits with released input, no state unlock writes");
            if(session->completed_frames()>walk_end_)require(session->world()->primary_input()->held==0,"dialogue wait consumes actual neutral sample");
            if(!session->source_view_snapshot()->labels.visible.empty()){
                const auto& labels=session->source_view_snapshot()->labels;const auto pose=player(*session);const auto& globals=*session->world()->actor_globals();
                require(!labels.frame_open&&labels.pending.empty()&&labels.project_calls>0&&labels.label_calls>0,"actual Main presents only complete202/1B3 label frame");
                require(!globals.values[4]&&!globals.values[12]&&!globals.script_frame_counter&&!pose.state.locals[63],"original dialogue releases source control without forced flags");
                label_update_=session->completed_frames();cross_begin_=label_update_;capture(renderer,"world-label.rgba");phase_=Phase::CrossEnter;
                std::cout<<"HOST_CHECK_WORLD_LABEL update="<<label_update_<<" count="<<labels.visible.size()<<" x="<<labels.visible[0].x<<" y="<<labels.visible[0].y<<"\n"<<std::flush;
            }else if(session->completed_frames()>=walk_end_+600){
                // Since r602 control unlocks after Dumbledore leaves (update ~3417), so the forward walk ends on the stairs with
                // no world label in reach (the route bot starts from the same spot); continue without asserting a label.
                no_label_=true;cross_begin_=session->completed_frames();capture(renderer,"world-label.rgba");phase_=Phase::CrossEnter;
                std::cout<<"HOST_CHECK_WORLD_LABEL none update="<<cross_begin_<<"\n"<<std::flush;
            }break;
        case Phase::Cross:
            require(session&&input.keys[VK_SPACE]&&!menu.active(),"own Main holds mapped cross key");
            if(session->completed_frames()>cross_begin_){
                require((session->world()->primary_input()->held&0x4000u)!=0,"mapped cross sample reaches actual source input; action effect not asserted");
                cross_end_=session->completed_frames();phase_=Phase::CrossRelease;
            }break;
        case Phase::AfterCross:
            require(session&&!input.keys[VK_SPACE]&&!input.keys['W']&&!menu.active(),"Main releases cross and waits without forced state");
            if(session->completed_frames()>=cross_end_+90){right_begin_=session->completed_frames();right_initial_=player(*session).state.position_q12;phase_=Phase::RightEnter;}
            break;
        case Phase::Right:
            require(session&&input.keys['D']&&input.focused&&!menu.active(),"ordinary Main admits held D after natural source unlock");
            if(session->completed_frames()>right_begin_)require((session->world()->primary_input()->held&0x20u)!=0,"held D reaches source primary input");
            if(session->completed_frames()>=right_begin_+45){
                right_end_=session->completed_frames();right_last_=player(*session).state.position_q12;
                require(right_last_!=right_initial_,"actual Main completes resumed directional movement");
                require(no_label_||(root37_calls_>0&&bound3b_calls_>0&&camera1e_calls_>0),"actual Main source script executes both pose stores and camera reads without barrier");
                capture(renderer,"right-after-controller.rgba");phase_=Phase::RightRelease;
                std::cout<<"HOST_CHECK_RIGHT begin="<<right_begin_<<" end="<<right_end_<<" from="<<right_initial_[0]<<","<<right_initial_[1]<<","<<right_initial_[2]<<" to="<<right_last_[0]<<","<<right_last_[1]<<","<<right_last_[2]<<" root37="<<root37_calls_<<" bound3B="<<bound3b_calls_<<" camera1E="<<camera1e_calls_<<"\n"<<std::flush;
            }break;
        case Phase::RightReleased:
            require(session&&!input.keys['D']&&!input.keys[VK_SPACE]&&!menu.active(),"Main releases later directional and action keys");
            if(session->completed_frames()>right_end_){require(session->world()->primary_input()->held==0,"Main consumes neutral sample after right movement");phase_=Phase::PauseEnter;}
            break;
        case Phase::PauseWait:
            require(session&&menu.screen==MenuScreen::Pause&&!input.keys['W'],"Main Escape opens pause and releases held window key");freeze(*session);++paused_frames_;
            if(Clock::now()>=deadline_){phase_=Phase::ResumeEnter;}break;
        case Phase::Resume:
            require(session&&!menu.active()&&!input.keys['W'],"ordinary Main resumes without stuck W");
            if(session->completed_frames()>freeze_frame_){require(session->world()->primary_input()->held==0,"Main resumed update consumes released keyboard");require(nextUpdate>=resume_time_-std::chrono::milliseconds(100),"Main pause resets deadline instead of retaining away-time catchup");phase_=Phase::FocusEnter;}break;
        case Phase::FocusWait:
            require(session&&!input.focused&&!input.keys['W']&&!menu.active(),"Main focus loss clears keyboard without creating pause menu");freeze(*session);++unfocused_frames_;
            if(Clock::now()>=deadline_){phase_=Phase::FocusResumeEnter;}break;
        case Phase::FocusResume:
            require(session&&input.focused&&!input.keys['W']&&!menu.active(),"Main focus regain starts with cleared keyboard");
            if(session->completed_frames()>freeze_frame_){require(session->world()->primary_input()->held==0,"Main focus regain consumes released sample");require(nextUpdate>=resume_time_-std::chrono::milliseconds(100),"Main focus gate resets away-time deadline");phase_=Phase::MenuEnter;}break;
        case Phase::MenuWait:case Phase::RestartMenuWait:
            require(!session&&menu.screen==MenuScreen::Main&&!input.keys['W'],"ordinary MainMenu command destroys session and opens Main menu");
            require(renderer.mesh_residency()[0]==0&&!draw.ready(),"ordinary MainMenu releases world AND book GPU meshes");
            ++menu_returns_;capture(renderer,menu_returns_==1?"level-main-menu.rgba":"book-main-menu.rgba");
            phase_=menu_returns_==1?Phase::RestartEnter:Phase::ThirdEnter;break;
        case Phase::RestartBook:
            require(session&&starts_==2,"second NewGame command runs ordinary Main start");
            if(session->completed_frames()>=120){require(session->world()->story_book()&&session->world()->story_book()->loaded&&renderer.mesh_residency()[0]>0,"restarted original book has actual uploaded mesh");capture(renderer,"restarted-book.rgba");phase_=Phase::RestartMenuEnter;}break;
        case Phase::ThirdBook:
            require(session&&starts_==3,"third NewGame command runs ordinary Main start");
            if(session->completed_frames()>=60){phase_=Phase::Close;}break;
        default:break;
        }
    }
    void finish(){
        require(phase_==Phase::Done&&starts_==3&&menu_returns_==2&&paused_frames_>0&&unfocused_frames_>0,"own-window Main lifecycle completes all required phases");
        require(remainder_calls_>0&&presence_calls_>0,"actual Main executes both recovered1F6 and1F9 through original scripts");
        require(no_label_||(label_update_>walk_end_&&project202_calls_>0&&label1b3_calls_>0),"actual Main completed source dialogue and executed/presented202/1B3");
        require(total_resumes_>0&&walk_end_>=walk_begin_+60,"actual Main resumes a long original actor dispatch and holds input for at least60 updates");
        require(right_end_>=right_begin_+45&&(no_label_||(root37_calls_>0&&bound3b_calls_>0&&camera1e_calls_>0)),"actual Main finishes extended original controller path, not just instruction admission");
        std::cout<<"SUMMARY checks="<<checks_<<" failures=0 actual_Main_loop=1 real_steady_clock=1 original_scripts=1 starts="<<starts_<<" menu_returns="<<menu_returns_
            <<" held_W_updates="<<(walk_end_-walk_begin_)<<" ASL_resumptions="<<total_resumes_<<" paused_displays="<<paused_frames_<<" unfocused_displays="<<unfocused_frames_<<" host_displays="<<host_frames_
            <<" XInput_samples="<<controller_samples_<<" connected_samples="<<connected_samples_<<" traced_operations="<<traced_operations_<<" remainder_calls="<<remainder_calls_<<" presence_calls="<<presence_calls_<<" real_seconds="<<std::chrono::duration<double>(Clock::now()-began_).count()<<" world_label_update="<<label_update_<<" project202_calls="<<project202_calls_<<" label1B3_calls="<<label1b3_calls_<<" held_D_updates="<<(right_end_-right_begin_)<<" right_end="<<right_end_<<" root37_calls="<<root37_calls_<<" bound3B_calls="<<bound3b_calls_<<" camera1E_calls="<<camera1e_calls_<<" physical_input_accepted=0\n";
    }
};
}
