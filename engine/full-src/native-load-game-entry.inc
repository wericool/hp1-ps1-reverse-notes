struct NativeSelectedGameReturn {
    std::uint64_t process=0,ordinal=0,post_sequence=0;
    std::uint32_t scene=0;
};
bool NativeColdSceneContext::describe_source_selected_game_return(const NativeMainModeSnapshot& mode,
    NativeSelectedGameReturn& out,std::string& error)const{
    if(!impl_||impl_->native_retired||impl_->resource_only||!mode.known||!mode.awaiting_entry||mode.current!=3||mode.next!=3){
        error="Selected-game return needs active Main requesting gameplay";return false;
    }
    const auto& load=impl_->mode6_frame;const auto& entered=impl_->mode6_entry;const auto& slot=impl_->mode6_slot_apply;
    if(!entered.parent_returned||!load.post_returned||load.post_failed||load.post_result!=1||!load.post_sequence||
       load.process!=mode.process||entered.process!=load.process||entered.scene!=load.scene||load.scene!=impl_->scene_reference_owner||
       mode.last_load_ordinal!=load.ordinal||!slot.returned||slot.target!=native_menu_load_apply||
       slot.process!=load.process||slot.scene!=load.scene||slot.ordinal>load.ordinal||slot.sequence>=load.post_sequence){
        error="Selected-game return lost the matching Load and occupied-slot receipts";return false;
    }
    if(load.post_current==3&&load.post_next==3){
        out={load.process,load.ordinal,load.post_sequence,load.scene};error.clear();return true;
    }
    const auto& entry=impl_->mode13_entry;const auto* story=source_story_menu_frame();
    if(load.post_current!=13||load.post_next!=13||!entry.parent_returned||entry.process!=load.process||entry.scene!=load.scene||
       entry.slot_sequence!=slot.sequence||entry.ordinal!=load.ordinal||entry.return_sequence!=load.post_sequence||
       !story||!story->post_returned||story->post_failed||story->post_result!=1||story->post_current!=3||story->post_next!=3||
       story->process!=mode.process||story->scene!=entry.scene||story->ordinal<=entry.ordinal||
       mode.last_story_ordinal!=story->ordinal||story->post_sequence<=entry.parent_sequence||story->restored_keys!=entry.saved_keys){
        error="Selected-game return needs the completed Story 25508 and its own saved location";return false;
    }
    const auto& p=impl_->progress;
    for(unsigned b=1;b<=5;++b)if(!p.primary_known[b]){error="Story returned unknown gameplay key";return false;}
    if(p.primary[1]!=entry.saved_keys[0]||p.primary[2]!=entry.saved_keys[1]||
       (unsigned(p.primary[4])|(unsigned(p.primary[5])<<8))!=entry.saved_keys[2]||p.primary[3]!=entry.saved_keys[3]){
        error="25508 gameplay location differs from retained 268E4 location";return false;}
    out={story->process,story->ordinal,story->post_sequence,story->scene};error.clear();return true;
}
bool NativeColdSceneContext::begin_source_loaded_game(RendererD3D11& renderer,const NativeMainModeSnapshot& mode,
    const OwnedProcessFrameBudget& process,const SourceActorFrameClock& clock,const NativePrimaryInputState& input,
    const NativeSourceViewState& view,NativeMode3ReturnEntryReceipt& out,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Main10230 needs the active Load menu";return false;}
    NativeSelectedGameReturn frame;if(!describe_source_selected_game_return(mode,frame,error))return false;
    const auto& slot=impl_->mode6_slot_apply;const auto& p=process.snapshot();
    const auto* gpu=renderer.source_game_frame();const auto* order=renderer.source_graphics_ordering();auto* pad=renderer.source_pad_transport();
    if(!impl_->progression.returned||
       !impl_->gameplay_progress_known||slot.plan.progress.backup!=impl_->progress.backup||
       slot.plan.progress.backup_known!=impl_->progress.backup_known||!impl_->progress.backup_known.all()||
       !impl_->cpu_frame.published||impl_->cpu_frame.ordinal!=frame.ordinal||impl_->frame_prefix.active||impl_->post_actor.active||
       !p.initialized||p.process_id!=mode.process||p.step_open||p.loop_open||!clock.initialized||clock.owner!=mode.process||
       !input.initialized||input.owner!=mode.process||!view.known||!view.projection.known||view.process_id!=mode.process||
       !gpu||!gpu->display_completed||!gpu->framebuffer_committed||gpu->cpu_ordinal+1!=frame.ordinal||
       !pad||!order||order->loading_binding||order->scene_owner!=frame.scene||renderer.source_game_frame_pending()){
        error="Main10230 needs this returned 25104, selected 33C34 and closed CPU/GPU/process";return false;
    }
    if(out.attempted&&(out.process!=mode.process||out.ordinal!=frame.ordinal||out.old_scene!=frame.scene||
       out.return_sequence!=frame.post_sequence||out.load_slot_sequence!=slot.sequence)){
        error="Main10230 cannot replace a different selected-save return";return false;}
    if(out.load_heap_returned){error.clear();return true;}
    try{
        FrontEndHeapProfile heap_source;NativeSceneReuseProfile reuse_source;
        if(!prepare_front_end_heap(impl_->source_gam,heap_source,error)||!prepare_native_scene_reuse(impl_->source_gam,reuse_source,error)||
           !renderer.require_source_loading_disabled_for_scene_entry(error)||!renderer.complete_source_draw_sync(error))return false;
        NativeSceneReuseState current,after;current.mode_known=true;current.mode=mode.current;
        NativeSceneReuseReceipt probe;
        if(!probe_native_scene_reuse(reuse_source,current,after,probe,error))return false;
        if(probe.reuses_scene){error="Main10230 selected the retained branch";return false;}
        // Preflight 10054/10058 on copies before retiring any live resources.
        if(frame.post_sequence==UINT64_MAX||p.last_sequence==UINT64_MAX){error="Main10230 source sequence exhausted";return false;}
        const auto heap_epoch=std::max({impl_->sequence(),frame.post_sequence+1,p.last_sequence+1});
        auto heap=impl_->heap;auto boundary=impl_->scene_heap_boundary;
        if(!reclaim_native_scene_heap_boundary(heap_source,reuse_source,current,heap_epoch,heap,boundary,error))return false;
        if(!out.attempted){
            out.process=mode.process;out.ordinal=frame.ordinal;out.return_sequence=frame.post_sequence;out.old_scene=frame.scene;
            out.load_slot_sequence=slot.sequence;out.heap_before=impl_->heap.snapshot().frontier;out.attempted=true;
        }
        if(!out.audio_retired){
            out.phase="Main10240 detach callbacks and 4C63C retire active menu audio";
            NativeAudioShutdownReceipt shutdown;NativeSourceRetirementReceipt retirement;
            if(!stop_native_text_speech(error)||!impl_->audio.shutdown_source_main_audio(shutdown,error)||
               !impl_->audio.inspect_source_retirement(retirement,error))return false;
            out.audio_retired=true;
        }
        out.phase="Main10258 open loading pad";
        if(!pad->open_loading(frame.scene,frame.ordinal,error))return false;
        impl_->heap=std::move(heap);impl_->scene_heap_boundary=std::move(boundary);
        out.heap_reclaimed=impl_->heap.snapshot().frontier;out.load_heap_returned=true;
        out.phase="Main10058 returned; fresh common load pending";
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Main selected-save return: ")+ex.what();return false;}
}
bool NativeColdSceneContext::prepare_source_mode3_return_prefix(const NativeColdSceneInputs& platform,RendererD3D11& renderer,
    const NativeMainModeSnapshot& mode,const ModeProgressionState& cursors,const OwnedSelectedProgressImage& typed_image,
    NativeColdSceneContext& candidate,NativeSourceViewState& view,SourceActorFrameClock& clock,OwnedProcessFrameBudget& process,
    NativeMode3ReturnEntryReceipt& out,std::string& error){
    if(!impl_||&candidate==this||impl_->native_retired||!out.audio_retired||!out.return_sequence||
       !mode.known||!mode.awaiting_entry||mode.current!=3||mode.next!=3||out.process!=mode.process||
       out.old_scene!=impl_->scene_reference_owner||!impl_->scene_heap_boundary.snapshot().reclaimed||
       (out.common_prepared?(!candidate.impl_||candidate.impl_->common_from_owner!=impl_.get()||
        candidate.impl_->common_request_sequence!=out.return_sequence):bool(candidate.impl_))){
        error="Mode3 needs the same returned Main, retired audio and reclaimed heap";return false;
    }
    if(out.picture_returned){error.clear();return true;}
    try{
        NativeSceneReuseProfile reuseSource;NativeMainCommonTailProfile commonSource;
        NativeSceneEntryOrderProfile entrySource;ModeProgressionProfile progressionSource;
        if(!prepare_native_scene_reuse(impl_->source_gam,reuseSource,error)||
           !prepare_native_main_common_tail(impl_->source_gam,commonSource,error)||
           !prepare_native_scene_entry_order(impl_->source_gam,entrySource,error)||
           !prepare_mode_progression(impl_->source_gam,progressionSource,error))return false;
        const auto reclaim_epoch=impl_->scene_heap_boundary.snapshot().reclaim_sequence;
        if(!reclaim_epoch||reclaim_epoch==UINT64_MAX||process.snapshot().last_sequence==UINT64_MAX||view.sequence==UINT64_MAX){
            error="Mode3 common entry epoch exhausted";return false;
        }
        if(!out.common_prepared){
            auto next=std::make_unique<Impl>();next->resource_only=true;next->progress=impl_->progress;
            next->world_text=impl_->world_text;next->source_gam=impl_->source_gam;next->source_wad=impl_->source_wad;
            auto load=platform;load.language.mode_known=load.texture.mode_known=load.finish.mode_known=true;
            load.language.mode=load.texture.mode=load.finish.mode=3;
            load.language.load_gate_known=impl_->language.snapshot().load_gate_known;load.language.load_gate=impl_->language.snapshot().load_gate;
            const char* phase="common preparation";out.phase="Main10060..10104 Continue common preparation";
            if(!next->prepare_common_resources(impl_->source_gam,impl_->source_wad.parent_path(),load,renderer,impl_.get(),&phase,error)){
                error=std::string(phase)+": "+error;return false;
            }
            NativePresentationClockSnapshot sample;NativeMainCommonTailPlan common;
            if(!renderer.sample_source_presentation_clock(sample,error)||
               !plan_native_main_common_tail(commonSource,std::max({next->sequence(),reclaim_epoch+1,view.sequence+1,process.snapshot().last_sequence+1}),
                   sample,clock,view.projection,process,common,error))return false;
            next->main_actor_clock=common.clock;next->main_projection=common.projection;next->main_process_tail=common.receipt;
            next->common_preparation_sequence=common.receipt.fresh_sequence;next->common_from_owner=impl_.get();
            next->common_request_sequence=out.return_sequence;
            process=std::move(common.process);clock=common.clock.after;view.projection=common.projection.after;view.sequence=common.projection.sequence;
            out.common_sequence=common.receipt.fresh_sequence;out.common_heap=next->heap.snapshot().frontier;out.common_prepared=true;
            candidate.impl_=std::move(next);
        }
        if(!out.prelude_returned){
            out.phase="264F4 actual restored-save16D58 prelude";
            NativeMode3LoadingPrelude prelude;
            if(!plan_native_mode3_loading_prelude(entrySource,progressionSource,reuseSource,impl_->progress,cursors,
                impl_->transition_globals.known_78adc,impl_->transition_globals.mode_78adc,prelude,error))return false;
            auto owned=typed_image;hp1_native::gameplay::ProgressState typed;hp1_native::gameplay::ProgressAllocation allocation;
            const auto preludeSequence=std::max({candidate.impl_->sequence(),impl_->sequence(),process.snapshot().last_sequence+1});
            if(!bind_selected_progress_after_mode(prelude.progression,impl_->progress,preludeSequence,owned,typed,allocation,error))return false;
            NativeSceneLoadPreludeReceipt prepared;prepared.known=true;prepared.generation=impl_->progress.generation;prepared.sequence=preludeSequence;
            prepared.raw_77848=prelude.raw_77848;prepared.raw_7784a=prelude.raw_7784a;prepared.next_source_pc=0x265ec;
            impl_->typed_save=owned;impl_->progress=owned.snapshot();impl_->gameplay_progress=typed;impl_->gameplay_allocation=allocation;
            impl_->progression=prelude.progression;impl_->progression_input=prelude.input;impl_->gameplay_progress_known=true;
            impl_->scene_load_preparation=prepared;candidate.impl_->progress=impl_->progress;
            out.target=prelude.target;out.prelude_sequence=preludeSequence;out.prelude_returned=true;
            candidate.impl_->loading_caller.prelude=std::move(prelude);
        }
        auto& pending=candidate.impl_->loading_caller;
        out.phase="264F4/26084/26120 loading picture";
        if(!out.loading_serial){
            NativeLoadingCallerSnapshot caller;
            if(!renderer.prepare_source_world_loading_caller(impl_->source_gam,pending.prelude,impl_->scene_load_preparation,
                impl_->scene_reference_owner,out.return_sequence,caller,error))return false;
            pending=std::move(caller);out.loading_serial=pending.serial;
        }
        if(!out.return_picture_published){
            NativeLoadingBackdropPlan picture;
            if(!renderer.plan_source_loading_backdrop(impl_->source_gam,out.target,impl_->finished.snapshot(),picture,error)||
               !candidate.publish_loading_backdrop_plan(picture,renderer,error))return false;
            out.return_picture_published=true;
        }
        if(!renderer.finish_source_loading_caller_prefix(impl_->source_gam,pending,error))return false;
        impl_->loading_caller=pending;out.picture_heap=candidate.impl_->heap.snapshot().frontier;out.picture_returned=true;
        impl_->mode3_return_process=mode.process;impl_->mode3_return_sequence=out.return_sequence;
        out.phase="Mode3 loading prefix returned;17754 pending";
        std::printf("SOURCE_MODE3_RETURN_PREFIX process=%llu ordinal=%llu UI_scene=%u donor_scene=%u return_sequence=%llu common=%llu prelude=%llu heap_before=%u reclaimed=%u common_heap=%u picture_heap=%u caller=%llu target=%u,%u,%u,%u same_heap=1 same_Main_owner=1 source16D58_calls=1 actor_bootstrap=0 Main_ack=0\n",
            static_cast<unsigned long long>(out.process),static_cast<unsigned long long>(out.ordinal),out.old_scene,out.donor_scene,
            static_cast<unsigned long long>(out.return_sequence),static_cast<unsigned long long>(out.common_sequence),static_cast<unsigned long long>(out.prelude_sequence),
            out.heap_before,out.heap_reclaimed,out.common_heap,out.picture_heap,static_cast<unsigned long long>(out.loading_serial),
            out.target[0],out.target[1],out.target[2],out.target[3]);
        error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::prepare_source_loaded_game_prefix(const NativeColdSceneInputs& platform,RendererD3D11& renderer,
    const NativeMainModeSnapshot& mode,NativeColdSceneContext& candidate,NativeSourceViewState& view,SourceActorFrameClock& clock,
    OwnedProcessFrameBudget& process,NativeMode3ReturnEntryReceipt& out,std::string& error){
    NativeSelectedGameReturn frame;
    if(!describe_source_selected_game_return(mode,frame,error))return false;
    if(!out.load_heap_returned||out.load_slot_sequence!=impl_->mode6_slot_apply.sequence||
       out.return_sequence!=frame.post_sequence||out.ordinal!=frame.ordinal||out.process!=frame.process){
        error="Mode3 prefix requires the same returned slot and reclaimed scene";return false;}
    return prepare_source_mode3_return_prefix(platform,renderer,mode,impl_->progression.state,impl_->typed_save,
        candidate,view,clock,process,out,error);
}
bool NativeColdSceneContext::owns_source_mode3_return(const NativeMainModeSnapshot& mode,const NativeColdSceneContext* retired,
    const NativeColdSceneContext& candidate,const NativeMode3ReturnEntryReceipt& out,std::string& error)const{
    if(!impl_||!candidate.impl_||&candidate==this||impl_->native_retired||!mode.known||!mode.awaiting_entry||
       mode.current!=3||mode.next!=3||!out.picture_returned||out.process!=mode.process||out.old_scene!=impl_->scene_reference_owner||
       out.process!=impl_->mode3_return_process||out.return_sequence!=impl_->mode3_return_sequence){
        error="Mode3 return lost its active source, private candidate or Main receipt";return false;
    }
    if(retired){
        if(!retired->impl_||retired==this||retired==&candidate||!retired->impl_->native_retired||out.load_slot_sequence||
           !impl_->resource_only||impl_->finished.snapshot().mode!=8||out.donor_scene!=retired->impl_->scene_reference_owner||
           out.ordinal!=mode.last_mode8_ordinal||out.ordinal!=impl_->mode8_frame.ordinal){
            error="Mode3 Continue lost its original Game Over process predecessor";return false;
        }
    }else{
        NativeSelectedGameReturn frame;
        if(!describe_source_selected_game_return(mode,frame,error))return false;
        if(out.donor_scene||!out.load_heap_returned||out.load_slot_sequence!=impl_->mode6_slot_apply.sequence||
           frame.process!=out.process||frame.scene!=out.old_scene||frame.post_sequence!=out.return_sequence||frame.ordinal!=out.ordinal){
            error="Mode3 Load needs its admitted process and source return";return false;}
    }
    error.clear();return true;
}
