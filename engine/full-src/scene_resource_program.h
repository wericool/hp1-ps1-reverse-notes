#pragma once
#include "scene_resource_buffers.h"
namespace hp1native {
class SceneResourceProgramProfile {
    FrontEndHeapProfile source_;
    bool ready_=false;
    friend struct SceneResourceProgramAccess;
    friend bool prepare_scene_resource_program(const std::filesystem::path&,SceneResourceProgramProfile&,std::string&);
};
struct SceneResourceFacePreimage {
    std::array<std::uint8_t,20> bytes{};
    bool selector_fields_known=false; //Only index+10/+11 and flags+12/+13 are read.
};
struct SceneResourceTexturePreimage {
    std::array<std::uint8_t,12> bytes{},known{};
};
struct SceneResourceProgramInput {
    bool nonnull_resource_observed=false,stable_source_memory_observed=false,color_known=false;
    std::uint32_t color=0,face_count=0;
    std::vector<SceneResourceFacePreimage> faces;
    std::vector<SceneResourceTexturePreimage> textures;
};
struct SceneResourceDriverRequest {
    bool pending=false,rectangle_argument=false;
    unsigned phase=0,row=0,column=0,ordinal=0;
    std::uint32_t callee_address=0,caller_address=0,delay_address=0,return_address=0;
    std::uint16_t source_x=0,source_y=0,destination_x=0,destination_y=0,width=1,height=1;
};
struct SceneResourceProgramSnapshot {
    bool known=false,completed=false,special_sequence_started=false;
    unsigned pass=0,face=0;
    std::uint64_t generation=0,buffer_generation=0,last_sequence=0;
    std::array<SceneResourcePacketBuffer,2> buffers;
    std::vector<SceneResourceTexturePreimage> textures;
    std::array<std::array<std::uint32_t,2>,8> shared_words{};
    SceneResourceDriverRequest driver;
    std::uint32_t next_source_address=0,return_value=0;
    std::uint32_t captured_page_x=0,captured_page_y=0;
};
class OwnedSceneResourceProgram {
    SceneResourceProgramSnapshot state_;
    SceneResourceProgramInput input_;
    friend struct SceneResourceProgramAccess;
    friend struct SceneResourceAslAccess;
public:const SceneResourceProgramSnapshot& snapshot()const noexcept{return state_;}
};
struct SceneResourceProgramCall {
    bool observed=false;
    std::uint32_t source_address=0,caller_address=0;
    std::uint64_t generation=0,sequence=0;
};
struct SceneResourceDriverReturn {
    bool observed=false,callee_effects_observed=false,stable_source_memory_observed=false;
    std::uint32_t callee_address=0,caller_address=0;
    std::uint64_t generation=0,sequence=0;
    std::uint32_t value=0; //Source ignores the callee's return, including failures.
    unsigned request_ordinal=0;
};
bool prepare_scene_resource_program(const std::filesystem::path&,SceneResourceProgramProfile&,std::string&);
//Pure captured-memory46810 program, supplied nonnull42CB0 branch/current
//78794/selectors/texture bytes. Stable-memory observation covers the original
//repeated header/face/table reads and callee alias effects; file parsing alone
//does not establish it. Private copied output preserves known masks. No current
//marker/resource/global writer, shared backing, GPU or main receipt is minted.
//At first qualifying quad stop BEFORE469B0 with private flag already set.
//All192 real callee effects/returns must be supplied in order; no no-op/default
//success. Capacity140, bounds/unknown/order/atomic refusals are modern policy.
bool begin_scene_resource_program(const SceneResourceProgramProfile&,const SceneResourceProgramCall&,
    const SceneResourceProgramInput&,const OwnedSceneResourceBuffers&,OwnedSceneResourceProgram&,std::string&);
bool resume_scene_resource_program(const SceneResourceProgramProfile&,const SceneResourceDriverReturn&,
    OwnedSceneResourceProgram&,std::string&);
}
