#pragma once
#include "native-source-frustum.h"
#include "native_math.h"
#include <fstream>
namespace hp1native {
struct NativeProcessProjection {
    bool known=false;
    std::uint16_t width=0,height=0,h_focal=0;
    std::uint32_t focal_word=0;
};
inline bool qualify_native_process_projection(const std::filesystem::path& gam,std::string& error){
    std::ifstream in(gam,std::ios::binary);if(!in){error="Projection original source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,3> spans{{
        {{0x13ab8,0x13adc,7584870707430791416ull}},{{0x40d64,0x40da0,10982039333344430206ull}},{{0x28740,0x28778,367231200934676759ull}}}};
    for(const auto& span:spans){in.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto at=span[0];at<span[1];++at){char c;if(!in.get(c)){error="Projection original source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Projection original source differs";return false;}}
    in.seekg(0x6b6d8-0xf800);std::uint32_t handler=0;
    for(unsigned b=0;b<4;++b){char c;if(!in.get(c)){error="Projection ASL table truncated";return false;}handler|=std::uint32_t(std::uint8_t(c))<<(8*b);}
    if(handler!=0x40d64){error="Projection ASL1C0 handler differs";return false;}
    error.clear();return true;
}
// Native process data representing consumed projection quantities. Original
// 13AB8 writes both the full RAM word and the narrowed lens focal value.
// Fade28740/28760 restores only the lens; never silently recompute RAM78E8C.
inline bool set_native_projection_scale(NativeProcessProjection& p,std::uint16_t scale)noexcept{
    if(!p.known)return false;
    p.focal_word=native_source_focal_word(p.height,scale);p.h_focal=std::uint16_t(p.focal_word);return true;
}
inline bool set_native_projection_asl1c0(NativeProcessProjection& p,std::uint32_t q12)noexcept{
    return set_native_projection_scale(p,native_source_asl_focal_scale(q12));
}
inline bool restore_native_projection_h(NativeProcessProjection& p,std::uint32_t saved)noexcept{
    if(!p.known)return false;
    p.h_focal=std::uint16_t(saved);return true;
}
inline std::uint32_t read_native_projection_h(const NativeProcessProjection& p)noexcept{
    return std::uint32_t(std::int32_t(native_frustum_detail::s16(p.h_focal)));
}
// Windows aspect policy preserves source vertical extent and expands/contracts
// horizontal extent to the actual client ratio. At logical512x410 it matches
// source centered projection scales; no PS1 screen quantization is emulated.
inline bool native_projection_d3d_matrix(const NativeProcessProjection& p,unsigned width,unsigned height,
    float near_plane,float far_clip,Mat4& matrix,std::string& error){
    if(!p.known||!p.width||!p.height||!width||!height||!(near_plane>0)||!(far_clip>near_plane)){
        error="Native D3D projection requires known dimensions and valid clip planes";return false;}
    // H0 is valid source data: triangles collapse at the center. A zero x/y
    // projection is directly representable in D3D; no clamp or refusal needed.
    const auto y=2.f*float(p.h_focal)/float(p.height),x=y*float(height)/float(width),z=far_clip/(far_clip-near_plane);
    matrix={x,0,0,0,0,y,0,0,0,0,z,1,0,0,-near_plane*z,0};error.clear();return true;
}
}
