#pragma once
#include "dpsx_load_prefix.h"
#include "actor_pool_bootstrap.h"
#include "model_texture_overlay.h"
#include "process_frame_budget.h"
#include "source_actor_frame_clock.h"
#include "native-actor-light.h"
#include "native-actor-light-boot.h"
namespace hp1native {
struct NativeActorFramePrefixCall {
    bool observed=false,flags_789c8_known=false;
    std::uint32_t source_pc=0,flags_789c8=0;
    std::uint64_t generation=0,sequence=0,process_id=0,actor_pass_ordinal=0;
};
struct NativeActorFramePrefixSnapshot {
    bool known=false,active=false;
    std::uint64_t generation=0,sequence=0,process_id=0,actor_pass_ordinal=0;
    std::uint32_t normal_start=0,clock_7ccd0=0,raw_7c7e4=0,category_7d3f4=0,raw_789b4=0;
    std::uint32_t restored_entries=0,next_source_pc=0;
    NativeActorLightTable actor_lights{}; // r607: 0x7C6F4 per-frame actor lights (ASL 0x152); carried across frames, see execute
    NativeActorLightBootSnapshot actor_light_boot{};
    std::uint32_t normal_cursor=0;
    std::uint64_t normal_actors_returned=0;
    bool captured_next_known=false;
    std::uint32_t captured_next_7b590=0,current_actor=0,current_record=0;
    bool special_cursor_known=false,current_special=false;
    std::uint32_t special_cursor=0;
    std::uint64_t special_actors_returned=0;
};
class NativeActorFramePrefixProfile {
    bool ready_=false;
    SourceActorFrameClockProfile clock_;
public:
    bool ready()const noexcept{return ready_;}
    const SourceActorFrameClockProfile& clock_profile()const noexcept{return clock_;}
    friend bool prepare_actor_frame_prefix(const std::filesystem::path&,NativeActorFramePrefixProfile&,std::string&);
};
struct NativeActorFramePrefixAccess {static auto& pools(OwnedActorPoolBootstrap& p){return p.state_;}};
inline bool prepare_actor_frame_prefix(const std::filesystem::path& gam,NativeActorFramePrefixProfile& out,std::string& error){
    FrontEndHeapProfile source;NativeActorFramePrefixProfile next;
    if(!prepare_front_end_heap(gam,source,error)||!prepare_source_actor_frame_clock(gam,next.clock_,error))return false;
    next.ready_=true;out=next;return true;
}
// Build initial34E64/42270 resource owner from THIS loaded immutable source.
// ActorArchive below is a temporary projection; only the resulting overlay is mutable.
inline bool initialize_actor_frame_resources(const NativeActorFramePrefixProfile& profile,const DpsxLoadPrefixSnapshot& scene,
    const TpsxLoadPrefixSnapshot& textures,const ActorPoolBootstrapSnapshot& pools,ModelTextureOverlay& out,std::string& error){
    error.clear();
    if(!profile.ready()||out.ready||!scene.known||!textures.known||!textures.image_decoded||!pools.known||!pools.generation||!pools.map_identity||
       scene.heap_generation!=pools.heap_generation||textures.heap_generation!=pools.heap_generation||
       pools.shared_words[3]!=std::array<std::uint32_t,2>{0x7b5b4,0}||scene.original_bytes.size()<2060||scene.models.size()!=scene.model_count){
        error="Frame resources require same current loaded scene and real empty boot journal";return false;
    }
    try{
        const auto& bytes=scene.original_bytes;
        const auto word=[&](std::size_t at){return std::uint32_t(bytes[at])|(std::uint32_t(bytes[at+1])<<8)|(std::uint32_t(bytes[at+2])<<16)|(std::uint32_t(bytes[at+3])<<24);};
        if(word(2056)!=scene.model_count){error="Frame resource model count differs from source";return false;}
        ActorArchive projection;
        for(unsigned i=0;i<textures.image.stored_descriptor_count;++i){
            if(i>=textures.image.descriptors.size()){error="Frame resource descriptor extent unavailable";return false;}
            ActorTexture texture;texture.raw=textures.image.descriptors[i];projection.textures.push_back(texture);
        }
        for(const auto& model:scene.models){
            if(model.header>bytes.size()||104u>bytes.size()-model.header||word(model.header+0x48)!=model.vertex_count||word(model.header+0x54)!=model.face_count||
               std::uint64_t(model.header)+104u+std::uint64_t(model.vertex_count)*16u!=model.faces||
               model.faces>bytes.size()||std::uint64_t(model.face_count)*20u>bytes.size()-model.faces){
                error="Frame resource model/face spans differ from source";return false;
            }
            ActorModel value;value.faces.reserve(model.face_count);
            for(unsigned face=0;face<model.face_count;++face){const auto at=std::size_t(model.faces)+20u*face+16u;
                ActorFace f;f.texture=std::uint16_t(bytes[at])|(std::uint16_t(bytes[at+1])<<8);value.faces.push_back(f);
            }
            projection.models.push_back(std::move(value));
        }
        if(!prepare_model_texture_overlay(projection,textures.image,pools.map_identity,pools.generation,out,error)){
            error+=" models="+std::to_string(projection.models.size())+" textures="+std::to_string(projection.textures.size())+
                " stored="+std::to_string(textures.image.stored_descriptor_count)+" descriptors="+std::to_string(textures.image.descriptors.size())+
                " rows="+std::to_string(textures.image.rows)+" page="+std::to_string(textures.image.page.size());
            return false;
        }
        return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
// Exact35CD0..35D48 includes actual34E64 restoration, then stops35D4C.
// Clock is external process state; flags are explicitly known caller input.
// No actor callees, list cursor advance or completed world-batch receipt invented.
inline bool execute_actor_frame_prefix(const NativeActorFramePrefixProfile& profile,const NativeActorFramePrefixCall& call,
    const OwnedProcessFrameBudget& process,OwnedActorPoolBootstrap& pools,ModelTextureOverlay& resources,SelectedProgressImage& progress,
    SourceActorFrameClock& clock,NativeActorFramePrefixSnapshot& frame,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& budget=process.snapshot();
    if(!profile.ready()||!call.observed||call.source_pc!=0x35cd0||!call.flags_789c8_known||!ps.known||!call.generation||call.generation!=ps.generation||
       !call.sequence||call.sequence<=ps.last_sequence||call.sequence<=progress.last_sequence||call.sequence<=frame.sequence||frame.active||
       !budget.initialized||!budget.step_open||!budget.loop_open||!call.process_id||call.process_id!=budget.process_id||
       !clock.initialized||clock.owner!=call.process_id||progress.generation!=ps.generation||
       ps.shared_words[10][0]!=0x78a34||ps.shared_words[2][0]!=0x7d3f8||ps.shared_words[3][0]!=0x7b5b4||
       ps.shared_words[3][1]!=resources.journal_count||resources.owner!=ps.map_identity||resources.lifetime!=ps.generation){
        error="Actor frame prefix requires current process/world/input/order/journal admission";return false;
    }
    try{
        ModelTextureOverlay restored;
        if(!plan_model_texture_restore(resources,ps.map_identity,ps.generation,restored,error))return false;
        auto nextClock=clock;
        if(!advance_source_actor_frame_clock(profile.clock_profile(),call.actor_pass_ordinal,nextClock,error))return false;
        auto nextPools=pools;auto nextProgress=progress;
        auto& next=NativeActorFramePrefixAccess::pools(nextPools);next.shared_words[3][1]=0;next.last_sequence=call.sequence;
        nextProgress.dirty_7ba68=0;nextProgress.dirty_known=true;nextProgress.last_sequence=call.sequence;
        NativeActorFramePrefixSnapshot result;result.known=result.active=true;result.generation=ps.generation;
        result.sequence=call.sequence;result.process_id=call.process_id;result.actor_pass_ordinal=call.actor_pass_ordinal;
        result.normal_start=ps.shared_words[10][1];result.normal_cursor=result.normal_start;result.clock_7ccd0=nextClock.value;
        result.raw_7c7e4=call.flags_789c8?0x58u:0x30u;result.category_7d3f4=ps.shared_words[2][1];result.raw_789b4=0;
        result.restored_entries=resources.journal_count;result.next_source_pc=0x35d4c;
        // r607: the previous frame's render ended with 0x1E0B4 (active/owner cleared); the mode bytes survive.
        result.actor_lights=frame.actor_lights;result.actor_light_boot=frame.actor_light_boot;clear_native_actor_lights(result.actor_lights);
        pools=std::move(nextPools);resources=std::move(restored);progress=nextProgress;clock=nextClock;frame=result;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
// Source35E48..35E58: authenticate the actual nullable special head. This
// consumes the phase even when empty, but does not complete35CD0's frame.
inline bool advance_empty_special_actor_pass(const NativeActorFramePrefixProfile& profile,
    const ActorPoolBootstrapSnapshot& pools,std::uint64_t sequence,
    NativeActorFramePrefixSnapshot& frame,std::string& error){
    if(!profile.ready()||!pools.known||!frame.known||!frame.active||frame.next_source_pc!=0x35e48||
       frame.normal_cursor||frame.captured_next_known||!frame.generation||frame.generation!=pools.generation||
       sequence<=frame.sequence||sequence<pools.last_sequence||pools.shared_words[12][0]!=0x78a3c||
       !pools.static_counters_known){error="Special phase needs current completed normal pass/head provenance";return false;}
    if(pools.shared_words[12][1]||pools.special_used){error="Nonempty special actor pass requires source callback/delete/ASL paths";return false;}
    auto next=frame;next.sequence=sequence;next.next_source_pc=0x35edc;
    frame=next;error.clear();return true;
}

}
