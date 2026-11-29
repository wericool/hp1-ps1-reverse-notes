#pragma once
#include "actor_pool_bootstrap.h"
#include "player_pose.h"
namespace hp1native {
class StaticActorPrefixProfile {
    WordArenaProfile arena_;
    PlayerPoseTables pose_tables_;
    std::vector<LevelActorRecord> records_;
    std::uint32_t waypoint_offset_=0,parameter_offset_=0,actor_offset_=0;
    std::uint64_t map_identity_=0;
    bool ready_=false;
    friend struct StaticActorPrefixAccess;
    friend bool prepare_static_actor_prefix(const std::filesystem::path&,const CastleHubLevelRecords&,StaticActorPrefixProfile&,std::string&);
};
struct StaticActorPrefixSnapshot {
    enum class Outcome { None,Skipped,PoolExhausted,StoragePending,MatrixPending,ListPending,Constructed };
    bool known=false,pending=false;
    std::uint64_t generation=0,map_identity=0,last_sequence=0;
    std::uint32_t next_record=0,record_index=0,slot=0,slot_index=0;
    std::uint32_t next_source_address=0,requested_words=0,discarded_parameter_words=0;
    bool special=false,scratch_child_written=false;
    // Unknown remains unknown when the native static caller discards its unused
    // temporary-parent+DC output. It never changes the published actor.
    bool scratch_child_output_known=false,native_scratch_output_discarded=false;
    std::uint32_t scratch_child=0;
    std::uint32_t scratch_parameter_cursor=0;
    bool scratch_parameter_cursor_known=false;
    bool rotation_padding_known=false;
    bool matrix_produced=false,matrix_rotation_known=false,matrix_padding_known=false;
    bool matrix_scale_values_known=false,matrix_unity_branch_known=false,matrix_unity_branch=false;
    bool matrix_gte_invalidated=false;
    bool list_completed=false,normal_tail_known=false,normal_tail_nonzero_known=false;
    std::uint32_t returned_slot=0,normal_tail_coordinate=0;
    //Qualified Constructed outcome only; skip/exhaust cursor values remain
    //unobserved. S1 raw record and S0=record+24 after actual36C9C..36CB4. Arithmetic
    //coordinates only; end-of-array pointer is never dereferenced.
    bool next_source_record_known=false;
    std::uint32_t next_source_record=0,next_source_record_fields=0;
    std::array<std::int16_t,9> matrix_unscaled_rotation{};
    std::array<std::uint32_t,3> matrix_scale_addresses{};
    std::array<std::uint16_t,3> matrix_scale_values{};
    Outcome outcome=Outcome::None;
    WordArenaAllocation allocation;
    WordArenaBuffer storage;
    // Receipt of a LIVE DYNAMIC (D9-born) parent assembled by the cold scene from its real birth binding: the original D9
    // constructor reads the parent only through pool/arena bytes; the parent's local-word count comes from its own D9 descriptor
    // instead of a static map record (level.actors[record_index]).
    bool dynamic_parent=false;
    std::uint32_t dynamic_locals=0;
};
class OwnedStaticActorPrefix {
    StaticActorPrefixSnapshot state_;
    std::uint64_t arena_identity_=0;
    std::uint32_t scene_coordinate_=0;
    std::vector<std::uint32_t> published_normal_,published_special_;
    friend struct StaticActorPrefixAccess;
public:
    const StaticActorPrefixSnapshot& snapshot() const noexcept{return state_;}
};
struct StaticActorPassBeginCall {
    bool observed=false;
    std::uint32_t source_address=0; //Actual36B5C entry after36E90 call.
    std::uint64_t generation=0,sequence=0;
};
struct StaticActorPrefixCall {
    bool observed=false,relocation_observed=false,scratch_flags_observed=false;
    // Opt-in only for36B5C temporary parent whose+DC output is never consumed.
    // Does not substitute a known value for the unwritten parent+A0 input.
    bool discard_temporary_parent_child_output=false;
    bool parameter_cursor_observed=false;
    std::uint32_t source_address=0,record_index=0; //36BAC own current record.
    std::uint32_t scene_coordinate=0,scratch_flags_a0=0;
    std::uint32_t parameter_cursor=0; //Actual temporary parent+4, no host dereference.
    std::uint64_t generation=0,sequence=0;
};
struct StaticActorStorageCall {
    bool observed=false,parameter_cursor_observed=false,rotation_padding_observed=false;
    std::uint32_t source_address=0; //Pending normal34A40/special34A60.
    std::uint32_t parameter_cursor=0,rotation_padding=0;
    std::uint64_t generation=0,sequence=0;
};
bool prepare_static_actor_prefix(const std::filesystem::path&,const CastleHubLevelRecords&,StaticActorPrefixProfile&,std::string&);
//36B5C preamble through counter reset, before first36BAC record. Empty maps
//stop at36CB8 BEFORE42B60. No constructor/scheduler/fullboot admission.
bool begin_static_actor_pass(const StaticActorPrefixProfile&,const StaticActorPassBeginCall&,
    OwnedActorPoolBootstrap&,OwnedStaticActorPrefix&,std::string&);
//Caller skip or actual346B0 prefix through34A3C: real free-head pop/counter,
//sparse defaults, one42A00 and private successful storage binding. Stops at
//normal34A40/special34A60. No stack/inbox pointers, params, poses/matrix/list.
//NULL storage is a named MODERN atomic refusal; original retains prior writes.
//Scratch parent effect is recorded separately, never a logical actor parent.
bool execute_static_actor_prefix(const StaticActorPrefixProfile&,const StaticActorPrefixCall&,
    OwnedActorPoolBootstrap&,OwnedWordArena&,OwnedStaticActorPrefix&,std::string&);
//Same consumed slot/live allocation: actual34A40..34BCC including3B624.
//Parameter source is the own relocated table and observed temporary-parent cursor.
//Unknown caller rotation-padding overwrites both pose images as unknown; map
//position-padding is copied exactly. Stops at34528 BEFORE matrix/list helpers.
//No40368/40418 ASL calls and no extra allocation. N>requestedW is modern refusal.
bool continue_static_actor_storage(const StaticActorPrefixProfile&,const StaticActorStorageCall&,
    OwnedActorPoolBootstrap&,OwnedWordArena&,OwnedStaticActorPrefix&,std::string&);
struct StaticActorMatrixCall {
    bool observed=false;
    std::uint32_t source_address=0; //Actual34528 helper after34BCC delay.
    std::uint64_t generation=0,sequence=0;
};
//Qualified helper effect in the same consumed slot, no allocation/list/caller
//advance. Unity rotation is exact. Unqualified scaled numeric output stays
//unknown; translation is exact and unscaled rotation is separately retained.
//Special reads require owned backing; missing backing is an atomic refusal.
bool continue_static_actor_matrix(const StaticActorPrefixProfile&,const StaticActorMatrixCall&,
    OwnedActorPoolBootstrap&,OwnedWordArena&,OwnedStaticActorPrefix&,std::string&);
struct StaticActorListCall {
    bool observed=false;
    std::uint32_t source_address=0; //Actual34BD0 after qualified34528 helper.
    std::uint64_t generation=0,sequence=0;
};
//Static type0/S5=0 normal tail append or special head prepend. Actual
//owned published slots/links, independent7B590 unknownness, returned slot,
//and36C9C..36CB4 raw record advance; stops BEFORE42B60/nextconstructor.
bool continue_static_actor_list(const StaticActorPrefixProfile&,const StaticActorListCall&,
    OwnedActorPoolBootstrap&,OwnedWordArena&,OwnedStaticActorPrefix&,std::string&);
void invalidate_static_actor_prefix(OwnedStaticActorPrefix&) noexcept;
}
