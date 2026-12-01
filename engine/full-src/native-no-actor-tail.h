#pragma once
#include "levelsetup_prefix.h"
#include <fstream>
namespace hp1native {
class NativeNoActorTailProfile {
    bool ready_=false;
    friend bool prepare_native_no_actor_tail(const std::filesystem::path&,NativeNoActorTailProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_no_actor_tail(const std::filesystem::path& gam,NativeNoActorTailProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x2764c-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0xe8;++n){const int c=f.get();if(c<0){error="NoStep caller truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=10985907679921037079ull){error="NoStep2764C..27734 source differs";return false;}
    NativeNoActorTailProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeNoActorTailReceipt {
    bool begun=false,returned=false,child_failed=false;
    unsigned stage=0;
    std::uint64_t scene=0,ordinal=0,process=0,actor_quantum=0,sequence=0,step_sequence=0,total_calls=0;
    std::uint32_t budget=0,batch=0,next_source_pc=0x276e0;
};
// Original276F0..27720; no actor/play-time effects. Both callers plan this
// on private progress/save copies before publishing the earned source effects.
inline bool plan_native_frame_save_flag(std::uint32_t image,std::uint64_t sequence,
    SelectedProgressImage& raw,const hp1_native::gameplay::ProgressState& typed,
    OwnedSelectedProgressImage& save,std::string& error){
    if(image&1u){
        std::uint32_t word=0;
        for(unsigned b=0;b<4;++b){if(!raw.primary_known[0x560+b]){error="Frame82980 save word unknown";return false;}word|=std::uint32_t(raw.primary[0x560+b])<<(8*b);}
        if(word){
            for(unsigned b=0;b<4;++b){raw.primary[0x560+b]=std::uint8_t(0x8000u>>(8*b));raw.primary_known[0x560+b]=1;}
            raw.last_sequence=sequence;
            if(!observe_selected_progress_image(raw,typed,save,error))return false;
        }
    }
    error.clear();return true;
}
}
