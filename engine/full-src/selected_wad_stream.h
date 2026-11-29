#pragma once
#include "front_end_heap.h"
#include <memory>
#include <vector>
namespace hp1native {
class OwnedTpsxLoadPrefix;
class SelectedWadStreamProfile {
    FrontEndHeapProfile source_;
    bool ready_=false;
    friend struct SelectedWadStreamAccess;
    friend bool prepare_selected_wad_stream(const std::filesystem::path&,SelectedWadStreamProfile&,std::string&);
};
struct SelectedWadStreamSnapshot {
    bool known=false,pending=false,payload_read=false;
    std::uint64_t generation=0,last_sequence=0,file_bytes=0,cursor=0;
    std::uint32_t prefix_word=0,tag_word=0,payload_bytes=0,next_source_address=0;
    std::uint64_t header_offset=0,payload_offset=0;
    std::uint16_t termination_word=0;
    std::uint64_t tpsx_generation=0;
    std::uint32_t tpsx_chunk_base=0;
};
class OwnedSelectedWadStream {
    SelectedWadStreamSnapshot state_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    OwnedFrontEndHeap heap_witness_;
    friend struct SelectedWadStreamAccess;
public:
    friend class NativeAudioStartupContext;
    const SelectedWadStreamSnapshot& snapshot()const noexcept{return state_;}
};
bool prepare_selected_wad_stream(const std::filesystem::path&,SelectedWadStreamProfile&,std::string&);
// Modern immutable host-file adapter; preserves original17A14 prefix word and
// 177A4 termination0. Caller filename/earlier MAIN/archive IO not established.
bool open_selected_wad_stream(const SelectedWadStreamProfile&,const std::filesystem::path&,
    std::uint64_t generation,std::uint64_t sequence,std::uint64_t max_file_bytes,
    const OwnedFrontEndHeap&,OwnedSelectedWadStream&,std::string&);
// Original17A1C..17ADC dispatch on two4-byte header reads. Stops at the actual
// handler entry; it does not skip a declared payload or manufacture completion.
bool dispatch_selected_wad_section(const SelectedWadStreamProfile&,std::uint64_t sequence,
    const OwnedFrontEndHeap&,OwnedSelectedWadStream&,std::string&);
// Pure native mapping of original numeric comparisons, including unknown tag
// ->191F4. Literal branch/SDK/archive execution is not part of the product.
std::uint32_t selected_wad_handler_entry(std::uint32_t tag_word)noexcept;
// Only completed current TPSX is admitted: exact immutable file payload,
// same heap identity/current frontier/order and actual context17A1C after
// GPU/label/1082C. No generic successful-handler token can advance the stream.
bool complete_selected_wad_tpsx(const SelectedWadStreamProfile&,std::uint64_t sequence,
    const OwnedFrontEndHeap&,const OwnedTpsxLoadPrefix&,OwnedSelectedWadStream&,std::string&);
}
