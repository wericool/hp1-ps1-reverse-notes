#pragma once
#include "selected_wad_stream.h"
#include <vector>
#include "native_font_palette.h"
#include "native-reflection-source.h"
#include "levelsetup_prefix.h"
namespace hp1native {
class TropLoadProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct TropLoadAccess;
    friend bool prepare_trop_load(const std::filesystem::path&,TropLoadProfile&,std::string&);
};
struct TropWrite {std::uint32_t pc=0,coordinate=0,value=0;};
struct TropLoadSnapshot {
    bool known=false,handler_returned=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0,payload_offset=0;
    std::uint32_t base=0,declared_bytes=0,descriptor_count=0,record_count=0;
    std::uint32_t records=0,descriptors=0,tail=0,next_source_address=0,source_return_instruction=0;
    std::vector<std::uint8_t> original_bytes,bytes,known_bytes;
    std::vector<TropWrite> writes;
};
class OwnedTropLoad {
    friend struct NativeSourceVisibilityAccess;
    TropLoadSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend struct TropLoadAccess;
    friend class NativeAudioStartupContext;
    friend struct ScenePostloopAccess;
public:const TropLoadSnapshot& snapshot()const noexcept{return state_;}
};
struct TropLoadCall {std::uint64_t generation=0,sequence=0,max_chunk_bytes=0,max_records=0;};
struct ZeroEndReceipt {
    bool known=false;
    std::uint64_t generation=0,sequence=0;
    std::uint16_t termination_word=0;
    TropWrite progress_write;
    std::uint32_t source_local_store=0,next_source_address=0;
};
bool prepare_trop_load(const std::filesystem::path&,TropLoadProfile&,std::string&);
// Actual17EB4 allocation/read/publications and complete5501C indexed relocation.
// Pointers use original low32 arithmetic; targets are not dereferenced here.
// Modern storage/work refusal is atomic, not an original failure branch.
bool execute_trop_from_stream(const TropLoadProfile&,const TropLoadCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedTropLoad&,std::string&);
// Actual zero-length END17AE0 branch only, after this current TROP handler.
// Publishes100 to7918C and increments the source16-bit loop local. A subsequent
// genuine dispatch reaches19238; no whole17754 return or postloop callee ack.
bool execute_zero_end_from_stream(const TropLoadProfile&,std::uint64_t generation,
    std::uint64_t sequence,const OwnedTropLoad&,const OwnedFrontEndHeap&,
    OwnedSelectedWadStream&,ZeroEndReceipt&,std::string&);
class OwnedDpsxLoadPrefix;
class OwnedDpsxPreviousWaypoint;
struct ScenePostloopWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=1;};
struct ScenePostloopSnapshot {
    bool known=false,native_archive_closed=false,original_cd_close_proven=false;
    bool map_allocated=false;
    std::uint64_t generation=0,sequence=0,archive_generation=0;
    std::uint32_t map_header=0,coordinate=0,declared_bytes=0,descriptor_count=0;
    std::uint32_t close_caller=0,next_source_address=0;
    std::vector<std::uint8_t> bytes,known_bytes;
    std::vector<ScenePostloopWrite> writes;
};
class OwnedScenePostloop {
    std::uint64_t parent_generation_=0,parent_sequence_=0,parent_payload_=0;
    std::uint32_t parent_base_=0,parent_header_=0,parent_cells_=0;
    bool parent_present_=false;
    ScenePostloopSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend struct ScenePostloopAccess;
public:const ScenePostloopSnapshot& snapshot()const noexcept{return state_;}
};
// Immutable parent identity survives legitimate later DPSX writes/revisions.
bool scene_postloop_belongs_to_scene(const OwnedScenePostloop&,const OwnedDpsxLoadPrefix&) noexcept;
struct ScenePostloopCall {std::uint64_t generation=0,sequence=0,max_bytes=0,max_steps=0;};
// Modern immutable-file close boundary at19238, followed by actual19240..19338
// cell-map allocation/clear/descriptor writes. Stops before1933C mode effects.
// CD hardware close and whole17754 return are not certified by this adapter.
bool execute_scene_postloop_cells(const TropLoadProfile&,const ScenePostloopCall&,
    const OwnedDpsxLoadPrefix&,const OwnedDpsxPreviousWaypoint&,const OwnedTropLoad&,OwnedSelectedWadStream&,
    OwnedFrontEndHeap&,OwnedScenePostloop&,std::string&);

class SceneFinishProfile {
    TropLoadProfile source_;
    NativeReflectionSource reflection_;
    bool ready_=false;
    friend struct ScenePostloopAccess;
    friend bool prepare_scene_finish(const std::filesystem::path&,const std::filesystem::path&,SceneFinishProfile&,std::string&);
};
struct SceneFinishCall {
    bool mode_known=false,arguments_known=false;
    std::uint32_t mode=0;
    std::array<std::uint32_t,4> arguments{};
    std::uint64_t generation=0,sequence=0;
};
struct SceneFinishSnapshot {
    bool known=false,returned=false,native_palette_uploads=false;
    bool original_gpu_execution=false,selection_backup_called=false,selection_backup_written=false;
    bool reflection_source_loaded=false;std::uint64_t reflection_source_fingerprint=0;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t mode=0,return_value=0,source_return=0,stack_restore=0,next_source_address=0;
    std::vector<ScenePostloopWrite> writes;
    OwnedNativeFontBitmap palettes;
    OwnedNativeFontPalette special_palette;
};
class OwnedSceneFinish {
    SceneFinishSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend struct ScenePostloopAccess;
    friend class NativeAudioStartupContext;
public:const SceneFinishSnapshot& snapshot()const noexcept{return state_;}
};
class RendererD3D11;
bool prepare_scene_finish(const std::filesystem::path&,SceneFinishProfile&,std::string&);
bool prepare_scene_finish(const std::filesystem::path& gam,const std::filesystem::path& reflection_file,SceneFinishProfile&,std::string&);
// Native1933C..19414 continuation with real immutable D3D11 texture uploads.
// Caller mode/arguments/current selected primary image are mandatory inputs.
// It certifies this final continuation only, not excluded earlier17754/MAIN.
bool finish_scene_loader(const SceneFinishProfile&,const SceneFinishCall&,
    const OwnedDpsxLoadPrefix&,const OwnedScenePostloop&,OwnedSelectedWadStream&,
    const OwnedFrontEndHeap&,SelectedProgressImage&,RendererD3D11&,OwnedSceneFinish&,std::string&);

}
