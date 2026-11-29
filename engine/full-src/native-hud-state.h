#pragma once
#include "native-hud-sprite.h"
#include "recovered_gameplay.h"
#include "selected_save_startup.h"
namespace hp1native {
class NativeHudStateProfile {
    bool ready_=false;
    friend bool prepare_native_hud_state(const std::filesystem::path&,NativeHudStateProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_state(const std::filesystem::path& gam,NativeHudStateProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file){error="HUD state source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,2> spans{{{{0x2d284,0x268,9241824184149132234ull}},{{0x2a984,0x78,12332354457222525600ull}}}};
    for(const auto& s:spans){file.seekg(std::streamoff(s[0]-0xf800));std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto v=file.get();if(v<0){error="HUD state source truncated";return false;}h=(h^std::uint8_t(v))*1099511628211ull;}if(h!=s[2]){error="HUD state source differs";return false;}}
    NativeHudStateProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeHudStateSnapshot {
    bool initialized=false;
    std::uint64_t generation=0,process=0,sequence=0;
    // Only HUD-private scalar bytes. VM panel settings are read/written through
    // Globals::HudPanel below, which remains their sole mutable authority.
    FinuRegion local;
    NativeHudSpriteControls controls;
    std::uint32_t cached_points_7b57c=0;
    std::array<std::uint32_t,4> counters_79460{};
};
struct NativeHudStatePlan {
    NativeHudStateSnapshot state;
    hp1_native::gameplay::Globals::HudPanel panel;
    std::vector<FinuWrite> writes;
};
namespace native_hud_state_detail {
inline bool panel_offset(unsigned offset){return offset==0xd14||(offset>=0xd7c&&offset<=0xd84);}
inline std::uint32_t read(const NativeHudStatePlan& plan,unsigned offset,unsigned width){
    if(offset==0xd14&&width==2)return plan.panel.flags;
    if(offset>=0xd7c&&offset<=0xd80&&!(offset&1u)&&width==2)return plan.panel.mode[(offset-0xd7c)/2];
    if(offset>=0xd82&&offset<=0xd84&&width==1)return plan.panel.bytes[offset-0xd82];
    if(panel_offset(offset))throw std::runtime_error("HUD panel access width/offset differs");
    return native_finu_detail::read(plan.state.local,0x775f8ull+offset-plan.state.local.coordinate,width);
}
inline void put(NativeHudStatePlan& plan,unsigned pc,unsigned offset,std::uint32_t value,unsigned width){
    if(offset==0xd14&&width==2)plan.panel.flags=std::uint16_t(value);
    else if(offset>=0xd7c&&offset<=0xd80&&!(offset&1u)&&width==2)plan.panel.mode[(offset-0xd7c)/2]=std::uint16_t(value);
    else if(offset>=0xd82&&offset<=0xd84&&width==1)plan.panel.bytes[offset-0xd82]=std::uint8_t(value);
    else{if(panel_offset(offset))throw std::runtime_error("HUD panel store width/offset differs");native_finu_detail::put(plan.state.local,0x775f8ull+offset-plan.state.local.coordinate,value,width,pc,plan.writes);return;}
    plan.writes.push_back({pc,0x775f8u+offset,value,width});
}
inline std::uint32_t progress(const SelectedProgressImage& p,unsigned coordinate,unsigned width){
    if(coordinate<0x82420||std::uint64_t(coordinate)+width>0x82420ull+p.primary.size()){throw std::runtime_error("HUD progress read outside actual primary owner");}
    const auto at=coordinate-0x82420;std::uint32_t value=0;for(unsigned j=0;j<width;++j){if(!p.primary_known.test(at+j))throw std::runtime_error("HUD consumed progress byte unknown");value|=std::uint32_t(p.primary[at+j])<<(8*j);}return value;
}
inline void hide(NativeHudStatePlan& plan,std::uint32_t argument,std::uint32_t meter,std::uint32_t runtime){
    if(!argument||(!meter&&!runtime)){put(plan,0x2d2b8,0xd5e,0,2);put(plan,0x2d2bc,0xd60,16,1);}
    for(unsigned n=0;n<11;++n){put(plan,0x2d2e4,0xd88+2*n,80,2);put(plan,0x2d2f8,0xda0+n,16,1);put(plan,0x2d304,0xdac+n,0,1);}
}
inline void spell(NativeHudStatePlan& plan,const SelectedProgressImage& p,std::uint32_t selected){
    put(plan,0x2d31c,0xd6c,64,4);const auto index=(selected>>12)-1;std::uint32_t bit=0;
    if(index==0)bit=progress(p,0x826a7,1)&128u;else if(index<=3)bit=progress(p,0x826a8,1)&(1u<<(index-1));else return;
    if(bit)put(plan,0x2d398,0xd6c,0,4);
}
}
inline bool plan_native_hud_boot(const NativeHudStateProfile& profile,const NativeHudStateSnapshot& before,
    const hp1_native::gameplay::Globals::HudPanel& panel,const SelectedProgressImage& progress,
    std::uint32_t selected,bool selected_known,std::uint64_t generation,std::uint64_t process,std::uint64_t sequence,
    NativeHudStatePlan& out,std::string& error){
    if(!profile.ready()||!generation||!process||!sequence||!selected_known){error="HUD boot requires qualified source and actual process7B584 producer";return false;}
    try{using namespace native_hud_state_detail;NativeHudStatePlan next;next.state=before;next.panel=panel;
        if(next.state.local.bytes.empty()){next.state.local.coordinate=0x78354;next.state.local.bytes.resize(0x5c);next.state.local.known.assign(0x5c,0);}
        if(next.state.local.coordinate!=0x78354||next.state.local.bytes.size()!=0x5c||next.state.local.known.size()!=0x5c)throw std::runtime_error("HUD private scalar backing differs");
        const auto global=[&](unsigned pc,unsigned at,std::uint32_t value){next.writes.push_back({pc,at,value,4});};
        next.state.controls.crop_known=next.state.controls.extent_known=next.state.controls.colour_known=true;next.state.controls.crop=next.state.controls.extent=next.state.controls.colour=0;
        global(0x2a9a4,0x7831c,0);global(0x2a9c8,0x78330,0);global(0x2a9f0,0x7833c,0);
        const auto rank=std::min(8u,native_hud_state_detail::progress(progress,0x82980,4)>>12);put(next,0x2d420,0xd5c,1+52*(8-rank)/8,1);
        global(0x2d42c,0x7b580,0x1000);global(0x2d438,0x7c874,0);global(0x2d440,0x7ba88,0);next.panel.meter_7b554=0;global(0x2d448,0x7b554,0);
        put(next,0x2d44c,0xd82,0,1);put(next,0x2d450,0xd83,0,1);put(next,0x2d454,0xd84,0,1);put(next,0x2d458,0xd14,0x1100,2);hide(next,0,0,0);
        const auto points=native_hud_state_detail::progress(progress,0x827f8,4);const auto count_coordinate=std::uint32_t(0x811a0u+0x1668u+4u*((selected>>12)-1u));
        for(unsigned n=0;n<4;++n){next.state.counters_79460[n]=0;global(0x2d474+4*n,0x79460+4*n,0);}
        put(next,0x2d484,0xd7c,0,2);put(next,0x2d488,0xd7e,0,2);put(next,0x2d48c,0xd80,0,2);put(next,0x2d490,0xd70,64,4);put(next,0x2d494,0xd74,64,4);
        next.state.cached_points_7b57c=points;global(0x2d4ac,0x7b57c,points);
        const auto beans=std::uint32_t(std::int32_t(std::int8_t(native_hud_state_detail::progress(progress,0x8249c,1))))<<12;const auto count=native_hud_state_detail::progress(progress,count_coordinate,4);
        put(next,0x2d4bc,0xd68,beans,4);put(next,0x2d4c0,0xd64,count,4);spell(next,progress,selected);global(0x2d4d8,0x7c844,0);global(0x2d4e0,0x7ba74,0);
        next.state.initialized=true;next.state.generation=generation;next.state.process=process;next.state.sequence=sequence;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD boot transaction: ")+ex.what();return false;}
}
}
