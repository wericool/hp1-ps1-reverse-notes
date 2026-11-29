#pragma once
#include "selected_wad_stream.h"
#include "scene_door_load.h"
#include "scene_marker_helper.h"
#include "scene_resource_program.h"
#include "native-resource-texel-copy.h"
#include "tpsx_load_prefix.h"
#include <array>
namespace hp1native {
class DpsxLoadPrefixProfile {
    FrontEndHeapProfile heap_;
    NativeGraphicsColourProfile colour_;
    bool ready_=false;
    friend struct DpsxLoadPrefixAccess;
    friend bool prepare_dpsx_load_prefix(const std::filesystem::path&,DpsxLoadPrefixProfile&,std::string&);
};
struct DpsxWrite {std::uint32_t pc=0,coordinate=0,value=0;unsigned width=4;};
struct DpsxModelSpan {
    std::uint32_t header=0,vertices=0,normals=0,faces=0,bounds=0,end=0;
    std::uint32_t vertex_count=0,face_count=0,bound_count=0;
};
struct DpsxAnimationSpan {
    std::uint32_t header=0,end=0,total_frames=0,stored_frames=0,vertex_groups=0;
    std::uint32_t trigger_count=0,position_gate=0,frame_gate=0;
};
struct DpsxScriptSpan {std::uint32_t header=0,words=0,count=0,end=0;};
enum class DpsxSceneMarkerPhase {Begin,Color,Audio,ResourceBranch,Resource46810};
struct DpsxSceneMarkerCall {DpsxSceneMarkerPhase phase=DpsxSceneMarkerPhase::Begin;std::uint64_t generation=0,sequence=0;};
struct DpsxWaypointTablesCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxActorLinksCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxTailStreamsCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxTailStreamsReceipt {
    bool known=false,geometry_present=false,face_streams_present=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t records32=0,records32_count=0,geometry_table=0,geometry_count=0;
    std::array<std::uint32_t,2> face_tables{};
    std::uint32_t end_cursor=0,model_reads=0;
};
class NativeAudioStartupContext;
class OwnedDpsxLoadPrefix;
struct DpsxBankStreamsCall {std::uint64_t generation=0,sequence=0;};
struct DpsxBankStreamsReceipt {
    bool known=false,primary_present=false,secondary_present=false,callee_pending=false;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t bank_flags=0,primary=0,primary_bytes=0,primary_header_bytes=0;
    std::uint32_t secondary=0,secondary_count=0,end_cursor=0;
    std::uint32_t next_source_address=0,caller=0,return_address=0,a0=0,a1=0;
};
// Actual190C0 bank-flags branch and owned opaque stream extents. Stops at
// unknown4D69C/5B508 entry after the real delay slot, or before19170.
// No group owner, callee return, command meaning or XSPD ack is invented.
bool execute_dpsx_bank_streams_from_stream(const DpsxLoadPrefixProfile&,const DpsxBankStreamsCall&,
    const NativeAudioStartupContext&,OwnedSelectedWadStream&,const OwnedFrontEndHeap&,
    OwnedDpsxLoadPrefix&,DpsxBankStreamsReceipt&,std::string&);
struct DpsxGroupPendingSnapshot {DpsxBankStreamsReceipt stream;bool returned=false;};
class OwnedDpsxGroupPending {
    DpsxGroupPendingSnapshot state_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    OwnedFrontEndHeap heap_witness_;
    friend struct DpsxLoadPrefixAccess;
    friend class NativeAudioStartupContext;
    friend struct ScenePostloopAccess;
public:const DpsxGroupPendingSnapshot& snapshot()const noexcept{return state_;}
};
// Retain the real source arguments in a private same-archive owner. The
// legacy receipt-only API remains available, but cannot forge this owner.
bool execute_dpsx_bank_streams_owned(const DpsxLoadPrefixProfile&,const DpsxBankStreamsCall&,
    const NativeAudioStartupContext&,OwnedSelectedWadStream&,const OwnedFrontEndHeap&,
    OwnedDpsxLoadPrefix&,DpsxBankStreamsReceipt&,OwnedDpsxGroupPending&,std::string&);
struct DpsxTailPoolCall {std::uint64_t generation=0,sequence=0,max_pool_bytes=0;};
struct DpsxTailPoolSnapshot {
    bool known=false;std::uint64_t generation=0,sequence=0;
    std::uint32_t coordinate=0,count=0,end_cursor=0,padding_blocks=0;
    std::vector<std::uint8_t> bytes,known_bytes;
};
class OwnedDpsxTailPool {
    DpsxTailPoolSnapshot state_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    OwnedFrontEndHeap heap_witness_;
    friend struct DpsxLoadPrefixAccess;
    friend struct NativeSourceVisibilityAccess;
public:const DpsxTailPoolSnapshot& snapshot()const noexcept{return state_;}
};
// Actual19170..191F0 and1E048, with genuine107D4 allocation. Allocated bytes
// remain UNKNOWN: the source performs no clearing. Returns this XSPD path
// to17A1C only after the real native heap leaf succeeds.
bool execute_dpsx_tail_pool_from_stream(const DpsxLoadPrefixProfile&,const DpsxTailPoolCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,OwnedDpsxTailPool&,std::string&);
struct DpsxResourcePreimageCall {std::uint64_t generation=0,sequence=0,max_faces=0;};
struct DpsxResourcePreimageSnapshot {
    bool known=false,special_copy_required=false;
    std::uint64_t generation=0,sequence=0,parent_generation=0,parent_sequence=0,tpsx_generation=0;
    std::uint32_t marker=0,resource=0,faces_coordinate=0,descriptor_coordinate=0;
    std::uint32_t face_count=0,descriptor_count=0,quad_faces=0,triangle_faces=0,near_quad_faces=0;
    std::vector<SceneResourceFacePreimage> faces;
    std::vector<SceneResourceTexturePreimage> textures;
};
class OwnedDpsxResourcePreimage {
    DpsxResourcePreimageSnapshot state_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    OwnedFrontEndHeap heap_witness_;
    friend struct DpsxLoadPrefixAccess;
public:const DpsxResourcePreimageSnapshot& snapshot()const noexcept{return state_;}
};
// Read actual current loaded actor-model faces and same-archive TPSX descriptors
// at the pending46810 entry. No source PC/store/callee/colour/buffer/GPU return
// is fabricated. Read-only data binding for the recovered resource program.
bool capture_dpsx_resource_preimage(const DpsxLoadPrefixProfile&,const DpsxResourcePreimageCall&,
    const OwnedSelectedWadStream&,const OwnedFrontEndHeap&,const OwnedTpsxLoadPrefix&,
    const OwnedDpsxLoadPrefix&,OwnedDpsxResourcePreimage&,std::string&);
struct DpsxPreviousWaypointSnapshot {
    bool known=false;
    std::uint64_t archive_generation=0,last_sequence=0,completed_map_payload=0;
    std::uint32_t value=0,source_reset_instruction=0,completed_map_base=0;
    std::uint64_t completed_maps=0;
};
// Source17764 local register state for one fresh native archive invocation.
// It outlives individual XSPD records and is bound to the immutable image and
// actual heap identity. This does not admit original filename/SDK/callee paths.
struct DpsxMapRegisterSnapshot {bool known=false;std::uint32_t value=0,writer=0;std::uint64_t sequence=0;};
class OwnedDpsxPreviousWaypoint {
    DpsxMapRegisterSnapshot map_register_;
    friend struct ScenePostloopAccess;
    DpsxPreviousWaypointSnapshot state_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    OwnedFrontEndHeap heap_witness_;
    friend struct DpsxLoadPrefixAccess;
public:const DpsxPreviousWaypointSnapshot& snapshot()const noexcept{return state_;}
    const DpsxMapRegisterSnapshot& map_register()const noexcept{return map_register_;}
};
struct DpsxDoorCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxMapCall {std::uint64_t generation=0,sequence=0,max_steps=0,max_aux_bytes=0;};
struct DpsxMapData {
    bool present=false;
    std::uint32_t admission_pieces=0,parameter_count=0,parameters=0,header=0,cells=0,pieces=0;
    std::uint32_t grid=0,links=0,zones=0,zone_count=0,lighting=0,lighting_bytes=0,aux_coordinate=0;
    std::vector<std::uint8_t> aux_bytes,aux_known;
    std::uint32_t positions=0,model_indices=0,doors=0,door_count=0;
    bool waypoint_tables_known=false,actor_graph_pending=false,other_records_present=false,piece_cache_returned=false;
    std::uint32_t waypoints=0,waypoint_count=0,actor_records=0,actor_count=0;
    std::uint32_t extra_piece_records=0,extra_piece_bytes=0,other_records=0,other_record_count=0;
    std::uint32_t piece_cache_argument=0,piece_cache_return_value=0,piece_cache_return_instruction=0;
};
struct DpsxTerrainCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxAnimationCall {std::uint64_t generation=0,sequence=0,max_steps=0;};
struct DpsxLoadPrefixCall {
    bool color_observed=false;
    std::uint32_t color_coordinate=0; //actual111CC caller argument77808
    std::array<std::uint8_t,3> color{};
    std::uint64_t generation=0,sequence=0,max_chunk_bytes=0;
};
// r607 item 102 (performance): runtime identity test "this scene payload is the image the level records were parsed from".
// Both images are immutable after load; services repeat the test many times per frame on the same two vectors. A full
// compare is done once per (buffer, buffer) pair; later calls on the same pair re-check sizes and a 257-point sample.
inline bool same_native_scene_image(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b){
    if(a.size()!=b.size())return false;
    if(a.data()==b.data())return true;
    struct Memo{const std::uint8_t* a=nullptr;const std::uint8_t* b=nullptr;std::size_t size=0;};
    thread_local Memo memo[4];thread_local unsigned next=0;
    for(const auto& m:memo)if(m.a==a.data()&&m.b==b.data()&&m.size==a.size()){
        const std::size_t n=a.size();if(!n)return true;
        for(std::size_t k=0;k<=256;++k){const std::size_t at=std::size_t((unsigned long long)(n-1)*k/256);if(a[at]!=b[at])return false;}
        return true;
    }
    if(a!=b)return false;
    memo[next]={a.data(),b.data(),a.size()};next=(next+1)%4;return true;
}
struct DpsxLoadPrefixSnapshot {
    bool known=false,color_completed=false,scene_helper_returned=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0,payload_offset=0;
    std::uint32_t base=0,declared_bytes=0,flags=0,unique_textures=0,model_count=0,cursor=0,next_source_address=0;
    std::vector<std::uint8_t> original_bytes,bytes,known_bytes;
    std::vector<DpsxModelSpan> models;
    std::vector<DpsxAnimationSpan> animations;
    std::uint32_t pad_count=0,script_count=0,terrain_count=0,terrain_base=0,local_pool_bytes=0,particle_count=0;
    std::vector<DpsxScriptSpan> scripts;
    std::vector<DpsxModelSpan> terrain_models;
    DpsxMapData map;
    std::vector<DpsxWrite> writes;
};
class OwnedDpsxLoadPrefix {
    friend class NativeColdSceneContext;
    DpsxLoadPrefixSnapshot state_;
    OwnedFrontEndHeap heap_witness_;
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend class NativeAudioStartupContext;
    friend struct ScenePostloopAccess;
    OwnedSceneDoorLoad doors_;
    OwnedSceneMarkerHelper scene_marker_;
    friend struct NativeSourceVisibilityAccess;
    friend struct DpsxLoadPrefixAccess;
public:const DpsxLoadPrefixSnapshot& snapshot()const noexcept{return state_;}
    const OwnedSceneDoorLoad& doors()const noexcept{return doors_;}
    const OwnedSceneMarkerHelper& scene_marker()const noexcept{return scene_marker_;}
};
bool prepare_dpsx_load_prefix(const std::filesystem::path&,DpsxLoadPrefixProfile&,std::string&);
// Actual183D8..184C4 including111CC/11178 color copies and actor model pointer
// publications. Explicit RGB observation is not proof of its MAIN producer.
// Stops at animation-count read, no successful whole-handler token emitted.
bool execute_dpsx_model_prefix_from_stream(const DpsxLoadPrefixProfile&,const DpsxLoadPrefixCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
bool execute_dpsx_animations_from_stream(const DpsxLoadPrefixProfile&,const DpsxAnimationCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
bool execute_dpsx_terrain_from_stream(const DpsxLoadPrefixProfile&,const DpsxTerrainCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
bool execute_dpsx_map_from_stream(const DpsxLoadPrefixProfile&,const DpsxMapCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
bool execute_dpsx_doors_from_stream(const DpsxLoadPrefixProfile&,const DpsxDoorCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
//Actual parent-owned18A48 helper call through its exact pending phases. Current
//archive/image/heap/table identities retained. Generation is the existing door
//generation; sequence advances each phase. Audio commits only after all parent
//allocation/reservation, then nothrow owner publication. NULL returns18A50;
//nonNULL stops46810, no handler/archive/Main acknowledgement or guest CPU runtime.
bool execute_dpsx_scene_marker_from_stream(const DpsxLoadPrefixProfile&,
    const SceneMarkerHelperProfile&,const SceneAudioControlProfile&,const DpsxSceneMarkerCall&,
    NativeAudioStartupContext&,OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);

//Actual18A50 after a genuine NULL scenehelper return. Publishes waypoint36 /
//actor64 tables, optional piece64 bytes, skips only source-proven graph flagoff.
//Real18C8C..18CD8 record24 relocation and175E4 piececache leaf execute on owned
//bytes, returning18CE0. Flag200000 stops18AB0 BEFORE unknown graph block.
//Current archive/heap/image retained; no full handler/dispatcher/Main return.
bool execute_dpsx_waypoint_tables_from_stream(const DpsxLoadPrefixProfile&,const DpsxWaypointTablesCall&,
    OwnedSelectedWadStream&,OwnedFrontEndHeap&,OwnedDpsxLoadPrefix&,std::string&);
// Explicit fresh1775C/17764 local initialization before first17A1C dispatch.
// Refuses an already-started archive or known owner; no caller-supplied FP seed.
bool begin_dpsx_previous_waypoint_from_fresh_stream(const DpsxLoadPrefixProfile&,std::uint64_t sequence,
    OwnedSelectedWadStream&,const OwnedFrontEndHeap&,OwnedDpsxPreviousWaypoint&,std::string&);
//Actual18CE0..18E60, stops18E64. Preserves pending handler, current cursor/heap,
//auxiliary data and private archive binding; no whole XSPD/Main acknowledgement.
bool execute_dpsx_actor_links_from_stream(const DpsxLoadPrefixProfile&,const DpsxActorLinksCall&,
    OwnedSelectedWadStream&,const OwnedFrontEndHeap&,OwnedDpsxPreviousWaypoint&,OwnedDpsxLoadPrefix&,std::string&);
//Actual18E64..190BC, pending190C0 script flags read. Owned terrain header104
//source18708/78AE8 and current piece/other tables required for model reads.
//No guessed79180/script helper return, handler/Main acknowledgement or guest CPU.
bool execute_dpsx_tail_streams_from_stream(const DpsxLoadPrefixProfile&,const DpsxTailStreamsCall&,
    OwnedSelectedWadStream&,const OwnedFrontEndHeap&,const OwnedDpsxPreviousWaypoint&,
    OwnedDpsxLoadPrefix&,DpsxTailStreamsReceipt&,std::string&);

struct NativeSceneResourceInitReceipt {
 bool known=false;std::uint32_t marker=0,resource=0;std::uint64_t sequence=0,heap_generation=0,buffer_generation=0,gpu_before=0,gpu_after=0;
 unsigned syncs=0,gpu_readbacks=0,gpu_uploads=0,descriptor_rows_changed=0;std::vector<NativeResourceTexelCopy> copies;
};
// Actual pending46810 after owned467DC allocations and same-archive resource
// capture. Every Sync/Copy request completes on this renderer before its return.
// Publish DPSX return,TPSX bytes/image/capability,program andreceipt atomically.
bool complete_dpsx_scene_resource_native(const std::filesystem::path&,const DpsxLoadPrefixProfile&,const SceneMarkerHelperProfile&,
 std::uint64_t,RendererD3D11&,const OwnedFrontEndHeap&,const OwnedSceneResourceBuffers&,OwnedSelectedWadStream&,
 OwnedTpsxLoadPrefix&,OwnedDpsxLoadPrefix&,OwnedSceneResourceProgram&,NativeSceneResourceInitReceipt&,std::string&);

}
