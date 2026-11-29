#pragma once
#include "native-world-labels.h"
#include "native-alternate-cell-visibility.h"
#include "native-render-visibility-prefix.h"
#include "native-visibility-resource-read.h"
#include "native-process-projection.h"
#include "native-scene-setup.h"
#include <fstream>
#include <iterator>
namespace hp1native {
// One Windows process owner, retained across scenes. This is source data and
// native rendering state, not a PS1 machine/GTE register bank.
struct NativeSourceViewState {
    bool known=false;
    std::uint64_t process_id=0,sequence=0,renders=0;
    NativeProcessProjection projection;
    NativeWorldLabelState labels;
    std::uint8_t tag=0;
    std::uint32_t word_77610=0,word_78a08=0;
    // 0x7C6EC: BSS (cleared 0x78AD4..0x88744 by the 5B2D0 entry), written only by 557C4 at the end of the portal pass
    // (root descriptor byte 1); read by 4CDD0 for remapped (high16) sound ids.
    std::uint32_t word_7c6ec=0;
    std::array<std::uint8_t,128> basis{},basis_known{},rotated{},rotated_known{};
    NativeSceneSetupFixedState scene_setup;
    std::array<std::uint8_t,80> points{},points_known{};
    std::array<std::uint8_t,32> view{},view_known{};
    std::array<std::uint32_t,3> eye{};
    std::vector<std::uint8_t> queue,queue_known;
};
struct NativeSourceVisibilityState {
    bool known=false,resources_prepared=false;
    // Render receipt: map/models read78A08 before21F3C random tail changes it.
    bool model_render_word_known=false;std::uint32_t model_render_word_78a08=0;
    std::uint32_t scene_owner=0,mode=0,far_clip=0,range=0;
    std::uint64_t sequence=0,renders=0;
    std::uint16_t stamp=0;
    NativeCellBuffer records,vectors;
    NativeCellBuffer reciprocal; // r607 item 191: [0x7D408] 0x1000000 / i table (scene flags 0x800 only)
    NativeCellBuffer setup_lighting;
    bool source_setup_returned=false;
    std::uint32_t setup_return_pc=0;
    std::uint32_t candidates=0,normal=0,special=0,admitted=0,zone_rejected=0,cell_rejected=0,range_rejected=0;
    bool portal=false,camera_present=false;
};
inline bool initialize_native_source_view(const std::filesystem::path& gam,std::uint64_t process,
    NativeSourceViewState& out,std::string& error){
    error.clear();if(!process||out.known){error="Source view requires one new process owner";return false;}
    SourceCameraTables tables;if(!load_source_camera_tables(gam,tables,error)||!qualify_native_process_projection(gam,error))return false;
    std::ifstream f(gam,std::ios::binary);std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};
    if(bytes.size()!=0x69800){error="Source view image extent differs";return false;}
    NativeSourceViewState next;next.known=true;next.process_id=process;next.projection.known=true;next.projection.width=512;next.projection.height=410;set_native_projection_scale(next.projection,192);
    const auto read=[&](std::uint32_t at,unsigned n=4){return native_cell_detail::word(bytes.data(),at-0xf800,n);};
    next.labels.owner=process;next.labels.anchor_known=true;next.labels.anchor_x=native_cell_detail::s32(read(0x78728));next.labels.anchor_y=native_cell_detail::s32(read(0x7872c));
    next.tag=std::uint8_t(read(0x78a84,1));next.word_77610=read(0x77610);next.word_78a08=read(0x78a08);
    for(unsigned i=0;i<32;++i){next.view[i]=std::uint8_t(read(0x78e40+i,1));next.view_known[i]=1;}
    for(unsigned i=0;i<3;++i)next.eye[i]=read(0x78994+4*i);
    // Explicit recovered Windows display adapter:512x410,13ADCscale192.
    // The per-scene camera reset160 occurs only when its map setup is admitted.
    next.queue.resize(256*28);next.queue_known.assign(next.queue.size(),0);
    initialize_native_scene_setup_crt(next.scene_setup);
    out=std::move(next);return true;
}
}
