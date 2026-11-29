#include "castle_episode.h"
#include "npc_bank_discovery.h"
#include "progression_seed.h"
#include "selector_target_scene.h"
#include "selector_target_near157.h"
#include "selector_target_terminal158.h"
#include <stdexcept>
#include <fstream>
#include <algorithm>

namespace hp1native {
namespace {
ActorInstance& actor(CastleEpisode& episode,std::int32_t id) {
    auto* found=find_native_actor(episode.registry,id);
    if(!found)throw std::runtime_error("Episode actor ID is not active");
    return *found;
}
void trigger_check(CutsceneTriggerStatus status,const CutsceneTriggerError& failure) {
    if(status!=CutsceneTriggerStatus::Ok)
        throw std::runtime_error(std::string("Original cutscene trigger admission: ")+failure.stage);
}
bool begin_parent_after_first_commit(std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(!episode.parent_continuation_present||!episode.trigger_state.initialized){
        error="CutSceneTrigger first-child continuation has no admitted owner";return false;
    }
    // Capture the whole current owned normal pool synchronously. These tokens
    // identify this native episode snapshot, not guest addresses or retail order.
    const CutsceneParentOwnerToken token{1,++episode.parent_snapshot_generation};
    NativeActorSelectorObservation snapshot;
    snapshot.complete_current_normal_pool=true;
    snapshot.normal_head=episode.registry.head_actor_id;snapshot.parent_actor_id=episode.trigger_state.actor_id;
    snapshot.parent_position=actor(episode,episode.trigger_state.actor_id).pose.position;
    snapshot.actors.reserve(episode.registry.actors.size());
    for(const auto& value:episode.registry.actors) {
        const auto& category=episode.categories.at(value.actor_id);
        snapshot.actors.push_back({value.actor_id,value.next_actor_id,value.flags_9c,
            category.known,value.stream_selector_fields_known,category.mask,
            value.selector_field_160,value.pose.position});
    }
    CutsceneParentSharedCounter counter{true,token.owner,episode.cutscene_counter_q12};
    const CutsceneParentDispatchObservation dispatch{token,token,quantum};
    const CutsceneParentFirstChildCommit commit{true,true,token,quantum};
    const auto status=begin_cutscene_parent_continuation(episode.parent_continuation_profile,
        episode.trigger_state,actor(episode,episode.trigger_state.actor_id),actor(episode,episode.cutscene_actor_id),
        commit,dispatch,snapshot,counter,episode.parent_continuation_state,
        episode.parent_continuation_result,error);
    if(status!=CutsceneParentContinuationStatus::YieldedZeroWait)return false;
    episode.cutscene_counter_q12=counter.value;episode.counter_known=true;
    episode.parent_counter_written=counter.value;
    // Routine98 exhausts the source DC cursor. First-child identity is held
    // separately by cutscene_actor_id and must not be substituted for current DC.
    episode.registry.last_child.at(episode.trigger_state.actor_id)=episode.parent_continuation_state.selector_cursor.value_or(-1);
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x350,0x40,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x35C,0x8A,episode.trigger_state.actor_id,-1});
    return true;
}
bool qualify_zero_wait_resume(const std::filesystem::path& path,std::string& error) {
    //36EC4 entry: clear yield2, decrement nonzero wait; wait0 dispatches unless
    // interpreter hold10. This service uses only the proven wait0 route.
    constexpr std::uint32_t words[]={0x27bdffe0,0xafb00010,0x00808021,0x2402fffd,
        0xafbf001c,0xafb20018,0xafb10014,0x8e04009c,0x960300ac,0x00821024,
        0x10600004,0xae02009c,0x2462ffff,0x0800dbe3,0xa60200ac,0x30820010,0x14400021};
    std::ifstream file(path,std::ios::binary);file.seekg(0x800+0x36ec4-0x10000);
    for(auto expected:words) {
        unsigned char b[4]{};
        if(!file.read(reinterpret_cast<char*>(b),4)||
            (std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24))!=expected) {
            error="Original zero-wait resume prefix differs";return false;
        }
    }
    return true;
}
ActorUpdateDecision current_actor_admission(CastleEpisode& episode,const ActorInstance& value) {
    const auto& category=episode.categories.at(value.actor_id);
    ActorUpdateObservation o;o.flags_9c=value.flags_9c;o.flags_a0=value.flags_a0;
    o.special=value.construction_pool==ActorInstance::ConstructionPool::Special;
    o.category_mask_known=episode.update_category_mask_ready;o.category_mask=episode.frame_update_category_mask;
    o.category_known=category.known;o.category=category.mask;
    if(!o.special&&(value.flags_a0&0x40000000u)) {
        const auto index=static_cast<std::size_t>(value.actor_id);
        const auto* references=index<episode.registry.normal_contexts.size()
            ?&episode.registry.normal_contexts[index]:nullptr;
        const auto* parent=references&&references->references_known
            ?find_native_actor(episode.registry,references->current_parent_d8):nullptr;
        o.parent_flags_known=parent!=nullptr;if(parent)o.parent_flags_a0=parent->flags_a0;
    }
    return evaluate_actor_update_gate(episode.update_gate_profile,o);
}
bool advance_parent_second_spawn(const CastleHubLevelRecords& level,std::uint64_t quantum,
    CastleEpisode& episode,std::string& error) {
    if(!episode.parent_continuation_present)return true;
    if(episode.parent_second_spawn_committed||
        episode.parent_continuation_state.phase==CutsceneParentContinuationPhase::Unstarted||
        quantum<=episode.parent_continuation_state.zero_wait_quantum)return true;
    auto& parent=actor(episode,episode.trigger_state.actor_id);
    const auto admission=current_actor_admission(episode,parent);
    if(admission.admission==ActorUpdateAdmission::SkipActor)return true;
    if(admission.admission!=ActorUpdateAdmission::UpdateActor||!episode.script_resume_prefix_qualified||
        parent.wait||(parent.flags_9c&0x10u)) {error="Parent zero-wait resume unavailable";return false;}
    parent.flags_a0=admission.flags_a0;parent.flags_9c&=~2u;
    const CutsceneParentOwnerToken token{1,++episode.parent_snapshot_generation};
    const CutsceneParentDispatchObservation dispatch{token,token,quantum};
    CutsceneParentTargetCommit commit;
    auto status=request_cutscene_parent_next_phase(episode.parent_continuation_profile,parent,
        episode.registry.actors,dispatch,commit,episode.parent_continuation_state,episode.parent_next_result,error);
    if(status==CutsceneParentContinuationStatus::TargetActionRequired) {
        const auto request=episode.parent_next_result.target;
        auto& target=actor(episode,request.target_actor_id);
        if(target.flags_a0!=request.flags_a0_before) {error="Parent target flags changed before clear";return false;}
        target.flags_a0=request.flags_a0_after;
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x36C,0x1C1,episode.trigger_state.actor_id,target.actor_id});
        ActorEventEnvironment environment;ActorEventResult queued;
        if(!build_castle_episode_event_environment(episode,environment,error))return false;
        if(enqueue_actor_event(episode.event_profile,{0x1E5,target.actor_id,0,request.raw_message},
            environment,queued,error)!=ActorEventStatus::Ok||!queued.applied||queued.enqueued_records!=1) {
            if(error.empty())error="Parent44D000 did not enqueue exactly one source inbox";
            return false;
        }
        episode.event_results.push_back(queued);
        episode.target_enqueue_sequence=++episode.event_enqueue_sequence;episode.target_enqueue_quantum=quantum;
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x37C,0x1E5,episode.trigger_state.actor_id,target.actor_id});
        commit={true,token,quantum,episode.target_enqueue_sequence,target.actor_id,request.raw_message};
        status=request_cutscene_parent_next_phase(episode.parent_continuation_profile,parent,
            episode.registry.actors,dispatch,commit,episode.parent_continuation_state,episode.parent_next_result,error);
    }
    if(status!=CutsceneParentContinuationStatus::SecondSpawnRequired)return false;
    const auto request=episode.parent_next_result.second_spawn;
    if(!spawn_native_actor(episode.registry,level,request.descriptor,request.parent,request.parameters.data(),
        request.parameters.size(),episode.parent_second_child_id,error))return false;
    episode.categories.at(episode.parent_second_child_id)={true,0};
    const auto& born=actor(episode,episode.parent_second_child_id);
    episode.parent_second_birth_links={born.previous_actor_id,born.next_actor_id,
        actor(episode,episode.trigger_state.actor_id).next_actor_id,actor(episode,born.next_actor_id).previous_actor_id};
    episode.parent_second_spawn_committed=true;episode.parent_second_spawn_quantum=quantum;
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x3B0,0xD9,episode.trigger_state.actor_id,episode.parent_second_child_id});
    // Reacquire both actors after vector growth; registration continues in the
    // actual second D9 quantum, before this newly created child is dispatched.
    CutsceneParentSecondChildCommit second;
    second.committed=second.child_not_dispatched=true;second.owner=token;
    second.quantum=quantum;second.request=request;
    second.current_dc=episode.registry.last_child.at(episode.trigger_state.actor_id);
    if(register_cutscene_parent_completion(episode.parent_completion_profile,
        episode.parent_continuation_state,actor(episode,episode.trigger_state.actor_id),actor(episode,episode.parent_second_child_id),
        second,dispatch,episode.parent_completion_state,episode.parent_completion_result,error)
        !=CutsceneParentCompletionStatus::Registered)return false;
    // The fresh parent path has no outstanding ASL call; routine98 already
    // returned before the first yield. Preserve typed stack provenance.
    episode.parent_completion_stack.source_observed=true;
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x3C8,0x0C,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x3D8,0x41,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
    // Explicit native fresh-child visit in this commit quantum. The full
    // retail scheduler is still separate; no child yield is inferred here.
    auto& child=actor(episode,episode.parent_second_child_id);
    const auto child_admission=current_actor_admission(episode,child);
    if(child_admission.admission!=ActorUpdateAdmission::UpdateActor) {
        error="Fresh stream-child update unavailable";return false;
    }
    child.flags_a0=child_admission.flags_a0;
    if(register_stream_child_startup(episode.stream_child_profile,actor(episode,episode.trigger_state.actor_id),child,
        second,dispatch,episode.stream_child_state,episode.stream_child_result,error)
        !=StreamChildStartupStatus::RegisteredNeedsCameraOrder)return false;
    episode.stream_child_stack.source_observed=true;
    for(const auto source:{0x414,0x420,0x42C,0x438})
        episode.events.push_back({static_cast<std::int32_t>(quantum),45,source,
            source==0x414?0xCF:0x0C,child.actor_id,child.actor_id});
    const CutsceneParentOwnerToken order_token{1,++episode.parent_snapshot_generation};
    const CutsceneParentDispatchObservation order_dispatch{order_token,order_token,quantum};
    StreamChildOrderObservation order;
    order.normal_pool_complete=order.update_admitted=true;
    order.camera_binding_observed=episode.camera_bindings.camera_write.sequence!=0&&
        episode.camera_bindings.camera_write.actor_id==episode.camera_bindings.camera_actor_id;
    order.written_owner=order_token;order.bindings=episode.camera_bindings;
    auto order_status=advance_stream_child_order(episode.stream_child_order_profile,
        episode.stream_child_state,order_dispatch,order,episode.registry,
        episode.stream_child_order_state,episode.stream_child_camera_order_result,error);
    if(order_status!=StreamChildOrderStatus::CameraOrdered)return false;
    episode.stream_child_camera_links={child.previous_actor_id,child.next_actor_id,
        actor(episode,episode.camera_bindings.camera_actor_id).next_actor_id};
    episode.events.push_back({static_cast<std::int32_t>(quantum),45,0x444,0x171,child.actor_id,episode.camera_bindings.camera_actor_id});
    order_status=advance_stream_child_order(episode.stream_child_order_profile,
        episode.stream_child_state,order_dispatch,order,episode.registry,
        episode.stream_child_order_state,episode.stream_child_tail_order_result,error);
    if(order_status!=StreamChildOrderStatus::TailOrdered)return false;
    episode.events.push_back({static_cast<std::int32_t>(quantum),45,0x448,0x1E7,child.actor_id,child.actor_id});
    // Actual fresh normal constructor has no prior audio operation. Establish
    // its B8/BC stores; leave AF unknown until the real acquire producer runs.
    if(!initialize_source_actor_audio_context(episode.source_audio_query_profile,child,
        order_token.owner,order_token.generation,episode.stream_child_audio_context,error))return false;
    StreamChildAudioEntryObservation audio_observation;
    audio_observation.update_admitted=true;
    audio_observation.camera_binding_observed=audio_observation.camera_pose_observed=true;
    audio_observation.owner=order_token;audio_observation.bindings=episode.camera_bindings;
    audio_observation.frame_clock=episode.source_actor_frame_clock;
    StreamChildAudioEntryPlan audio_plan;SourceAudioQueryObservation absent_domain;
    if(!plan_stream_child_first_audio_entry(episode.stream_child_audio_entry_profile,quantum,
        child,actor(episode,episode.camera_bindings.camera_actor_id),episode.stream_child_state,
        episode.stream_child_order_state,episode.stream_child_stack,episode.stream_child_audio_context,
        absent_domain,audio_observation,audio_plan,error))return false;
    // Fresh BCNULL makes the genuine121 result−1; real99 is still required.
    if(!audio_plan.acquire_required||audio_plan.yielded||audio_plan.source_byte!=0x2c0) {
        error="Fresh original stream actor unexpectedly has an existing source voice";return false;
    }
    const auto& current_camera=actor(episode,episode.camera_bindings.camera_actor_id);
    SourceAudioListener listener;
    SourceAudioRequestScalars scalars;
    // Native provider preflight observes literal240D4 from the current bound
    // camera here. Full original world audio update scheduling is unported.
    if(!update_source_audio_listener(episode.source_audio_spatial_profile,&current_camera,
            order_token.owner,order_token.generation,quantum,listener,error)
       ||!source_audio_raw32_request_scalars(episode.source_audio_spatial_profile,audio_plan.child,
            listener,order_token.owner,order_token.generation,quantum,scalars,error))return false;
    episode.events.reserve(episode.events.size()+4);
    child=std::move(audio_plan.child);episode.stream_child_stack=audio_plan.stack;
    episode.stream_child_first_query=audio_plan.query;
    episode.stream_child_audio_entry_executed=true;
    episode.stream_child_audio_cursor_byte=audio_plan.source_byte;
    episode.stream_child_audio_entry_quantum=quantum;
    episode.stream_child_audio_pending_raw_operand=audio_plan.pending_raw_operand;
    episode.stream_child_audio_listener=listener;
    episode.stream_child_audio_request_scalars=scalars;
    episode.stream_child_audio_camera_pose=current_camera.pose;
    episode.stream_child_audio_preflight_observed=true;
    for(const auto step:{std::array<std::int32_t,2>{{0x494,0x71}},{{0x498,0x11}},{{0x1d0,0x1ab}},{{0x2ac,0x121}}})
        episode.events.push_back({static_cast<std::int32_t>(quantum),45,step[0],step[1],child.actor_id,-1});
    if(episode.audio_provider) {
        // Native NewGame replaces the frontend mode chain with gameplay3.
        if(!episode.audio_provider->acquire_fresh_raw32(episode.stream_child_audio_context,
            scalars,3,episode.source_audio_queue_profile,episode.source_audio_command_queue,
            episode.stream_child_audio_acquire,error))return false;
        NativeAudioSnapshot backend;
        if(episode.stream_child_audio_acquire.raw_index==0
           &&!episode.audio_provider->backend_snapshot(episode.stream_child_audio_acquire,backend)) {
            error="Actual source99 native voice lost reciprocal ownership";return false;
        }
        SourceAudioQueryObservation owned_domain;
        if(!episode.audio_provider->query_observation(episode.stream_child_audio_context,owned_domain,error)
           ||!query_source_audio_raw32(episode.source_audio_query_profile,episode.stream_child_audio_context,
               32,owned_domain,episode.stream_child_after_acquire_query,error))return false;
        StreamChildAudioEntryPlan yielded;
        if(!finish_stream_child_audio_acquire(episode.stream_child_audio_entry_profile,quantum,
            child,episode.stream_child_stack,episode.stream_child_audio_context,
            episode.stream_child_audio_acquire,episode.stream_child_audio_cursor_byte,yielded,error))return false;
        child=std::move(yielded.child);episode.stream_child_stack=yielded.stack;
        episode.stream_child_audio_cursor_byte=yielded.source_byte;
        episode.stream_child_first_audio_yielded=yielded.yielded;
        episode.stream_child_audio_pending_raw_operand=0;
        episode.events.push_back({static_cast<std::int32_t>(quantum),45,0x2c0,0x99,child.actor_id,
            episode.stream_child_audio_acquire.raw_index});
        episode.events.push_back({static_cast<std::int32_t>(quantum),45,0x2c4,0x0c,child.actor_id,
            episode.stream_child_audio_acquire.raw_index});
        episode.events.push_back({static_cast<std::int32_t>(quantum),45,0x2ec,0x2b,child.actor_id,child.actor_id});
    }
    // A real first suspension now exists when the provider is connected.
    // Callback408/continuation298 and key-on still require their own admission.
    episode.stream_child_audio_boundary=true;
    return true;
}
bool advance_stream_child_deletion(std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(episode.stream_child_retired||!episode.stream_child_partial_stop
       ||quantum<=episode.stream_child_partial_stop_snapshot.quantum)return true;
    auto& registry=episode.registry;
    auto& child=actor(episode,episode.parent_second_child_id);
    if(current_actor_admission(episode,child).admission!=ActorUpdateAdmission::DeleteActor) {
        error="Child3515C lacks actual flagged update admission";return false;
    }
    NormalDeletionDomain domain;
    if(!snapshot_native_normal_deletion_domain(registry,child.actor_id,domain,error))return false;
    const auto slot=static_cast<std::size_t>(child.actor_id);
    const auto& allocation=registry.normal_contexts.at(slot);
    if(!allocation.allocated||allocation.payload_words!=48||!allocation.allocation_identity
       ||registry.storage_used_words<51||!registry.native_empty_auxiliary_policy) {
        error="Child3515C native storage/auxiliary ownership unavailable";return false;
    }
    ChildDeletionObservation observation;
    observation.current={1,std::max({episode.stream_child_deletion_generation,
        episode.parent_snapshot_generation,episode.audio_tail_generation,
        episode.stream_child_partial_stop_snapshot.generation})+1,quantum};
    observation.domain_current=observation.audio_current=observation.aux_current=observation.current;
    observation.partial_stop_snapshot=episode.stream_child_partial_stop_snapshot;
    observation.partial_stop_quantum=observation.partial_stop_snapshot.quantum;
    observation.request_identity=episode.stream_child_deletion_visits+1;
    observation.actual_flagged_visit=observation.partial_stop_owned=true;
    observation.normal_free_head_owned=observation.active_count_owned=true;
    observation.normal_free_head=registry.normal_free_head;
    observation.normal_active_count=static_cast<std::uint32_t>(registry.actors.size());
    observation.animation_null_owned=allocation.constructor_null144_owned;
    // Explicitly empty native attachment owner domain; no source NULL claim.
    observation.aux_current_owned=registry.native_empty_auxiliary_policy;
    observation.before_source_byte=episode.stream_child_audio_cursor_byte;
    observation.cells=episode.stream_child_stack_cells;
    observation.cells_known_mask=episode.stream_child_stack_cells_known;
    // Deletion does not establish a new callback-completion receipt.
    observation.callback_status_known=false;observation.callback_active=false;
    ChildStorageObservation storage;
    storage.kind=ChildStorageObservation::Kind::NativeOwnedPolicy;
    storage.current=observation.current;storage.allocated_owned=allocation.allocated;
    storage.lifetime_generation=allocation.lifetime;
    storage.allocation_identity=allocation.allocation_identity;storage.storage_words=allocation.payload_words;
    // Every possible root allocation precedes provider publication. The pure
    // planner cannot add actors/references outside this complete captured domain.
    registry.retired_actors.reserve(registry.normal_contexts.size());
    episode.stream_child_deletion_rows.reserve(episode.stream_child_deletion_rows.size()+1);
    episode.stream_child_reference_clears.reserve(episode.stream_child_reference_clears.size()+3*domain.nodes.size());
    std::vector<std::array<std::int32_t,6>> initial_references;
    if(!episode.stream_child_deletion_visits) {
        initial_references.reserve(domain.nodes.size());
        for(const auto& node:domain.nodes)initial_references.push_back({node.id,node.parent_d8,
            node.last_child_dc,node.field_e0,static_cast<std::int32_t>(node.flags_9c),static_cast<std::int32_t>(node.flags_a0)});
    }
    ChildDeletionPlan plan;
    if(!episode.audio_provider->delete_stream_child(episode.stream_child_deletion_profile,
        child,episode.stream_child_audio_context,episode.stream_child_stack,domain,storage,
        episode.audio_tail_scratch,observation,episode.source_audio_command_queue,plan,error))return false;
    const auto before_b8=episode.stream_child_audio_context.mask_b8;
    if(!episode.stream_child_deletion_visits)episode.stream_child_deletion_initial_references=std::move(initial_references);
    std::uint64_t queued=0,dropped=0;
    for(const auto& attempt:plan.attempts)if(attempt.result.queued)++queued;else ++dropped;
    for(const auto& clear:plan.effects.reference_clears)
        episode.stream_child_reference_clears.push_back({clear.owner,static_cast<std::int32_t>(clear.field),clear.expected_target});
    // Publication is main-thread, allocation-free after provider acceptance.
    // Current reference clears never modify immutable parent_actor_id metadata.
    for(const auto& node:plan.domain.nodes) {
        auto* live=find_native_actor(registry,node.id);
        live->previous_actor_id=node.previous;live->next_actor_id=node.next;
        live->flags_9c=node.flags_9c;live->flags_a0=node.flags_a0;
        auto& refs=registry.normal_contexts[static_cast<std::size_t>(node.id)];
        refs.current_parent_d8=node.parent_d8;refs.current_e0=node.field_e0;
        registry.last_child[static_cast<std::size_t>(node.id)]=node.last_child_dc;
    }
    episode.stream_child_audio_context=plan.audio;registry.audio_contexts[slot]=plan.audio;
    episode.audio_tail_scratch=plan.scratch;
    registry.normal_global_7ba68=plan.domain.global_7ba68;
    registry.normal_global_78a2c=plan.domain.global_78a2c;
    registry.head_actor_id=plan.domain.normal_head;
    if(plan.retired) {
        registry.retired_actors.push_back(std::move(plan.tombstone));
        registry.actors.erase(std::find_if(registry.actors.begin(),registry.actors.end(),
            [&](const auto& value){return value.actor_id==episode.parent_second_child_id;}));
        registry.normal_contexts[slot].allocated=false;
        registry.normal_free_head=plan.normal_free_head;
        // Native accounting included a three-word header; source payload
        // release remains48 in its plan. No guest heap/coalescing is emulated.
        registry.storage_used_words-=51;
        episode.stream_child_retired=true;episode.stream_child_retirement_quantum=quantum;
    }else child=std::move(plan.tombstone);
    ++episode.stream_child_deletion_visits;
    episode.stream_child_deletion_generation=observation.current.generation;
    episode.stream_child_deletion_rows.push_back({static_cast<std::int64_t>(quantum),
        static_cast<std::int64_t>(observation.current.generation),before_b8,plan.deferred?1:0,plan.retired?1:0,
        static_cast<std::int64_t>(plan.effects.reference_clears.size()),static_cast<std::int64_t>(plan.attempts.size()),
        static_cast<std::int64_t>(queued),static_cast<std::int64_t>(dropped),
        static_cast<std::int64_t>(registry.actors.size()),registry.normal_free_head,plan.retired?51:0});
    error.clear();return true;
}
bool advance_stream_child_audio_resume(hp1_native::gameplay::Globals& globals,
    std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(!episode.stream_child_first_audio_yielded||!episode.audio_provider
       ||episode.stream_child_audio_acquire.raw_index!=0
       ||quantum<=episode.stream_child_audio_entry_quantum)return true;
    if(episode.stream_child_partial_stop)return advance_stream_child_deletion(quantum,episode,error);
    auto& child=actor(episode,episode.parent_second_child_id);
    // Only the source-qualified single parent stop event is currently admitted.
    if(child.triggers.at(0)[3]||child.triggers.at(2)[3]||child.triggers.at(1)[3]>1) {
        episode.stream_child_pending_callback_boundary=true;
        episode.stream_child_audio_boundary=true;return true;
    }
    const auto admission=current_actor_admission(episode,child);
    if(admission.admission==ActorUpdateAdmission::SkipActor)return true;
    if(admission.admission!=ActorUpdateAdmission::UpdateActor) {
        error="Stream ordinary resume update unavailable";return false;
    }
    const bool later_callback=child.triggers.at(1)[3]==1;
    const bool phase=later_callback||child.locals.at(5)==12288;
    const bool helper=phase||episode.stream_child_audio_cursor_byte==0x298||child.locals.at(5)==8192;
    SourceAudioQueryObservation audio;
    StreamChildResumeObservations observation;
    const CutsceneParentOwnerToken token{1,++episode.parent_snapshot_generation};
    observation.owner=observation.current_snapshot=observation.camera_pose_snapshot=token;
    observation.quantum=observation.snapshot_quantum=observation.camera_pose_quantum=quantum;
    observation.update_admitted=observation.camera_binding_owned=observation.camera_pose_owned=true;
    observation.prior_yield_quantum=episode.stream_child_resume_visits?
        episode.stream_child_resume_quantum:episode.stream_child_audio_entry_quantum;
    observation.before_source_byte=episode.stream_child_audio_cursor_byte;
    if(helper) {
        const auto& raw=episode.harry_primary_raw;
        // Qualified original level reset plus the currently admitted finite
        // Harry paths. BBC returns at its surface!=10 gate before shared6F/G55.
        // Unknown/special surface or another G55 state requires further source
        // writer recovery, rather than treating storage zero as provenance.
        observation.global55_owned=episode.level_context.ready;
        observation.current_global55=globals.values.at(55);
        observation.global55_provenance_owned=episode.level_context.ready&&raw.actor_id==13
            &&(raw.known_bytes&(std::uint64_t{1}<<4))&&(raw.bytes[4]&15u)!=10
            &&observation.current_global55==0;
        if(!observation.global55_provenance_owned) {
            episode.stream_child_audio_boundary=true;return true;
        }
        if(!episode.audio_provider->query_observation(episode.stream_child_audio_context,audio,error))return false;
        observation.audio_lifetime_owned=observation.audio_query_current_owned=true;
        observation.actor_audio_lifetime={episode.stream_child_audio_context.owner,episode.stream_child_audio_context.generation};
        observation.actor_audio_group_binding=episode.stream_child_audio_context.group;
        observation.audio_query_quantum=quantum;observation.frame=episode.source_actor_frame_clock;
    }
    auto input=child;input.flags_a0=admission.flags_a0;
    if(observation.before_source_byte==0x298)input.flags_9c&=~2u;
    if(phase) {
        StreamChildPhaseObservations phase_observation;
        static_cast<StreamChildResumeObservations&>(phase_observation)=observation;
        phase_observation.prior_yield_observed=episode.stream_child_resume_last.yielded;
        phase_observation.prior_yield_source_byte=episode.stream_child_resume_last.original_yield_byte;
        phase_observation.mixed_cells_observed=true;
        phase_observation.mixed_known_mask=episode.stream_child_stack_cells_known;
        phase_observation.current_cells=episode.stream_child_stack_cells;
        StreamChildPhasePlan callback;
        auto input_stack=episode.stream_child_stack;
        if(later_callback) {
            const auto& commit=episode.parent_stop_commit;
            CutsceneParentCompletionQueueObservation queue;
            queue.pending_source_observed=queue.update_admitted=queue.suspended_source_observed=true;
            queue.parent_yield_observed=phase_observation.prior_yield_observed;
            queue.parent_yield_quantum=observation.prior_yield_quantum;
            queue.observed_pending_count=input.triggers.at(1)[3];queue.slot=1;queue.type=8;
            queue.raw_message=commit.raw_message;queue.recipient_actor_id=commit.target_actor_id;
            queue.suspended_source={45,0x49C/4,0x8E24C+0x49C};
            queue.enqueue_sequence=commit.operation_sequence;queue.enqueue_owner=commit.owner;
            queue.enqueue_receipt=commit.receipt;
            if(commit.quantum>quantum){error="Future stream parent stop receipt";return false;}
            if(!plan_stream_child_later408(episode.stream_child_phase_profile,input,input_stack,
                episode.stream_child_state,queue,phase_observation,callback,error))return false;
            input=callback.child;input_stack=callback.stack;
            phase_observation.callback_phase_returned=true;
            phase_observation.mixed_known_mask|=callback.stack_written_mask;
            for(unsigned i=0;i<3;++i)phase_observation.current_cells[i]=callback.written_stack_cells[i];
            phase_observation.current_cells[3]=callback.written_stack_cell3;
        }
        StreamChildPhasePlan phase_plan;
        if(!plan_stream_child_phase12288(episode.stream_child_phase_profile,input,
            actor(episode,episode.camera_bindings.camera_actor_id),input_stack,
            episode.stream_child_audio_context,audio,phase_observation,phase_plan,error))return false;
        episode.stream_child_phase_rows.reserve(episode.stream_child_phase_rows.size()+1);
        // Both pure plans are qualified before publishing ordered source effects.
        // Source queue exhaustion remains a successful silent drop.
        for(unsigned i=0;i<phase_plan.request_count;++i) {
            if(phase_plan.request_order[i]==StreamChildPhasePlan::RequestKind::Stop98) {
                if(!episode.audio_provider->request_stop_index0(episode.stream_child_audio_context,
                    phase_plan.stop98->raw_index,episode.source_audio_queue_profile,
                    episode.source_audio_command_queue,episode.stream_child_stop_receipt,error))return false;
            } else if(!episode.audio_provider->request_volume_index0(episode.stream_child_audio_context,
                phase_plan.e1->raw_index,static_cast<std::uint32_t>(phase_plan.e1->volume_q12),
                episode.source_audio_queue_profile,episode.source_audio_command_queue,
                episode.stream_child_e1_receipt,error))return false;
        }
        if(later_callback) {
            episode.stream_child_state=callback.startup;
            episode.stream_child_later_callback_executed=true;
            episode.stream_child_callback_quantum=quantum;
        }
        child=std::move(phase_plan.child);episode.stream_child_stack=phase_plan.stack;
        // The callback's fourth write is real even where the following body
        // leaves that expression cell unchanged.
        episode.stream_child_stack_cells=phase_observation.current_cells;
        episode.stream_child_stack_cells_known=phase_observation.mixed_known_mask;
        for(unsigned i=0;i<3;++i)if(phase_plan.stack_written_mask&(1u<<i))
            episode.stream_child_stack_cells[i]=phase_plan.written_stack_cells[i];
        episode.stream_child_stack_cells_known|=phase_plan.stack_written_mask;
        episode.stream_child_audio_cursor_byte=phase_plan.source_byte;
        episode.stream_child_query_calls+=phase_plan.query_calls;
        if(phase_plan.frame_read)++episode.stream_child_absent_frame_reads;
        episode.stream_child_phase_rows.push_back({static_cast<std::int64_t>(quantum),
            later_callback?1:0,phase_plan.source_byte,child.locals.at(5),phase_plan.query.raw_index,
            phase_plan.query_calls,phase_plan.e1?phase_plan.e1->volume_q12:-1,
            phase_plan.request_count,phase_plan.partial_stop?1:0,
            static_cast<std::int64_t>(phase_plan.stack.depth),
            phase_plan.stack.depth?static_cast<std::int64_t>(phase_plan.stack.frames[0].word_offset*4):0});
        ++episode.stream_child_phase_visits;
        episode.stream_child_partial_stop=phase_plan.partial_stop;
        if(phase_plan.partial_stop)episode.stream_child_partial_stop_snapshot={token.owner,token.generation,quantum};
        episode.stream_child_pending_callback_boundary=false;
        episode.stream_child_audio_boundary=phase_plan.pending_cleanup;
        if(phase_plan.yielded)episode.stream_child_resume_quantum=quantum;
        episode.stream_child_resume_last=std::move(phase_plan);
        return true;
    }
    StreamChildResumePlan plan;
    if(!plan_stream_child_resume(episode.stream_child_resume_profile,input,
        actor(episode,episode.camera_bindings.camera_actor_id),episode.stream_child_stack,
        episode.stream_child_audio_context,audio,observation,plan,error))return false;
    if(plan.stop98){error="Stream stop request requires qualified native stop consumer";return false;}
    // Preallocate companion receipts before the source command side effect;
    // publication below moves prepared owned state, without guest pointers.
    episode.stream_child_resume_rows.reserve(episode.stream_child_resume_rows.size()+1);
    StreamChildResumePlan first;
    if(!episode.stream_child_resume_visits)first=plan;
    SourceAudioVolumeRequestReceipt volume;
    if(plan.e1&&!episode.audio_provider->request_volume_index0(episode.stream_child_audio_context,
        plan.e1->raw_index,static_cast<std::uint32_t>(plan.e1->volume_q12),
        episode.source_audio_queue_profile,episode.source_audio_command_queue,volume,error))return false;
    if(plan.e1)episode.stream_child_e1_receipt=volume;
    child=std::move(plan.child);episode.stream_child_stack=plan.stack;
    for(unsigned i=0;i<3;++i)if(plan.stack_written_mask&(1u<<i))
        episode.stream_child_stack_cells[i]=plan.written_stack_cells[i];
    episode.stream_child_stack_cells_known|=plan.stack_written_mask;
    episode.stream_child_audio_cursor_byte=plan.source_byte;
    episode.stream_child_resume_quantum=quantum;
    episode.stream_child_query_calls+=plan.query_calls;
    if(plan.frame_read)++episode.stream_child_absent_frame_reads;
    if(!episode.stream_child_resume_visits)episode.stream_child_resume_first=std::move(first);
    ++episode.stream_child_resume_visits;
    episode.stream_child_resume_rows.push_back({static_cast<std::int64_t>(quantum),
        observation.before_source_byte,plan.source_byte,child.locals.at(5),
        plan.query_performed?plan.query.raw_index:-2,plan.query_calls,
        plan.e1?plan.e1->volume_q12:-1,plan.frame_read?1:0,static_cast<std::int64_t>(plan.stack.depth)});
    episode.stream_child_resume_last=std::move(plan);
    episode.stream_child_audio_boundary=false;return true;
}
bool advance_parent_wait_stop(std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(!episode.parent_continuation_present)return true;
    if(!episode.parent_completion_state.registered||episode.parent_wait_stop_state.stopped)return true;
    auto& parent=actor(episode,episode.trigger_state.actor_id);
    const auto admission=current_actor_admission(episode,parent);
    if(admission.admission==ActorUpdateAdmission::SkipActor)return true;
    if(admission.admission!=ActorUpdateAdmission::UpdateActor||parent.wait||(parent.flags_9c&0x54u)) {
        error="Registered parent dispatch unavailable";return false;
    }
    parent.flags_a0=admission.flags_a0;
    const CutsceneParentOwnerToken token{1,++episode.parent_snapshot_generation};
    const CutsceneParentDispatchObservation dispatch{token,token,quantum};
    if(parent.triggers.at(0)[3]) {
        auto observation=episode.parent_completion_queue;
        observation.update_admitted=true;observation.pending_source_observed=true;
        observation.observed_pending_count=parent.triggers.at(0)[3];
        observation.suspended_source_observed=episode.parent_wait_stop_state.initialized;
        observation.parent_yield_observed=episode.parent_wait_stop_state.yielded;
        observation.parent_yield_quantum=episode.parent_wait_stop_state.last_quantum;
        // Resolve suspended main3DC from the actual registered callback120
        // within the guarded same-script source profile.
        observation.suspended_source={13,episode.parent_wait_stop_state.source_word,
            parent.triggers.at(0)[2]+0x3DC-0x120};
        if(dispatch_cutscene_parent_completion(episode.parent_completion_profile,parent,dispatch,
            observation,episode.parent_completion_stack,episode.parent_completion_state,
            episode.parent_completion_result,error)!=CutsceneParentCompletionStatus::CallbackReturned)return false;
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x124,0x41,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x128,0xB2,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
    }
    parent.flags_9c&=~2u; // Qualified wait0 interpreter resume, after pending service.
    CutsceneParentWaitStopObservation observation;
    observation.current_actors_observed=observation.update_admitted=true;
    observation.camera_binding_observed=episode.camera_bindings.camera_actor_id>=0;
    observation.camera_rotation_padding_observed=observation.camera_position_padding_observed=true;
    observation.bindings=episode.camera_bindings;observation.current_dc_observed=true;
    const auto dc=episode.registry.last_child.at(episode.trigger_state.actor_id);
    if(dc>=0)observation.current_dc=dc;
    auto status=advance_cutscene_parent_wait_stop(episode.parent_wait_stop_profile,
        episode.parent_completion_state,dispatch,observation,episode.registry.actors,parent,
        episode.parent_stop_commit,episode.parent_wait_stop_state,episode.parent_wait_stop_result,error);
    if(status==CutsceneParentWaitStopStatus::Yielded) {
        ++episode.parent_pose_copies;
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x3E4,0x1AB,episode.trigger_state.actor_id,episode.camera_bindings.camera_actor_id});
        episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x3E8,0x2B,episode.trigger_state.actor_id,-1});
        return true;
    }
    if(status!=CutsceneParentWaitStopStatus::EventRequested)return false;
    const auto request=episode.parent_wait_stop_result.event;
    ActorEventEnvironment environment;ActorEventResult receipt;
    if(!build_castle_episode_event_environment(episode,environment,error)||
        enqueue_actor_event(episode.event_profile,request,environment,receipt,error)!=ActorEventStatus::Ok||!receipt.applied)return false;
    episode.event_results.push_back(receipt);
    episode.parent_stop_commit={token,quantum,++episode.event_enqueue_sequence,
        request.target_actor_id,request.message,receipt};
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x418,0x1E5,episode.trigger_state.actor_id,request.target_actor_id});
    status=advance_cutscene_parent_wait_stop(episode.parent_wait_stop_profile,
        episode.parent_completion_state,dispatch,observation,episode.registry.actors,parent,
        episode.parent_stop_commit,episode.parent_wait_stop_state,episode.parent_wait_stop_result,error);
    if(status!=CutsceneParentWaitStopStatus::Stopped)return false;
    episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x41C,0xB3,episode.trigger_state.actor_id,episode.trigger_state.actor_id});
    return true;
}
bool dispatch_selected_target_first_message(const CastleHubLevelRecords& level,
    hp1_native::gameplay::Globals& globals,const TerrainCollision& terrain,std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(!episode.target_enqueue_sequence||quantum<=episode.target_enqueue_quantum)return true;
    // A refused source route is a persistent finite-execution boundary. Do not
    // later jump over it merely because the shared counter becomes supported.
    if(episode.selector_target_continuation_boundary)return true;
    if(!episode.selector_target_message_state.callback_active&&
        episode.selector_target_message_state.consumed_enqueue_sequence==episode.target_enqueue_sequence&&
        !episode.selector_target_scene0_exit_executed)return true;
    auto& target=actor(episode,63);const auto admission=current_actor_admission(episode,target);
    if(admission.admission==ActorUpdateAdmission::SkipActor)return true;
    if(admission.admission!=ActorUpdateAdmission::UpdateActor){error="Actor63 queued update unavailable";return false;}
    SelectorTargetMessageObservations o;
    o.pending_source_observed=true;o.observed_pending_count=target.triggers.at(0)[3];
    o.enqueue_sequence=episode.target_enqueue_sequence;
    o.backup_known=episode.selector_target_continuation_state.registered;
    o.waypoint_links_known=target.normal_defaults_initialized;
    o.shared137_known=episode.counter_known;o.shared137=static_cast<std::uint32_t>(episode.cutscene_counter_q12);
    o.global148_known=episode.level_context.ready;o.global148=static_cast<std::uint32_t>(globals.values.at(148));
    target.flags_a0=admission.flags_a0;
    if(episode.selector_target_counter8192_committed) {
        const auto& root=actor(episode,episode.camera_bindings.root_actor_id);
        const NpcFloorDomainOwnerToken token{1,++episode.parent_snapshot_generation};
        auto commit=[&](const ActorInstance& next,const SelectorTargetStartupState& prefix,
            const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack) {
            target=next;episode.selector_target_state=prefix;episode.selector_target_message_state=message;
            episode.selector_target_return_stack=stack;
        };
        if(episode.selector_target_state.source_byte==0x324) {
            // Source324 waits on real68 and actual current28 resource identity.
            // Clock completion alone is insufficient: the idle body replaces it.
            if(episode.harry_animation68_receipt.pending||globals.values[68]||root.animation_index==28){
                target.flags_9c=(target.flags_9c&~0x04000002u)|2u;
                episode.selector_target_message_state.last_quantum=quantum;
                episode.selector_target_message_state.yielded=true;
                episode.events.push_back({std::int32_t(quantum),26,0x34C,0x2B,63,-1});return true;
            }
            if(root.animation_index<0||std::size_t(root.animation_index)>=level.animations.size()){
                error="Actual root resource unavailable after command68";return false;}
            SelectorTargetPost324Domain domain;domain.complete=true;domain.snapshot_token=domain.current_owner_token=token;
            domain.normal_head=episode.registry.head_actor_id;
            for(const auto& current:episode.registry.actors){
                SelectorTargetPost324Node member;member.id=current.actor_id;member.previous=current.previous_actor_id;
                member.next=current.next_actor_id;member.normal_member_observed=member.flags_observed=member.pose_observed=true;
                const auto& category=episode.categories.at(current.actor_id);member.category_observed=category.known;
                member.category_a4=category.mask;member.flags_9c=current.flags_9c;member.position=current.pose.position;
                member.inbox_observed=current.normal_defaults_initialized;member.trigger_count_raw=current.trigger_count_raw;
                member.triggers=current.triggers;domain.actors.push_back(std::move(member));
            }
            SelectorTargetPost324Observations observed;observed.owner_token=token;observed.quantum=quantum;
            observed.request_identity=quantum+1;observed.command68_ack_sequence=episode.harry_animation_command_state.last_command_sequence;
            observed.command68_cleared_observed=true;observed.root_resource_observed=true;observed.root_actor_id=root.actor_id;
            observed.root_current_resource={ActorResourceReference::Kind::Animation,std::uint32_t(root.animation_index),
                level.animations[root.animation_index].entire.offset};
            observed.current_dc_observed=true;observed.current_dc=episode.registry.last_child.at(63);
            observed.global12_observed=episode.level_context.ready;observed.global12=std::uint32_t(globals.values[12]);
            SelectorTargetPost324EventPlan plan;SelectorTargetPost324Result result;
            auto state=episode.selector_target_post324_state;
            const auto status=plan_selector_target_post324(episode.selector_target_post324_profile,level,true,target,
                episode.selector_target_state,episode.selector_target_message_state,episode.selector_target_return_stack,
                observed,domain,state,plan,result,error);
            if(status==SelectorTargetPost324Status::EventPlanned){
                // Preserve a genuine provider boundary before any event/lock
                // effects until the real enqueue transaction is connected.
                episode.selector_target_continuation_boundary=true;episode.selector_target_boundary_quantum=quantum;
                error.clear();return true;
            }
            if(status!=SelectorTargetPost324Status::Yielded)return false;
            commit(result.actor_after,result.prefix_after,result.message_after,result.return_stack_after);
            episode.registry.last_child.at(63)=result.source_dc_after;globals.values[12]=std::int32_t(result.global12_after);
            episode.selector_target_post324_state=state;episode.selector_target_post324_quantum=quantum;
            episode.events.push_back({std::int32_t(quantum),26,0x268,0x2B,63,-1});return true;
        }
        if(episode.selector_target_state.source_byte==0x268||episode.selector_target_state.source_byte==0x384||
            (episode.selector_target_scene0_exit_executed&&episode.selector_target_state.source_byte==0x450)){
            NpcFloorDomainPoolObservation domain;domain.complete=true;domain.snapshot_token=domain.current_owner_token=token;
            domain.normal_head_actor_id=episode.registry.head_actor_id;
            for(const auto& current:episode.registry.actors){NpcFloorDomainActorObservation member;
                member.actor_id=current.actor_id;member.previous_actor_id=current.previous_actor_id;member.next_actor_id=current.next_actor_id;
                member.normal_member_observed=member.flags_observed=member.scales_observed=member.position_observed=member.model_observed=true;
                member.flags_9c=current.flags_9c;member.flags_a0=current.flags_a0;member.scale=current.scale;
                member.position=current.pose.position;member.model_index=current.model_index;domain.normal_actors.push_back(member);}
            SelectorTargetEmptyFollowObservations observed;observed.owner_token=token;observed.quantum=quantum;
            observed.request_identity=quantum+1;observed.admitted_update_observed=observed.root_binding_observed=observed.root_pose_observed=true;
            observed.admitted_actor_id=63;observed.root_actor_id=root.actor_id;
            observed.waypoint_links_observed=observed.backup_observed=observed.shared137_observed=true;
            observed.global5_observed=observed.global6_observed=observed.global10_observed=observed.global12_observed=observed.global148_observed=episode.level_context.ready;
            observed.shared137=std::uint32_t(episode.cutscene_counter_q12);observed.current_waypoints=target.waypoints;
            observed.current_backup=target.backup_pose;SelectorTargetEmptyFollowPlan plan;
            if(episode.selector_target_state.source_byte==0x450){
                if(!plan_selector_target_terminal158_main_wait(episode.selector_target_empty_follow_profile,level,true,quantum,
                    target,episode.selector_target_state,episode.selector_target_message_state,episode.selector_target_return_stack,
                    root,observed,domain,globals,plan,error))return false;
                episode.events.reserve(episode.events.size()+1);
                commit(plan.actor_after,plan.prefix_after,plan.message_after,plan.return_stack_after);
                ++episode.selector_target_main450_yields;
                episode.events.push_back({std::int32_t(quantum),26,0x450,0x2B,63,-1});return true;
            }
            if(episode.selector_target_state.source_byte==0x384){
                if(observed.shared137==0){
                    SelectorTargetTerminal158Plan exit;
                    if(!plan_selector_target_terminal158_scene0_exit(episode.selector_target_empty_follow_profile,level,true,
                        quantum,target,episode.selector_target_state,episode.selector_target_message_state,
                        episode.selector_target_return_stack,root,observed,domain,globals,exit,error))return false;
                    episode.events.reserve(episode.events.size()+4);
                    episode.selector_target_scene0_exit_g12_before=globals.values[12];
                    episode.selector_target_scene0_exit_g12_after=exit.continuation.globals_after.values[12];
                    commit(exit.continuation.actor_after,exit.continuation.prefix_after,
                        exit.continuation.message_after,exit.continuation.return_stack_after);
                    globals=exit.continuation.globals_after;
                    episode.selector_target_scene0_exit_executed=true;episode.selector_target_scene0_exit_quantum=quantum;
                    episode.events.push_back({std::int32_t(quantum),26,0x3C4,0x48,63,-1});
                    episode.events.push_back({std::int32_t(quantum),26,0x3F0,0x89,63,-1});
                    episode.events.push_back({std::int32_t(quantum),26,0x3F4,0xB2,63,-1});
                    episode.events.push_back({std::int32_t(quantum),26,0x450,0x2B,63,-1});
                    return true;
                }
                if(observed.shared137!=8192){
                    // Preserve the unrecovered scene-change exit before3C0.
                    episode.selector_target_continuation_boundary=true;episode.selector_target_boundary_quantum=quantum;
                    episode.selector_target_boundary_root_pose=root.pose;episode.selector_target_boundary_counter=observed.shared137;
                    const unsigned global_indices[]={12,14,15,17,31,63,47,87,2,43,68,148};
                    for(unsigned i=0;i<12;++i)episode.selector_target_boundary_globals[i]=globals.values.at(global_indices[i]);
                    const unsigned local_indices[]={12,15,16,26,27,28};
                    for(unsigned i=0;i<6;++i)episode.selector_target_boundary_root_locals[i]=root.locals.at(local_indices[i]);
                    const unsigned ground_local_indices[]={11,18,58};
                    for(unsigned i=0;i<3;++i)episode.selector_target_boundary_ground_locals[i]=root.locals.at(ground_local_indices[i]);
                    error.clear();return true;
                }
                SelectorTargetTerminal158Plan resume;
                if(!plan_selector_target_terminal158_resume(episode.selector_target_empty_follow_profile,level,true,quantum,
                    target,episode.selector_target_state,episode.selector_target_message_state,episode.selector_target_return_stack,
                    root,observed,domain,globals,resume,error))return false;
                episode.events.reserve(episode.events.size()+1);
                actor(episode,13)=std::move(resume.root_after);target=std::move(resume.continuation.actor_after);
                episode.selector_target_state=resume.continuation.prefix_after;
                episode.selector_target_message_state=resume.continuation.message_after;
                episode.selector_target_return_stack=resume.continuation.return_stack_after;
                globals=resume.continuation.globals_after;
                episode.selector_target_terminal158_last_quantum=quantum;++episode.selector_target_terminal158_resume_visits;
                episode.events.push_back({std::int32_t(quantum),26,0x3BC,0x2B,63,-1});return true;
            }
            const auto status=plan_selector_target_empty_follow(episode.selector_target_empty_follow_profile,level,
                episode.selector_follow_angles,true,quantum,target,episode.selector_target_state,
                episode.selector_target_message_state,episode.selector_target_return_stack,root,observed,domain,globals,plan,error);
            if(status==SelectorTargetEmptyFollowStatus::UnsupportedNearWaypoint){
                if(target.waypoints.current==158){
                    SelectorTargetTerminal158Plan terminal;
                    if(!plan_selector_target_terminal158(episode.selector_target_empty_follow_profile,level,
                        episode.selector_follow_angles,true,quantum,target,episode.selector_target_state,
                        episode.selector_target_message_state,episode.selector_target_return_stack,root,observed,
                        domain,globals,terminal,error))return false;
                    episode.events.reserve(episode.events.size()+5);
                    episode.selector_target_terminal158_yaw_before=terminal.root_yaw_before;
                    episode.selector_target_terminal158_yaw_after=terminal.root_yaw_after;
                    actor(episode,13)=std::move(terminal.root_after);
                    target=std::move(terminal.continuation.actor_after);
                    episode.selector_target_state=terminal.continuation.prefix_after;
                    episode.selector_target_message_state=terminal.continuation.message_after;
                    episode.selector_target_return_stack=terminal.continuation.return_stack_after;
                    globals=terminal.continuation.globals_after;
                    episode.selector_target_terminal158_executed=true;
                    episode.selector_target_terminal158_last_quantum=quantum;
                    episode.events.push_back({std::int32_t(quantum),26,0x368,0x74,63,156});
                    episode.events.push_back({std::int32_t(quantum),26,0x380,0x75,63,158});
                    episode.events.push_back({std::int32_t(quantum),26,0x3BC,0x2B,63,-1});
                    // Native zero-stop and same-scene384 now continue. Scene
                    // change has its own explicit boundary above.
                    episode.selector_target_continuation_boundary=false;episode.selector_target_last158_boundary=false;
                    episode.selector_target_boundary_quantum=quantum;episode.selector_target_boundary_root_pose=root.pose;
                    episode.selector_target_boundary_counter=observed.shared137;
                    const unsigned global_indices[]={12,14,15,17,31,63,47,87,2,43,68,148};
                    for(unsigned i=0;i<12;++i)episode.selector_target_boundary_globals[i]=globals.values.at(global_indices[i]);
                    const unsigned local_indices[]={12,15,16,26,27,28};
                    for(unsigned i=0;i<6;++i)episode.selector_target_boundary_root_locals[i]=root.locals.at(local_indices[i]);
                    const unsigned ground_local_indices[]={11,18,58};
                    for(unsigned i=0;i<3;++i)episode.selector_target_boundary_ground_locals[i]=root.locals.at(ground_local_indices[i]);
                    if(!actor_selector_distance(episode.selector_distance_profile,root.pose.position,
                        level.waypoints[158].pose.position,episode.selector_target_last158_metric))return false;
                    error.clear();return true;
                }
                SelectorTargetPost324Domain current_domain;current_domain.complete=true;
                current_domain.snapshot_token=current_domain.current_owner_token=token;
                current_domain.normal_head=episode.registry.head_actor_id;
                for(const auto& current:episode.registry.actors){SelectorTargetPost324Node member;
                    member.id=current.actor_id;member.previous=current.previous_actor_id;member.next=current.next_actor_id;
                    member.normal_member_observed=member.flags_observed=member.pose_observed=true;
                    const auto& category=episode.categories.at(current.actor_id);member.category_observed=category.known;
                    member.category_a4=category.mask;member.flags_9c=current.flags_9c;member.position=current.pose.position;
                    member.inbox_observed=current.normal_defaults_initialized;member.trigger_count_raw=current.trigger_count_raw;
                    member.triggers=current.triggers;current_domain.actors.push_back(std::move(member));}
                SelectorTargetNear157Plan near;
                SelectorTargetNear157Observations near_observed;
                static_cast<SelectorTargetEmptyFollowObservations&>(near_observed)=observed;
                near_observed.global29_observed=episode.level_context.ready;near_observed.global29=globals.values[29];
                if(plan_selector_target_near157(episode.selector_target_empty_follow_profile,episode.event_profile,
                    level,episode.selector_follow_angles,true,quantum,target,episode.selector_target_state,
                    episode.selector_target_message_state,episode.selector_target_return_stack,root,near_observed,
                    current_domain,episode.registry.actors,globals,near,error)!=SelectorTargetNear157Status::Yielded)return false;
                std::vector<std::array<std::int64_t,7>> domain_rows;domain_rows.reserve(current_domain.actors.size());
                for(const auto& member:current_domain.actors)domain_rows.push_back({member.id,member.previous,member.next,
                    member.category_a4,member.flags_9c,member.position[0],member.position[2]});
                // Allocate the trace BEFORE publishing the bounded transaction.
                episode.events.reserve(episode.events.size()+5);episode.event_results.reserve(episode.event_results.size()+1);
                if(near.selected_actor>=0)actor(episode,near.selected_actor).triggers=std::move(near.selected_triggers_after);
                target=std::move(near.continuation.actor_after);episode.selector_target_state=near.continuation.prefix_after;
                episode.selector_target_message_state=near.continuation.message_after;
                episode.selector_target_return_stack=near.continuation.return_stack_after;globals=near.continuation.globals_after;
                episode.registry.last_child.at(63)=near.selected_actor;
                episode.selector_target_near157_executed=true;episode.selector_target_near157_quantum=quantum;
                episode.selector_target_near157_selected=near.selected_actor;
                episode.selector_target_near157_yield=near.source_yield;episode.selector_target_near157_event=near.event_result;
                episode.selector_target_near157_global6=globals.values[6];
                episode.selector_target_near157_domain_head=current_domain.normal_head;
                episode.selector_target_near157_domain_rows=std::move(domain_rows);
                episode.events.push_back({std::int32_t(quantum),26,0x0BC,0x74,63,158});
                if(near.event_applied){episode.event_results.push_back(near.event_result);++episode.event_enqueue_sequence;
                    episode.events.push_back({std::int32_t(quantum),26,0x110,0x1E5,63,near.selected_actor});
                    episode.events.push_back({std::int32_t(quantum),26,0x128,0x40,63,-1});}
                episode.events.push_back({std::int32_t(quantum),26,std::int32_t(near.source_yield),0x2B,63,-1});
                // Empty374 admits the qualified subsequent268/current158;
                // selected12C/138 requires its separate wait provider.
                episode.selector_target_continuation_boundary=near.event_applied;episode.selector_target_boundary_quantum=quantum;
                episode.selector_target_boundary_root_pose=root.pose;episode.selector_target_boundary_counter=observed.shared137;
                const unsigned global_indices[]={12,14,15,17,31,63,47,87,2,43,68,148};
                for(unsigned i=0;i<12;++i)episode.selector_target_boundary_globals[i]=globals.values.at(global_indices[i]);
                const unsigned local_indices[]={12,15,16,26,27,28};
                for(unsigned i=0;i<6;++i)episode.selector_target_boundary_root_locals[i]=root.locals.at(local_indices[i]);
                const unsigned ground_local_indices[]={11,18,58};
                for(unsigned i=0;i<3;++i)episode.selector_target_boundary_ground_locals[i]=root.locals.at(ground_local_indices[i]);
                if(!actor_selector_distance(episode.selector_distance_profile,root.pose.position,
                    level.waypoints[157].pose.position,episode.selector_target_near157_metric))return false;
                error.clear();return true;
            }
            if(status!=SelectorTargetEmptyFollowStatus::Yielded)return false;
            commit(plan.actor_after,plan.prefix_after,plan.message_after,plan.return_stack_after);globals=plan.globals_after;
            ++episode.selector_target_empty_follow_visits;episode.selector_target_empty_follow_receipt=plan.receipt;
            episode.selector_target_follow_rows.push_back({std::int64_t(quantum),root.pose.position[0],root.pose.position[1],
                root.pose.position[2],plan.receipt.bearing_q12,plan.receipt.horizontal_metric,
                plan.receipt.current_waypoint,globals.values[6],globals.values[12]});
            episode.events.push_back({std::int32_t(quantum),26,0x374,0x2B,63,-1});return true;
        }
        error="Actual actor63 continuation source cursor is unsupported";return false;
    }
    if(episode.selector_target_message_state.callback_active) {
        const auto status=advance_selector_target_message_continuation(episode.selector_target_message_continuation_profile,
            level,true,quantum,target,episode.selector_target_state,o,episode.selector_target_return_stack,
            episode.selector_target_message_state,episode.selector_target_message_continuation_result,error);
        if(status==SelectorTargetMessageContinuationStatus::Yielded) {
            ++episode.selector_target_repeat_yields;
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3DC,0x8A,63,-1});
        }else if(status==SelectorTargetMessageContinuationStatus::CompletedYielded) {
            episode.selector_target_completion_quantum=quantum;
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3E4,0x2F1,63,63});
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3E8,0x15E,63,63});
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3F0,0x89,63,63});
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3F4,0xB2,63,63});
            episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x450,0x2B,63,63});
        }else if(status==SelectorTargetMessageContinuationStatus::UnsupportedShared137) {
            episode.selector_target_continuation_boundary=true;
            episode.selector_target_boundary_quantum=quantum;
            episode.selector_target_boundary_counter=o.shared137;
            episode.selector_target_boundary_root_pose=actor(episode,episode.camera_bindings.root_actor_id).pose;
            const unsigned global_indices[]={12,14,15,17,31,63,47,87,2,43,68,148};
            for(unsigned i=0;i<12;++i)episode.selector_target_boundary_globals[i]=globals.values.at(global_indices[i]);
            const unsigned local_indices[]={12,15,16,26,27,28};
            const auto& root=actor(episode,episode.camera_bindings.root_actor_id);
            for(unsigned i=0;i<6;++i)episode.selector_target_boundary_root_locals[i]=root.locals.at(local_indices[i]);
            const unsigned ground_local_indices[]={11,18,58};
            for(unsigned i=0;i<3;++i)episode.selector_target_boundary_ground_locals[i]=root.locals.at(ground_local_indices[i]);
            // Read-only admission of the next source route against this actual
            // owned domain. This proposed result is NOT applied or executed.
            const NpcFloorDomainOwnerToken token{1,++episode.parent_snapshot_generation};
            NpcFloorDomainPoolObservation pool;pool.complete=true;
            pool.snapshot_token=pool.current_owner_token=token;
            pool.normal_head_actor_id=episode.registry.head_actor_id;
            for(const auto& current:episode.registry.actors) {
                NpcFloorDomainActorObservation member;
                member.actor_id=current.actor_id;member.previous_actor_id=current.previous_actor_id;
                member.next_actor_id=current.next_actor_id;
                member.normal_member_observed=member.flags_observed=member.scales_observed=true;
                member.position_observed=member.model_observed=true;
                member.flags_9c=current.flags_9c;member.flags_a0=current.flags_a0;
                member.scale=current.scale;member.position=current.pose.position;member.model_index=current.model_index;
                pool.normal_actors.push_back(member);
            }
            NativeActorCollisionSnapshot collision;collision.actor_id=63;collision.owner_token=token;
            // Source3485C zero flags, followed only by the qualified CF/ED,
            // queue restore and4096-yield slices, none of which writes collision.
            // Other raw bytes have native storage but UNKNOWN source provenance.
            collision.known_bytes=std::uint64_t{3}<<6;
            SelectorTargetCounter8192Observations observed;observed.owner_token=token;
            observed.observed_quantum=quantum;observed.waypoint_links_observed=true;
            observed.backup_observed=episode.selector_target_continuation_state.registered;
            observed.shared137_known=episode.counter_known;observed.shared137=o.shared137;
            observed.global12_known=episode.level_context.ready;observed.global12=std::uint32_t(globals.values.at(12));
            observed.current_root_selector_observed=observed.current_root_pose_observed=true;
            observed.current_root_actor_id=episode.camera_bindings.root_actor_id;
            observed.constructor_collision_observed=target.normal_defaults_initialized;
            observed.no_intervening_collision_writers=true; // finite source path described above
            std::string preflight_error;
            episode.selector_target_counter8192_preflight_status=plan_selector_target_counter8192(
                episode.selector_target_counter8192_profile,level,episode.actor_contacts_profile,
                episode.npc_floor_domain_profile,terrain,true,quantum,target,episode.selector_target_state,
                episode.selector_target_message_state,episode.selector_target_return_stack,root,observed,
                pool,collision,episode.selector_target_counter8192_preflight,preflight_error);
            episode.selector_target_counter8192_preflight_admitted=
                episode.selector_target_counter8192_preflight_status==SelectorTargetCounter8192Status::Yielded;
            if(!episode.selector_target_counter8192_preflight_admitted){error=preflight_error;return false;}
            if(episode.harry_animation68_receipt.pending){error="Actor63 actual command68 would overwrite an unconsumed command";return false;}
            const auto& plan=episode.selector_target_counter8192_preflight;
            target=plan.actor_after;episode.selector_target_state=plan.prefix_after;
            episode.selector_target_message_state=plan.message_after;episode.selector_target_return_stack=plan.return_stack_after;
            episode.selector_target_primary_raw=plan.collision.collision_after;
            globals.values[12]=std::int32_t(plan.global12_after);globals.values[5]=std::int32_t(plan.global5_after);
            globals.values[6]=std::int32_t(plan.global6_after);globals.values[148]=std::int32_t(plan.global148_after);
            auto& receipt=episode.harry_animation68_receipt;
            receipt.pending=receipt.observed=true;receipt.producer_precedes_visit=false;receipt.producer_actor_id=63;
            ++receipt.sequence;receipt.producer_quantum=quantum;receipt.command=plan.animation68;
            globals.values[68]=plan.animation68.animation_index;
            episode.selector_target_counter8192_committed=true;episode.selector_target_counter8192_quantum=quantum;
            episode.selector_target_continuation_boundary=false;
            episode.events.push_back({std::int32_t(quantum),26,0x310,0x43,63,13});
            episode.events.push_back({std::int32_t(quantum),26,0x34C,0x2B,63,-1});error.clear();
        }else return false;
        return true;
    }
    if(advance_selector_target_message(episode.selector_target_message_profile,level,true,quantum,target,
        episode.selector_target_state,episode.selector_target_continuation_state,o,episode.selector_target_return_stack,
        episode.selector_target_message_state,episode.selector_target_message_result,error)!=SelectorTargetMessageStatus::Yielded)return false;
    episode.selector_target_first_message_quantum=quantum;
    episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x1B0,0x88,63,63});
    episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x1B4,0x70,63,63});
    episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x3DC,0x8A,63,-1});
    return true;
}
} // namespace
bool prepare_castle_episode(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,hp1_native::gameplay::Globals& globals,
    CastleEpisode& output,std::string& error) {
    error.clear();
    try {
        CastleEpisode episode;
        if(!prepare_actor_update_gate(executable,episode.update_gate_profile,error))return false;
        // THE NPC PROGRAM IS OPTIONAL. Presence is determined FROM THE MAP by the
        // SAME measured search the eight npc_* modules use (npc_bank_discovery.h:
        // the 16-word callback80 shape at bank word 0x80/4, uniqueness mandatory).
        // 45 of the 59 shipped maps carry no such program at all, so the original
        // CANNOT require it unconditionally: our former mandatory call here was
        // over-strictness of the same class as the scene's. If the map HAS the
        // program, prepare_npc_visible_startup runs exactly as strictly as before;
        // only ABSENCE is optional. The absence is NAMED (the accessor's own
        // reason) and COUNTED (absent_maps here, absent_skips = the eight npc_*
        // prepare entry points this map does not run). No other map's values are
        // substituted for it.
        //
        // UNVERIFIED BOUNDARY: we INFER from the corpus that no program in this
        // map means the NPC subsystem does not run here. We have NOT verified
        // against the original code that absence is the real condition - the
        // original may gate it on something else entirely.
        {
            NpcBankDiscovery npc_bank;std::string npc_reason;
            const auto npc_status=discover_npc_bank(level,npc_bank,npc_reason);
            episode.npc_program_present=npc_status!=NpcBankDiscoveryStatus::CallbackShapeAbsent;
            episode.npc_program_status=npc_bank_discovery_reason(npc_status);
            episode.npc_program_absent_maps=episode.npc_program_present?0:1;
            episode.npc_program_absent_skips=episode.npc_program_present?0:8;
            // Published to the caller object IMMEDIATELY, exactly like the scene
            // decision: prepare_castle_episode is transactional, but a map that
            // refuses AFTER this decision must still report its NAMED and COUNTED
            // NPC outcome. main.cpp reads these only on refusal.
            output.npc_program_present=episode.npc_program_present;
            output.npc_program_status=episode.npc_program_status;
            output.npc_program_absent_maps=episode.npc_program_absent_maps;
            output.npc_program_absent_skips=episode.npc_program_absent_skips;
            if(episode.npc_program_present) {
                if(!prepare_npc_visible_startup(executable,level,episode.npc_startup_profile,error))return false;
            } else {
                // NAMED + COUNTED absence: the program is not in THIS map. Not a
                // silent skip, and the accessor's refusal text is kept as the
                // reason. prepare_npc_floor_domain is NOT gated here because it
                // reads only this map's own actor-model table and is shared with
                // the door/counter subsystems.
                error.clear();
            }
        }
        episode.npc_floor_domain_qualified=prepare_npc_floor_domain(executable,level,episode.npc_floor_domain_profile,error);
        if(!episode.npc_floor_domain_qualified)return false;
        if(!prepare_actor_selector_distance(executable,episode.selector_distance_profile,error))return false;
        // THE SELECTOR TRIGGER PROGRAM IS OPTIONAL. Presence is determined FROM THE
        // MAP by the SAME exact whole-word search native_actor_selector uses (the
        // 34-word routine at a bank's own program start). MEASURED over the 59
        // parsed maps: the routine occurs in exactly 16, and in the other 43 it
        // occurs at NO offset of NO bank - their cutscene bank carries a DIFFERENT
        // first program (the universal 217-word "CutScene" driver, 53/59 maps,
        // byte-identical in 216/217 words). So the original CANNOT require the
        // routine unconditionally, and our former mandatory call here was
        // over-strictness of the same class as the scene's and the NPC program's.
        // If the map HAS the routine it is prepared exactly as strictly as before;
        // only ABSENCE is optional. Absence is NAMED (the accessor's own reason)
        // and COUNTED, and the consumer (select_native_actor) refuses BY NAME for
        // such a map - no other map's program is substituted.
        //
        // UNVERIFIED BOUNDARY: we INFER from the corpus that a map with no trigger
        // program has no cutscene trigger. We have NOT verified that in the original
        // code - the original may gate it on something else entirely.
        if(!prepare_native_actor_selector(executable,level,episode.selector_profile,error))return false;
        episode.selector_program_present=episode.selector_profile.trigger_program_present;
        episode.selector_program_status=episode.selector_program_present?std::string("ok"):
            std::string(episode.selector_profile.absent_reason?episode.selector_profile.absent_reason:"");
        episode.selector_program_absent_maps=episode.selector_program_present?0u:1u;
        episode.selector_program_absent_consumers=episode.selector_program_present?0u:1u;
        // Published to the caller IMMEDIATELY, exactly like the NPC and scene
        // decisions: prepare_castle_episode is transactional, but a map that
        // refuses AFTER this decision must still report its NAMED and COUNTED
        // selector outcome. main.cpp reads these only on refusal.
        output.selector_program_present=episode.selector_program_present;
        output.selector_program_status=episode.selector_program_status;
        output.selector_program_absent_maps=episode.selector_program_absent_maps;
        output.selector_program_absent_consumers=episode.selector_program_absent_consumers;
        error.clear();
        // THE SELECTOR-TARGET SCENE IS OPTIONAL. Presence is determined FROM THE
        // MAP by the shared accessor (selector_target_scene.h), exactly as in
        // r62. 45 of the 59 shipped maps carry no such program at all, so the
        // original CANNOT require it unconditionally: our former mandatory call
        // here was over-strictness of the same class as every pin removed before
        // it. If the map HAS the scene it is prepared exactly as strictly as
        // before; only ABSENCE is optional. Absence is NAMED and COUNTED, and no
        // other map values are substituted for it.
        //
        // UNVERIFIED BOUNDARY: we INFER from the corpus that no program in this
        // map means this scene does not run here. We have NOT verified against
        // the original code that absence is the real condition - the original
        // may gate the scene on something else entirely (chapter type, a flag).
        SelectorTargetSceneSite selector_scene;
        const auto selector_scene_status=discover_selector_target_scene(level,selector_scene,error);
        episode.selector_target_scene_present=selector_scene_status!=SelectorTargetSceneStatus::ProgramAbsent;
        episode.selector_target_scene_program_ready=selector_scene.program_ready;
        episode.selector_target_scene_status=selector_target_scene_reason(selector_scene_status);
        episode.selector_target_scene_script=selector_scene.script_index;
        episode.selector_target_scene_actor=selector_scene.actor_index;
        episode.selector_target_scene_entry_actors=selector_scene.entry_actors;
        episode.selector_target_scene_entry_byte=selector_scene.entry_byte;
        // The scene decision is ALSO published to the caller object IMMEDIATELY.
        // prepare_castle_episode is transactional and returns false without
        // committing, but a map that refuses AFTER this decision must still report
        // its NAMED and COUNTED scene outcome. These are the only fields written
        // before the commit, and main.cpp reads them only on refusal.
        output.selector_target_scene_present=episode.selector_target_scene_present;
        output.selector_target_scene_program_ready=episode.selector_target_scene_program_ready;
        output.selector_target_scene_status=episode.selector_target_scene_status;
        output.selector_target_scene_script=episode.selector_target_scene_script;
        output.selector_target_scene_actor=episode.selector_target_scene_actor;
        output.selector_target_scene_entry_actors=episode.selector_target_scene_entry_actors;
        output.selector_target_scene_entry_byte=episode.selector_target_scene_entry_byte;
        // This map counts as ONE absent map when it carries no such program. The
        // per-frame skip counter stays 0 here because the episode did not run.
        output.selector_target_scene_absent_maps=episode.selector_target_scene_present?0:1;
        if(episode.selector_target_scene_present) {
            if(!prepare_selector_target_startup(executable,level,episode.selector_target_profile,error))return false;
            if(!prepare_selector_target_continuation(executable,level,episode.selector_target_continuation_profile,error))return false;
            if(!prepare_selector_target_message(executable,level,episode.selector_target_message_profile,error))return false;
            if(!prepare_selector_target_message_continuation(executable,level,episode.selector_target_message_continuation_profile,error))return false;
            episode.selector_target_counter8192_qualified=prepare_selector_target_counter8192(
                executable,level,episode.selector_target_counter8192_profile,error);
            if(!episode.selector_target_counter8192_qualified)return false;
            if(!prepare_selector_target_post324(executable,level,episode.selector_target_post324_profile,error)||
                !prepare_selector_target_empty_follow(executable,level,episode.selector_target_empty_follow_profile,error))return false;
        } else {
            // NAMED + COUNTED absence: the scene is not in THIS map. Not a silent
            // skip, and the refusal text the accessor produced is kept as the reason.
            ++episode.selector_target_scene_absent_maps;
            error.clear();
        }
        // THE CUTSCENE-PARENT CONTINUATION SUBSYSTEM IS OPTIONAL. Presence is
        // determined FROM THE MAP (cutscene_parent_continuation.h) by its own 0xCF
        // debug header, exactly like the scene, the NPC program and the selector
        // trigger program before it. MEASURED over all 59 shipped maps: 13 carry it
        // and 46 do not, so the original CANNOT require it unconditionally; the
        // former mandatory check was T1L1M001's OWN record identity (scripts.size()
        // ==64, actors.size()==120, scripts[13].payload.offset==0x78594 and a
        // whole-bank FNV-1a), which hold in exactly ONE map. If the map HAS the
        // subsystem it is prepared exactly as strictly as before; only ABSENCE is
        // optional. Absence is NAMED and COUNTED and both consumers refuse BY NAME.
        //
        // Source-supported absence of THIS program, not absence of cutscenes:
        // original 36C90/34830 and 36F18 dispatch each actor's own source cursor.
        // Corpus/source proof: analysis/native/parent-presence-audit-r72/.
        {
            CutsceneParentSite parent_site;
            const auto parent_status=discover_cutscene_parent_continuation(level,parent_site,error);
            episode.parent_continuation_present=parent_status!=CutsceneParentSiteStatus::Absent;
            episode.parent_continuation_status=parent_status==CutsceneParentSiteStatus::Present
                ?std::string("ok"):std::string(parent_site.reason?parent_site.reason:"");
            episode.parent_continuation_script=parent_site.script_index;
            episode.parent_continuation_actor=parent_site.actor_index;
            episode.parent_continuation_absent_maps=episode.parent_continuation_present?0u:1u;
            episode.parent_continuation_absent_consumers=episode.parent_continuation_present?0u:2u;
            // Published to the caller IMMEDIATELY, like the scene/NPC/selector
            // decisions: a map that refuses AFTER this decision still reports its
            // NAMED and COUNTED outcome. main.cpp reads these only on refusal.
            output.parent_continuation_present=episode.parent_continuation_present;
            output.parent_continuation_status=episode.parent_continuation_status;
            output.parent_continuation_script=episode.parent_continuation_script;
            output.parent_continuation_actor=episode.parent_continuation_actor;
            output.parent_continuation_absent_maps=episode.parent_continuation_absent_maps;
            output.parent_continuation_absent_consumers=episode.parent_continuation_absent_consumers;
            output.parent_late_preparations_skipped=episode.parent_late_preparations_skipped;
            if(parent_status!=CutsceneParentSiteStatus::Present&&parent_status!=CutsceneParentSiteStatus::Absent){
                if(error.empty())error=episode.parent_continuation_status;
                return false;
            }
            error.clear();
        }
        if(!prepare_native_actor_contacts(executable,episode.actor_contacts_profile,error))return false;
        if(!load_source_angle_table(executable,episode.selector_follow_angles,error))return false;
        episode.script_resume_prefix_qualified=qualify_zero_wait_resume(executable,error);
        if(!episode.script_resume_prefix_qualified)return false;
        if(!prepare_actor4_door_startup(executable,level,episode.door_startup_profile,error))return false;
        if(!prepare_door_controller_startup(executable,level,episode.door_controller_profile,error))return false;
        if(!prepare_door_contact108_adapter(executable,level,episode.door_contact_profile,error))return false;
        if(!prepare_door_controller_postcontact(executable,level,episode.door_postcontact_profile,error))return false;
        episode.door_loop_qualified=prepare_door_controller_loop(executable,level,episode.door_loop_profile,error);
        if(!episode.door_loop_qualified)return false;
        episode.door_type32_qualified=prepare_door_type32_callback(executable,level,episode.door_type32_profile,error);
        if(!episode.door_type32_qualified)return false;
        episode.door_post_type32_qualified=prepare_door_post_type32_loop(executable,level,episode.door_post_type32_profile,error);
        if(!episode.door_post_type32_qualified)return false;
        episode.primary_collision_profile_qualified=prepare_actor_collision_context(executable,episode.primary_collision_profile,error);
        if(!episode.primary_collision_profile_qualified)return false;
        if(episode.parent_continuation_present) {
            if(!prepare_cutscene_parent_continuation(executable,level,episode.parent_continuation_profile,error))return false;
            if(!prepare_cutscene_parent_completion(executable,level,episode.parent_completion_profile,error))return false;
            if(!prepare_cutscene_parent_wait_stop(executable,level,episode.parent_wait_stop_profile,error))return false;
        } else {
            // Completion and wait/stop are later leaves of this SAME program.
            // Do not require the first map's parent when this bank is absent.
            // Their default profiles remain unqualified; other stream/camera
            // programs are independent and keep their own strict preparation.
            episode.parent_late_preparations_skipped=2;
            output.parent_late_preparations_skipped=2;
            error.clear();
        }
        if(!prepare_stream_child_startup(executable,level,episode.stream_child_profile,error))return false;
        if(!prepare_stream_child_order(executable,level,episode.stream_child_order_profile,error))return false;
        if(!prepare_source_audio_query(executable,episode.source_audio_query_profile,error))return false;
        if(!prepare_source_audio_queue(executable,episode.source_audio_queue_profile,error)
           ||!episode.source_audio_command_queue.initialize(episode.source_audio_queue_profile,1,1,error)
           ||!prepare_source_audio_spatial(executable,episode.source_audio_spatial_profile,error))return false;
        if(!prepare_source_actor_frame_clock(executable,episode.source_actor_frame_profile,error)
           ||!initialize_source_actor_frame_clock(episode.source_actor_frame_profile,1,episode.source_actor_frame_clock,error))return false;
        if(!prepare_stream_child_audio_entry(executable,level,episode.stream_child_audio_entry_profile,error))return false;
        if(!prepare_stream_child_resume(executable,level,episode.stream_child_resume_profile,error))return false;
        if(!prepare_stream_child_phase12288(executable,level,episode.stream_child_phase_profile,error))return false;
        if(!prepare_stream_child_deletion(executable,level.source,episode.stream_child_deletion_profile,error))return false;
        episode.update_category_mask_ready=initialize_actor_update_category_mask(episode.update_gate_profile,episode.next_update_category_mask);
        if(!episode.update_category_mask_ready){error="Original update category-mask reset unavailable";return false;}
        episode.frame_update_category_mask=episode.next_update_category_mask;
        if(!prepare_castle_camera_service(executable,level,episode.camera_profile,error))return false;
        CutsceneTriggerError failure;
        if(episode.parent_continuation_present)
            trigger_check(prepare_cutscene_trigger(executable,level,episode.camera_profile,episode.trigger_profile,&failure),failure);
        else { episode.trigger_absent_preparations=1;output.trigger_absent_preparations=1; }

        // Own selected episode comes from the original filename producer;3E8AC clears once before
        // any native actor-startup checkpoint. Progress has a separate producer.
        const auto selected=derive_progression_seed_index(level.source);
        if(!selected.derived){error=std::string("Original selected level context: ")+selected.reason;return false;}
        if(!prepare_level_globals_reset(executable,episode.globals_reset_profile,error)||
           !initialize_level_globals(episode.globals_reset_profile,selected.saved_episode,globals,episode.level_context,error))return false;
        if(!initialize_native_actor_registry(executable,level,episode.registry,error))return false;
        if(!prepare_actor_event_service(executable,episode.event_profile,error)||
           !prepare_actor_message_handlers(executable,level,episode.message_profile,error))return false;
        if(!load_source_camera_tables(executable,episode.source_camera_tables,error))return false;
        if(!prepare_camera_release_clearance(executable,level,episode.camera_clearance_profile,error))return false;
        if(!prepare_camera_message_response(executable,level,episode.camera_message_profile,error))return false;
        if(!prepare_castle_episode_intro(executable,level,episode,error))return false;
        episode.categories.resize(episode.registry.normal_contexts.size());
        for(auto& value:episode.registry.actors) {
            const auto category=constructor_actor_event_recipient(value);
            episode.categories.at(value.actor_id)={category.category_mask_known,category.category_mask_a4};
        }
        for(auto& value:episode.registry.special_actors) {
            const auto category=constructor_actor_event_recipient(value);
            episode.categories.at(value.actor_id)={category.category_mask_known,category.category_mask_a4};
        }
        if(episode.parent_continuation_present)
            trigger_check(initialize_cutscene_trigger_state(episode.trigger_profile,
                actor(episode,static_cast<std::int32_t>(episode.parent_continuation_actor)),episode.trigger_state,&failure),failure);
        output=std::move(episode);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool advance_castle_episode_audio_frame(std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    if(!episode.audio_provider){error="Native audio frame lacks its current provider";return false;}
    AudioTailObservation observation;
    observation.current={1,std::max(episode.audio_tail_generation+1,episode.parent_snapshot_generation),quantum};
    observation.frame_tail_admitted=observation.snapshot_current=true;
    observation.normal_complete=observation.special_complete=true;
    std::vector<AudioTailActor> actors;
    actors.reserve(episode.registry.actors.size()+episode.registry.special_actors.size());
    auto collect=[&](const std::vector<ActorInstance>& pool,int head,std::vector<int>& order) {
        for(int id=head;id!=-1;) {
            const auto found=std::find_if(pool.begin(),pool.end(),[&](const auto& a){return a.actor_id==id;});
            if(found==pool.end()||order.size()>=pool.size()) {error="Audio tail current actor list is incomplete/cyclic";return false;}
            if(id<0||static_cast<std::size_t>(id)>=episode.registry.audio_contexts.size()) {error="Audio tail actor companion slot unavailable";return false;}
            auto context=episode.registry.audio_contexts[static_cast<std::size_t>(id)];
            // Existing actual child acquisition owns its native lifetime18;
            // copying its live companion is not another constructor reset.
            if(episode.stream_child_audio_context.actor_id==id)context=episode.stream_child_audio_context;
            actors.push_back({*found,context,observation.current,true});order.push_back(id);id=found->next_actor_id;
        }
        if(order.size()!=pool.size()){error="Audio tail current pool has unreachable actors";return false;}
        return true;
    };
    if(!collect(episode.registry.actors,episode.registry.head_actor_id,observation.normal_order)
       ||!collect(episode.registry.special_actors,episode.registry.special_head_actor_id,observation.special_order))return false;
    auto previous_listener=episode.audio_tail_listener;
    if(!previous_listener.known&&episode.stream_child_audio_listener.known)
        previous_listener=episode.stream_child_audio_listener; // actual prior first99 preflight receipt, including checkpoint reconstruction
    observation.listener=previous_listener;observation.listener_cache_owned=previous_listener.known;
    observation.listener_before_current_240d4=true;
    observation.listener_receipt_generation=previous_listener.generation;
    observation.listener_receipt_quantum=previous_listener.quantum;
    // Mode-dependent actors need a genuine current mode writer. No current
    // admitted group uses this flag; leave these observations unknown otherwise.
    const auto before_mask=episode.stream_child_audio_context.mask_b8;
    if(episode.audio_tail_rows.size()==episode.audio_tail_rows.capacity())
        episode.audio_tail_rows.reserve(std::max<std::size_t>(16,episode.audio_tail_rows.size()*2));
    AudioTailPlan plan;
    if(!episode.audio_provider->frame_tail(episode.audio_tail_profile,observation,actors,
        episode.audio_tail_request,episode.audio_tail_scratch,episode.source_audio_command_queue,plan,error))return false;
    for(const auto& value:plan.actors) {
        episode.registry.audio_contexts[static_cast<std::size_t>(value.actor.actor_id)]=value.audio;
        if(value.actor.actor_id==episode.stream_child_audio_context.actor_id)episode.stream_child_audio_context=value.audio;
    }
    episode.audio_tail_request=plan.request;episode.audio_tail_scratch=plan.scratch;
    episode.audio_tail_generation=observation.current.generation;++episode.audio_tail_visits;
    for(const auto& attempt:plan.attempts)if(attempt.result.queued)++episode.audio_tail_queued;else ++episode.audio_tail_dropped;
    if(before_mask&&!episode.stream_child_audio_context.mask_b8&&!episode.audio_tail_child_b8_cleared) {
        episode.audio_tail_child_b8_cleared=true;episode.audio_tail_child_b8_clear_quantum=quantum;
    }
    episode.audio_tail_rows.push_back({episode.audio_tail_visits,quantum,observation.current.generation,
        static_cast<std::uint64_t>(observation.normal_order.size()),static_cast<std::uint64_t>(observation.special_order.size()),
        before_mask,episode.stream_child_audio_context.mask_b8,static_cast<std::uint64_t>(plan.attempts.size()),
        previous_listener.generation,previous_listener.quantum});
    // Original order276E0 tail ->276E8 audio service ->2772C listener cache.
    if(!episode.audio_provider->service(episode.source_audio_queue_profile,episode.source_audio_command_queue,error))return false;
    const auto* camera=find_native_actor(episode.registry,episode.camera_bindings.camera_actor_id);
    auto next_listener=previous_listener;
    if(!update_source_audio_listener(episode.source_audio_spatial_profile,camera,1,
        observation.current.generation,quantum,next_listener,error))return false;
    episode.audio_tail_listener=next_listener;error.clear();return true;
}
bool initialize_castle_episode_camera(const CastleHubLevelRecords& level,std::int32_t player_actor_id,
    const std::array<std::int32_t,3>& position,std::uint32_t flags,std::uint32_t flags_a0,
    CastleEpisode& episode,std::string& error) {
    error.clear();try {
        if(episode.initialized||episode.camera_startup.camera_id()!=-1)throw std::runtime_error("Episode camera checkpoint already initialized/constructed");
        const auto root_id=episode.camera_profile.root_actor_id;
        if(player_actor_id!=root_id)throw std::runtime_error("Camera creator differs from actual prepared player");
        if(root_id!=episode.message_profile.source_site().actor_id)
            throw std::runtime_error("Camera creator differs from qualified Harry message owner");
        if(reset_camera_service_bindings(episode.camera_profile,episode.camera_bindings,error)!=CameraServiceStatus::Ok)return false;
        auto& root=actor(episode,root_id);root.pose.position=position;root.flags_9c=flags;root.flags_a0=flags_a0;
        if(register_harry_cutscene_messages(episode.message_profile,level,root,error)!=ActorMessageHandlerStatus::Ok)return false;
        // Prior Harry startup is the existing finite native checkpoint, not a
        // claim of the whole ASL scheduler. This window begins at its actual D9.
        const auto site=[&](std::uint32_t script,std::uint32_t word){return ActorScriptEntry{script,word,level.scripts.at(script).payload.offset+word*4};};
        CameraStartupAdmission observation;observation.update_admitted=true;
        observation.owner=1;observation.generation=1;observation.quantum=0;observation.actor_id=root_id;
        observation.source=site(episode.camera_profile.camera_spawn.source_script_index,episode.camera_profile.camera_spawn.instruction_word);
        if(!begin_harry_camera_startup(episode.camera_profile,level,observation,episode.registry,episode.camera_startup,error))return false;
        const auto camera_id=episode.camera_startup.camera_id();episode.categories.at(camera_id)={true,0};
        episode.events.push_back({0,static_cast<std::int32_t>(observation.source.script_index),static_cast<std::int32_t>(observation.source.word_offset*4),0xD9,root_id,camera_id});
        CameraServiceCallResult call;
        for(auto bind:{CameraBindCall::PlayerC7,CameraBindCall::RootB4}) {
            const auto word=bind==CameraBindCall::PlayerC7?episode.camera_profile.player_bind_word:episode.camera_profile.root_bind_word;
            observation.source=site(episode.camera_profile.root_entry.script_index,word);
            if(apply_camera_startup_binding(episode.camera_profile,level,bind,observation,episode.registry,episode.camera_startup,episode.camera_bindings,call,error)!=CameraServiceStatus::Ok)return false;
            episode.events.push_back({0,static_cast<std::int32_t>(observation.source.script_index),static_cast<std::int32_t>(word*4),bind==CameraBindCall::PlayerC7?0xC7:0xB4,root_id,root_id});
        }
        observation.actor_id=camera_id;observation.source=episode.camera_profile.camera_entry;
        if(enter_camera_startup_prologue(episode.camera_profile,level,observation,episode.registry,episode.camera_startup,error)!=CameraServiceStatus::Ok)return false;
        episode.events.push_back({0,static_cast<std::int32_t>(observation.source.script_index),static_cast<std::int32_t>(observation.source.word_offset*4),0xCF,camera_id,-1});
        observation.source=site(episode.camera_profile.camera_entry.script_index,episode.camera_profile.camera_bind_word);
        if(apply_camera_startup_binding(episode.camera_profile,level,CameraBindCall::CameraC6,observation,episode.registry,episode.camera_startup,episode.camera_bindings,call,error)!=CameraServiceStatus::Ok)return false;
        episode.events.push_back({0,static_cast<std::int32_t>(observation.source.script_index),static_cast<std::int32_t>(observation.source.word_offset*4),0xC6,camera_id,camera_id});
        observation.source=site(episode.camera_profile.camera_entry.script_index,episode.camera_profile.camera_order_word);
        if(order_camera_startup(episode.camera_profile,level,observation,episode.registry,episode.camera_startup,episode.camera_bindings,call,error)!=CameraServiceStatus::Ok)return false;
        episode.events.push_back({0,static_cast<std::int32_t>(observation.source.script_index),static_cast<std::int32_t>(observation.source.word_offset*4),0xEC,camera_id,root_id});
        // Later collision/release setup remains separately qualified, and never
        // follows merely from source discovery or from a successful C6 binding.
        auto& camera_actor=actor(episode,camera_id);
        // Qualified finite source1420..142C producer: three signed44 values
        // 0,409,0 and14C write collision+26; other dimensions are retained.
        camera_actor.collision.vertical_offset=409;
        ActorEventRecipient camera_recipient;
        if(register_camera_release_message(episode.camera_message_profile,level,camera_actor,
            camera_recipient,error)!=CameraMessageResponseStatus::Ok)return false;
        episode.categories.at(camera_id)={camera_recipient.category_mask_known,camera_recipient.category_mask_a4};
        episode.camera_collision.flags=camera_actor.collision.flags;
        episode.camera_collision.floor_piece=camera_actor.collision.floor_piece;
        episode.camera_collision.wall_material=camera_actor.collision.wall_material;
        episode.camera_collision.floor_height=camera_actor.collision.floor_height;
        episode.camera_collision.floor_height_known=camera_actor.collision.floor_height_known;
        episode.camera_collision.wall_angle=camera_actor.collision.wall_angle;
        episode.camera_collision.wall_angle_known=camera_actor.collision.wall_angle_known;
        episode.initialized=true;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}

bool tick_castle_episode(const CastleHubLevelRecords& level,
    const std::array<std::int32_t,3>& player_position,hp1_native::gameplay::Globals& globals,const TerrainCollision& terrain,
    hp1_native::gameplay::ProgressState& progress,hp1_native::gameplay::ProgressAllocation& allocation,
    hp1_native::gameplay::ActorState& door_parent_state,
    std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        if(!episode.initialized)throw std::runtime_error("Episode camera service not initialized");
        actor(episode,episode.camera_bindings.player_actor_id).pose.position=player_position;
        // Finite source actor4 visit precedes actor15 in the native initial
        // map-order policy. Original deletion and later door callbacks remain separate.
        if(!episode.door_spawn_committed) {
            // r70: the Door carrier is the record THIS map's own bytes identify
            // (actor4_door_startup.h).  Record 4 is T1L1M001's own first carrier,
            // so that map is unchanged; every other map's bank/carrier/operands
            // come from its own bytes instead of the first map's.
            const auto door_carrier=static_cast<std::int32_t>(episode.door_startup_profile.site.carrier_actor);
            if(episode.door_startup_state.phase==Actor4DoorStartupState::Phase::Fresh) {
                auto& parent=actor(episode,door_carrier);
                const auto& category=episode.categories.at(door_carrier);
                ActorUpdateObservation observation;
                observation.flags_9c=parent.flags_9c;observation.flags_a0=parent.flags_a0;
                observation.category_mask_known=episode.update_category_mask_ready;
                observation.category_mask=episode.frame_update_category_mask;
                observation.category_known=category.known;observation.category=category.mask;
                const auto admission=evaluate_actor_update_gate(episode.update_gate_profile,observation);
                if(admission.admission==ActorUpdateAdmission::UpdateActor) {
                    for(unsigned i=0;i<door_parent_state.local_count;++i)
                        if(door_parent_state.local_kind[i]!=hp1_native::gameplay::ValueKind::Integer)
                            throw std::runtime_error("Actor4 entry local is not an integer source checkpoint");
                    door_parent_state.position_q12=parent.pose.position;
                    door_parent_state.flags=parent.flags_9c;door_parent_state.flags_a0=admission.flags_a0;
                    door_parent_state.wait=parent.wait;parent.flags_a0=admission.flags_a0;
                    Actor4DoorSpawnRequest request;
                    const Actor4DoorStartupContext context{true,quantum,1}; // native workflow token
                    if(begin_actor4_door_startup(episode.door_startup_profile,level,parent,door_parent_state,
                        context,episode.door_startup_state,request,error)!=Actor4DoorStartupStatus::SpawnRequested)return false;
                }else if(admission.admission!=ActorUpdateAdmission::SkipActor) {
                    error="Actor4 source update admission unavailable";return false;
                }
            }
            if(episode.door_startup_state.phase==Actor4DoorStartupState::Phase::AwaitingCommit) {
                const auto request=episode.door_startup_state.pending;
                if(!spawn_native_actor(episode.registry,level,request.descriptor,request.parent,
                    request.parameters.data(),request.parameters.size(),episode.door_child_actor_id,error))return false;
                // Reacquire both pointers after the owner has committed allocation/links.
                if(acknowledge_actor4_door_spawn(episode.door_startup_profile,level,request.request_identity,true,
                    actor(episode,door_carrier),actor(episode,episode.door_child_actor_id),door_parent_state,
                    episode.door_startup_state,error)!=Actor4DoorStartupStatus::Stopped)return false;
                episode.categories.at(episode.door_child_actor_id)={true,0};
                episode.door_spawn_committed=true;
                const auto door_bank=static_cast<std::int32_t>(episode.door_startup_profile.site.bank_script);
                episode.events.push_back({static_cast<std::int32_t>(quantum),door_bank,0x70,0xD9,door_carrier,episode.door_child_actor_id});
                episode.events.push_back({static_cast<std::int32_t>(quantum),door_bank,0x88,0xB3,door_carrier,door_carrier});
                // Explicit native fresh-child visit in the birth quantum. This
                // finite dispatch policy is not a claim of the full retail scheduler.
                auto& child=actor(episode,episode.door_child_actor_id);
                ActorUpdateObservation visit;
                visit.flags_9c=child.flags_9c;visit.flags_a0=child.flags_a0;
                visit.category_mask_known=episode.update_category_mask_ready;
                visit.category_mask=episode.frame_update_category_mask;
                const auto& child_category=episode.categories.at(child.actor_id);
                visit.category_known=child_category.known;visit.category=child_category.mask;
                const auto child_admission=evaluate_actor_update_gate(episode.update_gate_profile,visit);
                if(child_admission.admission!=ActorUpdateAdmission::UpdateActor) {
                    error="Door49 actual fresh-child update admission unavailable";return false;
                }
                child.flags_a0=child_admission.flags_a0;
                auto& asl=episode.door_controller_asl;
                asl.local_count=static_cast<std::uint32_t>(child.locals.size());
                asl.cursor=child.entry.word_offset;asl.flags=child.flags_9c;
                asl.flags_a0=child.flags_a0;asl.wait=child.wait;asl.position_q12=child.pose.position;
                std::copy(child.locals.begin(),child.locals.end(),asl.locals.begin());
                DoorControllerStartupObservation owned;
                owned.update_admitted=true;owned.owned_live_child_observed=true;
                owned.child_actor_id=child.actor_id;owned.dispatch_quantum=quantum;
                owned.category_observed=child_category.known;owned.category_mask_a4=child_category.mask;
                if(apply_door_controller_startup_prefix(episode.door_controller_profile,level,child,asl,
                    owned,episode.door_controller_prefix,error)!=DoorControllerStartupStatus::AppliedToBoundary)return false;
                episode.door_controller_prefix_applied=true;
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x1590,0xCF,child.actor_id,-1});
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x15E0,0x54,child.actor_id,-1});
                for(unsigned slot=0;slot<14;++slot)
                    episode.events.push_back({static_cast<std::int32_t>(quantum),49,static_cast<std::int32_t>(0x15E4+slot*12),0x0C,child.actor_id,-1});
                if(apply_door_controller_to_first_contact(episode.door_controller_profile,level,child,asl,
                    owned,episode.door_controller_prefix,episode.door_controller_contact,error)
                    !=DoorControllerStartupStatus::AppliedToContactBoundary)return false;
                episode.door_controller_contact_boundary=true;
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x390,0x7D,child.actor_id,-1});
                const NpcFloorDomainOwnerToken collision_owner{1,++episode.parent_snapshot_generation};
                NpcFloorDomainPoolObservation contact_pool;contact_pool.complete=true;
                contact_pool.snapshot_token=contact_pool.current_owner_token=collision_owner;
                contact_pool.normal_head_actor_id=episode.registry.head_actor_id;
                for(const auto& current:episode.registry.actors) {
                    NpcFloorDomainActorObservation member;
                    member.actor_id=current.actor_id;member.previous_actor_id=current.previous_actor_id;
                    member.next_actor_id=current.next_actor_id;
                    member.normal_member_observed=member.flags_observed=member.scales_observed=true;
                    member.position_observed=member.model_observed=true;
                    member.flags_9c=current.flags_9c;member.flags_a0=current.flags_a0;
                    member.scale=current.scale;member.position=current.pose.position;member.model_index=current.model_index;
                    contact_pool.normal_actors.push_back(member);
                }
                NativeActorCollisionSnapshot old_collision;old_collision.actor_id=child.actor_id;
                old_collision.owner_token=collision_owner;
                // Original3485C flagszero; finite CF/model/animation/pose prefix
                // has no collision producer. Other bytes remain source-unknown.
                old_collision.known_bytes=std::uint64_t{3}<<6;
                DoorContact108QueryObservation query;
                query.current_owned_boundary_observed=query.query_admitted=true;
                query.child_actor_id=child.actor_id;query.query_identity=collision_owner.generation;
                query.source_byte=0x1010;
                if(query_door_contact108_adapter(episode.door_contact_profile,episode.npc_floor_domain_profile,
                    terrain,child,asl,query,contact_pool,old_collision,episode.door_first_contact,error)
                    !=NativeActorContactsStatus::Ok)return false;
                // Commit actual original C0 output; no category/yield is inferred.
                child.collision.flags=episode.door_first_contact.collision_flags;
                child.collision.floor_height=episode.door_first_contact.floor_height;
                child.collision.floor_height_known=true;
                child.collision.floor_piece=episode.door_first_contact.floor_piece;
                asl.cursor=0x1014/4;
                episode.door_first_contact_committed=true;episode.door_first_contact_quantum=quantum;
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x1010,0xC0,child.actor_id,-1});
                DoorControllerPostcontactObservation continuation;
                continuation.owned_update_admitted=true;continuation.first_c0_applied=episode.door_first_contact_committed;
                continuation.globals_owned=episode.level_context.ready;continuation.progress_owned=progress.ready;
                // Original parent4 map has first waypoint-1, converted by the
                // qualified constructor to NULL; D9 inherits first/last/current.
                // This typed waypoint fact is distinct from parent provenance4.
                continuation.waypoint_first_field14_known=child.normal_defaults_initialized&&
                    level.actors.at(4).first_waypoint_index==-1&&child.waypoints.first==-1;
                continuation.waypoint_first_present=child.waypoints.first!=-1;
                continuation.category_observed=child_category.known;continuation.current_category=child_category.mask;
                continuation.child_actor_id=child.actor_id;continuation.dispatch_quantum=quantum;
                continuation.first_c0_identity=query.query_identity;continuation.first_c0_source_byte=0x1010;
                continuation.current_owner_token=collision_owner;
                if(apply_door_controller_postcontact(episode.door_postcontact_profile,level,child,asl,
                    episode.door_first_contact,episode.door_first_contact.collision_after,continuation,globals,progress,
                    episode.door_postcontact_result,error)!=DoorControllerPostcontactStatus::AppliedToReorderBoundary)return false;
                auto& category_commit=episode.categories.at(child.actor_id);
                category_commit={true,episode.door_postcontact_result.category_after};
                episode.source_category_dirty|=episode.door_postcontact_result.category_dirty_requested;
                // The original170 resolves camera78A28, not player78A30.
                ActorOrderState door_order{episode.registry.head_actor_id};CameraServiceCallResult reordered;
                const ActorScriptEntry order_site{49,0x169C/4,level.scripts[49].payload.offset+0x169C};
                if(apply_camera_order(episode.camera_profile,level,CameraOrderCall::ActorBeforeCamera170,
                    order_site,child.actor_id,episode.camera_bindings,episode.registry.actors,door_order,reordered,error)
                    !=CameraServiceStatus::Ok)return false;
                episode.registry.head_actor_id=door_order.head_actor_id;
                asl.cursor=reordered.resume_word;
                episode.door_camera_order_links={child.previous_actor_id,child.next_actor_id,
                    actor(episode,episode.camera_bindings.camera_actor_id).previous_actor_id};
                const NpcFloorDomainOwnerToken after_order{1,++episode.parent_snapshot_generation};
                NpcFloorDomainPoolObservation ordered_pool;ordered_pool.complete=true;
                ordered_pool.snapshot_token=ordered_pool.current_owner_token=after_order;
                ordered_pool.normal_head_actor_id=episode.registry.head_actor_id;
                for(const auto& current:episode.registry.actors) {
                    NpcFloorDomainActorObservation member;
                    member.actor_id=current.actor_id;member.previous_actor_id=current.previous_actor_id;member.next_actor_id=current.next_actor_id;
                    member.normal_member_observed=member.flags_observed=member.scales_observed=true;
                    member.position_observed=member.model_observed=true;
                    member.flags_9c=current.flags_9c;member.flags_a0=current.flags_a0;
                    member.scale=current.scale;member.position=current.pose.position;member.model_index=current.model_index;
                    ordered_pool.normal_actors.push_back(member);
                }
                DoorControllerFirstYieldObservation first_yield;
                first_yield.category10_commit_observed=category_commit.known&&category_commit.mask==0x10;
                first_yield.category_dirty_commit_observed=episode.source_category_dirty;
                first_yield.source170_reorder_committed=reordered.target_actor_id==episode.camera_bindings.camera_actor_id;
                first_yield.owned_update_admitted=true;first_yield.dispatch_quantum=quantum;
                first_yield.first_c0_identity=query.query_identity;first_yield.child_actor_id=child.actor_id;
                first_yield.current_camera_actor_id=episode.camera_bindings.camera_actor_id;first_yield.reorder_source_byte=0x169C;
                if(apply_door_controller_first_yield(episode.door_postcontact_profile,level,child,asl,
                    episode.door_postcontact_result,first_yield,ordered_pool,episode.door_first_yield,error)
                    !=DoorControllerPostcontactStatus::Yielded)return false;
                episode.door_postcontact_committed=true;
                // Genuine 7D/3BFB8 reset fraction142. Constructor348B8
                // initialized DC=NULL; this fresh child has spawned no child.
                // Events114 remain UNKNOWN until real3536C preupdate.
                episode.door_loop_state.owner_token=after_order;
                episode.door_loop_state.animation_fraction_known=true;
                episode.door_loop_state.last_child_known=child.normal_defaults_initialized;
                episode.door_loop_state.last_child_actor_id=episode.registry.last_child.at(child.actor_id);
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x169C,0x170,child.actor_id,reordered.target_actor_id});
                episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x16A4,0x8A,child.actor_id,-1});


                // Genuine door first yield16A4; later callbacks and body remain separate.



            }
        }
        // Targeted native visits, not the complete retail scheduler. The
        // first visit follows the genuine previous-quantum16A4 yield.
        if(episode.door_postcontact_committed&&!episode.door_loop_boundary&&
            quantum>episode.door_first_yield.dispatch_quantum) {
            auto& child=actor(episode,episode.door_child_actor_id);
            const auto admission=current_actor_admission(episode,child);
            if(admission.admission==ActorUpdateAdmission::UpdateActor) {
                const NpcFloorDomainOwnerToken owner{1,++episode.parent_snapshot_generation};
                NpcFloorDomainPoolObservation pool;
                pool.complete=true;pool.snapshot_token=pool.current_owner_token=owner;
                pool.normal_head_actor_id=episode.registry.head_actor_id;
                for(const auto& current:episode.registry.actors) {
                    NpcFloorDomainActorObservation member;
                    member.actor_id=current.actor_id;member.previous_actor_id=current.previous_actor_id;
                    member.next_actor_id=current.next_actor_id;
                    member.normal_member_observed=member.flags_observed=member.scales_observed=true;
                    member.position_observed=member.model_observed=true;
                    member.flags_9c=current.flags_9c;member.flags_a0=current.flags_a0;
                    member.scale=current.scale;member.position=current.pose.position;member.model_index=current.model_index;
                    pool.normal_actors.push_back(member);
                }
                DoorControllerLoopObservation observation;
                observation.update_admitted=true;observation.normal_membership_owned=true;
                const auto& category=episode.categories.at(child.actor_id);
                observation.category_owned=category.known;observation.current_category=category.mask;
                observation.admission_mask_owned=episode.update_category_mask_ready;
                observation.current_admission_mask=episode.frame_update_category_mask;
                observation.asl_owned=observation.locals_owned=observation.inboxes_owned=true;
                observation.globals_owned=episode.level_context.ready;observation.progress_owned=progress.ready;
                observation.root_binding_owned=episode.camera_bindings.player_actor_id==13;
                observation.owner_token=owner;observation.update_identity=owner.generation;
                observation.dispatch_quantum=quantum;observation.child_actor_id=child.actor_id;
                observation.current_root_actor_id=episode.camera_bindings.player_actor_id;
                observation.current_cursor_byte=episode.door_controller_asl.cursor*4;
                if(child.locals.size()!=observation.current_locals.size()||child.triggers.size()!=observation.current_inboxes.size()) {
                    error="Door loop live source record sizes differ";return false;
                }
                std::copy(child.locals.begin(),child.locals.end(),observation.current_locals.begin());
                std::copy(child.triggers.begin(),child.triggers.end(),observation.current_inboxes.begin());
                observation.current_global2=globals.values[2];observation.current_global4=globals.values[4];
                observation.current_global121=globals.values[121];observation.current_progress_scalar0=progress.scalars[0];
                if(!hp1_native::gameplay::progress_bit(progress,1,observation.current_progress_bit1)) {
                    error="Door loop current progress bit unavailable";return false;
                }
                DoorControllerLoopPlan plan;
                DoorControllerLoopStatus status=DoorControllerLoopStatus::InvalidObservation;
                const bool post_type32=episode.door_type32_committed;
                bool callback_applied=false;
                DoorType32CallbackPlan callback;
                if(post_type32) {
                    const auto continued=plan_door_post_type32_loop(episode.door_post_type32_profile,level,child,
                        episode.door_controller_asl,episode.door_loop_state,observation,pool,globals,progress,plan,error);
                    if(continued==DoorPostType32LoopStatus::Yielded)status=DoorControllerLoopStatus::Yielded;
                    else if(continued==DoorPostType32LoopStatus::OtherCallbackDue)status=DoorControllerLoopStatus::CallbackDue;
                    else if(continued==DoorPostType32LoopStatus::NeedChildSpawn)status=DoorControllerLoopStatus::NeedChildSpawn;
                    else if(continued==DoorPostType32LoopStatus::UnsupportedBranch)status=DoorControllerLoopStatus::UnsupportedBranch;
                    else if(continued==DoorPostType32LoopStatus::UnsupportedNearRoot)status=DoorControllerLoopStatus::UnsupportedNearRoot;
                    else return false;
                }else {
                    status=plan_door_controller_loop(episode.door_loop_profile,level,child,
                        episode.door_controller_asl,episode.door_loop_state,observation,pool,globals,progress,plan,error);
                    if(status==DoorControllerLoopStatus::CallbackDue) {
                        const auto applied=plan_door_type32_callback(episode.door_type32_profile,level,child,
                            episode.door_controller_asl,episode.door_loop_state,observation,pool,globals,progress,callback,error);
                        if(applied==DoorType32CallbackStatus::Yielded) {
                            plan.actor_after=std::move(callback.actor_after);plan.asl_after=std::move(callback.asl_after);
                            plan.companion_after=callback.companion_after;plan.receipt=callback.receipt.loop;
                            callback_applied=true;status=DoorControllerLoopStatus::Yielded;
                        }else if(applied==DoorType32CallbackStatus::OtherCallbackDue)status=DoorControllerLoopStatus::CallbackDue;
                        else if(applied==DoorType32CallbackStatus::NeedChildSpawn)status=DoorControllerLoopStatus::NeedChildSpawn;
                        else if(applied==DoorType32CallbackStatus::UnsupportedBranch)status=DoorControllerLoopStatus::UnsupportedBranch;
                        else if(applied==DoorType32CallbackStatus::UnsupportedNearRoot)status=DoorControllerLoopStatus::UnsupportedNearRoot;
                        else return false;
                    }
                }
                if(status==DoorControllerLoopStatus::Yielded) {
                    child=std::move(plan.actor_after);episode.door_controller_asl=std::move(plan.asl_after);
                    episode.door_loop_state=plan.companion_after;episode.door_loop_receipt=plan.receipt;
                    if(plan.receipt.field81_null_write_requested)episode.registry.last_child.at(child.actor_id)=-1;
                    if(plan.receipt.clear_e0_requested){
                        episode.door_e0_known=true;episode.door_e0_actor_id=-1;
                        episode.registry.normal_contexts.at(static_cast<std::size_t>(child.actor_id)).current_e0=-1;
                    }
                    if(plan.receipt.clear_130_requested){episode.door_130_known=true;episode.door_130=0;}
                    ++episode.door_loop_visits;
                    if(post_type32)++episode.door_post_type32_visits;
                    if(callback_applied) {
                        episode.door_type32_receipt=callback.receipt;episode.door_type32_committed=true;
                        episode.door_type32_quantum=quantum;
                        episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x1564,0x2F,child.actor_id,-1});
                        episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x1568,0x15E,child.actor_id,-1});
                        episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x1570,0xB2,child.actor_id,-1});
                    }
                    episode.events.push_back({static_cast<std::int32_t>(quantum),49,0x16F8,0x2B,child.actor_id,-1});
                }else if(status==DoorControllerLoopStatus::CallbackDue||status==DoorControllerLoopStatus::NeedChildSpawn||
                    status==DoorControllerLoopStatus::UnsupportedNearRoot||status==DoorControllerLoopStatus::UnsupportedBranch) {
                    // Preserve the complete previous genuine yield. No fake
                    // callback, countdown decrement, preupdate or source jump.
                    episode.door_loop_boundary=true;episode.door_loop_boundary_quantum=quantum;
                    episode.door_loop_boundary_status=status;error.clear();
                }else return false;
            }else if(admission.admission!=ActorUpdateAdmission::SkipActor) {
                error="Door loop current update admission unavailable";return false;
            }
        }
        // Qualified ED put actor63 before root13 and parent15. A message
        // enqueued by parent15 cannot be consumed on actor63's earlier visit.
        if(!dispatch_selected_target_first_message(level,globals,terrain,quantum,episode,error))return false;
        if(episode.parent_continuation_present&&episode.cutscene_actor_id!=-1) {
            if(!advance_parent_second_spawn(level,quantum,episode,error))return false;
            if(!advance_parent_wait_stop(quantum,episode,error))return false;
            if(!tick_castle_episode_intro(terrain,globals,quantum,episode,error))return false;
            // Child45 was ordered to the tail by actual171/1E7; capture the
            // current owned camera after this finite intro/camera visit.
            return advance_stream_child_audio_resume(globals,quantum,episode,error);
        }
        if(episode.parent_continuation_present) {
        CutsceneTriggerError failure;CutscenePlayerObservation player{true,
            actor(episode,episode.camera_bindings.player_actor_id).pose.position};
        auto result=advance_cutscene_trigger(episode.trigger_profile,level,actor(episode,episode.trigger_state.actor_id),episode.trigger_state,
            episode.level_context,globals,progress,allocation,quantum,episode.camera_bindings,nullptr,player,&failure);
        if(result.status==CutsceneTriggerStatus::YieldedZeroWait && quantum==episode.trigger_state.zero_wait_quantum)
            episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x154,0x8A,episode.trigger_state.actor_id,-1});
        if(result.camera_order_required) {
            CameraServiceCallResult call;ActorOrderState order{episode.registry.head_actor_id};
            const auto status=apply_camera_order(episode.camera_profile,level,CameraOrderCall::ActorBeforeCamera170,
                result.camera_order_site,episode.trigger_state.actor_id,episode.camera_bindings,episode.registry.actors,order,call,error);
            if(status!=CameraServiceStatus::Ok&&status!=CameraServiceStatus::RetryTargetMissing)return false;
            episode.registry.head_actor_id=order.head_actor_id;++episode.camera_order_calls;
            episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x158,0x170,episode.trigger_state.actor_id,call.target_actor_id});
            result=advance_cutscene_trigger(episode.trigger_profile,level,actor(episode,episode.trigger_state.actor_id),episode.trigger_state,
                episode.level_context,globals,progress,allocation,quantum,episode.camera_bindings,&call,player,&failure);
        }
        if(*failure.stage)throw std::runtime_error(std::string("Original trigger step: ")+failure.stage);
        episode.trigger_result=result;
        if(result.spawn_ready) {
            if(!spawn_native_actor(episode.registry,level,result.spawn.descriptor,result.spawn.parent,
                result.spawn.parameters.data(),result.spawn.parameters.size(),episode.cutscene_actor_id,error))return false;
            episode.trigger_spawn_quantum=quantum;
            episode.categories.at(episode.cutscene_actor_id)={true,0};
            episode.events.push_back({static_cast<std::int32_t>(quantum),13,0x334,0xD9,episode.trigger_state.actor_id,episode.cutscene_actor_id});
            if(!begin_parent_after_first_commit(quantum,episode,error))return false;
        }
        } else { ++episode.trigger_absent_visits; }
        // Actual finite scene-actor dispatch, after parent15's first visit.
        // Prefix and ED continuation share a quantum until the genuine450 yield.
        // THE SELECTOR-TARGET SCENE IS OPTIONAL: a map that carries no such
        // program does not run it, and that skip is NAMED (the scene status) and
        // COUNTED below. It is never silent and never runs with another map
        // values.
        if(!episode.selector_target_scene_present) {
            ++episode.selector_target_scene_absent_skips;
        } else if(!episode.selector_target_continuation_state.registered) {
            const std::int32_t scene_actor_id=std::int32_t(episode.selector_target_scene_actor);
            auto& target=actor(episode,scene_actor_id);
            auto& category=episode.categories.at(std::size_t(scene_actor_id));
            ActorUpdateObservation observation;
            observation.flags_9c=target.flags_9c;observation.flags_a0=target.flags_a0;
            observation.category_mask_known=episode.update_category_mask_ready;
            observation.category_mask=episode.frame_update_category_mask;
            observation.category_known=category.known;observation.category=category.mask;
            if(target.flags_a0&0x40000000u) {
                const auto* parent=find_native_actor(episode.registry,target.parent_actor_id);
                observation.parent_flags_known=parent!=nullptr;
                if(parent)observation.parent_flags_a0=parent->flags_a0;
            }
            const auto decision=evaluate_actor_update_gate(episode.update_gate_profile,observation);
            if(decision.admission==ActorUpdateAdmission::UpdateActor) {
                if(!episode.selector_target_state.prefix_applied) {
                const auto status=apply_selector_target_startup(episode.selector_target_profile,level,true,quantum,
                    target,category.mask,episode.source_category_dirty,episode.selector_target_state,error);
                if(status!=SelectorTargetStartupStatus::Ok)return false;
                target.flags_a0=decision.flags_a0;category.known=true;
                episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x40C,0x40,scene_actor_id,scene_actor_id});
                }
                ActorOrderState order{episode.registry.head_actor_id};
                const auto status=advance_selector_target_continuation(episode.selector_target_continuation_profile,
                    level,true,quantum,episode.camera_bindings,true,episode.registry.actors,order,
                    episode.selector_target_state,episode.selector_target_continuation_state,
                    episode.selector_target_continuation_result,error);
                if(status!=SelectorTargetContinuationStatus::Yielded&&status!=SelectorTargetContinuationStatus::RetryRootMissing)return false;
                episode.registry.head_actor_id=order.head_actor_id;
                episode.events.push_back({static_cast<std::int32_t>(quantum),26,
                    std::int32_t(episode.selector_target_scene_entry_byte+SelectorTargetSceneSite::prefix_bytes),0xED,scene_actor_id,
                    episode.selector_target_continuation_result.target_actor_id});
                if(episode.selector_target_continuation_result.inbox_registered) {
                    // Fresh constructor plus the qualified prefix/ED/71/0C/2B
                    // path has executed no ASL call and retains its empty stack.
                    episode.selector_target_return_stack.source_observed=true;
                    episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x42C,0x0C,scene_actor_id,scene_actor_id});
                    episode.events.push_back({static_cast<std::int32_t>(quantum),26,0x450,0x2B,scene_actor_id,scene_actor_id});
                }
            }else if(decision.admission!=ActorUpdateAdmission::SkipActor&&decision.admission!=ActorUpdateAdmission::DeleteActor) {
                error="Actor63 source update admission unavailable";return false;
            }
        }
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool build_castle_episode_event_environment(CastleEpisode& episode,
    ActorEventEnvironment& output,std::string& error) {
    error.clear();
    try {
        ActorEventEnvironment environment;
        environment.normal_head=episode.registry.head_actor_id;
        environment.special_head=episode.registry.special_head_actor_id;
        environment.normal_complete=environment.special_complete=true;
        for(auto& value:episode.registry.actors) {
            const auto& category=episode.categories.at(value.actor_id);
            environment.recipients.push_back({&value,category.mask,category.known});
        }
        for(auto& value:episode.registry.special_actors) {
            const auto& category=episode.categories.at(value.actor_id);
            environment.recipients.push_back({&value,category.mask,category.known});
        }
        output=std::move(environment);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool enqueue_castle_episode_event(const ActorEventRequest& request,std::uint64_t quantum,
    std::uint32_t source_byte,CastleEpisode& episode,ActorEventResult& output,std::string& error) {
    error.clear();
    try {
        ActorEventEnvironment environment;
        if(!build_castle_episode_event_environment(episode,environment,error))return false;
        const auto* parent=episode.parent_continuation_present&&episode.trigger_state.initialized
            ?find_native_actor(episode.registry,episode.trigger_state.actor_id):nullptr;
        if(episode.parent_completion_state.registered&&(!parent||parent->triggers.empty())) {
            error="Registered CutSceneTrigger completion owner/inbox unavailable";return false;
        }
        const auto before=parent&&!parent->triggers.empty()?parent->triggers[0][3]:0u;
        ActorEventResult result;
        if(enqueue_actor_event(episode.event_profile,request,environment,result,error)!=ActorEventStatus::Ok||!result.applied)return false;
        if(request.message==0xA5A000&&episode.parent_completion_state.registered&&
            parent&&before==0&&parent->triggers[0][3]==1) {
            auto& queued=episode.parent_completion_queue;
            queued.pending_source_observed=true;queued.observed_pending_count=1;
            queued.slot=0;queued.type=8;queued.raw_message=request.message;queued.recipient_actor_id=episode.trigger_state.actor_id;
            queued.enqueue_sequence=++episode.event_enqueue_sequence;
            queued.enqueue_owner={1,++episode.parent_snapshot_generation};queued.enqueue_receipt=result;
            episode.parent_completion_enqueue_quantum=quantum;
        }
        episode.event_results.push_back(result);
        episode.events.push_back({static_cast<std::int32_t>(quantum),44,static_cast<std::int32_t>(source_byte),
            request.opcode,episode.cutscene_actor_id,request.target_actor_id});
        output=result;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool dispatch_castle_episode_messages(const CastleHubLevelRecords& level,
    hp1_native::gameplay::Globals& globals,std::uint64_t quantum,CastleEpisode& episode,std::string& error) {
    error.clear();
    try {
        if(episode.camera_bindings.root_actor_id!=episode.message_profile.source_site().actor_id){
            error="Current root binding differs from qualified Harry message owner";return false;
        }
        auto& root=actor(episode,episode.camera_bindings.root_actor_id);
        if(validate_harry_message_owner(episode.message_profile,level,root,error)!=ActorMessageHandlerStatus::Ok)return false;
        for(const auto message:{0x1000u,0x2000u}) {
            const auto slot=message==0x1000u?12u:13u;
            if(root.triggers.at(slot)[3]==0)continue;
            ActorMessageHandlerResult result;
            const auto status=dispatch_harry_cutscene_message(episode.message_profile,level,root,globals,message,result,error);
            if(status==ActorMessageHandlerStatus::DispatchBlocked){error.clear();continue;}
            if(status!=ActorMessageHandlerStatus::Ok)return false;
            episode.message_results.push_back(result);
            episode.events.push_back({static_cast<std::int32_t>(quantum),static_cast<std::int32_t>(result.registration.callback.script_index),
                static_cast<std::int32_t>(result.registration.callback.word_offset*4),-1,root.actor_id,static_cast<std::int32_t>(message)});
        }
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} // namespace hp1native
