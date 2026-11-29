#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
namespace hp1native {
struct ActorUpdateGateProfile { bool ready=false; };
enum class ActorUpdateAdmission { InvalidProfile, MissingParentFlags, MissingCategoryMask, MissingCategory, DeleteActor, SkipActor, UpdateActor };
struct ActorUpdateObservation {
 bool special=false;
 std::uint32_t flags_9c=0,flags_a0=0;
 bool parent_flags_known=false;
 std::uint32_t parent_flags_a0=0;
 bool category_mask_known=false,category_known=false;
 std::uint32_t category_mask=0,category=0;
};
struct ActorUpdateDecision {
 ActorUpdateAdmission admission=ActorUpdateAdmission::InvalidProfile;
 std::uint32_t flags_a0=0;
 bool tick_animation=false,dispatch_messages=false,dispatch_script=false,clear_normal_transients=false;
};
bool prepare_actor_update_gate(const std::filesystem::path&,ActorUpdateGateProfile&,std::string&);
bool initialize_actor_update_category_mask(const ActorUpdateGateProfile&,std::uint32_t&) noexcept;
// Original35D5C..35ED8 admission only. Deletion/dispatch/list mutation are
// caller actions, never performed or guessed here. Full scheduler is separate.
ActorUpdateDecision evaluate_actor_update_gate(const ActorUpdateGateProfile&,const ActorUpdateObservation&) noexcept;
}
