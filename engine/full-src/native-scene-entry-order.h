#pragma once
#include "native-primary-input.h"
#include "progress_rebind.h"
#include <fstream>

namespace hp1native {

class NativeSceneEntryOrderProfile {
    bool ready_=false;
    friend bool prepare_native_scene_entry_order(const std::filesystem::path&,NativeSceneEntryOrderProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
};

inline bool prepare_native_scene_entry_order(const std::filesystem::path& gam,
    NativeSceneEntryOrderProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);std::uint64_t hash=14695981039346656037ull;
    std::size_t size=0;char byte;
    while(file.get(byte)){hash=(hash^std::uint8_t(byte))*1099511628211ull;++size;}
    if(!file.eof()||size!=0x69800||hash!=0x01ac5fbd8197d1c9ull){error="Scene entry requires original Europe source";return false;}
    NativeSceneEntryOrderProfile next;next.ready_=true;out=next;error.clear();return true;
}

struct NativeSceneEntryOrderReceipt {
    bool tail_prepared=false,allocations_after_tail=false;
    // Only the private live caller may acknowledge its supported full branch.
    bool original_caller_complete=false;
    bool save_returned=false,input_returned=false,hud_returned=false,light_returned=false,fade_returned=false,control_reset=false;
    std::uint64_t process=0,scene=0;
    std::uint64_t save_sequence=0,input_sequence=0,hud_sequence=0,light_sequence=0,fade_sequence=0;
    std::uint64_t particle_sequence=0,arena_sequence=0;
};

// Entire34224. Observe the existing health word; never treat unknown as zero.
inline bool plan_native_scene_save_reset(const NativeSceneEntryOrderProfile& profile,
    const SelectedProgressImage& before,std::uint64_t sequence,SelectedProgressImage& out,std::string& error){
    if(!profile.ready()||!before.generation||sequence<=before.last_sequence){error="Scene save reset needs current source/image/order";return false;}
    std::uint32_t health=0;
    for(unsigned i=0;i<4;++i){if(!before.primary_known[0x560+i]){error="Scene reset health word unknown";return false;}health|=std::uint32_t(before.primary[0x560+i])<<(8*i);}
    auto next=before;
    for(unsigned i=0;i<4;++i){next.primary[0x568+i]=0;next.primary_known.set(0x568+i);}
    next.primary[0x10]=next.primary[0x11]=0;next.primary_known.set(0x10);next.primary_known.set(0x11);
    if(!health)for(unsigned i=0;i<4;++i){next.primary[0x560+i]=std::uint8_t(0x8000u>>(8*i));next.primary_known.set(0x560+i);}
    next.observed=false;next.last_sequence=sequence;out=next;error.clear();return true;
}

struct NativeSceneInputResetPlan {
    NativePrimaryInputState state;
    NativePrimaryInputSnapshot snapshot;
    struct Store {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
    std::array<Store,8> writes{};
};

// Entire12D74. In particular it DOES NOT clear port2 previous182C or the
// port2 pressed17E8 word. Host visit ordinal, axes and angle also survive.
inline bool plan_native_scene_input_reset(const NativeSceneEntryOrderProfile& profile,
    const NativePrimaryInputState& before,const NativePrimaryInputSnapshot& snapshot,
    NativeSceneInputResetPlan& out,std::string& error){
    if(!profile.ready()||!before.initialized||!before.owner||!before.lifetime){error="Scene input reset needs current initialized input owner";return false;}
    NativeSceneInputResetPlan next;next.state=before;next.snapshot=snapshot;
    next.state.previous=0;
    next.state.auxiliary_reset_words={0,0,0};next.state.auxiliary_reset_known=true;
    next.snapshot.held=next.snapshot.pressed=next.snapshot.released=0;
    if(next.snapshot.pad_known){next.snapshot.pad.held=0;next.snapshot.pad.direction=0;}
    constexpr std::array<unsigned,8> offsets{{0x1818,0x181c,0x1810,0x180c,0x1798,0x1834,0x1840,0x183c}};
    for(unsigned i=0;i<offsets.size();++i)next.writes[i]={0x12d74+4*i,0x775f8+offsets[i],0,4};
    out=next;error.clear();return true;
}

} // namespace hp1native
