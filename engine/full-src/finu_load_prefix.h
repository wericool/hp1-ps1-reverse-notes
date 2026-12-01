#pragma once
#include "selected_wad_stream.h"
#include "native_font_palette.h"
#include <array>
#include <optional>
namespace hp1native {
class RendererD3D11;
class OwnedTpsxLoadPrefix;
class FinuLoadPrefixProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct FinuLoadPrefixAccess;
    friend bool prepare_finu_load_prefix(const std::filesystem::path&,FinuLoadPrefixProfile&,std::string&);
};
struct FinuRegion {
    std::uint32_t coordinate=0;
    std::vector<std::uint8_t> bytes,known;
};
struct FinuWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=0;};
struct FinuIconResource {
    std::uint32_t index=0,palette_offset=0,bitmap_offset=0;
    std::uint16_t palette_x=0,palette_y=0,descriptor_x=0,bitmap_x=0,bitmap_y=0,pixel_width=0,height=0;
    std::array<std::uint16_t,16> palette{};
    std::vector<std::uint16_t> words;
    OwnedNativeFontPalette gpu_palette;
    OwnedNativeFontBitmap gpu_bitmap;
};
struct FinuLoadPrefixSnapshot {
    bool glyph_resources_bound=false;std::uint64_t glyph_uploads=0;
    bool glyph_dirty_known=true,glyph_dirty=false; // Native pending scratch-upload producer, fresh owner has no writes
    bool known=false,cache_initialized=false,cache_palette_returned=false,glyph_metadata_initialized=false,icons_uploaded=false,handler_returned=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0,payload_offset=0;
    std::uint32_t declared_bytes=0,glyph_table=0,bitmap_base=0,next_source_address=0;
    std::uint16_t glyph_count=0;
    // Original diagnostic coordinates. No dereferenceable guest pointers.
    std::uint32_t opaque_table=0,icon_count_coordinate=0,icon_table=0,icon_data_cursor=0,icon_count=0;
    // Pristine bytes retain resource identity/Unicode; runtime +2 later becomes
    // a cache index sentinel. Never decode Unicode from those mutated bytes.
    std::vector<std::uint8_t> original_bytes;
    FinuRegion payload,scratch,cache;
    std::vector<FinuWrite> writes;
    OwnedNativeFontPalette cache_palette;
    std::vector<FinuIconResource> icons;
};
class OwnedFinuLoadPrefix {
    FinuLoadPrefixSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend struct FinuLoadPrefixAccess;
    friend struct NativeFinuRuntimeAccess;
public:const FinuLoadPrefixSnapshot& snapshot()const noexcept{return state_;}
};
// Only a privately admitted native mode2 entry can bind this capability to
//its actual FINU/TPSX/archive/heap and retained process policy. Default and
//foreign tokens confer no handler-return admission.
class NativeMode2FinuPolicy {
    const OwnedTpsxLoadPrefix* texture_=nullptr;const OwnedFrontEndHeap* heap_=nullptr;
    const OwnedSelectedWadStream* stream_=nullptr;const OwnedFinuLoadPrefix* font_=nullptr;
    std::uint64_t process_=0,entry_=0;std::uint32_t policy_=0;
    NativeMode2FinuPolicy(const OwnedTpsxLoadPrefix& texture,const OwnedFrontEndHeap& heap,
        const OwnedSelectedWadStream& stream,const OwnedFinuLoadPrefix& font,std::uint64_t process,std::uint64_t entry,std::uint32_t policy)
        :texture_(&texture),heap_(&heap),stream_(&stream),font_(&font),process_(process),entry_(entry),policy_(policy){}
    friend class NativeColdSceneContext;
    friend bool complete_finu_resource_mode2(const FinuLoadPrefixProfile&,std::uint64_t,RendererD3D11&,
        const OwnedTpsxLoadPrefix&,const OwnedFrontEndHeap&,OwnedSelectedWadStream&,OwnedFinuLoadPrefix&,const NativeMode2FinuPolicy&,std::string&);
public:NativeMode2FinuPolicy()=default;
};
bool prepare_finu_load_prefix(const std::filesystem::path&,FinuLoadPrefixProfile&,std::string&);
// Actual17B1C..17B80: declared read and three107D4 allocations. PendingFINU
// remains blocked; no font/GPU/caller completion is minted. Native RAM/budget
// bounds and atomic refusal are explicit host adapter policy.
bool execute_finu_load_prefix_from_stream(const FinuLoadPrefixProfile&,std::uint64_t generation,
    std::uint64_t sequence,std::uint64_t max_chunk_bytes,OwnedSelectedWadStream&,
    OwnedFrontEndHeap&,OwnedFinuLoadPrefix&,std::string&);
// Actual55898..55988 cache stores only. Stops BEFORE original platform uploads
// and coordinate reads. Scratch/other untouched bytes retain mask0.
bool initialize_finu_glyph_cache(const FinuLoadPrefixProfile&,std::uint64_t sequence,
    const OwnedFrontEndHeap&,OwnedFinuLoadPrefix&,std::string&);
// Native replacement for55988..559DC: same-file completedTPSX coordinates,
// immutable initialGAM palette and actual fencedGPU upload -> caller17B88.
// No PS1 SDK/VRAM execution, font shader consumption or MAIN admission implied.
bool publish_finu_cache_palette(const FinuLoadPrefixProfile&,std::uint64_t sequence,RendererD3D11&,
    const OwnedTpsxLoadPrefix&,const OwnedFrontEndHeap&,OwnedFinuLoadPrefix&,std::string&);
// Actual17B88..17C28: original table publications and glyph height/flag writes.
// Leaves FINU pending; icon upload/body and final caller return remain separate.
bool initialize_finu_glyph_metadata(const FinuLoadPrefixProfile&,std::uint64_t sequence,
    const OwnedFrontEndHeap&,OwnedFinuLoadPrefix&,std::string&);

// Actual17C28..17DEC ordered descriptor mutations; native immutable palette/
// packed-bitmap transfers replace the platform calls. Stops before mode tail.
bool upload_finu_icons(const FinuLoadPrefixProfile&,std::uint64_t sequence,RendererD3D11&,
    const OwnedTpsxLoadPrefix&,const OwnedFrontEndHeap&,OwnedFinuLoadPrefix&,std::string&);

// Original17DEC..17E54: owned mode3/4 require no7944C read, publish the three
// globals then return17A1C. Other modes explicitly stop at unknown7944C.
// Only this private completed FINU owner can acknowledge the exact stream.
bool complete_finu_resource(const FinuLoadPrefixProfile&,std::uint64_t sequence,RendererD3D11&,
    const OwnedTpsxLoadPrefix&,const OwnedFrontEndHeap&,OwnedSelectedWadStream&,OwnedFinuLoadPrefix&,std::string&);
bool complete_finu_resource_mode2(const FinuLoadPrefixProfile&,std::uint64_t sequence,RendererD3D11&,
    const OwnedTpsxLoadPrefix&,const OwnedFrontEndHeap&,OwnedSelectedWadStream&,OwnedFinuLoadPrefix&,
    const NativeMode2FinuPolicy&,std::string&);
// Pure original17DEC..17E54 scalar branch;does not qualify live resources.
bool plan_finu_mode_tail(const FinuLoadPrefixProfile&,std::uint32_t mode,const std::optional<std::uint32_t>& policy,
    std::vector<FinuWrite>& writes,std::string&);

}
