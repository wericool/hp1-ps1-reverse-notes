#pragma once
#include "native-counter-packets.h"
#include "native-graphics-packet-frame.h"
#include "native_cold_scene.h"
namespace hp1native {
inline bool append_native_counter_packets(const NativeCounterPacketProfile& profile,const NativeCounterEffectFrame& source,const NativeCounterPacketInput& input,NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeCounterPacketPlan& out,std::string& error){
    const auto index=frame.index;
    if(!storage.state_.allocated||!frame.index_known||index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*index||!frame.packet_bases_known.test(index)||!frame.packet_cursors_known.test(index)){error="Counter writer requires SAME owned arena/OT";return false;}
    auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.bytes.size()!=buffer.known.size()||!input.cursor_known||input.cursor!=cursor||input.capacity!=buffer.bytes.size()-(cursor-buffer.base)||input.table.words!=frame.tables[index].words||input.table.known!=frame.tables[index].known){error="Counter writer current cursor/capacity/OT differs";return false;}
    NativeCounterPacketPlan next;if(!plan_native_counter_packets(profile,source,input,next,error))return false;
    if(!next.packets.writes.empty()&&(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-next.dma_nodes)){error="Counter packet storage metadata exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeCounterPacketPlan>);out=std::move(next);
    if(!out.packets.writes.empty()){
        const auto offset=cursor-buffer.base;for(const auto& w:out.packets.writes)for(unsigned j=0;j<w.width;++j){buffer.bytes[offset+w.offset+j]=std::uint8_t(w.value>>(8*j));buffer.known[offset+w.offset+j]=1;}
        frame.tables[index]=out.packets.table;frame.packet_cursors[index]=out.packets.cursor;storage.state_.emitted_packets+=out.dma_nodes;++storage.state_.revision;
    }
    error.clear();return true;
}
inline bool NativeGraphicsPacketFrame::append_current_counter_effects(const NativeCounterPacketProfile& profile,const NativeColdSceneContext& world,const NativeSourceViewState& view,NativeCounterPacketPlan& out,std::string& error){
    const auto* source=world.counter_effect_frame();const auto* pool=world.particle_boot();const auto* actors=world.actor_pools();
    if(!prepared()||!profile.ready()||!source||!source->known||!pool||!pool->known||!actors||!view.known||!view.sequence||!view.process_id||source->source_view_sequence!=view.sequence||source->process!=view.process_id||pool->counter_process!=view.process_id||source->pool_generation!=pool->generation||source->sequence!=pool->last_sequence||(source_process_&&source_process_!=view.process_id)||(source_phase_&&source_phase_!=view.sequence)||(model_pool_revision_&&model_pool_revision_!=actors->last_sequence)||(counter_pool_revision_&&counter_pool_revision_!=pool->last_sequence)||batches_==UINT32_MAX){error="Counter writer requires SAME post51D44 pre-actor receipt/pool/view";return false;}
    NativeGraphicsFrameScene current;if(!world.snapshot_source_frame_scene(current,error))return false;
    if(current.owner!=scene_.owner||current.bases!=scene_.bases||current.heap_generation!=scene_.heap_generation||current.allocation_sequence!=scene_.allocation_sequence||current.flags!=scene_.flags||current.scene_gate!=scene_.scene_gate||current.cutoff!=scene_.cutoff){error="Counter writer scene differs from prepared frame";return false;}
    for(unsigned j=0;j<9;++j){if(!view.view_known[2*j]||!view.view_known[2*j+1]||source->camera.rotation[j]!=native_frustum_detail::s16(native_cell_detail::word(view.view.data(),2*j,2))){error="Counter receipt camera rotation differs";return false;}}
    for(unsigned j=0;j<3;++j){for(unsigned b=0;b<4;++b)if(!view.view_known[20+4*j+b]){error="Counter receipt camera translation unknown";return false;}if(source->camera.translation[j]!=native_cell_detail::word(view.view.data(),20+4*j,4)){error="Counter receipt camera translation differs";return false;}}
    if(!view.projection.known||source->camera.focal!=view.projection.h_focal||source->camera.offset_x!=256*65536||source->camera.offset_y!=205*65536){error="Counter receipt projection differs";return false;}
    const auto index=begin_.after.index;const auto& buffer=storage_.snapshot().buffers[index];const auto cursor=begin_.after.packet_cursors[index];
    if(cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()){error="Counter writer cursor outside backing";return false;}
    NativeCounterPacketInput input;input.cursor_known=true;input.cursor=cursor;input.capacity=unsigned(buffer.bytes.size()-(cursor-buffer.base));input.table=begin_.after.tables[index];
    if(!append_native_counter_packets(profile,*source,input,begin_.after,storage_,out,error))return false;
    counter_pool_revision_=pool->last_sequence;source_process_=view.process_id;source_phase_=view.sequence;++batches_;error.clear();return true;
}
}
