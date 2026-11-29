#pragma once
#include "front_end_heap.h"
#include "tpsx_image.h"
#include "native_tpsx_gpu_image.h"
#include "levelsetup_prefix.h"
#include "native-texture-effect-boot.h"
#include "native-texture-effect-step.h"
#include <vector>
namespace hp1native {
class RendererD3D11;
struct ModelTextureOverlay;
class OwnedLanguageStringHeap;
class OwnedSelectedWadStream;
class TpsxLoadPrefixProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct TpsxLoadPrefixAccess;
    friend struct NativeSceneResourceInitAccess;
    friend struct NativeFinuRuntimeAccess;
    friend bool prepare_tpsx_load_prefix(const std::filesystem::path&,TpsxLoadPrefixProfile&,std::string&);
};
struct TpsxPrefixWrite {std::uint32_t source_pc=0,address=0,value=0;};
struct TpsxLoadPrefixSnapshot {
    bool known=false;
    std::uint32_t input_mode=0;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::uint32_t chunk_base=0,declared_bytes=0,heap_frontier=0;
    std::uint32_t flags=0,descriptor_count=0,rows=0,descriptor_offset=0;
    std::uint32_t auxiliary_word_count=0,effect_count=0,auxiliary_offset=0;
    std::uint32_t packed_offset=0,rewind_proposal=0,next_source_address=0;
    bool image_decoded=false;
    std::uint32_t decoded_base=0,decoded_reserved_bytes=0;
    TpsxImage image;
    OwnedNativeTpsxGpuImage gpu_image;
    std::vector<std::uint8_t> bytes;
    std::vector<TpsxPrefixWrite> writes;
    NativeTextureEffectBootReceipt effect_boot;
    NativeTextureEffectStepReceipt effect_step;
};
class OwnedTpsxLoadPrefix {
    TpsxLoadPrefixSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> selected_image_;
    friend struct TpsxLoadPrefixAccess;
    friend struct NativeSceneResourceInitAccess;
    friend struct NativeFinuRuntimeAccess;
public:
    friend struct SelectedWadStreamAccess;
    const TpsxLoadPrefixSnapshot& snapshot()const noexcept{return state_;}
};
struct TpsxLoadPrefixCall {
    std::uint64_t generation=0,heap_generation=0,sequence=0,max_chunk_bytes=0;
    bool mode_known=false,special_scene_known=false;
    std::uint32_t mode=0;
    std::uint8_t special_scene=0;
};
bool prepare_tpsx_load_prefix(const std::filesystem::path&,TpsxLoadPrefixProfile&,std::string&);
bool boot_tpsx_source_effects(const NativeTextureEffectBootProfile&,std::uint64_t sequence,
    bool relocation_known,std::uint32_t relocation,OwnedTpsxLoadPrefix&,NativeTextureEffectBootReceipt&,std::string&);
// Main10218 after a completed mode frame. Descriptor authority stays in the
// shared overlay; uploaded GPU image and heap witness remain immutable.
bool step_tpsx_source_effects(const NativeTextureEffectBootProfile&,std::uint64_t sequence,
    std::uint64_t ordinal,OwnedTpsxLoadPrefix&,ModelTextureOverlay&,std::string&);
// Native180B0 prefix with actual107D4 on the current shared heap and a modern
// bounded WAD read adapter. Original global10CDC cursor history is not claimed.
// Exact metadata publications and callerS1; stops BEFORE1764C/uncompressedS5.
// Mode and special-scene inputs need their caller producer; no save/GPU/rewind
// success is minted. All modern input/storage refusals preserve both owners.
bool execute_tpsx_load_prefix(const TpsxLoadPrefixProfile&,const TpsxLoadPrefixCall&,
    const std::filesystem::path&,OwnedFrontEndHeap&,OwnedTpsxLoadPrefix&,std::string&);
// Same native prefix, reading the actual pending section from one immutable
// selected-WAD owner. Original global10CDC implementation is a modern adapter.
// The archive advances by declared bytes only after prefix read succeeds;
// next section remains blocked until real GPU/label/rewind completion.
bool execute_tpsx_load_prefix_from_stream(const TpsxLoadPrefixProfile&,const TpsxLoadPrefixCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedTpsxLoadPrefix&,std::string&);
// Actual18258->1764C allocation/decode and18260/64 return; stops1826C,
// before GPU upload. Source reserves rows<<16 BYTES, but writes up to
// rows<<16 HALFWORDS. Native decoded backing represents the larger written
// extent independently; no exclusive source reservation beyond107D4 is claimed.
// Final unwritten halfword remains unknown. No S1 rewind occurs here.
bool continue_tpsx_image_decode(const TpsxLoadPrefixProfile&,std::uint64_t sequence,
    OwnedFrontEndHeap&,OwnedTpsxLoadPrefix&,std::string&);
// Actual native upload of all decoded level pages, with a real GPU completion
// fence. Equivalent modern adapter for1826C..182AC; does not execute PS1 SDK
// commands or claim selected-save texture-list/183C8 rewind completion.
bool publish_tpsx_gpu_image(const TpsxLoadPrefixProfile&,std::uint64_t sequence,
    RendererD3D11&,const OwnedFrontEndHeap&,OwnedTpsxLoadPrefix&,std::string&);
struct TpsxLabelCall {
    bool observed=false,mode_known=false,slot27_observed=false;
    std::uint32_t source_address=0,save_base=0,mode=0,slot27_pointer=0;
    std::uint64_t sequence=0;
};
struct TpsxLabelWrite {
    std::uint32_t source_pc=0,address=0;
    std::uint16_t value=0;
    std::uint8_t byte_known_mask=0;
};
struct TpsxLabelContinuationResult {
    std::uint32_t next_source_address=0,source_pointer=0,copied_halfwords=0;
    std::uint32_t heap_setter_argument=0,heap_setter_return=0;
    std::uint64_t sequence=0;
    std::vector<TpsxLabelWrite> writes;
};
// Original182AC..183D4. Explicit82420 physical binding turns save local2 into
// 82422 and local12 into82432; it is not an index1292 into a0x580-byte image.
// Mode/current save/17868 SP64 observation are caller inputs, not MAIN proof.
// Requires actual resident GPU image and current private shared heap. Copies
// opaque bytes/masks unchanged; mode3 branch decisions require known words.
// Actual1082C result is retained, including original rejection1 (caller ignores
// its value). No other startup/save loader/typed view admission is invented.
bool continue_tpsx_label_and_rewind(const TpsxLoadPrefixProfile&,const TpsxLabelCall&,
    const RendererD3D11&,const OwnedLanguageStringHeap&,OwnedFrontEndHeap&,
    OwnedTpsxLoadPrefix&,SelectedProgressImage&,TpsxLabelContinuationResult&,std::string&);
}
