#pragma once
#include "front_end_heap.h"
#include <vector>
namespace hp1native {
// Draft for canonical actor-pool integration. No independent mutable world.
class ActorFrameCallbackProfile {
    bool ready_=false;
public:
    bool ready() const noexcept { return ready_; }
    friend bool prepare_actor_frame_callbacks(const std::filesystem::path&,ActorFrameCallbackProfile&,std::string&);
};
inline bool prepare_actor_frame_callbacks(const std::filesystem::path& path,ActorFrameCallbackProfile& out,std::string& error) {
    FrontEndHeapProfile source;
    if(!prepare_front_end_heap(path,source,error)) return false;
    ActorFrameCallbackProfile next;next.ready_=true;out=next;return true;
}
enum class ActorCallbackResult { Applied, InvalidProfile, MissingBytes, AnimationRequired, TriggersRequired };
inline bool callback_bytes_known(const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>& known,std::size_t at,std::size_t count) {
    if(at>bytes.size()||count>bytes.size()-at||known.size()!=bytes.size()) return false;
    for(std::size_t i=at;i<at+count;++i) if(!known[i]) return false;
    return true;
}
inline std::uint32_t callback_read(const std::vector<std::uint8_t>& bytes,std::size_t at,std::size_t count) {
    std::uint32_t value=0;
    for(std::size_t i=0;i<count;++i) value|=std::uint32_t(bytes[at+i])<<(8*i);
    return value;
}
// Full3534C return only when all three source9C animation gates are inactive.
// Required-resource paths refuse atomically, including the source's early114 store.
inline ActorCallbackResult apply_inactive_actor_animation(const ActorFrameCallbackProfile& profile,
    std::vector<std::uint8_t>& bytes,std::vector<std::uint8_t>& known,std::size_t actor) {
    if(!profile.ready()) return ActorCallbackResult::InvalidProfile;
    if(actor>bytes.size()||bytes.size()-actor<0x116||!callback_bytes_known(bytes,known,actor+0x9c,4)) return ActorCallbackResult::MissingBytes;
    if(callback_read(bytes,actor+0x9c,4)&0x14008u) return ActorCallbackResult::AnimationRequired;
    bytes[actor+0x114]=bytes[actor+0x115]=0;
    known[actor+0x114]=known[actor+0x115]=1;
    return ActorCallbackResult::Applied;
}
// Full358BC short paths: AE==0 OR9C40 ORwaitAC!=0. All clear9C04000000.
// The nonempty active trigger path is never treated as a successful empty callback.
inline ActorCallbackResult apply_gated_actor_messages(const ActorFrameCallbackProfile& profile,
    std::vector<std::uint8_t>& bytes,std::vector<std::uint8_t>& known,std::size_t actor) {
    if(!profile.ready()) return ActorCallbackResult::InvalidProfile;
    if(actor>bytes.size()||bytes.size()-actor<0xaf||!callback_bytes_known(bytes,known,actor+0xae,1)||
       !callback_bytes_known(bytes,known,actor+0x9c,4)) return ActorCallbackResult::MissingBytes;
    const auto flags=callback_read(bytes,actor+0x9c,4);
    if(bytes[actor+0xae]!=0&&!(flags&0x40u)) {
        if(!callback_bytes_known(bytes,known,actor+0xac,2)) return ActorCallbackResult::MissingBytes;
        if(callback_read(bytes,actor+0xac,2)==0) return ActorCallbackResult::TriggersRequired;
    }
    const auto next=flags&0xfbffffffu;
    for(unsigned i=0;i<4;++i) bytes[actor+0x9c+i]=std::uint8_t(next>>(8*i));
    return ActorCallbackResult::Applied;
}
// Source35934 bypasses type0. Source35A2C bypasses type8 only when +C is
// known zero. Read-only admission: full-array35C9C preserves actor9C04000000.
inline ActorCallbackResult observe_dormant_actor_trigger(const ActorFrameCallbackProfile& profile,
    std::uint32_t type,bool type_known,std::uint32_t count,bool count_known) {
    if(!profile.ready()) return ActorCallbackResult::InvalidProfile;
    if(!type_known) return ActorCallbackResult::MissingBytes;
    if(type==0) return ActorCallbackResult::Applied;
    if(type!=8) return ActorCallbackResult::TriggersRequired;
    if(!count_known) return ActorCallbackResult::MissingBytes;
    return count==0?ActorCallbackResult::Applied:ActorCallbackResult::TriggersRequired;
}

}
