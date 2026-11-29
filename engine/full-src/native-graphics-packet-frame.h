#pragma once
#include "native-graphics-ordering-owner.h"
#include "native-packet-storage.h"
#include "native_tpsx_gpu_image.h"
#include "native_font_palette.h"
#include "native-hud-sprite.h"
#include "native-mode5-map-selection.h"
#include "native-map-depth-publication.h"
namespace hp1native {
class RendererD3D11;
class NativeColdSceneContext;
class OwnedNativeLoadingPackets;struct FinuLoadPrefixSnapshot;
struct NativeActorPacketSourceProfile;struct NativeNormalModelFramePlan;struct ActorArchive;class NativeResourceDrawProfile;struct NativeResourceDrawPlan;class NativeGroundShadowProfile;struct NativeGroundShadowFramePlan;class NativeCounterPacketProfile;struct NativeCounterPacketPlan;
struct NativeGraphicsFrameScene {
    std::uint32_t owner=0,scene_gate=0,flags=0,cutoff=0;
    std::array<std::uint32_t,2> bases{};
    std::uint64_t heap_generation=0,allocation_sequence=0;
    bool known=false;
};
class NativeGraphicsPacketFrame {
    NativeGraphicsFrameScene scene_;
    NativeOrderingFramePlan begin_;
    OwnedNativePacketStorage storage_;
    OwnedNativeTpsxGpuImage image_;
    OwnedNativeFontBitmap reflection_bitmap_;OwnedNativeFontPalette reflection_palette_;
    std::uint64_t cpu_ordinal_=0,completed_pool_revision_=0,cpu_publication_sequence_=0,font_sequence_=0,geometry_pool_revision_=0,geometry_particle_revision_=0;
    std::uint64_t reflection_generation_=0,reflection_sequence_=0,reflection_fingerprint_=0;
    std::uint64_t model_pool_revision_=0,counter_pool_revision_=0,resource_initialization_sequence_=0;
    unsigned environment_packets_=0,pending_environment_resources_=0,pending_fade_resources_=0;
    std::vector<std::array<std::uint8_t,12>> descriptors_;
    NativeGraphicsLiveLayoutSnapshot layout_;NativeGraphicsSdkSnapshot sdk_;NativeGraphicsDisplaySnapshot display_;
    std::array<std::uint32_t,6> draw_{};std::filesystem::path gam_;
    RendererD3D11* renderer_=nullptr;
    std::uint64_t ordering_revision_=0,layout_revision_=0,device_=0,fence_=0,storage_revision_=0;
    unsigned batches_=0,near_pending_=0,pending_texture_resources_=0;
    unsigned pending_window_packets_=0;std::uint64_t window_sequence_=0;
    std::vector<std::uint32_t> glyph_commands_;
    std::vector<std::uint32_t> book_commands_;
    std::array<std::uint32_t,2> feedback_commands_{};unsigned feedback_index_=0;
    std::uint64_t source_process_=0,source_phase_=0;
    std::vector<NativeMode5MapBatchJournal> map_journal_;
    std::shared_ptr<const NativeMapDepthPublication> depth_map_;
    std::shared_ptr<const OwnedNativeLoadingPackets> loading_packets_;
    std::shared_ptr<const FinuLoadPrefixSnapshot> loading_font_;
    void stage_loading_storage(const NativePacketStorageSnapshot& storage){storage_.state_=storage;}
    friend class RendererD3D11;
    friend class NativeColdSceneContext;
    // Copying is available only to fallible private-frame transactions.
    NativeGraphicsPacketFrame(const NativeGraphicsPacketFrame&)=default;
public:
    NativeGraphicsPacketFrame()=default;
    NativeGraphicsPacketFrame& operator=(const NativeGraphicsPacketFrame&)=delete;
    NativeGraphicsPacketFrame(NativeGraphicsPacketFrame&& other)noexcept{*this=std::move(other);}
    NativeGraphicsPacketFrame& operator=(NativeGraphicsPacketFrame&& other)noexcept{
        if(this!=&other){loading_packets_=std::move(other.loading_packets_);loading_font_=std::move(other.loading_font_);}
        feedback_commands_=other.feedback_commands_;feedback_index_=other.feedback_index_;
        if(this!=&other){book_commands_=std::move(other.book_commands_);depth_map_=std::move(other.depth_map_);}
        static_assert(std::is_nothrow_move_assignable_v<NativeOrderingFramePlan> && std::is_nothrow_move_assignable_v<OwnedNativePacketStorage>);
        if(this!=&other){glyph_commands_=std::move(other.glyph_commands_);pending_window_packets_=other.pending_window_packets_;window_sequence_=other.window_sequence_;cpu_ordinal_=other.cpu_ordinal_;completed_pool_revision_=other.completed_pool_revision_;cpu_publication_sequence_=other.cpu_publication_sequence_;font_sequence_=other.font_sequence_;geometry_pool_revision_=other.geometry_pool_revision_;geometry_particle_revision_=other.geometry_particle_revision_;scene_=other.scene_;begin_=std::move(other.begin_);storage_=std::move(other.storage_);renderer_=std::exchange(other.renderer_,nullptr);image_=std::move(other.image_);reflection_bitmap_=std::move(other.reflection_bitmap_);reflection_palette_=std::move(other.reflection_palette_);reflection_generation_=other.reflection_generation_;reflection_sequence_=other.reflection_sequence_;reflection_fingerprint_=other.reflection_fingerprint_;model_pool_revision_=other.model_pool_revision_;counter_pool_revision_=other.counter_pool_revision_;resource_initialization_sequence_=other.resource_initialization_sequence_;environment_packets_=other.environment_packets_;pending_environment_resources_=other.pending_environment_resources_;pending_fade_resources_=other.pending_fade_resources_;descriptors_=std::move(other.descriptors_);layout_=other.layout_;sdk_=other.sdk_;display_=other.display_;draw_=other.draw_;gam_=std::move(other.gam_);
            ordering_revision_=other.ordering_revision_;layout_revision_=other.layout_revision_;device_=other.device_;fence_=other.fence_;storage_revision_=other.storage_revision_;batches_=other.batches_;near_pending_=other.near_pending_;map_journal_=std::move(other.map_journal_);pending_texture_resources_=other.pending_texture_resources_;source_process_=other.source_process_;source_phase_=other.source_phase_;}return *this;
    }
    bool prepared()const noexcept{return renderer_!=nullptr;}
    const NativeGraphicsFrameScene& scene()const noexcept{return scene_;}
    const NativeOrderingFramePlan& begin()const noexcept{return begin_;}
    const NativePacketStorageSnapshot& storage()const noexcept{return storage_.snapshot();}
    unsigned batches()const noexcept{return batches_;}
    unsigned near_pending()const noexcept{return near_pending_;}
    unsigned pending_texture_resources()const noexcept{return pending_texture_resources_;}
    unsigned pending_window_packets()const noexcept{return pending_window_packets_;}
    const std::array<std::uint32_t,2>& framebuffer_feedback_commands()const noexcept{return feedback_commands_;}
    bool reflection_resources_ready()const noexcept {const auto& b=reflection_bitmap_.snapshot();const auto& p=reflection_palette_.snapshot();return reflection_generation_&&reflection_sequence_&&reflection_fingerprint_&&b.resident&&p.resident&&b.source_x==960&&b.source_y==256&&b.width==16&&b.height==64&&p.source_x==960&&p.source_y==320&&p.width==16&&p.height==1;}
    // Releasing a frame's optional lease can only make reflection unresolved;
    // it cannot clear a requirement or disturb the separate fading marker.
    bool release_reflection_binding(std::string& error){
        if(!prepared()||std::uint64_t(environment_packets_)+pending_fade_resources_>UINT32_MAX){error="Reflection lease release requires bounded prepared frame";return false;}
        reflection_bitmap_={};reflection_palette_={};reflection_generation_=reflection_sequence_=reflection_fingerprint_=0;
        pending_environment_resources_=environment_packets_;pending_texture_resources_=pending_environment_resources_+pending_fade_resources_;error.clear();return true;
    }
    unsigned environment_packets()const noexcept{return environment_packets_;}
    unsigned pending_environment_resources()const noexcept{return pending_environment_resources_;}
    unsigned pending_fade_resources()const noexcept{return pending_fade_resources_;}
    const NativeFontBitmapSnapshot& reflection_bitmap()const noexcept{return reflection_bitmap_.snapshot();}
    const NativeFontPaletteSnapshot& reflection_palette()const noexcept{return reflection_palette_.snapshot();}
    const std::vector<NativeMode5MapBatchJournal>& map_journal()const noexcept{return map_journal_;}
    const NativeMapDepthPublication* depth_map_publication()const noexcept{return depth_map_.get();}
    bool append_depth_map_scene(const NativeMapDepthSceneProfile& profile,const DpsxLoadPrefixSnapshot& scene,
        const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,
        const NativeMapDepthBinding& binding,std::string& error){
        if(!prepared()||depth_map_||visibility.mode!=2||scene_.scene_gate!=2||visibility.scene_owner!=scene_.owner||
           visibility.far_clip!=scene_.cutoff||scene.heap_generation!=scene_.heap_generation||
           storage_.snapshot().allocation_sequence!=scene_.allocation_sequence||
           (source_process_&&source_process_!=view.process_id)||(source_phase_&&source_phase_!=view.sequence)){
            error="Depth map differs from prepared authentic frame or was already appended";return false;
        }
        if(binding.descriptors.bytes.size()!=12ull*descriptors_.size()||binding.descriptors.known.size()!=binding.descriptors.bytes.size()){
            error="Depth map descriptor extent differs from current scene texture owner";return false;
        }
        for(unsigned j=0;j<descriptors_.size();++j)for(unsigned k=0;k<12;++k)
            if(binding.descriptors.known[12*j+k]!=1||binding.descriptors.bytes[12*j+k]!=descriptors_[j][k]){
                error="Depth map descriptors differ from actual current scene textures";return false;
            }
        try{
            auto next=std::make_shared<NativeMapDepthPublication>();
            if(!prepare_native_map_depth_publication(profile,scene,visibility,view,begin_.after,storage_,binding,*next,error))return false;
            if(next->map.batches.size()>UINT32_MAX-batches_||next->fixed_palette_nodes>UINT32_MAX-pending_fade_resources_||
               next->fixed_palette_nodes>UINT32_MAX-pending_texture_resources_){error="Depth map frame counters exhausted";return false;}
            auto backing=storage_;backing.state_=next->storage;auto order=next->ordering;
            storage_=std::move(backing);begin_.after=std::move(order);batches_+=unsigned(next->map.batches.size());
            pending_fade_resources_+=next->fixed_palette_nodes;pending_texture_resources_+=next->fixed_palette_nodes;
            source_process_=view.process_id;source_phase_=view.sequence;depth_map_=std::move(next);error.clear();return true;
        }catch(const std::exception& e){error=e.what();return false;}
    }
    // Caller must first materialize the source relight/face image at this phase.
    // All ordinary batches and their near inputs publish ONLY into this private
    // frame. The perpiece1D184 map continuation completes;whole GPUframe does not.
    bool append_map_scene(const NativeMode5MapProfile& profile,const DpsxLoadPrefixSnapshot& scene,
        const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,std::uint32_t threshold,bool threshold_known,
        NativeMode5ScenePackets& out,std::string& error){
        if(!prepared()||visibility.scene_owner!=scene_.owner||visibility.mode!=scene_.scene_gate||visibility.far_clip!=scene_.cutoff||(source_process_&&source_process_!=view.process_id)||(source_phase_&&source_phase_!=view.sequence)){error="Map scene differs from prepared authentic frame";return false;}
        try{NativeMode5ScenePackets planned;if(!plan_native_mode5_scene_packets(profile,scene,visibility,view,threshold,threshold_known,descriptors_,begin_.after,storage_,planned,error))return false;
            if(planned.journal.size()>UINT32_MAX-batches_||planned.near_pending>UINT32_MAX-near_pending_){error="Map frame journal count exhausted";return false;}
            auto backing=planned.storage;auto ordering=planned.ordering;auto journal=map_journal_;
            journal.insert(journal.end(),planned.journal.begin(),planned.journal.end());
            const auto count=unsigned(planned.journal.size()),nearCount=planned.near_pending;
            static_assert(std::is_nothrow_move_assignable_v<NativeMode5ScenePackets>);
            out=std::move(planned);storage_=std::move(backing);begin_.after=std::move(ordering);map_journal_=std::move(journal);batches_+=count;near_pending_+=nearCount;source_process_=view.process_id;source_phase_=view.sequence;error.clear();return true;
        }catch(const std::bad_alloc&){error="Map scene staging allocation refused before private frame publication";return false;}
    }
    bool append_current_resource_draw(const NativeResourceDrawProfile&,const NativeColdSceneContext&,const NativeSourceViewState&,NativeResourceDrawPlan&,std::string&);
    bool append_current_particles(const NativeParticlePacketProfile&,const NativeColdSceneContext&,const NativeSourceViewState&,NativeParticlePacketPlan&,std::string&);
    bool append_current_counter_effects(const NativeCounterPacketProfile&,const NativeColdSceneContext&,const NativeSourceViewState&,NativeCounterPacketPlan&,std::string&);
    bool append_current_ground_shadows(const NativeGroundShadowProfile&,const NativeColdSceneContext&,const NativeSourceViewState&,NativeGroundShadowFramePlan&,std::string&);
    bool append_current_normal_models(const NativeActorPacketSourceProfile&,const NativeColdSceneContext&,const NativeSourceViewState&,const ActorArchive&,NativeNormalModelFramePlan&,std::string&);
    bool append_actor_normal(const NativeRigidActorOrderProfile& profile,const NativeActorNormalPacketInput& input,NativeActorNormalPacketPlan& out,std::string& error){
        if(!prepared()||input.source_scene_owner!=scene_.owner||!input.source_actor_slot||!input.source_process||!input.source_sequence||batches_==UINT32_MAX||input.descriptors!=descriptors_||(source_process_&&source_process_!=input.source_process)||(source_phase_&&source_phase_!=input.source_sequence)){error="Actor packet producer differs from current scene/frame/resource phase";return false;}
        NativeActorNormalPacketPlan planned;if(!plan_native_actor_normal_packets(profile,input,planned,error))return false;
        if(planned.black_clut_packets>UINT32_MAX-pending_texture_resources_){error="Actor pending resource count exhausted";return false;}
        if(!append_native_actor_normal_packets(profile,input,begin_.after,storage_,out,error))return false;
        // Source flag4 fading uses fixedCLUT3FE0 outside the immutable scene
        // material binding. Never silently sample an unrelated TPSX palette.
        pending_texture_resources_+=out.black_clut_packets;pending_fade_resources_+=out.black_clut_packets;++batches_;source_process_=input.source_process;source_phase_=input.source_sequence;return true;
    }
    bool append_actor_model(const NativeRigidActorOrderProfile& profile,const NativeActorEnvironmentPacketProfile& environmentProfile,const NativeActorModelPacketInput& source,NativeActorModelPacketPlan& out,std::string& error){
        if(!source.normal){error="Model packet source input unavailable";return false;}const auto& input=*source.normal;
        if(!prepared()||input.source_scene_owner!=scene_.owner||!input.source_actor_slot||!input.source_process||!input.source_sequence||batches_==UINT32_MAX||input.descriptors!=descriptors_||(source_process_&&source_process_!=input.source_process)||(source_phase_&&source_phase_!=input.source_sequence)){error="Actor packet producer differs from current scene/frame/resource phase";return false;}
        NativeActorModelPacketPlan planned;if(!plan_native_actor_model_packets(profile,environmentProfile,source,planned,error))return false;
        const auto missingEnvironment=reflection_resources_ready()?0u:planned.pending_environment_resources;
        if(std::uint64_t(planned.packets.black_clut_packets)+missingEnvironment>UINT32_MAX-pending_texture_resources_||planned.environment_packets>UINT32_MAX-environment_packets_){error="Actor pending resource count exhausted";return false;}
        if(!append_native_actor_model_packets(profile,environmentProfile,source,begin_.after,storage_,out,error))return false;
        // Only the exact current scene-finish reflection capability resolves503C/3F.
        // Its binding never resolves the separate3FE0 fading resource.
        environment_packets_+=out.environment_packets;pending_environment_resources_+=missingEnvironment;pending_fade_resources_+=out.packets.black_clut_packets;pending_texture_resources_+=out.packets.black_clut_packets+missingEnvironment;++batches_;source_process_=input.source_process;source_phase_=input.source_sequence;return true;
    }
    // The recovered HUD caller must supply its real widget/control/selector
    // state. This appends into the same private frame; it cannot publish a
    // whole frame or resolve the fixed3FE0 palette requirement.
    bool append_hud_sprite(const NativeHudSpriteProfile& profile,const NativeHudSpriteInput& input,const NativeHudSpriteCall& call,NativeHudSpritePlan& out,std::string& error){
        if(!prepared()||batches_==UINT32_MAX||begin_.after.index>1){error="HUD sprite needs current prepared frame";return false;}
        const auto index=begin_.after.index;const auto& buffer=storage_.state_.buffers[index];
        if(!input.frame_known||input.index!=index||input.cursor!=begin_.after.packet_cursors[index]||input.head!=begin_.after.tables[index].words[0]||input.table_coordinate!=begin_.after.current_table||input.packet.coordinate!=buffer.base||input.packet.bytes!=buffer.bytes||input.packet.known!=buffer.known||input.descriptors.bytes.size()!=12ull*descriptors_.size()||input.descriptors.known.size()!=input.descriptors.bytes.size()){
            error="HUD sprite backing/OT/descriptor preimage differs from actual frame";return false;
        }
        for(unsigned n=0;n<descriptors_.size();++n)for(unsigned j=0;j<12;++j)if(input.descriptors.known[12*n+j]!=1||input.descriptors.bytes[12*n+j]!=descriptors_[n][j]){error="HUD sprite descriptors differ from actual scene owner";return false;}
        NativeHudSpritePlan next;if(!plan_native_hud_sprite(profile,input,call,next,error))return false;
        const unsigned fade=next.emitted==2?1u:0u;
        if(storage_.state_.revision==UINT64_MAX||storage_.state_.emitted_packets>UINT64_MAX-next.emitted||pending_fade_resources_>UINT32_MAX-fade||pending_texture_resources_>UINT32_MAX-fade){error="HUD sprite publication metadata exhausted";return false;}
        if(next.descriptors.bytes!=input.descriptors.bytes||next.descriptors.known!=input.descriptors.known){error="HUD temporary descriptor writes did not restore source owner";return false;}
        auto bytes=next.packet.bytes;auto known=next.packet.known;
        static_assert(std::is_nothrow_move_assignable_v<NativeHudSpritePlan>);
        out=std::move(next);
        if(out.emitted){storage_.state_.buffers[index].bytes=std::move(bytes);storage_.state_.buffers[index].known=std::move(known);begin_.after.packet_cursors[index]=out.cursor;begin_.after.tables[index].words[0]=out.head;storage_.state_.emitted_packets+=out.emitted;++storage_.state_.revision;pending_fade_resources_+=fade;pending_texture_resources_+=fade;}
        ++batches_;return true;
    }
    bool append_untextured(const NativeUntexturedPacketProfile& profile,const ParticleLiveRecord& record,std::uint32_t xy,std::uint32_t depth,NativeUntexturedPacketPlan& out,std::string& error){
        if(!prepared()||batches_==UINT32_MAX){error="Particle packet requires a prepared authentic scene frame";return false;}
        if(!append_native_untextured_packet(profile,record,xy,depth,begin_.after,storage_,out,error))return false;
        ++batches_;return true;
    }
    bool append_mode5(const NativeMode5MapProfile& profile,const NativeMode5PacketInput& input,NativeMode5PacketPlan& out,std::string& error){
        if(!prepared()||batches_==UINT32_MAX||input.faces.size()>UINT32_MAX-near_pending_){error="Map packet requires prepared frame and bounded source counters";return false;}
        if(input.descriptors!=descriptors_){error="Map descriptors differ from actual current scene texture resources";return false;}
        if(!append_native_mode5_packet(profile,input,begin_.after,storage_,out,error))return false;
        ++batches_;near_pending_+=out.near_count;return true;
    }
};
bool prepare_source_packet_frame_from_scene(RendererD3D11&,const std::filesystem::path&,const NativeGraphicsFrameScene&,const OwnedNativePacketStorage&,const OwnedNativeTpsxGpuImage&,const std::vector<std::array<std::uint8_t,12>>&,NativeGraphicsPacketFrame&,std::string&,const NativeOrderingFramePlan* = nullptr);

}
