#pragma once
#include "native-source-render-phase.h"
#include "native-resource-draw.h"
#include "native-graphics-packet-frame.h"
#include "native_cold_scene.h"
namespace hp1native {
//27360 reads the actual selected78AD4 marker,not the DPSX allocation header.
//Its+24 field is the relocated resource model. The nonnull path requires its
//467DC allocation,46810 initialization/VRAM and persistent colour owner first;
//a recovered detached draw leaf does not turn those absent owners into success.
inline bool NativeGraphicsPacketFrame::append_current_resource_draw(const NativeResourceDrawProfile& profile,const NativeColdSceneContext& world,const NativeSourceViewState& view,NativeResourceDrawPlan& out,std::string& error){
    NativeSourceRenderPhase renderPhase;if(!snapshot_native_source_render_phase(world,renderPhase,error))return false;
    const auto* scene=world.scene();const auto* pools=world.actor_pools();const auto* particles=world.particle_boot();const auto* marker=world.actor_bootstrap_globals();
    if(!prepared()||!profile.ready()||!scene||!pools||!particles||!marker||!marker->known||!marker->current_marker||!view.known||!view.sequence||source_process_!=view.process_id||source_phase_!=view.sequence||model_pool_revision_!=pools->last_sequence||counter_pool_revision_!=particles->last_sequence||batches_==UINT32_MAX){error="Resource caller requires SAME current pre-actor marker/pools/view";return false;}
    NativeGraphicsFrameScene current;if(!world.snapshot_source_frame_scene(current,error))return false;
    if(current.owner!=scene_.owner||current.bases!=scene_.bases||current.heap_generation!=scene_.heap_generation||current.allocation_sequence!=scene_.allocation_sequence||current.flags!=scene_.flags||current.scene_gate!=scene_.scene_gate||current.cutoff!=scene_.cutoff){error="Resource caller scene differs from prepared frame";return false;}
    std::uint32_t published=0;bool known=false;for(const auto& w:scene->writes)if(w.coordinate==0x78ad4&&w.width==4){published=w.value;known=true;}
    if(!known||published!=marker->current_marker||published<scene->base||!callback_bytes_known(scene->bytes,scene->known_bytes,std::uint64_t(published-scene->base)+36,4)){error="Resource caller actual78AD4/+24 source binding unavailable";return false;}
    const auto resource=callback_read(scene->bytes,published-scene->base+36,4);
    if(resource){
        const auto* program=world.source_resource_draw_preimage();const auto* initialized=world.source_resource_initialization();const auto* counter=world.counter_effect_frame();const auto* overlay=world.frame_texture_resources();
        if(!program||!initialized||!initialized->known||initialized->marker!=published||initialized->resource!=resource||initialized->heap_generation!=current.heap_generation||program->buffer_generation!=initialized->buffer_generation||(!world.source_texture_gpu()||world.source_texture_gpu()->snapshot().identity!=image_.snapshot().identity)||!overlay||descriptors_!=overlay->descriptors||!counter||counter->source_view_sequence!=view.sequence){error="Resource45F84 nonnull requires current467DC/46810 buffer,VRAM andcolour owner";return false;}
        try{
            NativeResourceDrawInput input;input.resource_known=input.geometry_known=true;input.resource=resource;input.table=begin_.after.tables[begin_.after.index];input.table_coordinate=begin_.after.current_table;input.camera=counter->camera;input.eye=view.eye;
            const auto read=[&](std::uint64_t at,unsigned width){if(!callback_bytes_known(scene->bytes,scene->known_bytes,at,width))throw std::runtime_error("Resource model current source byte unknown");return callback_read(scene->bytes,std::size_t(at),width);};
            input.marker_yaw=read(published-scene->base+40,4);input.marker_height=read(published-scene->base+44,4);
            const DpsxModelSpan* model=nullptr;for(const auto& m:scene->models)if(scene->base+m.header==resource){if(model)throw std::runtime_error("Resource current model ambiguous");model=&m;}if(!model)throw std::runtime_error("Resource current model absent");
            input.vertex_count=read(model->header+0x48,4);input.face_count=read(model->header+0x54,4);if(input.vertex_count!=model->vertex_count||input.face_count!=model->face_count||read(model->header+0x4c,4)!=scene->base+model->vertices||read(model->header+0x58,4)!=scene->base+model->faces)throw std::runtime_error("Resource current model header/span differs");
            const auto rounded=(input.vertex_count+2)/3*3;if(input.vertex_count>192||input.face_count>140)throw std::runtime_error("Resource current geometry exceeds source scratch/slots");input.vertices.resize(rounded);input.faces.resize(input.face_count);
            for(unsigned n=0;n<rounded;++n)for(unsigned j=0;j<8;++j){const auto at=std::uint64_t(model->vertices)+8*n+j;if(at>=scene->bytes.size())throw std::runtime_error("Resource rounded vertex source extent");input.vertices[n].bytes[j]=scene->bytes[at];input.vertices[n].known[j]=scene->known_bytes[at];}
            for(unsigned n=0;n<input.face_count;++n)for(unsigned j=0;j<20;++j){const auto at=std::uint64_t(model->faces)+20*n+j;if(at>=scene->bytes.size())throw std::runtime_error("Resource face source extent");input.faces[n].bytes[j]=scene->bytes[at];input.faces[n].known[j]=scene->known_bytes[at];}
            for(unsigned n=0;n<7;++n){bool found=false;for(const auto& w:program->shared_words)if(w[0]==NativeResourceDrawColours::addresses[n]){input.colours.words[n]=w[1];input.colours.known.set(n);found=true;}if(!found)throw std::runtime_error("Resource initializer colour cache word absent");}
            bool angle=false;for(const auto& w:program->shared_words)if(w[0]==0x7d404){input.angle_word=w[1];angle=true;}if(!angle)throw std::runtime_error("Resource initializer angle absent");input.buffer=program->buffers[begin_.after.index];
            NativeResourceDrawPlan next;if(!plan_native_resource_draw(profile,input,next,error))return false;
            // Use the actual before-image of this continuous CPU phase. Its
            // shared cache/buffer stores publish once before actors; GPU retries
            // can rebuild this private suffix without another colour update.
            if((next.colours.words!=input.colours.words||next.colours.known!=input.colours.known)&&!world.source_cpu_frame()){error="Resource dynamic colour presentation needs once-only shared owner";return false;}
            NativeGraphicsPacketFrame staged(*this);auto& storage=staged.storage_.state_;const auto base=next.buffer.coordinate;const auto end=std::uint64_t(base)+next.buffer.bytes.size();for(const auto& b:storage.buffers)if(base<std::uint64_t(b.base)+b.bytes.size()&&b.base<end)throw std::runtime_error("Resource auxiliary aliases main arena");if(!storage.auxiliary.empty()||storage.revision==UINT64_MAX||storage.emitted_packets>UINT64_MAX-next.quads-next.triangles)throw std::runtime_error("Resource auxiliary owner/count unavailable");
            NativePacketBuffer backing;backing.base=base;backing.bytes=next.buffer.bytes;backing.known=next.buffer.known;storage.auxiliary.push_back(std::move(backing));storage.emitted_packets+=next.quads+next.triangles;++storage.revision;staged.begin_.after.tables[staged.begin_.after.index]=next.table;staged.resource_initialization_sequence_=initialized->sequence;++staged.batches_;
            next.marker=published;next.scene_owner=scene_.owner;next.view_sequence=view.sequence;out=std::move(next);*this=std::move(staged);error.clear();return true;
        }catch(const std::exception& ex){error=std::string("Resource frame transaction: ")+ex.what();return false;}
    }
    NativeResourceDrawInput input;input.resource_known=true;input.table=begin_.after.tables[begin_.after.index];NativeResourceDrawPlan next;if(!plan_native_resource_draw(profile,input,next,error))return false;
    next.caller_skipped=true;next.marker=published;next.scene_owner=scene_.owner;next.view_sequence=view.sequence;static_assert(std::is_nothrow_move_assignable_v<NativeResourceDrawPlan>);out=std::move(next);++batches_;error.clear();return true;
}
}
