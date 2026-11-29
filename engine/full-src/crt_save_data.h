#pragma once
#include "selected_save_startup.h"
namespace hp1native {
class CrtSaveDataProfile {
    bool ready_=false;
    std::uint32_t begin_=0,end_=0;
    friend bool prepare_crt_save_data(const std::filesystem::path&,CrtSaveDataProfile&,std::string&);
    friend bool initialize_crt_save_data(const CrtSaveDataProfile&,const struct CrtSaveDataCall&,
        class OwnedCrtSaveData&,std::string&);
};
struct CrtSaveDataCall { std::uint64_t generation=0,sequence=0; };
struct CrtSaveDataSnapshot {
    bool known=false;
    SelectedProgressImage progress;
    SelectedSaveSlots slots;
    std::uint32_t raw_78adc=0;
    bool raw_78adc_known=false;
    std::uint32_t source_clear_begin=0,source_clear_end=0;
    std::uint32_t owned_bytes_cleared=0;
    std::uint64_t generation=0,last_sequence=0;
};
class OwnedCrtSaveData {
    CrtSaveDataSnapshot state_;
    friend bool initialize_crt_save_data(const CrtSaveDataProfile&,const CrtSaveDataCall&,
        OwnedCrtSaveData&,std::string&);
public:
    const CrtSaveDataSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_crt_save_data(const std::filesystem::path&,CrtSaveDataProfile&,std::string&);
// Native writes equivalent to the CRT clear for THESE owned save-data fields.
// Executes once per owner, not an assertion that another interpreter ran.
// No guest RAM, other CRT globals, BIOS effects or Main admission are claimed.
// All five buffer masks become known through the actual native writes; typed
// observed/selected-row knowledge remains false until a genuine later rebind.
bool initialize_crt_save_data(const CrtSaveDataProfile&,const CrtSaveDataCall&,
    OwnedCrtSaveData&,std::string&);
}
