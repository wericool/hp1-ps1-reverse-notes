#include "native-mode-pad-edges.h"
#include "native-pause-release.h"
#pragma once
#include "native-pc-session.h"
#include "native-sdk-pad-window.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
namespace hp1native {
// Optional finite Main observer. It chooses only ordinary own-HWND keys;
// original title/options handlers produce every saved byte and audio change.
class NativeMainAudioCarryCheck {
    enum class Phase {Title,Options,Mode,Effects,Music,LeaveSound,LeaveOptions,Ready};
    Phase phase_=Phase::Title;
    unsigned checks_=0,steps_=0;
    int effects_=0,music_=0;
    std::array<std::uint8_t,3> expected_{};
    std::uint64_t book_device_=0;
    std::uint64_t pad_device_=0;
    void require(bool ok,const char* why){++checks_;if(!ok)throw std::runtime_error(std::string("Audio settings carry check: ")+why);}
    void saved(const SelectedProgressImage& image){
        for(unsigned i=0;i<3;++i)require(image.primary_known[0x52+i]&&image.primary[0x52+i]==expected_[i],"original options bytes survive actual scene path");
    }
public:
    bool ready()const noexcept{return phase_==Phase::Ready;}
    unsigned choose_key(const NativeFrontEnd& f,unsigned up,unsigned down,unsigned left,unsigned right){
        require(++steps_<20000,"bounded front-end keyboard sequence");
        std::cout<<"MAIN_AUDIO_CARRY_STEP phase="<<unsigned(phase_)<<" screen="<<f.screen<<" cursor="<<int(f.options.cursor)<<" row="<<int(f.options.row)
                 <<" effects="<<f.options.effects<<" music="<<f.options.music<<" mode="<<f.options.sound_mode<<'\n';
        if(f.fade.callback_789cc)return 0;
        switch(phase_){
        case Phase::Title:
            if(f.screen!=2||f.title_state.delay_1e5c)return 0;
            if(f.title_state.item_78af4!=1)return down;
            phase_=Phase::Options;return VK_SPACE;
        case Phase::Options:
            if(f.screen!=5)return 0;
            if(f.options.cursor!=14){if(f.options.cursor!=4)return down;return VK_SPACE;}
            effects_=f.options.effects>=16?f.options.effects-16:f.options.effects+16;
            music_=f.options.music>=16?f.options.music-16:f.options.music+16;
            phase_=Phase::Mode;[[fallthrough]];
        case Phase::Mode:
            if(f.options.row!=0)return down;
            if(f.options.sound_mode!=0)return left;
            phase_=Phase::Effects;return down;
        case Phase::Effects:
            if(f.options.row!=1)return down;
            if(f.options.effects!=effects_)return f.options.effects>effects_?left:right;
            phase_=Phase::Music;return down;
        case Phase::Music:
            if(f.options.row!=2)return down;
            if(f.options.music!=music_)return f.options.music>music_?left:right;
            expected_={std::uint8_t(effects_),std::uint8_t(music_),0};
            saved(f.progress);phase_=Phase::LeaveSound;return VK_SPACE;
        case Phase::LeaveSound:
            if(f.options.cursor==14)return VK_SPACE;
            require(f.options.cursor==4,"Cross returns from Sound without cancelling changes");
            phase_=Phase::LeaveOptions;[[fallthrough]];
        case Phase::LeaveOptions:
            if(f.screen==2){
                if(f.title_state.delay_1e5c)return 0;
                if(f.title_state.item_78af4!=0)return up;
            }
            if(f.screen==6||f.screen==2){saved(f.progress);phase_=Phase::Ready;
                std::cout<<"MAIN_AUDIO_CARRY_INPUT effects="<<effects_<<" music="<<music_<<" mode=0 own_window_keyboard=1 source_fields_forced=0\n";return 0;}
            if(f.options.cursor!=6)return down;
            return VK_SPACE;
        case Phase::Ready:return 0;
        }
        return 0;
    }
    void observe_book(const NativePcSession* session){
        if(!ready()||book_device_||!session||session->front_end()||!session->world()||
           !session->world()->entry()||session->world()->entry()->filename!="T1L1M007.WAD")return;
        NativeSourceAudioRuntimeSnapshot current;std::string error;
        if(!session->world()->source_audio_runtime_snapshot(current,error))return;
        saved(*session->world()->progress());book_device_=session->world()->audio()->device.owner;
        const auto* pad=session->source_pad_window();require(pad&&pad->initialized,"book has actual process pad adapter");pad_device_=pad->device;
        std::cout<<"MAIN_AUDIO_CARRY_BOOK device="<<book_device_<<" actual_options_observed=1\n";
    }
    void finish(const NativePcSession& session){
        require(ready()&&book_device_&&session.world()&&session.world()->entry()->filename=="T1L1M001.WAD","actual book-to-M001 transition completed after keyboard edits");
        saved(*session.world()->progress());const auto& options=session.world()->audio()->main_options;
        require(options.known&&options.raw_options==expected_&&options.device!=book_device_,"fresh audio owner received actual edited options before WAD");
        const auto* mainProjection=session.world()->source_main_projection();const auto* camera=session.world()->source_camera_reset();
        const auto* view=session.source_view_snapshot();
        require(mainProjection&&mainProjection->returned&&mainProjection->source_call==0x10118&&mainProjection->source_return==0x10120&&
                view&&mainProjection->process==view->process_id,"actual Main projection reset belongs to same retained view/process");
        require(camera&&camera->returned&&camera->process==mainProjection->process&&camera->sequence>mainProjection->sequence,
                "later full camera reset is a distinct actual call after Main projection");
        const auto* reset=session.world()->source_main_actor_clock();const auto* clock=session.actor_clock();
        const auto* activation=session.last_activation();
        require(reset&&reset->stored&&reset->source_store==0x10110&&reset->process==mainProjection->process&&
                reset->sequence<mainProjection->sequence&&reset->after.initialized&&reset->after.value==0&&
                reset->before.owner==reset->after.owner&&reset->before.visited==reset->after.visited&&
                reset->before.last_quantum==reset->after.last_quantum,"Main resets only actual retained clock value before projection");
        require(activation&&activation->actor_clock_reset_adopted&&activation->source_actor_clock10110&&
                activation->actor_clock_reset_sequence==reset->sequence&&activation->sequence>reset->sequence,
                "activation adopts earlier Main reset without replay");
        require(clock&&clock->initialized&&clock->visited&&clock->owner==reset->process&&
                clock->last_quantum>reset->after.last_quantum&&
                clock->value==std::uint32_t(clock->last_quantum-reset->after.last_quantum),
                "same retained scheduler clock advances from zero after real M001 activation");
        const auto* tail=session.world()->source_main_process_tail();const auto* process=session.process_snapshot();
        require(tail&&tail->stored&&tail->process==reset->process&&tail->sample.initialized&&tail->sample.device&&tail->sample.revision&&
                tail->stamp_78b00==tail->sample.counter_78afc,"Main saved stamp comes from actual renderer presentation owner");
        require(reset->sequence<tail->stamp_sequence&&tail->stamp_sequence<mainProjection->sequence&&
                mainProjection->sequence<tail->fresh_sequence&&tail->fresh_sequence<camera->sequence,
                "clock,stamp,projection,fresh flag and later camera retain original order");
        require(process&&process->process_id==tail->process&&!process->main_preparation_open&&process->main_stamp_known&&process->fresh_known&&
                process->main_stamp_78b00==tail->stamp_78b00&&process->fresh_7d36c==1&&
                process->main_stamp_sequence==tail->stamp_sequence&&process->fresh_sequence==tail->fresh_sequence,
                "actual same process retains both Main stores after M001 gameplay");
        std::cout<<"MAIN_COMMON_TAIL_OWNER checks=3 failures=0 actual_sample=1 same_process=1 original_store_order=1 source_fields_forced=0\n";
        const auto* boot=session.world()->source_main_pad_boot();const auto* input=session.primary_input_state();
        const auto* order=session.world()->source_entry_order();
        require(boot&&boot->returned&&boot->source_call==0x10170&&boot->source_return==0x10178&&boot->process==tail->process&&
                boot->argument==0&&boot->return_value==99&&boot->sequence>camera->sequence,
                "actual Main input boot follows fresh mode3 callback");
        require(input&&input->owner==boot->process&&input->lifetime==boot->before.lifetime&&input->main_boot_known&&
                input->main_boot_sequence==boot->sequence&&input->recording_mode_1838==0&&input->recording_limit_1824==99&&
                input->word_1808==0&&input->last_ordinal>boot->before.last_ordinal,
                "same input owner retains Main boot and advances actual gameplay visits");
        require(order&&order->particle_sequence>boot->sequence&&order->arena_sequence>order->particle_sequence,
                "existing particle and packet setup follow actual Main input boot");
        std::cout<<"MAIN_PAD_BOOT_OWNER checks=3 failures=0 same_input_owner=1 actual_following_visits=1 before_particles_and_packets=1 source_fields_forced=0\n";
        const auto* textReset=session.world()->source_main_text_reset();const auto* effectBoot=session.world()->source_texture_effect_boot();
        const auto* textState=session.world_text_state();
        require(textReset&&textReset->returned&&textReset->process==boot->process&&textReset->sequence>boot->sequence&&
                effectBoot&&effectBoot->returned&&effectBoot->sequence>textReset->sequence,"actual Main text/effect calls follow input boot");
        require(textState&&textState->initialized&&textState->known&&process->texture_effect_relocation_known&&
                process->texture_effect_relocation_77b08==0&&process->texture_effect_boot_sequence==effectBoot->sequence,
                "existing process text bridge and effect flag retain genuine returns");
        require(order->particle_sequence>effectBoot->sequence&&order->arena_sequence>order->particle_sequence,
                "existing particles and packet arenas follow texture effect initialization");
        std::cout<<"MAIN_TEXT_EFFECTS_OWNER checks=3 failures=0 same_windows=1 same_process_bridge=1 same_TPSX_owner=1 before_particles_and_packets=1 source_fields_forced=0\n";
        const auto* load=session.world()->source_texture_effect_load();const auto* frameEntry=session.world()->source_main_frame_budget();
        require(load&&load->adopted&&load->process==boot->process&&load->sequence<camera->sequence&&load->sequence>=load->finish_sequence&&
                process->texture_effect_load_owner==load->scene_owner&&process->texture_effect_load_sequence==load->sequence,
                "actual returned scene-finish flag belongs to this retained process and new scene");
        require(effectBoot->relocation_before==1&&effectBoot->relocation_after==0&&effectBoot->sequence>load->sequence,
                "actual initializer consumes loader flag1 then clears it");
        bool pointerFixed=false;
        for(const auto& w:effectBoot->writes)if(w.pc==0x23360&&w.address==effectBoot->first+24&&w.value==effectBoot->first+28&&w.width==4)pointerFixed=true;
        require(pointerFixed,"actual M001 record receives its working frame-list pointer");
        require(frameEntry&&frameEntry->returned&&frameEntry->process==boot->process&&frameEntry->sequence>order->arena_sequence&&
                frameEntry->after.budget==256&&frameEntry->after.previous_sample==frameEntry->sample.counter_78afc&&
                frameEntry->before.backlog==frameEntry->after.backlog&&frameEntry->before.main_stamp_78b00==frameEntry->after.main_stamp_78b00&&
                process->main_loop_entry_sequence==frameEntry->sequence,"actual Main budget entry follows arenas and retains sampled clock/order");
        const auto* cpu=session.world()->source_cpu_frame();const auto* textFrame=session.world()->source_window_text_frame();
        const auto* frameTail=session.source_tail_budget();
        const auto* poll=session.source_main_pad_prefix();
        require(cpu&&poll&&poll->returned&&poll->ordinal==cpu->ordinal&&poll->pool_generation==session.world()->actor_pools()->generation&&
                poll->source_call==0x10720&&poll->source_return==0x10728&&poll->total_polls==cpu->ordinal,
                "actual early131CC poll precedes this CPU prefix and is not repeated");
        require(session.primary_input_state()&&session.primary_input_state()->previous==((session.source_pause_release()&&session.source_pause_release()->returned&&session.source_pause_release()->ordinal==poll->ordinal)?session.source_pause_release()->held:poll->after.held),
                "actor13A64 consumes the latest earned131CC result (early or inner pause poll)");
        std::cout<<"MAIN_PAD_PREFIX_OWNER checks=2 failures=0 polls="<<poll->total_polls<<" source=10720/131CC before_black_HUD_geometry=1 actor_repoll=0 source_fields_forced=0\n";
        const auto* modePad=session.source_mode_pad_edges();const auto* actorPad=session.world()->primary_input();
        require(modePad&&modePad->returned&&modePad->ordinal==cpu->ordinal&&modePad->source_call==0x27630&&modePad->source_return==0x27638&&
                session.primary_input_state()->auxiliary_reset_words==modePad->auxiliary_after,"same actual mode13A20 committed auxiliary edge words after windows/book");
        require(actorPad&&actorPad->pad_known&&actorPad->pad.axis_x==modePad->after.axis_x&&actorPad->pad.axis_y==modePad->after.axis_y,
                "actual actor13A64 observes complemented13A20 axes");
        std::cout<<"MAIN_MODE_PAD_EDGES_OWNER checks=2 failures=0 calls="<<modePad->total_calls<<" after_windows_book=1 before_actors=1 source_fields_forced=0 whole27028=0\n";
        const auto* pad=session.source_pad_window();
        require(cpu&&frameTail&&pad&&pad->device==pad_device_&&pad->frame.opened&&pad->frame.closed&&
                pad->frame.scene==cpu->scene_owner&&pad->frame.ordinal==cpu->ordinal,
                "same pad transport survives book/scene and closes this returned frame");
        require(pad->source.first_port==1&&pad->source.last_port==0&&pad->source.gate==1&&
                pad->frame.mode_receive_generation&&pad->frame.receive_generation>pad->frame.mode_receive_generation,
                "actual3/0 window follows borrowed input and publishes following reception");
        require(pad->completed_windows>=frameTail->total_frames&&pad->loading_opens>=session.scene_activations(),
                "ordinary windows and actual loading reopen share one lifetime");
        std::cout<<"MAIN_SDK_PAD_WINDOW_OWNER checks=3 failures=0 device="<<pad->device<<" windows="<<pad->completed_windows
                 <<" loading_opens="<<pad->loading_opens<<" borrowed="<<pad->frame.mode_receive_generation<<" received="<<pad->frame.receive_generation
                 <<" same_owner_across_scene=1 before1150C_after141C4=1 Windows_receiver_adapter=1 whole_serial_callback=0 source_fields_forced=0\n";
        require(cpu&&cpu->budget_sample_known&&cpu->budget_carried&&frameTail&&frameTail->returned&&frameTail->ordinal==cpu->ordinal&&
                frameTail->before.previous_sample==cpu->budget_sample_value&&process->previous_sample==frameTail->after.previous_sample&&
                textFrame&&textFrame->presentation_clock_known&&std::uint32_t(frameTail->final_clock.counter_78afc-textFrame->presentation_clock)<120,
                "mode uses carried budget and completed53F58 tail publishes the next actual clock sample");
        std::cout<<"MAIN_LOAD_BUDGET_OWNER checks=5 failures=0 loader_flag=1 initializer_flag=0 working_frame_pointer=1 actual_clock_sample=1 subsequent_clock_timebase=1 same_process=1 source_fields_forced=0\n";
        const auto* audioOwner=session.world()->audio();
        require(audioOwner&&audio_room_transfer_owned(audioOwner->services),"current room buffers retain earned source factory ownership");
        const auto& services=audioOwner->services;const auto& factory=audioOwner->caller_return;
        require(services.room_factory_sequence==factory.last_sequence&&services.room_record.coordinate==factory.small_buffer.coordinate&&
                services.room_buffer.coordinate==factory.large_buffer.coordinate&&services.room_record.bytes.size()==104&&services.room_buffer.bytes.size()==0x4000,
                "current room allocations belong to the same original104/4000 factory receipts");
        require(services.count==2&&services.records.bytes.size()==208&&services.buffers.size()==2,
                "separate room allocations do not invent a third pooled stream");
        const auto* room=session.world()->source_room_bank_frame();
        require(room&&room->known&&room->process_id==process->process_id&&room->ordinal==cpu->ordinal&&
                room->scene_owner==cpu->scene_owner&&room->frames>0&&room->audio_steps>=room->frames,
                "Main10730 retains one real pre-visibility room result per CPU frame");
        const auto roomWord=[](const AudioEngineRegion& r,std::uint32_t address){
            if(r.bytes.size()!=r.known.size()||address<r.coordinate||std::uint64_t(address-r.coordinate)+4>r.bytes.size())throw std::runtime_error("Main room field outside owner");
            std::uint32_t value=0;for(unsigned b=0;b<4;++b){const auto at=address-r.coordinate+b;if(r.known[at]!=1)throw std::runtime_error("Main room field unknown");value|=std::uint32_t(r.bytes[at])<<(8*b);}return value;
        };
        const auto& prefix=audioOwner->bank_prefix;
        require(!prefix.auxiliary_coordinate_known||roomWord(prefix.chunk,prefix.auxiliary_coordinate)==room->mask_after,
                "current auxiliary mask matches the actually returned Main room operation");
        require(std::all_of(factory.small_buffer.known.begin(),factory.small_buffer.known.end(),[](auto k){return k==0;})&&
                std::all_of(factory.large_buffer.known.begin(),factory.large_buffer.known.end(),[](auto k){return k==0;}),
                "historical original constructor receipt remains unknown after actual room writes");
        if(room->opens){
            require(room->reads&&room->sample_enqueues&&
                    std::all_of(services.room_record.known.begin()+0x60,services.room_record.known.begin()+0x64,[](auto k){return k==0;})&&
                    roomWord(audioOwner->headers.headers[3],audioOwner->headers.headers[3].coordinate)==room->samples,
                    "actual Main room file reads/sample transfers retain original opaque counter and current header3");
        }else require(services.room_record.known==factory.small_buffer.known&&services.room_buffer.known==factory.large_buffer.known,
                    "a Main room path without an opened bank preserves genuinely unused buffers");
        std::cout<<"MAIN_ROOM_TRANSFER_OWNER checks=7 failures=0 source_factory=4C618/4C630 record="<<services.room_record.coordinate<<" buffer="<<services.room_buffer.coordinate
                 <<" frames="<<room->frames<<" audio_steps="<<room->audio_steps<<" opens="<<room->opens<<" reads="<<room->reads<<" copies="<<room->sample_enqueues<<" closes="<<room->closes
                 <<" index="<<room->index<<" mask="<<room->mask_after<<" samples="<<room->samples<<" source_fields_forced=0 room_update_hooked=1 before_mode_visibility=1\n";
        require(frameTail->total_frames==room->frames&&room->frames==session.scene_completed_frames()+session.source_no_actor_frames(),
                "room and returned tail counts include real no-actor presentations");
        std::cout<<"MAIN_TAIL_BUDGET_OWNER checks=1 failures=0 frames="<<frameTail->total_frames<<" waits="<<frameTail->total_waits
                 <<" no_actor_presentations="<<session.source_no_actor_frames()<<" carried=1 after_audio=1 source_fields_forced=0\n";
        const auto* effectStep=session.world()->source_texture_effect_step();
        require(effectStep&&effectStep->known&&effectStep->executed&&effectStep->total_steps>0&&
                effectStep->ordinal==cpu->ordinal&&effectStep->sequence>frameEntry->sequence&&effectStep->records==effectBoot->records,
                "actual Main10218 updates initialized textures once at the completed CPU boundary");
        require(!effectStep->writes.empty()&&effectStep->first==effectBoot->first&&effectStep->end==effectBoot->end,
                "actual frame effects retain loaded TPSX auxiliary owner and complete record walk");
        std::cout<<"MAIN_TEXTURE_EFFECT_STEP_OWNER checks=2 failures=0 steps="<<effectStep->total_steps<<" ordinal="<<effectStep->ordinal
                 <<" records="<<effectStep->records<<" same_TPSX_owner=1 same_overlay=1 source_fields_forced=0\n";
        NativeSourceAudioRuntimeSnapshot current;std::string error;
        require(session.world()->source_audio_runtime_snapshot(current,error),"actual completed M001 audio frame available");
        require(current.sound_mode_known&&current.sound_mode==expected_[2],"actual source mono setting survives transition");
        for(unsigned i=0;i<3;++i)require(current.manager_volume_known[i]&&current.manager_volumes[i]==expected_[i==2?1:0],"all three actual manager gains preserve edited UI values");
        std::cout<<"MAIN_AUDIO_CARRY_OWNER checks="<<checks_<<" failures=0 effects="<<unsigned(expected_[0])<<" music="<<unsigned(expected_[1])
                 <<" mode="<<unsigned(expected_[2])<<" old_device="<<book_device_<<" new_device="<<options.device
                 <<" real_scene_transition=1 actual_runtime_gains=1 own_window_keyboard=1 source_fields_forced=0 acoustic_acceptance=not_claimed\n";
    }
};
}
