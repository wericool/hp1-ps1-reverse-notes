#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace hp1native {
inline bool qualify_native_title_world_tail(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x27388-0xf800);std::uint64_t h=14695981039346656037ull;
    for(unsigned n=0;n<0x2c4;++n){const int c=f.get();if(c<0){error="Title world tail truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
    if(h!=10699040643601468650ull){error="Title world tail control differs";return false;}error.clear();return true;
}
struct NativeTitleTailControlStore {std::uint32_t pc=0,address=0,value=0;};
// Mode2 skips gameplay-only controls. Apply each gate at its own source point:
// overlay BEFORE53568,script counter AFTER53568/conditional155F8.
inline bool native_title_tail_control_gate(std::uint32_t pc,std::uint32_t gate,std::uint32_t& control,
    std::vector<NativeTitleTailControlStore>& stores){
    if(pc!=0x275ec&&pc!=0x2762c)return false;
    if(gate){stores.push_back({pc,0x77610,0});control=0;}return true;
}
struct NativeTitleWorldTailReceipt {
    bool begun=false,windows_returned=false,book_returned=false,gates_returned=false;
    bool step_begun=false,no_actor_pending=false,actors_admitted=false,world_returned=false;
    std::uint64_t process=0,ordinal=0,generation=0,sequence=0;
    std::uint32_t scene=0,overlay=0,script_counter=0,control_before=0,control_after=0;
    std::uint32_t next_pc=0x27388,flags_77620=0;
    std::vector<NativeTitleTailControlStore> stores;
};
}
