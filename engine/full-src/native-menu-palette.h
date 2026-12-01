#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>
namespace hp1native {
struct NativeMenuPaletteCall {
    std::uint32_t pc=0,strength=0,palette=0,slot=0;
};
struct NativeMenuPaletteWords {
    std::optional<std::uint8_t> busy;
    std::optional<std::uint32_t> mode,callback,lightning;
};
struct NativeMenuPaletteCallerPlan {
    bool returned=false;unsigned count=0;
    std::array<NativeMenuPaletteCall,2> calls{};
    bool table_read=false;std::uint32_t table_address=0;
};
struct NativeMenuPaletteUpload {
    bool returned=false,direct=false,skipped=false;
    std::uint32_t strength=0,slot=0,palette=0;
    std::array<std::uint16_t,4> rectangle{};
    std::array<std::uint16_t,256> words{};
};
class NativeMenuPaletteProfile {
    bool ready_=false;std::vector<std::uint8_t> data_;
    friend bool prepare_native_menu_palette(const std::filesystem::path&,NativeMenuPaletteProfile&,std::string&);
    friend bool plan_native_menu_palette_caller(const NativeMenuPaletteProfile&,const NativeMenuPaletteWords&,NativeMenuPaletteCallerPlan&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_menu_palette(const std::filesystem::path& gam,NativeMenuPaletteProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Menu palette source unavailable";return false;}
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x12ab4,0x19c,11993573562820096335ull}},{{0x12c50,0x124,574944070538350522ull}}}}){
        if(span[0]<0xf800||span[0]-0xf800+span[1]>bytes.size()){error="Menu palette source truncated";return false;}
        std::uint64_t h=14695981039346656037ull;for(unsigned n=0;n<span[1];++n)h=(h^bytes[span[0]-0xf800+n])*1099511628211ull;
        if(h!=span[2]){error="Menu12C50/12AB4 source differs";return false;}
    }
    NativeMenuPaletteProfile next;next.ready_=true;next.data_=std::move(bytes);out=std::move(next);error.clear();return true;
}
inline bool plan_native_menu_palette_caller(const NativeMenuPaletteProfile& profile,const NativeMenuPaletteWords& w,NativeMenuPaletteCallerPlan& out,std::string& error){
    if(!profile.ready()){error="Menu palette caller source not qualified";return false;}
    const auto fail=[&](const char* why){error=why;return false;};NativeMenuPaletteCallerPlan next;next.returned=true;
    if(!w.busy)return fail("12C50 consumed busy7D40C unknown");
    if(*w.busy){out=next;error.clear();return true;}
    if(!w.mode)return fail("12C50 consumed mode775F8 unknown");
    if(*w.mode!=2&&*w.mode!=11){out=next;error.clear();return true;}
    if(!w.callback)return fail("12C50 consumed callback789CC unknown");
    std::uint32_t first=255,second=255,pc=0x12ca0;
    if(!*w.callback){
        if(!w.lightning)return fail("12C50 consumed lightning7C7DC unknown");
        if(!*w.lightning){out=next;error.clear();return true;}
        if(*w.lightning==255)pc=0x12ce4;
        else{
            const auto index=std::uint32_t(*w.lightning-1);
            if(index&0x80000000u){out=next;error.clear();return true;}
            // Source SLL/addu wrap before the signed-half table read. Static
            // original data are owned bytes;unmapped RAM is not known zero.
            const auto address=std::uint32_t(0x6ac1cu+(index<<2));
            if(address<0xf800||std::uint64_t(address)-0xf800+4>profile.data_.size())return fail("12C50 strength table outside known original data");
            const auto half=[&](unsigned at){const auto j=address-0xf800+at;const auto v=std::uint32_t(profile.data_[j])|(std::uint32_t(profile.data_[j+1])<<8);return v<32768?v:v|0xffff0000u;};
            first=half(0);second=half(2);pc=0x12d34;next.table_read=true;next.table_address=address;
        }
    }
    next.count=2;next.calls={{{pc,first,0x7b610,2},{0x12d5c,second,0x7b810,1}}};out=next;error.clear();return true;
}
inline bool plan_native_menu_palette_upload(const NativeMenuPaletteProfile& profile,const NativeMenuPaletteCall& call,
    const std::array<std::uint8_t,1024>& bytes,const std::array<std::uint8_t,1024>& known,NativeMenuPaletteUpload& out,std::string& error){
    if(!profile.ready()){error="Menu palette leaf source not qualified";return false;}
    NativeMenuPaletteUpload next;next.strength=call.strength;next.slot=call.slot;next.palette=call.palette;next.returned=true;
    if(call.slot!=1&&call.slot!=2){next.skipped=true;out=next;error.clear();return true;}
    const auto base=call.slot==2?0u:512u;const auto expected=call.slot==2?0x7b610u:0x7b810u;
    if(call.palette!=expected){error="12AB4 requires actual source palette binding";return false;}
    next.direct=call.strength==255;next.rectangle={512,std::uint16_t(call.slot==2?250:511),256,1};
    const auto asr=[](std::uint32_t value,unsigned shift){shift&=31;return shift?((value>>shift)|((value&0x80000000u)?(~0u<<(32-shift)):0u)):value;};
    for(unsigned n=0;n<256;++n){const auto at=base+2*n;
        if(known[at]!=1||known[at+1]!=1){error="12AB4 consumed unknown palette word";return false;}
        const auto word=std::uint32_t(bytes[at])|(std::uint32_t(bytes[at+1])<<8);std::uint32_t value=word;
        if(!next.direct){
            const auto r=word&31u,g=(word>>5)&31u,b=(word>>10)&31u;
            if(call.slot==2){const auto blend=[&](unsigned component){return component+asr(31u-2u*component,call.strength);};value=blend(r)+(blend(g)<<5)+(blend(b)<<10);}
            else if(r||g||b)value=(r>>2)+((g>>2)<<5)+((b>>2)<<10);
            // Slot1's all-zero RGB branch preserves the raw STP bit. Slot2
            // and every nonblack quarter-colour drop it through source math.
        }
        next.words[n]=std::uint16_t(value);
    }
    out=next;error.clear();return true;
}
struct NativeMenuPaletteUploadReceipt {bool returned=false;std::uint64_t device=0,fence=0;unsigned words=0;};
struct NativeMenuPaletteFrame {
    bool prepared=false,returned=false,failed=false;
    std::uint64_t process=0,ordinal=0,sequence=0,title_sequence=0,tail_sequence=0;
    std::uint32_t scene=0;unsigned completed=0;
    NativeMenuPaletteWords before;NativeMenuPaletteCallerPlan caller;
    std::array<NativeMenuPaletteUpload,2> uploads{};
    std::array<NativeMenuPaletteUploadReceipt,2> receipts{};
};
}
