#pragma once
#include "native_cold_scene.h"
namespace hp1native {
struct NativeSourceRenderPhase {
    bool bootstrap_return=false;
    std::uint32_t source_return=0,scene_owner=0;
    std::uint64_t generation=0,pool_revision=0,sequence=0;
};
// Read-only admission of the two REAL predecessors of pre-actor rendering.
//36EBC is construction's return,not a synthetic completed27748 actor loop.
inline bool snapshot_native_source_render_phase(const NativeColdSceneContext& world,NativeSourceRenderPhase& out,std::string& error){
    const auto* pools=world.actor_pools();const auto* returned=world.actor_bootstrap_return();
    const auto* phase=world.actor_frame_prefix();const auto* post=world.post_actor_pass();
    if(!pools||!pools->known||!pools->generation||!returned||!returned->returned||!returned->sequence||!world.scene_reference_owner()){
        error="Source render phase needs current returned constructor/pool/scene owner";return false;
    }
    NativeSourceRenderPhase next;next.scene_owner=world.scene_reference_owner();next.generation=pools->generation;next.pool_revision=pools->last_sequence;
    if(phase||post){
        if(!phase||!post||!phase->known||!post->known||phase->active||post->active||phase->generation!=pools->generation||post->generation!=pools->generation||
           !phase->process_id||phase->process_id!=post->process_id||phase->next_source_pc!=0x27748||post->next_source_pc!=0x27748){
            error="Source render phase has an incomplete/foreign previous actor loop";return false;
        }
        next.source_return=0x27748;next.sequence=std::max(phase->sequence,post->sequence);
    }else{
        const auto* statics=world.static_actor_pass();const auto* globals=world.actor_bootstrap_globals();const auto* quanta=world.actor_quanta();
        if(returned->source_return!=0x36ebc||returned->stack_restore!=0x20||!statics||!statics->known||statics->pending||
           statics->generation!=pools->generation||statics->map_identity!=pools->map_identity||statics->next_source_address!=0x36cb8||
           statics->last_sequence>returned->sequence||pools->next_source_address!=0x36cb8||!globals||!globals->known||
           globals->current_marker!=returned->selected_marker||!quanta||!quanta->empty()){
            error="Initial source render needs actual36EBC return with no actor quanta/partial loop";return false;
        }
        next.bootstrap_return=true;next.source_return=returned->source_return;next.sequence=returned->sequence;
    }
    out=next;error.clear();return true;
}
}
