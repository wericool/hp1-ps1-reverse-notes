#pragma once
#include <cstdint>
#include <filesystem>
#include <string>

namespace hp1native {
class FrontEndHeapProfile {
    bool ready_=false;
    friend struct FrontEndHeapAccess;
    friend bool prepare_front_end_heap(const std::filesystem::path&,FrontEndHeapProfile&,std::string&);
};
struct FrontEndHeapSnapshot {
    bool known=false;
    bool execution_stopped=false; //Native continuation gate after original BREAK.
    std::uint32_t lower=0,upper=0,frontier=0;
    std::uint64_t generation=0,last_sequence=0;
};
class OwnedFrontEndHeap {
    FrontEndHeapSnapshot state_;
    std::uint64_t identity_=0;
    friend struct FrontEndHeapAccess;
public:
    const FrontEndHeapSnapshot& snapshot() const noexcept{return state_;}
};
struct FrontEndHeapInitializeCall {
    bool observed=false,base_word_observed=false;
    std::uint32_t source_address=0,base_word=0; //10750, actual word6FD04
    std::uint64_t generation=0,sequence=0;
};
struct FrontEndHeapCall {
    bool observed=false;
    std::uint32_t source_address=0,argument=0,alignment=0;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t descriptor_address=0; //Direct leaves require actual78B04 binding.
};
struct FrontEndHeapResult {
    std::uint32_t value=0,advance=0;
    bool division_break=false;
};
bool prepare_front_end_heap(const std::filesystem::path&,FrontEndHeapProfile&,std::string&);
bool initialize_front_end_heap(const FrontEndHeapProfile&,const FrontEndHeapInitializeCall&,OwnedFrontEndHeap&,std::uint32_t& returned,std::string&);
// Exact scalar leaves10780/10794/107A0 and global wrappers107D4/10804/1082C/10854.
// No payload allocation, freeing, clearing or exclusive buffer ownership is implied.
// Raw wrapped coordinates are never dereferenced as host addresses. A successful
// call may return original setter rejection1 or the original division BREAK.
// BREAK has no return value; it blocks later normal calls until reinitialization.
bool execute_front_end_heap(const FrontEndHeapProfile&,const FrontEndHeapCall&,OwnedFrontEndHeap&,FrontEndHeapResult&,std::string&);
void invalidate_front_end_heap(OwnedFrontEndHeap&) noexcept;
// Native atomic-publication revision for a staged transaction. Allocation
// receipts keep their operation epochs; this does not execute a source leaf.
bool publish_front_end_heap_transaction(const FrontEndHeapProfile&,const OwnedFrontEndHeap&,
    std::uint64_t,OwnedFrontEndHeap&,std::string&);
}
