#pragma once
#include "native-source-render-phase.h"
#include "native_cold_scene.h"
#include "native-actor-box-clip.h"
#include "native-actor-model-packets.h"
#include "native-packet-storage.h"
#include "native-actor-animated-geometry.h"
namespace hp1native {
struct NativeActorPacketSourceProfile {
    NativeRigidActorOrderProfile rigid;NativeActorBoxProfile box;NativeActorLightTables lights;NativeActorAnimatedGeometryProfile animated;NativeActorEnvironmentPacketProfile environment;
    std::uint8_t colour_code=0;bool ready=false;
};
inline bool prepare_native_actor_packet_source(const std::filesystem::path& gam,NativeActorPacketSourceProfile& out,std::string& error){
    NativeActorPacketSourceProfile next;if(!prepare_native_rigid_actor_order(gam,next.rigid,error)||!prepare_native_actor_box(gam,next.box,error)||!load_native_actor_light_tables(gam,next.lights,error)||!prepare_native_actor_animated_geometry(gam,next.animated,error)||!prepare_native_actor_environment_packets(gam,next.environment,error))return false;
    std::ifstream f(gam,std::ios::binary);f.seekg(0x77a73-0xf800);const auto code=f.get();if(code<0){error="Actor source RGBC code unavailable";return false;}next.colour_code=std::uint8_t(code);next.ready=true;out=std::move(next);error.clear();return true;
}
struct NativeActorPacketSource {
    NativeActorNormalPacketInput packets;NativeActorBoxInput box_input;NativeActorBoxPlan box;
    NativeRigidProjectionInput projection;NativeRigidProjectionPlan projected;
    NativeActorLightInput light_input;NativeActorLightState light_state;
    NativeActorAnimatedGeometryInput animated_input;NativeActorAnimatedGeometryPlan animated_plan;
    std::vector<std::uint16_t> rigid_environment_uv;std::vector<std::uint8_t> environment_known;
    bool environment=false;
    NativeActorModelPacketInput model_input()const {const auto& uv=animated?animated_plan.environment_uv:rigid_environment_uv;return {&packets,&uv,&environment_known,environment,true,true,0};}
    bool animated=false,pose_primary=false,pose_secondary=false;unsigned clip=0,animation_frame=0;
    unsigned model=0,record=0;std::uint32_t slot=0;bool skipped=false,lod=false;
    // Geometry given selected pose and lighting are separate from whole actor/pose scheduling.
    bool whole_actor_caller_completed=false;
};
// Capture ONE actual normal model producer from the SAME completed world/view.
// Animated poses require an explicit matching immutable archive. Morph clips
// refuse explicitly. A0bit10 yields both reflection and normal inputs. This is
// not an all-actor collector and never drops unsupported actors from a frame.
// Integer lighting uses current marker-owner ranges. Its separate original
// setup/normal-colour qualification does not establish whole actor scheduling.
inline bool capture_native_actor_model_source(const NativeActorPacketSourceProfile& profile,const NativeColdSceneContext& world,
    const NativeSourceViewState& view,unsigned record,const NativeOrderingFrameState& ordering,
    const NativePacketStorageSnapshot& storage,NativeActorPacketSource& out,std::string& error,const ActorArchive* archive=nullptr){
    const auto fail=[&](const char* why){error=why;return false;};
    NativeSourceRenderPhase renderPhase;if(!snapshot_native_source_render_phase(world,renderPhase,error))return false;
    const auto* scene=world.scene();const auto* pools=world.actor_pools();const auto* visibility=world.source_visibility();const auto* overlay=world.frame_texture_resources();
    if(!profile.ready||!scene||!pools||!view.known||!view.projection.known||!view.process_id||!view.sequence||!visibility||visibility->sequence!=view.sequence||visibility->scene_owner!=world.scene_reference_owner()||!overlay||!overlay->ready||scene->bytes.size()!=scene->known_bytes.size())return fail("Actor packets require SAME completed source world/view/resources");
    try{NativeActorUpdateOrder order;if(!world.snapshot_actor_update_order(order,error))return false;const NativeActorUpdateMember* member=nullptr;for(const auto& m:order.normal)if(m.record_index==record){if(member)return fail("Actor source record membership ambiguous");member=&m;}if(!member)return fail("Actor packet record is not current normal member");
        const auto read=[](const auto& b,const auto& k,std::uint64_t at,unsigned n){if(at+n>b.size()||b.size()!=k.size())throw std::runtime_error("Actor packet producer read outside owned bytes");std::uint32_t v=0;for(unsigned j=0;j<n;++j){if(!k[at+j])throw std::runtime_error("Actor packet producer consumed source byte unknown at "+std::to_string(at+j));v|=std::uint32_t(b[at+j])<<(8*j);}return v;};
        const auto& r=pools->normal;const auto slot=member->slot;const auto ar=[&](unsigned off,unsigned n=4){if(slot<r.base)throw std::runtime_error("Actor source slot below current pool");try{return read(r.bytes,r.byte_known,std::uint64_t(slot-r.base)+off,n);}catch(const std::exception& e){throw std::runtime_error("Actor field+"+std::to_string(off)+": "+e.what());}};const auto sr=[&](std::uint64_t off,unsigned n=4){return read(scene->bytes,scene->known_bytes,off,n);};const auto local=[&](std::uint32_t pointer){if(pointer<scene->base)throw std::runtime_error("Actor model pointer below current DPSX");return pointer-scene->base;};
        NativeActorPacketSource next;next.record=record;next.slot=slot;next.environment=(member->flags_a0&16u)!=0;
        const auto done=[&](){out=std::move(next);error.clear();return true;};
        auto model=ar(0xc8);if((member->flags_a0&0x800u)||!model||(member->flags_9c&0x01000084u)){next.skipped=true;return done();}
        const auto lod=ar(0xcc);if(lod){bool known=false;std::uint32_t threshold=0;for(const auto& w:scene->writes)if(w.coordinate==0x7b60c&&w.width==4){known=true;threshold=w.value;}if(!known)return fail("Actor source LOD threshold unavailable");std::uint32_t distance=0;for(unsigned j=0;j<3;++j){const auto d=ar(0x34+4*j)-view.eye[j];distance+=std::uint32_t(std::uint64_t(d)*d);}if(threshold<distance)model=lod;next.lod=model==lod;}
        unsigned matches=0;for(unsigned j=0;j<scene->models.size();++j)if(scene->base+scene->models[j].header==model){next.model=j;++matches;}if(matches!=1)return fail("Actor model does not uniquely match SAME source header");const auto h=local(model),face_count=sr(std::uint64_t(h)+84);if(!face_count){next.skipped=true;return done();}
        auto& box=next.box_input;box.projection_known=true;box.focal=view.projection.h_focal;box.offset_x=256*65536;box.offset_y=205*65536;for(unsigned j=0;j<32;++j){box.camera[j]=view.view[j];box.camera_known.set(j,view.view_known[j]!=0);const auto at=std::uint64_t(slot-r.base)+0x64+j;box.actor[j]=r.bytes.at(at);box.actor_known.set(j,r.byte_known.at(at)!=0);}for(unsigned j=0;j<72;++j){box.header[j]=scene->bytes.at(h+j);box.header_known.set(j,scene->known_bytes.at(h+j)!=0);}if(!plan_native_actor_box(profile.box,box,next.box,error))return false;if(next.box.clipped){next.skipped=true;return done();}
        // An allocated native context deliberately leaves actor144 pointer
        // bytes unknown. Constructor-known zero proves absence; otherwise
        // resolve its typed owner instead of decoding a fabricated pointer.
        bool contextAbsent=true;for(unsigned j=0;j<4;++j){const auto at=std::uint64_t(slot-r.base)+0x144+j;contextAbsent=contextAbsent&&r.byte_known.at(at)==1&&r.bytes.at(at)==0;}
        ActorGroupPose selectedPose;
        if(!next.lod&&ar(0x138)){
            if(!archive)return fail("Actor source animated projection requires matching archive");
            if(!world.entry()||archive->source.filename()!=world.entry()->filename||next.model>=archive->models.size()||archive->models[next.model].source.offset<archive->dpsx.offset||archive->models[next.model].source.offset-archive->dpsx.offset!=h)return fail("Actor animated archive/model does not bind SAME scene");
            const auto base=ar(0x138);unsigned clipMatches=0;
            for(unsigned j=0;j<archive->animations.size();++j){const auto off=archive->animations[j].source.offset;if(off>=archive->dpsx.offset&&scene->base+off-archive->dpsx.offset==base){next.clip=j;++clipMatches;}}
            if(clipMatches!=1)return fail("Actor source current base clip ambiguous");
            const auto& clip=archive->animations[next.clip];for(unsigned j:{0u,2u,4u,6u,8u,11u})if(sr(std::uint64_t(local(base))+4*j)!=clip.raw_header[j])return fail("Actor current clip/archive control differs");
            if(clip.raw_header[4]){return fail("Actor source morph vertices not yet joined");}next.animation_frame=ar(0x13c);
            ActorPrimaryPose primary;ActorSecondaryPose secondary;bool usePrimary=false,useSecondary=false;
            if(!contextAbsent){OwnedActorAnimationContext extra;if(!world.snapshot_actor_animation_context(record,extra,error))return false;
                const auto binding=[&](const ActorAnimationLayerReference& ref){return ref.kind==ActorAnimationLayerReference::Kind::ArchiveClip&&ref.archive_clip<archive->animations.size()&&archive->animations[ref.archive_clip].source.offset>=archive->dpsx.offset&&archive->animations[ref.archive_clip].source.offset-archive->dpsx.offset==ref.source_header;};
                if(extra.primary.kind!=ActorAnimationLayerReference::Kind::Null){if(!binding(extra.primary)||!extra.primary_frame.known||!extra.source_word_0c.known)return fail("Actor animated primary layer current binding unavailable");primary={extra.primary.archive_clip,extra.primary_frame.value,extra.source_word_0c.value};usePrimary=true;}
                if(extra.secondary.kind!=ActorAnimationLayerReference::Kind::Null){if(!binding(extra.secondary)||!extra.blend_weight.known||extra.blend_weight.value>4096)return fail("Actor animated secondary layer current binding unavailable");if(extra.blend_weight.value){if(!extra.secondary_frame.known)return fail("Actor animated secondary frame unknown");secondary={extra.secondary.archive_clip,extra.secondary_frame.value,extra.blend_weight.value};useSecondary=true;}}
            }
            if(!evaluate_actor_group_pose(*archive,next.model,next.clip,next.animation_frame,usePrimary?&primary:nullptr,useSecondary?&secondary:nullptr,selectedPose,error)){return false;}next.pose_primary=usePrimary;next.pose_secondary=useSecondary;next.animated=true;
        }
        const auto count=sr(std::uint64_t(h)+72),vertices=local(sr(std::uint64_t(h)+76)),normals=local(sr(std::uint64_t(h)+80)),faces=local(sr(std::uint64_t(h)+88));const auto rounded=next.animated?std::uint64_t(count)+2:(std::uint64_t(count)+2)/3*3;
        if(count>65535||vertices+8*rounded>scene->bytes.size()||normals+8*rounded>scene->bytes.size()||std::uint64_t(faces)+20ull*face_count>scene->bytes.size())return fail("Actor rigid geometry/normal/face extent outside SAME source owner");
        auto& projection=next.projection;projection.count=count;projection.count_known=projection.projection_known=true;projection.projection=next.box.composed;projection.bytes.assign(scene->bytes.begin()+vertices,scene->bytes.begin()+vertices+8*rounded);projection.known.assign(scene->known_bytes.begin()+vertices,scene->known_bytes.begin()+vertices+8*rounded);if(!next.animated&&!project_native_rigid_actor(profile.rigid,projection,next.projected,error))return false;
        auto& input=next.packets;
        auto& light=next.light_input;for(unsigned j=0;j<9;++j)light.rotation[j]=native_frustum_detail::s16(ar(0x64+2*j,2));for(unsigned j=0;j<3;++j)light.translation[j]=native_cell_detail::s32(ar(0x78+4*j));light.indices={std::uint8_t(ar(0x156,1)),std::uint8_t(ar(0x157,1))};light.own_bk[3]=std::uint8_t(ar(0x15b,1));if(light.own_bk[3])for(unsigned j=0;j<3;++j)light.own_bk[j]=std::uint8_t(ar(0x158+j,1));light.word_134=ar(0x134);light.flags_a0=member->flags_a0;light.depth_known=true;light.depth_sz=next.box.points[0].depth;if(!world.snapshot_source_actor_light_ranges(light.fog_ranges,error))return false;light.fog_ranges_known=true;
        std::uint32_t marker=0;bool marker_known=false;for(const auto& w:scene->writes)if(w.coordinate==0x78ad4&&w.width==4){marker=w.value;marker_known=true;}if(!marker_known||marker<scene->base)return fail("Actor source current light marker unavailable");
        // Existing lighting helper reads these defaults directly;qualify their
        // source knownness here instead of silently accepting placeholderbytes.
        for(unsigned j=0;j<18;++j){(void)sr(std::uint64_t(scene->map.header)+0x58+j,1);(void)sr(std::uint64_t(scene->map.header)+0x78+j,1);}for(unsigned j=0x34;j<0x47;++j)(void)sr(std::uint64_t(marker-scene->base)+j,1);
        NativeModelLightView lights;if(!prepare_native_model_lights(*scene,lights,error))return false;bool visible=false;if(!native_actor_light_setup(*scene,lights,profile.lights,light,marker,view.word_78a08,world.scene_light_log(),next.light_state,visible,error))return false;if(!visible){next.skipped=true;return done();}
        if(next.animated){auto& ai=next.animated_input;ai.count_known=ai.projection_known=ai.light_known=ai.pose_known=true;ai.environment=next.environment;ai.count=count;ai.projection=projection.projection;ai.light=next.light_state;ai.colour_code=profile.colour_code;ai.pose=std::move(selectedPose.groups);ai.vertices=projection.bytes;ai.vertex_known=projection.known;ai.normals.assign(scene->bytes.begin()+normals,scene->bytes.begin()+normals+8*rounded);ai.normal_known.assign(scene->known_bytes.begin()+normals,scene->known_bytes.begin()+normals+8*rounded);
            if(!plan_native_actor_animated_geometry(profile.animated,ai,next.animated_plan,error)){return false;}next.projected.count=count;next.projected.vertices=next.animated_plan.vertices;input.colours=next.animated_plan.colours;input.colour_known.assign(input.colours.size(),1);
        }else{
        input.colours.resize(std::size_t(rounded));input.colour_known.assign(std::size_t(rounded),1);if(next.environment)next.rigid_environment_uv.resize(std::size_t(rounded));for(unsigned j=0;j<rounded;++j){std::array<std::int16_t,3> n{};for(unsigned k=0;k<3;++k)n[k]=native_frustum_detail::s16(sr(std::uint64_t(normals)+8ull*j+2*k,2));if(next.environment)next.rigid_environment_uv[j]=native_actor_environment_uv(projection.projection.rotation,n);const auto rgb=native_actor_nct(next.light_state,next.light_state.llm,n);input.colours[j]=rgb[0]|(std::uint32_t(rgb[1])<<8)|(std::uint32_t(rgb[2])<<16)|(std::uint32_t(profile.colour_code)<<24);}
        }
        if(next.environment)next.environment_known.assign(next.animated?next.animated_plan.environment_uv.size():next.rigid_environment_uv.size(),1);
        input.vertices=next.projected.vertices;input.vertex_known.assign(input.vertices.size(),1);if(member->flags_9c&0x10000000u)for(auto& v:input.vertices)v.depth=std::uint16_t(v.depth>=256?v.depth-256:0);
        if(next.model>=overlay->face_textures.size()||overlay->face_textures[next.model].size()!=face_count){return fail("Actor source face overlay differs from SAME model");}
        for(unsigned f=0;f<face_count;++f){NativeActorNormalFace face;face.known.set();for(unsigned j=0;j<4;++j)face.indices[j]=std::uint16_t(sr(std::uint64_t(faces)+20ull*f+8+2*j,2));face.flags=std::uint16_t(sr(std::uint64_t(faces)+20ull*f+18,2));face.texture=overlay->face_textures[next.model][f];input.faces.push_back(face);}
        input.descriptors=overlay->descriptors;input.descriptor_known.resize(input.descriptors.size());for(unsigned j=0;j<input.descriptor_known.size();++j)input.descriptor_known[j].fill(std::uint8_t(j<overlay->temporary_base+overlay->journal_count));
        if(ordering.index>1||!storage.allocated){return fail("Actor source frame backing unavailable");}
        const auto index=ordering.index;const auto& buffer=storage.buffers[index];input.cursor=ordering.packet_cursors[index];if(buffer.base!=ordering.packet_bases[index]||input.cursor<buffer.base||std::uint64_t(input.cursor-buffer.base)>buffer.bytes.size())return fail("Actor source frame arena differs");input.capacity=unsigned(buffer.bytes.size()-(input.cursor-buffer.base));input.cursor_known=true;input.table=ordering.tables[index];input.word_134=light.word_134;input.word_134_known=true;input.fade_ir0=std::uint32_t(next.light_state.ir0);input.fade_known=true;input.source_scene_owner=world.scene_reference_owner();input.source_actor_slot=slot;input.source_record=record;input.source_process=view.process_id;input.source_sequence=view.sequence;
        return done();
    }catch(const std::exception& e){error=e.what();return false;}
}
inline bool capture_native_actor_normal_source(const NativeActorPacketSourceProfile& profile,const NativeColdSceneContext& world,
    const NativeSourceViewState& view,unsigned record,const NativeOrderingFrameState& ordering,const NativePacketStorageSnapshot& storage,
    NativeActorPacketSource& out,std::string& error,const ActorArchive* archive=nullptr){
    NativeActorPacketSource next;if(!capture_native_actor_model_source(profile,world,view,record,ordering,storage,next,error,archive))return false;
    if(next.environment&&!next.skipped){error="A0bit10 requires complete model packet producer, not normal-only suffix";return false;}
    out=std::move(next);error.clear();return true;
}

}
