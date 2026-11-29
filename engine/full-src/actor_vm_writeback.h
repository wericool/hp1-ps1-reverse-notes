#pragma once
#include "actor_vm_snapshot.h"
namespace hp1native {
struct NativeActorVmWritebackCall {
    std::uint64_t sequence=0;
    void* reference_user=nullptr;
    bool (*template_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*word_arena_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*global_word_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*local_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    void* restore_user=nullptr;
    bool (*rotation_restore)(void*,std::uint32_t,std::uint64_t,unsigned,std::uint8_t,std::uint8_t)=nullptr;
    bool (*actor_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*actor_field_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*waypoint_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*scene_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    std::uint32_t stack_written=0; // Original20-cell storage; explicit tick receipt.
    bool (*waypoint_word_reference)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr; //appended ABI

};
// Native application of an already-executed VM state delta. All mapped before
// values must match this live slot/allocation. Not original scheduler admission.
bool commit_native_actor_vm(const WordArenaProfile&,const CastleHubLevelRecords&,
    std::uint32_t,const StaticActorPrefixSnapshot&,const NativeActorVmSnapshot&,
    const hp1_native::gameplay::ActorState&,const NativeActorVmWritebackCall&,
    OwnedActorPoolBootstrap&,OwnedWordArena&,NativeActorVmSnapshot&,std::string&);
}
