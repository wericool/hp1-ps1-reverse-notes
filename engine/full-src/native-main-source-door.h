#pragma once
#include "native-pc-session.h"
namespace hp1native {
// Diagnostic lookup only: dynamic record numbers can change with saved progress.
// Script42 local4 is the original door identity, not an allocation index.
inline bool native_main_source_door(const NativeColdSceneContext& w,const std::filesystem::path& gam,unsigned identity,std::optional<std::size_t>& cached,NativeActorVmSnapshot& out,std::string& error){
    NativeActorUpdateOrder order;if(!w.snapshot_actor_update_order(order,error)){return false;}
    const auto matches=[&](std::size_t record,NativeActorVmSnapshot& actor){return w.snapshot_actor_vm(gam,record,actor,error)&&actor.entry.script_index==42&&actor.state.local_count>20&&actor.state.locals[4]==std::int32_t(identity*4096);};
    if(cached&&std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.record_index==*cached;})&&matches(*cached,out)){return true;}
    cached.reset();
    for(const auto& member:order.normal){NativeActorVmSnapshot actor;if(matches(member.record_index,actor)){if(cached){error="original door identity ambiguous";return false;}cached=member.record_index;out=std::move(actor);}}
    if(!cached){error="original door identity absent";return false;}
    return true;
}
}
