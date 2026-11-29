#include "scene_marker_helper.h"
#include "word_arena.h"
#include "native_audio_startup.h"
#include <type_traits>
#include <algorithm>
namespace hp1native {
struct SceneMarkerHelperAccess {
    static bool ready(const SceneMarkerHelperProfile& p){return p.ready_;}
    static const auto& colour(const SceneMarkerHelperProfile& p){return p.colour_;}
    static auto& state(OwnedSceneMarkerHelper& o){return o.state_;}
    static auto& record(OwnedSceneMarkerHelper& o){return o.record_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t raw_word(const std::vector<std::uint8_t>& b,std::size_t at){
    return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
}
std::uint32_t source_extent(std::uint32_t raw){
    const auto arithmetic_half=(raw>>1)|(raw&0x80000000u);
    return ((raw&1u)+2u)<<((arithmetic_half+8u)&31u);
}
}
bool prepare_scene_marker_helper(const std::filesystem::path& gam,SceneMarkerHelperProfile& out,std::string& error){
    WordArenaProfile source;if(!prepare_word_arena(gam,source,error)){return false;}
    SceneMarkerHelperProfile next;if(!prepare_native_graphics_colour(gam,next.colour_,error))return false;next.ready_=true;out=next;return true;
}
bool execute_scene_marker_helper(const SceneMarkerHelperProfile& p,const SceneMarkerHelperCall& c,
    const OwnedSceneDoorLoad& load,OwnedSceneMarkerHelper& helper,std::string& error){
    error.clear();const auto& door=load.snapshot();const auto& old=helper.snapshot();
    if(!SceneMarkerHelperAccess::ready(p)||!c.observed||c.source_address!=0x18A48||
        !door.known||!door.marker_known||!door.marker||door.next_source_address!=0x18A48||
        !c.generation||c.generation!=door.generation||c.generation<=old.generation||
        !c.sequence||c.sequence<=door.last_sequence||c.sequence<=old.last_sequence){
        return fail(error,"Scene marker helper owned current prefix/entry/marker/order unavailable");}
    if(door.marker<door.table_coordinate){return fail(error,"Scene marker helper raw record outside own table");}
    const auto offset=std::uint64_t(door.marker)-door.table_coordinate;
    if(offset%84||offset+84>door.records.size()){
        return fail(error,"Scene marker helper complete owned raw84 record unavailable");}
    const auto at=std::size_t(offset);const auto& b=door.records;
    const auto a=raw_word(b,at+52),x=raw_word(b,at+56),y=raw_word(b,at+60),z=raw_word(b,at+64),radius=raw_word(b,at+80);
    const auto half=std::uint32_t(b[at+48])|(std::uint32_t(b[at+49])<<8);
    const auto squared=(radius-0x1000u)>0x13000u?0x09000000u:std::uint32_t(std::uint64_t(radius)*radius);
    SceneMarkerHelperSnapshot next;next.known=next.pending=true;next.generation=c.generation;
    next.last_sequence=c.sequence;next.map_identity=door.map_identity;next.marker=door.marker;
    next.shared_words={{{0x7C78C,half},{0x7C784,a},{0x7D2F8,x},{0x7B60C,squared},
        {0x7D2DC,z},{0x7C7E0,a+source_extent(x)},{0x7B524,y},{0x7B600,y+source_extent(z)}}};
    next.next_source_address=0x42C68;next.callee_argument=door.marker+72;
    next.pending_caller_address=0x42C68;next.pending_delay_address=0x42C6C;next.pending_return_address=0x42C70;
    std::copy_n(b.begin()+at,84,SceneMarkerHelperAccess::record(helper).begin());
    SceneMarkerHelperAccess::state(helper)=next;return true;
}
bool continue_scene_marker_color(const SceneMarkerHelperProfile& p,const SceneMarkerHelperCall& c,
    OwnedSceneMarkerHelper& helper,std::string& error){
    error.clear();const auto& old=helper.snapshot();
    if(!SceneMarkerHelperAccess::ready(p)||!c.observed||c.source_address!=0x111CC||!old.known||!old.pending||
        old.next_source_address!=0x42C68||old.color_helper_completed||c.generation!=old.generation||
        !c.sequence||c.sequence<=old.last_sequence){return fail(error,"Scene color helper owned call/order unavailable");}
    const auto& record=SceneMarkerHelperAccess::record(helper);
    auto next=old;next.color_helper_completed=true;next.last_sequence=c.sequence;
    //111CC sets two flag bytes;11178 writes actual argument pointer and
    //copies only three byte channels into both destination triplets.
    NativeGraphicsColourInput input;input.argument=old.callee_argument;input.argument_known=true;
    input.source={record[72],record[73],record[74]};input.source_known.set();NativeGraphicsColourPlan colour;
    if(!plan_native_graphics_colour(SceneMarkerHelperAccess::colour(p),input,colour,error))return false;
    next.color_pointer=colour.pointer;
    unsigned colour_index=0;for(const auto& write:colour.writes)if(write.width==1){
        if(colour_index>=next.color_bytes.size())return fail(error,"Scene colour helper shared store overflow");
        next.color_bytes[colour_index++]={write.address,write.value};
    }
    if(colour_index!=next.color_bytes.size())return fail(error,"Scene colour helper unexpected shared store extent");
    //The exact color leaf has no marker/table writer. The original caller
    //reloads unchanged marker and LHU+4E before JAL4C850's delay shifts A1.
    const auto packed=std::uint32_t(record[78])|(std::uint32_t(record[79])<<8);
    next.audio_argument_a0=packed&15u;next.audio_argument_a1=(packed&0x7F00u)>>8;
    next.next_source_address=0x4C850;next.callee_argument=next.audio_argument_a0;
    //Pending target differs from caller PC; preserve exact JAL/delay/return.
    next.pending_caller_address=0x42C8C;next.pending_delay_address=0x42C90;next.pending_return_address=0x42C94;
    SceneMarkerHelperAccess::state(helper)=next;return true;
}
namespace {
bool current_marker_record(const OwnedSceneDoorLoad& load,const OwnedSceneMarkerHelper& helper,
    const std::array<std::uint8_t,84>& record){
    const auto& door=load.snapshot();const auto& old=helper.snapshot();
    if(!door.known||!door.marker_known||door.marker!=old.marker||door.map_identity!=old.map_identity||
       door.generation!=old.generation||door.next_source_address!=0x18A48||old.marker<door.table_coordinate)return false;
    const auto offset=std::uint64_t(old.marker)-door.table_coordinate;
    return offset%84==0&&offset+84<=door.records.size()&&
        std::equal(record.begin(),record.end(),door.records.begin()+std::size_t(offset));
}
}
bool continue_scene_marker_audio(const SceneMarkerHelperProfile& p,const SceneMarkerHelperCall& c,
    const SceneAudioControlProfile& audio_profile,NativeAudioStartupContext& audio,
    const OwnedSceneDoorLoad& load,OwnedSceneMarkerHelper& helper,std::string& error){
    error.clear();const auto& old=helper.snapshot();const auto& record=SceneMarkerHelperAccess::record(helper);
    if(!SceneMarkerHelperAccess::ready(p)||!c.observed||c.source_address!=0x4C850||!old.known||!old.pending||
       !old.color_helper_completed||old.audio_helper_completed||old.next_source_address!=0x4C850||
       old.pending_caller_address!=0x42C8C||old.pending_delay_address!=0x42C90||old.pending_return_address!=0x42C94||
       c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence||c.sequence<=load.snapshot().last_sequence||
       !current_marker_record(load,helper,record))return fail(error,"Scene audio pending owned marker/call/order unavailable");
    const auto packed=std::uint32_t(record[78])|(std::uint32_t(record[79])<<8);
    if(old.audio_argument_a0!=(packed&15u)||old.audio_argument_a1!=((packed&0x7F00u)>>8))
        return fail(error,"Scene audio current packed arguments differ");
    const auto& door=load.snapshot();const auto& engine=audio.snapshot().tail.engine;
    //The admitted shared-memory effects are descriptor+7C/+80. Refuse aliases
    //with the actual table, since such writes would invalidate its retained copy.
    const auto table=std::uint64_t(door.table_coordinate&0x1FFFFFFFu),end=table+door.records.size();
    const auto first=std::uint64_t(engine.coordinate&0x1FFFFFFFu)+0x7C,last=first+8;
    if(first<end&&table<last)return fail(error,"Scene audio descriptor effects alias current door table");
    auto next=old;NativeSceneAudioControlReceipt receipt;
    if(!audio.apply_loaded_scene_audio_control(audio_profile,old.audio_argument_a0,old.audio_argument_a1,receipt,error))return false;
    next.audio_helper_completed=true;next.audio_generation=receipt.generation;next.audio_sequence=receipt.sequence;
    next.audio_manager_coordinate=receipt.before.manager_coordinate;next.audio_return_value=receipt.effect.returned_value;
    next.last_sequence=c.sequence;next.next_source_address=0x42C94;next.callee_argument=0;
    next.pending_caller_address=next.pending_delay_address=next.pending_return_address=0;
    static_assert(std::is_nothrow_copy_assignable_v<SceneMarkerHelperSnapshot>);
    SceneMarkerHelperAccess::state(helper)=next;return true;
}
bool continue_scene_marker_resource_branch(const SceneMarkerHelperProfile& p,const SceneMarkerHelperCall& c,
    const OwnedSceneDoorLoad& load,OwnedSceneMarkerHelper& helper,std::string& error){
    error.clear();const auto& old=helper.snapshot();const auto& record=SceneMarkerHelperAccess::record(helper);
    if(!SceneMarkerHelperAccess::ready(p)||!c.observed||c.source_address!=0x42C94||!old.known||!old.pending||
       !old.audio_helper_completed||old.resource_branch_known||old.returned||old.next_source_address!=0x42C94||
       c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence||c.sequence<=load.snapshot().last_sequence||
       !current_marker_record(load,helper,record))return fail(error,"Scene resource current marker/audio return/order unavailable");
    const auto resource=std::uint32_t(record[36])|(std::uint32_t(record[37])<<8)|
        (std::uint32_t(record[38])<<16)|(std::uint32_t(record[39])<<24);
    auto next=old;next.resource_branch_known=true;next.resource_coordinate=resource;next.last_sequence=c.sequence;
    if(resource){
        next.next_source_address=0x46810;next.callee_argument=old.marker;
        next.pending_caller_address=0x42CB0;next.pending_delay_address=0x42CB4;next.pending_return_address=0x42CB8;
    }else{
        next.pending=false;next.returned=true;next.return_value=0;next.source_return_instruction=0x42CC0;
        next.next_source_address=0x18A50;next.callee_argument=0;
    }
    SceneMarkerHelperAccess::state(helper)=next;return true;
}

bool complete_scene_marker_resource_return(const SceneMarkerHelperProfile& p,const SceneMarkerHelperCall& c,
    OwnedSceneMarkerHelper& helper,std::string& error){
    error.clear();const auto& old=helper.snapshot();
    if(!SceneMarkerHelperAccess::ready(p)||!c.observed||c.source_address!=0x46810||!old.known||!old.pending||old.returned||
       !old.resource_branch_known||!old.resource_coordinate||old.next_source_address!=0x46810||old.pending_return_address!=0x42CB8||
       c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence)
        return fail(error,"Scene resource 46810 return requires the pending 42CB0 call/order");
    auto next=old;next.pending=false;next.returned=true;next.return_value=0;next.source_return_instruction=0x42CC0;
    next.next_source_address=0x18A50;next.callee_argument=0;next.pending_caller_address=next.pending_delay_address=next.pending_return_address=0;
    next.last_sequence=c.sequence;SceneMarkerHelperAccess::state(helper)=next;return true;
}

}
