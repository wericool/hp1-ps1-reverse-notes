// Included only by native_audio_startup.cpp, after the private Impl and shared
// source-world helpers. Current typed owners remain private to that context.
#pragma once
namespace hp1native {
const NativeAudioRoomBankRuntimeReceipt* NativeAudioStartupContext::source_room_bank()const noexcept{
    return impl_&&impl_->room_bank.known?&impl_->room_bank:nullptr;
}
bool NativeAudioStartupContext::advance_source_room_bank(NativeAudioRoomBankRuntimeReceipt& out,std::string& error){
    if(!impl_||!impl_->driver.current_thread()||!impl_->room_profile.ready()||!impl_->remap_index_known||
       impl_->state.frame_prefix.known||impl_->source_main_pending||!impl_->bank_stream_image||
       !impl_->stream_globals.known||!impl_->scene_finish.snapshot().returned||
       !audio_room_transfer_owned(impl_->services.snapshot())||impl_->room_bank.steps==UINT64_MAX){
        error="Room bank requires current returned scene, borrowed view index and idle shared audio world";return false;
    }
    try{
        NativeSourceAudioFramePlan world;if(!capture_source_audio_world(world,error))return false;
        auto headers=impl_->headers;auto prefix=impl_->bank_prefix;auto asset=impl_->room_asset;
        const auto& globals=impl_->stream_globals;
        if(!headers.snapshot().known||!prefix.snapshot().known||
           source_frame_word(headers.snapshot().table,0x78890)!=headers.snapshot().headers[3].coordinate||
           (globals.auxiliary&&(!prefix.snapshot().auxiliary_coordinate_known||globals.auxiliary!=prefix.snapshot().auxiliary_coordinate))){
            error="Room bank current header/remap producer differs";return false;
        }
        auto order=std::max({world.state_.last_sequence,headers.snapshot().last_sequence,prefix.snapshot().last_sequence,impl_->room_bank.sequence});
        if(order>UINT64_MAX-65536){error="Room bank source order exhausted";return false;}
        NativeAudioRoomBankRuntimeReceipt receipt;receipt.index=impl_->remap_index;receipt.steps=impl_->room_bank.steps+1;
        const auto field=[](std::uint32_t coordinate,std::size_t bytes){AudioEngineRegion r;r.coordinate=coordinate;r.bytes.resize(bytes);r.known.resize(bytes);return r;};
        const auto word=[](AudioEngineRegion& r,std::uint32_t address,std::uint32_t value){
            for(unsigned b=0;b<4;++b){r.bytes.at(address-r.coordinate+b)=std::uint8_t(value>>(8*b));r.known.at(address-r.coordinate+b)=1;}
        };
        auto engine_global=field(0x78798,4),bank_globals=field(0x78874,0x38),view_index=field(0x7c6ec,4);
        word(engine_global,0x78798,world.tail_.snapshot().engine.coordinate);
        word(bank_globals,0x78874,world.services_.snapshot().room_record.coordinate);
        word(bank_globals,0x78890,headers.snapshot().headers[3].coordinate);
        word(bank_globals,0x788a0,globals.auxiliary);
        word(bank_globals,0x788a8,world.services_.snapshot().room_buffer.coordinate);
        word(view_index,0x7c6ec,impl_->remap_index);
        std::vector<AudioEngineRegion> regions{engine_global,bank_globals,view_index,world.tail_.snapshot().engine,
            world.services_.snapshot().room_record,world.services_.snapshot().room_buffer,
            headers.snapshot().headers[3],prefix.snapshot().chunk};
        if(globals.auxiliary)receipt.mask_before=source_frame_word(prefix.snapshot().chunk,globals.auxiliary);
        const auto touch=[&]{
            const auto sequence=++order;
            world.tail_.state_.last_sequence=world.services_.state_.last_sequence=world.voice_.state_.last_sequence=sequence;
            world.prefix_.state_.last_sequence=world.irq_.state_.last_sequence=world.sample_.state_.last_sequence=world.disc_.state_.last_sequence=sequence;
            for(auto& m:world.managers_)m.state_.last_sequence=sequence;
            world.prefix_.state_.storage=world.managers_[1].snapshot();world.state_.last_sequence=sequence;
        };
        const auto reconcile=[&](const AudioEngineRegion& before,const AudioEngineRegion& after){
            if(!reconcile_source_audio_frame(world,before,after,error))return false;
            touch();return true;
        };
        const auto kernel_region=[&](NativeAudioRoomBankPlan& plan,std::uint32_t coordinate)->AudioEngineRegion&{
            for(auto& r:plan.regions)if(r.coordinate==coordinate)return r;
            throw std::logic_error("Room kernel lost a bound current region");
        };
        const auto import_body=[&](NativeAudioRoomBankPlan& plan){
            const auto before=world.tail_.snapshot().engine;
            if(!reconcile(before,kernel_region(plan,before.coordinate)))return false;
            auto& services=world.services_.state_;
            services.room_record=kernel_region(plan,services.room_record.coordinate);
            services.room_buffer=kernel_region(plan,services.room_buffer.coordinate);
            headers.state_.headers[3]=kernel_region(plan,headers.snapshot().headers[3].coordinate);
            prefix.state_.chunk=kernel_region(plan,prefix.snapshot().chunk.coordinate);
            return true;
        };
        const auto export_body=[&](NativeAudioRoomBankPlan& plan){
            for(const auto* r:{&world.tail_.snapshot().engine,&world.services_.snapshot().room_record,
                &world.services_.snapshot().room_buffer,&headers.snapshot().headers[3],&prefix.snapshot().chunk})
                kernel_region(plan,r->coordinate)=*r;
        };
        const auto leaf=[&](const NativeAudioRoomBankChild& call,NativeAudioRoomBankPlan& body,std::uint32_t& result,std::string& why){
            if(!import_body(body))return false;
            using namespace native_audio_room_detail;Memory memory(body);result=0;
            if(call.target==0x46bbc||call.target==0x46b88){
                AudioAddressArenaCall request;request.observed=true;request.source_address=call.target;request.descriptor_coordinate=call.arguments[0];
                request.argument=call.arguments[1];request.generation=world.arena_.snapshot().generation;request.sequence=++order;
                AudioAddressArenaResult returned;if(!execute_audio_address_arena(impl_->arena_profile,request,world.arena_,returned,why))return false;
                result=returned.value;
            }else if(call.target==0x47148){
                const NativeAudioRoomBankChild* upload=nullptr;
                for(auto i=body.children.rbegin();i!=body.children.rend();++i)if(i->target==0x4a740){upload=&*i;break;}
                if(!upload||!upload->has_fifth_argument||!upload->arguments[3]||
                   std::uint64_t(upload->fifth_argument)+upload->arguments[3]>impl_->bank_stream_image->size()){
                    why="Room stream open lacks actual selected WAD byte range";return false;
                }
                const auto before=world.tail_.snapshot().engine;auto engine=before;AudioStreamOpenPrefix opened;
                if(call.arguments[0]!=engine.coordinate+0x148||call.arguments[1]!=world.services_.snapshot().room_buffer.coordinate||
                   call.arguments[2]!=world.services_.snapshot().room_buffer.bytes.size()){
                    why="Room stream open arguments differ from factory-owned buffer";return false;
                }
                if(!prepare_audio_stream_open_prefix(impl_->manager_profile,engine,call.arguments[1],call.arguments[2],opened,why))return false;
                if(!opened.returned&&!finish_native_audio_open_record(opened,engine,why))return false;
                if(!reconcile(before,engine))return false;
                result=opened.raw_return;
                if(result&&std::int32_t(result)>0){
                    OwnedAudioDiscFile file;auto& f=file.state_;f.known=true;f.native_owner=globals.native_owner;
                    f.image_generation=impl_->bank_stream_generation;f.slot=opened.record_coordinate;f.identity=opened.identifier;f.image=impl_->bank_stream_image;
                    bool duplicate=false;for(const auto& v:world.files_)if(v.snapshot().slot==f.slot&&v.snapshot().identity==f.identity)duplicate=true;
                    if(!duplicate)world.files_.push_back(std::move(file));
                    if(!capture_native_audio_room_asset(prefix.snapshot(),headers.snapshot().headers[3],headers.snapshot().generation,
                        impl_->bank_stream_generation,body.requested_mask,impl_->scene_end.aligned_position,
                        upload->fifth_argument,upload->arguments[3],source_frame_word(world.tail_.snapshot().engine,world.tail_.snapshot().engine.coordinate+0xb4),
                        impl_->bank_stream_image,asset,why))return false;
                    ++receipt.opens;
                }
            }else if(call.target==0x47134){
                result=call.arguments[0]?memory.read(call.arguments[0]+0x20):0;
            }else if(call.target==0x4724c){
                if(memory.read(world.tail_.snapshot().engine.coordinate+0x9c)==1&&call.arguments[0]){
                    memory.store(0x4726c,call.arguments[0]+4,0);memory.store(0x47270,call.arguments[0]+0x20,0);
                    if(!import_body(body))return false;
                }
                ++receipt.closes;
            }else if(call.target==0x47694){
                if(call.arguments[0]!=world.services_.snapshot().room_record.coordinate){why="Room read selected a foreign service";return false;}
                auto before=world.tail_.snapshot().engine;
                if(!enqueue_audio_disc_read(impl_->disc_read_profile,++order,world.services_,call.arguments[0],call.arguments[1],call.arguments[2],call.arguments[3],world.disc_,why)||
                   !reconcile(before,world.disc_.snapshot().engine))return false;
                if(world.disc_.snapshot().pending_start){
                    if(world.native_read_.snapshot().active){why="Room read cannot replace another active source file";return false;}
                    const auto slot=source_frame_word(world.services_.snapshot().room_record,call.arguments[0]);
                    const auto identity=source_frame_word(world.services_.snapshot().room_record,call.arguments[0]+0x5c);
                    const OwnedAudioDiscFile* file=nullptr;
                    for(const auto& f:world.files_)if(f.snapshot().slot==slot&&f.snapshot().identity==identity){if(file){why="Room file identity ambiguous";return false;}file=&f;}
                    if(!file){why="Room native read has no actual opened file";return false;}
                    OwnedNativeAudioDiscRead started;before=world.tail_.snapshot().engine;
                    if(!begin_native_audio_disc_read(impl_->disc_read_profile,++order,*file,world.services_,world.disc_,started,why)||
                       !reconcile(before,world.disc_.snapshot().engine))return false;
                    world.native_read_=std::move(started);
                }
                result=world.disc_.snapshot().return_value;++receipt.reads;
            }else if(call.target==0x46e14){
                if(call.arguments[0]!=world.tail_.snapshot().engine.coordinate||call.arguments[1]!=world.services_.snapshot().room_record.coordinate||!call.has_fifth_argument){
                    why="Room sample enqueue differs from current engine/service";return false;
                }
                AudioStreamEnqueueInput request;request.actual46E14_call_observed=request.current_service_identity_known=request.current_global_engine_binding_observed=true;
                request.generation=world.sample_.snapshot().generation;request.sequence=++order;request.service_coordinate=call.arguments[1];
                request.service_identity=source_frame_word(world.services_.snapshot().room_record,request.service_coordinate+0x5c);
                request.source_coordinate=call.arguments[2];request.spu_coordinate=call.arguments[3];request.length=call.fifth_argument;
                auto before=world.tail_.snapshot().engine;
                if(!enqueue_audio_stream(impl_->queue_profile,request,world.sample_,why)||!reconcile(before,world.sample_.snapshot().engine))return false;
                if(world.sample_.snapshot().pending_transfer){
                    const auto pending=world.sample_.snapshot();before=world.tail_.snapshot().engine;
                    if(!transfer_pending_stream_sample(impl_->transfer_profile,impl_->continuation_profile,++order,world.managers_[1],world.services_,world.sample_,world.backend_,
                        world.sample_source_,world.sample_transfer_,why,&world.disc_))return false;
                    order+=3;if(!reconcile(before,world.sample_.snapshot().engine))return false;
                    world.tail_.state_.backend=world.backend_.snapshot().controls;
                    world.irq_.state_.controls=world.backend_.snapshot().controls;
                    receipt.copied_bytes+=world.sample_transfer_.snapshot().copied_bytes;
                    const auto& copied=world.sample_transfer_.snapshot();
                    world.sample_copies_.push_back({pending.pending_spu_coordinate,pending.pending_source_coordinate,pending.pending_length,copied.address_return,copied.size_return,copied.copied_bytes,copied.event_identity,copied.sequence});
                }
                if(!world.sample_.snapshot().returned||!world.sample_.snapshot().return_value_known){why="Room sample source caller has not returned";return false;}
                result=world.sample_.snapshot().return_value;++receipt.sample_enqueues;
            }else{why="Unsupported native room bank leaf";return false;}
            export_body(body);return true;
        };
        NativeAudioRoomBankPlan body;
        if(!plan_native_audio_room_bank_with_transfer(impl_->room_profile,order+1,true,0,regions,leaf,body,error)||!import_body(body))return false;
        headers.state_.last_sequence=prefix.state_.last_sequence=order;
        receipt.mask_after=globals.auxiliary?source_frame_word(prefix.snapshot().chunk,globals.auxiliary):0;
        receipt.samples=source_frame_word(headers.snapshot().headers[3],headers.snapshot().headers[3].coordinate);
        receipt.sequence=order;receipt.known=receipt.returned=true;receipt.source=std::move(body);
        if(!current_source_audio_frame(world,error))return false;
        auto state=impl_->updated_state(world.tail_,world.prefix_,world.voice_,world.services_,world.backend_,world.sample_);
        state.first_manager=world.managers_[0].snapshot();state.second_manager=world.managers_[1].snapshot();state.third_manager=world.managers_[2].snapshot();
        state.headers=headers.snapshot();state.bank_prefix=prefix.snapshot();auto published=receipt;
        commit_source_audio_world(std::move(world),std::move(state));impl_->headers=std::move(headers);impl_->bank_prefix=std::move(prefix);
        impl_->room_asset=std::move(asset);impl_->room_bank=std::move(published);impl_->source_runtime_sequence=order;out=std::move(receipt);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
}
