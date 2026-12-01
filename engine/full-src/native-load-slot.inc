const NativeLoadSlotReceipt* NativeColdSceneContext::source_load_slot_apply()const noexcept{
    return impl_&&impl_->mode6_slot_apply.staged?&impl_->mode6_slot_apply:nullptr;
}
bool NativeColdSceneContext::complete_source_load_slot(RendererD3D11& renderer,NativeAudioOptions& audio,
    std::array<std::int32_t,2>& display,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Load slot needs the current menu world";return false;}
    const auto& frame=impl_->mode6_frame;const auto& pending=impl_->mode6_menu_draw;const auto& draw=pending.receipt;
    if(!pending.staged||!pending.visual_published||!frame.backdrop_returned||draw.process!=frame.process||
       draw.ordinal!=frame.ordinal||draw.scene!=frame.scene||draw.backdrop_sequence!=frame.backdrop_sequence||
       !draw.sequence||!frame.ordinal||!impl_->gameplay_progress_known||!impl_->progression.returned||
       impl_->save_menu.slot!=draw.selected_slot||!impl_->progress.generation||draw.calls.calls.empty()){
        error="Load slot requires the current published draw, slot and progress";return false;}
    const auto& call=draw.calls.calls.back();
    const bool merge=call.pc==native_menu_merge_tables;
    if(merge?(draw.state_before!=34||draw.state_after!=15):
       (call.pc!=native_menu_load_apply||draw.state_before!=13||
        call.a[0]!=(impl_->save_menu.gp_e8c!=0?1u:0u)||draw.state_after!=(call.a[0]?34u:25u))){
        error="Load slot did not receive the actual state13/state34 tail";return false;}
    auto& owned=impl_->mode6_slot_apply;
    if(owned.staged&&owned.ordinal!=frame.ordinal){
        if(!owned.returned||owned.process!=frame.process||owned.scene!=frame.scene||frame.ordinal<=owned.ordinal){
            error="Load slot still owns an incomplete earlier child";return false;}
        owned={};
    }
    if(owned.staged&&(owned.target!=call.pc||owned.slot!=draw.selected_slot||owned.process!=frame.process||
       owned.scene!=frame.scene||(owned.draw_sequence!=draw.sequence&&!(owned.returned&&owned.sequence==draw.sequence)))){
        error="Load slot lost its pending call identity";return false;}
    if(owned.returned){sequence=std::max(sequence,owned.sequence+1);error.clear();return true;}
    try{
        if(!owned.staged){
            if(!qualify_native_slot_load_source(impl_->source_gam,error))return false;
            NativeLoadSlotReceipt next;next.process=frame.process;next.scene=frame.scene;next.ordinal=frame.ordinal;
            next.draw_sequence=draw.sequence;next.slot=draw.selected_slot;next.target=call.pc;
            if(merge){
                next.plan.progress=impl_->progress;next.plan.globals=impl_->transition_globals;
                if(!plan_native_load_merge_33bac(next.plan.progress,next.plan.globals,error))return false;
            }else if(!plan_native_load_slot_33c34(impl_->save_slots,next.slot,call.a[0]!=0,impl_->progress,
                      impl_->transition_globals,next.plan,error))return false;
            const auto prior=std::max({draw.sequence,impl_->progress.last_sequence,impl_->transition_globals.last_sequence,
                impl_->sequence(),sequence});
            if(prior>=UINT64_MAX-2){error="Load slot sequence exhausted";return false;}
            next.owned=impl_->typed_save;
            // Keep the five existing 16D58 cursors until the fresh gameplay entry.
            // Re-observe the actual loaded bytes against those same current cursors.
            next.sequence=prior+1;
            if(!bind_selected_progress_after_mode(impl_->progression,next.plan.progress,next.sequence,next.owned,
                 next.typed,next.allocation,error))return false;
            next.plan.globals.last_sequence=next.sequence;next.staged=true;owned=std::move(next);
        }
        if(!merge&&!owned.offsets_stored){
            if(!renderer.store_source_load_slot_offset(owned.plan.display,error))return false;
            display={{std::int32_t(owned.plan.display[0]),std::int32_t(owned.plan.display[1])}};owned.offsets_stored=true;
        }
        while(owned.completed_options<owned.plan.option_count){
            if(owned.completed_options==4&&owned.plan.display_between_groups&&!owned.display_applied){
                if(!renderer.apply_source_display_offset(error))return false;
                owned.display_applied=true;
            }
            const auto n=owned.completed_options;
            if(!enqueue_source_audio_option(owned.plan.options[n],owned.option_returns[n],error))return false;
            ++owned.completed_options;
        }
        impl_->typed_save=std::move(owned.owned);impl_->progress=impl_->typed_save.snapshot();
        impl_->gameplay_progress=std::move(owned.typed);impl_->gameplay_allocation=owned.allocation;
        impl_->transition_globals=owned.plan.globals;
        if(!merge)audio=owned.plan.audio;
        owned.returned=true;sequence=std::max(sequence,owned.sequence+1);error.clear();return true;
    }catch(const std::exception& e){error=std::string("318B8 selected slot: ")+e.what();return false;}
}
