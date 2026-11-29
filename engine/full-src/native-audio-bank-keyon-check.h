// Explicit diagnostic requests on the already running canonical audio graph.
// No gameplay, logical flags, physical slots, timers or envelope values are set.
bool NativeAudioStartupContext::check_source_bank_keyon_replacement(const std::filesystem::path& directory,std::string& error){
    if(!impl_->source_runtime_active||impl_->source_main_pending||impl_->source_frame_output_failed||!impl_->driver.current_thread()){
        error="Bank KEYON check needs current isolated running source owner";return false;
    }
    try{
        NativeSourceAudioOutputSnapshot observed;if(!source_audio_frame_output_snapshot(observed,error))return false;
        if(observed.voices.size()!=1||!observed.voices.front().clock||!observed.release_tails.empty())throw std::logic_error("Bank KEYON check requires only the original clock after prior source cleanup");
        const auto clock=observed.voices.front().prepared.native_voice;
        const auto require=[&](bool ok,const char* why){if(!ok)throw std::logic_error(why);};
        const auto request=[&](){
            NativeAudioBankRequest input;input.bank=1;input.sample_index=31;input.flags=0xd;input.volume=128;input.pitch_factor=0x1000;
            NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
            if(!plan_actor_bank_sound(input,plan,error)||!prepare_scene_sound_commit(plan,commit,error)||!publish_scene_sound_commit(plan,commit))throw std::logic_error("Bank KEYON actual request: "+error);
            return plan.group().root_coordinate;
        };
        const auto command=[&](unsigned opcode,std::uint32_t member){
            NativeSourceAudioFramePlan p;if(!capture_source_audio_world(p,error))throw std::logic_error(error);
            NativeAudioCommandCapture input;input.known.fill(1);input.bytes[0]=std::uint8_t(opcode);
            for(unsigned j=0;j<4;++j)input.bytes[12+j]=std::uint8_t(member>>(8*j));
            AudioManagerQueueReceipt queued;const auto sequence=p.state_.last_sequence+1;
            if(!enqueue_audio_manager_command(impl_->manager_profile,sequence,input,0,p.managers_[0],queued,error)||!queued.queued)throw std::logic_error("Bank KEYON actual command queue: "+error);
            p.managers_[1].state_.scratch=p.managers_[2].state_.scratch=p.managers_[0].snapshot().scratch;
            p.prefix_.state_.storage=p.managers_[1].snapshot();
            p.state_.last_sequence=sequence;
            auto state=impl_->updated_state(p.tail_,p.prefix_,p.voice_,p.services_,p.backend_,p.sample_);
            state.first_manager=p.managers_[0].snapshot();state.second_manager=p.managers_[1].snapshot();state.third_manager=p.managers_[2].snapshot();
            commit_source_audio_world(std::move(p),std::move(state));impl_->source_runtime_sequence=sequence;
        };
        const auto run=[&](const std::string& label,unsigned rollbackCycles){
            NativeSourceAudioFramePlan frame;if(!plan_source_audio_frame(frame,error))throw std::logic_error(error);
            for(unsigned i=0;i<128&&frame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++i)if(!step_source_audio_frame(frame,error))throw std::logic_error(label+" callback: "+error);
            NativeSourceAudioFlushPlan flush;if(!plan_source_audio_frame_flush(frame,flush,error))throw std::logic_error(label+" flush: "+error);
            if(!directory.empty()&&!write_source_audio_frame_fixture(frame,directory/label,error))throw std::logic_error(error);
            if(flush.snapshot().has_keyon){
                for(unsigned i=0;i<rollbackCycles;++i){
                    NativeSourceAudioOutputSnapshot pending;
                    if(!prepare_source_audio_frame_join(frame,flush,pending,error))throw std::logic_error(label+" pending: "+error);
                    if(label=="restart")require(pending.keyon_replacements.size()==1&&pending.device.live_voices==25,"Restart preparation must retain the old admitted voice and one unstarted replacement");
                    for(const auto& old:pending.keyon_replacements){NativeAudioSnapshot actual;require(impl_->output.snapshot(old.prepared.native_voice,actual)&&actual.playback_admitted,"Prepare must preserve the actual old admitted voice");}
                    if(!release_source_audio_frame_join(error)||!source_audio_frame_output_snapshot(observed,error))throw std::logic_error(label+" rollback: "+error);
                    require(observed.keyon_replacements.empty()&&observed.device.live_voices==observed.voices.size()+observed.release_tails.size(),"Rollback must only destroy unstarted native objects");
                }
                if(!prepare_source_audio_frame_join(frame,flush,observed,error))throw std::logic_error(label+" prepare: "+error);
            }
            if(!execute_source_audio_frame_flush(frame,flush,error))throw std::logic_error(label+" execution: "+error);
            if(!directory.empty()){
                if(!write_source_audio_frame_fixture(frame,directory/label,error,true))throw std::logic_error(error);
                std::ofstream(directory/label/"return.txt")<<frame.flush().raw_return<<'\n';
            }
            NativeSourceAudioRuntimeSnapshot published;
            if(!publish_source_audio_frame(frame,published,error)||!source_audio_frame_output_snapshot(observed,error))throw std::logic_error(label+" publication: "+error);
            require(published.clock_voice.value==clock.value&&published.clock_voice.owner==clock.owner,"KEYON changes must preserve the original clock voice");
            std::cout<<"SOURCE_BANK_KEYON_FRAME label="<<label<<" tick="<<published.tick<<" keyon="<<flush.snapshot().keyon.mask<<" live="<<observed.device.live_voices<<" restarted="<<observed.restarted_bank_voices<<" replaced_tails="<<observed.replaced_release_tails<<" same_clock=1 source_fields_forced=0\n";
        };
        std::vector<std::uint32_t> roots;for(unsigned i=0;i<23;++i)roots.push_back(request());
        run("start",0);require(observed.voices.size()==24&&observed.device.live_voices==24,"All original physical slots must be occupied before KEYON replacement");
        const auto target=roots.front();
        const auto find=[&](std::uint32_t member){for(const auto& v:observed.voices)if(!v.clock&&v.logical_member==member)return v;throw std::logic_error("KEYON check lost current logical voice");};
        auto original=find(target);
        for(unsigned i=0;i<120&&!original.prepared.processing.significant_output_samples;++i){if(!observe_source_audio_frame_output(observed,error))throw std::logic_error(error);original=find(target);}
        require(original.prepared.native.buffer_started&&original.prepared.native.samples_played&&original.prepared.processing.significant_output_samples,"Original bank must really play before restart");
        const auto restartedBefore=observed.restarted_bank_voices;
        command(16,target);run("restart",2);auto fresh=find(target);NativeAudioSnapshot gone;
        require(fresh.prepared.physical_coordinate==original.prepared.physical_coordinate&&fresh.prepared.native_voice.value!=original.prepared.native_voice.value&&fresh.prepared.pcm_fnv1a==original.prepared.pcm_fnv1a&&
            !impl_->output.snapshot(original.prepared.native_voice,gone)&&observed.restarted_bank_voices==restartedBefore+1&&observed.device.live_voices==24&&observed.keyon_replacements.empty(),"Original KEYON must replace exactly one same-slot bank voice and keep its actual PCM");
        for(unsigned i=0;i<120&&!fresh.prepared.processing.significant_output_samples;++i){if(!observe_source_audio_frame_output(observed,error))throw std::logic_error(error);fresh=find(target);}
        require(fresh.prepared.native.buffer_started&&fresh.prepared.native.samples_played&&fresh.prepared.processing.envelope_started&&fresh.prepared.processing.significant_output_samples,"Restarted voice must produce real fresh callbacks, ADSR and nonzero samples");
        std::cout<<"SOURCE_BANK_KEYON_RESTART_CHECK physical="<<fresh.prepared.physical_index<<" old_id="<<original.prepared.native_voice.value<<" new_id="<<fresh.prepared.native_voice.value<<" old_samples="<<original.prepared.native.samples_played<<" new_samples="<<fresh.prepared.native.samples_played<<" envelope_frames="<<fresh.prepared.processing.envelope_frames<<" significant="<<fresh.prepared.processing.significant_output_samples<<" rollback_cycles=2 live_voices=24 same_clock=1 test_input_not_story_event=1\n";
        command(3,target);run("detach",0);
        require(observed.release_tails.size()==1&&observed.release_tails.front().bank_toggle_detached&&observed.release_tails.front().source_keyoff_consumed&&observed.device.live_voices==24,"Original3 must retain its genuine bank DSP release tail");
        const auto tail=observed.release_tails.front();const auto replacedBefore=observed.replaced_release_tails;
        const auto replacement=request();roots.front()=replacement;run("tail-reuse",2);fresh=find(replacement);
        require(fresh.prepared.physical_coordinate==tail.prepared.physical_coordinate&&fresh.prepared.native_voice.value!=tail.prepared.native_voice.value&&
            !impl_->output.snapshot(tail.prepared.native_voice,gone)&&observed.release_tails.empty()&&observed.replaced_release_tails==replacedBefore+1&&observed.device.live_voices==24,"A genuine source physical reuse must overwrite exactly its old bank release tail");
        std::cout<<"SOURCE_BANK_KEYON_TAIL_REUSE_CHECK physical="<<fresh.prepared.physical_index<<" old_id="<<tail.prepared.native_voice.value<<" new_id="<<fresh.prepared.native_voice.value<<" replaced=1 rollback_cycles=2 live_voices=24 same_clock=1 test_input_not_story_event=1\n";
        const auto sameFrameOld=fresh;command(3,replacement);const auto sameFrameNew=request();roots.front()=sameFrameNew;
        run("same-frame-reuse",2);fresh=find(sameFrameNew);
        require(fresh.logical_member!=sameFrameOld.logical_member&&fresh.prepared.physical_coordinate==sameFrameOld.prepared.physical_coordinate&&
            fresh.prepared.native_voice.value!=sameFrameOld.prepared.native_voice.value&&!impl_->output.snapshot(sameFrameOld.prepared.native_voice,gone)&&
            observed.restarted_bank_voices==restartedBefore+2&&observed.release_tails.empty()&&observed.device.live_voices==24,"Same-frame original3/allocation/KEYON must replace the exact old logical owner without a fabricated KEYOFF or tail");
        std::cout<<"SOURCE_BANK_KEYON_SAME_FRAME_REUSE_CHECK physical="<<fresh.prepared.physical_index<<" old_member="<<sameFrameOld.logical_member<<" new_member="<<fresh.logical_member<<" rollback_cycles=2 live_voices=24 same_clock=1 test_input_not_story_event=1\n";
        for(auto root:roots)command(3,root);
        run("cleanup",0);
        for(unsigned i=0;i<240&&!observed.release_tails.empty();++i)if(!observe_source_audio_frame_output(observed,error))throw std::logic_error(error);
        require(observed.voices.size()==1&&observed.voices.front().clock&&observed.release_tails.empty()&&observed.keyon_replacements.empty()&&observed.device.live_voices==1,"All native banks must complete DSP release and DestroyVoice, leaving the same clock");
        std::cout<<"SOURCE_BANK_KEYON_DONE requests=25 restarts=1 tail_reuses=1 same_frame_reuses=1 rollback_cycles=6 live_voices=1 same_clock=1 gameplay_acceptance=not_claimed\n";
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
