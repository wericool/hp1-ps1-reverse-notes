#pragma once
// Explicit research entry point. Never called by the ordinary Main loop.
namespace hp1native {
bool NativeColdSceneContext::diagnostic_waypoint_word_borrow(unsigned& checks,std::string& error)const{
    checks=0;
    try{
        const auto ck=[&](bool ok,const char* why){++checks;if(!ok){throw std::runtime_error(why);}};
        ck(impl_&&impl_->actor_source.waypoints.size()>=2,"Real waypoint fixture unavailable");
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;auto states=impl_->actor_vm;auto bank=impl_->actor_reference_bank;
        const auto& source=impl_->scene.snapshot();const auto& level=impl_->actor_source;
        const auto slot=pools.snapshot().shared_words[9][1];
        const auto found=std::find_if(states.begin(),states.end(),[&](const auto& vm){return vm.known&&vm.slot==slot;});
        ck(found!=states.end()&&found->state.local_count>9&&found->state.stack_size<hp1_native::gameplay::max_stack,"Actual C7 actor storage unavailable");
        const auto owner=std::size_t(found-states.begin());const auto before=*found;
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&pools,&arena,&impl_->static_receipts,&impl_->dynamic_bindings,&states};
        NativeActorReferenceLease lease;ck(lease_native_actor_reference(world,slot,lease),"Actual actor lease unavailable");
        QuantumActorReferences actors{&world,&bank,slot,0,&pools,&states};
        std::map<std::uint32_t,std::uint8_t> overlay;
        QuantumActorWaypointLinkBackup service{&actors,&source,&level};service.overlay=&overlay;
        auto actor=before.state;const auto first=source.base+level.waypoints[0].offset,second=source.base+level.waypoints[1].offset;
        const auto at=std::size_t(level.waypoints[0].offset)+0x1c;
        ck(callback_bytes_known(source.bytes,source.known_bytes,at,4),"Actual waypoint field bytes unknown");
        const auto initial=callback_read(source.bytes,at,4);actor.link_field_1c=first;
        std::int32_t token=777;std::uint32_t origin=777;
        ck(QuantumActorWaypointLinkBackup::word_reference(&service,actor,token,origin)&&token>0&&origin==native_waypoint_word_origin,"Live scene word borrow failed");
        NativeActorReferenceResolver encoder{&world,&bank,&source,&level};std::uint32_t raw=777;
        ck(NativeActorReferenceResolver::encode_waypoint_word(&encoder,token,origin,raw)&&raw==first+0x1c,"Live source address encoding differs");
        actor.link_field_1c=second;
        ck(QuantumActorWaypointLinkBackup::or_word(&service,token,origin,0x1000)&&callback_read(service.view().bytes,at,4)==(initial|0x1000)&&
            callback_read(source.bytes,at,4)==initial&&overlay.size()==4,"Borrow redirected to a changed cursor or mutated source");
        ck(QuantumActorWaypointLinkBackup::or_word(&service,token,origin,0x2000)&&callback_read(service.view().bytes,at,4)==(initial|0x3000),"Second OR ignored staged preimage");
        const auto goodBank=bank;const auto goodOverlay=overlay;auto foreign=pools;
        for(unsigned bad=0;bad<9;++bad){
            auto badScene=source;auto badOrigin=origin;auto badToken=token;
            if(bad==0){++bank.generation;}
            if(bad==1){badOrigin^=1;}
            if(bad==2){badToken=0;}
            if(bad==3){badToken=INT32_MAX;}
            if(bad==4){actors.pools=&foreign;}
            if(bad==5){states[owner].known=false;}
            if(bad==6){++badScene.heap_generation;service.scene=&badScene;}
            if(bad==7){++bank.waypoints[std::size_t(token)-1].offset;}
            if(bad==8){
                overlay.clear();service.patched.reset();badScene.known_bytes[at]=0;service.scene=&badScene;
            }
            const auto expectedOverlay=overlay;service.patched.reset();
            ck(!QuantumActorWaypointLinkBackup::or_word(&service,badToken,badOrigin,0xffffffffu)&&overlay==expectedOverlay,"Stale/foreign/unknown word refusal was not atomic");
            bank=goodBank;states[owner]=before;actors.pools=&pools;service.scene=&source;overlay=goodOverlay;service.patched.reset();
        }
        // Persist the DISTINCT kind through common authenticated VM writeback.
        auto after=before.state;after.locals[9]=token;after.local_kind[9]=hp1_native::gameplay::ValueKind::WaypointWordReference;after.local_script[9]=origin;
        const auto cell=after.stack_size;after.stack[cell]=token;after.stack_kind[cell]=hp1_native::gameplay::ValueKind::WaypointWordReference;after.stack_script[cell]=origin;++after.stack_size;
        NativeReferenceResolver resolver{{&impl_->templates,&impl_->template_references,before.generation},{&impl_->actor_vm_profile,&arena,&impl_->arena_references,before.generation},{&impl_->global_references,before.generation}};
        resolver.scene_references={source.known,source.base,std::uint32_t(level.dpsx.size()),impl_->scene_reference_owner};
        NativeLocalReferenceResolver local{&world,&impl_->local_reference_bank};resolver.local_user=&local;resolver.local_encoder=&NativeLocalReferenceResolver::encode;
        resolver.actor_user=&encoder;resolver.actor_encoder=&NativeActorReferenceResolver::encode;resolver.actor_field_encoder=&NativeActorReferenceResolver::encode_field;resolver.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;resolver.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
        const auto sequence=std::max({pools.snapshot().last_sequence,arena.snapshot().last_sequence,before.revision})+1;
        const NativeActorVmWritebackCall write{sequence,&resolver,&NativeReferenceResolver::encode_template,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
        NativeActorVmSnapshot committed;WordArenaBuffer storage;bool ok=false;
        if(owner<impl_->static_receipts.size()){
            const auto& receipt=impl_->static_receipts[owner];storage=receipt.storage;
            ok=commit_native_actor_vm(impl_->actor_vm_profile,level,source.base,receipt,before,after,write,pools,arena,committed,error);
        }else{
            const auto birth=std::find_if(impl_->dynamic_bindings.begin(),impl_->dynamic_bindings.end(),[&](const auto& b){return b.runtime_id()==owner;});
            ck(birth!=impl_->dynamic_bindings.end(),"Actual dynamic receipt missing");storage=NativeDynamicActorMembershipAccess::storage(*birth);
            ok=commit_native_dynamic_actor_vm(impl_->actor_vm_profile,level,*birth,before,after,write,pools,arena,committed,error);
        }
        ck(ok,"Common waypoint word writeback refused");
        std::uint32_t localRaw=0,stackRaw=0;
        ck(read_word_arena_buffer(impl_->actor_vm_profile,arena,storage,9,localRaw,error)&&
           read_word_arena_buffer(impl_->actor_vm_profile,arena,storage,unsigned(before.state.local_count+cell),stackRaw,error)&&
           localRaw==first+0x1c&&stackRaw==first+0x1c&&committed.state.local_kind[9]==hp1_native::gameplay::ValueKind::WaypointWordReference&&
           committed.state.stack_kind[cell]==hp1_native::gameplay::ValueKind::WaypointWordReference,"Common raw/typed persistence differs");
        // Failed later work discards all clone/overlay changes; nothing is published.
        ck(impl_->actor_pools.snapshot().normal.bytes!=pools.snapshot().normal.bytes&&
           impl_->actor_arena.snapshot().bytes!=arena.snapshot().bytes&&callback_read(impl_->scene.snapshot().bytes,at,4)==initial&&
           impl_->actor_vm[owner].state.local_kind[9]==before.state.local_kind[9],"Diagnostic clones leaked into original world");
        std::cout<<"WAYPOINT_WORD_LIVE_CHECK checks="<<checks<<" actor="<<owner<<" normal_lease=1 cursor_changed=1 stale_foreign_unknown_cases=9 common_writeback=1 fixture_edits_published=0\n";
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
