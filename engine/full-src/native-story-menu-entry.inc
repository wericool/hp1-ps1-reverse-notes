const NativeStoryMenuEntryReceipt* NativeColdSceneContext::source_story_menu_entry()const noexcept{
    return impl_&&impl_->mode13_entry.begun?&impl_->mode13_entry:nullptr;
}
template<class Entry>
bool NativeColdSceneContext::complete_retained_menu_main(RendererD3D11& renderer,const NativeMainModeSnapshot& mode,
    const NativeSceneReuseProfile& reuse,const NativeSceneReuseState& loaded,const ProcessFrameBudgetProfile& budget,
    const NativeMainCommonTailProfile& commonSource,OwnedProcessFrameBudget& process,SourceActorFrameClock& clock,
    NativeSourceViewState& view,Entry& r,std::uint64_t& sequence,std::string& error){
    if(loaded.loaded_keys!=r.loaded_keys){error="Retained menu loaded keys changed during entry";return false;}
    const auto probe=[&](NativeSceneReuseReceipt& receipt){
        NativeSceneReuseState after;
        if(!probe_native_scene_reuse(reuse,loaded,after,receipt,error))return false;
        if(!receipt.reuses_scene){error="Retained menu 26084 selected a fresh scene";return false;}
        if(process.snapshot().last_sequence>=UINT64_MAX-8||r.return_sequence>=UINT64_MAX-8||sequence>=UINT64_MAX-8){
            error="Retained menu source sequence exhausted";return false;}
        sequence=std::max({sequence,impl_->sequence(),process.snapshot().last_sequence+1,r.return_sequence+1});
        return clear_process_scene_reuse_fresh(budget,{true,0x26104,mode.process,sequence++},process,error);
    };
    if(!r.return_probe_returned){
        if(!probe(r.return_probe))return false;
        r.return_probe_returned=true;r.sequence=process.snapshot().last_sequence;
    }
    if(!r.pad_opened){
        auto* pad=renderer.source_pad_transport();
        if(!pad||!pad->open_loading(r.scene,r.ordinal,error))return false;
        r.pad_opened=true;
    }
    if(!r.entry_probe_returned){
        if(!probe(r.entry_probe))return false;
        r.entry_probe_returned=true;r.sequence=process.snapshot().last_sequence;
    }
    if(!r.common_returned){
        NativePresentationClockSnapshot sample;NativeMainCommonTailPlan common;
        sequence=std::max({sequence,impl_->sequence(),process.snapshot().last_sequence+1,view.sequence+1});
        if(!renderer.sample_source_presentation_clock(sample,error)||
           !plan_native_main_common_tail(commonSource,sequence,sample,clock,view.projection,process,common,error))return false;
        process=std::move(common.process);clock=common.clock.after;view.projection=common.projection.after;view.sequence=common.projection.sequence;
        impl_->main_actor_clock=r.clock=common.clock;impl_->main_projection=r.projection=common.projection;impl_->main_process_tail=r.common=common.receipt;
        r.sequence=common.receipt.fresh_sequence;r.common_returned=true;sequence=r.sequence+1;
    }
    error.clear();return true;
}
bool NativeColdSceneContext::begin_source_story_menu_entry(RendererD3D11& renderer,const NativeMainModeSnapshot& mode,
    OwnedProcessFrameBudget& process,SourceActorFrameClock& clock,const NativePrimaryInputState& input,NativeSourceViewState& view,
    NativeTitleProcessState& title,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Main13 needs active Load world";return false;}
    const auto& frame=impl_->mode6_frame;const auto& slot=impl_->mode6_slot_apply;const auto& p=process.snapshot();
    const auto* gpu=renderer.source_game_frame();const auto* order=renderer.source_graphics_ordering();auto& r=impl_->mode13_entry;
    if(!mode.known||!mode.awaiting_entry||mode.current!=13||mode.next!=13||mode.dispatch.enter!=0x268e4||
       !frame.post_returned||frame.post_failed||frame.post_result!=1||frame.post_current!=13||frame.post_next!=13||
       frame.process!=mode.process||frame.ordinal!=mode.last_load_ordinal||frame.scene!=impl_->scene_reference_owner||
       !impl_->mode6_entry.parent_returned||impl_->mode6_entry.scene!=frame.scene||impl_->mode6_entry.process!=frame.process||
       !slot.returned||slot.target!=native_menu_load_apply||slot.process!=frame.process||slot.scene!=frame.scene||
       slot.ordinal>frame.ordinal||slot.sequence>=frame.post_sequence||!impl_->progress.backup_known.all()||
       slot.plan.progress.backup!=impl_->progress.backup||!impl_->progression.returned||!impl_->gameplay_progress_known||
       !impl_->mode_camera_return.returned||impl_->mode_camera_return.ordinal!=frame.ordinal||impl_->frame_prefix.active||
       impl_->post_actor.active||!impl_->cpu_frame.published||impl_->cpu_frame.ordinal!=frame.ordinal||
       !p.initialized||p.process_id!=mode.process||p.step_open||p.loop_open||!clock.initialized||clock.owner!=mode.process||
       !input.initialized||input.owner!=mode.process||!view.known||!view.projection.known||view.process_id!=mode.process||
       !title.known||title.process!=mode.process||!gpu||!gpu->display_completed||!gpu->framebuffer_committed||
       gpu->cpu_ordinal+1!=frame.ordinal||!order||order->loading_binding||order->scene_owner!=frame.scene||
       renderer.source_game_frame_pending()||impl_->scene_heap_boundary.snapshot().reclaimed){
        error="Main13 needs 25104 bonus return, retained actors, selected save and closed process/pad/GPU";return false;
    }
    const bool previous=r.parent_returned&&r.main_budget.returned&&impl_->mode13_frame.post_returned&&
        !impl_->mode13_frame.post_failed&&impl_->mode13_frame.post_result==1&&impl_->mode13_frame.post_current==6&&
        impl_->mode13_frame.post_next==6&&impl_->mode13_frame.ordinal==impl_->mode6_entry.ordinal&&
        impl_->mode13_frame.post_sequence==impl_->mode6_entry.return_sequence&&frame.ordinal>impl_->mode6_entry.ordinal;
    if(r.begun&&!previous&&(r.failed||r.process!=mode.process||r.ordinal!=frame.ordinal||r.return_sequence!=frame.post_sequence||
       r.slot_sequence!=slot.sequence||r.scene!=frame.scene||r.pool_generation!=impl_->actor_pools.snapshot().generation)){
        error="Main13 retained invocation changed";return false;}
    if(r.prefix_returned&&!previous){error.clear();return true;}
    try{
        NativeSceneReuseProfile reuse;NativeMainCommonTailProfile common;ProcessFrameBudgetProfile budget;
        if(!qualify_native_story_menu_prefix(impl_->source_gam,error)||!prepare_native_scene_reuse(impl_->source_gam,reuse,error)||
           !prepare_native_main_common_tail(impl_->source_gam,common,error)||!prepare_process_frame_budget(impl_->source_gam,budget,error)||
           !renderer.require_source_loading_disabled_for_scene_entry(error)||!renderer.complete_source_draw_sync(error))return false;
        NativeSceneReuseState loaded;loaded.mode_known=true;loaded.mode=mode.current;
        if(!capture_native_scene_reuse_keys(impl_->finished.snapshot(),loaded,error))return false;
        if(!r.begun||previous){
            NativeSceneReuseState after;NativeSceneReuseReceipt proof;
            if(!probe_native_scene_reuse(reuse,loaded,after,proof,error))return false;
            if(!proof.reuses_scene){error="Main13 10230 selected a fresh map";return false;}
            if(previous){
                r={};impl_->mode13_frame={};impl_->last_story_ordinal=impl_->last_story_budget_sequence=0;
            }
            r.process=frame.process;r.scene=frame.scene;r.ordinal=frame.ordinal;r.return_sequence=frame.post_sequence;
            r.slot_sequence=slot.sequence;r.loaded_keys=loaded.loaded_keys;r.pool_generation=impl_->actor_pools.snapshot().generation;
            r.camera=impl_->mode_camera_return.camera_slot;r.heap_before=impl_->heap.snapshot().frontier;r.begun=true;
        }
        if(!complete_retained_menu_main(renderer,mode,reuse,loaded,budget,common,process,clock,view,r,sequence,error))return false;
        if(!r.colour_returned){
            NativeGraphicsColourPlan colour;if(!renderer.reset_source_background_colour_111cc(colour,error))return false;
            r.colour_returned=true;
        }
        NativePresentationClockSnapshot sample;SelectedProgressImage raw;std::array<std::uint32_t,4> saved;
        if(!renderer.sample_source_presentation_clock(sample,error)||!plan_native_story_menu_keys(impl_->progress,saved,raw,error))return false;
        sequence=std::max({sequence,impl_->sequence(),r.sequence+1});
        if(sequence==UINT64_MAX){error="268E4 source epoch exhausted";return false;}
        raw.last_sequence=sequence;auto owned=impl_->typed_save;
        if(!observe_selected_progress_image(raw,impl_->gameplay_progress,owned,error))return false;
        r.saved_keys=saved;r.stamp_77608=sample.counter_78afc;title.idle_known=true;
        title.idle_77608=r.stamp_77608;title.idle_source_sequence=title.sequence=sequence;
        impl_->typed_save=std::move(owned);impl_->progress=impl_->typed_save.snapshot();
        impl_->transition_globals.mode_78adc=0;impl_->transition_globals.known_78adc=true;impl_->transition_globals.last_sequence=sequence;
        r.prefix_returned=true;r.sequence=sequence++;error.clear();return true;
    }catch(const std::exception& ex){error=std::string("268E4 story entry: ")+ex.what();return false;}
}
