#pragma once
#include "native-portal-visibility.h"
#include <initializer_list>
namespace hp1native {
struct NativeVisibilitySourceRegion {
    std::uint32_t coordinate=0;
    const std::vector<std::uint8_t>* bytes=nullptr;
    const std::vector<std::uint8_t>* known=nullptr;
};
// Source actor culling does not bounds-check the computed cell index. A real
// off-map actor can index before the zone grid into the adjacent current TROP.
// It can also index past the grid into the same world's current word arena.
// Resolve that exact coordinate only in one admitted live resource backing;
// never invent a zone, clamp the index or expose an emulated RAM address space.
inline std::uint32_t read_native_visibility_resource(std::initializer_list<NativeVisibilitySourceRegion> regions,
    std::uint32_t coordinate,unsigned width){
    if(!width||width>4)throw std::runtime_error("Visibility scalar width unavailable");
    const NativeVisibilitySourceRegion* selected=nullptr;
    for(const auto& r:regions){if(!r.bytes||!r.known)throw std::runtime_error("Visibility source region unavailable");
        if(coordinate>=r.coordinate&&std::uint64_t(coordinate-r.coordinate)+width<=r.bytes->size()){
            if(selected){throw std::runtime_error("Visibility coordinate has ambiguous current resource owners");}selected=&r;}}
    if(!selected)throw std::runtime_error("Visibility coordinate has no current backing: "+std::to_string(coordinate));
    return native_portal_detail::read(*selected->bytes,*selected->known,selected->coordinate,coordinate,width);
}
}
