#pragma once
#include "native-hud-state.h"
#include "native-screen-effects.h"
#include "native-menu-text.h"
#include <cstring>
namespace hp1native {
// Transfer receipt, copied only for private transactions/retirement. The live
// authority is the current context; a WAD load never manufactures a new image.
struct NativeHudProcessSnapshot {
    bool qualified=false;std::uint64_t process=0,source_fingerprint=0;
    NativeHudStateSnapshot hud;FinuRegion widget,history;
    NativeScreenEffectsState screen_effects;
    NativeMenuPulseState menu_pulse;
    std::array<std::uint32_t,3> selectors{};std::array<bool,3> selectors_known{};
};
class NativeHudProcessDataProfile {
    bool ready_=false;NativeHudProcessSnapshot initial_;
    friend bool prepare_native_hud_process_data(const std::filesystem::path&,NativeHudProcessDataProfile&,std::string&);
    friend bool birth_native_hud_process_data(const NativeHudProcessDataProfile&,std::uint64_t,NativeHudProcessSnapshot&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_hud_process_data(const std::filesystem::path& gam,NativeHudProcessDataProfile& out,std::string& error){
    try{std::ifstream f(gam,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=0x69800)throw std::runtime_error("HUD process executable extent differs");std::vector<std::uint8_t> bytes(0x69800);f.seekg(0);f.read(reinterpret_cast<char*>(bytes.data()),bytes.size());if(!f||std::memcmp(bytes.data(),"PS-X EXE",8))throw std::runtime_error("HUD process executable header differs");
        const auto word=[&](unsigned at){std::uint32_t value=0;for(unsigned j=0;j<4;++j)value|=std::uint32_t(bytes.at(at+j))<<(8*j);return value;};if(word(0x18)!=0x10000||word(0x1c)!=0x69000)throw std::runtime_error("HUD process source load mapping differs");
        const std::array<std::array<std::uint64_t,3>,4> spans{{{{0x78354,0x5c,1284000904169526997ull}},{{0x7831c,0x30,11573569732163983077ull}},{{0x782b8,0x54,3226547028231445980ull}},{{0x783f6,6,15556837164214743357ull}}}};
        std::array<FinuRegion,4> regions;std::uint64_t fingerprint=14695981039346656037ull;
        for(unsigned n=0;n<spans.size();++n){const auto& s=spans[n];if(s[0]<0x10000||s[0]+s[1]>0x79000)throw std::runtime_error("HUD process data outside initialized source image");auto& r=regions[n];r.coordinate=unsigned(s[0]);r.bytes.assign(bytes.begin()+s[0]-0xf800,bytes.begin()+s[0]-0xf800+s[1]);r.known.assign(r.bytes.size(),1);std::uint64_t hash=14695981039346656037ull;for(const auto v:r.bytes){hash=(hash^v)*1099511628211ull;fingerprint=(fingerprint^v)*1099511628211ull;}if(hash!=s[2])throw std::runtime_error("HUD process source data differs");}
        NativeHudProcessDataProfile next;next.initial_.qualified=true;next.initial_.source_fingerprint=fingerprint;next.initial_.hud.local=std::move(regions[0]);
        // VM modes/bytes have their own sole authority. This local projection
        // intentionally cannot supply those overlapping addresses.
        for(unsigned at=0x78374;at<=0x7837c;++at)next.initial_.hud.local.known[at-0x78354]=0;
        next.initial_.widget=std::move(regions[2]);
        NativeScreenEffectsProfile effects;if(!prepare_native_screen_effects(gam,effects,error))return false;
        next.initial_.screen_effects=effects.initial();
        NativeMenuTextProfile menu;if(!prepare_native_menu_text(gam,menu,error))return false;
        next.initial_.menu_pulse=menu.initial();
        // The broad widget backing overlaps the three1FA selector words.
        // Their actual authority is SceneSharedStore,not this widget projection.
        for(unsigned j=0;j<3;++j){next.initial_.selectors[j]=native_finu_detail::read(next.initial_.widget,0x48+4*j,4);next.initial_.selectors_known[j]=true;for(unsigned k=0;k<4;++k)next.initial_.widget.known[0x48+4*j+k]=0;}
        next.initial_.history=std::move(regions[3]);auto& c=next.initial_.hud.controls;const auto r=[&](unsigned at){return native_finu_detail::read(regions[1],at-0x7831c,4);};c.crop_known=c.extent_known=c.colour_known=true;c.crop=r(0x7831c);c.extent=r(0x78330);c.colour=r(0x7833c);for(unsigned j=0;j<4;++j)c.crop_values[j]=r(0x78320+4*j);for(unsigned j=0;j<2;++j)c.extent_values[j]=r(0x78334+4*j);for(unsigned j=0;j<3;++j)c.colour_values[j]=r(0x78340+4*j);c.crop_values_known.fill(true);c.extent_values_known.fill(true);c.colour_values_known.fill(true);next.ready_=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD process data: ")+ex.what();return false;}
}
inline bool birth_native_hud_process_data(const NativeHudProcessDataProfile& profile,std::uint64_t process,NativeHudProcessSnapshot& out,std::string& error){
    if(!profile.ready()||!process||out.qualified){error="HUD process birth needs fresh destination and qualified source/process";return false;}
    auto next=profile.initial_;next.process=process;next.hud.process=process;out=std::move(next);error.clear();return true;
}
}
