#pragma once
#include <cstdint>
#include <array>
#include "native_random.h"
#include <filesystem>
#include <string>
namespace hp1native {
struct ProcessFrameBudgetSnapshot {
    bool initialized=false,step_open=false;
    std::uint64_t process_id=0,last_sequence=0;
    std::uint32_t budget=0,previous_sample=0;
    // Main10114 saved presentation sample78B00 is distinct from53FEC's78AF0.
    // The front/common writers have not run at process construction: raw
    // defaults are not observations. These words retain this process lifetime.
    bool main_stamp_known=false,fresh_known=false,main_preparation_open=false;
    std::uint32_t main_stamp_78b00=0,fresh_7d36c=0;
    std::uint64_t main_stamp_sequence=0,fresh_sequence=0;
    // Qualified original data-image77B08, not part of the later CRT range.
    bool texture_effect_relocation_known=false;
    std::uint32_t texture_effect_relocation_77b08=0;
    std::uint64_t texture_effect_boot_sequence=0;
    std::uint32_t texture_effect_load_owner=0;
    std::uint64_t texture_effect_load_sequence=0,texture_effect_load_finish_sequence=0;
    std::uint64_t main_loop_entry_sequence=0;
    std::uint8_t backlog=0;
    bool loop_open=false; // Native control-flow receipt, not a new guest word.
    bool actor_tail_known=false,actor_tail_visited=false;
    std::uint32_t timer_78e0c=0,brightness_78df8=0,brightness_delta_78dfc=0;
    std::uint64_t actor_tail_ordinal=0;
    bool batch_index_known=false;
    std::uint32_t batch_index_7ba6c=0;
    // Explicit native platform seed policy, never observed retail BIOS state.
    // SAME process owner survives scene changes; actor transactions stage a copy.
    // CRT-cleared raw prefix7C878..7C89B, ending before the canonical audio request.
    // This is a qualified native address domain, not a retail nesting limit.
    std::array<std::uint32_t,9> actor_context_words{};
    std::uint32_t actor_context_restore_count_7cccc=0;
    NativeRandomState native_random;
    std::uint32_t native_random_seed=0;
    // Raw source7B584 belongs to the process, not an actor/scene. Unknown until
    // an admitted writer; no initial Main/menu value is fabricated here.
    bool word_7b584_known=false;std::uint32_t word_7b584=0;

};
class ProcessFrameBudgetProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
private:
    friend struct ProcessFrameBudgetAccess;
    friend bool prepare_process_frame_budget(const std::filesystem::path&,ProcessFrameBudgetProfile&,std::string&);
};
class OwnedProcessFrameBudget {
    ProcessFrameBudgetSnapshot state_;
    friend struct ProcessFrameBudgetAccess;
public:
    const ProcessFrameBudgetSnapshot& snapshot()const noexcept{return state_;}
};
struct ProcessBudgetCall {
    bool observed=false;
    std::uint32_t source_pc=0;
    std::uint64_t process_id=0,sequence=0;
};
struct ProcessBudgetFrameCall {
    ProcessBudgetCall order;
    bool sample_known=false,control_known=false;
    std::uint32_t current_sample=0,control_word_77610=0;
};
struct ProcessBudgetStepCall {
    ProcessBudgetCall order;
    bool mode_known=false,control_known=false;
    std::uint32_t control_word_77610=0;
    std::uint32_t mode=0;
};
struct ProcessMainStampCall {
    ProcessBudgetCall order;
    bool sample_known=false;
    std::uint32_t presentation_counter_78afc=0;
};
// Stage10114 and1013C in source order on a closed SAME process. The caller
// publishes the transaction only after the intervening projection returns.
bool stamp_process_main_presentation(const ProcessFrameBudgetProfile&,const ProcessMainStampCall&,OwnedProcessFrameBudget&,std::string&);
bool finish_process_main_preparation(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,std::uint64_t projection_sequence,OwnedProcessFrameBudget&,std::string&);
// Actual26084 retained-scene branch stores0 at26104; no old known value is
// required by that unconditional store. Its callers supply the real reuse proof.
bool clear_process_scene_reuse_fresh(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
bool finish_process_texture_effect_boot(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
struct SceneFinishSnapshot;
// Adopt the real loader's already-earned1934C store once for its new scene.
bool adopt_process_texture_effect_load(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,
    std::uint32_t scene_owner,const SceneFinishSnapshot&,OwnedProcessFrameBudget&,std::string&);
// Main101A8/B0/B4: budget=256 and78AF0=current78AFC, no backlog/clock reset.
bool begin_process_main_frame_loop(const ProcessFrameBudgetProfile&,const ProcessMainStampCall&,OwnedProcessFrameBudget&,std::string&);
enum class ProcessBudgetStepResult { Ready, NoStep, Refused };
bool prepare_process_frame_budget(const std::filesystem::path&,ProcessFrameBudgetProfile&,std::string&);
// The CRT5B2D0 clear actually covers78AE4/78AF0/BA94. This initializes ONLY
// those process-owned scalar fields AND78E0C/78DF8/78DFC, once; it does not emulate BIOS/IRQ or
// claim that53F24's platform callback registration/full Main has executed.
bool initialize_process_frame_budget(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
// Exact53FEC..54094 scalar path, with explicitly known clock/control inputs.
// Clock sampling and callback53EC0's OTHER effects belong to their real owners;
// no render frame, wall-clock value, or missing input is invented here.
bool produce_process_frame_budget(const ProcessFrameBudgetProfile&,const ProcessBudgetFrameCall&,OwnedProcessFrameBudget&,std::string&);
// Original2764C..2767C mode4 override and unsigned admission. NoStep is a
// genuine source path, not failure. World callees themselves are separate.
ProcessBudgetStepResult begin_process_budget_step(const ProcessFrameBudgetProfile&,const ProcessBudgetStepCall&,OwnedProcessFrameBudget&,std::string&);
// Repeated276D8 branch goes directly to the five-call batch; mode4 must NOT
// be reapplied on these inner iterations.
ProcessBudgetStepResult continue_process_budget_step(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
// Original135/4255C adds100hex to the SAME process budget, within an admitted
// world step. Native process ownership/order and step guard are explicit policy.
// Source3977C: caller supplies SRA12 operands; same process-owned78DF8/78DFC.
// r607 item 101: ASL 0xC3 (0x39740): n = pop >> 12 (logical); [0x78E0C] (the small-motor rumble timer) := n when it is below n (unsigned).
bool set_process_timer_c3(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,std::uint32_t value,OwnedProcessFrameBudget&,std::string&);
bool set_process_effect_words_c2(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,std::uint32_t word78df8,std::uint32_t word78dfc,OwnedProcessFrameBudget&,std::string&);
bool increment_process_script_budget(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
// Source276B8..276D8 after the actual world-call batch. budget may have changed
// during that batch, so subtraction wraps; do NOT recheck >=256 after callbacks.
bool finish_process_budget_step(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,bool world_batch_returned,OwnedProcessFrameBudget&,std::string&);
// Exact35EDC..35F8C on the SAME process owner; true35CD0 actor-pass return
// does not claim the remaining27694/2769C/276A4 batch calls returned.
bool finish_process_actor_tail(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,
    std::uint64_t actor_pass_ordinal,OwnedProcessFrameBudget&,std::string&);

// Native Windows policy: caller seeds exactly once at a closed process boundary.
// Neither helper changes source budget, clock or source operation sequence.
bool initialize_process_native_random(const ProcessFrameBudgetProfile&,std::uint64_t process_id,
    std::uint32_t seed,OwnedProcessFrameBudget&,std::string&);
bool next_process_native_random(std::uint64_t process_id,OwnedProcessFrameBudget&,std::uint32_t&) noexcept;

}

namespace hp1native {
// Actual40/167 address3C864 -> raw store3EC6C, process ownership retained.
bool store_process_asl_word167(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,
    std::uint32_t,OwnedProcessFrameBudget&,std::string&);
bool read_process_asl_word167(const ProcessFrameBudgetProfile&,std::uint64_t,
    const OwnedProcessFrameBudget&,std::int32_t&) noexcept;
// 25D18 (front-end enter 26864, store 0x25D50): [0x7B584] := 0 before the mode-6 background scene's first frame, at a closed
// process boundary. The other 25D18 words (7B588/7B58C/7C7DC/7C820/7C824, title images) have no native reader and stay unowned.
bool seed_front_end_word_7b584(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,OwnedProcessFrameBudget&,std::string&);
// Preserve this one actual process-global component across a native budget
// owner replacement. No source store, clock/budget/RNG inheritance is claimed.
bool inherit_process_word167(const ProcessFrameBudgetProfile&,const OwnedProcessFrameBudget&,OwnedProcessFrameBudget&,std::string&);
// r607 item 84: the title's writes of [0x7B584] at a closed process boundary before the background scene's frame: 12660's
// lightning (stores 0x1271C thunder 0x1000/0x2000/0x3000, 0x1280C flash 0x4000/0x5000), 24418 Cross (0x244D8, 0x6000) and the
// 25D18 reset (0x25D50, 0) of a later title enter.
bool store_front_end_word_7b584(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,std::uint32_t,OwnedProcessFrameBudget&,std::string&);
// r607: 78E0C / 78DF8 / 78DFC are the pad motor words (131CC: small motor = 78E0C != 0, big motor = low byte of 78DF8; the fields
// keep their historic names). The in-game pause writes them outside the actor tail: 2B520 clears them (source 0x2B5C8) and the
// pause's 2B698 frames leave their own values (source 0x2B698), at a closed boundary.
bool set_process_motor_words(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,std::uint32_t timer_78e0c,
    std::uint32_t level_78df8,std::uint32_t delta_78dfc,OwnedProcessFrameBudget&,std::string&);
}

namespace hp1native {
// C9/37C2C and CA/37B34. Depth78A18/camera78A28/player78A30 are supplied
// from their canonical current pool owner, never shadowed in the process state.
bool change_process_actor_context(const ProcessFrameBudgetProfile&,const ProcessBudgetCall&,
    bool restore,std::uint32_t& depth,std::uint32_t& camera,std::uint32_t& player,
    OwnedProcessFrameBudget&,std::string&);
}
