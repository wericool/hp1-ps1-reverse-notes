#include "native-mode-camera-return.h"
#include "native-modal-primary-input.h"
#include "native-pause-release.h"
#include "native-audio-room-runtime.h"
#include "native-hud-process-data.h"
#include "native-scene-camera-reset.h"
#include "native-scene-fade-init.h"
#include "native-paused-menu-frame.h"
#include "native-options-draw.h"
#include "native-save-menu-draw.h"
#include "native-hud-world-input.h"
#include "native-hud-admission.h"
#include "native-source-render-phase.h"
#include "native-finu-image.h"
#include "native-hud-state.h"
#include "native-window-text-packets.h"
#include "native-presentation-clock.h"
#include "native-finu-glyph.h"
#include <type_traits>
#include "renderer_d3d11.h"
#include "native-resource-draw.h"
#include "native-resource-asl.h"
#include "native-normal-model-frame.h"
#include "native-source-audio-policy.h"
#include "native-graphics-scene-colour-bridge.h"
#include "native-graphics-packet-frame.h"
#include "native-audio-position9b.h"
#include "native-canonical-save-words.h"
#include "native-actor-context-stack.h"
#include "native-selector-math.h"
#include "native-primary-collision-word52.h"
#include "native-request-history-index.h"
#include "native-scene-entry-fade.h"
#include "native-black-fade-draw.h"
#include "native-door-iris-draw.h"
#include "native-scene-heap-boundary.h"
#include "native-graphics-game-frame.h"
#include "native-map-light-publication.h"
#include "native-loading-scene-lease.h"
#include "native-loading-process.h"
#include "native-loading-backdrop.h"
#include "native-particle-update.h"
#include "native-packet-storage.h"
#include "native-counter-lifecycle.h"
#include "native-actor-c5-point.h"
#include "native-scene-modal-reset.h"
#include "native-actor-animation-tick.h"
#include "native-word-arena-quantum.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include "native-static-floor.h"
#include "native-post-static-floor.h"
#include "native-pair-contact.h"
#include "native-dynamic-floor.h"
#include "native-actor-motion3d.h"
#include "native-waypoint-pitch.h"
#include "native-c0-terrain-query.h"
#include "native-base-animation.h"
#include "native-primary-animation.h"
#include "native-secondary-animation.h"
#include "native-frame-source-cache.h"
#include "native-actor-animation-context.h"
#include "native-actor-clock-read.h"
#include "native-actor-physical-word.h"
#include "native-transactional-history.h"
#include <functional>
#include "native-dialogue-owner.h"
#include "native-actor-iterator.h"
#include "native-iterator-field.h"
#include "native-runtime-audio-gain.h"
#include "native-frame-actor-audio.h"
#include "native-actor-world-matrices.h"
#include "native-local-reference.h"
#include "native-actor-reference.h"
#include "native-special-actor-gate.h"
#include "native-actor-field-word.h"
#include "native-raw-word-store.h"
#include "native-reference-expression-probe.h"
#include "native-trigger-event.h"
#include "native-trigger-presence.h"
#include "native-broadcast-event.h"
#include "native-source-trigonometry.h"
#include "native-waypoint-link-backup.h"
#include "native-active-trigger-scan.h"
#include "native-actor-contact-halves.h"
#include "native-book-current-update.h"
#include "native-book-draw.h"
#include "native-story-texture.h"
#include "native-audio-query121.h"
#include "native-actor-sound-start99.h"
#include "native-actor-sound-frame.h"
#include "native-particle-emit.h"
#include "native-particle-point.h"
#include "native-actor-word134.h"
#include "native-world-text-window.h"
#include "level_strings.h"
#include "native-trigger-store.h"
#include "native-wall-tail.h"
#include "native-dynamic-wall.h"
#include "native-map-pieces.h"
#include "native-post-wall-repeat.h"
#include "native-wall-observation.h"
#include "source_angles.h"
#include "native-distance12c.h"
#include "native-save-word6f.h"
#include "native-save-decrement.h"
#include "native-field40-startup.h"
#include "native-collision-c4.h"
#include "native-collision-14c.h"
#include "native-actor-82-field.h"
#include "native-actor-half-triple.h"
#include "native-pose-restore.h"
#include "native-actor-sound-request.h"
#include "native-local-reference.h"
#include "native-camera-no-floor.h"
#include "native-floor-observation.h"
#include "native-contact-slope.h"
#include "camera_release_clearance.h"
#include "native-actor-direction.h"
#include "native-pose-backup.h"
#include "native-player-field.h"
#include "native-actor-insert-after.h"
#include "native-actor-insert-before.h"
#include "native-actor-move-tail.h"
#include "native-normal-delete.h"
#include "native_cold_scene.h"
#include "native-actor-camera-bind.h"
#include "native-mixed-actor-order.h"
#include "actor-frame-callback-leaves.h"
#include "actor_update_gate.h"
#include "finu_load_prefix.h"
#include "xspl_load.h"
#include "progress_backup.h"
#include "save_control_store.h"
#include "scene_shared_store.h"
#include "particle_reference_bank.h"
#include <algorithm>
#include <iostream>
#include <exception>
namespace hp1native {
struct NativeFinuRuntimeAccess {static auto& font(OwnedFinuLoadPrefix& f){return f.state_;}static auto& texture(OwnedTpsxLoadPrefix& t){return t.state_;}};
namespace {
bool same_screen_effects_process_fields(const NativeScreenEffectsState& a,const NativeScreenEffectsState& b)noexcept{
    //2667C resets only cooldown. Every other field belongs to the retained
    //process image and must survive this scene handoff unchanged.
    return a.initialized==b.initialized&&a.latch==b.latch&&a.e04==b.e04&&a.e08==b.e08&&
        a.options_known==b.options_known&&a.options_callback==b.options_callback;
}
bool same_actor_state(const hp1_native::gameplay::ActorState& a,const hp1_native::gameplay::ActorState& b){
    return a.locals==b.locals&&a.local_count==b.local_count&&a.stack==b.stack&&a.stack_kind==b.stack_kind&&
        a.stack_script==b.stack_script&&a.local_kind==b.local_kind&&a.local_script==b.local_script&&
        a.stack_size==b.stack_size&&a.cursor==b.cursor&&a.flags==b.flags&&a.flags_a0==b.flags_a0&&a.wait==b.wait&&
        a.rotation_words==b.rotation_words&&a.rotation_known==b.rotation_known&&a.position_q12==b.position_q12&&a.debug_name_offset==b.debug_name_offset&&a.debug_name_bound==b.debug_name_bound&&a.field_a4_known==b.field_a4_known&&a.normal_tail_present==b.normal_tail_present&&
        a.model_reference.present==b.model_reference.present&&a.model_reference.dpsx_offset==b.model_reference.dpsx_offset&&
        a.animation_reference.present==b.animation_reference.present&&a.animation_reference.dpsx_offset==b.animation_reference.dpsx_offset&&
        a.waypoint_field_14==b.waypoint_field_14&&a.link_field_1c==b.link_field_1c&&a.field_a4==b.field_a4&&
        a.field_b0==b.field_b0&&a.field_b4==b.field_b4&&a.progress_slot_c2==b.progress_slot_c2;
}
// Check aliases against the last synchronized typed preimage, then apply the
// current typed values to the transaction's canonical primary. Used both at86
// and final publication, so backup observes instruction order, not end-of-tick.
bool sync_progress_primary(SelectedProgressImage& raw,
    const hp1_native::gameplay::ProgressState& previous,
    const hp1_native::gameplay::ProgressState& current){
    if(!raw.row_known||(raw.episode_row_bits&7)||!raw.observed||!current.ready)return false;
    const unsigned row=0x3f8u+unsigned(raw.episode_row_bits)/8;
    if(row+7>raw.primary.size())return false;
    auto next=raw;
    auto update=[&](unsigned offset,std::uint8_t old,std::uint8_t value){
        if(!next.primary_known[offset]||next.primary[offset]!=old)return false;
        next.primary[offset]=value;return true;
    };
    for(unsigned i=0;i<current.scalars.size();++i)
        if(!update(0x59+i,std::uint8_t(previous.scalars[i]),std::uint8_t(current.scalars[i])))return false;
    for(unsigned i=0;i<current.general_bits.size();++i)
        if(!update(0x275+i,previous.general_bits[i],current.general_bits[i]))return false;
    for(unsigned i=0;i<7;++i)
        if(!update(row+i,previous.episode_bits[i],current.episode_bits[i]))return false;
    raw=next;return true;
}
struct QuantumStartupBlock {
    NativeStartupCommandBlock* block=nullptr;std::uint64_t generation=0;
    static bool reset(void* user){if(!user)return false;auto& self=*static_cast<QuantumStartupBlock*>(user);return reset_startup_command_block(self.generation,*self.block);}
    static bool half(void* user,std::uint16_t op,std::uint16_t value){if(!user)return false;auto& self=*static_cast<QuantumStartupBlock*>(user);return set_startup_half(self.generation,op,value,*self.block);}
    static bool byte44(void* user,std::uint8_t value){if(!user)return false;auto& self=*static_cast<QuantumStartupBlock*>(user);return set_startup_byte44(self.generation,value,*self.block);}
    static bool triple(void* user,std::uint8_t a,std::uint8_t b,std::uint8_t c){if(!user)return false;auto& self=*static_cast<QuantumStartupBlock*>(user);return set_startup_triple(self.generation,a,b,c,*self.block);}
    static bool append(void* user,std::uint32_t value){if(!user)return false;auto& self=*static_cast<QuantumStartupBlock*>(user);return append_startup_command_block(self.generation,value,*self.block);}
};
// Canonical owner for production. QuantumStartupBlock is a CPU helper only.
struct QuantumParticleBuilder {
    const ParticleTemplateSourceProfile* profile=nullptr;
    OwnedParticleTemplates* templates=nullptr;
    ParticleTemplateOwner owner;
    ParticleReferenceBank* references=nullptr;
    std::uint64_t world_generation=0;
    bool apply(ParticleTemplateOperation op,const std::vector<std::uint32_t>& args){
        if(!profile||!templates||templates->snapshot().last_sequence==UINT64_MAX)return false;
        ParticleTemplateCall call;call.observed=call.admitted=call.owner_observed=true;
        call.operation=op;call.source_address=std::uint32_t(op);call.sequence=templates->snapshot().last_sequence+1;call.owner=owner;
        ParticleTemplateResult result;std::string error;
        return apply_particle_template_operation(*profile,call,args,{},*templates,result,error);
    }
    static bool handle_op(void* u,ParticleTemplateOperation operation,std::uint32_t sourceAddress,std::int32_t& token,std::uint32_t& origin){
        if(!u)return false;
        auto& self=*static_cast<QuantumParticleBuilder*>(u);
        if(!self.profile||!self.templates||!self.references||!self.world_generation||self.templates->snapshot().last_sequence==UINT64_MAX)return false;
        try{
            auto templates=*self.templates;auto references=*self.references;
            if(references.world_generation&&references.world_generation!=self.world_generation)return false;
            references.world_generation=self.world_generation;
            ParticleTemplateCall call;call.observed=call.admitted=call.owner_observed=true;call.owner=self.owner;
            call.operation=operation;call.source_address=sourceAddress;call.sequence=templates.snapshot().last_sequence+1;
            ParticleTemplateResult result;std::string error;
            if(!apply_particle_template_operation(*self.profile,call,{}, {},templates,result,error))return false;
            auto handle=result.handle;if(!handle.present)handle.pool_generation=templates.snapshot().generation;
            std::size_t index=0;for(;index<references.handles.size();++index){const auto& old=references.handles[index];if(old.present==handle.present&&old.pool_generation==handle.pool_generation&&old.allocation_generation==handle.allocation_generation&&old.slot==handle.slot)break;}
            if(index==references.handles.size()){if(index>=std::size_t(INT32_MAX))return false;references.handles.push_back(handle);}
            const auto value=std::int32_t(index+1);std::uint32_t diagnostic=0;ParticleReferenceResolver resolver{&templates,&references,self.world_generation};
            if(!ParticleReferenceResolver::encode(&resolver,value,particle_reference_origin,diagnostic))return false;
            *self.templates=std::move(templates);*self.references=std::move(references);token=value;origin=particle_reference_origin;return true;
        }catch(...){return false;}
    }
    static bool word(void* u,std::uint16_t op,std::uint32_t raw){
        if(!u){return false;}
        const auto operation=op==0x1a2?ParticleTemplateOperation::FlagsSet:op==0x1ac?ParticleTemplateOperation::FlagsClear:op==0x19a?ParticleTemplateOperation::Spread34:op==0x19b?ParticleTemplateOperation::Spread34Range:ParticleTemplateOperation::ResetPool;
        if(operation==ParticleTemplateOperation::ResetPool){return false;}
        try{return static_cast<QuantumParticleBuilder*>(u)->apply(operation,{raw});}catch(...){return false;}
    }
    static bool intern(void* u,std::int32_t& token,std::uint32_t& origin){return handle_op(u,ParticleTemplateOperation::Intern,0x4ebe0,token,origin);}
    static bool allocate_unique(void* u,std::int32_t& token,std::uint32_t& origin){return handle_op(u,ParticleTemplateOperation::AllocateUnique,0x4ec90,token,origin);}
    static bool clear_textures(void* u){if(!u)return false;try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::ClearTextures,{});}catch(...){return false;}}
    static bool scalar(void* u,std::uint16_t opcode,std::uint32_t value){
        if(!u||(opcode!=0x197&&opcode!=0x198&&opcode!=0x199&&opcode!=0x1a1))return false;
        try{return static_cast<QuantumParticleBuilder*>(u)->apply(opcode==0x1a1?ParticleTemplateOperation::CountRange:opcode==0x197?ParticleTemplateOperation::Scale:opcode==0x198?ParticleTemplateOperation::ScaleRange:ParticleTemplateOperation::Scalar3A,{value});}catch(...){return false;}
    }
    static bool vector(void* u,std::uint16_t opcode,std::uint32_t x,std::uint32_t y,std::uint32_t z){
        if(!u||(opcode!=0x193&&opcode!=0x195&&opcode!=0x194&&opcode!=0x191&&opcode!=0x192&&opcode!=0x1bd&&opcode!=0x1be))return false;
        try{return static_cast<QuantumParticleBuilder*>(u)->apply(opcode==0x193?ParticleTemplateOperation::ColorOffset:opcode==0x195?ParticleTemplateOperation::ColorRange:opcode==0x194?ParticleTemplateOperation::Color:opcode==0x191?ParticleTemplateOperation::Vector:opcode==0x192?ParticleTemplateOperation::VectorRange:opcode==0x1bd?ParticleTemplateOperation::PrimaryVector:ParticleTemplateOperation::PrimaryVectorRange,{x,y,z});}catch(...){return false;}
    }
    static bool copy_template(void* u,std::int32_t token,std::uint32_t origin){
        if(!u)return false;
        auto& self=*static_cast<QuantumParticleBuilder*>(u);std::uint32_t diagnostic=0;
        ParticleReferenceResolver resolver{self.templates,self.references,self.world_generation};
        if(!ParticleReferenceResolver::encode(&resolver,token,origin,diagnostic)||diagnostic==0)return false;
        const auto& input=self.references->handles[std::size_t(token)-1];
        if(self.templates->snapshot().last_sequence==UINT64_MAX)return false;
        ParticleTemplateCall call;call.observed=call.admitted=call.owner_observed=true;call.owner=self.owner;
        call.operation=ParticleTemplateOperation::CopyTemplate;call.source_address=0x4e63c;call.sequence=self.templates->snapshot().last_sequence+1;
        ParticleTemplateResult result;std::string error;
        return apply_particle_template_operation(*self.profile,call,{},input,*self.templates,result,error);
    }
    // ASL 0x18F (0x4ECDC): if the template's owner word (+8) is the executing actor it is cleared, then 0x4E684 releases the reference.
    static bool release_template(void* u,std::int32_t token,std::uint32_t origin){
        if(!u)return false;
        auto& self=*static_cast<QuantumParticleBuilder*>(u);std::uint32_t diagnostic=0;
        ParticleReferenceResolver resolver{self.templates,self.references,self.world_generation};
        if(!ParticleReferenceResolver::encode(&resolver,token,origin,diagnostic)||diagnostic==0){std::fprintf(stderr,"REL18F encode failed token=%d origin=%u diag=%u\n",token,origin,diagnostic);return false;}
        const auto input=self.references->handles[std::size_t(token)-1];
        if(self.templates->snapshot().last_sequence==UINT64_MAX)return false;
        ParticleTemplateCall call;call.observed=call.admitted=call.owner_observed=true;call.owner=self.owner;call.clear_matching_owner=true;
        call.operation=ParticleTemplateOperation::Release;call.source_address=0x4e684;call.sequence=self.templates->snapshot().last_sequence+1;
        ParticleTemplateResult result;std::string error;
        const bool ok=apply_particle_template_operation(*self.profile,call,{},input,*self.templates,result,error);
        if(!ok)std::fprintf(stderr,"REL18F apply failed: %s\n",error.c_str());
        return ok;
    }
    static bool reset(void* u){if(!u)return false;try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::ResetBuilder,{});}catch(...){return false;}}
    static bool append(void* u,std::uint32_t v){if(!u)return false;try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::Texture,{v});}catch(...){return false;}}
    static bool triple(void* u,std::uint8_t a,std::uint8_t b,std::uint8_t c){if(!u)return false;try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::ColorDelta,{a,b,c});}catch(...){return false;}}
    static bool byte44(void* u,std::uint8_t v){if(!u)return false;try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::Count,{v});}catch(...){return false;}}
    static bool half(void* u,std::uint16_t op,std::uint16_t v){
        if(!u)return false;
        if(op==0x188){try{return static_cast<QuantumParticleBuilder*>(u)->apply(ParticleTemplateOperation::Half3E,{v});}catch(...){return false;}}
        if(op<0x19c||op>0x19f)return false;
        const ParticleTemplateOperation ops[]={ParticleTemplateOperation::Lifetime,ParticleTemplateOperation::LifetimeRange,ParticleTemplateOperation::SignedScalar,ParticleTemplateOperation::SignedScalarRange};
        try{return static_cast<QuantumParticleBuilder*>(u)->apply(ops[op-0x19c],{v});}catch(...){return false;}
    }
};
struct QuantumSceneShared {
    const SceneSharedStoreProfile* profile=nullptr;
    OwnedLevelSetupSharedWords* words=nullptr;
    std::uint64_t generation=0,sequence=0;
    bool wrote=false;
    const DpsxLoadPrefixSnapshot* scene=nullptr;
    static bool read(void* user,std::int32_t& value){
        if(!user){return false;}const auto& self=*static_cast<QuantumSceneShared*>(user);
        return self.profile&&self.words&&read_scene_shared137(*self.profile,*self.words,self.generation,value);
    }
    static bool read_ba88(void* user,std::int32_t& value){
        if(!user){return false;}const auto& self=*static_cast<QuantumSceneShared*>(user);
        return self.profile&&self.words&&read_scene_shared_ba88(*self.profile,*self.words,self.generation,value);
    }
    static bool store_ba88(void* user,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSceneShared*>(user);
        if(!self.profile||!self.words)return false;
        auto next=*self.words;std::string error;
        if(!execute_scene_shared_ba88_store(*self.profile,{self.generation,self.sequence,value},next,error))return false;
        SceneSharedStoreAccess::state(next).last_sequence=self.words->snapshot().last_sequence;
        *self.words=next;self.wrote=true;return true;
    }
    static bool read_161(void* user,std::int32_t selector,std::int32_t& value){
        if(!user){return false;}const auto& self=*static_cast<QuantumSceneShared*>(user);
        return self.profile&&self.words&&read_scene_shared_161(*self.profile,*self.words,self.generation,unsigned(selector),value);
    }
    static bool store_161(void* user,std::int32_t selector,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSceneShared*>(user);
        if(!self.profile||!self.words)return false;
        auto next=*self.words;std::string error;
        if(!execute_scene_shared_161_store(*self.profile,{self.generation,self.sequence,value},unsigned(selector),next,error))return false;
        SceneSharedStoreAccess::state(next).last_sequence=self.words->snapshot().last_sequence;
        *self.words=next;self.wrote=true;return true;
    }
    static bool store_texture_relative(void* user,std::uint32_t selector,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSceneShared*>(user);
        if(!self.profile||!self.words||!self.scene)return false;
        auto next=*self.words;std::string error;
        if(!execute_scene_texture_relative_store(*self.profile,{self.generation,self.sequence,value},selector,*self.scene,next,error))return false;
        SceneSharedStoreAccess::state(next).last_sequence=self.words->snapshot().last_sequence;
        *self.words=next;self.wrote=true;return true;
    }
    static bool read_e3(void* user,std::uint32_t& value){ // r607 item 174
        if(!user){return false;}const auto& self=*static_cast<QuantumSceneShared*>(user);
        return self.profile&&self.words&&read_scene_shared_e3(*self.profile,*self.words,self.generation,value);
    }
    static bool store_e3(void* user,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSceneShared*>(user);
        if(!self.profile||!self.words)return false;
        auto next=*self.words;std::string error;
        if(!execute_scene_e3_store(*self.profile,{self.generation,self.sequence,value},next,error))return false;
        SceneSharedStoreAccess::state(next).last_sequence=self.words->snapshot().last_sequence;
        *self.words=next;self.wrote=true;return true;
    }
    static bool store(void* user,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSceneShared*>(user);
        if(!self.profile||!self.words)return false;
        auto next=*self.words;std::string error;
        if(!execute_scene_shared_store(*self.profile,{self.generation,self.sequence,value},next,error))return false;
        // Multiple writes share an unpublished revision; the whole quantum publishes it.
        SceneSharedStoreAccess::state(next).last_sequence=self.words->snapshot().last_sequence;
        *self.words=next;self.wrote=true;return true;
    }
};
struct QuantumSaveControl {
    const SaveControlStoreProfile* profile=nullptr;
    SelectedProgressImage* raw=nullptr;
    std::uint64_t sequence=0;
    static bool store(void* user,std::uint32_t value){
        if(!user)return false;
        auto& self=*static_cast<QuantumSaveControl*>(user);
        SelectedProgressImage next;SaveControlStoreResult receipt;std::string error;
        if(!execute_save_control_store(*self.profile,{self.raw->generation,self.sequence,value},*self.raw,next,receipt,error))return false;
        //Multiple stores share an unpublished quantum revision; final commit owns it.
        next.last_sequence=self.raw->last_sequence;*self.raw=next;return true;
    }
};
struct QuantumSaveBackup {
    const ProgressBackupProfile* profile=nullptr;
    SelectedProgressImage* raw=nullptr;
    hp1_native::gameplay::ProgressState synced;
    std::uint64_t sequence=0;
    static bool copy(void* user,const hp1_native::gameplay::ProgressState* current){
        if(!user||!current)return false;
        auto& self=*static_cast<QuantumSaveBackup*>(user);
        auto source=*self.raw;
        if(!sync_progress_primary(source,self.synced,*current))return false;
        SelectedProgressImage next;ProgressBackupResult receipt;std::string error;
        ProgressBackupCall call{true,0x42030,source.generation,self.sequence};
        if(!execute_progress_backup(*self.profile,call,source,next,receipt,error))return false;
        // Sequence belongs to the whole unpublished quantum. Keep its starting
        // revision until final commit; multiple86 instructions share this
        // transaction and each sees all typed writes preceding that instruction.
        next.last_sequence=self.raw->last_sequence;
        *self.raw=next;self.synced=*current;return true;
    }
};
}
// Native lifetime identity, never recycled; exhaustion refuses reference creation.
static std::uint32_t allocate_native_scene_reference_owner()noexcept{
    static std::atomic<std::uint32_t> next{0};auto value=next.load(std::memory_order_relaxed);
    while(value!=UINT32_MAX){if(next.compare_exchange_weak(value,value+1,std::memory_order_relaxed))return value+1;}
    return 0;
}
struct NativeColdSceneContext::Impl {
    bool graphics_colour_consumed=false;
    NativeSourceVisibilityState visibility;
    SourceCameraTables visibility_tables;

    std::uint32_t scene_reference_owner=allocate_native_scene_reference_owner();
    OwnedCrtSaveData crt_data;
    OwnedParticleTemplates templates;
    ParticleReferenceBank template_references;
    WordArenaReferenceBank arena_references;
    GlobalWordReferenceBank global_references;
    OwnedParticleBoot particle_boot;
    ParticleBootSource particle_boot_profile;
    FrontEndHeapProfile particle_heap_profile;
    ParticleTemplateSourceProfile template_profile;
    mutable NativeStartupCommandBlock startup_block_view; // Derived read-only view.
    std::uint64_t startup_block_sequence=0;
    WordArenaProfile actor_vm_profile;
    ActorAnimationContextProfile animation_context_profile;
    NativeActorAnimationContextBank animation_contexts;
    ProgressBackupProfile progress_backup_profile;
    SaveControlStoreProfile save_control_profile;
    SceneSharedStoreProfile scene_shared_profile;
    bool image_77620_known=false;std::uint32_t image_77620=0; // initialised-data word of the Europe executable (never stored by code)
    ActorUpdateOrderProfile actor_order_profile;
    NativeLocalReferenceBank local_reference_bank;
    NativeActorReferenceBank actor_reference_bank;
    NativeOwnedCameraFloorProfile floor_profile;
    NativeContactSlopeProfile slope_profile;NativeContactSlopeCache contact_slope;
    hp1_native::gameplay::WorldTextReadService world_text;
    SourceAngleTable angle138_table;
    NativeDistance12CProfile distance12c_profile;
    NativeActorDirectionProfile direction_profile;
    NativeActorCameraBindProfile camera_c6_profile;
    NativeRuntimeGainProfile runtime_gain_profile;
    NativeStoryBookProfile book_profile;
    SourceCameraTables book_tables;
    NativeStoryBookSnapshot book;
    NativeBookLightingProfile book_lighting;
    NativeStoryTextureProfile story_texture_profile;
    NativeStoryTextureCursor story_texture_cursor;
    const RendererD3D11* story_renderer=nullptr;
    bool story_gpu_enabled=false;
    std::uint64_t story_frame_book_sequence=0,story_frame_view_sequence=0;
    std::vector<std::uint32_t> story_commands;
    SourceAudioSpatialProfile listener_profile;
    NativeFrameSourceCache frame_sources; // immutable code admission; no world/RNG authority
    std::vector<std::pair<std::uint32_t,NativeStreamGain>> effect_gains; // item 81: last actor pass, policy effect actors by slot
    std::vector<NativeStreamGain> stream_gains; // last actor pass: manager-2 groups' 3684C / 4D0EC pairs (native stream backend)
    std::vector<std::pair<std::uint32_t,std::uint32_t>> stream_volumes; // group -> latest published 99 / E1 volume
    std::uint64_t play_time_unknown=0;  // r607 item 88: frames whose primary+0x56C was not known (not counted)
    SourceAudioListener cold_load_listener; // r607 item 136 NATIVE POLICY: first pass after a cold load (no retained 0x240D4 cache)
    NativeModeCameraReturnProfile mode_camera_profile;NativeModeCameraReturnReceipt mode_camera_return;
    SourceAudioListener frame_listener; // previous pass during actor/audio work; current after finish_frame_listener publication
    PlayerPoseTables actor_pose_tables;
    bool actor_pose_tables_known=false;
    NativePrimaryInputSnapshot primary_input;
    NativeActorCameraBindReceipt camera_c6_binding;
    NativeActorCameraBindReceipt root_b4_binding;
    NativeActorCameraBindReceipt player_c7_binding;
    NativeActorFramePrefixProfile frame_prefix_profile;
    NativeActorFramePrefixSnapshot frame_prefix;
    NativeSceneEntryOrderReceipt entry_order;
    NativePostActorPassSnapshot post_actor;
    ModelTextureOverlay frame_resources;
    OwnedSceneResourceBuffers resource_buffers;OwnedSceneResourceProgram resource_program;NativeResourceAslProfile resource_asl;NativeFinuGlyphProfile glyph_profile;NativeFontFrameReceipt font_frame;NativeWindowTextFrameReceipt window_text_frame;std::vector<std::uint32_t> window_glyph_commands,late_glyph_commands,hud_glyph_commands;bool window_text_source_qualified=false;NativeHudFrameProfile hud_frame_profile;bool hud_admission_qualified=false;NativeHudStateSnapshot hud_state;bool hud_process_bound=false;std::uint64_t hud_source_fingerprint=0;FinuRegion hud_widget,hud_history;NativeLetterboxProfile letterbox_profile;NativeCpuFrameReceipt cpu_frame;NativeMainRoomFrameReceipt room_frame;NativeOrderingFramePlan cpu_begin;OwnedNativePacketStorage cpu_before_storage;SceneResourceProgramSnapshot cpu_resource_before;NativeSceneResourceInitReceipt resource_initialization;
    OwnedLevelSetupSharedWords scene_shared;
    NativeScreenEffectsProfile screen_effects_profile;NativeScreenEffectsState screen_effects;
    NativeSceneFadeReceipt black_fade_frame;
    NativeLoadingSceneLease::Owner loading_scene;
    ~Impl(){if(loading_scene.state)loading_scene.state->active=false;}
    NativeMenuTextProfile menu_text_profile;NativeMenuPulseState menu_pulse;NativeOptionsDrawProfile options_draw_profile;
    NativeSaveSlotDrawProfile save_draw_profile;
    struct SaveDrawFrame {
        bool ready=false,drawn=false;std::uint64_t ordinal=0,ordering_revision=0;
        const RendererD3D11* renderer=nullptr;const NativeSaveMenuBackend* backend=nullptr;
        std::uint32_t scene_owner=0,pad=0,clock=0,descriptor=0;bool descriptor_known=false;
        std::int32_t selected=-1;SelectedSaveSlots slots;NativeSaveMenuResult calls;
    } save_draw;
    std::array<std::uint32_t,2> screen_feedback_commands{};unsigned screen_feedback_index=0;
    std::vector<NativeActorVmSnapshot> actor_vm;
    std::vector<NativeDynamicActorVmBinding> dynamic_bindings;
    std::vector<NativeActorQuantum> actor_quanta;
    NativeRequestHistoryIndex request_history_index; // Derived immutable-history lookup only.
    NativeSceneTransitionProfile transition_profile;
    NativeSceneFadeProfile transition_fade_profile;
    NativeSceneTransitionGlobals transition_globals;
    NativeMapPieceData map_piece_data;NativeMapPieceState map_pieces; // ASL 0x10F owner (initial values from the level file)
    NativeSceneTransitionReceipt transition_request;
    std::vector<NativeFrontEndSoundRequest> front_end_sounds; // ASL 0xD0 requests (native policy, see native-actor-sound-start99.h)
    NativeCounterEffectFrame counter_effect_frame;
    std::vector<NativeParticleEmitRequest> particle_emits; // ASL 0x1A3 requests (native policy, see native-particle-emit.h)
    NativeTextWindow dialogue_window=native_text_booted(true),narration_window=native_text_booted(false); // original structs 0x7C0E8 / 0x7BA98
    std::uint32_t letterbox=0;                              // [0x789B0], 0 after the loader (0x19358)
    std::map<std::uint32_t,std::uint8_t> waypoint_patch; // staged waypoint word patches (op 0x40 selectors 36..38), scene byte offset -> raw word
    // r607 item 102 (performance): the patched scene view is a pure function of (scene snapshot, waypoint_patch); keep the last
    // one so quanta reuse it instead of copying the whole scene image per waypoint read.
    std::shared_ptr<DpsxLoadPrefixSnapshot> waypoint_view;std::map<std::uint32_t,std::uint8_t> waypoint_view_patch;std::array<std::uint64_t,5> waypoint_view_key{};
    bool known_7b580=false;std::uint32_t word_7b580=0;      // selector 85 word [0x7B580] (handler 0x3C698): unknown until the first script store
    // r607 item 119: ASL selectors 122..124 = raw words [0x7B52C] / [0x7B530] / [0x7B534] (read 0x3D55C.., write 0x3C720..). Only
    // the scene activation's 2408C writes them besides scripts (0, 0x1000, 0, next to the listener reset); unknown before one.
    bool known_7b52c=false;std::array<std::uint32_t,3> words_7b52c{};
    bool known_7c6a8=false;std::uint32_t word_7c6a8=0;      // selector 170 word; unknown until the first dialogue start/script store
    std::uint16_t prev_batch_7ba6c=0;                       // previous frame's final batch count
    std::uint32_t text_pad_held=0;                          // r607 item 157: this frame's held pad word [0x78E10] for the 0x533A8 choice UI
    std::shared_ptr<LevelStrings> level_text;               // scene string table, loaded lazily from the selected WAD
    bool ensure_level_text(const std::filesystem::path& wad,std::string& error){
        if(level_text)return true;
        auto loaded=std::make_shared<LevelStrings>();LevelStringsError detail;
        if(load_level_strings(wad,*loaded,&detail)!=LevelStringsStatus::Ok){error="Scene level strings unavailable for dialogue";return false;}
        level_text=std::move(loaded);return true;
    }
    NativeActorBootstrapGlobals actor_bootstrap_globals;
    NativeActorBootstrapReturn actor_return;
    std::filesystem::path source_gam;
    CastleHubLevelRecords actor_source;
    NativeAnimationSourceAdmission animation_source_admission; // Pristine DPSX only; all source replacements reset.
    StaticActorPrefixProfile static_profile;
    OwnedStaticActorPrefix static_pass;
    std::vector<StaticActorPrefixSnapshot> static_receipts;
    std::filesystem::path source_wad;
    OwnedWordArena actor_arena;
    OwnedActorPoolBootstrap actor_pools;
    hp1_native::gameplay::Globals actor_globals;
    LevelGlobalsContext actor_level_context;
    bool gameplay_progress_known=false;
    OwnedSelectedProgressImage typed_save;
    NativeLoadingCallerSnapshot loading_caller;
    NativeSceneCameraResetReceipt camera_reset;
    bool screen_effects_entry_prepared=false;
    std::uint64_t screen_effects_entry_process=0,screen_effects_entry_fingerprint=0;
    hp1_native::gameplay::ProgressState gameplay_progress;
    hp1_native::gameplay::ProgressAllocation gameplay_allocation;
    ModeProgressionResult progression;
    ModeProgressionInput progression_input;
    NativeSceneLoadPreludeReceipt scene_load_preparation;
    SelectedSaveSlots save_slots;
    SelectedSaveStartupResult startup_reset;
    SceneLoaderEntryResult entry;
    bool resource_only=false,native_retired=false;
    bool common_prepared=false;
    NativeMainProjectionReceipt main_projection;
    NativeMainActorClockReceipt main_actor_clock;
    NativeMainProcessTailReceipt main_process_tail;
    NativeMainPadBootReceipt main_pad_boot;
    NativeMainTextResetReceipt main_text_reset;
    NativeTextureEffectLoadReceipt effect_load;
    NativeTextureEffectBootProfile effect_source;
    // Read-only pre-2344C material snapshot for packets already emitted in
    // this frame. The shared overlay alone owns next-frame mutable materials.
    std::vector<std::array<std::uint8_t,12>> effect_frame_descriptors;
    NativeMainFrameBudgetReceipt main_frame_budget;
    const Impl* common_from_owner=nullptr;
    std::uint64_t common_request_sequence=0,common_preparation_sequence=0;
    bool prepare_common_resources(const std::filesystem::path&,const std::filesystem::path&,
        const NativeColdSceneInputs&,RendererD3D11&,const Impl*,const char**,std::string&);
    const void* staged_from_owner=nullptr;
    std::uint64_t staged_progress_revision=0,staged_request_revision=0;
    OwnedFrontEndHeap heap;
    OwnedNativeSceneHeapBoundary scene_heap_boundary;
    NativePacketArenasReceipt packet_arenas;
    OwnedNativePacketStorage packet_storage;
    NativeAudioStartupContext audio;
    // r607 0x13E (3F5B4) calls in order, one entry per light record (a repeat moves it to the end): presentation only, replayed by
    // the world renderer over the map colour streams (byte 7 flags + 55F3C frame 2).
    std::vector<std::pair<std::uint32_t,std::int32_t>> scene_light_log;
    NativeTextSpeechOwner text_speech;
    OwnedLanguageStringHeap language;
    NativePcText pc_text;
    // r607: the in-game save screen opened by ASL 0x1EC (native-save-menu.h); active while control_77610 == 2.
    NativeSaveMenuState save_menu;bool save_menu_active=false;  // save_slots above is the screen's slot image too
    OwnedSelectedWadStream stream;
    OwnedTpsxLoadPrefix texture;
    OwnedFinuLoadPrefix font;
    OwnedXsplLoad strings;
    OwnedDpsxLoadPrefix scene;
    OwnedDpsxPreviousWaypoint previous;
    OwnedDpsxTailPool pool;
    NativeMapLightRuntimeState map_light;
    OwnedDpsxGroupPending group;
    SelectedProgressImage progress;
    OwnedTropLoad trop;
    OwnedScenePostloop cells;
    OwnedSceneFinish finished;

    std::uint64_t sequence()const noexcept {
        return std::max({main_frame_budget.sequence,effect_load.sequence,main_text_reset.sequence,main_pad_boot.sequence,main_process_tail.fresh_sequence,main_actor_clock.sequence,main_projection.sequence,audio.snapshot().main_options.last_sequence,camera_reset.sequence,particle_boot.snapshot().last_sequence,packet_arenas.last_sequence,entry_order.input_sequence,entry_order.fade_sequence,frame_prefix.actor_light_boot.sequence,hud_state.sequence,window_text_frame.sequence,resource_program.snapshot().last_sequence,cpu_frame.publication_sequence,counter_effect_frame.sequence,transition_globals.last_sequence,book.sequence,heap.snapshot().last_sequence,stream.snapshot().last_sequence,
            scene.snapshot().last_sequence,texture.snapshot().last_sequence,
            font.snapshot().last_sequence,previous.snapshot().last_sequence,
            frame_prefix.sequence,progress.last_sequence,scene_shared.snapshot().last_sequence,actor_arena.snapshot().last_sequence,actor_pools.snapshot().last_sequence,static_pass.snapshot().last_sequence,actor_return.sequence})+1;
    }
};
bool NativeColdSceneContext::Impl::prepare_common_resources(const std::filesystem::path& gam,
    const std::filesystem::path& archive,const NativeColdSceneInputs& input,RendererD3D11& renderer,
    const Impl* retained,const char** resourceStage,std::string& e){
    if(common_prepared||heap.snapshot().known){e="Common preparation requires a fresh unpublished owner";return false;}
    FrontEndHeapProfile hp;LanguageStringHeapProfile lp;
    if(!prepare_front_end_heap(gam,hp,e)||!prepare_language_string_heap(gam,lp,e))return false;
    if(resourceStage)*resourceStage="heap initialization";
    std::uint32_t base=0;
    if(retained){
        NativeSourceRetirementReceipt retiredAudio;
        if(!resource_only||input.language.mode!=3||
           retained->scene_load_preparation.known||!retained->scene_heap_boundary.snapshot().reclaimed||
           !retained->language.snapshot().load_gate_known||retained->language.snapshot().load_gate!=1||
           retained->language.snapshot().generation==UINT64_MAX||
           !retained->audio.inspect_source_retirement(retiredAudio,e)){
            if(e.empty())e="Retained language load requires same prepared/reclaimed scene and retired audio";
            return false;
        }
        heap=retained->heap;language=retained->language;
        if(!inherit_native_scene_heap_boundary(retained->scene_heap_boundary,heap,scene_heap_boundary,e))return false;
    }else if(!initialize_front_end_heap(hp,input.heap,heap,base,e))return false;
    // Observe the SAME native bootstrap heap before per-scene4C54C and
    // archive allocations. The native bootstrap layout remains explicit;
    // this does not qualify all original10604/106CC boot allocations.
    const bool sourceHeap=renderer.source_loading_process().native_loading_callbacks_enabled;
    if(sourceHeap&&!retained&&!capture_native_scene_heap_boundary(hp,2,heap,scene_heap_boundary,e))return false;
    // MAIN10060 ->19418(cold194AC), then10068 ->467DC precede
    //10080 ->4C54C. Keep their allocations on this same owned heap:
    // moving audio/menu before them changes source pointer coordinates.
    if(resourceStage)*resourceStage="language/scene resource buffers";
    auto lc=input.language;lc.generation=retained?retained->language.snapshot().generation+1:1;
    lc.heap_generation=heap.snapshot().generation;lc.sequence=sequence();
    if(retained){
        if(!execute_language_strings_retained(lp,lc,heap,language,e))return false;
        std::printf("SOURCE_LANGUAGE_REENTRY gate=1 table=%u bytes=%u generation=%llu heap_identity_retained=1 original_boot_capture=%llu archive_reads=0 pointer_stores=0 source=19494\n",
            language.snapshot().table_base,language.snapshot().raw_byte_sum,
            static_cast<unsigned long long>(language.snapshot().generation),
            static_cast<unsigned long long>(scene_heap_boundary.snapshot().capture_sequence));
    }else if(!execute_language_strings_cold(lp,lc,archive,heap,language,e))return false;
    {SceneResourceBufferProfile profile;SceneResourceBufferCall call;call.observed=true;call.source_address=0x467dc;call.caller_address=0x10068;call.generation=1;call.heap_generation=heap.snapshot().generation;call.sequence=sequence();if(!prepare_scene_resource_buffers(gam,profile,e)||!initialize_scene_resource_buffers(profile,call,heap,resource_buffers,e))return false;}
    if(resourceStage)*resourceStage="source audio initialization";
    if(!audio.initialize(gam,heap,1,sequence(),e)||!audio.complete_native_irq_binding(e)||
       !audio.complete_native_resource_managers(heap,e))return false;
    if(native_source_menu_bank_enabled()){
        AudioMenuBankProfile menuProfile;std::string menuName;
        if(!prepare_audio_menu_bank(gam,menuProfile,e)||!select_audio_menu_bank_file(menuProfile,input.language.mode,menuName,e))return false;
        if(resourceStage)*resourceStage="global source menu bank";
        std::ifstream menuFile(archive/menuName,std::ios::binary);
        if(!menuFile){e="Global source menu bank unavailable: "+menuName;return false;}
        const std::vector<std::uint8_t> menuBytes((std::istreambuf_iterator<char>(menuFile)),{});
        if(menuFile.bad()){e="Global source menu bank read failed: "+menuName;return false;}
        if(!audio.load_native_menu_bank(menuBytes,heap,e))return false;
    }
    if(retained&&native_source_menu_bank_enabled()){
        for(unsigned at:{0x52u,0x53u,0x54u})if(!progress.primary_known[at]){
            e="Main audio options require actual known saved option bytes";return false;
        }
        if(!audio.apply_source_main_audio_options({progress.primary[0x52],progress.primary[0x53],progress.primary[0x54]},sequence(),e))return false;
    }
    common_preparation_sequence=sequence()-1;
    common_prepared=true;return true;
}
NativeColdSceneContext::NativeColdSceneContext()=default;
NativeColdSceneContext::~NativeColdSceneContext()=default;
const hp1_native::gameplay::ProgressState* NativeColdSceneContext::gameplay_progress()const noexcept{return impl_&&impl_->gameplay_progress_known?&impl_->gameplay_progress:nullptr;}
const hp1_native::gameplay::ProgressAllocation* NativeColdSceneContext::gameplay_allocation()const noexcept{return impl_&&impl_->gameplay_progress_known?&impl_->gameplay_allocation:nullptr;}
bool NativeColdSceneContext::rebind_gameplay_progress(const std::filesystem::path& gam,const ModeProgressionInput& caller,
    std::uint64_t sequence,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->finished.snapshot().returned||impl_->stream.snapshot().next_source_address||
       !impl_->audio.loaded_scene_finished()||!caller.mode_known||caller.current_mode!=impl_->finished.snapshot().mode||
       sequence<=std::max({impl_->finished.snapshot().sequence,impl_->actor_pools.snapshot().last_sequence,impl_->actor_arena.snapshot().last_sequence})){
        error="Native gameplay progress requires current returned scene/mode/order";
        return false;
    }
    ModeProgressionProfile profile;
    if(!prepare_mode_progression(gam,profile,error))return false;
    auto owned=impl_->typed_save;hp1_native::gameplay::ProgressState typed;
    hp1_native::gameplay::ProgressAllocation allocation;ModeProgressionResult mode;
    if(impl_->loading_caller.prefix_returned){
        mode=impl_->loading_caller.prelude.progression;
        if(!bind_selected_progress_after_mode(mode,impl_->progress,sequence,owned,typed,allocation,error))return false;
    }else if(!rebind_selected_progress(profile,caller,impl_->progress,sequence,owned,typed,allocation,mode,error))return false;
    impl_->typed_save=owned;impl_->progress=owned.snapshot();impl_->gameplay_progress=typed;
    impl_->gameplay_allocation=allocation;impl_->progression=mode;impl_->progression_input=impl_->loading_caller.prefix_returned?impl_->loading_caller.prelude.input:caller;impl_->gameplay_progress_known=true;
    return true;
}
const ActorPoolBootstrapSnapshot* NativeColdSceneContext::actor_pools()const noexcept{return impl_&&impl_->actor_pools.snapshot().known?&impl_->actor_pools.snapshot():nullptr;}
const WordArenaSnapshot* NativeColdSceneContext::actor_arena()const noexcept{return impl_&&impl_->actor_pools.snapshot().known?&impl_->actor_arena.snapshot():nullptr;}
const hp1_native::gameplay::Globals* NativeColdSceneContext::actor_globals()const noexcept{return impl_&&impl_->actor_level_context.ready?&impl_->actor_globals:nullptr;}
const LevelGlobalsContext* NativeColdSceneContext::actor_level_context()const noexcept{return impl_&&impl_->actor_level_context.ready?&impl_->actor_level_context:nullptr;}
bool NativeColdSceneContext::bootstrap_actor_storage(const std::filesystem::path& gam,const ActorPoolBootstrapCall& call,
    const hp1_native::gameplay::Globals& preimage,std::string& error){
    return bootstrap_actor_storage_impl(gam,call,preimage,false,error);
}
bool NativeColdSceneContext::bootstrap_actor_storage_impl(const std::filesystem::path& gam,const ActorPoolBootstrapCall& call,
    const hp1_native::gameplay::Globals& preimage,bool resourcePreparation,std::string& error){
    error.clear();
    if(impl_&&impl_->resource_only&&!resourcePreparation){error="Resource-only candidate has no gameplay activation/lifetime handoff";return false;}
    if(!impl_||impl_->native_retired||!impl_->gameplay_progress_known||impl_->actor_pools.snapshot().known||
       !impl_->finished.snapshot().returned||!impl_->audio.matches_loaded_scene_stream(impl_->stream,impl_->heap)||
       !call.observed||call.source_address!=0x36CDC||!call.word_count_publication_observed||
       call.published_words!=impl_->scene.snapshot().local_pool_bytes||call.sequence<impl_->sequence()||impl_->post_actor.active){
        error="Shared actor bootstrap requires typed current scene/source publication/order";return false;
    }
    try{
        CastleHubLevelRecords level;LevelRecordsError failure;
        if(load_castle_hub_records(impl_->source_wad,level,&failure)!=LevelRecordsStatus::Ok||
           level.dpsx!=impl_->scene.snapshot().original_bytes||
           (level.local_pool_kib<<10)!=impl_->scene.snapshot().local_pool_bytes){
            error="Shared actor bootstrap WAD differs from owned loaded DPSX";return false;
        }
        ActorPoolBootstrapProfile profile;
        if(!prepare_actor_pool_bootstrap(gam,level,profile,error))return false;
        auto heap=impl_->heap;auto arena=impl_->actor_arena;auto pools=impl_->actor_pools;
        auto globals=preimage;LevelGlobalsContext context;
        if(!execute_actor_pool_bootstrap(profile,call,heap,arena,pools,error))return false;
        ActorPoolGlobalsResetCall reset;reset.observed=true;reset.saved_episode_observed=true;
        reset.source_address=0x36E88;reset.saved_episode=impl_->progress.primary[2];
        reset.generation=pools.snapshot().generation;reset.sequence=pools.snapshot().last_sequence+1;
        if(!execute_actor_pool_globals_reset(profile,reset,pools,globals,context,error)||
           !impl_->audio.matches_loaded_scene_stream(impl_->stream,heap))return false;
        // Only actor memory and globals advance. The audio owner's finished-loader
        // witness stays historical; no post-bootstrap audio frame is admitted here.
        impl_->heap=std::move(heap);impl_->actor_arena=std::move(arena);impl_->actor_pools=std::move(pools);
        impl_->global_references={pools.snapshot().generation,{}};
        impl_->actor_globals=globals;impl_->actor_level_context=context;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
const StaticActorPrefixSnapshot* NativeColdSceneContext::static_actor_pass()const noexcept{return impl_&&impl_->static_pass.snapshot().known?&impl_->static_pass.snapshot():nullptr;}
const std::vector<StaticActorPrefixSnapshot>* NativeColdSceneContext::static_actor_receipts()const noexcept{return impl_&&impl_->static_pass.snapshot().known?&impl_->static_receipts:nullptr;}
bool NativeColdSceneContext::begin_static_actors(const std::filesystem::path& gam,const StaticActorPassBeginCall& call,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||impl_->resource_only||!impl_->actor_level_context.ready||impl_->static_pass.snapshot().known||call.sequence<impl_->sequence()){
        error="Shared static pass requires current actor globals/pools/order";return false;
    }
    try{
        CastleHubLevelRecords level;LevelRecordsError failure;
        if(load_castle_hub_records(impl_->source_wad,level,&failure)!=LevelRecordsStatus::Ok||level.dpsx!=impl_->scene.snapshot().original_bytes){
            error="Shared static pass WAD differs from owned DPSX";return false;
        }
        StaticActorPrefixProfile profile;
        if(!prepare_static_actor_prefix(gam,level,profile,error))return false;
        auto pools=impl_->actor_pools;auto pass=impl_->static_pass;
        if(!begin_static_actor_pass(profile,call,pools,pass,error))return false;
        {std::string pieceError;if(!build_native_map_piece_state(level,impl_->map_piece_data,impl_->map_pieces,pieceError)){impl_->map_piece_data=NativeMapPieceData{};impl_->map_pieces=NativeMapPieceState{};}}
        impl_->animation_source_admission.reset();impl_->actor_source=std::move(level);impl_->static_profile=std::move(profile);impl_->actor_pools=std::move(pools);impl_->static_pass=std::move(pass);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::construct_next_actor(const StaticActorPrefixCall& call,const StaticActorStorageCall& storage,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->static_pass.snapshot().known||call.sequence<impl_->sequence()||
       call.sequence>UINT64_MAX-3||!call.relocation_observed||call.scene_coordinate!=impl_->scene.snapshot().base){
        error="Shared constructor requires current record/order/owned scene relocation";return false;
    }
    try{
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;auto pass=impl_->static_pass;
        if(!execute_static_actor_prefix(impl_->static_profile,call,pools,arena,pass,error))return false;
        if(pass.snapshot().pending){
            auto continuation=storage;continuation.source_address=pass.snapshot().next_source_address;
            continuation.generation=call.generation;continuation.sequence=call.sequence+1;
            if(!continue_static_actor_storage(impl_->static_profile,continuation,pools,arena,pass,error))return false;
            StaticActorMatrixCall matrix;matrix.observed=true;matrix.source_address=0x34528;
            matrix.generation=call.generation;matrix.sequence=call.sequence+2;
            if(!continue_static_actor_matrix(impl_->static_profile,matrix,pools,arena,pass,error))return false;
            StaticActorListCall list;list.observed=true;list.source_address=0x34BD0;
            list.generation=call.generation;list.sequence=call.sequence+3;
            if(!continue_static_actor_list(impl_->static_profile,list,pools,arena,pass,error))return false;
        }
        auto receipts=impl_->static_receipts;receipts.push_back(pass.snapshot());
        impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);
        impl_->static_pass=std::move(pass);impl_->static_receipts=std::move(receipts);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
const NativeActorBootstrapGlobals* NativeColdSceneContext::actor_bootstrap_globals()const noexcept{return impl_&&impl_->actor_bootstrap_globals.known?&impl_->actor_bootstrap_globals:nullptr;}
const NativeActorBootstrapReturn* NativeColdSceneContext::actor_bootstrap_return()const noexcept{return impl_&&impl_->actor_return.returned?&impl_->actor_return:nullptr;}
const NativePcText* NativeColdSceneContext::pc_text()const noexcept{return impl_&&impl_->pc_text.loaded?&impl_->pc_text:nullptr;}
const hp1_native::text::GameStrings* NativeColdSceneContext::game_strings()const noexcept{return impl_&&impl_->language.snapshot().known?&impl_->language.snapshot().strings:nullptr;}
const NativeSaveMenuState* NativeColdSceneContext::save_menu()const noexcept{return impl_&&impl_->save_menu_active?&impl_->save_menu:nullptr;}
const SelectedSaveSlots* NativeColdSceneContext::save_screen_slots()const noexcept{return impl_&&impl_->save_menu_active?&impl_->save_slots:nullptr;}
bool NativeColdSceneContext::diagnostic_open_save_screen(std::string& error){
    if(!impl_||impl_->native_retired||impl_->save_menu_active||!impl_->transition_globals.callback_known){error="Diagnostic save screen needs an idle loaded scene";return false;}
    auto raw=impl_->progress;auto globals=impl_->transition_globals;auto menu=impl_->save_menu;NativeSaveScreenOpen opened;
    if(!native_open_save_screen_1ec(raw,globals,impl_->finished.snapshot().mode,menu,opened,error))return false;
    if(impl_->gameplay_progress_known){OwnedSelectedProgressImage witness;if(!observe_selected_progress_image(raw,impl_->gameplay_progress,witness,error))return false;}
    impl_->progress=std::move(raw);impl_->transition_globals=globals;impl_->save_menu=menu;impl_->save_menu_active=true;
    std::cout<<"SAVE_SCREEN opened diagnostic=1 e8c="<<menu.gp_e8c<<'\n';return true;
}
bool NativeColdSceneContext::step_save_screen(std::uint32_t pad,NativeSaveMenuBackend& storage,NativeSaveMenuResult& out,bool& resume,std::string& error){
    resume=false;out.calls.clear();
    if(!impl_||impl_->native_retired||!impl_->save_menu_active){error="No in-game save screen is open";return false;}
    if(!impl_->transition_globals.callback_known){error="Save screen scene callback 789CC unknown";return false;}
    auto menu=impl_->save_menu;auto slots=impl_->save_slots;auto raw=impl_->progress;NativeSaveMenuResult result;
    menu.pad=pad&0xffffu;menu.pause_789cc=impl_->transition_globals.callback_789cc;menu.pad_words_cleared=false;
    if(!native_save_menu_frame(menu,slots,raw,storage,result,error)||!native_save_menu_input(menu,slots,raw,result,error))return false;
    for(const auto& call:result.calls){
        switch(call.pc){
        case native_menu_text:case native_menu_line:case native_menu_option:case native_menu_sound:case native_menu_sound_play:case native_menu_slot_list:break;
        case native_menu_resume:resume=true;break;
        default:error="Save screen game-data call not recovered for the in-game save: "+std::to_string(call.pc);return false;
        }
    }
    if(menu.gp_e84!=0){error="Save screen switched to the front-end load menu in game";return false;}
    if(impl_->gameplay_progress_known){OwnedSelectedProgressImage witness;if(!observe_selected_progress_image(raw,impl_->gameplay_progress,witness,error))return false;}
    impl_->save_menu=menu;impl_->save_slots=std::move(slots);impl_->progress=std::move(raw);
    if(menu.control_77610==0)impl_->save_menu_active=false;
    out=std::move(result);error.clear();return true;
}
const NativeSaveMenuResult* NativeColdSceneContext::source_save_menu_calls()const noexcept{
    return impl_&&impl_->save_draw.ready?&impl_->save_draw.calls:nullptr;
}
bool NativeColdSceneContext::begin_source_save_menu_frame(RendererD3D11& renderer,std::uint32_t pad,NativeSaveMenuBackend& storage,std::string& error){
    if(!impl_||impl_->native_retired){error="GPU save frame needs its active world";return false;}
    const auto& cpu=impl_->cpu_frame;
    if(impl_->save_draw.ready){
        if(impl_->save_draw.ordinal==cpu.ordinal&&impl_->save_draw.scene_owner==cpu.scene_owner&&impl_->save_draw.pad==(pad&0xffffu)&&impl_->save_draw.renderer==&renderer&&impl_->save_draw.backend==&storage&&renderer.source_graphics_ordering()&&renderer.source_graphics_ordering()->scene_owner==cpu.scene_owner){error.clear();return true;}
        error="GPU save effect receipt belongs to another frame/input";return false;
    }
    if(!cpu.begun||cpu.published||!cpu.screen_effects_checked||!cpu.budget_sample_known||(!cpu.budget_carried&&cpu.budget_sample_control!=2)||cpu.hud_control!=2||!impl_->save_menu_active||impl_->save_menu.control_77610!=2){error="GPU save needs actual control2 HUD/30394 before318B8";return false;}
    if(!renderer.source_graphics_ordering()||renderer.source_graphics_ordering()->revision!=cpu.ordering_revision){error="GPU save CPU ordering boundary changed";return false;}
    NativePresentationClockSnapshot tick;if(!renderer.sample_source_presentation_clock(tick,error)||!tick.initialized){if(error.empty())error="GPU save needs actual presentation clock admission";return false;}
    Impl::SaveDrawFrame next;next.renderer=&renderer;next.backend=&storage;next.ordinal=cpu.ordinal;next.scene_owner=cpu.scene_owner;next.ordering_revision=cpu.ordering_revision;next.pad=pad&0xffffu;next.clock=tick.counter_78afc;next.selected=impl_->save_menu.slot;next.slots=impl_->save_slots;
    const auto& shared=impl_->scene_shared.snapshot();next.descriptor_known=shared.texture_relative_known[6];next.descriptor=shared.texture_relative_words[6];
    bool resume=false;if(!step_save_screen(next.pad,storage,next.calls,resume,error))return false;
    // All fallible source/storage work above completed once. Moves below do
    // not allocate;the receipt survives every subsequent draw refusal/retry.
    next.ready=true;impl_->save_draw=std::move(next);error.clear();return true;
}
bool NativeColdSceneContext::append_source_save_menu_packets(RendererD3D11& renderer,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->save_draw.ready){error="GPU save draw needs the actual318B8/24D34 receipt";return false;}
    auto& pending=impl_->save_draw;auto& cpu=impl_->cpu_frame;
    if(pending.ordinal!=cpu.ordinal||pending.scene_owner!=cpu.scene_owner||pending.renderer!=&renderer){error="GPU save draw receipt is stale or foreign";return false;}
    if(pending.drawn){if(!cpu.save_menu_checked||!renderer.source_graphics_ordering()||renderer.source_graphics_ordering()->scene_owner!=cpu.scene_owner){error="GPU save draw receipt lost its current scene/CPU publication";return false;}error.clear();return true;}
    if(!cpu.begun||cpu.published||!cpu.screen_effects_checked||cpu.hud_control!=2||!cpu.budget_sample_known||(!cpu.budget_carried&&cpu.budget_sample_control!=2)||cpu.ordering_revision!=pending.ordering_revision){error="GPU save draw is outside its original control2 boundary";return false;}
    try{
        if(!impl_->save_draw_profile.ready()&&!prepare_native_save_slot_draw(impl_->source_gam,impl_->save_draw_profile,error))return false;
        if(!impl_->menu_text_profile.ready()&&!prepare_native_menu_text(impl_->source_gam,impl_->menu_text_profile,error))return false;
        const auto* common=game_strings();if(!common){error="GPU save common strings unavailable";return false;}
        auto storage=impl_->packet_storage;auto begin=impl_->cpu_begin;auto font=impl_->font;NativeGraphicsPacketFrame prefix;
        if(!prepare_source_packet_frame(renderer,prefix,error))return false;
        NativeFinuGlyphInput input;input.font=&NativeFinuRuntimeAccess::font(font);input.index=cpu.index;input.table_coordinate=begin.after.current_table;input.cursor=begin.after.packet_cursors[input.index];input.head=begin.after.tables[input.index].words[0];auto& buffer=storage.state_.buffers[input.index];input.buffer_base=buffer.base;input.buffer_bytes=unsigned(buffer.bytes.size());input.frame_known=true;
        bool x=false,y=false;for(const auto& w:impl_->texture.snapshot().writes){if(w.address==0x78a88){input.font_x=w.value;x=true;}if(w.address==0x78a8c){input.font_y=w.value;y=true;}}input.coordinates_known=x&&y;
        NativeHudSpriteInput sprites;sprites.widget=impl_->hud_widget;sprites.controls=impl_->hud_state.controls;sprites.index=input.index;sprites.table_coordinate=input.table_coordinate;sprites.cursor=input.cursor;sprites.head=input.head;sprites.frame_known=true;sprites.packet.coordinate=buffer.base;sprites.packet.bytes=buffer.bytes;sprites.packet.known=buffer.known;
        if(!snapshot_source_hud_descriptors(sprites.descriptors,sprites.descriptor_selector,error))return false;
        sprites.descriptor_selector_known=true;
        // GP+D10 is owned by scene_shared. Refresh this overlapping read view;
        // no original store or second mutable global authority is introduced.
        if(pending.descriptor_known&&sprites.widget.coordinate<=0x78308&&std::uint64_t(sprites.widget.coordinate)+sprites.widget.bytes.size()>=0x7830c)for(unsigned j=0;j<4;++j){const auto at=0x78308-sprites.widget.coordinate+j;sprites.widget.bytes[at]=std::uint8_t(pending.descriptor>>(8*j));sprites.widget.known[at]=1;}
        NativeSaveSlotDrawInput slots;slots.slots=&pending.slots;slots.selected=pending.selected;slots.selected_known=true;slots.clock_78afc=pending.clock;slots.clock_known=true;slots.card_descriptor_78308=pending.descriptor;slots.card_descriptor_known=pending.descriptor_known;
        NativeSaveMenuDrawPlan draw;if(!plan_native_save_menu_draw(impl_->save_draw_profile,impl_->menu_text_profile,impl_->hud_frame_profile.glyph,impl_->hud_frame_profile.sprite,input,sprites,slots,pending.calls,*common,impl_->menu_pulse,draw,error))return false;
        if(!impl_->screen_effects_profile.ready()){error="GPU save28388 source profile unavailable";return false;}
        NativeScreenEffectsInput tintInput;tintInput.index=input.index;tintInput.table=input.table_coordinate;tintInput.cursor=draw.rendered.text.cursor;tintInput.packet=draw.packet;tintInput.head0=draw.rendered.text.head;tintInput.head3=begin.after.tables[input.index].words[3];
        if(!native_screen_effects_detail::backing(tintInput,28,error))return false;
        NativeScreenEffectsPlan tint;tint.packet=draw.packet;tint.cursor=tintInput.cursor;tint.head0=tintInput.head0;tint.head3=tintInput.head3;native_screen_effects_detail::tint(tint,tintInput);
        const auto packets=2ull*draw.rendered.text.emitted+draw.sprites+tint.packets;
        if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="GPU save packet backing exhausted";return false;}
        buffer.bytes=std::move(tint.packet.bytes);buffer.known=std::move(tint.packet.known);++storage.state_.revision;storage.state_.emitted_packets+=packets;
        begin.after.packet_cursors[input.index]=tint.cursor;begin.after.tables[input.index].words[0]=tint.head0;
        auto glyphs=impl_->hud_glyph_commands;glyphs.insert(glyphs.end(),draw.rendered.text.glyph_commands.begin(),draw.rendered.text.glyph_commands.end());
        const auto last=std::max(impl_->sequence(),NativeFinuRuntimeAccess::font(font).last_sequence);if(last==UINT64_MAX){error="GPU save font sequence exhausted";return false;}const auto sequence=last+1;
        NativeFinuRuntimeAccess::font(font)=std::move(draw.rendered.text.font);NativeFinuRuntimeAccess::font(font).last_sequence=sequence;
        auto before=storage;prefix.begin_=begin;prefix.storage_=storage;
        if(!renderer.publish_source_cpu_ordering(prefix,*this,error))return false;
        impl_->packet_storage=std::move(storage);impl_->cpu_before_storage=std::move(before);impl_->cpu_begin=std::move(begin);impl_->font=std::move(font);impl_->hud_widget=std::move(draw.widget);impl_->menu_pulse=draw.rendered.pulse;impl_->hud_glyph_commands=std::move(glyphs);
        cpu.ordering_revision=renderer.source_graphics_ordering()->revision;cpu.save_menu_checked=true;cpu.save_menu_sequence=sequence;cpu.save_menu_labels=draw.labels;cpu.save_menu_glyphs=draw.rendered.text.emitted;cpu.save_menu_sprites=draw.sprites;cpu.save_menu_tint_packets=tint.packets;pending.drawn=true;error.clear();return true;
    }catch(const std::exception& ex){error=std::string("GPU save menu publication: ")+ex.what();return false;}
}
bool NativeColdSceneContext::apply_option_bytes(const SelectedProgressImage& from,std::string& error,const std::uint16_t* hud_flags){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Option bytes need a current active scene";return false;}
    auto raw=impl_->progress;
    for(const unsigned at:{0x52u,0x53u,0x54u,0x55u,0x56u,0x57u,0x570u,0x571u}){
        if(!from.primary_known.test(at)){error="Option byte unknown: "+std::to_string(at);return false;}
        raw.primary[at]=from.primary[at];raw.primary_known.set(at);
        if(from.backup_known.test(at)){raw.backup[at]=from.backup[at];raw.backup_known.set(at);}   // 3418C writes primary only
    }
    auto witness=impl_->typed_save;
    if(impl_->gameplay_progress_known)raw.last_sequence=impl_->sequence();
    if(impl_->gameplay_progress_known&&!observe_selected_progress_image(raw,impl_->gameplay_progress,witness,error))return false;
    impl_->progress=std::move(raw);impl_->typed_save=std::move(witness);
    if(hud_flags)impl_->actor_globals.hud_panel.flags=*hud_flags;
    error.clear();return true;
}
bool NativeColdSceneContext::finish_actor_bootstrap(std::uint64_t sequence,std::string& error){
    return finish_actor_bootstrap_impl(sequence,false,error);
}
bool NativeColdSceneContext::finish_actor_bootstrap_impl(std::uint64_t sequence,bool privatePreparation,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||(impl_->resource_only&&!privatePreparation)||impl_->actor_return.returned||!impl_->static_pass.snapshot().known||
       impl_->static_pass.snapshot().pending||impl_->static_pass.snapshot().next_source_address!=0x36CB8||
       impl_->actor_pools.snapshot().next_source_address!=0x36CB8||
       !impl_->scene.doors().snapshot().marker_known||!impl_->language.snapshot().known||
       !sequence||sequence<impl_->sequence()){
        error="Actor bootstrap return requires completed records/current marker/selector/order";return false;
    }
    NativeActorBootstrapReturn result;result.returned=true;result.sequence=sequence;
    result.selected_marker=impl_->scene.doors().snapshot().marker; //42B64 ->42B6C current78AD4 to7C7F4
    result.selector_q12=impl_->language.snapshot().selector<<12; //36E9C ->36EB0 ->36EB8
    result.source_return=0x36EBC;result.stack_restore=0x20;
    NativeActorBootstrapGlobals globals;globals.known=true;
    globals.current_marker=result.selected_marker;globals.language_selector_q12=result.selector_q12;
    // These native variables ARE the bounded source-store effects. Future consumers
    // read this owner; no guest RAM or detached trace-only globals are introduced.
    try{
        std::vector<NativeActorVmSnapshot> states(impl_->static_receipts.size());
        WordArenaProfile profile;if(!prepare_word_arena(impl_->source_gam,profile,error))return false;
        ProgressBackupProfile backupProfile;if(!prepare_progress_backup(impl_->source_gam,backupProfile,error))return false;
        SaveControlStoreProfile controlProfile;if(!prepare_save_control_store(impl_->source_gam,controlProfile,error))return false;
        SceneSharedStoreProfile sharedProfile;if(!prepare_scene_shared_store(impl_->source_gam,sharedProfile,error))return false;
        {   // 0x77620 is read by the original (0x3ADF8 ...) but stored by no instruction: its value is the executable image word.
            std::ifstream image(impl_->source_gam,std::ios::binary);std::array<char,4> word{};image.seekg(0x77620-0xF800);
            if(!image.read(word.data(),4)){error="Executable image word 0x77620 unavailable";return false;}
            std::uint32_t value=0;for(unsigned b=0;b<4;++b)value|=std::uint32_t(std::uint8_t(word[b]))<<(8*b);
            impl_->image_77620=value;impl_->image_77620_known=true;
        }
        ActorUpdateOrderProfile orderProfile;if(!prepare_actor_update_order(impl_->source_gam,orderProfile,error))return false;
        NativeActorFramePrefixProfile frameProfile;ModelTextureOverlay resources;
        if(!prepare_actor_frame_prefix(impl_->source_gam,frameProfile,error)||
           !initialize_actor_frame_resources(frameProfile,impl_->scene.snapshot(),impl_->texture.snapshot(),impl_->actor_pools.snapshot(),resources,error))return false;
        ParticleTemplateSourceProfile templateProfile;if(!prepare_particle_template_source(impl_->source_gam,templateProfile,error))return false;
        ParticleBootSource particleProfile;if((impl_->actor_source.dpsx_flags&0x10)&&!prepare_particle_boot_source(impl_->source_gam,impl_->actor_source,particleProfile,error))return false;
        FrontEndHeapProfile particleHeapProfile;if(!prepare_front_end_heap(impl_->source_gam,particleHeapProfile,error))return false;
        for(std::size_t i=0;i<states.size();++i){
            const auto& receipt=impl_->static_receipts[i];
            if(receipt.outcome!=StaticActorPrefixSnapshot::Outcome::Constructed)continue;
            if(!snapshot_constructed_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,
                impl_->actor_pools,impl_->actor_arena,receipt,states[i],error))return false;
        }
        NativeActorCameraBindProfile cameraProfile;if(!prepare_native_actor_camera_bind(impl_->source_gam,cameraProfile,error))return false;
        NativeRuntimeGainProfile gainProfile;if(!prepare_native_runtime_gain(impl_->source_gam,gainProfile,error))return false;
        NativeStoryBookProfile bookProfile;NativeStoryBookSnapshot book;
        if(!prepare_native_story_book(impl_->source_gam,bookProfile,error)||
           !initialize_native_story_book(bookProfile,impl_->entry,impl_->heap.snapshot().generation,sequence,book,error)){return false;}
        SourceCameraTables bookTables;if(!load_source_camera_tables(impl_->source_gam,bookTables,error)){return false;}
        SourceAudioSpatialProfile listenerProfile;if(!prepare_source_audio_spatial(impl_->source_gam,listenerProfile,error))return false;
        PlayerPoseTables actorPoseTables;if(!load_player_pose_tables(impl_->source_gam,actorPoseTables,error))return false;
        NativeOwnedCameraFloorProfile floorProfile;std::string floorPreparation;prepare_owned_camera_floor(impl_->source_gam,impl_->actor_source,floorProfile,floorPreparation);
        SourceAngleTable angleTable;if(!load_source_angle_table(impl_->source_gam,angleTable,error))return false;
        NativeContactSlopeProfile slopeProfile;if(!prepare_native_contact_slope(impl_->source_gam,bookTables,angleTable,slopeProfile,error)){return false;}
        NativeDistance12CProfile distanceProfile;if(!prepare_native_distance12c(impl_->source_gam,distanceProfile,error))return false;
        NativeActorDirectionProfile directionProfile;if(!prepare_native_actor_direction(impl_->source_gam,directionProfile,error))return false;
        ActorAnimationContextProfile animationProfile;if(!prepare_actor_animation_context(impl_->source_gam,animationProfile,error))return false;
        // All allocation/profile validation finished before fixed owner publication.
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->book_tables)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->book_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->book)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->listener_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->runtime_gain_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->actor_pose_tables)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->camera_c6_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->floor_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->angle138_table)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->distance12c_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->direction_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->actor_vm_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->progress_backup_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->save_control_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->scene_shared_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->actor_order_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->frame_prefix_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->frame_resources)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->template_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->particle_boot_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->particle_heap_profile)>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(impl_->actor_vm)>);
        impl_->book_tables=std::move(bookTables);
        impl_->book_profile=std::move(bookProfile);
        impl_->book=std::move(book);
        impl_->listener_profile=std::move(listenerProfile);
        impl_->runtime_gain_profile=std::move(gainProfile);
        impl_->actor_pose_tables=std::move(actorPoseTables);
        impl_->camera_c6_profile=std::move(cameraProfile);
        impl_->floor_profile=std::move(floorProfile);
        impl_->angle138_table=std::move(angleTable);
        impl_->slope_profile=slopeProfile;
        impl_->distance12c_profile=std::move(distanceProfile);
        impl_->direction_profile=std::move(directionProfile);
        impl_->actor_vm_profile=std::move(profile);
        impl_->progress_backup_profile=std::move(backupProfile);
        impl_->save_control_profile=std::move(controlProfile);
        impl_->scene_shared_profile=std::move(sharedProfile);
        impl_->actor_order_profile=std::move(orderProfile);
        impl_->frame_prefix_profile=std::move(frameProfile);
        impl_->frame_resources=std::move(resources);
        impl_->template_profile=std::move(templateProfile);
        impl_->particle_boot_profile=std::move(particleProfile);
        impl_->particle_heap_profile=std::move(particleHeapProfile);
        impl_->actor_vm=std::move(states);impl_->animation_context_profile=std::move(animationProfile);impl_->animation_contexts={};
        impl_->actor_pose_tables_known=true;impl_->actor_bootstrap_globals=globals;impl_->actor_return=result;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::snapshot_actor_vm(const std::filesystem::path& gam,std::uint32_t index,NativeActorVmSnapshot& out,std::string& error)const{
    error.clear();
    if(!impl_||!impl_->actor_return.returned||index>=impl_->actor_vm.size()){
        error="VM snapshot requires returned bootstrap/current record";return false;
    }
    if(gam!=impl_->source_gam||index>=impl_->actor_vm.size()||!impl_->actor_vm[index].known){
        error="VM current owner/source/record unavailable";return false;
    }
    try{auto view=impl_->actor_vm[index];out=std::move(view);return true;}catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::snapshot_actor_reference(std::int32_t token,std::uint32_t origin,std::uint32_t& out,std::string& error)const{
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned){error="Actor reference requires current returned owner";return false;}
    try{
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
        NativeActorReferenceResolver resolver{&world,&impl_->actor_reference_bank,&impl_->scene.snapshot(),&impl_->actor_source};std::uint32_t raw=0;
        if(!NativeActorReferenceResolver::encode(&resolver,token,origin,raw)){error="Actor reference current lease differs";return false;}
        out=raw;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::snapshot_actor_animation_context(std::uint32_t index,OwnedActorAnimationContext& out,std::string& error)const{
    error.clear();if(!impl_||index>=impl_->actor_vm.size()||!impl_->actor_vm[index].known){error="Animation context current actor unavailable";return false;}
    try{NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
        return snapshot_native_actor_animation_context(world,impl_->animation_contexts,index,impl_->actor_vm[index].slot,out,error);
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::commit_actor_vm(const NativeActorVmSnapshot& before,const hp1_native::gameplay::ActorState& after,
    std::uint64_t sequence,NativeActorVmSnapshot& out,std::string& error){
    error.clear();if(!impl_||impl_->native_retired||!impl_->actor_return.returned||before.record_index>=impl_->actor_vm.size()||sequence<impl_->sequence()){
        error="Actor VM commit requires current returned world/record/order";return false;
    }
    const auto& current=impl_->actor_vm.at(before.record_index);
    if(!before.known||!current.known||before.slot!=current.slot||before.generation!=current.generation||before.revision!=current.revision||
       before.entry.script_index!=current.entry.script_index||before.entry.word_offset!=current.entry.word_offset||
       before.entry.dpsx_offset!=current.entry.dpsx_offset||before.script_words!=current.script_words||
       !same_actor_state(before.state,current.state)){
        error="Actor VM commit typed preimage differs from current owner";return false;
    }
    const auto& profile=impl_->actor_vm_profile; // Qualified at bootstrap, same live owner.
    NativeReferenceResolver resolver{{&impl_->templates,&impl_->template_references,before.generation},{&impl_->actor_vm_profile,&impl_->actor_arena,&impl_->arena_references,before.generation},{&impl_->global_references,before.generation}};resolver.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
    NativeLocalReferenceWorld localEncodingWorld{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
    NativeLocalReferenceResolver localEncoding{&localEncodingWorld,&impl_->local_reference_bank};
    resolver.local_user=&localEncoding;resolver.local_encoder=&NativeLocalReferenceResolver::encode;
    NativeActorReferenceResolver actorEncoding{&localEncodingWorld,&impl_->actor_reference_bank,&impl_->scene.snapshot(),&impl_->actor_source};resolver.actor_user=&actorEncoding;resolver.actor_encoder=&NativeActorReferenceResolver::encode_historical;resolver.actor_field_encoder=&NativeActorReferenceResolver::encode_field;resolver.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;resolver.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
    try{
        auto states=impl_->actor_vm;auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;
        NativeActorVmSnapshot committed;
        const NativeActorVmWritebackCall write{sequence,&resolver,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
        if(before.record_index<impl_->static_receipts.size()){
            if(!commit_native_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,impl_->static_receipts[before.record_index],before,after,write,pools,arena,committed,error))return false;
        }else{
            const auto birth=std::find_if(impl_->dynamic_bindings.begin(),impl_->dynamic_bindings.end(),[&](const auto& b){return b.runtime_id()==before.record_index;});
            if(birth==impl_->dynamic_bindings.end()){error="Actor VM runtime identity lacks dynamic birth";return false;}
            if(!commit_native_dynamic_actor_vm(profile,impl_->actor_source,*birth,before,after,write,pools,arena,committed,error))return false;
        }
        committed.revision=sequence;states.at(before.record_index)=committed;
        auto published=committed;out=std::move(published); // Allocating copies precede publication.
        impl_->actor_vm=std::move(states);impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
const ModelTextureOverlay* NativeColdSceneContext::frame_texture_resources()const noexcept{
    return impl_&&impl_->actor_return.returned&&impl_->frame_resources.ready?&impl_->frame_resources:nullptr;
}
const NativeHudStateSnapshot* NativeColdSceneContext::source_hud_state()const noexcept{return impl_&&impl_->hud_state.initialized?&impl_->hud_state:nullptr;}
bool NativeColdSceneContext::snapshot_source_hud_process(NativeHudProcessSnapshot& out,std::string& error)const{
    if(!impl_||!impl_->hud_process_bound){error="HUD process data owner unavailable";return false;}
    try{NativeHudProcessSnapshot next;next.qualified=true;next.process=impl_->hud_state.process;next.source_fingerprint=impl_->hud_source_fingerprint;next.screen_effects=impl_->screen_effects;next.menu_pulse=impl_->menu_pulse;next.hud=impl_->hud_state;next.widget=impl_->hud_widget;next.history=impl_->hud_history;for(unsigned j=0;j<3;++j){next.selectors[j]=impl_->scene_shared.snapshot().texture_relative_words[4+j];next.selectors_known[j]=impl_->scene_shared.snapshot().texture_relative_known[4+j];}out=std::move(next);error.clear();return true;}catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::prepare_source_entry_heap(RendererD3D11& renderer,std::uint64_t process,
    const NativeHudProcessSnapshot* predecessor,std::string& error){
    if(!renderer.source_loading_process().native_loading_callbacks_enabled){error.clear();return true;}
    if(!impl_||impl_->native_retired||!process||impl_->screen_effects_entry_prepared||impl_->actor_pools.snapshot().known||
       !impl_->finished.snapshot().returned||!impl_->loading_caller.control_loader_connected){
        error="Scene heap tail requires actual fresh loader before bootstrap on the current process";return false;}
    try{
        NativeHudProcessDataProfile data;NativeHudProcessSnapshot owner;NativeScreenEffectsProfile profile;
        if(!prepare_native_hud_process_data(impl_->source_gam,data,error)||!birth_native_hud_process_data(data,process,owner,error)||
           !prepare_native_screen_effects(impl_->source_gam,profile,error))return false;
        if(predecessor){
            if(!predecessor->qualified||predecessor->process!=process||predecessor->source_fingerprint!=owner.source_fingerprint||
               !predecessor->screen_effects.initialized){error="Scene heap tail has foreign screen-effects predecessor";return false;}
            owner.screen_effects=predecessor->screen_effects;
        }
        if(!enter_native_screen_effects_level(profile,impl_->finished.snapshot().returned,owner.screen_effects,error)||
           !renderer.accept_source_loading_heap_return(impl_->source_gam,impl_->loading_caller,impl_->heap,process,error))return false;
        // All fallible staging and immutable receipt allocations precede this
        // publication. HUD binding later adopts this SAME early reset.
        impl_->screen_effects=owner.screen_effects;impl_->screen_effects_profile=profile;
        impl_->screen_effects_entry_process=process;impl_->screen_effects_entry_fingerprint=owner.source_fingerprint;
        impl_->screen_effects_entry_prepared=true;impl_->loading_caller=renderer.source_loading_caller();
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Scene heap tail: ")+ex.what();return false;}
}
bool NativeColdSceneContext::bind_source_hud_process(const OwnedProcessFrameBudget& process,const NativeHudProcessSnapshot* predecessor,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->hud_process_bound||impl_->frame_prefix.known||impl_->cpu_frame.begun||!impl_->hud_state.local.bytes.empty()||!process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open){error="HUD data binding needs fresh context and same closed process before first actor/draw";return false;}
    try{NativeHudProcessDataProfile profile;if(!prepare_native_hud_process_data(impl_->source_gam,profile,error))return false;NativeHudProcessSnapshot next;if(!birth_native_hud_process_data(profile,process.snapshot().process_id,next,error))return false;
        if(predecessor){if(!predecessor->qualified||predecessor->process!=next.process||predecessor->source_fingerprint!=next.source_fingerprint||predecessor->hud.local.coordinate!=next.hud.local.coordinate||predecessor->hud.local.bytes.size()!=next.hud.local.bytes.size()||predecessor->widget.coordinate!=next.widget.coordinate||predecessor->widget.bytes.size()!=next.widget.bytes.size()||predecessor->history.coordinate!=next.history.coordinate||predecessor->history.bytes.size()!=next.history.bytes.size()){error="HUD predecessor process/source/data domain differs";return false;}next=*predecessor;}
        auto shared=impl_->scene_shared;auto& words=SceneSharedStoreAccess::state(shared);if(words.generation&&words.generation!=impl_->actor_pools.snapshot().generation){error="HUD process selectors belong to another world";return false;}words.generation=impl_->actor_pools.snapshot().generation;for(unsigned j=0;j<3;++j)if(!words.texture_relative_known[4+j]){words.texture_relative_words[4+j]=next.selectors[j];words.texture_relative_known[4+j]=next.selectors_known[j];}
        // Only native world-entry receipts restart. Source bytes,includingD78,
        // widget and both adjacent history fields,remain the transferred image.
        next.hud.initialized=false;next.hud.generation=next.hud.sequence=0;
        NativeScreenEffectsProfile effectsProfile;if(!prepare_native_screen_effects(impl_->source_gam,effectsProfile,error))return false;
        if(impl_->screen_effects_entry_prepared){
            if(impl_->screen_effects_entry_process!=process.snapshot().process_id||impl_->screen_effects_entry_fingerprint!=next.source_fingerprint||
               !same_screen_effects_process_fields(impl_->screen_effects,next.screen_effects)){
                error="HUD binding changed early screen-effects process predecessor";return false;}
            next.screen_effects=impl_->screen_effects;
        }else if(!enter_native_screen_effects_level(effectsProfile,impl_->actor_return.returned,next.screen_effects,error))return false;
        impl_->screen_effects=next.screen_effects;impl_->screen_effects_profile=effectsProfile;
        impl_->menu_pulse=next.menu_pulse;
        impl_->hud_state=std::move(next.hud);impl_->hud_widget=std::move(next.widget);impl_->hud_history=std::move(next.history);impl_->hud_source_fingerprint=next.source_fingerprint;impl_->scene_shared=std::move(shared);impl_->hud_process_bound=true;error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD process binding: ")+ex.what();return false;}
}
const NativeSceneEntryOrderReceipt* NativeColdSceneContext::source_entry_order()const noexcept{
    return impl_&&(impl_->entry_order.input_sequence||impl_->entry_order.tail_prepared)?&impl_->entry_order:nullptr;
}
const NativeSceneCameraResetReceipt* NativeColdSceneContext::source_camera_reset()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->camera_reset.returned?&impl_->camera_reset:nullptr;
}
const NativeMainProjectionReceipt* NativeColdSceneContext::source_main_projection()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_projection.returned?&impl_->main_projection:nullptr;
}
const NativeMainActorClockReceipt* NativeColdSceneContext::source_main_actor_clock()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_actor_clock.stored?&impl_->main_actor_clock:nullptr;
}
const NativeMainProcessTailReceipt* NativeColdSceneContext::source_main_process_tail()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_process_tail.stored?&impl_->main_process_tail:nullptr;
}
const NativeMainPadBootReceipt* NativeColdSceneContext::source_main_pad_boot()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_pad_boot.returned?&impl_->main_pad_boot:nullptr;
}
const NativeMainTextResetReceipt* NativeColdSceneContext::source_main_text_reset()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_text_reset.returned?&impl_->main_text_reset:nullptr;
}
const NativeTextureEffectBootReceipt* NativeColdSceneContext::source_texture_effect_boot()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->texture.snapshot().effect_boot.returned?&impl_->texture.snapshot().effect_boot:nullptr;
}
const NativeTextureEffectLoadReceipt* NativeColdSceneContext::source_texture_effect_load()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->effect_load.adopted?&impl_->effect_load:nullptr;
}
const NativeTextureEffectStepReceipt* NativeColdSceneContext::source_texture_effect_step()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->texture.snapshot().effect_step.executed?&impl_->texture.snapshot().effect_step:nullptr;
}
bool NativeColdSceneContext::step_source_texture_effects(std::uint64_t sequence,std::uint32_t control,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->main_frame_budget.returned||!impl_->effect_source.ready()||
       !impl_->cpu_frame.published||impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27748||sequence<impl_->sequence()){
        error="Main texture step requires earned entry and completed current mode frame";return false;
    }
    if(control){error.clear();return true;} // Main10210 bypasses2344C while paused/in menus.
    try{
        auto completed_descriptors=impl_->frame_resources.descriptors;
        if(!step_tpsx_source_effects(impl_->effect_source,sequence,impl_->cpu_frame.ordinal,impl_->texture,impl_->frame_resources,error))return false;
        impl_->effect_frame_descriptors=std::move(completed_descriptors);
        const auto& step=impl_->texture.snapshot().effect_step;
        if(step.total_steps<=12)std::printf("SOURCE_MAIN_TEXTURE_EFFECT_STEP call=10218 entry=2344C ordinal=%llu sequence=%llu steps=%llu records=%u changed=%u stores=%zu same_TPSX_owner=1 same_overlay=1 next_frame_materials=1\n",
            static_cast<unsigned long long>(step.ordinal),static_cast<unsigned long long>(step.sequence),static_cast<unsigned long long>(step.total_steps),step.records,step.changed_descriptors,step.writes.size());
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::begin_initial_main_frame_budget(RendererD3D11& renderer,OwnedProcessFrameBudget& process,std::uint64_t& sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->loading_caller.completed||!impl_->entry_order.tail_prepared||
       !impl_->entry_order.allocations_after_tail||impl_->finished.snapshot().mode!=3||impl_->frame_prefix.known||impl_->cpu_frame.begun||
       impl_->main_frame_budget.returned||process.snapshot().step_open||process.snapshot().loop_open||
       process.snapshot().process_id!=impl_->entry_order.process){
        error="Initial101B0 needs actual returned loader/entry/allocations and same unused process";return false;
    }
    if(!renderer.require_source_loading_disabled_for_scene_entry(error))return false;
    NativePresentationClockSnapshot sample;ProcessFrameBudgetProfile profile;NativeMainFrameBudgetPlan plan;
    const auto order=std::max({sequence,impl_->sequence(),process.snapshot().last_sequence+1});
    if(!prepare_process_frame_budget(impl_->source_gam,profile,error)||!renderer.sample_source_presentation_clock(sample,error)||
       !plan_native_main_frame_budget(profile,order,sample,process,plan,error))return false;
    process=std::move(plan.process);impl_->main_frame_budget=std::move(plan.receipt);sequence=order+1;
    std::printf("SOURCE_INITIAL_MAIN_BUDGET source=101B0 process=%llu sequence=%llu budget=%u previous=%u actual_loader_return=1 source_fields_forced=0\n",
        static_cast<unsigned long long>(process.snapshot().process_id),static_cast<unsigned long long>(order),process.snapshot().budget,process.snapshot().previous_sample);
    error.clear();return true;
}
const NativeMainFrameBudgetReceipt* NativeColdSceneContext::source_main_frame_budget()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->main_frame_budget.returned?&impl_->main_frame_budget:nullptr;
}
std::uint64_t NativeColdSceneContext::source_entry_sequence()const noexcept{return impl_?impl_->sequence():0;}
bool NativeColdSceneContext::service_loading_entry_boundary(RendererD3D11& renderer,LoadingEntryBoundary boundary,std::string& error){
    const auto process=renderer.source_loading_process();
    if(!process.native_loading_callbacks_enabled){error.clear();return true;}
    if(!impl_||impl_->native_retired){error="Loading entry boundary has no active scene owner";return false;}
    auto state=impl_->loading_scene.state;
    if(!state&&impl_->finished.snapshot().mode==6&&process.gate_known&&!process.gate_79190){error.clear();return true;}
    const auto phase=static_cast<unsigned>(boundary);
    if(!state||!state->active||state->thread!=std::this_thread::get_id()||state->consumer!=impl_.get()||
       !state->snapshot.loader_returned||!impl_->finished.snapshot().returned||impl_->finished.snapshot().mode!=3||
       state->snapshot.process_archive!=process.archives||!process.gate_known||!process.toggle_known||process.unresolved_IRQ_opportunities||
       phase!=state->snapshot.post_entry_phase+1||state->snapshot.revision==UINT64_MAX||state->snapshot.post_entry_boundaries==UINT64_MAX||
       impl_->frame_prefix.known||!impl_->actor_quanta.empty()||impl_->particle_boot.snapshot().known||impl_->packet_arenas.heap_generation){
        error="Loading entry renewal requires next genuine producer on the same live pre-arena owner";return false;
    }
    const auto& heap=impl_->heap.snapshot();const auto& font=impl_->font.snapshot();const auto& texture=impl_->texture.snapshot();
    if(state->font!=&impl_->font||state->texture!=&impl_->texture||state->heap!=&impl_->heap||state->stream!=&impl_->stream||
       state->scene!=&impl_->scene||state->language!=&impl_->language||!heap.known||heap.execution_stopped||
       heap.generation!=state->temporary_packets.heap_generation||heap.frontier<state->snapshot.heap_frontier||heap.frontier>0x1eb000||
       heap.last_sequence<state->snapshot.heap_sequence||font.last_sequence<state->snapshot.font_sequence||texture.last_sequence<state->texture_sequence||
       !font.handler_returned||font.payload.coordinate!=state->snapshot.font_payload_coordinate||
       impl_->language.snapshot().last_sequence!=state->language_sequence||impl_->stream.snapshot().last_sequence!=state->snapshot.stream_sequence||
       !texture.gpu_image.snapshot().identity){
        error="Loading entry resources were retired/rebound/rewound or overlap fixed temporary storage";return false;
    }
    std::uint64_t producer=0;
    switch(boundary){
    case LoadingEntryBoundary::ActorReturn:
        if(!impl_->actor_return.returned||impl_->actor_return.source_return!=0x36ebc||!impl_->scene.snapshot().map.present||
           !impl_->static_pass.snapshot().known||impl_->static_pass.snapshot().pending||impl_->static_pass.snapshot().next_source_address!=0x36cb8){
            error="Loading entry actor boundary requires actual complete36CDC/36EBC return";return false;
        }
        producer=impl_->actor_return.sequence;break;
    case LoadingEntryBoundary::SceneSetup:
        if(!impl_->visibility.known||!impl_->visibility.source_setup_returned||impl_->visibility.setup_return_pc!=0x1bcb4){
            error="Loading entry setup boundary requires complete1B5A0";return false;
        }
        producer=impl_->visibility.sequence;break;
    case LoadingEntryBoundary::EntryTail:{
        const auto& order=impl_->entry_order;
        const auto& audio=impl_->audio.snapshot().tail.engine;const auto& fade=impl_->transition_globals;
        if(audio.bytes.size()<0xc0||audio.known.size()!=audio.bytes.size()||!fade.callback_known||fade.callback_789cc!=0x2a230||
           fade.fade!=std::array<std::uint32_t,4>{0,303,32,fade.fade[3]}||!fade.fade_known[3]){
            error="Loading tail lacks actual fade initializer globals/audio owner";return false;}
        for(unsigned b=0;b<8;++b){const auto expected=b<4?0x1000u:0x200u;
            if(audio.known[0xb8+b]!=1||audio.bytes[0xb8+b]!=std::uint8_t(expected>>(8*(b%4)))){
                error="Loading tail audio differs from actual masked4C2CC result";return false;}}
        if(!order.tail_prepared||!(order.save_sequence<order.input_sequence&&order.input_sequence<order.hud_sequence&&
           order.hud_sequence<order.light_sequence&&order.light_sequence<order.fade_sequence)||
           !order.save_returned||!order.input_returned||!order.hud_returned||!order.light_returned||!order.fade_returned||!order.control_reset||
           order.process!=impl_->hud_state.process||order.process!=impl_->frame_prefix.actor_light_boot.process||order.scene!=impl_->scene_reference_owner||
           impl_->letterbox||impl_->actor_globals.script_frame_counter||impl_->primary_input.held||impl_->primary_input.pressed||impl_->primary_input.released||
           order.hud_sequence!=impl_->hud_state.sequence||order.light_sequence!=impl_->frame_prefix.actor_light_boot.sequence||
           order.fade_sequence!=impl_->transition_globals.last_sequence){
            error="Loading entry tail boundary requires actual ordered save/input/HUD/light/fade";return false;
        }
        producer=order.fade_sequence;break;
    }
    }
    if(!producer||producer<=state->snapshot.entry_producer_sequence){error="Loading entry producer sequence is stale";return false;}
    //Issue a NEW epoch from this same active owner after the real producer.
    //No old handle becomes current again and no retired storage is revived.
    auto next=state->snapshot;++next.revision;++next.post_entry_boundaries;next.post_entry_phase=phase;next.entry_producer_sequence=producer;
    next.font_sequence=font.last_sequence;next.heap_sequence=heap.last_sequence;next.heap_frontier=heap.frontier;
    next.texture_identity=texture.gpu_image.snapshot().identity;
    state->snapshot=next;state->texture_sequence=texture.last_sequence;state->scene_sequence=impl_->scene.snapshot().last_sequence;
    NativeLoadingSceneLease lease;lease.state_=state;lease.revision_=next.revision;
    if(!renderer.observe_source_loading_scene(lease,error)||!renderer.service_source_loading_callbacks(impl_->source_gam,error))return false;
    if(phase<=2&&impl_->loading_caller.prefix_returned){
        if(!renderer.accept_source_loading_entry_return(impl_->source_gam,impl_->loading_caller,renderer.source_loading_scene_lease(),phase,producer,error))return false;
        impl_->loading_caller=renderer.source_loading_caller();
        if(phase==2){
            if(!renderer.accept_source_loading_camera_return(impl_->source_gam,impl_->loading_caller,impl_->camera_reset,error))return false;
            impl_->loading_caller=renderer.source_loading_caller();
        }
    }
    const auto done=renderer.source_loading_process();
    std::printf("SOURCE_LOADING_POST_ENTRY phase=%u producer_sequence=%llu heap=%u callbacks=%llu GPU=%llu text=%llu pending=%llu caller_gate_clear=0\n",
        phase,static_cast<unsigned long long>(producer),heap.frontier,static_cast<unsigned long long>(done.completed_loading_callbacks),
        static_cast<unsigned long long>(done.completed_GPU_callbacks),static_cast<unsigned long long>(done.completed_text_callbacks),static_cast<unsigned long long>(done.pending_IRQ_opportunities));
    if(boundary==LoadingEntryBoundary::EntryTail&&impl_->loading_caller.prefix_returned){
        const auto finalLease=renderer.source_loading_scene_lease();
        if(!impl_->image_77620_known||(impl_->image_77620&8)||state->consumer!=impl_.get()||
           !renderer.finish_source_loading_caller(impl_->source_gam,impl_->loading_caller,finalLease,impl_->entry_order,impl_->image_77620,error))return false;
        impl_->loading_caller=renderer.source_loading_caller();
        impl_->entry_order.original_caller_complete=impl_->loading_caller.control_tail_connected&&impl_->loading_caller.control&&impl_->loading_caller.control->cursor.completed;
    }
    error.clear();return true;
}
bool NativeColdSceneContext::prepare_initial_source_entry(const OwnedProcessFrameBudget& process,NativePrimaryInputState& input,
    NativeSourceViewState& view,std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->finished.snapshot().mode!=3||
       impl_->frame_prefix.known||impl_->hud_state.initialized||impl_->entry_order.input_sequence||
       !impl_->visibility.known||(impl_->scene.snapshot().map.present&&!impl_->visibility.source_setup_returned)||
       !process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open||
       !view.known||!view.projection.known||view.process_id!=process.snapshot().process_id||input.owner!=view.process_id||
       sequence<impl_->sequence()||sequence>UINT64_MAX-3){error="Initial entry needs returned scene/setup and closed process before HUD/particles";return false;}
    NativeSceneEntryOrderProfile profile;if(!prepare_native_scene_entry_order(impl_->source_gam,profile,error))return false;
    auto raw=impl_->progress;auto save=impl_->typed_save;auto typed=impl_->gameplay_progress;auto allocation=impl_->gameplay_allocation;auto mode=impl_->progression;
    NativeSceneEntryOrderReceipt order;order.process=process.snapshot().process_id;order.scene=impl_->scene_reference_owner;
    if(impl_->scene.snapshot().map.present){
        if(!plan_native_scene_save_reset(profile,impl_->progress,sequence,raw,error))return false;
        if(impl_->loading_caller.prefix_returned){
            if(!bind_selected_progress_after_mode(mode,raw,sequence+1,save,typed,allocation,error))return false;
        }else{
            ModeProgressionProfile binding;if(!prepare_mode_progression(impl_->source_gam,binding,error)||
               !rebind_selected_progress(binding,impl_->progression_input,raw,sequence+1,save,typed,allocation,mode,error))return false;
        }
        raw=save.snapshot();order.save_sequence=sequence;order.save_returned=true;
    }
    hp1_native::gameplay::Globals globals;
    if(!plan_native_scene_modal_reset(impl_->source_gam,impl_->actor_globals,globals,error))return false;
    NativeSceneInputResetPlan reset;if(!plan_native_scene_input_reset(profile,input,impl_->primary_input,reset,error))return false;
    order.input_sequence=sequence+2;order.input_returned=true;order.control_reset=true;
    impl_->progress=raw;impl_->typed_save=save;impl_->gameplay_progress=typed;impl_->gameplay_allocation=allocation;impl_->progression=mode;
    impl_->actor_globals=globals;impl_->letterbox=0;view.word_77610=0;
    impl_->primary_input=reset.snapshot;input=reset.state;impl_->entry_order=order;
    error.clear();return true;
}
bool NativeColdSceneContext::finish_initial_source_entry(const OwnedProcessFrameBudget& process,const NativeSourceViewState& view,
    std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->entry_order.input_sequence||impl_->entry_order.tail_prepared||
       !impl_->hud_state.initialized||!impl_->frame_prefix.actor_light_boot.initialized||
       impl_->hud_state.process!=process.snapshot().process_id||!process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open||
       !view.known||!view.projection.known||view.process_id!=process.snapshot().process_id||sequence<impl_->sequence()||
       !impl_->image_77620_known||(impl_->image_77620&8)){error="Entry fade needs actual save/input/HUD/light order and supported immutable flags";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneFadeInitPlan fade;
    auto engine=impl_->audio.snapshot().tail.engine;const auto before=engine;
    if(!prepare_native_scene_entry_order(impl_->source_gam,source,error)||
       !plan_native_scene_fade_in(source,view.projection,impl_->transition_globals,engine.coordinate,sequence,fade,error))return false;
    if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0){error="Entry fade audio engine unavailable";return false;}
    for(unsigned i=0;i<4;++i){engine.bytes[0xb8+i]=std::uint8_t(fade.audio_target>>(8*i));engine.known[0xb8+i]=1;engine.bytes[0xbc+i]=std::uint8_t(fade.audio_slew>>(8*i));engine.known[0xbc+i]=1;}
    NativeSceneSoundCommit audio;if(!impl_->audio.prepare_scene_fade_in_commit(before,engine,audio,error)||!impl_->audio.publish_scene_fade_commit(audio)){
        if(error.empty())error="Entry fade engine commit stale";
        return false;
    }
    impl_->transition_globals=fade.globals;impl_->transition_globals.mode_78adc=0;impl_->transition_globals.known_78adc=true;
    auto& order=impl_->entry_order;order.hud_sequence=impl_->hud_state.sequence;order.light_sequence=impl_->frame_prefix.actor_light_boot.sequence;order.fade_sequence=sequence;order.tail_prepared=true;order.fade_returned=true;
    std::printf("SOURCE_ENTRY_TAIL mode=3 save=%llu input=%llu HUD=%llu light=%llu fade=%llu particles=0 arenas=0 caller_gate_clear=0 heap_frontier=%u temporary_overlap=%u\n",
        static_cast<unsigned long long>(order.save_sequence),static_cast<unsigned long long>(order.input_sequence),static_cast<unsigned long long>(order.hud_sequence),
        static_cast<unsigned long long>(order.light_sequence),static_cast<unsigned long long>(order.fade_sequence),impl_->heap.snapshot().frontier,impl_->heap.snapshot().frontier>0x1eb000?1u:0u);
    error.clear();return true;
}
bool NativeColdSceneContext::boot_post_entry_resources(RendererD3D11& renderer,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->frame_prefix.known||
       (impl_->hud_state.initialized&&!impl_->entry_order.tail_prepared)||impl_->particle_boot.snapshot().known||impl_->packet_arenas.heap_generation){
        error="Post-entry resources need current completed entry before first particle/packet allocation";return false;
    }
    if(!renderer.require_source_loading_disabled_for_scene_entry(error))return false;
    NativeParticleBootEntryCall particles;particles.observed=true;particles.source_address=0x4dab4;
    particles.generation=impl_->actor_pools.snapshot().generation;particles.sequence=impl_->sequence();
    if(!boot_particle_registry(particles,error)||!initialize_source_packet_arenas(error))return false;
    auto& order=impl_->entry_order;order.particle_sequence=particles.sequence;order.arena_sequence=impl_->packet_arenas.last_sequence;
    order.allocations_after_tail=order.tail_prepared&&order.particle_sequence>order.fade_sequence&&order.arena_sequence>order.particle_sequence;
    std::printf("SOURCE_POST_ENTRY_ALLOCATIONS particles=%llu arenas=%llu after_tail=%u caller_gate_clear=%u\n",
        static_cast<unsigned long long>(order.particle_sequence),static_cast<unsigned long long>(order.arena_sequence),order.allocations_after_tail?1u:0u,impl_->loading_caller.completed?1u:0u);
    error.clear();return true;
}
bool NativeColdSceneContext::boot_source_hud(const OwnedProcessFrameBudget& process,std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||!impl_->hud_process_bound||impl_->hud_state.initialized||impl_->frame_prefix.known||impl_->cpu_frame.begun||!sequence||sequence<impl_->sequence()||!process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open){error="HUD boot needs actual entry and closed source process before first draw";return false;}
    NativeHudStateProfile profile;if(!prepare_native_hud_state(impl_->source_gam,profile,error))return false;NativeHudStatePlan plan;
    const auto& input=process.snapshot();if(!plan_native_hud_boot(profile,impl_->hud_state,impl_->actor_globals.hud_panel,impl_->progress,input.word_7b584,input.word_7b584_known,impl_->actor_pools.snapshot().generation,input.process_id,sequence,plan,error))return false;
    auto shared=impl_->scene_shared;auto& words=SceneSharedStoreAccess::state(shared);if(words.generation&&words.generation!=plan.state.generation){error="HUD boot shared scalar owner differs";return false;}
    words.generation=plan.state.generation;words.e3_known=words.ba88_known=words.w161_known=true;words.raw_7c874=words.raw_7ba88=0;words.raw_161_162={0,0};for(unsigned n=0;n<4;++n){words.texture_relative_words[n]=plan.state.counters_79460[n];words.texture_relative_known[n]=true;}words.last_sequence=sequence;
    impl_->hud_state=std::move(plan.state);impl_->actor_globals.hud_panel=plan.panel;impl_->scene_shared=std::move(shared);impl_->known_7b580=true;impl_->word_7b580=0x1000;impl_->entry_order.hud_returned=true;error.clear();return true;
}
bool NativeColdSceneContext::inherit_source_actor_lights(const NativeActorLightTable& predecessor,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->frame_prefix.known||
       impl_->frame_prefix.active||impl_->frame_prefix.actor_light_boot.initialized||impl_->hud_state.initialized){
        error="Actor light inheritance requires fresh scene before entry initialization";return false;
    }
    // The process table survives game -> menu -> game, including mode6, which
    // does not call 1E070. This is a handoff into the same frame table, not a
    // second mutable process bank.
    impl_->frame_prefix.actor_lights=predecessor;error.clear();return true;
}
bool NativeColdSceneContext::boot_source_actor_lights(const OwnedProcessFrameBudget& process,std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||!impl_->hud_state.initialized||
       impl_->frame_prefix.known||impl_->frame_prefix.active||impl_->frame_prefix.actor_light_boot.initialized||
       !process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open||
       impl_->hud_state.process!=process.snapshot().process_id||sequence<impl_->sequence()){
        error="Actor light boot requires actual scene entry after HUD and before first actor frame";return false;
    }
    const auto plan=plan_native_actor_light_boot(impl_->frame_prefix.actor_lights);
    impl_->frame_prefix.actor_lights=plan.lights;
    impl_->frame_prefix.actor_light_boot={true,process.snapshot().process_id,impl_->actor_pools.snapshot().generation,sequence,plan.count_7ba40};
    impl_->map_light=begin_native_map_light_runtime(impl_->frame_prefix.actor_light_boot);
    impl_->entry_order.light_returned=true;
    std::printf("SOURCE_ACTOR_LIGHT_BOOT source=1E070 caller=266E8 count=0 coefficients=1,1,1 process=%llu sequence=%llu\n",
        static_cast<unsigned long long>(process.snapshot().process_id),static_cast<unsigned long long>(sequence));
    error.clear();return true;
}
const NativeActorLightTable* NativeColdSceneContext::source_actor_lights()const noexcept{
    return impl_&&!impl_->native_retired?&impl_->frame_prefix.actor_lights:nullptr;
}
const NativeActorLightBootSnapshot* NativeColdSceneContext::source_actor_light_boot()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->frame_prefix.actor_light_boot.initialized?&impl_->frame_prefix.actor_light_boot:nullptr;
}
bool NativeColdSceneContext::snapshot_source_hud_descriptors(FinuRegion& out,std::uint32_t& selector,std::string& error)const{
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||!impl_->frame_resources.ready||!impl_->texture.snapshot().known){error="HUD descriptors need actual current texture owner";return false;}
    try{const auto& texture=impl_->texture.snapshot();std::uint32_t base=0,index=0;bool haveBase=false,haveIndex=false;
        for(const auto& w:texture.writes){if(w.source_pc==0x1812c&&w.address==0x7d368){base=w.value;haveBase=true;}if(w.source_pc==0x1810c&&w.address==0x79198){index=w.value;haveIndex=true;}}
        const auto& current=impl_->frame_resources.descriptors;
        if(!haveBase||!haveIndex||base!=texture.chunk_base+texture.descriptor_offset||current.size()!=texture.descriptor_count||std::uint64_t(base)+12ull*current.size()>0x200000u){error="HUD consumed1810C/1812C descriptor bindings unavailable";return false;}
        FinuRegion next;next.coordinate=base;next.bytes.reserve(12*current.size());for(const auto& descriptor:current)next.bytes.insert(next.bytes.end(),descriptor.begin(),descriptor.end());next.known.assign(next.bytes.size(),1);
        out=std::move(next);selector=index;error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD descriptor observation: ")+ex.what();return false;}
}
const NativeActorFramePrefixSnapshot* NativeColdSceneContext::actor_frame_prefix()const noexcept{
    return impl_&&impl_->frame_prefix.known?&impl_->frame_prefix:nullptr;
}
bool NativeColdSceneContext::begin_actor_frame_prefix(const NativeActorFramePrefixCall& call,const OwnedProcessFrameBudget& process,
    SourceActorFrameClock& clock,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only||impl_->post_actor.active||!impl_->actor_return.returned||!impl_->gameplay_progress_known||call.sequence<impl_->sequence()){
        error="Actor frame prefix requires current returned gameplay world/order";return false;
    }
    try{
        auto pools=impl_->actor_pools;auto resources=impl_->frame_resources;auto raw=impl_->progress;
        auto nextClock=clock;auto nextFrame=impl_->frame_prefix;auto save=impl_->typed_save;
        // Original order inside the gameplay function: 0x27274 letterbox step, 0x275F0 text windows (narration, dialogue), then the actor frame.
        auto dialogue=impl_->dialogue_window;auto narration=impl_->narration_window;auto letterbox=impl_->letterbox;
        const bool windowsAlreadyRun=(impl_->window_text_frame.known&&impl_->window_text_frame.actor_ordinal==call.actor_pass_ordinal)||(impl_->frame_prefix.known&&impl_->post_actor.next_source_pc==0x27684);
        if(!windowsAlreadyRun&&impl_->finished.snapshot().returned&&(impl_->finished.snapshot().mode==3||impl_->finished.snapshot().mode==4)){
            const bool barsActive=impl_->actor_globals.script_frame_counter!=0||dialogue.active!=0;
            letterbox=native_letterbox_step(letterbox,barsActive,clock.value);
        }
        if(!windowsAlreadyRun){
            NativeTextEnv env;env.letterbox=letterbox;env.batch_7ba6c=impl_->prev_batch_7ba6c;env.pad_78e10=impl_->text_pad_held;
            env.native_speech=impl_->text_speech.enabled();env.voice_observation=&NativeTextSpeechOwner::query;env.observation_user=&impl_->text_speech;
            NativeTextStep step;std::string textError;
            if(!native_text_update(narration,env,step,textError)){error="Narration window update: "+textError;return false;}
            if(!native_text_update(dialogue,env,step,textError)){error="Dialogue window update: "+textError;return false;}
        }
        if(!execute_actor_frame_prefix(impl_->frame_prefix_profile,call,process,pools,resources,raw,nextClock,nextFrame,error)||
           !observe_selected_progress_image(raw,impl_->gameplay_progress,save,error))return false;
        auto slopeCache=impl_->contact_slope;
        if(!reset_native_contact_slope_cache(nextFrame,pools,impl_->actor_arena,slopeCache)){error="Source35D38 contact cache reset scope differs";return false;}
        impl_->contact_slope=slopeCache;
        impl_->actor_pools=std::move(pools);impl_->frame_resources=std::move(resources);impl_->progress=raw;
        impl_->typed_save=save;impl_->frame_prefix=nextFrame;clock=nextClock;
        impl_->dialogue_window=std::move(dialogue);impl_->narration_window=std::move(narration);impl_->letterbox=letterbox;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::begin_primary_actor_step(const NativeActorFramePrefixCall& call,const OwnedProcessFrameBudget& process,
    SourceActorFrameClock& clock,const NativePrimaryInputSample& sample,NativePrimaryInputState& input,std::string& error){
    if(!impl_||impl_->native_retired||sample.ordinal!=call.actor_pass_ordinal||sample.owner!=call.process_id||clock.owner!=sample.owner||
       (impl_->frame_prefix.known&&impl_->post_actor.next_source_pc!=0x27684)){
        error="Primary actor step requires next whole-batch boundary/same process/ordinal";return false;
    }
    auto nextInput=input;NativePrimaryInputSnapshot snapshot;
    if(!native_primary_input(impl_->camera_c6_profile,sample,process,nextInput,snapshot,error)){return false;}
    // A repeat of the whole-world loop inside ONE display frame (0x27684 after 0x276D8): the 0x240D4 listener cache is only produced at the
    // frame end (0x276F0), so the cache accepted at frame start is still the immediately preceding one and is re-stamped to the new pass.
    const bool loopIteration=impl_->frame_prefix.known&&impl_->post_actor.next_source_pc==0x27684;
    const auto previousOrdinal=impl_->frame_prefix.actor_pass_ordinal;
    // Input and frame prefix publish only when BOTH functions return successfully.
    impl_->text_pad_held=snapshot.held; // r607 item 157: 0x275F0 runs after this frame's pad poll
    if(std::getenv("HP1_LOG_CHOICE")&&(snapshot.held||snapshot.pressed))std::printf("TEXT_PAD path=1 held=%u pressed=%u\n",unsigned(snapshot.held),unsigned(snapshot.pressed));
    if(!begin_actor_frame_prefix(call,process,clock,error)){return false;}
    // r607 item 136 NATIVE POLICY (backend: actor sound gain / pan only): after a cold scene load ("Load and continue", game-over
    // Continue) no pass has produced the 0x240D4 listener cache the 0x99 / 0xDE starts read (the original reads whatever its global
    // held). This first pass uses the listener 0x240D4 would compute from the live C6 camera pose NOW; frame_listener stays unknown
    // and every later pass uses the real cache of the previous pass. No camera / unknown pose -> no policy (the start refuses).
    impl_->cold_load_listener=SourceAudioListener{};
    if(!impl_->frame_listener.known&&snapshot.known&&call.actor_pass_ordinal){
        SourceAudioListener cold;if(cold_camera_listener(call.process_id,snapshot.lifetime,call.actor_pass_ordinal-1,cold))impl_->cold_load_listener=cold;
    }
    if(loopIteration&&impl_->frame_listener.known&&impl_->frame_listener.owner==call.process_id&&impl_->frame_listener.quantum+1==previousOrdinal)
        impl_->frame_listener.quantum=previousOrdinal;
    input=nextInput;impl_->primary_input=snapshot;error.clear();return true;
}
bool NativeColdSceneContext::step_source_modal_primary_input(const NativeModePadEdgesReceipt& mode,std::uint32_t control,
    const OwnedProcessFrameBudget& process,const NativePadWords& pad,NativePrimaryInputState& input,NativeModalPrimaryInputReceipt& receipt,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->cpu_frame.begun||!impl_->cpu_frame.published||!impl_->cpu_frame.book_checked||
       mode.scene!=impl_->cpu_frame.scene_owner||mode.ordinal!=impl_->cpu_frame.ordinal||impl_->frame_prefix.active||!impl_->primary_input.known||
       impl_->primary_input.owner!=input.owner||impl_->primary_input.lifetime!=input.lifetime){error="Modal primary input lacks actual current world/window/closed actor boundary";return false;}
    if(receipt.returned&&receipt.scene==mode.scene&&receipt.ordinal==mode.ordinal){error.clear();return true;}
    NativeModalPrimaryInputProfile profile;if(!prepare_native_modal_primary_input(impl_->source_gam,profile,error))return false;
    NativeModalPrimaryInputReceipt next;
    if(!plan_native_modal_primary_input(profile,mode,control,process,input,pad,true,impl_->primary_input.secondary_held,next,error))return false;
    next.total_calls=receipt.total_calls+1;input=next.after;impl_->primary_input=next.snapshot;impl_->text_pad_held=next.snapshot.held;receipt=next;return true;
}
bool NativeColdSceneContext::apply_source_menu_input(const NativePausedMenuFrame& menu,NativePrimaryInputState& input,NativePadWords& pad,std::string& error){
    if(!impl_||impl_->native_retired||!menu.completed||!impl_->cpu_frame.menu_checked||menu.sequence!=impl_->cpu_frame.menu_sequence||
       !impl_->primary_input.known||impl_->primary_input.owner!=input.owner||impl_->primary_input.lifetime!=input.lifetime||!input.auxiliary_reset_known){error="Menu input needs actual completed2B698 on same owned input";return false;}
    const auto& m=menu.state;auto snapshot=impl_->primary_input;
    pad.held=m.held;pad.direction=m.direction;input.previous=m.pad_78e14;input.auxiliary_reset_words={m.pad_78e2c,m.pad_78e38,m.pad_78e34};
    snapshot.held=m.held;snapshot.pressed=m.pressed;snapshot.released=m.released;snapshot.pad_known=true;snapshot.pad=pad;
    impl_->primary_input=snapshot;impl_->text_pad_held=pad.held;error.clear();return true;
}
bool NativeColdSceneContext::apply_source_pause_resume_input(const NativePauseReleaseReceipt& release,std::uint32_t priorHeld,
    NativePrimaryInputState& input,NativePadWords& pad,std::string& error){
    if(!impl_||impl_->native_retired||!release.returned||release.scene!=impl_->cpu_frame.scene_owner||release.ordinal!=impl_->cpu_frame.ordinal||
       !impl_->primary_input.known||impl_->primary_input.owner!=input.owner||impl_->primary_input.lifetime!=input.lifetime){error="Resume input needs actual27550 return on the same source owner";return false;}
    NativeModalPrimaryInputProfile profile;if(!prepare_native_modal_primary_input(impl_->source_gam,profile,error))return false;
    //275B8,275C0,275C8.77604 is the previous paused mode's actual held word.
    NativePauseResumeInputPlan next;if(!plan_native_pause_resume_input(profile,priorHeld,input,impl_->primary_input,pad,next,error))return false;
    input=next.input;pad=next.pad;impl_->primary_input=next.snapshot;impl_->text_pad_held=priorHeld;error.clear();return true;
}
const NativePrimaryInputSnapshot* NativeColdSceneContext::primary_input()const noexcept{
    return impl_&&impl_->primary_input.known?&impl_->primary_input:nullptr;
}
NativeFrameSourceCounters NativeColdSceneContext::frame_source_counters()const noexcept{
    return impl_?impl_->frame_sources.counters():NativeFrameSourceCounters{};
}
bool NativeColdSceneContext::snapshot_native_pad_context(std::uint64_t owner,std::int16_t previousAngle,
    NativeScenePadContext& out,std::string& error)const{
    // r607 item 205: 0x2408C (scene setup, from 0x266B0; native: prepare_source_visibility's projection 160 / eye y 4096) stores
    // [0x7898E] = 0. 0x240D4 rewrites it only with a bound camera [0x78A28]. A new world whose listener was never produced, with no
    // camera, therefore reads the camera yaw 0 (T1L7M002..4 / T1L1M007 first frame); only that yaw is taken from the listener here.
    std::uint32_t cameraWord=1;
    const bool listenerReset=impl_&&!impl_->frame_listener.known&&impl_->camera_reset.returned&&impl_->camera_reset.process==owner&&impl_->visibility.known&&impl_->actor_pools.snapshot().known&&
        read_native_shared_actor_slot(impl_->actor_pools.snapshot(),0x78a28,cameraWord)&&cameraWord==0;
    if(!impl_||impl_->native_retired||!owner||impl_->frame_prefix.active||impl_->post_actor.active||
       impl_->frame_prefix.next_source_pc!=0x27748||impl_->post_actor.next_source_pc!=0x27748||
       !impl_->primary_input.known||impl_->primary_input.owner!=owner||impl_->frame_prefix.process_id!=owner||
       (!listenerReset&&(!impl_->frame_listener.known||impl_->frame_listener.owner!=owner||
       impl_->frame_listener.generation!=impl_->primary_input.lifetime||
       impl_->frame_listener.quantum!=impl_->frame_prefix.actor_pass_ordinal))||
       impl_->primary_input.ordinal!=impl_->frame_prefix.actor_pass_ordinal){
        // r607 diagnostic: name the first failing condition (no behaviour change).
        const char* why=!impl_?"impl":impl_->native_retired?"retired":!owner?"owner0":impl_->frame_prefix.active?"prefix_active":impl_->post_actor.active?"post_active":
            impl_->frame_prefix.next_source_pc!=0x27748?"prefix_pc":impl_->post_actor.next_source_pc!=0x27748?"post_pc":!impl_->primary_input.known?"input_unknown":
            impl_->primary_input.owner!=owner?"input_owner":impl_->frame_prefix.process_id!=owner?"process":!impl_->frame_listener.known?"listener_unknown":
            impl_->frame_listener.owner!=owner?"listener_owner":impl_->frame_listener.generation!=impl_->primary_input.lifetime?"listener_generation":
            impl_->frame_listener.quantum!=impl_->frame_prefix.actor_pass_ordinal?"listener_quantum":"input_ordinal";
        error=std::string("Pad context requires SAME completed native world/listener/input owner [")+why+"]";return false;
    }
    const auto& pools=impl_->actor_pools.snapshot();NativeScenePadContext next;
    next.owner=owner;next.lifetime=impl_->primary_input.lifetime;next.ordinal=impl_->primary_input.ordinal;
    next.pool_generation=pools.generation;next.pad.previous_angle=previousAngle;next.pad.root_yaw_known=false;
    next.pad.camera_yaw=listenerReset?impl_->camera_reset.result.yaw:std::uint16_t(impl_->frame_listener.angles[1]);
    if(!read_native_shared_actor_slot(pools,0x78a1c,next.root_slot)){error="Pad root shared word unavailable";return false;}
    if(next.root_slot){
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
        std::uint64_t generation=0;NativeActorUpdateOrder order;
        if(!qualify_native_actor_subject(world,next.root_slot,generation)||generation!=pools.generation||!snapshot_actor_update_order(order,error)){
            error="Pad root lacks current owned actor membership: "+error;return false;
        }
        unsigned matches=0;
        for(const auto& member:order.normal)if(member.slot==next.root_slot){next.root_record=member.record_index;++matches;}
        for(const auto& member:order.special)if(member.slot==next.root_slot){next.root_record=member.record_index;++matches;}
        if(matches!=1||next.root_record>=impl_->actor_vm.size()){error="Pad root identity ambiguous";return false;}
        const auto& actor=impl_->actor_vm[next.root_record];const auto& region=actor.special?pools.special:pools.normal;
        if(!actor.known||actor.slot!=next.root_slot||actor.generation!=generation||region.stride!=(actor.special?200u:364u)||
           next.root_slot<region.base||(next.root_slot-region.base)%region.stride||
           std::uint64_t(next.root_slot-region.base)+region.stride>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){
            error="Pad root pose belongs to another layout/generation";return false;
        }
        const auto at=std::size_t(next.root_slot-region.base)+0x28;
        // SRA12 followed by the source twelve-bit angle wrap consumes only
        // original yaw bits12..23; opaque byte0/byte3 must not become known0.
        next.pad.root_yaw_known=region.byte_known[at+1]==1&&region.byte_known[at+2]==1;
        const auto bits=callback_read(region.bytes,at,4);std::memcpy(&next.pad.root_yaw_word,&bits,4);next.pad.root_present=true;
    }
    out=next;error.clear();return true;
}
bool NativeColdSceneContext::cold_camera_listener(std::uint64_t owner,std::uint64_t lifetime,std::uint64_t quantum,SourceAudioListener& out)const{
    // r607 item 136: the listener 0x240D4 (finish_frame_listener) would compute from the live C6 camera pose; false = no camera / unknown pose.
    if(!impl_||impl_->native_retired)return false;
    try{
        const auto& pool=impl_->actor_pools.snapshot();const auto cameraSlot=pool.shared_words[6][1];
        NativeActorUpdateOrder order;std::string why;
        if(!cameraSlot||(impl_->camera_c6_binding.known&&impl_->camera_c6_binding.slot!=cameraSlot)||!snapshot_actor_update_order(order,why))return false; // binding not yet known at a cold start
        const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==cameraSlot;});
        const auto at=std::size_t(cameraSlot-pool.normal.base);
        if(member==order.normal.end()||(impl_->camera_c6_binding.known&&impl_->camera_c6_binding.runtime_id!=member->record_index)||
           !callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0x24,8)||!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0x34,12))return false;
        ActorInstance camera;camera.actor_id=int(member->record_index);
        const auto signedBits=[](std::uint32_t bits){std::int32_t result;std::memcpy(&result,&bits,4);return result;};
        for(unsigned axis=0;axis<2;++axis){camera.pose.angles_q12[axis]=signedBits(callback_read(pool.normal.bytes,at+0x24+4*axis,4));}
        for(unsigned axis=0;axis<3;++axis){camera.pose.position[axis]=signedBits(callback_read(pool.normal.bytes,at+0x34+4*axis,4));}
        SourceAudioListener cold;
        if(!update_source_audio_listener(impl_->listener_profile,&camera,owner,lifetime,quantum,cold,why)||!cold.known)return false;
        out=cold;return true;
    }catch(...){return false;}
}
bool NativeColdSceneContext::snapshot_cold_start_pad_context(std::uint64_t owner,std::int16_t previousAngle,
    NativeScenePadContext& out,std::string& error,bool source_global_yaw)const{
    if(!impl_||impl_->native_retired||!owner||impl_->frame_prefix.active||impl_->post_actor.active||(!source_global_yaw&&impl_->frame_listener.known)||
       (impl_->frame_prefix.known&&impl_->frame_prefix.process_id!=owner)){
        error="Cold-start pad context requires the first frame of a native world";return false;
    }
    SourceAudioListener camera;
    if(impl_->camera_reset.returned&&impl_->camera_reset.process==owner){
        camera.angles[1]=std::int16_t(impl_->camera_reset.result.yaw);camera.position[1]=std::int32_t(impl_->camera_reset.result.eye_y);
    }
    if(source_global_yaw&&(impl_->frame_prefix.known||!impl_->camera_reset.returned||impl_->camera_reset.process!=owner)){
        error="Main10720 requires actual2408C yaw store before the first listener";return false;
    }
    const bool haveCamera=source_global_yaw||cold_camera_listener(owner,impl_->primary_input.known?impl_->primary_input.lifetime:1,0,camera);
    const auto& pools=impl_->actor_pools.snapshot();NativeScenePadContext next;
    next.owner=owner;next.lifetime=impl_->primary_input.lifetime;next.ordinal=impl_->primary_input.ordinal;
    next.pool_generation=pools.generation;next.pad.previous_angle=previousAngle;next.pad.root_yaw_known=false;
    next.pad.camera_yaw=std::uint16_t(camera.angles[1]);
    if(!read_native_shared_actor_slot(pools,0x78a1c,next.root_slot)){error="Pad root shared word unavailable";return false;}
    if(next.root_slot){
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
        std::uint64_t generation=0;NativeActorUpdateOrder order;
        if(!qualify_native_actor_subject(world,next.root_slot,generation)||generation!=pools.generation||!snapshot_actor_update_order(order,error)){
            error="Pad root lacks current owned actor membership: "+error;return false;
        }
        unsigned matches=0;
        for(const auto& member:order.normal)if(member.slot==next.root_slot){next.root_record=member.record_index;++matches;}
        for(const auto& member:order.special)if(member.slot==next.root_slot){next.root_record=member.record_index;++matches;}
        if(matches!=1||next.root_record>=impl_->actor_vm.size()){error="Pad root identity ambiguous";return false;}
        const auto& actor=impl_->actor_vm[next.root_record];const auto& region=actor.special?pools.special:pools.normal;
        if(!actor.known||actor.slot!=next.root_slot||actor.generation!=generation||region.stride!=(actor.special?200u:364u)||
           next.root_slot<region.base||(next.root_slot-region.base)%region.stride||
           std::uint64_t(next.root_slot-region.base)+region.stride>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){
            error="Pad root pose belongs to another layout/generation";return false;
        }
        const auto at=std::size_t(next.root_slot-region.base)+0x28;
        next.pad.root_yaw_known=region.byte_known[at+1]==1&&region.byte_known[at+2]==1;
        const auto bits=callback_read(region.bytes,at,4);std::memcpy(&next.pad.root_yaw_word,&bits,4);next.pad.root_present=true;
    }
    // No live camera yet (it is created / bound by its first quantum): the camera follows behind the root, so its yaw is the root yaw.
    if(!haveCamera){
        if(!next.pad.root_present||!next.pad.root_yaw_known){next.pad.camera_yaw=0;out=next;error.clear();return true;} // neither exists before the first pass: yaw 0 (one frame)
        next.pad.camera_yaw=std::uint16_t(std::uint32_t(next.pad.root_yaw_word>>12)&0xfffu);
    }
    out=next;error.clear();return true;
}
bool NativeColdSceneContext::append_source_story_book(RendererD3D11& renderer,const NativeSourceViewState& view,std::string& error){
    if(!impl_||impl_->native_retired||!renderer.source_graphics_ordering()){error="Book GPU caller needs its active world/renderer";return false;}
    auto& cpu=impl_->cpu_frame;const auto& order=*renderer.source_graphics_ordering();
    if(!cpu.begun||!cpu.published||impl_->frame_prefix.active||!impl_->window_text_frame.known||impl_->window_text_frame.cpu_ordinal!=cpu.ordinal||
       order.scene_owner!=cpu.scene_owner||order.revision!=cpu.ordering_revision||(impl_->story_renderer&&impl_->story_renderer!=&renderer)){
        error="Book GPU caller needs SAME completed geometry and53568 before actors";return false;
    }
    if((cpu.geometry_pool_revision&&impl_->actor_pools.snapshot().last_sequence!=cpu.geometry_pool_revision)||
       (cpu.geometry_from_bootstrap&&impl_->frame_prefix.known)){error="Book GPU caller is stale after actor continuation";return false;}
    if(cpu.book_checked){
        if(impl_->story_frame_book_sequence!=impl_->book.sequence||impl_->story_frame_view_sequence!=view.sequence){error="Book GPU receipt is stale after book/view change";return false;}
        error.clear();return true;
    }
    std::uint32_t chapter=0;if(!impl_->book.initialized||!story_read(impl_->book,0x10,4,chapter)){error="Book GPU source chapter unknown";return false;}
    if(chapter==255){cpu.book_checked=cpu.book_skipped=true;impl_->story_frame_book_sequence=impl_->book.sequence;impl_->story_frame_view_sequence=view.sequence;impl_->story_renderer=&renderer;impl_->story_gpu_enabled=true;error.clear();return true;}
    if(!view.known||!view.projection.known||!view.process_id||view.sequence!=cpu.view_sequence||!impl_->book.loaded||
       impl_->book.generation!=impl_->actor_pools.snapshot().generation||!impl_->font.snapshot().glyph_resources_bound){error="Book GPU current camera/book/initial FINU resources unavailable";return false;}
    try{
        if(!impl_->book_lighting.ready()&&!prepare_native_book_lighting(impl_->source_gam,impl_->book_lighting,error))return false;
        if(!impl_->story_texture_profile.ready()&&!prepare_native_story_texture(impl_->source_gam,impl_->story_texture_profile,error))return false;
        NativeGraphicsFrameScene scene;if(!snapshot_source_frame_scene(scene,error))return false;
        auto storage=impl_->packet_storage;auto textureOwner=impl_->texture;auto& texture=NativeFinuRuntimeAccess::texture(textureOwner);
        if(!renderer.tpsx_image_matches(texture.gpu_image,texture.image)){error="Book GPU current TPSX capability changed";return false;}
        auto ordering=order.frame;auto& buffer=storage.state_.buffers[ordering.index];
        const auto cursor=ordering.packet_cursors[ordering.index];
        if(cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()){error="Book GPU cursor outside current backing";return false;}
        NativeBookDrawInput input;input.camera_known=input.cursor_known=true;input.generation=impl_->book.generation;
        input.sequence=std::max(impl_->sequence(),impl_->book.sequence+1);input.cursor=cursor;input.capacity=std::uint32_t(buffer.bytes.size()-(cursor-buffer.base));input.table=ordering.tables[ordering.index];
        const auto read=[&](unsigned at,unsigned width){std::uint32_t v=0;for(unsigned b=0;b<width;++b){if(!view.view_known[at+b])throw std::runtime_error("Book GPU consumed camera byte unknown");v|=std::uint32_t(view.view[at+b])<<(8*b);}return v;};
        for(unsigned i=0;i<9;++i)input.camera.rotation[i]=native_frustum_detail::s16(read(2*i,2));
        for(unsigned i=0;i<3;++i)input.camera.translation[i]=read(20+4*i,4);
        input.camera.focal=view.projection.h_focal;input.camera.offset_x=256*65536;input.camera.offset_y=205*65536;
        NativeBookDrawPlan plan;if(!plan_native_book_draw(impl_->book_tables,impl_->distance12c_profile,impl_->book_lighting,impl_->book,input,plan,error))return false;
        auto consumed=impl_->story_texture_cursor;unsigned transfers=0;
        if(consumed.serial!=plan.book.texture_transfers.size()||consumed.generation!=plan.book.generation){
            NativeStoryTexturePlan image;if(!compose_native_story_texture(impl_->story_texture_profile,plan.book,texture.image,consumed,image,error))return false;
            if(image.changed){OwnedNativeTpsxGpuImage gpu;std::vector<std::uint8_t> bytes,known;
                if(!renderer.upload_tpsx_image(image.image,gpu,error)||!renderer.readback_tpsx_image(gpu,bytes,known,error))return false;
                auto expected=image.image.page_known;if(expected.empty())expected.assign(image.image.page.size(),1);
                if(bytes!=image.image.page||known!=expected){error="Book GPU actual image/known readback differs";return false;}
                texture.image=std::move(image.image);texture.gpu_image=std::move(gpu);texture.last_sequence=input.sequence;
            }
            consumed=image.cursor;transfers=image.loads+image.copies;
        }
        for(const auto& w:plan.packets.writes){const auto at=std::uint64_t(cursor-buffer.base)+w.offset;if(at+w.width>buffer.bytes.size()){error="Book GPU planned write exceeds current backing";return false;}for(unsigned b=0;b<w.width;++b){buffer.bytes[std::size_t(at)+b]=std::uint8_t(w.value>>(8*b));buffer.known[std::size_t(at)+b]=1;}}
        if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-plan.packets.emitted){error="Book GPU storage revision exhausted";return false;}
        ++storage.state_.revision;storage.state_.emitted_packets+=plan.packets.emitted;
        ordering.packet_cursors[ordering.index]=plan.packets.cursor;ordering.tables[ordering.index]=plan.packets.table;
        std::vector<std::uint32_t> commands;commands.reserve(plan.packets.emitted);for(unsigned i=0;i<plan.packets.emitted;++i)commands.push_back(cursor+52*i+4);
        if(!renderer.publish_source_font_ordering(scene,ordering,order.revision,error))return false;
        impl_->packet_storage=std::move(storage);impl_->texture=std::move(textureOwner);impl_->book=std::move(plan.book);impl_->story_texture_cursor=consumed;
        impl_->story_commands=std::move(commands);
        cpu.ordering_revision=renderer.source_graphics_ordering()->revision;cpu.book_checked=true;cpu.book_sequence=input.sequence;cpu.book_quads=plan.packets.emitted;cpu.book_transfers=transfers;
        impl_->story_renderer=&renderer;impl_->story_gpu_enabled=true;impl_->story_frame_book_sequence=impl_->book.sequence;impl_->story_frame_view_sequence=view.sequence;
        std::printf("SOURCE_BOOK_GPU frame=%llu chapter=%u quads=%u transfers=%u serial=%llu before_actors=1\n",static_cast<unsigned long long>(cpu.ordinal),chapter,cpu.book_quads,transfers,static_cast<unsigned long long>(consumed.serial));
        error.clear();return true;
    }catch(const std::exception& e){error=std::string("Book GPU2760C: ")+e.what();return false;}
}
bool NativeColdSceneContext::update_current_story_book(std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||sequence<impl_->sequence()||impl_->frame_prefix.next_source_pc!=0x27748||!impl_->book.loaded||impl_->book.generation!=impl_->actor_pools.snapshot().generation){error="Book update requires completed owned native frame";return false;}
    return present_native_current_book(impl_->book_tables,impl_->distance12c_profile,sequence,impl_->book,error);
}
const NativeStoryBookSnapshot* NativeColdSceneContext::story_book()const noexcept{return impl_&&impl_->book.initialized?&impl_->book:nullptr;}
bool NativeColdSceneContext::begin_next_native_frame(const ProcessFrameBudgetProfile& profile,const ProcessBudgetFrameCall& sample,
    const ProcessBudgetStepCall& step,const NativeActorFramePrefixCall& call,OwnedProcessFrameBudget& process,
    SourceActorFrameClock& clock,const NativePrimaryInputSample& held,NativePrimaryInputState& input,
    const SourceAudioListener& listener,std::string& error,bool sample_owned){
    // Original101B8..10200 runs10710(fade),then mode3's27028 BEFORE24790
    // consumes BD8. Even the final completing fade tick still has this frame.
    const bool sourceFadeFrame=sample_owned&&impl_&&impl_->cpu_frame.black_fade_checked&&impl_->cpu_frame.black_fade_stepped&&
        (impl_->cpu_frame.black_fade_callback==0x2879c||impl_->cpu_frame.black_fade_callback==0x2a0c0)&&impl_->cpu_frame.budget_sample_known&&
        impl_->cpu_frame.budget_sample_sequence==sample.order.sequence&&impl_->transition_globals.known_78adc&&impl_->transition_globals.mode_78adc==7&&
        impl_->finished.snapshot().mode==3&&!impl_->scene_load_preparation.known;
    if(impl_&&impl_->transition_request.handler_effects_complete&&!sourceFadeFrame){error="Scene transition pending: source2879C presentation/loader for target="+std::to_string(impl_->transition_request.target);return false;}
    if(!impl_||impl_->native_retired||impl_->scene_heap_boundary.snapshot().reclaimed||impl_->frame_prefix.active||impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x27748||
       impl_->frame_prefix.next_source_pc!=0x27748||process.snapshot().step_open||process.snapshot().loop_open||
       !impl_->primary_input.known||impl_->frame_prefix.process_id!=process.snapshot().process_id||
       !impl_->finished.snapshot().returned||!step.mode_known||step.mode!=impl_->finished.snapshot().mode||
       !sample.control_known||!step.control_known||(!sample_owned&&sample.control_word_77610!=step.control_word_77610)||step.control_word_77610||
       sample.order.process_id!=process.snapshot().process_id||step.order.process_id!=sample.order.process_id||
       call.process_id!=sample.order.process_id||held.owner!=sample.order.process_id||clock.owner!=held.owner||
       held.lifetime!=impl_->primary_input.lifetime||held.ordinal!=call.actor_pass_ordinal||
       !input.visited||input.last_ordinal!=impl_->frame_prefix.actor_pass_ordinal||
       impl_->frame_prefix.actor_pass_ordinal==UINT64_MAX||call.actor_pass_ordinal!=impl_->frame_prefix.actor_pass_ordinal+1||
       sample.order.sequence<=impl_->post_actor.sequence||(!sample_owned&&sample.order.sequence<impl_->sequence())||
       step.order.sequence<=sample.order.sequence||call.sequence<=step.order.sequence){
        error="Native next frame requires completed update/same process/known active mode and ordered samples";return false;
    }
    if(impl_->actor_pools.snapshot().shared_words[6][1]&&(!listener.known||listener.owner!=held.owner||
       listener.generation!=held.lifetime||listener.quantum!=impl_->frame_prefix.actor_pass_ordinal)){
        error="Native next frame requires same completed process listener cache";return false;
    }
    const auto previousBatch=impl_->prev_batch_7ba6c;impl_->prev_batch_7ba6c=std::uint16_t(process.snapshot().batch_index_7ba6c);
    struct BatchRollback{NativeColdSceneContext::Impl* i;std::uint16_t old;bool done=false;~BatchRollback(){if(!done)i->prev_batch_7ba6c=old;}} batchRollback{impl_.get(),previousBatch};
    auto nextProcess=process;auto nextInput=input;NativePrimaryInputSnapshot inputSnapshot;
    if(sample_owned){
        const auto& cpu=impl_->cpu_frame;
        if(!cpu.published||!cpu.budget_sample_known||cpu.budget_sample_sequence!=sample.order.sequence||cpu.budget_sample_value!=sample.current_sample||cpu.budget_sample_control!=sample.control_word_77610||
           !sample.order.observed||sample.order.source_pc!=cpu.budget_source_pc||(!cpu.budget_carried&&sample.order.source_pc!=0x53fec)||!sample.sample_known||process.snapshot().previous_sample!=sample.current_sample||step.order.sequence<impl_->sequence()){
            error="Next frame sampled budget lacks its actual same CPU-presentation receipt";return false;
        }
    }else if(!produce_process_frame_budget(profile,sample,nextProcess,error)){return false;}
    if(begin_process_budget_step(profile,step,nextProcess,error)!=ProcessBudgetStepResult::Ready){
        if(error.empty()){error="Native next-frame no-actor-step cadence not yet composed";}return false;
    }
    if(!native_primary_input(impl_->camera_c6_profile,held,nextProcess,nextInput,inputSnapshot,error)){return false;}
    // The new Windows caller directly invokes these qualified functions. It
    // does not rewrite27748 as a fabricated source27684 return.
    impl_->text_pad_held=inputSnapshot.held; // r607 item 157
    if(std::getenv("HP1_LOG_CHOICE")&&(inputSnapshot.held||inputSnapshot.pressed))std::printf("TEXT_PAD path=2 held=%u pressed=%u\n",unsigned(inputSnapshot.held),unsigned(inputSnapshot.pressed));
    if(!begin_actor_frame_prefix(call,nextProcess,clock,error)){return false;}
    process=nextProcess;input=nextInput;impl_->primary_input=inputSnapshot;impl_->frame_listener=listener;batchRollback.done=true;error.clear();return true;
}
bool NativeColdSceneContext::prepare_first_normal_frame_actor(const std::filesystem::path& gam,std::uint64_t sequence,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x35d4c||
       impl_->frame_prefix.captured_next_known||!impl_->frame_prefix.normal_start||sequence<impl_->sequence()){
        error="Frame body requires current active unvisited normal cursor";return false;
    }
    ActorFrameCallbackProfile callbackProfile;ActorUpdateGateProfile gateProfile;
    if(!impl_->frame_sources.acquire(gam,callbackProfile,gateProfile,error))return false;
    try{
        NativeActorUpdateOrder order;
        if(!snapshot_actor_update_order(order,error))return false;
        if(order.normal.empty()||order.normal.front().slot!=impl_->frame_prefix.normal_start){error="Frame head identity differs";return false;}
        const auto member=order.normal.front();
        auto pools=impl_->actor_pools;auto states=impl_->actor_vm;auto frame=impl_->frame_prefix;
        auto& pool=NativeActorFramePrefixAccess::pools(pools);
        auto& region=pool.normal;const auto offset=std::size_t(member.slot-region.base);
        if(member.record_index>=states.size()||!states[member.record_index].known||
           states[member.record_index].slot!=member.slot||states[member.record_index].state.flags!=member.flags_9c||
           states[member.record_index].state.flags_a0!=member.flags_a0||
           !callback_bytes_known(region.bytes,region.byte_known,offset+0xa4,4)){
            error="Frame actor typed/raw preimage or category unknown";return false;
        }
        ActorUpdateObservation observed;observed.flags_9c=member.flags_9c;observed.flags_a0=member.flags_a0;
        observed.category_mask_known=observed.category_known=true;observed.category_mask=frame.category_7d3f4;
        observed.category=callback_read(region.bytes,offset+0xa4,4);
        // Source 0x35D88..0x35DC0: an actor whose A0 has 0x40000000 inherits flag bits from its parent (actor+0xD8 -> parent+0xA0).
        if(member.flags_a0&0x40000000u){
            if(callback_bytes_known(region.bytes,region.byte_known,offset+0xd8,4)){
                const auto parentSlot=callback_read(region.bytes,offset+0xd8,4);
                if(parentSlot>=region.base&&(parentSlot-region.base)%region.stride==0&&std::uint64_t(parentSlot-region.base)+region.stride<=region.bytes.size()&&
                   callback_bytes_known(region.bytes,region.byte_known,std::size_t(parentSlot-region.base)+0xa0,4)){
                    observed.parent_flags_known=true;observed.parent_flags_a0=callback_read(region.bytes,std::size_t(parentSlot-region.base)+0xa0,4);
                }
                else if(parentSlot==0){
                    // r607 item 140: the delete paths (34DE0) clear a child's D8 when its parent dies (e.g. an M004 SquareShadow whose
                    // floating clock was walked through); 35DA4 then reads [0 + A0] unchecked = kernel RAM 0x800000A0, the A0 vector
                    // the European BIOS (SCPH-1002, ROM 0xBFC10010) copies there: 3C080000 (lui t0,0); the game never writes it.
                    observed.parent_flags_known=true;observed.parent_flags_a0=0x3c080000u;
                }
            }
        }
        // Parent inheritance, deletion and skip traversal are future source paths.
        const auto gate=evaluate_actor_update_gate(gateProfile,observed);
        if(gate.admission!=ActorUpdateAdmission::UpdateActor){
            error="Frame actor requires parent/delete/skip source path admission="+std::to_string(unsigned(gate.admission))+" actor="+std::to_string(member.record_index)+" flags9c="+std::to_string(observed.flags_9c)+" flagsA0="+std::to_string(observed.flags_a0)+" category="+std::to_string(observed.category)+" mask="+std::to_string(observed.category_mask);
            error+=" parent="+(callback_bytes_known(region.bytes,region.byte_known,offset+0xd8,4)?std::to_string(callback_read(region.bytes,offset+0xd8,4)):std::string("unknown"));
            return false;
        }
        frame.captured_next_known=true;frame.captured_next_7b590=member.next;
        frame.current_actor=member.slot;frame.current_record=member.record_index;
        auto& state=states[member.record_index];state.state.flags_a0=gate.flags_a0;
        // 0x35DAC/0x35DC0 store the merged A0 into the actor before anything else reads it: publish it in the owned pool bytes.
        if(gate.flags_a0!=member.flags_a0)for(unsigned b=0;b<4;++b){region.bytes[offset+0xa0+b]=std::uint8_t(gate.flags_a0>>(8*b));region.byte_known[offset+0xa0+b]=1;}
        if(apply_inactive_actor_animation(callbackProfile,region.bytes,region.byte_known,offset)!=ActorCallbackResult::Applied){
            error="Frame actor requires animation resource path actor="+std::to_string(member.record_index)+" slot="+std::to_string(member.slot);
            for(const auto field:{0x9cu,0xc8u,0x138u,0x13cu,0x140u,0x142u,0x144u}){const unsigned width=(field==0x140||field==0x142)?2:4;error+=" f"+std::to_string(field)+"="+(callback_bytes_known(region.bytes,region.byte_known,offset+field,width)?std::to_string(callback_read(region.bytes,offset+field,width)):"unknown");}
            if(callback_bytes_known(region.bytes,region.byte_known,offset+0x138,4)){const auto clip=callback_read(region.bytes,offset+0x138,4);const auto& scene=impl_->scene.snapshot();if(clip>=scene.base){for(unsigned field=0;field<20;field+=4){const auto at=std::uint64_t(clip-scene.base)+field;error+=" clip"+std::to_string(field)+"="+(at<=scene.bytes.size()&&callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(at),4)?std::to_string(callback_read(scene.bytes,std::size_t(at),4)):"unknown");}}}
            return false;
        }
        if(apply_gated_actor_messages(callbackProfile,region.bytes,region.byte_known,offset)!=ActorCallbackResult::Applied){
            error="Frame actor requires active trigger path or missing bytes";return false;
        }
        state.state.flags=callback_read(region.bytes,offset+0x9c,4);state.revision=sequence;
        pool.last_sequence=sequence;frame.sequence=sequence;frame.next_source_pc=0x36ec4;
        impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);impl_->frame_prefix=frame;
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::snapshot_actor_update_order(NativeActorUpdateOrder& out,std::string& error)const{
    if(!impl_||!impl_->actor_return.returned){error="Actor order requires returned current world";return false;}
    return observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,impl_->actor_pools,impl_->actor_arena,
        impl_->static_receipts,impl_->dynamic_bindings,impl_->sequence()-1,out,error);
}
const std::vector<NativeActorQuantum>* NativeColdSceneContext::actor_quanta()const noexcept{return impl_&&impl_->actor_return.returned?&impl_->actor_quanta:nullptr;}
namespace {
struct QuantumFloorC0 {
    const NativeOwnedCameraFloorProfile* profile;const NativeActorCameraBindProfile* source;
    const ActorUpdateOrderProfile* orderProfile;const WordArenaProfile* arenaProfile;const CastleHubLevelRecords* level;
    std::uint32_t scene;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    const std::vector<NativeActorVmSnapshot>* states;const NativeActorCameraBindReceipt* camera;
    std::uint32_t runtime,slot;unsigned calls=0;std::string refusal;
    const SourceCameraTables* tables=nullptr; // original 0x6C940 sine table for the dynamic actor-model collision
    const NativeContactSlopeProfile* slope_profile=nullptr;NativeContactSlopeCache* slope_cache=nullptr;
    const SourceAngleTable* slope_angles=nullptr;const DpsxLoadPrefixSnapshot* slope_scene=nullptr;
    unsigned slope_reads=0,slope_refreshes=0;NativeContactSlopeReadReceipt slope_receipt{};
    static bool slope(void* p,const hp1_native::gameplay::ActorState& actor,std::uint16_t selector,std::int32_t& out){
        if(!p){return false;}auto& self=*static_cast<QuantumFloorC0*>(p);
        if(!self.slope_profile||!self.slope_cache||!self.slope_angles||!self.slope_scene||!self.tables){self.refusal="Slope runtime service missing";return false;}
        NativeLocalReferenceWorld world{self.orderProfile,self.arenaProfile,self.pools,self.arena,self.statics,self.births,self.states};
        NativeContactSlopeReadReceipt proof;
        if(!read_native_contact_slope(*self.slope_profile,*self.tables,*self.slope_angles,world,*self.slope_scene,*self.level,self.profile->terrain,self.slot,actor,*self.slope_cache,selector,out,self.refusal,&proof)){return false;}
        ++self.slope_reads;if(!proof.cache_hit){++self.slope_refreshes;}self.slope_receipt=proof;return true;
    }

    static hp1_native::gameplay::ActorFloorOutcome query(void* p,hp1_native::gameplay::ActorState& actor){
        using O=hp1_native::gameplay::ActorFloorOutcome;if(!p)return O::Refused;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        try{
            if(!self.profile->terrain_ready){self.refusal=self.profile->refusal;return O::Unsupported;}
            if(self.runtime>=self.states->size()||!self.states->at(self.runtime).known||self.states->at(self.runtime).slot!=self.slot){self.refusal="Normal C0 current VM actor owner unavailable";return O::Refused;}
            if(self.runtime<self.statics->size()){
                const auto& receipt=self.statics->at(self.runtime);
                if(receipt.special||receipt.outcome!=StaticActorPrefixSnapshot::Outcome::Constructed||receipt.slot!=self.slot){self.refusal="Normal C0 subject differs from current constructor receipt";return O::Refused;}
            }else{
                const auto birth=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==self.runtime;});
                if(birth==self.births->end()||!birth->ready()||birth->slot()!=self.slot){self.refusal="Normal C0 subject differs from current D9 lifetime";return O::Refused;}
            }
            NativeOwnedFloorObservation observation;
            if(!observe_native_floor_world(*self.orderProfile,*self.arenaProfile,*self.level,self.scene,*self.pools,*self.arena,*self.statics,*self.births,*self.states,self.runtime,actor,observation,self.refusal))return O::Refused;
            NpcFloorDomainResult domain;
            const auto admitted=admit_npc_floor_domain(self.profile->domain,observation.pool,observation.query,domain,self.refusal);
            const bool dynamicNeeded=admitted==NpcFloorDomainStatus::DynamicGeometryRequired&&!domain.geometry_candidates.empty();
            if(!dynamicNeeded&&(admitted!=NpcFloorDomainStatus::NoDynamicCandidates||!domain.complete_empty)){std::string candidateText;
                for(const auto& candidate:domain.geometry_candidates){
                    candidateText+=" [actor="+std::to_string(candidate.actor_id)+" model="+std::to_string(candidate.model_index)+" header=0x"+([&]{char buffer[16];std::snprintf(buffer,sizeof buffer,"%X",candidate.model_header_offset);return std::string(buffer);})()+" counts="+std::to_string(candidate.collision_counts[0])+"/"+std::to_string(candidate.collision_counts[1])+"/"+std::to_string(candidate.collision_counts[2])+"]";
                }
                self.refusal="Normal C0 dynamic geometry requires recovery; candidates="+std::to_string(domain.geometry_candidates.size())+candidateText+" probe="+std::to_string(actor.position_q12[0])+","+std::to_string(actor.position_q12[1])+","+std::to_string(actor.position_q12[2])+" flags="+std::to_string(observation.query.flags_9c)+" a0="+std::to_string(observation.query.flags_a0);return O::Unsupported;}
            std::int32_t bias=0;
            if(!native_camera_query_bias(*self.source,observation.query.flags_9c,observation.collision,bias)){self.refusal="Normal C0 current collision height unknown";return O::Refused;}
            TerrainVerticalContacts contacts;bool noCell=false;
            if(!query_native_c0_static_terrain(*self.source,self.profile->terrain,{actor.position_q12,observation.query.flags_9c,bias},contacts,noCell,self.refusal))return O::Unsupported;
            NativeActorCollisionSnapshot result;
            if(dynamicNeeded){
                // Original 0x43A78 on the surviving candidates + the 0x42CC8 merge with the static contacts.
                if(!self.tables||!self.tables->ready){self.refusal="Normal C0 dynamic geometry needs the original sine table";return O::Unsupported;}
                NativeDynamicContacts dynamicContacts;
                const NativeDynamicFloorInput dynamicInput{self.level,self.tables,&observation,&domain,self.states,self.pools->snapshot().normal.base,bias,observation.query.flags_9c};
                if(!query_native_dynamic_floor(dynamicInput,dynamicContacts,self.refusal)){return O::Refused;}
                if(!plan_native_floor_contacts(*self.source,observation.query.flags_9c,observation.query.flags_a0,actor.position_q12,contacts,dynamicContacts,observation.collision,result,self.refusal))return O::Refused;
            }else if(!plan_native_static_floor_contacts(*self.source,observation.query.flags_9c,observation.query.flags_a0,actor.position_q12,contacts,observation.collision,result,self.refusal))return O::Refused;
            auto next=*self.pools;auto& ps=NativeActorFramePrefixAccess::pools(next);const auto at=std::size_t(self.slot-ps.normal.base)+0xe8;
            for(unsigned b=0;b<44;++b){ps.normal.bytes[at+b]=result.bytes[b];ps.normal.byte_known[at+b]=std::uint8_t((result.known_bytes>>b)&1);}
            *self.pools=std::move(next);++self.calls;self.refusal.clear();return O::Applied;
        }catch(const std::exception& ex){self.refusal=ex.what();return O::Refused;}
    }
    static bool ceiling_word(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_ceiling_word49(*self.source,self.slot,self.pools->snapshot(),out);
    }
    static bool word(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_floor_word47(*self.source,self.slot,self.pools->snapshot(),out);
    }
    static bool word56(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_collision_word(*self.source,self.slot,self.pools->snapshot(),0x14,out);
    }
    static bool collision_byte(void* p,unsigned field,std::int32_t& out){
        if(!p||field>=44)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);const auto& pools=self.pools->snapshot();
        if(!self.source->ready()||!pools.known||pools.normal.stride!=364||self.slot<pools.normal.base||(self.slot-pools.normal.base)%364||
           std::uint64_t(self.slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
        const auto at=std::size_t(self.slot-pools.normal.base);std::uint32_t binding=0;
        for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
        if(binding!=self.slot+0xe8||pools.normal.byte_known[at+0xe8+field]!=1)return false;
        out=pools.normal.bytes[at+0xe8+field];return true;
    }
    static bool word61(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_collision_word(*self.source,self.slot,self.pools->snapshot(),0x28,out);
    }
    static bool word58(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_collision_word18(*self.source,self.slot,self.pools->snapshot(),out);
    }
    static bool ceiling_surface(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_ceiling_surface50(*self.source,self.slot,self.pools->snapshot(),out);
    }
    static bool wall_angle(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_wall_angle51(*self.source,self.slot,self.pools->snapshot(),out);
    }
    static bool surface(void* p,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        return native_floor_surface48(*self.source,self.slot,self.pools->snapshot(),out);
    }
    // r607 item 104: true when the actor's own +0xE4 binding is known but collision byte +4 (actor+0xEC) was never written:
    // the constructor 3484C does not store it and the pool comes from an uncleared heap (see the VM selector 48 policy).
    static bool unqueried_surface(void* p){
        if(!p)return false;
        auto& self=*static_cast<QuantumFloorC0*>(p);
        const auto& pools=self.pools->snapshot();
        if(!pools.known||pools.normal.stride!=364||self.slot<pools.normal.base||((self.slot-pools.normal.base)%364)||
           std::uint64_t(self.slot-pools.normal.base)+364>pools.normal.bytes.size()||pools.normal.byte_known.size()!=pools.normal.bytes.size())return false;
        const auto at=std::size_t(self.slot-pools.normal.base);std::uint32_t binding=0;
        for(unsigned b=0;b<4;++b){if(pools.normal.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(pools.normal.bytes[at+0xe4+b])<<(8*b);}
        return binding==self.slot+0xe8&&pools.normal.byte_known[at+0xec]!=1;
    }
};
struct QuantumProcessRandom {
    OwnedProcessFrameBudget* owner;std::uint64_t process;std::uint32_t applied=0;bool failed=false;
    std::uint32_t last_value=0,trigger_applied=0;std::uint64_t last_draw=0;
    static std::uint32_t draw(void* p)noexcept{
        if(!p)return 0;
        auto& q=*static_cast<QuantumProcessRandom*>(p);std::uint32_t value=0;
        if(q.failed||!q.owner||!next_process_native_random(q.process,*q.owner,value)){q.failed=true;return 0;}
        ++q.applied;q.last_value=value;q.last_draw=q.owner->snapshot().native_random.draws;return value;
    }
};
struct QuantumTriggerStorage {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;const WordArenaProfile* arenaProfile;
    const CastleHubLevelRecords* level;std::uint32_t scene;OwnedActorPoolBootstrap* pools;OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    const std::vector<NativeActorVmSnapshot>* states;std::uint32_t runtime,slot;
    QuantumProcessRandom* random=nullptr;
    static bool store(void* p,const hp1_native::gameplay::ScriptView& code,const hp1_native::gameplay::TriggerRegistration& r){
        if(!p)return false;
        auto& self=*static_cast<QuantumTriggerStorage*>(p);std::string error;
        const auto refuse=[&](const char* label){std::cout<<"TRIGGER_STORE_REFUSAL stage="<<label<<" error="<<error<<" pc="<<r.instruction_word<<" slot="<<r.slot<<"\n";return false;};
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error))return refuse("membership");
            // r607: 0x3B8B4 stores through actor+A8/+AE, which a 200-byte special actor has too: admit either pool, read its own region.
            const auto member=[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;};
            const bool special=std::any_of(order.special.begin(),order.special.end(),member);
            if(!special&&std::none_of(order.normal.begin(),order.normal.end(),member))return refuse("membership");
            if(self.runtime>=self.states->size())return refuse("runtime");
            const auto script=(*self.states)[self.runtime].entry.script_index;
            if(script>=self.level->scripts.size()||code.dpsx_byte_offset!=self.level->scripts[script].payload.offset||code.count!=self.level->scripts[script].words.size())return refuse("script");
            WordArenaAllocation allocation;WordArenaBuffer storage;std::uint32_t locals=0,count=0;
            if(self.runtime<self.statics->size()){
                const auto& b=(*self.statics)[self.runtime];allocation=b.allocation;storage=b.storage;const auto& record=self.level->actors.at(self.runtime);locals=record.locals&65535u;count=record.triggers&255u;
            }else{
                const auto b=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==self.runtime;});
                if(b==self.births->end()||!NativeDynamicActorMembershipAccess::validate(*b,self.pools->snapshot(),*self.arenaProfile,*self.arena,error))return refuse("birth");
                allocation=NativeDynamicActorMembershipAccess::allocation(*b);storage=NativeDynamicActorMembershipAccess::storage(*b);locals=NativeDynamicActorMembershipAccess::local_count(*b);count=NativeDynamicActorMembershipAccess::trigger_count(*b);
            }
            const auto& region=special?self.pools->snapshot().special:self.pools->snapshot().normal;const auto at=std::size_t(self.slot-region.base);
            if(r.slot>=count||!callback_bytes_known(region.bytes,region.byte_known,at+0xa8,4)||!callback_bytes_known(region.bytes,region.byte_known,at+0xae,1)||region.bytes[at+0xae]!=count||callback_read(region.bytes,at+0xa8,4)!=std::uint64_t(storage.raw_coordinate())+4ull*(locals+20))return refuse("A8-capacity");
            std::array<std::uint32_t,4> words{};
            NativeTriggerRandomReceipt receipt;
            if(r.type==16){const auto* q=self.random;
                if(!q||q->failed||!q->owner||q->process!=q->owner->snapshot().process_id||!q->owner->snapshot().native_random.ready||
                   !q->applied||q->applied<=q->trigger_applied||q->last_draw!=q->owner->snapshot().native_random.draws||
                   q->last_value!=((q->owner->snapshot().native_random.value>>16)&32767u)){error="Trigger current VM/process draw receipt differs";return refuse("random");}
                receipt={true,q->process,q->last_draw,q->last_value};
            }
            if(!plan_native_trigger_words(*self.source,code,r,self.scene,words,error,r.type==16?&receipt:nullptr))return refuse("plan");
            if(!store_native_trigger_words(*self.arenaProfile,*self.pools,*self.arena,allocation,storage,locals+20+4*r.slot,words,error))return refuse("backing");
            if(r.type==16){self.random->trigger_applied=self.random->applied;std::cout<<"TRIGGER_RANDOM_STORE record="<<self.runtime<<" slot="<<r.slot<<" draw="<<receipt.draw<<" argument="<<r.argument<<"\n";}
            return true;
        }catch(...){return false;}
    }
};
struct QuantumWall1B6 {
    QuantumFloorC0* world;const SourceAngleTable* angles;
    bool applied=false;TerrainWallContacts contacts{};
    std::array<std::int32_t,3> before{},after{};
    std::uint32_t flags=0,a0=0;NativeActorCollisionSnapshot preimage{};
    bool normal_subject=false; // Original post360D4 is a general normal-actor call.
    std::vector<NativeActorVmSnapshot>* mutable_states=nullptr; // same vector as world->states, for the 0x44068 cross-actor attach (+9C/+E0) alias update
    static hp1_native::gameplay::ActorFloorOutcome query(void* p,hp1_native::gameplay::ActorState& actor){
        using O=hp1_native::gameplay::ActorFloorOutcome;if(!p)return O::Refused;
        auto& self=*static_cast<QuantumWall1B6*>(p);auto& w=*self.world;
        bool pendingAttach=false,pendingAttachE=false,pendingAttachT=false;std::uint32_t pendingTarget=0;std::size_t pendingTargetOwner=0;
        try{
            if(!w.profile->terrain_ready||!w.source->ready()){w.refusal="Wall current terrain/source unavailable";return O::Unsupported;}
            if(!self.normal_subject){
                if(!w.profile->ready||!w.camera->known||w.camera->runtime_id!=w.runtime||w.camera->slot!=w.slot||w.camera->generation!=w.pools->snapshot().generation)return O::Unsupported;
                const auto birth=std::find_if(w.births->begin(),w.births->end(),[&](const auto& b){return b.runtime_id()==w.runtime;});
                if(birth==w.births->end()||!same_floor_entry(birth->birth_entry(),w.profile->camera.camera_entry)||!(actor.flags&0x8000000u))return O::Unsupported;
            }
            NativeOwnedWallObservation observation;std::string error;
            if(!observe_native_wall_world(*w.source,*w.orderProfile,*w.arenaProfile,*w.level,w.scene,*w.pools,*w.arena,*w.statics,*w.births,*w.states,w.runtime,actor,observation,error)){w.refusal=error;return O::Refused;}
            TerrainWallContacts contacts;TerrainError failure;
            if(query_terrain_walls(w.profile->terrain,observation.query,contacts,&failure)!=TerrainStatus::Ok){w.refusal="Wall current static terrain query refused";return O::Unsupported;}
            // r607 item 113 diagnostic: HP1_WALL_TRACE=<x_min> prints the 1B6 query + contacts of actors whose x >= x_min (debug only).
            if(const char* wt=std::getenv("HP1_WALL_TRACE")){if(observation.query.position[0]>=std::atoi(wt)){const auto& q=observation.query;
                std::cout<<"WALL_Q runtime="<<w.runtime<<" pos="<<q.position[0]<<","<<q.position[1]<<","<<q.position[2]<<" prev="<<q.previous[0]<<","<<q.previous[1]<<","<<q.previous[2]
                         <<" radius="<<q.radius<<" voff="<<q.vertical_offset<<" flags="<<q.actor_flags<<" iflags="<<q.interaction_flags<<" contacts="<<contacts.contacts.size()
                         <<" dyn="<<observation.dynamic_candidates.size()<<'\n';
                for(const auto& c:contacts.contacts)std::cout<<"WALL_C piece="<<c.piece<<" model="<<c.model<<" face="<<c.face<<" dpsx="<<c.dpsx_offset<<" surface="<<int(c.surface)
                    <<" dist="<<c.plane_distance<<" pen="<<c.penetration<<" n="<<c.normal_q12[0]<<","<<c.normal_q12[1]<<","<<c.normal_q12[2]<<'\n';}}
            hp1_native::gameplay::ActorState nextActor;NativeActorCollisionSnapshot nextCollision;
            if(observation.dynamic_candidates.empty()){
                if(!apply_native_static_wall_tail(*w.source,*self.angles,contacts,actor,observation.collision,nextActor,nextCollision,error)){w.refusal=error;return O::Refused;}
            }else{
                // Original 0x44AB8 actor-model branch (plus the 0x44068 combined tail).
                if(!w.tables||!w.tables->ready){w.refusal="Wall dynamic geometry needs the original sine table";return O::Unsupported;}
                std::vector<NativeDynamicCandidateData> candidates;
                if(!build_native_dynamic_wall_candidates(*w.level,observation.pool,*w.states,observation.dynamic_candidates,candidates,error)){w.refusal=error;return O::Refused;}
                NativeDynamicWallAcc dynamicAcc;
                if(!query_native_dynamic_wall_core(candidates,w.tables->eye_sine.data(),observation.query,dynamicAcc,error)){w.refusal=error;return O::Refused;}
                bool attachE=false,attachT=false;std::uint32_t targetSlot=0;
                if(std::getenv("HP1_ATTACH_LOG"))std::cout<<"WALL_CAND subject="<<w.runtime<<" candidates="<<candidates.size()<<" contact="<<dynamicAcc.contact<<'\n';
                if(dynamicAcc.contact){
                    const auto& region=w.pools->snapshot().normal;
                    const auto read=[&](std::uint32_t slot,unsigned off,std::uint32_t& value){
                        if(region.stride!=364||slot<region.base||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                        const auto at=std::size_t(slot-region.base);value=0;
                        for(unsigned b=0;b<4;++b){if(region.byte_known[at+off+b]!=1)return false;value|=std::uint32_t(region.bytes[at+off+b])<<(8*b);}
                        return true;
                    };
                    if(dynamicAcc.actor_id<0||std::size_t(dynamicAcc.actor_id)>=w.states->size()){w.refusal="Wall dynamic dominant actor unavailable";return O::Refused;}
                    targetSlot=(*w.states)[std::size_t(dynamicAcc.actor_id)].slot;
                    std::uint32_t e164=0,ta4=0,t164=0,ea4=0;
                    if(!read(w.slot,0x164,e164)||!read(targetSlot,0xa4,ta4)||!read(targetSlot,0x164,t164)||!read(w.slot,0xa4,ea4)){w.refusal="Wall dynamic attach words unknown";return O::Refused;}
                    attachE=(e164&ta4)!=0;attachT=(t164&ea4)!=0;
                    if(std::getenv("HP1_ATTACH_LOG"))std::cout<<"WALL_DYN subject="<<w.runtime<<" target="<<dynamicAcc.actor_id<<" count="<<dynamicAcc.count<<" pen="<<dynamicAcc.pen<<" e164="<<e164<<" ta4="<<ta4<<" t164="<<t164<<" ea4="<<ea4<<'\n';
                }
                if(!apply_native_wall_tail_with_dynamic(*w.source,*self.angles,contacts,dynamicAcc,false,actor,observation.collision,nextActor,nextCollision,error)){w.refusal=error;return O::Refused;}
                // 0x44108..: only when the actor-model branch collided (count and penetration nonzero) the attach words are applied:
                // E+0x164 & T+0xA4 -> E+0x9C |= 0x04000000, E+0xE0 = T;  T+0x164 & E+0xA4 -> T+0x9C |= 0x04000000, T+0xE0 = E.
                const bool dynamicHit=dynamicAcc.contact&&dynamicAcc.count!=0&&dynamicAcc.pen!=0;
                if(!dynamicHit){attachE=attachT=false;}
                if(attachE||attachT){
                    pendingAttach=true;pendingAttachE=attachE;pendingAttachT=attachT;pendingTarget=targetSlot;pendingTargetOwner=std::size_t(dynamicAcc.actor_id);
                    if(attachT&&(!self.mutable_states||self.mutable_states!=w.states)){w.refusal="Wall dynamic attach needs the mutable VM state owner";return O::Refused;}
                }
            }
            //Prepare every allocation/evidence copy before publishing either owner.
            auto next=*w.pools;auto savedContacts=contacts;auto& region=NativeActorFramePrefixAccess::pools(next).normal;
            const auto at=std::size_t(w.slot-region.base)+0xe8;
            for(unsigned b=0;b<44;++b){region.bytes[at+b]=nextCollision.bytes[b];region.byte_known[at+b]=std::uint8_t((nextCollision.known_bytes>>b)&1);}
            std::uint32_t attachTargetFlags=0;
            if(pendingAttach){
                const auto put=[&](std::size_t off,std::uint32_t v){for(unsigned b=0;b<4;++b){region.bytes[off+b]=std::uint8_t(v>>(8*b));region.byte_known[off+b]=1;}};
                if(region.stride!=364||pendingTarget<region.base||(pendingTarget-region.base)%364||std::uint64_t(pendingTarget-region.base)+364>region.bytes.size()){w.refusal="Wall dynamic attach target outside the pool";return O::Refused;}
                const auto self0=std::size_t(w.slot-region.base),target0=std::size_t(pendingTarget-region.base);
                if(pendingAttachE){nextActor.flags|=0x04000000u;put(self0+0xe0,pendingTarget);}
                if(pendingAttachT){
                    std::uint32_t old=0;for(unsigned b=0;b<4;++b){if(region.byte_known[target0+0x9c+b]!=1){w.refusal="Wall dynamic attach target flags unknown";return O::Refused;}old|=std::uint32_t(region.bytes[target0+0x9c+b])<<(8*b);}
                    if(pendingTargetOwner>=self.mutable_states->size()||(*self.mutable_states)[pendingTargetOwner].state.flags!=old){w.refusal="Wall dynamic attach target flag aliases differ";return O::Refused;}
                    attachTargetFlags=old|0x04000000u;put(target0+0x9c,attachTargetFlags);put(target0+0xe0,w.slot);
                }
            }
            self.before=actor.position_q12;self.after=nextActor.position_q12;self.flags=actor.flags;self.a0=actor.flags_a0;self.preimage=observation.collision;self.contacts=std::move(savedContacts);
            if(pendingAttach&&pendingAttachT){(*self.mutable_states)[pendingTargetOwner].state.flags=attachTargetFlags;}
            if(pendingAttach&&std::getenv("HP1_ATTACH_LOG"))std::cout<<"WALL_ATTACH subject="<<w.runtime<<" target="<<pendingTargetOwner<<" e="<<pendingAttachE<<" t="<<pendingAttachT<<'\n';
            *w.pools=std::move(next);actor=nextActor;self.applied=true;w.refusal.clear();return O::Applied;
        }catch(...){return O::Refused;}
    }
};
struct QuantumAngle138 {
    const SourceAngleTable* table;
    static bool read(void* p,std::int32_t x,std::int32_t z,std::int32_t& out){return p&&source_atan2(*static_cast<QuantumAngle138*>(p)->table,x,z,out);}
};
struct QuantumDistance12C {
    const NativeDistance12CProfile* profile;
    static bool read(void* p,const hp1_native::gameplay::ActorState& actor,std::int32_t x,std::int32_t z,std::int32_t& out){
        return p&&native_distance12c(*static_cast<QuantumDistance12C*>(p)->profile,actor,x,z,out);
    }
    static bool square_root(void* p,std::uint32_t raw,std::int32_t& out){
        if(!p){return false;}const auto& self=*static_cast<QuantumDistance12C*>(p);
        return self.profile&&native_sqrt_q12_word(*self.profile,raw,out);
    }
};
struct QuantumDirectionField {
    const NativeActorDirectionProfile* profile;QuantumActorReferences* actors=nullptr;const NativeDistance12CProfile* roots=nullptr;
    const SourceAngleTable* angles=nullptr;
    static bool camera_read(void* user,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out){
        if(!user){return false;}const auto& self=*static_cast<QuantumDirectionField*>(user);NativeActorReferenceLease targetLease;std::uint64_t callerGeneration=0;std::uint32_t target=0;
        if(!self.actors||!self.actors->world||!self.actors->pools||self.actors->world->pools!=self.actors->pools||!qualify_native_actor_subject(*self.actors->world,self.actors->caller,callerGeneration)||!read_native_shared_actor_slot(self.actors->pools->snapshot(),0x78a28,target)||!target||!lease_native_actor_reference(*self.actors->world,target,targetLease)){return false;}
        if(selector>=1&&selector<=3){std::int32_t value=0;if(!read_native_book_position(self.actors->pools->snapshot(),target,std::uint16_t(selector),value)){return false;}out=target==self.actors->caller?executing.position_q12[selector-1]:value;return true;}
        if(selector>=4&&selector<=6){
            std::int32_t value=0;
            const bool read=target==self.actors->caller?hp1_native::gameplay::read_rotation_field(executing,std::uint16_t(selector),value):
                read_native_book_position(self.actors->pools->snapshot(),target,std::uint16_t(selector),value);
            if(!read)return false;
            out=value;return true;
        }
        // r607 item 105: selectors 75..78 (0x452CC / 0x453C4 / 0x4534C / 0x45424, as in native-iterator-field.h): squared q12>>6
        // distance between the [0x78A28] actor's +34/38/3C and the executing actor's pending position (76 / 78 drop Y), 75 / 76 the
        // 5DA54 square root of it. ActualDoor (M008 script 34 word 775) reads 75 when the player uses a door.
        if(selector>=75&&selector<=78){
            if(target==self.actors->caller){out=0;return true;}
            const bool flat=selector==76||selector==78;std::array<std::int32_t,3> there{};auto here=executing.position_q12;
            for(unsigned axis=0;axis<3;++axis){if(flat&&axis==1)continue;if(!read_native_book_position(self.actors->pools->snapshot(),target,std::uint16_t(axis+1),there[axis]))return false;}
            if(flat){here[1]=0;there[1]=0;}
            const auto squared=hp1_native::gameplay::squared_distance_q12(there,here);
            if(selector==77||selector==78){out=squared;return true;}
            return self.roots&&native_sqrt_q12_word(*self.roots,std::uint32_t(squared),out);
        }
        // r607 item 108: selector 158 (0x3D9DC -> 0x454CC): pitch from the executing actor to the [0x78A28] actor. d = target+34/38/3C -
        // executing+34/38/3C; 5FAB8 = GTE SQR sf=1 on IR1..3 loaded by LWC2 (IR = int16(d)), MAC = IR^2 >> 12; 5DA54 sqrt(MAC1 + MAC3);
        // 5D734 ratan2(d.y (full word), that root); result (angle & 0xFFF) << 12.
        // Selector 74 (0x3D0A4 -> 0x4547C): yaw toward the [0x78A28] actor, 5D734 ratan2(d.x, d.z) (full words), (angle & 0xFFF) << 12.
        if(selector==74){
            std::array<std::int32_t,3> there=executing.position_q12;
            if(target!=self.actors->caller)for(unsigned axis=0;axis<3;axis+=2){if(!read_native_book_position(self.actors->pools->snapshot(),target,std::uint16_t(axis+1),there[axis]))return false;}
            std::int32_t angle=0;
            if(!self.angles||!source_atan2(*self.angles,std::int32_t(std::uint32_t(there[0])-std::uint32_t(executing.position_q12[0])),
                std::int32_t(std::uint32_t(there[2])-std::uint32_t(executing.position_q12[2])),angle))return false;
            out=std::int32_t((std::uint32_t(angle)&0xFFFu)<<12);return true;
        }
        if(selector==158){
            std::array<std::int32_t,3> there=executing.position_q12;
            if(target!=self.actors->caller)for(unsigned axis=0;axis<3;++axis){if(!read_native_book_position(self.actors->pools->snapshot(),target,std::uint16_t(axis+1),there[axis]))return false;}
            std::int32_t d[3];for(unsigned axis=0;axis<3;++axis)d[axis]=std::int32_t(std::uint32_t(there[axis])-std::uint32_t(executing.position_q12[axis]));
            const auto sqr=[](std::int32_t v){const std::int64_t ir=std::int16_t(std::uint16_t(std::uint32_t(v)));return std::int32_t((ir*ir)>>12);};
            std::int32_t horizontal=0,angle=0;
            if(!self.roots||!self.angles||!native_sqrt_q12_word(*self.roots,std::uint32_t(sqr(d[0]))+std::uint32_t(sqr(d[2])),horizontal)||
               !source_atan2(*self.angles,d[1],horizontal,angle))return false;
            out=std::int32_t((std::uint32_t(angle)&0xFFFu)<<12);return true;
        }
        if(target==self.actors->caller){return native_actor_direction(*self.profile,selector,executing,out);}
        const auto& r=self.actors->pools->snapshot().normal;const auto at=std::size_t(target-r.base);hp1_native::gameplay::ActorState sampled;
        for(unsigned axis=0;axis<2;++axis){sampled.rotation_words[axis]=callback_read(r.bytes,at+0x24+4*axis,4);for(unsigned b=0;b<4;++b){sampled.rotation_known[4*axis+b]=r.byte_known[at+0x24+4*axis+b];}}
        return native_actor_direction(*self.profile,selector,sampled,out);
    }
    static bool read(void* p,std::int32_t selector,const hp1_native::gameplay::ActorState& actor,std::int32_t& out){
        return p&&native_actor_direction(*static_cast<QuantumDirectionField*>(p)->profile,selector,actor,out);
    }
};
struct QuantumStartup40 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    SelectedProgressImage* progress;std::uint32_t runtime,slot;
    static bool store(void* p,hp1_native::gameplay::ActorState& actor,unsigned selector,std::uint32_t value){
        if(!p)return false;
        auto& self=*static_cast<QuantumStartup40*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error))return false;
            if(std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))
                return native_store_startup40_special(selector,value,actor,*self.progress,error);
            if(std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return false;
            return native_store_startup40(*self.source,self.slot,selector,value,actor,NativeActorFramePrefixAccess::pools(*self.pools),*self.progress,error);
        }catch(...){return false;}
    }
};
struct QuantumField82 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    SelectedProgressImage* progress;std::uint32_t runtime,slot;
    static bool store(void* p,hp1_native::gameplay::ActorState& actor,std::uint32_t value){
        if(!p)return false;
        auto& self=*static_cast<QuantumField82*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return false;
            return native_store_actor82(*self.source,self.slot,value,actor,NativeActorFramePrefixAccess::pools(*self.pools),*self.progress,error);
        }catch(...){return false;}
    }
};
// r607: ASL 0xC4 (0x3960C) on the executing NORMAL static actor: +0x118 must be bound to its own allocation word
// locals+20+4*triggers (static_actor_prefix), capacity = collision_bones words; entries are arena words, count is pool +0x116.
struct QuantumCollisionC4 {
    const ActorUpdateOrderProfile* orderProfile;const WordArenaProfile* arenaProfile;const CastleHubLevelRecords* level;
    OwnedActorPoolBootstrap* pools;OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;
    static bool remove(void* p,hp1_native::gameplay::ActorState& actor,std::uint32_t key){return run(p,actor,key,0,true);}
    static bool store(void* p,hp1_native::gameplay::ActorState& actor,std::uint32_t key,std::uint32_t value){return run(p,actor,key,value,false);}
    static bool run(void* p,hp1_native::gameplay::ActorState&,std::uint32_t key,std::uint32_t value,bool remove_mode){
        if(!p)return false;
        auto& self=*static_cast<QuantumCollisionC4*>(p);std::string error;
        const auto refuse=[&](const char* label){std::cout<<"COLLISION_C4_REFUSAL stage="<<label<<" error="<<error<<" record="<<self.runtime<<"\n";return false;};
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return refuse("membership");
            // r607 item 193: a D9-born actor (runtime id past the map records) has the same 346B0 layout; its locals / trigger count /
            // collision words come from its 3E230 descriptor (low byte / low 30 bits as allocated), its storage from its birth binding.
            struct Owner{WordArenaAllocation allocation;WordArenaBuffer storage;};Owner receipt;std::uint32_t locals=0,triggers=0,capacity=0;
            if(self.runtime<self.statics->size()&&self.runtime<self.level->actors.size()){
                const auto& r=(*self.statics)[self.runtime];const auto& record=self.level->actors[self.runtime];receipt={r.allocation,r.storage};
                locals=record.locals&65535u;triggers=record.triggers&255u;capacity=record.collision_bones&0x3fffffffu;
            }else{
                const NativeDynamicActorVmBinding* birth=nullptr;
                for(const auto& b:*self.births)if(b.ready()&&b.runtime_id()==self.runtime&&b.slot()==self.slot){if(birth)return refuse("birth-ambiguous");birth=&b;}
                if(!birth||!NativeDynamicActorMembershipAccess::basic(*birth,self.pools->snapshot()))return refuse("birth");
                receipt={NativeDynamicActorMembershipAccess::allocation(*birth),NativeDynamicActorMembershipAccess::storage(*birth)};
                locals=NativeDynamicActorMembershipAccess::local_count(*birth);triggers=NativeDynamicActorMembershipAccess::trigger_count(*birth);
                capacity=NativeDynamicActorMembershipAccess::collision_capacity(*birth);
            }
            const std::uint32_t first=locals+20+4*triggers;
            auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
            if(region.stride!=364||self.slot<region.base||(self.slot-region.base)%364||std::uint64_t(self.slot-region.base)+364>region.bytes.size())return refuse("slot");
            const auto at=std::size_t(self.slot-region.base);
            if(!callback_bytes_known(region.bytes,region.byte_known,at+0x116,2)||!callback_bytes_known(region.bytes,region.byte_known,at+0x118,4))return refuse("table-fields");
            if(!capacity||callback_read(region.bytes,at+0x118,4)!=std::uint64_t(receipt.storage.raw_coordinate())+4ull*first)return refuse("table-binding");
            if(remove_mode){
                NativeCollision136Plan plan;
                if(!plan_native_collision_136(std::uint16_t(callback_read(region.bytes,at+0x116,2)),[&](std::uint32_t i,std::uint32_t& word){
                    return i<capacity&&read_word_arena_buffer(*self.arenaProfile,*self.arena,receipt.storage,first+i,word,error);},key,plan,error))return refuse("plan136");
                for(const auto& w:plan.writes)if(!store_native_trigger_counter(*self.arenaProfile,*self.pools,*self.arena,receipt.allocation,receipt.storage,first+w.first,w.second,error))return refuse("backing136");
                if(plan.removed){region.bytes[at+0x116]=std::uint8_t(plan.count);region.bytes[at+0x117]=std::uint8_t(plan.count>>8);region.byte_known[at+0x116]=region.byte_known[at+0x117]=1;}
                return true;
            }
            NativeCollisionC4Plan plan;
            if(!plan_native_collision_c4(std::uint16_t(callback_read(region.bytes,at+0x116,2)),capacity,[&](std::uint32_t i,std::uint32_t& word){
                return i<capacity&&read_word_arena_buffer(*self.arenaProfile,*self.arena,receipt.storage,first+i,word,error);},key,value,plan,error))return refuse("plan");
            if(!store_native_trigger_counter(*self.arenaProfile,*self.pools,*self.arena,receipt.allocation,receipt.storage,first+plan.index,plan.word,error))return refuse("backing");
            if(plan.appended){region.bytes[at+0x116]=std::uint8_t(plan.count);region.bytes[at+0x117]=std::uint8_t(plan.count>>8);region.byte_known[at+0x116]=region.byte_known[at+0x117]=1;}
            return true;
        }catch(...){return false;}
    }
};
// r607: ASL 0xD/0xE/0xF on the executing actor's trigger slot word (arena word locals+20+4*slot, the same binding QuantumTriggerStorage
// checks through +A8/+AE); a slot outside the actor's trigger count refuses (the source would write past the array).
// r607: the executing actor's parent (+D8) locals. Self-parent uses the executing (pending) state; another actor's typed local AND its
// arena word are written together in the same staged quantum (its later writeback finds both consistent). Writes take integers only.
struct QuantumParentLocals {
    const ActorUpdateOrderProfile* orderProfile;const WordArenaProfile* arenaProfile;
    OwnedActorPoolBootstrap* pools;OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::vector<NativeActorVmSnapshot>* states;const QuantumLocalReferences* localRefs;std::uint32_t runtime,slot;std::uint64_t sequence;
    bool parent(std::uint32_t& record)const{
        NativeActorUpdateOrder order;std::string error;
        if(!observe_native_mixed_actor_order(*orderProfile,*arenaProfile,*pools,*arena,*statics,*births,pools->snapshot().last_sequence,order,error))return false;
        const auto mine=[&](const auto& m){return m.record_index==runtime&&m.slot==slot;};
        const bool special=std::any_of(order.special.begin(),order.special.end(),mine);
        if(!special&&std::none_of(order.normal.begin(),order.normal.end(),mine))return false;
        const auto& region=special?pools->snapshot().special:pools->snapshot().normal;const auto at=std::size_t(slot-region.base);
        if(!callback_bytes_known(region.bytes,region.byte_known,at+0xd8,4)){return false;}
        const auto target=callback_read(region.bytes,at+0xd8,4);if(!target){return false;}
        for(const auto* list:{&order.normal,&order.special})for(const auto& m:*list)if(m.slot==target){record=m.record_index;return record<states->size()&&(*states)[record].known;}
        return false;
    }
    static bool read(void* p,const hp1_native::gameplay::ActorState& executing,std::uint32_t index,std::int32_t& value,hp1_native::gameplay::ValueKind& kind,std::uint32_t& script){
        if(!p){return false;}auto& self=*static_cast<QuantumParentLocals*>(p);std::uint32_t record=0;
        try{if(!self.parent(record))return false;}catch(...){return false;}
        const auto& state=record==self.runtime?executing:(*self.states)[record].state;
        if(index>=state.local_count){return false;}
        value=state.locals[index];kind=state.local_kind[index];script=state.local_script[index];return true;
    }
    static bool reference(void* p,const hp1_native::gameplay::ActorState& executing,std::uint32_t index,std::int32_t& token,std::uint32_t& origin){
        if(!p){return false;}auto& self=*static_cast<QuantumParentLocals*>(p);std::uint32_t record=0;
        try{if(!self.parent(record)||!self.localRefs)return false;}catch(...){return false;}
        auto issuer=*self.localRefs;issuer.owner=record;
        const auto& state=record==self.runtime?executing:(*self.states)[record].state;
        return QuantumLocalReferences::reference(&issuer,state,std::int32_t(index),token,origin);
    }
    // r607 item 122: wrapped subtraction on another actor's Integer local reached through a lease issued by 0x19 (its parent).
    static bool foreign_subtract(void* p,std::uint32_t owner,std::uint32_t index,std::uint32_t amount){
        if(!p){return false;}auto& self=*static_cast<QuantumParentLocals*>(p);std::uint32_t record=0;
        try{
            if(!self.parent(record)||record!=owner||owner==self.runtime)return false;
            auto copy=(*self.states)[owner].state;if(!subtract_native_local_word(copy,index,amount))return false;
            return store_other(self,owner,index,copy.locals[index]);
        }catch(...){return false;}
    }
    static bool store_other(QuantumParentLocals& self,std::uint32_t record,std::uint32_t index,std::int32_t value){
        std::string error;auto& target=(*self.states)[record];if(index>=target.state.local_count){return false;}
        WordArenaAllocation allocation;WordArenaBuffer storage;
        if(record<self.statics->size()){allocation=(*self.statics)[record].allocation;storage=(*self.statics)[record].storage;}
        else{const auto b=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==record;});
            if(b==self.births->end()){return false;}allocation=NativeDynamicActorMembershipAccess::allocation(*b);storage=NativeDynamicActorMembershipAccess::storage(*b);}
        if(!store_native_trigger_counter(*self.arenaProfile,*self.pools,*self.arena,allocation,storage,index,std::uint32_t(value),error)){return false;}
        target.state.locals[index]=value;target.state.local_kind[index]=hp1_native::gameplay::ValueKind::Integer;target.state.local_script[index]=0;target.revision=self.sequence;
        return true;
    }
    static bool write(void* p,hp1_native::gameplay::ActorState& executing,std::uint32_t index,std::int32_t value){
        if(!p){return false;}auto& self=*static_cast<QuantumParentLocals*>(p);std::uint32_t record=0;std::string error;
        try{
            if(!self.parent(record))return false;
            if(record==self.runtime){
                if(index>=executing.local_count)return false;
                executing.locals[index]=value;executing.local_kind[index]=hp1_native::gameplay::ValueKind::Integer;executing.local_script[index]=0;return true;
            }
            auto& target=(*self.states)[record];if(index>=target.state.local_count){return false;}
            WordArenaAllocation allocation;WordArenaBuffer storage;
            if(record<self.statics->size()){allocation=(*self.statics)[record].allocation;storage=(*self.statics)[record].storage;}
            else{const auto b=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==record;});
                if(b==self.births->end()){return false;}allocation=NativeDynamicActorMembershipAccess::allocation(*b);storage=NativeDynamicActorMembershipAccess::storage(*b);}
            if(!store_native_trigger_counter(*self.arenaProfile,*self.pools,*self.arena,allocation,storage,index,std::uint32_t(value),error)){return false;}
            target.state.locals[index]=value;target.state.local_kind[index]=hp1_native::gameplay::ValueKind::Integer;target.state.local_script[index]=0;target.revision=self.sequence;
            return true;
        }catch(...){return false;}
    }
};
struct QuantumTriggerSlotWord {
    const ActorUpdateOrderProfile* orderProfile;const WordArenaProfile* arenaProfile;const CastleHubLevelRecords* level;
    OwnedActorPoolBootstrap* pools;OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;
    static bool update(void* p,hp1_native::gameplay::ActorState&,std::uint32_t triggerSlot,unsigned mode){
        if(!p)return false;
        auto& self=*static_cast<QuantumTriggerSlotWord*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error))return false;
            const auto member=[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;};
            const bool special=std::any_of(order.special.begin(),order.special.end(),member);
            if(!special&&std::none_of(order.normal.begin(),order.normal.end(),member))return false;
            WordArenaAllocation allocation;WordArenaBuffer storage;std::uint32_t locals=0,count=0;
            if(self.runtime<self.statics->size()){
                const auto& b=(*self.statics)[self.runtime];allocation=b.allocation;storage=b.storage;const auto& record=self.level->actors.at(self.runtime);locals=record.locals&65535u;count=record.triggers&255u;
            }else{
                const auto b=std::find_if(self.births->begin(),self.births->end(),[&](const auto& b){return b.runtime_id()==self.runtime;});
                if(b==self.births->end())return false;
                allocation=NativeDynamicActorMembershipAccess::allocation(*b);storage=NativeDynamicActorMembershipAccess::storage(*b);locals=NativeDynamicActorMembershipAccess::local_count(*b);count=NativeDynamicActorMembershipAccess::trigger_count(*b);
            }
            const auto& region=special?self.pools->snapshot().special:self.pools->snapshot().normal;const auto at=std::size_t(self.slot-region.base);
            if(triggerSlot>=count||!callback_bytes_known(region.bytes,region.byte_known,at+0xa8,4)||!callback_bytes_known(region.bytes,region.byte_known,at+0xae,1)||
               region.bytes[at+0xae]!=count||callback_read(region.bytes,at+0xa8,4)!=std::uint64_t(storage.raw_coordinate())+4ull*(locals+20))return false;
            const auto word=locals+20+4*triggerSlot;std::uint32_t value=0;
            if(!read_word_arena_buffer(*self.arenaProfile,*self.arena,storage,word,value,error))return false;
            value=mode==0?0u:mode==1?(value|0x80000000u):(value&0x7fffffffu);
            return store_native_trigger_counter(*self.arenaProfile,*self.pools,*self.arena,allocation,storage,word,value,error);
        }catch(...){return false;}
    }
};
struct QuantumCollision14C {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;
    static bool store(void* p,std::uint32_t value){
        if(!p)return false;
        auto& self=*static_cast<QuantumCollision14C*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return false;
            return native_store_collision14c(*self.source,self.slot,value,NativeActorFramePrefixAccess::pools(*self.pools),error);
        }catch(...){return false;}
    }
};
struct QuantumHalfTripleD3 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;
    static bool store(void* p,std::uint32_t x,std::uint32_t y,std::uint32_t z){
        if(!p)return false;
        auto& self=*static_cast<QuantumHalfTripleD3*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return false;
            return native_store_actor_half_triple(*self.source,self.slot,{x,y,z},NativeActorFramePrefixAccess::pools(*self.pools),error);
        }catch(...){return false;}
    }
};
struct QuantumSharedPoseCopy {
    QuantumActorReferences* actors;NativePoseRestoreReceipt* receipt;std::uint32_t source_word;
    static bool copy(void* p,hp1_native::gameplay::ActorState& executing){
        if(!p){return false;}auto& service=*static_cast<QuantumSharedPoseCopy*>(p);
        if(!service.actors||!service.receipt||(service.source_word!=0x78a28&&service.source_word!=0x78a1c)){return false;}auto& self=*service.actors;
        try{
            NativeActorReferenceLease targetLease;std::uint32_t target=0;std::uint64_t subjectGeneration=0;
            if(!self.world||!self.pools||!self.states||self.world->pools!=self.pools||self.world->states!=self.states||!self.sequence||
               !qualify_native_actor_subject(*self.world,self.caller,subjectGeneration)||subjectGeneration!=self.pools->snapshot().generation||!read_native_shared_actor_slot(self.pools->snapshot(),service.source_word,target)||
               !target||!lease_native_actor_reference(*self.world,target,targetLease))return false;
            return native_copy_camera_pose(target,self.caller,NativeActorFramePrefixAccess::pools(*self.pools),executing,*service.receipt);
        }catch(...){return false;}
    }
};
// ASL 0xE9 (0x38504): copy pose words +0x24..+0x43 from the actor pointed to by the caller's +0xD8 (written by ASL 0x40/130).
struct QuantumParentPoseCopy {
    QuantumActorReferences* actors;NativePoseRestoreReceipt* receipt;
    static bool copy(void* p,hp1_native::gameplay::ActorState& executing){
        if(!p){return false;}auto& service=*static_cast<QuantumParentPoseCopy*>(p);
        if(!service.actors||!service.receipt){return false;}auto& self=*service.actors;
        try{
            NativeActorReferenceLease targetLease;std::uint32_t target=0;std::uint64_t subjectGeneration=0;
            if(!self.world||!self.pools||!self.states||self.world->pools!=self.pools||self.world->states!=self.states||!self.sequence||
               !qualify_native_actor_subject(*self.world,self.caller,subjectGeneration)||subjectGeneration!=self.pools->snapshot().generation)return false;
            const auto& pool=self.pools->snapshot().normal;
            if(!executing.normal_tail_present||pool.stride!=364||self.caller<pool.base||(self.caller-pool.base)%364||std::uint64_t(self.caller-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size())return false;
            const auto at=std::size_t(self.caller-pool.base)+0xd8;
            for(unsigned b=0;b<4;++b){if(pool.byte_known[at+b]!=1)return false;target|=std::uint32_t(pool.bytes[at+b])<<(8*b);}
            if(!target||!lease_native_actor_reference(*self.world,target,targetLease))return false;
            return native_copy_camera_pose(target,self.caller,NativeActorFramePrefixAccess::pools(*self.pools),executing,*service.receipt);
        }catch(...){return false;}
    }
};
struct QuantumPoseRestore70 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;const OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;NativePoseRestoreReceipt* receipt;
    static bool restore(void* p,hp1_native::gameplay::ActorState& actor){
        if(!p)return false;
        auto& self=*static_cast<QuantumPoseRestore70*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error))return false;
            const auto isNormal=std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
            const auto isSpecial=!isNormal&&std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
            if(!isNormal&&!isSpecial)return false;
            return native_restore_actor_pose(*self.source,self.slot,self.pools->snapshot(),actor,*self.receipt,error,isSpecial);
        }catch(...){return false;}
    }
};
struct QuantumPoseBackup71 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;
    static bool copy(void* p,const hp1_native::gameplay::ActorState& actor){
        if(!p)return false;
        auto& self=*static_cast<QuantumPoseBackup71*>(p);std::string error;
        try{
            NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)||
               false)return false;
            const auto isNormal=std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
            const auto isSpecial=!isNormal&&std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
            if(!isNormal&&!isSpecial)return false;
            return native_backup_actor_pose(*self.source,self.slot,actor,NativeActorFramePrefixAccess::pools(*self.pools),error,isSpecial);
        }catch(...){return false;}
    }
};
// ASL 0x1FC: the quantum stages a copy-on-write ModelTextureOverlay plus the 0x7B5B4 journal counter; both publish with the quantum.
struct QuantumTextureRemap {
    const CastleHubLevelRecords* level;const ModelTextureOverlay* published;OwnedActorPoolBootstrap* pools;
    std::optional<ModelTextureOverlay> staged;unsigned applied=0;std::string refusal;
    static bool remap(void* p,const hp1_native::gameplay::ActorState& actor,std::uint32_t startQ12,std::uint32_t target){
        if(!p){return false;}
        auto& self=*static_cast<QuantumTextureRemap*>(p);self.refusal.clear();
        try{
            // r607 item 212: +C8 NULL (no 0x54 ran; the constructor zeroes it). 0x42270 then reads the model header words +0x58/+0x54 at
            // PS1 RAM 0x58/0x54 (kernel low RAM, 0 in every captured original RAM image): face count 0 -> the loop at 0x4230C never runs and
            // 0x42534 returns. The two operands are consumed, nothing is written (no face, no 0x7B5B4 journal). T1L8M002 record 1 word 125.
            if(self.level&&self.published&&self.pools&&!actor.model_reference.present)return true;
            if(!self.level||!self.published||!self.pools||!actor.model_reference.present){self.refusal="remap lacks level/overlay/bound model";std::cout<<"TEXTURE_REMAP_REFUSAL "<<self.refusal<<"\n";return false;}
            ActorResourceReference resolved;
            if(resolve_actor_resource_reference(*self.level,ActorResourceReference::Kind::Model,actor.model_reference.dpsx_offset,resolved)!=ActorInstantiationStatus::Ok){self.refusal="remap actor model binding invalid";return false;}
            const auto& base=self.staged?*self.staged:*self.published;const auto& ps=self.pools->snapshot();
            if(!ps.known||ps.shared_words[3][0]!=0x7b5b4||ps.shared_words[3][1]!=base.journal_count){self.refusal="remap journal counter owner differs";return false;}
            ModelTextureOverlay next;std::string error;
            if(!plan_model_texture_remap(base,ps.map_identity,ps.generation,std::uint32_t(resolved.index),startQ12,target,next,error)){self.refusal=error;
                std::cout<<"TEXTURE_REMAP_REFUSAL error="<<error<<" model="<<resolved.index<<" start="<<(startQ12>>12)<<" target="<<target<<" faces="<<(resolved.index<base.face_textures.size()?base.face_textures[resolved.index].size():0)<<" base="<<base.temporary_base<<"\n";return false;} // r607 diagnostic
            auto stagedPools=*self.pools;NativeActorFramePrefixAccess::pools(stagedPools).shared_words[3][1]=next.journal_count;
            *self.pools=std::move(stagedPools);self.staged=std::move(next);++self.applied;return true;
        }catch(...){return false;}
    }
};
// ASL 0x11E: *(u8*)(actor+0x15B)=0 on the staged pool of this quantum (normal 364-byte actors only).
struct QuantumByteClear11E {
    OwnedActorPoolBootstrap* pools;std::uint32_t slot;
    static bool clear(void* p,const hp1_native::gameplay::ActorState&){
        if(!p){return false;}
        auto& self=*static_cast<QuantumByteClear11E*>(p);
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(region.stride!=364||self.slot<region.base||(self.slot-region.base)%364||std::uint64_t(self.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){return false;}
        const auto at=std::size_t(self.slot-region.base)+0x15b;
        region.bytes[at]=0;region.byte_known[at]=1;return true;
    }
    static bool set3(void* p,const hp1_native::gameplay::ActorState&,std::uint8_t b158,std::uint8_t b159,std::uint8_t b15a){
        if(!p){return false;}
        auto& self=*static_cast<QuantumByteClear11E*>(p);
        auto& region=NativeActorFramePrefixAccess::pools(*self.pools).normal;
        if(region.stride!=364||self.slot<region.base||(self.slot-region.base)%364||std::uint64_t(self.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size()){return false;}
        const auto at=std::size_t(self.slot-region.base)+0x158;
        const std::uint8_t values[4]={b158,b159,b15a,1};
        for(unsigned i=0;i<4;++i){region.bytes[at+i]=values[i];region.byte_known[at+i]=1;}
        return true;
    }
};
// ASL 0x164: stage the owner release on the quantum's particle pool copy (published with the quantum).
struct QuantumParticleRelease164 {
    OwnedParticleBoot* pool;std::uint32_t slot;unsigned released=0;std::string refusal;
    OwnedParticleTemplates* templates=nullptr; // r607 item 223: NULL+4 alias word owner (empty free list)
    static bool release(void* p,const hp1_native::gameplay::ActorState&){
        if(!p){return false;}
        auto& self=*static_cast<QuantumParticleRelease164*>(p);self.refusal.clear();
        try{
            ParticleBootSnapshot next;unsigned count=0;
            ParticleTemplateSnapshot alias;if(self.templates)alias=self.templates->snapshot();
            if(!project_native_particle_release_owner(self.pool->snapshot(),self.slot,next,count,self.refusal,self.templates?&alias:nullptr)){std::fprintf(stderr,"PARTICLE_RELEASE164 refused: %s\n",self.refusal.c_str());return false;}
            if(count){NativeParticlePointAccess::pool(*self.pool)=std::move(next);if(self.templates)NativeParticlePointAccess::templates(*self.templates)=std::move(alias);self.released+=count;}
            return true;
        }catch(...){return false;}
    }
};
// ASL 0xBE: lives-like save word 0x560 step. Mode must be the known world mode 3 and the image control word must have bit0 clear;
// otherwise the original does nothing. At zero the original requests 0x78ADC := 2 (item 103: staged here, committed with the
// quantum; 24790 / mode 8 = native-game-over.h, run by the PC session).
struct QuantumLivesStepBE {
    SelectedProgressImage* raw;const NativeActorCameraBindProfile* source;bool mode_known;std::uint32_t mode;bool image_known;std::uint32_t image_77620;
    bool game_over=false;
    static bool step(void* p){
        if(!p){return false;}
        auto& self=*static_cast<QuantumLivesStepBE*>(p);
        if(!self.mode_known||!self.image_known||!self.raw||!self.source){std::fprintf(stderr,"LIVES_BE refused: services mode_known=%d image_known=%d\n",int(self.mode_known),int(self.image_known));return false;}
        if(self.mode!=3||(self.image_77620&1u)){return true;}
        std::uint32_t value=0;
        if(!native_read_save6f(*self.source,*self.raw,0x560,value)){std::fprintf(stderr,"LIVES_BE refused: save word 0x560 unreadable\n");return false;}
        if(!value){self.game_over=true;return true;} // 0x78ADC := 2 (item 103)
        if(!self.raw->generation){return false;}
        for(unsigned j=0;j<4;++j){if(!self.raw->primary_known[0x560+j]){return false;}}
        value-=0x1000u;
        for(unsigned j=0;j<4;++j)self.raw->primary[0x560+j]=std::uint8_t(value>>(8*j));
        return true;
    }
};
struct QuantumRootField1C {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;const OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t caller;
    const NativeDistance12CProfile* roots=nullptr; // r607 item 112: 5DA54 table for selectors 75 / 76
    const SourceAngleTable* angles=nullptr; // r607 item 112: 5D734 table for selector 158
    QuantumBaseAnimation7D* base_animation=nullptr; // r607 item 125: selector 31 (0x3CB80)
    std::uint32_t shared=0x78a1c; //26 reuses3C8F0 with the distinct78A24 target.
    static bool read(void* p,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumRootField1C*>(p);
        if(selector==31){
            try{
                if(!self.base_animation)return false;
                const auto& ps=self.pools->snapshot();std::uint32_t slot=0;if(!read_native_shared_actor_slot(ps,self.shared,slot))return false;
                if(!slot)return false;
                NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error)||
                   std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;}))return false;
                return self.base_animation->total_frames_of(slot,out);
            }catch(...){return false;}
        }
        // r607 item 178: 0x1C selector 140 (table 0x76750[140] = 0x3D74C with s0 = the ROOT [0x78A1C] actor): jal 344AC (ensure the
        // animation context), then **(root+0x144) = the root's PRIMARY animation reference (raw word, 0 = none). Same reader as the
        // 0x07/140 path of the executing actor, applied to the root's runtime record and slot (T1L2M003 s13 / T1L3M003 s20 /
        // T1L6M005 s22 word 157 test it for zero).
        if(selector==140){
            try{
                if(!self.base_animation)return false;
                auto& b=*self.base_animation;
                if(!b.animation_profile||!b.animation_contexts||!b.world||!b.pools||!b.level||!b.scene)return false;
                const auto& ps=self.pools->snapshot();std::uint32_t slot=0;if(!read_native_shared_actor_slot(ps,self.shared,slot))return false;
                if(!slot)return false;
                NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error))return false;
                const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;});
                if(member==order.normal.end())return false;
                QuantumPrimaryAnimation140 reader{b.animation_profile,b.world,b.pools,b.animation_contexts,b.level,b.scene,member->record_index,slot,0,{}};
                std::uint32_t raw=0;if(!QuantumPrimaryAnimation140::read(&reader,raw))return false;
                std::memcpy(&out,&raw,4);return true;
            }catch(...){return false;}
        }
        // r607 item 112: 75 (0x3D0BC -> 0x452CC) / 76 (-> 0x453C4) = 5DA54 sqrt of the selector 77 / 78 sums (same order).
        if(selector==75||selector==76){
            std::int32_t squared=0;
            return self.roots&&read(p,selector+2,executing,squared)&&native_sqrt_q12_word(*self.roots,std::uint32_t(squared),out);
        }
        // r607 item 112: 81..83 (0x3D14C / 15C / 16C) = raw words +124 / +128 / +12C of the root actor (the C5 point), read from its pool
        // bytes exactly as the 0x07 path does for the executing actor (MiscWords).
        if(selector>=81&&selector<=83){
            try{
                const auto& ps=self.pools->snapshot();std::uint32_t slot=0;if(!read_native_shared_actor_slot(ps,self.shared,slot))return false;
                const auto& region=ps.normal;
                if(!slot||slot<region.base||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size())return false;
                NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error)||
                   std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;}))return false;
                return read_native_actor_c5_point(region.bytes,region.byte_known,std::size_t(slot-region.base),selector,out);
            }catch(...){return false;}
        }
        // r607 item 153: 47 (0x3CD18: lw v0,0xE4(s0); lw v0,0(v0)) = first word of the root actor's embedded block; only the actor's own
        // block (+E4 = slot+E8, as 0x0B selector 61), read from known pool bytes.
        if(selector==47){
            try{
                const auto& ps=self.pools->snapshot();std::uint32_t slot=0;if(!read_native_shared_actor_slot(ps,self.shared,slot))return false;
                const auto& region=ps.normal;
                if(!slot||slot<region.base||(slot-region.base)%364||std::uint64_t(slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error)||
                   std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;}))return false;
                const auto at=std::size_t(slot-region.base);std::uint32_t binding=0,word=0;
                for(unsigned b=0;b<4;++b){if(region.byte_known[at+0xe4+b]!=1||region.byte_known[at+0xe8+b]!=1)return false;binding|=std::uint32_t(region.bytes[at+0xe4+b])<<(8*b);word|=std::uint32_t(region.bytes[at+0xe8+b])<<(8*b);}
                if(binding!=slot+0xe8)return false;
                std::memcpy(&out,&word,4);return true;
            }catch(...){return false;}
        }
        // r607 item 112: 158 (0x3D9DC -> 0x454CC with a0 = root+34, a1 = executing+34): pitch from the executing actor to the root
        // actor, the same body as the 0x1E selector 158 (item 108); the root position comes from this service's own selectors 1..3.
        if(selector==158){
            std::array<std::int32_t,3> there{};
            for(unsigned axis=0;axis<3;++axis)if(!read(p,std::int32_t(axis+1),executing,there[axis]))return false;
            std::int32_t d[3];for(unsigned axis=0;axis<3;++axis)d[axis]=std::int32_t(std::uint32_t(there[axis])-std::uint32_t(executing.position_q12[axis]));
            return self.roots&&self.angles&&native_selector_pitch158(*self.roots,*self.angles,d,out);
        }
        if(!self.source->ready()||selector<0||(selector>9&&selector!=14&&selector!=29&&selector!=77&&selector!=78&&!native_target_family_selector(selector)))return false;
        if(selector==0){out=1;return true;} //3C930 does not dereference target.
        try{
            const auto& ps=self.pools->snapshot();std::uint32_t slot=0;if(!read_native_shared_actor_slot(ps,self.shared,slot))return false;
            
            // r607 item 207: the original 0x1C/0x6A/0x6B readers (3C8F0 with s0 = [0x78A1C], 3A3AC/3A258 4547C(root+0x34)) never test the root
            // for NULL: with no root they load the words at PS1 RAM 0x34/0x38/0x3C (kernel low RAM), which are 0 in every captured original RAM
            // image (save10 / fps-hall / passive-voice / widescreen dumps, 0x30..0x4F all zero). T1L3M002 record 30 (script 11 word 407) turns
            // toward the root on the same frame record 41 (script 15 word 3157) first publishes it (B4), but earlier in the update order.
            if(!slot){if(self.shared==0x78a1c&&selector>=1&&selector<=3){out=0;return true;}std::cout<<"ROOT1C_REFUSAL root=0 selector="<<selector<<"\n";return false;}
            NativeActorUpdateOrder order;std::string error;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;})){std::cout<<"ROOT1C_REFUSAL root="<<slot<<" not-normal selector="<<selector<<" special="<<std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.slot==slot;})<<"\n";return false;}
            if((selector==77||selector==78)&&std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==self.caller;})&&
               std::none_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.slot==self.caller;}))return false; // r607 item 194
            if(!native_read_root_field(*self.source,ps,self.caller,selector,executing,out,self.shared)){std::cout<<"ROOT1C_REFUSAL root="<<slot<<" field selector="<<selector<<"\n";return false;}return true;
        }catch(...){return false;}
    }
};
struct QuantumPlayerField20 {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;const OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t caller;
    const NativeDistance12CProfile* roots=nullptr;const SourceAngleTable* angles=nullptr; // r607 item 112: selectors 74 / 75
    static bool read(void* p,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out){
        if(!p)return false;
        auto& self=*static_cast<QuantumPlayerField20*>(p);
        // r607 item 112: 74 (0x3D0A4 -> 0x4547C) yaw and 75 (0x3D0BC -> 0x452CC) 3D distance from the executing actor to the
        // [0x78A30] actor: d = target+34/38/3C - executing; 74 = (5D734 ratan2(d.x, d.z) & 0xFFF) << 12; 75 = 5DA54 sqrt of the
        // sum of (d >> 6)^2 (5FD58), the selector 77 sum. The target position comes from this service's own selectors 1..3.
        // r607 item 119: 147..149 (0x3D850.. on [0x78A30]) = target +0x24 / +0x28 / +0x2C: (v & 0xFFFFFF) - ((v & 0x800000) << 1), i.e.
        // this service's selectors 4..6 (24-bit masked) sign-extended.
        if(selector>=147&&selector<=149){if(!read(p,selector-143,executing,out))return false;if(out&0x800000)out-=0x1000000;return true;}
        if(selector==74||selector==75||selector==158){
            std::array<std::int32_t,3> there{};
            for(unsigned axis=0;axis<3;++axis)if(!read(p,std::int32_t(axis+1),executing,there[axis]))return false;
            if(selector==158){ // r607 item 112: 0x3D9DC -> 0x454CC pitch to the [0x78A30] actor (same body as 0x1E / 0x1C 158)
                std::int32_t d[3];for(unsigned axis=0;axis<3;++axis)d[axis]=std::int32_t(std::uint32_t(there[axis])-std::uint32_t(executing.position_q12[axis]));
                return self.roots&&self.angles&&native_selector_pitch158(*self.roots,*self.angles,d,out);
            }
            if(selector==74){
                std::int32_t angle=0;
                if(!self.angles||!source_atan2(*self.angles,std::int32_t(std::uint32_t(there[0])-std::uint32_t(executing.position_q12[0])),
                    std::int32_t(std::uint32_t(there[2])-std::uint32_t(executing.position_q12[2])),angle))return false;
                out=std::int32_t((std::uint32_t(angle)&0xFFFu)<<12);return true;
            }
            const auto squared=hp1_native::gameplay::squared_distance_q12(there,executing.position_q12);
            return self.roots&&native_sqrt_q12_word(*self.roots,std::uint32_t(squared),out);
        }
        if(!self.source->ready()||selector<0||(selector>9&&selector!=14))return false;
        if(selector==0){out=1;return true;} //3C930 does not dereference target.
        try{
            const auto& ps=self.pools->snapshot();if(ps.shared_words[9][0]!=0x78a30)return false;
            const auto slot=ps.shared_words[9][1];if(!slot)return false;
            NativeActorUpdateOrder order;std::string error;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,ps.last_sequence,order,error)||
               std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==slot;}))return false;
            return native_read_player_field(*self.source,ps,self.caller,selector,executing,out);
        }catch(...){return false;}
    }
};
struct QuantumMutationClock {
    const OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;std::uint64_t publication;
    bool next(std::uint64_t& out)const{
        const auto last=std::max({pools->snapshot().last_sequence,arena->snapshot().last_sequence,publication-1});
        if(last==UINT64_MAX){return false;}out=last+1;return true;
    }
};
struct QuantumListEC {
    const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
    const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
    const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
    std::uint32_t runtime,slot;std::uint64_t sequence;unsigned anchor_index=4;bool insert_before=false;
    const QuantumMutationClock* clock=nullptr;
    bool move_to_tail=false; // ASL 0x1E7: no anchor, append the executing actor to the normal list tail
    bool move_to_head=false; // r607: ASL 0x181: no anchor, move the executing actor to the normal list head
    static hp1_native::gameplay::ActorListApplyOutcome apply(void* p,hp1_native::gameplay::ActorState&){
        using O=hp1_native::gameplay::ActorListApplyOutcome;
        if(!p)return O::Refused;
        auto& self=*static_cast<QuantumListEC*>(p);std::uint64_t mutationSequence=self.sequence;if(self.clock&&!self.clock->next(mutationSequence))return O::Refused;std::string error;
        try{
            const auto& old=self.pools->snapshot();
            if(!self.source->ready()||(!self.move_to_tail&&!self.move_to_head&&((self.anchor_index!=4&&self.anchor_index!=6)||old.shared_words[self.anchor_index][0]!=(self.anchor_index==4?0x78a1cu:0x78a28u)))||mutationSequence<=old.last_sequence)return O::Refused;
            NativeActorUpdateOrder before;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,*self.statics,*self.births,old.last_sequence,before,error)||
               std::none_of(before.normal.begin(),before.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;}))return O::Refused;
            const auto anchor=(self.move_to_tail||self.move_to_head)?1u:old.shared_words[self.anchor_index][1];if(!anchor)return O::Retry;
            auto staged=*self.pools;
            if(self.move_to_head){
                if(!native_actor_move_to_head(*self.source,self.slot,mutationSequence,NativeActorFramePrefixAccess::pools(staged),error))return O::Refused;
            }else if(self.move_to_tail){
                if(!native_actor_move_to_tail(*self.source,self.slot,mutationSequence,NativeActorFramePrefixAccess::pools(staged),error))return O::Refused;
            }else{
                const auto insert=self.insert_before?native_actor_insert_before:native_actor_insert_after;
                if(!insert(*self.source,self.slot,anchor,mutationSequence,NativeActorFramePrefixAccess::pools(staged),error)){{const auto where=[&](const std::vector<NativeActorUpdateMember>& v){for(const auto& m:v)if(m.slot==anchor)return int(m.record_index);return -1;};
                std::cout<<"LIST_MOVE_REFUSAL anchor_normal="<<where(before.normal)<<" anchor_hosted="<<where(before.hosted)<<" anchor_special="<<where(before.special)<<" hosted="<<before.hosted.size()<<" ";}
                std::cout<<"LIST_MOVE_REFUSAL before="<<self.insert_before<<" anchor="<<anchor<<" slot="<<self.slot<<" why="<<error<<"\n";return O::Refused;}
            }
            NativeActorUpdateOrder after;
            if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,staged,*self.arena,*self.statics,*self.births,mutationSequence,after,error))return O::Refused;
            // This leaf allocates nothing. The enclosing typed writeback publishes
            // the single public quantum revision; do not consume that revision twice.
            NativeActorFramePrefixAccess::pools(staged).last_sequence=old.last_sequence;
            *self.pools=std::move(staged);return O::Applied;
        }catch(...){return O::Refused;}
    }
};
struct QuantumPlayerC7 {
    const NativeActorCameraBindProfile* profile;OwnedActorPoolBootstrap* pools;NativeActorCameraBindReceipt* receipt;
    std::uint32_t runtime,slot;std::uint64_t generation,sequence;
    const QuantumMutationClock* clock=nullptr;
    static bool bind(void* p,hp1_native::gameplay::ActorState& actor){
        if(!p)return false;
        auto& self=*static_cast<QuantumPlayerC7*>(p);std::uint64_t mutationSequence=self.sequence;if(self.clock&&!self.clock->next(mutationSequence))return false;std::string error;
        return apply_native_actor_player_bind(*self.profile,self.runtime,self.slot,self.generation,mutationSequence,*self.pools,actor,*self.receipt,error);
    }
};
struct QuantumRootB4 {
    const NativeActorCameraBindProfile* profile;OwnedActorPoolBootstrap* pools;NativeActorCameraBindReceipt* receipt;
    std::uint32_t runtime,slot;std::uint64_t generation,sequence;hp1_native::gameplay::ActorListService* rootService;
    const QuantumMutationClock* clock=nullptr;
    static bool bind(void* p,hp1_native::gameplay::ActorState& actor){
        if(!p)return false;
        auto& self=*static_cast<QuantumRootB4*>(p);std::uint64_t mutationSequence=self.sequence;if(self.clock&&!self.clock->next(mutationSequence))return false;std::string error;
        if(!apply_native_actor_root_bind(*self.profile,self.runtime,self.slot,self.generation,mutationSequence,*self.pools,actor,*self.receipt,error))return false;
        self.rootService->ready=false;return true; // EC/ED cannot keep pre-B4 NULL admission.
    }
};
struct QuantumCameraC6 {
    const NativeActorCameraBindProfile* profile;OwnedActorPoolBootstrap* pools;NativeActorCameraBindReceipt* receipt;
    std::uint32_t runtime,slot;std::uint64_t generation,sequence;hp1_native::gameplay::ActorListService* anchor171;
    const QuantumMutationClock* clock=nullptr;
    static bool bind(void* p,hp1_native::gameplay::ActorState& actor){
        if(!p)return false;
        auto& self=*static_cast<QuantumCameraC6*>(p);std::uint64_t mutationSequence=self.sequence;if(self.clock&&!self.clock->next(mutationSequence))return false;std::string error;
        if(!apply_native_actor_camera_bind(*self.profile,self.runtime,self.slot,self.generation,mutationSequence,*self.pools,actor,*self.receipt,error))return false;
        // Source171 must not retain the earlier reset-NULL observation after C6.
        self.anchor171->ready=false;return true;
    }
};
struct QuantumOwnedD9 {
    std::function<bool(const hp1_native::gameplay::ActorState&,const ActorD9Descriptor&,std::uint32_t&)> apply;
    bool failed=false;unsigned completed=0,dropped=0;std::string refusal;
    static bool spawn(void* p,const hp1_native::gameplay::ActorState& actor,const ActorD9Descriptor& d,std::uint32_t& id){
        if(!p)return false;
        auto& q=*static_cast<QuantumOwnedD9*>(p);
        try{const bool ok=q.apply(actor,d,id);if(ok&&id!=UINT32_MAX)++q.completed;else if(ok)++q.dropped;else q.failed=true;return ok;}
        catch(const std::exception& ex){q.failed=true;q.refusal=ex.what();return false;}
        catch(...){q.failed=true;q.refusal="D9 owned callback exception";return false;}
    }
};
struct QuantumProcessBudget {
    const ProcessFrameBudgetProfile* profile;
    OwnedProcessFrameBudget* owner;
    static bool set_effect_words_c2(void* p,std::uint32_t first,std::uint32_t second){
        auto& q=*static_cast<QuantumProcessBudget*>(p);const auto& s=q.owner->snapshot();
        if(s.last_sequence==UINT64_MAX)return false;
        std::string error;
        return hp1native::set_process_effect_words_c2(*q.profile,{true,0x3977c,s.process_id,s.last_sequence+1},first,second,*q.owner,error);
    }
    static bool timer_c3(void* p,std::uint32_t value){
        auto& q=*static_cast<QuantumProcessBudget*>(p);const auto& s=q.owner->snapshot();
        if(s.last_sequence==UINT64_MAX)return false;
        std::string error;
        return hp1native::set_process_timer_c3(*q.profile,{true,0x39740,s.process_id,s.last_sequence+1},value,*q.owner,error);
    }
    static bool increment(void* p){
        auto& q=*static_cast<QuantumProcessBudget*>(p);const auto& s=q.owner->snapshot();
        if(s.last_sequence==UINT64_MAX)return false;
        std::string error;
        return increment_process_script_budget(*q.profile,{true,0x4255c,s.process_id,s.last_sequence+1},*q.owner,error);
    }
};
}
bool NativeColdSceneContext::run_actor_quantum(std::uint32_t index,std::size_t budget,std::uint64_t sequence,
    NativeActorQuantum& out,std::string& error){
    return run_actor_quantum_impl(index,budget,sequence,nullptr,nullptr,out,error);
}
bool NativeColdSceneContext::run_actor_quantum(std::uint32_t index,std::size_t budget,std::uint64_t sequence,
    const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,NativeActorQuantum& out,std::string& error){
    return run_actor_quantum_impl(index,budget,sequence,&profile,&process,out,error);
}
bool NativeColdSceneContext::continue_owned_frame_asl(const std::filesystem::path& gam,std::size_t budget,std::uint64_t sequence,
    const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,NativeActorQuantum& out,std::string& error,NativeSourceViewState* sourceView){
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x36f78||!impl_->frame_prefix.captured_next_known||
       impl_->frame_prefix.current_record>=impl_->actor_vm.size()){error="Frame ASL resume requires confirmed in-progress handler return";return false;}
    const auto index=impl_->frame_prefix.current_record;const auto& current=impl_->actor_vm[index];
    if(current.slot!=impl_->frame_prefix.current_actor||current.state.wait||(current.state.flags&0x12)){
        error="Frame ASL resume predicate/wait requires separate return path";return false;
    }
    return run_actor_quantum_impl(index,budget,sequence,&profile,&process,out,error,&gam,sourceView);
}
bool NativeColdSceneContext::execute_owned_d9_command(std::uint32_t index,std::uint64_t sequence,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||index>=impl_->actor_vm.size()||index>=impl_->static_receipts.size()||
       sequence<impl_->sequence()||sequence>UINT64_MAX-3){error="D9 command requires current static caller and fresh sequence range";return false;}
    const auto before=impl_->actor_vm[index];const auto& state=before.state;
    if(!before.known||!state.stack_size||state.wait||(state.flags&0x10)||(state.stack_kind[state.stack_size-1]!=hp1_native::gameplay::ValueKind::Integer&&state.stack_kind[state.stack_size-1]!=hp1_native::gameplay::ValueKind::SceneReference)){
        error="D9 current caller entry/dispatch state unavailable";return false;
    }
    if(state.stack_kind[state.stack_size-1]==hp1_native::gameplay::ValueKind::SceneReference){
        hp1_native::gameplay::SceneReferenceDomain domain{impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};std::uint32_t raw=0;
        if(!domain.encode(state.stack[state.stack_size-1],state.stack_script[state.stack_size-1],raw)){error="D9 scene reference owner differs";return false;}}
    ActorD9Descriptor descriptor;
    if(decode_actor_d9(impl_->actor_source,before.entry.script_index,unsigned(state.cursor),std::uint32_t(state.stack[state.stack_size-1]),descriptor)!=ActorInstantiationStatus::Ok||
       state.stack_size<1+descriptor.parameter_count){error="D9 current source descriptor/parameters invalid";return false;}
    for(unsigned i=0;i<descriptor.parameter_count;++i)if(state.stack_kind[state.stack_size-2-i]!=hp1_native::gameplay::ValueKind::Integer){
        error="D9 parameter is not source integer";return false;
    }
    NativeActorUpdateOrder currentOrder;
    if(!snapshot_actor_update_order(currentOrder,error)||std::none_of(currentOrder.normal.begin(),currentOrder.normal.end(),[&](const auto& m){return m.slot==before.slot&&m.record_index==index;})){
        error="D9 caller lacks current normal membership";return false;
    }
    try{
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;auto states=impl_->actor_vm;auto births=impl_->dynamic_bindings;auto frame=impl_->frame_prefix;
        NativeReferenceResolver resolver{{&impl_->templates,&impl_->template_references,before.generation},{&impl_->actor_vm_profile,&arena,&impl_->arena_references,before.generation},{&impl_->global_references,before.generation}};resolver.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
        NativeLocalReferenceWorld localEncodingWorld{&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_pools,&arena,&impl_->static_receipts,&impl_->dynamic_bindings,&impl_->actor_vm};
        NativeLocalReferenceResolver localEncoding{&localEncodingWorld,&impl_->local_reference_bank};
    resolver.local_user=&localEncoding;resolver.local_encoder=&NativeLocalReferenceResolver::encode;
    NativeActorReferenceResolver actorEncoding{&localEncodingWorld,&impl_->actor_reference_bank,&impl_->scene.snapshot(),&impl_->actor_source};resolver.actor_user=&actorEncoding;resolver.actor_encoder=&NativeActorReferenceResolver::encode_historical;resolver.actor_field_encoder=&NativeActorReferenceResolver::encode_field;resolver.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;resolver.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
        auto prelude=state;prelude.cursor+=6;--prelude.stack_size;NativeActorVmSnapshot parent;
        if(!commit_native_actor_vm(impl_->actor_vm_profile,impl_->actor_source,impl_->scene.snapshot().base,impl_->static_receipts[index],before,prelude,
            NativeActorVmWritebackCall{sequence,&resolver,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word},pools,arena,parent,error))return false;
        NativeD9PrefixReceipt birth;
        if(!execute_native_d9_prefix(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],impl_->scene.snapshot().base,sequence+1,pools,arena,birth,error)||
           !continue_native_d9_storage(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],sequence+2,pools,arena,birth,error)||
           !finish_native_d9_constructor(impl_->static_profile,sequence+3,pools,arena,birth,error))return false;
        parent.state.stack_size-=descriptor.parameter_count;parent.revision=sequence;states[index]=std::move(parent);
        NativeDynamicActorVmBinding binding;NativeActorVmSnapshot child;
        const auto id=unsigned(states.size());
        if(!bind_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,impl_->scene.snapshot().base,id,birth,descriptor,pools,arena,binding,child,error,sequence))return false;
        for(const auto& b:births)if(b.runtime_id()==id||b.slot()==birth.slot){error="D9 duplicate runtime identity/slot";return false;}
        child.revision=sequence;
        births.push_back(binding);states.push_back(std::move(child));
        // Constructor phases used unpublished source-order stamps. Publish ONE
        // world revision; immutable allocation epoch/ledger are never rewritten.
        NativeActorFramePrefixAccess::pools(pools).last_sequence=sequence;
        WordArenaQuantumAccess::revision(arena,sequence);
        NativeActorUpdateOrder admitted;
        if(!observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,pools,arena,impl_->static_receipts,births,
            pools.snapshot().last_sequence,admitted,error))return false;
        // Source7B590 belongs to the in-progress actor pass, not a second list owner.
        if(frame.active){
            frame.current_actor=before.slot;frame.current_record=index;frame.captured_next_known=true;
            frame.captured_next_7b590=birth.new_cursor_7b590;frame.next_source_pc=0x36f78;frame.sequence=sequence;
        }
        impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);impl_->actor_vm=std::move(states);
        impl_->dynamic_bindings=std::move(births);impl_->frame_prefix=frame;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::plan_dynamic_actor_vm(const ActorD9Descriptor& descriptor,std::uint32_t index,std::uint64_t sequence,
    NativeDynamicActorVmBinding& out,NativeActorVmSnapshot& vm,std::string& error)const{
    if(!impl_||index>=impl_->static_receipts.size()){error="Dynamic VM caller missing";return false;}
    try{
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;NativeD9PrefixReceipt birth;
        if(!execute_native_d9_prefix(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],impl_->scene.snapshot().base,sequence,pools,arena,birth,error)||
           !continue_native_d9_storage(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],sequence+1,pools,arena,birth,error)||
           !finish_native_d9_constructor(impl_->static_profile,sequence+2,pools,arena,birth,error))return false;
        NativeDynamicActorVmBinding binding;NativeActorVmSnapshot initial;
        if(!bind_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,impl_->scene.snapshot().base,
            unsigned(impl_->actor_vm.size()),birth,descriptor,pools,arena,binding,initial,error))return false;
        NativeDynamicActorVmBinding refusedBinding;NativeActorVmSnapshot sentinel;sentinel.slot=777;
        if(snapshot_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,impl_->actor_pools,impl_->actor_arena,sentinel,error)||sentinel.slot!=777){
            error="Dynamic VM uncommitted allocation unexpectedly admitted by original owner";return false;
        }
        auto incompleteBirth=birth;incompleteBirth.returned=false;
        if(bind_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,impl_->scene.snapshot().base,unsigned(impl_->actor_vm.size()),incompleteBirth,descriptor,pools,arena,refusedBinding,sentinel,error)||refusedBinding.ready()||sentinel.slot!=777){
            error="Dynamic VM incomplete birth did not refuse atomically";return false;
        }
        // Explicit data-writeback fixture; not a claim of newborn ASL execution.
        const auto initialCopy=initial;auto after=initial.state;after.locals[0]=-37;after.flags|=2;after.flags_a0|=0x80;
        after.stack_size=1;after.stack[0]=17;after.stack_kind[0]=hp1_native::gameplay::ValueKind::Integer;
        NativeActorVmSnapshot committed;const NativeActorVmWritebackCall write{sequence+3,nullptr,nullptr,nullptr,nullptr};
        if(!commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,initial,after,write,pools,arena,committed,error))return false;
        std::uint32_t value=0;
        if(committed.revision!=sequence+3||committed.record_index!=binding.runtime_id()||committed.state.locals[0]!=-37||committed.state.stack_size!=1||
           !read_word_arena_buffer(impl_->actor_vm_profile,arena,birth.storage,0,value,error)||value!=std::uint32_t(-37)||
           !read_word_arena_buffer(impl_->actor_vm_profile,arena,birth.storage,15,value,error)||value!=17){error="Dynamic VM writeback fixture raw/typed differs";return false;}
        const auto committedPool=pools.snapshot().normal.bytes;const auto committedArena=arena.snapshot().bytes;
        NativeActorVmSnapshot kept;kept.slot=777;
        if(commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,initialCopy,after,
            NativeActorVmWritebackCall{sequence+4,nullptr,nullptr,nullptr,nullptr},pools,arena,kept,error)||
           kept.slot!=777||pools.snapshot().normal.bytes!=committedPool||arena.snapshot().bytes!=committedArena){error="Dynamic VM stale preimage refusal not atomic";return false;}
        auto invalid=committed.state;invalid.stack_size=21;
        if(commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,committed,invalid,
            NativeActorVmWritebackCall{sequence+4,nullptr,nullptr,nullptr,nullptr},pools,arena,kept,error)||
           kept.slot!=777||pools.snapshot().normal.bytes!=committedPool||arena.snapshot().bytes!=committedArena){error="Dynamic VM stack bounds refusal not atomic";return false;}
        auto foreign=committed;foreign.record_index++;
        if(commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,foreign,committed.state,
            NativeActorVmWritebackCall{sequence+4,nullptr,nullptr,nullptr,nullptr},pools,arena,kept,error)||
           kept.slot!=777||pools.snapshot().normal.bytes!=committedPool||arena.snapshot().bytes!=committedArena){error="Dynamic VM foreign runtime identity refusal not atomic";return false;}
        NativeActorVmSnapshot restored;
        if(!commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,committed,initialCopy.state,
            NativeActorVmWritebackCall{sequence+4,nullptr,nullptr,nullptr,nullptr},pools,arena,restored,error))return false;
        const std::vector<NativeDynamicActorVmBinding> births{binding};NativeActorUpdateOrder mixed;
        if(!observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,pools,arena,impl_->static_receipts,births,
            pools.snapshot().last_sequence,mixed,error)||mixed.normal.size()!=43||!mixed.special.empty()||
            mixed.normal[0].record_index!=0||mixed.normal[1].record_index!=1||mixed.normal[2].record_index!=42||mixed.normal[3].record_index!=2){
            error="Dynamic membership did not preserve source insert-after-parent order";return false;
        }
        NativeActorUpdateOrder keptOrder;keptOrder.world_revision=777;
        if(observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,pools,arena,impl_->static_receipts,{},
            pools.snapshot().last_sequence,keptOrder,error)||keptOrder.world_revision!=777){error="Unregistered dynamic actor admitted";return false;}
        if(observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,pools,arena,impl_->static_receipts,{binding,binding},
            pools.snapshot().last_sequence,keptOrder,error)||keptOrder.world_revision!=777){error="Duplicate dynamic identity admitted";return false;}
        if(observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,pools,impl_->actor_arena,impl_->static_receipts,births,
            pools.snapshot().last_sequence,keptOrder,error)||keptOrder.world_revision!=777){error="Uncommitted dynamic allocation admitted";return false;}
        auto broken=pools;auto& brokenPool=NativeActorFramePrefixAccess::pools(broken);
        const auto childAt=std::size_t(binding.slot()-brokenPool.normal.base);
        for(unsigned b=0;b<4;++b)brokenPool.normal.bytes[childAt+0xc+b]=std::uint8_t(binding.slot()>>(8*b));
        if(observe_native_mixed_actor_order(impl_->actor_order_profile,impl_->actor_vm_profile,broken,arena,impl_->static_receipts,births,
            broken.snapshot().last_sequence,keptOrder,error)||keptOrder.world_revision!=777){error="Dynamic link cycle admitted";return false;}
        // Isolated alternate canonical owner for API integration; never the live world.
        NativeColdSceneContext fixture;fixture.impl_=std::make_unique<Impl>();
        fixture.impl_->particle_boot=impl_->particle_boot;
        fixture.impl_->particle_boot_profile=impl_->particle_boot_profile;
        fixture.impl_->particle_heap_profile=impl_->particle_heap_profile;
        fixture.impl_->animation_source_admission.reset();fixture.impl_->actor_source=impl_->actor_source;
        fixture.impl_->source_gam=impl_->source_gam;
        fixture.impl_->animation_context_profile=impl_->animation_context_profile;fixture.impl_->animation_contexts=impl_->animation_contexts;
        fixture.impl_->actor_pose_tables=impl_->actor_pose_tables;fixture.impl_->actor_pose_tables_known=impl_->actor_pose_tables_known;
        fixture.impl_->actor_return=impl_->actor_return;
        fixture.impl_->static_receipts=impl_->static_receipts;
        fixture.impl_->actor_vm_profile=impl_->actor_vm_profile;
        fixture.impl_->actor_order_profile=impl_->actor_order_profile;
        fixture.impl_->camera_c6_profile=impl_->camera_c6_profile;fixture.impl_->direction_profile=impl_->direction_profile;fixture.impl_->distance12c_profile=impl_->distance12c_profile;fixture.impl_->angle138_table=impl_->angle138_table;fixture.impl_->slope_profile=impl_->slope_profile;fixture.impl_->contact_slope=impl_->contact_slope;fixture.impl_->world_text=impl_->world_text;fixture.impl_->floor_profile=impl_->floor_profile;fixture.impl_->local_reference_bank=impl_->local_reference_bank;
        fixture.impl_->progress_backup_profile=impl_->progress_backup_profile;
        fixture.impl_->save_control_profile=impl_->save_control_profile;
        fixture.impl_->scene_shared_profile=impl_->scene_shared_profile;
        fixture.impl_->template_profile=impl_->template_profile;
        fixture.impl_->templates=impl_->templates;
        fixture.impl_->template_references=impl_->template_references;
        fixture.impl_->arena_references=impl_->arena_references;
        fixture.impl_->global_references=impl_->global_references;
        fixture.impl_->actor_globals=impl_->actor_globals;
        fixture.impl_->actor_level_context=impl_->actor_level_context;
        fixture.impl_->gameplay_progress_known=impl_->gameplay_progress_known;
        fixture.impl_->typed_save=impl_->typed_save;
        fixture.impl_->gameplay_progress=impl_->gameplay_progress;
        fixture.impl_->gameplay_allocation=impl_->gameplay_allocation;
        fixture.impl_->progression=impl_->progression;
        fixture.impl_->progress=impl_->progress;
        fixture.impl_->scene=impl_->scene;fixture.impl_->scene_reference_owner=impl_->scene_reference_owner;
        fixture.impl_->scene_shared=impl_->scene_shared;fixture.impl_->map_piece_data=impl_->map_piece_data;fixture.impl_->map_pieces=impl_->map_pieces;
        fixture.impl_->actor_bootstrap_globals=impl_->actor_bootstrap_globals;
        fixture.impl_->actor_pools=pools;fixture.impl_->actor_arena=arena;fixture.impl_->actor_vm=impl_->actor_vm;
        auto child=initialCopy;child.revision=sequence+4;
        fixture.impl_->actor_vm.push_back(child);fixture.impl_->dynamic_bindings.push_back(binding);
        NativeActorVmSnapshot ownerBefore;
        if(!fixture.snapshot_actor_vm(impl_->source_gam,binding.runtime_id(),ownerBefore,error)||ownerBefore.slot!=binding.slot())return false;
        {
            auto restoredPools=fixture.impl_->actor_pools;auto restoredArena=fixture.impl_->actor_arena;
            auto& raw=NativeActorFramePrefixAccess::pools(restoredPools);const auto at=std::size_t(ownerBefore.slot-raw.normal.base);
            raw.normal.bytes[at+0x87]=0x7b;raw.normal.byte_known[at+0x87]=0;
            auto restored=ownerBefore.state;NativePoseRestoreReceipt proof;
            if(!native_restore_actor_pose(impl_->camera_c6_profile,ownerBefore.slot,raw,restored,proof,error))return false;
            const auto originalBytes=raw.normal.bytes,originalKnown=raw.normal.byte_known,originalArena=restoredArena.snapshot().bytes;
            NativeActorVmSnapshot receiptSentinel;receiptSentinel.slot=999;
            NativeActorVmWritebackCall restoredCall{sequence+5,nullptr,nullptr,nullptr,nullptr};
            if(commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,ownerBefore,restored,restoredCall,restoredPools,restoredArena,receiptSentinel,error)||receiptSentinel.slot!=999||restoredPools.snapshot().normal.bytes!=originalBytes||restoredPools.snapshot().normal.byte_known!=originalKnown||restoredArena.snapshot().bytes!=originalArena){error="Unproven restore knowledge loss was published";return false;}
            restoredCall.restore_user=&proof;restoredCall.rotation_restore=&NativePoseRestoreReceipt::allow;
            if(!commit_native_dynamic_actor_vm(impl_->actor_vm_profile,impl_->actor_source,binding,ownerBefore,restored,restoredCall,restoredPools,restoredArena,receiptSentinel,error)||restoredPools.snapshot().normal.bytes[at+0x27]!=0x7b||restoredPools.snapshot().normal.byte_known[at+0x27]!=0){error="Proven source70 unknown angular copy was rejected";return false;}
        }
        auto ownerAfter=ownerBefore.state;ownerAfter.locals[0]=-73;ownerAfter.rotation_words[0]^=0x1000u;
        for(unsigned b=0;b<4;++b)ownerAfter.rotation_known[b]=1;
        NativeActorVmSnapshot ownerCommit;
        {
            auto invalid=ownerBefore.state;bool changed=false;
            for(unsigned b=0;b<12;++b)if(invalid.rotation_known[b]){invalid.rotation_known[b]=0;changed=true;break;}
            if(!changed){invalid.rotation_words[0]^=1u;}
            const auto poolBefore=fixture.actor_pools()->normal.bytes,knownBefore=fixture.actor_pools()->normal.byte_known,arenaBefore=fixture.actor_arena()->bytes;
            NativeActorVmSnapshot sentinel;sentinel.slot=987;
            if(fixture.commit_actor_vm(ownerBefore,invalid,sequence+5,sentinel,error)||sentinel.slot!=987||fixture.actor_pools()->normal.bytes!=poolBefore||fixture.actor_pools()->normal.byte_known!=knownBefore||fixture.actor_arena()->bytes!=arenaBefore){error="Invalid angular knowledge writeback not refused atomically";return false;}
        }
        const auto matrixBytesBefore=fixture.actor_pools()->normal.bytes,matrixKnownBefore=fixture.actor_pools()->normal.byte_known;
        if(!fixture.commit_actor_vm(ownerBefore,ownerAfter,sequence+5,ownerCommit,error)||ownerCommit.revision!=sequence+5)return false;
        const auto rotationAt=std::size_t(ownerBefore.slot-fixture.actor_pools()->normal.base);
        for(unsigned b=0;b<4;++b)if(fixture.actor_pools()->normal.bytes[rotationAt+0x24+b]!=std::uint8_t(ownerAfter.rotation_words[0]>>(8*b))||fixture.actor_pools()->normal.byte_known[rotationAt+0x24+b]!=1){error="Changed angle did not publish full32 known word";return false;}
        for(unsigned b=0;b<20;++b)if(fixture.actor_pools()->normal.byte_known[rotationAt+0x64+b]){error="Changed angle left derived rotation known";return false;}
        for(unsigned b=0;b<12;++b)if(fixture.actor_pools()->normal.bytes[rotationAt+0x78+b]!=matrixBytesBefore[rotationAt+0x78+b]||fixture.actor_pools()->normal.byte_known[rotationAt+0x78+b]!=matrixKnownBefore[rotationAt+0x78+b]){error="Angle-only write changed independent cached translation";return false;}
        NativeActorVmSnapshot reread;
        if(!fixture.snapshot_actor_vm(impl_->source_gam,binding.runtime_id(),reread,error)||reread.state.locals[0]!=-73||reread.revision!=sequence+5){
            error="Dynamic context cache and storage commit differ";return false;
        }
        const auto ownerPoolBytes=fixture.actor_pools()->normal.bytes;const auto ownerArenaBytes=fixture.actor_arena()->bytes;
        NativeActorVmSnapshot ownerSentinel;ownerSentinel.slot=777;
        if(fixture.commit_actor_vm(ownerBefore,ownerAfter,sequence+6,ownerSentinel,error)||ownerSentinel.slot!=777||
           fixture.actor_pools()->normal.bytes!=ownerPoolBytes||fixture.actor_arena()->bytes!=ownerArenaBytes){error="Dynamic context stale revision not atomic";return false;}
        NativeActorUpdateOrder ownerOrder;
        if(!fixture.snapshot_actor_update_order(ownerOrder,error)||ownerOrder.normal.size()!=43||ownerOrder.normal[2].record_index!=42){
            error="Dynamic context registered membership differs";return false;
        }
        NativeActorVmSnapshot restoredOwner;
        auto restoredState=ownerBefore.state;restoredState.rotation_known=ownerCommit.state.rotation_known;
        if(!fixture.commit_actor_vm(ownerCommit,restoredState,sequence+6,restoredOwner,error))return false;
        NativeActorQuantum childQuantum;
        if(!fixture.run_actor_quantum(binding.runtime_id(),64,sequence+7,childQuantum,error)){error="Dynamic child quantum adapter failure: "+error;return false;}
        NativeActorVmSnapshot childAfter;
        if(!fixture.snapshot_actor_vm(impl_->source_gam,binding.runtime_id(),childAfter,error)||childAfter.revision!=sequence+7){error="Dynamic child quantum cache revision differs";return false;}
        if(!fixture.impl_->camera_c6_binding.known||fixture.impl_->camera_c6_binding.runtime_id!=binding.runtime_id()||
           fixture.actor_pools()->shared_words[6][1]!=binding.slot()||!(childAfter.state.flags&0x08000000u)){
            error="Dynamic child C6 canonical binding or flags differ";return false;
        }
        if(childQuantum.result.executed!=3||childQuantum.result.status!=hp1_native::gameplay::Status::Yielded||childQuantum.result.opcode!=0xec||childAfter.state.cursor!=1272){
            error="Dynamic child C6 plus actual reset-NULL EC did not yield at source checkpoint";return false;
        }
        std::cout<<"DYNAMIC_CHILD_QUANTUM\tid="<<binding.runtime_id()<<"\texecuted="<<childQuantum.result.executed<<"\tstatus="<<unsigned(childQuantum.result.status)<<"\topcode="<<childQuantum.result.opcode<<"\ttriggers="<<childQuantum.result.trigger_count<<"\tcursor="<<childAfter.state.cursor<<"\n";
        NativeColdSceneContext command;command.impl_=std::make_unique<Impl>();
        command.impl_->particle_boot=impl_->particle_boot;
        command.impl_->particle_boot_profile=impl_->particle_boot_profile;
        command.impl_->particle_heap_profile=impl_->particle_heap_profile;
        command.impl_->animation_source_admission.reset();command.impl_->actor_source=impl_->actor_source;
        command.impl_->source_gam=impl_->source_gam;
        command.impl_->animation_context_profile=impl_->animation_context_profile;command.impl_->animation_contexts=impl_->animation_contexts;
        command.impl_->actor_pose_tables=impl_->actor_pose_tables;command.impl_->actor_pose_tables_known=impl_->actor_pose_tables_known;
        command.impl_->actor_return=impl_->actor_return;
        command.impl_->static_receipts=impl_->static_receipts;
        command.impl_->actor_vm_profile=impl_->actor_vm_profile;
        command.impl_->actor_order_profile=impl_->actor_order_profile;
        command.impl_->static_profile=impl_->static_profile;
        command.impl_->actor_pools=impl_->actor_pools;
        command.impl_->actor_arena=impl_->actor_arena;
        command.impl_->actor_vm=impl_->actor_vm;
        command.impl_->templates=impl_->templates;
        command.impl_->template_references=impl_->template_references;
        command.impl_->arena_references=impl_->arena_references;
        command.impl_->global_references=impl_->global_references;
        command.impl_->scene=impl_->scene;command.impl_->scene_reference_owner=impl_->scene_reference_owner;
        command.impl_->progress=impl_->progress;
        command.impl_->frame_prefix=impl_->frame_prefix;command.impl_->frame_prefix_profile=impl_->frame_prefix_profile;
        auto& commandRaw=NativeActorFramePrefixAccess::pools(command.impl_->actor_pools);
        const auto commandParentAt=std::size_t(command.impl_->actor_vm[index].slot-commandRaw.normal.base);
        const auto originalAngleKnown=commandRaw.normal.byte_known[commandParentAt+0x24];commandRaw.normal.byte_known[commandParentAt+0x24]=0;
        const auto lateFailurePool=command.actor_pools()->normal.bytes,lateFailureArena=command.actor_arena()->bytes;
        const auto lateFailureKnown=command.actor_pools()->normal.byte_known;
        if(command.execute_owned_d9_command(index,sequence,error)||command.actor_pools()->normal.bytes!=lateFailurePool||
           command.actor_pools()->normal.byte_known!=lateFailureKnown||command.actor_arena()->bytes!=lateFailureArena||
           command.actor_pools()->normal_used!=42||command.impl_->actor_vm[index].state.cursor!=94||command.impl_->actor_vm.size()!=42||
           !command.impl_->dynamic_bindings.empty()){error="D9 late matrix failure did not rollback all birth/parent owners";return false;}
        commandRaw.normal.byte_known[commandParentAt+0x24]=originalAngleKnown;
        command.impl_->progress_backup_profile=impl_->progress_backup_profile;
        command.impl_->save_control_profile=impl_->save_control_profile;
        command.impl_->scene_shared_profile=impl_->scene_shared_profile;
        command.impl_->template_profile=impl_->template_profile;
        command.impl_->actor_globals=impl_->actor_globals;
        command.impl_->actor_level_context=impl_->actor_level_context;
        command.impl_->gameplay_progress_known=impl_->gameplay_progress_known;
        command.impl_->typed_save=impl_->typed_save;
        command.impl_->gameplay_progress=impl_->gameplay_progress;
        command.impl_->gameplay_allocation=impl_->gameplay_allocation;
        command.impl_->progression=impl_->progression;
        command.impl_->scene_shared=impl_->scene_shared;command.impl_->map_piece_data=impl_->map_piece_data;command.impl_->map_pieces=impl_->map_pieces;
        command.impl_->camera_c6_profile=impl_->camera_c6_profile;command.impl_->direction_profile=impl_->direction_profile;command.impl_->distance12c_profile=impl_->distance12c_profile;command.impl_->angle138_table=impl_->angle138_table;command.impl_->slope_profile=impl_->slope_profile;command.impl_->contact_slope=impl_->contact_slope;command.impl_->world_text=impl_->world_text;command.impl_->floor_profile=impl_->floor_profile;command.impl_->local_reference_bank=impl_->local_reference_bank;
        const auto originalGam=impl_->source_gam;
        command.impl_->actor_quanta=impl_->actor_quanta; command.impl_->request_history_index.reset();
        {
            NativeColdSceneContext immediate;immediate.impl_=std::make_unique<Impl>();
            immediate.impl_->particle_boot=command.impl_->particle_boot;
            immediate.impl_->particle_boot_profile=command.impl_->particle_boot_profile;
            immediate.impl_->particle_heap_profile=command.impl_->particle_heap_profile;
            immediate.impl_->animation_source_admission.reset();immediate.impl_->actor_source=command.impl_->actor_source;
            immediate.impl_->source_gam=command.impl_->source_gam;
        immediate.impl_->animation_context_profile=command.impl_->animation_context_profile;immediate.impl_->animation_contexts=command.impl_->animation_contexts;
            immediate.impl_->actor_pose_tables=command.impl_->actor_pose_tables;immediate.impl_->actor_pose_tables_known=command.impl_->actor_pose_tables_known;
            immediate.impl_->actor_return=command.impl_->actor_return;
            immediate.impl_->static_receipts=command.impl_->static_receipts;
            immediate.impl_->actor_vm_profile=command.impl_->actor_vm_profile;
            immediate.impl_->actor_order_profile=command.impl_->actor_order_profile;
            immediate.impl_->static_profile=command.impl_->static_profile;
            immediate.impl_->actor_pools=command.impl_->actor_pools;
            immediate.impl_->actor_arena=command.impl_->actor_arena;
            immediate.impl_->actor_vm=command.impl_->actor_vm;
            immediate.impl_->templates=command.impl_->templates;
            immediate.impl_->template_references=command.impl_->template_references;
            immediate.impl_->arena_references=command.impl_->arena_references;
            immediate.impl_->global_references=command.impl_->global_references;
            immediate.impl_->scene=command.impl_->scene;immediate.impl_->scene_reference_owner=command.impl_->scene_reference_owner;
            immediate.impl_->progress=command.impl_->progress;
            immediate.impl_->frame_prefix=command.impl_->frame_prefix;
            immediate.impl_->frame_prefix_profile=command.impl_->frame_prefix_profile;
            immediate.impl_->progress_backup_profile=command.impl_->progress_backup_profile;
            immediate.impl_->save_control_profile=command.impl_->save_control_profile;
            immediate.impl_->scene_shared_profile=command.impl_->scene_shared_profile;
            immediate.impl_->template_profile=command.impl_->template_profile;
            immediate.impl_->actor_globals=command.impl_->actor_globals;
            immediate.impl_->actor_level_context=command.impl_->actor_level_context;
            immediate.impl_->gameplay_progress_known=command.impl_->gameplay_progress_known;
            immediate.impl_->typed_save=command.impl_->typed_save;
            immediate.impl_->gameplay_progress=command.impl_->gameplay_progress;
            immediate.impl_->gameplay_allocation=command.impl_->gameplay_allocation;
            immediate.impl_->progression=command.impl_->progression;
            immediate.impl_->scene_shared=command.impl_->scene_shared;immediate.impl_->map_piece_data=command.impl_->map_piece_data;immediate.impl_->map_pieces=command.impl_->map_pieces;
            immediate.impl_->camera_c6_profile=command.impl_->camera_c6_profile;
            immediate.impl_->direction_profile=command.impl_->direction_profile;
            immediate.impl_->distance12c_profile=command.impl_->distance12c_profile;
            immediate.impl_->angle138_table=command.impl_->angle138_table;immediate.impl_->slope_profile=impl_->slope_profile;immediate.impl_->contact_slope=impl_->contact_slope;
            immediate.impl_->world_text=command.impl_->world_text;
            immediate.impl_->floor_profile=command.impl_->floor_profile;
            immediate.impl_->local_reference_bank=command.impl_->local_reference_bank;
            immediate.impl_->actor_quanta=command.impl_->actor_quanta; immediate.impl_->request_history_index.reset();
            immediate.impl_->player_c7_binding=command.impl_->player_c7_binding;
            immediate.impl_->root_b4_binding=command.impl_->root_b4_binding;
            immediate.impl_->camera_c6_binding=command.impl_->camera_c6_binding;
            immediate.impl_->actor_bootstrap_globals=command.impl_->actor_bootstrap_globals;

            ProcessFrameBudgetProfile atomicProfile;OwnedProcessFrameBudget atomicBudget;
            if(!prepare_process_frame_budget(originalGam,atomicProfile,error)||!initialize_process_frame_budget(atomicProfile,{true,0x5b2d0,88,1},atomicBudget,error)||!produce_process_frame_budget(atomicProfile,{{true,0x53fec,88,2},true,true,0,0},atomicBudget,error)||begin_process_budget_step(atomicProfile,{{true,0x2764c,88,3},true,true,0,3},atomicBudget,error)!=ProcessBudgetStepResult::Ready)return false;
            const auto poolBefore=immediate.actor_pools()->normal.bytes,arenaBefore=immediate.actor_arena()->bytes;const auto cursorBefore=immediate.impl_->actor_vm[index].state.cursor;
            const auto rowKnown=immediate.impl_->progress.row_known;immediate.impl_->progress.row_known=false;
            NativeActorQuantum failure;failure.sequence=777;
            const bool leaked=immediate.run_actor_quantum(index,64,sequence,atomicProfile,atomicBudget,failure,error);immediate.impl_->progress.row_known=rowKnown;
            if(leaked||error.find("immediateD9=1")==std::string::npos||failure.sequence!=777||immediate.actor_pools()->normal.bytes!=poolBefore||immediate.actor_arena()->bytes!=arenaBefore||immediate.impl_->actor_vm.size()!=42||!immediate.impl_->dynamic_bindings.empty()||immediate.impl_->actor_vm[index].state.cursor!=cursorBefore||atomicBudget.snapshot().last_sequence!=3){error="Immediate D9 late failure leaked child/parent/pool/arena/process; refusal="+error;return false;}
            NativeActorQuantum created;
            if(!immediate.run_actor_quantum(index,64,sequence,atomicProfile,atomicBudget,created,error)){error="Immediate D9 actual quantum failed: "+error;return false;}
            std::cout<<"IMMEDIATE_D9_QUANTUM owned="<<created.result.actor_spawn_owned<<" executed="<<created.result.executed<<" status="<<unsigned(created.result.status)<<" opcode="<<created.result.opcode<<" cursor="<<immediate.impl_->actor_vm[index].state.cursor<<" actors="<<immediate.impl_->actor_vm.size()<<"\n";
            if(!created.result.actor_spawn_owned||!created.result.actor_spawned||created.result.spawned_actor_id!=42||immediate.impl_->actor_vm.size()!=43||immediate.impl_->dynamic_bindings.size()!=1||immediate.actor_pools()->last_sequence!=sequence||immediate.actor_arena()->last_sequence!=sequence||immediate.impl_->actor_vm[42].revision!=sequence||immediate.impl_->dynamic_bindings[0].publication_revision()!=sequence||atomicBudget.snapshot().budget!=256){error="Immediate D9 owned publication/identity/VM/budget differs";return false;}
        }
        if(!command.execute_owned_d9_command(index,sequence,error))return false;
        if(command.actor_pools()->last_sequence!=sequence||command.actor_arena()->last_sequence!=sequence||command.impl_->dynamic_bindings.size()!=1||command.impl_->dynamic_bindings[0].publication_revision()!=sequence||command.impl_->dynamic_bindings[0].birth_sequence()<=sequence||command.impl_->actor_vm[42].revision!=sequence){error="D9 outer revision/immutable allocation epoch separation failed";return false;}
        std::cout<<"OWNED_D9_ONE_PUBLICATION revision="<<sequence<<" allocation_epoch="<<command.impl_->dynamic_bindings[0].birth_sequence()<<" arena_and_pool_same=1 child_revision_same=1\n";
        {
            auto unpublished=command.impl_->actor_pools;NativeActorFramePrefixAccess::pools(unpublished).last_sequence=sequence-1;
            NativeActorVmSnapshot sentinel;sentinel.slot=777;
            if(snapshot_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,command.impl_->dynamic_bindings[0],unpublished,command.impl_->actor_arena,sentinel,error)||sentinel.slot!=777){error="Future dynamic publication admitted by older world";return false;}
            NativeActorUpdateOrder rejected;
            if(observe_native_mixed_actor_order(command.impl_->actor_order_profile,command.impl_->actor_vm_profile,unpublished,command.impl_->actor_arena,command.impl_->static_receipts,command.impl_->dynamic_bindings,sequence-1,rejected,error)){error="Future dynamic publication bypassed mixed owner";return false;}error.clear();
            std::cout<<"OWNED_D9_FUTURE_PUBLICATION_REFUSAL immutable_epoch_retained=1 snapshot_and_membership_refuse=1\n";
        }
        NativeActorVmSnapshot parentAfter,commandChild;
        if(!command.snapshot_actor_vm(impl_->source_gam,index,parentAfter,error)||!command.snapshot_actor_vm(impl_->source_gam,42,commandChild,error)||
           parentAfter.state.cursor!=descriptor.next_source_word||parentAfter.state.stack_size!=impl_->actor_vm[index].state.stack_size-1-descriptor.parameter_count||
           commandChild.state.cursor!=1268||commandChild.state.local_count!=15||command.actor_pools()->normal_used!=43){error="Owned D9 caller consumption or child registration differs";return false;}
        NativeActorUpdateOrder commandOrder;
        if(!command.snapshot_actor_update_order(commandOrder,error)||commandOrder.normal.size()!=43||commandOrder.normal[2].record_index!=42){error="Owned D9 current list order differs";return false;}
        const auto commandPools=command.actor_pools()->normal.bytes,commandArena=command.actor_arena()->bytes;
        if(command.execute_owned_d9_command(index,sequence+4,error)||command.actor_pools()->normal.bytes!=commandPools||command.actor_arena()->bytes!=commandArena){error="Owned D9 replay not refused atomically";return false;}
        ProcessFrameBudgetProfile resumeProfile;OwnedProcessFrameBudget resumeBudget;
        // Process admission fixture, same as existing joined frame probe; never reset by scene.
        if(!prepare_process_frame_budget(originalGam,resumeProfile,error)||
           !initialize_process_frame_budget(resumeProfile,{true,0x5b2d0,88,1},resumeBudget,error)||
           !produce_process_frame_budget(resumeProfile,{{true,0x53fec,88,2},true,true,0,0},resumeBudget,error)||
           begin_process_budget_step(resumeProfile,{{true,0x2764c,88,3},true,true,0,3},resumeBudget,error)!=ProcessBudgetStepResult::Ready)return false;
        NativeActorQuantum continuation;continuation.sequence=777;
        const auto continuationBeforePool=command.actor_pools()->normal.bytes,continuationBeforeArena=command.actor_arena()->bytes;
        const bool continued=command.continue_owned_frame_asl(originalGam,64,sequence+4,resumeProfile,resumeBudget,continuation,error);
        std::cout<<"FRAME_CONTINUATION_DISCOVERY returned="<<continued<<" error="<<error<<" cursor="<<command.impl_->actor_vm[index].state.cursor<<" sequence="<<continuation.sequence<<" next="<<command.impl_->frame_prefix.next_source_pc<<"\n";
        if(continued){
            if(continuation.sequence!=sequence+4||command.impl_->frame_prefix.next_source_pc!=0x35e38||command.impl_->frame_prefix.captured_next_7b590!=commandChild.slot||resumeBudget.snapshot().budget!=256||command.actor_pools()->normal_used!=43||!command.impl_->root_b4_binding.known||!command.impl_->player_c7_binding.known){error="Successful parent ASL return lost canonical frame/bindings/budget";return false;}
            std::cout<<"OWNED_PARENT_ASL_RETURN executed="<<continuation.result.executed<<" status="<<unsigned(continuation.result.status)<<" opcode="<<continuation.result.opcode<<" cursor="<<command.impl_->actor_vm[index].state.cursor<<" actors=43 budget=256 next=35E38\n";

            if(!command.resume_normal_frame_cursor(sequence+5,error)||
               command.impl_->frame_prefix.normal_cursor!=commandChild.slot||
               command.impl_->frame_prefix.next_source_pc!=0x35d5c||
               command.impl_->frame_prefix.captured_next_known){error="Parent return did not select actual newborn";return false;}
            const auto resumed=command.impl_->frame_prefix;
            if(command.resume_normal_frame_cursor(sequence+6,error)||
               command.impl_->frame_prefix.normal_cursor!=resumed.normal_cursor||
               command.impl_->frame_prefix.next_source_pc!=resumed.next_source_pc){error="Frame traversal replay not refused";return false;}
            error.clear();
            const auto childPools=command.actor_pools()->normal.bytes,childArena=command.actor_arena()->bytes;
            const auto childPoolKnown=command.actor_pools()->normal.byte_known,childArenaKnown=command.actor_arena()->byte_known;
            const auto sharedBefore=command.actor_pools()->shared_words;const auto globalsBefore=command.impl_->actor_globals;
            const auto cameraBefore=command.impl_->camera_c6_binding;
            const auto dirtyBefore=command.impl_->progress.dirty_7ba68;const auto dirtyKnownBefore=command.impl_->progress.dirty_known;
            const auto localBankBefore=command.impl_->local_reference_bank;
            const auto childBefore=command.impl_->actor_vm[42];
            NativeColdSceneContext admitted;admitted.impl_=std::make_unique<Impl>();
            admitted.impl_->particle_boot=command.impl_->particle_boot;
            admitted.impl_->particle_boot_profile=command.impl_->particle_boot_profile;
            admitted.impl_->particle_heap_profile=command.impl_->particle_heap_profile;
            admitted.impl_->actor_arena=command.impl_->actor_arena;
            admitted.impl_->actor_bootstrap_globals=command.impl_->actor_bootstrap_globals;
            admitted.impl_->actor_globals=command.impl_->actor_globals;
            admitted.impl_->actor_level_context=command.impl_->actor_level_context;
            admitted.impl_->actor_order_profile=command.impl_->actor_order_profile;
            admitted.impl_->actor_pools=command.impl_->actor_pools;
            admitted.impl_->actor_quanta=command.impl_->actor_quanta; admitted.impl_->request_history_index.reset();
            admitted.impl_->actor_return=command.impl_->actor_return;
            admitted.impl_->animation_source_admission.reset();admitted.impl_->actor_source=command.impl_->actor_source;
            admitted.impl_->actor_vm=command.impl_->actor_vm;
            admitted.impl_->actor_vm_profile=command.impl_->actor_vm_profile;
            admitted.impl_->angle138_table=command.impl_->angle138_table;admitted.impl_->slope_profile=impl_->slope_profile;admitted.impl_->contact_slope=impl_->contact_slope;
            admitted.impl_->arena_references=command.impl_->arena_references;
            admitted.impl_->camera_c6_binding=command.impl_->camera_c6_binding;
            admitted.impl_->camera_c6_profile=command.impl_->camera_c6_profile;
            admitted.impl_->direction_profile=command.impl_->direction_profile;
            admitted.impl_->distance12c_profile=command.impl_->distance12c_profile;
            admitted.impl_->dynamic_bindings=command.impl_->dynamic_bindings;
            admitted.impl_->floor_profile=command.impl_->floor_profile;
            admitted.impl_->frame_prefix=command.impl_->frame_prefix;admitted.impl_->frame_prefix_profile=command.impl_->frame_prefix_profile;
            admitted.impl_->gameplay_allocation=command.impl_->gameplay_allocation;
            admitted.impl_->gameplay_progress=command.impl_->gameplay_progress;
            admitted.impl_->gameplay_progress_known=command.impl_->gameplay_progress_known;
            admitted.impl_->global_references=command.impl_->global_references;
            admitted.impl_->local_reference_bank=command.impl_->local_reference_bank;
            admitted.impl_->player_c7_binding=command.impl_->player_c7_binding;
            admitted.impl_->progress=command.impl_->progress;
            admitted.impl_->progress_backup_profile=command.impl_->progress_backup_profile;
            admitted.impl_->progression=command.impl_->progression;
            admitted.impl_->root_b4_binding=command.impl_->root_b4_binding;
            admitted.impl_->save_control_profile=command.impl_->save_control_profile;
            admitted.impl_->scene=command.impl_->scene;admitted.impl_->scene_reference_owner=command.impl_->scene_reference_owner;
            admitted.impl_->scene_shared=command.impl_->scene_shared;admitted.impl_->map_piece_data=command.impl_->map_piece_data;admitted.impl_->map_pieces=command.impl_->map_pieces;
            admitted.impl_->scene_shared_profile=command.impl_->scene_shared_profile;
            admitted.impl_->source_gam=command.impl_->source_gam;
        admitted.impl_->animation_context_profile=command.impl_->animation_context_profile;admitted.impl_->animation_contexts=command.impl_->animation_contexts;
            admitted.impl_->actor_pose_tables=command.impl_->actor_pose_tables;admitted.impl_->actor_pose_tables_known=command.impl_->actor_pose_tables_known;
            admitted.impl_->static_profile=command.impl_->static_profile;
            admitted.impl_->static_receipts=command.impl_->static_receipts;
            admitted.impl_->template_profile=command.impl_->template_profile;
            admitted.impl_->template_references=command.impl_->template_references;
            admitted.impl_->templates=command.impl_->templates;
            admitted.impl_->typed_save=command.impl_->typed_save;
            admitted.impl_->world_text=command.impl_->world_text;
            auto admittedBudget=resumeBudget;
            NativeActorQuantum childFrame;childFrame.sequence=999;
            const bool childReturned=command.run_first_normal_frame_actor(originalGam,531,sequence+6,resumeProfile,resumeBudget,childFrame,error);
            std::cout<<"OWNED_NEWBORN_FRAME returned="<<childReturned<<" error="<<error<<" cursor="<<command.impl_->actor_vm[42].state.cursor<<" flags="<<command.impl_->actor_vm[42].state.flags<<" a0="<<command.impl_->actor_vm[42].state.flags_a0<<"\n";
            if(!childReturned&&(childFrame.sequence!=999||command.actor_pools()->normal.bytes!=childPools||command.actor_arena()->bytes!=childArena||command.impl_->actor_vm[42].state.cursor!=childBefore.state.cursor||command.impl_->frame_prefix.normal_cursor!=resumed.normal_cursor||command.impl_->frame_prefix.next_source_pc!=resumed.next_source_pc)){error="Newborn frame refusal published partial state";return false;}
            if(!childReturned&&(command.actor_pools()->normal.byte_known!=childPoolKnown||command.actor_arena()->byte_known!=childArenaKnown||command.actor_pools()->shared_words!=sharedBefore||!same_actor_state(command.impl_->actor_vm[42].state,childBefore.state)||command.impl_->actor_globals.values!=globalsBefore.values||command.impl_->actor_globals.value_kind!=globalsBefore.value_kind||command.impl_->actor_globals.value_origin!=globalsBefore.value_origin||command.impl_->actor_globals.script_frame_counter!=globalsBefore.script_frame_counter||command.impl_->camera_c6_binding.known!=cameraBefore.known||command.impl_->camera_c6_binding.slot!=cameraBefore.slot||command.impl_->camera_c6_binding.sequence!=cameraBefore.sequence)){error="Newborn frame refusal published masks, bindings, globals or typed state";return false;}
            if(!childReturned&&(command.impl_->local_reference_bank.generation!=localBankBefore.generation||command.impl_->local_reference_bank.handles.size()!=localBankBefore.handles.size())){error="Refused frame leaked local reference registrations";return false;}
            if(!childReturned&&(command.impl_->progress.dirty_7ba68!=dirtyBefore||command.impl_->progress.dirty_known!=dirtyKnownBefore)){error="Refused frame published actor82 shared dirty state";return false;}
            NativeActorQuantum completeFrame;
            if(!admitted.run_first_normal_frame_actor(originalGam,1024,sequence+6,resumeProfile,admittedBudget,completeFrame,error)||completeFrame.result.status!=hp1_native::gameplay::Status::Yielded||completeFrame.result.trigger_count!=6||completeFrame.result.trigger_applied_count!=6||admitted.impl_->actor_vm[42].state.cursor!=1323||admitted.impl_->frame_prefix.next_source_pc!=0x35e38){error="Complete Camera actor frame with real trigger stores failed: "+error;return false;}
            const auto completeBirth=std::find_if(admitted.impl_->dynamic_bindings.begin(),admitted.impl_->dynamic_bindings.end(),[](const auto& b){return b.runtime_id()==42;});
            if(completeBirth==admitted.impl_->dynamic_bindings.end())return false;
            for(const auto& r:completeFrame.result.triggers){if(r.original_handler!=0x3b8b4)continue;std::array<std::uint32_t,4> expected{};const auto& code=admitted.impl_->actor_source.scripts[5];if(!plan_native_trigger_words(admitted.impl_->camera_c6_profile,{code.words.data(),code.words.size(),code.payload.offset},r,admitted.impl_->scene.snapshot().base,expected,error))return false;for(unsigned word=0;word<4;++word){std::uint32_t actual=0;if(!read_word_arena_buffer(admitted.impl_->actor_vm_profile,admitted.impl_->actor_arena,NativeDynamicActorMembershipAccess::storage(*completeBirth),15+20+4*r.slot+word,actual,error)||actual!=expected[word]){error="Complete frame trigger raw words differ";return false;}}}
            if(!admitted.resume_normal_frame_cursor(sequence+7,error)||admitted.impl_->frame_prefix.next_source_pc!=0x35d5c||admitted.impl_->frame_prefix.normal_cursor!=commandOrder.normal[3].slot||admittedBudget.snapshot().budget!=256){error="Complete Camera frame next actual actor/budget differs";return false;}
            std::cout<<"OWNED_CAMERA_FRAME_COMPLETE operations=536 triggers_applied=6 raw_slots=6 next_actor=2 budget=256 main_composed=0\n";
            const auto nextPoolBefore=admitted.actor_pools()->normal.bytes;
            const auto nextArenaBefore=admitted.actor_arena()->bytes;
            const auto nextArenaKnownBefore=admitted.actor_arena()->byte_known;
            const auto nextFrameBefore=admitted.impl_->frame_prefix;
            const auto nextVmBefore=admitted.impl_->actor_vm[2].state.cursor;
            NativeActorQuantum nextActor;nextActor.sequence=999;
            const bool nextReturned=admitted.run_first_normal_frame_actor(originalGam,1024,sequence+8,resumeProfile,admittedBudget,nextActor,error);
            std::cout<<"OWNED_AFTER_CAMERA_ACTOR2 returned="<<nextReturned<<" error="<<error<<" cursor="<<admitted.impl_->actor_vm[2].state.cursor<<" next_pc="<<admitted.impl_->frame_prefix.next_source_pc<<"\n";
            if(!nextReturned&&(nextActor.sequence!=999||admitted.actor_pools()->normal.bytes!=nextPoolBefore||admitted.actor_arena()->bytes!=nextArenaBefore||admitted.actor_arena()->byte_known!=nextArenaKnownBefore||admitted.impl_->frame_prefix.next_source_pc!=nextFrameBefore.next_source_pc||admitted.impl_->frame_prefix.normal_cursor!=nextFrameBefore.normal_cursor||admitted.impl_->actor_vm[2].state.cursor!=nextVmBefore||admittedBudget.snapshot().budget!=256)){error="Next actor refusal after Camera published state";return false;}
            error.clear();
            if(nextReturned){
                if(admitted.impl_->frame_prefix.captured_next_7b590!=commandOrder.normal[4].slot||admitted.impl_->frame_prefix.next_source_pc!=0x35e38||nextActor.result.list_move_count||admitted.impl_->actor_vm[2].state.cursor!=59){error="Actor2 immediate171 return/captured-next differs";return false;}
                std::uint64_t walkSequence=sequence+9;
                unsigned returnedActors=1;
                for(unsigned attempt=0;attempt<43;++attempt){
                    if(!admitted.resume_normal_frame_cursor(walkSequence++,error))return false;
                    if(admitted.impl_->frame_prefix.next_source_pc==0x35e48){
                        std::cout<<"OWNED_AFTER_CAMERA_NORMAL_END returned_actors="<<returnedActors<<" budget="<<admittedBudget.snapshot().budget<<" main_composed=0\n";
                        const auto specialBefore=admitted.actor_pools()->special.bytes;const auto normalBefore=admitted.actor_pools()->normal.bytes;const auto arenaBefore=admitted.actor_arena()->bytes;
                        const auto quantaBefore=admitted.actor_quanta()->size();
                        if(!admitted.advance_empty_special_actor_pass(walkSequence++,error)||admitted.impl_->frame_prefix.next_source_pc!=0x35edc||!admitted.impl_->frame_prefix.active||admittedBudget.snapshot().budget!=256||admitted.actor_pools()->special.bytes!=specialBefore||admitted.actor_pools()->normal.bytes!=normalBefore||admitted.actor_arena()->bytes!=arenaBefore||admitted.actor_quanta()->size()!=quantaBefore){error="Actual empty special phase changed world/completion/budget";return false;}
                        const auto specialSequence=admitted.impl_->frame_prefix.sequence;
                        if(admitted.advance_empty_special_actor_pass(walkSequence,error)||admitted.impl_->frame_prefix.sequence!=specialSequence){error="Repeated special phase published state";return false;}error.clear();
                        std::cout<<"OWNED_EMPTY_SPECIAL_PASS actual_head=0 special_used="<<admitted.actor_pools()->special_used<<" next_pc=35EDC frame_active=1 budget=256 full_frame=0\n";
                        const auto tailBudget=admittedBudget.snapshot().budget;
                        if(!admitted.finish_actor_frame_tail(walkSequence++,resumeProfile,admittedBudget,error)||admitted.impl_->frame_prefix.active||admitted.impl_->frame_prefix.next_source_pc!=0x27694||admittedBudget.snapshot().budget!=tailBudget||!admittedBudget.snapshot().step_open||!admittedBudget.snapshot().actor_tail_visited||admittedBudget.snapshot().timer_78e0c||admittedBudget.snapshot().brightness_78df8||admittedBudget.snapshot().brightness_delta_78dfc||admitted.actor_pools()->normal.bytes!=normalBefore||admitted.actor_pools()->special.bytes!=specialBefore||admitted.actor_arena()->bytes!=arenaBefore||admitted.actor_quanta()->size()!=quantaBefore){error="Actual actor tail process/world/return projection differs";return false;}
                        const auto completed=admitted.impl_->frame_prefix.sequence;const auto processCompleted=admittedBudget.snapshot().last_sequence;
                        if(admitted.finish_actor_frame_tail(walkSequence,resumeProfile,admittedBudget,error)||admitted.impl_->frame_prefix.sequence!=completed||admittedBudget.snapshot().last_sequence!=processCompleted){error="Repeated actor tail published state";return false;}error.clear();
                        std::cout<<"OWNED_ACTOR_PASS_RETURN next_caller_pc=27694 frame_active=0 CRT_tail_known=1 budget=256 step_open=1 batch_complete=0 main_composed=0\n";break;
                    }
                    NativeActorUpdateOrder liveOrder;if(!admitted.snapshot_actor_update_order(liveOrder,error))return false;
                    const auto member=std::find_if(liveOrder.normal.begin(),liveOrder.normal.end(),[&](const auto& m){return m.slot==admitted.impl_->frame_prefix.normal_cursor;});
                    if(member==liveOrder.normal.end()){error="After-camera traversal member missing";return false;}
                    const auto runtime=member->record_index;
                    const auto poolsBefore=admitted.actor_pools()->normal.bytes,poolKnownBefore=admitted.actor_pools()->normal.byte_known;
                    const auto arenaBefore=admitted.actor_arena()->bytes,arenaKnownBefore=admitted.actor_arena()->byte_known;
                    const auto beforeFrame=admitted.impl_->frame_prefix;const auto beforeCursor=admitted.impl_->actor_vm[runtime].state.cursor;
                    NativeActorQuantum quantum;quantum.sequence=999;
                    if(runtime==20){
                        const auto& region=admitted.actor_pools()->normal;const auto at=std::size_t(admitted.impl_->actor_vm[20].slot-region.base);
                        std::cout<<"OWNED_ACTOR20_AUDIO_PREIMAGE BCknown="<<callback_bytes_known(region.bytes,region.byte_known,at+0xbc,4)<<" BC="<<callback_read(region.bytes,at+0xbc,4)<<" B8known="<<callback_bytes_known(region.bytes,region.byte_known,at+0xb8,4)<<" B8="<<callback_read(region.bytes,at+0xb8,4)<<" AFknown="<<callback_bytes_known(region.bytes,region.byte_known,at+0xaf,1)<<"\n";
                        const auto& actual=admitted.impl_->actor_vm[20];
                        if(actual.entry.script_index!=3||actual.state.cursor!=309||actual.script_words.size()<=312||actual.script_words[310]!=0x10008||actual.script_words[311]!=0x280044||actual.script_words[312]!=0x1c5){error="Actual actor20 multiply source operands differ";return false;}
                        std::uint32_t arenaLocal=0;
                        if(!read_word_arena_buffer(admitted.impl_->actor_vm_profile,admitted.impl_->actor_arena,admitted.impl_->static_receipts[20].storage,1,arenaLocal,error)||arenaLocal!=std::uint32_t(actual.state.locals[1])){error="Actual actor20 local1 typed/arena alias differs";return false;}
                        NativeLocalReferenceWorld actualWorld{&admitted.impl_->actor_order_profile,&admitted.impl_->actor_vm_profile,&admitted.impl_->actor_pools,&admitted.impl_->actor_arena,&admitted.impl_->static_receipts,&admitted.impl_->dynamic_bindings,&admitted.impl_->actor_vm};
                        auto testBank=admitted.impl_->local_reference_bank;QuantumLocalReferences testService{&actualWorld,&testBank,20};
                        auto testActor=actual.state;testActor.cursor=310;auto testGlobals=admitted.impl_->actor_globals;
                        hp1_native::gameplay::Context testContext;testContext.actor_local_refs={&testService,&QuantumLocalReferences::reference,&QuantumLocalReferences::subtract,&QuantumLocalReferences::multiply_q12,&QuantumLocalReferences::and_word,&QuantumLocalReferences::or_word};
                        const auto test=hp1_native::gameplay::tick({actual.script_words.data(),actual.script_words.size(),admitted.impl_->actor_source.scripts[3].payload.offset},testActor,testGlobals,testContext,3);
                        const auto product=std::int64_t(actual.state.locals[1])*40;const auto expected=std::uint32_t(std::uint64_t(product)>>12);
                        if(test.executed!=3||testActor.cursor!=313||testActor.stack_size!=actual.state.stack_size||std::uint32_t(testActor.locals[1])!=expected||testBank.handles.empty()||testBank.handles.back().owner!=20||testBank.handles.back().index!=1){error="Actual actor20 owned reference multiply prefix failed";return false;}
                        for(unsigned local=0;local<actual.state.local_count;++local)if(local!=1&&testActor.locals[local]!=actual.state.locals[local]){error="Actual multiply changed unrelated local";return false;}
                        std::cout<<"OWNED_ACTOR20_MULTIPLY_PREFIX local=1 before="<<actual.state.locals[1]<<" factor=40 after="<<testActor.locals[1]<<" cursor=313 live_lease=1 published=0\n";
                    }
                    if(runtime==6){
                        const bool rowKnown=admitted.impl_->progress.row_known;admitted.impl_->progress.row_known=false;
                        NativeActorQuantum lateFailure;lateFailure.sequence=999;
                        const bool unexpected=admitted.run_first_normal_frame_actor(originalGam,1024,walkSequence,resumeProfile,admittedBudget,lateFailure,error);
                        admitted.impl_->progress.row_known=rowKnown;
                        if(unexpected||lateFailure.sequence!=999||admitted.actor_pools()->normal.bytes!=poolsBefore||admitted.actor_arena()->bytes!=arenaBefore||admitted.impl_->frame_prefix.next_source_pc!=beforeFrame.next_source_pc||!admitted.impl_->actor_vm[6].known||observe_word_arena_allocation_lifetime(admitted.impl_->actor_vm_profile,admitted.impl_->actor_arena,admitted.impl_->static_receipts[6].allocation)!=WordArenaAllocationLifetime::Live){error="Late actor6 deletion failure published ownership/history/cache/frame";return false;}
                        std::cout<<"OWNED_ACTOR6_DELETE_LATE_ROLLBACK history_and_pool_and_arena_and_VM_preserved=1\n";
                    }
                    const bool returned=admitted.run_first_normal_frame_actor(originalGam,1024,walkSequence++,resumeProfile,admittedBudget,quantum,error);
                    std::cout<<"OWNED_AFTER_CAMERA_WALK actor="<<runtime<<" returned="<<returned<<" error="<<error<<" executed="<<quantum.result.executed<<" deleted="<<quantum.actor_deleted<<" cursor="<<admitted.impl_->actor_vm[runtime].state.cursor<<"\n";
                    if(!returned){
                        if(quantum.sequence!=999||admitted.actor_pools()->normal.bytes!=poolsBefore||admitted.actor_pools()->normal.byte_known!=poolKnownBefore||admitted.actor_arena()->bytes!=arenaBefore||admitted.actor_arena()->byte_known!=arenaKnownBefore||admitted.impl_->frame_prefix.normal_cursor!=beforeFrame.normal_cursor||admitted.impl_->frame_prefix.next_source_pc!=beforeFrame.next_source_pc||admitted.impl_->actor_vm[runtime].state.cursor!=beforeCursor||admittedBudget.snapshot().budget!=256){error="After-camera walk refusal published state";return false;}
                        if(runtime==6){
                            const auto& ownedReceipt=admitted.impl_->static_receipts.at(6);
                            const auto at=std::size_t(ownedReceipt.slot-admitted.actor_pools()->normal.base);
                            if(!callback_bytes_known(admitted.actor_pools()->normal.bytes,admitted.actor_pools()->normal.byte_known,at+8,4)||callback_read(admitted.actor_pools()->normal.bytes,at+8,4)!=ownedReceipt.allocation.raw_coordinate){error="Actor6 storage pointer lacks actual allocation binding";return false;}
                            ActorPoolBootstrapSnapshot deletedPool;auto deletedProgress=admitted.impl_->progress;NormalActorDeletionProjection deletion;
                            const bool projected=project_native_normal_delete(admitted.impl_->camera_c6_profile,admitted.impl_->actor_pools.snapshot(),admitted.impl_->particle_boot.snapshot(),ownedReceipt.slot,deletedPool,deletedProgress,deletion,error);
                            std::cout<<"OWNED_ACTOR6_DELETE_PROJECTION returned="<<projected<<" error="<<error<<" refs_cleared="<<deletion.references_cleared<<" remaining="<<deletion.remaining_live<<"\n";
                            if(!projected)return false;
                            if(deletion.storage_coordinate!=ownedReceipt.allocation.raw_coordinate||deletion.captured_next!=member->next||deletedPool.normal_used!=42||deletedPool.normal_free_head!=ownedReceipt.slot||deletedPool.shared_words[11][1]!=ownedReceipt.slot||deletedProgress.dirty_7ba68!=admitted.impl_->progress.dirty_7ba68){error="Actual actor6 deletion projection source pool/storage/progress differs";return false;}
                            auto releaseArena=admitted.impl_->actor_arena;const auto actualBefore=admitted.impl_->actor_arena.snapshot();
                            if(!release_word_arena(admitted.impl_->actor_vm_profile,{true,0x4275c,actualBefore.generation,walkSequence++},releaseArena,ownedReceipt.allocation,error)){error="Actual actor6 storage release leaf refused: "+error;return false;}
                            WordArenaBuffer sentinel,other;
                            if(bind_word_arena_buffer(admitted.impl_->actor_vm_profile,releaseArena,ownedReceipt.allocation,sentinel,error)||
                               !bind_word_arena_buffer(admitted.impl_->actor_vm_profile,releaseArena,admitted.impl_->static_receipts.at(5).allocation,other,error)||
                               releaseArena.snapshot().generation!=actualBefore.generation||admitted.actor_arena()->bytes!=actualBefore.bytes||admitted.actor_arena()->byte_known!=actualBefore.byte_known||admitted.actor_arena()->last_sequence!=actualBefore.last_sequence){error="Actor6 release leaf lifetime isolation failed";return false;}
                            std::cout<<"OWNED_ACTOR6_STORAGE_RELEASE words="<<ownedReceipt.allocation.requested_words<<" stale_lease_refused=1 actor5_live=1 world_generation_preserved=1 live_world_unchanged=1 destructor_complete=0\n";
                            auto projectedOwner=admitted.impl_->actor_pools;NativeActorFramePrefixAccess::pools(projectedOwner)=deletedPool;
                            NativeActorUpdateOrder retirementView;retirementView.world_revision=777;
                            const bool retiredAdmitted=observe_native_mixed_actor_order(admitted.impl_->actor_order_profile,admitted.impl_->actor_vm_profile,projectedOwner,releaseArena,admitted.impl_->static_receipts,admitted.impl_->dynamic_bindings,projectedOwner.snapshot().last_sequence,retirementView,error);
                            std::cout<<"OWNED_ACTOR6_RETIREMENT_BARRIER admitted="<<retiredAdmitted<<" error="<<error<<" constructor_history_preserved=1 live_world_unchanged=1\n";
                            if(!retiredAdmitted||retirementView.normal.size()!=42||std::any_of(retirementView.normal.begin(),retirementView.normal.end(),[](const auto& m){return m.record_index==6;})||admitted.impl_->static_receipts.at(6).outcome!=StaticActorPrefixSnapshot::Outcome::Constructed){error="Confirmed retirement did not preserve history and remove only actor6 from current membership";return false;}
                            NativeActorUpdateOrder partialView;partialView.world_revision=999;
                            if(observe_native_mixed_actor_order(admitted.impl_->actor_order_profile,admitted.impl_->actor_vm_profile,admitted.impl_->actor_pools,releaseArena,admitted.impl_->static_receipts,admitted.impl_->dynamic_bindings,admitted.impl_->actor_pools.snapshot().last_sequence,partialView,error)||partialView.world_revision!=999){error="Arena-only retirement incorrectly admitted a still-linked actor";return false;}
                            const auto& effects=admitted.impl_->particle_boot.snapshot();
                            std::cout<<"OWNED_DELETION_EFFECTS_REGISTRY known="<<effects.known<<" generation="<<effects.generation<<" active_head="<<effects.active_head<<" records="<<effects.records.size()<<" same_existing_owner=1\n";
                        }
                        if(runtime==3){
                            const auto actualRoot=admitted.actor_pools()->shared_words[4][1];
                            NativeActorQuantum edPrefix;
                            if(!admitted.run_actor_quantum(3,1,walkSequence++,resumeProfile,admittedBudget,edPrefix,error)||edPrefix.result.opcode!=0xed||edPrefix.result.executed!=1||edPrefix.result.list_move_count||admitted.impl_->actor_vm[3].state.cursor!=142){error="Real actor3 ED prefix did not publish exactly one native instruction";return false;}
                            NativeActorUpdateOrder afterED;if(!admitted.snapshot_actor_update_order(afterED,error))return false;
                            const auto moved=std::find_if(afterED.normal.begin(),afterED.normal.end(),[](const auto& m){return m.record_index==3;});
                            const auto root=std::find_if(afterED.normal.begin(),afterED.normal.end(),[&](const auto& m){return m.slot==actualRoot;});
                            if(afterED.normal.size()!=43||moved==afterED.normal.end()||root==afterED.normal.end()||moved->next!=actualRoot||admitted.actor_pools()->shared_words[10][1]!=afterED.normal.front().slot||admitted.impl_->frame_prefix.normal_cursor!=beforeFrame.normal_cursor||admitted.impl_->frame_prefix.next_source_pc!=beforeFrame.next_source_pc||admittedBudget.snapshot().budget!=256){error="Real ED insertion before actual B4/order/frame/budget differs";return false;}
                            std::cout<<"OWNED_ACTOR3_ED_PREFIX cursor=142 head="<<afterED.normal.front().record_index<<" next_root="<<root->record_index<<" records=43 budget=256 main_composed=0\n";
                            NativeActorQuantum fieldPrefix;
                            if(!admitted.run_actor_quantum(3,11,walkSequence++,resumeProfile,admittedBudget,fieldPrefix,error)||fieldPrefix.result.executed!=11||admitted.impl_->actor_vm[3].state.cursor!=180){error="Actual actor3 range/160 prefix cursor differs";return false;}
                            const auto fieldAt=std::size_t(admitted.impl_->actor_vm[3].slot-admitted.actor_pools()->normal.base)+0x160;
                            for(unsigned byte=0;byte<4;++byte){if(admitted.actor_pools()->normal.bytes[fieldAt+byte]!=std::uint8_t(std::uint32_t(admitted.impl_->actor_vm[3].state.locals[0])>>(8*byte))||admitted.actor_pools()->normal.byte_known[fieldAt+byte]!=1){error="Actual actor3 160 word/masks differ from source operand";return false;}}
                            if(admittedBudget.snapshot().budget!=256||admitted.impl_->frame_prefix.normal_cursor!=beforeFrame.normal_cursor||admitted.impl_->frame_prefix.next_source_pc!=beforeFrame.next_source_pc){error="Actor3 field prefix changed outer frame/process budget";return false;}
                            std::cout<<"OWNED_ACTOR3_160_PREFIX cursor=180 raw_value="<<admitted.impl_->actor_vm[3].state.locals[0]<<" known_bytes=4 budget=256 main_composed=0\n";
                        }
                        error.clear();break;
                    }
                    if(runtime==6){
                        NativeActorUpdateOrder survivors;if(!admitted.snapshot_actor_update_order(survivors,error))return false;
                        if(!quantum.actor_deleted||quantum.result.executed||admitted.impl_->actor_vm[6].known||admitted.actor_pools()->normal_used!=42||survivors.normal.size()!=42||admitted.impl_->static_receipts[6].outcome!=StaticActorPrefixSnapshot::Outcome::Constructed||admitted.impl_->frame_prefix.next_source_pc!=0x35e34||observe_word_arena_allocation_lifetime(admitted.impl_->actor_vm_profile,admitted.impl_->actor_arena,admitted.impl_->static_receipts[6].allocation)!=WordArenaAllocationLifetime::Released){error="Complete actor6 deletion frame/lifetime/history/sourcePC differs";return false;}
                        std::cout<<"OWNED_ACTOR6_FRAME_DELETED alive=42 history_preserved=1 ASL_dispatched=0 next_pc=35E34 budget=256 main_composed=0\n";
                    }
                    if(runtime==3){
                        if(quantum.result.executed!=57||quantum.result.status!=hp1_native::gameplay::Status::Yielded||quantum.result.trigger_count!=1||quantum.result.trigger_applied_count!=1||admitted.impl_->actor_vm[3].state.cursor!=265){error="Actual actor3 complete startup return differs";return false;}
                        const auto& trigger=quantum.result.triggers[0];const auto& sourceScript=admitted.impl_->actor_source.scripts[2];std::array<std::uint32_t,4> expected{};
                        if(!plan_native_trigger_words(admitted.impl_->camera_c6_profile,{sourceScript.words.data(),sourceScript.words.size(),sourceScript.payload.offset},trigger,admitted.impl_->scene.snapshot().base,expected,error))return false;
                        for(unsigned word=0;word<4;++word){std::uint32_t actual=0;const auto locals=admitted.impl_->actor_source.actors[3].locals&65535u;if(!read_word_arena_buffer(admitted.impl_->actor_vm_profile,admitted.impl_->actor_arena,admitted.impl_->static_receipts[3].storage,locals+20+4*trigger.slot+word,actual,error)||actual!=expected[word]){error="Actual actor3 registered trigger words differ";return false;}}
                        const auto fieldAt=std::size_t(admitted.impl_->actor_vm[3].slot-admitted.actor_pools()->normal.base)+0x15c;const auto field=std::uint32_t(admitted.impl_->actor_vm[3].state.locals[11]);
                        for(unsigned byte=0;byte<4;++byte){if(admitted.actor_pools()->normal.bytes[fieldAt+byte]!=std::uint8_t(field>>(8*byte))||admitted.actor_pools()->normal.byte_known[fieldAt+byte]!=1){error="Complete actor3 field15C raw/known projection differs";return false;}}
                        std::cout<<"OWNED_ACTOR3_COMPLETE operations=57 cursor=265 triggers_applied=1 field15c="<<field<<" budget="<<admittedBudget.snapshot().budget<<" main_composed=0\n";
                    }
                    if(admitted.impl_->frame_prefix.captured_next_7b590!=member->next||admittedBudget.snapshot().budget!=256){error="After-camera callback lost captured-next or process budget";return false;}
                    ++returnedActors;
                    if(attempt==42){error="After-camera traversal exceeded actual normal count";return false;}
                }
            }
            if(!childReturned){
                NativeActorQuantum localCheckpoint;
                if(!command.run_actor_quantum(42,175,sequence+6,resumeProfile,resumeBudget,localCheckpoint,error)||localCheckpoint.result.executed!=175||command.impl_->actor_vm[42].state.cursor!=1291){error="Early local subtraction checkpoint unavailable";return false;}
                const auto checkpointBirth=std::find_if(command.impl_->dynamic_bindings.begin(),command.impl_->dynamic_bindings.end(),[](const auto& b){return b.runtime_id()==42;});
                std::uint32_t checkpointRaw=0;
                if(checkpointBirth==command.impl_->dynamic_bindings.end()||!read_word_arena_buffer(command.impl_->actor_vm_profile,command.impl_->actor_arena,NativeDynamicActorMembershipAccess::storage(*checkpointBirth),9,checkpointRaw,error)||checkpointRaw!=std::uint32_t(-409)||command.impl_->actor_vm[42].state.locals[9]!=-409||command.impl_->actor_globals.values[21]!=615){error="Early local subtraction typed/arena/global checkpoint differs";return false;}
                std::cout<<"OWNED_LOCAL_REFERENCE_CHECKPOINT cursor=1291 local9=-409 global21=615 executed=175\n";
                NativeActorQuantum childPrefix;
                if(!command.run_actor_quantum(42,1024,sequence+7,resumeProfile,resumeBudget,childPrefix,error)||childPrefix.result.list_move_count){error="Immediate EC prefix unavailable or left queued list effect";return false;}
                if(childPrefix.result.status!=hp1_native::gameplay::Status::Yielded||childPrefix.result.trigger_count!=6||childPrefix.result.event_count||childPrefix.result.actor_spawned||command.impl_->actor_vm[42].state.cursor!=1323||!(command.impl_->actor_vm[42].state.flags&2u)){error="Actual Camera startup return/trigger requests differ";return false;}
                std::cout<<"OWNED_CAMERA_STARTUP_YIELD operations="<<localCheckpoint.result.executed+childPrefix.result.executed<<" cursor=1323 triggers=6 actor_frame_admitted=0\n";
                NativeActorUpdateOrder afterEC;
                if(!command.snapshot_actor_update_order(afterEC,error)||afterEC.normal.size()!=43||afterEC.normal[1].record_index!=index||afterEC.normal[2].record_index!=42||afterEC.normal[3].record_index!=2||command.impl_->frame_prefix.normal_cursor!=resumed.normal_cursor||command.impl_->frame_prefix.next_source_pc!=resumed.next_source_pc){error="EC prefix changed membership or captured frame cursor";return false;}
                const auto& angular=command.impl_->actor_vm[42];const auto& angularRegion=command.actor_pools()->normal;
                const auto angularAt=std::size_t(angular.slot-angularRegion.base);
                const std::array<std::uint32_t,3> d3Values{0,409,0};
                for(unsigned i=0;i<3;++i)for(unsigned b=0;b<2;++b)if(angularRegion.bytes[angularAt+0x11c+2*i+b]!=std::uint8_t(d3Values[i]>>(8*b))||angularRegion.byte_known[angularAt+0x11c+2*i+b]!=1){error="Actual D3 six-byte canonical store differs";return false;}
                if(angularRegion.bytes[angularAt+0x122]!=0||angularRegion.bytes[angularAt+0x123]!=4||angularRegion.byte_known[angularAt+0x122]!=1||angularRegion.byte_known[angularAt+0x123]!=1||(angular.state.flags_a0&0x24)!=4||command.impl_->progress.dirty_7ba68!=1||!command.impl_->progress.dirty_known||command.impl_->typed_save.snapshot().dirty_7ba68!=1||!command.impl_->typed_save.snapshot().dirty_known){error="Actor82 parameter/A0/shared dirty publication differs";return false;}
                std::cout<<"OWNED_ACTOR82 half122=1024 a0_bit4=1 dirty7BA68=1 same_owner=1\n";
                for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
                    if(angular.state.rotation_known[4*i+b]!=1||angularRegion.byte_known[angularAt+0x24+4*i+b]!=1||angularRegion.bytes[angularAt+0x24+4*i+b]!=std::uint8_t(angular.state.rotation_words[i]>>(8*b))){error="Actual angular stores differ from canonical VM owner";return false;}
                }
                NativeActorCollisionSnapshot collisionBefore,expectedCollision;
                std::uint64_t collisionOwner=0;
                if(!observe_native_pool_identity(command.impl_->actor_pools,command.impl_->actor_arena,collisionOwner))return false;
                collisionBefore.actor_id=42;collisionBefore.owner_token={collisionOwner,command.actor_pools()->generation};
                for(unsigned b=0;b<44;++b){collisionBefore.bytes[b]=childPools[angularAt+0xe8+b];if(childPoolKnown[angularAt+0xe8+b])collisionBefore.known_bytes|=std::uint64_t{1}<<b;}
                if(!native_camera_no_floor(command.impl_->camera_c6_profile,collisionBefore,expectedCollision,error))return false;
                //14C follows C0 in the real script: middle operand409 replaces+26.
                expectedCollision.bytes[38]=153;expectedCollision.bytes[39]=1;
                expectedCollision.known_bytes|=(std::uint64_t{3}<<38);
                for(unsigned b=0;b<4;++b){expectedCollision.bytes[40+b]=std::uint8_t(1024u>>(8*b));expectedCollision.bytes[16+b]=0;}
                expectedCollision.known_bytes|=(std::uint64_t{15}<<40)|(std::uint64_t{15}<<16);
                if(angular.state.field_a4!=2){error="Startup40 typed A4 differs";return false;}
                for(unsigned b=0;b<4;++b)if(angularRegion.bytes[angularAt+0x168+b]!=std::uint8_t(0x20000000u>>(8*b))||angularRegion.byte_known[angularAt+0x168+b]!=1){error="Startup40 raw168 differs";return false;}
                std::uint32_t save6f=0;
                if(!native_read_save6f(command.impl_->camera_c6_profile,command.impl_->progress,0x560,save6f)||save6f!=32768u){error="Actual save6F producer/current owner differs";return false;}
                std::cout<<"OWNED_SAVE6F value=32768 offset560_known=1 same_owner=1\n";
                std::cout<<"OWNED_STARTUP40 collision28=1024 collision10=0 typedA4=2 raw168=536870912 dirty_same_owner=1\n";
                std::cout<<"OWNED_COLLISION14C half26=409 ignored_end_operands=1 same_pool=1\n";
                NativeActorCollisionSnapshot secondExpected;
                if(!native_camera_no_contacts(command.impl_->camera_c6_profile,angular.state.flags&~0x40000u,angular.state.flags_a0,expectedCollision,secondExpected,error))return false;
                expectedCollision=secondExpected;
                std::cout<<"OWNED_SECOND_C0 ceiling_surface=14 ceiling_height=4096000 collision_bit10_clear=1 same_pool=1\n";
                if(!childPrefix.wall_applied||childPrefix.wall_contacts.contacts.size()!=2||childPrefix.wall_before!=std::array<std::int32_t,3>{26694,7782,22443}||childPrefix.wall_after!=std::array<std::int32_t,3>{27032,7782,22443}||childPrefix.wall_before_collision.bytes!=expectedCollision.bytes||childPrefix.wall_before_collision.known_bytes!=expectedCollision.known_bytes){error="Actual1B6 receipt/preimage/pose differs";return false;}
                hp1_native::gameplay::ActorState wallActor,wallAfter;wallActor.position_q12=childPrefix.wall_before;wallActor.flags=childPrefix.wall_flags;wallActor.flags_a0=childPrefix.wall_a0;
                NativeActorCollisionSnapshot wallExpected;
                if(!apply_native_static_wall_tail(command.impl_->camera_c6_profile,command.impl_->angle138_table,childPrefix.wall_contacts,wallActor,expectedCollision,wallAfter,wallExpected,error))return false;
                expectedCollision=wallExpected;
                std::cout<<"OWNED_WALL1B6 contacts=2 x_before=26694 x_after=27032 wall_angle=-1024 material=0 same_pool=1\n";
                for(unsigned b=0;b<44;++b)if(angularRegion.bytes[angularAt+0xe8+b]!=expectedCollision.bytes[b]||angularRegion.byte_known[angularAt+0xe8+b]!=((expectedCollision.known_bytes>>b)&1)){error="Actual C0 collision publication differs from exact source tail";return false;}
                std::int32_t collisionWord=0;
                if(!native_floor_word47(command.impl_->camera_c6_profile,angular.slot,*command.actor_pools(),collisionWord)||collisionWord!=-65536){error="Actual collisionword47 canonical read differs";return false;}
                std::cout<<"OWNED_FLOOR47 word=-65536 own_binding=1 same_pool=1\n";
                std::cout<<"OWNED_C0_APPLIED surface=14 height=-65536 untouched_preserved=1\n";
                if(angular.state.rotation_words!=childBefore.state.rotation_words||angular.state.rotation_known!=childBefore.state.rotation_known)
                    for(unsigned b=0;b<20;++b)if(angularRegion.byte_known[angularAt+0x64+b]){error="Changed angles left stale derived rotation known";return false;}
                if(angular.state.position_q12!=childBefore.state.position_q12)
                    for(unsigned b=0;b<12;++b)if(angularRegion.byte_known[angularAt+0x78+b]){error="Changed XYZ left stale derived translation known";return false;}
                NativeOwnedFloorObservation floorObservation;
                if(!observe_native_floor_world(command.impl_->actor_order_profile,command.impl_->actor_vm_profile,
                    command.impl_->actor_source,command.impl_->scene.snapshot().base,command.impl_->actor_pools,
                    command.impl_->actor_arena,command.impl_->static_receipts,command.impl_->dynamic_bindings,
                    command.impl_->actor_vm,42,command.impl_->actor_vm[42].state,floorObservation,error))return false;
                CameraReleaseClearanceProfile cameraSource;
                if(!prepare_camera_release_clearance(originalGam,command.impl_->actor_source,cameraSource,error))return false;
                if(cameraSource.camera_entry.script_index!=descriptor.entry.script_index||cameraSource.camera_entry.word_offset!=descriptor.entry.word_offset||cameraSource.camera_entry.dpsx_offset!=descriptor.entry.dpsx_offset){error="Actual runtime birth does not match qualified Camera source";return false;}
                for(unsigned bad=0;bad<3;++bad){
                    auto malformed=command.impl_->actor_pools;auto& badPool=NativeActorFramePrefixAccess::pools(malformed);
                    const auto at=std::size_t(command.impl_->actor_vm[42].slot-badPool.normal.base);
                    if(bad==0)badPool.normal.bytes[at+0xe4]^=1;
                    if(bad==1)badPool.normal.byte_known[at+0xd0]=0;
                    if(bad==2)badPool.normal.bytes[at+0x10]^=1;
                    NativeOwnedFloorObservation sentinel;sentinel.known=true;sentinel.revision=777;
                    if(observe_native_floor_world(command.impl_->actor_order_profile,command.impl_->actor_vm_profile,command.impl_->actor_source,command.impl_->scene.snapshot().base,malformed,command.impl_->actor_arena,command.impl_->static_receipts,command.impl_->dynamic_bindings,command.impl_->actor_vm,42,command.impl_->actor_vm[42].state,sentinel,error)||!sentinel.known||sentinel.revision!=777){error="Invalid floor owner observation not refused atomically";return false;}
                }
                error.clear();std::cout<<"OWNED_FLOOR_REFUSALS count=3 camera_source_matched=1\n";
                NpcFloorDomainProfile floorProfile;TerrainCollision terrain;TerrainError terrainError;
                if(!prepare_npc_floor_domain(originalGam,command.impl_->actor_source,floorProfile,error))return false;
                const auto terrainStatus=build_terrain_collision(command.impl_->actor_source,terrain,&terrainError);
                if(terrainStatus!=TerrainStatus::Ok){error="Owned floor terrain build refused stage="+std::string(terrainError.stage);return false;}
                NpcFloorDomainResult floorDomain;
                const auto floorAdmission=admit_npc_floor_domain(floorProfile,floorObservation.pool,floorObservation.query,floorDomain,error);
                if(floorAdmission!=NpcFloorDomainStatus::NoDynamicCandidates&&floorAdmission!=NpcFloorDomainStatus::DynamicGeometryRequired)return false;
                TerrainVerticalContacts staticFloor;
                const auto staticStatus=query_terrain_vertical(terrain,{floorObservation.query.probe,floorObservation.query.flags_9c,1024},staticFloor,&terrainError);
                if(staticStatus!=TerrainStatus::Ok){error="Owned static floor query refused";return false;}
                std::cout<<"OWNED_FLOOR_PREFLIGHT actors="<<floorObservation.pool.normal_actors.size()<<" visited="<<floorDomain.visited_actors<<" dynamic="<<floorDomain.geometry_candidates.size()<<" flags9c="<<floorObservation.query.flags_9c<<" a0="<<floorObservation.query.flags_a0<<" old_known="<<floorObservation.collision.known_bytes<<" pieces="<<staticFloor.tested_pieces<<" faces="<<staticFloor.tested_faces<<" below="<<staticFloor.floor_below_probe.found<<" above="<<staticFloor.floor_above_probe.found<<"\n";
                std::uint32_t rawHeight=0;
                for(unsigned b=0;b<4;++b){if(angularRegion.byte_known[angularAt+0xf8+b]!=1){error="Second C0 height source unknown";return false;}rawHeight|=std::uint32_t(angularRegion.bytes[angularAt+0xf8+b])<<(8*b);}
                std::int32_t signedHeight=0;std::memcpy(&signedHeight,&rawHeight,4);
                const auto bias=(angular.state.flags&0x200000u)?std::int32_t(signedHeight>=0?std::int64_t(signedHeight)/2:-((-std::int64_t(signedHeight)+1)/2)):1024;
                TerrainVerticalContacts secondContacts;
                if(query_terrain_vertical(terrain,{floorObservation.query.probe,floorObservation.query.flags_9c,bias},secondContacts,&terrainError)!=TerrainStatus::Ok){error="Actual second C0 readonly geometry refused";return false;}
                std::cout<<"SECOND_C0_OBSERVATION flags="<<floorObservation.query.flags_9c<<" a0="<<floorObservation.query.flags_a0<<" height="<<signedHeight<<" bias="<<bias<<" dynamic="<<floorDomain.geometry_candidates.size()<<" below="<<secondContacts.floor_below_probe.found<<" above="<<secondContacts.floor_above_probe.found<<" ceiling="<<secondContacts.ceiling_above_probe.found<<" pieces="<<secondContacts.tested_pieces<<" faces="<<secondContacts.tested_faces<<"\n";
                NativeOwnedWallObservation wallObservation;
                if(!observe_native_wall_world(command.impl_->camera_c6_profile,command.impl_->actor_order_profile,command.impl_->actor_vm_profile,command.impl_->actor_source,command.impl_->scene.snapshot().base,command.impl_->actor_pools,command.impl_->actor_arena,command.impl_->static_receipts,command.impl_->dynamic_bindings,command.impl_->actor_vm,42,angular.state,wallObservation,error))return false;
                TerrainWallContacts wallContacts;
                if(query_terrain_walls(terrain,wallObservation.query,wallContacts,&terrainError)!=TerrainStatus::Ok){error="Actual wall readonly terrain query refused";return false;}
                std::cout<<"WALL_CORRECTION sum="<<wallContacts.correction_sum[0]<<","<<wallContacts.correction_sum[1]<<","<<wallContacts.correction_sum[2]<<" average="<<wallContacts.average_correction[0]<<","<<wallContacts.average_correction[1]<<","<<wallContacts.average_correction[2]<<" penetration="<<wallContacts.penetration_sum<<" dominant="<<wallContacts.dominant_contact<<"\n";
                for(const auto& c:wallContacts.contacts)std::cout<<"WALL_CONTACT piece="<<c.piece<<" face="<<c.face<<" source="<<c.dpsx_offset<<" surface="<<unsigned(c.surface)<<" distance="<<c.plane_distance<<" penetration="<<c.penetration<<" correction="<<c.correction[0]<<","<<c.correction[1]<<","<<c.correction[2]<<"\n";
                std::cout<<"WALL_PREFLIGHT actors="<<wallObservation.domain_visited<<" dynamic="<<wallObservation.dynamic_candidates.size()<<" bypassed="<<wallObservation.dynamic_bypassed<<" flags="<<wallObservation.query.actor_flags<<" a0="<<wallObservation.query.interaction_flags<<" radius="<<wallObservation.query.radius<<" vertical="<<wallObservation.query.vertical_offset<<" contacts="<<wallContacts.contacts.size()<<" cells="<<wallContacts.tested_cells<<" pieces="<<wallContacts.tested_pieces<<" faces="<<wallContacts.tested_faces<<" previous="<<wallObservation.query.previous[0]<<","<<wallObservation.query.previous[1]<<","<<wallObservation.query.previous[2]<<" current="<<wallObservation.query.position[0]<<","<<wallObservation.query.position[1]<<","<<wallObservation.query.position[2]<<"\n";
                std::cout<<"OWNED_NEWBORN_EC_PREFIX executed="<<localCheckpoint.result.executed+childPrefix.result.executed<<" status="<<unsigned(childPrefix.result.status)<<" opcode="<<childPrefix.result.opcode<<" cursor="<<command.impl_->actor_vm[42].state.cursor<<" queued_list=0 order=0,1,42,2 frame=35D5C\n";
                const auto localBirth=std::find_if(command.impl_->dynamic_bindings.begin(),command.impl_->dynamic_bindings.end(),[](const auto& b){return b.runtime_id()==42;});
                std::uint32_t localRaw=0;
                if(localBirth==command.impl_->dynamic_bindings.end()||!read_word_arena_buffer(command.impl_->actor_vm_profile,command.impl_->actor_arena,NativeDynamicActorMembershipAccess::storage(*localBirth),9,localRaw,error)||localRaw!=std::uint32_t(command.impl_->actor_vm[42].state.locals[9])||command.impl_->actor_vm[42].state.local_kind[9]!=hp1_native::gameplay::ValueKind::Integer||command.impl_->actor_globals.value_kind[21]!=hp1_native::gameplay::ValueKind::Integer){error="Later reused local typed/arena composition differs";return false;}
                NativeLocalReferenceWorld refWorld{&command.impl_->actor_order_profile,&command.impl_->actor_vm_profile,&command.impl_->actor_pools,&command.impl_->actor_arena,&command.impl_->static_receipts,&command.impl_->dynamic_bindings,&command.impl_->actor_vm};
                QuantumLocalReferences refService{&refWorld,&command.impl_->local_reference_bank,42};std::int32_t token=0;std::uint32_t origin=0;
                if(!QuantumLocalReferences::reference(&refService,command.impl_->actor_vm[42].state,9,token,origin)||token!=1||origin!=8||command.impl_->local_reference_bank.handles.size()!=1){error="Local reference production not deduplicated";return false;}
                NativeLocalReferenceResolver refResolver{&refWorld,&command.impl_->local_reference_bank};std::uint32_t diagnostic=0;
                if(!NativeLocalReferenceResolver::encode(&refResolver,token,origin,diagnostic)||diagnostic!=NativeDynamicActorMembershipAccess::storage(*localBirth).raw_coordinate()+36){error="Local reference diagnostic encoding differs from actual allocation";return false;}
                auto staleBank=command.impl_->local_reference_bank;staleBank.handles[0].allocation_sequence^=1;NativeLocalReferenceResolver staleResolver{&refWorld,&staleBank};std::uint32_t sentinel=777;
                if(NativeLocalReferenceResolver::encode(&staleResolver,token,origin,sentinel)||sentinel!=777){error="Stale local allocation lease not refused";return false;}
                // Exercise the production local mutation service against the
                // actual dynamic allocation/arena lease, without publishing a fixture edit.
                const auto localBitwiseBefore=command.impl_->actor_vm[42].state;
                unsigned localBitwiseCases=0;
                for(const auto mask:{0u,1u,0xffffffffu,0x80000000u,0x7fffffffu,0xffffdfffu,0xffffbfffu,0x12345678u}){
                    for(const bool intersection:{false,true}){
                        auto candidate=localBitwiseBefore;const auto beforeBits=std::uint32_t(candidate.locals[9]);
                        const auto apply=intersection?&QuantumLocalReferences::and_word:&QuantumLocalReferences::or_word;
                        if(!apply(&refService,candidate,token,origin,mask)||std::uint32_t(candidate.locals[9])!=(intersection?(beforeBits&mask):(beforeBits|mask))||candidate.local_kind[9]!=hp1_native::gameplay::ValueKind::Integer){error="Actual local bitwise lease mutation differs";return false;}
                        for(unsigned i=0;i<candidate.local_count;++i)if(i!=9&&candidate.locals[i]!=localBitwiseBefore.locals[i]){error="Local bitwise mutation changed unrelated local";return false;}
                        ++localBitwiseCases;
                    }
                }
                {
                    auto candidate=localBitwiseBefore;QuantumLocalReferences staleService{&refWorld,&staleBank,42};
                    QuantumLocalReferences foreignService{&refWorld,&command.impl_->local_reference_bank,0};
                    auto generationBank=command.impl_->local_reference_bank;++generationBank.generation;QuantumLocalReferences generationService{&refWorld,&generationBank,42};
                    for(auto* badService:{&staleService,&foreignService,&generationService}){
                        if(QuantumLocalReferences::and_word(badService,candidate,token,origin,0)||candidate.locals!=localBitwiseBefore.locals){error="Invalid local lease AND was not atomic";return false;}
                        ++localBitwiseCases;
                    }
                    if(QuantumLocalReferences::or_word(&refService,candidate,token,origin+1,0xffffffffu)||candidate.locals!=localBitwiseBefore.locals){error="Wrong local origin OR was not atomic";return false;}
                    ++localBitwiseCases;
                    candidate.local_kind[9]=hp1_native::gameplay::ValueKind::ActorReference;
                    if(QuantumLocalReferences::and_word(&refService,candidate,token,origin,0)||candidate.locals!=localBitwiseBefore.locals){error="Noninteger local AND was not atomic";return false;}
                    ++localBitwiseCases;
                }
                std::cout<<"OWNED_LOCAL_BITWISE cases="<<localBitwiseCases<<" stale_foreign_generation_origin_typed_refuse=1 original_lease=1 fixture_edits_published=0\n";
                {
                    const auto& contextFixtureProfile=command.impl_->animation_context_profile; // Same cached source profile; source-copy deletion remains supported.
                    auto contextPools=command.impl_->actor_pools;auto contextWorld=refWorld;contextWorld.pools=&contextPools;
                    NativeActorAnimationContextBank contexts;std::string contextWhy;const auto contextSlot=command.impl_->actor_vm[42].slot;
                    const auto oldBytes=contextPools.snapshot().normal.bytes,oldKnown=contextPools.snapshot().normal.byte_known;
                    if(!apply_native_actor_animation_mask(contextFixtureProfile,contextWorld,contextPools,contexts,42,contextSlot,0x9000,contextWhy)||contexts.entries.size()!=1){error="Actual animation mask owner allocation failed: "+contextWhy;return false;}
                    OwnedActorAnimationContext observed;
                    if(!snapshot_native_actor_animation_context(contextWorld,contexts,42,contextSlot,observed,contextWhy)||!observed.source_word_0c.known||observed.source_word_0c.value!=0xfffffe00u||observed.primary_frame.known||observed.primary_fraction.known){error="Actual animation mask knownness differs";return false;}
                    const auto contextOffset=std::size_t(contextSlot-contextPools.snapshot().normal.base)+0x144;
                    for(std::size_t b=0;b<oldBytes.size();++b)if(contextPools.snapshot().normal.bytes[b]!=oldBytes[b]||contextPools.snapshot().normal.byte_known[b]!=(b>=contextOffset&&b<contextOffset+4?0:oldKnown[b])){error="Animation owner changed unrelated pool bytes/knownness";return false;}
                    // Explicit retained-state fixture, never published to the world.
                    contexts.entries[0].context.primary_frame={true,0x12345678};contexts.entries[0].context.primary_fraction={true,317};
                    if(!apply_native_actor_animation_mask(contextFixtureProfile,contextWorld,contextPools,contexts,42,contextSlot,0xffffffffu,contextWhy)||contexts.entries.size()!=1||contexts.entries[0].capacity.reservations!=1||!contexts.entries[0].context.primary_frame.known||contexts.entries[0].context.primary_frame.value!=0x12345678||contexts.entries[0].context.primary_fraction.value!=317||contexts.entries[0].context.source_word_0c.value!=0){error="Retained native animation context was reset/reallocated";return false;}
                    for(unsigned bad=0;bad<5;++bad){
                        auto rejected=contexts;auto rejectedPools=contextPools;auto rejectedWorld=contextWorld;rejectedWorld.pools=&rejectedPools;
                        if(bad==0)++rejected.generation;
                        if(bad==1)rejected.entries[0].lease.allocation_sequence^=1;
                        if(bad==2)rejectedWorld.pools=&contextPools;
                        if(bad==3)NativeActorFramePrefixAccess::pools(rejectedPools).normal.byte_known[contextOffset]=1;
                        if(bad==4)rejected.entries[0].context.allocation=ActorAnimationContextAllocation::Unknown;
                        const auto countBefore=rejected.call_sequence;const auto maskBefore=rejected.entries[0].context.source_word_0c.value;
                        const auto beforePool=rejectedPools.snapshot();
                        if(apply_native_actor_animation_mask(contextFixtureProfile,rejectedWorld,rejectedPools,rejected,42,contextSlot,0,contextWhy)||rejected.call_sequence!=countBefore||rejected.entries[0].context.source_word_0c.value!=maskBefore||rejectedPools.snapshot().normal.bytes!=beforePool.normal.bytes||rejectedPools.snapshot().normal.byte_known!=beforePool.normal.byte_known){error="Animation context invalid owner/knownness refusal was not atomic";return false;}
                    }
                    {
                        const auto& currentScene=command.impl_->scene.snapshot();
                        const auto clip=std::find_if(currentScene.animations.begin(),currentScene.animations.end(),[](const auto& a){return a.header&&a.frame_gate==0;});
                        QuantumBaseAnimation7D transition{&command.impl_->camera_c6_profile,&contextWorld,&currentScene,&command.impl_->actor_source,&contextPools,42,contextSlot,{}};
                        transition.animation_profile=&contextFixtureProfile;transition.animation_contexts=&contexts;
                        auto pending=command.impl_->actor_vm[42].state;
                        const auto beforeNull=contextPools.snapshot().normal.bytes;const auto beforeNullKnown=contextPools.snapshot().normal.byte_known;const auto beforeNullSequence=contexts.call_sequence;
                        if(!QuantumBaseAnimation7D::transition1ed(&transition,pending,0)||contexts.call_sequence!=beforeNullSequence||contextPools.snapshot().normal.bytes!=beforeNull||contextPools.snapshot().normal.byte_known!=beforeNullKnown){error="1ED NULL touched context/pool";return false;}
                        if(clip!=currentScene.animations.end()){
                        auto& region=NativeActorFramePrefixAccess::pools(contextPools).normal;const auto actorAt=std::size_t(contextSlot-region.base);
                        const auto put=[&](unsigned field,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){region.bytes[actorAt+field+b]=std::uint8_t(value>>(8*b));region.byte_known[actorAt+field+b]=1;}};
                        put(0x138,4,currentScene.base+clip->header);put(0x13c,4,123);put(0x140,2,77);put(0x142,2,12);
                        const auto primaryBefore=contexts.entries[0].context.primary_frame.value;
                        if(!QuantumBaseAnimation7D::transition1ed(&transition,pending,clip->header)||contexts.entries.size()!=1||contexts.entries[0].capacity.reservations!=1){error="1ED actual retained writer refused: "+transition.refusal;return false;}
                        const auto& written=contexts.entries[0].context;
                        if(written.secondary.kind!=ActorAnimationLayerReference::Kind::ArchiveClip||written.secondary.source_header!=clip->header||!written.secondary_frame.known||written.secondary_frame.value!=123||written.secondary_rate.value!=77||written.secondary_fraction.value!=12||written.blend_weight.value!=4096||written.primary_frame.value!=primaryBefore||written.source_word_0c.value!=0||(pending.flags&0x30008u)!=0x30008u||callback_read(region.bytes,actorAt+0x13c,4)!=0||callback_read(region.bytes,actorAt+0x140,2)!=4096||callback_read(region.bytes,actorAt+0x142,2)!=0){error="1ED retained previous clip/clock/mask aliases differ";return false;}
                        auto foreign=transition;foreign.slot+=4;const auto oldSequence=contexts.call_sequence;const auto oldPool=contextPools.snapshot().normal.bytes;
                        if(QuantumBaseAnimation7D::transition1ed(&foreign,pending,clip->header)||contexts.call_sequence!=oldSequence||contextPools.snapshot().normal.bytes!=oldPool){error="1ED foreign actor mutated state";return false;}
                        auto freshPools=command.impl_->actor_pools;auto freshWorld=contextWorld;freshWorld.pools=&freshPools;NativeActorAnimationContextBank freshBank;
                        auto fresh=transition;fresh.world=&freshWorld;fresh.pools=&freshPools;fresh.animation_contexts=&freshBank;
                        const auto freshBefore=freshPools.snapshot().normal;const auto freshAt=std::size_t(contextSlot-freshBefore.base);const bool frameKnown=callback_bytes_known(freshBefore.bytes,freshBefore.byte_known,freshAt+0x13c,4);
                        if(!QuantumBaseAnimation7D::transition1ed(&fresh,pending,clip->header)||freshBank.entries.size()!=1||freshBank.entries[0].capacity.reservations!=1||freshBank.entries[0].context.secondary_frame.known!=frameKnown||!native_context_pointer_matches(freshPools.snapshot(),contextSlot,true)){error="1ED fresh context/unknown field provenance differs: "+fresh.refusal;return false;}
                        std::cout<<"OWNED_ANIMATION_TRANSITION null_unchanged=1 retained_capture=1 fresh_context=1 unknown_preserved=1 foreign_refused=1 same_bank=1 fixture_published=0\n";
                        }else{
                            auto foreign=transition;foreign.slot+=4;const auto oldSequence=contexts.call_sequence;const auto oldPool=contextPools.snapshot().normal.bytes;
                            if(QuantumBaseAnimation7D::transition1ed(&foreign,pending,1)||QuantumBaseAnimation7D::transition1ed(&transition,pending,1)||contexts.call_sequence!=oldSequence||contextPools.snapshot().normal.bytes!=oldPool){error="1ED unavailable-resource/foreign refusal changed state";return false;}
                            std::cout<<"OWNED_ANIMATION_TRANSITION null_unchanged=1 retained_capture=0 fresh_context=0 foreign_refused=1 unavailable_resource_refused=1 available_zero_stream_clips=0 fixture_published=0\n";
                        }
                    }
                    std::cout<<"OWNED_ANIMATION_MASK cases=8 current_dynamic_lease=1 retained_frames_preserved=1 no_source_pointer_fabricated=1 fixture_edits_published=0\n";
                }
                const auto pointerBefore=command.impl_->actor_vm[42];auto pointerAfter=pointerBefore.state;
                if(pointerAfter.stack_size>=20){error="Local persistence fixture stack unavailable";return false;}
                const auto pointerSlot=pointerAfter.stack_size++;pointerAfter.stack[pointerSlot]=token;pointerAfter.stack_kind[pointerSlot]=hp1_native::gameplay::ValueKind::ActorLocalReference;pointerAfter.stack_script[pointerSlot]=origin;
                NativeActorVmSnapshot pointerCommit;
                if(!command.commit_actor_vm(pointerBefore,pointerAfter,sequence+8,pointerCommit,error)||pointerCommit.state.stack_kind[pointerSlot]!=hp1_native::gameplay::ValueKind::ActorLocalReference||!read_word_arena_buffer(command.impl_->actor_vm_profile,command.impl_->actor_arena,NativeDynamicActorMembershipAccess::storage(*localBirth),unsigned(pointerBefore.state.local_count+pointerSlot),localRaw,error)||localRaw!=diagnostic){error="Persistent typed local reference writeback differs";return false;}
                NativeActorVmSnapshot pointerRestore;
                if(!command.commit_actor_vm(pointerCommit,pointerBefore.state,sequence+9,pointerRestore,error))return false;
                std::cout<<"OWNED_LOCAL_REFERENCE local9="<<command.impl_->actor_vm[42].state.locals[9]<<" global21="<<command.impl_->actor_globals.values[21]<<" token=1 deduplicated=1 stale_refused=1 persisted=1 early_checkpoint_verified=1\n";
            }
            {
                // Explicit lifetime/writeback fixture on clones of this real world.
                // It does not replace actual second-frame execution below.
                auto refPools=command.impl_->actor_pools;auto refArena=command.impl_->actor_arena;auto refStates=command.impl_->actor_vm;
                NativeActorReferenceBank bank;
                NativeLocalReferenceWorld world{&command.impl_->actor_order_profile,&command.impl_->actor_vm_profile,&refPools,&refArena,&command.impl_->static_receipts,&command.impl_->dynamic_bindings,&refStates};
                const auto caller=refStates[42].slot,target=refStates[0].slot;
                auto& raw=NativeActorFramePrefixAccess::pools(refPools);const auto at=std::size_t(caller-raw.normal.base)+0xdc;
                const auto putCursor=[&](std::uint32_t value){for(unsigned b=0;b<4;++b){raw.normal.bytes[at+b]=std::uint8_t(value>>(8*b));raw.normal.byte_known[at+b]=1;}};
                putCursor(target);QuantumActorReferences service{&world,&bank,caller,sequence+11,&refPools,&refStates};
                std::int32_t token=0;std::uint32_t origin=0,diagnostic=0;
                if(!QuantumActorReferences::reference(&service,refStates[42].state,token,origin)||token!=1||origin!=129||bank.handles.size()!=1||
                   !QuantumActorReferences::reference(&service,refStates[42].state,token,origin)||bank.handles.size()!=1){error="Actor-reference real lease/dedup differs";return false;}
                NativeActorReferenceResolver encoder{&world,&bank};
                bool present=false;
                if(!QuantumActorReferences::truth(&service,token,origin,present)||!present||!QuantumActorReferences::store_cursor(&service,token,origin)||!NativeActorReferenceResolver::encode(&encoder,token,origin,diagnostic)||diagnostic!=target){error="Actor-reference actual lease encoding differs";return false;}
                auto stale=bank;stale.handles[0].allocation_sequence^=1;NativeActorReferenceResolver staleEncoder{&world,&stale};diagnostic=777;
                if(NativeActorReferenceResolver::encode(&staleEncoder,token,origin,diagnostic)||diagnostic!=777||NativeActorReferenceResolver::encode(&encoder,token,8,diagnostic)||NativeActorReferenceResolver::encode(&encoder,999,origin,diagnostic)){error="Forged actor reference not refused";return false;}
                const auto before=refStates[42];auto after=before.state;const auto stack=after.stack_size;
                if(stack>=hp1_native::gameplay::max_stack){error="Actor-reference fixture stack full";return false;}
                after.stack[stack]=token;after.stack_kind[stack]=hp1_native::gameplay::ValueKind::ActorReference;after.stack_script[stack]=origin;++after.stack_size;
                NativeReferenceResolver refs{{&command.impl_->templates,&command.impl_->template_references,before.generation},{&command.impl_->actor_vm_profile,&refArena,&command.impl_->arena_references,before.generation},{&command.impl_->global_references,before.generation}};refs.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
                NativeLocalReferenceResolver local{&world,&command.impl_->local_reference_bank};refs.local_user=&local;refs.local_encoder=&NativeLocalReferenceResolver::encode;
                refs.actor_user=&encoder;refs.actor_encoder=&NativeActorReferenceResolver::encode_historical;refs.actor_field_encoder=&NativeActorReferenceResolver::encode_field;refs.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;refs.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
                const auto birth=std::find_if(command.impl_->dynamic_bindings.begin(),command.impl_->dynamic_bindings.end(),[](const auto& b){return b.runtime_id()==42;});
                NativeActorVmSnapshot committed;NativeActorVmWritebackCall write{sequence+10,&refs,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
                if(birth==command.impl_->dynamic_bindings.end()||!commit_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,*birth,before,after,write,refPools,refArena,committed,error)){return false;}
                refStates[42]=committed;
                if(!read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,NativeDynamicActorMembershipAccess::storage(*birth),unsigned(before.state.local_count+stack),diagnostic,error)||diagnostic!=target||committed.state.stack_kind[stack]!=hp1_native::gameplay::ValueKind::ActorReference){error="Typed actor reference persistent diagnostic differs";return false;}
                const auto targetFlags=refStates[0].state.flags_a0;auto executing=committed.state;
                if(!QuantumActorReferences::clear_flags(&service,executing,token,origin)||refStates[0].state.flags_a0!=(targetFlags&0xfffeff7fu)||callback_read(refPools.snapshot().normal.bytes,std::size_t(target-refPools.snapshot().normal.base)+0xa0,4)!=refStates[0].state.flags_a0){error="Actor-reference target pool/typed aliases differ";return false;}
                putCursor(caller);if(!QuantumActorReferences::reference(&service,executing,token,origin)||token!=2){error="Self actor reference differs";return false;}
                const auto selfPool=refPools.snapshot().normal.bytes;executing.flags_a0=0xffffffffu;
                if(!QuantumActorReferences::clear_flags(&service,executing,token,origin)||executing.flags_a0!=0xfffeff7fu||refPools.snapshot().normal.bytes!=selfPool){error="Self target damaged writeback preimage";return false;}
                putCursor(0);if(!QuantumActorReferences::reference(&service,executing,token,origin)||token!=0||!NativeActorReferenceResolver::encode(&encoder,token,origin,diagnostic)||diagnostic!=0||!QuantumActorReferences::truth(&service,token,origin,present)||present||!QuantumActorReferences::store_cursor(&service,token,origin)||QuantumActorReferences::clear_flags(&service,executing,token,origin)){error="Typed null actor reference differs";return false;}
                diagnostic=777;
                if(NativeReferenceResolver::encode_actor_field(&refs,1,actor_field_word_origin,diagnostic)||diagnostic!=777){error="Actor capability reinterpreted as unissued field capability";return false;}
                putCursor(target);QuantumActorFieldWords fieldWords{&service};std::int32_t fieldToken=0;std::uint32_t fieldOrigin=0;
                const auto fieldAt=std::size_t(target-refPools.snapshot().normal.base)+0x15c;
                const auto oldField=callback_read(refPools.snapshot().normal.bytes,fieldAt,4);
                auto& fieldKnown=NativeActorFramePrefixAccess::pools(refPools).normal.byte_known;const auto knownBefore=fieldKnown[fieldAt];fieldKnown[fieldAt]=0;
                if(!QuantumActorFieldWords::reference(&fieldWords,refStates[42].state,28,fieldToken,fieldOrigin)||fieldToken!=1||fieldOrigin!=actor_field_word_origin||bank.handles.size()!=2||bank.field_words.size()!=1||QuantumActorFieldWords::or_word(&fieldWords,fieldToken,fieldOrigin,0)||callback_read(refPools.snapshot().normal.bytes,fieldAt,4)!=oldField||fieldKnown[fieldAt]!=0){error="Actor-field borrow unknown read/atomic refusal differs";return false;}
                if(!QuantumActorFieldWords::reference(&fieldWords,refStates[42].state,28,fieldToken,fieldOrigin)||fieldToken!=1||bank.field_words.size()!=1){error="Actor-field same lease not deduplicated";return false;}
                fieldKnown[fieldAt]=knownBefore;diagnostic=0;
                if(!NativeReferenceResolver::encode_actor_field(&refs,fieldToken,fieldOrigin,diagnostic)||diagnostic!=target+0x15c){error="Actor-field lease diagnostic differs";return false;}
                const auto fieldBefore=refStates[42];auto fieldAfter=fieldBefore.state;const auto fieldStack=fieldAfter.stack_size;
                if(fieldStack>=hp1_native::gameplay::max_stack){error="Actor-field fixture stack full";return false;}
                fieldAfter.stack[fieldStack]=fieldToken;fieldAfter.stack_kind[fieldStack]=hp1_native::gameplay::ValueKind::ActorFieldWordReference;fieldAfter.stack_script[fieldStack]=fieldOrigin;++fieldAfter.stack_size;
                NativeActorVmSnapshot fieldCommitted;write.sequence=sequence+12;
                if(!commit_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,*birth,fieldBefore,fieldAfter,write,refPools,refArena,fieldCommitted,error)||!read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,NativeDynamicActorMembershipAccess::storage(*birth),unsigned(fieldBefore.state.local_count+fieldStack),diagnostic,error)||diagnostic!=target+0x15c||fieldCommitted.state.stack_kind[fieldStack]!=hp1_native::gameplay::ValueKind::ActorFieldWordReference){error="Actor-field typed persistent writeback differs";return false;}
                refStates[42]=fieldCommitted;
                if(!QuantumActorFieldWords::or_word(&fieldWords,fieldToken,fieldOrigin,0x80000001u)||callback_read(refPools.snapshot().normal.bytes,fieldAt,4)!=(oldField|0x80000001u)){error="Actor-field OR current canonical15C differs";return false;}
                auto staleFieldBank=bank;staleFieldBank.field_words[0].actor.allocation_sequence^=1;NativeActorReferenceResolver staleFieldEncoder{&world,&staleFieldBank};diagnostic=777;
                if(NativeActorReferenceResolver::encode_field(&staleFieldEncoder,fieldToken,fieldOrigin,diagnostic)||diagnostic!=777){error="Stale actor-field lease admitted";return false;}
                const auto fieldBytes=refPools.snapshot().normal.bytes;
                if(QuantumActorFieldWords::or_word(&fieldWords,fieldToken,129,1)||QuantumActorFieldWords::or_word(&fieldWords,999,fieldOrigin,1)||refPools.snapshot().normal.bytes!=fieldBytes){error="Actor-field forged capability not atomic";return false;}
                std::uint32_t eventOwner=UINT32_MAX;
                for(std::uint32_t candidate=0;candidate<command.impl_->static_receipts.size();++candidate){
                    NativeActorReferenceLease lease;
                    if((command.impl_->actor_source.actors[candidate].triggers&255u)>=2&&candidate<refStates.size()&&lease_native_actor_reference(world,refStates[candidate].slot,lease)){eventOwner=candidate;break;}
                }
                if(eventOwner==UINT32_MAX){
                    for(const auto& candidate:command.impl_->dynamic_bindings){
                        NativeActorReferenceLease lease;const auto id=candidate.runtime_id();
                        if(NativeDynamicActorMembershipAccess::trigger_count(candidate)>=2&&id<refStates.size()&&lease_native_actor_reference(world,refStates[id].slot,lease)){eventOwner=id;break;}
                    }
                }
                if(eventOwner==UINT32_MAX){error="Trigger-event fixture has no live two-slot source";return false;}
                WordArenaAllocation eventAllocation;WordArenaBuffer eventStorage;std::uint32_t eventFirst=0;
                if(eventOwner<command.impl_->static_receipts.size()){
                    const auto& receipt=command.impl_->static_receipts[eventOwner];eventAllocation=receipt.allocation;eventStorage=receipt.storage;
                    eventFirst=(command.impl_->actor_source.actors[eventOwner].locals&65535u)+20;
                }else{
                    const auto eventBirth=std::find_if(command.impl_->dynamic_bindings.begin(),command.impl_->dynamic_bindings.end(),[&](const auto& b){return b.runtime_id()==eventOwner;});
                    if(eventBirth==command.impl_->dynamic_bindings.end()){return false;}
                    eventAllocation=NativeDynamicActorMembershipAccess::allocation(*eventBirth);eventStorage=NativeDynamicActorMembershipAccess::storage(*eventBirth);
                    eventFirst=NativeDynamicActorMembershipAccess::local_count(*eventBirth)+20;
                }
                const auto eventSlot=refStates[eventOwner].slot;putCursor(eventSlot);
                if(!QuantumActorReferences::reference(&service,refStates[42].state,token,origin)){error="Event target real actor reference unavailable";return false;}
                auto& eventPool=NativeActorFramePrefixAccess::pools(refPools);const auto eventAt=std::size_t(eventSlot-eventPool.normal.base);
                const auto eventFlags=callback_read(eventPool.normal.bytes,eventAt+0x9c,4)|0x100u;
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0x9c+b]=std::uint8_t(eventFlags>>(8*b));eventPool.normal.byte_known[eventAt+0x9c+b]=1;}refStates[eventOwner].state.flags=eventFlags;
                constexpr std::uint32_t eventCode=0xc0deffffu;
                if(!store_native_trigger_words(command.impl_->actor_vm_profile,refPools,refArena,eventAllocation,eventStorage,eventFirst,{8,eventCode,0x12345678u,0xffffffffu},error)||
                   !store_native_trigger_words(command.impl_->actor_vm_profile,refPools,refArena,eventAllocation,eventStorage,eventFirst+4,{8,eventCode,0x87654321u,7},error)){return false;}
                QuantumActorTriggerEvent eventService{&service,&command.impl_->actor_source,&refArena,0,0,{}};
                std::uint32_t counter0=99,counter1=99;
                if(!QuantumActorTriggerEvent::notify(&eventService,token,origin,eventCode)||eventService.increments<2||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+3,counter0,error)||counter0!=0||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+7,counter1,error)||counter1!=8){error="Actual owned arena event multimatch/counter wrap differs";return false;}
                const auto eventMemory=refArena.snapshot().bytes;const auto eventRevision=refArena.snapshot().last_sequence;
                const auto oldAlias=callback_read(eventPool.normal.bytes,eventAt+0xa8,4);
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa8+b]=std::uint8_t((oldAlias+4u)>>(8*b));}
                if(QuantumActorTriggerEvent::notify(&eventService,token,origin,eventCode)||refArena.snapshot().bytes!=eventMemory||refArena.snapshot().last_sequence!=eventRevision){error="Wrong trigger array alias modified owned counters";return false;}
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa8+b]=std::uint8_t(oldAlias>>(8*b));}
                // Bounded verification clone only; never seeds the live game world.
                QuantumActorBroadcastEvent broadcastFixture{&world,&command.impl_->actor_source,&refPools,&refArena,0,0,{}};
                const auto oldA0=callback_read(eventPool.normal.bytes,eventAt+0xa0,4);
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa0+b]=0;}
                if(!QuantumActorBroadcastEvent::notify(&broadcastFixture,0,eventCode)||broadcastFixture.increments!=2||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+3,counter0,error)||counter0!=1||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+7,counter1,error)||counter1!=9){error="Owned broadcast current mixed-order counters differ";return false;}
                auto& badArena=const_cast<WordArenaSnapshot&>(refArena.snapshot());
                const auto badAt=std::size_t(eventStorage.raw_coordinate()-badArena.base)+4ull*(eventFirst+4);
                const auto oldKnown=badArena.byte_known[badAt];badArena.byte_known[badAt]=0;
                const auto broadcastBytes=badArena.bytes,broadcastKnown=badArena.byte_known;const auto broadcastRevision=badArena.last_sequence;
                if(QuantumActorBroadcastEvent::notify(&broadcastFixture,0,eventCode)||badArena.bytes!=broadcastBytes||badArena.byte_known!=broadcastKnown||badArena.last_sequence!=broadcastRevision){error="Late owned broadcast unknown published earlier counter";return false;}
                badArena.byte_known[badAt]=oldKnown;
                const auto aliasBytes=badArena.bytes,aliasKnown=badArena.byte_known;
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa8+b]=std::uint8_t((oldAlias+4u)>>(8*b));}
                if(QuantumActorBroadcastEvent::notify(&broadcastFixture,0,eventCode)||badArena.bytes!=aliasBytes||badArena.byte_known!=aliasKnown){error="Wrong owned broadcast array alias admitted";return false;}
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa8+b]=std::uint8_t(oldAlias>>(8*b));eventPool.normal.bytes[eventAt+0xa0+b]=std::uint8_t(oldA0>>(8*b));}
                auto foreignWorld=world;auto foreignArena=refArena;foreignWorld.arena=&foreignArena;
                broadcastFixture.world=&foreignWorld;
                if(QuantumActorBroadcastEvent::notify(&broadcastFixture,0,eventCode)||badArena.bytes!=aliasBytes){error="Foreign owned broadcast arena admitted";return false;}
                QuantumActorBroadcastEvent filteredFixture{&world,&command.impl_->actor_source,&refPools,&refArena,0,0,{}};
                auto filteredSelf=refStates[eventOwner].state;filteredSelf.flags|=0x100u;filteredSelf.flags_a0=0;
                filteredFixture.caller=eventSlot;filteredFixture.executing=&filteredSelf;
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa0+b]=std::uint8_t(0x18000u>>(8*b));}
                if(!QuantumActorBroadcastEvent::notify_filtered(&filteredFixture,0,eventCode)||filteredFixture.increments!=2||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+3,counter0,error)||counter0!=2||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,eventStorage,eventFirst+7,counter1,error)||counter1!=10||callback_read(eventPool.normal.bytes,eventAt+0xa0,4)!=0x18000u){error="Filtered broadcast ignored pending self flags or changed canonical preimage";return false;}
                filteredSelf.flags_a0=0x880u;const auto filteredBytes=refArena.snapshot().bytes;
                if(!QuantumActorBroadcastEvent::notify_filtered(&filteredFixture,0,eventCode)||refArena.snapshot().bytes!=filteredBytes){error="Filtered broadcast0880 gate admitted counters";return false;}
                for(unsigned b=0;b<4;++b){eventPool.normal.bytes[eventAt+0xa0+b]=std::uint8_t(oldA0>>(8*b));}
                std::cout<<"OWNED_FILTERED_BROADCAST pending_self=1 increments=2 preimage_preserved=1 gate0880=1\n";
                const std::uint32_t wpOwner=42;
                if(command.impl_->actor_source.waypoints.empty()||refStates[wpOwner].state.local_count<=9){error="Waypoint persistence fixture lacks actual dynamic local9";return false;}
                encoder.scene=&command.impl_->scene.snapshot();encoder.level=&command.impl_->actor_source;
                QuantumActorReferences wpActors{&world,&bank,refStates[wpOwner].slot,sequence+13,&refPools,&refStates};
                QuantumActorWaypointLinkBackup waypointService{&wpActors,encoder.scene,encoder.level};
                auto waypointBefore=refStates[wpOwner];auto waypointAfter=waypointBefore.state;
                const auto waypointRaw=encoder.scene->base+encoder.level->waypoints.front().offset;
                waypointAfter.link_field_1c=waypointRaw;std::int32_t waypointToken=0;std::uint32_t waypointOrigin=0;
                if(!QuantumActorWaypointLinkBackup::reference(&waypointService,waypointAfter,waypointToken,waypointOrigin)||waypointToken<=0||bank.waypoints.size()!=1){error="Owned waypoint reference mint failed";return false;}
                waypointAfter.link_field_1c=waypointBefore.state.link_field_1c;
                waypointAfter.locals[9]=waypointToken;waypointAfter.local_kind[9]=hp1_native::gameplay::ValueKind::WaypointReference;waypointAfter.local_script[9]=waypointOrigin;
                const auto wpStack=waypointAfter.stack_size;
                if(wpStack>=hp1_native::gameplay::max_stack){return false;}
                waypointAfter.stack[wpStack]=waypointToken;waypointAfter.stack_kind[wpStack]=hp1_native::gameplay::ValueKind::WaypointReference;waypointAfter.stack_script[wpStack]=waypointOrigin;++waypointAfter.stack_size;
                NativeActorVmSnapshot waypointCommitted;write.sequence=sequence+13;
                WordArenaBuffer wpStorage;bool wpCommitted=false;
                if(wpOwner<command.impl_->static_receipts.size()){const auto& receipt=command.impl_->static_receipts[wpOwner];wpStorage=receipt.storage;wpCommitted=commit_native_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,encoder.scene->base,receipt,waypointBefore,waypointAfter,write,refPools,refArena,waypointCommitted,error);}
                else{const auto wpBirth=std::find_if(command.impl_->dynamic_bindings.begin(),command.impl_->dynamic_bindings.end(),[&](const auto& b){return b.runtime_id()==wpOwner;});if(wpBirth==command.impl_->dynamic_bindings.end()){return false;}wpStorage=NativeDynamicActorMembershipAccess::storage(*wpBirth);wpCommitted=commit_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,*wpBirth,waypointBefore,waypointAfter,write,refPools,refArena,waypointCommitted,error);}
                if(!wpCommitted||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,wpStorage,9,diagnostic,error)||diagnostic!=waypointRaw||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,wpStorage,unsigned(waypointBefore.state.local_count+wpStack),diagnostic,error)||diagnostic!=waypointRaw||waypointCommitted.state.local_kind[9]!=hp1_native::gameplay::ValueKind::WaypointReference){error="Owned waypoint local/stack common persistence failed: "+error;return false;}
                refStates[wpOwner]=waypointCommitted;
                if(!QuantumActorWaypointLinkBackup::store(&waypointService,waypointAfter,waypointToken,waypointOrigin)||waypointAfter.link_field_1c!=waypointRaw){error="Owned waypoint restore failed";return false;}
                const auto oldWaypointOwner=bank.waypoint_owner;bank.waypoint_owner^=1;diagnostic=777;
                if(NativeActorReferenceResolver::encode_waypoint(&encoder,waypointToken,waypointOrigin,diagnostic)||diagnostic!=777){error="Foreign waypoint registry owner admitted";return false;}bank.waypoint_owner=oldWaypointOwner;
                auto bookWord=std::find_if(eventPool.shared_words.begin(),eventPool.shared_words.end(),[](const auto& w){return w[0]==0x78a2c;});
                if(bookWord==eventPool.shared_words.end()){error="Owned book binding unavailable";return false;}const auto oldBook=(*bookWord)[1];
                (*bookWord)[1]=target;std::int32_t bookToken=777;std::uint32_t bookOrigin=777;
                if(!QuantumActorReferences::reference_book(&service,refStates[42].state,bookToken,bookOrigin)||bookToken!=1||bookOrigin!=129||bank.handles.size()!=2){error="Owned book binding did not reuse exact existing actor lease";return false;}
                (*bookWord)[1]=0;
                if(!QuantumActorReferences::reference_book(&service,refStates[42].state,bookToken,bookOrigin)||bookToken!=0||bookOrigin!=129||bank.handles.size()!=2){error="Owned book binding typed null differs";return false;}
                (*bookWord)[1]=target+4;bookToken=777;bookOrigin=777;const auto bookHandles=bank.handles.size();
                if(QuantumActorReferences::reference_book(&service,refStates[42].state,bookToken,bookOrigin)||bookToken!=777||bookOrigin!=777||bank.handles.size()!=bookHandles){error="Foreign book binding minted a handle";return false;}(*bookWord)[1]=oldBook;
                (*bookWord)[1]=target;std::int32_t bookPosition=777;
                if(!QuantumActorReferences::book_field(&service,refStates[42].state,1,bookPosition)||std::uint32_t(bookPosition)!=callback_read(eventPool.normal.bytes,std::size_t(target-eventPool.normal.base)+0x34,4)){error="Owned book actor raw position read differs";return false;}
                const auto bookPositionAt=std::size_t(target-eventPool.normal.base)+0x34;const auto oldBookKnown=eventPool.normal.byte_known[bookPositionAt];eventPool.normal.byte_known[bookPositionAt]=0;bookPosition=777;
                if(QuantumActorReferences::book_field(&service,refStates[42].state,1,bookPosition)||bookPosition!=777){error="Unknown owned book position published a value";return false;}eventPool.normal.byte_known[bookPositionAt]=oldBookKnown;(*bookWord)[1]=oldBook;
                (*bookWord)[1]=caller;auto selfBookState=refStates[42].state;const auto selfBookAt=std::size_t(caller-eventPool.normal.base)+0x34;const auto selfBookRaw=callback_read(eventPool.normal.bytes,selfBookAt,4);
                selfBookState.position_q12[0]^=0x12345678;
                if(!QuantumActorReferences::book_field(&service,selfBookState,1,bookPosition)||bookPosition!=selfBookState.position_q12[0]||callback_read(eventPool.normal.bytes,selfBookAt,4)!=selfBookRaw){error="Self bound book field ignored pending executing pose or changed preimage";return false;}(*bookWord)[1]=oldBook;
                std::cout<<"OWNED_BOOK_POSITION current_binding=1 raw_word=1 unknown_refused=1 self_staged=1\n";
                auto rootWord=std::find_if(eventPool.shared_words.begin(),eventPool.shared_words.end(),[](const auto& w){return w[0]==0x78a1c;});
                if(rootWord==eventPool.shared_words.end()){error="Owned root binding unavailable";return false;}const auto oldRoot=(*rootWord)[1];(*rootWord)[1]=target;
                if(!QuantumActorReferences::reference_root(&service,refStates[42].state,bookToken,bookOrigin)||bookToken!=1||bookOrigin!=129||bank.handles.size()!=2){error="Root binding current shared lease differs";return false;}(*rootWord)[1]=0;
                if(!QuantumActorReferences::reference_root(&service,refStates[42].state,bookToken,bookOrigin)||bookToken!=0||bookOrigin!=129){error="Root binding typedNULL differs";return false;}(*rootWord)[1]=oldRoot;
                auto cameraWord=std::find_if(eventPool.shared_words.begin(),eventPool.shared_words.end(),[](const auto& w){return w[0]==0x78a28;});
                if(cameraWord==eventPool.shared_words.end()){error="Owned camera binding unavailable";return false;}const auto oldCamera=(*cameraWord)[1];(*cameraWord)[1]=target;
                auto cameraService=service;cameraService.sequence=refPools.snapshot().last_sequence+1;
                const auto cameraTargetAt=std::size_t(target-eventPool.normal.base)+0x34;eventPool.normal.byte_known[cameraTargetAt]=0;
                if(!QuantumActorReferences::camera_store_position(&cameraService,refStates[42].state,1,-1234567)||refStates[0].state.position_q12[0]!=-1234567||callback_read(eventPool.normal.bytes,cameraTargetAt,4)!=std::uint32_t(-1234567)||!callback_bytes_known(eventPool.normal.bytes,eventPool.normal.byte_known,cameraTargetAt,4)){error="Remote camera whole position overwrite/typed alias differs";return false;}
                if(!QuantumActorReferences::camera_store_position(&cameraService,refStates[42].state,4,-12345678)||refStates[0].state.rotation_words[0]!=std::uint32_t(-12345678)||callback_read(eventPool.normal.bytes,std::size_t(target-eventPool.normal.base)+0x24,4)!=std::uint32_t(-12345678)||!std::all_of(refStates[0].state.rotation_known.begin(),refStates[0].state.rotation_known.begin()+4,[](auto known){return known==1;})){error="Remote camera rotation aliases/knowledge differ";return false;}
                (*cameraWord)[1]=caller;auto cameraSelf=refStates[42].state;const auto cameraSelfAt=std::size_t(caller-eventPool.normal.base)+0x38;const auto oldSelfCoord=callback_read(eventPool.normal.bytes,cameraSelfAt,4);
                if(!QuantumActorReferences::camera_store_position(&cameraService,cameraSelf,2,7654321)||cameraSelf.position_q12[1]!=7654321||callback_read(eventPool.normal.bytes,cameraSelfAt,4)!=oldSelfCoord){error="Self camera position changed canonical preimage";return false;}
                const auto selfRotationAt=std::size_t(caller-eventPool.normal.base)+0x2c;const auto oldSelfRotation=callback_read(eventPool.normal.bytes,selfRotationAt,4);
                if(!QuantumActorReferences::camera_store_position(&cameraService,cameraSelf,6,-2)||cameraSelf.rotation_words[2]!=std::uint32_t(-2)||callback_read(eventPool.normal.bytes,selfRotationAt,4)!=oldSelfRotation||!std::all_of(cameraSelf.rotation_known.begin()+8,cameraSelf.rotation_known.end(),[](auto known){return known==1;})){error="Self camera rotation changed preimage or missed knownness";return false;}
                (*cameraWord)[1]=target+4;const auto cameraBytes=eventPool.normal.bytes;const auto cameraPose=refStates[0].state.position_q12;
                if(QuantumActorReferences::camera_store_position(&cameraService,cameraSelf,1,0)||eventPool.normal.bytes!=cameraBytes||refStates[0].state.position_q12!=cameraPose){error="Foreign camera position binding changed state";return false;}(*cameraWord)[1]=oldCamera;
                (*cameraWord)[1]=target;std::int32_t poseToken=777;std::uint32_t poseOrigin=777;
                const auto poseKnown=eventPool.normal.byte_known[cameraTargetAt];eventPool.normal.byte_known[cameraTargetAt]=0;
                if(!QuantumActorFieldWords::camera_reference(&fieldWords,refStates[42].state,1,poseToken,poseOrigin)||poseOrigin!=0x001c001fu){error="Unknown pose field borrow refused";return false;}
                const auto poseBytes=eventPool.normal.bytes;const auto poseBefore=refStates[0].state.position_q12;
                if(QuantumActorFieldWords::add_pose(&fieldWords,refStates[42].state,poseToken,poseOrigin,0)||eventPool.normal.bytes!=poseBytes||refStates[0].state.position_q12!=poseBefore){error="Unknown pose field numeric read published state";return false;}eventPool.normal.byte_known[cameraTargetAt]=poseKnown;
                std::uint32_t poseAddress=0;if(!NativeActorReferenceResolver::encode_field(&encoder,poseToken,poseOrigin,poseAddress)||poseAddress!=target+0x34||
                   !QuantumActorFieldWords::add_pose(&fieldWords,refStates[42].state,poseToken,poseOrigin,0xffffffffu)||std::uint32_t(refStates[0].state.position_q12[0])!=std::uint32_t(poseBefore[0])-1u||callback_read(eventPool.normal.bytes,cameraTargetAt,4)!=std::uint32_t(poseBefore[0])-1u){error="Owned pose field addition/canonical alias differs";return false;}
                auto stalePose=bank;stalePose.field_words[std::size_t(poseToken)-1].actor.allocation_sequence^=1;NativeActorReferenceResolver stalePoseEncoder{&world,&stalePose};poseAddress=777;
                if(NativeActorReferenceResolver::encode_field(&stalePoseEncoder,poseToken,poseOrigin,poseAddress)||poseAddress!=777||QuantumActorFieldWords::or_word(&fieldWords,poseToken,poseOrigin,1)){error="Stale pose lease or signal-OR reinterpretation admitted";return false;}
                (*cameraWord)[1]=caller;
                if(!QuantumActorFieldWords::camera_reference(&fieldWords,cameraSelf,2,poseToken,poseOrigin)||!QuantumActorFieldWords::add_pose(&fieldWords,cameraSelf,poseToken,poseOrigin,5)||cameraSelf.position_q12[1]!=7654326||callback_read(eventPool.normal.bytes,cameraSelfAt,4)!=oldSelfCoord){error="Pending self pose addition ignored latest logical value/preimage";return false;}
                (*cameraWord)[1]=oldCamera;
                {
                    auto cameraBank=bank;auto globalCamera=service;globalCamera.bank=&cameraBank;
                    NativeActorReferenceResolver resolver{&world,&cameraBank};std::int32_t token=777;std::uint32_t origin=888,encoded=0;
                    (*cameraWord)[1]=target;
                    if(!QuantumActorReferences::reference_camera(&globalCamera,cameraSelf,token,origin)||origin!=129||token<=0||
                       !NativeActorReferenceResolver::encode(&resolver,token,origin,encoded)||encoded!=target){error="Camera155 genuine target lease differs";return false;}
                    (*cameraWord)[1]=0;
                    if(!QuantumActorReferences::reference_camera(&globalCamera,cameraSelf,token,origin)||token||origin!=129){error="Camera155 known NULL differs";return false;}
                    (*cameraWord)[1]=target+4;token=777;origin=888;const auto count=cameraBank.handles.size();
                    if(QuantumActorReferences::reference_camera(&globalCamera,cameraSelf,token,origin)||token!=777||origin!=888||cameraBank.handles.size()!=count){error="Camera155 forged slot admitted";return false;}
                    (*cameraWord)[1]=oldCamera;
                    std::cout<<"OWNED_CAMERA155 target=1 null=1 forged_refused=1 fixture_published=0\n";
                }
                {
                    auto selfBank=bank;auto selfActors=service;selfActors.bank=&selfBank;
                    QuantumActorFieldWords selfFields{&selfActors};NativeActorReferenceResolver selfEncoder{&world,&selfBank};
                    const auto canonicalBytes=eventPool.normal.bytes;unsigned poseCases=0;
                    for(unsigned selector=1;selector<=6;++selector){
                        auto pending=cameraSelf;std::int32_t token=777;std::uint32_t origin=777,address=0;
                        const auto offset=selector<=3?0x34u+4*(selector-1):0x24u+4*(selector-4);
                        const auto old=selector<=3?std::uint32_t(pending.position_q12[selector-1]):pending.rotation_words[selector-4];
                        if(!QuantumActorFieldWords::self_reference(&selfFields,pending,std::int32_t(selector),token,origin)||origin!=0x001c001fu||
                           !NativeActorReferenceResolver::encode_field(&selfEncoder,token,origin,address)||address!=caller+offset||
                           !QuantumActorFieldWords::add_pose(&selfFields,pending,token,origin,5)||
                           (selector<=3?std::uint32_t(pending.position_q12[selector-1]):pending.rotation_words[selector-4])!=old+5u||eventPool.normal.bytes!=canonicalBytes){error="Current self pose reference/owner/pending value differs";return false;}
                        const auto count=selfBank.field_words.size();std::int32_t duplicate=0;std::uint32_t duplicateOrigin=0;
                        if(!QuantumActorFieldWords::self_reference(&selfFields,pending,std::int32_t(selector),duplicate,duplicateOrigin)||duplicate!=token||duplicateOrigin!=origin||selfBank.field_words.size()!=count){error="Self pose lease not deduplicated";return false;}
                        ++poseCases;
                    }
                    auto foreignActors=selfActors;foreignActors.caller=caller+4;QuantumActorFieldWords foreignFields{&foreignActors};std::int32_t sentinel=777;std::uint32_t sentinelOrigin=888;
                    const auto count=selfBank.field_words.size();
                    if(QuantumActorFieldWords::self_reference(&foreignFields,cameraSelf,1,sentinel,sentinelOrigin)||sentinel!=777||sentinelOrigin!=888||selfBank.field_words.size()!=count||eventPool.normal.bytes!=canonicalBytes){error="Foreign self pose slot admitted";return false;}
                    std::cout<<"OWNED_SELF_POSE references="<<poseCases<<" pending_current=1 correct_origin=1 deduplicated=1 foreign_refused=1 fixture_published=0\n";
                }
                const auto posePersistBefore=refStates[42];auto posePersistAfter=posePersistBefore.state;const auto poseStack=posePersistAfter.stack_size;
                if(poseStack>=hp1_native::gameplay::max_stack){return false;}
                posePersistAfter.stack[poseStack]=poseToken;posePersistAfter.stack_kind[poseStack]=hp1_native::gameplay::ValueKind::ActorFieldWordReference;posePersistAfter.stack_script[poseStack]=poseOrigin;++posePersistAfter.stack_size;
                NativeActorVmSnapshot posePersisted;write.sequence=sequence+15;
                if(!commit_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,*birth,posePersistBefore,posePersistAfter,write,refPools,refArena,posePersisted,error)||
                   !read_word_arena_buffer(command.impl_->actor_vm_profile,refArena,NativeDynamicActorMembershipAccess::storage(*birth),unsigned(posePersistBefore.state.local_count+poseStack),poseAddress,error)||poseAddress!=caller+0x38||posePersisted.state.stack_kind[poseStack]!=hp1_native::gameplay::ValueKind::ActorFieldWordReference||posePersisted.state.stack_script[poseStack]!=0x001c001fu){error="Owned pose field common persistent encoding differs: "+error;return false;}refStates[42]=posePersisted;
                {
                    auto copyPools=refPools;auto copyArena=refArena;auto copyStates=refStates;
                    auto copyWorld=world;copyWorld.pools=&copyPools;copyWorld.arena=&copyArena;copyWorld.states=&copyStates;
                    auto copyRefs=cameraService;copyRefs.world=&copyWorld;copyRefs.pools=&copyPools;copyRefs.states=&copyStates;
                    auto& copyPool=NativeActorFramePrefixAccess::pools(copyPools);
                    auto cameraShared=std::find_if(copyPool.shared_words.begin(),copyPool.shared_words.end(),[](const auto& word){return word[0]==0x78a28;});
                    if(cameraShared==copyPool.shared_words.end()){error="Camera pose copy shared binding missing";return false;}
                    (*cameraShared)[1]=target;
                    const auto sourceAt=std::size_t(target-copyPool.normal.base);
                    copyPool.normal.byte_known[sourceAt+0x27]=0;
                    copyStates[0].state.rotation_known[3]=0;
                    const auto copyBefore=copyStates[42];auto copyAfter=copyBefore.state;NativePoseRestoreReceipt copyProof;
                    QuantumSharedPoseCopy copyService{&copyRefs,&copyProof,0x78a28};
                    if(!QuantumSharedPoseCopy::copy(&copyService,copyAfter)||copyAfter.position_q12!=copyStates[0].state.position_q12||copyAfter.rotation_known[3]!=0){error="Owned camera pose copy pending aliases/unknown byte differ";return false;}
                    const auto bytesAfter=copyPool.normal.bytes;
                    (*cameraShared)[1]=target+1;
                    if(QuantumSharedPoseCopy::copy(&copyService,copyAfter)||copyPool.normal.bytes!=bytesAfter){error="Interior camera pose binding admitted/changed bytes";return false;}
                    (*cameraShared)[1]=0;
                    if(QuantumSharedPoseCopy::copy(&copyService,copyAfter)){error="Null camera pose binding admitted";return false;}
                    (*cameraShared)[1]=caller;auto selfCopy=copyAfter;selfCopy.position_q12[1]=7654321;
                    if(!QuantumSharedPoseCopy::copy(&copyService,selfCopy)||selfCopy.position_q12[1]!=7654321||copyPool.normal.bytes!=bytesAfter){error="Camera self copy lost latest logical pose";return false;}
                    (*cameraShared)[1]=target;
                    auto copyWrite=write;copyWrite.sequence=sequence+16;copyWrite.restore_user=&copyProof;copyWrite.rotation_restore=&NativePoseRestoreReceipt::allow;
                    NativeActorVmSnapshot copyCommitted;
                    if(!commit_native_dynamic_actor_vm(command.impl_->actor_vm_profile,command.impl_->actor_source,*birth,copyBefore,copyAfter,copyWrite,copyPools,copyArena,copyCommitted,error)||copyCommitted.state.position_q12!=copyStates[0].state.position_q12||copyCommitted.state.rotation_known[3]!=0){error="Owned camera pose common writeback failed: "+error;return false;}
                    const auto destAt=std::size_t(caller-copyPool.normal.base);
                    for(unsigned offset: {0x30u,0x40u})for(unsigned b=0;b<4;++b)if(copyPool.normal.bytes[destAt+offset+b]!=copyPool.normal.bytes[sourceAt+offset+b]||copyPool.normal.byte_known[destAt+offset+b]!=copyPool.normal.byte_known[sourceAt+offset+b]){error="Camera pose opaque bytes lost on common commit";return false;}
                    std::cout<<"OWNED_CAMERA_POSE_COPY remote_pending=1 unknown_angle=1 null_interior_refused=1 self_latest=1 common_commit=1 opaque_preserved=1\n";
                }
                NativeSceneSoundGroupPlan sceneSoundGroup;
                const auto sceneGroupSequence=std::max(impl_->audio.snapshot().third_manager.last_sequence,impl_->audio.snapshot().tail.last_sequence)+1;
                const auto oldSceneManager=impl_->audio.snapshot().third_manager.logical_records.bytes;
                if(!impl_->audio.plan_scene_sound_group(sceneGroupSequence,1,sceneSoundGroup,error)||!sceneSoundGroup.owned()||!sceneSoundGroup.group().allocated||sceneSoundGroup.group().completed_channels!=1||!sceneSoundGroup.group().return_value||impl_->audio.snapshot().third_manager.logical_records.bytes!=oldSceneManager){error="Actual scene sound group source plan changed live manager or failed: "+error;return false;}
                if(!impl_->audio.plan_scene_sound_channel(sceneGroupSequence+1,sceneSoundGroup,error)||!sceneSoundGroup.channel().known||sceneSoundGroup.member_coordinate()!=sceneSoundGroup.group().root_coordinate||sceneSoundGroup.channel().raw_return!=0||sceneSoundGroup.channel().grew||impl_->audio.snapshot().third_manager.logical_records.bytes!=oldSceneManager){error="Actual source scene sound channel selection failed/changed live manager: "+error;return false;}
                if(!impl_->audio.plan_scene_sound_descriptor(4,78,sceneSoundGroup,error)||!sceneSoundGroup.descriptor().coordinate||sceneSoundGroup.descriptor().stride!=16||sceneSoundGroup.descriptor().count!=139){error="Actual scene sound78 descriptor selection failed: "+error;return false;}
                auto indexedPlan=sceneSoundGroup;AudioSoundRequestCapture indexedRequest;
                const auto indexedWord=[&](unsigned at,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){indexedRequest.bytes[at+b]=std::uint8_t(value>>(8*b));indexedRequest.known[at+b]=1;}};
                indexedWord(0,13);indexedWord(4,impl_->audio.snapshot().headers.headers[4].coordinate);indexedWord(8,indexedPlan.group().root_coordinate);indexedWord(12,78,2);indexedWord(14,0,2);indexedWord(16,127);indexedWord(28,4096);
                const auto indexedSequence=std::max({sceneGroupSequence+2,impl_->audio.snapshot().services.last_sequence+1,impl_->audio.snapshot().tail.last_sequence+1});
                if(!impl_->audio.plan_scene_indexed_sound_request(indexedSequence,4,78,indexedRequest,indexedPlan,error)||!indexedPlan.indexed_request_complete()||indexedPlan.indexed_request_return()!=indexedPlan.member_coordinate()){error="Actual integrated indexed request failed: "+error;return false;}
                if(impl_->audio.plan_scene_indexed_sound_request(indexedSequence+11,4,78,indexedRequest,indexedPlan,error)){error="Completed indexed request replay admitted";return false;}
                auto nullHeaderPlan=sceneSoundGroup;auto nullHeaderRequest=indexedRequest;
                for(unsigned b=0;b<4;++b)nullHeaderRequest.bytes[4+b]=0;
                nullHeaderRequest.known[12]=nullHeaderRequest.known[13]=0;
                if(!impl_->audio.plan_scene_indexed_sound_request(indexedSequence,99,-1,nullHeaderRequest,nullHeaderPlan,error)||!nullHeaderPlan.indexed_request_complete()||nullHeaderPlan.indexed_request_return()!=0||!nullHeaderPlan.early().source_failed||nullHeaderPlan.manager().logical_records.bytes!=sceneSoundGroup.manager().logical_records.bytes){error="NULL header must return source failure before sample/offset reads";return false;}
                auto unknownHeaderPlan=sceneSoundGroup;auto unknownHeaderRequest=indexedRequest;unknownHeaderRequest.known[4]=0;
                if(impl_->audio.plan_scene_indexed_sound_request(indexedSequence,4,78,unknownHeaderRequest,unknownHeaderPlan,error)||unknownHeaderPlan.indexed_request_complete()||unknownHeaderPlan.manager().logical_records.bytes!=sceneSoundGroup.manager().logical_records.bytes){error="Unknown header must refuse atomically";return false;}
                auto missingSamplePlan=sceneSoundGroup;auto missingSampleRequest=indexedRequest;
                missingSampleRequest.bytes[12]=139;missingSampleRequest.bytes[13]=0;
                for(unsigned b=16;b<44;++b)missingSampleRequest.known[b]=0;
                if(!impl_->audio.plan_scene_indexed_sound_request(indexedSequence,4,139,missingSampleRequest,missingSamplePlan,error)||!missingSamplePlan.early().source_failed||missingSamplePlan.indexed_request_return()!=0||!missingSamplePlan.indexed_request_complete()){error="Out of range sound sample must fail before optional fields";return false;}
                auto zeroFlagsPlan=sceneSoundGroup;auto zeroFlagsRequest=indexedRequest;
                for(unsigned b=0;b<4;++b)zeroFlagsRequest.bytes[b]=0;
                if(impl_->audio.plan_scene_indexed_sound_request(indexedSequence,4,78,zeroFlagsRequest,zeroFlagsPlan,error)||zeroFlagsPlan.indexed_request_complete()){error="Uncomposed zero flags wrapper path admitted";return false;}
                auto offsetPlan=sceneSoundGroup;auto offsetRequest=indexedRequest;
                offsetRequest.bytes[0]=0x11; // bind + offset, parameter fields deliberately unknown
                for(unsigned b=16;b<40;++b)offsetRequest.known[b]=0;
                for(unsigned b=0;b<4;++b){offsetRequest.bytes[40+b]=std::uint8_t(1u>>(8*b));offsetRequest.known[40+b]=1;}
                if(!impl_->audio.plan_scene_indexed_sound_request(indexedSequence,4,78,offsetRequest,offsetPlan,error)||offsetPlan.early().offset!=1||offsetPlan.indexed_request_return()!=offsetPlan.member_coordinate()){error="Offset at request28 hex must bind without pitch reads: "+error;return false;}
                if(impl_->audio.snapshot().third_manager.logical_records.bytes!=oldSceneManager){error="Indexed request probes changed live manager";return false;}
                std::cout<<"OWNED_INDEXED_SOUND_EARLY null_header_shortcut=1 unknown_header_rollback=1 missing_sample_shortcut=1 zero_flags_refused=1 offset40=1 inactive_pitch_unread=1 languages_fixture=1 vm99=0\n";
                std::cout<<"OWNED_INDEXED_SOUND_REQUEST complete=1 source_member_return=1 volume_rate_start=1 request_fixture=1 live_unchanged=1 vm99=0 audible=0\n";
                auto kind1BindPlan=sceneSoundGroup;
                const auto oldStreamRecords=impl_->audio.snapshot().services.records.bytes;
                const auto bindSequence=std::max({sceneGroupSequence+2,impl_->audio.snapshot().services.last_sequence+1,impl_->audio.snapshot().tail.last_sequence+1});
                if(!impl_->audio.plan_scene_kind1_stream_binding(bindSequence,0,kind1BindPlan,error)||!kind1BindPlan.binding().bound||kind1BindPlan.binding().needs_open||impl_->audio.snapshot().services.records.bytes!=oldStreamRecords){error="Actual kind1 source binding failed/changed live services: "+error;return false;}
                auto parameterProbe=kind1BindPlan;AudioSoundRequestCapture parameterRequest;
                const auto parameterWord=[&](unsigned at,std::uint32_t bits){for(unsigned b=0;b<4;++b){parameterRequest.bytes[at+b]=std::uint8_t(bits>>(8*b));parameterRequest.known[at+b]=1;}};
                parameterWord(0,14);parameterWord(16,200);parameterWord(20,std::uint32_t(-200));parameterWord(24,200);std::uint32_t fixturePitchFactor=0;if(!native_sound_pitch_factor(0,fixturePitchFactor)){error="Source pitch0 factor unavailable";return false;}parameterWord(28,fixturePitchFactor);
                if(!impl_->audio.plan_scene_sound_admission(bindSequence+2,parameterRequest,parameterProbe,error)||!parameterProbe.admission().admitted){error="Actual sound parameter admission failed";return false;}
                if(!impl_->audio.plan_scene_sound_parameters(bindSequence+3,parameterRequest,parameterProbe,error)||parameterProbe.parameters().attempted!=3||parameterProbe.parameters().queued!=3||impl_->audio.snapshot().third_manager.commands.bytes!=kind1BindPlan.manager().commands.bytes){error="Actual sound parameter commands failed/changed live queue: "+error;return false;}
                parameterRequest.bytes[14]=parameterRequest.bytes[15]=0;parameterRequest.known[14]=parameterRequest.known[15]=1;
                if(!impl_->audio.plan_scene_sound_start(bindSequence+7,parameterRequest,parameterProbe,error)||parameterProbe.start().opcode!=2||!parameterProbe.start().queue.queued||parameterProbe.start().member_return!=parameterProbe.member_coordinate()||impl_->audio.snapshot().third_manager.commands.bytes!=kind1BindPlan.manager().commands.bytes){error="Actual indexed sound start tail failed/published live queue: "+error;return false;}
                auto rangeProbe=kind1BindPlan;AudioSoundRequestCapture rangeRequest;rangeRequest.bytes[3]=0x80;for(unsigned b=0;b<4;++b)rangeRequest.known[b]=1;
                if(!impl_->audio.plan_scene_sound_admission(bindSequence+2,rangeRequest,rangeProbe,error)||rangeProbe.admission().admitted||!rangeProbe.admission().closed||impl_->audio.snapshot().services.records.bytes!=oldStreamRecords){error="Actual source outside-range close failed/changed live service: "+error;return false;}
                if(impl_->audio.plan_scene_sound_start(bindSequence+3,rangeRequest,rangeProbe,error)){error="Rejected range sound still queued start";return false;}
                std::cout<<"OWNED_SOUND_RANGE_ADMISSION allowed=1 outside_closed=1 rejected_start_refused=1 descriptor_preserved=1 live_unchanged=1 audible=0\n";
                std::cout<<"OWNED_SOUND_START_TAIL opcode=2 queued=1 source_member_return=1 request_fixture=1 live_unchanged=1 dispatched=0 audible=0\n";
                std::cout<<"OWNED_SOUND_PARAMETERS source_commands=9,10,8 queued=3 request_fixture=1 delay_source_literal=0 live_unchanged=1 asl99=0 started=0\n";
                auto commandProbe=kind1BindPlan;
                NativeAudioCommandCapture explicitCommand;explicitCommand.bytes[0]=9;explicitCommand.known[0]=explicitCommand.known[1]=1;
                const auto targetMember=kind1BindPlan.member_coordinate();for(unsigned b=0;b<4;++b){explicitCommand.bytes[12+b]=std::uint8_t(targetMember>>(8*b));explicitCommand.known[12+b]=1;}
                // Explicit queue-adapter input, not yet the game4BB2C producer/frame time.
                if(!impl_->audio.plan_scene_audio_command(bindSequence+2,explicitCommand,17,commandProbe,error)||!commandProbe.last_command().queued||commandProbe.last_command().relative_delay!=17||impl_->audio.snapshot().third_manager.commands.bytes!=kind1BindPlan.manager().commands.bytes){error="Actual third queue adapter changed live state/failed: "+error;return false;}
                std::cout<<"OWNED_SCENE_AUDIO_QUEUE queued=1 capacity=64 explicit_delay=17 unknown_payload_retained=1 live_unchanged=1 game_producer=0 started=0\n";
                std::cout<<"OWNED_KIND1_STREAM_BIND bound=1 service="<<kind1BindPlan.binding().service<<" row="<<kind1BindPlan.stream_open().raw_return<<" identifier="<<kind1BindPlan.stream_open().identifier<<" native_transport_policy=1 live_unchanged=1 voice_started=0\n";
                const auto oldOpenEngine=impl_->audio.snapshot().tail.engine.bytes;
                if(!impl_->audio.plan_scene_stream_open_prefix(sceneSoundGroup,error)||!sceneSoundGroup.stream_open().known||sceneSoundGroup.stream_open().returned||sceneSoundGroup.stream_open().next_source_pc!=0x47208||!sceneSoundGroup.stream_open().record_coordinate||impl_->audio.snapshot().tail.engine.bytes!=oldOpenEngine){error="Actual stream-open source prefix failed/changed live engine: "+error;return false;}
                std::vector<std::uint8_t> soundBlock{0x12,0x34};
                const auto sentinelSoundBlock=soundBlock;
                if(impl_->audio.copy_scene_sound_block(sceneSoundGroup,0,16,soundBlock,error)||soundBlock!=sentinelSoundBlock||impl_->audio.finish_scene_stream_open_native_transport(sceneSoundGroup,error)){error="Unconfigured WAD transport read/open admitted";return false;}
                NativeSceneSoundGroupPlan unboundSoundPlan;
                if(impl_->audio.copy_scene_sound_block(unboundSoundPlan,0,16,soundBlock,error)||soundBlock!=sentinelSoundBlock){error="Unowned WAD sound read changed output";return false;}
                if(!impl_->audio.configure_scene_wad_stream_transport(sceneSoundGroup,error)||!impl_->audio.copy_scene_sound_block(sceneSoundGroup,0,0x8000,soundBlock,error)||soundBlock.size()!=0x8000){error="Actual native WAD sound block unavailable: "+error;return false;}
                unsigned validHeaders=0;std::uint64_t soundHash=14695981039346656037ull;
                for(auto byte:soundBlock)soundHash=(soundHash^byte)*1099511628211ull;
                for(unsigned at=0;at<soundBlock.size();at+=16)if((soundBlock[at]>>4)<=4&&(soundBlock[at]&15)<=12&&soundBlock[at+1]<=7)++validHeaders;
                if(validHeaders!=2048){error="Actual sound78 raw ADPCM headers differ";return false;}
                const auto preservedBlock=soundBlock;
                if(impl_->audio.copy_scene_sound_block(sceneSoundGroup,3217408,1,soundBlock,error)||soundBlock!=preservedBlock){error="Sound block overrun changed output";return false;}
                std::cout<<"OWNED_WAD_SOUND_BLOCK bytes="<<preservedBlock.size()<<" valid_headers="<<validHeaders<<" fnv="<<soundHash<<" native_mode_policy=1 source_mode_ack=0 io_completed=0\n";
                if(!impl_->audio.finish_scene_stream_open_native_transport(sceneSoundGroup,error)||!sceneSoundGroup.stream_open().returned||sceneSoundGroup.stream_open().raw_return!=sceneSoundGroup.stream_open().record_coordinate||impl_->audio.snapshot().tail.engine.bytes!=oldOpenEngine){error="Actual native WAD open failed/changed live state: "+error;return false;}
                if(impl_->audio.finish_scene_stream_open_native_transport(sceneSoundGroup,error)){error="Native WAD source open replay admitted";return false;}
                std::cout<<"OWNED_NATIVE_WAD_STREAM_OPEN returned=1 raw_return="<<sceneSoundGroup.stream_open().raw_return<<" identifier="<<sceneSoundGroup.stream_open().identifier<<" native_transport_policy=1 original_sdk_ack=0 live_unchanged=1 io_event_completed=0\n";
                std::cout<<"OWNED_STREAM_OPEN_PREFIX service="<<sceneSoundGroup.service_coordinate()<<" record="<<sceneSoundGroup.stream_open().record_coordinate<<" identifier="<<sceneSoundGroup.stream_open().identifier<<" next_pc="<<sceneSoundGroup.stream_open().next_source_pc<<" returned="<<sceneSoundGroup.stream_open().returned<<" live_unchanged=1 io_completed=0\n";
                std::cout<<"OWNED_SCENE_SOUND_DESCRIPTOR bank=4 id=78 count="<<sceneSoundGroup.descriptor().count<<" stride="<<sceneSoundGroup.descriptor().stride<<" coordinate="<<sceneSoundGroup.descriptor().coordinate;
                for(unsigned word=0;word<4;++word){std::uint32_t bits=0;for(unsigned b=0;b<4;++b){if(sceneSoundGroup.descriptor().known[4*word+b]!=1){error="Actual sound78 descriptor byte unknown";return false;}bits|=std::uint32_t(sceneSoundGroup.descriptor().bytes[4*word+b])<<(8*b);}std::cout<<" word"<<word<<"="<<bits;}
                std::cout<<" logical_bound=0 stream_acquired=0 voice_claimed=0\n";
                std::cout<<"OWNED_SCENE_SOUND_CHANNEL selected=1 index="<<sceneSoundGroup.channel().raw_return<<" grew=0 live_unchanged=1 reserved=0 voice_claimed=0\n";
                std::cout<<"OWNED_SCENE_SOUND_GROUP planned=1 channels=1 root="<<sceneSoundGroup.group().return_value<<" live_unchanged=1 voice_claimed=0\n";
                NativeSoundBankSelection currentSoundSelection;
                if(!select_native_sound_bank(impl_->audio.snapshot().headers,4,78,currentSoundSelection,error)){error="Actual loaded bank4 sound78 selection failed: "+error;return false;}
                std::cout<<"OWNED_SOUND_BANK_SELECTION bank=4 id=78 header="<<currentSoundSelection.header_coordinate<<" raw_return="<<currentSoundSelection.raw_return<<" sample_bits="<<currentSoundSelection.sample_bits<<" voice_claimed=0\n";
                std::cout<<"OWNED_CAMERA_FIELD unknown_borrow=1 unknown_read_refused=1 remote_aliases=1 stale_refused=1 signal_OR_refused=1 self_latest=1 persisted=1\n";
                std::cout<<"OWNED_CAMERA_STORE remote_aliases=1 whole_overwrite_known=1 self_preimage=1 foreign_refused=1 rotation_aliases=1\n";
                std::cout<<"OWNED_ROOT_ACTOR_REFERENCE current_binding=1 shared_lease=1 typed_null=1\n";
                std::cout<<"OWNED_BOOK_ACTOR_REFERENCE current_binding=1 shared_lease=1 typed_null=1 interior_refused=1\n";
                std::cout<<"OWNED_WAYPOINT_REFERENCE issued=1 local9_persisted=1 stack_persisted=1 restored=1 foreign_owner_refused=1\n";
                std::cout<<"OWNED_BROADCAST_EVENT current_mixed_order=1 increments=2 late_unknown_atomic=1 alias_refused=1 foreign_arena_refused=1\n";
                std::cout<<"OWNED_TRIGGER_EVENT source_actor="<<eventOwner<<" multimatch=1 wrap=1 alias_refused=1 arena_publication_unchanged=1\n";
                std::cout<<"OWNED_ACTOR_FIELD_WORD selector28=1 deduplicated=1 unknown_borrow=1 unknown_OR_refused=1 persisted=1 pool_OR=1 forged_refused=1\n";
                std::cout<<"OWNED_ACTOR_REFERENCE handles=2 deduplicated=1 stale_refused=1 persisted=1 target_aliases=1 self_preimage=1 null_typed=1\n";
            }
            if(resumeBudget.snapshot().budget!=256){error="Actor traversal incorrectly drained process budget";return false;}
            std::cout<<"OWNED_NEWBORN_TRAVERSAL runtime=42 next=35D5C replay_refused=1 budget=256\n";
        }else{
        if(
           error.find("opcode=180")!=std::string::npos||continuation.sequence!=777||
           command.actor_pools()->normal.bytes!=continuationBeforePool||command.actor_arena()->bytes!=continuationBeforeArena||
           command.impl_->actor_vm[index].state.cursor!=100||command.impl_->frame_prefix.next_source_pc!=0x36f78||
           command.impl_->frame_prefix.captured_next_7b590!=commandChild.slot||resumeBudget.snapshot().budget!=256){
            error="Owned frame actual B4 barrier did not preserve parent/child/budget";return false;
        }
        std::cout<<"OWNED_PARENT_AFTER_B4_BARRIER\t"<<error<<"\tactors=43\tbudget="<<resumeBudget.snapshot().budget<<"\n";
        // A separate explicit quantum proves instruction-prefix publication. Not a frame return.
        NativeActorQuantum prefixQuantum;
        if(!command.run_actor_quantum(index,64,sequence+4,resumeProfile,resumeBudget,prefixQuantum,error)||
           !command.impl_->root_b4_binding.known||command.impl_->root_b4_binding.runtime_id!=index||
           !command.impl_->player_c7_binding.known||command.impl_->player_c7_binding.runtime_id!=index||
           command.actor_pools()->shared_words[4][1]!=command.impl_->actor_vm[index].slot||
           !(command.impl_->actor_vm[index].state.flags&0x800u)){error="B4 canonical root/flag publication failed";return false;}
        std::cout<<"OWNED_B4_PREFIX\tparent="<<index<<"\texecuted="<<prefixQuantum.result.executed<<"\tstatus="<<unsigned(prefixQuantum.result.status)<<"\topcode="<<prefixQuantum.result.opcode<<"\tcursor="<<command.impl_->actor_vm[index].state.cursor<<"\tstack="<<command.impl_->actor_vm[index].state.stack_size<<"\ttop="<<(command.impl_->actor_vm[index].state.stack_size?command.impl_->actor_vm[index].state.stack[command.impl_->actor_vm[index].state.stack_size-1]:0)<<"\tkind="<<(command.impl_->actor_vm[index].state.stack_size?unsigned(command.impl_->actor_vm[index].state.stack_kind[command.impl_->actor_vm[index].state.stack_size-1]):0)<<"\n";
        }
        std::cout<<"OWNED_D9_COMMAND\tparent="<<index<<"\tchild=42\tcursor="<<parentAfter.state.cursor<<"\tstack="<<parentAfter.state.stack_size<<"\tactors="<<commandOrder.normal.size()<<"\n";
        error.clear();out=binding;vm=std::move(initial);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::plan_dynamic_actor_prefix(const ActorD9Descriptor& descriptor,std::uint32_t index,std::uint64_t sequence,
    ActorPoolBootstrapSnapshot& poolOut,WordArenaSnapshot& arenaOut,NativeD9PrefixReceipt& out,std::string& error)const{
    if(!impl_||index>=impl_->static_receipts.size()){error="D9 current caller missing";return false;}
    try{
        auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;NativeD9PrefixReceipt receipt;
        if(!execute_native_d9_prefix(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],
            impl_->scene.snapshot().base,sequence,pools,arena,receipt,error))return false;
        if(!continue_native_d9_storage(impl_->static_profile,impl_->actor_source,descriptor,impl_->static_receipts[index],sequence+1,pools,arena,receipt,error))return false;
        if(!finish_native_d9_constructor(impl_->static_profile,sequence+2,pools,arena,receipt,error))return false;
        auto ps=pools.snapshot();auto as=arena.snapshot();poolOut=std::move(ps);arenaOut=std::move(as);out=receipt;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::advance_post_actor_normal(std::uint64_t sequence,const OwnedProcessFrameBudget& process,bool first,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->post_actor.active||impl_->post_actor.next_source_pc!=(first?0x35ff8u:0x36164u)||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||!process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id){error="Post normal phase/process/order unavailable";return false;}
    auto pools=impl_->actor_pools;auto states=impl_->actor_vm;auto post=impl_->post_actor;NativeActorUpdateOrder order;
    if(!snapshot_actor_update_order(order,error))return false;
    for(const auto& m:order.normal)if(m.record_index>=states.size()||!states[m.record_index].known||states[m.record_index].state.flags!=m.flags_9c||states[m.record_index].state.flags_a0!=m.flags_a0){error="Post normal VM/pool flags differ";return false;}
    struct GeometryCall {std::function<bool(const NativeActorUpdateMember&,ActorPoolBootstrapSnapshot&,std::string&)> apply;
        static bool invoke(void* p,const NativeActorUpdateMember& m,ActorPoolBootstrapSnapshot& working,std::string& e){return static_cast<GeometryCall*>(p)->apply(m,working,e);}};
    GeometryCall geometry;
    geometry.apply=[&](const NativeActorUpdateMember& m,ActorPoolBootstrapSnapshot& working,std::string& e){
        if(!first){e="Post second geometry response not composed";return false;}
        auto candidate=pools;NativeActorFramePrefixAccess::pools(candidate)=working;auto candidateStates=states;
        for(const auto& member:order.normal){const auto at=std::size_t(member.slot-working.normal.base);candidateStates[member.record_index].state.flags=callback_read(working.normal.bytes,at+0x9c,4);candidateStates[member.record_index].state.flags_a0=callback_read(working.normal.bytes,at+0xa0,4);}
        NativeLocalReferenceWorld geometryWorld{&impl_->actor_order_profile,&impl_->actor_vm_profile,&candidate,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&candidateStates};
        NativeActorReferenceLease geometryLease;
        if(!lease_native_actor_reference(geometryWorld,m.slot,geometryLease)||geometryLease.owner!=m.record_index){e="Post geometry current normal subject lease unavailable";return false;}
        const auto at=std::size_t(m.slot-working.normal.base);
        if(!callback_bytes_known(working.normal.bytes,working.normal.byte_known,at+0xe4,4)||callback_read(working.normal.bytes,at+0xe4,4)!=m.slot+0xe8||!callback_bytes_known(working.normal.bytes,working.normal.byte_known,at+0xee,2)){e="Post Camera collision storage binding/flags unknown";return false;}
        auto& region=NativeActorFramePrefixAccess::pools(candidate).normal;const auto cleared=callback_read(region.bytes,at+0xee,2)&0xfff3u;region.bytes[at+0xee]=std::uint8_t(cleared);region.bytes[at+0xef]=std::uint8_t(cleared>>8);
        auto actor=candidateStates[m.record_index].state;
        QuantumFloorC0 floor{&impl_->floor_profile,&impl_->camera_c6_profile,&impl_->actor_order_profile,&impl_->actor_vm_profile,&impl_->actor_source,impl_->scene.snapshot().base,&candidate,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&candidateStates,&impl_->camera_c6_binding,m.record_index,m.slot,0,{}};
        floor.tables=&impl_->book_tables;
        QuantumWall1B6 wall{&floor,&impl_->angle138_table};wall.mutable_states=&candidateStates;
        wall.normal_subject=true;
        const auto storePose=[&](){auto& r=NativeActorFramePrefixAccess::pools(candidate).normal;for(unsigned axis=0;axis<3;++axis)for(unsigned b=0;b<4;++b)r.bytes[at+0x34+4*axis+b]=std::uint8_t(std::uint32_t(actor.position_q12[axis])>>(8*b));candidateStates[m.record_index].state=actor;};
        unsigned wallCalls=0;
        if(actor.flags&0x40000u){
            if(QuantumWall1B6::query(&wall,actor)!=hp1_native::gameplay::ActorFloorOutcome::Applied){e="Post normal wall44068 record="+std::to_string(m.record_index)+" reason="+floor.refusal;return false;}++wallCalls;storePose();
            bool repeatWall=false;if(!native_post_repeat_wall(impl_->camera_c6_profile,candidate.snapshot(),m.slot,repeatWall,e))return false;
            if(repeatWall){
                if(QuantumWall1B6::query(&wall,actor)!=hp1_native::gameplay::ActorFloorOutcome::Applied){e="Post current camera second44068 record="+std::to_string(m.record_index)+" reason="+floor.refusal;return false;}++wallCalls;storePose();
            }
        }
        if((actor.flags&0x48000u)==0x8000u){
            if(QuantumFloorC0::query(&floor,actor)!=hp1_native::gameplay::ActorFloorOutcome::Applied){e="Post normal query-only42CC8 record="+std::to_string(m.record_index)+" reason="+floor.refusal;return false;}
        }else if(actor.flags&0x8000u){
            NativeOwnedFloorObservation observation;
            if(!observe_native_floor_world(impl_->actor_order_profile,impl_->actor_vm_profile,impl_->actor_source,impl_->scene.snapshot().base,candidate,impl_->actor_arena,impl_->static_receipts,impl_->dynamic_bindings,candidateStates,m.record_index,actor,observation,e))return false;
            observation.query.flags_9c=actor.flags;for(auto& member:observation.pool.normal_actors)if(member.actor_id==std::int32_t(m.record_index))member.flags_9c=actor.flags;
            NpcFloorDomainResult domain;const auto admittedDomain=admit_npc_floor_domain(impl_->floor_profile.domain,observation.pool,observation.query,domain,e);
            const bool dynamicNeeded=admittedDomain==NpcFloorDomainStatus::DynamicGeometryRequired&&!domain.geometry_candidates.empty();
            if(!dynamicNeeded&&(admittedDomain!=NpcFloorDomainStatus::NoDynamicCandidates||!domain.complete_empty)){e="Post Camera dynamic floor geometry unqualified";return false;}
            std::int32_t bias=0;if(!native_camera_query_bias(impl_->camera_c6_profile,actor.flags,observation.collision,bias)){e="Post Camera height bias unknown";return false;}
            TerrainVerticalContacts contacts;bool noCell=false;
            if(!query_native_c0_static_terrain(impl_->camera_c6_profile,impl_->floor_profile.terrain,{actor.position_q12,actor.flags,bias},contacts,noCell,e))return false;
            std::array<std::int32_t,3> previous{};const std::array<std::int32_t,3>* previousView=nullptr;
            if(!contacts.floor_below_probe.found&&!(actor.flags_a0&0x100u)){
                const auto& r=candidate.snapshot().normal;
                for(unsigned axis:{0u,2u}){const auto previousAt=at+0x54+4*axis;if(!callback_bytes_known(r.bytes,r.byte_known,previousAt,4)){e="Post floor actual previous X/Z unknown";return false;}const auto bits=callback_read(r.bytes,previousAt,4);std::memcpy(&previous[axis],&bits,4);}
                previousView=&previous;
            }
            hp1_native::gameplay::ActorState result;NativeActorCollisionSnapshot collision;
            if(dynamicNeeded){
                if(!impl_->book_tables.ready){e="Post Camera dynamic geometry needs the original sine table";return false;}
                NativeDynamicContacts dynamicContacts;
                const NativeDynamicFloorInput dynamicInput{&impl_->actor_source,&impl_->book_tables,&observation,&domain,&candidateStates,candidate.snapshot().normal.base,bias,actor.flags};
                if(!query_native_dynamic_floor(dynamicInput,dynamicContacts,e))return false;
                if(!plan_native_post_floor_with_dynamic(impl_->camera_c6_profile,impl_->angle138_table,previousView,actor,contacts,dynamicContacts,observation.collision,result,collision,e))return false;
            }else
            if(!plan_native_post_static_floor(impl_->camera_c6_profile,impl_->angle138_table,previousView,actor,contacts,observation.collision,result,collision,e))return false;
            actor=result;auto& r=NativeActorFramePrefixAccess::pools(candidate).normal;
            for(unsigned b=0;b<44;++b){r.bytes[at+0xe8+b]=collision.bytes[b];r.byte_known[at+0xe8+b]=std::uint8_t((collision.known_bytes>>b)&1);}storePose();
            std::cout<<"POST_STATIC_FLOOR_PLAN record="<<m.record_index<<" below="<<contacts.floor_below_probe.found<<" above="<<contacts.floor_above_probe.found<<" ceiling="<<contacts.ceiling_above_probe.found<<" previous_read="<<(previousView!=nullptr)<<" source_no_cell="<<noCell<<" staged=1\n";
        }
        working=candidate.snapshot();states=std::move(candidateStates);
        std::cout<<"POST_CAMERA_STATIC_GEOMETRY staged=1 walls="<<wallCalls<<" pos="<<actor.position_q12[0]<<","<<actor.position_q12[1]<<","<<actor.position_q12[2]<<" no_dynamic=1\n";return true;
    };
    std::vector<std::uint32_t> ridden;
    if(!native_post_actor_normal_gates(impl_->camera_c6_profile,order,impl_->frame_prefix.category_7d3f4,first,NativeActorFramePrefixAccess::pools(pools),error,&geometry,&GeometryCall::invoke,&impl_->book_tables,&ridden))return false;
    for(const auto& m:order.normal){const auto at=std::size_t(m.slot-pools.snapshot().normal.base);states[m.record_index].state.flags=callback_read(pools.snapshot().normal.bytes,at+0x9c,4);states[m.record_index].state.flags_a0=callback_read(pools.snapshot().normal.bytes,at+0xa0,4);states[m.record_index].revision=sequence;}
    // r607: second-pass support ride moved/turned these riders in the pool; mirror pose (+34..+3C) and yaw (+28) into the VM state
    for(const auto record:ridden)for(const auto& m:order.normal)if(m.record_index==record){
        const auto at=std::size_t(m.slot-pools.snapshot().normal.base);const auto& r=pools.snapshot().normal;auto& s=states[record].state;
        for(unsigned axis=0;axis<3;++axis){const auto bits=callback_read(r.bytes,at+0x34+4*axis,4);std::memcpy(&s.position_q12[axis],&bits,4);}
        s.rotation_words[1]=callback_read(r.bytes,at+0x28,4);for(unsigned b=4;b<8;++b)s.rotation_known[b]=1;
        if(std::getenv("HP1_LOG_POST_PAIRS")){std::cout<<"POST_RIDE record="<<record<<" pos="<<s.position_q12[0]<<","<<s.position_q12[1]<<","<<s.position_q12[2]<<" support="<<callback_read(r.bytes,at+0xf0,2)<<"\n";}
    }
    NativeActorFramePrefixAccess::pools(pools).last_sequence=sequence;post.sequence=sequence;post.next_source_pc=first?0x3615c:0x364b0;
    impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);impl_->post_actor=post;error.clear();return true;
}
bool NativeColdSceneContext::advance_post_actor_pairs(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    const bool tracePairs=std::getenv("HP1_LOG_POST_PAIRS")!=nullptr;
    if(tracePairs&&impl_&&impl_->post_actor.active&&impl_->post_actor.next_source_pc==0x3615c){
        const auto& ps=impl_->actor_pools.snapshot();const auto& aux=ps.auxiliary;
        NativeActorUpdateOrder members;std::string diagnostic;
        const bool orderKnown=snapshot_actor_update_order(members,diagnostic);
        std::cout<<"POST_PAIR_QUEUE count="<<ps.auxiliary_cursor<<" capacity="<<aux.count<<" base="<<aux.base<<" source_pc="<<impl_->post_actor.next_source_pc<<" sequence="<<sequence<<" post_sequence="<<impl_->post_actor.sequence<<" pool_sequence="<<ps.last_sequence<<" step_open="<<process.snapshot().step_open<<" process="<<process.snapshot().process_id<<" post_process="<<impl_->post_actor.process_id<<" order_known="<<orderKnown<<"\n";
        for(std::uint32_t i=0;i<std::min(ps.auxiliary_cursor,64u);++i){
            const auto at=std::size_t(i)*8;const bool known=callback_bytes_known(aux.bytes,aux.byte_known,at,8);
            std::cout<<"POST_PAIR_ITEM index="<<i<<" known="<<known;
            if(known)for(unsigned side=0;side<2;++side){
                const auto slot=callback_read(aux.bytes,at+side*4,4);
                const auto member=std::find_if(members.normal.begin(),members.normal.end(),[&](const auto& m){return m.slot==slot;});
                std::cout<<" side="<<side<<" slot="<<slot<<" member="<<(orderKnown&&member!=members.normal.end());
                if(orderKnown&&member!=members.normal.end()){
                    const auto raw=std::size_t(slot-ps.normal.base);std::cout<<" record="<<member->record_index<<" flags9c="<<member->flags_9c<<" flagsA0="<<member->flags_a0;
                    for(const auto field:std::array<std::pair<unsigned,unsigned>,6>{{{0x34,4},{0x38,4},{0x3c,4},{0x116,2},{0x14c,4},{0x114,4}}}){
                        std::cout<<" f"<<field.first<<"=";
                        if(callback_bytes_known(ps.normal.bytes,ps.normal.byte_known,raw+field.first,field.second))std::cout<<callback_read(ps.normal.bytes,raw+field.first,field.second);else std::cout<<"unknown";
                    }
                }
            }
            std::cout<<"\n";
        }
    }
    if(!impl_||impl_->native_retired||!impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x3615c||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||impl_->post_actor.process_id!=process.snapshot().process_id){error="Pair consumption requires current phase/process";return false;}
    try{
        auto pools=impl_->actor_pools;auto states=impl_->actor_vm;auto post=impl_->post_actor;
        auto& ps=NativeActorFramePrefixAccess::pools(pools);const auto& aux=ps.auxiliary;
        if(aux.stride!=8||aux.bytes.size()!=aux.byte_known.size()||aux.bytes.size()!=std::uint64_t(aux.count)*8||ps.auxiliary_cursor>aux.count){error="Pair current auxiliary owner/count unavailable";return false;}
        NativeLocalReferenceWorld world{&impl_->actor_order_profile,&impl_->actor_vm_profile,&pools,&impl_->actor_arena,&impl_->static_receipts,&impl_->dynamic_bindings,&states};
        unsigned visited=0,gated=0,far=0,separated=0,overlap=0,patches=0;
        for(std::uint32_t i=0;i<ps.auxiliary_cursor;++i){
            const auto at=std::size_t(i)*8;
            if(!callback_bytes_known(aux.bytes,aux.byte_known,at,8)){error="Pair queue words unknown index="+std::to_string(i);return false;}
            const auto a=callback_read(aux.bytes,at,4),b=callback_read(aux.bytes,at+4,4);NativeActorReferenceLease first,second;
            if(!lease_native_actor_reference(world,a,first)||!lease_native_actor_reference(world,b,second)||a==b){error="Pair current actor lifetime unavailable index="+std::to_string(i);return false;}
            NativePairPlan plan;
            // r607: the 0x5396C bone point for the pair sphere, through the same sampler/context route as ASL 0xC5.
            struct PairBone{NativeLocalReferenceWorld* world;const NativeActorAnimationContextBank* contexts;const DpsxLoadPrefixSnapshot* scene;const CastleHubLevelRecords* level;const ActorPoolBootstrapSnapshot* pools;
                static bool point(void* p,std::uint32_t slot,std::uint32_t bone,std::array<std::int32_t,3>& local,std::string& error){
                    auto& self=*static_cast<PairBone*>(p);NativeActorReferenceLease lease;
                    if(!self.scene->known||!same_native_scene_image(self.scene->original_bytes,self.level->dpsx)||!lease_native_actor_reference(*self.world,slot,lease)){error="bone actor/scene lease unavailable";return false;}
                    const auto& r=self.pools->normal;const auto at=std::size_t(slot-r.base);
                    if(!callback_bytes_known(r.bytes,r.byte_known,at+0x138,8)){error="bone base/frame unknown";return false;}
                    const auto raw=callback_read(r.bytes,at+0x138,4),frame=callback_read(r.bytes,at+0x13c,4);
                    if(raw<self.scene->base){error="bone base animation is not a current scene resource";return false;}
                    const bool absent=native_context_pointer_matches(*self.pools,slot,false);OwnedActorAnimationContext observed;const OwnedActorAnimationContext* context=nullptr;
                    if(!absent){if(!snapshot_native_actor_animation_context(*self.world,*self.contexts,lease.owner,slot,observed,error))return false;context=&observed;}
                    return sample_native_c5_compressed(*self.scene,*self.level,raw-self.scene->base,frame,bone,context,local,error);
                }} pairBone{&world,&impl_->animation_contexts,&impl_->scene.snapshot(),&impl_->actor_source,&ps};
            NativePairSphereSources sphereSources{&impl_->scene.snapshot(),&impl_->actor_arena.snapshot(),&pairBone,&PairBone::point};
            if(!plan_native_actor_pair(ps,a,b,impl_->angle138_table,impl_->distance12c_profile,&sphereSources,&native_pair_base_sphere,plan,error)){error="Pair index="+std::to_string(i)+" a="+std::to_string(first.owner)+" b="+std::to_string(second.owner)+": "+error;return false;}
            for(const auto& patch:plan.patches){
                if((patch.slot!=a&&patch.slot!=b)||patch.offset+patch.width>364){error="Pair patch owner unavailable";return false;}
                const auto raw=std::size_t(patch.slot-ps.normal.base)+patch.offset;
                for(unsigned byte=0;byte<patch.width;++byte){ps.normal.bytes[raw+byte]=std::uint8_t(patch.value>>(8*byte));ps.normal.byte_known[raw+byte]=1;}
            }
            for(const auto& lease:{first,second}){const auto raw=std::size_t(lease.slot-ps.normal.base);states[lease.owner].state.flags=callback_read(ps.normal.bytes,raw+0x9c,4);states[lease.owner].revision=sequence;}
            ++visited;patches+=unsigned(plan.patches.size());
            switch(plan.outcome){case NativePairOutcome::Gated:++gated;break;case NativePairOutcome::Far:++far;break;case NativePairOutcome::Separated:++separated;break;case NativePairOutcome::Overlap:++overlap;break;}
        }
        //45B64 leaves7BA60/queue contents unchanged; only source actor effects publish.
        ps.last_sequence=sequence;post.sequence=sequence;post.next_source_pc=0x36164;
        impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);impl_->post_actor=post;
        if(tracePairs){std::cout<<"POST_PAIR_PASS visited="<<visited<<" gated="<<gated<<" far="<<far<<" separated="<<separated<<" overlap="<<overlap<<" patches="<<patches<<" retained_count="<<impl_->actor_pools.snapshot().auxiliary_cursor<<" next_pc="<<impl_->post_actor.next_source_pc<<"\n";}
        error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool NativeColdSceneContext::finish_post_actor_pass(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->post_actor.active||!impl_->post_actor.native_workspace||impl_->post_actor.next_source_pc!=0x364b0||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||impl_->post_actor.process_id!=process.snapshot().process_id){error="Post return requires completed geometry passes/native workspace/same process";return false;}
    auto post=impl_->post_actor;post.sequence=sequence;post.next_source_pc=0x2769c;post.active=post.native_workspace=false;
    auto frame=impl_->frame_prefix;frame.sequence=sequence;frame.next_source_pc=0x2769c;impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
const NativePostActorPassSnapshot* NativeColdSceneContext::post_actor_pass()const noexcept{return impl_&&impl_->post_actor.known?&impl_->post_actor:nullptr;}
const NativeSceneGroupBindingReceipt* NativeColdSceneContext::scene_audio_group_binding()const noexcept{
    return impl_?impl_->audio.live_scene_group_binding():nullptr;
}
bool NativeColdSceneContext::read_scene_audio_groups(std::uint32_t& secondary,std::uint32_t& primary,std::string& error)const{
    if(!impl_){error="Scene audio group owner unavailable";return false;}
    return impl_->audio.read_scene_group_globals(secondary,primary,error);
}
bool NativeColdSceneContext::finish_actor_world_matrices(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->post_actor.known||impl_->post_actor.active||impl_->frame_prefix.active||
       impl_->post_actor.next_source_pc!=0x2769c||impl_->frame_prefix.next_source_pc!=0x2769c||
       sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||
       !process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id){
        error="World matrices require current post return/same admitted process";return false;
    }
    if(!impl_->actor_pose_tables_known){error="World matrices original cached pose tables unavailable";return false;}
    NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error)){return false;}
    auto pools=impl_->actor_pools;
    if(!same_native_scene_image(impl_->scene.snapshot().original_bytes,impl_->actor_source.dpsx)){error="World matrix scene source owner differs";return false;}
    if(!native_actor_world_matrices(impl_->camera_c6_profile,impl_->actor_pose_tables,order,NativeActorFramePrefixAccess::pools(pools),error,&impl_->scene.snapshot(),
        impl_->finished.snapshot().returned&&impl_->finished.snapshot().mode==6)){return false;}
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;
    NativeActorFramePrefixAccess::pools(pools).last_sequence=sequence;
    post.sequence=frame.sequence=sequence;post.next_source_pc=frame.next_source_pc=0x276a4;
    impl_->actor_pools=std::move(pools);impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
bool NativeColdSceneContext::finish_empty_particle_step(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->camera_c6_profile.ready()||impl_->frame_prefix.active||impl_->post_actor.active||
       impl_->post_actor.next_source_pc!=0x276a4||impl_->frame_prefix.next_source_pc!=0x276a4||
       sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||
       !process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id||
       !impl_->particle_boot.snapshot().known||impl_->particle_boot.snapshot().active_head){
        error="Particle4F8FC requires actual known empty live owner/current matrices return/process";return false;
    }
    // Actual4F914 ->4FD10 ..4FD28: no record/free-list/template writes.
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;
    post.sequence=frame.sequence=sequence;post.next_source_pc=frame.next_source_pc=0x276ac;
    impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
// Source 0x4F8FC: per-frame update of the live particle/effect list (gp+0x12C0 active, gp+0x12C4 free). Handles the non-empty list that
// finish_empty_particle_step refuses. Dead records (+0x37==0) are unlinked and pushed on the free list; others age, follow an owner
// (A4 category gate against 0x7D3F4), move, jitter with two rand() draws (the NATIVE process random, same hybrid policy as the particle
// point emitter) and fade. Any unknown consumed byte, bad link, or the original BREAK (2*+0x24 == 0) refuses with nothing published.
bool NativeColdSceneContext::finish_particle_step(std::uint64_t sequence,OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->camera_c6_profile.ready()||impl_->frame_prefix.active||impl_->post_actor.active||
       impl_->post_actor.next_source_pc!=0x276a4||impl_->frame_prefix.next_source_pc!=0x276a4||
       sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||!process.snapshot().step_open||
       !process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id||
       !impl_->particle_boot.snapshot().known){
        error="Particle4F8FC requires actual known live owner/current matrices return/process";return false;
    }
    const auto& pool=impl_->particle_boot.snapshot();
    if(!pool.active_head)return finish_empty_particle_step(sequence,process,error);
    const auto& ps=impl_->actor_pools.snapshot();
    // Owner dereference: any actor slot of the normal or special pool, bytes must be known.
    const auto ownerRead=[&](std::uint32_t owner,unsigned field,std::uint32_t& value){
        for(const auto* region:{&ps.normal,&ps.special}){
            if(!region->stride||owner<region->base||(owner-region->base)%region->stride)continue;
            const auto offset=std::size_t(owner-region->base);
            if(offset+region->stride>region->bytes.size()||field+4>region->stride||!callback_bytes_known(region->bytes,region->byte_known,offset+field,4))return false;
            value=callback_read(region->bytes,offset+field,4);return true;}
        return false;};
    auto nextProcess=process;
    const auto draw=[&](std::uint32_t& value){return next_process_native_random(process.snapshot().process_id,nextProcess,value);};
    ParticleBootSnapshot next;NativeParticleUpdateReceipt receipt;
    if(!project_native_particle_update(pool,impl_->frame_prefix.category_7d3f4,ownerRead,draw,next,receipt,error))return false;
    std::cout<<"PARTICLE_UPDATE live=1 visited="<<receipt.visited<<" unlinked="<<receipt.unlinked<<" draws="<<receipt.draws<<" active_head="<<next.active_head<<" free_head="<<next.free_head<<"\n";
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;
    post.sequence=frame.sequence=sequence;post.next_source_pc=frame.next_source_pc=0x276ac;
    NativeParticlePointAccess::pool(impl_->particle_boot)=std::move(next);process=std::move(nextProcess);
    impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
bool NativeColdSceneContext::finish_world_batch(std::uint64_t sequence,const ProcessFrameBudgetProfile& profile,
    OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||impl_->frame_prefix.active||impl_->post_actor.active||!impl_->primary_input.known||
       impl_->post_actor.next_source_pc!=0x276ac||impl_->frame_prefix.next_source_pc!=0x276ac||
       sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||
       impl_->post_actor.process_id!=process.snapshot().process_id||impl_->primary_input.owner!=process.snapshot().process_id||
       impl_->primary_input.ordinal!=impl_->frame_prefix.actor_pass_ordinal||!process.snapshot().batch_index_known||
       impl_->primary_input.batch_index!=process.snapshot().batch_index_7ba6c){
        error="Batch drain requires SAME primary input/actor/post/matrix/particle returns and process counter";return false;
    }
    auto nextProcess=process;
    if(!finish_process_budget_step(profile,{true,0x276b8,process.snapshot().process_id,sequence},true,nextProcess,error)){return false;}
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;post.sequence=frame.sequence=sequence;
    post.next_source_pc=frame.next_source_pc=nextProcess.snapshot().loop_open?0x27684u:0x276e0u;
    process=nextProcess;impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
bool NativeColdSceneContext::finish_actor_audio_tail(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||impl_->frame_prefix.active||impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x276e0||
       impl_->frame_prefix.next_source_pc!=0x276e0||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||
       process.snapshot().step_open||process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id){
        error="Actor audio tail requires same returned whole batch/closed process";return false;
    }
    // r607 item 123: the source manager queue's due sample stops (0x48538 / 0x98 -> 0x487AC) before this frame's 0x369F0 pass.
    if(!impl_->audio.advance_native_sample_stops(error)){error="Actor audio sample stops: "+error;return false;}
    NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error)){return false;}
    // r607: source 0x3684C head. An actor with BC != 0 and A0 & 0x800000 compares 0x4CA0C (= *[0x788A0], 0 when that remap global is
    // NULL or the word is -1) with 1 << [0x7C6EC]; unequal releases the group (0x4CEAC(AF, BC) -> 0x4B0D4) and clears BC and B8. With a
    // zero mask (NULL global, or a 0 / -1 word) nothing equals a shifted 1, so the release is unconditional; a nonzero mask uses the
    // 0x7C6EC word borrowed from the process source view (item 93).
    // Releases stack in actor order: each is planned on the previous one's published audio state (a refusal is fatal to the run).
    {
        unsigned released=0;
        for(unsigned poolIndex=0;poolIndex<2;++poolIndex){
            const auto members=poolIndex?order.special_pass:order.normal; // r607 item 209: the special LIST (may host normal-pool children)
            for(const auto& member:members){
                auto& region=member.special?NativeActorFramePrefixAccess::pools(impl_->actor_pools).special:NativeActorFramePrefixAccess::pools(impl_->actor_pools).normal;
                const auto at=std::size_t(member.slot-region.base);
                if(!callback_bytes_known(region.bytes,region.byte_known,at+0xbc,4)||!callback_read(region.bytes,at+0xbc,4))continue;
                if(!callback_bytes_known(region.bytes,region.byte_known,at+0xa0,4)||!(callback_read(region.bytes,at+0xa0,4)&0x800000u))continue;
                std::uint32_t modeMask=0;
                if(!impl_->audio.read_sound_mode_mask(modeMask,error)){error="Actor audio mode 0x4CA0C: "+error;return false;}
                if(modeMask){
                    // 3688C: BEQ v0, 1 << [0x7C6EC] (SLLV uses the low 5 bits) keeps the group.
                    std::uint32_t index=0;
                    if(!impl_->audio.remap_index(index)){error="Actor audio mode release with a nonzero mode mask needs the 0x7C6EC word";return false;}
                    if(modeMask==(1u<<(index&31u)))continue;
                }
                if(region.byte_known[at+0xaf]!=1||region.bytes[at+0xaf]>2){error="Actor audio mode release manager AF unknown/unsupported";return false;}
                const auto& as=impl_->audio.snapshot();
                const auto releaseSequence=std::max({as.first_manager.last_sequence,as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1;
                NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
                if(!impl_->audio.plan_sound_group_release(region.bytes[at+0xaf],releaseSequence,callback_read(region.bytes,at+0xbc,4),plan,error)){error="Actor audio mode release 0x4B0D4: "+error;return false;}
                if(!impl_->audio.prepare_scene_sound_commit(plan,commit,error)){error="Actor audio mode release commit: "+error;return false;}
                if(!impl_->audio.publish_scene_sound_commit(plan,commit)){error="Actor audio mode release publication refused";return false;}
                for(unsigned b=0;b<4;++b){region.bytes[at+0xbc+b]=0;region.bytes[at+0xb8+b]=0;region.byte_known[at+0xbc+b]=region.byte_known[at+0xb8+b]=1;}
                ++released;
            }
        }
        if(released){
            NativeActorFramePrefixAccess::pools(impl_->actor_pools).last_sequence=sequence;
            if(!snapshot_actor_update_order(order,error)){return false;}
            std::cout<<"ACTOR_AUDIO_MODE_RELEASE groups="<<released<<"\n";
        }
    }
    QuantumActorSoundFrame soundFrame;
    soundFrame.spatial=&impl_->listener_profile;soundFrame.listener=&impl_->frame_listener;soundFrame.audio=&impl_->audio.snapshot();
    soundFrame.process_id=process.snapshot().process_id;soundFrame.primary_lifetime=impl_->primary_input.lifetime;soundFrame.actor_pass_ordinal=impl_->frame_prefix.actor_pass_ordinal;
    soundFrame.front_end=&impl_->front_end_sounds;soundFrame.angles=&impl_->angle138_table;soundFrame.cold_start_listener=!impl_->frame_listener.known;
    const NativeActorSoundFrameService soundService{&soundFrame,&QuantumActorSoundFrame::verify,&QuantumActorSoundFrame::front_end_active};
    if(!native_frame_actor_audio_gates(impl_->camera_c6_profile,order,impl_->actor_pools.snapshot(),error,&soundService)){return false;}
    for(const auto& u:soundFrame.distance_updates){
        // Read-only actor gating records requests in source actor/member order.
        // Publish through the same manager transaction as ASL sound updates;
        // queued command12 is consumed by the ordinary source audio frame.
        AudioSoundRequestCapture request;request.known.fill(1);
        const auto put=[&](unsigned at,std::uint32_t value,unsigned width){for(unsigned b=0;b<width;++b)request.bytes[at+b]=std::uint8_t(value>>(8*b));};
        put(0,u.far?0x80000000u:0,4);put(8,u.group,4);put(14,u.channel,2);
        const auto& as=impl_->audio.snapshot();
        const auto updateSequence=std::max({as.first_manager.last_sequence,as.second_manager.last_sequence,as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1;
        NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
        if(!impl_->audio.plan_sound_update(u.manager,updateSequence,request,plan,error)||
           !impl_->audio.prepare_scene_sound_commit(plan,commit,error)){error="Actor source distance transition: "+error;return false;}
        if(!impl_->audio.publish_scene_sound_commit(plan,commit)){error="Actor source distance transition publication refused";return false;}
    }
    if(!soundFrame.distance_updates.empty())std::cout<<"ACTOR_AUDIO_DISTANCE transitions="<<soundFrame.distance_updates.size()<<" source_command=12\n";
    std::cout<<"ACTOR_AUDIO_PASS verified="<<soundFrame.verified<<" manager0="<<soundFrame.verified_by_manager[0]<<" manager1="<<soundFrame.verified_by_manager[1]<<" manager2="<<soundFrame.verified_by_manager[2]<<" policy_pan_updates="<<soundFrame.policy_pan_updates<<" far_steady="<<soundFrame.far_steady<<" front_end="<<soundFrame.front_end_actors<<" next_pc=161512\n";
    impl_->stream_gains=std::move(soundFrame.stream_gains);
    impl_->effect_gains=std::move(soundFrame.effect_gains);
    // 369B0: B8 = the 4CEE0 active-channel mask; 369B4..369DC: a zero mask with A0 & 0x18000 == 0x18000 releases the group
    // (4CEAC(AF, BC) -> 4B0D4) and clears BC. Applied in actor order on the published audio state (a refusal is fatal).
    if(!soundFrame.b8_updates.empty()){
        unsigned releases=0;
        for(const auto& u:soundFrame.b8_updates){
            auto& region=u.special?NativeActorFramePrefixAccess::pools(impl_->actor_pools).special:NativeActorFramePrefixAccess::pools(impl_->actor_pools).normal;
            if(u.slot<region.base||(u.slot-region.base)%region.stride||std::uint64_t(u.slot-region.base)+region.stride>region.bytes.size()){error="Actor audio B8 update slot outside its pool";return false;}
            const auto at=std::size_t(u.slot-region.base);
            if(u.policy){
                // Policy group (unknown BC): the release is the known NULL group and the end of its recorded requests.
                if(u.release){
                    for(unsigned b=0;b<4;++b){region.bytes[at+0xbc+b]=0;region.byte_known[at+0xbc+b]=1;}
                    auto& list=impl_->front_end_sounds;
                    for(auto it=list.begin();it!=list.end();){if(it->slot==u.slot&&it->manager==u.manager)it=list.erase(it);else ++it;}
                    ++releases;
                }
            }else if(u.release){
                if(u.manager>2){error="Actor audio B8 release manager AF unsupported";return false;}
                const auto& as=impl_->audio.snapshot();
                const auto releaseSequence=std::max({as.first_manager.last_sequence,as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1;
                NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
                if(!impl_->audio.plan_sound_group_release(u.manager,releaseSequence,u.group,plan,error)){error="Actor audio B8 release 0x4B0D4: "+error;return false;}
                if(!impl_->audio.prepare_scene_sound_commit(plan,commit,error)){error="Actor audio B8 release commit: "+error;return false;}
                if(!impl_->audio.publish_scene_sound_commit(plan,commit)){error="Actor audio B8 release publication refused";return false;}
                for(unsigned b=0;b<4;++b){region.bytes[at+0xbc+b]=0;region.byte_known[at+0xbc+b]=1;}
                ++releases;
            }
            for(unsigned b=0;b<4;++b){region.bytes[at+0xb8+b]=std::uint8_t(u.mask>>(8*b));region.byte_known[at+0xb8+b]=1;}
        }
        NativeActorFramePrefixAccess::pools(impl_->actor_pools).last_sequence=sequence;
        {const auto c=impl_->audio.sample_stop_counts();std::cout<<"ACTOR_AUDIO_B8 updates="<<soundFrame.b8_updates.size()<<" releases="<<releases<<" sample_stops="<<c.scheduled<<"/"<<c.released<<"/"<<c.applied<<"/"<<c.inactive<<"/"<<c.held<<"/"<<c.deferred<<"/"<<c.unscheduled<<" pending="<<c.pending<<" drained="<<c.drained<<" drain_blocked="<<c.drain_blocked<<"\n";}
    }
    for(auto& g:impl_->stream_gains)for(const auto& v:impl_->stream_volumes)if(v.first==g.group)g.volume=v.second;
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;
    post.sequence=frame.sequence=sequence;post.next_source_pc=frame.next_source_pc=0x276e8;
    impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
bool NativeColdSceneContext::finish_runtime_audio(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||impl_->frame_prefix.active||impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x276e8||
       impl_->frame_prefix.next_source_pc!=0x276e8||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||
       process.snapshot().step_open||process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id){
        error="Runtime4D210 requires actual actor audio return/same closed process";return false;
    }
    const auto& marker=impl_->scene.doors().snapshot();const auto& scene=impl_->scene.snapshot();
    if(!marker.known||!marker.marker_known){error="Runtime audio current78AD4 marker unknown";return false;}
    std::uint32_t volume=0;
    if(marker.marker){
        if(marker.marker<scene.base||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(marker.marker-scene.base)+0x4e,2)){
            error="Runtime audio current marker+4E source half unavailable";return false;
        }
        volume=(callback_read(scene.bytes,std::size_t(marker.marker-scene.base)+0x4e,2)&0x7f00u)>>8;
    }
    std::uint32_t secondary=0,primary=0;
    if(!impl_->audio.read_scene_group_globals(secondary,primary,error)){return false;}
    std::uint32_t left=volume,right=volume;
    // r607 item 103 NATIVE POLICY (backend only): the first frame after a cold scene load (load menu "Load and continue", game-over
    // Continue) has no retained 0x240D4 listener yet when the scene's environment group is already live: that one frame uses the
    // unpanned runtime gain (as without an environment group); every later frame has the listener of the previous pass.
    if(secondary&&primary&&!impl_->frame_listener.known){
        std::cout<<"RUNTIME_ENVIRONMENT_NO_LISTENER secondary="<<secondary<<" primary="<<primary<<" ordinal="<<impl_->frame_prefix.actor_pass_ordinal<<"\n";
        if(!impl_->audio.apply_native_runtime_gain(impl_->runtime_gain_profile,volume,volume,error)){return false;}
    }else if(secondary&&primary){
        if(!impl_->frame_listener.known||impl_->frame_listener.owner!=process.snapshot().process_id||
           impl_->frame_listener.generation!=impl_->primary_input.lifetime||impl_->frame_listener.quantum+1!=impl_->frame_prefix.actor_pass_ordinal){error="Spatial runtime retained SAME process/listener unavailable owner="+std::to_string(impl_->frame_listener.owner)+"/"+std::to_string(process.snapshot().process_id)+
            " generation="+std::to_string(impl_->frame_listener.generation)+"/"+std::to_string(impl_->primary_input.lifetime)+" quantum="+std::to_string(impl_->frame_listener.quantum)+
            " ordinal="+std::to_string(impl_->frame_prefix.actor_pass_ordinal);return false;}
        if(!impl_->audio.apply_native_scene_environment(impl_->distance12c_profile,impl_->frame_listener,impl_->runtime_gain_profile,volume,sequence,impl_->scene,left,right,error))return false;
        std::cout<<"RUNTIME_ENVIRONMENT_PASS secondary="<<secondary<<" primary="<<primary<<" left="<<left<<" right="<<right<<" next_pc=161520\n";
    }else if(!impl_->audio.apply_native_runtime_gain(impl_->runtime_gain_profile,volume,volume,error)){return false;}
    auto post=impl_->post_actor;auto frame=impl_->frame_prefix;post.sequence=frame.sequence=sequence;
    post.next_source_pc=frame.next_source_pc=0x276f0;impl_->post_actor=post;impl_->frame_prefix=frame;error.clear();return true;
}
bool NativeColdSceneContext::snapshot_mode_listener_camera(ActorInstance& camera,std::uint32_t& cameraSlot,std::string& error)const{
    if(!impl_||impl_->native_retired||!impl_->actor_pools.snapshot().known){error="Mode camera needs actual current actor pools";return false;}
    const auto& pool=impl_->actor_pools.snapshot();cameraSlot=pool.shared_words[6][1];
        if(cameraSlot){
            NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error)){return false;}
            const auto member=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==cameraSlot;});
            if(member==order.normal.end()||!impl_->camera_c6_binding.known||impl_->camera_c6_binding.slot!=cameraSlot||
               impl_->camera_c6_binding.runtime_id!=member->record_index){error="Listener current78A28 not actual live C6 camera";return false;}
            const auto at=std::size_t(cameraSlot-pool.normal.base);
            if(!callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0x24,8)||
               !callback_bytes_known(pool.normal.bytes,pool.normal.byte_known,at+0x34,12)){error="Listener current camera source pose unknown";return false;}
            camera.actor_id=int(member->record_index);
            const auto signedBits=[](std::uint32_t bits){std::int32_t result;std::memcpy(&result,&bits,4);return result;};
            for(unsigned axis=0;axis<2;++axis){camera.pose.angles_q12[axis]=signedBits(callback_read(pool.normal.bytes,at+0x24+4*axis,4));}
            for(unsigned axis=0;axis<3;++axis){camera.pose.position[axis]=signedBits(callback_read(pool.normal.bytes,at+0x34+4*axis,4));}
        }
    error.clear();return true;
}
const NativeModeCameraReturnReceipt* NativeColdSceneContext::source_mode_camera_return()const noexcept{
    return impl_&&impl_->mode_camera_return.returned?&impl_->mode_camera_return:nullptr;
}
bool NativeColdSceneContext::finish_source_modal_camera_return(const NativeModalPrimaryInputReceipt& input,const OwnedProcessFrameBudget& process,
    SourceAudioListener& listener,std::string& error){
    if(!impl_||impl_->native_retired||!input.returned||input.source_return!=0x2772c||input.scene!=impl_->cpu_frame.scene_owner||input.ordinal!=impl_->cpu_frame.ordinal||
       !impl_->cpu_frame.begun||!impl_->cpu_frame.published||impl_->frame_prefix.active||impl_->post_actor.active||process.snapshot().step_open||process.snapshot().loop_open||
       !impl_->frame_prefix.known||impl_->frame_prefix.process_id!=process.snapshot().process_id||impl_->primary_input.owner!=process.snapshot().process_id||
       impl_->primary_input.lifetime!=input.after.lifetime){error="Modal2772C requires actual27724 return and same closed world/process";return false;}
    const auto& old=impl_->mode_camera_return;
    if(old.returned&&old.scene==input.scene&&old.ordinal==input.ordinal){listener=old.after;error.clear();return true;}
    if(!impl_->mode_camera_profile.ready()&&!prepare_native_mode_camera_return(impl_->source_gam,impl_->mode_camera_profile,error))return false;
    ActorInstance camera;std::uint32_t slot=0;if(!snapshot_mode_listener_camera(camera,slot,error))return false;
    NativeModeCameraReturnReceipt next;
    if(!plan_native_mode_camera_return(impl_->mode_camera_profile,impl_->listener_profile,slot?&camera:nullptr,process.snapshot().process_id,
        impl_->primary_input.lifetime,impl_->frame_prefix.actor_pass_ordinal,impl_->frame_listener,next,error))return false;
    next.scene=input.scene;next.ordinal=input.ordinal;next.camera_slot=slot;next.pool_generation=impl_->actor_pools.snapshot().generation;
    next.total_calls=old.total_calls+1;next.actor_calls=old.actor_calls;next.modal_calls=old.modal_calls+1;
    impl_->frame_listener=next.after;listener=next.after;impl_->mode_camera_return=std::move(next);error.clear();return true;
}
bool NativeColdSceneContext::finish_frame_listener(std::uint64_t sequence,const OwnedProcessFrameBudget& process,
    bool controlKnown,std::uint32_t control,SourceAudioListener& listener,std::string& error){
    if(!impl_||impl_->native_retired||!controlKnown||impl_->frame_prefix.active||impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x276f0||
       impl_->frame_prefix.next_source_pc!=0x276f0||sequence<=impl_->post_actor.sequence||sequence<impl_->sequence()||
       process.snapshot().step_open||process.snapshot().loop_open||impl_->post_actor.process_id!=process.snapshot().process_id||
       !impl_->primary_input.known||impl_->primary_input.owner!=process.snapshot().process_id){
        error="Frame listener requires actual runtime audio return/same process/known caller control";return false;
    }
    try{
        auto raw=impl_->progress;auto save=impl_->typed_save;auto nextListener=listener;
        if(control&1u){
            // Original27708/2770C uses811A0+17E0 =82980, primary+560.
            std::uint32_t saveWord=0;
            for(unsigned b=0;b<4;++b){if(!raw.primary_known[0x560+b]){error="Frame caller required82980 save word unknown";return false;}saveWord|=std::uint32_t(raw.primary[0x560+b])<<(8*b);}
            if(saveWord){
                for(unsigned b=0;b<4;++b){raw.primary[0x560+b]=std::uint8_t(0x8000u>>(8*b));raw.primary_known[0x560+b]=1;}
                raw.last_sequence=sequence;
                if(!observe_selected_progress_image(raw,impl_->gameplay_progress,save,error)){return false;}
            }
        }
        // r607 item 88: 27028 at 2725C, mode 3 with 77610 == 0 (this frame ran its world): primary+0x56C (8298C, the play time in
        // frames that 3426C shows on a save slot) += 1. Nothing in the frame reads it, so it is applied here, once per gameplay frame.
        if(impl_->finished.snapshot().returned&&impl_->finished.snapshot().mode==3&&!(impl_->cpu_frame.begun&&impl_->cpu_frame.play_time_owned)){
            bool known=true;std::uint32_t frames=0;
            for(unsigned b=0;b<4;++b){known=known&&raw.primary_known[0x56c+b];frames|=std::uint32_t(raw.primary[0x56c+b])<<(8*b);}
            if(known){
                ++frames;for(unsigned b=0;b<4;++b)raw.primary[0x56c+b]=std::uint8_t(frames>>(8*b));
                raw.last_sequence=sequence;
                if(!observe_selected_progress_image(raw,impl_->gameplay_progress,save,error)){return false;}
            }else ++impl_->play_time_unknown;
        }
        ActorInstance camera;std::uint32_t cameraSlot=0;if(!snapshot_mode_listener_camera(camera,cameraSlot,error))return false;
        NativeModeCameraReturnReceipt modeCamera;const bool sourceMode=impl_->cpu_frame.begun&&impl_->cpu_frame.budget_carried;
        if(sourceMode){
            if(!impl_->mode_camera_profile.ready()&&!prepare_native_mode_camera_return(impl_->source_gam,impl_->mode_camera_profile,error))return false;
            const auto& old=impl_->mode_camera_return;
            if(old.returned&&old.scene==impl_->cpu_frame.scene_owner&&old.ordinal==impl_->cpu_frame.ordinal){error="Actor camera return repeated inside the same mode";return false;}
            if(!plan_native_mode_camera_return(impl_->mode_camera_profile,impl_->listener_profile,cameraSlot?&camera:nullptr,process.snapshot().process_id,
                impl_->primary_input.lifetime,impl_->frame_prefix.actor_pass_ordinal,listener,modeCamera,error))return false;
            modeCamera.actor_path=true;modeCamera.scene=impl_->cpu_frame.scene_owner;modeCamera.ordinal=impl_->cpu_frame.ordinal;
            modeCamera.camera_slot=cameraSlot;modeCamera.pool_generation=impl_->actor_pools.snapshot().generation;
            modeCamera.total_calls=old.total_calls+1;modeCamera.actor_calls=old.actor_calls+1;modeCamera.modal_calls=old.modal_calls;nextListener=modeCamera.after;
        }else if(!update_source_audio_listener(impl_->listener_profile,cameraSlot?&camera:nullptr,process.snapshot().process_id,
            impl_->primary_input.lifetime,impl_->frame_prefix.actor_pass_ordinal,nextListener,error)){return false;}
        auto post=impl_->post_actor;auto frame=impl_->frame_prefix;post.sequence=frame.sequence=sequence;
        post.next_source_pc=frame.next_source_pc=0x27748; // Full gameplay-frame JR delay complete; caller routing separate.
        impl_->progress=std::move(raw);impl_->typed_save=std::move(save);impl_->post_actor=post;impl_->frame_prefix=frame;
        impl_->frame_listener=nextListener;listener=nextListener;if(sourceMode)impl_->mode_camera_return=std::move(modeCamera);error.clear();return true;
    }catch(const std::bad_alloc&){error="Frame listener allocation refused before publication";return false;}
}
bool NativeColdSceneContext::begin_post_actor_pass(std::uint64_t sequence,const OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||impl_->post_actor.active||impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27694||sequence<impl_->sequence()||!process.snapshot().initialized||!process.snapshot().step_open||!process.snapshot().loop_open||process.snapshot().process_id!=impl_->frame_prefix.process_id||!impl_->progress.dirty_known){error="Post actor entry requires current actor-return/same process/known dirty state";return false;}
    auto pools=impl_->actor_pools;auto states=impl_->actor_vm;NativeActorUpdateOrder order;
    if(!snapshot_actor_update_order(order,error))return false;
    if(impl_->progress.dirty_7ba68){
        if(!scene_postloop_belongs_to_scene(impl_->cells,impl_->scene)){error="Post actor cell backing belongs to a different loaded scene";return false;}
        for(const auto& member:order.normal)if(member.record_index>=states.size()||!states[member.record_index].known||states[member.record_index].slot!=member.slot||states[member.record_index].state.flags!=member.flags_9c){error="Post actor current VM/pool flags differ";return false;}
        if(!native_rebuild_actor_pairs(impl_->camera_c6_profile,order,impl_->progress,impl_->scene.snapshot(),impl_->cells.snapshot(),NativeActorFramePrefixAccess::pools(pools),error))return false;
        for(const auto& member:order.normal){const auto at=std::size_t(member.slot-pools.snapshot().normal.base)+0x9c;states[member.record_index].state.flags=callback_read(pools.snapshot().normal.bytes,at,4);states[member.record_index].revision=sequence;}
    }
    NativePostActorPassSnapshot post;post.known=post.active=post.native_workspace=true;post.generation=pools.snapshot().generation;post.process_id=process.snapshot().process_id;post.sequence=sequence;post.next_source_pc=0x35ff8;post.pairs=pools.snapshot().auxiliary_cursor;post.dirty_rebuilt=impl_->progress.dirty_7ba68!=0;
    NativeActorFramePrefixAccess::pools(pools).last_sequence=sequence;
    impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);impl_->post_actor=post;return true;
}
bool NativeColdSceneContext::finish_actor_frame_tail(std::uint64_t sequence,
    const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.known||!impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x35edc||
       impl_->frame_prefix.captured_next_known||sequence<=impl_->frame_prefix.sequence||sequence<impl_->sequence()||
       impl_->frame_prefix.process_id!=process.snapshot().process_id){error="Actor tail requires current returned special pass/same process";return false;}
    auto next=process;auto frame=impl_->frame_prefix;
    if(!finish_process_actor_tail(profile,{true,0x35edc,frame.process_id,sequence},frame.actor_pass_ordinal,next,error))return false;
    frame.active=false;frame.sequence=sequence;frame.next_source_pc=0x27694;
    // No allocation or other fallible publication after both owners validated.
    process=std::move(next);impl_->frame_prefix=frame;return true;
}
bool NativeColdSceneContext::run_special_frame_actor(const std::filesystem::path& gam,std::size_t budget,
    std::uint64_t sequence,const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,
    NativeActorQuantum& out,std::string& error,NativeSourceViewState* sourceView){
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.active||gam!=impl_->source_gam||
       (impl_->frame_prefix.next_source_pc!=0x35e48&&impl_->frame_prefix.next_source_pc!=0x35e68)||
       impl_->frame_prefix.process_id!=process.snapshot().process_id||!profile.ready()||
       !process.snapshot().initialized||!process.snapshot().step_open||!process.snapshot().loop_open){
        error="Special actor visit requires SAME admitted source frame/process";return false;
    }
    NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error))return false;
    const auto& frame=impl_->frame_prefix;
    const auto slot=frame.next_source_pc==0x35e48?impl_->actor_pools.snapshot().shared_words[12][1]:frame.special_cursor;
    if(frame.next_source_pc==0x35e68&&!frame.special_cursor_known){error="Special cached cursor unknown";return false;}
    // r607 item 209: the special LIST (special_pass) may host normal-pool D9 children of special parents.
    const auto member=std::find_if(order.special_pass.begin(),order.special_pass.end(),[&](const auto& m){return m.slot==slot;});
    if(!slot||member==order.special_pass.end()){error="Special current cursor has no owned membership";return false;}
    return run_actor_quantum_impl(member->record_index,budget,sequence,&profile,&process,out,error,&gam,sourceView);
}
bool NativeColdSceneContext::advance_empty_special_actor_pass(std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||sequence<impl_->sequence()){error="Special phase current world revision unavailable";return false;}
    NativeActorUpdateOrder order;
    if(!snapshot_actor_update_order(order,error))return false;
    if(!order.special_pass.empty()){error="Nonempty special pass requires source execution";return false;}
    auto frame=impl_->frame_prefix;
    if(!hp1native::advance_empty_special_actor_pass(impl_->frame_prefix_profile,impl_->actor_pools.snapshot(),sequence,frame,error))return false;
    impl_->frame_prefix=frame;return true;
}
bool NativeColdSceneContext::resume_normal_frame_cursor(std::uint64_t sequence,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.active||(impl_->frame_prefix.next_source_pc!=0x35e38&&impl_->frame_prefix.next_source_pc!=0x35e34)||
       !impl_->frame_prefix.captured_next_known||sequence<impl_->sequence()){
        error="Frame resume requires completed actor and captured source7B590";return false;
    }
    NativeActorUpdateOrder order;
    if(!snapshot_actor_update_order(order,error))return false;
    const auto cursor=impl_->frame_prefix.captured_next_7b590;
    // Validate current membership, never reread completed actor+C to choose next.
    if(cursor&&std::none_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==cursor;})){
        error="Captured next needs current owned normal membership";return false;
    }
    auto frame=impl_->frame_prefix;frame.normal_cursor=cursor;frame.sequence=sequence;
    frame.captured_next_known=false;frame.next_source_pc=cursor?0x35d5c:0x35e48;
    impl_->frame_prefix=frame;return true;
}
bool NativeColdSceneContext::run_first_normal_frame_actor(const std::filesystem::path& gam,std::size_t budget,std::uint64_t sequence,
    const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,NativeActorQuantum& out,std::string& error,NativeSourceViewState* sourceView){
    if(!impl_||impl_->native_retired||!impl_->frame_prefix.active||
       (impl_->frame_prefix.next_source_pc!=0x35d4c&&impl_->frame_prefix.next_source_pc!=0x35d5c)||
       impl_->frame_prefix.captured_next_known||!impl_->frame_prefix.normal_cursor){error="Frame transaction requires current normal cursor";return false;}
    NativeActorUpdateOrder order;
    if(!snapshot_actor_update_order(order,error))return false;
    const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==impl_->frame_prefix.normal_cursor;});
    if(found==order.normal.end()){error="Current frame cursor lacks owned membership";return false;}
    return run_actor_quantum_impl(found->record_index,budget,sequence,&profile,&process,out,error,&gam,sourceView);
}
namespace {
struct ActorHistoryProfileSample {
    using Clock=std::chrono::steady_clock;
    enum Phase {copy, setup, script, checks, publish, phaseCount};
    enum Owner {arenaBytes, arenaHandles, arenaCells, actorHandles, localHandles, births, animation, ownerCount};
    struct Window {
        char scene[32]{};
        std::size_t calls=0,scripts=0,compactions=0,max_history=0,max_candidates=0,max_sounds=0;
        std::uint64_t candidates=0;
        Clock::duration total{},compact{},validate{};
        std::array<Clock::duration,phaseCount> phases{};
        std::array<std::size_t,ownerCount> owners{};
    };
    static Window& window()noexcept{static thread_local Window value;return value;}

    const char* scene;
    std::uint64_t sequence;
    Clock::time_point start=Clock::now();
    Clock::time_point phaseStart=start;
    Clock::duration compact{},validate{};
    std::array<Clock::duration,phaseCount> phases{};
    std::array<std::size_t,ownerCount> owners{};
    std::size_t history=0,candidates=0,sounds=0;
    bool compacted=false,ranScript=false;

    ActorHistoryProfileSample(const char* name,std::uint64_t serial)noexcept:scene(name),sequence(serial){}
    void finish(Phase phase){
        const auto now=Clock::now();
        phases[phase]=now-phaseStart;
        phaseStart=now;
    }
    ~ActorHistoryProfileSample(){
        auto& sample=window();
        if(std::strncmp(sample.scene,scene,sizeof(sample.scene)-1)!=0){
            sample={};
            std::snprintf(sample.scene,sizeof(sample.scene),"%s",scene);
        }
        ++sample.calls;
        sample.scripts+=ranScript;
        sample.compactions+=compacted;
        sample.total+=Clock::now()-start;
        sample.compact+=compact;
        sample.validate+=validate;
        sample.candidates+=candidates;
        sample.max_history=std::max(sample.max_history,history);
        sample.max_candidates=std::max(sample.max_candidates,candidates);
        sample.max_sounds=std::max(sample.max_sounds,sounds);
        for(std::size_t i=0;i<phaseCount;++i)sample.phases[i]+=phases[i];
        for(std::size_t i=0;i<ownerCount;++i)sample.owners[i]=std::max(sample.owners[i],owners[i]);
        if(sample.calls==4096){
            const auto ms=[](Clock::duration value){return std::chrono::duration<double,std::milli>(value).count();};
            std::fprintf(stderr,"ACTOR_HISTORY_PROFILE scene=%s sequence=%llu calls=%zu total_ms=%.3f compact_ms=%.3f validate_ms=%.3f compactions=%zu history=%zu candidates=%llu max_candidates=%zu sounds=%zu\n",
                scene,static_cast<unsigned long long>(sequence),sample.calls,ms(sample.total),ms(sample.compact),ms(sample.validate),
                sample.compactions,sample.max_history,static_cast<unsigned long long>(sample.candidates),sample.max_candidates,sample.max_sounds);
            std::fprintf(stderr,"ACTOR_QUANTUM_PROFILE scene=%s sequence=%llu scripts=%zu copy_ms=%.3f setup_ms=%.3f script_ms=%.3f checks_ms=%.3f publish_ms=%.3f arena_bytes=%zu arena_handles=%zu arena_cells=%zu actor_handles=%zu local_handles=%zu births=%zu animation=%zu\n",
                scene,static_cast<unsigned long long>(sequence),sample.scripts,ms(sample.phases[copy]),ms(sample.phases[setup]),
                ms(sample.phases[script]),ms(sample.phases[checks]),ms(sample.phases[publish]),sample.owners[arenaBytes],
                sample.owners[arenaHandles],sample.owners[arenaCells],sample.owners[actorHandles],sample.owners[localHandles],
                sample.owners[births],sample.owners[animation]);
            sample={};
        }
    }
};
}
bool NativeColdSceneContext::run_actor_quantum_impl(std::uint32_t index,std::size_t budget,std::uint64_t sequence,
    const ProcessFrameBudgetProfile* processProfile,OwnedProcessFrameBudget* processOwner,NativeActorQuantum& out,std::string& error,const std::filesystem::path* frameGam,NativeSourceViewState* sourceView){
    error.clear();
    if(!impl_||impl_->native_retired||impl_->scene_heap_boundary.snapshot().reclaimed||impl_->resource_only||impl_->post_actor.active||!impl_->actor_return.returned||!impl_->gameplay_progress_known||index>=impl_->actor_vm.size()||
       !impl_->actor_vm[index].known||!budget||budget>65536||sequence<impl_->sequence()){
        error="Native actor quantum current owner/budget/order unavailable";return false;
    }
    const bool special=impl_->actor_vm[index].special;
    // r607 item 209: the PASS (35E48/35E68 special list walk) is distinct from the POOL: a normal-pool actor hosted in the special list
    // runs in the special pass (35E68: 3515C / A0 gates / 358BC / 36EC4; no 3534C, no category gate, no E0/130 clears).
    const bool passSpecial=frameGam&&(impl_->frame_prefix.next_source_pc==0x35e48||impl_->frame_prefix.next_source_pc==0x35e68||
        (impl_->frame_prefix.next_source_pc==0x36f78&&impl_->frame_prefix.current_special));
    if(special&&(!frameGam||(impl_->frame_prefix.next_source_pc!=0x35e48&&impl_->frame_prefix.next_source_pc!=0x35e68&&
       !(impl_->frame_prefix.next_source_pc==0x36f78&&impl_->frame_prefix.current_special)))){
        error="Special VM requires genuine special frame admission";return false;
    }
    if(processOwner&&(!processProfile||!processProfile->ready()||!processOwner->snapshot().initialized||
       !processOwner->snapshot().process_id||!processOwner->snapshot().step_open||!processOwner->snapshot().loop_open)){
        error="Native actor quantum requires qualified admitted process budget";return false;
    }
    if(sourceView&&(!processOwner||!sourceView->known||!sourceView->projection.known||
       sourceView->process_id!=processOwner->snapshot().process_id||sourceView->sequence>sequence)){
        error="Actor projection requires current borrowed SAME process view";return false;
    }
    if(sourceView)impl_->audio.borrow_remap_index(sourceView->word_7c6ec);
    static const bool profileEnabled=std::getenv("HP1_PROFILE_ACTOR_HISTORY")!=nullptr;
    std::optional<ActorHistoryProfileSample> profileSample;
    if(profileEnabled){
        profileSample.emplace(impl_->entry.filename.c_str(),sequence);
        profileSample->history=impl_->actor_quanta.size();
        profileSample->sounds=impl_->front_end_sounds.size();
    }
    // r607 item 132: MEMORY BOUND (PC). The quantum history is append-only evidence (2.6 KB per entry; ~50 actors per frame grew
    // a 45k-frame run to 6.5 GB). The only reader of OLD entries is the request index below, which visits only entries for which
    // native_history_needs_request_validation holds; it also needs the last entry as its sync boundary. Compaction keeps exactly
    // those (in order) and resets the derived index, as its contract requires after any replacement. No gameplay state changes.
    if(impl_->actor_quanta.size()>=16384){
        std::vector<NativeActorQuantum> kept;
        try{
            for(std::size_t i=0;i+1<impl_->actor_quanta.size();++i)if(native_history_needs_request_validation(impl_->actor_quanta[i].result))kept.push_back(impl_->actor_quanta[i]);
            kept.push_back(impl_->actor_quanta.back());
        }catch(const std::bad_alloc&){error="Actor history compaction allocation refused";return false;}
        impl_->actor_quanta=std::move(kept);impl_->request_history_index.reset();
        if(profileSample){
            profileSample->compacted=true;
            profileSample->compact=ActorHistoryProfileSample::Clock::now()-profileSample->start;
        }
    }
    try{impl_->request_history_index.synchronize(impl_->actor_quanta);}
    catch(const std::exception& ex){error=ex.what();return false;}
    const auto* pendingIndices=impl_->request_history_index.candidates(index);
    if(profileSample&&pendingIndices)profileSample->candidates=pendingIndices->size();
    if(pendingIndices)for(const auto pendingIndex:*pendingIndices){
        const auto& pending=impl_->actor_quanta[pendingIndex];
        const auto& result=pending.result;
        bool spawnApplied=!result.actor_spawned;
        if(result.actor_spawned&&result.actor_spawn_owned&&result.spawned_actor_id>=0&&result.actor_spawn_count&&std::uint32_t(result.spawned_actor_id)+1>=result.actor_spawn_count){
            spawnApplied=true;const auto first=std::uint32_t(result.spawned_actor_id)+1-result.actor_spawn_count;
            for(std::uint32_t n=0;n<result.actor_spawn_count;++n)spawnApplied=spawnApplied&&std::any_of(impl_->dynamic_bindings.begin(),impl_->dynamic_bindings.end(),[&](const auto& birth){return birth.ready()&&birth.runtime_id()==first+n&&birth.publication_revision()>=pending.sequence;});
        }

        if(pending.record_index==index&&(result.trigger_count!=result.trigger_applied_count||result.event_count||!spawnApplied||
            result.list_move_count||(result.dialogue_owner_assigned&&!result.dialogue_owner_applied))){
            error="Native actor quantum has unapplied world requests: triggers="+std::to_string(result.trigger_count-result.trigger_applied_count)+
                " events="+std::to_string(result.event_count)+" spawn="+std::to_string(!spawnApplied)+" list="+std::to_string(result.list_move_count)+
                " dialogue="+std::to_string(result.dialogue_owner_assigned&&!result.dialogue_owner_applied);return false;
        }
    }
    if(profileSample){
        profileSample->phaseStart=ActorHistoryProfileSample::Clock::now();
        profileSample->validate=profileSample->phaseStart-profileSample->start-profileSample->compact;
    }
    try{
        const auto& profile=impl_->actor_vm_profile; // Qualified at bootstrap, same live owner.
        auto states=impl_->actor_vm;auto births=impl_->dynamic_bindings;auto pools=impl_->actor_pools;auto arena=impl_->actor_arena;
        auto animationContexts=impl_->animation_contexts;
        OwnedProcessFrameBudget processNext;if(processOwner)processNext=*processOwner;

        auto globals=impl_->actor_globals;auto progress=impl_->gameplay_progress;auto allocation=impl_->gameplay_allocation;
        auto particlePool=impl_->particle_boot;
        auto templates=impl_->templates;auto references=impl_->template_references;auto shared=impl_->scene_shared;auto arenaReferences=impl_->arena_references;auto globalReferences=impl_->global_references;auto localReferences=impl_->local_reference_bank;auto actorReferences=impl_->actor_reference_bank;
        auto raw=impl_->progress;auto save=impl_->typed_save;auto mode=impl_->progression;
        auto book=impl_->book;auto bookHeap=impl_->heap;
        if(profileSample){
            profileSample->finish(ActorHistoryProfileSample::copy);
            profileSample->owners={arena.snapshot().bytes.size(),arenaReferences.handles.size(),
                arenaReferences.scene_cells.size(),actorReferences.handles.size(),localReferences.handles.size(),
                births.size(),animationContexts.entries.size()};
        }
        struct ProjectionStage {
            NativeProcessProjection next;std::uint32_t writes=0;
            static bool set(void* user,std::uint32_t q12)noexcept{
                if(!user)return false;
                auto& self=*static_cast<ProjectionStage*>(user);
                if(self.writes==UINT32_MAX||!set_native_projection_asl1c0(self.next,q12))return false;
                ++self.writes;return true;
            }
        } projectionStage;
        if(sourceView)projectionStage.next=sourceView->projection;
        struct LabelStage {
            NativeWorldLabelState next;const NativeSourceViewState* view=nullptr;const NativeProcessProjection* projection=nullptr;const OwnedProcessFrameBudget* process=nullptr;
            Impl* resources=nullptr;const std::filesystem::path* wad=nullptr;const LevelStrings* strings=nullptr;std::size_t language=0;std::uint32_t runtime=0;std::uint64_t sequence=0;bool changed=false;
            std::string refusal;
            static bool project(void* user,std::int32_t x,std::int32_t y,std::int32_t z){
                auto& self=*static_cast<LabelStage*>(user);self.refusal.clear();
                if(!self.view||!self.projection||!self.view->known||!self.projection->known||!self.next.frame_open||
                   self.next.owner!=self.view->process_id||self.sequence<self.next.sequence){self.refusal="current process/label frame unavailable";return false;}
                const auto& bytes=self.view->view;const auto& known=self.view->view_known;NativeSourceProjection input;
                for(unsigned i=0;i<9;++i){if(known[2*i]!=1||known[2*i+1]!=1){self.refusal="camera rotation unknown";return false;}input.rotation[i]=native_cell_detail::s16(native_cell_detail::word(bytes.data(),2*i,2));}
                for(unsigned i=0;i<3;++i){for(unsigned b=0;b<4;++b)if(known[20+4*i+b]!=1){self.refusal="camera translation unknown";return false;}input.translation[i]=native_cell_detail::word(bytes.data(),20+4*i);}
                input.focal=self.projection->h_focal;input.offset_x=std::int32_t(self.projection->width)*32768;input.offset_y=std::int32_t(self.projection->height)*32768;
                const auto point=native_project_world_label(input,{x,y,z});
                self.next.anchor_x=point[0];self.next.anchor_y=point[1];self.next.anchor_known=true;self.next.sequence=self.sequence;++self.next.project_calls;self.changed=true;return true;
            }
            static bool anchor(void* user,std::int32_t x,std::int32_t y){
                auto& self=*static_cast<LabelStage*>(user);self.refusal.clear();
                if(!self.view||!self.view->known||!self.next.frame_open||self.next.owner!=self.view->process_id||self.sequence<self.next.sequence){self.refusal="current process/label frame unavailable";return false;}
                self.next.anchor_x=x;self.next.anchor_y=y;self.next.anchor_known=true;self.next.sequence=self.sequence;self.changed=true;return true;
            }
            static bool right(void* user,std::uint32_t id){
                auto& self=*static_cast<LabelStage*>(user);self.align_right=true;const auto ok=centered(user,id);self.align_right=false;return ok;
            }
            static bool left(void* user,std::uint32_t id){
                auto& self=*static_cast<LabelStage*>(user);self.align_left=true;const auto ok=centered(user,id);self.align_left=false;return ok;
            }
            static bool empty(void* user,std::uint32_t id,bool& out){
                auto& self=*static_cast<LabelStage*>(user);self.refusal.clear();
                if(!self.resources||!self.wad||!self.resources->ensure_level_text(*self.wad,self.refusal))return false;
                self.strings=self.resources->level_text.get();if(!self.strings){self.refusal="scene strings unavailable";return false;}
                const auto* text=find_level_string(*self.strings,self.language,id);if(!text){self.refusal="scene string unavailable";return false;}
                return native_world_label_empty(text->glyphs,out,self.refusal);
            }
            static bool number(void* user,std::uint32_t id,std::int32_t& out){
                auto& self=*static_cast<LabelStage*>(user);self.refusal.clear();
                if(!self.resources||!self.wad||!self.resources->ensure_level_text(*self.wad,self.refusal))return false;
                self.strings=self.resources->level_text.get();if(!self.strings){self.refusal="scene strings unavailable";return false;}
                const auto* text=find_level_string(*self.strings,self.language,id);if(!text){self.refusal="scene string unavailable";return false;}
                return native_world_label_number(text->glyphs,out,self.refusal);
            }
            bool align_right=false; // r607: set only during right() (ASL 0x1EF)
            bool align_left=false;  // r607: set only during left() (ASL 0x1EE)
            static bool centered(void* user,std::uint32_t id){
                auto& self=*static_cast<LabelStage*>(user);self.refusal.clear();
                if(!self.resources||!self.wad||!self.resources->ensure_level_text(*self.wad,self.refusal))return false;
                self.strings=self.resources->level_text.get();
                if(!self.view||!self.strings||!self.next.anchor_known||!self.next.frame_open||self.next.owner!=self.view->process_id||
                   self.sequence<self.next.sequence||self.next.pending.size()>=NativeWorldLabelState::capacity){self.refusal="current process/string/anchor or native presentation capacity unavailable";return false;}
                const auto* text=find_level_string(*self.strings,self.language,id);if(!text){self.refusal="scene label string unavailable";return false;}
                NativeWorldLabel label;label.x=self.next.anchor_x;label.y=self.next.anchor_y;label.runtime=self.runtime;label.string_id=id;label.right_aligned=self.align_right;label.left_aligned=self.align_left;
                if(!native_world_label_text(text->glyphs,label.text,self.refusal))return false;
                std::size_t originalStart=text->glyphs[0]==35?2u:0u;if(text->glyphs[originalStart]==36)originalStart+=3;label.original_glyphs.assign(text->glyphs.begin()+originalStart,text->glyphs.end());label.original_glyphs_known=true;label.scene_owner=self.resources->scene_reference_owner;if(self.process){label.budget_known=true;label.source_budget=self.process->snapshot().budget;}
                // All allocations/validation precede scalar anchor/reset stores.
                self.next.pending.push_back(std::move(label));self.next.anchor_x=256;self.next.anchor_y=128;self.next.sequence=self.sequence;
                ++self.next.label_calls;self.changed=true;return true;
            }
        } labelStage;
        if(sourceView){labelStage.next=sourceView->labels;labelStage.view=sourceView;labelStage.projection=&projectionStage.next;labelStage.strings=impl_->level_text.get();labelStage.resources=impl_.get();labelStage.process=processOwner?&processNext:nullptr;labelStage.wad=&impl_->source_wad;
            labelStage.language=std::size_t(impl_->actor_bootstrap_globals.language_selector_q12>>12);labelStage.runtime=index;labelStage.sequence=sequence;}


        unsigned triggerCallbacksStaged=0;
        // r607: source 0x358BC active trigger scan, shared by the normal (364-byte) and special (200-byte) pools. Special actors refuse
        // the +114 animation (type 64) and +E4 collision (type 512) triggers, which lie beyond their record.
        const auto stageActorTriggers=[&](ActorPoolRegion& region,std::size_t offset,std::uint32_t slot,std::uint32_t record,bool specialActor,
            const NativeActorUpdateOrder& order,NativeActorVmSnapshot& state)->bool{
            const auto& rootPool=NativeActorFramePrefixAccess::pools(pools);
            WordArenaAllocation triggerAllocation;WordArenaBuffer storage;std::uint32_t locals=0,sourceCount=0;
            if(record<impl_->static_receipts.size()){
                triggerAllocation=impl_->static_receipts.at(record).allocation;storage=impl_->static_receipts.at(record).storage;
                const auto& source=impl_->actor_source.actors.at(record);locals=source.locals&0xffffu;sourceCount=source.triggers&255u;
            }else{
                const auto birth=std::find_if(births.begin(),births.end(),[&](const auto& b){return b.runtime_id()==record;});
                if(birth==births.end()){error="Frame runtime actor lacks dynamic owner";return false;}
                triggerAllocation=NativeDynamicActorMembershipAccess::allocation(*birth);storage=NativeDynamicActorMembershipAccess::storage(*birth);locals=NativeDynamicActorMembershipAccess::local_count(*birth);sourceCount=NativeDynamicActorMembershipAccess::trigger_count(*birth);
            }
            const auto count=region.bytes[offset+0xae];
            if(count!=sourceCount||!callback_bytes_known(region.bytes,region.byte_known,offset+0xa8,4)||
               callback_read(region.bytes,offset+0xa8,4)!=storage.raw_coordinate()+4*(locals+20)){
                error="Frame trigger array lacks current allocation binding";return false;
            }
            const auto& triggerScript=impl_->actor_source.scripts.at(state.entry.script_index);
            const auto scriptStart=std::uint64_t(impl_->scene.snapshot().base)+triggerScript.payload.offset;
            if(scriptStart>UINT32_MAX){error="Trigger script coordinate overflow";return false;}
            struct AnimationTriggerMask {
                const ActorPoolRegion* region;std::size_t at;const NativeActorUpdateOrder* order;std::uint32_t root;const ActorPoolRegion* rootRegion;bool special;
                static bool read(void* user,std::uint16_t& mask){const auto& self=*static_cast<AnimationTriggerMask*>(user);if(self.special)return false;if(!callback_bytes_known(self.region->bytes,self.region->byte_known,self.at+0x114,2))return false;mask=std::uint16_t(callback_read(self.region->bytes,self.at+0x114,2));return true;}
                static bool distance(void* user,std::uint32_t& value){
                    const auto& self=*static_cast<AnimationTriggerMask*>(user);const auto& region=*self.rootRegion;const auto& own=*self.region;
                    if(!self.root||self.root<region.base||(self.root-region.base)%364||std::uint64_t(self.root-region.base)+364>region.bytes.size()||
                       !std::any_of(self.order->normal.begin(),self.order->normal.end(),[&](const auto& m){return m.slot==self.root;}))return false;
                    const auto other=std::size_t(self.root-region.base);std::array<std::int32_t,3> here{},there{};
                    for(unsigned axis=0;axis<3;++axis){
                        const auto field=0x34+4*axis;
                        if(!callback_bytes_known(own.bytes,own.byte_known,self.at+field,4)||!callback_bytes_known(region.bytes,region.byte_known,other+field,4))return false;
                        const auto a=callback_read(own.bytes,self.at+field,4),b=callback_read(region.bytes,other+field,4);std::memcpy(&here[axis],&a,4);std::memcpy(&there[axis],&b,4);
                    }
                    value=std::uint32_t(hp1_native::gameplay::squared_distance_q12(here,there));return true;
                }
            } animationMask{&region,offset,&order,rootPool.shared_words[4][0]==0x78a1c?rootPool.shared_words[4][1]:0,&rootPool.normal,specialActor};
            NativeActiveTriggerExtraServices triggerExtras{&animationMask,&AnimationTriggerMask::read,&AnimationTriggerMask::distance};
            if(processOwner){triggerExtras.random_user=&processNext;triggerExtras.random15=[](void* user,std::uint32_t& value){auto& owner=*static_cast<OwnedProcessFrameBudget*>(user);return next_process_native_random(owner.snapshot().process_id,owner,value);};}
            NativeActiveTriggerPlan triggerPlan;
            if(!plan_native_active_triggers(count,[&](std::uint32_t word,std::uint32_t& value){
                return read_word_arena_buffer(profile,arena,storage,locals+20+word,value,error);
            },[&](std::uint16_t& value){
                // A 200-byte special actor has no +E4 collision binding (source would read the next slot): refuse.
                if(specialActor)return false;
                if(!callback_bytes_known(region.bytes,region.byte_known,offset+0xe4,4)||callback_read(region.bytes,offset+0xe4,4)!=slot+0xe8||
                   !callback_bytes_known(region.bytes,region.byte_known,offset+0xee,2)){return false;}
                value=std::uint16_t(callback_read(region.bytes,offset+0xee,2));return true;
            },std::uint32_t(scriptStart),{triggerScript.words.data(),triggerScript.words.size(),triggerScript.payload.offset},state.state,triggerPlan,error,&triggerExtras)){return false;}
            for(const auto& write:triggerPlan.writes){if(!store_native_trigger_counter(profile,pools,arena,triggerAllocation,storage,locals+20+write.first,write.second,error)){return false;}}
            triggerCallbacksStaged=triggerPlan.callbacks;
            if(triggerPlan.callbacks){
                state.state.flags=callback_read(region.bytes,offset+0x9c,4);
                const auto triggerBefore=state;const auto poolRevision=pools.snapshot().last_sequence,arenaRevision=arena.snapshot().last_sequence;
                NativeReferenceResolver refs{{&templates,&references,state.generation},{&profile,&arena,&arenaReferences,state.generation},{&globalReferences,state.generation}};refs.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
                NativeLocalReferenceWorld refWorld{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states};
                NativeLocalReferenceResolver localEncoder{&refWorld,&localReferences};refs.local_user=&localEncoder;refs.local_encoder=&NativeLocalReferenceResolver::encode;
                NativeActorReferenceResolver actorEncoder{&refWorld,&actorReferences,&impl_->scene.snapshot(),&impl_->actor_source};refs.actor_user=&actorEncoder;refs.actor_encoder=&NativeActorReferenceResolver::encode_historical;refs.actor_field_encoder=&NativeActorReferenceResolver::encode_field;refs.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;refs.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
                NativeActorVmWritebackCall write{sequence,&refs,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
                NativeActorVmSnapshot committed;
                if(record<impl_->static_receipts.size()){
                    if(!commit_native_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,impl_->static_receipts[record],triggerBefore,triggerPlan.state,write,pools,arena,committed,error)){return false;}
                }else{
                    const auto birth=std::find_if(births.begin(),births.end(),[&](const auto& b){return b.runtime_id()==record;});
                    if(birth==births.end()||!commit_native_dynamic_actor_vm(profile,impl_->actor_source,*birth,triggerBefore,triggerPlan.state,write,pools,arena,committed,error)){return false;}
                }
                // Source message scan and subsequent ASL share one outer quantum.
                // The staged prelude allocates nothing; retain public revisions.
                NativeActorFramePrefixAccess::pools(pools).last_sequence=poolRevision;WordArenaQuantumAccess::revision(arena,arenaRevision);
                committed.revision=triggerBefore.revision;state=std::move(committed);
            }
            return true;
        };
        auto playerBinding=impl_->player_c7_binding;auto rootBinding=impl_->root_b4_binding;auto cameraBinding=impl_->camera_c6_binding;auto frame=impl_->frame_prefix;
        if(passSpecial&&frame.next_source_pc!=0x36f78){
            NativeActorUpdateOrder order;if(!snapshot_actor_update_order(order,error))return false;
            const auto slot=frame.next_source_pc==0x35e48?pools.snapshot().shared_words[12][1]:frame.special_cursor;
            const auto found=std::find_if(order.special_pass.begin(),order.special_pass.end(),[&](const auto& m){return m.slot==slot;});
            if(found==order.special_pass.end()||found->record_index!=index||!states[index].known||states[index].special!=found->special){error="Special source visit membership differs";return false;}
            const auto member=*found;auto& pool=NativeActorFramePrefixAccess::pools(pools);auto& region=member.special?pool.special:pool.normal;
            const auto offset=std::size_t(slot-region.base);
            if(states[index].state.flags!=member.flags_9c||states[index].state.flags_a0!=member.flags_a0){error="Special typed/raw flags preimage differs";return false;}
            const auto specialGate=native_special_admission(member.flags_9c,member.flags_a0);
            frame.current_special=true;frame.special_cursor_known=true;frame.special_cursor=slot;
            frame.current_actor=slot;frame.current_record=index;frame.captured_next_known=true;frame.captured_next_7b590=member.next;
            if(specialGate==NativeSpecialAdmission::DeleteActor&&!member.special){error="Hosted normal actor deletion in the special pass (3515C) not composed record="+std::to_string(index);return false;}
            if(specialGate==NativeSpecialAdmission::DeleteActor){
                // Source 0x3515C special path (see project_native_special_delete). The visit ends at the special cursor advance.
                ActorPoolBootstrapSnapshot projected;NormalActorDeletionProjection deletion;bool retained=false;
                ParticleBootSnapshot projectedEffects;unsigned effectsCleared=0;
                if(!(member.flags_9c&0x20000000u)&&!project_native_particle_owner_clear(impl_->particle_boot.snapshot(),slot,projectedEffects,effectsCleared,error))return false;
                // r607 item 171: item 82 for a SPECIAL actor - a policy (0xD0 family, manager 0/1) one-shot that completed (B8 0, BC
                // deliberately unknown): the 0x4CEAC release of its engine-owned group is the known NULL group, and its recorded
                // requests end on publication. T1L2M001 Herbology (special actor deleted after the Incendio lesson).
                bool policyRelease=false;std::uint32_t policyManager=0;
                {
                    bool bcUnknown=true;for(unsigned b=0;b<4;++b)if(region.byte_known[offset+0xbc+b])bcUnknown=false;
                    if(bcUnknown&&callback_bytes_known(region.bytes,region.byte_known,offset+0xb8,4)&&!callback_read(region.bytes,offset+0xb8,4)&&
                       region.byte_known[offset+0xaf]==1&&region.bytes[offset+0xaf]<=1){
                        bool listed=false;for(const auto& r:impl_->front_end_sounds)if(r.slot==slot&&r.manager==region.bytes[offset+0xaf])listed=true;
                        if(listed){for(unsigned b=0;b<4;++b){region.bytes[offset+0xbc+b]=0;region.byte_known[offset+0xbc+b]=1;}policyRelease=true;policyManager=region.bytes[offset+0xaf];}
                    }
                }
                NativeSceneSoundGroupPlan releasePlan;NativeSceneSoundCommit releaseCommit;bool releaseStaged=false;
                if(callback_bytes_known(region.bytes,region.byte_known,offset+0xb8,8)&&!callback_read(region.bytes,offset+0xb8,4)&&callback_read(region.bytes,offset+0xbc,4)){
                    if(region.byte_known[offset+0xaf]!=1||region.bytes[offset+0xaf]>2){error="Deleted special actor sound manager unknown";return false;}
                    const auto& as=impl_->audio.snapshot();
                    const auto releaseSequence=std::max({as.first_manager.last_sequence,as.second_manager.last_sequence,as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1;
                    if(!impl_->audio.plan_sound_group_release(region.bytes[offset+0xaf],releaseSequence,callback_read(region.bytes,offset+0xbc,4),releasePlan,error)||
                       !impl_->audio.prepare_scene_sound_commit(releasePlan,releaseCommit,error)){error="Deleted special actor group release: "+error;return false;}
                    releaseStaged=true;
                }
                if(!project_native_special_delete(impl_->camera_c6_profile,pool,impl_->particle_boot.snapshot(),slot,projected,raw,deletion,retained,error,releaseStaged))return false;
                if(releaseStaged&&retained){error="Deleted special actor group release staged for retained actor";return false;}
                if(!retained){
                    WordArenaAllocation storage;
                    if(index<impl_->static_receipts.size())storage=impl_->static_receipts[index].allocation;
                    else{error="Deleted special actor allocation owner missing";return false;}
                    if(!storage.present||storage.raw_coordinate!=deletion.storage_coordinate){error="Deleted special actor source storage alias differs";return false;}
                    if(!release_word_arena(profile,{true,0x4275c,arena.snapshot().generation,sequence},arena,storage,error))return false;
                }
                projected.last_sequence=sequence;pool=std::move(projected);
                NativeActorUpdateOrder survivors;
                if(!observe_native_mixed_actor_order(impl_->actor_order_profile,profile,pools,arena,impl_->static_receipts,impl_->dynamic_bindings,sequence,survivors,error)||
                   (!retained&&std::any_of(survivors.special.begin(),survivors.special.end(),[&](const auto& m){return m.record_index==index;}))||
                   (retained&&std::none_of(survivors.special.begin(),survivors.special.end(),[&](const auto& m){return m.record_index==index;}))){error="Deleted special actor lifetime/membership validation failed: "+error;return false;}
                if(!raw.row_known||(raw.episode_row_bits&7)||!raw.observed||!progress.ready){error="Deleted special actor canonical progress unavailable after staged teardown";return false;}
                raw.last_sequence=sequence;if(!observe_selected_progress_image(raw,progress,save,error))return false;
                if(retained){states[index].state.flags=callback_read(region.bytes,offset+0x9c,4);states[index].revision=sequence;}
                else{states[index].known=false;states[index].revision=sequence;states[index].state.flags=0;states[index].state.flags_a0=0;}
                frame.special_cursor=deletion.captured_next;frame.captured_next_known=false;frame.sequence=sequence;
                frame.next_source_pc=deletion.captured_next?0x35e68:0x35edc;++frame.special_actors_returned;
                NativeActorQuantum transaction;transaction.record_index=index;transaction.sequence=sequence;transaction.special_actor=true;transaction.actor_deleted=!retained;transaction.actor_skipped=retained;
                if(processOwner){transaction.process_budget_bound=true;transaction.process_id=processOwner->snapshot().process_id;transaction.process_revision_before=transaction.process_revision_after=processOwner->snapshot().last_sequence;transaction.process_budget_before=transaction.process_budget_after=processOwner->snapshot().budget;}
                auto evidence=stage_history_append(impl_->actor_quanta,transaction);
                if(releaseStaged&&!impl_->audio.publish_scene_sound_commit(releasePlan,releaseCommit)){error="Stale special-actor group release commit before world publication";return false;}
                if(releaseStaged)std::cout<<"SOURCE_SPECIAL_DELETE_SOUND_RELEASE record="<<index<<" slot="<<slot<<" manager="<<releasePlan.manager_index()<<" retained="<<retained<<" source=3515C/4CEAC/4B0D4\n";
                if(policyRelease){auto& list=impl_->front_end_sounds;for(auto it=list.begin();it!=list.end();){if(it->slot==slot&&it->manager==policyManager)it=list.erase(it);else ++it;}}
                if(effectsCleared)NativeParticlePointAccess::pool(impl_->particle_boot)=std::move(projectedEffects);
                impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);impl_->actor_vm=std::move(states);impl_->progress=std::move(raw);impl_->typed_save=std::move(save);
                impl_->frame_prefix=frame;impl_->actor_quanta.push_back(std::move(evidence));out=std::move(transaction);error.clear();return true;
            }
            if(specialGate==NativeSpecialAdmission::SkipActor){
                frame.special_cursor=member.next;frame.captured_next_known=false;frame.sequence=sequence;
                frame.next_source_pc=member.next?0x35e68:0x35edc;++frame.special_actors_returned;
                NativeActorQuantum transaction;transaction.record_index=index;transaction.sequence=sequence;transaction.special_actor=transaction.actor_skipped=true;
                auto evidence=stage_history_append(impl_->actor_quanta,transaction);
                impl_->frame_prefix=frame;impl_->actor_quanta.push_back(std::move(evidence));out=std::move(transaction);error.clear();return true;
            }
            ActorFrameCallbackProfile callbacks;ActorUpdateGateProfile unusedGate;if(!impl_->frame_sources.acquire(*frameGam,callbacks,unusedGate,error))return false;
            const auto messages=apply_gated_actor_messages(callbacks,region.bytes,region.byte_known,offset);
            if(messages==ActorCallbackResult::TriggersRequired){
                if(!stageActorTriggers(region,offset,slot,index,member.special,order,states[index])){error="Special actor triggers record="+std::to_string(index)+": "+error;return false;}
            }else if(messages!=ActorCallbackResult::Applied){error="Special358BC message source bytes unknown record="+std::to_string(index);return false;}
            states[index].state.flags=callback_read(region.bytes,offset+0x9c,4);
        }
        if(frameGam&&!passSpecial&&frame.next_source_pc!=0x36f78){
            frame.current_special=false;
            ActorFrameCallbackProfile callbackProfile;ActorUpdateGateProfile gateProfile;NativeActorUpdateOrder order;
            if(!impl_->frame_sources.acquire(*frameGam,callbackProfile,gateProfile,error)||
               !snapshot_actor_update_order(order,error))return false;
        const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==frame.normal_cursor;});
        if(found==order.normal.end()||found->record_index!=index){error="Current frame actor identity differs";return false;}
        const auto member=*found;

        auto& pool=NativeActorFramePrefixAccess::pools(pools);
        auto& region=pool.normal;const auto offset=std::size_t(member.slot-region.base);
        if(member.record_index>=states.size()||!states[member.record_index].known||
           states[member.record_index].slot!=member.slot||states[member.record_index].state.flags!=member.flags_9c||
           states[member.record_index].state.flags_a0!=member.flags_a0||
           !callback_bytes_known(region.bytes,region.byte_known,offset+0xa4,4)){
            error="Frame actor typed/raw preimage or category unknown";return false;
        }
        ActorUpdateObservation observed;observed.flags_9c=member.flags_9c;observed.flags_a0=member.flags_a0;
        observed.category_mask_known=observed.category_known=true;observed.category_mask=frame.category_7d3f4;
        observed.category=callback_read(region.bytes,offset+0xa4,4);
        // Source 0x35D88..0x35DC0: an actor whose A0 has 0x40000000 inherits flag bits from its parent (actor+0xD8 -> parent+0xA0).
        if(member.flags_a0&0x40000000u){
            if(callback_bytes_known(region.bytes,region.byte_known,offset+0xd8,4)){
                const auto parentSlot=callback_read(region.bytes,offset+0xd8,4);
                if(parentSlot>=region.base&&(parentSlot-region.base)%region.stride==0&&std::uint64_t(parentSlot-region.base)+region.stride<=region.bytes.size()&&
                   callback_bytes_known(region.bytes,region.byte_known,std::size_t(parentSlot-region.base)+0xa0,4)){
                    observed.parent_flags_known=true;observed.parent_flags_a0=callback_read(region.bytes,std::size_t(parentSlot-region.base)+0xa0,4);
                }
                else if(parentSlot==0){
                    // r607 item 140: the delete paths (34DE0) clear a child's D8 when its parent dies (e.g. an M004 SquareShadow whose
                    // floating clock was walked through); 35DA4 then reads [0 + A0] unchecked = kernel RAM 0x800000A0, the A0 vector
                    // the European BIOS (SCPH-1002, ROM 0xBFC10010) copies there: 3C080000 (lui t0,0); the game never writes it.
                    observed.parent_flags_known=true;observed.parent_flags_a0=0x3c080000u;
                }
            }
        }
        // Parent inheritance, deletion and skip traversal are future source paths.
        const auto gate=evaluate_actor_update_gate(gateProfile,observed);
        if(gate.admission==ActorUpdateAdmission::DeleteActor){
            ActorPoolBootstrapSnapshot projected;NormalActorDeletionProjection deletion;bool retained=false;
            ParticleBootSnapshot projectedEffects;unsigned effectsCleared=0;
            if(!(member.flags_9c&0x20000000u)&&!project_native_particle_owner_clear(impl_->particle_boot.snapshot(),member.slot,projectedEffects,effectsCleared,error))return false;
            // Item 82: a policy (0xD0 family) actor whose one-shot completed (B8 0, BC deliberately unknown): the 0x4CEAC release of its
            // engine-owned group is the known NULL group and the end of its recorded requests (erased on publication).
            bool policyRelease=false;std::uint32_t policyManager=0;
            {
                bool bcUnknown=true;for(unsigned b=0;b<4;++b)if(region.byte_known[offset+0xbc+b])bcUnknown=false;
                if(bcUnknown&&callback_bytes_known(region.bytes,region.byte_known,offset+0xb8,4)&&!callback_read(region.bytes,offset+0xb8,4)&&
                   region.byte_known[offset+0xaf]==1&&region.bytes[offset+0xaf]<=1){
                    bool listed=false;for(const auto& r:impl_->front_end_sounds)if(r.slot==member.slot&&r.manager==region.bytes[offset+0xaf])listed=true;
                    if(listed){for(unsigned b=0;b<4;++b){region.bytes[offset+0xbc+b]=0;region.byte_known[offset+0xbc+b]=1;}policyRelease=true;policyManager=region.bytes[offset+0xaf];}
                }
            }
            // r607: source 0x35238..: a non-retained actor (B8 == 0) with a sound group +BC releases it through 0x4CEAC(+AF, +BC) -> 0x4B0D4.
            NativeSceneSoundGroupPlan releasePlan;NativeSceneSoundCommit releaseCommit;bool releaseStaged=false;
            if(callback_bytes_known(region.bytes,region.byte_known,offset+0xb8,8)&&!callback_read(region.bytes,offset+0xb8,4)&&callback_read(region.bytes,offset+0xbc,4)){
                // r607 item 124: 0x4CEAC is manager-agnostic (0x78878[AF] -> 0x4B0D4); manager 0 (AF 0) and 2 (AF 2) are composed.
                if(region.byte_known[offset+0xaf]!=1||region.bytes[offset+0xaf]>2){error="Deleted actor sound group on manager 1 / unknown AF not composed";return false;}
                const unsigned releaseManager=region.bytes[offset+0xaf];
                const auto& as=impl_->audio.snapshot();
                const auto releaseSequence=releaseManager==2?std::max({as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1:
                    std::max({as.first_manager.last_sequence,as.third_manager.last_sequence,as.tail.last_sequence,as.services.last_sequence})+1;
                if(!impl_->audio.plan_sound_group_release(releaseManager,releaseSequence,callback_read(region.bytes,offset+0xbc,4),releasePlan,error)){error="Deleted actor group release 0x4B0D4: "+error;return false;}
                if(!impl_->audio.prepare_scene_sound_commit(releasePlan,releaseCommit,error)){error="Deleted actor group release commit: "+error;return false;}
                releaseStaged=true;
            }
            if(!project_native_normal_delete(impl_->camera_c6_profile,pool,impl_->particle_boot.snapshot(),member.slot,projected,raw,deletion,error,true,&retained,releaseStaged)){error+=" record="+std::to_string(index)+" slot="+std::to_string(member.slot);return false;}
            if(releaseStaged&&retained){error="Deleted actor group release staged for a retained actor";return false;}
            if(!retained){
                WordArenaAllocation storage;
                if(index<impl_->static_receipts.size())storage=impl_->static_receipts[index].allocation;
                else {const auto birth=std::find_if(births.begin(),births.end(),[&](const auto& b){return b.runtime_id()==index;});if(birth==births.end()){error="Deleted actor allocation owner missing";return false;}storage=NativeDynamicActorMembershipAccess::allocation(*birth);}
                if(!storage.present||storage.raw_coordinate!=deletion.storage_coordinate){error="Deleted actor source storage alias differs";return false;}
                if(!release_word_arena(profile,{true,0x4275c,arena.snapshot().generation,sequence},arena,storage,error))return false;
            }
            projected.last_sequence=sequence;pool=std::move(projected);
            NativeActorUpdateOrder survivors;
            if(!observe_native_mixed_actor_order(impl_->actor_order_profile,profile,pools,arena,impl_->static_receipts,impl_->dynamic_bindings,sequence,survivors,error)||
               (!retained&&std::any_of(survivors.normal.begin(),survivors.normal.end(),[&](const auto& m){return m.record_index==index;}))||
               (retained&&std::none_of(survivors.normal.begin(),survivors.normal.end(),[&](const auto& m){return m.record_index==index;}))){error="Deleted actor lifetime/membership validation failed: "+error;return false;}
            if(!raw.row_known||(raw.episode_row_bits&7)||!raw.observed||!progress.ready){error="Deleted actor canonical progress unavailable after staged teardown";return false;}
            raw.last_sequence=sequence;if(!observe_selected_progress_image(raw,progress,save,error))return false;
            if(retained){states[index].state.flags=callback_read(region.bytes,offset+0x9c,4);states[index].revision=sequence;}
            else{states[index].known=false;states[index].revision=sequence;states[index].state.flags=0;states[index].state.flags_a0=0;}
            frame.captured_next_known=true;frame.captured_next_7b590=deletion.captured_next;frame.current_actor=member.slot;frame.current_record=index;frame.sequence=sequence;frame.next_source_pc=0x35e34;
            NativeActorQuantum transaction;transaction.record_index=index;transaction.sequence=sequence;transaction.actor_deleted=!retained;transaction.actor_skipped=retained;
            if(processOwner){transaction.process_budget_bound=true;transaction.process_id=processOwner->snapshot().process_id;transaction.process_revision_before=transaction.process_revision_after=processOwner->snapshot().last_sequence;transaction.process_budget_before=transaction.process_budget_after=processOwner->snapshot().budget;}
            auto evidence=stage_history_append(impl_->actor_quanta,transaction);
            if(releaseStaged&&!impl_->audio.publish_scene_sound_commit(releasePlan,releaseCommit)){error="Stale deleted-actor group release commit before world publication";return false;}
            if(policyRelease){auto& list=impl_->front_end_sounds;for(auto it=list.begin();it!=list.end();){if(it->slot==member.slot&&it->manager==policyManager)it=list.erase(it);else ++it;}}
            if(effectsCleared)NativeParticlePointAccess::pool(impl_->particle_boot)=std::move(projectedEffects);
            impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);impl_->actor_vm=std::move(states);impl_->progress=std::move(raw);impl_->typed_save=std::move(save);impl_->frame_prefix=frame;impl_->actor_quanta.push_back(std::move(evidence));out=std::move(transaction);error.clear();return true;
        }
        if(gate.admission==ActorUpdateAdmission::SkipActor){
            // Original35D6C captures+C before admission. The branches at35DD0,
            // 35DDC and35E0C jump straight to35E34: no animation/messages/ASL,
            // no E0/130 cleanup and no process budget or RNG consumption.
            // Parent inheritance at35DAC/35DC0 precedes those branches.
            if(member.flags_a0&0x40000000u){
                for(unsigned b=0;b<4;++b){region.bytes[offset+0xa0+b]=std::uint8_t(gate.flags_a0>>(8*b));region.byte_known[offset+0xa0+b]=1;}
                states[index].state.flags_a0=gate.flags_a0;states[index].revision=sequence;
            }
            pool.last_sequence=sequence;
            frame.captured_next_known=true;frame.captured_next_7b590=member.next;
            frame.current_actor=member.slot;frame.current_record=index;frame.sequence=sequence;frame.next_source_pc=0x35e34;++frame.normal_actors_returned;
            NativeActorQuantum transaction;transaction.record_index=index;transaction.sequence=sequence;transaction.actor_skipped=true;
            if(processOwner){transaction.process_budget_bound=true;transaction.process_id=processOwner->snapshot().process_id;transaction.process_revision_before=transaction.process_revision_after=processOwner->snapshot().last_sequence;transaction.process_budget_before=transaction.process_budget_after=processOwner->snapshot().budget;}
            auto evidence=stage_history_append(impl_->actor_quanta,transaction);
            impl_->actor_pools=std::move(pools);impl_->actor_vm=std::move(states);impl_->frame_prefix=frame;
            impl_->actor_quanta.push_back(std::move(evidence));out=std::move(transaction);error.clear();return true;
        }
        if(gate.admission!=ActorUpdateAdmission::UpdateActor){error="Frame actor requires parent/delete/skip source path admission="+std::to_string(unsigned(gate.admission))+" actor="+std::to_string(member.record_index)+" flags9c="+std::to_string(observed.flags_9c)+" flagsA0="+std::to_string(observed.flags_a0)+" category="+std::to_string(observed.category)+" mask="+std::to_string(observed.category_mask);error+=" parent="+(callback_bytes_known(region.bytes,region.byte_known,offset+0xd8,4)?std::to_string(callback_read(region.bytes,offset+0xd8,4)):std::string("unknown"));return false;}
        frame.captured_next_known=true;frame.captured_next_7b590=member.next;
        frame.current_actor=member.slot;frame.current_record=member.record_index;
        auto& state=states[member.record_index];state.state.flags_a0=gate.flags_a0;
        // 0x35DAC/0x35DC0 store the merged A0 into the actor before anything else reads it: publish it in the owned pool bytes.
        if(gate.flags_a0!=member.flags_a0)for(unsigned b=0;b<4;++b){region.bytes[offset+0xa0+b]=std::uint8_t(gate.flags_a0>>(8*b));region.byte_known[offset+0xa0+b]=1;}
        const auto animationGate=apply_inactive_actor_animation(callbackProfile,region.bytes,region.byte_known,offset);
        if(animationGate==ActorCallbackResult::AnimationRequired){
            if(!same_native_scene_image(impl_->scene.snapshot().original_bytes,impl_->actor_source.dpsx)){error="Animation tick current scene owner differs";return false;}
            OwnedActorAnimationContext* context=nullptr;
            if(member.flags_9c&0x14000u){
                NativeLocalReferenceWorld world{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states};OwnedActorAnimationContext observedContext;
                if(!snapshot_native_actor_animation_context(world,animationContexts,index,member.slot,observedContext,error))return false;
                const auto entry=std::find_if(animationContexts.entries.begin(),animationContexts.entries.end(),[&](const auto& e){return e.lease.owner==index;});
                if(entry==animationContexts.entries.end()){error="Animation tick current typed context disappeared";return false;}
                context=&entry->context;
            }
            NativeAnimationTickEffects effects;
            if(!native_actor_animation_tick(callbackProfile,impl_->scene.snapshot(),region.bytes,region.byte_known,offset,context,effects,error)){error="Animation actor="+std::to_string(index)+": "+error;return false;}
            state.state.flags=callback_read(region.bytes,offset+0x9c,4);
            for(unsigned axis=0;axis<3;++axis)if(effects.pose_mask&(1u<<axis)){const auto bits=callback_read(region.bytes,offset+0x34+4*axis,4);std::memcpy(&state.state.position_q12[axis],&bits,4);}
            if(effects.yaw_written){state.state.rotation_words[1]=callback_read(region.bytes,offset+0x28,4);std::fill(state.state.rotation_known.begin()+4,state.state.rotation_known.begin()+8,1);}
            if(effects.context_written){if(!context||animationContexts.call_sequence==UINT64_MAX){error="Animation tick context ledger exhausted";return false;}context->last_call_sequence=++animationContexts.call_sequence;}
            std::cout<<"ACTOR_ANIMATION_TICK staged=1 record="<<index<<" flags_before="<<member.flags_9c<<" flags_after="<<state.state.flags<<" pose_mask="<<effects.pose_mask<<" context="<<effects.context_written<<"\n";
        }else if(animationGate!=ActorCallbackResult::Applied){error="Frame animation callback source bytes unknown";return false;}
        const auto messages=apply_gated_actor_messages(callbackProfile,region.bytes,region.byte_known,offset);
        if(messages==ActorCallbackResult::TriggersRequired){
            if(!stageActorTriggers(region,offset,member.slot,member.record_index,false,order,state))return false;
            // Source timer/collision/event scan routes typed returns in slot order.
            // Source35C9C jumps directly35CB4.
            // Unlike gated entry35CA4, this full-array return DOES NOT clear04000000.
        }else if(messages!=ActorCallbackResult::Applied){
            error="Frame actor message source bytes unknown";return false;
        }
        state.state.flags=callback_read(region.bytes,offset+0x9c,4);

        }
        const auto before=states[index];auto after=before.state;
        auto slopeCache=impl_->contact_slope;
        QuantumMutationClock mutationClock{&pools,&arena,sequence};
        QuantumProcessRandom processRandom{&processNext,processOwner?processOwner->snapshot().process_id:0,0,false};
        QuantumProcessBudget processService{processProfile,&processNext};
        hp1_native::gameplay::Context context;context.level=&impl_->actor_source;context.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};context.actor_id=std::int32_t(index);
        if(sourceView)context.projection1c0={&projectionStage,&ProjectionStage::set};
        if(sourceView)context.world_labels={&labelStage,&LabelStage::project,&LabelStage::centered,&LabelStage::anchor,&LabelStage::right,&LabelStage::left,&LabelStage::empty,&LabelStage::number};
        struct BookLoad {
            const NativeStoryBookProfile* profile;NativeStoryBookSnapshot* book;OwnedFrontEndHeap* heap;
            const SelectedProgressImage* raw;std::filesystem::path archive;std::uint64_t sequence;bool applied=false;std::string refusal;
            static bool load(void* user,std::uint32_t chapter)noexcept try {
                auto& self=*static_cast<BookLoad*>(user);
                if(self.applied){self.refusal="Repeated book command in one quantum not admitted";return false;}
                if(!native_story_command(*self.profile,chapter,self.raw->primary_known[4]!=0,self.raw->primary[4],self.archive,
                    self.sequence,*self.heap,*self.book,self.refusal)){self.refusal+=" (chapter="+std::to_string(chapter)+" level_known="+std::to_string(self.raw->primary_known[4]!=0)+" level="+std::to_string(self.raw->primary[4])+")";return false;}
                self.applied=true;return true;
            }catch(...){return false;}
            static bool close(void* user,std::uint32_t chapter)noexcept try {
                auto& self=*static_cast<BookLoad*>(user);
                if(self.applied){self.refusal="Repeated book command in one quantum not admitted";return false;}
                if(!native_story_close(chapter,self.sequence,*self.book,self.refusal))return false;
                self.applied=true;return true;
            }catch(...){return false;}
        } bookService{&impl_->book_profile,&book,&bookHeap,&raw,impl_->source_wad.parent_path(),sequence,false,{}};
        if(impl_->book.initialized){context.story_1f8={&bookService,&BookLoad::load,&BookLoad::close};}
        const auto dialogueSlot=impl_->actor_pools.snapshot().shared_words[8][1];
        if(dialogueSlot){
            NativeActorUpdateOrder dialogueOrder;if(!snapshot_actor_update_order(dialogueOrder,error)){return false;}
            bool dialogueFound=false;
            for(const auto* members:{&dialogueOrder.normal,&dialogueOrder.special}){for(const auto& member:*members){
                if(member.slot==dialogueSlot){context.dialogue_owner=std::int32_t(member.record_index);dialogueFound=true;}
            }}
            // r607 item 143: the original never clears 78A2C when its actor dies (34E40 compares it with the traversal's NULL v1), so
            // the word can name a freed slot (M004 LessonTimerFlitwick deletes itself after its iris / fade-in). The native owner is
            // then "no live actor" (-1): it only labels this quantum's dialogue events; readers of [78A2C] (selector 131, 0x1D, the
            // shared-position stores) qualify the slot themselves and refuse a dead one.
            (void)dialogueFound;
        }
        struct DialogueBind {
            const NativeActorCameraBindProfile* profile;OwnedActorPoolBootstrap* pools;QuantumMutationClock* clock;
            std::uint32_t slot;std::uint64_t generation;
            static bool bind(void* user,hp1_native::gameplay::ActorState&){
                auto& self=*static_cast<DialogueBind*>(user);std::uint64_t seq=0;std::string error;
                return self.clock->next(seq)&&apply_native_dialogue_owner(*self.profile,self.slot,self.generation,seq,*self.pools,error);
            }
        } dialogueService{&impl_->camera_c6_profile,&pools,&mutationClock,before.slot,before.generation};
        context.dialogue_109={&dialogueService,&DialogueBind::bind};
        struct IteratorService {
            const NativeActorCameraBindProfile* source;const ActorUpdateOrderProfile* orderProfile;
            const WordArenaProfile* arenaProfile;OwnedActorPoolBootstrap* pools;const OwnedWordArena* arena;
            const std::vector<StaticActorPrefixSnapshot>* statics;const std::vector<NativeDynamicActorVmBinding>* births;
            std::uint32_t slot;
            static hp1_native::gameplay::ActorIteratorOutcome apply(void* user,hp1_native::gameplay::ActorState& actor,std::uint16_t opcode){
                using O=hp1_native::gameplay::ActorIteratorOutcome;
                auto& self=*static_cast<IteratorService*>(user);NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*self.orderProfile,*self.arenaProfile,*self.pools,*self.arena,
                    *self.statics,*self.births,self.pools->snapshot().last_sequence,order,error)){return O::Unavailable;}
                // 0x1E9/0x1EA (0x401E4/0x40210) are 0x189/0x18A with 0x4009C(1): the A0 0x18000 and 0x880 candidate filter.
                const bool filtered=opcode==0x1E9||opcode==0x1EA;
                return native_actor_iterator(*self.source,order,self.slot,filtered?std::uint16_t(opcode-0x60):opcode,filtered,
                    NativeActorFramePrefixAccess::pools(*self.pools),actor,error);
            }
        } iteratorService{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,before.slot};
        context.actor_iterator={&iteratorService,&IteratorService::apply};
        NativeLocalReferenceWorld actorReferenceWorld{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states};
        QuantumActorReferences actorReferenceService{&actorReferenceWorld,&actorReferences,before.slot,sequence,&pools,&states};
        actorReferenceService.collision_source=&impl_->camera_c6_profile;actorReferenceService.sqrt_profile=&impl_->distance12c_profile;
        actorReferenceService.progress=&raw; // r607 item 186
        context.actor_refs={&actorReferenceService,&QuantumActorReferences::reference,&QuantumActorReferences::clear_flags,&QuantumActorReferences::truth,&QuantumActorReferences::store_cursor,&QuantumActorReferences::reference_book,&QuantumActorReferences::book_field,&QuantumActorReferences::reference_root,&QuantumActorReferences::camera_store_position};
        context.actor_refs.root_store_position=&QuantumActorReferences::root_store_position;
        context.actor_refs.bound_store_position=&QuantumActorReferences::bound_store_position;
        context.actor_refs.player_store_position=&QuantumActorReferences::player_store_position; // r607 item 175
        context.actor_refs.e0_reference=&QuantumActorReferences::reference_e0;
        context.actor_refs.contact_reference159=&QuantumActorReferences::reference_contact159;
        context.actor_refs.e0_field=&QuantumActorReferences::read_e0_field;
        context.actor_refs.store_book=&QuantumActorReferences::store_book;
        context.actor_refs.store_parent=&QuantumActorReferences::store_parent;
        context.actor_refs.iterator_store_reference=&QuantumActorReferences::iterator_store_reference;context.actor_refs.store_link_raw=&QuantumActorReferences::store_link_raw;context.actor_refs.notify_e0=&QuantumActorReferences::notify_e0;context.actor_refs.position_xz=&QuantumActorReferences::position_xz;context.actor_refs.set_bytes158=&QuantumActorReferences::set_bytes158;context.actor_refs.progress_slot152=&QuantumActorReferences::progress_slot152;context.actor_refs.iterator_store_position=&QuantumActorReferences::iterator_store_position;
        context.actor_refs.self_reference=&QuantumActorReferences::reference_self;
        context.actor_refs.equal=&QuantumActorReferences::equal;
        context.actor_refs.camera_reference=&QuantumActorReferences::reference_camera;
        auto waypointPatch=impl_->waypoint_patch;
        QuantumActorWaypointLinkBackup linkBackup{&actorReferenceService,&impl_->scene.snapshot(),&impl_->actor_source};linkBackup.overlay=&waypointPatch;
        const auto& viewScene=impl_->scene.snapshot();
        const std::array<std::uint64_t,5> viewKey{{viewScene.generation,viewScene.heap_generation,viewScene.last_sequence,
            std::uint64_t(reinterpret_cast<std::uintptr_t>(viewScene.bytes.data())),viewScene.writes.size()}};
        if(impl_->waypoint_view&&impl_->waypoint_view_key==viewKey&&impl_->waypoint_view_patch==waypointPatch){linkBackup.patched=impl_->waypoint_view;}context.actor_waypoint_link_backup={&linkBackup,&QuantumActorWaypointLinkBackup::copy,&QuantumActorWaypointLinkBackup::read,&QuantumActorWaypointLinkBackup::advance,&QuantumActorWaypointLinkBackup::reference,&QuantumActorWaypointLinkBackup::store,&QuantumActorWaypointLinkBackup::rectangle};
        context.actor_waypoint_link_backup.retreat=&QuantumActorWaypointLinkBackup::retreat;context.actor_waypoint_link_backup.to_last=&QuantumActorWaypointLinkBackup::to_last;context.actor_waypoint_link_backup.nearest=&QuantumActorWaypointLinkBackup::nearest;context.actor_waypoint_link_backup.nearest_root=&QuantumActorWaypointLinkBackup::nearest_root;context.actor_waypoint_link_backup.farthest=&QuantumActorWaypointLinkBackup::farthest;context.actor_waypoint_link_backup.clamp_segment=&QuantumActorWaypointLinkBackup::clamp_segment;
        context.actor_waypoint_link_backup.clamp_rectangle=&QuantumActorWaypointLinkBackup::clamp_rectangle;
        context.actor_waypoint_link_backup.search_rectangle=&QuantumActorWaypointLinkBackup::search_rectangle;
        context.actor_waypoint_link_backup.load_pose=&QuantumActorWaypointLinkBackup::load_pose;
        context.actor_waypoint_link_backup.store_word=&QuantumActorWaypointLinkBackup::store_word;
        context.actor_waypoint_link_backup.store_word_e0=&QuantumActorWaypointLinkBackup::store_word_e0;
        context.actor_waypoint_link_backup.store_half=&QuantumActorWaypointLinkBackup::store_half;
        context.actor_waypoint_link_backup.word_reference=&QuantumActorWaypointLinkBackup::word_reference;
        context.actor_waypoint_link_backup.or_word=&QuantumActorWaypointLinkBackup::or_word;
        QuantumActorContactHalves contactHalves{&actorReferenceService};context.actor_contact_halves={&contactHalves,&QuantumActorContactHalves::read};
        context.actor_refs.root_present=&QuantumActorReferences::root_present;
        QuantumActorFieldWords actorFieldWords{&actorReferenceService};actorFieldWords.progress=&raw;
        context.actor_field_words={&actorFieldWords,&QuantumActorFieldWords::reference,&QuantumActorFieldWords::or_word,&QuantumActorFieldWords::camera_reference,&QuantumActorFieldWords::add_pose,&QuantumActorFieldWords::self_reference,&QuantumActorFieldWords::and_word};context.actor_field_words.root_reference=&QuantumActorFieldWords::root_reference;
        context.actor_field_words.parent_reference=&QuantumActorFieldWords::parent_reference;
        context.actor_field_words.transient_reference=&QuantumActorFieldWords::transient_reference;
        context.actor_field_words.selected_reference=&QuantumActorFieldWords::selected_reference; /* r607 item 182 */
        context.book_field29={&actorFieldWords,&QuantumActorFieldWords::book_reference};
        QuantumActorTriggerEvent triggerEvent{&actorReferenceService,&impl_->actor_source,&arena,0,0,{}};
        context.actor_trigger_event={&triggerEvent,&QuantumActorTriggerEvent::notify,&QuantumActorTriggerEvent::notify_raw};
        QuantumTriggerPresence triggerPresence{&actorReferenceService,&impl_->actor_source,&arena,0,0,{}};
        context.trigger_presence1f9={&triggerPresence,&QuantumTriggerPresence::read};
        QuantumActorBroadcastEvent broadcastEvent{&actorReferenceWorld,&impl_->actor_source,&pools,&arena,0,0,{}};broadcastEvent.caller=before.slot;broadcastEvent.executing=&after;
        context.actor_broadcast_event={&broadcastEvent,&QuantumActorBroadcastEvent::notify,&QuantumActorBroadcastEvent::notify_filtered};
        context.source_trigonometry={&impl_->book_tables,&read_native_source_trigonometry};
        struct LinkedField {
            IteratorService* owner;const NativeDistance12CProfile* sqrtProfile;
            static bool get(void* user,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out,std::uint16_t link){
                const auto& self=*static_cast<LinkedField*>(user);const auto& service=*self.owner;
                NativeActorUpdateOrder order;std::string error;
                if(!observe_native_mixed_actor_order(*service.orderProfile,*service.arenaProfile,*service.pools,*service.arena,
                    *service.statics,*service.births,service.pools->snapshot().last_sequence,order,error)){return false;}
                return native_read_linked_actor_field(*service.source,order,service.pools->snapshot(),service.slot,link,selector,out,&executing.position_q12,&executing,self.sqrtProfile);
            }
            static bool read(void* user,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out){return get(user,selector,executing,out,0xdc);}
            static bool parent(void* user,std::int32_t selector,const hp1_native::gameplay::ActorState& executing,std::int32_t& out){return get(user,selector,executing,out,0xd8);}
        } linkedField{&iteratorService,&impl_->distance12c_profile};
        context.iterator_field24={&linkedField,&LinkedField::read};
        context.parent_field1a={&linkedField,&LinkedField::parent};
        if(processOwner&&frame.active&&impl_->primary_input.known&&impl_->primary_input.owner==processOwner->snapshot().process_id&&
           impl_->primary_input.ordinal==frame.actor_pass_ordinal&&impl_->primary_input.batch_index==processOwner->snapshot().batch_index_7ba6c){
            context.primary_input={&impl_->primary_input,&native_primary_input_field};
        }else if(std::getenv("HP1_DIAG_INPUT")){
            static unsigned told=0;
            if(told++<4)std::cout<<"DIAG_INPUT_UNWIRED owner="<<(processOwner!=nullptr)<<" active="<<frame.active<<" known="<<impl_->primary_input.known
                <<" ord="<<impl_->primary_input.ordinal<<"/"<<frame.actor_pass_ordinal<<" batch="<<impl_->primary_input.batch_index
                <<"/"<<(processOwner?processOwner->snapshot().batch_index_7ba6c:0)<<" id="<<impl_->primary_input.owner<<"/"<<(processOwner?processOwner->snapshot().process_id:0)<<"\n";
        }
        QuantumCameraC6 cameraService{&impl_->camera_c6_profile,&pools,&cameraBinding,index,before.slot,before.generation,sequence,&context.actor_list_171};
        context.camera_c6={&cameraService,&QuantumCameraC6::bind};
        QuantumListEC listEC{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,index,before.slot,sequence};
        context.actor_list_ec_apply={&listEC,&QuantumListEC::apply};
        auto list171=listEC;list171.anchor_index=6;
        context.actor_list_171_apply={&list171,&QuantumListEC::apply};
        auto list170=list171;list170.insert_before=true;
        context.actor_list_170_apply={&list170,&QuantumListEC::apply};
        auto listED=listEC;listED.insert_before=true;
        context.actor_list_ed_apply={&listED,&QuantumListEC::apply};
        auto listE7=listEC;listE7.move_to_tail=true;
        context.actor_list_1e7_apply={&listE7,&QuantumListEC::apply};
        auto list181=listEC;list181.move_to_head=true;
        context.actor_list_181_apply={&list181,&QuantumListEC::apply};
        QuantumPlayerField20 playerField{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,before.slot,&impl_->distance12c_profile,&impl_->angle138_table};
        context.player_field20={&playerField,&QuantumPlayerField20::read};
        QuantumRootField1C rootField{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,before.slot,&impl_->distance12c_profile,&impl_->angle138_table};
        context.root_field1c={&rootField,&QuantumRootField1C::read};
        auto sharedField26=rootField;sharedField26.shared=0x78a24;
        context.shared_field26={&sharedField26,&QuantumRootField1C::read};
        QuantumPoseBackup71 poseBackup{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,index,before.slot};
        context.pose_backup71={&poseBackup,&QuantumPoseBackup71::copy};
        NativePoseRestoreReceipt restoreReceipt;
        linkBackup.pose_receipt=&restoreReceipt;
        QuantumSharedPoseCopy cameraPoseCopy{&actorReferenceService,&restoreReceipt,0x78a28};
        context.camera_pose_copy1ab={&cameraPoseCopy,&QuantumSharedPoseCopy::copy};
        QuantumSharedPoseCopy rootPoseCopy{&actorReferenceService,&restoreReceipt,0x78a1c};
        context.root_pose_copyf5={&rootPoseCopy,&QuantumSharedPoseCopy::copy};
        QuantumParentPoseCopy parentPoseCopy{&actorReferenceService,&restoreReceipt};
        context.parent_pose_copye9={&parentPoseCopy,&QuantumParentPoseCopy::copy};
        QuantumPoseRestore70 restoreService{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,index,before.slot,&restoreReceipt};
        context.pose_restore70={&restoreService,&QuantumPoseRestore70::restore};
        QuantumHalfTripleD3 halfTriple{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,index,before.slot};
        context.half_triple_d3={&halfTriple,&QuantumHalfTripleD3::store};
        QuantumCollision14C collision14c{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,index,before.slot};
        context.collision14c={&collision14c,&QuantumCollision14C::store};
        QuantumField82 field82{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&raw,index,before.slot};
        context.field82={&field82,&QuantumField82::store};
        QuantumStartup40 startup40{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&raw,index,before.slot};
        context.startup40={&startup40,&QuantumStartup40::store};
        QuantumCollisionC4 collisionC4{&impl_->actor_order_profile,&profile,&impl_->actor_source,&pools,&arena,&impl_->static_receipts,&births,index,before.slot};
        context.collision_c4={&collisionC4,&QuantumCollisionC4::store,&QuantumCollisionC4::remove};
        struct DebugLineCall{NativeActorFramePrefixSnapshot* frame;static bool advance(void* p){auto& s=*static_cast<DebugLineCall*>(p);s.frame->raw_7c7e4+=12u;return true;}} debugLine{&frame};
        context.debug_line={&debugLine,&DebugLineCall::advance};
        struct ActorLightCall{NativeActorFramePrefixSnapshot* frame;std::uint32_t caller;
            static bool add(void* p,const hp1_native::gameplay::ActorState& a,std::uint32_t type,std::int32_t raw,std::uint32_t count){
                auto& s=*static_cast<ActorLightCall*>(p);if(!s.frame->known||!s.caller){return false;}
                add_native_actor_light(s.frame->actor_lights,s.caller,a.position_q12,type,raw,count);return true;}} actorLight{&frame,before.slot};
        context.actor_lights={&actorLight,&ActorLightCall::add};
        struct SceneLightCall{const DpsxLoadPrefixSnapshot* scene;std::uint64_t generation;std::string refusal;std::vector<std::pair<std::uint32_t,std::int32_t>>* log;
            bool view(NativeModelLightView& out){if(!scene||!scene->known||scene->heap_generation!=generation){refusal="Scene light current scene unavailable";return false;}return prepare_native_model_lights(*scene,out,refusal);}
            static bool find(void* p,const std::array<std::int32_t,3>& position,std::uint32_t& out){
                auto& s=*static_cast<SceneLightCall*>(p);NativeModelLightView v;return s.view(v)&&find_native_scene_light_13d(v,s.scene->base,position,out,s.refusal);}
            static bool set(void* p,std::uint32_t record,std::int32_t intensity){
                auto& s=*static_cast<SceneLightCall*>(p);NativeModelLightView v;if(!s.view(v))return false;
                if(!native_scene_light_record_address(v,s.scene->base,record)){s.refusal="0x13E operand is not a scene light record";return false;}
                auto& log=*s.log;log.erase(std::remove_if(log.begin(),log.end(),[&](const auto& e){return e.first==record;}),log.end());
                log.emplace_back(record,intensity);return true;}} sceneLight{&impl_->scene.snapshot(),pools.snapshot().generation,{},&impl_->scene_light_log};
        context.scene_lights={&sceneLight,&SceneLightCall::find,&SceneLightCall::set};
        QuantumTriggerSlotWord triggerSlotWord{&impl_->actor_order_profile,&profile,&impl_->actor_source,&pools,&arena,&impl_->static_receipts,&births,index,before.slot};
        context.trigger_slot_word={&triggerSlotWord,&QuantumTriggerSlotWord::update};
        struct ProgressDirtyCall{SelectedProgressImage* progress;static bool mark(void* p){auto& s=*static_cast<ProgressDirtyCall*>(p);
            if(!s.progress->observed||!s.progress->generation){return false;}s.progress->dirty_7ba68=1;s.progress->dirty_known=true;return true;}} progressDirty{&raw};
        context.progress_dirty={&progressDirty,&ProgressDirtyCall::mark};
        context.world_text=impl_->world_text;
        {std::string textLoadError;if(impl_->ensure_level_text(impl_->source_wad,textLoadError))context.dialogue_string_count=impl_->level_text->string_count;}
        struct StringVoice{
            const LevelStrings* strings;std::size_t language;
            static bool read(void* user,std::uint32_t index,std::int32_t& out){
                const auto& s=*static_cast<StringVoice*>(user);
                if(!s.strings){return false;}
                const auto* text=find_level_string(*s.strings,s.language,index);
                if(!text||text->glyphs.empty()){return false;}
                if(text->glyphs[0]!='#'){out=-1;return true;}
                // 0x52580: value = acc*16 + (c>=0x3A?c-0x37:c-0x30) over the hex-digit glyphs after '#'
                std::uint32_t id=0;
                for(std::size_t i=1;i<text->glyphs.size();++i){
                    const auto c=text->glyphs[i];
                    const bool digit=(c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f');
                    if(!digit){break;}
                    id=(id<<4)|std::uint32_t(c>=0x3A?c-0x37:c-0x30);
                }
                out=std::int32_t(id);
                return true;
            }
        } stringVoice{impl_->level_text.get(),impl_->actor_bootstrap_globals.known?std::size_t(impl_->actor_bootstrap_globals.language_selector_q12>>12):std::size_t(0)};
        if(impl_->level_text&&impl_->actor_bootstrap_globals.known){context.string_voice={&stringVoice,&StringVoice::read};}
        QuantumTriggerStorage triggerStorage{&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&impl_->actor_source,impl_->scene.snapshot().base,&pools,&arena,&impl_->static_receipts,&births,&states,index,before.slot};
        triggerStorage.random=&processRandom;
        context.trigger_storage={&triggerStorage,&QuantumTriggerStorage::store};
        QuantumAngle138 angle138{&impl_->angle138_table};context.angle138={&angle138,&QuantumAngle138::read};
        QuantumDistance12C distance12c{&impl_->distance12c_profile};context.distance12c={&distance12c,&QuantumDistance12C::read,&QuantumDistance12C::square_root};
        QuantumDirectionField directionField{&impl_->direction_profile,&actorReferenceService,&impl_->distance12c_profile,&impl_->angle138_table};
        context.direction_fields={&directionField,&QuantumDirectionField::read,&QuantumDirectionField::camera_read};
        QuantumFloorC0 floorService{&impl_->floor_profile,&impl_->camera_c6_profile,&impl_->actor_order_profile,&profile,&impl_->actor_source,impl_->scene.snapshot().base,&pools,&arena,&impl_->static_receipts,&births,&states,&cameraBinding,index,before.slot,0,{}};
        floorService.tables=&impl_->book_tables;
        floorService.slope_profile=&impl_->slope_profile;floorService.slope_cache=&slopeCache;
        floorService.slope_angles=&impl_->angle138_table;floorService.slope_scene=&impl_->scene.snapshot();

        context.floor_c0={&floorService,&QuantumFloorC0::query,&QuantumFloorC0::surface,&QuantumFloorC0::word,&QuantumFloorC0::ceiling_word,&QuantumFloorC0::ceiling_surface,&QuantumFloorC0::wall_angle,&QuantumFloorC0::slope,&QuantumFloorC0::word58,&QuantumFloorC0::word56,&QuantumFloorC0::word61,&QuantumFloorC0::collision_byte,&QuantumFloorC0::unqueried_surface};
        QuantumWall1B6 wall{&floorService,&impl_->angle138_table};wall.mutable_states=&states;
        // The original 0x399C4 call is a general NORMAL-actor query (not only the camera-bound startup actor): inside the frame body every
        // normal actor may issue it; special200 actors keep the refusal.
        wall.normal_subject=!before.special&&frameGam!=nullptr;
        context.wall1b6={&wall,&QuantumWall1B6::query};

        NativeLocalReferenceWorld localWorld{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states};
        QuantumBaseAnimation7D baseAnimation{&impl_->camera_c6_profile,&localWorld,&impl_->scene.snapshot(),&impl_->actor_source,&pools,index,before.slot,{}};
        baseAnimation.source_admission=&impl_->animation_source_admission;
        rootField.base_animation=&baseAnimation;sharedField26.base_animation=&baseAnimation; // r607 item 125
        baseAnimation.animation_profile=&impl_->animation_context_profile;baseAnimation.animation_contexts=&animationContexts;
        context.base_animation7d={&baseAnimation,&QuantumBaseAnimation7D::bind,&QuantumBaseAnimation7D::total_frames,&QuantumBaseAnimation7D::seek,&QuantumBaseAnimation7D::current_reference30,&QuantumBaseAnimation7D::transition1ed,&QuantumBaseAnimation7D::primary_reference140};context.base_animation7d.clear=&QuantumBaseAnimation7D::clear;context.base_animation7d.seek166=&QuantumBaseAnimation7D::seek166;
        QuantumSecondaryAnimation secondaryAnimation{&baseAnimation,{}};
        context.secondary_animation={&secondaryAnimation,&QuantumSecondaryAnimation::start,&QuantumSecondaryAnimation::seek,&QuantumSecondaryAnimation::rate,&QuantumSecondaryAnimation::total,&QuantumSecondaryAnimation::write_blend,&QuantumSecondaryAnimation::read_blend,&QuantumSecondaryAnimation::start_primary,&QuantumSecondaryAnimation::rate_primary};
        QuantumActorPointC5 pointC5{&impl_->camera_c6_profile,&impl_->actor_pose_tables,&impl_->scene.snapshot(),&impl_->actor_source,&localWorld,&pools,&animationContexts,index,before.slot,0,{}};
        if(impl_->actor_pose_tables_known)context.point_c5={&pointC5,&QuantumActorPointC5::apply};
        QuantumPhysicalWords physicalWords{&impl_->camera_c6_profile,&localWorld,&pools,index,before.slot};
        context.physical_words={&physicalWords,&QuantumPhysicalWords::store};
        QuantumAnimationMask animationMask{&impl_->animation_context_profile,&localWorld,&pools,&animationContexts,index,before.slot,0,{}};
        context.animation_mask={&animationMask,&QuantumAnimationMask::write};
        QuantumAnimationClear1D1 animationClear{&impl_->animation_context_profile,&localWorld,&pools,&animationContexts,index,before.slot,0,{}};
        context.animation_clear1d1={&animationClear,&QuantumAnimationClear1D1::clear};
        auto animationClearSecondary=animationClear;animationClearSecondary.secondary=true;
        context.animation_clear1d8={&animationClearSecondary,&QuantumAnimationClear1D1::clear};
        QuantumAudio121 query121{&impl_->camera_c6_profile,&localWorld,index,before.slot};
        query121.audio=&impl_->audio;
        context.audio_query121={&query121,&QuantumAudio121::query};
        auto resourceProgram=impl_->resource_program;std::array<NativeResourceAslWord,4> resourceWords;for(unsigned n=0;n<4;++n){resourceWords[n]={&impl_->resource_asl,&resourceProgram,115+n,resourceProgram.snapshot().generation,sequence};context.resource_words[n]={&resourceWords[n],&NativeResourceAslWord::store,&NativeResourceAslWord::read};}
        auto particleEmits=impl_->particle_emits;
        auto frontEndSounds=impl_->front_end_sounds;
        query121.front_end=&frontEndSounds;
        auto transitionGlobals=impl_->transition_globals;auto transitionReceipt=impl_->transition_request;
        auto mapPieces=impl_->map_pieces;bool mapPiecesChanged=false;
        std::map<std::uint32_t,std::uint32_t> scriptStores; // ASL 0x42 stores into the executing actor's (shared) script image
        std::map<std::uint32_t,std::pair<std::uint8_t,std::uint32_t>> scriptKinds; // r607 item 135: staged word kinds (0 = Integer)
        auto dialogueNext=impl_->dialogue_window;auto narrationNext=impl_->narration_window;
        auto speechRequests=impl_->text_speech.requests;
        struct MiscWords{

            bool* known;std::uint32_t* word;const NativeTextWindow* dialogue;const NativeActorFramePrefixSnapshot* frame;bool* known85;std::uint32_t* word85;OwnedActorPoolBootstrap* pools;std::uint32_t slot;
            const ProcessFrameBudgetProfile* process_profile=nullptr;OwnedProcessFrameBudget* process_owner=nullptr;
            const NativeActorCameraBindProfile* collision_source=nullptr;const NativeLocalReferenceWorld* reference_world=nullptr;std::uint64_t collision_generation=0;
            const NativeSceneTransitionProfile* transition_source=nullptr;const NativeSceneTransitionGlobals* transition_words=nullptr;std::uint64_t transition_generation=0;
            bool* known122=nullptr;std::array<std::uint32_t,3>* words122=nullptr; // r607 item 119: [0x7B52C..0x7B534]
            const NativeTextWindow* narration=nullptr; // r607 item 119: selector 136
            const NativeStoryBookSnapshot* book=nullptr; // r607 item 128: selector 171
            const DpsxLoadPrefixSnapshot* scene=nullptr;const ScenePostloopSnapshot* cells=nullptr;bool scene_same=false; // r607 item 138: selector 80
            static bool read(void* user,std::int32_t selector,std::int32_t& out){
                auto& s=*static_cast<MiscWords*>(user);
                // r607 item 128: 171 (0x3DB38: lh 0x78EAC) = signed story-book busy halfword (book struct 0x78E98 + 0x14).
                if(selector==171){std::uint32_t v=0;if(!s.book||!s.book->initialized||!story_read(*s.book,0x14,2,v))return false;out=std::int16_t(std::uint16_t(v));return true;}
                // r607 item 119: read selector 136 (0x3D658): dialogue struct 0x7C0E8 if its byte +0 is nonzero, else narration 0x7BA98 if
                // nonzero, else 0. For that window: +5B4 < 0 -> 0x1000; otherwise 526EC: +5B8 != 0 -> -1, else the voice-channel query
                // 4CF48(1): playing -> 1, ended -> +5B4 := -1 and 0. NATIVE POLICY (audio backend timing, HANDOFF 119): the window's voice
                // state is the one the per-frame 52FA8 update last observed through the same 526EC query (native_text_update: voice_active
                // = pending/playing, speech_id 0 / -1), so an owned voice reads 1 and a voice that ended reads 0x1000 from the next update on.
                if(selector==136||selector==0x1088){ // 0x1088: r607 item 170, unvoiced dialogue start this tick -> dialogue window, carried voice state
                    if(!s.dialogue||!s.narration||!s.dialogue->booted||!s.narration->booted)return false;
                    const NativeTextWindow* w=selector==0x1088?s.dialogue:s.dialogue->active?s.dialogue:s.narration->active?s.narration:nullptr;
                    if(!w){out=0;return true;}
                    if(w->speech_id<0&&!w->voice_active){out=0x1000;return true;}
                    if(w->speech_countdown){out=-1;return true;}
                    out=1;return true;
                }
                if(selector>=122&&selector<=124){if(!s.known122||!s.words122||!*s.known122)return false;out=std::int32_t((*s.words122)[std::size_t(selector-122)]);return true;}
                if(selector==101){
                    return s.transition_source&&s.transition_words&&read_native_scene_fade101(*s.transition_source,s.transition_generation,*s.transition_words,out);
                }
                if(selector==52){
                    std::uint64_t generation=0;
                    if(!s.collision_source||!s.reference_world||!s.pools||s.reference_world->pools!=s.pools||
                       !qualify_native_actor_subject(*s.reference_world,s.slot,generation)||generation!=s.collision_generation)return false;
                    return native_primary_collision_word52(*s.collision_source,generation,s.slot,s.pools->snapshot(),out);
                }
                if(selector==18){
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364)return false;
                    return read_native_actor_word134(region.bytes,region.byte_known,std::size_t(s.slot-region.base),out);
                }
                if(selector==133){ // r607 item 173: 0x3D624 lw actor+0x164 (raw word; 0x0B/133 references the same word, item 101)
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                    const auto at=std::size_t(s.slot-region.base)+0x164;std::uint32_t v=0;
                    for(unsigned b=0;b<4;++b){if(region.byte_known[at+b]!=1)return false;v|=std::uint32_t(region.bytes[at+b])<<(8*b);}
                    out=std::int32_t(v);return true;
                }
                if(selector==19){ // r607 item 112: 0x3CAAC lh actor+0xD2 (signed halfword)
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                    const auto at=std::size_t(s.slot-region.base)+0xd2;
                    if(region.byte_known[at]!=1||region.byte_known[at+1]!=1)return false;
                    out=std::int16_t(std::uint16_t(region.bytes[at]|(region.bytes[at+1]<<8)));return true;
                }
                // r607 item 138: 79 (0x3D11C: lw 0x7C7EC << 12) = live normal-pool actor count (the native pool's normal_used, the
                // owner joined-discovery writes to 0x7C7EC); 80 (0x3D130: lhu [[0x78AE0] + 8] << 12) = map header +8, max actors,
                // read from the loaded scene bytes only while the post-loop map header is this scene's (as QuantumCellZone).
                if(selector==79){if(!s.pools)return false;out=std::int32_t(std::uint32_t(s.pools->snapshot().normal_used)<<12);return true;}
                if(selector==80){
                    if(!s.scene||!s.cells||!s.scene_same){return false;}
                    const auto& scene=*s.scene;const auto& cells=*s.cells;
                    if(std::uint64_t(scene.base)+scene.map.header>UINT32_MAX||!scene.known||!scene.map.present||!cells.known||!cells.map_allocated||
                       cells.map_header!=scene.base+scene.map.header||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(scene.map.header)+8,2))return false;
                    out=std::int32_t((callback_read(scene.bytes,std::size_t(scene.map.header)+8,2)&0xffffu)<<12);return true;
                }
                if(selector>=10&&selector<=12){
                    // r607 item 154: 0x07 10 / 11 / 12 (0x3C9F0 / 0x3CA0C / 0x3CA28) = (actor +44 / +48 / +4C) & 0xFFFFFF, the previous
                    // rotation (copied from +24..+30 by the actor pass at 0x367E4, same writer as 7..9).
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                    const auto at=std::size_t(s.slot-region.base)+0x44+4*std::size_t(selector-10);
                    if(!callback_bytes_known(region.bytes,region.byte_known,at,4))return false;
                    const auto v=callback_read(region.bytes,at,4)&0x00ffffffu;out=std::int32_t(v);return true;
                }
                if(selector>=7&&selector<=9){
                    // r607 item 138: 0x07 7 / 8 / 9 (0x3C9C0 / 0x3C9D0 / 0x3C9E0) = raw word actor +54 / +58 / +5C, the previous position.
                    // Its only per-frame writer is the actor pass 0x35FA8 (copy at 0x367F4: +34..+40 -> +54..+60; rider average 0x36468) and
                    // the spawn 0x34B9C, so the executing actor's pool bytes are current during its quantum (as 0x22 7..9 for E0).
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                    const auto at=std::size_t(s.slot-region.base)+0x54+4*std::size_t(selector-7);
                    if(!callback_bytes_known(region.bytes,region.byte_known,at,4))return false;
                    const auto v=callback_read(region.bytes,at,4);std::memcpy(&out,&v,4);return true;
                }
                if(selector>=81&&selector<=83){
                    if(!s.pools)return false;
                    const auto& region=s.pools->snapshot().normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size())return false;
                    return read_native_actor_c5_point(region.bytes,region.byte_known,std::size_t(s.slot-region.base),selector,out);
                }
                if(selector==120||selector==121)return s.frame&&read_native_actor_clock_word(*s.frame,selector,out);
                // Selector 103 = halfword [0x7C690] (handler 0x3D394) = dialogue struct 0x7C0E8 + 0x5A8, the close flag:
                // 0x1000 before the first dialogue and after it finishes, 0 while it is shown (0x53048 clears it).
                if(selector==103){
                    out=std::int32_t(std::uint16_t(s.dialogue->close_flag));
                    return true;
                }
                // r607 item 180: selector 102 = halfword [0x7C040] (handler 0x3D380) = NARRATION struct 0x7BA98 + 0x5A8, its close flag.
                if(selector==102){if(!s.narration||!s.narration->booted)return false;out=std::int32_t(std::uint16_t(s.narration->close_flag));return true;}
                if(selector==130){
                    // Read table 0x76750[130] = 0x3D5F0: lw actor+0xD8 (raw word; the original pushes it unchanged).
                    if(!s.pools){return false;}
                    const auto& pool=s.pools->snapshot().normal;
                    if(s.slot<pool.base||pool.stride!=364||(s.slot-pool.base)%364||std::uint64_t(s.slot-pool.base)+364>pool.bytes.size()||pool.byte_known.size()!=pool.bytes.size()){return false;}
                    const auto at=std::size_t(s.slot-pool.base)+0xd8;std::uint32_t value=0;
                    for(unsigned b=0;b<4;++b){if(pool.byte_known[at+b]!=1){return false;}value|=std::uint32_t(pool.bytes[at+b])<<(8*b);}
                    out=std::int32_t(value);return true;
                }
                if(selector==167){return s.process_profile&&s.process_owner&&read_process_asl_word167(*s.process_profile,s.process_owner->snapshot().process_id,*s.process_owner,out);}
                if(selector==85){
                    if(!*s.known85){return false;}
                    out=std::int32_t(*s.word85);
                    return true;
                }
                if(selector!=170||!*s.known){
                    return false;
                }
                out=std::int32_t(*s.word);
                return true;
            }
            static bool store(void* user,std::int32_t selector,std::uint32_t value){auto& s=*static_cast<MiscWords*>(user);
                // r607 item 155: 0x40 via 3C560: 8 -> actor+58 (previous position y, pool-owned), 47 -> *(actor+E4) (first word of the
                // embedded block; only the actor's own block +E4 = slot+E8, as the reads), 55 -> the default case 0x3C8DC returns 0:
                // the source stores to address 0 (PS1 kernel low RAM, no gameplay owner) - NATIVE POLICY: no effect.
                if(selector==55)return true;
                if(selector==8||selector==47){
                    if(!s.pools){return false;}
                    auto& region=NativeActorFramePrefixAccess::pools(*s.pools).normal;
                    if(s.slot<region.base||(s.slot-region.base)%364||std::uint64_t(s.slot-region.base)+364>region.bytes.size()||region.byte_known.size()!=region.bytes.size())return false;
                    const auto at=std::size_t(s.slot-region.base);std::size_t off=0x58;
                    if(selector==47){std::uint32_t binding=0;for(unsigned b=0;b<4;++b){if(region.byte_known[at+0xe4+b]!=1)return false;binding|=std::uint32_t(region.bytes[at+0xe4+b])<<(8*b);}if(binding!=s.slot+0xe8)return false;off=0xe8;}
                    for(unsigned b=0;b<4;++b){region.bytes[at+off+b]=std::uint8_t(value>>(8*b));region.byte_known[at+off+b]=1;}
                    return true;
                }
                if(selector==18){if(!s.pools)return false;auto& region=NativeActorFramePrefixAccess::pools(*s.pools).normal;if(s.slot<region.base||(s.slot-region.base)%364)return false;return store_native_actor_word134(region.bytes,region.byte_known,std::size_t(s.slot-region.base),value);}
if(selector==167){if(!s.process_profile||!s.process_owner)return false;const auto& state=s.process_owner->snapshot();if(state.last_sequence==UINT64_MAX)return false;std::string error;return store_process_asl_word167(*s.process_profile,{true,0x3ec6c,state.process_id,state.last_sequence+1},value,*s.process_owner,error);}if(selector==85){*s.word85=value;*s.known85=true;return true;}
if(selector>=122&&selector<=124){if(!s.known122||!s.words122||!*s.known122)return false;(*s.words122)[std::size_t(selector-122)]=value;return true;}if(selector!=170)return false;*s.word=value;*s.known=true;return true;}
        };
        bool miscKnown=impl_->known_7c6a8;std::uint32_t miscWord=impl_->word_7c6a8;bool miscKnown85=impl_->known_7b580;std::uint32_t miscWord85=impl_->word_7b580;
        MiscWords miscWords{&miscKnown,&miscWord,&dialogueNext,&frame,&miscKnown85,&miscWord85,&pools,before.slot};
        bool miscKnown122=impl_->known_7b52c;auto miscWords122=impl_->words_7b52c;miscWords.known122=&miscKnown122;miscWords.words122=&miscWords122;miscWords.narration=&narrationNext;miscWords.book=&book; // the quantum's staged book (0x1F8 / 0x203 of THIS tick visible)
        miscWords.collision_source=&impl_->camera_c6_profile;miscWords.reference_world=&localWorld;miscWords.collision_generation=before.generation;
        miscWords.transition_source=&impl_->transition_profile;miscWords.transition_words=&transitionGlobals;miscWords.transition_generation=impl_->progress.generation;
        if(processOwner){miscWords.process_profile=processProfile;miscWords.process_owner=&processNext;}
        miscWords.scene=&impl_->scene.snapshot();miscWords.cells=&impl_->cells.snapshot();miscWords.scene_same=scene_postloop_belongs_to_scene(impl_->cells,impl_->scene);
        context.misc_words={&miscWords,&MiscWords::read,&MiscWords::store};
        QuantumParticleEmit particleEmit;particleEmit.staged=&particleEmits;particleEmit.sequence=sequence;particleEmit.runtime=index;particleEmit.slot=before.slot;
        QuantumParticlePoint particlePoint{&impl_->camera_c6_profile,&localWorld,&particlePool,&templates,&references,processOwner?&processNext:nullptr,processOwner?processOwner->snapshot().process_id:0,sequence,before.generation,index,before.slot,0,0,{}};
        particlePoint.published_pool=&impl_->particle_boot;particlePoint.published_templates=&impl_->templates;particlePoint.published_process=processOwner;
        QuantumCounterLifecycle counterLifecycle{&particlePool,&pointC5,processOwner?processOwner->snapshot().process_id:particlePool.snapshot().counter_process,sequence,{}};
        context.counter_effects={&counterLifecycle,&QuantumCounterLifecycle::allocate,&QuantumCounterLifecycle::append,&QuantumCounterLifecycle::stop};
        context.particle_emit1a4={&particlePoint,&QuantumParticlePoint::emit,&QuantumParticlePoint::emit_vector,&QuantumParticlePoint::emit_actor_vector};
        context.particle_emit1a3={&particlePoint,&QuantumParticlePoint::emit_actor};
        QuantumAudioStage audioStage;
        QuantumAudioPosition9B position9b{&impl_->camera_c6_profile,&localWorld,&impl_->audio,&audioStage,index,before.slot,false,0,{},{},{}};
        context.audio_position9b={&position9b,&QuantumAudioPosition9B::query,&QuantumAudioPosition9B::invalidate};
        query121.staged_plan=&audioStage.plan;query121.staged_pending=&audioStage.pending;
        // Normal actors live in the 364-byte pool, special200 actors in the 200-byte pool; both keep AF/B8/BC/C0/C1 below +0xC2.
        ActorPoolRegion* soundRegion=before.special?&NativeActorFramePrefixAccess::pools(pools).special:&NativeActorFramePrefixAccess::pools(pools).normal;
        QuantumActorSoundD0 soundD0;soundD0.staged=&frontEndSounds;soundD0.region=soundRegion;
        soundD0.sequence=sequence;soundD0.runtime=index;soundD0.slot=before.slot;
        soundD0.mode_known=impl_->finished.snapshot().returned;soundD0.mode=impl_->finished.snapshot().mode;
        context.sound_startd0={&soundD0,&QuantumActorSoundD0::start};
        context.sound_starta7={&soundD0,&QuantumActorSoundD0::start_pitch};
        soundD0.stage=&audioStage;soundD0.audio=&impl_->audio;
        context.sound_stop98={&soundD0,&QuantumActorSoundD0::stop};

        QuantumTextureRemap textureRemap{&impl_->actor_source,&impl_->frame_resources,&pools,std::nullopt,0,{}};
        context.texture_remap1fc={&textureRemap,&QuantumTextureRemap::remap};
        QuantumByteClear11E byteClear11e{&pools,before.slot};
        QuantumParticleRelease164 particleRelease{&particlePool,before.slot,0,{},&templates};
        context.particle_release164={&particleRelease,&QuantumParticleRelease164::release};
        context.byte_clear11e={&byteClear11e,&QuantumByteClear11E::clear,&QuantumByteClear11E::set3};
        QuantumActorSoundVolumeE1 soundVolume;
        soundVolume.stage=&audioStage;soundVolume.audio=&impl_->audio;soundVolume.region=soundRegion;soundVolume.slot=before.slot;
        soundVolume.staged=&frontEndSounds;soundVolume.runtime=index;soundVolume.sequence=sequence;
        context.sound_volume_e1={&soundVolume,&QuantumActorSoundVolumeE1::set};
        QuantumActorSoundPitchE5 soundPitch;soundPitch.region=soundRegion;soundPitch.staged=&frontEndSounds;soundPitch.slot=before.slot;
        soundPitch.stage=&audioStage;soundPitch.audio=&impl_->audio;
        soundPitch.runtime=index;soundPitch.sequence=sequence;
        context.sound_pitch_e5={&soundPitch,&QuantumActorSoundPitchE5::set};
        QuantumActorSound99 sound99;sound99.stage=&audioStage;
        sound99.spatial=&impl_->listener_profile;sound99.world=&localWorld;sound99.audio=&impl_->audio;sound99.listener=&impl_->frame_listener;
        if(!impl_->frame_listener.known&&impl_->cold_load_listener.known&&impl_->cold_load_listener.quantum+1==frame.actor_pass_ordinal){
            sound99.listener=&impl_->cold_load_listener; // r607 item 136
            static bool told=false;if(!told){told=true;std::cout<<"COLD_LOAD_LISTENER ordinal="<<frame.actor_pass_ordinal<<"\n";}
        }
        else if(!impl_->frame_listener.known)sound99.cold_start_listener=true; // r607 item 136: no camera pose yet
        if(std::getenv("HP1_DIAG_INPUT")&&sound99.process_id){static unsigned told=0;if(told++<3)std::cout<<"DIAG_LISTENER known="<<impl_->frame_listener.known<<" q="<<impl_->frame_listener.quantum<<" ord="<<frame.actor_pass_ordinal<<" gen="<<impl_->frame_listener.generation<<"/"<<impl_->primary_input.lifetime<<" owner="<<impl_->frame_listener.owner<<"/"<<sound99.process_id<<" cold="<<sound99.cold_start_listener<<" coldload="<<impl_->cold_load_listener.known<<"\n";}
        sound99.region=before.special?&NativeActorFramePrefixAccess::pools(pools).special:&NativeActorFramePrefixAccess::pools(pools).normal; // r607 item 210
        sound99.process_id=processOwner?processOwner->snapshot().process_id:0;sound99.primary_lifetime=impl_->primary_input.lifetime;
        sound99.actor_pass_ordinal=frame.actor_pass_ordinal;sound99.mode_known=impl_->finished.snapshot().returned;sound99.mode=impl_->finished.snapshot().mode;
        sound99.runtime=index;sound99.slot=before.slot;
        context.sound_start99={&sound99,&QuantumActorSound99::start};
        context.sound_resume9c={&sound99,&QuantumActorSound99::resume};
        auto sound9D=sound99;sound9D.requested_manager=1;
        context.sound_start9d={&sound9D,&QuantumActorSound99::start_manager1};
        context.sound_resume9e={&sound9D,&QuantumActorSound99::resume};
        QuantumActorSoundDE soundDE;static_cast<QuantumActorSound99&>(soundDE)=sound99;
        soundDE.canonical_bank=native_source_audio_enabled();
        if(soundDE.canonical_bank){soundD0.canonical=&soundDE;soundD0.canonical_start=&QuantumActorSoundDE::start_source;soundD0.canonical_refusal=&soundDE.refusal;}
        soundDE.policy=&soundD0;soundDE.policy_start=&QuantumActorSoundD0::start_result;soundDE.policy_refusal=&soundD0.refusal;
        context.sound_startde={&soundDE,&QuantumActorSoundDE::start};
        QuantumLocalReferences localService{&localWorld,&localReferences,index};
        QuantumParentLocals parentLocals{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states,&localService,index,before.slot,sequence};
        context.parent_locals={&parentLocals,&QuantumParentLocals::read,&QuantumParentLocals::reference,&QuantumParentLocals::write};
        localService.foreign=&parentLocals;localService.foreign_subtract=&QuantumParentLocals::foreign_subtract; // r607 item 122
        context.actor_local_refs={&localService,&QuantumLocalReferences::reference,&QuantumLocalReferences::subtract,&QuantumLocalReferences::multiply_q12,&QuantumLocalReferences::and_word,&QuantumLocalReferences::or_word,&QuantumLocalReferences::shift_word};
        QuantumRootB4 rootService{&impl_->camera_c6_profile,&pools,&rootBinding,index,before.slot,before.generation,sequence,&context.actor_list};
        context.root_b4={&rootService,&QuantumRootB4::bind};
        QuantumPlayerC7 playerService{&impl_->camera_c6_profile,&pools,&playerBinding,index,before.slot,before.generation,sequence};
        context.player_c7={&playerService,&QuantumPlayerC7::bind};
        QuantumActorContextStack actorContextStack{processProfile,&processNext,&pools,before.generation};
        actorContextStack.world=actorReferenceService.world;actorContextStack.camera_binding=&cameraBinding;actorContextStack.player_binding=&playerBinding;actorContextStack.sequence=sequence;actorContextStack.pending=&after;actorContextStack.pending_slot=before.slot;
        if(processOwner)context.actor_context_stack={&actorContextStack,&QuantumActorContextStack::change};
        if(processOwner)context.process_budget={&processService,&QuantumProcessBudget::increment,&QuantumProcessBudget::set_effect_words_c2,&QuantumProcessBudget::timer_c3};
        if(processOwner&&processNext.snapshot().native_random.ready)context.random={&QuantumProcessRandom::draw,&processRandom};
        QuantumGlobalWords globalService{&globalReferences,&globals,before.generation};context.global_words={&globalService,&QuantumGlobalWords::reference,&QuantumGlobalWords::or_word,&QuantumGlobalWords::increment_q12,&QuantumGlobalWords::and_word,&QuantumGlobalWords::subtract_q12,&QuantumGlobalWords::add_raw};context.global_words.multiply_q12=&QuantumGlobalWords::multiply_q12; /* r607 item 177 */ 
        QuantumWordArena arenaService{&profile,&arena,&arenaReferences,before.generation,arena.snapshot().last_sequence,sequence};arenaService.scene_references=context.scene_references;arenaService.actor_user=&actorReferenceService;arenaService.actor_encode=&QuantumActorReferences::arena_encode;arenaService.actor_issue=&QuantumActorReferences::arena_issue; /* r607 item 176 */ context.word_arena={&arenaService,&QuantumWordArena::allocate,&QuantumWordArena::offset,&QuantumWordArena::store,&QuantumWordArena::copy,&QuantumWordArena::store_value,&QuantumWordArena::read_value,&QuantumWordArena::find_value,&QuantumWordArena::release};
        QuantumParticleBuilder blockService{&impl_->template_profile,&templates,{std::int32_t(index),before.generation,before.slot},&references,before.generation};context.startup_block={&blockService,&QuantumParticleBuilder::reset,&QuantumParticleBuilder::append,&QuantumParticleBuilder::triple,&QuantumParticleBuilder::byte44,&QuantumParticleBuilder::half,&QuantumParticleBuilder::intern,&QuantumParticleBuilder::allocate_unique,&QuantumParticleBuilder::clear_textures,&QuantumParticleBuilder::word};
        struct BuilderEmit{
            QuantumParticleBuilder* builder;QuantumParticleEmit* emit;
            QuantumParticlePoint* point;
            static bool run(void* user,const hp1_native::gameplay::ActorState& actor){
                auto& self=*static_cast<BuilderEmit*>(user);
                if(!self.builder->apply(ParticleTemplateOperation::Normalize,{})){return false;} // 0x4D970
                const auto& snapshot=self.builder->templates->snapshot();
                if(!snapshot.builder_known){return false;}
                const auto builder=snapshot.builder; // copied: the record/pool commit replaces the templates snapshot
                return QuantumParticlePoint::emit_builder(self.point,actor,builder,actor.position_q12,true); // 0x4E430
            }
            static bool run_at(void* user,const hp1_native::gameplay::ActorState& actor,const std::array<std::int32_t,3>& point){
                auto& self=*static_cast<BuilderEmit*>(user);
                if(!self.builder->apply(ParticleTemplateOperation::Normalize,{})){return false;} // 0x4D970
                const auto& snapshot=self.builder->templates->snapshot();
                if(!snapshot.builder_known){return false;}
                const auto builder=snapshot.builder;
                return QuantumParticlePoint::emit_builder(self.point,actor,builder,point,false); // 0x4E0E8
            }
            static bool run_vector(void* user,const hp1_native::gameplay::ActorState& actor,const std::array<std::int32_t,3>& vector){
                auto& self=*static_cast<BuilderEmit*>(user);
                if(!self.builder->apply(ParticleTemplateOperation::Normalize,{})){return false;} // 0x4D970
                const auto& snapshot=self.builder->templates->snapshot();
                if(!snapshot.builder_known){return false;}
                const auto builder=snapshot.builder;
                self.point->pending_vector=&vector;const auto ok=QuantumParticlePoint::emit_builder(self.point,actor,builder,actor.position_q12,true);self.point->pending_vector=nullptr; // 0x4E248
                return ok;
            }
            static bool run_point_vector(void* user,const hp1_native::gameplay::ActorState& actor,const std::array<std::int32_t,3>& point,const std::array<std::int32_t,3>& vector){
                auto& self=*static_cast<BuilderEmit*>(user);
                if(!self.builder->apply(ParticleTemplateOperation::Normalize,{})){return false;} // 0x4D970
                const auto& snapshot=self.builder->templates->snapshot();
                if(!snapshot.builder_known){return false;}
                const auto builder=snapshot.builder;
                self.point->pending_vector=&vector;const auto ok=QuantumParticlePoint::emit_builder(self.point,actor,builder,point,false);self.point->pending_vector=nullptr; // 0x4DBC8
                return ok;
            }
        } builderEmit{&blockService,&particleEmit,&particlePoint};
        context.particle_emit1a7={&builderEmit,&BuilderEmit::run,&BuilderEmit::run_at,&BuilderEmit::run_vector,&BuilderEmit::run_point_vector};
        struct Motion3D{
            const SourceCameraTables* tables;const SourceAngleTable* angles;const NativeDistance12CProfile* roots;
            static bool pitch(void* user,const std::array<std::int32_t,3>& delta,std::int32_t& out){
                if(!user){return false;}const auto& self=*static_cast<Motion3D*>(user);
                return self.angles&&self.roots&&native_waypoint_pitch(*self.angles,*self.roots,delta,out);
            }
            static bool move(void* user,hp1_native::gameplay::ActorState& actor,const std::array<std::int32_t,3>& vector){
                const auto& self=*static_cast<Motion3D*>(user);std::string motionError;
                return self.tables&&self.tables->ready&&native_actor_move_by_vector(*self.tables,actor,vector,motionError);
            }
        } motion3d{&impl_->book_tables,&impl_->angle138_table,&impl_->distance12c_profile};
        context.motion3d={&motion3d,&Motion3D::move,&Motion3D::pitch};
        QuantumSaveBackup backup{&impl_->progress_backup_profile,&raw,progress,sequence};
        NativeSceneSoundCommit transitionAudio;bool transitionApplied=false,fadeRequested=false;
        struct TransitionCall {
            std::function<bool(std::uint32_t)> apply;std::string refusal;
            static bool request(void* p,std::uint32_t value){auto& self=*static_cast<TransitionCall*>(p);bool ok=false;try{ok=self.apply(value);}catch(const std::exception& ex){self.refusal=ex.what();ok=false;}if(!ok)std::cout<<"TRANSITION_CALL_REFUSED value="<<value<<" reason="<<self.refusal<<'\n';return ok;}
        } transition;
        transition.apply=[&](std::uint32_t value){
            if(transitionApplied||transitionReceipt.handler_effects_complete||audioStage.pending){transition.refusal="Transition needs one fresh complete actor/audio transaction";return false;}
            if(!sync_progress_primary(raw,backup.synced,progress)){transition.refusal="Transition canonical progress differs before source339F8";return false;}
            backup.synced=progress;
            SelectedProgressImage nextRaw;NativeSceneTransitionGlobals nextGlobals;NativeSceneTransitionReceipt receipt;AudioEngineRegion nextEngine;
            const auto& engine=impl_->audio.snapshot().tail.engine;
            // Projection is native process data. The source201 saved-H value
            // observes preceding1C0 commands in THIS unpublished actor quantum.
            if(!plan_native_scene_transition_effects(impl_->transition_profile,value,sequence,raw,transitionGlobals,sourceView!=nullptr,
                sourceView?read_native_projection_h(projectionStage.next):0,true,engine,nextRaw,nextGlobals,nextEngine,receipt,transition.refusal,sourceView==nullptr))return false;
            // 201 does not run16D58 or change the selected row/cursors. Verify
            // typed aliases against the SAME retained row, not a new map row.
            nextRaw.observed=true;OwnedSelectedProgressImage witness;
            if(!observe_selected_progress_image(nextRaw,progress,witness,transition.refusal))return false;
            if(receipt.fade_scheduled&&!impl_->audio.prepare_scene_fade_commit(engine,nextEngine,transitionAudio,transition.refusal))return false;
            raw=nextRaw;transitionGlobals=nextGlobals;transitionReceipt=receipt;transitionApplied=true;
            context.level_identity.byte_82422_known=raw.primary_known[2];context.level_identity.byte_82422=raw.primary[2];
            context.level_identity.half_82424_known=raw.primary_known[4]&&raw.primary_known[5];context.level_identity.half_82424=std::uint16_t(raw.primary[4])|(std::uint16_t(raw.primary[5])<<8);
            return true;
        };
        context.scene_transition201={&transition,&TransitionCall::request};
        TransitionCall fadeCall;
        fadeCall.apply=[&](std::uint32_t value){
            if(fadeRequested||transitionApplied||transitionReceipt.handler_effects_complete||audioStage.pending){fadeCall.refusal="Fade request needs one fresh complete actor/audio transaction";return false;}
            NativeSceneTransitionGlobals nextGlobals;NativeSceneTransitionReceipt receipt;AudioEngineRegion nextEngine;
            const auto& engine=impl_->audio.snapshot().tail.engine;
            if(!plan_native_fade_request_f9(impl_->transition_profile,value,sequence,transitionGlobals,sourceView!=nullptr,
                sourceView?read_native_projection_h(projectionStage.next):0,true,engine,nextGlobals,nextEngine,receipt,fadeCall.refusal,sourceView==nullptr))return false;
            if(receipt.fade_scheduled&&!impl_->audio.prepare_scene_fade_commit(engine,nextEngine,transitionAudio,fadeCall.refusal))return false;
            transitionGlobals=nextGlobals;fadeRequested=true;
            return true;
        };
        context.fade_request_f9={&fadeCall,&TransitionCall::request};
        TransitionCall fadeInCall;
        fadeInCall.apply=[&](std::uint32_t value){
            if(fadeRequested||transitionApplied||transitionReceipt.handler_effects_complete||audioStage.pending){fadeInCall.refusal="Fade-in request needs one fresh complete actor/audio transaction";return false;}
            NativeSceneTransitionGlobals nextGlobals;NativeSceneTransitionReceipt receipt;AudioEngineRegion nextEngine;
            const auto& engine=impl_->audio.snapshot().tail.engine;
            if(!plan_native_fade_request_fa(impl_->transition_profile,value,sequence,transitionGlobals,sourceView!=nullptr,
                sourceView?read_native_projection_h(projectionStage.next):0,true,engine,nextGlobals,nextEngine,receipt,fadeInCall.refusal,sourceView==nullptr))return false;
            if(receipt.fade_scheduled&&!impl_->audio.prepare_scene_fade_commit_values(engine,nextEngine,0x1000u,0x200u,transitionAudio,fadeInCall.refusal))return false; // r607 item 142
            transitionGlobals=nextGlobals;fadeRequested=true;
            return true;
        };
        context.fade_request_fa={&fadeInCall,&TransitionCall::request};
        struct Transition172Call{
            std::function<bool(std::uint32_t,std::uint32_t,std::uint32_t)> apply;std::string refusal;
            static bool request(void* p,std::uint32_t e,std::uint32_t l,std::uint32_t m){auto& self=*static_cast<Transition172Call*>(p);try{return self.apply(e,l,m);}catch(const std::exception& ex){self.refusal=ex.what();return false;}}
        } transition172;
        transition172.apply=[&](std::uint32_t episode,std::uint32_t level,std::uint32_t map){
            // r607: same transaction shape as 201 (one fresh actor/audio transaction, canonical progress synced first).
            if(transitionApplied||transitionReceipt.handler_effects_complete||audioStage.pending){transition172.refusal="Transition 172 needs one fresh complete actor/audio transaction";return false;}
            if(!sync_progress_primary(raw,backup.synced,progress)){transition172.refusal="Transition 172 canonical progress differs";return false;}
            backup.synced=progress;
            SelectedProgressImage nextRaw;NativeSceneTransitionGlobals nextGlobals;NativeSceneTransitionReceipt receipt;AudioEngineRegion nextEngine;
            const auto& engine=impl_->audio.snapshot().tail.engine;
            if(!plan_native_scene_transition_172(impl_->transition_profile,episode,level,map,sequence,raw,transitionGlobals,sourceView!=nullptr,
                sourceView?read_native_projection_h(projectionStage.next):0,true,engine,nextRaw,nextGlobals,nextEngine,receipt,transition172.refusal,sourceView==nullptr))return false;
            nextRaw.observed=true;OwnedSelectedProgressImage witness;
            if(!observe_selected_progress_image(nextRaw,progress,witness,transition172.refusal))return false;
            if(receipt.fade_scheduled&&!impl_->audio.prepare_scene_fade_commit(engine,nextEngine,transitionAudio,transition172.refusal))return false;
            raw=nextRaw;transitionGlobals=nextGlobals;transitionReceipt=receipt;transitionApplied=true;
            context.level_identity.byte_82422_known=raw.primary_known[2];context.level_identity.byte_82422=raw.primary[2];
            context.level_identity.half_82424_known=raw.primary_known[4]&&raw.primary_known[5];context.level_identity.half_82424=std::uint16_t(raw.primary[4])|(std::uint16_t(raw.primary[5])<<8);
            return true;
        };
        context.scene_transition172={&transition172,&Transition172Call::request};
        struct SaveScreenCall{
            std::function<bool()> apply;std::string refusal;
            static bool open(void* p){auto& self=*static_cast<SaveScreenCall*>(p);try{return self.apply();}catch(const std::exception& ex){self.refusal=ex.what();return false;}}
        } saveScreen;
        NativeSaveMenuState saveMenuNext=impl_->save_menu;bool saveMenuOpened=false;
        saveScreen.apply=[&]{
            // r607: ASL 0x1EC, same canonical-progress transaction shape as 172 (raw synced first, observed after).
            if(saveMenuOpened||impl_->save_menu_active||transitionApplied){saveScreen.refusal="Save screen needs one fresh transaction";return false;}
            if(!sync_progress_primary(raw,backup.synced,progress)){saveScreen.refusal="Save screen canonical progress differs";return false;}
            backup.synced=progress;
            SelectedProgressImage nextRaw=raw;NativeSceneTransitionGlobals nextGlobals=transitionGlobals;NativeSaveMenuState nextMenu=saveMenuNext;NativeSaveScreenOpen opened;
            if(!native_open_save_screen_1ec(nextRaw,nextGlobals,impl_->finished.snapshot().mode,nextMenu,opened,saveScreen.refusal))return false;
            nextRaw.observed=true;OwnedSelectedProgressImage witness;
            if(!observe_selected_progress_image(nextRaw,progress,witness,saveScreen.refusal))return false;
            raw=nextRaw;transitionGlobals=nextGlobals;saveMenuNext=nextMenu;saveMenuOpened=true;
            return true;
        };
        context.save_screen={&saveScreen,&SaveScreenCall::open};
        struct PieceSwapCall{
            const NativeMapPieceData* data;NativeMapPieceState* state;bool* changed;
            static bool apply(void* p,const hp1_native::gameplay::ActorState& actor){
                return run(p,actor,false);
            }
            static bool revert(void* p,const hp1_native::gameplay::ActorState& actor){return run(p,actor,true);}
            static bool run(void* p,const hp1_native::gameplay::ActorState& actor,bool field10){
                auto& self=*static_cast<PieceSwapCall*>(p);std::string error;
                if(!apply_native_map_piece_swap(*self.data,*self.state,actor.position_q12[0],actor.position_q12[2],error,field10)){std::fprintf(stderr,"MAPPIECE refused ready=%d: %s\n",int(self.data->ready),error.c_str());return false;}
                *self.changed=true;return true;
            }
        } pieceSwap{&impl_->map_piece_data,&mapPieces,&mapPiecesChanged};
        context.map_piece_swap10f={&pieceSwap,&PieceSwapCall::apply,&PieceSwapCall::revert};
        using ScriptWordKinds=std::map<std::uint32_t,std::pair<std::uint8_t,std::uint32_t>>;
        struct ScriptStoreCall{
            std::size_t words;std::map<std::uint32_t,std::uint32_t>* stores;const NativeScriptWords* base=nullptr;
            ScriptWordKinds* kinds=nullptr;const ScriptWordKinds* base_kinds=nullptr; // r607 item 135
            static bool kind_of(const ScriptStoreCall& self,std::uint32_t word,std::uint8_t& kind,std::uint32_t& origin){
                if(!self.kinds||!self.base_kinds||word>=self.words)return false;
                kind=0;origin=0;
                if(const auto it=self.kinds->find(word);it!=self.kinds->end()){kind=it->second.first;origin=it->second.second;}
                else if(const auto jt=self.base_kinds->find(word);jt!=self.base_kinds->end()){kind=jt->second.first;origin=jt->second.second;}
                return true;
            }
            static bool read(void* p,std::uint32_t word,std::uint32_t& value){ // r607 item 120
                const auto& self=*static_cast<const ScriptStoreCall*>(p);if(!self.base||word>=self.words||word>=self.base->size())return false;
                std::uint8_t k=0;std::uint32_t o=0;if(!kind_of(self,word,k,o)||k)return false; // item 135: no Q12 arithmetic on a handle word
                const auto it=self.stores->find(word);value=it!=self.stores->end()?it->second:(*self.base)[word];return true;
            }
            static bool store(void* p,std::uint32_t word,std::uint32_t value){
                auto& self=*static_cast<ScriptStoreCall*>(p);if(word>=self.words||!self.kinds)return false;
                (*self.stores)[word]=value;(*self.kinds)[word]={0,0};return true;
            }
            static bool store_typed(void* p,std::uint32_t word,std::uint32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t origin){
                auto& self=*static_cast<ScriptStoreCall*>(p);if(word>=self.words||!self.kinds)return false;
                if(kind!=hp1_native::gameplay::ValueKind::ParticleTemplateReference&&kind!=hp1_native::gameplay::ValueKind::WordArenaBufferReference&&!(kind==hp1_native::gameplay::ValueKind::ActorReference&&origin==129u))return false; // item 162
                (*self.stores)[word]=value;(*self.kinds)[word]={std::uint8_t(kind),origin};return true;
            }
            static bool kind(void* p,std::uint32_t word,hp1_native::gameplay::ValueKind& kind,std::uint32_t& origin,std::uint32_t& value){
                const auto& self=*static_cast<const ScriptStoreCall*>(p);std::uint8_t k=0;
                if(!self.base||word>=self.base->size())return false;
                {const auto it=self.stores->find(word);value=it!=self.stores->end()?it->second:(*self.base)[word];}
                if(!kind_of(self,word,k,origin)){return false;}
                kind=hp1_native::gameplay::ValueKind(k);return true;
            }
        } scriptStore{before.script_words.size(),&scriptStores,&before.script_words,&scriptKinds,
            before.entry.script_index<impl_->actor_source.scripts.size()?&impl_->actor_source.scripts[before.entry.script_index].word_kinds:nullptr};
        context.script_word_store42={&scriptStore,&ScriptStoreCall::store,&ScriptStoreCall::read,&ScriptStoreCall::store_typed,&ScriptStoreCall::kind};
        context.template_copy_18d={&blockService,&QuantumParticleBuilder::copy_template};
        context.template_release_18f={&blockService,&QuantumParticleBuilder::release_template};
        context.particle_builder_vector={&blockService,&QuantumParticleBuilder::vector};
        context.particle_builder_scalar={&blockService,&QuantumParticleBuilder::scalar};
        context.save_backup={&backup,&QuantumSaveBackup::copy};
        QuantumLivesStepBE livesStep{&raw,&impl_->camera_c6_profile,impl_->finished.snapshot().returned,impl_->finished.snapshot().mode,impl_->image_77620_known,impl_->image_77620,false};
        context.lives_be={&livesStep,&QuantumLivesStepBE::step};
        CanonicalSaveWords saveWords{&raw,&impl_->camera_c6_profile};context.save_words={&saveWords,&CanonicalSaveWords::add_q12,&CanonicalSaveWords::read,&CanonicalSaveWords::subtract_q12,&CanonicalSaveWords::store,&CanonicalSaveWords::read_byte};
        QuantumSaveControl control{&impl_->save_control_profile,&raw,sequence};context.save_control={&control,&QuantumSaveControl::store};
        // r607 item 112: 0x40 selector 125 stores 0x7D3F8 (pool prologue word 2); the next frame prefix copies it to 0x7D3F4 (line 108 of
        // actor_frame_prefix.h). Written into this quantum's pool copy, published with it.
        struct QuantumCategoryMask{OwnedActorPoolBootstrap* pools;static bool store(void* u,std::uint32_t v){auto& self=*static_cast<QuantumCategoryMask*>(u);
            auto& raw=NativeActorFramePrefixAccess::pools(*self.pools);if(raw.shared_words[2][0]!=0x7d3f8)return false;raw.shared_words[2][1]=v;return true;}
        } categoryMask{&pools};context.category_mask_7d3f8={&categoryMask,&QuantumCategoryMask::store,nullptr};
        // r607 item 112: read selector 110 (0x3D440): the 0x7B5FC cell-zone byte at (x >> 12) + width * (z >> 12), width = map header
        // +0x10; the post actor pairs (native-post-actor-pairs.h) use the same immutable table and index.
        struct QuantumCellZone{const DpsxLoadPrefixSnapshot* scene;const ScenePostloopSnapshot* cells;bool same;
            static bool read(void* u,std::int32_t x,std::int32_t z,std::uint32_t& out){
                const auto& self=*static_cast<QuantumCellZone*>(u);const auto& scene=*self.scene;const auto& cells=*self.cells;
                if(!self.same||std::uint64_t(scene.base)+scene.map.header>UINT32_MAX||!scene.known||!scene.map.present||!cells.known||!cells.map_allocated||
                   cells.map_header!=scene.base+scene.map.header||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(scene.map.header)+16,4))return false;
                const auto index=native_selector_cell_index110(callback_read(scene.bytes,std::size_t(scene.map.header)+16,4),x,z);
                if(index>=cells.bytes.size()||cells.known_bytes.size()!=cells.bytes.size()||!cells.known_bytes[index])return false;
                out=cells.bytes[index];return true;}
        } cellZone{&impl_->scene.snapshot(),&impl_->cells.snapshot(),scene_postloop_belongs_to_scene(impl_->cells,impl_->scene)};
        context.cell_zone={&cellZone,&QuantumCellZone::read};
        QuantumSceneShared sharedService{&impl_->scene_shared_profile,&shared,before.generation,sequence};context.scene_shared137={&sharedService,&QuantumSceneShared::store,&QuantumSceneShared::read};context.scene_shared_ba88={&sharedService,&QuantumSceneShared::store_ba88,&QuantumSceneShared::read_ba88};context.scene_shared161={&sharedService,&QuantumSceneShared::read_161,&QuantumSceneShared::store_161};context.scene_e3={&sharedService,&QuantumSceneShared::store_e3};context.scene_e3_read={&sharedService,&QuantumSceneShared::read_e3};
        if(same_native_scene_image(impl_->scene.snapshot().original_bytes,impl_->actor_source.dpsx)){
            sharedService.scene=&impl_->scene.snapshot();
            context.scene_texture_relative={&sharedService,&QuantumSceneShared::store_texture_relative};
        }
        // Actual source save bytes, not parsed WAD names or invented ready values.
        context.level_identity.byte_82422_known=raw.primary_known[2];
        context.level_identity.byte_82422=raw.primary[2];
        context.level_identity.half_82424_known=raw.primary_known[4]&&raw.primary_known[5];
        context.level_identity.half_82424=std::uint16_t(raw.primary[4])|(std::uint16_t(raw.primary[5])<<8);
        context.progress=&progress;context.progress_slots=&allocation; // Source index is not a runtime actor handle.
        //36CDC really cleared this private anchor word; the static pass changes
        //78A34's head, not78A28. Admit only the proven NULL branch of3E458.
        //A non-null anchor still needs an actual handle/list owner and refuses.
        for(const auto& word:pools.snapshot().shared_words)
            if(word[0]==0x78A28&&word[1]==0)context.actor_list_171.ready=true;
        for(const auto& word:pools.snapshot().shared_words)
            if(word[0]==0x78a1c&&word[1]==0)context.actor_list.ready=true;
        // Source providers are bound only when their actual owned state is available.
        cameraService.clock=&mutationClock;playerService.clock=&mutationClock;rootService.clock=&mutationClock;
        listEC.clock=&mutationClock;list171.clock=&mutationClock;listED.clock=&mutationClock;list170.clock=&mutationClock;
        QuantumOwnedD9 ownedD9;
        ownedD9.apply=[&](const hp1_native::gameplay::ActorState& executing,const ActorD9Descriptor& descriptor,std::uint32_t& spawned){
            const bool staticParent=index<impl_->static_receipts.size();
            if(index>=states.size()||states.size()>=std::size_t(INT32_MAX)){ownedD9.refusal="D9 dynamic parent/handle count not qualified";return false;}
            // r607 item 146: 346B0 -> 3479C: [0x7C7EC] (normal used) >= capacity or no free head [0x78A38] -> 3466C pops the
            // parameter words and returns 0: no actor, D9 pushes nothing, the caller continues (M004 levitation cast).
            {const auto& ps=pools.snapshot();if(ps.normal_used>=ps.normal.count||!ps.normal_free_head){spawned=UINT32_MAX;
                std::cout<<"D9_POOL_FULL_DROP record="<<index<<" used="<<ps.normal_used<<" count="<<ps.normal.count<<" head="<<ps.normal_free_head<<" params="<<descriptor.parameter_count<<'\n';return true;}}
            auto candidatePools=pools;auto candidateArena=arena;auto candidateStates=states;auto candidateBirths=births;
            const auto last=std::max({candidatePools.snapshot().last_sequence,candidateArena.snapshot().last_sequence,arenaReferences.operation_sequence,sequence-1});
            if(last>UINT64_MAX-4){ownedD9.refusal="D9 staged operation clock exhausted";return false;}
            NativeReferenceResolver refs{{&templates,&references,before.generation},{&profile,&candidateArena,&arenaReferences,before.generation},{&globalReferences,before.generation}};refs.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
            NativeLocalReferenceWorld referenceWorld{&impl_->actor_order_profile,&profile,&candidatePools,&candidateArena,&impl_->static_receipts,&candidateBirths,&candidateStates};
            NativeLocalReferenceResolver localResolver{&referenceWorld,&localReferences};refs.local_user=&localResolver;refs.local_encoder=&NativeLocalReferenceResolver::encode;
            NativeActorReferenceResolver actorResolver{&referenceWorld,&actorReferences,&impl_->scene.snapshot(),&impl_->actor_source};refs.actor_user=&actorResolver;refs.actor_encoder=&NativeActorReferenceResolver::encode_historical;refs.actor_field_encoder=&NativeActorReferenceResolver::encode_field;refs.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;refs.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
            auto prelude=executing;prelude.cursor+=6;--prelude.stack_size;NativeActorVmSnapshot parent;
            // Parent kinds: a static map actor (its constructor receipt) or a live dynamic actor born by an earlier D9 (its birth binding).
            const NativeDynamicActorVmBinding* dynamicBinding=nullptr;StaticActorPrefixSnapshot dynamicParent;
            if(!staticParent){
                const auto found=std::find_if(candidateBirths.begin(),candidateBirths.end(),[&](const auto& b){return b.runtime_id()==index;});
                if(found==candidateBirths.end()||!found->ready()){ownedD9.refusal="D9 dynamic parent has no live birth binding";return false;}
                dynamicBinding=&*found;
                const auto& poolState=candidatePools.snapshot();
                dynamicParent.known=true;dynamicParent.pending=false;dynamicParent.list_completed=true;dynamicParent.special=false;
                dynamicParent.generation=poolState.generation;dynamicParent.map_identity=poolState.map_identity;
                dynamicParent.slot=found->slot();dynamicParent.slot_index=NativeDynamicActorMembershipAccess::slot_index(*found);
                dynamicParent.storage=NativeDynamicActorMembershipAccess::storage(*found);
                dynamicParent.dynamic_parent=true;dynamicParent.dynamic_locals=NativeDynamicActorMembershipAccess::local_count(*found);
                dynamicParent.outcome=StaticActorPrefixSnapshot::Outcome::Constructed;
            }
            const StaticActorPrefixSnapshot& parentReceipt=staticParent?impl_->static_receipts[index]:dynamicParent;
            const NativeActorVmWritebackCall parentWrite{last+1,&refs,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
            if(staticParent){
                if(!commit_native_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,impl_->static_receipts[index],candidateStates[index],prelude,parentWrite,candidatePools,candidateArena,parent,ownedD9.refusal))return false;
            }else if(!commit_native_dynamic_actor_vm(profile,impl_->actor_source,*dynamicBinding,candidateStates[index],prelude,parentWrite,candidatePools,candidateArena,parent,ownedD9.refusal)){
                return false;
            }
            NativeD9PrefixReceipt receipt;
            if(!execute_native_d9_prefix(impl_->static_profile,impl_->actor_source,descriptor,parentReceipt,impl_->scene.snapshot().base,last+2,candidatePools,candidateArena,receipt,ownedD9.refusal)||
               !continue_native_d9_storage(impl_->static_profile,impl_->actor_source,descriptor,parentReceipt,last+3,candidatePools,candidateArena,receipt,ownedD9.refusal)||
               !finish_native_d9_constructor(impl_->static_profile,last+4,candidatePools,candidateArena,receipt,ownedD9.refusal))return false;
            parent.state.stack_size-=descriptor.parameter_count;candidateStates[index]=std::move(parent);
            NativeDynamicActorVmBinding binding;NativeActorVmSnapshot child;const auto id=std::uint32_t(candidateStates.size());
            if(!bind_native_dynamic_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,id,receipt,descriptor,candidatePools,candidateArena,binding,child,ownedD9.refusal,sequence))return false;
            for(std::size_t i=0;i<descriptor.parameter_count;++i){const auto at=executing.stack_size-1-descriptor.parameter_count+i;
                child.state.locals[i]=executing.stack[at];child.state.local_kind[i]=executing.stack_kind[at];child.state.local_script[i]=executing.stack_script[at];}
            candidateBirths.push_back(binding);candidateStates.push_back(std::move(child));NativeActorUpdateOrder order;
            if(!observe_native_mixed_actor_order(impl_->actor_order_profile,profile,candidatePools,candidateArena,impl_->static_receipts,candidateBirths,candidatePools.snapshot().last_sequence,order,ownedD9.refusal))return false;
            if(frameGam&&receipt.cursor_mode==2&&!frame.captured_next_known){ownedD9.refusal="0x1E8 tail spawn needs the current 7B590 cursor";return false;}
            const auto operation=candidateArena.snapshot().last_sequence;
            pools=std::move(candidatePools);arena=std::move(candidateArena);states=std::move(candidateStates);births=std::move(candidateBirths);
            arenaReferences.world_generation=before.generation;arenaReferences.operation_sequence=operation;
            // r607: 7B590 per 34C34 branch: D9 sets it to the child, 0x1E8 only when it is 0, 0x93 / empty list leave it.
            if(frameGam&&receipt.cursor_mode==1){frame.captured_next_known=true;frame.captured_next_7b590=receipt.new_cursor_7b590;}
            else if(frameGam&&receipt.cursor_mode==2&&frame.captured_next_known&&!frame.captured_next_7b590){frame.captured_next_7b590=receipt.new_cursor_7b590;}
            spawned=id;return true;
        };
        if(processOwner&&frame.active&&frame.process_id==processOwner->snapshot().process_id)context.owned_spawn={&ownedD9,&QuantumOwnedD9::spawn};
        hp1_native::gameplay::ScriptView code{before.script_words.data(),before.script_words.size(),
            impl_->actor_source.scripts.at(before.entry.script_index).payload.offset};
        NativeActorQuantum transaction;transaction.record_index=index;transaction.sequence=sequence;transaction.special_actor=special;
        if(profileSample)profileSample->finish(ActorHistoryProfileSample::setup);
        NativeReferenceResolver storeResolver{{&templates,&references,before.generation},{&profile,&arena,&arenaReferences,before.generation},{&globalReferences,before.generation}};
        storeResolver.scene_references=context.scene_references;
        NativeLocalReferenceResolver storeLocals{&localWorld,&localReferences};storeResolver.local_user=&storeLocals;storeResolver.local_encoder=&NativeLocalReferenceResolver::encode;
        NativeActorReferenceResolver storeActors{&actorReferenceWorld,&actorReferences,&impl_->scene.snapshot(),&impl_->actor_source};
        storeResolver.actor_user=&storeActors;storeResolver.actor_encoder=&NativeActorReferenceResolver::encode_historical;storeResolver.actor_field_encoder=&NativeActorReferenceResolver::encode_field;storeResolver.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;storeResolver.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
        QuantumRawWordStore rawStore{&actorReferenceService,&actorFieldWords,&globalService,&localService,&arena,&context,&storeResolver};rawStore.save=&raw;
        context.raw_word_store={&rawStore,&QuantumRawWordStore::selected,&QuantumRawWordStore::indirect};rawStore.code=code;context.raw_word_store.literal_minus_word=&QuantumRawWordStore::literal_minus_word;
        if(std::getenv("HP1_REFERENCE_OWNER_CHECK")){
            static bool verified=false;std::uint32_t primary=0;
            if(!verified&&read_native_shared_actor_slot(pools.snapshot(),0x78a30,primary)&&primary==before.slot&&!special){
                if(!verify_native_reference_expression_owners(rawStore,after,error))return false;
                verified=true;
            }
        }
        // Optional owner composition check uses only private pending state and a private service view.
        if(std::getenv("HP1_WAYPOINT_OWNER_CHECK")){
            static bool verified=false;std::uint32_t tail=0;
            if(!verified&&read_native_actor_last_waypoint18(pools.snapshot(),before.slot,tail)&&after.waypoint_field_14&&after.waypoint_field_14!=tail){
                auto service=linkBackup;auto pending=after;pending.cursor=0;
                auto privateContext=context;privateContext.actor_waypoint_link_backup.user=&service;
                auto privateGlobals=globals;const std::uint32_t probeCode[]{0x79};
                const auto result=hp1_native::gameplay::tick({probeCode,1,0},pending,privateGlobals,privateContext,1);
                if(result.executed!=1){error="Waypoint79 live owner composition refused";return false;}
                std::cout<<"WAYPOINT_OWNER_CHECK actor="<<index<<" head="<<after.waypoint_field_14<<" tail="<<tail<<" selected="<<pending.link_field_1c<<" private_pending=1 gameplay_writes=0\n";
                verified=true;
            }
        }
        if(std::getenv("HP1_ACTOR_CONTEXT_CHECK")&&processOwner){
            static bool verified=false;std::uint32_t actualCamera=0,actualPlayer=0;
            if(!verified&&read_native_shared_actor_slot(pools.snapshot(),0x78a28,actualCamera)&&actualCamera&&
               read_native_shared_actor_slot(pools.snapshot(),0x78a30,actualPlayer)&&actualPlayer){
                auto privatePools=pools;auto privateProcess=processNext;
                QuantumActorContextStack privateService{processProfile,&privateProcess,&privatePools,before.generation};
                auto privateWorld=*actorReferenceService.world;privateWorld.pools=&privatePools;
                NativeActorCameraBindReceipt privateCamera,privatePlayer;
                privateService.world=&privateWorld;privateService.camera_binding=&privateCamera;privateService.player_binding=&privatePlayer;privateService.sequence=sequence;
                auto pending=after;pending.cursor=0;auto privateGlobals=globals;auto privateContext=context;
                privateService.pending=&pending;privateService.pending_slot=before.slot;
                privateContext.actor_context_stack={&privateService,&QuantumActorContextStack::change};
                const auto sharedBefore=privatePools.snapshot().shared_words;
                const auto counterBefore=privateProcess.snapshot().actor_context_restore_count_7cccc;
                const std::uint32_t probeCode[]{0xc9,0xca};
                const auto result=hp1_native::gameplay::tick({probeCode,2,0},pending,privateGlobals,privateContext,2);
                if(result.executed!=2||privatePools.snapshot().normal.bytes!=pools.snapshot().normal.bytes||privatePools.snapshot().special.bytes!=pools.snapshot().special.bytes||privatePools.snapshot().shared_words!=sharedBefore||privateProcess.snapshot().actor_context_restore_count_7cccc!=counterBefore+1u||!privateCamera.known||privateCamera.slot!=actualCamera||!privatePlayer.known||privatePlayer.slot!=actualPlayer){error="Actor context live owner composition differs";return false;}
                std::cout<<"ACTOR_CONTEXT_OWNER_CHECK process="<<privateProcess.snapshot().process_id<<" generation="<<before.generation<<" depth="<<sharedBefore[0][1]<<" camera="<<sharedBefore[6][1]<<" player="<<sharedBefore[9][1]<<" binding_views_reconciled=1 private_pools_and_process=1 gameplay_writes=0\n";
                verified=true;
            }
        }
        if(std::getenv("HP1_SCRIPT_TARGET_CHECK")){
            static bool rootVerified=false,saveVerified=false;std::uint32_t actualRoot=0;
            if(!rootVerified&&after.waypoint_field_14&&read_native_shared_actor_slot(pools.snapshot(),0x78a1c,actualRoot)&&actualRoot){
                auto service=linkBackup;auto pending=after;pending.cursor=0;auto privateGlobals=globals;auto privateContext=context;
                privateContext.actor_waypoint_link_backup.user=&service;
                std::array<std::int32_t,3> target{};
                if(!context.root_field1c.read(context.root_field1c.user,1,after,target[0])||!context.root_field1c.read(context.root_field1c.user,3,after,target[2])){error="Root-nearest live target unavailable";return false;}
                auto expected=after;
                if(!nearest_native_waypoint_to(service.view(),*service.level,expected,target,true)){error="Root-nearest live chain unavailable";return false;}
                const std::uint32_t probeCode[]{0x163};
                const auto result=hp1_native::gameplay::tick({probeCode,1,0},pending,privateGlobals,privateContext,1);
                if(result.executed!=1||pending.link_field_1c!=expected.link_field_1c){error="Root-nearest actual owner/context differs";return false;}
                std::cout<<"ROOT_NEAREST_OWNER_CHECK actor="<<index<<" root="<<actualRoot<<" head="<<after.waypoint_field_14<<" selected="<<pending.link_field_1c<<" root_x="<<target[0]<<" root_z="<<target[2]<<" private_pending=1 gameplay_writes=0\n";
                rootVerified=true;
            }
            std::uint32_t initial=0;
            if(!saveVerified&&CanonicalSaveWords::read(&saveWords,0x568,initial)){
                auto image=raw;CanonicalSaveWords privateSave{&image,&impl_->camera_c6_profile};
                auto pending=after;pending.cursor=0;auto privateGlobals=globals;auto privateContext=context;
                privateContext.save_words.user=&privateSave;const std::uint32_t probeCode[]{0x103};
                const auto result=hp1_native::gameplay::tick({probeCode,1,0},pending,privateGlobals,privateContext,1);
                std::uint32_t value=0;auto expected=raw.primary;
                for(unsigned b=0;b<4;++b)expected[0x568+b]=std::uint8_t((initial+1u)>>(8*b));
                if(result.executed!=1||!CanonicalSaveWords::read(&privateSave,0x568,value)||value!=initial+1u||image.primary!=expected||image.primary_known!=raw.primary_known){error="Saved-word103 canonical owner/context differs";return false;}
                std::cout<<"SAVED_WORD103_OWNER_CHECK generation="<<raw.generation<<" offset=1384 before="<<initial<<" private_image=1 gameplay_writes=0\n";
                saveVerified=true;
            }
        }
        if(std::getenv("HP1_ACTOR_DIRECTION_CHECK")){
            static bool verified=false;
            if(!verified&&after.stack_size+3<=hp1_native::gameplay::max_stack&&after.rotation_known[0]==1&&after.rotation_known[1]==1&&after.rotation_known[2]==1&&after.rotation_known[5]==1&&after.rotation_known[6]==1){
                auto pending=after;pending.cursor=0;auto privateGlobals=globals;auto privateContext=context;
                const std::uint32_t probeCode[]{0x1cb,0x1cc,0x1cd};
                const auto result=hp1_native::gameplay::tick({probeCode,3,0},pending,privateGlobals,privateContext,3);
                const auto negativePitch=(0u-after.rotation_words[0])>>12;const auto yaw=after.rotation_words[1]>>12;
                const auto sinePitch=impl_->book_tables.eye_sine[negativePitch&4095u];
                const auto cosinePitch=impl_->book_tables.eye_sine[(negativePitch+1024u)&4095u];
                const auto down=[](std::int64_t product){return std::int32_t(product>=0?product/4096:(product-4095)/4096);};
                const auto x=down(std::int64_t(impl_->book_tables.eye_sine[yaw&4095u])*cosinePitch);
                const auto z=down(std::int64_t(impl_->book_tables.eye_sine[(yaw+1024u)&4095u])*cosinePitch);
                if(result.executed!=3||pending.stack_size!=after.stack_size+3||pending.stack[after.stack_size]!=x||pending.stack[after.stack_size+1]!=sinePitch||pending.stack[after.stack_size+2]!=z||pending.rotation_words!=after.rotation_words){error="Actor direction actual table/pending context differs";return false;}
                std::cout<<"ACTOR_DIRECTION_OWNER_CHECK actor="<<index<<" pitch="<<after.rotation_words[0]<<" yaw="<<after.rotation_words[1]<<" x="<<x<<" y="<<sinePitch<<" z="<<z<<" private_pending=1 gameplay_writes=0\n";
                verified=true;
            }
        }
        if(std::getenv("HP1_INVERSE_TRIG_CHECK")){
            static bool verified=false;
            if(!verified&&after.stack_size+2<=hp1_native::gameplay::max_stack&&after.rotation_known[0]==1&&after.rotation_known[1]==1&&after.rotation_known[2]==1){
                auto pending=after;pending.cursor=0;auto privateGlobals=globals;auto privateContext=context;
                const auto input=std::int32_t(impl_->book_tables.eye_sine[((0u-after.rotation_words[0])>>12)&4095u]);
                bool found=false;std::int32_t angle=0;
                for(unsigned i=input<0?2048u:0u;i<(input<0?3072u:1024u);++i){
                    const auto sample=impl_->book_tables.eye_sine[i];
                    if(input<0?sample<=input:input<=sample){found=true;angle=std::int32_t(i<<12);break;}
                }
                const auto quantized=std::int32_t(std::uint32_t(contact_slope_detail::quantize(impl_->book_tables,input))<<12);
                const std::uint32_t probeCode[]{0x1cc,0x1dd,0x1cc,0x1de};
                const auto result=hp1_native::gameplay::tick({probeCode,4,0},pending,privateGlobals,privateContext,4);
                const auto base=after.stack_size;
                if(result.executed!=4||pending.stack_size!=base+(found?2u:1u)||(found&&pending.stack[base]!=angle)||pending.stack[pending.stack_size-1]!=quantized||pending.rotation_words!=after.rotation_words||!std::equal(after.stack.begin(),after.stack.begin()+base,pending.stack.begin())){error="Joined inverse trig actual actor/table/context differs";return false;}
                std::cout<<"INVERSE_TRIG_OWNER_CHECK actor="<<index<<" pitch="<<after.rotation_words[0]<<" input="<<input<<" has_angle="<<found<<" scan_angle="<<angle<<" quantized="<<quantized<<" joined_1CC_consumers=2 private_pending=1 gameplay_writes=0\n";
                verified=true;
            }
        }
        if(std::getenv("HP1_SOUND_POSITION_CHECK")){
            static bool earlyVerified=false,activeVerified=false,requestVerified=false;
            auto privateQuery=position9b;std::int32_t value=777;
            if(!earlyVerified&&QuantumAudioPosition9B::query(&privateQuery,-1,value)){
                if(value!=0){error="Sound position early branch differs";return false;}
                std::cout<<"SOUND_POSITION_EARLY_OWNER_CHECK actor="<<index<<" output=0 gameplay_writes=0\n";earlyVerified=true;
            }
            NativeSoundPositionActorGate gate;
            if(!activeVerified&&gate_native_sound_position_actor(impl_->camera_c6_profile,pools.snapshot(),before.slot,special,0,gate)&&gate.query){
                auto query=position9b;
                if(QuantumAudioPosition9B::query(&query,0,value)){
                    std::cout<<"SOUND_POSITION_ACTIVE_OWNER_CHECK actor="<<index<<" manager="<<gate.manager<<" group="<<gate.group<<" position="<<value<<" request_private=1 gameplay_writes=0\n";activeVerified=true;
                }
            }
            if(!requestVerified&&impl_->audio.snapshot().known){
                auto request=position9b;
                if(!QuantumAudioPosition9B::invalidate(&request)||!request.prepare()){error="Sound request actual owner preparation differs";return false;}
                auto foreign=request.before;foreign.coordinate^=4;
                if(impl_->audio.can_publish_runtime_request(request.generation+1,request.before,request.after)||impl_->audio.can_publish_runtime_request(request.generation,foreign,request.after)){error="Sound request accepted foreign generation/preimage";return false;}
                std::cout<<"SOUND_REQUEST_OWNER_CHECK generation="<<request.generation<<" bytes="<<request.after.bytes.size()<<" stale_rejected=1 publish_not_called=1 gameplay_writes=0\n";requestVerified=true;
            }
        }
        if(std::getenv("HP1_SOUND_RESUME_CHECK")){
            static bool skipVerified=false,planVerified=false;
            if(!skipVerified){
                auto privateSound=sound99;QuantumAudioStage privateStage;privateSound.stage=&privateStage;
                auto pending=after;auto privateContext=context;auto privateGlobals=globals;
                privateContext.sound_resume9c={&privateSound,&QuantumActorSound99::resume};
                if(pending.stack_size+2<=pending.stack.size()){
                    pending.stack[pending.stack_size]=-1;pending.stack_kind[pending.stack_size++]=hp1_native::gameplay::ValueKind::Integer;
                    pending.stack[pending.stack_size]=0x12345678;pending.stack_kind[pending.stack_size++]=hp1_native::gameplay::ValueKind::Integer;
                    const std::uint32_t probeCode=0x9c;pending.cursor=0;
                    const auto result=hp1_native::gameplay::tick({&probeCode,1,0},pending,privateGlobals,privateContext,1);
                    if(result.executed!=1||pending.stack_size!=after.stack_size+1||pending.stack[pending.stack_size-1]!=-1||privateStage.pending){error="Sound resume actual caller skip differs";return false;}
                    std::cout<<"SOUND_RESUME_SKIP_OWNER_CHECK actor="<<index<<" raw_sector=305419896 result=-1 gameplay_writes=0\n";skipVerified=true;
                }
            }
            if(!planVerified&&sound99.region&&impl_->audio.snapshot().known){
                // Controlled source call on ACTUAL actor data; private pool and audio plan, never published.
                auto region=*sound99.region;auto privateSound=sound99;QuantumAudioStage privateStage;privateSound.stage=&privateStage;privateSound.region=&region;
                std::int32_t channel=-1;
                if(QuantumActorSound99::resume(&privateSound,after,0,1,channel)&&privateStage.pending){
                    if(!privateStage.plan.early().known||privateStage.plan.early().offset!=1){error="Sound resume actual owner lost raw sector";return false;}
                    std::cout<<"SOUND_RESUME_PLAN_OWNER_CHECK actor="<<index<<" sample=0 raw_sector=1 channel="<<channel<<" private_plan=1 gameplay_writes=0\n";planVerified=true;
                }
            }
        }
        if(std::getenv("HP1_STREAM_MANAGER_CHECK")){
            static bool verified=false;
            if(!verified&&sound9D.region&&impl_->audio.snapshot().known){
                auto region=*sound9D.region;auto service=sound9D;QuantumAudioStage privateStage;service.region=&region;service.stage=&privateStage;
                auto pending=after;auto privateContext=context;auto privateGlobals=globals;
                if(pending.stack_size+2<=pending.stack.size()){
                    const auto base=pending.stack_size;pending.stack[base]=0;pending.stack_kind[base]=hp1_native::gameplay::ValueKind::Integer;
                    pending.stack[base+1]=1;pending.stack_kind[base+1]=hp1_native::gameplay::ValueKind::Integer;pending.stack_size+=2;pending.cursor=0;
                    privateContext.sound_resume9e={&service,&QuantumActorSound99::resume};const std::uint32_t probeCode=0x9e;
                    const auto result=hp1_native::gameplay::tick({&probeCode,1,0},pending,privateGlobals,privateContext,1);
                    if(result.executed==1&&privateStage.pending){
                        const auto& plan=privateStage.plan;
                        if(plan.manager_index()!=1||plan.manager().published_coordinate!=0x7887c||plan.manager().logical_records.bytes.size()!=32*76||plan.manager().commands.bytes.size()!=128*28||!plan.early().known||plan.early().offset!=1||pending.stack_size!=base+1){error="Manager1 actual owner/shape/raw seek differs";return false;}
                        std::cout<<"STREAM_MANAGER_OWNER_CHECK actor="<<index<<" manager=1 logical=32 queue=128 sample=0 raw_sector=1 channel="<<pending.stack[base]<<" private_plan=1 gameplay_writes=0\n";verified=true;
                    }else if(index==0&&!service.refusal.empty()){std::cout<<"STREAM_MANAGER_OWNER_PROBE_REFUSED "<<service.refusal<<"\n";}
                }
            }
        }
        if(std::getenv("HP1_STREAM_LIFECYCLE_CHECK")){
            static bool lifeVerified=false;
            if(!lifeVerified){
                std::vector<NativeAudioStartupContext::ActiveStream> active;
                if(!impl_->audio.active_scene_streams(active,error))return false;
                for(const auto& stream:active)if(stream.manager==1){
                    const auto& snapshot=impl_->audio.snapshot();const auto& manager=snapshot.second_manager;
                    const auto at=std::size_t(stream.member-manager.logical_records.coordinate)+0x38;
                    std::uint32_t channel=0;for(unsigned b=0;b<2;++b){if(manager.logical_records.known.at(at+b)!=1){error="Actual stream channel unknown";return false;}channel|=std::uint32_t(manager.logical_records.bytes.at(at+b))<<(8*b);}
                    const auto sequence=std::max({manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
                    NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;
                    if(!impl_->audio.plan_sound_stop(1,sequence,stream.group,std::int32_t(channel),plan,error)||plan.member_coordinate()!=stream.member||
                       !impl_->audio.plan_stream_completion(sequence+1,stream.member,plan,error)||!impl_->audio.prepare_scene_sound_commit(plan,commit,error)){error="Actual private stream stop/completion chain: "+error;return false;}
                    const auto flags=std::size_t(stream.member-plan.manager().logical_records.coordinate)+0x1c;
                    if(plan.manager().logical_records.bytes.at(flags)&8u){error="Actual private stream retained active flag";return false;}
                    std::cout<<"STREAM_LIFECYCLE_OWNER_CHECK manager=1 member="<<stream.member<<" sample="<<stream.sample<<" source_stop_and_cleanup=1 private_commit=1 gameplay_writes=0\n";lifeVerified=true;break;
                }
            }
        }
        if(std::getenv("HP1_STREAM_PROGRESS_CHECK")){
            static bool verified=false;
            if(!verified){
                std::vector<NativeAudioStartupContext::ActiveStream> active;
                if(!impl_->audio.active_scene_streams(active,error))return false;
                for(const auto& stream:active)if(stream.manager==1){
                    const auto& snapshot=impl_->audio.snapshot();const auto sequence=std::max({snapshot.second_manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
                    NativeSceneSoundGroupPlan plan;NativeSceneSoundCommit commit;AudioStreamTickReceipt receipt;
                    if(!impl_->audio.plan_scene_sound_live_group(stream.group,plan,error,1)||!impl_->audio.plan_stream_tick(sequence,plan,receipt,error)||!impl_->audio.prepare_scene_sound_commit(plan,commit,error)){error="Actual source stream callback staging: "+error;return false;}
                    std::cout<<"STREAM_PROGRESS_OWNER_CHECK manager=1 sample="<<stream.sample<<" source_clock="<<receipt.clock<<" previous_clock="<<receipt.previous_clock<<" delta="<<receipt.delta<<" visited="<<receipt.visited<<" updated="<<receipt.updated<<" periodic_queued="<<receipt.periodic_queued<<" private_commit=1 gameplay_writes=0\n";verified=true;break;
                }
            }
        }
        if(std::getenv("HP1_STREAM_DISPATCH_CHECK")){
            static bool observed=false;
            if(!observed){
                std::vector<NativeAudioStartupContext::ActiveStream> active;if(!impl_->audio.active_scene_streams(active,error))return false;
                for(const auto& stream:active)if(stream.manager==1){NativeStreamDispatchPlan plan;std::string reason;
                    if(std::getenv("HP1_SOURCE_AUDIO_FRAME_CHECK")){
                        NativeSourceAudioFramePlan frame;
                        if(!impl_->audio.plan_source_audio_frame(frame,reason))std::cout<<"SOURCE_AUDIO_FRAME_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                        else{bool healthy=true;
                            for(unsigned steps=0;steps<64;++steps){const auto phase=frame.snapshot().phase;
                                if(phase==NativeSourceAudioFramePhase::FlushPending||phase==NativeSourceAudioFramePhase::Returned||phase==NativeSourceAudioFramePhase::StreamHandler)break;
                                if(!impl_->audio.step_source_audio_frame(frame,reason)){std::cout<<"SOURCE_AUDIO_FRAME_OWNER_BOUNDARY step="<<steps<<" ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";healthy=false;break;}
                            }
                            if(healthy){const auto& f=frame.snapshot();std::cout<<"SOURCE_AUDIO_FRAME_OWNER_CHECK tick="<<f.tick<<" callbacks="<<f.callbacks<<" manager0="<<f.manager_callbacks[0]<<" manager1="<<f.manager_callbacks[1]<<" manager2="<<f.manager_callbacks[2]<<" order=";for(auto index:f.callback_order)std::cout<<index;
                                std::cout<<" phase="<<unsigned(f.phase)<<" next_pc="<<f.next_source_address<<" private_plan=1 gameplay_writes=0\n";
                                NativeSourceAudioFlushPlan flush;
                                if(!impl_->audio.plan_source_audio_frame_flush(frame,flush,reason))std::cout<<"SOURCE_AUDIO_FLUSH_BOUNDARY reason="<<reason<<" execution_pending=1 gameplay_writes=0\n";
                                else{const auto& fs=flush.snapshot();std::size_t requests=0;for(const auto& node:fs.attributes.nodes)requests+=node.requests.size();
                                    std::cout<<"SOURCE_AUDIO_FLUSH_CHECK nodes="<<fs.attributes.nodes.size()<<" requests="<<requests<<" keyon_mask="<<fs.keyon.mask<<" reverb_mode="<<fs.reverb_attributes.backend.mode<<" workspace="<<fs.workspace.next_limit<<" envelope_queries="<<fs.envelope_queries.size()<<" execution_pending="<<fs.execution_pending<<" gameplay_writes=0\n";
                                    if(std::getenv("HP1_SOURCE_AUDIO_OUTPUT_CHECK")){NativeSourceAudioOutputSnapshot output;
                                        if(!impl_->audio.prepare_source_audio_frame_output(frame,flush,output,reason))std::cout<<"SOURCE_AUDIO_OUTPUT_BOUNDARY reason="<<reason<<" gameplay_writes=0\n";
                                        else{std::cout<<"SOURCE_AUDIO_OUTPUT_CHECK voices="<<output.voices.size()<<" live="<<output.device.live_voices<<" pending_mask="<<output.pending_mask<<" keyon_mask="<<output.keyon_mask<<" reverb_mode="<<output.reverb.mode<<" native_original_filters="<<output.reverb.native.original_filters<<" control_passes="<<output.observed_control_passes<<" execution_pending=1 gameplay_writes=0\n";
                                            for(const auto& voice:output.voices){const auto& p=voice.prepared;std::cout<<"SOURCE_AUDIO_OUTPUT_VOICE index="<<p.physical_index<<" clock="<<voice.clock<<" bank="<<p.bank<<" sample="<<p.sample_index<<" frames="<<p.pcm_frames<<" pitch="<<p.raw_pitch<<" ratio="<<p.native.frequency_ratio<<" gain_left="<<p.native.requested_mono_matrix[0]<<" gain_right="<<p.native.requested_mono_matrix[1]<<" envelope="<<p.processing.envelope_enabled<<" wet="<<p.native.reverb_send_attached<<" admitted="<<p.native.playback_admitted<<" samples_played="<<p.native.samples_played<<"\n";}
                                            NativeSourceAudioOutputSnapshot duplicate;NativeSpeechRetirementReceipt retirement;
                                            if(impl_->audio.prepare_source_audio_frame_output(frame,flush,duplicate,reason)||impl_->audio.inspect_native_speech_retirement(retirement,reason)){
                                                error="Source output diagnostic admitted duplicate batch or premature retirement";return false;
                                            }
                                            if(!impl_->audio.release_source_audio_frame_output(reason)||!impl_->audio.inspect_native_speech_retirement(retirement,reason)){
                                                error="Source output diagnostic release/retirement: "+reason;return false;
                                            }
                                            const auto firstHistory=retirement.device().voices_ever_submitted;
                                            NativeSourceAudioOutputSnapshot repeated;
                                            if(!impl_->audio.prepare_source_audio_frame_output(frame,flush,repeated,reason)||!impl_->audio.release_source_audio_frame_output(reason)||
                                               !impl_->audio.inspect_native_speech_retirement(retirement,reason)||retirement.device().live_voices||
                                               retirement.device().voices_ever_submitted!=firstHistory+repeated.voices.size()||retirement.submitted()!=0||retirement.destroyed()!=0){
                                                error="Source output diagnostic repeat/historical accounting: "+reason;return false;
                                            }
                                            std::cout<<"SOURCE_AUDIO_OUTPUT_RELEASE_CHECK destroyed="<<output.voices.size()+repeated.voices.size()<<" live="<<retirement.device().live_voices<<" tracked_history="<<retirement.device().voices_ever_submitted<<" speech_submitted="<<retirement.submitted()<<" duplicate_refused=1 premature_retirement_refused=1 repeat_preparation=1 source_frame_pending=1 gameplay_writes=0\n";
                                        }
                                    }
                                }
                                if(const auto* fixture=std::getenv("HP1_SOURCE_AUDIO_FRAME_FIXTURE")){
                                    if(!impl_->audio.write_source_audio_frame_fixture(frame,fixture,reason))std::cout<<"SOURCE_AUDIO_FRAME_FIXTURE_BOUNDARY reason="<<reason<<"\n";
                                    else std::cout<<"SOURCE_AUDIO_FRAME_FIXTURE_CHECK exported=1 original_hardware_claim=0\n";
                                }
                                if(std::getenv("HP1_SOURCE_AUDIO_FLUSH_CHECK")){
                                    NativeSourceAudioFlushPlan execution;NativeSourceAudioOutputSnapshot output;
                                    if(!impl_->audio.plan_source_audio_frame_flush(frame,execution,reason)||!impl_->audio.prepare_source_audio_frame_output(frame,execution,output,reason)||
                                       !impl_->audio.execute_source_audio_frame_flush(frame,execution,reason)||!impl_->audio.observe_source_audio_frame_output(output,reason)){
                                        error="Source frame47D78 diagnostic: "+reason;return false;
                                    }
                                    const auto& receipt=frame.flush();std::cout<<"SOURCE_AUDIO_FLUSH_EXECUTION_CHECK returned="<<receipt.returned<<" admitted="<<receipt.native_keyon_admitted<<" nodes="<<receipt.active_nodes<<" query_skips="<<receipt.envelope_queries_skipped<<" writes="<<receipt.writes.size()<<" keyon_mask="<<receipt.keyon_mask<<" reverb_mask="<<receipt.reverb_mask<<" raw_return="<<receipt.raw_return<<" phase="<<unsigned(frame.snapshot().phase)<<" next_pc="<<frame.snapshot().next_source_address<<" private_world=1 ordinary_runtime_published=0\n";
                                    for(const auto& voice:output.voices){const auto& p=voice.prepared;std::cout<<"SOURCE_AUDIO_FLUSH_NATIVE_CHECK index="<<p.physical_index<<" admitted="<<p.native.playback_admitted<<" started="<<p.native.buffer_started<<" samples="<<p.native.samples_played<<" envelope_frames="<<p.processing.envelope_frames<<" significant="<<p.processing.significant_output_samples<<" source_IRQ48_delivered=0\n";}
                                    if(const auto* fixture=std::getenv("HP1_SOURCE_AUDIO_FLUSH_FIXTURE")){
                                        if(!impl_->audio.write_source_audio_frame_fixture(frame,fixture,reason,true)){error="Flush fixture: "+reason;return false;}
                                        std::cout<<"SOURCE_AUDIO_FLUSH_FIXTURE_CHECK exported=1 original_hardware_claim=0\n";
                                    }
                                    NativeSourceAudioFlushPlan duplicate;
                                    if(std::getenv("HP1_SOURCE_AUDIO_RUNTIME_CHECK")){
                                        NativeSourceAudioRuntimeSnapshot published,current;
                                        if(!impl_->audio.publish_source_audio_frame(frame,published,reason)){error="Canonical source publication: "+reason;return false;}
                                        if(impl_->audio.publish_source_audio_frame(frame,current,reason)){error="Canonical source publication accepted consumed frame";return false;}
                                        const auto* observation=std::getenv("HP1_SOURCE_AUDIO_RUNTIME_FIXTURE");
                                        if(observation){std::filesystem::create_directories(observation);if(!impl_->audio.write_source_audio_runtime_observation(std::filesystem::path(observation)/"before.bin",reason)){error=reason;return false;}}
                                        NativeSourceIRQProgress irq;
                                        for(unsigned waits=0;waits<40;++waits){
                                            if(!impl_->audio.observe_source_audio_frame_output(output,reason)||!impl_->audio.dispatch_native_clock_events(irq,reason)){error="Canonical actual source IRQ: "+reason;return false;}
                                            if(irq.delivered)break;
                                        }
                                        if(!irq.delivered||!impl_->audio.source_audio_runtime_snapshot(current,reason)||!current.engine_aliases_coherent||current.tick!=published.tick||
                                           current.manager_delays!=published.manager_delays||current.disc_generation!=published.disc_generation||current.sample_generation!=published.sample_generation||
                                           current.disc_start_sequence!=published.disc_start_sequence||current.read_start_sequence!=published.read_start_sequence||current.retained_files!=published.retained_files){error="Canonical IRQ did not preserve real queue/file/clock domains: "+reason;return false;}
                                        if(observation){if(!impl_->audio.write_source_audio_runtime_observation(std::filesystem::path(observation)/"after.bin",reason)){error=reason;return false;}
                                            std::ofstream(std::filesystem::path(observation)/"events.txt")<<irq.delivered<<'\n';}
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_CHECK published=1 consumed_frame="<<!frame.owned()<<" duplicate_refused=1 aliases_coherent="<<current.engine_aliases_coherent<<" tick="<<current.tick<<" counter_before="<<published.irq_counter<<" counter_after="<<current.irq_counter<<" delivered="<<irq.delivered<<" position="<<current.irq_position<<" disc_generation="<<current.disc_generation<<" sample_generation="<<current.sample_generation<<" files="<<current.retained_files<<" active_read="<<current.disc_read_active<<" persistent_start="<<current.disc_start_sequence<<" queue_reseeded=0\n";
                                        NativeSourceAudioFramePlan next;
                                        if(!impl_->audio.plan_source_audio_frame(next,reason)){error="Canonical next original frame capture: "+reason;return false;}
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_NEXT_CAPTURE tick="<<next.snapshot().tick<<" disc_generation="<<next.disc().generation<<" persistent_start="<<next.disc().active_start_sequence<<" reader_start="<<next.native_read().active_start_sequence<<" IRQ_counter="<<current.irq_counter<<"\n";
                                        for(unsigned steps=0;steps<64;++steps){const auto phase=next.snapshot().phase;if(phase==NativeSourceAudioFramePhase::FlushPending||(phase==NativeSourceAudioFramePhase::StreamHandler&&next.pending_stream().cached_opcode!=5&&next.pending_stream().cached_opcode!=4)||phase==NativeSourceAudioFramePhase::Returned)break;
                                            if(!impl_->audio.step_source_audio_frame(next,reason)){std::cout<<"SOURCE_AUDIO_RUNTIME_NEXT_BOUNDARY pc="<<next.snapshot().next_source_address<<" phase="<<unsigned(next.snapshot().phase)<<" reason="<<reason<<" forced_state=0\n";break;}
                                        }
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_NEXT_CHECK tick="<<next.snapshot().tick<<" callbacks="<<next.snapshot().callbacks<<" phase="<<unsigned(next.snapshot().phase)<<" next_pc="<<next.snapshot().next_source_address<<" opcode="<<next.pending_stream().cached_opcode<<" manager="<<next.snapshot().manager<<" second_frame_published=0\n";
                                        const auto& read=next.last_read();const auto& readParent=next.last_read_parent();const auto& activation=next.last_activation();
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_READ_RETURN_CHECK completed="<<(read.known&&read.phase==AudioStreamReadPhase::Complete)<<" calls="<<read.calls<<" bridged="<<(read.bridge_sequence>read.last_sequence)<<" parent_handlers="<<readParent.handlers_executed<<" parent_pops="<<readParent.commands_popped<<" raw_child_return_injected=0\n";
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_ACTIVATION_CHECK returned="<<activation.returned<<" activated="<<activation.activated<<" keyon_calls="<<activation.keyon_calls<<" aliases_reconciled="<<activation.engine_reconciled<<" readiness_forced=0\n";
                                        if(const auto* nextFixture=std::getenv("HP1_SOURCE_AUDIO_RUNTIME_NEXT_FIXTURE")){
                                            const auto pending=next.snapshot().phase==NativeSourceAudioFramePhase::StreamHandler?next.snapshot().next_source_address:0u;
                                            if(!impl_->audio.write_source_audio_frame_fixture(next,nextFixture,reason,false,pending)){error="Next source frame fixture: "+reason;return false;}
                                            std::cout<<"SOURCE_AUDIO_RUNTIME_NEXT_FIXTURE_CHECK exported=1 boundary="<<next.snapshot().next_source_address<<" second_frame_published=0\n";
                                        }
                                        NativeSourceAudioFlushPlan nextFlush;
                                        if(!impl_->audio.plan_source_audio_frame_flush(next,nextFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(next,nextFlush,reason)){error="Actual second47D78: "+reason;return false;}
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_SECOND_FLUSH_CHECK returned="<<next.flush().returned<<" nodes="<<next.flush().active_nodes<<" queries="<<next.flush_envelopes().queries.size()<<" skips="<<next.flush().envelope_queries_skipped<<" keyon_mask="<<next.flush().keyon_mask<<" writes="<<next.flush().writes.size()<<" restarted_native_group=0\n";
                                        if(const auto* nextFixture=std::getenv("HP1_SOURCE_AUDIO_RUNTIME_NEXT_FIXTURE")){
                                            if(!impl_->audio.write_source_audio_frame_fixture(next,std::filesystem::path(nextFixture).parent_path()/"next-flush-fixture",reason,true)){error="Second flush actual reference: "+reason;return false;}
                                        }
                                        if(impl_->audio.execute_source_audio_frame_flush(next,nextFlush,reason)){error="Consumed second flush accepted twice";return false;}
                                        if(impl_->audio.discard_source_audio_frame(next,reason)){error="Live canonical output accepted isolated-world disposal";return false;}
                                        NativeSourceAudioRuntimeSnapshot secondPublished;
                                        if(!impl_->audio.publish_source_audio_frame(next,secondPublished,reason)){error="Second frame publication: "+reason;return false;}
                                        if(impl_->audio.publish_source_audio_frame(next,secondPublished,reason)){error="Consumed second frame published twice";return false;}
                                        if(!impl_->audio.source_audio_runtime_snapshot(secondPublished,reason)||secondPublished.published_frames!=2||secondPublished.tick!=120||secondPublished.irq_counter!=current.irq_counter||secondPublished.clock_voice.value!=current.clock_voice.value){error="Second frame lost continuous current runtime: "+reason;return false;}
                                        std::cout<<"SOURCE_AUDIO_RUNTIME_SECOND_PUBLICATION_CHECK frames="<<secondPublished.published_frames<<" tick="<<secondPublished.tick<<" counter="<<secondPublished.irq_counter<<" aliases="<<secondPublished.engine_aliases_coherent<<" clock_restarted=0 duplicate_refused=1 gameplay_acceptance=not_claimed\n";
                                        if(std::getenv("HP1_SOURCE_AUDIO_RUNTIME_DISC_CHECK")){
                                            const auto* nextFixture=std::getenv("HP1_SOURCE_AUDIO_RUNTIME_NEXT_FIXTURE");
                                            const auto discFixture=nextFixture?std::filesystem::path(nextFixture).parent_path()/"disc-fixture":std::filesystem::path{};
                                            if(nextFixture){std::filesystem::create_directories(discFixture);if(!impl_->audio.write_source_audio_runtime_observation(discFixture/"before.bin",reason,true)){error=reason;return false;}}
                                            unsigned sectors=0,bytes=0;NativeSourceAudioRuntimeSnapshot discCurrent=secondPublished;
                                            while(discCurrent.disc_read_active&&sectors<64){
                                                NativeSourceAudioDiscEventSnapshot event;
                                                if(!impl_->audio.consume_source_runtime_disc_sector(event,reason)){error="Canonical actual WAD event: "+reason;return false;}
                                                if(impl_->audio.consume_source_runtime_disc_sector(event,reason)){error="Consumed native sector receipt accepted twice";return false;}
                                                ++sectors;bytes+=event.bytes_copied;
                                                if(!impl_->audio.source_audio_runtime_snapshot(discCurrent,reason)||discCurrent.tick!=120||discCurrent.irq_counter!=secondPublished.irq_counter||!discCurrent.engine_aliases_coherent){error="Native WAD event lost canonical state: "+reason;return false;}
                                            }
                                            if(discCurrent.disc_read_active||!sectors||bytes!=2048*sectors){error="Actual active file request did not finish within source extent";return false;}
                                            if(nextFixture){if(!impl_->audio.write_source_audio_runtime_observation(discFixture/"after.bin",reason,true)){error=reason;return false;}std::ofstream(discFixture/"events.txt")<<sectors<<'\n';}
                                            std::cout<<"SOURCE_AUDIO_RUNTIME_DISC_CHECK sectors="<<sectors<<" bytes="<<bytes<<" tick="<<discCurrent.tick<<" counter="<<discCurrent.irq_counter<<" aliases="<<discCurrent.engine_aliases_coherent<<" disc_generation="<<discCurrent.disc_generation<<" sample_generation="<<discCurrent.sample_generation<<" frames="<<discCurrent.published_frames<<" duplicate_receipt_refused=1 queue_reseeded=0 sample_completion_forced=0\n";
                                            NativeSourceAudioFramePlan third;
                                            if(!impl_->audio.plan_source_audio_frame(third,reason)){error="Post-data source frame capture: "+reason;return false;}
                                            for(unsigned steps=0;steps<128;++steps){const auto phase=third.snapshot().phase;
                                                if(phase==NativeSourceAudioFramePhase::FlushPending||phase==NativeSourceAudioFramePhase::Returned||(phase==NativeSourceAudioFramePhase::StreamHandler&&third.pending_stream().cached_opcode!=4&&third.pending_stream().cached_opcode!=5))break;
                                                if(!impl_->audio.step_source_audio_frame(third,reason)){std::cout<<"SOURCE_AUDIO_RUNTIME_POST_DATA_BOUNDARY phase="<<unsigned(third.snapshot().phase)<<" pc="<<third.snapshot().next_source_address<<" reason="<<reason<<" forced_state=0\n";break;}
                                            }
                                            std::cout<<"SOURCE_AUDIO_RUNTIME_POST_DATA_CHECK tick="<<third.snapshot().tick<<" callbacks="<<third.snapshot().callbacks<<" phase="<<unsigned(third.snapshot().phase)<<" next_pc="<<third.snapshot().next_source_address<<" activation_returned="<<third.last_activation().returned<<" activated="<<third.last_activation().activated<<" third_frame_published=0\n";
                                            if(nextFixture&&third.snapshot().phase==NativeSourceAudioFramePhase::FlushPending){if(!impl_->audio.write_source_audio_frame_fixture(third,std::filesystem::path(nextFixture).parent_path()/"post-data-fixture",reason)){error=reason;return false;}}
                                            if(third.snapshot().phase==NativeSourceAudioFramePhase::FlushPending){
                                                unsigned completions=0;
                                                while(third.sample_event_pending()&&completions<64){AudioTransferCompletionResult result;
                                                    if(!impl_->audio.deliver_source_audio_frame_sample_event(third,result,reason)){error="Actual frame sample completion: "+reason;return false;}++completions;
                                                }
                                                if(third.sample_event_pending()){error="Actual frame sample completion queue did not drain";return false;}
                                                AudioTransferCompletionResult absent;if(impl_->audio.deliver_source_audio_frame_sample_event(third,absent,reason)){error="Absent sample completion accepted";return false;}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_SAMPLE_EVENT_CHECK completions="<<completions<<" absent_refused=1 actual_copied_bytes_only=1 readiness_forced=0\n";
                                                NativeSourceAudioFlushPlan thirdFlush;
                                                if(!impl_->audio.plan_source_audio_frame_flush(third,thirdFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(third,thirdFlush,reason)){error="Actual third47D78: "+reason;return false;}
                                                if(nextFixture){const auto fixture=std::filesystem::path(nextFixture).parent_path()/"post-data-flush-fixture";
                                                    if(!impl_->audio.write_source_audio_frame_fixture(third,fixture,reason,true)){error="Post-data returned frame reference: "+reason;return false;}std::ofstream(fixture/"events.txt")<<completions<<'\n';}
                                                NativeSourceAudioRuntimeSnapshot thirdPublished;
                                                if(!impl_->audio.publish_source_audio_frame(third,thirdPublished,reason)){error="Post-data third publication: "+reason;return false;}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_THIRD_PUBLICATION_CHECK frames="<<thirdPublished.published_frames<<" tick="<<thirdPublished.tick<<" counter="<<thirdPublished.irq_counter<<" aliases="<<thirdPublished.engine_aliases_coherent<<" clock_restarted=0\n";
                                                NativeSourceAudioFramePlan fourth;
                                                if(!impl_->audio.plan_source_audio_frame(fourth,reason)){error="Post-completion frame capture: "+reason;return false;}
                                                for(unsigned steps=0;steps<128;++steps){const auto phase=fourth.snapshot().phase;if(phase==NativeSourceAudioFramePhase::FlushPending||phase==NativeSourceAudioFramePhase::Returned)break;
                                                    if(!impl_->audio.step_source_audio_frame(fourth,reason)){std::cout<<"SOURCE_AUDIO_RUNTIME_READY_BOUNDARY phase="<<unsigned(fourth.snapshot().phase)<<" pc="<<fourth.snapshot().next_source_address<<" reason="<<reason<<" forced_state=0\n";break;}}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_READY_CHECK tick="<<fourth.snapshot().tick<<" callbacks="<<fourth.snapshot().callbacks<<" phase="<<unsigned(fourth.snapshot().phase)<<" activation_returned="<<fourth.last_activation().returned<<" activated="<<fourth.last_activation().activated<<" keyon_calls="<<fourth.last_activation().keyon_calls<<" fourth_frame_published=0\n";
                                                if(nextFixture&&fourth.snapshot().phase==NativeSourceAudioFramePhase::FlushPending){if(!impl_->audio.write_source_audio_frame_fixture(fourth,std::filesystem::path(nextFixture).parent_path()/"ready-fixture",reason)){error="Actual ready source frame reference: "+reason;return false;}}
                                                NativeSourceAudioFlushPlan fourthFlush;
                                                if(!impl_->audio.plan_source_audio_frame_flush(fourth,fourthFlush,reason)){error="Actual ready stream flush plan: "+reason;return false;}
                                                NativeSourceAudioOutputSnapshot joined;
                                                for(unsigned cycle=0;cycle<2;++cycle){
                                                    if(!impl_->audio.prepare_source_audio_frame_join(fourth,fourthFlush,joined,reason)||joined.voices.size()!=4||!joined.execution_pending){error="Unstarted live graph join prepare: "+reason;return false;}
                                                    NativeSourceAudioOutputSnapshot refused;if(impl_->audio.prepare_source_audio_frame_join(fourth,fourthFlush,refused,reason)||impl_->audio.release_source_audio_frame_output(reason)){error="Duplicate join or full live graph release accepted";return false;}
                                                    if(!impl_->audio.release_source_audio_frame_join(reason)||impl_->audio.release_source_audio_frame_join(reason)){error="Unstarted live graph join release/duplicate guard: "+reason;return false;}
                                                    if(!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||joined.voices.size()!=3||joined.execution_pending){error="Unstarted join release lost original native voices: "+reason;return false;}
                                                    NativeSourceAudioRuntimeSnapshot same;if(!impl_->audio.source_audio_runtime_snapshot(same,reason)||same.tick!=180||same.irq_counter!=1||same.published_frames!=3||same.clock_voice.value!=thirdPublished.clock_voice.value){error="Unstarted native join changed source world: "+reason;return false;}
                                                }
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_JOIN_RELEASE_CHECK cycles=2 new_voices_destroyed=2 old_voices=3 source_tick=180 source_counter=1 clock_restarted=0 duplicate_refused=1\n";
                                                if(!impl_->audio.prepare_source_audio_frame_join(fourth,fourthFlush,joined,reason)){error="Actual source-ready stream binding: "+reason;return false;}
                                                for(const auto& voice:joined.voices)if(voice.stream)std::cout<<"SOURCE_AUDIO_RUNTIME_STREAM_PREPARE_CHECK index="<<voice.prepared.physical_index<<" bank="<<voice.prepared.bank<<" sample="<<voice.prepared.sample_index<<" ready_bytes="<<voice.ready_sample_bytes<<" asset_bytes="<<voice.encoded_asset_bytes<<" pcm_frames="<<voice.prepared.pcm_frames<<" copied_prefix_frames="<<voice.copied_prefix_frames<<" copied_prefix_matches="<<voice.copied_prefix_matches<<" loop_history_matches="<<voice.loop_history_matches<<" admitted="<<voice.prepared.native.playback_admitted<<" full_retained_asset_native_policy=1 source_readiness_forced=0\n";
                                                if(!impl_->audio.execute_source_audio_frame_flush(fourth,fourthFlush,reason)){error="Actual stream keyon47D78: "+reason;return false;}
                                                if(impl_->audio.release_source_audio_frame_join(reason)||impl_->audio.execute_source_audio_frame_flush(fourth,fourthFlush,reason)){error="Admitted source stream accepted release-only or duplicate keyon";return false;}
                                                if(nextFixture){if(!impl_->audio.write_source_audio_frame_fixture(fourth,std::filesystem::path(nextFixture).parent_path()/"ready-flush-fixture",reason,true)){error="Actual stream keyon source reference: "+reason;return false;}}
                                                bool heard=false;for(unsigned waits=0;waits<40&&!heard;++waits){
                                                    if(!impl_->audio.observe_source_audio_frame_output(joined,reason)){error="Actual new stream playback observation: "+reason;return false;}
                                                    for(const auto& voice:joined.voices)if(voice.stream){const auto& p=voice.prepared;
                                                        heard=p.source_keyon_consumed&&p.native.playback_admitted&&p.native.buffer_started&&p.native.samples_played&&p.processing.envelope_frames&&p.processing.significant_output_samples;
                                                        if(heard)std::cout<<"SOURCE_AUDIO_RUNTIME_STREAM_STARTED_CHECK index="<<p.physical_index<<" admitted="<<p.native.playback_admitted<<" started="<<p.native.buffer_started<<" samples="<<p.native.samples_played<<" significant="<<p.processing.significant_output_samples<<" envelope_frames="<<p.processing.envelope_frames<<" looping="<<p.native.looping<<" live_voices="<<joined.device.live_voices<<" old_voices_restarted=0 acoustic_acceptance=not_claimed\n";
                                                    }
                                                }
                                                if(!heard){error="Source-ready stream produced no actual native samples";return false;}
                                                NativeSourceAudioRuntimeSnapshot fourthPublished;
                                                if(!impl_->audio.publish_source_audio_frame(fourth,fourthPublished,reason)){error="Fourth actual stream frame publication: "+reason;return false;}
                                                if(fourthPublished.published_frames!=4||fourthPublished.tick!=240||fourthPublished.irq_counter!=1||fourthPublished.clock_voice.value!=thirdPublished.clock_voice.value){error="Fourth stream frame lost continuous source world";return false;}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_FOURTH_PUBLICATION_CHECK frames="<<fourthPublished.published_frames<<" tick="<<fourthPublished.tick<<" counter="<<fourthPublished.irq_counter<<" aliases="<<fourthPublished.engine_aliases_coherent<<" stream22_native_admitted=1 clock_restarted=0\n";
                                                const auto irqFixture=nextFixture?std::filesystem::path(nextFixture).parent_path()/"post-join-irq-fixture":std::filesystem::path{};
                                                if(nextFixture){std::filesystem::create_directories(irqFixture);if(!impl_->audio.write_source_audio_runtime_observation(irqFixture/"before.bin",reason)){error=reason;return false;}}
                                                NativeSourceIRQProgress joinedIRQ;
                                                for(unsigned waits=0;waits<40;++waits){if(!impl_->audio.observe_source_audio_frame_output(joined,reason)||!impl_->audio.dispatch_native_clock_events(joinedIRQ,reason)){error="Post-join preserved clock IRQ: "+reason;return false;}if(joinedIRQ.delivered>irq.delivered)break;}
                                                NativeSourceAudioRuntimeSnapshot afterJoinIRQ;
                                                if(!impl_->audio.source_audio_runtime_snapshot(afterJoinIRQ,reason)||joinedIRQ.delivered<=irq.delivered||afterJoinIRQ.tick!=240||afterJoinIRQ.irq_counter!=fourthPublished.irq_counter+joinedIRQ.delivered-irq.delivered||afterJoinIRQ.clock_voice.value!=fourthPublished.clock_voice.value){error="Native join did not preserve genuine current clock delivery: "+reason;return false;}
                                                if(nextFixture){if(!impl_->audio.write_source_audio_runtime_observation(irqFixture/"after.bin",reason)){error=reason;return false;}std::ofstream(irqFixture/"events.txt")<<(joinedIRQ.delivered-irq.delivered)<<'\n';}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_POST_JOIN_IRQ_CHECK tick="<<afterJoinIRQ.tick<<" counter_before=1 counter_after="<<afterJoinIRQ.irq_counter<<" delivered="<<(joinedIRQ.delivered-irq.delivered)<<" aliases="<<afterJoinIRQ.engine_aliases_coherent<<" clock_restarted=0\n";
                                                NativeSourceAudioFramePlan fifth;
                                                if(!impl_->audio.plan_source_audio_frame(fifth,reason)){error="After stream start next source frame capture: "+reason;return false;}
                                                for(unsigned steps=0;steps<128;++steps){const auto phase=fifth.snapshot().phase;if(phase==NativeSourceAudioFramePhase::FlushPending||phase==NativeSourceAudioFramePhase::Returned)break;
                                                    if(!impl_->audio.step_source_audio_frame(fifth,reason)){std::cout<<"SOURCE_AUDIO_RUNTIME_AFTER_STREAM_BOUNDARY phase="<<unsigned(fifth.snapshot().phase)<<" pc="<<fifth.snapshot().next_source_address<<" opcode="<<fifth.pending_stream().cached_opcode<<" reason="<<reason<<" forced_state=0\n";break;}}
                                                std::cout<<"SOURCE_AUDIO_RUNTIME_AFTER_STREAM_CHECK tick="<<fifth.snapshot().tick<<" callbacks="<<fifth.snapshot().callbacks<<" phase="<<unsigned(fifth.snapshot().phase)<<" next_pc="<<fifth.snapshot().next_source_address<<" opcode="<<fifth.pending_stream().cached_opcode<<" fifth_frame_published=0\n";
                                                if(fifth.snapshot().phase==NativeSourceAudioFramePhase::FlushPending){
                                                    NativeSourceAudioFlushPlan fifthFlush;
                                                    if(!impl_->audio.plan_source_audio_frame_flush(fifth,fifthFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(fifth,fifthFlush,reason)){error="First running stream frame47D78: "+reason;return false;}
                                                    if(nextFixture){if(!impl_->audio.write_source_audio_frame_fixture(fifth,std::filesystem::path(nextFixture).parent_path()/"running-flush-fixture",reason,true)){error="Actual running stream frame reference: "+reason;return false;}}
                                                    NativeSourceAudioRuntimeSnapshot fifthPublished;
                                                    if(!impl_->audio.publish_source_audio_frame(fifth,fifthPublished,reason)){error="Running stream frame publication: "+reason;return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_RUNNING_PUBLICATION_CHECK frames="<<fifthPublished.published_frames<<" tick="<<fifthPublished.tick<<" counter="<<fifthPublished.irq_counter<<" queries=4 live_voices=4 clock_restarted=0\n";
                                                    const auto originalBankVoices=joined.voices;
                                                    for(unsigned change=0;change<2;++change){
                                                        unsigned requests=0;
                                                        for(const auto& voice:originalBankVoices)if(!voice.clock&&!voice.stream){
                                                            AudioSoundRequestCapture request;const auto put=[&](unsigned at,unsigned value,unsigned width){for(unsigned j=0;j<width;++j){request.bytes[at+j]=std::uint8_t(value>>(8*j));request.known[at+j]=1;}};
                                                            put(0,0xC,4);put(8,voice.logical_member,4);put(14,0,2);put(16,change?128:64,4);put(28,change?0x1000:0x2000,4);
                                                            const auto& live=impl_->audio.snapshot();const auto order=std::max({live.first_manager.last_sequence,live.services.last_sequence,live.tail.last_sequence})+1;
                                                            NativeSceneSoundGroupPlan update;NativeSceneSoundCommit commit;
                                                            if(!impl_->audio.plan_sound_update(0,order,request,update,reason)||!impl_->audio.prepare_scene_sound_commit(update,commit,reason)||!impl_->audio.publish_scene_sound_commit(update,commit)){error="Original bank sound update API: "+reason;return false;}++requests;
                                                        }
                                                        NativeSourceAudioFramePlan changed;
                                                        if(!impl_->audio.plan_source_audio_frame(changed,reason)){error="Bank parameter source capture: "+reason;return false;}
                                                        for(unsigned steps=0;steps<128&&changed.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(changed,reason)){error="Original bank parameter callback: "+reason;return false;}
                                                        NativeSourceAudioFlushPlan changedFlush;
                                                        if(!impl_->audio.plan_source_audio_frame_flush(changed,changedFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(changed,changedFlush,reason)){error="Bank parameter source flush: "+reason;return false;}
                                                        if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/(std::string("bank-parameter-flush-")+std::to_string(change));if(!impl_->audio.write_source_audio_frame_fixture(changed,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<changed.flush().raw_return<<'\n';}
                                                        NativeSourceAudioRuntimeSnapshot published;
                                                        if(!impl_->audio.publish_source_audio_frame(changed,published,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)){error="Bank parameter publication: "+reason;return false;}
                                                        unsigned verified=0;
                                                        for(const auto& current:joined.voices)if(!current.clock&&!current.stream){
                                                            const auto old=std::find_if(originalBankVoices.begin(),originalBankVoices.end(),[&](const auto& v){return v.logical_member==current.logical_member;});
                                                            if(old==originalBankVoices.end()||old->prepared.native_voice.value!=current.prepared.native_voice.value||!current.prepared.native.playback_admitted||!current.prepared.native.buffer_started||(change?current.prepared.raw_pitch!=old->prepared.raw_pitch:(current.prepared.raw_pitch!=2*old->prepared.raw_pitch&&current.prepared.raw_pitch!=2*old->prepared.raw_pitch+1))||published.clock_voice.value!=fifthPublished.clock_voice.value||joined.device.live_voices!=4){error="Bank parameters lost or restarted existing voice/clock";return false;}++verified;
                                                        }
                                                        std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_PARAMETER_CHECK change="<<change<<" frames="<<published.published_frames<<" tick="<<published.tick<<" requests="<<requests<<" verified="<<verified<<" writes="<<changed.flush().writes.size()<<" same_voices=1 same_clock=1 dry_wet_readback=1 test_input_not_story_event=1\n";
                                                    }
                                                    unsigned stopRequests=0;
                                                    for(const auto& voice:joined.voices)if(!voice.clock&&!voice.stream){
                                                        const auto& live=impl_->audio.snapshot();const auto order=std::max({live.first_manager.last_sequence,live.services.last_sequence,live.tail.last_sequence})+1;
                                                        NativeSceneSoundGroupPlan stop;NativeSceneSoundCommit commit;
                                                        if(!impl_->audio.plan_sound_stop(0,order,voice.logical_member,0,stop,reason)||!impl_->audio.prepare_scene_sound_commit(stop,commit,reason)||!impl_->audio.publish_scene_sound_commit(stop,commit)){error="Original sound-stop API request: "+reason;return false;}++stopRequests;
                                                    }
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_STOP_REQUEST_CHECK requests="<<stopRequests<<" producer=existing_scene_sound_API test_input_not_story_event=1 source_fields_forced=0\n";
                                                    bool retiredBanks=false;unsigned totalRetired=0;
                                                    for(unsigned phase=0;phase<6&&!retiredBanks;++phase){
                                                        if(phase){unsigned released=0;
                                                            for(unsigned waits=0;waits<120;++waits){if(!impl_->audio.observe_source_audio_frame_output(joined,reason)){error="Real released bank envelope observation: "+reason;return false;}released=0;
                                                                for(const auto& voice:joined.voices)if(!voice.clock&&!voice.stream&&voice.source_keyoff_consumed&&voice.prepared.processing.release_requested&&voice.prepared.processing.envelope_phase==NativeEnvelopePhase::Finished&&!voice.prepared.processing.envelope_level)++released;
                                                                if(released==2-totalRetired)break;}
                                                            if(released!=2-totalRetired){error="Original keyoff did not reach real native envelope completion";return false;}
                                                        }
                                                        NativeSourceAudioFramePlan retiredFrame;
                                                        if(!impl_->audio.plan_source_audio_frame(retiredFrame,reason)){error="Release/retirement frame capture: "+reason;return false;}
                                                        for(unsigned steps=0;steps<128&&retiredFrame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps){if(!impl_->audio.step_source_audio_frame(retiredFrame,reason)){error="Release/retirement source callback: "+reason;return false;}}
                                                        NativeSourceAudioFlushPlan retirementFlush;
                                                        if(!impl_->audio.plan_source_audio_frame_flush(retiredFrame,retirementFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(retiredFrame,retirementFlush,reason)){error="Release/retirement source47D78: "+reason;return false;}
                                                        unsigned detached=0;for(const auto& event:retiredFrame.bank_completions())if(event.detached)++detached;
                                                        if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/(!phase?std::string("keyoff-flush-fixture"):std::string(detached?"retire-flush-":"release-tail-")+std::to_string(phase));
                                                            if(!impl_->audio.write_source_audio_frame_fixture(retiredFrame,path,reason,true)){error="Released bank source reference: "+reason;return false;}std::ofstream(path/"return.txt")<<retiredFrame.flush().raw_return<<'\n';}
                                                        NativeSourceAudioRuntimeSnapshot retiredPublished;
                                                        if(!impl_->audio.publish_source_audio_frame(retiredFrame,retiredPublished,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)){error="Released bank canonical publication: "+reason;return false;}
                                                        std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_RETIRE_CHECK phase="<<phase<<" detached="<<detached<<" frames="<<retiredPublished.published_frames<<" tick="<<retiredPublished.tick<<" counter="<<retiredPublished.irq_counter<<" envelopes="<<retiredFrame.flush_envelopes().queries.size()<<" writes="<<retiredFrame.flush().writes.size()<<" raw_return="<<retiredFrame.flush().raw_return<<" live_voices="<<joined.device.live_voices<<" keyoff_mask="<<retirementFlush.snapshot().keyoff.mask<<" source_forced=0\n";
                                                        if((!phase&&retirementFlush.snapshot().keyoff.mask!=0x300000)||retiredPublished.clock_voice.value!=fifthPublished.clock_voice.value){error="Actual source keyoff/clock binding failed";return false;}
                                                        totalRetired+=detached;
                                                        if(totalRetired>2||joined.device.live_voices!=4-totalRetired){error="Actual source/native bank retirement membership differs";return false;}
                                                        retiredBanks=totalRetired==2;
                                                        if(retiredBanks)std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_RETIRE_DONE retired="<<totalRetired<<" live_voices="<<joined.device.live_voices<<" frames="<<retiredPublished.published_frames<<" tick="<<retiredPublished.tick<<" source_forced=0\n";
                                                    }
                                                    if(!retiredBanks){error="Released source bank members did not complete original free-list migration";return false;}
                                                    NativeSourceAudioOutputVoice originalStream;bool foundStream=false;
                                                    for(const auto& voice:joined.voices)if(voice.stream){originalStream=voice;foundStream=true;}
                                                    if(!foundStream){error="Live parameter source stream unavailable";return false;}
                                                    for(unsigned change=0;change<2;++change){
                                                        AudioSoundRequestCapture request;
                                                        const auto put=[&](unsigned at,unsigned value,unsigned width){for(unsigned j=0;j<width;++j){request.bytes[at+j]=std::uint8_t(value>>(8*j));request.known[at+j]=1;}};
                                                        put(0,0xC,4);put(8,originalStream.logical_member,4);put(14,0,2);put(16,change?128:64,4);put(28,change?0x1000:0x3000,4);
                                                        const auto& live=impl_->audio.snapshot();const auto order=std::max({live.second_manager.last_sequence,live.services.last_sequence,live.tail.last_sequence})+1;
                                                        NativeSceneSoundGroupPlan update;NativeSceneSoundCommit commit;
                                                        if(!impl_->audio.plan_sound_update(1,order,request,update,reason)||!impl_->audio.prepare_scene_sound_commit(update,commit,reason)||!impl_->audio.publish_scene_sound_commit(update,commit)){error="Original live sound update API: "+reason;return false;}
                                                        NativeSourceAudioFramePlan changed;
                                                        if(!impl_->audio.plan_source_audio_frame(changed,reason)){error="Changed live sound frame capture: "+reason;return false;}
                                                        for(unsigned steps=0;steps<128&&changed.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps){if(!impl_->audio.step_source_audio_frame(changed,reason)){error="Original live sound parameter dispatcher: "+reason;return false;}}
                                                        NativeSourceAudioFlushPlan changedFlush;
                                                        if(!impl_->audio.plan_source_audio_frame_flush(changed,changedFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(changed,changedFlush,reason)){error="Original live sound parameter47D78: "+reason;return false;}
                                                        if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/(std::string("parameter-flush-")+std::to_string(change));
                                                            if(!impl_->audio.write_source_audio_frame_fixture(changed,path,reason,true)){error="Changed sound source reference: "+reason;return false;}std::ofstream(path/"return.txt")<<changed.flush().raw_return<<'\n';}
                                                        NativeSourceAudioRuntimeSnapshot changedPublished;
                                                        if(!impl_->audio.publish_source_audio_frame(changed,changedPublished,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)){error="Changed sound native/source publication: "+reason;return false;}
                                                        for(const auto& voice:joined.voices)if(voice.stream){const auto& target=voice.prepared;
                                                            if(target.native_voice.value!=originalStream.prepared.native_voice.value||changedPublished.clock_voice.value!=fifthPublished.clock_voice.value||!target.native.playback_admitted||!target.native.buffer_started||joined.device.live_voices!=2){error="Live parameter change restarted or lost existing voices";return false;}
                                                            std::cout<<"SOURCE_AUDIO_RUNTIME_PARAMETER_CHECK change="<<change<<" frames="<<changedPublished.published_frames<<" tick="<<changedPublished.tick<<" pitch="<<target.raw_pitch<<" ratio="<<target.native.frequency_ratio<<" max_ratio="<<target.native.max_frequency_ratio<<" left="<<target.native.requested_mono_matrix[0]<<" right="<<target.native.requested_mono_matrix[1]<<" wet_left="<<target.native.requested_reverb_matrix[0]<<" wet_right="<<target.native.requested_reverb_matrix[1]<<" requests="<<changedFlush.snapshot().attributes.nodes.size()<<" writes="<<changed.flush().writes.size()<<" same_voice=1 same_clock=1 test_input_not_story_event=1\n";
                                                        }
                                                    }
                                                    NativeSourceAudioRuntimeSnapshot beforeStop;if(!impl_->audio.source_audio_runtime_snapshot(beforeStop,reason)){error=reason;return false;}
                                                    const auto& liveStop=impl_->audio.snapshot();const auto stopOrder=std::max({liveStop.second_manager.last_sequence,liveStop.services.last_sequence,liveStop.tail.last_sequence})+1;
                                                    NativeSceneSoundGroupPlan stopStream;NativeSceneSoundCommit stopCommit;
                                                    if(!impl_->audio.plan_sound_stop(1,stopOrder,originalStream.logical_member,0,stopStream,reason)||!impl_->audio.prepare_scene_sound_commit(stopStream,stopCommit,reason)||!impl_->audio.publish_scene_sound_commit(stopStream,stopCommit)){error="Original stream stop producer: "+reason;return false;}
                                                    NativeSourceAudioFramePlan stopped;
                                                    if(!impl_->audio.plan_source_audio_frame(stopped,reason)){error="Stream stop frame capture: "+reason;return false;}
                                                    for(unsigned steps=0;steps<128&&stopped.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(stopped,reason)){error="Stream stop source callback: "+reason;return false;}
                                                    unsigned detached=0,closed=0;for(const auto& completion:stopped.stream_completions()){detached+=completion.detached_physical.size();closed+=completion.closed_command;}
                                                    if(detached!=1||stopped.stream_completions().size()!=1||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||joined.device.live_voices!=2){error="Original stream cleanup did not preserve pending native owners";return false;}
                                                    if(nextFixture&&!impl_->audio.write_source_audio_frame_fixture(stopped,std::filesystem::path(nextFixture).parent_path()/"stream-stop-fixture",reason)){error="Stream cleanup actual source fixture: "+reason;return false;}
                                                    NativeSourceAudioFlushPlan stopFlush;NativeSourceAudioRuntimeSnapshot retained;
                                                    if(!impl_->audio.plan_source_audio_frame_flush(stopped,stopFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(stopped,stopFlush,reason)){error="Stream stop native flush: "+reason;return false;}
                                                    if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/"stream-stop-flush-fixture";if(!impl_->audio.write_source_audio_frame_fixture(stopped,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<stopped.flush().raw_return<<'\n';}
                                                    if(!impl_->audio.publish_source_audio_frame(stopped,retained,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||retained.published_frames!=beforeStop.published_frames+1||retained.tick!=beforeStop.tick+60||retained.clock_voice.value!=beforeStop.clock_voice.value||joined.voices.size()!=1||!joined.voices[0].clock||joined.release_tails.size()!=1||joined.device.live_voices!=2){error="Stream stop did not retain exact native tail and clock";return false;}
                                                    const auto& tail=joined.release_tails[0];
                                                    if(tail.prepared.native_voice.value!=originalStream.prepared.native_voice.value||!tail.source_keyoff_consumed||!tail.prepared.processing.release_requested||!tail.prepared.native.playback_admitted){error="Stream stop native tail changed/restarted its voice";return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_STREAM_STOP_SOURCE_CHECK tick="<<retained.tick<<" callbacks=3 completions=1 detached="<<detached<<" closed_rows="<<closed<<" native_live="<<joined.device.live_voices<<" native_tail_bridge_pending=0 frame_published=1 release_tail_retained=1 keyoff_mask="<<stopFlush.snapshot().keyoff.mask<<" writes="<<stopped.flush().writes.size()<<" active_read="<<retained.disc_read_active<<" test_input_not_story_event=1\n";
                                                    for(unsigned wait=0;wait<120&&!joined.release_tails.empty();++wait)if(!impl_->audio.observe_source_audio_frame_output(joined,reason)){error="Native stream release tail observation: "+reason;return false;}
                                                    NativeSourceAudioRuntimeSnapshot afterTail;
                                                    if(!joined.release_tails.empty()||joined.completed_release_tails!=1||joined.device.live_voices!=1||!impl_->audio.source_audio_runtime_snapshot(afterTail,reason)||afterTail.tick!=retained.tick||afterTail.irq_counter!=retained.irq_counter||afterTail.published_frames!=retained.published_frames||afterTail.clock_voice.value!=retained.clock_voice.value){error="Real stream DSP completion did not retire only its tail";return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_STREAM_TAIL_DONE tails="<<joined.release_tails.size()<<" completed="<<joined.completed_release_tails<<" native_live="<<joined.device.live_voices<<" tick="<<afterTail.tick<<" frames="<<afterTail.published_frames<<" same_clock=1 source_fields_unchanged=1 real_DSP_release=1\n";
                                                    if(afterTail.disc_read_active){
                                                        const auto path=nextFixture?std::filesystem::path(nextFixture).parent_path()/"stream-close-disc-fixture":std::filesystem::path{};
                                                        if(nextFixture){std::filesystem::create_directories(path);if(!impl_->audio.write_source_audio_runtime_observation(path/"before.bin",reason,true)){error=reason;return false;}}
                                                        NativeSourceAudioDiscEventSnapshot cancelled;
                                                        if(!impl_->audio.consume_source_runtime_disc_sector(cancelled,reason)||cancelled.active||cancelled.bytes_copied||cancelled.tick!=afterTail.tick||cancelled.irq_counter!=afterTail.irq_counter){error="Closed stream pending read cancellation: "+reason;return false;}
                                                        if(nextFixture){if(!impl_->audio.write_source_audio_runtime_observation(path/"after.bin",reason,true)){error=reason;return false;}std::ofstream(path/"events.txt")<<1<<'\n';std::ofstream(path/"cancel.txt")<<"source_closed_read\n";}
                                                        NativeSourceAudioDiscEventSnapshot absent;if(impl_->audio.consume_source_runtime_disc_sector(absent,reason)){error="Cancelled stream accepted another native read event";return false;}reason.clear();
                                                        std::cout<<"SOURCE_AUDIO_RUNTIME_STREAM_READ_CANCEL_CHECK active=0 bytes=0 tick="<<cancelled.tick<<" counter="<<cancelled.irq_counter<<" actual_source_closed_row=1 absent_event_refused=1 source_fields_forced=0\n";
                                                    }
                                                    NativeSourceAudioFramePlan afterStop;if(!impl_->audio.plan_source_audio_frame(afterStop,reason)){error=reason;return false;}
                                                    for(unsigned steps=0;steps<128&&afterStop.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(afterStop,reason)){error="Next source frame after stream stop: "+reason;return false;}
                                                    NativeSourceAudioFlushPlan afterStopFlush;if(!impl_->audio.plan_source_audio_frame_flush(afterStop,afterStopFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(afterStop,afterStopFlush,reason)){error="After stream stop next flush: "+reason;return false;}
                                                    if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/"after-stream-stop-flush-fixture";if(!impl_->audio.write_source_audio_frame_fixture(afterStop,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<afterStop.flush().raw_return<<'\n';}
                                                    NativeSourceAudioRuntimeSnapshot afterStopPublished;if(!impl_->audio.publish_source_audio_frame(afterStop,afterStopPublished,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||afterStopPublished.clock_voice.value!=afterTail.clock_voice.value||afterStopPublished.tick!=afterTail.tick+60||afterStopPublished.published_frames!=afterTail.published_frames+1||joined.device.live_voices!=1||!joined.release_tails.empty()){error="Stream stop did not preserve next canonical frame/clock";return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_AFTER_STREAM_STOP_CHECK frames="<<afterStopPublished.published_frames<<" tick="<<afterStopPublished.tick<<" counter="<<afterStopPublished.irq_counter<<" queries="<<afterStop.flush_envelopes().queries.size()<<" live_voices="<<joined.device.live_voices<<" same_clock=1 source_fields_forced=0\n";
                                                    std::vector<std::uint32_t> newRoots;newRoots.reserve(23);
                                                    for(unsigned input=0;input<23;++input){
                                                        NativeAudioBankRequest request;request.bank=1;request.sample_index=31;request.flags=0xD;request.volume=128;request.pitch_factor=0x1000;
                                                        NativeSceneSoundGroupPlan newBankRequest;NativeSceneSoundCommit newBankCommit;
                                                        if(!impl_->audio.plan_actor_bank_sound(request,newBankRequest,reason)||!impl_->audio.prepare_scene_sound_commit(newBankRequest,newBankCommit,reason)){error="New ordinary bank request: "+reason;return false;}
                                                        newRoots.push_back(newBankRequest.group().root_coordinate);
                                                        if(!impl_->audio.publish_scene_sound_commit(newBankRequest,newBankCommit)){error="New ordinary bank request publication failed";return false;}
                                                    }
                                                    NativeSourceAudioFramePlan bankFrame;if(!impl_->audio.plan_source_audio_frame(bankFrame,reason)){error=reason;return false;}
                                                    for(unsigned steps=0;steps<128&&bankFrame.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(bankFrame,reason)){error="New bank source callback: "+reason;return false;}
                                                    NativeSourceAudioFlushPlan bankFlush;if(!impl_->audio.plan_source_audio_frame_flush(bankFrame,bankFlush,reason)){error="New bank pending flush: "+reason;return false;}
                                                    for(unsigned cycle=0;cycle<2;++cycle){
                                                        NativeSourceAudioOutputSnapshot prepared;if(!impl_->audio.prepare_source_audio_frame_join(bankFrame,bankFlush,prepared,reason)||prepared.voices.size()!=newRoots.size()+1||prepared.device.live_voices!=newRoots.size()+1){error="New bank prepare: "+reason;return false;}
                                                        if(!impl_->audio.release_source_audio_frame_join(reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||joined.device.live_voices!=1||joined.voices.size()!=1||joined.voices[0].prepared.native_voice.value!=afterStopPublished.clock_voice.value){error="Unstarted new bank release lost old clock: "+reason;return false;}
                                                    }
                                                    if(!impl_->audio.prepare_source_audio_frame_join(bankFrame,bankFlush,joined,reason)||!impl_->audio.execute_source_audio_frame_flush(bankFrame,bankFlush,reason)){error="New bank actual keyon flush: "+reason;return false;}
                                                    if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/"bank-rejoin-flush-fixture";if(!impl_->audio.write_source_audio_frame_fixture(bankFrame,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<bankFrame.flush().raw_return<<'\n';}
                                                    NativeSourceAudioRuntimeSnapshot bankPublished;if(!impl_->audio.publish_source_audio_frame(bankFrame,bankPublished,reason)){error="New bank canonical publication: "+reason;return false;}
                                                    bool observedBank=false;
                                                    for(unsigned wait=0;wait<40&&!observedBank;++wait){if(!impl_->audio.observe_source_audio_frame_output(joined,reason)){error=reason;return false;}
                                                        unsigned observedCount=0,reused=0;std::uint64_t played=0,significant=0;
                                                        for(const auto& voice:joined.voices)if(!voice.clock&&!voice.stream){const auto& v=voice.prepared;
                                                            if(std::find(newRoots.begin(),newRoots.end(),voice.logical_member)==newRoots.end()||v.bank!=1||v.sample_index!=31||!v.source_keyon_consumed||!v.native.playback_admitted||bankPublished.clock_voice.value!=afterStopPublished.clock_voice.value||joined.device.live_voices!=newRoots.size()+1){error="New bank binding did not preserve actual source requests/clock";return false;}
                                                            for(const auto& old:originalBankVoices)if(!old.clock&&old.prepared.physical_coordinate==v.physical_coordinate){++reused;if(old.prepared.native_voice.value==v.native_voice.value){error="New bank reused destroyed native token";return false;}}
                                                            if(v.native.buffer_started&&v.native.samples_played&&v.processing.significant_output_samples&&v.processing.envelope_frames)++observedCount;
                                                            played+=v.native.samples_played;significant+=v.processing.significant_output_samples;
                                                        }
                                                        observedBank=observedCount==newRoots.size();
                                                        if(observedBank)std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_REJOIN_CHECK frames="<<bankPublished.published_frames<<" tick="<<bankPublished.tick<<" requests="<<newRoots.size()<<" observed="<<observedCount<<" bank=1 sample=31 samples="<<played<<" significant="<<significant<<" reused_physical="<<reused<<" new_native_ids=1 same_clock=1 live_voices="<<joined.device.live_voices<<" prepare_release_cycles=2 source_keyon_mask="<<bankFlush.snapshot().keyon.mask<<" writes="<<bankFrame.flush().writes.size()<<" test_input_not_story_event=1\n";
                                                    }
                                                    if(!observedBank){error="New bank voice produced no real native callbacks/nonzero samples";return false;}
                                                    NativeSourceAudioFramePlan bankRunning;if(!impl_->audio.plan_source_audio_frame(bankRunning,reason)){error=reason;return false;}
                                                    for(unsigned steps=0;steps<128&&bankRunning.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(bankRunning,reason)){error="New bank next source frame: "+reason;return false;}
                                                    NativeSourceAudioFlushPlan bankRunningFlush;if(!impl_->audio.plan_source_audio_frame_flush(bankRunning,bankRunningFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(bankRunning,bankRunningFlush,reason)){error="New bank next flush: "+reason;return false;}
                                                    if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/"bank-rejoin-running-fixture";if(!impl_->audio.write_source_audio_frame_fixture(bankRunning,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<bankRunning.flush().raw_return<<'\n';}
                                                    NativeSourceAudioRuntimeSnapshot bankRunningPublished;if(!impl_->audio.publish_source_audio_frame(bankRunning,bankRunningPublished,reason)||bankRunningPublished.clock_voice.value!=bankPublished.clock_voice.value||bankRunningPublished.tick!=bankPublished.tick+60){error="New bank next frame publication lost clock";return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_REJOIN_RUNNING_CHECK frames="<<bankRunningPublished.published_frames<<" tick="<<bankRunningPublished.tick<<" counter="<<bankRunningPublished.irq_counter<<" queries="<<bankRunning.flush_envelopes().queries.size()<<" same_clock=1 source_fields_forced=0\n";
                                                    for(const auto root:newRoots){const auto& live=impl_->audio.snapshot();const auto order=std::max({live.first_manager.last_sequence,live.services.last_sequence,live.tail.last_sequence})+1;NativeSceneSoundGroupPlan stop;NativeSceneSoundCommit commit;
                                                        if(!impl_->audio.plan_sound_stop(0,order,root,0,stop,reason)||!impl_->audio.prepare_scene_sound_commit(stop,commit,reason)||!impl_->audio.publish_scene_sound_commit(stop,commit)){error="Reused bank stop producer: "+reason;return false;}}
                                                    unsigned returnedVoices=0;
                                                    for(unsigned phase=0;phase<8&&returnedVoices<newRoots.size();++phase){
                                                        if(phase){unsigned finished=0;for(unsigned waits=0;waits<120;++waits){if(!impl_->audio.observe_source_audio_frame_output(joined,reason)){error=reason;return false;}finished=0;for(const auto& v:joined.voices)if(!v.clock&&!v.stream&&v.source_keyoff_consumed&&v.prepared.processing.release_requested&&v.prepared.processing.envelope_phase==NativeEnvelopePhase::Finished&&!v.prepared.processing.envelope_level)++finished;if(finished==newRoots.size()-returnedVoices)break;}if(finished!=newRoots.size()-returnedVoices){error="Reused bank DSP releases did not finish";return false;}}
                                                        NativeSourceAudioFramePlan cleanup;if(!impl_->audio.plan_source_audio_frame(cleanup,reason)){error=reason;return false;}
                                                        for(unsigned steps=0;steps<128&&cleanup.snapshot().phase!=NativeSourceAudioFramePhase::FlushPending;++steps)if(!impl_->audio.step_source_audio_frame(cleanup,reason)){error="Reused bank cleanup callback: "+reason;return false;}
                                                        NativeSourceAudioFlushPlan cleanupFlush;if(!impl_->audio.plan_source_audio_frame_flush(cleanup,cleanupFlush,reason)||!impl_->audio.execute_source_audio_frame_flush(cleanup,cleanupFlush,reason)){error="Reused bank cleanup flush: "+reason;return false;}
                                                        unsigned detached=0;for(const auto& event:cleanup.bank_completions())if(event.detached)++detached;returnedVoices+=detached;
                                                        if(nextFixture){const auto path=std::filesystem::path(nextFixture).parent_path()/(std::string("bank-reuse-cleanup-")+std::to_string(phase));if(!impl_->audio.write_source_audio_frame_fixture(cleanup,path,reason,true)){error=reason;return false;}std::ofstream(path/"return.txt")<<cleanup.flush().raw_return<<'\n';}
                                                        NativeSourceAudioRuntimeSnapshot cleanupPublished;if(!impl_->audio.publish_source_audio_frame(cleanup,cleanupPublished,reason)||!impl_->audio.source_audio_frame_output_snapshot(joined,reason)||joined.device.live_voices!=newRoots.size()+1-returnedVoices||cleanupPublished.clock_voice.value!=bankPublished.clock_voice.value){error="Reused bank cleanup lost actual voice ledger/clock";return false;}
                                                        std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_REUSE_CLEANUP_CHECK phase="<<phase<<" frames="<<cleanupPublished.published_frames<<" tick="<<cleanupPublished.tick<<" detached="<<detached<<" returned="<<returnedVoices<<" live_voices="<<joined.device.live_voices<<" keyoff_mask="<<cleanupFlush.snapshot().keyoff.mask<<" queries="<<cleanup.flush_envelopes().queries.size()<<" writes="<<cleanup.flush().writes.size()<<" raw_return="<<cleanup.flush().raw_return<<" same_clock=1 source_fields_forced=0\n";
                                                    }
                                                    if(returnedVoices!=newRoots.size()||joined.voices.size()!=1||!joined.release_tails.empty()){error="Reused bank cleanup did not return all source/native voices";return false;}
                                                    std::cout<<"SOURCE_AUDIO_RUNTIME_BANK_REUSE_DONE requests="<<newRoots.size()<<" returned="<<returnedVoices<<" live_voices="<<joined.device.live_voices<<" same_clock=1 test_input_not_story_event=1\n";
                                                    if(std::getenv("HP1_SOURCE_AUDIO_BANK_RETRIGGER_CHECK")&&!impl_->audio.check_source_bank_keyon_replacement(nextFixture?std::filesystem::path(nextFixture).parent_path()/"bank-keyon-check":std::filesystem::path{},reason)){error="Native bank KEYON check: "+reason;return false;}

                                                }

                                            }
                                        }
                                        // Dedicated one-update audio integration probe. Preserve the
                                        // published world; do not resume the old compatibility drain.
                                        observed=true;return true;
                                    }
                                    if(impl_->audio.plan_source_audio_frame_flush(frame,duplicate,reason)||impl_->audio.release_source_audio_frame_output(reason)){
                                        error="Returned source frame wrongly accepted duplicate flush or unstarted-only release";return false;
                                    }
                                    if(!impl_->audio.discard_source_audio_frame(frame,reason)){error="Isolated source world disposal: "+reason;return false;}
                                    NativeSpeechRetirementReceipt retired;if(!impl_->audio.inspect_native_speech_retirement(retired,reason)){error="After source world disposal: "+reason;return false;}
                                    std::cout<<"SOURCE_AUDIO_FLUSH_DISCARD_CHECK tracked_history="<<retired.device().voices_ever_submitted<<" live="<<retired.device().live_voices<<" continuation_invalidated="<<!frame.owned()<<" duplicate_refused=1 unstarted_release_refused=1 ordinary_runtime_published=0\n";
                                }
                            }
                        }
                    }
                    OwnedAudioFrameTick frameTick;
                    if(!impl_->audio.plan_source_audio_frame_tick(frameTick,reason))std::cout<<"SOURCE_FRAME_TICK_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                    else{const auto& tick=frameTick.snapshot();std::cout<<"SOURCE_FRAME_TICK_OWNER_CHECK old_tick="<<tick.old_tick<<" raw_step="<<tick.raw_step<<" next_tick="<<tick.tick<<" manager_head="<<tick.manager_head<<" next_pc="<<tick.next_source_address<<" source_irq_clock_used=0 private_plan=1 gameplay_writes=0\n";}
                    if(!impl_->audio.plan_stream_dispatch(1,plan,reason))std::cout<<"STREAM_DISPATCH_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                    else{const auto& d=plan.dispatch();std::cout<<"STREAM_DISPATCH_OWNER_CHECK manager=1 sample="<<stream.sample<<" member="<<d.member<<" opcode="<<d.cached_opcode<<" next_pc="<<d.next_source_address<<" pending="<<d.handler_pending<<" returned="<<d.callback_returned<<" delay="<<d.callback_delay<<" handlers="<<d.handlers_executed<<" pops="<<d.commands_popped<<" private_plan=1 gameplay_writes=0\n";
                        if(d.handler_pending&&d.cached_opcode==2){
                            if(!impl_->audio.begin_planned_stream_start(plan,reason))std::cout<<"STREAM_START_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                            else{const auto& started=plan.start();std::cout<<"STREAM_START_OWNER_CHECK member="<<started.member<<" service="<<started.service<<" header="<<started.header<<" channels="<<started.acquired_channels<<" next_pc="<<started.next_source_address<<" pending_read="<<started.awaiting_read_scheduler<<" private_plan=1 gameplay_writes=0\n";
                                for(unsigned step=0;step<32;++step){AudioStreamReadReceipt receipt;
                                    if(!impl_->audio.step_planned_stream_start(plan,receipt,reason)){std::cout<<"STREAM_START_READ_OWNER_BOUNDARY step="<<step<<" ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";break;}
                                    if(receipt.complete){const auto& parent=plan.dispatch();std::cout<<"STREAM_START_RETURN_OWNER_CHECK calls="<<plan.read().calls<<" file_active="<<plan.native_read().active<<" sectors_copied="<<plan.native_read().sectors_copied<<" returned="<<parent.callback_returned<<" delay="<<parent.callback_delay<<" cached_opcode="<<parent.cached_opcode<<" next_pc="<<parent.next_source_address<<" private_plan=1 gameplay_writes=0\n";
                                        unsigned copied=0;bool idle=false,delivered=true;
                                        for(unsigned event=0;event<128&&!idle;++event){const auto before=plan.native_read();
                                            if(!impl_->audio.consume_planned_stream_disc_sector(plan,idle,reason)){std::cout<<"STREAM_START_DATA_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";delivered=false;break;}
                                            if(before.active&&plan.native_read().sectors_copied>before.sectors_copied)copied+=plan.native_read().sectors_copied-before.sectors_copied;
                                        }
                                        if(delivered)std::cout<<"STREAM_START_DATA_OWNER_CHECK actual_sectors="<<copied<<" actual_bytes="<<std::uint64_t(copied)*2048<<" disc_idle="<<idle<<" file_active="<<plan.native_read().active<<" private_plan=1 gameplay_writes=0\n";
                                        break;
                                    }
                                    if(step==31)std::cout<<"STREAM_START_READ_OWNER_BOUNDARY native_yield=1 private_plan=1 gameplay_writes=0\n";
                                }
                            }
                        }
                    }
                    observed=true;break;
                }
            }
        }
        if(std::getenv("HP1_DISC_FILE_CHECK")){
            static bool observed=false;
            if(!observed){
                std::vector<NativeAudioStartupContext::ActiveStream> active;if(!impl_->audio.active_scene_streams(active,error))return false;
                for(const auto& stream:active)if(stream.manager==1){NativeDiscQueuePlan plan;std::string reason;
                    if(!impl_->audio.plan_disc_queue(plan,reason)||!impl_->audio.plan_disc_file(stream.manager,stream.member,plan,reason))std::cout<<"DISC_FILE_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                    else std::cout<<"DISC_FILE_OWNER_CHECK manager=1 sample="<<stream.sample<<" slot="<<plan.file().slot<<" identity="<<plan.file().identity<<" image_generation="<<plan.file().image_generation<<" bytes="<<plan.file().image->size()<<" data_delivery=0 private_plan=1 gameplay_writes=0\n";
                    observed=true;break;
                }
            }
        }
        if(std::getenv("HP1_DISC_QUEUE_CHECK")){
            static bool observed=false;
            if(!observed){
                NativeDiscQueuePlan plan;std::string reason;
                if(!impl_->audio.plan_disc_queue(plan,reason))std::cout<<"DISC_QUEUE_OWNER_BOUNDARY ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                else std::cout<<"DISC_QUEUE_OWNER_CHECK ring="<<plan.queue().ring.coordinate<<" nodes="<<plan.queue().ring.bytes.size()/28<<" bootstrap_generation="<<plan.queue().bootstrap_generation<<" tail_generation="<<plan.queue().tail_generation<<" pending_start="<<plan.queue().pending_start<<" private_plan=1 gameplay_writes=0\n";
                observed=true;
            }
        }
        if(std::getenv("HP1_STREAM_REFILL_CHECK")){
            static bool observed=false;
            if(!observed){
                std::vector<NativeAudioStartupContext::ActiveStream> active;
                if(!impl_->audio.active_scene_streams(active,error))return false;
                for(const auto& stream:active)if(stream.manager==1){
                    NativeStreamRefillPlan plan;std::string reason;
                    if(!impl_->audio.plan_stream_refill(1,stream.member,plan,reason)){
                        std::cout<<"STREAM_REFILL_OWNER_BOUNDARY manager=1 sample="<<stream.sample<<" ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                    }else{
                        AudioStreamRefillReceipt receipt;
                        if(!impl_->audio.step_stream_refill(plan,receipt,reason))std::cout<<"STREAM_REFILL_OWNER_BOUNDARY manager=1 sample="<<stream.sample<<" ready=0 reason="<<reason<<" private_plan=1 gameplay_writes=0\n";
                        else std::cout<<"STREAM_REFILL_OWNER_CHECK manager=1 sample="<<stream.sample<<" submitted="<<receipt.call_submitted<<" pending_sdk="<<receipt.pending_sdk<<" complete="<<receipt.complete<<" private_plan=1 gameplay_writes=0\n";
                    }
                    observed=true;break;
                }
            }
        }
        transaction.result=hp1_native::gameplay::tick(code,after,globals,context,budget);
        if(profileSample){profileSample->finish(ActorHistoryProfileSample::script);profileSample->ranScript=true;}
        if(linkBackup.patched&&linkBackup.patched!=impl_->waypoint_view){impl_->waypoint_view=linkBackup.patched;impl_->waypoint_view_patch=waypointPatch;impl_->waypoint_view_key=viewKey;}
        if(!triggerPresence.refusal.empty()){error="Native1F9 actor="+std::to_string(index)+": "+triggerPresence.refusal;return false;}
        if(transaction.result.event_count){
            // Dialogue/narration events are applied to the STAGED native text windows (original 0x52804 start); they publish with the quantum.
            std::string textError;
            if(!frameGam||!impl_->level_text||!impl_->actor_bootstrap_globals.known){error="Dialogue events need the frame driver, scene strings and bootstrap language";return false;}
            const std::size_t language=std::size_t(impl_->actor_bootstrap_globals.language_selector_q12>>12);
            for(unsigned eventIndex=0;eventIndex<transaction.result.event_count;++eventIndex){
                const auto& event=transaction.result.events[eventIndex];
                auto& window=event.channel==hp1_native::gameplay::DialogueChannel::Dialogue?dialogueNext:narrationNext;
                if(event.original_handler==0x52EF0){ // r607 item 131: ASL 0x10D close of the dialogue window
                    window.active=0;
                    // 526EC: +5B8 != 0 -> playing; else the voice query (native voice model: voice_active). 5279C: +5B4 != -1 -> stop.
                    if((window.speech_countdown!=0||window.voice_active)&&window.speech_id!=-1){
                        window.speech_id=-1;window.speech_countdown=0;window.voice_active=false;window.voice_frames_left=0;
                        if(impl_->text_speech.enabled()){
                            auto& request=speechRequests[0];
                            if(request.revision==UINT64_MAX){error="Native text speech event identity exhausted";return false;}
                            ++request.revision;request.start=false;window.native_voice_revision=request.revision;
                        }
                    }
                    continue;
                }
                const auto* text=find_level_string(*impl_->level_text,language,event.string_id);
                if(!text){error="Dialogue string "+std::to_string(event.string_id)+" missing for language "+std::to_string(language);return false;}
                NativeTextEnv env;env.letterbox=impl_->letterbox;env.russian=false;env.native_speech=impl_->text_speech.enabled();env.modal_counter_known=event.modal_counter_known;env.modal_counter=event.modal_counter;
                struct VoiceTiming{
                    const NativeAudioStartupContext* audio;
                    bool native=false;
                    // CALIBRATION POINT: logic-frame units per second for [0x7BA6C] counting. 50 = PAL; confirm against the PCSX-Redux reference trace.
                    enum:std::uint64_t{logic_fps=25}; // reference: 1 actor tick per 2 vsync, PAL 50 Hz
                    static bool frames(void* user,std::uint32_t sample,std::uint32_t& out){
                        const auto& self=*static_cast<VoiceTiming*>(user);std::uint32_t bytes=0,rate=0;std::string why;
                        if(self.native){
                            NativeSpeechAsset asset;if(!self.audio->copy_native_speech_asset(sample,asset,why))return false;
                            // The original525EC source-manager path owns descriptor flags,
                            // start/query/stop and completion. Mono/flags2 is only the
                            // legacy direct one-shot player's qualified decode profile.
                            if(!self.audio->uses_source_text_speech()&&(asset.channels!=1||asset.descriptor_flags!=2))return false;
                            out=0;return true;
                        }
                        if(!self.audio->scene_sound_descriptor_info(4,std::int32_t(sample),bytes,rate,why))return false;
                        const std::uint64_t samples=std::uint64_t(bytes/16)*28u;
                        out=std::uint32_t((samples*logic_fps+rate-1)/rate);return true;
                    }
                } voiceTiming{&impl_->audio,env.native_speech};
                env.voice_frames=&VoiceTiming::frames;env.voice_user=&voiceTiming;
                env.french_rule=language==1; // NATIVE POLICY: [0x7D320]==1 modeled as the selected EU language index 1 (French)
                NativeTextStartEffects effects;
                native_text_prompt_words(window,event.original_handler); // r607 item 157: +5C0 / +5C4 / +5C8 written before 0x52804
                if(!native_text_start(window,text->glyphs,env,before.slot,effects,textError)){error="Dialogue start refused: "+textError+" (string "+std::to_string(event.string_id)+")";return false;}
                if(env.native_speech&&effects.speech_start){
                    auto& request=speechRequests[window.dialogue?0u:1u];
                    if(request.revision==UINT64_MAX){error="Native text speech event identity exhausted";return false;}
                    ++request.revision;request.sample=effects.speech_sample;request.start=true;window.native_voice_revision=request.revision;
                }
                if(effects.scene_scalar_write&&!QuantumSceneShared::store(&sharedService,effects.scene_scalar_q12)){error="Dialogue '$' scene scalar write refused";return false;}
                if(event.original_handler==0x52D54||event.original_handler==0x52CA4){miscKnown=true;miscWord=4096;} // 0x52D54 / 0x52CA4 (ASL 0xF2): [0x7C6A8]=4096, [0x7C6AC]=0
                // r607: 0x52E0C (ASL 0x167): [0x7C6A8]=0, [0x7C6AC]=1, [0x7C6B0]=0. 7C6AC = the +5C4 choice flag and 7C6B0 =
                // +5C8 the selected option (r607 item 157: 0x533A8 choice UI, native_text_choice_ui).
                if(event.original_handler==0x52E0C||event.original_handler==0x52DB4){miscKnown=true;miscWord=0;} // 0x52DB4 (ASL 0x107): the same words as 0x167
            }
            transaction.result.event_count=0; // consumed by the native text owner (not left as an unapplied world request)
        }
        transaction.trigger_event_calls=triggerEvent.calls;transaction.trigger_event_increments=triggerEvent.increments;
        transaction.broadcast_event_calls=broadcastEvent.calls;transaction.broadcast_event_increments=broadcastEvent.increments;
        if(wall.applied){transaction.wall_applied=true;transaction.wall_contacts=wall.contacts;transaction.wall_before=wall.before;transaction.wall_after=wall.after;transaction.wall_flags=wall.flags;transaction.wall_a0=wall.a0;transaction.wall_before_collision=wall.preimage;}
        if(processRandom.failed){error="Native process random draw refused; pending quantum discarded";return false;}
        if(transaction.result.random_draw_count!=processRandom.applied){error="Native process random callback count differs";return false;}
        if(ownedD9.failed){error="Immediate D9 constructor refused: "+ownedD9.refusal;return false;}
        if(!animationMask.refusal.empty()){error="Animation mask1D4 refused: "+animationMask.refusal;return false;}
        if(transaction.result.animation_mask_count!=animationMask.applied){error="Animation mask count/owner differs";return false;}
        if(ownedD9.completed){
            if(!transaction.result.actor_spawned||!transaction.result.actor_spawn_owned||transaction.result.actor_spawn_count!=ownedD9.completed||
               states.size()!=impl_->actor_vm.size()+ownedD9.completed||births.size()!=impl_->dynamic_bindings.size()+ownedD9.completed||
               transaction.result.spawned_actor_id!=std::int32_t(states.size()-1)){
                error="Owned D9 result/current birth ledger count differs";return false;
            }
            for(std::size_t n=0;n<ownedD9.completed;++n){
                const auto id=impl_->actor_vm.size()+n;const auto& binding=births[impl_->dynamic_bindings.size()+n];
                if(binding.runtime_id()!=id||binding.publication_revision()!=sequence||!states[id].known||states[id].record_index!=id||states[id].slot!=binding.slot()){
                    error="Owned D9 staged child allocation/publication differs";return false;
                }
            }
        }
        if(!baseAnimation.refusal.empty()){error="Base animation7D refused: "+baseAnimation.refusal;return false;}
        if(!secondaryAnimation.refusal.empty()){error="Secondary animation refused: "+secondaryAnimation.refusal;return false;}
        if(!particlePoint.refusal.empty()){error="Particle point refused: "+particlePoint.refusal;return false;}
        if(!pointC5.refusal.empty()){error="C5 point refused: "+pointC5.refusal;return false;}
        if(!bookService.refusal.empty()){error="Story1F8 refused: "+bookService.refusal;return false;}
        const bool aslSuspended=frameGam&&transaction.result.status==hp1_native::gameplay::Status::BudgetExceeded&&
            transaction.result.executed==budget&&!after.wait&&!(after.flags&0x12u);
        if(aslSuspended&&(!frame.captured_next_known||frame.current_actor!=before.slot||frame.current_record!=index)){
            error="ASL host slice lacks SAME captured actor continuation";return false;
        }
        if(frameGam){
            using S=hp1_native::gameplay::Status;
            const auto status=transaction.result.status;
            if((status!=S::Yielded&&status!=S::Waiting&&status!=S::Disabled&&status!=S::Stopped&&!aslSuspended)||
               transaction.result.trigger_count!=transaction.result.trigger_applied_count||transaction.result.event_count||(transaction.result.actor_spawned&&(!transaction.result.actor_spawn_owned||!ownedD9.completed||transaction.result.actor_spawn_count!=ownedD9.completed))||
               transaction.result.list_move_count||(transaction.result.dialogue_owner_assigned&&!transaction.result.dialogue_owner_applied)){
                if(particlePoint.applied){const bool preserved=particlePoint.public_unchanged();
                    std::cout<<"PARTICLE_PUBLIC_ROLLBACK record="<<index<<" emitted="<<particlePoint.applied<<" draws="<<particlePoint.draws<<" preserved="<<preserved<<"\n";
                    if(!preserved){error="Particle late refusal published private state";return false;}
                }
                error="Frame actor ASL admission status="+std::to_string(unsigned(status))+" opcode="+std::to_string(transaction.result.opcode)+" instruction="+std::to_string(transaction.result.instruction_word)+" selector="+(transaction.result.instruction_word<code.count?std::to_string(code.words[transaction.result.instruction_word]>>16):std::string("unavailable"))+" pending_triggers="+std::to_string(transaction.result.trigger_count-transaction.result.trigger_applied_count)+" pending_events="+std::to_string(transaction.result.event_count)+" book_staged="+std::to_string(bookService.applied)+" book_loaded="+std::to_string(book.loaded)+" actor_refs="+std::to_string(actorReferenceService.reference_calls)+" actor_truth="+std::to_string(actorReferenceService.truth_calls)+" actor_cursor_writes="+std::to_string(actorReferenceService.cursor_writes)+" actor_flag_clears="+std::to_string(actorReferenceService.clear_calls)+" actor_handles_staged="+std::to_string(actorReferences.handles.size())+" scene_cells_staged="+std::to_string(arenaReferences.scene_cells.size())+" random_draws_staged="+std::to_string(processRandom.applied)+" particle_point_draws_staged="+std::to_string(particlePoint.draws)+" animation_masks_staged="+std::to_string(animationMask.applied)+" owned_d9_staged="+std::to_string(ownedD9.completed)+" owned_d9_result="+std::to_string(transaction.result.actor_spawn_count)+" actor_field_borrows="+std::to_string(actorFieldWords.borrows)+" actor_field_ors="+std::to_string(actorFieldWords.writes)+" broadcast_events="+std::to_string(broadcastEvent.calls)+" broadcast_increments="+std::to_string(broadcastEvent.increments)+" trigger_events="+std::to_string(triggerEvent.calls)+" trigger_increments="+std::to_string(triggerEvent.increments)+" trigger_callbacks_staged="+std::to_string(triggerCallbacksStaged)+" trigger_cursor="+std::to_string(before.state.cursor);if(after.stack_size){const auto top=after.stack_size-1;error+=" top_kind="+std::to_string(unsigned(after.stack_kind[top]))+" top_value="+std::to_string(after.stack[top])+" top_origin="+std::to_string(after.stack_script[top]);if(top>=1)error+=" below_kind="+std::to_string(unsigned(after.stack_kind[top-1]))+" below_value="+std::to_string(after.stack[top-1])+" below_origin="+std::to_string(after.stack_script[top-1]);}if(!broadcastEvent.refusal.empty()){error+=" broadcast="+broadcastEvent.refusal;}if(!triggerEvent.refusal.empty()){error+=" event="+triggerEvent.refusal;}if(!floorService.refusal.empty())error+=" floor="+floorService.refusal;
                if(!labelStage.refusal.empty())error+=" world_labels="+labelStage.refusal;
                if(!position9b.refusal.empty())error+=" sound_position9B="+position9b.refusal;
                if(soundPitch.calls)error+=" soundE5_calls="+std::to_string(soundPitch.calls)+" soundE5_noops="+std::to_string(soundPitch.noops)+" soundE5_updates="+std::to_string(soundPitch.policy_updates)+" soundE5="+soundPitch.refusal;
                if(!soundVolume.refusal.empty())error+=" soundE1_calls="+std::to_string(soundVolume.calls)+" soundE1="+soundVolume.refusal;
                if(!transition.refusal.empty())error+=" transition201="+transition.refusal;
                if(!soundD0.refusal.empty())error+=" soundD0="+soundD0.refusal;
                if(soundDE.calls)error+=" soundDE_calls="+std::to_string(soundDE.calls)+" soundDE_id="+std::to_string(soundDE.observed_id)+" soundDE_volume="+std::to_string(soundDE.observed_volume);
                if(soundDE.calls)error+=" sound_remapped="+std::to_string(soundDE.observed_selection.remapped)+" sound_mask_known="+std::to_string(soundDE.observed_selection.remap_mask_known)+" sound_mask="+std::to_string(soundDE.observed_selection.remap_mask)+" sound_source_refused="+std::to_string(soundDE.observed_selection.source_refused);
                if(audioStage.pending)error+=" audio_staged=1 audio_manager="+std::to_string(audioStage.plan.manager_index())+" audio_group="+std::to_string(audioStage.plan.group().root_coordinate)+" audio_return="+std::to_string(audioStage.plan.indexed_request_return())+" bank_commands="+std::to_string(audioStage.plan.bank_request().enqueued);
                if(!soundDE.refusal.empty())error+=" soundDE_id="+std::to_string(soundDE.observed_id)+" soundDE_volume="+std::to_string(soundDE.observed_volume)+" soundDE="+soundDE.refusal;
                if(!sound9D.refusal.empty())error+=" sound_manager1="+sound9D.refusal;
                if(!sound99.refusal.empty())error+=" sound99_calls="+std::to_string(sound99.calls)+" sound99_planned="+std::to_string(sound99.planned)+" sound99="+sound99.refusal;
                {error+=" script_words=";for(std::size_t w=transaction.result.instruction_word>24?transaction.result.instruction_word-24:0;w<code.count&&w<transaction.result.instruction_word+16;++w){char hex[16];std::snprintf(hex,sizeof hex,"%X",unsigned(code.words[w]));error+=std::to_string(w)+":"+hex+",";}}
                // r490 read-only diagnostic: consumed actor99 inputs (source 0x38ED8/0x3879C). Reports knownness; invents nothing.
                {const auto& nr=before.special?pools.snapshot().special:pools.snapshot().normal;const auto at=std::size_t(before.slot-nr.base);
                 const auto field=[&](std::size_t off,unsigned n){return (at+off+n<=nr.bytes.size()&&callback_bytes_known(nr.bytes,nr.byte_known,at+off,n))?std::to_string(callback_read(nr.bytes,at+off,n)):std::string("unknown");};
                 error+=" a99_record="+std::to_string(index)+" a99_slot="+std::to_string(before.slot)+" a99_AF="+field(0xaf,1)+" a99_BC="+field(0xbc,4)+" a99_B8="+field(0xb8,4)+" a99_C0="+field(0xc0,1)+" a99_C1="+field(0xc1,1)+" a99_B4="+field(0xb4,4)+" a99_A0="+field(0xa0,4)+" a99_state_b4="+std::to_string(after.field_b4);}
                return false;
            }
        }
        if(processOwner){
            transaction.process_budget_bound=true;transaction.process_id=processOwner->snapshot().process_id;
            transaction.process_revision_before=processOwner->snapshot().last_sequence;
            transaction.process_revision_after=processNext.snapshot().last_sequence;
            transaction.process_budget_before=processOwner->snapshot().budget;
            transaction.process_budget_after=processNext.snapshot().budget;
        }
        if(!raw.row_known||(raw.episode_row_bits&7)||!raw.observed||!progress.ready||!allocation.ready){
            error="Native actor quantum canonical progress unavailable immediateD9="+std::to_string(ownedD9.completed);return false;
        }
        if(!sync_progress_primary(raw,backup.synced,progress)){
            error="Native actor quantum canonical progress alias differs";return false;
        }
        raw.last_sequence=sequence;
        if(!observe_selected_progress_image(raw,progress,save,error))return false;
        mode.state.slots[0]=allocation.previous_scalar;mode.state.slots[1]=allocation.previous_bit;
        mode.state.slots[2]=allocation.current_scalar;mode.state.slots[3]=allocation.current_bit;
        NativeActorVmSnapshot committed;
        NativeReferenceResolver resolver{{&templates,&references,before.generation},{&profile,&arena,&arenaReferences,before.generation},{&globalReferences,before.generation}};resolver.scene_references={impl_->scene.snapshot().known,impl_->scene.snapshot().base,std::uint32_t(impl_->actor_source.dpsx.size()),impl_->scene_reference_owner};
        NativeLocalReferenceWorld localEncodingWorld{&impl_->actor_order_profile,&profile,&pools,&arena,&impl_->static_receipts,&births,&states};
        NativeLocalReferenceResolver localEncoding{&localEncodingWorld,&localReferences};
    resolver.local_user=&localEncoding;resolver.local_encoder=&NativeLocalReferenceResolver::encode;
    NativeActorReferenceResolver actorEncoding{&localEncodingWorld,&actorReferences,&impl_->scene.snapshot(),&impl_->actor_source};resolver.actor_user=&actorEncoding;resolver.actor_encoder=&NativeActorReferenceResolver::encode_historical;resolver.actor_field_encoder=&NativeActorReferenceResolver::encode_field;resolver.waypoint_encoder=&NativeActorReferenceResolver::encode_waypoint;resolver.waypoint_word_encoder=&NativeActorReferenceResolver::encode_waypoint_word;
        for(unsigned slot=0;slot<globals.values.size();++slot){std::uint32_t diagnostic=0;
            const auto kind=globals.value_kind[slot];
            const bool valid=kind==hp1_native::gameplay::ValueKind::Integer||
                (kind==hp1_native::gameplay::ValueKind::CanonicalSaveWordReference&&globals.value_origin[slot]==0&&native_raw_save_word(globals.values[slot]))||
                (kind==hp1_native::gameplay::ValueKind::SceneSharedWordReference&&globals.value_origin[slot]==0&&hp1_native::gameplay::is_scene_shared_address(globals.values[slot]))||
                (kind==hp1_native::gameplay::ValueKind::CounterEffectReference&&hp1_native::gameplay::encode_counter_reference(globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::SceneReference&&context.scene_references.encode(globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::ParticleTemplateReference&&NativeReferenceResolver::encode_template(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::WordArenaBufferReference&&NativeReferenceResolver::encode_word(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::WaypointReference&&NativeReferenceResolver::encode_waypoint(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::WaypointWordReference&&NativeReferenceResolver::encode_waypoint_word(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::ActorFieldWordReference&&NativeReferenceResolver::encode_actor_field(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::ActorReference&&NativeReferenceResolver::encode_actor(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::ActorLocalReference&&NativeReferenceResolver::encode_local(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic))||
                (kind==hp1_native::gameplay::ValueKind::GlobalWordReference&&NativeReferenceResolver::encode_global(&resolver,globals.values[slot],globals.value_origin[slot],diagnostic));
            if(!valid){error="Native actor quantum global reference invalid for current world";return false;}
        }
        if(!arenaService.stage_writeback()){error="Native word arena unpublished operation clock differs";return false;}
        std::uint64_t writeSequence=sequence;
        if(ownedD9.completed&&!mutationClock.next(writeSequence)){error="D9 final staged clock exhausted";return false;}
        NativeActorVmWritebackCall write{writeSequence,&resolver,&NativeReferenceResolver::encode_template_historical,&NativeReferenceResolver::encode_word,&NativeReferenceResolver::encode_global,&NativeReferenceResolver::encode_local,nullptr,nullptr,&NativeReferenceResolver::encode_actor,&NativeReferenceResolver::encode_actor_field,&NativeReferenceResolver::encode_waypoint,&NativeReferenceResolver::encode_scene,0,&NativeReferenceResolver::encode_waypoint_word};
        write.restore_user=&restoreReceipt;write.rotation_restore=&NativePoseRestoreReceipt::allow;
        for(unsigned cell=0;cell<transaction.result.stack_written.size();++cell)if(transaction.result.stack_written[cell]){
            if(cell>=20){error="Actor VM wrote beyond original20-cell storage";return false;}
            write.stack_written|=1u<<cell;
        }
        if(index<impl_->static_receipts.size()){
            if(!commit_native_actor_vm(profile,impl_->actor_source,impl_->scene.snapshot().base,impl_->static_receipts[index],ownedD9.completed?states[index]:before,after,write,pools,arena,committed,error))return false;
        }else{
            const auto birth=std::find_if(births.begin(),births.end(),[&](const auto& b){return b.runtime_id()==index;});
            if(birth==births.end()){error="Quantum runtime actor lacks dynamic owner";return false;}
            if(!commit_native_dynamic_actor_vm(profile,impl_->actor_source,*birth,ownedD9.completed?states[index]:before,after,write,pools,arena,committed,error))return false;
        }
        if(aslSuspended){
            // Source36F78 checks the SAME actor flags then returns to36F18.
            // A host slice is not an actor return: retain captured next/caller,
            // animation/message admission and E0/130 transients until real exit.
            frame.sequence=sequence;frame.next_source_pc=0x36f78;
        }else if(passSpecial){
            frame.sequence=sequence;frame.special_cursor=frame.captured_next_7b590;frame.special_cursor_known=true;
            frame.captured_next_known=false;frame.next_source_pc=frame.special_cursor?0x35e68:0x35edc;++frame.special_actors_returned;
        }else if(frameGam){
            auto& pool=NativeActorFramePrefixAccess::pools(pools);auto& region=pool.normal;
            const auto offset=std::size_t(frame.current_actor-region.base);
            if(offset>region.bytes.size()||region.bytes.size()-offset<0x132){error="Frame cleanup extent unavailable";return false;}
            for(unsigned b=0;b<4;++b){region.bytes[offset+0xe0+b]=0;region.byte_known[offset+0xe0+b]=1;}
            for(unsigned b=0;b<2;++b){region.bytes[offset+0x130+b]=0;region.byte_known[offset+0x130+b]=1;}
            frame.sequence=sequence;frame.next_source_pc=0x35e38;++frame.normal_actors_returned;
        }
        if(ownedD9.completed){
            NativeActorFramePrefixAccess::pools(pools).last_sequence=sequence;WordArenaQuantumAccess::revision(arena,sequence);
            for(auto& b:births)if(b.publication_revision()==sequence)states[b.runtime_id()].revision=sequence;
            if(cameraBinding.sequence>sequence)cameraBinding.sequence=sequence;
            if(rootBinding.sequence>sequence)rootBinding.sequence=sequence;
            if(playerBinding.sequence>sequence)playerBinding.sequence=sequence;
        }
        committed.revision=sequence;states[index]=std::move(committed);auto evidence=stage_history_append(impl_->actor_quanta,transaction);
        if(profileSample)profileSample->finish(ActorHistoryProfileSample::checks);
        // Event/trigger requests remain owned and visible; consumers must implement their effects.
        const bool builderKnown=templates.snapshot().builder_known;
        transaction.projection_updates=projectionStage.writes;transaction.projection_word_after=projectionStage.next.focal_word;
        transaction.projection_h_after=projectionStage.next.h_focal;
        out=transaction;
        // All allocations/source checks/evidence reservation finished. A stale
        // audio plan refuses BEFORE any world/actor publication. One audio
        // effect per quantum; the remaining publication consists of moves and
        // fixed-size assignments, without callbacks into another owner.
        evidence.projection_updates=transaction.projection_updates;evidence.projection_word_after=transaction.projection_word_after;evidence.projection_h_after=transaction.projection_h_after;
        if(!position9b.prepare()){error="Canonical sound request staging unavailable";return false;}
        if(audioStage.pending&&transitionAudio.ready()){error="Conflicting actor audio publications";return false;}
        if(audioStage.pending&&!impl_->audio.publish_scene_sound_commit(audioStage.plan,audioStage.commit)){error="Stale actor sound commit before world publication";return false;}
        if(audioStage.pending&&audioStage.deferred_stop){
            const auto& snapshot=impl_->audio.snapshot();NativeSceneSoundGroupPlan stopPlan;NativeSceneSoundCommit stopCommit;
            const auto stopSequence=std::max({audioStage.stop_manager==0?snapshot.first_manager.last_sequence:audioStage.stop_manager==1?snapshot.second_manager.last_sequence:snapshot.third_manager.last_sequence,
                snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
            if(!impl_->audio.plan_sound_stop(audioStage.stop_manager,stopSequence,audioStage.stop_group,audioStage.stop_channel,stopPlan,error)){error="Deferred actor sound stop plan: "+error;return false;}
            if(stopPlan.member_coordinate()&&(!impl_->audio.prepare_scene_sound_commit(stopPlan,stopCommit,error)||!impl_->audio.publish_scene_sound_commit(stopPlan,stopCommit))){
                error="Deferred actor sound stop commit: "+error;return false;
            }
            for(const auto& extra:audioStage.extra_stops){ // r607 item 198: later 0x98 stops of the same quantum, in source order
                const auto& now=impl_->audio.snapshot();NativeSceneSoundGroupPlan extraPlan;NativeSceneSoundCommit extraCommit;
                const auto extraSequence=std::max({extra.manager==0?now.first_manager.last_sequence:extra.manager==1?now.second_manager.last_sequence:now.third_manager.last_sequence,now.services.last_sequence,now.tail.last_sequence})+1;
                if(!impl_->audio.plan_sound_stop(extra.manager,extraSequence,extra.group,extra.channel,extraPlan,error)){error="Deferred actor sound extra stop plan: "+error;return false;}
                if(extraPlan.member_coordinate()&&(!impl_->audio.prepare_scene_sound_commit(extraPlan,extraCommit,error)||!impl_->audio.publish_scene_sound_commit(extraPlan,extraCommit))){
                    error="Deferred actor sound extra stop commit: "+error;return false;
                }
            }
        }
        if(audioStage.pending&&audioStage.stream_group){
            bool found=false;for(auto& v:impl_->stream_volumes)if(v.first==audioStage.stream_group){v.second=audioStage.stream_volume;found=true;}
            if(!found)impl_->stream_volumes.push_back({audioStage.stream_group,audioStage.stream_volume});
        }
        if(audioStage.pending&&audioStage.deferred_update)for(std::size_t extraAt=0;extraAt<=audioStage.extra_updates.size();++extraAt){ // r607 item 110
            if(extraAt){ // r607 item 150: queued E5 / E1 updates of the same quantum, applied in source order
                const auto e=audioStage.extra_updates[extraAt-1];audioStage.update_group=e.group;audioStage.update_channel=e.channel;
                audioStage.update_volume_word=e.volume_word;audioStage.update_manager=e.manager;audioStage.update_flags=e.flags;audioStage.update_pitch_factor=e.pitch_factor;}
            const auto& snapshot=impl_->audio.snapshot();NativeSceneSoundGroupPlan updatePlan;NativeSceneSoundCommit updateCommit;AudioSoundRequestCapture capture;
            const auto word=[&](unsigned off,std::uint32_t value,unsigned width=4){for(unsigned b=0;b<width;++b){capture.bytes[off+b]=std::uint8_t(value>>(8*b));capture.known[off+b]=1;}};
            const bool pitchUpdate=audioStage.update_flags==4; // r607 item 120: E5 command 4, else E1 command 8
            word(0,audioStage.update_flags);word(8,audioStage.update_group);word(14,std::uint16_t(audioStage.update_channel),2);
            if(pitchUpdate)word(28,audioStage.update_pitch_factor);else word(16,audioStage.update_volume_word>>12);
            const auto updateSequence=std::max({audioStage.update_manager==0?snapshot.first_manager.last_sequence:audioStage.update_manager==1?snapshot.second_manager.last_sequence:snapshot.third_manager.last_sequence,snapshot.services.last_sequence,snapshot.tail.last_sequence})+1;
            if(!impl_->audio.plan_sound_update(audioStage.update_manager,updateSequence,capture,updatePlan,error)){error="Deferred actor sound update plan: "+error;return false;}
            if(updatePlan.member_coordinate()){
                if(!impl_->audio.prepare_scene_sound_commit(updatePlan,updateCommit,error)||!impl_->audio.publish_scene_sound_commit(updatePlan,updateCommit)){error="Deferred actor sound update commit: "+error;return false;}
                if(!pitchUpdate&&audioStage.update_manager!=0){const auto volume=std::min(audioStage.update_volume_word>>12,128u); /* r607 item 149: scene-manager streams only */bool found=false;
                for(auto& v:impl_->stream_volumes)if(v.first==audioStage.update_group){v.second=volume;found=true;}
                if(!found)impl_->stream_volumes.push_back({audioStage.update_group,volume});}
            }
        }
        if(audioStage.pending&&audioStage.deferred_update)for(const auto& extra:audioStage.post_update_stops){ // r607 item 202
            const auto& now=impl_->audio.snapshot();NativeSceneSoundGroupPlan extraPlan;NativeSceneSoundCommit extraCommit;
            const auto extraSequence=std::max({extra.manager==0?now.first_manager.last_sequence:extra.manager==1?now.second_manager.last_sequence:now.third_manager.last_sequence,now.services.last_sequence,now.tail.last_sequence})+1;
            if(!impl_->audio.plan_sound_stop(extra.manager,extraSequence,extra.group,extra.channel,extraPlan,error)){error="Deferred actor sound post-update stop plan: "+error;return false;}
            if(extraPlan.member_coordinate()&&(!impl_->audio.prepare_scene_sound_commit(extraPlan,extraCommit,error)||!impl_->audio.publish_scene_sound_commit(extraPlan,extraCommit))){
                error="Deferred actor sound post-update stop commit: "+error;return false;
            }
        }
        if(mapPiecesChanged&&!sync_native_terrain_piece_models(mapPieces,impl_->floor_profile.terrain,error,false))return false;
        if(transitionAudio.ready()&&!impl_->audio.publish_scene_fade_commit(transitionAudio)){error="Stale transition audio before world publication";return false;}
        impl_->actor_reference_bank=std::move(actorReferences);impl_->local_reference_bank=std::move(localReferences);impl_->global_references=std::move(globalReferences);impl_->arena_references=std::move(arenaReferences);impl_->templates=std::move(templates);impl_->particle_boot=std::move(particlePool);impl_->template_references=std::move(references);if(builderKnown)impl_->startup_block_sequence=sequence;
        // r607: an ASL 0x42 store lands in the ONE shared script image (source), so every actor VM copy of that script sees it too.
        if(!scriptStores.empty()){
            const auto scriptIndex=before.entry.script_index;
            for(const auto& store:scriptStores)if(store.first>=impl_->actor_source.scripts.at(scriptIndex).words.size()){error="Script word store outside the script image";return false;}
            for(auto& s:states)if(s.known&&s.entry.script_index==scriptIndex&&s.script_words.size()==impl_->actor_source.scripts.at(scriptIndex).words.size())
                for(const auto& store:scriptStores)s.script_words[store.first]=store.second;
        }
        if(!position9b.prepare()||!position9b.publish(impl_->audio)){error="Canonical sound request owner changed before publication";return false;}
        impl_->actor_vm=std::move(states);impl_->dynamic_bindings=std::move(births);impl_->actor_pools=std::move(pools);impl_->actor_arena=std::move(arena);impl_->animation_contexts=std::move(animationContexts);
        impl_->player_c7_binding=playerBinding;impl_->root_b4_binding=rootBinding;impl_->camera_c6_binding=cameraBinding;
        if(bookService.applied){impl_->book=std::move(book);impl_->heap=std::move(bookHeap);}
        if(frameGam){frame.raw_789b4=slopeCache.owner;impl_->frame_prefix=frame;}
        else if(impl_->frame_prefix.known){impl_->frame_prefix.raw_789b4=slopeCache.owner;}
        impl_->contact_slope=slopeCache;
        impl_->actor_globals=globals;impl_->gameplay_progress=progress;impl_->gameplay_allocation=allocation;
        if(sharedService.wrote)SceneSharedStoreAccess::state(shared).last_sequence=sequence;
        if(mapPiecesChanged){
            // r607 item 114: 0x10F / 0x10E swaps reach the collision (floor C0, walls 1B6, contact slope) the original reads from map+0x4C
            // (checked before publication, see the pre-commit guard).
            std::string syncError;sync_native_terrain_piece_models(mapPieces,impl_->floor_profile.terrain,syncError);
            impl_->map_pieces=std::move(mapPieces);
        }
        if(!scriptStores.empty()){
            auto& scriptWords=impl_->actor_source.scripts.at(before.entry.script_index).words;
            for(const auto& store:scriptStores){if(store.first>=scriptWords.size()){error="Script word store outside the script image";return false;}scriptWords[store.first]=store.second;}
            auto& wordKinds=impl_->actor_source.scripts.at(before.entry.script_index).word_kinds; // r607 item 135
            for(const auto& k:scriptKinds){if(k.second.first)wordKinds[k.first]=k.second;else wordKinds.erase(k.first);}
        }
        impl_->resource_program=std::move(resourceProgram);impl_->scene_shared=shared;impl_->progress=raw;impl_->typed_save=save;impl_->progression=mode;impl_->actor_quanta.push_back(std::move(evidence));impl_->particle_emits=std::move(particleEmits);impl_->front_end_sounds=std::move(frontEndSounds);if(textureRemap.staged)impl_->frame_resources=std::move(*textureRemap.staged);impl_->dialogue_window=std::move(dialogueNext);impl_->narration_window=std::move(narrationNext);impl_->known_7c6a8=miscKnown;impl_->word_7c6a8=miscWord;impl_->known_7b580=miscKnown85;impl_->word_7b580=miscWord85;impl_->known_7b52c=miscKnown122;impl_->words_7b52c=miscWords122;impl_->waypoint_patch=std::move(waypointPatch);if(processOwner)*processOwner=processNext;
        impl_->text_speech.requests=speechRequests;
        if(transitionApplied||fadeRequested){impl_->transition_globals=transitionGlobals;if(transitionApplied)impl_->transition_request=transitionReceipt;}
        if(livesStep.game_over){impl_->transition_globals.mode_78adc=2;impl_->transition_globals.known_78adc=true;} // item 103: 0xBE at 0x560 == 0
        if(saveMenuOpened){impl_->transition_globals=transitionGlobals;impl_->save_menu=saveMenuNext;impl_->save_menu_active=true;std::cout<<"SAVE_SCREEN opened actor="<<index<<" e8c="<<saveMenuNext.gp_e8c<<'\n';}
        if(sourceView&&projectionStage.writes){sourceView->projection=projectionStage.next;sourceView->sequence=sequence;}
        static_assert(std::is_nothrow_move_assignable_v<NativeWorldLabelState>,"Label publication must not throw");
        if(sourceView&&labelStage.changed){sourceView->labels=std::move(labelStage.next);sourceView->sequence=sequence;}
        if(profileSample)profileSample->finish(ActorHistoryProfileSample::publish);
        if(floorService.slope_reads){
            const auto& proof=floorService.slope_receipt;
            std::cout<<"CONTACT_SLOPE actor="<<index<<" slot="<<before.slot<<" reads="<<floorService.slope_reads<<" refreshes="<<floorService.slope_refreshes<<" selector="<<proof.selector<<" domain="<<proof.domain<<" owner="<<slopeCache.owner<<" values=";
            for(unsigned i=0;i<6;++i){if(i){std::cout<<',';}std::cout<<slopeCache.values.words[i];}std::cout<<" committed=1\n";
        }
        if(actorReferenceService.e0_field_reads)std::cout<<"ACTOR_E0_FIELD22 reads="<<actorReferenceService.e0_field_reads<<" record="<<index<<" selector=28 target="<<actorReferenceService.last_e0_target<<" value="<<actorReferenceService.last_e0_value<<" committed=1\n";
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
const std::vector<NativeParticleEmitRequest>* NativeColdSceneContext::particle_emit_requests()const noexcept{return impl_?&impl_->particle_emits:nullptr;}
std::size_t NativeColdSceneContext::drain_particle_emit_requests(std::vector<NativeParticleEmitRequest>& out){
    if(!impl_)return 0;
    const auto count=impl_->particle_emits.size();
    out.insert(out.end(),std::make_move_iterator(impl_->particle_emits.begin()),std::make_move_iterator(impl_->particle_emits.end()));
    impl_->particle_emits.clear();return count;
}
const std::vector<NativeFrontEndSoundRequest>* NativeColdSceneContext::front_end_sound_requests()const noexcept{return impl_?&impl_->front_end_sounds:nullptr;}
const NativeTextWindow* NativeColdSceneContext::dialogue_window()const noexcept{return impl_?&impl_->dialogue_window:nullptr;}
const NativeTextWindow* NativeColdSceneContext::narration_window()const noexcept{return impl_?&impl_->narration_window:nullptr;}
std::uint32_t NativeColdSceneContext::letterbox_789b0()const noexcept{return impl_?impl_->letterbox:0;}
const WordArenaReferenceBank* NativeColdSceneContext::word_arena_references()const noexcept{
    return impl_&&impl_->actor_return.returned?&impl_->arena_references:nullptr;
}
const LevelSetupSharedWords* NativeColdSceneContext::scene_shared_words()const noexcept{
    return impl_&&impl_->actor_return.returned?&impl_->scene_shared.snapshot():nullptr;
}
const CrtSaveDataSnapshot* NativeColdSceneContext::crt_save_data()const noexcept{
    return impl_&&impl_->crt_data.snapshot().known?&impl_->crt_data.snapshot():nullptr;
}
bool NativeColdSceneContext::load_new_game_from_crt(const std::filesystem::path& gam,
    const std::filesystem::path& archive,const NativeColdSceneInputs& caller,const CrtSaveDataCall& clear,
    const SelectedSaveStartupCall& reset,RendererD3D11& renderer,std::string& error){
    error.clear();
    if(impl_||clear.generation!=caller.heap.generation||reset.sequence<=clear.sequence){
        error="CRT NewGame requires unused scene/current generation/reset ordering";return false;
    }
    CrtSaveDataProfile profile;OwnedCrtSaveData data;
    if(!prepare_crt_save_data(gam,profile,error)||!initialize_crt_save_data(profile,clear,data,error))return false;
    auto input=caller;input.progress=data.snapshot().progress;
    NativeSceneTransitionProfile transitionProfile;NativeSceneTransitionGlobals transitionGlobals;NativeSceneFadeProfile fadeProfile;
    if(!prepare_native_scene_fade(gam,fadeProfile,error))return false;
    if(!prepare_native_scene_transition(gam,transitionProfile,error)||!initialize_native_scene_transition_globals(transitionProfile,data.snapshot(),reset.sequence,transitionGlobals,error))return false;
    if(!load_new_game(gam,archive,input,data.snapshot().slots,reset,renderer,error))return false;
    impl_->transition_profile=transitionProfile;impl_->transition_globals=transitionGlobals;impl_->transition_fade_profile=fadeProfile;
    // Immutable historical producer snapshot, not a second live save authority.
    impl_->crt_data=std::move(data);return true;
}
bool NativeColdSceneContext::begin_front_loading_caller(NativeFrontEnd& front,RendererD3D11& renderer,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->finished.snapshot().returned){error="Front loading caller needs actual retained old scene";return false;}
    return renderer.prepare_source_mode3_loading_caller(impl_->source_gam,front,error)&&
           publish_source_loading_backdrop(front,renderer,error)&&
           renderer.finish_source_loading_caller_prefix(impl_->source_gam,front.loading_caller,error);
}
bool NativeColdSceneContext::publish_source_loading_backdrop(const NativeFrontEnd& front,RendererD3D11& renderer,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->finished.snapshot().returned||!impl_->heap.snapshot().known){error="Loading11700 needs actual retained scene/heap before replacement";return false;}
    NativeLoadingBackdropPlan plan;if(!renderer.plan_source_loading_backdrop(impl_->source_gam,front,impl_->finished.snapshot(),plan,error))return false;
    return publish_loading_backdrop_plan(plan,renderer,error);
}
bool NativeColdSceneContext::publish_loading_backdrop_plan(const NativeLoadingBackdropPlan& plan,RendererD3D11& renderer,std::string& error){
    if(!impl_||impl_->native_retired||(!impl_->finished.snapshot().returned&&!impl_->common_prepared)||!impl_->heap.snapshot().known){error="Loading11700 needs actual retained scene or prepared common heap";return false;}
    const std::filesystem::path filename=plan.filename;
    if(filename.empty()||filename.filename()!=filename||filename.extension()!=L".IMG"){error="Loading26120 selected no bounded original IMG basename";return false;}
    try{
        FrontEndHeapProfile profile;if(!prepare_front_end_heap(impl_->source_gam,profile,error))return false;
        auto heap=impl_->heap;const auto sequence=impl_->sequence();if(!sequence||sequence==UINT64_MAX){error="Loading11700 heap sequence exhausted";return false;}
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;call.argument=0x3c000;call.generation=heap.snapshot().generation;call.sequence=sequence;FrontEndHeapResult allocation;
        if(!execute_front_end_heap(profile,call,heap,allocation,error))return false;
        if(allocation.value<heap.snapshot().lower||std::uint64_t(allocation.value)+0x3c000>0x200000){error="Loading11700 scratch outside owned native RAM";return false;}
        std::ifstream file(impl_->source_wad.parent_path()/filename,std::ios::binary);if(!file){error="Loading IMG unavailable: "+plan.filename;return false;}
        std::vector<std::uint8_t> bytes(0x3c000);file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        if(file.gcount()!=std::streamsize(bytes.size())){error="Loading11700 exact512x240 read failed";return false;}
        call.source_address=0x1082c;call.argument=allocation.value;call.sequence=sequence+1;FrontEndHeapResult rewind;
        if(!execute_front_end_heap(profile,call,heap,rewind,error)||heap.snapshot().frontier!=allocation.value){if(error.empty())error="Loading11700 scratch rewind differs";return false;}
        if(!renderer.publish_source_loading_backdrop(plan,bytes,error))return false;
        impl_->heap=std::move(heap);
        std::printf("SOURCE_LOADING11700 scratch=%u heap_rewound=%u sequence=%llu read_bytes=245760 original_tail_unread=16384\n",allocation.value,impl_->heap.snapshot().frontier,static_cast<unsigned long long>(sequence+1));error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeColdSceneContext::load_front_end_game(const std::filesystem::path& gam,const std::filesystem::path& archive,
    const NativeColdSceneInputs& caller,const NativeFrontEnd& front,RendererD3D11& renderer,std::string& error){
    error.clear();
    // Mode 3 = the game after the front end finished; mode 6 = the front end's own background scene (26864 -> 264F4 while open).
    const auto mode=caller.language.mode;
    if(impl_||!caller.language.mode_known||(mode==3?front.next_mode!=3:(mode!=6||front.next_mode!=0))||!front.crt.snapshot().known||
       front.crt.snapshot().generation!=caller.heap.generation||!caller.finish.mode_known||caller.finish.mode!=mode){
        error="Front-end scene load requires an unused scene, a mode3 caller after the front end or a mode6 caller while it is open";return false;}
    const auto& progress=mode==6?front.scene_image:front.progress;
    for(unsigned at=1;at<=5;++at)if(!progress.primary_known[at]){error="Front-end scene tuple unknown";return false;}
    NativeSceneFadeProfile fadeProfile;if(!prepare_native_scene_fade(gam,fadeProfile,error))return false;
    auto qualified=caller;qualified.progress=progress;
    qualified.finish.arguments={progress.primary[1],progress.primary[2],
        std::uint32_t(progress.primary[4])|(std::uint32_t(progress.primary[5])<<8),progress.primary[3]};
    qualified.finish.arguments_known=true;qualified.texture.mode_known=true;qualified.texture.mode=mode;
    SceneLoaderEntryProfile entryProfile;SceneLoaderEntryResult entry;
    if(!prepare_scene_loader_entry(gam,entryProfile,error)||
       !execute_scene_loader_entry(entryProfile,qualified.finish.arguments,entry,error))return false;
    qualified.texture.special_scene_known=true;qualified.texture.special_scene=entry.special_scene;
    const bool sourceCaller=mode==3&&renderer.source_loading_process().native_loading_callbacks_enabled;
    if(sourceCaller){
        const auto receipt=renderer.source_loading_caller();
        if(!receipt.prefix_returned||receipt.completed||front.loading_caller.serial!=receipt.serial||
           receipt.device!=renderer.source_loading_process().device||receipt.archive_before!=renderer.source_loading_process().archives||
           receipt.prelude.target!=qualified.finish.arguments||receipt.prelude.progression.state.slots!=front.mode_state.slots){
            error="Front17754 requires actual same-target returned mode3 loading caller prefix";return false;
        }
    }
    if(!load_impl(gam,archive,archive/entry.filename,qualified,true,renderer,error,false,nullptr,true))return false;
    if(sourceCaller)impl_->loading_caller=renderer.source_loading_caller();
    impl_->save_slots=front.slots;
    impl_->transition_profile=front.transition_profile;impl_->transition_globals=front.globals;impl_->transition_fade_profile=fadeProfile;
    impl_->crt_data=front.crt;
    //26658 clears the mode before actor construction. The actual incoming
    //2A2C8(2),saved projection and audio target now execute after HUD/light
    //entry in finish_initial_source_entry, before particle/packet allocation.
    if(mode==3){impl_->transition_globals.mode_78adc=0;impl_->transition_globals.known_78adc=true;}
    return true;
}
bool NativeColdSceneContext::game_over_requested()const noexcept{
    return impl_&&impl_->transition_globals.known_78adc&&impl_->transition_globals.mode_78adc==2;
}
bool NativeColdSceneContext::prepare_game_over_continue(const SelectedProgressImage& restored,NativeFrontEnd& out,std::string& error)const{
    if(!impl_||!impl_->crt_data.snapshot().known||!impl_->transition_globals.generation){error="Game over continue needs a loaded scene";return false;}
    for(unsigned at=1;at<=5;++at)if(!restored.primary_known[at]){error="Game over continue: restored scene tuple unknown";return false;}
    NativeFrontEnd next;
    next.crt=impl_->crt_data;next.progress=restored;next.slots=impl_->save_slots;
    next.transition_profile=impl_->transition_profile;next.globals=impl_->transition_globals;
    next.globals.mode_78adc=0;next.globals.known_78adc=true;
    next.loaded=true;next.next_mode=3;next.screen=6;
    out=std::move(next);error.clear();return true;
}
const SceneLoaderEntryResult* NativeColdSceneContext::entry()const noexcept{return impl_?&impl_->entry:nullptr;}
const SelectedSaveSlots* NativeColdSceneContext::save_slots()const noexcept{return impl_&&impl_->startup_reset.returned?&impl_->save_slots:nullptr;}
const SelectedSaveStartupResult* NativeColdSceneContext::startup_reset()const noexcept{return impl_&&impl_->startup_reset.returned?&impl_->startup_reset:nullptr;}
const TropLoadSnapshot* NativeColdSceneContext::trop()const noexcept{return impl_?&impl_->trop.snapshot():nullptr;}
const DpsxTailPoolSnapshot* NativeColdSceneContext::scene_tail_pool()const noexcept{return impl_?&impl_->pool.snapshot():nullptr;}
const ScenePostloopSnapshot* NativeColdSceneContext::cells()const noexcept{return impl_?&impl_->cells.snapshot():nullptr;}
const SceneFinishSnapshot* NativeColdSceneContext::finished()const noexcept{return impl_?&impl_->finished.snapshot():nullptr;}
std::uint32_t NativeColdSceneContext::scene_reference_owner()const noexcept{return impl_?impl_->scene_reference_owner:0;}
const DpsxLoadPrefixSnapshot* NativeColdSceneContext::scene()const noexcept{return impl_?&impl_->scene.snapshot():nullptr;}
bool NativeColdSceneContext::prepare_graphics_colour(RendererD3D11& renderer,NativeGraphicsSceneColourPublication& out,std::string& error)const{
    if(!impl_||impl_->native_retired||impl_->graphics_colour_consumed){error="Graphics colour publication requires an unconsumed current completed scene owner";return false;}
    if(!prepare_source_scene_colour_if_initialized(renderer,impl_->scene,out,error))return false;
    if(out.packet_sources_required_){
        const auto& arenas=impl_->packet_arenas;const auto& storage=impl_->packet_storage.snapshot();
        if(!arenas.heap_generation||!storage.allocated||storage.heap_generation!=arenas.heap_generation||storage.allocation_sequence!=arenas.last_sequence||
           storage.buffers[0].base!=arenas.bases[0]||storage.buffers[1].base!=arenas.bases[1]){
            out.renderer_=nullptr;error="Current process packet bases require same actual accepted scene allocation/storage";return false;}
        out.packet_bases_=arenas.bases;out.scene_owner_=impl_->scene_reference_owner;out.heap_generation_=arenas.heap_generation;out.allocation_sequence_=arenas.last_sequence;out.packet_sources_ready_=true;
    }
    if(out.renderer_){out.consumer_=impl_.get();out.accept_=[](void* p)noexcept{static_cast<Impl*>(p)->graphics_colour_consumed=true;};}
    return true;
}
const std::vector<std::pair<std::uint32_t,std::int32_t>>* NativeColdSceneContext::scene_light_log()const noexcept{return impl_?&impl_->scene_light_log:nullptr;}
const std::vector<std::uint32_t>* NativeColdSceneContext::map_piece_models()const noexcept{return impl_&&impl_->map_piece_data.ready?&impl_->map_pieces.models:nullptr;} // r607 item 184
const std::vector<std::uint32_t>* NativeColdSceneContext::map_piece_table()const noexcept{return impl_&&impl_->map_piece_data.ready?&impl_->map_pieces.table_origin:nullptr;}
const FrontEndHeapSnapshot* NativeColdSceneContext::heap()const noexcept{return impl_?&impl_->heap.snapshot():nullptr;}
const SelectedWadStreamSnapshot* NativeColdSceneContext::stream()const noexcept{return impl_?&impl_->stream.snapshot():nullptr;}
bool NativeColdSceneContext::boot_particle_registry(const NativeParticleBootEntryCall& entry,std::string& error){
    error.clear();
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||!entry.observed||entry.source_address!=0x4dab4||
       !entry.generation||entry.generation!=impl_->actor_pools.snapshot().generation||
       !entry.sequence||entry.sequence<impl_->sequence()||!impl_->actor_quanta.empty()||
       impl_->particle_boot.snapshot().generation||impl_->templates.snapshot().pool_known){
        error="Particle registry boot requires fresh returned world/current qualified4DAB4 entry";return false;
    }
    const auto& scene=impl_->scene.snapshot();const auto& currentHeap=impl_->heap.snapshot();
    if(!scene.known||!currentHeap.known||currentHeap.execution_stopped||
       scene.heap_generation!=currentHeap.generation||!same_native_scene_image(scene.original_bytes,impl_->actor_source.dpsx)||
       scene.particle_count!=impl_->actor_source.max_particles||scene.particle_count>entry.host_record_limit){
        error="Particle registry boot owned scene/count/heap mismatch or host capacity";return false;
    }
    bool publication=false;
    for(const auto& write:scene.writes)if(write.coordinate==0x79188&&write.width==4){
        publication=write.pc==0x187cc&&write.value==scene.particle_count;
    }
    if(!publication){error="Particle registry boot current187CC publication unavailable";return false;}
    try{
        auto heap=impl_->heap;auto boot=impl_->particle_boot;auto templates=impl_->templates;
        ParticleBootCall call;call.observed=entry.observed;call.source_address=entry.source_address;call.sequence=entry.sequence;
        call.count_publication_observed=publication;call.count_publication_address=0x187cc;call.published_count=scene.particle_count;
        call.heap_observed=true;call.heap_generation=currentHeap.generation;call.heap_frontier=currentHeap.frontier;call.host_record_limit=entry.host_record_limit;
        ParticleBootResult result;if(!apply_particle_boot(impl_->particle_boot_profile,impl_->actor_source,call,{},boot,templates,result,error))return false;
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107d4;allocation.argument=result.allocated_bytes;
        allocation.generation=currentHeap.generation;allocation.sequence=entry.sequence;
        FrontEndHeapResult allocated;if(!execute_front_end_heap(impl_->particle_heap_profile,allocation,heap,allocated,error))return false;
        if(allocated.division_break||allocated.value!=currentHeap.frontier||allocated.advance!=result.allocated_bytes||
           heap.snapshot().frontier!=boot.snapshot().heap_frontier){error="Particle registry boot allocation differs from same heap leaf";return false;}
        impl_->heap=std::move(heap);impl_->particle_boot=std::move(boot);impl_->templates=std::move(templates);impl_->counter_effect_frame={};return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
const TpsxImage* NativeColdSceneContext::source_texture_image()const noexcept{return impl_&&impl_->texture.snapshot().known&&impl_->texture.snapshot().gpu_image.snapshot().resident?&impl_->texture.snapshot().image:nullptr;}
const NativeCpuFrameReceipt* NativeColdSceneContext::source_cpu_frame()const noexcept{return impl_&&impl_->cpu_frame.begun?&impl_->cpu_frame:nullptr;}
const NativeMainRoomFrameReceipt* NativeColdSceneContext::source_room_bank_frame()const noexcept{return impl_&&impl_->room_frame.known?&impl_->room_frame:nullptr;}
#ifdef HP1_FRAMEBUFFER_FEEDBACK_FIXTURE
// Research-only effect input through the existing authenticated source scalar
// producer. No story/progress,actor,clock,render knowledge or GPU state writes.
bool native_feedback_research_request(NativeColdSceneContext& world,std::uint32_t value,std::string& error){
    if(!world.impl_||!world.impl_->cpu_frame.published||world.impl_->native_retired||!world.impl_->actor_return.returned){error="Feedback research input requires actual completed source scene";return false;}
    SceneSharedStoreProfile profile;if(!prepare_scene_shared_store(world.impl_->source_gam,profile,error))return false;
    const auto& current=world.impl_->scene_shared.snapshot();
    if(current.last_sequence==UINT64_MAX){error="Feedback research source order exhausted";return false;}
    return execute_scene_shared_ba88_store(profile,{current.generation,current.last_sequence+1,value},world.impl_->scene_shared,error);
}
#endif
const SceneResourceProgramSnapshot* NativeColdSceneContext::source_resource_draw_preimage()const noexcept{return impl_&&impl_->cpu_frame.begun?(impl_->cpu_resource_before.completed?&impl_->cpu_resource_before:nullptr):source_resource_program();}
const NativeSceneFadeReceipt* NativeColdSceneContext::source_black_fade_frame()const noexcept{return impl_&&impl_->cpu_frame.black_fade_stepped?&impl_->black_fade_frame:nullptr;}
bool NativeColdSceneContext::begin_source_cpu_frame(RendererD3D11& renderer,std::uint64_t ordinal,const SourceActorFrameClock& clock,std::string& error,OwnedProcessFrameBudget* process,std::uint32_t control,bool screen_effects,NativePausedMenuFrame* menu,const ProcessBudgetFrameCall* sample,const NativeBlackFadePrefixCall* fadeCall,const NativeCarriedFrameBudget* carried,const NativeMainPadPrefixCall* pad){
    NativeGraphicsFrameScene scene;if(!ordinal||!snapshot_source_frame_scene(scene,error))return false;
    if(!clock.owner||(impl_->frame_prefix.known&&clock.owner!=impl_->frame_prefix.process_id)){error="Source letterbox frame clock owner differs";return false;}
    if(impl_->cpu_frame.begun&&ordinal<=impl_->cpu_frame.ordinal){error="Source CPU frame ordinal is stale/repeated";return false;}
    if(impl_->save_draw.ready&&!impl_->save_draw.drawn){error="Next CPU frame blocked by unpublished save-menu draw receipt";return false;}
    if(sample&&(!screen_effects||!process||!sample->order.observed||sample->order.source_pc!=0x53fec||
        !sample->sample_known||!sample->control_known||sample->control_word_77610!=control||
        sample->order.process_id!=process->snapshot().process_id||sample->order.sequence!=process->snapshot().last_sequence||
        sample->current_sample!=process->snapshot().previous_sample||process->snapshot().step_open||process->snapshot().loop_open)){
        error="CPU prefix budget sample is not the actual current closed process boundary";return false;
    }
    if(carried&&(!carried->known_||sample||!screen_effects||!process||
        carried->process_!=process->snapshot().process_id||carried->entry_!=process->snapshot().main_loop_entry_sequence||
        carried->sequence_>process->snapshot().last_sequence||
        (carried->source_pc_!=0x101b0&&carried->source_pc_!=0x53fec)||
        carried->budget_!=process->snapshot().budget||carried->previous_!=process->snapshot().previous_sample||
        carried->backlog_!=process->snapshot().backlog||process->snapshot().step_open||process->snapshot().loop_open)){
        error="CPU mode requires current SAME-process carried101B0/53F58 budget";return false;
    }
    try{auto storage=impl_->packet_storage;storage.state_.auxiliary.clear();auto resource=impl_->resource_program.snapshot();NativeGraphicsPacketFrame prefix;
        // Prepare the clear privately. Commit the original27274/30394 letterbox
        // prefix before any map/model/particle packets, on the SAME OT/backing.
        if(!prepare_source_packet_frame_from_scene(renderer,impl_->source_gam,scene,storage,impl_->texture.snapshot().gpu_image,impl_->frame_resources.descriptors,prefix,error))return false;
        //10718/140F0 clear is prepared above.10720/131CC precedes the
        //10728 black callback,10730 room operation and the mode's HUD.
        //The caller retains an earned poll when a later CPU phase refuses.
        if(pad){if(!screen_effects||!pad->context||!pad->poll){error="Main pad prefix lacks its actual caller";return false;}
            if(!pad->poll(pad->context,error))return false;}
        auto begin=prefix.begin_;NativeCpuFrameReceipt receipt;receipt.begun=true;receipt.ordinal=ordinal;receipt.index=begin.after.index;receipt.scene_owner=scene.owner;
        auto fadeGlobals=impl_->transition_globals;NativeSceneFadeReceipt fadeReceipt;
        if(screen_effects){
            if(!fadeCall||!fadeGlobals.callback_known){error="GPU10710 black slot needs explicit current callback/projection caller";return false;}
            receipt.black_fade_checked=true;receipt.black_fade_callback=fadeGlobals.callback_789cc;
            if(fadeGlobals.callback_789cc){
                if(fadeGlobals.callback_789cc!=0x2a230&&fadeGlobals.callback_789cc!=0x2879c&&fadeGlobals.callback_789cc!=0x2a0c0&&fadeGlobals.callback_789cc!=0x2a128){error="GPU10710 presentation callback packets not recovered: "+std::to_string(fadeGlobals.callback_789cc);return false;}
                const auto sequence=std::max(impl_->sequence(),sample?sample->order.sequence+1:std::uint64_t(0));
                auto* view=fadeCall->view;
                if((view&&(!view->known||!view->projection.known||view->process_id!=clock.owner||view->sequence>sequence))||(!fadeCall->native_projection_policy&&!view)){
                    error="GPU10710 saved projection needs current borrowed SAME-process view";return false;}
                NativeSceneTransitionGlobals next;
                if(fadeGlobals.callback_789cc==0x2a230||fadeGlobals.callback_789cc==0x2a128){NativeSceneEntryFadeProfile profile;
                    if(!prepare_native_scene_entry_fade(impl_->source_gam,profile,error)||!step_native_scene_entry_fade(profile,impl_->progress.generation,sequence,fadeGlobals,true,fadeCall->native_projection_policy,next,fadeReceipt,error))return false;
                }else if(!step_native_scene_fade(impl_->transition_fade_profile,impl_->progress.generation,sequence,fadeGlobals,true,fadeCall->native_projection_policy,next,fadeReceipt,error))return false;
                const auto index=begin.after.index;auto& buffer=storage.state_.buffers[index];NativeBlackFadeDrawInput input;
                input.phase_known=input.frame_known=true;input.phase=fadeReceipt.draw_phase;input.index=index;input.table=begin.after.current_table;
                input.cursor=begin.after.packet_cursors[index];input.head=begin.after.tables[index].words[0];input.packet.coordinate=buffer.base;input.packet.bytes=buffer.bytes;input.packet.known=buffer.known;
                NativeBlackFadeDrawPlan draw;
                if(fadeGlobals.callback_789cc==0x2a0c0||fadeGlobals.callback_789cc==0x2a128){
                    NativeDoorIrisDrawProfile profile;NativeDoorIrisDrawInput iris;static_cast<NativeBlackFadeDrawInput&>(iris)=input;
                    iris.count_known=fadeGlobals.known_1e64;iris.count=fadeGlobals.word_1e64;
                    if(!prepare_native_door_iris_draw(impl_->source_gam,profile,error)||!plan_native_door_iris_draw(profile,iris,draw,error))return false;
                }else{
                    NativeBlackFadeDrawProfile profile;if(!prepare_native_black_fade_draw(impl_->source_gam,profile,error)||!plan_native_black_fade_draw(profile,input,draw,error))return false;
                }
                if(draw.packets){
                    if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-draw.packets){error="GPU10710 black fade backing metadata exhausted";return false;}
                    buffer.bytes=std::move(draw.packet.bytes);buffer.known=std::move(draw.packet.known);++storage.state_.revision;storage.state_.emitted_packets+=draw.packets;
                    begin.after.packet_cursors[index]=draw.cursor;begin.after.tables[index].words[0]=draw.head;
                }
                fadeGlobals=next;receipt.black_fade_stepped=true;receipt.black_fade_packets=draw.packets;receipt.black_fade_sequence=sequence;
            }
        }
        // Original10730 follows the10710 presentation prefix and precedes
        //10744/77A64 and the mode. Borrow PRE-visibility7C6EC. A later CPU
        //packet/HUD refusal must not replay a committed file/queue operation.
        if(screen_effects&&native_source_audio_enabled()){
            const auto* view=fadeCall?fadeCall->view:nullptr;
            if(!view||!view->known||view->process_id!=clock.owner){error="Main10730 needs same retained pre-visibility source view";return false;}
            const auto& previous=impl_->room_frame;
            if(previous.known&&previous.ordinal==ordinal){
                const auto* current=impl_->audio.source_room_bank();
                if(previous.process_id!=clock.owner||previous.scene_owner!=scene.owner||previous.index!=view->word_7c6ec||
                   previous.view_sequence!=view->sequence||!current||current->sequence!=previous.source_sequence||current->steps!=previous.audio_steps){
                    error="Main10730 retry lost its committed room result or pre-visibility owner";return false;
                }
            }else{
                if(previous.known&&(!impl_->cpu_frame.begun||impl_->cpu_frame.ordinal!=previous.ordinal)){
                    error="Main10730 pending CPU ordinal must finish before the next room frame";return false;
                }
                if(previous.known&&(ordinal<previous.ordinal||previous.frames==UINT64_MAX||
                   previous.opens>UINT64_MAX-65536||previous.reads>UINT64_MAX-65536||
                   previous.sample_enqueues>UINT64_MAX-65536||previous.closes>UINT64_MAX-65536)){
                    error="Main10730 frame ordinal/counter exhausted";return false;
                }
                // All bookkeeping is prepared before the real audio commit.
                auto next=previous;NativeAudioRoomBankRuntimeReceipt room;
                if(!advance_source_room_bank(*view,room,error))return false;
                next.known=true;next.process_id=clock.owner;next.ordinal=ordinal;next.scene_owner=scene.owner;
                next.view_sequence=view->sequence;next.index=room.index;next.source_sequence=room.sequence;next.audio_steps=room.steps;
                next.mask_before=room.mask_before;next.mask_after=room.mask_after;next.samples=room.samples;
                ++next.frames;next.opens+=room.opens;next.reads+=room.reads;next.sample_enqueues+=room.sample_enqueues;next.closes+=room.closes;
                impl_->room_frame=next;
                if(room.opens||room.reads||room.sample_enqueues||room.closes||room.mask_before!=room.mask_after)
                    std::printf("SOURCE_MAIN_ROOM_BANK cpu=%llu index=%u mask_before=%u mask_after=%u samples=%u opens=%u reads=%u copies=%u closes=%u before_mode_visibility=1\n",
                        static_cast<unsigned long long>(ordinal),room.index,room.mask_before,room.mask_after,room.samples,room.opens,room.reads,room.sample_enqueues,room.closes);
            }
        }
        auto menuPulse=impl_->menu_pulse;
        if(sample){receipt.budget_sample_known=true;receipt.budget_source_pc=0x53fec;receipt.budget_control_known=true;receipt.budget_sample_sequence=sample->order.sequence;receipt.budget_sample_value=sample->current_sample;receipt.budget_sample_control=control;}
        if(carried){receipt.budget_sample_known=receipt.budget_carried=true;receipt.budget_source_pc=carried->source_pc_;
            receipt.budget_sample_sequence=carried->sequence_;receipt.budget_sample_value=carried->previous_;
            receipt.budget_sample_control=carried->control_;receipt.budget_control_known=carried->control_known_;receipt.budget_entering=carried->budget_;}

        if(screen_effects){if(!impl_->menu_text_profile.ready()&&!prepare_native_menu_text(impl_->source_gam,impl_->menu_text_profile,error))return false;if(!arm_native_menu_pulse(impl_->menu_text_profile,menuPulse,error))return false;}
        if(impl_->finished.snapshot().returned&&(impl_->finished.snapshot().mode==3||impl_->finished.snapshot().mode==4)){
            if(!impl_->letterbox_profile.ready()&&!prepare_native_letterbox(impl_->source_gam,impl_->letterbox_profile,error))return false;
            const unsigned index=begin.after.index;auto& buffer=storage.state_.buffers[index];NativeLetterboxInput input;
            input.current=impl_->letterbox;input.update_clock=clock.value;input.active=impl_->actor_globals.script_frame_counter!=0||impl_->dialogue_window.active!=0;
            input.book_chapter_known=impl_->book.initialized&&story_read(impl_->book,0x10,4,input.book_chapter);
            input.index=index;input.table_coordinate=begin.after.current_table;input.head1=begin.after.tables[index].words[1];input.cursor=begin.after.packet_cursors[index];input.buffer_base=buffer.base;input.buffer_bytes=unsigned(buffer.bytes.size());input.frame_known=begin.native_clear_complete;
            NativeLetterboxPlan plan;if(!plan_native_letterbox(impl_->letterbox_profile,input,plan,error))return false;
            for(const auto& w:plan.writes)if(w.address>=buffer.base&&std::uint64_t(w.address)+w.width<=std::uint64_t(buffer.base)+buffer.bytes.size())for(unsigned j=0;j<w.width;++j){buffer.bytes[w.address-buffer.base+j]=std::uint8_t(w.value>>(8*j));buffer.known[w.address-buffer.base+j]=1;}
            if(plan.packets){if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-plan.packets){error="Letterbox backing metadata exhausted";return false;}++storage.state_.revision;storage.state_.emitted_packets+=plan.packets;begin.after.packet_cursors[index]=plan.cursor;begin.after.tables[index].words[1]=plan.head1;}
            receipt.letterbox_stepped=true;receipt.letterbox=plan.current;receipt.letterbox_packets=plan.packets;
        }
        NativeHudProcessPlan hud;bool haveHud=false;auto fontOwner=impl_->font;
        auto typedOwner=impl_->typed_save;auto typed=impl_->gameplay_progress;auto allocation=impl_->gameplay_allocation;auto progression=impl_->progression;
        std::vector<std::uint32_t> hudGlyphs;
        auto frameProgress=impl_->progress;
        if((sample||carried)&&impl_->finished.snapshot().returned&&impl_->finished.snapshot().mode==3){
            receipt.play_time_owned=true;
            if(!control){std::uint32_t played=0;bool known=true;for(unsigned j=0;j<4;++j){known&=frameProgress.primary_known[0x56c+j];played|=std::uint32_t(frameProgress.primary[0x56c+j])<<(8*j);}
                if(known){++played;for(unsigned j=0;j<4;++j)frameProgress.primary[0x56c+j]=std::uint8_t(played>>(8*j));frameProgress.last_sequence=impl_->sequence();receipt.play_time_stepped=true;
                    if(!observe_selected_progress_image(frameProgress,typed,typedOwner,error))return false;
                }else receipt.play_time_unknown=true;
            }
        }
        if(process){
            if(!impl_->hud_admission_qualified){if(!qualify_native_hud_admission(impl_->source_gam,error))return false;impl_->hud_admission_qualified=true;}
            if(!native_hud_admission(impl_->finished.snapshot().mode,impl_->finished.snapshot().returned,control,true,story_book(),haveHud,error))return false;
            receipt.hud_checked=true;receipt.hud_admitted=haveHud;receipt.hud_control=control;
            if(process->snapshot().process_id!=clock.owner){error="HUD CPU frame process/clock owner differs";return false;}
            if(haveHud){
                if(!impl_->hud_state.initialized){error="HUD CPU frame actual process boot unavailable";return false;}
                if(!impl_->hud_frame_profile.ready()&&!prepare_native_hud_frame(impl_->source_gam,impl_->hud_frame_profile,error))return false;
                // Binding must see the just-staged30498 bytes and cursor.
                prefix.storage_=storage;prefix.begin_=begin;NativeHudFrameInput input;
                NativeHudWorldCall call;call.mode_known=call.control_known=true;call.mode=impl_->finished.snapshot().mode;call.control=control;
                if(!snapshot_native_hud_world_input(*this,process->snapshot(),prefix,call,impl_->hud_history,impl_->hud_widget,input,error))return false;
                if(receipt.play_time_owned)input.progress=&frameProgress;
                for(auto& r:input.shared)if(r.coordinate==0x789b0)for(unsigned j=0;j<4;++j)r.bytes[j]=std::uint8_t(receipt.letterbox>>(8*j));
                if(!plan_native_hud_process_frame(impl_->hud_frame_profile,impl_->hud_state,impl_->actor_globals.hud_panel,input,*process,hud,error))return false;
                auto& draw=hud.frame.render;auto& buffer=storage.state_.buffers[begin.after.index];
                if(draw.descriptors.bytes!=input.sprites.descriptors.bytes||draw.descriptors.known!=input.sprites.descriptors.known){error="HUD CPU temporary descriptors were not restored";return false;}
                // Walk ONLY the newly prepended native chain. This preserves
                // fixed3FE0 qualification and verifies all packet metadata.
                unsigned packets=0,fade=0;auto node=draw.head&0xffffffu;
                while(node!=(input.sprites.head&0xffffffu)){
                    if(++packets>2ull*draw.glyphs+draw.sprites||node<buffer.base||std::uint64_t(node)+8>std::uint64_t(buffer.base)+buffer.bytes.size()){error="HUD CPU packet chain escaped new prefix";return false;}
                    const auto at=node-buffer.base;const auto tag=native_finu_detail::read(draw.packet,at,4);const auto code=native_finu_detail::read(draw.packet,at+4,4);
                    if(std::uint64_t(at)+4ull+4ull*(tag>>24)>buffer.bytes.size()){error="HUD CPU packet payload outside backing";return false;}
                    if(((code>>24)&0xfdu)==0x2c&&(native_finu_detail::read(draw.packet,at+12,4)>>16)==0x3fe0)++fade;
                    node=tag&0xffffffu;
                }
                if(packets!=2ull*draw.glyphs+draw.sprites||storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="HUD CPU packet count/revision differs";return false;}
                buffer.bytes=draw.packet.bytes;buffer.known=draw.packet.known;
                if(packets){++storage.state_.revision;storage.state_.emitted_packets+=packets;}
                begin.after.packet_cursors[begin.after.index]=draw.cursor;begin.after.tables[begin.after.index].words[0]=draw.head;
                const auto sequence=std::max(impl_->sequence(),typedOwner.snapshot().last_sequence+1);draw.hud.state.sequence=sequence;
                const auto& hudBefore=receipt.play_time_owned?frameProgress:impl_->progress;
                if(hud.frame.progress.primary!=hudBefore.primary||hud.frame.progress.primary_known!=hudBefore.primary_known){
                    ModeProgressionProfile modeProfile;if(!prepare_mode_progression(impl_->source_gam,modeProfile,error)||
                       !rebind_selected_progress(modeProfile,impl_->progression_input,hud.frame.progress,sequence,typedOwner,typed,allocation,progression,error))return false;
                }else{hud.frame.progress.last_sequence=sequence;if(!observe_selected_progress_image(hud.frame.progress,impl_->gameplay_progress,typedOwner,error))return false;}
                NativeFinuRuntimeAccess::font(fontOwner)=draw.font;
                NativeFinuRuntimeAccess::font(fontOwner).last_sequence=sequence;
                hudGlyphs=draw.glyph_commands;receipt.hud_glyphs=draw.glyphs;receipt.hud_sprites=draw.sprites;receipt.hud_fade_packets=fade;receipt.hud_random_draws=hud.frame.random_consumed;receipt.hud_sequence=sequence;
            }
        }
        NativePausedMenuFrame menuNext;
        if(menu){
            if(!screen_effects||control!=1||!haveHud||(!sample&&!carried)||!menu->budget_profile||menu->completed||menu->state.mode!=3||
                !impl_->screen_effects.options_known||impl_->screen_effects.options_callback){error="Paused menu needs actual mode3 control1 HUD/sample/options caller";return false;}
            menuNext=*menu;menuNext.state.gp_d14=hud.frame.render.hud.panel.flags;auto raw=hud.frame.progress;
            const auto* strings=game_strings();if(!strings){error="Paused menu actual common strings unavailable";return false;}
            if(!impl_->options_draw_profile.ready()&&!prepare_native_options_draw(impl_->source_gam,impl_->options_draw_profile,error))return false;
            const unsigned widthIds[]{134,153,122,189};for(unsigned n=0;n<4;++n){if(widthIds[n]>=strings->entries.size()){error="Options width string outside actual common source";return false;}if(!measure_native_options_text(impl_->options_draw_profile,NativeFinuRuntimeAccess::font(fontOwner),strings->entries[widthIds[n]].glyphs,menuNext.state.widths[n],error))return false;}
            if(!native_options_frame(menuNext.state,raw,menuNext.audio,menuNext.calls,error))return false;
            if(menuNext.state.mode_78adc&&(menuNext.state.mode_78adc!=8||menuNext.state.word_7944c!=1)){
                error="Native paused GPU menu requested an unsupported mode transition";return false;
            }
            NativeFinuGlyphInput input;input.font=&NativeFinuRuntimeAccess::font(fontOwner);input.index=begin.after.index;input.table_coordinate=begin.after.current_table;
            auto& buffer=storage.state_.buffers[input.index];input.cursor=begin.after.packet_cursors[input.index];input.buffer_base=buffer.base;input.buffer_bytes=unsigned(buffer.bytes.size());input.head=begin.after.tables[input.index].words[0];input.frame_known=true;
            bool haveX=false,haveY=false;for(const auto& w:impl_->texture.snapshot().writes){if(w.address==0x78a88){input.font_x=w.value;haveX=true;}if(w.address==0x78a8c){input.font_y=w.value;haveY=true;}}input.coordinates_known=haveX&&haveY;
            NativeHudSpriteInput sprites;sprites.widget=hud.frame.render.widget;sprites.controls=hud.frame.render.hud.state.controls;sprites.cursor=input.cursor;sprites.head=input.head;sprites.index=input.index;sprites.table_coordinate=input.table_coordinate;sprites.frame_known=true;sprites.packet.coordinate=buffer.base;sprites.packet.bytes=buffer.bytes;sprites.packet.known=buffer.known;
            if(!snapshot_source_hud_descriptors(sprites.descriptors,sprites.descriptor_selector,error))return false;
            sprites.descriptor_selector_known=true;
            NativeOptionsDrawCallsPlan text;if(!plan_native_options_draw_calls(impl_->options_draw_profile,impl_->menu_text_profile,impl_->hud_frame_profile.glyph,impl_->hud_frame_profile.sprite,input,sprites,menuNext.calls,*strings,menuPulse,text,error))return false;
            if(text.descriptors.bytes!=sprites.descriptors.bytes||text.descriptors.known!=sprites.descriptors.known){error="Options temporary descriptors were not restored";return false;}
            hud.frame.render.widget=std::move(text.widget);
            for(const auto& w:text.rendered.writes)if(w.coordinate>=buffer.base&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(buffer.base)+buffer.bytes.size())for(unsigned j=0;j<w.width;++j){buffer.bytes[w.coordinate-buffer.base+j]=std::uint8_t(w.value>>(8*j));buffer.known[w.coordinate-buffer.base+j]=1;}
            const auto packets=2ull*text.rendered.text.emitted+text.sprites;
            if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="Paused text backing metadata exhausted";return false;}
            if(packets){++storage.state_.revision;storage.state_.emitted_packets+=packets;}
            begin.after.packet_cursors[input.index]=text.rendered.text.cursor;begin.after.tables[input.index].words[0]=text.rendered.text.head;
            hudGlyphs.insert(hudGlyphs.end(),text.rendered.text.glyph_commands.begin(),text.rendered.text.glyph_commands.end());menuPulse=text.rendered.pulse;
            menuNext.sequence=std::max({impl_->sequence(),hud.process.snapshot().last_sequence+1,typedOwner.snapshot().last_sequence+1});
            if(!set_process_motor_words(*menuNext.budget_profile,{true,0x2b698,hud.process.snapshot().process_id,menuNext.sequence},menuNext.state.word_78e0c,std::uint32_t(menuNext.state.motor),std::uint32_t(menuNext.state.motor_step),hud.process,error))return false;
            raw.last_sequence=menuNext.sequence;if(!observe_selected_progress_image(raw,typed,typedOwner,error))return false;
            hud.frame.progress=std::move(raw);hud.frame.render.hud.panel.flags=menuNext.state.gp_d14;
            NativeFinuRuntimeAccess::font(fontOwner)=std::move(text.rendered.text.font);NativeFinuRuntimeAccess::font(fontOwner).last_sequence=menuNext.sequence;
            menuNext.labels=text.labels;menuNext.glyphs=text.rendered.text.emitted;menuNext.sprites=text.sprites;menuNext.completed=true;
            receipt.menu_checked=true;receipt.menu_sequence=menuNext.sequence;receipt.menu_labels=menuNext.labels;receipt.menu_glyphs=menuNext.glyphs;receipt.menu_sprites=menuNext.sprites;
        }
        NativeScreenEffectsPlan effects;
        if(screen_effects){
            if(!process||!impl_->hud_process_bound||!impl_->screen_effects.initialized){error="Screen effects need same live source process";return false;}
            if(!impl_->screen_effects_profile.ready()&&!prepare_native_screen_effects(impl_->source_gam,impl_->screen_effects_profile,error))return false;
            NativeScreenEffectsInput input;input.state=impl_->screen_effects;input.include_after_hud=true;
            input.options_known=impl_->screen_effects.options_known;input.options_callback=impl_->screen_effects.options_callback;
            input.mode=impl_->finished.snapshot().mode;input.mode_known=impl_->finished.snapshot().returned;input.control=control;input.control_known=true;
            const auto& shared=impl_->scene_shared.snapshot();input.ba88_known=shared.ba88_known;input.ba88=shared.raw_7ba88;
            input.flags_known=impl_->image_77620_known;input.flags_77620=impl_->image_77620;
            input.fade_known=fadeGlobals.callback_known;input.fade_callback=fadeGlobals.callback_789cc;
            const auto* layout=renderer.source_graphics_layout();input.framebuffer_known=layout&&layout->display_index_known;if(layout)input.framebuffer_select=layout->display_index;
            input.index=begin.after.index;input.table=begin.after.current_table;input.head0=begin.after.tables[input.index].words[0];input.head3=begin.after.tables[input.index].words[3];
            auto& buffer=storage.state_.buffers[input.index];input.cursor=begin.after.packet_cursors[input.index];input.packet.coordinate=buffer.base;input.packet.bytes=buffer.bytes;input.packet.known=buffer.known;
            if(!plan_native_screen_effects(impl_->screen_effects_profile,input,effects,error))return false;
            if(effects.options_call&&!menuNext.completed){error="30394 options2B698 producer not composed in GPU gameplay prefix";return false;}
            if(effects.packets){
                if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-effects.packets){error="Screen effects backing metadata exhausted";return false;}
                buffer.bytes=std::move(effects.packet.bytes);buffer.known=std::move(effects.packet.known);++storage.state_.revision;storage.state_.emitted_packets+=effects.packets;
                begin.after.packet_cursors[input.index]=effects.cursor;begin.after.tables[input.index].words[0]=effects.head0;begin.after.tables[input.index].words[3]=effects.head3;
            }
            receipt.screen_effects_checked=true;receipt.screen_effect_packets=effects.packets;receipt.screen_effect_cooldown=effects.state.cooldown;
            receipt.screen_feedback_packets=effects.feedback?2:0;receipt.screen_feedback_index=effects.feedback_index;
            receipt.screen_effect_latch=effects.state.latch;receipt.screen_effect_e04=effects.state.e04;receipt.screen_effect_e08=effects.state.e08;
        }
        // All bounded writes and consumed inputs were checked before either
        // owner changes. Geometry retries start from this committed prefix.
        auto before=storage;prefix.begin_=begin;
        if(!renderer.publish_source_cpu_ordering(prefix,*this,error))return false;
        receipt.ordering_revision=renderer.source_graphics_ordering()->revision;
        if(receipt.black_fade_checked){impl_->transition_globals=fadeGlobals;impl_->black_fade_frame=fadeReceipt;
            if(receipt.black_fade_stepped&&fadeReceipt.projection_restored){restore_native_projection_h(fadeCall->view->projection,fadeReceipt.restored_projection_h);fadeCall->view->sequence=fadeReceipt.sequence;}
        }
        if(receipt.black_fade_stepped)std::printf("SOURCE_BLACK_FADE_PREFIX cpu=%llu callback=%X phase=%u packets=%u sequence=%llu before_HUD_geometry_actors=1 projection_restored=%u native_projection_policy=%u H=%u\n",static_cast<unsigned long long>(ordinal),receipt.black_fade_callback,fadeReceipt.draw_phase,receipt.black_fade_packets,static_cast<unsigned long long>(receipt.black_fade_sequence),fadeReceipt.projection_restored?1u:0u,fadeReceipt.native_projection_policy?1u:0u,fadeReceipt.restored_projection_h);
        impl_->packet_storage=std::move(storage);impl_->cpu_before_storage=std::move(before);impl_->cpu_resource_before=std::move(resource);impl_->cpu_begin=std::move(begin);impl_->cpu_frame=receipt;
        if(receipt.letterbox_stepped)impl_->letterbox=receipt.letterbox;
        if(receipt.screen_effects_checked)impl_->screen_effects=effects.state;
        if(receipt.screen_effects_checked)impl_->menu_pulse=menuPulse;
        if(receipt.play_time_unknown)++impl_->play_time_unknown;
        if(receipt.play_time_stepped&&!haveHud){impl_->typed_save=std::move(typedOwner);impl_->progress=impl_->typed_save.snapshot();}
        impl_->screen_feedback_commands=effects.feedback_commands;impl_->screen_feedback_index=effects.feedback_index;
        if(haveHud){impl_->hud_state=std::move(hud.frame.render.hud.state);impl_->actor_globals.hud_panel=hud.frame.render.hud.panel;impl_->hud_widget=std::move(hud.frame.render.widget);impl_->hud_history=std::move(hud.frame.history);impl_->font=std::move(fontOwner);impl_->typed_save=std::move(typedOwner);impl_->gameplay_progress=typed;impl_->gameplay_allocation=allocation;impl_->progression=std::move(progression);impl_->progress=impl_->typed_save.snapshot();*process=std::move(hud.process);}
        impl_->hud_glyph_commands=std::move(hudGlyphs);impl_->save_draw={};impl_->story_commands.clear();
        if(menu)*menu=std::move(menuNext);
        return true;
    }catch(const std::exception& ex){error=std::string("Source CPU frame begin: ")+ex.what();return false;}
}
bool NativeColdSceneContext::publish_source_cpu_frame(RendererD3D11& renderer,NativeGraphicsPacketFrame& frame,const NativeResourceDrawPlan& resource,std::uint64_t view,std::string& error){
    NativeSourceRenderPhase renderPhase;if(!snapshot_native_source_render_phase(*this,renderPhase,error))return false;
    if(!impl_||!impl_->cpu_frame.begun||frame.cpu_ordinal_!=impl_->cpu_frame.ordinal||frame.begin_.after.index!=impl_->cpu_frame.index||!view||frame.source_phase_!=view||!resource.known){error="Source CPU frame publication phase unavailable";return false;}
    if(!renderer.validate_source_packet_frame(frame,*this,error))return false;
    try{auto storage=frame.storage_;storage.state_.auxiliary.clear();auto program=impl_->resource_program;
        DpsxLoadPrefixSnapshot depthScene;
        if(frame.depth_map_){
            if(frame.depth_map_->view_sequence!=view||frame.depth_map_->view_sequence!=frame.source_phase_||
               frame.depth_map_->process!=frame.source_process_||frame.scene_.scene_gate!=2){
                error="Depth map CPU publication process/view/mode differs";return false;
            }
            if(!prepare_native_map_depth_scene_commit(*frame.depth_map_,impl_->scene.snapshot(),impl_->cpu_frame.published,depthScene,error))return false;
        }
        if(!resource.caller_skipped){if(!program.snapshot().completed||!impl_->resource_initialization.known||resource.resource!=impl_->resource_initialization.resource){error="Source CPU resource program differs";return false;}auto& state=SceneResourceAslAccess::state(program);state.buffers[impl_->cpu_frame.index]=resource.buffer;for(unsigned n=0;n<7;++n){bool found=false;for(auto& pair:state.shared_words)if(pair[0]==NativeResourceDrawColours::addresses[n]){pair[1]=resource.colours.words[n];found=true;}if(!found){error="CPU resource cache word missing";return false;}}}
        if(impl_->cpu_frame.published){if(!resource.caller_skipped){const auto& expected=impl_->resource_program.snapshot().buffers[impl_->cpu_frame.index];if(resource.buffer.bytes!=expected.bytes||resource.buffer.known!=expected.known){error="Re-requested resource buffer differs from published frame";return false;}}const auto& ordering=renderer.source_graphics_ordering()->frame;for(unsigned n=0;n<2;++n)if(ordering.tables[n].words!=frame.begin_.after.tables[n].words||ordering.tables[n].known!=frame.begin_.after.tables[n].known){error="Re-requested ordering tables differ from published frame";return false;}const auto& current=impl_->packet_storage.snapshot();if(storage.snapshot().buffers[0].bytes!=current.buffers[0].bytes||storage.snapshot().buffers[1].bytes!=current.buffers[1].bytes||storage.snapshot().buffers[0].known!=current.buffers[0].known||storage.snapshot().buffers[1].known!=current.buffers[1].known||program.snapshot().shared_words!=impl_->resource_program.snapshot().shared_words){error="Re-requested CPU frame differs from already published stores";return false;}frame.storage_revision_=current.revision;return true;}
        const auto sequence=impl_->sequence();if(!resource.caller_skipped)SceneResourceAslAccess::state(program).last_sequence=sequence;
        static_assert(std::is_nothrow_move_assignable_v<OwnedNativePacketStorage>&&std::is_nothrow_move_assignable_v<OwnedSceneResourceProgram>);
        if(!renderer.publish_source_cpu_ordering(frame,*this,error))return false;
        if(frame.depth_map_)impl_->scene.state_=std::move(depthScene);
        impl_->packet_storage=std::move(storage);impl_->resource_program=std::move(program);impl_->cpu_frame.geometry_from_bootstrap=renderPhase.bootstrap_return;impl_->cpu_frame.geometry_predecessor=renderPhase.source_return;impl_->cpu_frame.geometry_pool_revision=frame.model_pool_revision_;impl_->cpu_frame.geometry_particle_revision=frame.counter_pool_revision_;impl_->cpu_frame.environment_packets=frame.environment_packets_;impl_->cpu_frame.pending_environment_resources=frame.pending_environment_resources_;impl_->cpu_frame.pending_fade_resources=frame.pending_fade_resources_;impl_->cpu_frame.pending_texture_resources=frame.pending_texture_resources_;impl_->cpu_frame.batches=frame.batches_;impl_->cpu_frame.near_pending=frame.near_pending_;impl_->cpu_frame.published=true;impl_->cpu_frame.publication_sequence=sequence;impl_->cpu_frame.view_sequence=view;impl_->cpu_frame.ordering_revision=renderer.source_graphics_ordering()->revision;impl_->cpu_frame.resource_quads=resource.quads;impl_->cpu_frame.resource_triangles=resource.triangles;impl_->cpu_frame.packets=unsigned(impl_->packet_storage.snapshot().emitted_packets);frame.storage_revision_=impl_->packet_storage.snapshot().revision;
        if(renderPhase.bootstrap_return)std::printf("SOURCE_CPU_BOOTSTRAP_RENDER source_return=36EBC actor_loop_fabricated=0 scene=%s ordinal=%llu pool_revision=%llu packets=%u\n",impl_->entry.filename.c_str(),static_cast<unsigned long long>(impl_->cpu_frame.ordinal),static_cast<unsigned long long>(renderPhase.pool_revision),impl_->cpu_frame.packets);
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Source CPU frame publication: ")+ex.what();return false;}
}

const NativeFontFrameReceipt* NativeColdSceneContext::source_font_frame()const noexcept{return impl_&&impl_->font_frame.known?&impl_->font_frame:nullptr;}
const OwnedNativeTpsxGpuImage* NativeColdSceneContext::source_texture_gpu()const noexcept{return impl_&&impl_->texture.snapshot().gpu_image.snapshot().resident?&impl_->texture.snapshot().gpu_image:nullptr;}
const NativeWindowTextFrameReceipt* NativeColdSceneContext::source_window_text_frame()const noexcept{return impl_&&impl_->window_text_frame.known?&impl_->window_text_frame:nullptr;}
bool NativeColdSceneContext::advance_source_window_frame(RendererD3D11& renderer,std::uint64_t ordinal,const OwnedProcessFrameBudget& process,const SourceActorFrameClock& clock,bool packets,std::string& error){
    if(!impl_||impl_->native_retired||!ordinal||!impl_->actor_return.returned||impl_->frame_prefix.active){error="Window frame needs actual returned world before actor phase";return false;}
    if(!process.snapshot().initialized||!process.snapshot().process_id||clock.owner!=process.snapshot().process_id||(impl_->frame_prefix.known&&impl_->frame_prefix.process_id!=process.snapshot().process_id)){error="Window frame needs the same owned process and actor clock";return false;}
    if(impl_->window_text_frame.known&&impl_->window_text_frame.ordinal==ordinal){error.clear();return true;}
    if(impl_->window_text_frame.known&&impl_->window_text_frame.ordinal>ordinal){error="Window frame ordinal stale";return false;}
    try{
        if(!impl_->window_text_source_qualified){if(!qualify_native_window_text_source(impl_->source_gam,error))return false;impl_->window_text_source_qualified=true;}
        auto dialogue=impl_->dialogue_window,narration=impl_->narration_window;auto letterbox=impl_->letterbox;
        if(!packets&&!impl_->cpu_frame.begun&&impl_->finished.snapshot().returned&&(impl_->finished.snapshot().mode==3||impl_->finished.snapshot().mode==4))letterbox=native_letterbox_step(letterbox,impl_->actor_globals.script_frame_counter!=0||dialogue.active!=0,clock.value);
        NativeTextEnv env;env.letterbox=letterbox;env.batch_7ba6c=std::uint16_t(process.snapshot().batch_index_7ba6c);env.pad_78e10=impl_->text_pad_held;env.native_speech=impl_->text_speech.enabled();env.voice_observation=&NativeTextSpeechOwner::query;env.observation_user=&impl_->text_speech;
        NativePresentationClockSnapshot time;if(renderer.source_presentation_clock()){if(!renderer.sample_source_presentation_clock(time,error))return false;env.presentation_clock_known=true;env.presentation_clock=time.counter_78afc;}
        env.mode_known=impl_->finished.snapshot().returned;env.source_mode=impl_->finished.snapshot().mode;
        std::array<NativeTextDrawObservation,2> observations;NativeTextStep step;
        if(!native_text_update(narration,env,step,error,&observations[0])||!native_text_update(dialogue,env,step,error,&observations[1]))return false;
        NativeWindowTextFrameReceipt receipt;receipt.ordinal=ordinal;receipt.actor_ordinal=clock.visited?clock.last_quantum+1:0;
        receipt.presentation_clock_known=time.initialized;receipt.presentation_clock=time.counter_78afc;receipt.presentation_callbacks=time.callbacks;receipt.presentation_sample_ns=time.sampled_ns;
        auto fontOwner=impl_->font;auto storage=impl_->packet_storage;NativeGraphicsFrameScene scene;NativeOrderingFrameState ordering;std::uint64_t beforeRevision=0;std::vector<std::uint32_t> glyphCommands;
        if(packets){
            if(!impl_->cpu_frame.begun||!renderer.source_graphics_ordering()||!snapshot_source_frame_scene(scene,error)){if(error.empty())error="Window packet phase has no actual CPU/scene ordering";return false;}
            if(!impl_->glyph_profile.ready()&&!prepare_native_finu_glyph(impl_->source_gam,impl_->glyph_profile,error))return false;
            const auto& owner=*renderer.source_graphics_ordering();ordering=owner.frame;beforeRevision=owner.revision;if(ordering.index!=impl_->cpu_frame.index){error="Window packet selected CPU buffer changed";return false;}
            bool haveX=false,haveY=false;std::uint32_t fontX=0,fontY=0;for(const auto& w:impl_->texture.snapshot().writes){if(w.address==0x78a88){fontX=w.value;haveX=true;}if(w.address==0x78a8c){fontY=w.value;haveY=true;}}
            if(!haveX||!haveY){error="Window text actual font coordinates unavailable";return false;}
            auto& font=NativeFinuRuntimeAccess::font(fontOwner);auto& buffer=storage.state_.buffers[ordering.index];NativeFinuGlyphInput input;input.font=&font;input.font_x=fontX;input.font_y=fontY;input.coordinates_known=input.frame_known=true;input.index=ordering.index;input.table_coordinate=ordering.current_table;input.head=ordering.tables[ordering.index].words[0];input.cursor=ordering.packet_cursors[ordering.index];input.buffer_base=buffer.base;input.buffer_bytes=unsigned(buffer.bytes.size());NativeWindowTextPlan plan;
            if(!plan_native_window_text_packets(impl_->glyph_profile,input,observations,&impl_->language.snapshot().strings,plan,error))return false;
            for(const auto& w:plan.writes)if(w.coordinate>=buffer.base&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(buffer.base)+buffer.bytes.size())for(unsigned n=0;n<w.width;++n){const auto at=w.coordinate-buffer.base+n;buffer.bytes[at]=std::uint8_t(w.value>>(8*n));buffer.known[at]=1;}
            glyphCommands.insert(glyphCommands.end(),plan.glyph_commands.begin(),plan.glyph_commands.end());font=std::move(plan.font);ordering.packet_cursors[ordering.index]=plan.cursor;ordering.tables[ordering.index].words[0]=plan.head;receipt.packets_published=true;receipt.cpu_ordinal=impl_->cpu_frame.ordinal;receipt.windows=plan.windows;receipt.lines=plan.lines;receipt.glyphs=plan.glyphs;receipt.emitted=plan.emitted;receipt.hits=plan.hits;receipt.misses=plan.misses;receipt.full=plan.full;receipt.pending_ui=plan.pending_ui;receipt.prompt_glyphs=plan.prompt_glyphs;
        }
        receipt.sequence=impl_->sequence();receipt.known=true;
        if(receipt.emitted){if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-2ull*receipt.emitted){error="Window packet storage revision exhausted";return false;}++storage.state_.revision;storage.state_.emitted_packets+=2ull*receipt.emitted;NativeFinuRuntimeAccess::font(fontOwner).last_sequence=receipt.sequence;if(!renderer.publish_source_font_ordering(scene,ordering,beforeRevision,error))return false;}
        static_assert(std::is_nothrow_move_assignable_v<NativeTextWindow>);
        impl_->dialogue_window=std::move(dialogue);impl_->narration_window=std::move(narration);impl_->letterbox=letterbox;
        if(receipt.emitted){impl_->font=std::move(fontOwner);impl_->packet_storage=std::move(storage);impl_->cpu_frame.ordering_revision=renderer.source_graphics_ordering()->revision;}
        impl_->window_glyph_commands=std::move(glyphCommands);impl_->window_text_frame=receipt;error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Native53568 window phase: ")+ex.what();return false;}
}
bool NativeColdSceneContext::finish_source_font_frame(RendererD3D11& renderer,std::uint64_t ordinal,const NativeWorldLabelState* labels,std::string& error){
 if(!impl_||impl_->native_retired||!ordinal||!impl_->font.snapshot().handler_returned||!renderer.source_graphics_ordering()){error="FINU presentation current source scene/ordinal/font owner unavailable";return false;}
 if(impl_->font_frame.known&&ordinal==impl_->font_frame.ordinal){if(impl_->font_frame.label_update!=(labels?labels->published_update:UINT64_MAX)){error="Repeated FINU presentation label phase changed";return false;}error.clear();return true;}
 if(impl_->font_frame.known&&ordinal<impl_->font_frame.ordinal){error="FINU presentation ordinal stale";return false;}
 try{
  if(!impl_->glyph_profile.ready()&&!prepare_native_finu_glyph(impl_->source_gam,impl_->glyph_profile,error))return false;
  if(!renderer.tpsx_image_matches(impl_->texture.snapshot().gpu_image,impl_->texture.snapshot().image)){error="FINU presentation texture capability differs";return false;}
  auto fontOwner=impl_->font;auto textureOwner=impl_->texture;auto storage=impl_->packet_storage;auto& font=NativeFinuRuntimeAccess::font(fontOwner);auto& texture=NativeFinuRuntimeAccess::texture(textureOwner);
  NativeFontFrameReceipt receipt;receipt.ordinal=ordinal;receipt.label_update=labels?labels->published_update:UINT64_MAX;receipt.gpu_before=texture.gpu_image.snapshot().identity;receipt.cpu_ordinal=impl_->cpu_frame.published?impl_->cpu_frame.ordinal:0;
  const auto* currentOrdering=renderer.source_graphics_ordering();auto ordering=currentOrdering->frame;const auto orderRevision=currentOrdering->revision;NativeGraphicsFrameScene scene;bool haveScene=false;std::vector<std::uint32_t> glyphCommands;
  const bool draw=labels&&impl_->cpu_frame.published;receipt.initial_phase_skipped=labels&&!impl_->cpu_frame.published;
  if(draw){if(labels->frame_open||impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27748||!snapshot_source_frame_scene(scene,error)){if(error.empty())error="FINU label presentation needs completed actual actor/label phase";return false;}haveScene=true;receipt.labels=unsigned(labels->visible.size());
   bool haveX=false,haveY=false;std::uint32_t fontX=0,fontY=0;for(const auto& w:texture.writes){if(w.address==0x78a88){fontX=w.value;haveX=true;}if(w.address==0x78a8c){fontY=w.value;haveY=true;}}
   if(!haveX||!haveY||std::uint16_t(fontX-16)!=font.cache_palette.snapshot().source_x||std::uint16_t(fontY+65)!=font.cache_palette.snapshot().source_y||ordering.index!=impl_->cpu_frame.index||currentOrdering->scene_owner!=scene.owner){error="FINU original TPSX coordinates/selected scene ordering differ";return false;}
   auto& buffer=storage.state_.buffers[ordering.index];
   for(const auto& label:labels->visible){if(label.scene_owner!=scene.owner||!label.original_glyphs_known||!label.budget_known){error="FINU actual label glyph/budget/scene observation unavailable";return false;}if(label.source_budget>=512){++receipt.skipped_budget;continue;}
    std::uint32_t width=0;if(!label.left_aligned&&!measure_native_finu_string(impl_->glyph_profile,font,label.original_glyphs,width,error))return false;
    const auto half=native_finu_detail::sar(width+(width>>31),1);NativeFinuGlyphInput input;input.font=&font;input.x=std::uint32_t(label.x)-(label.left_aligned?0u:label.right_aligned?width:half);input.y=std::uint32_t(label.y);input.font_x=fontX;input.font_y=fontY;input.coordinates_known=input.frame_known=true;input.index=ordering.index;input.table_coordinate=ordering.current_table;input.head=ordering.tables[ordering.index].words[0];input.cursor=ordering.packet_cursors[ordering.index];input.buffer_base=buffer.base;input.buffer_bytes=unsigned(buffer.bytes.size());
    NativeFinuStringPlan plan;if(!plan_native_finu_string(impl_->glyph_profile,input,label.original_glyphs,plan,error))return false;
    for(const auto& w:plan.writes)if(w.coordinate>=buffer.base&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(buffer.base)+buffer.bytes.size()){const auto at=w.coordinate-buffer.base;for(unsigned j=0;j<w.width;++j){buffer.bytes[at+j]=std::uint8_t(w.value>>(8*j));buffer.known[at+j]=1;}}
    glyphCommands.insert(glyphCommands.end(),plan.glyph_commands.begin(),plan.glyph_commands.end());font=std::move(plan.font);ordering.packet_cursors[ordering.index]=plan.cursor;ordering.tables[ordering.index].words[0]=plan.head;receipt.glyphs+=plan.glyphs;receipt.emitted+=plan.emitted;receipt.hits+=plan.hits;receipt.misses+=plan.misses;receipt.full+=plan.full;
   }
  }
  NativeFinuFlushPlan flush;if(!plan_native_finu_flush(impl_->glyph_profile,font,flush,error))return false;
  const bool bind=!font.glyph_resources_bound;
  if(bind){std::array<std::uint16_t,16> palette;if(!renderer.readback_font_palette(font.cache_palette,palette,error)||palette!=impl_->glyph_profile.palette()){error="FINU actual cache palette readback differs";return false;}for(const auto& icon:font.icons){std::vector<std::uint16_t> words;if(!renderer.readback_font_bitmap(icon.gpu_bitmap,words,error)||words!=icon.words||!renderer.readback_font_palette(icon.gpu_palette,palette,error)||palette!=icon.palette){error="FINU actual icon resource readback differs";return false;}}}
  const auto verify=[&](const OwnedNativeTpsxGpuImage& gpu,const TpsxImage& expected){std::vector<std::uint8_t> bytes,known;if(!renderer.readback_tpsx_image(gpu,bytes,known,error))return false;if(bytes!=expected.page||known.size()!=bytes.size()){error="FINU native GPU image byte extent differs";return false;}for(unsigned n=0;n<known.size();++n)if(known[n]!=(expected.page_known.empty()?1u:expected.page_known[n])){error="FINU native GPU image knownness differs";return false;}return true;};
  if(flush.upload){if(!verify(texture.gpu_image,texture.image))return false;++receipt.syncs;}
  auto storyCursor=impl_->story_texture_cursor;
  const bool storyPending=impl_->story_gpu_enabled&&(storyCursor.serial!=impl_->book.texture_transfers.size()||(storyCursor.generation&&storyCursor.generation!=impl_->book.generation));
  if(bind||flush.upload||storyPending){
   TpsxImage image=texture.image;bool bindAfter=bind;
   // Lazy native binding represents constructor uploads,which preceded the
   // actor's book command. Scratch55B84 remains after those asset transfers.
   if(bind&&storyPending){TpsxImage bound;if(!compose_native_finu_image(impl_->glyph_profile,font,image,true,false,bound,error))return false;image=std::move(bound);bindAfter=false;}
   if(storyPending){if(impl_->story_renderer!=&renderer){error="Late book transfer belongs to another renderer";return false;}if(!impl_->story_texture_profile.ready()&&!prepare_native_story_texture(impl_->source_gam,impl_->story_texture_profile,error))return false;
    NativeStoryTexturePlan story;if(!compose_native_story_texture(impl_->story_texture_profile,impl_->book,image,storyCursor,story,error))return false;image=std::move(story.image);storyCursor=story.cursor;receipt.story_transfers=story.loads+story.copies;}
   if(bindAfter||flush.upload){TpsxImage finished;if(!compose_native_finu_image(impl_->glyph_profile,font,image,bindAfter,flush.upload,finished,error))return false;image=std::move(finished);}
   OwnedNativeTpsxGpuImage gpu;if(!renderer.upload_tpsx_image(image,gpu,error)||!verify(gpu,image))return false;texture.image=std::move(image);texture.gpu_image=std::move(gpu);++receipt.gpu_uploads;if(flush.upload)++receipt.syncs;
  }
  receipt.story_texture_serial=storyCursor.serial;
  const auto sequence=impl_->sequence();flush.font.glyph_resources_bound=true;flush.font.glyph_uploads+=flush.upload;flush.font.last_sequence=sequence;font=std::move(flush.font);if(receipt.gpu_uploads)texture.last_sequence=sequence;
  if(receipt.emitted){if(!haveScene||storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-2ull*receipt.emitted){error="FINU packet publication metadata exhausted";return false;}storage.state_.emitted_packets+=2ull*receipt.emitted;++storage.state_.revision;if(!renderer.publish_source_font_ordering(scene,ordering,orderRevision,error))return false;}
  receipt.known=true;receipt.resources_bound=true;receipt.scratch_uploaded=flush.upload;receipt.sequence=sequence;receipt.gpu_after=texture.gpu_image.snapshot().identity;receipt.known_bytes=texture.gpu_image.snapshot().known_bytes;
  static_assert(std::is_nothrow_move_assignable_v<OwnedFinuLoadPrefix>&&std::is_nothrow_move_assignable_v<OwnedTpsxLoadPrefix>&&std::is_nothrow_move_assignable_v<OwnedNativePacketStorage>);
  impl_->font=std::move(fontOwner);impl_->texture=std::move(textureOwner);impl_->story_texture_cursor=storyCursor;if(receipt.emitted){impl_->packet_storage=std::move(storage);impl_->cpu_frame.ordering_revision=renderer.source_graphics_ordering()->revision;}impl_->late_glyph_commands=std::move(glyphCommands);impl_->font_frame=receipt;error.clear();return true;
 }catch(const std::exception& ex){error=std::string("FINU live presentation: ")+ex.what();return false;}
}
bool NativeColdSceneContext::snapshot_completed_source_packets(RendererD3D11& renderer,NativeGraphicsPacketFrame& out,std::string& error)const{
 if(!impl_||!impl_->cpu_frame.published||!impl_->font_frame.known||impl_->font_frame.cpu_ordinal!=impl_->cpu_frame.ordinal||!impl_->font_frame.resources_bound||impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27748||out.prepared()){error="Completed source packets need actual CPU/font/finished-actor receipts";return false;}
 NativeGraphicsFrameScene scene;if(!snapshot_source_frame_scene(scene,error))return false;
 try{auto plan=impl_->cpu_begin;plan.after=renderer.source_graphics_ordering()->frame;NativeGraphicsPacketFrame next;if(!prepare_source_packet_frame_from_scene(renderer,impl_->source_gam,scene,impl_->packet_storage,impl_->texture.snapshot().gpu_image,impl_->texture.snapshot().effect_step.ordinal==impl_->cpu_frame.ordinal?impl_->effect_frame_descriptors:impl_->frame_resources.descriptors,next,error,&plan))return false;
  next.book_commands_=impl_->story_commands;next.feedback_commands_=impl_->screen_feedback_commands;next.feedback_index_=impl_->screen_feedback_index;next.glyph_commands_=impl_->hud_glyph_commands;next.glyph_commands_.insert(next.glyph_commands_.end(),impl_->window_glyph_commands.begin(),impl_->window_glyph_commands.end());next.glyph_commands_.insert(next.glyph_commands_.end(),impl_->late_glyph_commands.begin(),impl_->late_glyph_commands.end());next.pending_window_packets_=impl_->window_text_frame.pending_ui;next.window_sequence_=impl_->window_text_frame.sequence;const auto& cpu=impl_->cpu_frame;next.cpu_ordinal_=cpu.ordinal;next.cpu_publication_sequence_=cpu.publication_sequence;next.font_sequence_=impl_->font_frame.sequence;next.completed_pool_revision_=impl_->actor_pools.snapshot().last_sequence;next.geometry_pool_revision_=cpu.geometry_pool_revision;next.geometry_particle_revision_=cpu.geometry_particle_revision;next.source_phase_=cpu.view_sequence;next.environment_packets_=cpu.environment_packets;next.pending_environment_resources_=cpu.pending_environment_resources;next.pending_fade_resources_=cpu.pending_fade_resources;next.pending_texture_resources_=cpu.pending_texture_resources;next.batches_=cpu.batches;next.near_pending_=cpu.near_pending;
  const auto& program=impl_->resource_program.snapshot();if(program.completed){const auto& b=program.buffers[plan.after.index];NativePacketBuffer auxiliary;auxiliary.base=b.coordinate;auxiliary.bytes=b.bytes;auxiliary.known=b.known;next.storage_.state_.auxiliary.push_back(std::move(auxiliary));next.resource_initialization_sequence_=impl_->resource_initialization.sequence;}
  const auto& finish=impl_->finished.snapshot();if(finish.known&&finish.returned&&finish.native_palette_uploads&&finish.reflection_source_loaded){next.reflection_bitmap_=finish.palettes;next.reflection_palette_=finish.special_palette;next.reflection_generation_=finish.generation;next.reflection_sequence_=finish.sequence;next.reflection_fingerprint_=finish.reflection_source_fingerprint;}
  out=std::move(next);error.clear();return true;
 }catch(const std::exception& ex){error=ex.what();return false;}
}
const FinuLoadPrefixSnapshot* NativeColdSceneContext::source_font()const noexcept{return impl_&&impl_->font.snapshot().handler_returned?&impl_->font.snapshot():nullptr;}
const SceneResourceProgramSnapshot* NativeColdSceneContext::source_resource_program()const noexcept{return impl_&&impl_->resource_program.snapshot().completed?&impl_->resource_program.snapshot():nullptr;}
const NativeSceneResourceInitReceipt* NativeColdSceneContext::source_resource_initialization()const noexcept{return impl_&&impl_->resource_initialization.known?&impl_->resource_initialization:nullptr;}
const ParticleBootSnapshot* NativeColdSceneContext::particle_boot()const noexcept{return impl_&&impl_->particle_boot.snapshot().known?&impl_->particle_boot.snapshot():nullptr;}

bool NativeColdSceneContext::snapshot_source_actor_light_ranges(std::array<std::int32_t,4>& out,std::string& error)const{
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned){error="Actor light range current returned world unavailable";return false;}
    const auto& scene=impl_->scene.snapshot();const auto& marker=impl_->scene.scene_marker().snapshot();
    if(!scene.known||!marker.known||!marker.returned||scene.heap_generation!=impl_->heap.snapshot().generation){error="Actor light range current marker/heap owner unavailable";return false;}
    const std::array<std::uint32_t,4> addresses{{0x7b524,0x7b600,0x7c784,0x7c7e0}};std::array<std::int32_t,4> next{};
    for(unsigned j=0;j<4;++j){unsigned matches=0;for(const auto& w:marker.shared_words)if(w[0]==addresses[j]){next[j]=native_cell_detail::s32(w[1]);++matches;}if(matches!=1){error="Actor light range current shared word ambiguous";return false;}}
    out=next;error.clear();return true;
}
bool NativeColdSceneContext::snapshot_source_frame_scene(NativeGraphicsFrameScene& out,std::string& error)const{
    if(!impl_||impl_->native_retired||impl_->scene_heap_boundary.snapshot().reclaimed||!impl_->actor_return.returned||!impl_->packet_storage.snapshot().allocated){error="Frame scene requires current returned actor/particle/storage owner";return false;}
    const auto& scene=impl_->scene.snapshot();const auto& marker=impl_->scene.scene_marker().snapshot();const auto& arenas=impl_->packet_arenas;const auto& storage=impl_->packet_storage.snapshot();
    if(!scene.known||!marker.known||!marker.returned||scene.heap_generation!=impl_->heap.snapshot().generation||arenas.heap_generation!=scene.heap_generation||storage.heap_generation!=arenas.heap_generation||storage.allocation_sequence!=arenas.last_sequence||!impl_->scene_reference_owner){error="Frame scene marker/allocation/heap identity unavailable";return false;}
    bool flags=false;for(const auto& w:scene.writes)if(w.coordinate==0x7915c&&w.width==4&&w.pc==0x18428&&w.value==scene.flags)flags=true;
    NativeGraphicsFrameScene next;next.owner=impl_->scene_reference_owner;next.flags=scene.flags;next.bases=arenas.bases;next.heap_generation=arenas.heap_generation;next.allocation_sequence=arenas.last_sequence;
    bool gate=false,cutoff=false;for(const auto& w:marker.shared_words){if(w[0]==0x7c78c){next.scene_gate=w[1];gate=true;}if(w[0]==0x7c7e0){next.cutoff=w[1];cutoff=true;}}
    if(!flags||!gate||!cutoff||storage.buffers[0].base!=arenas.bases[0]||storage.buffers[1].base!=arenas.bases[1]){error="Frame scene requires actual published marker/18428 flags and current buffers";return false;}
    next.known=true;out=next;error.clear();return true;
}
bool NativeColdSceneContext::prepare_source_packet_frame(RendererD3D11& renderer,NativeGraphicsPacketFrame& out,std::string& error)const{
    NativeGraphicsFrameScene source;if(!snapshot_source_frame_scene(source,error))return false;
    if(out.prepared()){error="Source packet destination already prepared";return false;}
    NativeGraphicsPacketFrame next;const bool begun=impl_->cpu_frame.begun;if(!prepare_source_packet_frame_from_scene(renderer,impl_->source_gam,source,begun?impl_->cpu_before_storage:impl_->packet_storage,impl_->texture.snapshot().gpu_image,impl_->frame_resources.descriptors,next,error,begun?&impl_->cpu_begin:nullptr))return false;if(begun){next.cpu_ordinal_=impl_->cpu_frame.ordinal;next.storage_revision_=impl_->packet_storage.snapshot().revision;next.book_commands_=impl_->story_commands;next.feedback_commands_=impl_->screen_feedback_commands;next.feedback_index_=impl_->screen_feedback_index;next.glyph_commands_=impl_->hud_glyph_commands;next.pending_fade_resources_=impl_->cpu_frame.hud_fade_packets;next.pending_texture_resources_+=impl_->cpu_frame.hud_fade_packets;}
    const auto& finish=impl_->finished.snapshot();
    if(finish.known&&finish.returned&&finish.native_palette_uploads&&finish.reflection_source_loaded){next.reflection_bitmap_=finish.palettes;next.reflection_palette_=finish.special_palette;next.reflection_generation_=finish.generation;next.reflection_sequence_=finish.sequence;next.reflection_fingerprint_=finish.reflection_source_fingerprint;}
    out=std::move(next);error.clear();return true;
}

bool NativeColdSceneContext::initialize_source_packet_arenas(std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||!impl_->particle_boot.snapshot().known||
       impl_->packet_arenas.heap_generation||!impl_->actor_quanta.empty()){
        error="Source10190 packet arenas require returned current particle boot before first actor frame";return false;
    }
    const auto& scene=impl_->scene.snapshot();const auto& marker=impl_->scene.scene_marker().snapshot();
    if(!scene.known||!marker.known||!marker.returned||marker.shared_words[0][0]!=0x7c78c||
       scene.heap_generation!=impl_->heap.snapshot().generation){
        error="Source packet arenas current scene/returned marker/heap unavailable";return false;
    }
    bool flagsPublished=false;
    for(const auto& w:scene.writes){if(w.coordinate==0x7915c&&w.width==4){flagsPublished=w.pc==0x18428&&w.value==scene.flags;}}
    if(!flagsPublished){error="Source packet arenas actual18428 flags publication unavailable";return false;}
    NativePacketArenasInput call;call.select_mode=true;call.scene_gate_known=call.flags_known=true;
    call.scene_gate=marker.shared_words[0][1];call.flags=scene.flags;
    call.generation=impl_->heap.snapshot().generation;call.sequence=impl_->sequence();
    if(call.flags&0x20000u){
        const auto& cells=impl_->cells.snapshot();
        const auto& mapRegister=impl_->previous.map_register();
        // map_allocated describes optional TROP zone bytes, not ownership of
        // the DPSX header. Title scenes can legitimately have no TROP zones.
        if(!scene.map.present||!cells.known||!mapRegister.known||mapRegister.writer!=0x187fc||
           std::uint64_t(scene.base)+scene.map.header>UINT32_MAX||cells.map_header!=scene.base+scene.map.header||
           mapRegister.value!=cells.map_header||
           !callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(scene.map.header)+6,2)){
            error="Source packet arenas current owned78AE0 map header/size unavailable";return false;
        }
        call.header_known=call.header_size_known=true;call.header=cells.map_header;
        call.header_kib=std::uint16_t(callback_read(scene.bytes,std::size_t(scene.map.header)+6,2));
    }
    NativePacketArenasProfile profile;
    if(!prepare_native_packet_arenas(impl_->source_gam,profile,error))return false;
    // Source allocations and host backing are one publication transaction.
    // A host-capacity failure must not advance the live source heap.
    auto stagedHeap=impl_->heap;NativePacketArenasReceipt receipt;OwnedNativePacketStorage storage;
    if(!execute_native_packet_arenas(profile,call,stagedHeap,receipt,error)||
       !initialize_native_packet_storage(impl_->heap,stagedHeap,receipt,storage,error))return false;
    static_assert(std::is_nothrow_move_assignable_v<OwnedNativePacketStorage>);
    impl_->heap=std::move(stagedHeap);impl_->packet_arenas=std::move(receipt);impl_->packet_storage=std::move(storage);
    std::cout<<"SOURCE_PACKET_ARENAS source=10190 selector=13C1C generation="<<impl_->packet_arenas.heap_generation
        <<" sequence="<<impl_->packet_arenas.last_sequence<<" mode="<<impl_->packet_arenas.mode
        <<" header_sized="<<impl_->packet_arenas.header_sized<<" bytes_each="<<impl_->packet_arenas.bytes_each
        <<" base0="<<impl_->packet_arenas.bases[0]<<" base1="<<impl_->packet_arenas.bases[1]
        <<" frontier="<<impl_->heap.snapshot().frontier<<" payload_owned=1 payload_initial_known=0 GPU_order_joined=0\n";
    if(impl_&&impl_->loading_scene.state)impl_->loading_scene.state->active=false;
    error.clear();return true;
}
const NativePacketArenasReceipt* NativeColdSceneContext::source_packet_arenas()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->packet_arenas.heap_generation?&impl_->packet_arenas:nullptr;
}
const NativePacketStorageSnapshot* NativeColdSceneContext::source_packet_storage()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->packet_storage.snapshot().allocated?&impl_->packet_storage.snapshot():nullptr;
}

ParticleCounterRegion NativeColdSceneContext::counter_region()const{
    ParticleCounterRegion result;
    if(impl_){const auto& pool=impl_->particle_boot.snapshot();result.process=pool.counter_process;result.records=pool.counters;}
    return result;
}
bool NativeColdSceneContext::bind_counter_region(const ParticleCounterRegion& source,std::string& error){
    if(!impl_||impl_->native_retired||!source.process){error="Counter region requires a live candidate and qualified process owner";return false;}
    auto& pool=NativeParticlePointAccess::pool(impl_->particle_boot);
    if(pool.counter_process){
        bool same=pool.counter_process==source.process;
        for(unsigned i=0;i<4;++i)same=same&&pool.counters[i].bytes==source.records[i].bytes&&pool.counters[i].known==source.records[i].known;
        if(!same){error="Counter region already owns another published preimage";return false;}error.clear();return true;
    }
    pool.counter_process=source.process;pool.counters=source.records;impl_->counter_effect_frame={};error.clear();return true;
}
bool NativeColdSceneContext::initialize_counter_region(const std::filesystem::path& gam,std::uint64_t process,std::string& error){
    ParticleCounterRegion source;if(!initialize_native_counter_region(gam,process,source,error))return false;
    return bind_counter_region(source,error);
}
const NativeCounterEffectFrame* NativeColdSceneContext::counter_effect_frame()const noexcept{return impl_?&impl_->counter_effect_frame:nullptr;}
bool NativeColdSceneContext::prepare_counter_effect_frame(std::uint64_t sequence,std::uint64_t update,const NativeSourceViewState& view,std::string& error){
    if(!impl_||impl_->native_retired||!view.known||!view.process_id||!view.projection.known){error="Counter frame current scene/view owner unavailable";return false;}
    for(unsigned i=0;i<32;++i)if((i<18||i>=20)&&view.view_known[i]!=1){error="Counter frame consumed view byte unknown";return false;}
    NativeSourceProjection camera;camera.focal=view.projection.h_focal;camera.offset_x=256*65536;camera.offset_y=205*65536;
    for(unsigned i=0;i<9;++i)camera.rotation[i]=native_frustum_detail::s16(native_cell_detail::word(view.view.data(),2*i,2));
    for(unsigned i=0;i<3;++i)camera.translation[i]=native_cell_detail::word(view.view.data(),20+4*i);
    const auto& pool=impl_->particle_boot.snapshot();const auto& previous=impl_->counter_effect_frame;
    if(pool.counter_process!=view.process_id){error="Counter presentation process differs from region owner";return false;}
    if(previous.known&&previous.pool_generation==pool.generation){
        if(previous.process!=view.process_id||update<previous.update){error="Counter frame owner/update regressed";return false;}
        if(update==previous.update){
            if(!same_native_counter_camera(previous.camera,camera)){error="Repeated counter frame camera differs";return false;}
            error.clear();return true;
        }
    }
    if(sequence<=pool.last_sequence){error="Counter frame sequence must follow particle publication";return false;}
    ParticleBootSnapshot next;NativeCounterEffectFrame prepared;
    if(!plan_native_counter_effects(pool,camera,next,prepared,error))return false;
    if(prepared.active&&impl_->post_actor.process_id!=view.process_id){error="Active counter frame process differs from completed world";return false;}
    next.last_sequence=sequence;prepared.sequence=sequence;prepared.process=view.process_id;prepared.update=update;prepared.source_view_sequence=view.sequence;
    NativeParticlePointAccess::pool(impl_->particle_boot)=std::move(next);impl_->counter_effect_frame=std::move(prepared);
    error.clear();return true;
}
const NativeStartupCommandBlock* NativeColdSceneContext::startup_command_block()const noexcept{
    if(!impl_)return nullptr;
    auto& view=impl_->startup_block_view;const auto& canonical=impl_->templates.snapshot();
    view.bytes=canonical.builder;view.initialized=canonical.builder_known;
    view.generation=view.initialized?impl_->actor_pools.snapshot().generation:0;
    view.last_sequence=impl_->startup_block_sequence;return &view;
}
const ParticleTemplateSnapshot* NativeColdSceneContext::particle_templates()const noexcept{return impl_?&impl_->templates.snapshot():nullptr;}
const SelectedProgressImage* NativeColdSceneContext::progress()const noexcept{return impl_?&impl_->progress:nullptr;}
const NativeAudioStartupSnapshot* NativeColdSceneContext::audio()const noexcept{return impl_?&impl_->audio.snapshot():nullptr;}
bool NativeColdSceneContext::copy_native_speech_asset(unsigned index,NativeSpeechAsset& out,std::string& error)const{
    if(!impl_){error="Speech asset requires an owned scene";return false;}
    return impl_->audio.copy_native_speech_asset(index,out,error);
}
bool NativeColdSceneContext::decode_native_speech_one_shot(unsigned index,NativePcmAudio& out,std::string& error)const{
    if(!impl_){error="Speech PCM requires an owned scene";return false;}
    return impl_->audio.decode_native_speech_one_shot(index,out,error);
}
bool NativeColdSceneContext::submit_native_speech(unsigned lane,unsigned sample,float volume,NativeSpeechVoiceId& out,std::string& error,bool observer){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Speech preparation requires a current active scene owner";return false;}
    return impl_->audio.submit_native_speech(lane,sample,volume,out,error,observer);
}
bool NativeColdSceneContext::start_native_speech(NativeSpeechVoiceId id,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Speech start requires a current active scene owner";return false;}
    return impl_->audio.start_native_speech(id,error);
}
bool NativeColdSceneContext::pause_native_speech(NativeSpeechVoiceId id,bool paused,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Speech pause requires a current active scene owner";return false;}
    return impl_->audio.pause_native_speech(id,paused,error);
}
bool NativeColdSceneContext::native_speech_snapshot(NativeSpeechVoiceId id,NativeSpeechPlaybackSnapshot& out,std::string& error)const{
    if(!impl_){error="Speech snapshot requires an owned scene";return false;}
    return impl_->audio.native_speech_snapshot(id,out,error);
}
bool NativeColdSceneContext::release_native_speech(NativeSpeechVoiceId id,NativeSpeechReleaseReceipt& out,std::string& error){
    if(!impl_){error="Speech release requires an owned scene";return false;}
    return impl_->audio.release_native_speech(id,out,error);
}
bool NativeColdSceneContext::set_native_audio_master_volume(float volume,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Audio master volume requires a current active scene";return false;}
    return impl_->audio.set_native_master_volume(volume,error);
}
bool NativeColdSceneContext::set_native_audio_options_mix(float volume,bool mono,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Audio options mix requires a current active scene";return false;}
    return impl_->audio.set_native_options_mix(volume,mono,error);
}
NativeAudioDeviceSnapshot NativeColdSceneContext::native_audio_device()const{return impl_?impl_->audio.native_output_device():NativeAudioDeviceSnapshot{};}
bool NativeColdSceneContext::advance_source_main_audio(float volume,bool mono,bool paused,std::string& error,OwnedProcessFrameBudget* current_process){
    if(!impl_){error="Source Main audio world unavailable";return false;}
    NativeSourceAudioRuntimeSnapshot result;return impl_->audio.advance_source_main_audio(volume,mono,paused,result,error,current_process);
}
bool NativeColdSceneContext::enqueue_source_audio_option(const AudioOptionsEntryCall& call,AudioOptionsEntryReceipt& out,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Source options needs current active scene";return false;}
    return impl_->audio.enqueue_source_audio_option(call,out,error);
}
bool NativeColdSceneContext::enqueue_source_audio_pause(bool paused,std::string& error,const std::filesystem::path& fixture){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Source game pause needs current active scene";return false;}
    AudioGroupPauseReceipt receipt;return impl_->audio.enqueue_source_audio_pause(paused,receipt,error,fixture);
}
bool NativeColdSceneContext::shutdown_source_main_audio(NativeAudioShutdownReceipt& out,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Source shutdown needs current active scene";return false;}
    return impl_->audio.shutdown_source_main_audio(out,error);
}
bool NativeColdSceneContext::inspect_source_retirement(NativeSourceRetirementReceipt& out,std::string& error)const{
    if(!impl_||impl_->native_retired){error="Source retirement requires the explicit owned prior scene";return false;}
    return impl_->audio.inspect_source_retirement(out,error);
}
bool NativeColdSceneContext::inherit_source_master(const NativeColdSceneContext& prior,const NativeSourceRetirementReceipt& receipt,std::string& error){
    if(!impl_||!prior.impl_||impl_->native_retired||prior.impl_->native_retired){error="Source master transfer requires explicit distinct scene owners";return false;}
    return impl_->audio.inherit_source_master(prior.impl_->audio,receipt,error);
}
bool NativeColdSceneContext::pause_source_platform_audio(bool paused,std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Source platform pause needs active current scene";return false;}
    return impl_->audio.pause_source_platform_audio(paused,error);
}
bool NativeColdSceneContext::source_audio_runtime_snapshot(NativeSourceAudioRuntimeSnapshot& out,std::string& error)const{
    if(!impl_){error="Source runtime snapshot needs current scene";return false;}
    return impl_->audio.source_audio_runtime_snapshot(out,error);
}
bool NativeColdSceneContext::source_audio_output_snapshot(NativeSourceAudioOutputSnapshot& out,std::string& error)const{
    if(!impl_){error="Source output snapshot needs current scene";return false;}
    return impl_->audio.source_audio_frame_output_snapshot(out,error);
}
bool NativeColdSceneContext::sync_native_music(float volume,bool mono,bool paused,std::string& error,float effects_volume){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Native music requires a current active scene";return false;}
    return impl_->audio.sync_native_streams(impl_->stream_gains,volume,mono,paused,error,effects_volume);
}
bool NativeColdSceneContext::sync_native_effects(float volume,bool mono,bool paused,std::string& error){
    if(!impl_){error="Native effects need a scene";return false;}
    std::vector<std::tuple<std::uint64_t,std::uint32_t,std::uint32_t,std::int32_t>> ended;
    if(!impl_->audio.sync_native_effects(impl_->front_end_sounds,impl_->effect_gains,volume,mono,paused,error,&ended))return false;
    // Item 82: a one-shot that ended naturally completes its (latest) request; the next actor pass applies the 3684C B8 store.
    for(const auto& e:ended)for(auto& r:impl_->front_end_sounds)
        if(r.quantum_sequence==std::get<0>(e)&&r.slot==std::get<1>(e)&&r.manager==std::get<2>(e)&&r.raw_id==std::get<3>(e))r.completed=true;
    return true;
}
bool NativeColdSceneContext::play_native_menu_effect(unsigned kind,float gain,float volume,bool mono,std::string& error){
    if(!impl_){error="Menu effect needs a scene";return false;}
    return impl_->audio.play_native_menu_effect(kind,gain,volume,mono,error);
}
NativeEffectsSnapshot NativeColdSceneContext::native_effects()const{
    return impl_?impl_->audio.native_effects():NativeEffectsSnapshot{};
}
NativeMusicSnapshot NativeColdSceneContext::native_music()const{return impl_?impl_->audio.native_music():NativeMusicSnapshot{};}
bool NativeColdSceneContext::inspect_native_speech_retirement(NativeSpeechRetirementReceipt& out,std::string& error)const{
    if(!impl_){error="Speech retirement requires an owned scene";return false;}
    return impl_->audio.inspect_native_speech_retirement(out,error);
}
bool NativeColdSceneContext::inherit_native_speech_master(const NativeColdSceneContext& prior,const NativeSpeechRetirementReceipt& receipt,std::string& error){
    if(!impl_||!prior.impl_||impl_->native_retired||prior.impl_->native_retired){error="Speech master inheritance requires two current scene owners";return false;}
    return impl_->audio.inherit_native_speech_master(prior.impl_->audio,receipt,error);
}
bool NativeColdSceneContext::enable_native_text_speech(bool observer,std::string& error){
    if(!impl_||impl_->native_retired){error="Text speech enable requires a current loaded owner";return false;}
    return impl_->text_speech.enable(impl_->audio,observer,error);
}
bool NativeColdSceneContext::capture_native_text_speech(std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Text speech capture requires active current scene";return false;}
    return impl_->text_speech.capture(impl_->audio,error);
}
bool NativeColdSceneContext::publish_native_text_speech(std::string& error){
    if(!impl_||impl_->native_retired||impl_->resource_only){error="Text speech publication requires active current scene";return false;}
    return impl_->text_speech.publish(impl_->audio,impl_->entry.filename.c_str(),error);
}
bool NativeColdSceneContext::pause_native_text_speech(bool paused,std::string& error){
    if(!impl_||impl_->native_retired){error="Text speech pause requires current owner";return false;}
    return impl_->text_speech.pause(impl_->audio,paused,error);
}
bool NativeColdSceneContext::stop_native_text_speech(std::string& error){
    if(!impl_){error="Text speech stop requires owned scene";return false;}
    if(!impl_->text_speech.stop(impl_->audio,impl_->entry.filename.c_str(),error))return false;
    for(auto* window:{&impl_->dialogue_window,&impl_->narration_window}){ // r607 item 214: 4A704 stream close stops the voice model too
        window->voice_active=false;window->speech_id=-1;window->voice_frames_left=0;window->native_voice_revision=0;
    }
    return true;
}
NativeTextSpeechStatus NativeColdSceneContext::native_text_speech_status()const{
    return impl_?impl_->text_speech.status(impl_->audio):NativeTextSpeechStatus{};
}
bool NativeColdSceneContext::load(const std::filesystem::path& gam,const std::filesystem::path& archive,
    const std::filesystem::path& wad,const NativeColdSceneInputs& input,RendererD3D11& renderer,std::string& error){
    return load_impl(gam,archive,wad,input,false,renderer,error);
}
bool NativeColdSceneContext::load_new_game(const std::filesystem::path& gam,const std::filesystem::path& archive,
    const NativeColdSceneInputs& input,const SelectedSaveSlots& slots,const SelectedSaveStartupCall& call,
    RendererD3D11& renderer,std::string& error){
    error.clear();
    if(impl_||!input.language.mode_known||input.language.mode!=3||!input.finish.mode_known||input.finish.mode!=3){
        error="Native new-game caller must select qualified mode3";return false;
    }
    SelectedProgressResetProfile profile;SelectedProgressImage reset;
    SelectedSaveSlots nextSlots;SelectedSaveStartupResult receipt;
    if(!prepare_selected_progress_reset(gam,profile,error)||
       !execute_selected_save_new_game(profile,call,input.progress,slots,reset,nextSlots,receipt,error))return false;
    auto qualified=input;qualified.progress=reset;
    qualified.finish.arguments={reset.primary[1],reset.primary[2],
        std::uint32_t(reset.primary[4])|(std::uint32_t(reset.primary[5])<<8),reset.primary[3]};
    qualified.finish.arguments_known=true;
    qualified.texture.mode_known=true;qualified.texture.mode=3;
    SceneLoaderEntryProfile entryProfile;SceneLoaderEntryResult entry;
    if(!prepare_scene_loader_entry(gam,entryProfile,error)||
       !execute_scene_loader_entry(entryProfile,qualified.finish.arguments,entry,error))return false;
    qualified.texture.special_scene_known=true;qualified.texture.special_scene=entry.special_scene;
    // The private raw-reset path can only be entered after executing3407C.
    // Keep reset.observed=false; original loader reads raw known save bytes.
    if(!load_impl(gam,archive,archive/entry.filename,qualified,true,renderer,error))return false;
    impl_->save_slots=nextSlots;impl_->startup_reset=receipt;
    return true;
}
bool NativeColdSceneContext::load_impl(const std::filesystem::path& gam,const std::filesystem::path& archive,
    const std::filesystem::path& wad,const NativeColdSceneInputs& input,bool freshReset,RendererD3D11& renderer,std::string& e,bool resourceCandidate,const char** resourceStage,bool savedGame,NativeSceneResourceInitializationProof* resourceProof){
    e.clear();
    if(resourceStage)*resourceStage="source admission";
    const bool prepared=impl_&&impl_->common_prepared;
    const bool acceptedScene=(resourceCandidate&&!freshReset&&(input.language.mode==3||input.language.mode==4))||(!freshReset&&wad.filename()==L"T1L1M001.WAD"&&input.language.mode==4&&
        input.finish.arguments==std::array<std::uint32_t,4>{1,1,1,0})||
        (savedGame&&freshReset&&(input.language.mode==3||(input.language.mode==6&&wad.filename()==L"T1I0M000.WAD")))||
        (freshReset&&wad.filename()==L"T1L1M007.WAD"&&input.language.mode==3&&
         input.finish.arguments==std::array<std::uint32_t,4>{1,1,7,0});
    if((impl_&&!prepared)||!acceptedScene||!input.heap.observed||!input.heap.base_word_observed||
       input.heap.source_address!=0x10750||input.heap.generation!=1||input.heap.sequence!=1||
       !input.language.mode_known||!input.language.selector_known||!input.language.load_gate_known||
       input.language.selector>2||input.language.load_gate!=(prepared?1:2)||
       !input.texture.mode_known||!input.texture.special_scene_known||input.texture.mode!=input.language.mode||
       input.texture.special_scene>1||!input.colour.color_observed||input.colour.color_coordinate!=0x77808||
       !input.finish.mode_known||!input.finish.arguments_known||input.finish.mode!=input.language.mode||
       (!freshReset&&!input.progress.observed)||!input.progress.generation){
        e="Native cold scene requires current qualified first-scene startup inputs";
        return false;
    }
    try {
        if(!std::filesystem::equivalent(wad.parent_path(),archive)){
            e="Native cold scene language/archive directory binding differs";return false;
        }
        if(prepared&&(!resourceCandidate||freshReset||savedGame||!impl_->common_from_owner||
           impl_->source_gam!=gam||impl_->stream.snapshot().generation||!impl_->common_preparation_sequence)){
            e="Prepared17754 requires its unused same-source common resource owner";return false;
        }
        auto n=prepared?std::move(impl_):std::make_unique<Impl>();
        n->progress=input.progress;n->world_text=input.world_text;n->resource_only=resourceCandidate;
        SceneLoaderEntryProfile ep;
        if(!prepare_scene_loader_entry(gam,ep,e)||
           !execute_scene_loader_entry(ep,input.finish.arguments,n->entry,e))return false;
        if(wad.filename()!=std::filesystem::path(n->entry.filename)||
           input.texture.special_scene!=n->entry.special_scene){
            e="Native scene entry filename/special-scene caller binding differs";return false;
        }
        if(resourceStage)*resourceStage="source profiles";
        SelectedWadStreamProfile wp;
        TpsxLoadPrefixProfile tp;FinuLoadPrefixProfile fp;XsplLoadProfile xp;
        DpsxLoadPrefixProfile dp;SceneMarkerHelperProfile mp;SceneAudioControlProfile ap;
        if(!prepare_selected_wad_stream(gam,wp,e)||!prepare_tpsx_load_prefix(gam,tp,e)||
           !prepare_finu_load_prefix(gam,fp,e)||!prepare_xspl_load(gam,xp,e)||
           !prepare_dpsx_load_prefix(gam,dp,e)||!prepare_scene_marker_helper(gam,mp,e)||
           !prepare_scene_audio_control(gam,ap,e))return false;
        if(!prepared&&!n->prepare_common_resources(gam,archive,input,renderer,nullptr,resourceStage,e))return false;
        n->common_prepared=false; // Consume this exact state once, before17754 archive work.
        const auto& lc=input.language;
        if(resourceStage)*resourceStage="WAD open/dispatch";
        if(!open_selected_wad_stream(wp,wad,1,n->sequence(),128ull*1024*1024,n->heap,n->stream,e))return false;
        renderer.retire_source_loading_scene(); // actual new archive supersedes prior loading borrows,all modes
        std::vector<NativeLoadingProcessWrite> loadingWrites;
        for(const auto& w:n->entry.writes)if(w.address==0x79190||w.address==0x7918c)loadingWrites.push_back({w.pc,w.address,w.value,w.width});
        if(!renderer.consume_source_loading_producer(NativeLoadingProducer::ArchiveEntry,loadingWrites,e))return false;
        if(!begin_dpsx_previous_waypoint_from_fresh_stream(dp,n->sequence(),n->stream,n->heap,n->previous,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        {   // Presentation only: PC wording beside the exact original heap; absent/refused file keeps original wording.
            std::string pcError;load_native_pc_text(default_native_pc_text_path(archive),n->language.snapshot().strings,n->pc_text,pcError);}
        if(resourceStage)*resourceStage="TPSX decode/GPU publication";
        auto tc=input.texture;tc.special_scene=n->entry.special_scene;tc.generation=tc.heap_generation=1;tc.sequence=n->sequence();
        if(!execute_tpsx_load_prefix_from_stream(tp,tc,n->stream,n->heap,n->texture,e)||
           !continue_tpsx_image_decode(tp,n->sequence(),n->heap,n->texture,e)||
           !publish_tpsx_gpu_image(tp,n->sequence(),renderer,n->heap,n->texture,e))return false;
        loadingWrites.clear();for(const auto& w:n->texture.snapshot().writes)if(w.address==0x7918c)loadingWrites.push_back({w.source_pc,w.address,w.value,4});
        if(!renderer.consume_source_loading_producer(NativeLoadingProducer::TPSX,loadingWrites,e))return false;
        if(resourceStage)*resourceStage="TPSX label/rewind/SPSX metadata";
        TpsxLabelCall label;label.observed=label.mode_known=label.slot27_observed=true;
        label.source_address=0x182AC;label.save_base=0x82420;label.mode=lc.mode;
        label.slot27_pointer=n->language.snapshot().pointers[27];label.sequence=n->sequence();
        TpsxLabelContinuationResult labelResult;
        if(!continue_tpsx_label_and_rewind(tp,label,renderer,n->language,n->heap,n->texture,n->progress,labelResult,e)||
           !complete_selected_wad_tpsx(wp,n->sequence(),n->heap,n->texture,n->stream,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e)||
           !n->audio.load_native_bank_metadata(n->stream,n->heap,e)||!n->audio.upload_native_first_bank(e))return false;
        loadingWrites.clear();for(const auto& w:n->audio.snapshot().bank_prefix.writes)if(w.coordinate==0x7918c)loadingWrites.push_back({w.source_address,w.coordinate,w.value,w.width});
        if(!renderer.consume_source_loading_producer(NativeLoadingProducer::SPSX,loadingWrites,e))return false;
        if(resourceStage)*resourceStage="SPSX bank uploads";
        const auto& bank=n->audio.snapshot();
        if(bank.first_bank_upload.index==1&&bank.bank_prefix.original_layout.banks[1].source_upload_called&&
           !n->audio.upload_native_second_bank(e))return false;
        if(!n->audio.finish_native_bank_loading(n->heap,e)||
           !n->audio.complete_native_bank_stream(n->stream,n->heap,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e)||
           !execute_finu_load_prefix_from_stream(fp,1,n->sequence(),64ull*1024*1024,n->stream,n->heap,n->font,e)||
           !initialize_finu_glyph_cache(fp,n->sequence(),n->heap,n->font,e)||
           !publish_finu_cache_palette(fp,n->sequence(),renderer,n->texture,n->heap,n->font,e)||
           !initialize_finu_glyph_metadata(fp,n->sequence(),n->heap,n->font,e)||
           !upload_finu_icons(fp,n->sequence(),renderer,n->texture,n->heap,n->font,e)||
           !complete_finu_resource(fp,n->sequence(),renderer,n->texture,n->heap,n->stream,n->font,e))return false;
        loadingWrites.clear();for(const auto& w:n->font.snapshot().writes)if(w.coordinate==0x79190)loadingWrites.push_back({w.pc,w.coordinate,w.value,w.width});
        if(!loadingWrites.empty()&&!renderer.consume_source_loading_producer(NativeLoadingProducer::FINU,loadingWrites,e))return false;
        if((lc.mode==3||lc.mode==4)&&renderer.source_graphics_sdk()){
            const auto& font=n->font.snapshot();const std::array<FinuWrite,3> expected{{{0x17e3c,0x78e90,0x1ed800,4},{0x17e44,0x78e94,0x1eb000,4},{0x17e48,0x79190,1,4}}};
            std::size_t at=0;for(const auto& w:font.writes)if(w.pc==expected[at].pc&&w.coordinate==expected[at].coordinate&&w.width==4&&w.value==expected[at].value){if(++at==expected.size())break;}
            if(at!=expected.size()||!font.handler_returned){e="Loading borrow needs actual ordered FINU17E3C/17E44/17E48 return";return false;}
            auto state=std::make_shared<NativeLoadingSceneLease::State>();state->thread=std::this_thread::get_id();state->font=&n->font;state->texture=&n->texture;
            state->heap=&n->heap;state->stream=&n->stream;state->scene=&n->scene;state->language=&n->language;
            state->snapshot.device=renderer.source_graphics_sdk()->device_identity;state->snapshot.mode=lc.mode;
            state->snapshot.process_archive=renderer.source_loading_process().archives;
            state->consumer=n.get();
            state->prepare=[](void* owner,const FinuLoadPrefixSnapshot& fontAfter,const TpsxImage& imageAfter,const OwnedNativeTpsxGpuImage& gpuAfter,const NativePacketStorageSnapshot& packets,NativeLoadingSceneLease::ResourcePublication& publication,std::string& error){
                auto& current=*static_cast<Impl*>(owner);const auto sequence=current.sequence();
                if(!sequence||sequence<=current.font.snapshot().last_sequence||sequence<=current.texture.snapshot().last_sequence){error="Loading font publication sequence exhausted";return false;}
                publication.font=current.font;publication.texture=current.texture;publication.packets=packets;
                auto& font=NativeFinuRuntimeAccess::font(publication.font);font=fontAfter;font.last_sequence=sequence;
                auto& texture=NativeFinuRuntimeAccess::texture(publication.texture);texture.image=imageAfter;texture.gpu_image=gpuAfter;texture.last_sequence=sequence;
                return true;
            };
            state->accept=[](void* owner,NativeLoadingSceneLease::ResourcePublication&& publication)noexcept{
                auto& current=*static_cast<Impl*>(owner);current.font=std::move(publication.font);current.texture=std::move(publication.texture);
                auto& loading=*current.loading_scene.state;loading.temporary_packets=std::move(publication.packets);
                loading.snapshot.font_sequence=current.font.snapshot().last_sequence;loading.texture_sequence=current.texture.snapshot().last_sequence;
                loading.snapshot.texture_identity=current.texture.snapshot().gpu_image.snapshot().identity;
            };
            // Native bounded backing for FINU's FIXED coordinates,not a13B50
            // heap allocation or a claim about the original arena capacity.
            if(!n->heap.snapshot().known||n->heap.snapshot().frontier>0x1eb000){e="Loading temporary buffers overlap current native heap";return false;}
            state->snapshot.temporary_bytes_each=4096;state->temporary_packets.allocated=true;state->temporary_packets.revision=1;
            state->temporary_packets.heap_generation=n->heap.snapshot().generation;
            for(unsigned i=0;i<2;++i){auto& buffer=state->temporary_packets.buffers[i];buffer.base=i?0x1eb000:0x1ed800;buffer.bytes.resize(4096);buffer.known.resize(4096);}
            state->snapshot.FINU_enable_write_observed=true;state->snapshot.temporary_packet_bases={0x1ed800,0x1eb000};n->loading_scene.state=std::move(state);
        }
        std::size_t loadingDpsxWrites=0;
        bool loadingMarkerObserved=false;
        const auto observeLoading=[&](bool returned=false){
            const auto& produced=n->scene.snapshot().writes;if(loadingDpsxWrites>produced.size()){e="Loading DPSX journal shrank";return false;}
            loadingWrites.clear();for(std::size_t i=loadingDpsxWrites;i<produced.size();++i){const auto& w=produced[i];if(w.coordinate==0x7918c)loadingWrites.push_back({w.pc,w.coordinate,w.value,w.width});}
            if(!loadingWrites.empty()&&!renderer.consume_source_loading_producer(NativeLoadingProducer::DPSX,loadingWrites,e))return false;
            loadingDpsxWrites=produced.size();
            if(!loadingMarkerObserved&&n->scene.scene_marker().snapshot().known){
                if(!renderer.consume_source_loading_ordering_scene(n->scene,true,e))return false;
                loadingMarkerObserved=true;
            }
            auto state=n->loading_scene.state;if(!state)return true;
            const auto& dpsx=n->scene.snapshot();if(state->consumed_dpsx_writes>dpsx.writes.size()||state->snapshot.revision==UINT64_MAX){e="Loading producer journal/revision invalid";return false;}
            auto next=state->snapshot;
            for(std::size_t i=state->consumed_dpsx_writes;i<dpsx.writes.size();++i){const auto& w=dpsx.writes[i];if(w.coordinate!=0x7918c)continue;
                const std::array<std::array<unsigned,2>,7> known{{{{0x183dc,12}},{{0x18414,24}},{{0x184c0,36}},{{0x18684,60}},{{0x186cc,72}},{{0x18794,84}},{{0x18e68,100}}}};
                bool matched=false;for(const auto& pair:known)matched|=w.pc==pair[0]&&w.value==pair[1]&&w.width==4;
                if(!matched){e="Loading DPSX progress requires its actual qualified writer";return false;}
                next.last_dpsx_progress_known=true;next.last_dpsx_progress=w.value;next.last_dpsx_progress_pc=w.pc;
            }
            next.loader_returned=returned;next.font_sequence=n->font.snapshot().last_sequence;next.heap_sequence=n->heap.snapshot().last_sequence;next.heap_frontier=n->heap.snapshot().frontier;next.stream_sequence=n->stream.snapshot().last_sequence;++next.revision;
            next.font_payload_coordinate=n->font.snapshot().payload.coordinate;next.texture_identity=n->texture.snapshot().gpu_image.snapshot().identity;
            next.string82_pointer=n->language.snapshot().pointers[82];next.string82_units=std::uint32_t(n->language.snapshot().strings.entries[82].glyphs.size());
            state->snapshot=next;state->consumed_dpsx_writes=dpsx.writes.size();state->texture_sequence=n->texture.snapshot().last_sequence;state->scene_sequence=dpsx.last_sequence;state->language_sequence=n->language.snapshot().last_sequence;
            NativeLoadingSceneLease lease;lease.state_=state;lease.revision_=next.revision;
            if(!renderer.observe_source_loading_scene(lease,e))return false;
            if(renderer.source_loading_process().native_loading_callbacks_enabled)return renderer.service_source_loading_callbacks(gam,e);
            return true;
        };
        if(!observeLoading()||!dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        if(resourceStage)*resourceStage="XSPS strings";
        XsplLoadCall sc;sc.selector_observed=true;sc.selector_source=0x1964C;sc.selector=lc.selector;
        sc.generation=1;sc.sequence=n->sequence();sc.max_owned_bytes=64u*1024*1024;
        if(!execute_xspl_from_stream(xp,sc,n->stream,n->heap,n->strings,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        if(resourceStage)*resourceStage="DPSX models";
        auto dc=input.colour;dc.generation=1;dc.sequence=n->sequence();
        if(!execute_dpsx_model_prefix_from_stream(dp,dc,n->stream,n->heap,n->scene,e))return false;
        if(!renderer.consume_source_loading_ordering_scene(n->scene,false,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX animations";
        DpsxAnimationCall ac;ac.generation=2;ac.sequence=n->sequence();ac.max_steps=10000000;
        if(!execute_dpsx_animations_from_stream(dp,ac,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX terrain";
        DpsxTerrainCall terrain;terrain.generation=3;terrain.sequence=n->sequence();terrain.max_steps=10000000;
        if(!execute_dpsx_terrain_from_stream(dp,terrain,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX map";
        DpsxMapCall map;map.generation=4;map.sequence=n->sequence();map.max_steps=10000000;map.max_aux_bytes=2u*1024*1024;
        if(!execute_dpsx_map_from_stream(dp,map,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        if(!n->scene.snapshot().map.present){e="Native first-scene map unexpectedly absent";return false;}
        if(resourceStage)*resourceStage="DPSX doors";
        DpsxDoorCall door;door.generation=5;door.sequence=n->sequence();door.max_steps=1000000;
        if(!execute_dpsx_doors_from_stream(dp,door,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX scene markers";
        for(auto phase:{DpsxSceneMarkerPhase::Begin,DpsxSceneMarkerPhase::Color,
                       DpsxSceneMarkerPhase::Audio,DpsxSceneMarkerPhase::ResourceBranch}){
            DpsxSceneMarkerCall c;c.phase=phase;c.generation=n->scene.snapshot().generation;c.sequence=n->sequence();
            if(!execute_dpsx_scene_marker_from_stream(dp,mp,ap,c,n->audio,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        }
        if(!n->scene.snapshot().scene_helper_returned&&n->scene.snapshot().next_source_address==0x46810){
            if(resourceStage)*resourceStage="DPSX scene resource46810";
            if(!prepare_native_resource_asl(gam,n->resource_asl,e))return false;
            if(!complete_dpsx_scene_resource_native(gam,dp,mp,n->sequence(),renderer,n->heap,n->resource_buffers,n->stream,n->texture,n->scene,n->resource_program,n->resource_initialization,e))return false;
            if(!n->scene.snapshot().scene_helper_returned||n->scene.snapshot().next_source_address!=0x18A50){e="Scene resource 46810 return boundary differs";return false;}
        }
        if(resourceProof){resourceProof->initialization=n->resource_initialization;resourceProof->program=n->resource_program.snapshot();resourceProof->image=n->texture.snapshot().image;resourceProof->gpu=n->texture.snapshot().gpu_image;resourceProof->reached=true;}
        if(resourceStage)*resourceStage="DPSX waypoints";
        DpsxWaypointTablesCall way;way.generation=n->scene.snapshot().generation+1;way.sequence=n->sequence();way.max_steps=1000000;
        if(!execute_dpsx_waypoint_tables_from_stream(dp,way,n->stream,n->heap,n->scene,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX actor links";
        DpsxActorLinksCall links;links.generation=n->scene.snapshot().generation+1;links.sequence=n->sequence();links.max_steps=1000000;
        if(!execute_dpsx_actor_links_from_stream(dp,links,n->stream,n->heap,n->previous,n->scene,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX tail streams";
        DpsxTailStreamsCall tail;tail.generation=n->scene.snapshot().generation+1;tail.sequence=n->sequence();tail.max_steps=1000000;
        DpsxTailStreamsReceipt tailResult;
        if(!execute_dpsx_tail_streams_from_stream(dp,tail,n->stream,n->heap,n->previous,n->scene,tailResult,e))return false;
        if(!observeLoading())return false;
        if(resourceStage)*resourceStage="DPSX bank streams";
        DpsxBankStreamsCall bc;bc.generation=n->scene.snapshot().generation+1;bc.sequence=n->sequence();
        DpsxBankStreamsReceipt bankResult;
        if(!execute_dpsx_bank_streams_owned(dp,bc,n->audio,n->stream,n->heap,n->scene,bankResult,n->group,e))return false;
        if(!observeLoading())return false;
        if(n->scene.snapshot().next_source_address==0x4D69C){
            NativeSceneGroupBindingReceipt groupResult;
            if(!n->audio.execute_loaded_scene_group_binding(n->scene.snapshot().generation+1,n->sequence(),
                n->stream,n->heap,n->scene,n->group,groupResult,e))return false;
        }
        if(resourceStage)*resourceStage="DPSX tail pool";
        DpsxTailPoolCall pool;pool.generation=n->scene.snapshot().generation+1;pool.sequence=n->sequence();pool.max_pool_bytes=0x200000;
        if(!execute_dpsx_tail_pool_from_stream(dp,pool,n->stream,n->heap,n->scene,n->pool,e))return false;
        if(!observeLoading())return false;
        if(n->scene.snapshot().next_source_address!=0x17A1C||n->stream.snapshot().pending||
           n->audio.snapshot().device.voices_ever_submitted){e="Native cold scene completion boundary differs";return false;}
        if(resourceStage)*resourceStage="TROP profiles/dispatch";
        TropLoadProfile tr;SceneFinishProfile fr;
        if(!prepare_trop_load(gam,tr,e)||!prepare_scene_finish(gam,archive/"REFLECT.DAT",fr,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        if(resourceStage)*resourceStage="TROP/END";
        TropLoadCall tc2;tc2.generation=1;tc2.sequence=n->sequence();tc2.max_chunk_bytes=64u*1024*1024;tc2.max_records=1000000;
        if(!execute_trop_from_stream(tr,tc2,n->stream,n->heap,n->trop,e)||
           !dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        if(n->stream.snapshot().payload_bytes){
            NativeSceneEndReceipt end;
            if(!n->audio.complete_loaded_scene_end(1,n->sequence(),1000000,n->trop,n->heap,n->stream,end,e))return false;
            loadingWrites.clear();for(const auto& w:end.writes)if(w.coordinate==0x7918c)loadingWrites.push_back({w.pc,w.coordinate,w.value,w.width});
            if(!end.known||!renderer.consume_source_loading_producer(NativeLoadingProducer::END,loadingWrites,e))return false;
        }else{
            ZeroEndReceipt end;
            if(!execute_zero_end_from_stream(tr,1,n->sequence(),n->trop,n->heap,n->stream,end,e))return false;
            const auto& w=end.progress_write;loadingWrites={{w.pc,w.coordinate,w.value,4}};
            if(!end.known||!renderer.consume_source_loading_producer(NativeLoadingProducer::END,loadingWrites,e))return false;
        }
        if(!dispatch_selected_wad_section(wp,n->sequence(),n->heap,n->stream,e))return false;
        if(resourceStage)*resourceStage="postloop cells";
        ScenePostloopCall post;post.generation=1;post.sequence=n->sequence();post.max_bytes=post.max_steps=2000000;
        if(!execute_scene_postloop_cells(tr,post,n->scene,n->previous,n->trop,n->stream,n->heap,n->cells,e))return false;
        if(resourceStage)*resourceStage="finish1933C..19414";
        auto finish=input.finish;finish.generation=1;finish.sequence=n->sequence();
        if(!finish_scene_loader(fr,finish,n->scene,n->cells,n->stream,n->heap,n->progress,renderer,n->finished,e))return false;
        if(!n->audio.bind_finished_scene_heap(n->stream,n->heap,n->finished,e))return false;
        if(!n->finished.snapshot().returned||n->stream.snapshot().next_source_address||
           !n->audio.loaded_scene_finished()||!n->audio.matches_loaded_scene_stream(n->stream,n->heap)){
            e="Native joined late-loader/shared audio boundary differs";return false;
        }
        if(!observeLoading(true))return false;
        if(input.language.mode==3&&renderer.source_loading_process().native_loading_callbacks_enabled){
            if(n->finished.snapshot().sequence==UINT64_MAX){e="Postloader heap sequence exhausted";return false;}
            const auto heapReturnSequence=std::max(n->sequence(),n->finished.snapshot().sequence+1);
            if(!renderer.accept_source_loading_scene_return(gam,n->heap,n->finished.snapshot(),input.finish.arguments,heapReturnSequence,e))return false;
            n->loading_caller=renderer.source_loading_caller();
        }
        n->source_gam=gam;n->source_wad=wad;
        impl_=std::move(n);if(resourceStage)*resourceStage="resources complete19410";return true;
    }catch(const std::exception& ex){e=ex.what();return false;}
}
}

namespace hp1native {
const NativeSceneTransitionReceipt* NativeColdSceneContext::scene_transition_request()const noexcept{return impl_&&impl_->transition_request.handler_effects_complete?&impl_->transition_request:nullptr;}
const NativeSceneTransitionGlobals* NativeColdSceneContext::scene_transition_globals()const noexcept{return impl_&&impl_->transition_globals.generation?&impl_->transition_globals:nullptr;}
}

namespace hp1native {
bool NativeColdSceneContext::advance_scene_transition_presentation(std::uint64_t sequence,NativeSceneFadeReceipt& out,std::string& error,NativeSourceViewState* sourceView,RendererD3D11* gpu){
    if(gpu){error="GPU black fade belongs to10710 CPU prefix,not late presentation";return false;}
    if(sourceView&&(!impl_||!sourceView->known||!sourceView->projection.known||sourceView->sequence>sequence||
       !impl_->primary_input.known||sourceView->process_id!=impl_->primary_input.owner)){
        error="Fade projection requires current borrowed SAME process view";return false;
    }
    const auto publishProjection=[&](const NativeSceneFadeReceipt& receipt){
        if(sourceView&&receipt.projection_restored){restore_native_projection_h(sourceView->projection,receipt.restored_projection_h);sourceView->sequence=sequence;}
    };
    const auto publish=[&](const NativeSceneTransitionGlobals& next,const NativeSceneFadeReceipt& receipt){
        impl_->transition_globals=next;publishProjection(receipt);out=receipt;error.clear();return true;
    };

    if(impl_&&!impl_->native_retired&&!impl_->transition_request.handler_effects_complete&&
       impl_->transition_globals.callback_known&&native_scene_fade_in_callback(impl_->transition_globals.callback_789cc)&&
       !impl_->frame_prefix.active&&!impl_->post_actor.active&&impl_->frame_prefix.next_source_pc==0x27748&&
       impl_->post_actor.next_source_pc==0x27748&&sequence>=impl_->sequence()){
        NativeSceneEntryFadeProfile profile;NativeSceneTransitionGlobals next;NativeSceneFadeReceipt receipt;
        if(!prepare_native_scene_entry_fade(impl_->source_gam,profile,error)||
           !step_native_scene_entry_fade(profile,impl_->progress.generation,sequence,impl_->transition_globals,true,sourceView==nullptr,next,receipt,error))return false;
        return publish(next,receipt);
    }
    if(!impl_||impl_->native_retired||!impl_->transition_request.handler_effects_complete||impl_->frame_prefix.active||impl_->post_actor.active||
       impl_->frame_prefix.next_source_pc!=0x27748||impl_->post_actor.next_source_pc!=0x27748||sequence<impl_->sequence()){
        error="Scene fade presentation requires completed current world frame and pending owned request";return false;
    }
    NativeSceneTransitionGlobals next;NativeSceneFadeReceipt receipt;
    if(!step_native_scene_fade(impl_->transition_fade_profile,impl_->progress.generation,sequence,impl_->transition_globals,true,
        (sourceView?false:impl_->transition_request.native_projection_policy),next,receipt,error))return false;
    return publish(next,receipt);
}
// r607 item 127: 0x28C9C (iris close): BD8 == 0 -> BDC += BE0; 2*BE0 + 256 < BDC (signed) -> 28760: BD8 := 1, GTE H := BE4 (the
// callback stays: the screen stays closed until FA). 0x29088 (iris open): BDC -= BE0; !(-2*BE0 < BDC) -> 28740: BD8 := 1,
// 789CC := 0, GTE H := BE4. fade[0..3] = BD8 / BDC / BE0 / BE4. NATIVE POLICY (presentation only): the iris mask quads the two
// callbacks build (sin/cos table 6C940, centre (256,120)) are not drawn and H is unchanged (F9/FA stored the current H).
bool NativeColdSceneContext::advance_iris_presentation(std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired){error="Iris presentation requires the live scene";return false;}
    auto next=impl_->transition_globals;
    // r607 item 215: 0x2A178 (F9 case 15) / 0x2A1E0 (FA case 16) run the same scalar flows as 0x28C9C / 0x29088 (draw 2945C).
    // r607 item 221: 0x2879C (F9 case 1 / 3 without a 201) = the same close flow (draw 284F4 = fade quad).
    if(!next.callback_known||(next.callback_789cc!=0x28c9cu&&next.callback_789cc!=0x29088u&&next.callback_789cc!=0x2a178u&&next.callback_789cc!=0x2a1e0u&&next.callback_789cc!=0x2879cu)){error="Iris presentation requires callback 0x28C9C / 0x29088 / 0x2A178 / 0x2A1E0 / 0x2879C";return false;}
    if(!next.fade_known[0]||!next.fade_known[1]||!next.fade_known[2]){error="Iris presentation BD8/BDC/BE0 unknown";return false;}
    if(sequence<=next.last_sequence){error="Iris presentation order differs";return false;}
    const auto be0=std::int32_t(next.fade[2]);
    if(next.callback_789cc==0x28c9cu||next.callback_789cc==0x2a178u||next.callback_789cc==0x2879cu){
        if(!next.fade[0])next.fade[1]=std::uint32_t(std::int32_t(next.fade[1])+be0);
        if(2*be0+256<std::int32_t(next.fade[1]))next.fade[0]=1;
    }else{
        next.fade[1]=std::uint32_t(std::int32_t(next.fade[1])-be0);
        if(!(-2*be0<std::int32_t(next.fade[1]))){next.fade[0]=1;next.callback_789cc=0;}
    }
    next.last_sequence=sequence;impl_->transition_globals=next;error.clear();return true;
}
bool NativeColdSceneContext::scene_transition_fade_ready()const noexcept{
    return impl_&&!impl_->native_retired&&impl_->transition_request.handler_effects_complete&&impl_->transition_globals.fade_known[0]==1&&impl_->transition_globals.fade[0]!=0;
}
bool NativeColdSceneContext::preview_pending_scene_entry(const std::filesystem::path& gam,SceneLoaderEntryResult& out,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_->transition_globals.known_78adc||impl_->transition_globals.mode_78adc!=7||
       !impl_->finished.snapshot().returned||(impl_->finished.snapshot().mode!=3&&impl_->finished.snapshot().mode!=4)){
        error="Scene-entry preview needs completed source fade/current mode7 and qualified gameplay mode3/4";return false;
    }
    const auto& raw=impl_->progress;
    for(unsigned at=1;at<=5;++at)if(!raw.primary_known[at]){error="Scene-entry current canonical key unknown";return false;}
    // Original26638..26648: current save bytes, not parsing the previous WAD
    // name or the script's decimal spelling. This is a PREVIEW, not admission
    // across preceding16D58/loading-screen work or scene lifetime teardown.
    SceneLoaderEntryProfile profile;
    if(!prepare_scene_loader_entry(gam,profile,error))return false;
    return execute_scene_loader_entry(profile,{raw.primary[1],raw.primary[2],std::uint32_t(raw.primary[4])|(std::uint32_t(raw.primary[5])<<8),raw.primary[3]},out,error);
}
}

namespace hp1native {
const NativeSceneLoadPreludeReceipt* NativeColdSceneContext::scene_load_preparation()const noexcept{return impl_&&impl_->scene_load_preparation.known?&impl_->scene_load_preparation:nullptr;}
bool NativeColdSceneContext::prepare_requested_common_resources(const NativeColdSceneInputs& platform,
    RendererD3D11& renderer,NativeColdSceneContext& candidate,NativeSourceViewState& view,SourceActorFrameClock& clock,OwnedProcessFrameBudget& process,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_||impl_->native_retired||impl_->scene_load_preparation.known||
       !impl_->scene_heap_boundary.snapshot().reclaimed||&candidate==this||candidate.impl_||
       !impl_->transition_globals.known_78adc||impl_->transition_globals.mode_78adc!=7||
       !impl_->finished.snapshot().returned||impl_->finished.snapshot().mode!=3||
       platform.language.mode!=3||!platform.language.selector_known||platform.language.selector!=impl_->language.snapshot().selector||
       !platform.heap.base_word_observed||(platform.heap.base_word&0x07ffffffu)!=impl_->heap.snapshot().lower||
       !renderer.source_loading_process().native_loading_callbacks_enabled||renderer.source_game_frame_pending()||
       !view.known||!view.projection.known||!view.process_id||!impl_->hud_process_bound||view.process_id!=impl_->hud_state.process||
       !clock.initialized||clock.owner!=view.process_id||!process.snapshot().initialized||
       process.snapshot().process_id!=view.process_id||process.snapshot().step_open||process.snapshot().loop_open||process.snapshot().main_preparation_open){
        error="Common Main preparation requires actual reclaimed mode7 request before16D58 and unused candidate";return false;
    }
    try{
        auto next=std::make_unique<Impl>();next->resource_only=true;next->progress=impl_->progress;
        next->world_text=impl_->world_text;next->source_gam=impl_->source_gam;next->source_wad=impl_->source_wad;
        auto input=platform;input.language.mode=impl_->finished.snapshot().mode;
        input.language.load_gate=impl_->language.snapshot().load_gate;
        input.language.load_gate_known=impl_->language.snapshot().load_gate_known;
        const char* phase="common preparation";
        if(!next->prepare_common_resources(impl_->source_gam,impl_->source_wad.parent_path(),input,renderer,impl_.get(),&phase,error)){
            error=std::string("Main ")+phase+": "+error;return false;
        }
        NativePresentationClockSnapshot sample;
        if(!renderer.sample_source_presentation_clock(sample,error))return false;
        NativeMainCommonTailProfile tailSource;NativeMainCommonTailPlan tail;
        const auto prior=std::max({next->common_preparation_sequence,view.sequence,impl_->sequence()-1,process.snapshot().last_sequence});
        if(prior>=UINT64_MAX-4||!prepare_native_main_common_tail(impl_->source_gam,tailSource,error)||
           !plan_native_main_common_tail(tailSource,prior+1,sample,clock,view.projection,process,tail,error)){
            if(error.empty())error="Main common tail epoch exhausted";
            return false;
        }
        const auto& reset=tail.clock;const auto& projection=tail.projection;
        next->main_actor_clock=reset;next->main_projection=projection;next->main_process_tail=tail.receipt;
        next->common_preparation_sequence=tail.receipt.fresh_sequence;
        next->common_from_owner=impl_.get();next->common_request_sequence=impl_->transition_request.sequence;
        std::printf("SOURCE_COMMON_PREPARATION owner=%u request=%llu common=%llu heap=%u language=%llu buffers=%llu audio_device=%llu mode=3 pending_request=7 before16D58=1 target_not_consumed=1\n",
            impl_->scene_reference_owner,static_cast<unsigned long long>(next->common_request_sequence),
            static_cast<unsigned long long>(next->common_preparation_sequence),next->heap.snapshot().frontier,
            static_cast<unsigned long long>(next->language.snapshot().last_sequence),
            static_cast<unsigned long long>(next->resource_buffers.snapshot().last_sequence),
            static_cast<unsigned long long>(next->audio.snapshot().device.owner));
        // Fixed/no-throw commit to the SAME retained process view. No eye,
        // basis, labels, queue, scene-setup or unrelated words are reset here.
        process=tail.process;clock=reset.after;
        view.projection=projection.after;view.sequence=projection.sequence;
        std::printf("SOURCE_MAIN_ACTOR_CLOCK store=10110 process=%llu sequence=%llu before=%u after=%u visited=%u last_quantum=%llu before16D58=1 initialization_replayed=0\n",
            static_cast<unsigned long long>(reset.process),static_cast<unsigned long long>(reset.sequence),
            reset.before.value,reset.after.value,unsigned(reset.after.visited),static_cast<unsigned long long>(reset.after.last_quantum));
        std::printf("SOURCE_MAIN_PROJECTION call=10118 returned=10120 process=%llu sequence=%llu height=%u old_H=%u old_shadow=%u H=%u shadow=%u camera_reset_replayed=0\n",
            static_cast<unsigned long long>(projection.process),static_cast<unsigned long long>(projection.sequence),
            unsigned(projection.after.height),unsigned(projection.before.h_focal),projection.before.focal_word,
            unsigned(projection.after.h_focal),projection.after.focal_word);
        std::printf("SOURCE_MAIN_PROCESS_TAIL process=%llu sample=10108 stamp=10114 stamp_sequence=%llu counter=%u stored=%u fresh=1013C fresh_sequence=%llu fresh_value=%u device=%llu callbacks=%llu sample_ns=%llu revision=%llu same_process=1 frame_budget_sample_preserved=1\n",
            static_cast<unsigned long long>(tail.receipt.process),static_cast<unsigned long long>(tail.receipt.stamp_sequence),sample.counter_78afc,
            tail.receipt.stamp_78b00,static_cast<unsigned long long>(tail.receipt.fresh_sequence),tail.receipt.fresh_7d36c,
            static_cast<unsigned long long>(sample.device),static_cast<unsigned long long>(sample.callbacks),
            static_cast<unsigned long long>(sample.sampled_ns),static_cast<unsigned long long>(sample.revision));
        candidate.impl_=std::move(next);error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
bool NativeColdSceneContext::adopt_loaded_texture_effect_flag(const ProcessFrameBudgetProfile& source,OwnedProcessFrameBudget& process,
    std::uint64_t sequence,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->resource_only||!impl_->staged_from_owner||!impl_->main_projection.returned||
       impl_->effect_load.adopted||impl_->texture.snapshot().effect_boot.returned||impl_->finished.snapshot().mode!=3||
       process.snapshot().last_sequence>=UINT64_MAX-1){error="Texture flag requires new returned source-loading scene resources";return false;}
    const auto& finish=impl_->finished.snapshot();
    const auto epoch=std::max({sequence,impl_->sequence(),finish.sequence,process.snapshot().last_sequence+1});
    if(!adopt_process_texture_effect_load(source,{true,0x1934c,process.snapshot().process_id,epoch},impl_->scene_reference_owner,finish,process,error))return false;
    impl_->effect_load={true,impl_->scene_reference_owner,process.snapshot().process_id,epoch,finish.sequence};
    std::printf("SOURCE_TEXTURE_EFFECT_LOAD source=1934C process=%llu sequence=%llu scene=%u finish_sequence=%llu flag=1 actual_finish_return=19410 producer_adopted=1 producer_replayed=0\n",
        static_cast<unsigned long long>(process.snapshot().process_id),static_cast<unsigned long long>(epoch),impl_->scene_reference_owner,
        static_cast<unsigned long long>(finish.sequence));
    error.clear();return true;
}
bool NativeColdSceneContext::begin_requested_loading_caller(RendererD3D11& renderer,NativeColdSceneContext& prepared,std::string& error){
    if(!impl_||impl_->native_retired||!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||
       !impl_->gameplay_progress_known||!impl_->finished.snapshot().returned||impl_->finished.snapshot().mode!=3||
       !impl_->transition_globals.known_78adc||impl_->transition_globals.mode_78adc!=7||impl_->frame_prefix.active||impl_->post_actor.active||
       impl_->scene_load_preparation.sequence!=impl_->progress.last_sequence||!impl_->progression.returned){
        error="World loading caller requires actual closed request and completed16D58 prelude";return false;
    }
    if(&prepared==this||!prepared.impl_||!prepared.impl_->common_prepared||
       prepared.impl_->common_from_owner!=impl_.get()||prepared.impl_->common_request_sequence!=impl_->transition_request.sequence||
       prepared.impl_->common_preparation_sequence>=impl_->scene_load_preparation.sequence){
        error="World264F4 prefix requires this request's earlier common preparation";return false;
    }
    // The actual16D58 result orders the next picture allocation after prelude.
    prepared.impl_->progress=impl_->progress;
    NativeMode3LoadingPrelude prelude;
    for(unsigned i=1;i<=5;++i)if(!impl_->progress.primary_known[i]){error="World loading target key unknown";return false;}
    const auto& save=impl_->progress;
    prelude.target={save.primary[1],save.primary[2],std::uint32_t(save.primary[4])|(std::uint32_t(save.primary[5])<<8),save.primary[3]};
    prelude.raw_77848=std::uint16_t(std::uint32_t(save.primary[2])-1u);prelude.raw_7784a=std::uint16_t(prelude.target[2]);
    prelude.progression=impl_->progression;prelude.input=impl_->progression_input;prelude.known=true;
    prelude.requested_mode_known=impl_->transition_globals.known_78adc;prelude.requested_mode=impl_->transition_globals.mode_78adc;
    //16D58 has ALREADY run on the canonical save. The renderer adopts that
    // result and runs each26084 at its actual controller boundary.
    NativeLoadingCallerSnapshot receipt;
    if(!renderer.prepare_source_world_loading_caller(impl_->source_gam,prelude,impl_->scene_load_preparation,impl_->scene_reference_owner,
        impl_->transition_request.sequence,receipt,error))return false;
    NativeLoadingBackdropPlan picture;
    if(!renderer.plan_source_loading_backdrop(impl_->source_gam,prelude.target,impl_->finished.snapshot(),picture,error)||
       !prepared.publish_loading_backdrop_plan(picture,renderer,error)||!renderer.finish_source_loading_caller_prefix(impl_->source_gam,receipt,error))return false;
    impl_->loading_caller=receipt;
    std::printf("SOURCE_WORLD_LOADING_CALLER owner=%u request=%llu prelude=%llu serial=%llu no_repeated16D58=1\n",impl_->scene_reference_owner,
        static_cast<unsigned long long>(receipt.request_sequence),static_cast<unsigned long long>(receipt.prelude_sequence),static_cast<unsigned long long>(receipt.serial));
    error.clear();return true;
}
bool NativeColdSceneContext::prepare_source_heap_for_loading(RendererD3D11& renderer,std::uint64_t sequence,std::string& error){
    if(!scene_transition_fade_ready()||impl_->scene_load_preparation.known||impl_->scene_heap_boundary.snapshot().reclaimed||
       !impl_->transition_globals.known_78adc||impl_->transition_globals.mode_78adc!=7||
       !impl_->finished.snapshot().returned||impl_->finished.snapshot().mode!=3||
       impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27748||
       impl_->post_actor.active||impl_->post_actor.next_source_pc!=0x27748||
       !impl_->cpu_frame.black_fade_checked||!impl_->cpu_frame.black_fade_stepped||
       (impl_->cpu_frame.black_fade_callback!=0x2879c&&impl_->cpu_frame.black_fade_callback!=0x2a0c0)||
       !renderer.source_loading_process().native_loading_callbacks_enabled||sequence<impl_->sequence()){
        error="Scene heap reset requires completed actual mode3 GPU fade/actors and fresh saved boundary";return false;
    }
    const auto* frame=renderer.source_game_frame();const auto* order=renderer.source_graphics_ordering();
    const auto* sdk=renderer.source_graphics_sdk();
    if(!renderer.device_healthy()||renderer.source_game_frame_pending()||!frame||!order||!sdk||
       !frame->frames||!frame->display_completed||!frame->framebuffer_committed||
       !order->initialized||order->loading_binding||order->scene_owner!=impl_->scene_reference_owner||
       order->device!=frame->device||sdk->device_identity!=frame->device||sdk->fence_sequence!=frame->fence){
        error="Scene heap reset requires same scene/device completed GPU publication and no pending frame";return false;
    }
    // Actual voices/callbacks are destroyed and the driver's IRQ binding is
    // detached. A synthesized empty graph is insufficient for this receipt.
    NativeSourceRetirementReceipt retired;
    if(!impl_->audio.inspect_source_retirement(retired,error)||
       !renderer.require_source_loading_disabled_for_scene_entry(error)||!renderer.complete_source_draw_sync(error))return false;
    FrontEndHeapProfile heapProfile;NativeSceneReuseProfile reuse;
    if(!prepare_front_end_heap(impl_->source_gam,heapProfile,error)||!prepare_native_scene_reuse(impl_->source_gam,reuse,error)||
       !reclaim_native_scene_heap_boundary(heapProfile,reuse,sequence,impl_->heap,impl_->scene_heap_boundary,error))return false;
    const auto& saved=impl_->scene_heap_boundary.snapshot();
    std::printf("SOURCE_SCENE_HEAP_RESET owner=%u saved=%u before=%u after=%u capture=%llu reclaim=%llu GPU_completed=1 audio_retired=1 old_actor_GPU_access_closed=1 native_boot_layout_policy=1 whole_original_boot_qualified=0\n",
        impl_->scene_reference_owner,saved.saved_frontier,saved.frontier_before_reclaim,impl_->heap.snapshot().frontier,
        static_cast<unsigned long long>(saved.capture_sequence),static_cast<unsigned long long>(saved.reclaim_sequence));
    error.clear();return true;
}
bool NativeColdSceneContext::begin_scene_load_preparation(const std::filesystem::path& gam,std::uint64_t sequence,
    NativeSceneLoadPreludeReceipt& out,std::string& error){
    if(!scene_transition_fade_ready()||impl_->scene_load_preparation.known||!impl_->transition_globals.known_78adc||
       impl_->transition_globals.mode_78adc!=7||impl_->frame_prefix.active||impl_->frame_prefix.next_source_pc!=0x27748||
       !impl_->gameplay_progress_known||sequence==UINT64_MAX||sequence<impl_->sequence()||
       !impl_->finished.snapshot().returned||impl_->finished.snapshot().mode!=3||
       !impl_->progression_input.mode_known||impl_->progression_input.current_mode!=impl_->finished.snapshot().mode){
        error="Scene load prelude requires fresh owned completed mode3 transition/current table witness";return false;
    }
    ModeProgressionProfile profile;if(!prepare_mode_progression(gam,profile,error))return false;
    auto input=impl_->progression_input;input.state=impl_->progression.state;
    auto owned=impl_->typed_save;hp1_native::gameplay::ProgressState progress;
    hp1_native::gameplay::ProgressAllocation allocation;ModeProgressionResult mode;NativeSceneLoadPreludeReceipt receipt;
    if(!plan_native_scene_load_prelude(profile,input,sequence,impl_->progress,impl_->typed_save,owned,progress,allocation,mode,receipt,error))return false;
    // Fixed-storage commit: no old actor/heap/image/audio lifetime is changed.
    impl_->typed_save=owned;impl_->progress=owned.snapshot();impl_->gameplay_progress=progress;
    impl_->gameplay_allocation=allocation;impl_->progression=mode;impl_->progression_input.state=mode.state;
    impl_->scene_load_preparation=receipt;out=receipt;error.clear();return true;
}
}

namespace hp1native {
bool NativeColdSceneContext::inspect_scene_resources(const std::filesystem::path& gam,const std::filesystem::path& archive,
    const std::filesystem::path& wad,const NativeColdSceneInputs& input,RendererD3D11& renderer,NativeSceneResourceReport& report,std::string& error,NativeSceneResourceInitializationProof* proof){
    if(input.language.mode!=4||input.finish.mode!=4){error="Resource inventory uses explicit diagnostic mode4, not gameplay admission";return false;}
    const char* phase="source admission";report.filename=wad.filename().string();
    const bool ok=load_impl(gam,archive,wad,input,false,renderer,error,true,&phase,false,proof);report.phase=phase;report.loaded=ok;
    if(ok){report.loader_return=impl_->finished.snapshot().source_return;report.map_header=impl_->scene.snapshot().map.header;}
    return ok;
}
bool NativeColdSceneContext::stage_requested_scene_resources(const std::filesystem::path& gam,const NativeColdSceneInputs& platform,RendererD3D11& renderer,
    NativeColdSceneContext& candidate,NativeSceneResourceReport& out,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||&candidate==this||
       (candidate.impl_&&(!candidate.impl_->common_prepared||candidate.impl_->common_from_owner!=impl_.get()||
        candidate.impl_->common_request_sequence!=impl_->transition_request.sequence))||
       !impl_->finished.snapshot().returned||platform.language.mode!=impl_->finished.snapshot().mode||platform.language.mode!=3||
       !platform.language.selector_known||platform.language.selector!=impl_->language.snapshot().selector||
       !platform.heap.base_word_observed||(platform.heap.base_word&0x07ffffffu)!=impl_->heap.snapshot().lower){
        error="Requested resource candidate needs current prepared request/platform provenance and unused isolated owner";return false;
    }
    try{
        SceneLoaderEntryResult entry;
        if(!preview_pending_scene_entry(gam,entry,error))return false;
        NativeSceneResourceReport report;report.filename=entry.filename;report.source_progress_revision=impl_->progress.last_sequence;report.source_request_revision=impl_->transition_request.sequence;
        auto input=platform;input.progress=impl_->progress;input.texture.mode=impl_->finished.snapshot().mode;
        input.finish.arguments=entry.arguments;input.finish.arguments_known=true;
        input.texture.special_scene=entry.special_scene;input.texture.special_scene_known=true;
        const bool sourceCaller=renderer.source_loading_process().native_loading_callbacks_enabled;
        if(sourceCaller){
            const auto receipt=renderer.source_loading_caller();
            if(!receipt.retained_world||!receipt.prefix_returned||receipt.completed||receipt.serial!=impl_->loading_caller.serial||
               receipt.retained_owner!=impl_->scene_reference_owner||receipt.request_sequence!=impl_->transition_request.sequence||
               receipt.prelude_sequence!=impl_->scene_load_preparation.sequence||receipt.prelude.target!=entry.arguments||
               receipt.archive_before!=renderer.source_loading_process().archives){error="Requested17754 lacks same retained-world loading caller";return false;}
        }
        const auto archive=impl_->source_wad.parent_path();const char* phase="source admission";
        if(sourceCaller){
            if(!candidate.impl_||!candidate.impl_->common_prepared||candidate.impl_->common_preparation_sequence>=impl_->scene_load_preparation.sequence){
                error="Requested17754 has no earlier same-request common preparation";return false;
            }
            input.language.load_gate=candidate.impl_->language.snapshot().load_gate;
        }
        const auto preparedSequence=candidate.impl_?candidate.impl_->common_preparation_sequence:0;
        if(!candidate.load_impl(gam,archive,archive/entry.filename,input,false,renderer,error,true,&phase)){
            error=std::string("Requested scene resource stage ")+phase+": "+error;return false;
        }
        if(sourceCaller){
            candidate.impl_->loading_caller=renderer.source_loading_caller();
            std::printf("SOURCE_COMMON_CONSUMED owner=%u request=%llu common=%llu prelude=%llu archive=%llu same_prepared_owner=1 preparation_replayed=0\n",
                impl_->scene_reference_owner,static_cast<unsigned long long>(impl_->transition_request.sequence),
                static_cast<unsigned long long>(preparedSequence),static_cast<unsigned long long>(impl_->scene_load_preparation.sequence),
                static_cast<unsigned long long>(renderer.source_loading_process().archives));
        }
        if(sourceCaller){
            NativeHudProcessSnapshot predecessor;
            if(!snapshot_source_hud_process(predecessor,error)||
               !candidate.prepare_source_entry_heap(renderer,predecessor.process,&predecessor,error))return false;
        }
        // Save-label/current-selection writes are source loader effects, not a
        // fresh game reset. Puzzle payload and the full backup must survive.
        const auto& loaded=candidate.impl_->progress;
        bool retained=loaded.backup==impl_->progress.backup&&loaded.backup_known==impl_->progress.backup_known;
        for(unsigned i=0x59;i<loaded.primary.size();++i)retained=retained&&loaded.primary[i]==impl_->progress.primary[i]&&loaded.primary_known[i]==impl_->progress.primary_known[i];
        if(!retained){candidate.impl_.reset();error="Requested resource load changed retained progression payload outside declared loader labels";return false;}
        candidate.impl_->staged_from_owner=impl_.get();candidate.impl_->staged_progress_revision=report.source_progress_revision;candidate.impl_->staged_request_revision=report.source_request_revision;
        report.phase=phase;report.loaded=true;report.loader_return=candidate.impl_->finished.snapshot().source_return;report.map_header=candidate.impl_->scene.snapshot().map.header;
        out=std::move(report);error.clear();return true;
    }catch(const std::exception& ex){candidate.impl_.reset();error=ex.what();return false;}
}
}

namespace hp1native {
bool NativeColdSceneContext::prepare_requested_scene_actor_storage(const std::filesystem::path& gam,
    NativeColdSceneContext& candidate,NativeSceneResourceReport& out,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||impl_->frame_prefix.active||impl_->post_actor.active||
       !impl_->actor_level_context.ready||&candidate==this||!candidate.impl_||!candidate.impl_->resource_only||
       candidate.impl_->staged_from_owner!=impl_.get()||candidate.impl_->staged_progress_revision!=impl_->progress.last_sequence||
       candidate.impl_->staged_request_revision!=impl_->transition_request.sequence||
       candidate.impl_->actor_pools.snapshot().known||!candidate.impl_->finished.snapshot().returned){
        error="Next-scene actor preparation needs current retained source request and its unused isolated candidate";return false;
    }
    auto& next=*candidate.impl_;
    try{
        NativeSceneResourceReport report;report.filename=next.entry.filename;report.loaded=true;
        report.source_progress_revision=next.staged_progress_revision;report.source_request_revision=next.staged_request_revision;
        report.loader_return=next.finished.snapshot().source_return;report.map_header=next.scene.snapshot().map.header;
        // Re-observe loader label writes against the SAME confirmed progression
        // table. These temporaries are not a second published game authority.
        ModeProgressionProfile profile;if(!prepare_mode_progression(gam,profile,error))return false;
        auto caller=impl_->progression_input;caller.state=impl_->progression.state;
        auto owned=next.typed_save;hp1_native::gameplay::ProgressState typed;
        hp1_native::gameplay::ProgressAllocation allocation;ModeProgressionResult mode;
        if(next.loading_caller.prefix_returned){
            mode=next.loading_caller.prelude.progression;
            if(!bind_selected_progress_after_mode(mode,next.progress,next.sequence(),owned,typed,allocation,error))return false;
        }else if(!rebind_selected_progress(profile,caller,next.progress,next.sequence(),owned,typed,allocation,mode,error))return false;
        static_assert(std::is_nothrow_copy_assignable_v<SelectedProgressImage> &&
            std::is_nothrow_copy_assignable_v<OwnedSelectedProgressImage> &&
            std::is_nothrow_copy_assignable_v<hp1_native::gameplay::ProgressState> &&
            std::is_nothrow_copy_assignable_v<hp1_native::gameplay::ProgressAllocation> &&
            std::is_nothrow_copy_assignable_v<ModeProgressionResult> &&
            std::is_nothrow_copy_assignable_v<ModeProgressionInput> &&
            std::is_nothrow_move_assignable_v<NativeSceneResourceReport>);
        const auto beforeRaw=next.progress;const auto beforeOwned=next.typed_save;
        const auto beforeTyped=next.gameplay_progress;const auto beforeAllocation=next.gameplay_allocation;
        const auto beforeMode=next.progression;const auto beforeCaller=next.progression_input;const auto beforeKnown=next.gameplay_progress_known;
        next.typed_save=owned;next.progress=owned.snapshot();next.gameplay_progress=typed;next.gameplay_allocation=allocation;
        next.progression=mode;next.progression_input=caller;next.gameplay_progress_known=true;
        ActorPoolBootstrapCall call;call.observed=call.word_count_publication_observed=true;call.source_address=0x36cdc;
        call.published_words=next.scene.snapshot().local_pool_bytes;call.generation=next.progress.generation;
        call.heap_generation=next.heap.snapshot().generation;call.sequence=next.sequence();call.max_record_bytes=0x200000;
        // Existing pool helper commits only after all its fallible work succeeds.
        // Restore typed-only observations if it refuses; actor/heap/audio stay owned.
        if(!candidate.bootstrap_actor_storage_impl(gam,call,impl_->actor_globals,true,error)){
            next.progress=beforeRaw;next.typed_save=beforeOwned;next.gameplay_progress=beforeTyped;
            next.gameplay_allocation=beforeAllocation;next.progression=beforeMode;next.progression_input=beforeCaller;
            next.gameplay_progress_known=beforeKnown;return false;
        }
        report.actor_storage_prepared=true;report.actor_next_source_pc=next.actor_pools.snapshot().next_source_address;
        report.phase="actor storage prepared36E90; static/lifetime activation pending";
        out=std::move(report);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

namespace hp1native {
bool NativeColdSceneContext::prepare_requested_scene_static_actors(const std::filesystem::path& gam,
    NativeColdSceneContext& candidate,NativeSceneResourceReport& out,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||impl_->frame_prefix.active||impl_->post_actor.active||
       &candidate==this||!candidate.impl_||!candidate.impl_->resource_only||
       candidate.impl_->staged_from_owner!=impl_.get()||candidate.impl_->staged_progress_revision!=impl_->progress.last_sequence||
       candidate.impl_->staged_request_revision!=impl_->transition_request.sequence||
       !candidate.impl_->gameplay_progress_known||!candidate.impl_->actor_level_context.ready||
       !candidate.impl_->actor_pools.snapshot().known||candidate.impl_->actor_pools.snapshot().next_source_address!=0x36e90||
       candidate.impl_->static_pass.snapshot().known){
        error="Next static construction requires this current request's prepared isolated actor storage";return false;
    }
    try{
        auto& next=*candidate.impl_;NativeSceneResourceReport report;report.filename=next.entry.filename;
        report.loaded=report.actor_storage_prepared=true;report.source_progress_revision=next.staged_progress_revision;
        report.source_request_revision=next.staged_request_revision;report.loader_return=next.finished.snapshot().source_return;
        report.map_header=next.scene.snapshot().map.header;
        CastleHubLevelRecords level;LevelRecordsError detail;
        if(load_castle_hub_records(next.source_wad,level,&detail)!=LevelRecordsStatus::Ok||level.dpsx!=next.scene.snapshot().original_bytes){
            error="Next static source differs from owned candidate DPSX";return false;
        }
        StaticActorPrefixProfile profile;if(!prepare_static_actor_prefix(gam,level,profile,error))return false;
        auto pools=next.actor_pools;auto arena=next.actor_arena;OwnedStaticActorPrefix pass;
        std::vector<StaticActorPrefixSnapshot> receipts;receipts.reserve(level.actors.size());
        StaticActorPassBeginCall begin;begin.observed=true;begin.source_address=0x36b5c;
        begin.generation=pools.snapshot().generation;begin.sequence=next.sequence();
        if(!begin_static_actor_pass(profile,begin,pools,pass,error))return false;
        while(pass.snapshot().next_source_address==0x36bac){
            const auto& record=level.actors.at(pass.snapshot().next_record);
            StaticActorPrefixCall call;call.observed=call.relocation_observed=true;call.source_address=0x36bac;
            call.record_index=pass.snapshot().next_record;call.scene_coordinate=next.scene.snapshot().base;
            //36B5C's parent is its stack temporary (SP38).3480C reads unwritten
            // parent+A0 only to optionally write parent+DC at34820.36B5C never
            // consumes that output. Preserve the unknown input/output; no zero
            // preimage, no stack RAM and no invented source branch are needed.
            call.discard_temporary_parent_child_output=true;
            call.parameter_cursor_observed=!record.parameters.empty();
            if(call.parameter_cursor_observed){
                if(record.parameters_byte_offset<0){error="Next static own parameter offset unavailable";return false;}
                const auto cursor=std::uint64_t(call.scene_coordinate)+level.map_offset-4ull*level.parameters.size()+
                    std::uint32_t(record.parameters_byte_offset)+4ull*record.parameters.size();
                if(cursor>UINT32_MAX){error="Next static own parameter cursor overflow";return false;}
                call.parameter_cursor=std::uint32_t(cursor);
            }
            call.generation=pools.snapshot().generation;
            call.sequence=std::max({pools.snapshot().last_sequence,arena.snapshot().last_sequence,pass.snapshot().last_sequence})+1;
            if(call.sequence>UINT64_MAX-3){error="Next static source sequence exhausted";return false;}
            if(!execute_static_actor_prefix(profile,call,pools,arena,pass,error))return false;
            if(pass.snapshot().pending){
                StaticActorStorageCall storage;storage.observed=true;storage.source_address=pass.snapshot().next_source_address;
                storage.parameter_cursor_observed=call.parameter_cursor_observed;storage.parameter_cursor=call.parameter_cursor;
                storage.generation=call.generation;storage.sequence=call.sequence+1;
                if(!continue_static_actor_storage(profile,storage,pools,arena,pass,error))return false;
                StaticActorMatrixCall matrix;matrix.observed=true;matrix.source_address=0x34528;
                matrix.generation=call.generation;matrix.sequence=call.sequence+2;
                if(!continue_static_actor_matrix(profile,matrix,pools,arena,pass,error))return false;
                StaticActorListCall list;list.observed=true;list.source_address=0x34bd0;
                list.generation=call.generation;list.sequence=call.sequence+3;
                if(!continue_static_actor_list(profile,list,pools,arena,pass,error))return false;
            }
            const auto& receipt=pass.snapshot();receipts.push_back(receipt);
            if(receipt.outcome==StaticActorPrefixSnapshot::Outcome::Constructed)++report.constructed;
            else if(receipt.outcome==StaticActorPrefixSnapshot::Outcome::Skipped)++report.skipped;
            else if(receipt.outcome==StaticActorPrefixSnapshot::Outcome::PoolExhausted)++report.pool_exhausted;
            else{error="Next static record did not finish at a source outcome";return false;}
            if(receipt.native_scratch_output_discarded&&!receipt.scratch_child_output_known)++report.unknown_temporary_outputs;
        }
        if(pass.snapshot().pending||pass.snapshot().next_source_address!=0x36cb8||receipts.size()!=level.actors.size()){
            error="Next static pass source end/count mismatch";return false;
        }
        report.static_records_prepared=true;report.static_records=std::uint32_t(receipts.size());report.actor_next_source_pc=0x36cb8;
        report.phase="static records prepared36CB8; bootstrap/lifetime activation pending";
        static_assert(std::is_nothrow_move_assignable_v<CastleHubLevelRecords> && std::is_nothrow_move_assignable_v<StaticActorPrefixProfile> &&
            std::is_nothrow_move_assignable_v<OwnedActorPoolBootstrap> && std::is_nothrow_move_assignable_v<OwnedWordArena> &&
            std::is_nothrow_move_assignable_v<OwnedStaticActorPrefix> && std::is_nothrow_move_assignable_v<std::vector<StaticActorPrefixSnapshot>> &&
            std::is_nothrow_move_assignable_v<NativeSceneResourceReport>);
        {std::string pieceError;if(!build_native_map_piece_state(level,next.map_piece_data,next.map_pieces,pieceError)){std::fprintf(stderr,"MAPPIECE build refused: %s\n",pieceError.c_str());next.map_piece_data=NativeMapPieceData{};next.map_pieces=NativeMapPieceState{};}}next.animation_source_admission.reset();next.actor_source=std::move(level);next.static_profile=std::move(profile);next.actor_pools=std::move(pools);
        next.actor_arena=std::move(arena);next.static_pass=std::move(pass);next.static_receipts=std::move(receipts);
        out=std::move(report);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

namespace hp1native {
bool NativeColdSceneContext::prepare_requested_scene_bootstrap_return(NativeColdSceneContext& candidate,
    NativeSceneResourceReport& out,std::string& error)const{
    if(!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||impl_->frame_prefix.active||impl_->post_actor.active||
       &candidate==this||!candidate.impl_||!candidate.impl_->resource_only||candidate.impl_->staged_from_owner!=impl_.get()||
       candidate.impl_->staged_progress_revision!=impl_->progress.last_sequence||
       candidate.impl_->staged_request_revision!=impl_->transition_request.sequence||candidate.impl_->actor_return.returned||
       !candidate.impl_->static_pass.snapshot().known||candidate.impl_->static_pass.snapshot().next_source_address!=0x36cb8){
        error="Next bootstrap return requires current request's complete private static batch";return false;
    }
    try{
        auto& next=*candidate.impl_;NativeSceneResourceReport report;report.filename=next.entry.filename;
        report.loaded=report.actor_storage_prepared=report.static_records_prepared=report.vm_snapshots_prepared=true;
        report.source_progress_revision=next.staged_progress_revision;report.source_request_revision=next.staged_request_revision;
        report.loader_return=next.finished.snapshot().source_return;report.map_header=next.scene.snapshot().map.header;
        report.static_records=std::uint32_t(next.static_receipts.size());
        for(const auto& row:next.static_receipts){
            if(row.outcome==StaticActorPrefixSnapshot::Outcome::Constructed)++report.constructed;
            else if(row.outcome==StaticActorPrefixSnapshot::Outcome::Skipped)++report.skipped;
            else if(row.outcome==StaticActorPrefixSnapshot::Outcome::PoolExhausted)++report.pool_exhausted;
            if(row.native_scratch_output_discarded&&!row.scratch_child_output_known)++report.unknown_temporary_outputs;
        }
        report.actor_next_source_pc=0x36ebc;report.phase="bootstrap returned36EBC; lifecycle/Main activation pending";
        if(!candidate.finish_actor_bootstrap_impl(next.sequence(),true,error))return false;
        out=std::move(report);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

namespace hp1native {
bool NativeColdSceneContext::activate_requested_native_scene(const std::filesystem::path& gam,NativeColdSceneContext& candidate,
    OwnedProcessFrameBudget& process,SourceActorFrameClock& clock,NativePrimaryInputState& input,SourceAudioListener& listener,
    NativeSceneActivationReceipt& out,std::string& error,NativeSourceViewState* sourceView,
    RendererD3D11* renderer,NativeGraphicsSceneColourPublication* colour,HarryWorldTextState* processText){
    if((renderer==nullptr)!=(colour==nullptr)){error="Scene entry renderer/publication must be supplied together";return false;}
    if(!scene_transition_fade_ready()||!impl_->scene_load_preparation.known||impl_->frame_prefix.active||impl_->post_actor.active||
       &candidate==this||!candidate.impl_||!candidate.impl_->resource_only||candidate.impl_->native_retired||
       candidate.impl_->staged_from_owner!=impl_.get()||candidate.impl_->staged_progress_revision!=impl_->progress.last_sequence||
       candidate.impl_->staged_request_revision!=impl_->transition_request.sequence||!candidate.impl_->actor_return.returned||
       (renderer?candidate.impl_->particle_boot.snapshot().known:(!candidate.impl_->particle_boot.snapshot().known||!candidate.impl_->templates.snapshot().pool_known))||
       !process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open||
       process.snapshot().process_id!=impl_->frame_prefix.process_id||!clock.initialized||clock.owner!=process.snapshot().process_id||
       !input.initialized||input.owner!=clock.owner||!input.visited||input.last_ordinal!=clock.last_quantum||
       (listener.known&&(listener.owner!=clock.owner||listener.generation!=input.lifetime||listener.quantum!=clock.last_quantum))||
       // r607 item 213: an OPEN window no longer refuses: 10178 -> 52F70 -> 52F44 resets both windows (active byte, lines, close flag
       // 4096, speech words) exactly as the reset below does; only a still-playing voice (its audio stop path) stays refused.
       impl_->dialogue_window.voice_active||impl_->narration_window.voice_active||
       candidate.impl_->world_text.user!=impl_->world_text.user||candidate.impl_->world_text.read!=impl_->world_text.read){
        // r607 diagnostic: name the first failing group (no behaviour change).
        const char* why=!scene_transition_fade_ready()?"fade":!impl_->scene_load_preparation.known?"preparation":impl_->frame_prefix.active?"frame_prefix":
            impl_->post_actor.active?"post_actor":
            (impl_->dialogue_window.voice_active||impl_->narration_window.voice_active)?"voice":(&candidate==this||!candidate.impl_||!candidate.impl_->resource_only||candidate.impl_->native_retired)?"candidate":
            candidate.impl_->staged_from_owner!=impl_.get()?"staged_owner":candidate.impl_->staged_progress_revision!=impl_->progress.last_sequence?"staged_progress":
            candidate.impl_->staged_request_revision!=impl_->transition_request.sequence?"staged_request":!candidate.impl_->actor_return.returned?"candidate_return":
            (!process.snapshot().initialized||process.snapshot().step_open||process.snapshot().loop_open||process.snapshot().process_id!=impl_->frame_prefix.process_id)?"process":
            (!clock.initialized||clock.owner!=process.snapshot().process_id)?"clock":(!input.initialized||input.owner!=clock.owner||!input.visited||input.last_ordinal!=clock.last_quantum)?"input":
            (listener.known&&(listener.owner!=clock.owner||listener.generation!=input.lifetime||listener.quantum!=clock.last_quantum))?"listener":"successor/world_text";
        error=std::string("Native activation requires current complete scene/process request, inactive prepared successor and closed dialogue [")+why+"]";return false;
    }
    try{
        auto& next=*candidate.impl_;NativeSceneActivationReceipt report;report.filename=next.entry.filename;
        report.sequence=std::max(impl_->sequence(),next.sequence());report.process_owner=clock.owner;
        const bool earlyClock=next.main_actor_clock.stored;
        auto processAfter=process;HarryWorldTextState textAfter;
        if(earlyClock){
            if(!renderer||!processText||!processText->initialized||impl_->world_text.read!=&NativeWorldTextBridge::read||!impl_->world_text.user){
                error="Fresh Main text reset requires existing process text bridge and source renderer";return false;
            }
            const auto& bridge=*static_cast<const NativeWorldTextBridge*>(impl_->world_text.user);
            if(bridge.state!=processText||bridge.process_generation!=clock.owner||!bridge.source||!bridge.source->ready()){
                error="Fresh Main text reset bridge differs from retained process owner";return false;
            }
            textAfter=*processText;
        }
        if((next.main_projection.returned&&!earlyClock)||
           (earlyClock&&(next.main_actor_clock.process!=clock.owner||next.main_actor_clock.source_store!=0x10110||
            !same_source_actor_frame_clock(clock,next.main_actor_clock.after)||
            !next.main_projection.returned||next.main_actor_clock.sequence>=next.main_projection.sequence||
            !next.main_process_tail.stored||next.main_process_tail.process!=clock.owner||
            next.main_actor_clock.sequence>=next.main_process_tail.stamp_sequence||
            next.main_process_tail.stamp_sequence>=next.main_projection.sequence||
            next.main_projection.sequence>=next.main_process_tail.fresh_sequence||
            next.main_process_tail.fresh_sequence>=impl_->scene_load_preparation.sequence||
            process.snapshot().main_preparation_open||!process.snapshot().main_stamp_known||!process.snapshot().fresh_known||
            process.snapshot().main_stamp_78b00!=next.main_process_tail.stamp_78b00||process.snapshot().fresh_7d36c!=1||
            process.snapshot().main_stamp_sequence!=next.main_process_tail.stamp_sequence||
            process.snapshot().fresh_sequence!=next.main_process_tail.fresh_sequence))){
            error="Activation requires unchanged same-owner Main actor clock reset before projection/prelude";return false;
        }
        report.actor_clock_reset_adopted=earlyClock;
        report.actor_clock_reset_sequence=earlyClock?next.main_actor_clock.sequence:0;
        report.frame_clock_before=earlyClock?next.main_actor_clock.before.value:clock.value;
        report.frame_clock=0;auto nextClock=clock;
        // Legacy cold/native policy has no common Main continuation yet. The
        // source-loading path adopts10110; it must not clear the clock again.
        if(!earlyClock)nextClock.value=0;
        NativeSpeechRetirementReceipt oldRetirement,newRetirement;
        NativeSourceRetirementReceipt sourceRetirement;std::string sourceRefusal;
        const bool retiredSource=impl_->audio.inspect_source_retirement(sourceRetirement,sourceRefusal);
        if(!retiredSource&&!impl_->audio.inspect_native_speech_retirement(oldRetirement,error)){
            error="Source/speech retirement refused: "+sourceRefusal+"; "+error;return false;}
        if(!next.audio.inspect_native_speech_retirement(newRetirement,error))return false;
        report.old_device=retiredSource?sourceRetirement.device():oldRetirement.device();report.new_device=newRetirement.device();
        report.native_source_audio_replacement=retiredSource;
        report.inherited_master_volume=retiredSource?sourceRetirement.requested_master():report.old_device.master_volume;
        SelectedProgressImage raw;NativeSceneTransitionGlobals globals;
        if(!plan_native_scene_entry(gam,report.sequence,next.progress,impl_->transition_globals,raw,globals,error))return false;
        // Actual2A2C8(2) captures H AFTER candidate camera-reset2408C.
        if(sourceView){
            if(!sourceView->known||!sourceView->projection.known||sourceView->process_id!=process.snapshot().process_id||sourceView->sequence>report.sequence){error="Entry projection requires current candidate SAME process view";return false;}
        }

        hp1_native::gameplay::Globals sceneActorGlobals;
        if(!plan_native_scene_modal_reset(gam,next.actor_globals,sceneActorGlobals,error))return false;
        ModeProgressionProfile profile;if(!prepare_mode_progression(gam,profile,error))return false;
        NativeHudStatePlan hud;bool haveHud=false;auto hudShared=next.scene_shared;auto hudWidget=impl_->hud_widget;auto hudHistory=impl_->hud_history;auto hudBefore=impl_->hud_state;for(unsigned j=4;j<7;++j){auto& words=SceneSharedStoreAccess::state(hudShared);if(!words.texture_relative_known[j]){words.texture_relative_words[j]=impl_->scene_shared.snapshot().texture_relative_words[j];words.texture_relative_known[j]=impl_->scene_shared.snapshot().texture_relative_known[j];}}
        if(process.snapshot().word_7b584_known){if(!impl_->hud_process_bound){error="Scene HUD boot requires retained process data";return false;}NativeHudStateProfile hudProfile;if(!prepare_native_hud_state(gam,hudProfile,error))return false;
            if(!plan_native_hud_boot(hudProfile,impl_->hud_state,sceneActorGlobals.hud_panel,raw,process.snapshot().word_7b584,true,next.actor_pools.snapshot().generation,process.snapshot().process_id,report.sequence+2,hud,error))return false;
            auto& words=SceneSharedStoreAccess::state(hudShared);words.generation=hud.state.generation;words.e3_known=words.ba88_known=words.w161_known=true;words.raw_7c874=words.raw_7ba88=0;words.raw_161_162={0,0};for(unsigned n=0;n<4;++n){words.texture_relative_words[n]=hud.state.counters_79460[n];words.texture_relative_known[n]=true;}words.last_sequence=hud.state.sequence;sceneActorGlobals.hud_panel=hud.panel;haveHud=true;}
        const auto lightBoot=plan_native_actor_light_boot(impl_->frame_prefix.actor_lights);
        const NativeActorLightBootSnapshot lightBootState{true,process.snapshot().process_id,next.actor_pools.snapshot().generation,
            std::max(report.sequence,haveHud?hud.state.sequence:std::uint64_t(0))+1,lightBoot.count_7ba40};
        auto caller=next.progression_input;caller.state=next.progression.state;
        auto owned=next.typed_save;hp1_native::gameplay::ProgressState typed;
        hp1_native::gameplay::ProgressAllocation allocation;ModeProgressionResult mode;
        if(next.loading_caller.prefix_returned){
            mode=next.loading_caller.prelude.progression;
            if(!bind_selected_progress_after_mode(mode,raw,report.sequence+1,owned,typed,allocation,error))return false;
        }else if(!rebind_selected_progress(profile,caller,raw,report.sequence+1,owned,typed,allocation,mode,error))return false;
        auto dialogue=impl_->dialogue_window;auto narration=impl_->narration_window;
        // Legacy cold/native adapter retains its prior reset projection. The
        // source path performs whole52F70 only after actual callback return.
        if(!earlyClock)for(auto* window:{&dialogue,&narration}){window->close_flag=4096;window->active=0;window->line_count=window->first_line=0;
            window->timer=0;window->speech_group=0;window->speech_id=-1;window->speech_countdown=0;
            window->voice_active=false;window->voice_frames_left=0;window->native_voice_revision=0;} // new scene owns distinct native voice identities
        NativeSceneEntryOrderProfile resetProfile;NativeSceneInputResetPlan resetInput;
        if(!prepare_native_scene_entry_order(gam,resetProfile,error)||!plan_native_scene_input_reset(resetProfile,input,impl_->primary_input,resetInput,error))return false;
        auto pad=resetInput.state;
        auto engine=next.audio.snapshot().tail.engine;const auto beforeEngine=engine;
        NativeSceneFadeInitPlan entryFade;bool wholeFade=false;
        if(sourceView){
            if(lightBootState.sequence==UINT64_MAX||!plan_native_scene_fade_in(resetProfile,sourceView->projection,globals,
               engine.coordinate,lightBootState.sequence+1,entryFade,error))return false;
            globals=entryFade.globals;wholeFade=true;
        }
        if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0){error="Native entry source audio engine extent unavailable";return false;}
        const auto fadeTarget=wholeFade?entryFade.audio_target:0x1000u,fadeSlew=wholeFade?entryFade.audio_slew:0x200u;
        for(unsigned b=0;b<4;++b){engine.bytes[0xb8+b]=std::uint8_t(fadeTarget>>(8*b));engine.known[0xb8+b]=1;engine.bytes[0xbc+b]=std::uint8_t(fadeSlew>>(8*b));engine.known[0xbc+b]=1;}
        NativeSceneSoundCommit audio;if(!next.audio.prepare_scene_fade_in_commit(beforeEngine,engine,audio,error))return false;
        // Windows scene-owned quiescent resources replace retired scene resources.
        // Every historical PCM voice must have an actual tracked destruction.
        // No original source-manager close/IRQ or full coordinator is fabricated.
        if(retiredSource){if(!next.audio.inherit_source_master(impl_->audio,sourceRetirement,error))return false;}
        else if(!next.audio.inherit_native_speech_master(impl_->audio,oldRetirement,error))return false;
        NativeSpeechRetirementReceipt currentOld,currentNext;
        bool samePrior=false;
        if(retiredSource){NativeSourceRetirementReceipt current;
            if(!impl_->audio.inspect_source_retirement(current,error))return false;
            samePrior=current.device().owner==report.old_device.owner&&current.requested_master()==report.inherited_master_volume;
        }else{
            if(!impl_->audio.inspect_native_speech_retirement(currentOld,error))return false;
            samePrior=currentOld.device().owner==report.old_device.owner&&currentOld.device().master_volume==report.old_device.master_volume;
        }
        if(!samePrior||!next.audio.inspect_native_speech_retirement(currentNext,error)||currentNext.device().owner!=report.new_device.owner||
           currentNext.device().master_volume!=report.inherited_master_volume){error="Native audio owner/volume changed before scene publication";return false;}
        report.new_device=currentNext.device();report.activated=report.old_read_only=true;
        report.native_silent_audio_replacement=report.old_device.voices_ever_submitted==0;
        report.native_pcm_audio_replacement=report.old_device.voices_ever_submitted!=0;
        report.source_save34224=report.source_pad12d74=report.source_actor_clock10110=true;
        auto nextListener=listener;report.source_listener2408c=next.camera_reset.returned;
        if(next.scene.snapshot().map.present&&(!next.camera_reset.returned||next.camera_reset.process!=process.snapshot().process_id||next.camera_reset.scene!=next.scene_reference_owner)){
            error="Scene activation lacks whole2408C return for the current process/map";return false;}
        if(next.camera_reset.returned){nextListener.angles[1]=std::int16_t(next.camera_reset.result.yaw);nextListener.position[1]=std::int32_t(next.camera_reset.result.eye_y);}
        report.listener_after=nextListener;
        static_assert(std::is_nothrow_move_assignable_v<NativeTextWindow> && std::is_nothrow_move_assignable_v<NativeSceneActivationReceipt>);
        if(next.screen_effects_entry_prepared&&
           (next.screen_effects_entry_process!=process.snapshot().process_id||next.screen_effects_entry_fingerprint!=impl_->hud_source_fingerprint||
            !same_screen_effects_process_fields(next.screen_effects,impl_->screen_effects))){
            error="Scene activation changed early screen-effects process predecessor";return false;}
        if(!next.audio.publish_scene_fade_commit(audio)){error="Native entry engine commit stale; old world unchanged";return false;}
        next.typed_save=owned;next.progress=owned.snapshot();next.gameplay_progress=typed;next.gameplay_allocation=allocation;
        next.progression=mode;next.progression_input=caller;next.gameplay_progress_known=true;
        next.transition_profile=impl_->transition_profile;next.transition_fade_profile=impl_->transition_fade_profile;
        next.transition_globals=globals;next.transition_request={};next.frame_listener=nextListener;
        next.crt_data=impl_->crt_data;next.save_slots=impl_->save_slots; // item 103: the boot CRT image / slots outlive the scene (game-over Continue)
        static_assert(std::is_nothrow_copy_assignable_v<hp1_native::gameplay::Globals>);
        next.actor_globals=sceneActorGlobals; // actual266D4, publication after all fallible entry work
        if(sourceView)sourceView->word_77610=0;
        next.hud_process_bound=impl_->hud_process_bound;next.hud_source_fingerprint=impl_->hud_source_fingerprint;next.hud_widget=std::move(hudWidget);next.hud_history=std::move(hudHistory);next.scene_shared=std::move(hudShared);if(!haveHud){hudBefore.initialized=false;hudBefore.generation=hudBefore.sequence=0;next.hud_state=std::move(hudBefore);}if(haveHud){next.hud_state=std::move(hud.state);next.known_7b580=true;next.word_7b580=0x1000;report.native_hud_entry_policy=false;report.sequence=std::max(report.sequence,next.hud_state.sequence);}
        next.frame_prefix.actor_lights=lightBoot.lights;next.frame_prefix.actor_light_boot=lightBootState;
        next.map_light=begin_native_map_light_runtime(lightBootState);
        report.sequence=std::max(report.sequence,lightBootState.sequence);
        std::printf("SOURCE_ACTOR_LIGHT_BOOT source=1E070 caller=266E8 count=0 coefficients=1,1,1 process=%llu sequence=%llu\n",
            static_cast<unsigned long long>(lightBootState.process),static_cast<unsigned long long>(lightBootState.sequence));
        if(!earlyClock){next.dialogue_window=std::move(dialogue);next.narration_window=std::move(narration);}next.letterbox=0;
        next.primary_input=resetInput.snapshot;
        next.menu_pulse=impl_->menu_pulse;
        if(!next.screen_effects_entry_prepared){
            next.screen_effects_profile=impl_->screen_effects_profile;next.screen_effects=impl_->screen_effects;
            if(next.screen_effects.initialized&&!enter_native_screen_effects_level(next.screen_effects_profile,next.finished.snapshot().returned,next.screen_effects,error))return false;
        }
        next.known_7c6a8=impl_->known_7c6a8;next.word_7c6a8=impl_->word_7c6a8;next.prev_batch_7ba6c=impl_->prev_batch_7ba6c;
        next.entry_order.tail_prepared=haveHud;next.entry_order.save_sequence=raw.last_sequence;
        next.entry_order.input_sequence=raw.last_sequence+1;next.entry_order.hud_sequence=next.hud_state.sequence;
        next.entry_order.light_sequence=lightBootState.sequence;next.entry_order.fade_sequence=report.sequence+1;
        next.entry_order.process=process.snapshot().process_id;next.entry_order.scene=next.scene_reference_owner;
        next.entry_order.save_returned=report.source_save34224;next.entry_order.input_returned=report.source_pad12d74;
        next.entry_order.hud_returned=haveHud;next.entry_order.light_returned=lightBootState.initialized;
        next.entry_order.fade_returned=wholeFade;next.entry_order.control_reset=sourceView&&sourceView->word_77610==0;
        next.transition_globals.last_sequence=next.entry_order.fade_sequence;
        if(renderer){
            if(!candidate.service_loading_entry_boundary(*renderer,LoadingEntryBoundary::EntryTail,error))return false;
            if(earlyClock){
                if(!next.loading_caller.completed||next.finished.snapshot().mode!=3||
                   !process.snapshot().fresh_known||process.snapshot().fresh_7d36c!=1){
                    error="Main input boot needs actual returned fresh mode3 callback";return false;
                }
                const auto bootPrior=std::max(report.sequence,next.sequence());
                if(bootPrior>=UINT64_MAX-1){error="Main input boot epoch exhausted";return false;}
                const auto bootSequence=bootPrior+1;
                NativeMainPadBootReceipt boot;
                if(!plan_native_main_pad_boot(resetProfile,next.finished.snapshot().mode,process.snapshot().process_id,bootSequence,pad,boot,error))return false;
                pad=boot.after;next.main_pad_boot=boot;report.sequence=std::max(report.sequence,boot.sequence);
                std::printf("SOURCE_MAIN_PAD_BOOT call=10170 returned=10178 process=%llu sequence=%llu mode=3 argument=0 return_value=99 secondary_previous=%u secondary_pressed=%u recording_mode=%u recording_limit=%u owner_preserved=1 visit_preserved=1 callback_returned=1 before_particles=1\n",
                    static_cast<unsigned long long>(boot.process),static_cast<unsigned long long>(boot.sequence),pad.secondary_previous,pad.secondary_pressed,
                    pad.recording_mode_1838,pad.recording_limit_1824);
                NativeMainTextResetReceipt textReset;
                if(boot.sequence>=UINT64_MAX-2){error="Main text/effect epoch exhausted";return false;}
                if(!reset_native_main_text(resetProfile,boot.process,boot.sequence+1,dialogue,narration,textReset,error))return false;
                // Source globals are separate from already-retired Windows
                // voice identities. The new scene owns a different device.
                for(auto* window:{&dialogue,&narration}){window->voice_active=false;window->voice_frames_left=0;window->native_voice_revision=0;}
                textAfter.known=true;textAfter.active=dialogue.active;
                next.dialogue_window=std::move(dialogue);next.narration_window=std::move(narration);next.main_text_reset=textReset;
                if(!next.effect_load.adopted||next.effect_load.process!=boot.process||
                   processAfter.snapshot().texture_effect_load_owner!=next.scene_reference_owner||
                   processAfter.snapshot().texture_effect_load_sequence!=next.effect_load.sequence||
                   !processAfter.snapshot().texture_effect_relocation_known||processAfter.snapshot().texture_effect_relocation_77b08!=1){
                    error="Texture initializer requires this scene's actual1934C relocation producer";return false;
                }
                NativeTextureEffectBootProfile effectSource;NativeTextureEffectBootReceipt effects;ProcessFrameBudgetProfile processSource;
                const auto effectSequence=textReset.sequence+1;
                if(!prepare_native_texture_effect_boot(gam,effectSource,error)||!prepare_process_frame_budget(gam,processSource,error)||
                   !boot_tpsx_source_effects(effectSource,effectSequence,processAfter.snapshot().texture_effect_relocation_known,
                       processAfter.snapshot().texture_effect_relocation_77b08,next.texture,effects,error)||
                   !finish_process_texture_effect_boot(processSource,{true,0x23440,boot.process,effectSequence},processAfter,error))return false;
                next.effect_source=effectSource;report.sequence=effects.sequence;
                std::printf("SOURCE_MAIN_TEXT_RESET call=10178 returned=10180 process=%llu sequence=%llu windows=2 stores=16 process_active=%d same_windows=1 same_process_bridge=1 payload_preserved=1\n",
                    static_cast<unsigned long long>(boot.process),static_cast<unsigned long long>(textReset.sequence),int(textAfter.active));
                std::printf("SOURCE_MAIN_TEXTURE_EFFECT_BOOT call=10180 returned=10188 process=%llu sequence=%llu records=%u first=%u end=%u flag_before=%u flag_after=%u descriptor_address=7D368 same_TPSX_owner=1 diagnostics=%zu\n",
                    static_cast<unsigned long long>(boot.process),static_cast<unsigned long long>(effects.sequence),effects.records,effects.first,effects.end,
                    effects.relocation_before,effects.relocation_after,effects.diagnostics.size());
            }
            if(!candidate.boot_post_entry_resources(*renderer,error)||!candidate.prepare_graphics_colour(*renderer,*colour,error))return false;
            report.sequence=std::max(report.sequence,next.sequence());
            if(earlyClock){
                NativePresentationClockSnapshot sample;ProcessFrameBudgetProfile frameSource;NativeMainFrameBudgetPlan begin;
                const auto prior=std::max({report.sequence,next.sequence(),processAfter.snapshot().last_sequence});
                if(prior>=UINT64_MAX-1){error="Main frame-entry epoch exhausted";return false;}
                if(!renderer->sample_source_presentation_clock(sample,error)||!prepare_process_frame_budget(gam,frameSource,error)||
                   !plan_native_main_frame_budget(frameSource,prior+1,sample,processAfter,begin,error))return false;
                processAfter=begin.process;next.main_frame_budget=begin.receipt;report.sequence=begin.receipt.sequence;
                std::printf("SOURCE_MAIN_FRAME_BUDGET sample=101A8 budget_store=101B0 previous_store=101B4 process=%llu sequence=%llu old_budget=%u budget=%u old_previous=%u previous=%u counter=%u backlog_before=%u backlog_after=%u device=%llu callbacks=%llu sampled_ns=%llu after_post_entry=1 actor_clock_reset_replayed=0\n",
                    static_cast<unsigned long long>(begin.receipt.process),static_cast<unsigned long long>(begin.receipt.sequence),
                    begin.receipt.before.budget,begin.receipt.after.budget,begin.receipt.before.previous_sample,begin.receipt.after.previous_sample,
                    sample.counter_78afc,unsigned(begin.receipt.before.backlog),unsigned(begin.receipt.after.backlog),
                    static_cast<unsigned long long>(sample.device),static_cast<unsigned long long>(sample.callbacks),static_cast<unsigned long long>(sample.sampled_ns));
            }
        }
        next.resource_only=false;next.staged_from_owner=nullptr;input=pad;
        if(earlyClock){process=processAfter;*processText=textAfter;}
        if(!earlyClock)clock=nextClock;
        listener=nextListener;
        if(earlyClock)std::printf("SOURCE_ACTIVATION_ACTOR_CLOCK process=%llu reset_sequence=%llu activation_sequence=%llu value=%u last_quantum=%llu reset_adopted=1 reset_replayed=0\n",
            static_cast<unsigned long long>(clock.owner),static_cast<unsigned long long>(report.actor_clock_reset_sequence),
            static_cast<unsigned long long>(report.sequence),clock.value,static_cast<unsigned long long>(clock.last_quantum));
        impl_->native_retired=true;impl_->resource_only=true;
        out=std::move(report);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

#include "native-source-visibility-impl.h"

#include "native-waypoint-word-check.h"

#include "native-contact-slope-check.h"



namespace hp1native {
bool NativeColdSceneContext::advance_source_room_bank(const NativeSourceViewState& view,NativeAudioRoomBankRuntimeReceipt& out,std::string& error){
    if(!impl_||impl_->native_retired||!impl_->actor_return.returned||impl_->frame_prefix.active||
       !view.known||!view.process_id||(impl_->frame_prefix.known&&view.process_id!=impl_->frame_prefix.process_id)){
        error="Room bank requires same current retained source view and closed actor boundary";return false;
    }
    impl_->audio.borrow_remap_index(view.word_7c6ec);
    if(!impl_->audio.advance_source_room_bank(out,error))return false;
    const auto* check=std::getenv("HP1_SOURCE_ROOM_BANK_OUTPUT_CHECK");
    if(check&&out.mask_after&&out.mask_after!=UINT32_MAX&&out.samples&&
       !impl_->audio.check_source_room_bank_output(std::filesystem::path(check),error))return false;
    return true;
}
}
