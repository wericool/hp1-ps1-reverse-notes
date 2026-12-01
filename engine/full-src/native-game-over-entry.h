#pragma once
#include "native-game-over.h"
#include <filesystem>
#include <fstream>
#include <vector>
namespace hp1native {
class NativeGameOverEntryProfile {
    bool ready_=false;
    friend bool prepare_native_game_over_entry(const std::filesystem::path&,NativeGameOverEntryProfile&,std::string&);
public: bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_game_over_entry(const std::filesystem::path& gam,NativeGameOverEntryProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x269c4-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned pc=0x269c4;pc<0x26aac;++pc){const int c=file.get();if(c<0){error="Game over269C4 source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=13900923025381648691ull){error="Game over269C4 source differs";return false;}
    file.seekg(0x78174-0xf800);
    for(char c:std::string("GAMEOVER.IMG\0",13))if(file.get()!=c){error="Game over269C4 filename differs";return false;}
    NativeGameOverEntryProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeGameOverEntryEffect {
    enum class Kind {Store,Call};
    Kind kind=Kind::Store;
    std::uint32_t pc=0,address=0,value=0;
    unsigned width=0,argument_count=0;
    std::uint8_t known_bytes=0;
    std::array<std::uint32_t,5> arguments{};
};
struct NativeGameOverEntryPlan {
    bool returned=false;
    SelectedProgressImage restored;
    std::vector<NativeGameOverEntryEffect> effects;
};
// Control/data composition of269C4. Child execution is separate: loader_value
// is the actual17754 return, and clock is the78AFC read AFTER2A2C8. This plan
// cannot confer GPU admission, a scene lifetime or a completed child receipt.
inline bool plan_native_game_over_entry(const NativeGameOverEntryProfile& profile,
    const SelectedProgressImage& image,bool children_known,std::uint32_t loader_value,std::uint32_t clock,
    NativeGameOverEntryPlan& out,std::string& error){
    if(!profile.ready()||!children_known){error="Game over269C4 requires source and observed child outputs";return false;}
    NativeGameOverEntryPlan next;next.restored=image;
    if(!native_game_over_restore_269c4(next.restored,error))return false;
    const auto word=[](const auto& bytes,unsigned at){std::uint32_t v=0;for(unsigned j=0;j<4;++j)v|=std::uint32_t(bytes[at+j])<<(8*j);return v;};
    const auto store=[&](unsigned pc,unsigned at,unsigned value,unsigned width=4,std::uint8_t known=15){NativeGameOverEntryEffect e;e.pc=pc;e.address=at;e.value=value;e.width=width;e.known_bytes=known&((1u<<width)-1u);next.effects.push_back(e);};
    const auto call=[&](unsigned pc,unsigned target,std::initializer_list<std::uint32_t> args){NativeGameOverEntryEffect e;e.kind=NativeGameOverEntryEffect::Kind::Call;e.pc=pc;e.address=target;e.argument_count=unsigned(args.size());std::copy(args.begin(),args.end(),e.arguments.begin());next.effects.push_back(e);};
    // Keep the source's copy-store order and transient play-time overwrite.
    // Opaque unknown bytes stay unknown in both the journal and output image.
    for(unsigned at=0;at<0x580;at+=16)for(unsigned j=0;j<4;++j){
        std::uint8_t known=0;for(unsigned b=0;b<4;++b)if(image.backup_known[at+4*j+b])known|=1u<<b;
        store(0x269f4+4*j,0x82420+at+4*j,word(image.backup,at+4*j),4,known);
    }
    store(0x26a28,0x8298c,word(image.primary,0x56c));
    if(word(image.backup,0x560)<0x6000u)store(0x26a30,0x82980,0x6000);
    store(0x26a40,0x77b78,0,1);
    call(0x26a44,0x111cc,{0x77808});
    call(0x26a64,0x11c44,{0x78174,512,256,512,256});
    call(0x26a78,0x17754,{0,0,999,3});
    store(0x26a84,0x78ae0,loader_value);
    call(0x26a88,0x2a2c8,{2});
    store(0x26aa0,0x77608,clock);
    next.returned=true;out=std::move(next);error.clear();return true;
}
}
