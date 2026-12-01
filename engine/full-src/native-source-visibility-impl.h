namespace hp1native {
struct NativeSourceVisibilityAccess {static auto& scene(OwnedDpsxLoadPrefix& source){return source.state_;}static auto& trop(OwnedTropLoad& source){return source.state_;}static auto& pool(OwnedDpsxTailPool& source){return source.state_;}};
const NativeSourceVisibilityState* NativeColdSceneContext::source_visibility()const noexcept{return impl_&&impl_->visibility.known?&impl_->visibility:nullptr;}
bool NativeColdSceneContext::prepare_source_visibility(const std::filesystem::path& gam,std::uint64_t sequence,
    NativeSourceViewState& view,std::string& error){
    error.clear();if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->visibility.known||sequence<impl_->sequence()||!view.known||!view.projection.known||sequence<=view.sequence){error="Visibility resources require returned current scene/new graphics owner";return false;}
    try{
        const auto& scene=impl_->scene.snapshot();auto state=impl_->visibility;auto processView=view;auto heap=impl_->heap;
        state.known=true;state.scene_owner=impl_->scene_reference_owner;state.sequence=sequence;
        if(!scene.map.present){impl_->visibility=std::move(state);return true;}
        bool mode=false,far_clip=false,range=false;
        for(const auto& w:scene.writes)if(w.width==4){if(w.coordinate==0x7c78c){state.mode=w.value;mode=true;}if(w.coordinate==0x7c7e0){state.far_clip=w.value;far_clip=true;}if(w.coordinate==0x7b600){state.range=w.value;range=true;}}
        if(!mode||!far_clip||!range||!state.mode){error="Visibility setup needs current marker/nonzero renderer mode; mode0 GPU cache uncomposed";return false;}
        NativeSceneSetupProfile profile;
        if(!prepare_native_scene_setup(gam,profile,error))return false;
        NativeSceneSetupPlan setup;
        // Mode0's complete CPU setup is recovered, but its cached GPU caller
        // remains outside the current Main admission. Preserve that guard.
        NativeCellBuffer descriptors;
        if(!plan_native_scene_setup(profile,scene,descriptors,processView.scene_setup,
            processView.basis,processView.basis_known,heap,sequence,setup,error))return false;
        heap=std::move(setup.heap);
        state.vectors=std::move(setup.vectors);state.records=std::move(setup.records);
        state.reciprocal=std::move(setup.reciprocal);state.setup_lighting=std::move(setup.lighting);
        processView.scene_setup=std::move(setup.fixed);
        processView.basis=setup.basis;processView.basis_known=setup.basis_known;
        state.resources_prepared=true;state.source_setup_returned=true;
        state.setup_return_pc=setup.next_source_pc;state.sequence=setup.sequence;
        SourceCameraTables tables=std::move(profile.camera);
        NativeSceneEntryOrderProfile entry;NativeSceneCameraResetPlan camera;
        if(setup.sequence==UINT64_MAX||!prepare_native_scene_entry_order(gam,entry,error)||
           !plan_native_scene_camera_reset(entry,processView.projection,camera,error))return false;
        NativeSceneCameraResetReceipt returned;returned.returned=true;returned.process=view.process_id;
        returned.scene=impl_->scene_reference_owner;returned.sequence=setup.sequence+1;returned.source_return=0x240cc;returned.result=camera;
        processView.projection=camera.projection;processView.eye[1]=camera.eye_y;
        processView.word_77610=0;processView.sequence=returned.sequence;
        impl_->heap=std::move(heap);impl_->visibility=std::move(state);impl_->visibility_tables=std::move(tables);
        impl_->camera_reset=returned;impl_->known_7b52c=true;impl_->words_7b52c=camera.rotation;view=std::move(processView);
        std::printf("SOURCE_SCENE_CAMERA_RESET process=%llu scene=%llu sequence=%llu height=%u H=%u shadow=%u yaw=%u eye_y=%u source=2408C source_child=13AB8 full_callee=1\n",
            static_cast<unsigned long long>(returned.process),static_cast<unsigned long long>(returned.scene),
            static_cast<unsigned long long>(returned.sequence),camera.projection.height,camera.projection.h_focal,camera.projection.focal_word,camera.yaw,camera.eye_y);
        return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeColdSceneContext::advance_source_visibility(std::uint64_t sequence,const ProcessFrameBudgetProfile& budget,
    OwnedProcessFrameBudget& process,NativeSourceViewState& view,std::string& error,bool source_gpu_map_lights){
    return advance_source_visibility_impl(sequence,budget,process,view,error,source_gpu_map_lights,false,false);
}
bool NativeColdSceneContext::advance_source_visibility_impl(std::uint64_t sequence,const ProcessFrameBudgetProfile& budget,
    OwnedProcessFrameBudget& process,NativeSourceViewState& view,std::string& error,bool source_gpu_map_lights,bool map_only,bool map_already_prepared){
    error.clear();if(!budget.ready()||!impl_||impl_->native_retired||!impl_->visibility.known||!impl_->visibility.resources_prepared||
        !view.known||!view.projection.known||view.process_id!=process.snapshot().process_id||!process.snapshot().initialized||process.snapshot().step_open||
        process.snapshot().loop_open||impl_->frame_prefix.active||impl_->post_actor.active||sequence<impl_->sequence()||sequence<=view.sequence){error="Visibility phase requires current closed world/process before actor quanta sequence="+std::to_string(sequence)+
            " world="+std::to_string(impl_?impl_->sequence():0)+" view="+std::to_string(view.sequence)+
            " step="+std::to_string(process.snapshot().step_open)+" loop="+std::to_string(process.snapshot().loop_open)+
            " actor_active="+std::to_string(impl_&&impl_->frame_prefix.active)+" post_active="+std::to_string(impl_&&impl_->post_actor.active);return false;}
    try{
        auto state=impl_->visibility;auto processView=view;auto processOwner=process;auto scene=impl_->scene;auto trop=impl_->trop;auto pools=impl_->actor_pools;auto states=impl_->actor_vm;
        auto lightState=impl_->map_light;NativeMapLightPublication lightPublication;
        NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error))return false;
        const auto& loaded=scene.snapshot();const auto& zones=impl_->cells.snapshot();
        if(!scene_postloop_belongs_to_scene(impl_->cells,impl_->scene)){error="Visibility current zone table belongs to another scene";return false;}
        const auto& tables=impl_->visibility_tables;if(!tables.ready){error="Visibility immutable source tables unavailable";return false;}
        const auto read=[&](const ActorPoolRegion& region,std::uint32_t slot,unsigned off,unsigned n=4){
            try{return native_portal_detail::read(region.bytes,region.byte_known,region.base,slot+off,n);}
            catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" actor="+std::to_string(slot)+" offset="+std::to_string(off));}};
        const auto camera=pools.snapshot().shared_words[6][1];state.camera_present=camera!=0;
        const auto* menuWorld=impl_->pending_menu_world();
        if(map_only||map_already_prepared){
            if(map_only==map_already_prepared||!impl_->mode2_main_process||!menuWorld||!impl_->cpu_frame.begun||impl_->cpu_frame.published||
               !menuWorld->world_prefix.returned||!camera||menuWorld->world_prefix.camera_slot!=camera||menuWorld->world_prefix.ordinal!=impl_->cpu_frame.ordinal||
               menuWorld->world_prefix.process!=view.process_id||(map_only&&(menuWorld->world_prefix.sequence!=view.sequence||menuWorld->world_prefix.map_returned))||
               (map_already_prepared&&(!menuWorld->world_prefix.map_returned||menuWorld->world_prefix.map_sequence!=view.sequence||state.sequence!=view.sequence))){error="Title visibility split lost actual current13C90/1A114/map call";return false;}
        }
        if(camera&&!map_already_prepared){
            const NativeActorUpdateMember* member=nullptr;bool cameraSpecial=false;
            for(const auto& m:order.normal)if(m.slot==camera){if(member){error="Ambiguous normal camera membership";return false;}member=&m;}
            for(const auto& m:order.special)if(m.slot==camera){if(member){error="Ambiguous special camera membership";return false;}member=&m;cameraSpecial=true;}
            if(!member){error="Visibility camera is not a live current actor";return false;}
            const auto& region=cameraSpecial?pools.snapshot().special:pools.snapshot().normal;ActorInstancePose pose;
            for(unsigned i=0;i<3;++i){pose.position[i]=native_cell_detail::s32(read(region,camera,0x34+4*i));pose.angles_q12[i]=native_cell_detail::s32(read(region,camera,0x24+4*i));}
            NativeFrustumPlan frustum;
            if(map_only){
                // Actual13C90/1A114 already returned using retained240D4 eye.
                // Do not call combined240D4+13C90 or recompute a future eye.
                frustum.points=processView.points;frustum.point_known=processView.points_known;frustum.bounds=menuWorld->world_prefix.bounds;
                frustum.portal_directions=menuWorld->world_prefix.directions;frustum.fallback=menuWorld->world_prefix.fallback;
            }else{
            SourceCameraView cameraView;if(!prepare_source_camera_view(tables,pose,cameraView,error))return false;
            const auto put=[](auto& bytes,unsigned at,std::uint32_t value,unsigned n){for(unsigned b=0;b<n;++b)bytes[at+b]=std::uint8_t(value>>(8*b));};
            for(unsigned i=0;i<9;++i)put(processView.view,2*i,std::uint16_t(cameraView.rotation_q12[i]),2);
            for(unsigned i=0;i<3;++i){processView.eye[i]=std::uint32_t(cameraView.eye_source[i]);put(processView.view,20+4*i,std::uint32_t(cameraView.translation_source[i]),4);}
            processView.view_known.fill(1);processView.view_known[18]=processView.view_known[19]=0;
            NativeFrustumInput fi;fi.focal_known=true;fi.focal=processView.projection.focal_word;fi.inverse_known.fill(1);fi.inverse_known[18]=fi.inverse_known[19]=0;fi.point_preimage=processView.points;fi.point_known=processView.points_known;
            std::array<std::int16_t,9> rotation;
            if(!native_sdk_rotation_5df44(tables,{native_cell_detail::s16(0u-native_cell_detail::sar(std::uint32_t(pose.angles_q12[0]),12)),native_cell_detail::s16(0u-native_cell_detail::sar(std::uint32_t(pose.angles_q12[1]),12)),-2048},rotation,error))return false;
            for(unsigned i=0;i<9;++i)put(fi.inverse,2*i,std::uint16_t(rotation[i]),2);
            for(unsigned i=0;i<3;++i)put(fi.inverse,20+4*i,processView.eye[i],4);
            if(!plan_native_source_frustum(fi,frustum,error))return false;
            }
            NativeCellInput input;input.view=processView.view;input.view_known=processView.view_known;input.basis=processView.basis;input.basis_known=processView.basis_known;input.rotated=processView.rotated;input.rotated_known=processView.rotated_known;
            input.cells={loaded.map.aux_coordinate,loaded.map.aux_bytes,loaded.map.aux_known};input.records=state.records;input.vectors=state.vectors;input.stamp_known=input.fallback_known=true;input.stamp=state.stamp;input.fallback=frustum.fallback;input.max_links=100000;
            NativeCellPlan result;state.portal=!frustum.fallback&&trop.snapshot().descriptor_count;
            if(state.portal){input.portal.camera_x=std::uint32_t(pose.position[0]);input.portal.camera_z=std::uint32_t(pose.position[2]);input.portal.directions=frustum.portal_directions;input.portal.tag=processView.tag;input.portal.queue_bytes=processView.queue;input.portal.queue_known=processView.queue_known;input.portal.max_portal_visits=100000;
                if(!plan_native_portal_cells(loaded,trop.snapshot(),input,result,error))return false;
                for(const auto& w:result.portal.writes)if(w.address==0x7c6ec)processView.word_7c6ec=w.value;
                processView.tag=result.portal.next_tag;processView.queue=std::move(result.portal.queue_bytes);processView.queue_known=std::move(result.portal.queue_known);
                // Current same-owner TROP mark bytes belong to the loaded
                // resource. Access is added only for this atomic publication.
                NativeSourceVisibilityAccess::trop(trop).bytes=std::move(result.portal.trop_bytes);NativeSourceVisibilityAccess::trop(trop).known_bytes=std::move(result.portal.trop_known);
            }else{NativeAlternateCellInput call;call.common=std::move(input);call.zones={zones.coordinate,zones.bytes,zones.known_bytes};call.bounds=frustum.bounds;call.eye=processView.eye;call.far_clip=state.far_clip;call.trop_enabled=trop.snapshot().descriptor_count;call.max_cells=100000;call.focal=processView.projection.h_focal;call.offset_x=256*65536;call.offset_y=205*65536;call.bounds_known=call.eye_known=call.far_known=call.projection_known=call.trop_known=true;
                NativeAlternateCellPlan alternate;if(!plan_native_alternate_cells(loaded,call,alternate,error))return false;result=std::move(alternate.cells);}
            state.stamp=result.stamp;state.candidates=result.candidates;state.records=std::move(result.records);state.vectors=std::move(result.vectors);processView.rotated=result.rotated;processView.rotated_known=result.rotated_known;processView.points=frustum.points;processView.points_known=frustum.point_known;
            auto& target=NativeSourceVisibilityAccess::scene(scene);target.map.aux_bytes=std::move(result.cells.bytes);target.map.aux_known=std::move(result.cells.known);target.last_sequence=sequence;
        }
        if(source_gpu_map_lights){
            const auto& boot=impl_->frame_prefix.actor_light_boot;
            if(!impl_->cpu_frame.begun||impl_->cpu_frame.published||(state.mode!=5&&state.mode!=2)||!boot.initialized||!lightState.initialized||
               boot.sequence!=lightState.boot_sequence||boot.process!=process.snapshot().process_id||lightState.process!=boot.process||
               lightState.generation!=pools.snapshot().generation||lightState.generation!=boot.generation||sequence<=lightState.sequence||
               impl_->scene_heap_boundary.snapshot().reclaimed){error="Map light frame requires actual GPU prefix/current light boot/process/generation";return false;}
            if(!stage_native_map_light_publication(scene.snapshot(),impl_->pool.snapshot(),lightState.count,impl_->frame_prefix.actor_lights,
                state.records,state.candidates,processView.word_78a08,impl_->distance12c_profile,tables,lightPublication,error))return false;
            NativeSourceVisibilityAccess::scene(scene)=std::move(lightPublication.scene);
            lightState.count=lightPublication.frame.count;lightState.sequence=sequence;++lightState.frames;lightState.total_lit+=lightPublication.frame.lit;
        }
        const auto publishLights=[&](){
            if(!source_gpu_map_lights)return;
            NativeSourceVisibilityAccess::pool(impl_->pool)=std::move(lightPublication.pool);
            impl_->frame_prefix.actor_lights=lightPublication.lights;impl_->map_light=lightState;
            if(lightState.frames==1||lightPublication.frame.lit||lightState.frames%120==0)
                std::printf("SOURCE_MAP_LIGHT_FRAME owner=%u frame=%llu sequence=%llu candidates=%u lit=%u undo_count=%u total_lit=%llu source=1DFFC/1E368/1E004/1E0B4 old_colours_restored=1 source_lights_cleared=1\n",impl_->scene_reference_owner,
                    static_cast<unsigned long long>(lightState.frames),static_cast<unsigned long long>(sequence),impl_->visibility.candidates,
                    lightPublication.frame.lit,lightState.count,static_cast<unsigned long long>(lightState.total_lit));
        };
        if(map_only){
            state.sequence=processView.sequence=sequence;
            impl_->visibility=std::move(state);impl_->scene=std::move(scene);impl_->trop=std::move(trop);view=std::move(processView);publishLights();
            error.clear();return true;
        }
        auto& raw=NativeActorFramePrefixAccess::pools(pools);const auto width=native_portal_detail::read(loaded.bytes,loaded.known_bytes,loaded.base,loaded.base+loaded.map.header+16,4);
        const auto& arena=impl_->actor_arena.snapshot();
        if(!arena.known||arena.generation!=raw.generation){error="Visibility arena belongs to another current actor generation";return false;}
        std::string readContext="camera="+std::to_string(camera);
        const auto scalar=[&](std::uint32_t at,unsigned width){const auto& src=scene.snapshot();const auto& tp=trop.snapshot();
            // Original 1F804/21E5C adds the unbounded cell index to the zone
            // address. In T1L3M002 the live word arena immediately follows the
            // 936 zone bytes; an off-map effect reads arena+23. Observe only
            // that same world's known backing, retaining strict read failures.
            try{const auto value=read_native_visibility_resource({{src.base,&src.bytes,&src.known_bytes},{src.map.aux_coordinate,&src.map.aux_bytes,&src.map.aux_known},
                {tp.base,&tp.bytes,&tp.known_bytes},{zones.coordinate,&zones.bytes,&zones.known_bytes},{arena.base,&arena.bytes,&arena.byte_known}},at,width);
                if(std::getenv("HP1_LOG_VISIBILITY_ARENA_READ")&&at>=arena.base&&std::uint64_t(at-arena.base)+width<=arena.bytes.size())
                    std::cout<<"VISIBILITY_ARENA_READ "<<readContext<<" coordinate="<<at<<" width="<<width<<" value="<<value<<'\n';
                return value;}
            catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" "+readContext+" zones="+std::to_string(zones.coordinate)+"/"+std::to_string(zones.bytes.size())+" scene="+std::to_string(src.base)+"/"+std::to_string(src.bytes.size())+" aux="+std::to_string(src.map.aux_coordinate)+"/"+std::to_string(src.map.aux_bytes.size())+" trop="+std::to_string(tp.base)+"/"+std::to_string(tp.bytes.size())+" arena="+std::to_string(arena.base)+"/"+std::to_string(arena.bytes.size()));}};
        const auto zone=[&](std::uint32_t cell){return scalar(zones.coordinate+cell,1);};
        std::uint8_t cameraZone=0;
        if(trop.snapshot().descriptor_count&&camera){const auto special=std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.slot==camera;});const auto& region=special?raw.special:raw.normal;cameraZone=std::uint8_t(zone(width*native_cell_detail::sar(read(region,camera,0x3c),12)+native_cell_detail::sar(read(region,camera,0x34),12)));}
        state.normal=state.special=state.admitted=state.zone_rejected=state.cell_rejected=state.range_rejected=0;
        const auto apply=[&](const auto& list,bool special){ // r607 item 209: the special walk (21DDC) may visit hosted normal-pool actors
            for(const auto& member:list){auto& region=member.special?raw.special:raw.normal;if(member.record_index>=states.size()||!states[member.record_index].known||states[member.record_index].slot!=member.slot||states[member.record_index].state.flags_a0!=member.flags_a0){error="Visibility current VM/pool A0 alias differs";return false;}
                const auto offset=special?0x34u:0x78u;NativeRenderVisibilityPrefixInput in;in.flags_a0=member.flags_a0;in.trop_enabled=trop.snapshot().descriptor_count!=0;in.camera_zone=cameraZone;in.position[0]=read(region,member.slot,offset);in.position[2]=read(region,member.slot,offset+8);in.eye=processView.eye;in.range_word=state.range;in.current_stamp=state.stamp;
                const auto cell=width*native_cell_detail::sar(in.position[2],12)+native_cell_detail::sar(in.position[0],12);
                readContext="actor="+std::to_string(member.record_index)+" slot="+std::to_string(member.slot)+" special="+std::to_string(special)+" cell="+std::to_string(cell)+" x="+std::to_string(in.position[0])+" z="+std::to_string(in.position[2])+" map_width="+std::to_string(width);
                if(in.trop_enabled)in.actor_zone=std::uint8_t(zone(cell));
                if(!in.trop_enabled||in.actor_zone==in.camera_zone){in.cell_stamp=std::uint16_t(scalar(scene.snapshot().map.aux_coordinate+cell*2,2));
                    if(in.cell_stamp==in.current_stamp)in.position[1]=read(region,member.slot,offset+4);}
                const auto plan=native_render_visibility_prefix(in);const auto value=plan.flags_writes[1];const auto at=std::size_t(member.slot-region.base)+0xa0;
                for(unsigned b=0;b<4;++b){region.bytes[at+b]=std::uint8_t(value>>(8*b));region.byte_known[at+b]=1;}
                states[member.record_index].state.flags_a0=value;states[member.record_index].revision=sequence;
                if(special)++state.special;else ++state.normal;
                switch(plan.branch){case NativeRenderVisibilityBranch::Admitted:++state.admitted;break;case NativeRenderVisibilityBranch::Zone:++state.zone_rejected;break;case NativeRenderVisibilityBranch::Cell:++state.cell_rejected;break;case NativeRenderVisibilityBranch::Range:++state.range_rejected;break;}
            }return true;};
        if(!apply(order.normal,false)||!apply(order.special_pass,true))return false;
        state.model_render_word_78a08=processView.word_78a08;state.model_render_word_known=true;
        std::uint32_t random=0;if(!next_process_native_random(view.process_id,processOwner,random)){error="Visibility tail needs same initialized process RNG";return false;}
        processView.word_78a08=native_render_tail_word(processView.word_78a08,processView.word_77610,std::uint16_t(random));
        raw.last_sequence=sequence;state.sequence=processView.sequence=sequence;++state.renders;++processView.renders;
        impl_->visibility=std::move(state);impl_->scene=std::move(scene);impl_->trop=std::move(trop);impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);view=std::move(processView);process=std::move(processOwner);
        publishLights();
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
