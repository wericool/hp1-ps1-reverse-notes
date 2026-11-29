#pragma once
#include "scene_loader_entry.h"
#include "trop_load.h"
#include <fstream>
#include <memory>
#include <iterator>
#include <stdexcept>
namespace hp1native {
class RendererD3D11;
class NativeLoadingBackdropProfile {
    std::shared_ptr<const std::vector<std::uint8_t>> image_;
    friend bool prepare_native_loading_backdrop(const std::filesystem::path&,NativeLoadingBackdropProfile&,std::string&);
    friend bool plan_native_loading_backdrop(const NativeLoadingBackdropProfile&,const struct NativeLoadingBackdropInput&,struct NativeLoadingBackdropPlan&,std::string&);
};
inline bool prepare_native_loading_backdrop(const std::filesystem::path& gam,NativeLoadingBackdropProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Loading backdrop source unavailable";return false;}
    auto bytes=std::make_shared<std::vector<std::uint8_t>>((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());std::uint64_t hash=14695981039346656037ull;for(auto b:*bytes)hash=(hash^b)*1099511628211ull;
    if(bytes->size()!=0x69800||hash!=0x01ac5fbd8197d1c9ull){error="Loading backdrop Europe source differs";return false;}
    NativeLoadingBackdropProfile next;next.image_=std::move(bytes);out=std::move(next);error.clear();return true;
}
struct NativeLoadingBackdropInput {
    std::array<std::uint32_t,3> target{},loaded{}; // primary byte1,byte2,half4;7B604/7B5F8/7D354
    std::array<bool,3> target_known{},loaded_known{};
    std::uint32_t cycle_79444=0,override_79450=0;
    bool cycle_known=false,override_known=false;
};
struct NativeLoadingBackdropFormat {std::uint32_t pc=0,pointer=0;int row=-1;};
struct NativeLoadingBackdropPlan {
    std::uint64_t owner_device=0,owner_revision=0; // filled only by the live renderer factory
    bool known=false;std::string filename;
    std::uint32_t after_cycle=0,after_override=0;
    std::vector<SceneLoaderEntryWrite> writes;
    std::vector<NativeLoadingBackdropFormat> formats;
};
// Entire26120..262D0 CPU selection. Formatting5B808 is a bounded native
// string adapter.11700 file/heap/VRAM work remains a distinct actual caller.
inline bool plan_native_loading_backdrop(const NativeLoadingBackdropProfile& profile,const NativeLoadingBackdropInput& input,NativeLoadingBackdropPlan& out,std::string& error){
    if(!profile.image_||!input.cycle_known){error="Loading backdrop source/cycle79444 unavailable";return false;}
    try{
        const auto& b=*profile.image_;const auto byte=[&](std::uint32_t address){if(address<0x10000||std::uint64_t(address)-0xf800>=b.size())throw std::runtime_error("Loading backdrop immutable data read outside original");return b[address-0xf800];};
        const auto word=[&](std::uint32_t address){std::uint32_t v=0;for(unsigned j=0;j<4;++j)v|=std::uint32_t(byte(address+j))<<(8*j);return v;};
        const auto string=[&](std::uint32_t address){std::string s;for(unsigned j=0;j<64;++j){const auto c=byte(address+j);if(!c)return s;s.push_back(char(c));}throw std::runtime_error("Loading backdrop filename exceeds original64byte local");};
        const auto signed32=[](std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;};
        NativeLoadingBackdropPlan next;next.filename=string(0x78158);next.formats.push_back({0x26144,0x78158,-1});
        for(unsigned row=0;row<49;++row){const auto base=0x77c18+20*row;bool match=true;
            for(unsigned k=0;k<3&&match;++k){if(!input.target_known[k])throw std::runtime_error("Loading backdrop target key unknown");if(input.target[k]>(k==2?65535u:255u))throw std::runtime_error("Loading backdrop target is not its original byte/halfword");match=input.target[k]==byte(base+k);}
            if(!match)continue;
            const auto encoded=byte(base+6);const auto kind=std::uint32_t((std::uint64_t(encoded)*0x51eb851full)>>37);std::uint32_t pointer=0;
            if(kind==2){
                for(unsigned k=0;k<3&&match;++k){if(!input.loaded_known[k])throw std::runtime_error("Loading backdrop previous loaded key unknown");match=input.loaded[k]==byte(base+3+k);}if(!match)continue;pointer=word(base+8);
            }else if(kind==1){if(!input.override_known)throw std::runtime_error("Loading backdrop override79450 unknown");pointer=word(base+(input.override_79450?8u:12u));}
            else{auto cycle=input.cycle_79444;if(signed32(encoded)<signed32(cycle))cycle=1;pointer=word(base+8+4u*(cycle-1u));}
            // The source keeps scanning;the LAST matching record wins.
            next.filename=string(pointer);next.formats.push_back({0x2627c,pointer,int(row)});
        }
        next.after_cycle=input.cycle_79444+1u;next.after_override=0;
        next.writes={{0x2629c,0x79450,0,4},{0x262a4,0x79444,next.after_cycle,4}};next.known=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
struct NativeLoadingBackdropSnapshot {
    bool initialized=false,title_initialized=false,published=false;
    std::uint64_t device=0,revision=0,loads=0,fence=0,title_entries=0;
    std::uint32_t cycle_79444=0,override_79450=0;
    std::string filename;unsigned uploaded_pixels=0;
};
}
