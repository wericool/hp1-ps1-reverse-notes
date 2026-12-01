#pragma once
#include "native-title-draw-caller.h"
#include "native-normal-model-frame.h"
#include "native-ground-shadow-frame.h"
#include "native-counter-packet-frame.h"
#include "native-particle-packet-frame.h"
#include "native-resource-draw-frame.h"
#include <optional>
#include "native-packet-draw-result.h"
#include "renderer_d3d11.h"
#include "native-map-depth-scratch.h"
#include <cstdio>
namespace hp1native {
struct NativeModelRenderCapture {
    bool map_caller_skipped=false;
    bool depth_scratch_prepared=false;std::uint64_t depth_scratch_parent_revision=0;
    OwnedNativeMapDepthScratch depth_scratch_after;
    bool counter_receipt_known=false,counter_was_already_presented=false;
    bool known=false,whole_game_frame_completed=false,counters_appended=false,particles_appended=false,resource_checked=false,cpu_published=false;
    std::uint64_t ordinal=0,completed_updates_before_step=0,view_sequence=0,view_renders=0,pool_revision=0,counter_update_before=0,counter_update_after=0,counter_sequence=0,counter_presentation=0;
    std::uint32_t scene_owner=0,render_word_78a08=0,tail_word_78a08=0;std::string scene;
    NativeGraphicsPacketFrame frame;NativeMode5ScenePackets map;NativeNormalModelFramePlan models;NativeGroundShadowFramePlan shadows;NativeCounterPacketPlan counters;NativeParticlePacketPlan particles;NativeResourceDrawPlan resource;OwnedNativePacketDraw draw;
};
// Immutable archive cache plus ONE last accepted private render result. An ephemeral pending CPU candidate survives GPU retries. No
// second mutable actor world/process,gameplay update or host pose generation.
struct NativeModelCaptureSummary {
    bool cpu_published=false,map_caller_skipped=false,resource_caller_skipped=false;
    unsigned model_members=0,models=0,model_skipped=0,model_packets=0,shadow_members=0,shadow_packets=0;
    unsigned counter_quads=0,particle_members=0,particle_nodes=0,resource_quads=0,resource_triangles=0;
};
class NativeModelRenderCaptureOwner {
    NativeMapDepthSceneProfile depth_profile_;OwnedNativeMapDepthScratch depth_scratch_;
    bool ready_=false;NativeMode5MapProfile map_;NativeActorPacketSourceProfile actors_;NativeGroundShadowProfile shadows_;NativeCounterPacketProfile counters_;NativeParticlePacketProfile particles_;NativeResourceDrawProfile resource_;ActorArchive archive_;
    NativeModelRenderCapture last_;std::optional<NativeModelRenderCapture> pending_;
public:
    const NativeModelRenderCapture* snapshot()const noexcept{return last_.known?&last_:nullptr;}
private:
    friend class NativeColdSceneContext;
    friend class NativePcSession; // only the session can admit the pre-actor callsite
    void cancel_pending()noexcept{pending_.reset();}
    bool begin_capture(const std::filesystem::path& gam,const std::filesystem::path& archiveRoot,const NativeColdSceneContext& world,const NativeSourceViewState& view,RendererD3D11& renderer,std::uint64_t completed,bool counterAlreadyPresented,std::uint64_t presentation,std::string& error){
        if(!presentation||last_.ordinal==UINT64_MAX||!world.entry()||!world.actor_pools()||!world.source_visibility()||!world.source_visibility()->model_render_word_known||!view.known||world.source_visibility()->sequence!=view.sequence){error="Model render capture requires same pre-step visibility/world phase";return false;}
        if(pending_){if(pending_->scene_owner!=world.scene_reference_owner()||pending_->pool_revision!=world.actor_pools()->last_sequence||pending_->view_sequence!=view.sequence||pending_->completed_updates_before_step!=completed||pending_->counter_presentation!=presentation){error="Pending render capture phase changed;cancel stale request";return false;}error.clear();return true;}
        try{
            if(!ready_){NativeMode5MapProfile map;NativeActorPacketSourceProfile actors;NativeGroundShadowProfile shadows;NativeCounterPacketProfile counters;NativeParticlePacketProfile particles;NativeResourceDrawProfile resource;if(!prepare_native_mode5_map(gam,map,error)||!prepare_native_actor_packet_source(gam,actors,error)||!prepare_native_ground_shadows(gam,shadows,error)||!prepare_native_counter_packets(gam,counters,error)||!prepare_native_particle_packets(gam,particles,error)||!prepare_native_resource_draw(gam,resource,error))return false;map_=std::move(map);actors_=std::move(actors);shadows_=std::move(shadows);counters_=std::move(counters);particles_=std::move(particles);resource_=std::move(resource);ready_=true;}
            const auto path=archiveRoot/world.entry()->filename;if(archive_.source!=path){ActorArchive next;if(!load_actor_archive(path,next,error))return false;archive_=std::move(next);}
            // Detached read-only render input from the actual visibility receipt.
            // 21F3C tail has advanced the process word for the later game step;
            // map/model rendering earlier in the source uses its prior value.
            auto renderView=view;renderView.word_78a08=world.source_visibility()->model_render_word_78a08;
            NativeModelRenderCapture next;next.ordinal=last_.ordinal+1;next.completed_updates_before_step=completed;next.view_sequence=view.sequence;next.view_renders=view.renders;next.pool_revision=world.actor_pools()->last_sequence;next.counter_receipt_known=world.counter_effect_frame()&&world.counter_effect_frame()->known;next.counter_was_already_presented=counterAlreadyPresented;next.counter_update_before=next.counter_receipt_known?world.counter_effect_frame()->update:0;next.counter_presentation=presentation;
            // Presentation ordinals belong to the process. A newly constructed
            // scene has no previous51D44 receipt,not a reset process ordinal.
            if(counterAlreadyPresented){const auto* counter=world.counter_effect_frame();if(!counter||!counter->known||counter->update!=presentation){error="Already presented counter receipt differs from actual presentation";return false;}}next.render_word_78a08=renderView.word_78a08;next.tail_word_78a08=view.word_78a08;next.scene_owner=world.scene_reference_owner();next.scene=world.entry()->filename;
            bool thresholdKnown=false;std::uint32_t threshold=0;for(const auto& w:world.scene()->writes)if(w.coordinate==0x7b60c&&w.width==4){thresholdKnown=true;threshold=w.value;}
            if(!world.prepare_source_packet_frame(renderer,next.frame,error))return false;
            const auto* cpu=world.source_cpu_frame();
            if(cpu&&(cpu->title_prefix||cpu->load_menu_prefix||cpu->story_menu_prefix)){
                const auto* menu=world.pending_source_menu_world();
                if(!menu||!menu->geometry.begun||cpu->published||!menu->geometry.visibility_returned||
                   menu->geometry.visibility_sequence!=view.sequence||menu->geometry.process!=view.process_id||
                   menu->geometry.ordinal!=cpu->ordinal||!menu->actor_zones.returned||!menu->world_prefix.returned||
                   (menu->world_prefix.camera_slot?(!menu->world_prefix.map_returned||!world.source_visibility()->camera_present):(menu->world_prefix.next_pc!=0x27344||world.source_visibility()->camera_present))){
                    error="Menu geometry lost its current27334 camera/map result";return false;
                }
                next.map_caller_skipped=!menu->world_prefix.camera_slot;
            }
            if(next.map_caller_skipped){/* Actual27334 skips1DF98;no map packet child. */}
            else if(world.source_visibility()->mode==5){
                if(!next.frame.append_map_scene(map_,*world.scene(),*world.source_visibility(),renderView,threshold,thresholdKnown,next.map,error))return false;
            }else if(world.source_visibility()->mode==2){
                const auto* cpu=world.source_cpu_frame();
                if(!cpu||!cpu->begun||cpu->published){error="Mode2 map capture needs actual unpublished CPU prefix";return false;}
                if(!depth_profile_.ready&&!prepare_native_map_depth_scene(gam,depth_profile_,error))return false;
                FinuRegion actual;std::uint32_t selector=0;
                if(!world.snapshot_source_hud_descriptors(actual,selector,error))return false;
                NativeCellBuffer descriptors{actual.coordinate,std::move(actual.bytes),std::move(actual.known)};
                NativeMapDepthBinding binding;
                if(!depth_scratch_.bind(view,next.scene_owner,descriptors,binding,error)||
                   !next.frame.append_depth_map_scene(depth_profile_,*world.scene(),*world.source_visibility(),view,binding,error)||
                   !depth_scratch_.prepare_commit(*next.frame.depth_map_publication(),binding,next.depth_scratch_after,error))return false;
                next.depth_scratch_prepared=true;next.depth_scratch_parent_revision=depth_scratch_.snapshot().revision;
            }else{error="Native map capture renderer mode is not recovered";return false;}
            if(!next.frame.append_current_normal_models(actors_,world,renderView,archive_,next.models,error)||!next.frame.append_current_ground_shadows(shadows_,world,renderView,next.shadows,error))return false;
            static_assert(std::is_nothrow_move_constructible_v<NativeModelRenderCapture>);pending_.emplace(std::move(next));error.clear();return true;
        }catch(const std::exception& ex){error=std::string("Pre-step model render capture: ")+ex.what();return false;}
    }
    bool finish_capture(NativeColdSceneContext& world,const NativeSourceViewState& view,RendererD3D11& renderer,std::string& error,bool gpu=true,NativeModelCaptureSummary* summary=nullptr){
        if(!pending_){error="Counter/GPU continuation requires pending model frame";return false;}
        auto& next=*pending_;const auto* source=world.counter_effect_frame();const auto* pool=world.particle_boot();
        if(!source||!pool||next.scene_owner!=world.scene_reference_owner()||next.pool_revision!=world.actor_pools()->last_sequence||next.view_sequence!=view.sequence||source->update!=next.counter_presentation||source->sequence!=pool->last_sequence||source->source_view_sequence!=view.sequence){error="Counter/GPU continuation differs from one actual51D44 receipt";return false;}
        if(!next.counters_appended){
            if(!next.frame.append_current_counter_effects(counters_,world,view,next.counters,error))return false;
            next.counter_update_after=source->update;next.counter_sequence=source->sequence;next.counters_appended=true;
        }else if(next.counter_sequence!=source->sequence){error="Pending counter packets became stale before GPU retry";return false;}
        if(!next.particles_appended){if(!next.frame.append_current_particles(particles_,world,view,next.particles,error))return false;next.particles_appended=true;}
        if(!next.resource_checked){if(!next.frame.append_current_resource_draw(resource_,world,view,next.resource,error))return false;next.resource_checked=true;}
        if(world.source_cpu_frame()&&!next.cpu_published){
            if(next.depth_scratch_prepared&&depth_scratch_.snapshot().revision!=next.depth_scratch_parent_revision){error="Pending map scratch owner changed before CPU publication";return false;}
            if(!world.publish_source_cpu_frame(renderer,next.frame,next.resource,view.sequence,error))return false;
            if(next.depth_scratch_prepared){
                depth_scratch_=std::move(next.depth_scratch_after);
                const auto* map=next.frame.depth_map_publication();
                if(depth_scratch_.snapshot().revision==1||depth_scratch_.snapshot().revision%60==0)
                    std::printf("SOURCE_MAP_DEPTH_CAPTURE scene=%s owner=%u process=%llu view=%llu scratch_revision=%llu candidates=%u faces=%u ordinary=%u deferred=%u near_triangles=%u near_quads=%u DMA_nodes=%u fixed_palette_nodes=%u source=1BD38/56390/565EC CPU_committed=1 GPU_retry_replays_source=0 unknown_preimages_preserved=1\n",
                        next.scene.c_str(),next.scene_owner,static_cast<unsigned long long>(map->process),static_cast<unsigned long long>(map->view_sequence),
                        static_cast<unsigned long long>(depth_scratch_.snapshot().revision),unsigned(map->map.batches.size()),map->map.faces,map->map.ordinary,map->map.deferred_faces,
                        map->map.near_triangles,map->map.near_quads,map->dma_nodes,map->fixed_palette_nodes);
            }
            next.cpu_published=true;
        }
        if(!gpu){
            if(summary){NativeModelCaptureSummary r;r.cpu_published=next.cpu_published;r.map_caller_skipped=next.map_caller_skipped;r.resource_caller_skipped=next.resource.caller_skipped;
                r.model_members=next.models.members;r.models=next.models.models;r.model_skipped=next.models.skipped;r.model_packets=next.models.normal_packets+next.models.environment_packets;
                r.shadow_members=next.shadows.members;r.shadow_packets=next.shadows.emitted;r.counter_quads=next.counters.quads;r.particle_members=next.particles.members;r.particle_nodes=next.particles.dma_nodes;
                r.resource_quads=next.resource.quads;r.resource_triangles=next.resource.triangles;*summary=r;}
            pending_.reset();error.clear();return true;
        }
        OwnedNativePacketDraw draw;if(!renderer.render_source_packet_candidate(next.frame,world,draw,error))return false;
        if(!draw.snapshot().gpu_completed||draw.snapshot().whole_frame_completed){error="Partial source capture must complete GPU without whole-frame claim";return false;}
        next.draw=std::move(draw);next.known=true;static_assert(std::is_nothrow_move_assignable_v<NativeModelRenderCapture>);last_=std::move(next);pending_.reset();error.clear();return true;
    }

};
}
