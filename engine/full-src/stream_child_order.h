#pragma once
#include "stream_child_startup.h"
#include "actor_registry.h"
namespace hp1native {
struct StreamChildOrderObservation {
 bool normal_pool_complete=false,camera_binding_observed=false,update_admitted=false;
 // Written owner identifies this actual registry, not a cached inferred pool.
 CutsceneParentOwnerToken written_owner;
 CameraServiceBindings bindings;
};
struct StreamChildOrderState {
 bool initialized=false,yielded=false,completed=false;
 std::int32_t child_id=-1;std::uint64_t owner=0,last_generation=0,last_quantum=0;
 std::uint32_t source_word=0;
 std::uint64_t camera_order_link_digest=0;
};
struct StreamChildOrderResult {
 std::uint32_t source_byte=0,normal_count=0;
 std::int32_t head_actor_id=-1,tail_actor_id=-1,camera_actor_id=-1;
 bool leaf_executed=false,links_changed=false,yielded=false;
};
enum class StreamChildOrderStatus {
 CameraOrdered,TailOrdered,CameraMissingYield,AwaitingNextQuantum,AlreadyCompleted,
 InvalidProfile,InvalidStartup,InvalidState,InvalidQuantum,StaleObservation,
 IncompletePool,InvalidOrder,MissingChild,UnknownCamera,MissingCamera,
 UnsupportedSelfTarget,UnsupportedNullSuccessor,DispatchBlocked,
 PendingCallbackRequired,AllocationFailure
};
class StreamChildOrderProfile {
 bool ready_=false;std::uint32_t max_actors_=0;
 ActorScriptEntry child_entry_,camera_entry_,camera_c6_site_;
 std::uint32_t child_metadata_=0;
 std::array<std::array<std::uint32_t,4>,3> child_inbox_{};
 friend bool prepare_stream_child_order(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildOrderProfile&,std::string&);
 friend StreamChildOrderStatus advance_stream_child_order(const StreamChildOrderProfile&,const StreamChildStartupState&,const CutsceneParentDispatchObservation&,const StreamChildOrderObservation&,NativeActorRegistry&,StreamChildOrderState&,StreamChildOrderResult&,std::string&);
};
bool prepare_stream_child_order(const std::filesystem::path&,const CastleHubLevelRecords&,StreamChildOrderProfile&,std::string& error);
// Starts at444 after actual CF/three0C registration. Applies171 then1E7 in two
// calls, same quantum on success. Explicit observed null binding yields/retries
//444 and bars same-quantum revisit. Missing/stale nonnull binding is a refusal.
// Original171 blind null-successor store is unsupported, not a native no-op.
// Requires complete normal doubly-linked list with actual current written owner.
// Only links/head and retry flags2 mutate. Counts/IDs/vector order, storage,
// special list, DC/parent identities and preloaded new_actor_cursor are preserved.
// Successful leaf calls preserve flags2: original interpreter-entry clearing is
// caller-owned. No audio/121/99/first stream yield or scheduler is performed.
// Structural/ownership refusals preserve registry/state/result atomically.
StreamChildOrderStatus advance_stream_child_order(const StreamChildOrderProfile&,const StreamChildStartupState&,const CutsceneParentDispatchObservation&,const StreamChildOrderObservation&,NativeActorRegistry&,StreamChildOrderState&,StreamChildOrderResult&,std::string& error);
} // namespace hp1native
