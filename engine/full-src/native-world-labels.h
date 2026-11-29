#pragma once
#include "native-source-projection.h"
#include "text_decode.h"
#include <string>
#include <vector>
namespace hp1native {
struct NativeWorldLabel {
    std::int32_t x=0,y=0;std::uint32_t runtime=0,string_id=0;
    std::u16string text;
    std::vector<std::uint16_t> original_glyphs;
    bool original_glyphs_known=false,budget_known=false;std::uint32_t source_budget=0,scene_owner=0;
    bool right_aligned=false; // r607: ASL 0x1EF (0x40928) draws at x - width; 0x1B3/0x1E1 draw at x - width/2
    bool left_aligned=false;  // r607: ASL 0x1EE (0x40858) draws at x
};
struct NativeWorldLabelState {
    bool anchor_known=false,frame_open=false;
    std::uint64_t owner=0,building_update=0,published_update=0,sequence=0,project_calls=0,label_calls=0;
    std::int32_t anchor_x=0,anchor_y=0;
    // Native presentation capacity, NOT the original78AE4 PS1 primitive count.
    static constexpr std::size_t capacity=512;
    std::vector<NativeWorldLabel> pending,visible;
};
inline bool begin_native_world_labels(NativeWorldLabelState& state,std::uint64_t owner,std::uint64_t update)noexcept{
    if(!owner||owner!=state.owner||!state.anchor_known||state.frame_open)return false;
    state.pending.clear();state.frame_open=true;state.building_update=update;return true;
}
inline bool finish_native_world_labels(NativeWorldLabelState& state,std::uint64_t owner,std::uint64_t update)noexcept{
    if(!owner||owner!=state.owner||!state.frame_open||state.building_update!=update)return false;
    state.visible=std::move(state.pending);state.pending.clear();state.frame_open=false;state.published_update=update;return true;
}
// Consumed-number translation of40AE0..40D48. No CPU/register-bank runtime.
// First MVMVA uses high signed16 input and NO translation; second uses low
// signed16 and view translation with sf12. Read MAC low32 then wrap reconstruction.
inline std::array<std::int32_t,2> native_project_world_label(const NativeSourceProjection& view,
    const std::array<std::int32_t,3>& point){
    using namespace native_cell_detail;
    std::array<std::int16_t,3> high{},low{};
    for(unsigned i=0;i<3;++i){const std::int64_t v=point[i],m=v<0?-v:v;
        const auto h=v<0?-(m>>15):m>>15,l=v<0?-(m&32767):m&32767;
        high[i]=s16(std::uint16_t(std::uint64_t(h)));low[i]=s16(std::uint16_t(std::uint64_t(l)));
    }
    NativeSourceProjection projected=view;
    for(unsigned row=0;row<3;++row){std::int64_t hi=0,lo=std::int64_t(s32(view.translation[row]))*4096;
        for(unsigned col=0;col<3;++col){hi+=std::int64_t(view.rotation[3*row+col])*high[col];lo+=std::int64_t(view.rotation[3*row+col])*low[col];}
        projected.translation[row]=(std::uint32_t(hi)<<3)+std::uint32_t(floor12(lo));
    }
    // Source clears the local vertex to zero before RTPS. Its copied template
    // rotation is therefore irrelevant to the consumed screen point, even if
    // poisoned. Finite original tests must qualify that dependency elimination.
    const auto screen=project_native_source_point(projected,{0,0,0});
    const auto floorShift=[](std::int32_t value,unsigned shift){const auto d=std::int32_t(1u<<shift);return value>=0?value/d:-std::int32_t((-std::int64_t(value)+d-1)/d);};
    return {screen.x,floorShift(screen.y,1)+floorShift(screen.y,3)};
}
// r607: ASL 0x208 (0x40A60): after the 406D8 prefixes, a string whose first glyph is 0 or 10 counts as empty (4096), else 0.
inline bool native_world_label_empty(const std::vector<std::uint16_t>& glyphs,bool& empty,std::string& error){
    if(glyphs.empty()){error="World label string unavailable";return false;}
    std::size_t at=0;
    if(glyphs[at]=='#'){at=2;if(at>=glyphs.size()){error="World label # prefix extent";return false;}}
    if(glyphs[at]=='$'){at+=3;if(at>=glyphs.size()){error="World label $ prefix extent";return false;}}
    empty=glyphs[at]==0||glyphs[at]==10;error.clear();return true;
}
// r607: ASL 0x1B2 (0x405EC). '#' skips through 52580 started at BYTE 2 (glyph 1 low byte): count = 1 + every byte read while the
// ctype mask 0x70665 & 0x44 holds, + the first byte that fails; then '$' -> ((s16 g1 - 48) * 10 - 48 + s16 g2) << 12, else 0.
inline bool native_ctype44(std::uint8_t c)noexcept{
    static constexpr std::uint32_t mask[8]={0x00000000u,0x03FF0000u,0x0000007Eu,0x0000007Eu,0x00000000u,0xFFFDFDE0u,0x7FDDFF5Fu,0xFFFFFFF5u};
    return (mask[c>>5]>>(c&31))&1u;
}
inline bool native_world_label_number(const std::vector<std::uint16_t>& glyphs,std::int32_t& out,std::string& error){
    if(glyphs.empty()){error="World label string unavailable";return false;}
    std::size_t at=0;
    if(glyphs[0]=='#'){
        // 0x52580 from byte s+2: count starts 1, ++ per probe, reads the LOW byte of each halfword, stops on non-hex.
        std::size_t count=1,k=1;
        for(;;){
            if(k>=glyphs.size()){error="World label # number extent";return false;}
            const auto value=std::uint8_t(glyphs[k]);++count;++k;
            if(!native_ctype44(value))break;
        }
        at=count;
    }
    if(at>=glyphs.size()){error="World label # prefix extent";return false;}
    if(glyphs[at]!='$'){out=0;error.clear();return true;}
    if(at+2>=glyphs.size()){error="World label $ number extent";return false;}
    const auto s16=[](std::uint16_t v){return std::int32_t(std::int16_t(v));};
    out=std::int32_t(std::uint32_t((s16(glyphs[at+1])-48)*10-48+s16(glyphs[at+2]))<<12);error.clear();return true;
}
inline bool native_world_label_text(const std::vector<std::uint16_t>& glyphs,std::u16string& out,std::string& error){
    if(glyphs.empty()){error="World label string unavailable";return false;}
    std::size_t at=0;
    // Exact406D8 byte arithmetic: for LHU '#',52580 starts at byte+1 (zero),
    // reports2 words. '$' then skips exactly3 words. No speech or color effect.
    if(glyphs[at]=='#'){at=2;if(at>=glyphs.size()){error="World label # prefix extent";return false;}}
    if(glyphs[at]=='$'){at+=3;if(at>=glyphs.size()){error="World label $ prefix extent";return false;}}
    std::u16string next;
    for(;at<glyphs.size()&&glyphs[at];++at){
        // 19704 measurement and 1A070 drawing both skip exactly four u16
        // words at every '#', after the separate 406D8 prefix step above.
        // The block is opaque; interpreting it as hex or displaying it raw
        // leaks controls such as the real M134 ingredient "#$01".
        if(glyphs[at]=='#'){
            if(glyphs.size()-at<4){error="World label inline # control extent";return false;}
            at+=3;continue;
        }
        const auto* metric=hp1_native::text::glyph_metric(glyphs[at],false);
        if(!metric){error="World label unsupported glyph";return false;}
        next.push_back(char16_t(metric->unicode));
    }
    if(at==glyphs.size()){error="World label string lacks NUL";return false;}
    out=std::move(next);error.clear();return true;
}
}
