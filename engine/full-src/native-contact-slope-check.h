#pragma once
//Explicit cloned native-world diagnostic; never called by ordinary Main.
namespace hp1native {
bool NativeColdSceneContext::diagnostic_contact_slope(unsigned& checks,std::string& error)const{
    checks=0;try{
        const auto ck=[&](bool ok,const char* why){++checks;if(!ok){throw std::runtime_error(std::string(why)+" "+error);}};
        ck(impl_&&impl_->slope_profile.ready(),"Slope actual source profile missing");
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;auto states=impl_->actor_vm;auto cache=impl_->contact_slope;
        const auto& scene=impl_->scene.snapshot();const auto& level=impl_->actor_source;const auto& terrain=impl_->floor_profile.terrain;
        const auto slot=pools.snapshot().shared_words[9][1];const auto found=std::find_if(states.begin(),states.end(),[&](const auto& vm){return vm.known&&vm.slot==slot;});
        ck(found!=states.end(),"Actual C7 source actor missing");const auto owner=std::size_t(found-states.begin());const auto before=*found;
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&pools,&arena,&impl_->static_receipts,&impl_->dynamic_bindings,&states};
        const auto same=[](const NativeContactSlopeCache& a,const NativeContactSlopeCache& b){return a.owner_known==b.owner_known&&a.values_known==b.values_known&&a.owner==b.owner&&a.generation==b.generation&&a.pool==b.pool&&a.map==b.map&&a.values.words==b.values.words;};
        ck(cache.owner_known&&cache.owner==0,"Actual frame prefix zero owner absent");
        const auto initialCache=cache;NativeContactSlopeReadReceipt proof;std::int32_t value=777;
        ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,before.state,cache,98,value,error,&proof),"Actual source contact slope refused");
        ck(proof.known&&!proof.cache_hit&&proof.input_known&&proof.domain==1&&cache.owner==slot&&cache.values_known,"Expected actual static ground contact unavailable");
        NativeContactSlopeValues expected;
        ck(compute_native_contact_slope(impl_->book_tables,impl_->angle138_table,proof.input,expected)&&expected.words==cache.values.words,"Current scene adapter and source math disagree");
        const auto first=cache;auto pending=before.state;pending.flags_a0=0;pending.rotation_known.fill(0);pending.rotation_words[1]=0xdeadbeef;
        NativeContactSlopeReadReceipt hit;std::int32_t cached=777;
        ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,pending,cache,98,cached,error,&hit)&&cached==value&&hit.cache_hit&&same(cache,first),"Same actor cache incorrectly reread modified fields");
        const auto other=std::find_if(states.begin(),states.end(),[&](const auto& vm){return vm.known&&!vm.special&&vm.slot!=slot;});
        ck(other!=states.end(),"Second actual actor unavailable");auto otherState=other->state;otherState.flags_a0&=~2u;
        ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,other->slot,otherState,cache,95,cached,error)&&cache.owner==other->slot&&cache.values.words==std::array<std::int32_t,6>{},"Shared cache did not change owner and clear exact no-ground outputs");
        ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,before.state,cache,98,cached,error)&&cached==value&&cache.values.words==first.values.words,"Returning actor did not refresh shared cache");
        const auto at=std::size_t(slot-pools.snapshot().normal.base);const auto& piece=terrain.pieces.at(proof.piece);
        const auto normalAt=std::size_t(terrain.models.at(piece.model).faces.at(proof.face).dpsx_offset)+2;
        {
            //Explicit collision-link fixture in CLONES: actual pool row, owned
            //WAD model/collision bytes and scene piece table; never real physics.
            auto& region=NativeActorFramePrefixAccess::pools(pools).normal;const auto oldBytes=region.bytes,oldKnowledge=region.byte_known;
            const auto targetOwner=std::size_t(other-states.begin());const auto targetBefore=states[targetOwner];const auto targetAt=std::size_t(other->slot-region.base);const auto targetIndex=targetAt/364;
            const auto model=std::find_if(level.models.begin(),level.models.end(),[&](const auto& m){return m.bound_records&&m.bound_data.size>=32&&callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(m.header.offset)+0x64,4)&&callback_read(scene.bytes,std::size_t(m.header.offset)+0x64,4)==std::uint64_t(scene.base)+m.bound_data.offset&&callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(m.bound_data.offset)+2,3);});
            ck(model!=level.models.end()&&targetIndex<terrain.pieces.size(),"Owned dynamic model fixture unavailable");
            const auto put=[&](std::size_t offset,unsigned width,std::uint32_t raw){for(unsigned b=0;b<width;++b){region.bytes[offset+b]=std::uint8_t(raw>>(8*b));region.byte_known[offset+b]=1;}};
            put(at+0xee,2,(callback_read(region.bytes,at+0xee,2)&~3u)|2u);put(at+0xf0,2,std::uint32_t(targetIndex));put(at+0xf2,2,0);
            auto& targetState=states[targetOwner].state;targetState.flags_a0|=0x20u;targetState.model_reference={true,model->header.offset};
            put(targetAt+0xa0,4,targetState.flags_a0);put(targetAt+0xc8,4,scene.base+model->header.offset);
            auto dynamicCache=initialCache;NativeContactSlopeReadReceipt dynamic;std::int32_t dynamicValue=777;
            const auto yaw=callback_read(scene.bytes,std::size_t(terrain.pieces[targetIndex].pose_offset)+2,2);
            ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,before.state,dynamicCache,98,dynamicValue,error,&dynamic)&&dynamic.domain==3&&dynamic.target==targetBefore.slot&&dynamic.piece==targetIndex&&dynamic.input.reference_yaw==std::int32_t((yaw+2048)&4095),"Dynamic contact model/physical-pool-index source pose join differs");
            targetState.flags_a0&=~0x20u;put(targetAt+0xa0,4,targetState.flags_a0);dynamicCache=initialCache;
            ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,before.state,dynamicCache,98,dynamicValue,error,&dynamic)&&dynamic.domain==2&&dynamicValue==1023*4096,"Dynamic no20 branch incorrectly became outer-clear zero");
            targetState.flags_a0|=0x20u;targetState.model_reference={};put(targetAt+0xa0,4,targetState.flags_a0);put(targetAt+0xc8,4,0);dynamicCache=initialCache;
            ck(read_native_contact_slope(impl_->slope_profile,impl_->book_tables,impl_->angle138_table,world,scene,level,terrain,slot,before.state,dynamicCache,98,dynamicValue,error,&dynamic)&&dynamic.domain==2&&dynamicValue==1023*4096,"Dynamic NULL model branch incorrectly became outer-clear zero");
            states[targetOwner]=targetBefore;region.bytes=oldBytes;region.byte_known=oldKnowledge;
        }
        for(unsigned bad=0;bad<14;++bad){
            auto rejected=initialCache;auto badScene=scene;auto badActor=before.state;auto badProfile=impl_->slope_profile;auto selector=std::uint16_t(98);
            auto& region=NativeActorFramePrefixAccess::pools(pools).normal;const auto oldKnown=region.byte_known[at+0xe4];const auto oldPointer=callback_read(region.bytes,at+0xe4,4);const auto oldPiece=callback_read(region.bytes,at+0xf4,2);const auto oldMap=pools.snapshot().map_identity;
            if(bad==0){rejected.owner_known=false;}if(bad==1){rejected.pool^=1;}if(bad==2){++rejected.generation;}if(bad==3){rejected.map^=1;}
            if(bad==4){++badScene.heap_generation;}if(bad==5){states[owner].known=false;}if(bad==6){badScene.known_bytes[normalAt]=0;}
            if(bad==7){NativeActorFramePrefixAccess::pools(pools).map_identity^=1;}if(bad==8){region.byte_known[at+0xe4]=0;}
            if(bad==9){for(unsigned b=0;b<4;++b){region.bytes[at+0xe4+b]=std::uint8_t((slot+0xec)>>(8*b));}}
            if(bad==10){badActor.rotation_known[4]=0;}if(bad==11){region.bytes[at+0xf4]=255;region.bytes[at+0xf5]=255;}
            if(bad==12){selector=99;}if(bad==13){badProfile=NativeContactSlopeProfile{};}
            const auto preimage=rejected;std::int32_t sentinel=777;
            const auto accepted=read_native_contact_slope(badProfile,impl_->book_tables,impl_->angle138_table,world,badScene,level,terrain,slot,badActor,rejected,selector,sentinel,error);
            ck(!accepted&&sentinel==777&&same(rejected,preimage),"Slope invalid state published a value/cache");
            states[owner]=before;NativeActorFramePrefixAccess::pools(pools).map_identity=oldMap;region.byte_known[at+0xe4]=oldKnown;
            for(unsigned b=0;b<4;++b){region.bytes[at+0xe4+b]=std::uint8_t(oldPointer>>(8*b));}
            for(unsigned b=0;b<2;++b){region.bytes[at+0xf4+b]=std::uint8_t(oldPiece>>(8*b));}
        }
        ck(same(impl_->contact_slope,initialCache)&&impl_->actor_pools.snapshot().normal.bytes==pools.snapshot().normal.bytes&&impl_->actor_arena.snapshot().bytes==arena.snapshot().bytes&&impl_->actor_vm[owner].state.flags_a0==before.state.flags_a0,"Slope diagnostic clone edits escaped to actual world");
        std::cout<<"CONTACT_SLOPE_LIVE checks="<<checks<<" actor="<<owner<<" domain="<<proof.domain<<" piece="<<proof.piece<<" face="<<proof.face<<" packed="<<int(proof.input.packed_normal[0])<<','<<int(proof.input.packed_normal[1])<<','<<int(proof.input.packed_normal[2])<<" reference_yaw="<<proof.input.reference_yaw<<" actor_yaw="<<proof.input.actor_yaw<<" cache_scopes=14 actual_normal_lease=1 shared_two_actor_cache=1 dynamic_model_cloned_fixture=1 dynamic_fallbacks=2 fixture_edits_published=0\n";
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
