#pragma once
#include "front_end_heap.h"
#include <array>
#include <vector>
namespace hp1native {
class SceneResourceBufferProfile {
    FrontEndHeapProfile heap_;
    bool ready_=false;
    friend struct SceneResourceBufferAccess;
    friend bool prepare_scene_resource_buffers(const std::filesystem::path&,SceneResourceBufferProfile&,std::string&);
};
struct SceneResourcePacketBuffer {
    std::uint32_t coordinate=0;
    std::vector<std::uint8_t> bytes,known;
};
struct SceneResourceBufferSnapshot {
    bool known=false;
    std::uint64_t generation=0,heap_generation=0,last_sequence=0;
    std::array<SceneResourcePacketBuffer,2> buffers;
    std::array<std::uint32_t,2> publication_addresses{0x7C7CC,0x7C7D0};
    std::uint32_t next_caller_address=0;
};
class OwnedSceneResourceBuffers {
    SceneResourceBufferSnapshot state_;OwnedFrontEndHeap heap_witness_;
    friend struct SceneResourceBufferAccess;
    friend bool scene_resource_buffers_belong_to_heap(const OwnedSceneResourceBuffers&,const OwnedFrontEndHeap&)noexcept;
public:const SceneResourceBufferSnapshot& snapshot()const noexcept{return state_;}
};
struct SceneResourceBufferCall {
    bool observed=false;
    std::uint32_t source_address=0,caller_address=0;
    std::uint64_t generation=0,heap_generation=0,sequence=0;
};
bool prepare_scene_resource_buffers(const std::filesystem::path&,SceneResourceBufferProfile&,std::string&);
//Full467DC..4680C, actual MAIN10068 caller: two107D4(1C70), ordered
//7C7CC/D0 publications.Each buffer is140*52bytes; source does not zero them.
//All payload bytes remain unknown. Modern RAM/NULL/atomic refusals do not
//invent a source failure branch. Private copied buffers do not prove full
//shared-memory backing/lifetime, current global writer history or main readiness.
bool scene_resource_buffers_belong_to_heap(const OwnedSceneResourceBuffers&,const OwnedFrontEndHeap&)noexcept;
bool initialize_scene_resource_buffers(const SceneResourceBufferProfile&,const SceneResourceBufferCall&,
    OwnedFrontEndHeap&,OwnedSceneResourceBuffers&,std::string&);
}
