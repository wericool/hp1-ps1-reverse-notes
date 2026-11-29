#pragma once
#include "native-process-projection.h"
namespace hp1native {
class NativeMainProjectionProfile {
    bool ready_=false;
    friend bool prepare_native_main_projection(const std::filesystem::path&,NativeMainProjectionProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_main_projection(const std::filesystem::path& gam,NativeMainProjectionProfile& out,std::string& error){
    if(!qualify_native_process_projection(gam,error))return false;
    std::ifstream input(gam,std::ios::binary);input.seekg(0x10118-0xf800);
    for(const auto expected:{0x0c004eaeu,0x240400a0u}){
        std::uint32_t word=0;for(unsigned b=0;b<4;++b){char byte;if(!input.get(byte)){error="Main projection caller source truncated";return false;}word|=std::uint32_t(std::uint8_t(byte))<<(8*b);}
        if(word!=expected){error="Main10118 projection caller differs";return false;}
    }
    NativeMainProjectionProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeMainProjectionReceipt {
    bool returned=false;
    std::uint64_t process=0,sequence=0;
    std::uint32_t source_call=0,source_return=0,return_value=0;
    NativeProcessProjection before,after;
};
// Main10118 ->13AB8(160), independently of the later2408C camera call.
// Reuse the recovered kernel; only H and RAM78E8C change. Dimensions and all
// other view/camera fields remain with the existing process owner.
inline bool plan_native_main_projection(const NativeMainProjectionProfile& source,std::uint64_t process,
    std::uint64_t sequence,const NativeProcessProjection& before,NativeMainProjectionReceipt& out,std::string& error){
    if(!source.ready()||!process||!sequence||sequence==UINT64_MAX||!before.known){error="Main projection requires original caller and known current process projection/order";return false;}
    NativeMainProjectionReceipt next;next.process=process;next.sequence=sequence;next.before=next.after=before;
    if(!set_native_projection_scale(next.after,160)){error="Main projection owner unavailable";return false;}
    next.source_call=0x10118;next.source_return=0x10120;next.return_value=next.after.focal_word;next.returned=true;
    out=next;error.clear();return true;
}
}
