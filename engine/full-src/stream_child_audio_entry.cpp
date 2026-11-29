#include "stream_child_audio_entry.h"
#include "camera_program_site.h"
#include <cstring>
#include <stdexcept>
#include <utility>

namespace hp1native {
namespace {
bool fail(std::string& error,const char* message) {error=message;return false;}
bool same(const ActorScriptEntry& a,const ActorScriptEntry& b) {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
std::int32_t signed_bits(std::uint32_t bits) {std::int32_t value;std::memcpy(&value,&bits,4);return value;}
}
bool prepare_stream_child_audio_entry(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    StreamChildAudioEntryProfile& out,std::string& error) {
    StreamChildOrderProfile order;StreamChildAudioEntryProfile value;
    if(!prepare_stream_child_order(path,level,order,error)||!prepare_source_audio_query(path,value.query_,error))return false;
    CameraProgramSite camera;
    if(discover_stream_program_site(level,value.site_,error)!=StreamProgramStatus::Present
       ||discover_camera_program_site(level,camera,error)!=CameraProgramPresence::Present)return false;
    if(camera.identity!=CameraProgramIdentity::Camera)return fail(error,"Stream audio ordinary Camera consumer required");
    value.child_entry_=value.site_.entry;value.camera_entry_=camera.entry;
    value.ready_=true;out=value;error.clear();return true;
}
bool plan_stream_child_first_audio_entry(const StreamChildAudioEntryProfile& profile,std::uint64_t quantum,
    const ActorInstance& child,const ActorInstance& camera,const StreamChildStartupState& startup,
    const StreamChildOrderState& order,const CutsceneParentCompletionReturnStack& stack,
    const SourceAudioActorContext& audio,const SourceAudioQueryObservation& query_observation,
    const StreamChildAudioEntryObservation& observation,StreamChildAudioEntryPlan& out,std::string& error) {
    if(!profile.ready_||!startup.registered||!order.completed||order.yielded||order.source_word!=0x44c/4
       ||startup.actor_id!=child.actor_id||order.child_id!=child.actor_id||startup.owner!=order.owner
       ||order.last_quantum!=quantum||startup.registration_quantum!=quantum
       ||!observation.owner.owner||!observation.owner.generation||observation.owner.owner!=startup.owner
       ||observation.owner.generation<order.last_generation||!observation.update_admitted)
        return fail(error,"Genuine same-quantum fresh stream44C order/update owner required");
    if(child.actor_id<0||child.parent_actor_id!=15||!same(child.entry,profile.child_entry_)
       ||child.construction_pool!=ActorInstance::ConstructionPool::Normal||!child.normal_defaults_initialized
       ||child.locals.size()!=16||child.flags_9c!=0x100||child.wait||!child.stream_selector_fields_known
       ||child.trigger_count_raw!=3||child.triggers.size()!=3||!stack.source_observed||stack.depth)
        return fail(error,"Fresh stream child source/layout/flags/typed stack differ");
    const std::array<std::int32_t,5> params{{32,409600,4096,0,4096}};
    for(unsigned i=0;i<16;++i)if(child.locals[i]!=(i<5?params[i]:0))
        return fail(error,"Only actual fresh stream natural parameters/zero locals are recovered");
    const std::array<std::uint32_t,3> messages{{0xa29000,0x44e000,0x75000}},callbacks{{profile.site_.inbox[0][2],profile.site_.inbox[1][2],profile.site_.inbox[2][2]}};
    for(unsigned i=0;i<3;++i)if(child.triggers[i][0]!=8||child.triggers[i][1]!=messages[i]
        ||child.triggers[i][2]!=callbacks[i]||child.triggers[i][3]>(i==1?1u:0u))
        return fail(error,"Fresh stream registered inbox differs");
    if(!observation.camera_binding_observed||!observation.camera_pose_observed
       ||observation.bindings.camera_actor_id!=camera.actor_id||camera.actor_id<0||camera.actor_id==child.actor_id
       ||!same(camera.entry,profile.camera_entry_)||!(camera.flags_9c&0x08000000u))
        return fail(error,"Actual current bound camera full pose required for1AB");
    const auto& clock=observation.frame_clock;
    if(!clock.initialized||!clock.visited||clock.owner!=startup.owner||clock.last_quantum!=quantum
       ||audio.actor_id!=child.actor_id||audio.owner!=startup.owner||!audio.generation)
        return fail(error,"Actual current source actor frame counter/audio context required");
    try {
        StreamChildAudioEntryPlan plan;plan.child=child;plan.stack=stack;
        // 1C5 multiply409600 by RAW40, then original signed product>>12.
        plan.child.locals[1]=static_cast<std::int32_t>((std::int64_t(child.locals[1])*40)/4096);
        // 4B gives local2*122880>>12;4C uses Q8 signedDIV, then quotient<<4.
        // The original quantization yields128, not ideal Q12 division136.
        const auto denominator=static_cast<std::int32_t>((std::int64_t(child.locals[2])*122880)/4096);
        plan.child.locals[8]=signed_bits(std::uint32_t((4096*256)/denominator)<<4);
        plan.child.locals[11]=signed_bits(clock.value<<12);plan.child.locals[12]=0;
        plan.child.selector_field_160=0;
        plan.child.backup_pose={child.pose.angles_q12,child.pose.position};
        plan.child.pose=camera.pose;
        plan.stack.frames[0]=profile.site_.source(0x49c);plan.stack.depth=1;
        // 1C0 opcode2 skips E2 and its operand; actual local2&&local3 is false.
        plan.child.locals[6]=-4096;plan.child.locals[15]=0;
        if(!query_source_audio_raw32(profile.query_,audio,32,query_observation,plan.query,error))return false;
        if(plan.query.raw_index<0) {
            plan.source_byte=0x2c0;plan.acquire_required=true;plan.pending_raw_operand=32;
        } else {
            plan.child.locals[15]=4096;plan.child.flags_9c|=2;
            plan.source_byte=0x298;plan.original_yield_byte=0x2ec;plan.yielded=true;
        }
        out=std::move(plan);error.clear();return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}
bool finish_stream_child_audio_acquire(const StreamChildAudioEntryProfile& profile,std::uint64_t quantum,
    const ActorInstance& child,const CutsceneParentCompletionReturnStack& stack,
    const SourceAudioActorContext& context,const SourceAudioAcquireReceipt& receipt,
    std::uint32_t before_byte,StreamChildAudioEntryPlan& out,std::string& error) {
    if(!profile.ready_||before_byte!=0x2c0||child.actor_id!=123||child.parent_actor_id!=15
       ||!same(child.entry,profile.child_entry_)||child.flags_9c!=0x100||child.wait||child.locals.size()!=16
       ||child.locals[0]!=32||child.locals[1]!=4000||child.locals[2]!=4096||child.locals[3]
       ||child.locals[4]!=4096||child.locals[5]||child.locals[6]!=-4096||child.locals[7]
       ||child.locals[8]!=128||child.locals[9]||child.locals[10]||child.locals[12]
       ||child.locals[13]||child.locals[14]||child.locals[15]
       ||!stack.source_observed||stack.depth!=1||!profile.site_.owns_source(stack.frames[0],0x49c)
       ||context.actor_id!=child.actor_id||!context.owner||!context.generation||!receipt.qualified
       ||(receipt.raw_index!=-1&&receipt.raw_index!=0)) {
        error="Source first-yield requires actual fresh2C0 child/stack/acquire receipt";return false;
    }
    if(receipt.raw_index==0&&(!receipt.backend_submitted||!context.bc_known||!context.b8_known
       ||!receipt.backend.owner||!receipt.backend.value||!context.group.value||!context.group.generation
       ||!context.manager_known||context.manager_af!=2||!(context.mask_b8&1)
       ||receipt.group.owner!=context.owner||receipt.group.value!=context.group.value
       ||receipt.group.generation!=context.group.generation)) {
        error="Source first-yield successful raw0 lacks owned assignment";return false;
    }
    (void)quantum; // same-quantum admission is held by the episode caller
    StreamChildAudioEntryPlan result;result.child=child;result.stack=stack;
    result.child.locals[6]=receipt.raw_index;
    result.child.locals[15]=signed_bits(std::uint32_t(result.child.locals[15])+4096u);
    result.child.flags_9c|=2;result.source_byte=0x298;result.original_yield_byte=0x2ec;
    result.yielded=true;out=std::move(result);error.clear();return true;
}
}
