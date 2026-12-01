#pragma once
#include "native-source-visibility.h"
#include "native-screen-effects.h"
namespace hp1native {
class NativeTitleWorldPrefixProfile {
    bool ready_=false;
    friend bool prepare_native_title_world_prefix(const std::filesystem::path&,NativeTitleWorldPrefixProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
    // Empirical platform words:0x24/28/2C are zero in all eight retained
    // original RAM captures (evidence manifest beside sources). This is the
    // explicit native low-kernel contract,not a guessed null actor pose.
    std::array<std::int32_t,3> null_camera_angles()const noexcept{return {0,0,0};}
};
inline bool prepare_native_title_world_prefix(const std::filesystem::path& gam,NativeTitleWorldPrefixProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,3>{{{{0x27028,0x324,4855700042015856565ull}},{{0x1a114,0x690,1074933165591889266ull}},{{0x5fa58,0x28,12840126623263798649ull}}}}){
        f.seekg(span[0]-0xf800);std::uint64_t h=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=f.get();if(c<0){error="Title world prefix source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Title world prefix source differs";return false;}
    }
    NativeTitleWorldPrefixProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeTitleWorldPrefixInput {
    const NativeSourceViewState* view=nullptr;
    ActorInstancePose camera;
    std::array<std::int32_t,3> cached_eye{};
    bool eye_known=false,camera_known=false;std::uint32_t camera_slot=0;
    NativeScreenEffectsInput effects;
    std::array<std::uint8_t,32> inverse{},inverse_known{};
};
struct NativeTitleWorldPrefixPlan {
    bool returned=false;
    NativeScreenEffectsPlan effects;
    SourceCameraView camera;
    std::array<std::uint8_t,32> matrix{},matrix_known{},inverse{},inverse_known{};
    NativeFrustumPlan frustum;
    std::int32_t offset_x=0,offset_y=0;std::uint32_t next_pc=0,next_target=0;
};
inline bool plan_native_title_world_prefix(const NativeTitleWorldPrefixProfile& source,const NativeScreenEffectsProfile& screens,
    const SourceCameraTables& tables,const NativeTitleWorldPrefixInput& in,NativeTitleWorldPrefixPlan& out,std::string& error){
    if(!source.ready()||!in.view||!in.view->known||!in.view->projection.known||!in.eye_known||!in.camera_known||
       !in.effects.mode_known||(in.effects.mode!=2&&in.effects.mode!=6&&in.effects.mode!=13)||!in.effects.control_known||in.effects.control){
        error="27028 menu prefix requires a menu with control0 camera and retained eye";return false;}
    NativeTitleWorldPrefixPlan next;
    if(!plan_native_screen_effects(screens,in.effects,next.effects,error)||
       !prepare_source_camera_view_from_eye(tables,in.camera,in.cached_eye,next.camera,error))return false;
    // Menu modes branch at 2704C and bypass HUD/letterbox/options and all gameplay-only screen paths.
    if(next.effects.packets||next.effects.options_call){error="Title30394 unexpectedly requested gameplay drawing";return false;}
    next.matrix=in.view->view;next.matrix_known=in.view->view_known;next.inverse=in.inverse;next.inverse_known=in.inverse_known;
    const auto put=[](auto& bytes,auto& known,unsigned at,std::uint32_t value,unsigned n){for(unsigned j=0;j<n;++j){bytes[at+j]=std::uint8_t(value>>(8*j));known[at+j]=1;}};
    for(unsigned j=0;j<9;++j)put(next.matrix,next.matrix_known,2*j,std::uint16_t(next.camera.rotation_q12[j]),2);
    //5E2D0 stores signed IR3 as a full word at+16 on the roll path,
    //so its upper half is a real sign extension,not preserved padding.
    if(in.camera.angles_q12[2])put(next.matrix,next.matrix_known,16,std::uint32_t(std::int32_t(next.camera.rotation_q12[8])),4);
    for(unsigned j=0;j<3;++j)put(next.matrix,next.matrix_known,20+4*j,std::uint32_t(next.camera.translation_source[j]),4);
    //13D98 builds the inverse without roll,exactly as the original.
    std::array<std::int16_t,9> inverse;
    if(!native_sdk_rotation_5df44(tables,{native_frustum_detail::s16(0u-native_frustum_detail::sar(std::uint32_t(in.camera.angles_q12[0]),12)),
       native_frustum_detail::s16(0u-native_frustum_detail::sar(std::uint32_t(in.camera.angles_q12[1]),12)),-2048},inverse,error))return false;
    for(unsigned j=0;j<9;++j)put(next.inverse,next.inverse_known,2*j,std::uint16_t(inverse[j]),2);
    for(unsigned j=0;j<3;++j)put(next.inverse,next.inverse_known,20+4*j,std::uint32_t(in.cached_eye[j]),4);
    NativeFrustumInput fi;fi.inverse=next.inverse;fi.inverse_known=next.inverse_known;
    fi.focal_known=true;fi.focal=in.view->projection.focal_word;fi.point_preimage=in.view->points;fi.point_known=in.view->points_known;
    if(!plan_native_source_frustum(fi,next.frustum,error))return false;
    //27310..27324 set fixed source OFX/OFY before the camera-gated map call.
    next.offset_x=256*65536;next.offset_y=205*65536;
    next.next_pc=in.camera_slot?0x2733c:0x27344;next.next_target=in.camera_slot?0x1df98:0x42a48;
    next.returned=true;out=std::move(next);error.clear();return true;
}
struct NativeTitleWorldPrefixReceipt {
    bool returned=false,map_returned=false;
    std::uint64_t process=0,ordinal=0,sequence=0,eye_quantum=0,map_sequence=0;
    std::uint32_t scene=0,camera_slot=0,next_pc=0x2733c,next_target=0x1df98;
    std::uint8_t cooldown_before=0,cooldown_after=0;
    std::array<std::int32_t,3> eye{};
    ActorInstancePose camera;
    std::array<std::uint8_t,32> inverse{},inverse_known{};
    std::array<std::uint32_t,4> bounds{},directions{};
    std::uint32_t fallback=0;unsigned frustum_stores=0;
    bool projection_offsets_known=false;std::int32_t offset_x=0,offset_y=0;
};
}
