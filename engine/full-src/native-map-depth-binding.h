#pragma once
#include "native-map-depth-scene.h"

namespace hp1native {

// Borrowed immutable inputs for one actual source render boundary. The live
// caller supplies its process scratch owner; this adapter never creates or
// clears a replacement scratchpad, descriptor table, OT or packet arena.
struct NativeMapDepthBinding {
    std::uint64_t process=0;
    std::uint32_t scene_owner=0;
    NativeCellBuffer descriptors;
    std::array<NativeCellBuffer,3> scratch;
    NativeMapDepthScratchBinding scratch_binding;
    NativeMode5NearPadding near_padding;
};

inline bool bind_native_map_depth_input(const DpsxLoadPrefixSnapshot& scene,
    const NativeSourceVisibilityState& visibility,const NativeSourceViewState& view,
    const NativeOrderingFrameState& ordering,const OwnedNativePacketStorage& storage,
    const NativeMapDepthBinding& binding,NativeMapDepthSceneInput& out,std::string& error){
    try{
        const auto fail=[](const char* message){throw std::runtime_error(message);};
        const auto& backing=storage.snapshot();
        if(!scene.known||!visibility.known||!visibility.resources_prepared||visibility.mode!=2||
           !view.known||!view.projection.known||!view.process_id||binding.process!=view.process_id||
           !binding.scene_owner||binding.scene_owner!=visibility.scene_owner||visibility.sequence!=view.sequence||
           !backing.allocated||backing.heap_generation!=scene.heap_generation||
           !ordering.index_known||ordering.index>1||!ordering.current_table_known||
           ordering.current_table!=0x7f1a0+4096*ordering.index||
           !ordering.packet_bases_known.test(ordering.index)||!ordering.packet_cursors_known.test(ordering.index))
            fail("Map depth binding requires same process/scene/visibility and allocated current OT/arena");

        // These are the actual last source marker publications, including
        // the raw shift word. Deriving it again from the far clip loses source
        // rounding and shift semantics. Do not import another map's constants.
        const auto published=[&](std::uint32_t address){
            bool found=false;std::uint32_t value=0;
            for(const auto& w:scene.writes)if(w.coordinate==address&&w.width==4){value=w.value;found=true;}
            if(!found)fail("Map depth binding current marker publication unavailable");
            return value;
        };
        if(published(0x7c78c)!=visibility.mode||published(0x7c7e0)!=visibility.far_clip)
            fail("Map depth binding marker differs from completed visibility");

        const auto index=ordering.index;
        const auto& buffer=backing.buffers[index];
        const auto cursor=ordering.packet_cursors[index];
        if(ordering.packet_bases[index]!=buffer.base||cursor<buffer.base||
           std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.bytes.size()!=buffer.known.size())
            fail("Map depth binding selected packet allocation/cursor differs");
        const auto& descriptors=binding.descriptors;
        if(!descriptors.coordinate||descriptors.coordinate%4||descriptors.bytes.empty()||
           descriptors.bytes.size()!=descriptors.known.size()||descriptors.bytes.size()%12||
           std::uint64_t(descriptors.coordinate)+descriptors.bytes.size()>0x200000)
            fail("Map depth binding actual descriptor extent unavailable");
        const auto disjoint=[](std::uint32_t a,std::uint64_t an,std::uint32_t b,std::uint64_t bn){
            return std::uint64_t(a)+an<=b||std::uint64_t(b)+bn<=a;
        };
        if(!disjoint(descriptors.coordinate,descriptors.bytes.size(),buffer.base,buffer.bytes.size())||
           !disjoint(descriptors.coordinate,descriptors.bytes.size(),ordering.current_table,4096))
            fail("Map depth binding descriptors alias mutable packet/table backing");
        for(const auto& region:binding.scratch)
            if(!disjoint(descriptors.coordinate,descriptors.bytes.size(),region.coordinate,region.bytes.size()))
                fail("Map depth binding descriptors alias projection scratch backing");

        NativeMapDepthSceneInput next;
        next.index=index;next.index_known=true;next.table_base=ordering.current_table;
        next.table=ordering.tables[index];next.backing_base=buffer.base;next.cursor=cursor;next.cursor_known=true;
        next.backing=buffer.bytes;next.backing_known=buffer.known;
        next.threshold=published(0x7b60c);next.threshold_known=true;
        auto& projection=next.process;
        projection.projection_known=projection.limits_known=projection.fog_words_known=true;
        projection.projection.focal=view.projection.h_focal;
        // Existing recovered Windows display adapter. Candidate R/T is supplied
        // by1BD38's actual visibility record, never the current camera matrix.
        projection.projection.offset_x=256*65536;projection.projection.offset_y=205*65536;
        projection.near_clip=native_mode5_boot_near;projection.screen_y_limit=native_mode5_boot_y_limit;
        projection.far_clip=native_cell_detail::s32(visibility.far_clip);
        projection.fog_near=native_cell_detail::s32(published(0x7c784));
        projection.fog_shift_word=published(0x7d2f8);
        projection.far_colour=view.scene_setup.far_colour;
        projection.far_colour_known=view.scene_setup.device_colours_known;
        next.scratch=binding.scratch;next.binding=binding.scratch_binding;next.near_padding=binding.near_padding;
        for(std::size_t at=0;at<descriptors.bytes.size();at+=12){
            std::array<std::uint8_t,12> bytes{},known{};
            std::copy_n(descriptors.bytes.begin()+at,12,bytes.begin());
            std::copy_n(descriptors.known.begin()+at,12,known.begin());
            next.descriptors.push_back(bytes);next.descriptor_known.push_back(known);
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

// Preparing a plan does not publish into any live owner. The private-frame
// caller must atomically publish the returned DPSX/scratch/packet/OT changes.
inline bool plan_native_map_depth_bound_frame(const NativeMapDepthSceneProfile& profile,
    const DpsxLoadPrefixSnapshot& scene,const NativeSourceVisibilityState& visibility,
    const NativeSourceViewState& view,const NativeOrderingFrameState& ordering,
    const OwnedNativePacketStorage& storage,const NativeMapDepthBinding& binding,
    NativeMapDepthScenePlan& out,std::string& error){
    NativeMapDepthSceneInput input;
    if(!bind_native_map_depth_input(scene,visibility,view,ordering,storage,binding,input,error))return false;
    // Original map/model work precedes the21F3C RNG tail. This is an immutable
    // render receipt; the actual process word and RNG are left at their tail.
    if(!visibility.model_render_word_known){error="Map depth binding source render-word receipt unavailable";return false;}
    auto renderView=view;renderView.word_78a08=visibility.model_render_word_78a08;
    return plan_native_map_depth_scene(profile,scene,visibility,renderView,input,out,error);
}
}
