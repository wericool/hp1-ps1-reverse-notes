#pragma once
#include "native-graphics-packet-frame.h"
#include "native-actor-packet-source.h"
namespace hp1native {
struct NativeNormalModelFramePlan {
    std::vector<NativeActorPacketSource> sources;
    std::vector<NativeActorModelPacketPlan> packets;
    unsigned members=0,skipped=0,models=0,environment_packets=0,normal_packets=0;
    bool whole_actor_stream_completed=false; // effects/fonts/special members remain separate
};
// Consume every current normal-list member in the original linked-list order.
// A clipped/hidden/model-less source is an original skip,not a host candidate
// filter. Any unsupported/unknown member refuses the ENTIRE private suffix.
// Source snapshots remain immutable;this is not full-frame publication/cadence.
inline bool NativeGraphicsPacketFrame::append_current_normal_models(const NativeActorPacketSourceProfile& profile,const NativeColdSceneContext& world,const NativeSourceViewState& view,const ActorArchive& archive,NativeNormalModelFramePlan& out,std::string& error){
    if(!prepared()||!profile.ready||!view.known||!view.process_id||!view.sequence||(source_process_&&source_process_!=view.process_id)||(source_phase_&&source_phase_!=view.sequence)){error="Normal-model frame requires current prepared scene/view/profile";return false;}
    NativeGraphicsFrameScene current;if(!world.snapshot_source_frame_scene(current,error))return false;
    if(!current.known||current.owner!=scene_.owner||current.heap_generation!=scene_.heap_generation||current.allocation_sequence!=scene_.allocation_sequence||current.bases!=scene_.bases||current.scene_gate!=scene_.scene_gate||current.flags!=scene_.flags||current.cutoff!=scene_.cutoff||!world.entry()||archive.source.filename()!=world.entry()->filename){error="Normal-model frame source/archive differs from prepared scene";return false;}
    if(model_pool_revision_&&(!world.actor_pools()||model_pool_revision_!=world.actor_pools()->last_sequence)){error="Normal-model frame actor pool epoch changed";return false;}
    NativeActorUpdateOrder order;if(!world.snapshot_actor_update_order(order,error))return false;
    if(order.normal.size()>UINT32_MAX){error="Normal-model member count exhausted";return false;}
    try{
        NativeGraphicsPacketFrame staged(*this);NativeNormalModelFramePlan next;next.members=unsigned(order.normal.size());next.sources.reserve(order.normal.size());next.packets.reserve(order.normal.size());
        for(const auto& member:order.normal){
            NativeActorPacketSource source;if(!capture_native_actor_model_source(profile,world,view,member.record_index,staged.begin_.after,staged.storage_.snapshot(),source,error,&archive)){error="Normal-model record "+std::to_string(member.record_index)+" after "+std::to_string(next.models)+" models: "+error;return false;}
            if(source.skipped){++next.skipped;next.sources.push_back(std::move(source));continue;}
            NativeActorModelPacketPlan packets;if(!staged.append_actor_model(profile.rigid,profile.environment,source.model_input(),packets,error)){error="Normal-model record "+std::to_string(member.record_index)+" after "+std::to_string(next.models)+" models: "+error;return false;}
            if(std::uint64_t(next.environment_packets)+packets.environment_packets>UINT32_MAX||std::uint64_t(next.normal_packets)+packets.normal_packets>UINT32_MAX){error="Normal-model packet total exhausted";return false;}
            ++next.models;next.environment_packets+=packets.environment_packets;next.normal_packets+=packets.normal_packets;next.sources.push_back(std::move(source));next.packets.push_back(std::move(packets));
        }
        static_assert(std::is_nothrow_move_assignable_v<NativeNormalModelFramePlan>);
        staged.model_pool_revision_=world.actor_pools()->last_sequence;out=std::move(next);*this=std::move(staged);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Normal-model private transaction: ")+ex.what();return false;}
}
}
