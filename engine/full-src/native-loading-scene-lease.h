#pragma once
#include "finu_load_prefix.h"
#include "tpsx_load_prefix.h"
#include "language_string_heap.h"
#include "selected_wad_stream.h"
#include "dpsx_load_prefix.h"
#include "native-packet-storage.h"
#include <memory>
#include <thread>
namespace hp1native {
class NativeColdSceneContext;class RendererD3D11;
struct NativeLoadingSceneSnapshot {
    bool current=false,loader_returned=false,last_dpsx_progress_known=false;
    // Producer evidence,NOT a fabricated79190 value after unexecuted IRQs.
    bool FINU_enable_write_observed=false,IRQ_history_completed=false;
    std::uint64_t device=0,archive_serial=0,process_archive=0,revision=0,font_sequence=0,heap_sequence=0,stream_sequence=0,texture_identity=0;
    std::uint32_t font_payload_coordinate=0,string82_pointer=0,string82_units=0;
    // Explicit native bound,not a recovered original buffer-size assertion.
    std::uint32_t temporary_bytes_each=0;
    std::uint32_t mode=0,last_dpsx_progress=0,last_dpsx_progress_pc=0;
    // Last DPSX writer only;SPSX/END writers must join before treating this as
    // the current shared7918C word. IRQ rendering is not completed by a lease.
    std::array<std::uint32_t,2> temporary_packet_bases{};
    std::uint32_t heap_frontier=0,post_entry_phase=0;
    std::uint64_t post_entry_boundaries=0,entry_producer_sequence=0;
};
struct NativeLoadingSceneTrace {
    std::uint64_t observations=0,FINU_returns=0,DPSX_progress_observations=0,loader_returns=0,post_loader_observations=0;
    NativeLoadingSceneSnapshot last;
};
// Borrow the ACTUAL in-flight loader resources. Only NativeColdSceneContext
// can issue this handle. It expires on any unobserved producer/heap/font epoch
// change,explicit retirement,owner destruction,or a foreign thread.
class NativeLoadingSceneLease {
    struct ResourcePublication {
        OwnedFinuLoadPrefix font;OwnedTpsxLoadPrefix texture;
        NativePacketStorageSnapshot packets;
    };
    struct State {
        bool active=true;std::thread::id thread;
        NativeLoadingSceneSnapshot snapshot;
        OwnedFinuLoadPrefix* font=nullptr;OwnedTpsxLoadPrefix* texture=nullptr;
        const OwnedLanguageStringHeap* language=nullptr;
        const OwnedFrontEndHeap* heap=nullptr;const OwnedSelectedWadStream* stream=nullptr;
        const OwnedDpsxLoadPrefix* scene=nullptr;
        std::size_t consumed_dpsx_writes=0;
        NativePacketStorageSnapshot temporary_packets;
        void* consumer=nullptr;
        bool(*prepare)(void*,const FinuLoadPrefixSnapshot&,const TpsxImage&,const OwnedNativeTpsxGpuImage&,const NativePacketStorageSnapshot&,ResourcePublication&,std::string&)=nullptr;
        void(*accept)(void*,ResourcePublication&&)noexcept=nullptr;
        std::uint64_t texture_sequence=0,scene_sequence=0,language_sequence=0;
    };
    struct Owner {
        std::shared_ptr<State> state;
        Owner()=default;Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
        ~Owner(){if(state)state->active=false;}
    };
    std::weak_ptr<State> state_;std::uint64_t revision_=0;
    friend class NativeColdSceneContext;friend class RendererD3D11;
public:
    bool current()const noexcept{
        const auto p=state_.lock();if(!p||p->thread!=std::this_thread::get_id()||!p->active||p->snapshot.revision!=revision_||!p->font||!p->texture||!p->heap||!p->stream||!p->language)return false;
        return p->font->snapshot().handler_returned&&p->font->snapshot().last_sequence==p->snapshot.font_sequence&&
            p->texture->snapshot().last_sequence==p->texture_sequence&&p->heap->snapshot().last_sequence==p->snapshot.heap_sequence&&
            p->stream->snapshot().last_sequence==p->snapshot.stream_sequence&&p->heap->snapshot().frontier==p->snapshot.heap_frontier&&p->snapshot.heap_frontier<=0x1eb000&&
            p->scene&&p->scene->snapshot().last_sequence==p->scene_sequence&&p->language->snapshot().last_sequence==p->language_sequence&&
            p->temporary_packets.allocated&&p->snapshot.temporary_bytes_each==4096&&
            p->temporary_packets.buffers[0].base==0x1ed800&&p->temporary_packets.buffers[1].base==0x1eb000;
    }
    NativeLoadingSceneSnapshot snapshot()const noexcept{
        if(!current())return {};
        auto result=state_.lock()->snapshot;result.current=true;return result;
    }
};
}
