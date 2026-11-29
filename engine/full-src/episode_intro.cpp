#include "castle_episode.h"
#include <fstream>
#include <stdexcept>
#include <cstring>

namespace hp1native {
namespace {
ActorInstance& owned_actor(CastleEpisode& episode,std::int32_t id) {
    auto* value=find_native_actor(episode.registry,id);
    if(!value)throw std::runtime_error("Intro actor binding is absent");
    return *value;
}
}
bool prepare_castle_episode_intro(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        if(episode.intro_preparation!=IntroPreparation::Unprepared||episode.intro_state.ready||episode.intro_tail_state.ready)
            throw std::runtime_error("Live intro preparation cannot be reset");
        ActualCutsceneProgramSite program;
        const auto presence=discover_actual_cutscene_program(level,program,error);
        if(presence!=ActualCutsceneProgramPresence::Present&&presence!=ActualCutsceneProgramPresence::Absent)return false;
        CastleIntroCameraProfile camera_profile;
        CastleIntroFocusProfile focus_profile;
        CastleIntroCameraTailProfile tail_profile;
        auto preparation=presence==ActualCutsceneProgramPresence::Present?
            IntroPreparation::PresentProgramNoAdmittedStartupConsumer:IntroPreparation::AbsentProgram;
        if(episode.parent_continuation_present){
            if(presence!=ActualCutsceneProgramPresence::Present||!episode.trigger_profile.ready||
               episode.trigger_profile.first_spawn.entry.dpsx_offset!=program.entry.dpsx_offset)
                throw std::runtime_error("Admitted intro parent lacks own ActualCutScene request source");
            if(!prepare_castle_intro_camera(executable,level,camera_profile,error)||
               !prepare_castle_intro_focus(executable,level,focus_profile,error)||
               !prepare_castle_intro_camera_tail(executable,level,tail_profile,error))return false;
            preparation=IntroPreparation::FiniteStartupPrepared;
        }
        std::ifstream file(executable,std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=432128)throw std::runtime_error("Intro fresh level executable open/size");
        unsigned char header[32]{};file.seekg(0);file.read(reinterpret_cast<char*>(header),32);
        if(!file||std::memcmp(header,"PS-X EXE",8)||
           header[24]!=0||header[25]!=0||header[26]!=1||header[27]!=0||
           header[28]!=0||header[29]!=0x90||header[30]!=6||header[31]!=0)throw std::runtime_error("Intro fresh level executable header");
        const auto word=[&](std::uint32_t address) {
            unsigned char bytes[4]{};file.seekg(0x800+address-0x10000);
            file.read(reinterpret_cast<char*>(bytes),4);
            if(!file)throw std::runtime_error("Intro level producer source read");
            return std::uint32_t(bytes[0])|(std::uint32_t(bytes[1])<<8)|
                (std::uint32_t(bytes[2])<<16)|(std::uint32_t(bytes[3])<<24);
        };
        // Adopt the actual fresh level producers. OtherPlayer78A2C is NOT
        // C7's Player78A30 or B4's Root78A1C; actual null remains distinct.
        if(word(0x36D3C)!=0x3C010008u||word(0x36D40)!=0xAC208A2Cu||word(0x1935C)!=0x3C010008u||word(0x19360)!=0xAC2089ACu)
            throw std::runtime_error("Intro fresh level producer differs");
        // Independent fresh-level producers run regardless of admitted scene consumer.
        episode.actual_cutscene_program=std::move(program);
        episode.actual_cutscene_program_present=presence==ActualCutsceneProgramPresence::Present;
        episode.intro_preparation=preparation;
        episode.intro_profile=std::move(camera_profile);episode.intro_focus_profile=std::move(focus_profile);
        episode.intro_tail_profile=std::move(tail_profile);
        episode.other_player={true,-1,0,{}};
        episode.modal_lock_counter=0;episode.level_service_state_ready=true;
        error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool begin_castle_episode_intro(const TerrainCollision& terrain,
    hp1_native::gameplay::Globals& globals,std::uint64_t quantum,
    CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        if(episode.intro_preparation!=IntroPreparation::FiniteStartupPrepared||!episode.intro_profile.ready||
           !episode.initialized||!episode.level_context.ready||!episode.level_service_state_ready||
           episode.cutscene_actor_id<0||episode.intro_state.ready)
            throw std::runtime_error("Intro native prelude admission");
        auto& child=owned_actor(episode,episode.cutscene_actor_id);
        auto& camera=owned_actor(episode,episode.camera_bindings.camera_actor_id);
        TerrainVerticalContacts contacts;TerrainError terrain_error;
        const auto bias=(child.flags_9c&0x200000u)?child.collision.height/2:1024;
        if(query_terrain_vertical(terrain,{child.pose.position,child.flags_9c,bias},contacts,&terrain_error)!=TerrainStatus::Ok)
            throw std::runtime_error(std::string("Intro native floor query: ")+terrain_error.stage);
        auto floor=contacts.floor_below_probe;
        if(!floor.found&&!(child.flags_9c&0x40000u))floor=contacts.floor_above_probe;
        if(!floor.found)throw std::runtime_error("Intro controller floor unresolved");
        // Actual native query result supplies otherwise uninitialized coll+0.
        // This is an explicit first-query admission, not a complete42CC8 update.
        child.collision.floor_height=floor.height;child.collision.floor_height_known=true;
        IntroCameraPreludeContext context;
        context.globals_ready=episode.level_context.ready;context.globals=globals.values;
        context.controller_floor_known=child.collision.floor_height_known;
        context.controller_floor=child.collision.floor_height;
        context.modal_lock_counter=episode.modal_lock_counter;context.other_player=episode.other_player;
        if(plan_castle_intro_camera_prelude(episode.intro_profile,child,camera,
            episode.camera_bindings,context,episode.intro_plan,error)!=IntroCameraStatus::Ok)return false;
        const auto& plan=episode.intro_plan;
        IntroCameraPreludeApplied applied;
        const auto service=[&](unsigned index) {
            const auto& s=plan.services.at(index);ActorEventResult result;
            const ActorEventRequest request{s.opcode,s.target_actor_id,s.mask,static_cast<std::uint32_t>(s.message)};
            if(!enqueue_castle_episode_event(request,quantum,s.source_byte,episode,result,error))
                throw std::runtime_error(std::string("Intro original event enqueue: ")+error);
            applied.services.at(index)={s,result.applied};++applied.service_count;
        };
        const auto scalar=[&](std::uint16_t index) {
            bool found=false;
            for(unsigned i=0;i<plan.global_write_count;++i) {
                const auto& write=plan.global_writes.at(i);
                if(write.global_index!=index)continue;
                globals.values.at(index)=write.value;
                episode.intro_scalar_writes.push_back({static_cast<std::int32_t>(quantum),
                    static_cast<std::int32_t>(write.source_byte),index,write.value});found=true;break;
            }
            if(!found)throw std::runtime_error("Intro source scalar write is absent");
        };
        // Apply in recovered SOURCE order, not in the final-value plan's
        // array order. Queue leaves do not execute callbacks in this step.
        service(0); //1208 mask64,message44E000
        episode.categories.at(child.actor_id)={true,plan.controller_mask_a4}; //121C field1A
        episode.actor_property_dirty=true;
        child.pose.position[1]=child.collision.floor_height; //124C/1250 field2F->ownY
        episode.cutscene_counter_q12=plan.counter_q12;episode.counter_known=true; //126C field89
        scalar(39); //1270->1A8 count groups and restore current56
        scalar(13); //1278
        episode.modal_lock_counter=plan.modal_lock_counter; //1290 op118
        scalar(12); //12A8/12AC parameter10000 has20000 clear
        if(globals.values[12]==0)globals.values[6]=0; //12C0 conditional, before unconditional12F8
        scalar(59);scalar(63);globals.values[6]=0; //12E8/12F0/12F8
        service(1); //1328 filtered broadcastA59000
        child.waypoints.current=episode.intro_profile.first_waypoint;child.locals.at(7)=4096; //1330
        if(plan.service_count==3) {
            service(2);scalar(6); //1404->CFC/B8C conditionalC30/C38
        }
        scalar(38); //C40
        child.waypoints.current=plan.prepared_waypoint; //positive B8C->9C0
        scalar(18);scalar(19);scalar(20); //phase0 source6F0
        applied.child_actor_id=child.actor_id;applied.controller_floor=child.pose.position[1];
        applied.counter_q12=episode.cutscene_counter_q12;
        applied.controller_mask_a4=episode.categories.at(child.actor_id).mask;
        applied.actor_property_dirty=episode.actor_property_dirty;
        applied.modal_lock_counter=episode.modal_lock_counter;applied.globals=globals.values;
        if(begin_castle_intro_camera(episode.intro_profile,child,camera,episode.camera_bindings,
            plan,applied,episode.intro_state,error)!=IntroCameraStatus::Ok)return false;
        episode.intro_applied=applied;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool tick_castle_episode_intro(const TerrainCollision& terrain,
    hp1_native::gameplay::Globals& globals,std::uint64_t quantum,
    CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        if(episode.intro_preparation!=IntroPreparation::FiniteStartupPrepared)
            throw std::runtime_error("Actual intro child lacks admitted scene data/consumer");
        // This finite native schedule admits a D9 child on the next quantum.
        // It does not claim the complete original new-actor scheduling order.
        if(quantum<=episode.trigger_spawn_quantum)return true;
        if(!episode.intro_state.ready && !begin_castle_episode_intro(terrain,globals,quantum,episode,error))return false;
        const auto apply_tail=[&]() {
            auto& child=owned_actor(episode,episode.cutscene_actor_id);
            auto& camera=owned_actor(episode,episode.camera_bindings.camera_actor_id);
            if(episode.intro_tail_state.ready&&episode.intro_tail_state.stage==IntroTailStage::Done)return true;
            if(!episode.intro_tail_state.ready&&begin_castle_intro_camera_tail(episode.intro_tail_profile,
                episode.intro_state,child,camera,episode.camera_bindings,episode.intro_tail_state,error)!=IntroTailStatus::Ok)return false;
            // Explicit finite native scheduler: a yielded child is admitted on
            // the next 30 Hz quantum, including each separate source wait0.
            // This is not a port of the original whole actor scheduler.
            if(episode.intro_tail_yield_pending) {
                if(quantum<=episode.intro_tail_state.last_dispatch)return true;
                child.flags_9c&=~2u;episode.intro_tail_yield_pending=false;
            }
            IntroTailContext tail_context;
            tail_context.globals_observed=episode.level_context.ready;
            tail_context.counter_observed=episode.counter_known;
            // The admitted primary13A64 pass precedes this finite actor visit.
            // Native device mapping still exposes no source action buttons.
            tail_context.input_observed=episode.primary_action_input.observed&&
                episode.primary_action_input.quantum==quantum;
            tail_context.input_field65=static_cast<std::int32_t>(episode.primary_action_input.pressed);
            tail_context.scheduler_runnable=true;tail_context.dispatch=quantum;
            tail_context.globals=globals.values;tail_context.counter_q12=episode.cutscene_counter_q12;
            tail_context.controller_flags_9c=child.flags_9c;
            tail_context.modal_lock_counter=episode.modal_lock_counter;tail_context.other_player=episode.other_player;
            IntroTailPlan plan;
            if(plan_castle_intro_camera_tail(episode.intro_tail_profile,episode.intro_tail_state,
                episode.camera_bindings,tail_context,plan,error)!=IntroTailStatus::Ok)return false;
            for(unsigned n=0;n<plan.effect_count;++n) {
                const auto& effect=plan.effects[n];
                switch(effect.kind) {
                case IntroTailEffectKind::GlobalWrite:
                    globals.values.at(effect.index)=effect.value;
                    episode.intro_scalar_writes.push_back({static_cast<std::int32_t>(quantum),
                        static_cast<std::int32_t>(effect.source_byte),static_cast<std::int32_t>(effect.index),effect.value});break;
                case IntroTailEffectKind::CounterWrite:episode.cutscene_counter_q12=effect.value;break;
                case IntroTailEffectKind::WaypointWrite:child.waypoints.current=effect.value;break;
                case IntroTailEffectKind::BaseCameraPose: {
                    ActorInstancePose completed;
                    if(!finalize_castle_intro_focus(episode.intro_focus_profile,plan.base_camera,camera.pose,completed,error))return false;
                    camera.pose=completed;episode.source_camera_pose_active=true;
                    const auto& action=plan.base_camera;episode.last_intro_base_action=action;
                    episode.intro_camera_samples.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(action.sample),
                        static_cast<std::int32_t>(action.phase),completed.position[0],completed.position[1],completed.position[2],
                        completed.angles_q12[0],completed.angles_q12[1],completed.angles_q12[2],action.child_actor_id,action.camera_actor_id});break;
                }
                case IntroTailEffectKind::Enqueue: {
                    ActorEventResult result;
                    if(!enqueue_castle_episode_event(effect.event,quantum,effect.source_byte,episode,result,error))return false;
                    break;
                }
                case IntroTailEffectKind::OtherPlayerClear:episode.other_player={true,-1,0,{}};break;
                case IntroTailEffectKind::ModalLockWrite:episode.modal_lock_counter=static_cast<std::uint32_t>(effect.value);break;
                case IntroTailEffectKind::WaitZero:child.wait=0;break; // distinct next-quantum admission above
                case IntroTailEffectKind::ControllerFlagsWrite:
                    child.flags_9c=static_cast<std::uint32_t>(effect.value);episode.intro_tail_yield_pending=(child.flags_9c&2)!=0;break;
                }
                episode.intro_tail_effects.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(effect.source_byte),
                    static_cast<std::int32_t>(effect.kind),static_cast<std::int32_t>(effect.index),effect.value});
            }
            episode.intro_tail_state=plan.next_state;return true;
        };
        if(episode.intro_state.at_next_segment)return apply_tail();
        if(!episode.counter_known)throw std::runtime_error("Intro field89 source counter unresolved");
        auto& camera=owned_actor(episode,episode.camera_bindings.camera_actor_id);
        IntroCameraTickContext context;
        context.counter_q12=episode.cutscene_counter_q12;context.vertical_offset=globals.values[26];
        context.other_player=episode.other_player;
        IntroCameraPoseAction action;
        const auto status=tick_castle_intro_camera(episode.intro_profile,camera,episode.camera_bindings,
            context,episode.intro_state,action,error);
        episode.last_intro_base_action=action;
        if(status==IntroCameraStatus::NextSegmentBoundary)return apply_tail();
        if(status!=IntroCameraStatus::Ok||!action.pose_valid)return false;
        ActorInstancePose completed_pose;
        if(!finalize_castle_intro_focus(episode.intro_focus_profile,action,camera.pose,completed_pose,error))return false;
        camera.pose=completed_pose;
        for(unsigned i=0;i<3;++i) {
            std::uint32_t bits=static_cast<std::uint32_t>(action.position[i]);
            if(i==1)bits-=static_cast<std::uint32_t>(context.vertical_offset);
            std::int32_t raw=0;std::memcpy(&raw,&bits,4);globals.values[18+i]=raw;
        }
        episode.source_camera_pose_active=true;
        episode.intro_camera_samples.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(action.sample),
            static_cast<std::int32_t>(action.phase),completed_pose.position[0],completed_pose.position[1],completed_pose.position[2],
            completed_pose.angles_q12[0],completed_pose.angles_q12[1],completed_pose.angles_q12[2],
            action.child_actor_id,action.camera_actor_id});
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} //namespace hp1native
