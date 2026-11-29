#pragma once
#include "selected_wad_stream.h"
#include "tpsx_load_prefix.h"
namespace hp1native {
struct SelectedWadStreamAccess {
    static bool ready(const SelectedWadStreamProfile& p){return p.ready_;}
    static auto& state(OwnedSelectedWadStream& p)noexcept{return p.state_;}
    static const auto& image(const OwnedSelectedWadStream& p){return p.image_;}
    static auto& image(OwnedSelectedWadStream& p)noexcept{return p.image_;}
    static const auto& witness(const OwnedSelectedWadStream& p){return p.heap_witness_;}
    static auto& witness(OwnedSelectedWadStream& p)noexcept{return p.heap_witness_;}
    static const auto& witness(const OwnedTpsxLoadPrefix& p){return p.heap_witness_;}
    static const auto& selected_image(const OwnedTpsxLoadPrefix& p){return p.selected_image_;}
};
}
