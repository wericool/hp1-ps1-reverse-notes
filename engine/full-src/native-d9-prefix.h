#pragma once
#include "static_actor_prefix.h"
#include "actor_instances.h"
namespace hp1native {
struct NativeD9PrefixReceipt {
    bool known=false,matrix_produced=false,gte_invalidated=false,returned=false;
    std::uint32_t new_cursor_7b590=0;
    std::uint32_t slot=0,slot_index=0,parent=0,next_source_pc=0,requested_words=0;
    bool parent_last_child_written=false;
    bool parent_special=false; // r607 item 209: the parent is a 200-byte special actor (child joins the special list after it)
    WordArenaAllocation allocation;
    WordArenaBuffer storage;
    // r607: record flag +0x14 (descriptor placement) and what 34C34.. does to the frame cursor 0x7B590:
    // 1 = set to the child (placement 1), 2 = set only if it is 0 (placement 2), 0 = untouched (placement 0).
    std::uint16_t placement=1;std::uint8_t cursor_mode=1;
};
bool continue_native_d9_storage(const StaticActorPrefixProfile&,const CastleHubLevelRecords&,const ActorD9Descriptor&,
    const StaticActorPrefixSnapshot&,std::uint64_t,OwnedActorPoolBootstrap&,OwnedWordArena&,NativeD9PrefixReceipt&,std::string&);
bool finish_native_d9_constructor(const StaticActorPrefixProfile&,std::uint64_t,OwnedActorPoolBootstrap&,OwnedWordArena&,NativeD9PrefixReceipt&,std::string&);
// Actual346B0..34A3C normal D9 prefix; incomplete birth, no live list insertion.
bool execute_native_d9_prefix(const StaticActorPrefixProfile&,const CastleHubLevelRecords&,const ActorD9Descriptor&,
    const StaticActorPrefixSnapshot&,std::uint32_t,std::uint64_t,OwnedActorPoolBootstrap&,OwnedWordArena&,NativeD9PrefixReceipt&,std::string&);
}
