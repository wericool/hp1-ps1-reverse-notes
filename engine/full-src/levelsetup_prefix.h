#pragma once
#include "recovered_gameplay.h"
#include <bitset>
#include <string>
namespace hp1native {
class LevelSetupPrefixProfile {
    bool ready_=false;
    std::vector<std::uint8_t> source_;
    std::uint32_t actor_=0,script_=0;
    friend struct LevelSetupPrefixAccess;
    friend bool prepare_levelsetup_prefix(const std::filesystem::path&,
        const CastleHubLevelRecords&,LevelSetupPrefixProfile&,std::string&);
};
struct SelectedProgressImage {
    std::array<std::uint8_t,0x580> primary{},backup{};
    std::bitset<0x580> primary_known,backup_known;
    std::uint16_t episode_row_bits=0;
    bool row_known=false,observed=false;
    std::uint64_t generation=0,last_sequence=0;
    // Canonical shared raw words, distinct from ASL globals/table values.
    std::uint32_t raw_789b8=0,dirty_7ba68=0;
    bool raw_known=false,dirty_known=false;
};
class OwnedSelectedProgressImage {
    SelectedProgressImage state_;
    friend struct LevelSetupPrefixAccess;
    friend void invalidate_selected_progress_image(OwnedSelectedProgressImage&) noexcept;
public:
    const SelectedProgressImage& snapshot() const noexcept { return state_; }
};
// Observation of the current owned save image; no fabricated fresh zero state.
// Unknown opaque bytes remain unknown. Known typed views must match canonical
// progression before capture and before each transaction.
bool observe_selected_progress_image(const SelectedProgressImage&,
    const hp1_native::gameplay::ProgressState&,OwnedSelectedProgressImage&,std::string&);
void invalidate_selected_progress_image(OwnedSelectedProgressImage&) noexcept;
struct LevelSetupPrefixCall {
    bool observed=false;
    std::int32_t actor_id=-1;
    std::uint64_t lifetime=0,sequence=0;
    std::uint32_t source_byte=0;
};
struct LevelSetupPrefixLedger {
    bool visited=false;
    std::int32_t actor_id=-1;
    std::uint64_t lifetime=0,last_sequence=0;
};
struct LevelSetupPrefixResult {
    bool metadata_present=false,progress_lane=false,counter_incremented=false;
    ActorScriptEntry metadata;
    std::uint32_t source_next=0,lazy_allocations=0;
    std::uint64_t sequence=0;
};
bool prepare_levelsetup_prefix(const std::filesystem::path&,
    const CastleHubLevelRecords&,LevelSetupPrefixProfile&,std::string&);
// Complete own680..6E8 effects, atomically across frame/actor/save/typed views/
// cursors/ledger/result. This finite executor is NOT a scheduler, main boot or
// preceding-actor pass receipt. Callers must compose the real queue separately.
bool execute_levelsetup_prefix(const LevelSetupPrefixProfile&,
    const CastleHubLevelRecords&,const LevelSetupPrefixCall&,ActorInstance&,
    hp1_native::gameplay::ActorState&,OwnedSelectedProgressImage&,
    hp1_native::gameplay::ProgressState&,hp1_native::gameplay::ProgressAllocation&,
    LevelSetupPrefixLedger&,LevelSetupPrefixResult&,std::string&);
} // namespace hp1native
