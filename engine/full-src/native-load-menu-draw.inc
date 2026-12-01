const NativeLoadMenuDrawReceipt* NativeColdSceneContext::source_load_menu_318b8()const noexcept {
    return impl_&&impl_->mode6_menu_draw.receipt.returned?&impl_->mode6_menu_draw.receipt:nullptr;
}
bool NativeColdSceneContext::complete_source_load_menu_318b8(RendererD3D11& renderer,OwnedProcessFrameBudget& process,
    NativePrimaryInputState& input,NativePadWords& pad,NativeSaveFileMenuBackend& backend,NativeAudioOptions& audio,
    std::array<std::int32_t,2>& display,std::uint64_t& sequence,std::string& error) {
    if(!impl_||impl_->native_retired){error="318B8 requires its retained world";return false;}
    const auto& frame=impl_->mode6_frame;
    const auto& cpu=impl_->cpu_frame;
    auto& pending=impl_->mode6_menu_draw;
    auto& receipt=pending.receipt;
    if(!frame.world_tail.world_returned||!frame.backdrop_returned||!frame.backdrop_sequence||
       !impl_->mode6_entry.menu_returned||!frame.process||frame.process!=process.snapshot().process_id||
       frame.scene!=cpu.scene_owner||frame.ordinal!=cpu.ordinal||!cpu.published||
       !input.initialized||input.owner!=frame.process||!input.auxiliary_reset_known||
       !impl_->primary_input.known||impl_->primary_input.owner!=input.owner||
       input.lifetime!=impl_->primary_input.lifetime||!impl_->transition_globals.callback_known||backend.path.empty()){
        error="318B8 needs this frame's 27028,12660, live pad, file backend and callback";return false;
    }
    const auto identity_matches=[&](){return receipt.process==frame.process&&receipt.scene==frame.scene&&
        receipt.ordinal==frame.ordinal&&receipt.backdrop_sequence==frame.backdrop_sequence&&pending.backend==&backend;};
    if(receipt.returned&&receipt.ordinal==frame.ordinal&&identity_matches()){error.clear();return true;}
    if(pending.staged&&!identity_matches()){
        if(!receipt.returned||frame.process!=receipt.process||frame.scene!=receipt.scene||
           frame.ordinal<=receipt.ordinal||frame.backdrop_sequence<=receipt.sequence){
            error="318B8 cannot discard a pending or same-frame file operation";return false;
        }
        pending={};
    }
    try {
        // Original 336C4 writes the shared request, then calls 4CDD0 and
        // 4CD3C. Each completed child remains consumed across caller retries.
        const auto finish_sound=[&](){
            if(!pending.sound_store_pc[0])return true;
            const std::array<std::uint32_t,3> address{{0x7b5c0,0x7b5ce,0x7b5d0}};
            const std::array<unsigned,3> width{{4,2,4}},value{{9,0xffff,127}};
            while(pending.sound_stage<3){
                const auto i=pending.sound_stage;
                if(!impl_->audio.stage_source_title_menu_store(pending.sound_store_pc[i],address[i],width[i],value[i],error))return false;
                ++pending.sound_stage;
            }
            if(pending.sound_stage==3){
                if(!impl_->audio.select_source_title_menu_sound(0,error))return false;
                ++pending.sound_stage;
            }
            if(pending.sound_stage==4){
                if(!impl_->audio.enqueue_source_menu_sound(0,receipt.sound,error,{},true))return false;
                ++pending.sound_stage;
            }
            return true;
        };
        const auto finish=[&](){
            if(!finish_sound())return false;
            if(pending.slot_child){
                if(!complete_source_load_slot(renderer,audio,display,sequence,error))return false;
                receipt.sequence=sequence-1;
            }
            receipt.returned=true;error.clear();return true;
        };
        if(pending.visual_published)return finish();
        const auto* order=renderer.source_graphics_ordering();NativeGraphicsFrameScene scene;
        if(!order||!snapshot_source_frame_scene(scene,error)||order->scene_owner!=frame.scene||order->frame.index!=cpu.index||
           order->revision!=cpu.ordering_revision){error="318B8 lost the ordering publication after 12660";return false;}
        const auto* common=game_strings();
        if(!common||!common->source_bytes){error="318B8 common language owner unavailable";return false;}
        if(!impl_->save_draw_profile.ready()&&!prepare_native_save_slot_draw(impl_->source_gam,impl_->save_draw_profile,error))return false;
        if(!impl_->menu_text_profile.ready()&&!prepare_native_menu_text(impl_->source_gam,impl_->menu_text_profile,error))return false;
        if(!impl_->glyph_profile.ready()&&!prepare_native_finu_glyph(impl_->source_gam,impl_->glyph_profile,error))return false;
        NativeSceneEntryOrderProfile reset;
        ProcessFrameBudgetProfile budget;
        if(!prepare_native_scene_entry_order(impl_->source_gam,reset,error)||!prepare_process_frame_budget(impl_->source_gam,budget,error))return false;
        if(!pending.staged){
            NativeLoadMenuPendingDraw next;
            next.backend=&backend;next.ordering_revision=order->revision;
            next.receipt.process=frame.process;next.receipt.scene=frame.scene;next.receipt.ordinal=frame.ordinal;
            next.receipt.backdrop_sequence=frame.backdrop_sequence;
            next.pressed=input.auxiliary_reset_words[1];next.pad_kind=pad.kind;
            next.menu=impl_->save_menu;next.slots=impl_->save_slots;next.progress=impl_->progress;
            next.selected=next.menu.slot;next.receipt.state_before=next.menu.state;
            next.menu.pad=next.pressed;next.menu.controller_78de4=pad.kind;
            next.menu.pause_789cc=impl_->transition_globals.callback_789cc;next.menu.pad_words_cleared=false;
            // State 11 requests 3407C before external file creation. Keep the
            // operation pending until the front-end supplies that child.
            if(next.menu.controller_78de4>=2&&next.menu.state==11&&next.menu.gp_e84!=0){
                error="318B8 file creation needs original 3407C child first";return false;
            }
            if(next.menu.state==5){NativePresentationClockSnapshot clock;
                if(!renderer.sample_source_presentation_clock(clock,error)||!clock.initialized){if(error.empty())error="535A0 pulse clock unavailable";return false;}
                next.clock=clock.counter_78afc;
            }
            if(!native_save_menu_frame(next.menu,next.slots,next.progress,backend,next.receipt.calls,error))return false;
            next.receipt.state_after=next.menu.state;
            next.receipt.drawn_slot=next.selected;next.receipt.selected_slot=next.menu.slot;
            const auto& calls=next.receipt.calls.calls;
            for(std::size_t n=0;n<calls.size();++n){
                const auto& call=calls[n];
                if(call.pc==native_menu_load_apply||call.pc==native_menu_merge_tables){
                    const auto from=next.receipt.state_before;
                    if(n+1!=calls.size()||(call.pc==native_menu_load_apply?from!=13:from!=34)){
                        error="318B8 slot application must follow its state-specific display calls";return false;
                    }
                    next.slot_child=true;continue;
                }
                if(call.pc!=native_menu_sound){next.draw_calls.calls.push_back(call);continue;}
                if((next.receipt.state_before!=0&&next.receipt.state_before!=5)||next.sound_store_pc[0]||
                   n+1>=calls.size()||calls[n+1].pc!=native_menu_sound_play||call.a[0]||call.a[1]||
                   (n!=0&&n+2!=calls.size())){
                    error="318B8 pending sound caller outside slot cursor 336C4";return false;
                }
                const auto old_cursor=next.selected<0?0:next.selected;
                if(next.menu.slot==old_cursor-1&&(next.menu.pad&0x80))
                    next.sound_store_pc={0x33738,0x33740,0x337b8};
                else if(next.menu.slot==old_cursor+1&&(next.menu.pad&0x20))
                    next.sound_store_pc={0x337a0,0x337ac,0x337b8};
                else{error="336C4 sound needs the actual one-slot movement and pad edge";return false;}
                next.sound_first=(n==0);++n;
            }
            next.staged=true;pending=std::move(next);
        }
        if(pending.pressed!=input.auxiliary_reset_words[1]||pending.pad_kind!=pad.kind||pending.ordering_revision!=order->revision){
            error="318B8 retry has a different input or ordering owner";return false;}
        auto ordering=order->frame;const auto revision=order->revision;
        auto storage=impl_->packet_storage;auto font=impl_->font;
        auto& buffer=storage.state_.buffers[ordering.index];
        NativeFinuGlyphInput glyph;glyph.font=&font.snapshot();glyph.index=ordering.index;
        glyph.table_coordinate=ordering.current_table;glyph.cursor=ordering.packet_cursors[ordering.index];
        glyph.head=ordering.tables[ordering.index].words[0];glyph.frame_known=true;
        glyph.buffer_base=buffer.base;glyph.buffer_bytes=unsigned(buffer.bytes.size());
        bool have_x=false,have_y=false;
        for(const auto& w:impl_->texture.snapshot().writes){
            if(w.address==0x78a88){glyph.font_x=w.value;have_x=true;}
            if(w.address==0x78a8c){glyph.font_y=w.value;have_y=true;}
        }
        glyph.coordinates_known=have_x&&have_y;
        NativeHudSpriteInput sprites;sprites.index=glyph.index;sprites.table_coordinate=glyph.table_coordinate;
        sprites.cursor=glyph.cursor;sprites.head=glyph.head;sprites.frame_known=true;
        sprites.packet.coordinate=buffer.base;sprites.packet.bytes=buffer.bytes;sprites.packet.known=buffer.known;
        sprites.widget=impl_->hud_widget;sprites.controls=impl_->hud_state.controls;
        NativeSaveSlotDrawInput slots;slots.slots=&pending.slots;slots.selected=pending.selected;slots.selected_known=true;
        slots.clock_78afc=std::uint32_t(pending.clock);slots.clock_known=pending.receipt.state_before==5;
        bool draws_slots=false;
        for(const auto& call:pending.draw_calls.calls){
            if(call.pc==native_menu_slot_list)draws_slots=true;
            else if(call.pc!=native_menu_text&&call.pc!=native_menu_line&&call.pc!=native_menu_option){
                error="318B8 pending external child pc="+std::to_string(call.pc);return false;}
        }
        if(draws_slots){
            if(!impl_->hud_frame_profile.sprite.ready()&&!prepare_native_hud_sprite(impl_->source_gam,impl_->hud_frame_profile.sprite,error))return false;
            if(!snapshot_source_hud_descriptors(sprites.descriptors,sprites.descriptor_selector,error))return false;
            sprites.descriptor_selector_known=true;
            const auto& shared=impl_->scene_shared.snapshot();
            slots.card_descriptor_78308=shared.texture_relative_words[6];slots.card_descriptor_known=shared.texture_relative_known[6];
            if(slots.card_descriptor_known&&sprites.widget.coordinate<=0x78308&&std::uint64_t(sprites.widget.coordinate)+sprites.widget.bytes.size()>=0x7830c){
                const auto offset=0x78308-sprites.widget.coordinate;
                for(unsigned j=0;j<4;++j){sprites.widget.bytes[offset+j]=std::uint8_t(slots.card_descriptor_78308>>(8*j));sprites.widget.known[offset+j]=1;}
            }
        }
        NativeSaveMenuDrawPlan draw;
        if(!plan_native_save_menu_draw(impl_->save_draw_profile,impl_->menu_text_profile,impl_->glyph_profile,impl_->hud_frame_profile.sprite,
            glyph,sprites,slots,pending.draw_calls,*common,impl_->menu_pulse,draw,error))return false;
        NativeSaveInputOwnerReceipt pad_effect;
        if(!plan_native_save_input_effects(reset,pending.menu.pad_words_cleared,pending.menu.pad,input,impl_->primary_input,pad,pad_effect,error))return false;
        pad_effect.scene=frame.scene;pad_effect.ordinal=frame.ordinal;
        auto motors=process;
        const auto last=std::max({impl_->sequence(),process.snapshot().last_sequence,font.snapshot().last_sequence,frame.backdrop_sequence});
        if(last>=UINT64_MAX-1||sequence>=UINT64_MAX){error="318B8 process epoch exhausted";return false;}
        const auto epoch=std::max(sequence,last+1);
        if(!set_process_motor_words(budget,{true,0x318b8,frame.process,epoch},pending.menu.clear_78e0c,
            pending.menu.clear_78df8,pending.menu.clear_78dfc,motors,error))return false;
        auto owned=impl_->typed_save;
        const bool progress_changed=pending.progress.primary!=impl_->progress.primary||
            pending.progress.backup!=impl_->progress.backup||pending.progress.primary_known!=impl_->progress.primary_known||
            pending.progress.backup_known!=impl_->progress.backup_known;
        if(progress_changed){
            pending.progress.last_sequence=epoch;
            if(impl_->gameplay_progress_known&&!observe_selected_progress_image(pending.progress,impl_->gameplay_progress,owned,error))return false;
        }
        auto commands=impl_->hud_glyph_commands;
        commands.insert(commands.end(),draw.rendered.text.glyph_commands.begin(),draw.rendered.text.glyph_commands.end());
        const auto packets=2ull*draw.rendered.text.emitted+draw.sprites;
        if(packets){
            if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="318B8 packet epoch exhausted";return false;}
            buffer.bytes=std::move(draw.packet.bytes);buffer.known=std::move(draw.packet.known);
            ++storage.state_.revision;storage.state_.emitted_packets+=packets;
        }
        NativeFinuRuntimeAccess::font(font)=std::move(draw.rendered.text.font);
        NativeFinuRuntimeAccess::font(font).last_sequence=epoch;
        ordering.packet_cursors[ordering.index]=draw.rendered.text.cursor;ordering.tables[ordering.index].words[0]=draw.rendered.text.head;
        if(draws_slots&&(draw.descriptors.bytes!=sprites.descriptors.bytes||draw.descriptors.known!=sprites.descriptors.known)){
            error="535A0 did not restore its temporary descriptor writes";return false;
        }
        if(pending.sound_first&&!finish_sound())return false;
        if(packets&&!renderer.publish_source_font_ordering(scene,ordering,revision,error))return false;
        impl_->packet_storage=std::move(storage);impl_->font=std::move(font);impl_->hud_widget=std::move(draw.widget);
        impl_->menu_pulse=draw.rendered.pulse;impl_->hud_glyph_commands=std::move(commands);
        impl_->save_menu=pending.menu;impl_->save_slots=pending.slots;impl_->progress=pending.progress;impl_->typed_save=std::move(owned);
        input=pad_effect.after;pad=pad_effect.pad_after;impl_->primary_input=pad_effect.snapshot_after;
        if(pad_effect.cleared)impl_->text_pad_held=0;
        receipt.input=std::move(pad_effect);process=std::move(motors);sequence=epoch+1;
        impl_->cpu_frame.ordering_revision=renderer.source_graphics_ordering()->revision;
        receipt.labels=draw.labels;receipt.glyphs=draw.rendered.text.emitted;receipt.sprites=draw.sprites;
        receipt.sequence=epoch;pending.visual_published=true;return finish();
    } catch(const std::exception& ex){error=std::string("318B8 load menu: ")+ex.what();return false;}
}
