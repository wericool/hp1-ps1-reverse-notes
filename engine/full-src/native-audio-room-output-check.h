// Explicit finite diagnostic on the real current graph. Requests are test input,
// never story events; no source readiness, voice fields or envelopes are forced.
bool NativeAudioStartupContext::check_source_room_bank_output(const std::filesystem::path& directory,std::string& error){
    try{
        if(!impl_->source_runtime_active||impl_->source_main_pending||!impl_->driver.current_thread()||
           !impl_->room_asset.known||impl_->room_bank.mask_after!=impl_->room_asset.mask)
            throw std::logic_error("Room output check needs same ready room and idle running graph");
        NativeSourceAudioOutputSnapshot before,observed;
        if(!source_audio_frame_output_snapshot(before,error))return false;
        unsigned decoded=0;
        for(unsigned index=0;index<impl_->room_asset.descriptors.size();++index){
            NativePcmAudio pcm;BankLoop loop;
            if(!decode_native_bank_one_shot(3,index,pcm,error,&loop))return false;
            ++decoded;
        }
        const auto& prefix=impl_->bank_prefix.snapshot();
        const auto table=source_frame_word(prefix.chunk,prefix.auxiliary_coordinate+8);
        if(table<prefix.chunk.coordinate||table-prefix.chunk.coordinate>prefix.chunk.bytes.size())
            throw std::logic_error("Room output remap rows outside retained chunk");
        const auto rows=(prefix.chunk.bytes.size()-(table-prefix.chunk.coordinate))/16;
        std::int32_t raw=-1;NativeSoundBankSelection selected;
        for(unsigned row=0;row<rows&&row<65536;++row){
            NativeSoundBankSelection candidate;
            if(!select_actor_sound(std::int32_t(0x10000u|row),candidate,error))return false;
            if(candidate.raw_return&&candidate.sample_bits<impl_->room_asset.descriptors.size()){
                raw=std::int32_t(0x10000u|row);selected=candidate;break;
            }
        }
        if(raw<0)throw std::logic_error("Room output has no real remapped request row");
        NativeSceneSoundGroupPlan request;NativeSceneSoundCommit commit;std::int32_t channel=-1;
        if(!plan_actor_source_bank_request(raw,0,0,128,0x1000,request,channel,error)||channel<0||
           !prepare_scene_sound_commit(request,commit,error)||!publish_scene_sound_commit(request,commit))return false;
        const auto root=request.group().root_coordinate;
        const auto run=[&](const char* label){
            NativeSourceAudioFramePlan frame;
            if(!plan_source_audio_frame(frame,error))return false;
            for(unsigned n=0;n<128&&frame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++n)
                if(!step_source_audio_frame(frame,error))return false;
            NativeSourceAudioFlushPlan flush;
            if(!plan_source_audio_frame_flush(frame,flush,error))return false;
            if(!directory.empty()&&!write_source_audio_frame_fixture(frame,directory/label,error))return false;
            if(flush.snapshot().has_keyon&&!prepare_source_audio_frame_join(frame,flush,observed,error))return false;
            if(!execute_source_audio_frame_flush(frame,flush,error))return false;
            if(!directory.empty()){
                if(!write_source_audio_frame_fixture(frame,directory/label,error,true))return false;
                std::ofstream returned(directory/label/"return.txt");returned<<frame.flush().raw_return<<'\n';
                if(!returned){error="Room output return receipt write failed";return false;}
            }
            NativeSourceAudioRuntimeSnapshot runtime;
            return publish_source_audio_frame(frame,runtime,error)&&source_audio_frame_output_snapshot(observed,error);
        };
        if(!run("room-keyon"))return false;
        NativeSourceAudioOutputVoice admitted;bool found=false;
        for(const auto& voice:observed.voices)if(!voice.clock&&!voice.stream&&voice.logical_member==root){
            admitted=voice;found=true;break;
        }
        NativeAudioSnapshot actual;
        if(!found||admitted.prepared.bank!=3||admitted.prepared.sample_index!=selected.sample_bits||
           !impl_->output.snapshot(admitted.prepared.native_voice,actual)||!actual.playback_admitted)
            throw std::logic_error("Room output did not admit its real bank3 native voice");
        // Original command3 detaches the bank member, queues KEYOFF and
        // retains the genuine native DSP tail until its envelope completes.
        NativeSourceAudioFramePlan detached;
        if(!capture_source_audio_world(detached,error))return false;
        NativeAudioCommandCapture command;command.known.fill(1);command.bytes[0]=3;
        for(unsigned b=0;b<4;++b)command.bytes[12+b]=std::uint8_t(root>>(8*b));
        const auto sequence=detached.state_.last_sequence+1;AudioManagerQueueReceipt queued;
        if(!enqueue_audio_manager_command(impl_->manager_profile,sequence,command,0,detached.managers_[0],queued,error)||!queued.queued)return false;
        detached.managers_[1].state_.scratch=detached.managers_[2].state_.scratch=detached.managers_[0].snapshot().scratch;
        detached.prefix_.state_.storage=detached.managers_[1].snapshot();detached.state_.last_sequence=sequence;
        auto state=impl_->updated_state(detached.tail_,detached.prefix_,detached.voice_,detached.services_,detached.backend_,detached.sample_);
        state.first_manager=detached.managers_[0].snapshot();state.second_manager=detached.managers_[1].snapshot();state.third_manager=detached.managers_[2].snapshot();
        commit_source_audio_world(std::move(detached),std::move(state));impl_->source_runtime_sequence=sequence;
        if(!run("room-release"))return false;
        for(unsigned n=0;n<240;++n){
            if(!observe_source_audio_frame_output(observed,error))return false;
            if(!impl_->output.snapshot(admitted.prepared.native_voice,actual))break;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        if(impl_->output.snapshot(admitted.prepared.native_voice,actual))throw std::logic_error("Room bank native DSP release did not finish");
        for(const auto& old:before.voices)if(old.clock){
            bool same=false;for(const auto& voice:observed.voices)if(voice.clock&&voice.prepared.native_voice.value==old.prepared.native_voice.value&&
                voice.prepared.native_voice.owner==old.prepared.native_voice.owner)same=true;
            if(!same)throw std::logic_error("Room bank request replaced the original clock");
        }
        std::cout<<"SOURCE_ROOM_BANK_OUTPUT decoded="<<decoded<<" raw="<<raw<<" sample="<<selected.sample_bits
            <<" physical="<<admitted.prepared.physical_index<<" frames="<<admitted.prepared.pcm_frames
            <<" native_keyon=1 native_release=1 same_clock=1 source_fields_forced=0 story_event=0\n";
        error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
