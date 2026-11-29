#pragma once
#include "front_end_heap.h"
namespace hp1native {
class FrontEndMode1Profile {
    bool ready_=false;
    friend bool prepare_front_end_mode1(const std::filesystem::path&,FrontEndMode1Profile&,std::string&);
    friend struct FrontEndMode1Access;
};
struct FrontEndMode1Snapshot {
    bool known=false;
    std::uint64_t generation=0,last_sequence=0;
    std::uint32_t mode=0,selector=0,mode_counter=0,returned_value=0,next_source_address=0;
    std::uint8_t entry_state=0;
};
class OwnedFrontEndMode1 {
    FrontEndMode1Snapshot state_;
    friend struct FrontEndMode1Access;
public:
    const FrontEndMode1Snapshot& snapshot() const noexcept{return state_;}
};
struct FrontEndMode1Call {
    bool observed=false,dispatch_mode_observed=false;
    std::uint32_t dispatch_address=0,callback_address=0,dispatch_mode=0;
    std::uint64_t generation=0,sequence=0;
};
bool prepare_front_end_mode1(const std::filesystem::path&,FrontEndMode1Profile&,std::string&);
//Actual243E8..24414 bounded callback selected by101F8/index1. Writes only
//four original shared fields into this private owner and returns1 to10200.
//Observed dispatch is an explicit external boundary, not native MAIN/menu
//execution or a current loader/save/selected-load admission.
bool execute_front_end_mode1(const FrontEndMode1Profile&,const FrontEndMode1Call&,OwnedFrontEndMode1&,std::string&);
}
