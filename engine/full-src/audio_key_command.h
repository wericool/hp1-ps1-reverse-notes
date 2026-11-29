#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace hp1native {
class AudioKeyCommandProfile {
 bool ready_=false;
 friend bool prepare_audio_key_command(const std::filesystem::path&,AudioKeyCommandProfile&,std::string&);
 friend struct AudioKeyCommandAccess;
};
struct AudioKeyCommandControls {
 std::uint32_t route=0,key_cache=0,pending_flags=0,pending_key_mask=0,sdk_base=0;
 bool route_known=false,key_cache_known=false,pending_flags_known=false,pending_key_mask_known=false,sdk_base_known=false;
 std::array<std::uint16_t,4> buffered{};
 std::array<bool,4> buffered_known{};
};
struct AudioKeyCommandWrite {
 std::uint32_t pc=0,coordinate=0,value=0;
 unsigned width=0;
 bool native_control=false; // SDK register offset; never a guest MMIO executor.
};
struct AudioKeyCommandPlan {
 bool returned=false,buffered_route=false;
 std::uint32_t mode=0,mask=0,return_value=0;
 AudioKeyCommandControls controls;
 std::vector<AudioKeyCommandWrite> writes;
};
bool prepare_audio_key_command(const std::filesystem::path&,AudioKeyCommandProfile&,std::string&);
// Complete608A8 lowering with exact raw return/ordered software and control writes.
// Produces a plan only: native voice action/SDK cache commit/sourceframe separate.
// Unknown required inputs refuse atomically; invalid modes return1 without reads.
bool plan_audio_key_command(const AudioKeyCommandProfile&,unsigned,std::uint32_t,
 const AudioKeyCommandControls&,AudioKeyCommandPlan&,std::string&);
}
