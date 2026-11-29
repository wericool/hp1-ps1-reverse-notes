#pragma once
#include "native-source-render-phase.h"
#include "native-particle-packets.h"
#include "native-graphics-packet-frame.h"
#include "native_cold_scene.h"
namespace hp1native {
inline bool append_native_particle_packets(const NativeParticlePacketProfile& profile,const NativeParticlePacketInput& input,NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeParticlePacketPlan& out,std::string& error){
    const auto index=frame.index;
    if(!storage.state_.allocated||!frame.index_known||index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*index||!frame.packet_bases_known.test(index)||!frame.packet_cursors_known.test(index)){error="Particle packets require SAME current owned arena/OT";return false;}
    auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||input.buffer!=&buffer||input.cursor!=cursor||input.ordering_table!=frame.current_table||input.table.words!=frame.tables[index].words||input.table.known!=frame.tables[index].known){error="Particle packet preimages differ from SAME arena/OT";return false;}
    NativeParticlePacketPlan next;if(!plan_native_particle_packets(profile,input,next,error))return false;
    if(!next.packets.writes.empty()&&(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-next.dma_nodes)){error="Particle packet storage metadata exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeParticlePacketPlan>);out=std::move(next);
    if(!out.packets.writes.empty()){
        const auto offset=cursor-buffer.base;for(const auto& w:out.packets.writes)for(unsigned j=0;j<w.width;++j){buffer.bytes[offset+w.offset+j]=std::uint8_t(w.value>>(8*j));buffer.known[offset+w.offset+j]=1;}
        frame.tables[index]=out.packets.table;frame.packet_cursors[index]=out.packets.cursor;storage.state_.emitted_packets+=out.dma_nodes;++storage.state_.revision;
    }
    error.clear();return true;
}
inline bool NativeGraphicsPacketFrame::append_current_particles(const NativeParticlePacketProfile& profile,const NativeColdSceneContext& world,const NativeSourceViewState& view,NativeParticlePacketPlan& out,std::string& error){
    NativeSourceRenderPhase renderPhase;if(!snapshot_native_source_render_phase(world,renderPhase,error))return false;
    const auto* pool=world.particle_boot();const auto* counter=world.counter_effect_frame();const auto* actors=world.actor_pools();const auto* visibility=world.source_visibility();const auto* scene=world.scene();const auto* overlay=world.frame_texture_resources();
    if(!prepared()||!profile.ready()||!pool||!pool->known||!actors||!scene||!overlay||!overlay->ready||descriptors_!=overlay->descriptors||!visibility||visibility->scene_owner!=scene_.owner||visibility->sequence!=view.sequence||!view.known||!view.process_id||!counter||!counter->known||counter->process!=view.process_id||counter->source_view_sequence!=view.sequence||counter->sequence!=pool->last_sequence||source_process_!=view.process_id||source_phase_!=view.sequence||!model_pool_revision_||model_pool_revision_!=actors->last_sequence||!counter_pool_revision_||counter_pool_revision_!=pool->last_sequence||batches_==UINT32_MAX){error="Particle writer requires SAME post51D44 pre-actor pool/view/material phase";return false;}
    NativeGraphicsFrameScene current;if(!world.snapshot_source_frame_scene(current,error))return false;
    if(current.owner!=scene_.owner||current.bases!=scene_.bases||current.heap_generation!=scene_.heap_generation||current.allocation_sequence!=scene_.allocation_sequence||current.flags!=scene_.flags||current.scene_gate!=scene_.scene_gate||current.cutoff!=scene_.cutoff){error="Particle writer current scene differs";return false;}
    try{
        NativeParticlePacketInput input;input.pool=pool;input.scene=scene;input.tail=world.scene_tail_pool();input.camera=counter->camera;input.stamp=visibility->stamp;input.descriptors=descriptors_;
        if(std::uint64_t(overlay->temporary_base)+overlay->journal_count>input.descriptors.size()){error="Particle material known extent unavailable";return false;}
        input.descriptors.resize(overlay->temporary_base+overlay->journal_count);const auto index=begin_.after.index;input.buffer=&storage_.snapshot().buffers[index];input.cursor=begin_.after.packet_cursors[index];input.ordering_table=begin_.after.current_table;input.table=begin_.after.tables[index];
        if(!append_native_particle_packets(profile,input,begin_.after,storage_,out,error)){return false;}++batches_;error.clear();return true;
    }catch(const std::bad_alloc&){error="Particle material staging allocation refused";return false;}
}
}
