#pragma once
#include "front_end_heap.h"
#include "game_strings.h"
#include <array>
namespace hp1native {
class LanguageStringHeapProfile {
    FrontEndHeapProfile heap_;
    std::array<std::string,3> names_;
    bool ready_=false;
    friend struct LanguageStringHeapAccess;
    friend bool prepare_language_string_heap(const std::filesystem::path&,LanguageStringHeapProfile&,std::string&);
};
struct LanguageStringWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
struct LanguageStringHeapSnapshot {
    bool known=false;
    bool load_gate_known=false;
    std::uint8_t load_gate=0; // Actual7BA48, produced by194B0 on a cold load.
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t table_base=0,raw_byte_sum=0,heap_frontier=0,selector=0;
    std::string file_name;
    hp1_native::text::GameStrings strings;
    std::array<std::uint32_t,204> pointers{};
    std::vector<std::uint8_t> bytes,byte_known;
    std::vector<LanguageStringWrite> writes;
};
class OwnedLanguageStringHeap {
    LanguageStringHeapSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    friend struct LanguageStringHeapAccess;
public:
    friend struct TpsxLoadPrefixAccess;
    const LanguageStringHeapSnapshot& snapshot()const noexcept{return state_;}
};
struct LanguageStringColdCall {
    bool mode_known=false,selector_known=false,load_gate_known=false;
    std::uint32_t mode=0,selector=0;
    std::uint8_t load_gate=0;
    std::uint64_t generation=0,heap_generation=0,sequence=0,max_owned_bytes=0;
};
bool prepare_language_string_heap(const std::filesystem::path&,LanguageStringHeapProfile&,std::string&);
// Actual194AC cold branch: 816-byte pointer table then204 allocations of
// 2*payload BYTE length, with only payload bytes read/known. Reuses the existing
// localized string parser; no duplicate format/Unicode decoder. Host-file adapter
// replaces original archive services only. Mode11 forces English/cold branch;
// otherwise actual caller gate2 and language selector are required.
// No retained/no-load branch, global MAIN admission or save-label copy claimed.
bool execute_language_strings_cold(const LanguageStringHeapProfile&,const LanguageStringColdCall&,
    const std::filesystem::path& archive_root,OwnedFrontEndHeap&,OwnedLanguageStringHeap&,std::string&);
//19418 non-cold branches on an already owned language image. Gate1 reserves
// raw7BA3C with one107D4; other gates perform no allocation. No file reads,
// pointer-table stores, payload initialization or language selection changes.
// Mode11 must use the cold branch. Same heap identity/backing is mandatory;
// source permits unowned/stale pointers that this native owner refuses.
bool execute_language_strings_retained(const LanguageStringHeapProfile&,const LanguageStringColdCall&,
    OwnedFrontEndHeap&,OwnedLanguageStringHeap&,std::string&);
}
