#pragma once
#include "process_frame_budget.h"
#include "native-presentation-clock.h"
namespace hp1native {
class NativePcSession;
class NativeColdSceneContext;
// Read-only provenance of the budget entering a mode. It owns no process and
// cannot manufacture a53FEC event for the initial101B0 budget.
class NativeCarriedFrameBudget {
    friend class NativePcSession;
    friend class NativeColdSceneContext;
    bool known_=false,control_known_=false;
    std::uint64_t process_=0,entry_=0,sequence_=0;
    std::uint32_t source_pc_=0,budget_=0,previous_=0,control_=0;
    std::uint8_t backlog_=0;
public:
    NativeCarriedFrameBudget()=default;
};
struct NativeMainTailBudgetReceipt {
    bool known=false,waiting=false,returned=false,wait_called=false;
    std::uint64_t ordinal=0,process=0,entry=0,sequence=0,total_frames=0,total_waits=0;
    std::uint32_t wait_counter=0;
    NativePresentationClockSnapshot first_clock,final_clock;
    ProcessFrameBudgetSnapshot before,after;
    ProcessBudgetFrameCall production;
};
inline bool qualify_native_main_tail_budget(const std::filesystem::path& gam,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x53f58-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0x170;++n){const auto byte=file.get();if(byte<0){error="Main53F58 source truncated";return false;}hash=(hash^std::uint8_t(byte))*1099511628211ull;}
    if(hash!=17477061460164932198ull){error="Main53F58 source differs";return false;}
    error.clear();return true;
}
}
