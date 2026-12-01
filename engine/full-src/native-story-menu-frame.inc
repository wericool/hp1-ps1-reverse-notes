const NativeStoryMenuFrameReceipt* NativeColdSceneContext::source_story_menu_frame()const noexcept{
    return impl_&&impl_->mode13_frame.entry_sequence?&impl_->mode13_frame:nullptr;
}
bool NativeColdSceneContext::begin_source_story_menu_frame(const NativeMainModeSnapshot& mode,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="277AC requires active retained world";return false;}
    const auto& entry=impl_->mode13_entry;const auto& cpu=impl_->cpu_frame;const auto& current=process.snapshot();
    if(!mode.known||mode.awaiting_entry||mode.current!=13||mode.dispatch.draw!=0x277ac||mode.dispatch.check!=0x25508||
       !entry.parent_returned||!entry.main_budget.returned||entry.process!=mode.process||entry.scene!=cpu.scene_owner||
       !cpu.begun||!cpu.story_menu_prefix||cpu.ordinal<=entry.ordinal||!cpu.budget_carried||
       !impl_->window_pad_prefix.returned||impl_->window_pad_prefix.ordinal!=cpu.ordinal||
       current.process_id!=entry.process||current.main_loop_entry_sequence!=entry.main_budget.sequence||current.step_open||current.loop_open){
        error="277AC requires actual 268E4 and this 10710";return false;}
    auto& frame=impl_->mode13_frame;
    if(frame.entry_sequence){
        if(frame.entry_sequence!=entry.main_budget.sequence||frame.process!=entry.process||frame.scene!=entry.scene||frame.ordinal!=cpu.ordinal){
            error="277AC pending frame changed";return false;}
    }else{
        if(!impl_->last_story_ordinal){
            std::ifstream source(impl_->source_gam,std::ios::binary);
            for(const auto& span:std::array<std::array<std::uint64_t,3>,3>{{{{0x277ac,0x279c8,4292441053782452290ull}},{{0x25508,0x2574c,4562346352563234595ull}},{{0x28734,0x28740,7303767697795949522ull}}}}){
                source.seekg(span[0]-0xf800);std::uint64_t hash=14695981039346656037ull;
                for(auto pc=span[0];pc<span[1];++pc){const auto byte=source.get();if(byte<0){error="277AC/25508 source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;}
                if(hash!=span[2]){error="277AC/25508 source differs";return false;}
            }
        }
        frame.entry_sequence=entry.main_budget.sequence;frame.ordinal=cpu.ordinal;frame.process=entry.process;frame.scene=entry.scene;
    }
    error.clear();return true;
}
bool NativeColdSceneContext::draw_source_story_choices(RendererD3D11& renderer,const NativePadWords& pad,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired){error="277AC choices require retained world";return false;}
    auto& f=impl_->mode13_frame;const auto& cpu=impl_->cpu_frame;
    if(!f.backdrop_returned||!f.backdrop_sequence||f.ordinal!=cpu.ordinal||f.scene!=cpu.scene_owner||!cpu.story_menu_prefix||cpu.published){
        error="277AC choices require returned 277C8/12660 before world";return false;}
    if(f.draw_sequence){error.clear();return true;}
    const auto& globals=impl_->transition_globals;const auto& progress=impl_->progress;
    if(pad.kind>=2&&(!progress.primary_known[0x578]||!globals.known_7ba38)){error="277AC cursor or bonus unknown";return false;}
    const auto cursor=progress.primary[0x578];const auto plan=plan_native_story_draw(pad.kind,cursor,globals.word_7ba38);
    const auto* common=game_strings();const auto* order=renderer.source_graphics_ordering();NativeGraphicsFrameScene scene;
    if(!common||!common->source_bytes||!order||!snapshot_source_frame_scene(scene,error)||order->scene_owner!=f.scene||
       order->revision!=cpu.ordering_revision||order->frame.index!=cpu.index||!order->frame.tables[cpu.index].known[0]){
        error="277AC choices lost source strings or current OT0";return false;}
    try{
        NativeSourcePictureProfile picture;
        if(!prepare_native_indexed_source_picture(impl_->source_gam,picture,error))return false;
        if(!impl_->save_draw_profile.ready()&&!prepare_native_save_slot_draw(impl_->source_gam,impl_->save_draw_profile,error))return false;
        if(!impl_->menu_text_profile.ready()&&!prepare_native_menu_text(impl_->source_gam,impl_->menu_text_profile,error))return false;
        if(!impl_->glyph_profile.ready()&&!prepare_native_finu_glyph(impl_->source_gam,impl_->glyph_profile,error))return false;
        auto ordering=order->frame;const auto revision=order->revision;auto storage=impl_->packet_storage;auto font=impl_->font;
        auto& buffer=storage.state_.buffers[cpu.index];FinuRegion packet{buffer.base,buffer.bytes,buffer.known};
        auto& head=ordering.tables[cpu.index].words[0];auto& arena=ordering.packet_cursors[cpu.index];unsigned strips=0;
        for(const auto& row:plan.pictures){
            NativeSourcePictureInput in;in.arguments_known=in.frame_known=true;in.depth=8;in.ordering_slot=0;in.width=256;in.height=80;
            in.source_x=row.source_x;in.source_y=420;in.screen_x=24;in.screen_y=row.screen_y;in.clut_x=512;in.clut_y=row.clut_y;
            in.semi_mode=row.semi;in.shade=row.shade;in.index=cpu.index;in.table=ordering.current_table;in.cursor=arena;in.head=head;in.packet=std::move(packet);
            NativeSourcePicturePlan rendered;if(!plan_native_indexed_source_picture(picture,in,rendered,error)||!rendered.returned)return false;
            arena=rendered.cursor;head=rendered.head;packet=std::move(rendered.packet);strips+=rendered.strips;
        }
        NativeFinuGlyphInput glyph;glyph.font=&font.snapshot();glyph.index=cpu.index;glyph.table_coordinate=ordering.current_table;
        glyph.frame_known=true;glyph.cursor=arena;glyph.head=head;glyph.buffer_base=buffer.base;glyph.buffer_bytes=unsigned(buffer.bytes.size());
        bool have_x=false,have_y=false;
        for(const auto& w:impl_->texture.snapshot().writes){
            if(w.address==0x78a88){glyph.font_x=w.value;have_x=true;}
            if(w.address==0x78a8c){glyph.font_y=w.value;have_y=true;}
        }
        glyph.coordinates_known=have_x&&have_y;
        NativeHudSpriteInput sprites;sprites.index=glyph.index;sprites.table_coordinate=glyph.table_coordinate;sprites.cursor=arena;
        sprites.head=head;sprites.frame_known=true;sprites.packet=std::move(packet);
        NativeSaveMenuDrawPlan text;
        if(!plan_native_save_menu_draw(impl_->save_draw_profile,impl_->menu_text_profile,impl_->glyph_profile,impl_->hud_frame_profile.sprite,
            glyph,sprites,{},plan.labels,*common,impl_->menu_pulse,text,error))return false;
        auto raw=progress;auto tables=globals;
        if(!native_progress_summary_339f8(raw,tables,error))return false;
        const auto epoch=std::max({sequence,impl_->sequence()+1,f.backdrop_sequence+1,font.snapshot().last_sequence+1});
        auto owned=impl_->typed_save;auto typed=impl_->gameplay_progress;auto allocation=impl_->gameplay_allocation;
        if(!bind_selected_progress_after_mode(impl_->progression,raw,epoch,owned,typed,allocation,error))return false;
        const auto packets=2ull*(strips+text.rendered.text.emitted);
        if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="277AC packet metadata exhausted";return false;}
        if(packets){++storage.state_.revision;storage.state_.emitted_packets+=packets;}
        buffer.bytes=std::move(text.packet.bytes);buffer.known=std::move(text.packet.known);
        arena=text.rendered.text.cursor;head=text.rendered.text.head;auto before=storage;auto commands=impl_->hud_glyph_commands;
        commands.insert(commands.end(),text.rendered.text.glyph_commands.begin(),text.rendered.text.glyph_commands.end());
        NativeFinuRuntimeAccess::font(font)=std::move(text.rendered.text.font);NativeFinuRuntimeAccess::font(font).last_sequence=epoch;
        if(!renderer.publish_source_font_ordering(scene,ordering,revision,error))return false;
        impl_->cpu_begin.after=ordering;impl_->cpu_before_storage=std::move(before);impl_->packet_storage=std::move(storage);
        impl_->cpu_frame.ordering_revision=renderer.source_graphics_ordering()->revision;impl_->font=std::move(font);
        impl_->hud_glyph_commands=std::move(commands);impl_->menu_pulse=text.rendered.pulse;
        impl_->transition_globals=std::move(tables);impl_->transition_globals.last_sequence=epoch;impl_->typed_save=std::move(owned);
        impl_->progress=impl_->typed_save.snapshot();impl_->gameplay_progress=std::move(typed);impl_->gameplay_allocation=allocation;
        if(plan.reset_text)impl_->save_menu.text_7d304=0;
        f.pad_kind=pad.kind;f.cursor=cursor;f.pictures=unsigned(plan.pictures.size());f.strips=strips;f.labels=text.labels;f.glyphs=text.rendered.text.emitted;
        f.world_call_pc=0x2799c;f.draw_sequence=epoch;sequence=epoch+1;error.clear();return true;
    }catch(const std::exception& e){error=std::string("277AC drawing: ")+e.what();return false;}
}
bool NativeColdSceneContext::complete_source_story_check(const NativeMainModeSnapshot& mode,const OwnedProcessFrameBudget& process,
    const NativePrimaryInputState& input,NativeTitleProcessState& title,NativeSourceViewState& view,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired){error="25508 requires retained world";return false;}
    auto& f=impl_->mode13_frame;auto& g=impl_->transition_globals;const auto& entry=impl_->mode13_entry;
    if(!title.known||title.process!=mode.process||mode.awaiting_entry||mode.current!=13||mode.dispatch.check!=0x25508||!f.world_tail.world_returned||!f.draw_sequence||
       mode.process!=f.process||process.snapshot().process_id!=mode.process||f.scene!=impl_->scene_reference_owner||f.ordinal!=impl_->cpu_frame.ordinal||
       !input.auxiliary_reset_known||input.owner!=f.process||!g.callback_known||!view.known||view.process_id!=f.process||
       process.snapshot().step_open||process.snapshot().loop_open){error="25508 requires same-frame 2799C/27028 and known input";return false;}
    if(f.post_failed){error="25508 stopped during child publication";return false;}
    if(f.post_returned){error.clear();return true;}
    const auto pressed=input.auxiliary_reset_words[1];auto raw=impl_->progress;
    if((g.callback_789cc&&!g.fade_known[0])||(!g.callback_789cc&&(pressed&0x4050)&&!raw.primary_known[0x578])||
        (!g.callback_789cc&&(pressed&0x4000)&&raw.primary[0x578]==1&&!g.known_7ba38)){
        error="25508 reached an unknown fade, cursor or bonus flag";return false;}
    const auto plan=plan_native_story_check(g.callback_789cc,g.fade[0],pressed,raw.primary[0x578],g.word_7ba38,mode.next);
    const auto at=std::max({sequence,impl_->sequence()+1,f.draw_sequence+1,process.snapshot().last_sequence+1});
    auto owned=impl_->typed_save;auto typed=impl_->gameplay_progress;auto allocation=impl_->gameplay_allocation;
    if(plan.restore){
        const auto& keys=entry.saved_keys;
        raw.primary[1]=std::uint8_t(keys[0]);raw.primary[2]=std::uint8_t(keys[1]);raw.primary[4]=std::uint8_t(keys[2]);
        raw.primary[5]=std::uint8_t(keys[2]>>8);raw.primary[3]=std::uint8_t(keys[3]);
        for(unsigned j=1;j<=5;++j)raw.primary_known.set(j);
    }else if(!plan.sounds.empty()&&!plan.fade){
        raw.primary[0x578]=std::uint8_t(plan.cursor);raw.primary_known.set(0x578);
    }
    const bool changed=plan.restore||(!plan.sounds.empty()&&!plan.fade);
    if(changed&&!bind_selected_progress_after_mode(impl_->progression,raw,at,owned,typed,allocation,error))return false;
    if(plan.fade){
        if(!impl_->transition_profile.ready()&&!prepare_native_scene_transition(impl_->source_gam,impl_->transition_profile,error))return false;
        if(!begin_source_mode_post_fade(view,at,error))return false;
    }
    for(const auto& request:plan.sounds){
        const std::array<unsigned,3> stores=request.up?std::array<unsigned,3>{0x25624,0x25630,0x2563c}:std::array<unsigned,3>{0x256a4,0x256b0,0x256bc};
        AudioMenuSoundReceipt sound;
        if(!impl_->audio.stage_source_title_menu_store(stores[0],0x7b5c0,4,9,error)||
           !impl_->audio.stage_source_title_menu_store(stores[1],0x7b5ce,2,0xffff,error)||
           !impl_->audio.stage_source_title_menu_store(stores[2],0x7b5d0,4,127,error)||
           !impl_->audio.select_source_title_menu_sound(request.kind,error)||
           !impl_->audio.enqueue_source_menu_sound(request.kind,sound,error,{},true)){f.post_failed=true;return false;}
    }
    if(changed){
        impl_->typed_save=std::move(owned);impl_->progress=impl_->typed_save.snapshot();
        impl_->gameplay_progress=std::move(typed);impl_->gameplay_allocation=allocation;
    }
    if(plan.back){
        title.load_request_known=true;title.load_request_7847c=1;title.sequence=at;
        impl_->save_menu.gp_e84=1;
    }
    f.pressed=pressed;f.restored=plan.restore;if(plan.restore)f.restored_keys=entry.saved_keys;
    f.post_current=plan.restore?plan.next:mode.current;f.post_next=plan.next;f.post_result=plan.restore?1:0;
    f.post_sequence=at;f.post_returned=true;sequence=at+1;
    std::printf("SOURCE_MAIN13_CHECK ordinal=%llu cursor=%u pictures=%u labels=%u glyphs=%u pressed=%04X current=%u next=%u return=%u restore=%u\n",
        static_cast<unsigned long long>(f.ordinal),f.cursor,f.pictures,f.labels,f.glyphs,pressed,f.post_current,f.post_next,f.post_result,f.restored);
    error.clear();return true;
}
