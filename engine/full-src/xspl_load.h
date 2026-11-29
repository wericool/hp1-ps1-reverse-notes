#pragma once
#include "selected_wad_stream.h"
namespace hp1native {
class XsplLoadProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct XsplLoadAccess;
    friend bool prepare_xspl_load(const std::filesystem::path&,XsplLoadProfile&,std::string&);
};
struct XsplRegion {std::uint32_t coordinate=0;std::vector<std::uint8_t> bytes,known;};
struct XsplWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=4;};
struct XsplHeapReceipt {std::uint32_t pc=0,argument=0,returned=0,before=0,after=0;};
struct XsplLoadCall {
    bool selector_observed=false;
    std::uint32_t selector_source=0,selector=0; //source LW1964C at physical7D320
    std::uint64_t generation=0,sequence=0,max_owned_bytes=0;
};
struct XsplLoadSnapshot {
    bool known=false,handler_returned=false,selector_read=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0,payload_offset=0;
    std::uint32_t declared_bytes=0,columns=0,rows=0,selector=0,first_allocation=0,second_allocation=0,string_blob=0,next_source_address=0;
    XsplRegion source,discarded,pointers;
    std::vector<XsplRegion> strings;
    std::vector<XsplWrite> writes;
    std::vector<XsplHeapReceipt> heap_calls;
};
class OwnedXsplLoad {
    XsplLoadSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend struct XsplLoadAccess;
public:const XsplLoadSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_xspl_load(const std::filesystem::path&,XsplLoadProfile&,std::string&);
// Actual17E54..17EB4 and195C8 with1956C/19598 scalar codeunit operations.
// Explicit observed selector input is not proof of its earlier MAIN producer.
// Private actual completed handler advances stream; current heap and file stay
// coupled. Bounds/budget/overlapping live source refusals are native policy.
bool execute_xspl_from_stream(const XsplLoadProfile&,const XsplLoadCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedXsplLoad&,std::string&);
}
