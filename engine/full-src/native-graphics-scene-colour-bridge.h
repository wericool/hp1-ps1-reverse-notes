#pragma once
#include <string>
#include "native-graphics-live-layout.h"
namespace hp1native {
class RendererD3D11;
class OwnedDpsxLoadPrefix;
class NativeGraphicsSceneColourPublication {
    OwnedNativeGraphicsLayout after_;
    RendererD3D11* renderer_=nullptr;
    void* consumer_=nullptr;
    void(*accept_)(void*)noexcept=nullptr;
    std::uint64_t calls_=0,commits_=0,device_=0,revision_=0;
    std::array<std::uint32_t,2> packet_bases_{};
    std::uint64_t ordering_revision_=0,heap_generation_=0,allocation_sequence_=0;
    std::uint32_t scene_owner_=0;
    bool packet_sources_required_=false,packet_sources_ready_=false;
    friend class RendererD3D11;
    friend class NativeColdSceneContext;
    friend bool publish_prepared_source_scene_colour(NativeGraphicsSceneColourPublication&)noexcept;
public:
    NativeGraphicsSceneColourPublication()=default;
    NativeGraphicsSceneColourPublication(const NativeGraphicsSceneColourPublication&)=delete;
    NativeGraphicsSceneColourPublication& operator=(const NativeGraphicsSceneColourPublication&)=delete;
};
// OS-independent loader boundary. Default Main always owns the source bank;
// legacy isolated PC renderers can still run without source graphics startup.
bool prepare_source_scene_colour_if_initialized(RendererD3D11&,const OwnedDpsxLoadPrefix&,NativeGraphicsSceneColourPublication&,std::string&);
// Fixed CPU publication only: no allocation, device calls, source calls or
// fallible work. The single caller thread cannot change the colour revision
// while its world activation (which has no renderer access) completes.
bool publish_prepared_source_scene_colour(NativeGraphicsSceneColourPublication&)noexcept;
}
