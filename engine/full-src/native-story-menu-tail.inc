bool NativeColdSceneContext::advance_source_story_menu_entry_tail(RendererD3D11& renderer,OwnedProcessFrameBudget& process,
    NativeTitleProcessState& title,NativeSourceViewState& view,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Main13 needs the retained world";return false;}
    auto& r=impl_->mode13_entry;
    if(!r.prefix_returned||!r.common_returned||r.failed||r.process!=process.snapshot().process_id||
       r.scene!=impl_->scene_reference_owner||r.pool_generation!=impl_->actor_pools.snapshot().generation||
       process.snapshot().step_open||process.snapshot().loop_open||!title.known||title.process!=r.process||
       !view.known||view.process_id!=r.process){error="Main13 lost retained 26974 process or scene";return false;}
    if(r.main_budget.returned){error.clear();return true;}
    try{
        NativeTitlePicturesProfile pictures;FrontEndHeapProfile heapSource;ProcessFrameBudgetProfile budget;NativeSceneReuseProfile reuse;
        const auto& gam=impl_->source_gam;
        if(!prepare_native_title_pictures(gam,pictures,error)||!prepare_front_end_heap(gam,heapSource,error)||
           !prepare_process_frame_budget(gam,budget,error)||!prepare_native_scene_reuse(gam,reuse,error))return false;
        const auto epoch=[&](){sequence=std::max({sequence,impl_->sequence(),process.snapshot().last_sequence+1,
            impl_->heap.snapshot().last_sequence+1,r.sequence+1,view.sequence+1,title.sequence+1});return sequence++;};
        if(!r.background_returned){
            if(!advance_retained_menu_background(13,r,renderer,process,title,view,sequence,error)||
               !renderer.finish_source_retained_background_caller(*this,13,r.background_caller,error))return false;
            impl_->loading_caller=r.background_caller;r.background_returned=true;r.sequence=epoch();
        }
        if(!r.hud_returned){
            const auto at=epoch();if(!execute_source_hud_boot(process,at,error))return false;
            view.word_77610=0;view.sequence=at;r.hud_sequence=r.sequence=at;r.hud_returned=true;
        }
        if(!r.pictures_returned){
            const auto at=epoch();if(!prepare_retained_menu_pictures(13,r,process,title,pictures,heapSource,budget,at,sequence,error))return false;
            r.sequence=r.pictures_sequence;
        }
        if(!r.waits[0].returned){
            const auto at=epoch();if(!renderer.wait_source_story_menu_vblank(gam,*this,at,r.waits[0],error))return false;r.sequence=at;
        }
        if(!r.mesh_returned){
            const auto at=epoch();if(!birth_native_story_mesh(gam,heapSource,at,impl_->heap,r.story_vectors,r.story_projected,error))return false;
            r.mesh_sequence=r.sequence=at+1;r.mesh_returned=true;sequence=at+2;
        }
        if(!r.resume_returned){
            NativeSceneReuseState before,after;NativeSceneReuseReceipt resumed;before.pause_wrapper_known=title.pause_wrapper_known;
            before.pause_wrapper_gp584=title.pause_wrapper_77b7c;before.fresh_known=process.snapshot().fresh_known;before.fresh_7d36c=process.snapshot().fresh_7d36c;
            if(!resume_native_retained_scene(reuse,before,after,resumed,error))return false;
            if(resumed.resume_audio&&!enqueue_source_audio_pause(false,error))return false;
            title.pause_wrapper_77b7c=after.pause_wrapper_gp584;title.sequence=r.resume_sequence=r.sequence=epoch();
            r.resume_wrapper=std::move(resumed);r.resume_returned=true;
        }
        if(!r.parent_returned){r.parent_sequence=r.sequence=epoch();r.parent_returned=true;}
        if(!process.snapshot().fresh_known||process.snapshot().fresh_7d36c){error="Main13 fresh0 required before 101B0";return false;}
        NativePresentationClockSnapshot sample;NativeMainFrameBudgetPlan plan;
        if(!renderer.sample_source_presentation_clock(sample,error)||!plan_native_main_frame_budget(budget,epoch(),sample,process,plan,error))return false;
        process=std::move(plan.process);impl_->main_frame_budget=r.main_budget=plan.receipt;r.sequence=plan.receipt.sequence;sequence=std::max(sequence,r.sequence+1);
        std::printf("SOURCE_MAIN13_ENTRY_RETURN process=%llu ordinal=%llu scene=%u reuse=%u hud=%u pictures=%u wait=%X vectors=%X projected=%X resume_audio=%u heap=%u budget=%u sequence=%llu pending=277AC\n",
            static_cast<unsigned long long>(r.process),static_cast<unsigned long long>(r.ordinal),r.scene,r.background_probe.reuses_scene,r.hud_returned,
            r.pictures_returned,r.waits[0].source_call,r.story_vectors.coordinate,r.story_projected.coordinate,r.resume_wrapper.resume_audio,
            impl_->heap.snapshot().frontier,process.snapshot().budget,static_cast<unsigned long long>(r.sequence));
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Main13 entry tail: ")+ex.what();return false;}
}
