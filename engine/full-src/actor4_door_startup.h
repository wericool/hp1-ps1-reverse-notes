#pragma once
#include "actor_instances.h"
#include "recovered_gameplay.h"
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
// r70: the Door bank site, resolved FROM THE MAP'S OWN BYTES.
//
// The three constants that used to live in actor4_door_startup.cpp - the eight
// parameters, the 35-word bank prefix and T1L1M001's own 64-byte record - were
// T1L1M001's OWN data promoted into a rule ("source() requires actors[4]").
// MEASURED over the 21 shipped maps that carry the bank
// (analysis/native/actor4-all-r70/probe_pre.json, bank_word_diff.py): every bank
// is exactly 35 words, 31 of them identical in all 21, and exactly FOUR are the
// map's own operands - word 6, 9 and 12 (the three 0xB1 resource DPSX ids) and
// word 27 (the 0xB1 child-entry DPSX id).  All 117 entering records enter at byte
// 8 with 11 locals; bank index and carrier index differ per map; the carriers'
// own eight parameters differ per map.
struct Actor4DoorBankSite {
    std::uint32_t bank_script = 0;
    std::uint32_t bank_payload = 0;
    std::uint32_t carrier_actor = 0;
    std::uint32_t carrier_count = 0;
    std::array<std::int32_t, 8> carrier_parameters{};
    std::array<std::uint32_t, 3> resource_dpsx{};
    std::uint32_t child_entry_dpsx = 0;
    std::uint32_t child_script = 0, child_word = 0;
};
enum class Actor4DoorBankStatus {
    Present, BankAbsent, BankAmbiguous, BankShapeDiffers,
    CarrierAbsent, CarrierShapeDiffers, ChildEntryUnresolved
};
// Named reason for every non-Present status; the bank is found by its OWN debug
// name (exact ASCII "Door", which is NOT the same as word0=='Door': the corpus
// also carries Doorway / DoorDestination / DoorwayForChess / DungeonDoor ...).
Actor4DoorBankStatus resolve_actor4_door_bank(const CastleHubLevelRecords&,
    Actor4DoorBankSite&, std::string& reason);
struct Actor4DoorStartupProfile { bool ready = false; Actor4DoorBankSite site{}; };
enum class Actor4DoorStartupStatus { SpawnRequested, AwaitingCommit, Stopped, InvalidProfile, InvalidSource, InvalidActor, InvalidContext, InvalidCommit, AlreadyStopped };
struct Actor4DoorStartupContext {
    bool update_admitted=false;
    std::uint64_t dispatch_quantum=0, request_identity=0;
};
struct Actor4DoorSpawnRequest {
    std::uint64_t request_identity=0, dispatch_quantum=0;
    ActorD9Descriptor descriptor;
    std::array<std::int32_t,12> parameters{};
    std::array<ActorResourceReference,3> resources{};
    ActorParentSnapshot parent;
    std::uint32_t source_byte=0x70, next_source_byte=0x88;
};
struct Actor4DoorStartupState {
    enum class Phase { Fresh, AwaitingCommit, Stopped };
    Phase phase=Phase::Fresh;
    Actor4DoorSpawnRequest pending;
};
bool prepare_actor4_door_startup(const std::filesystem::path&,const CastleHubLevelRecords&,
    Actor4DoorStartupProfile&,std::string& error);
// Finite original run of the map's Door bank words 2..0x22 only, for the carrier
// record THIS map's own bytes identify (the first in record order - the record the
// port already drove in T1L1M001, so that map is unchanged).  The original drives
// EVERY carrier (0x36B5C constructs one actor per record; 0x35E48 walks the whole
// actor list calling 0x36EC4 per actor, which reads that actor's own instruction
// pointer), so the multiplicity is NAMED and COUNTED in site.carrier_count rather
// than refused - but this module reconstructs ONE instance; the rest are the
// port's generic scheduler's business.  That is PORT POLICY, not original
// selection, and no original field selects a carrier.
// Requires actual owner update admission.  Applies CF metadata and locals8..10,
// advances to88, emits one typed request.
// Parent is NOT stopped until actual successful allocation/list commit is acknowledged.
// AwaitingCommit produces no second request. Refusal leaves outputs unchanged.
Actor4DoorStartupStatus begin_actor4_door_startup(const Actor4DoorStartupProfile&,
    const CastleHubLevelRecords&,const ActorInstance&,hp1_native::gameplay::ActorState&,
    const Actor4DoorStartupContext&,Actor4DoorStartupState&,Actor4DoorSpawnRequest&,std::string&);
// Caller supplies actual committed parent and child from its owned registry.
// No request alone proves allocation/link success. Only the matching first commit
// applies B3 at88 (9C|6, next8C) and stops parent; this is not a wait/yield.
Actor4DoorStartupStatus acknowledge_actor4_door_spawn(const Actor4DoorStartupProfile&,
    const CastleHubLevelRecords&,std::uint64_t request_identity,bool allocation_and_links_committed,
    ActorInstance& parent,const ActorInstance& child,hp1_native::gameplay::ActorState&,
    Actor4DoorStartupState&,std::string&);
// Child = the map's own bank word 27 target (T1L1M001: script49+1590, dpsx90390);
// collision/floor, animation and original scheduling unsupported.
}
