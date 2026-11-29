#include "audio_address_arena.h"
namespace hp1native {
struct AudioAddressArenaAccess {
    static bool ready(const AudioAddressArenaProfile& p){return p.ready_;}
    static auto& state(OwnedAudioAddressArena& a){return a.state_;}
};
namespace {bool fail(std::string& error,const char* message){error=message;return false;}}
bool prepare_audio_address_arena(const std::filesystem::path& gam,AudioAddressArenaProfile& out,std::string& error){
    FrontEndHeapProfile source;
    if(!prepare_front_end_heap(gam,source,error)){return false;}
    AudioAddressArenaProfile next;next.ready_=true;out=next;return true;
}
bool initialize_audio_address_arena(const AudioAddressArenaProfile& p,const AudioAddressArenaInitializeCall& c,
    OwnedAudioAddressArena& arena,AudioAddressArenaResult& out,std::string& error){
    error.clear();const auto& old=arena.snapshot();
    if(!AudioAddressArenaAccess::ready(p)||!c.observed||c.source_address!=0x46B6C||
        c.descriptor_coordinate!=0x7879C||!c.generation||c.generation<=old.generation||
        !c.sequence||c.sequence<=old.last_sequence){return fail(error,"Audio address arena source/binding/order unavailable");}
    AudioAddressArenaSnapshot next;next.known=true;next.descriptor_coordinate=c.descriptor_coordinate;
    next.lower=c.lower;next.head=c.lower;next.upper=c.upper;next.head_limit=c.upper;
    next.generation=c.generation;next.last_sequence=c.sequence;
    AudioAddressArenaResult result;result.return_value_known=true;result.value=c.lower;result.wrote_head=true;
    AudioAddressArenaAccess::state(arena)=next;out=result;return true;
}
bool execute_audio_address_arena(const AudioAddressArenaProfile& p,const AudioAddressArenaCall& c,
    OwnedAudioAddressArena& arena,AudioAddressArenaResult& out,std::string& error){
    error.clear();const auto& old=arena.snapshot();
    if(!AudioAddressArenaAccess::ready(p)||!old.known||!c.observed||c.descriptor_coordinate!=old.descriptor_coordinate||
        c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence){
        return fail(error,"Audio address arena current source/binding/order unavailable");}
    auto next=old;AudioAddressArenaResult result;
    if(c.source_address==0x46B88){
        result.rounded_request=(c.argument+63u)&0xFFFFFFC0u;
        const auto candidate=old.head+result.rounded_request;
        result.return_value_known=true;
        if(candidate<=old.head_limit){result.value=old.head;next.head=candidate;result.wrote_head=true;}
    }else if(c.source_address==0x46BBC){
        result.return_value_known=true;
        if(c.argument<old.lower||old.head_limit<c.argument){result.value=1;}
        else if(c.argument<old.head){result.value=1;next.head=c.argument;result.wrote_head=true;}
    }else{return fail(error,"Audio address arena leaf not qualified");}
    next.last_sequence=c.sequence;AudioAddressArenaAccess::state(arena)=next;out=result;return true;
}
}
