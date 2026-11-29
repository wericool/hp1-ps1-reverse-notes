#include "scene_loader_entry.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
namespace {
bool fail(std::string& error,const char* text){error=text;return false;}
std::string decimal(std::uint32_t raw,unsigned minimum){
    // %d receives a raw32 value. Avoid implementation-defined unsigned casts.
    const auto value=raw<=0x7fffffffu?std::int64_t(raw):std::int64_t(raw)-0x100000000LL;
    auto digits=std::to_string(value);
    if(digits.size()<minimum){
        if(value<0)digits.insert(1,minimum-digits.size(),'0');
        else digits.insert(0,minimum-digits.size(),'0');
    }
    return digits;
}
}
bool prepare_scene_loader_entry(const std::filesystem::path& gam,SceneLoaderEntryProfile& out,std::string& error){
    error.clear();try {
        std::ifstream file(gam,std::ios::binary);
        if(!file)return fail(error,"Scene loader entry Europe source unavailable");
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
        std::uint64_t hash=14695981039346656037ULL;
        for(auto b:bytes)hash=(hash^b)*1099511628211ULL;
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL)
            return fail(error,"Scene loader entry Europe source differs");
        SceneLoaderEntryProfile next;next.ready_=true;
        std::copy_n(bytes.begin()+0x7797c-0xf800,32,next.template_.begin());
        out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene loader entry source allocation refused");}
}
bool execute_scene_loader_entry(const SceneLoaderEntryProfile& profile,
    const std::array<std::uint32_t,4>& arguments,SceneLoaderEntryResult& out,std::string& error){
    error.clear();
    if(!profile.ready_||arguments[3]>3)
        return fail(error,"Scene loader entry source or retained filename preimage unavailable");
    try {
        SceneLoaderEntryResult next;next.arguments=arguments;next.finu_template=profile.template_;
        const auto put=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value,unsigned width){
            next.writes.push_back({pc,address,value,width});
        };
        put(0x17880,0x78ea8,255,4);put(0x1788c,0x78eb4,0,1);
        put(0x17894,0x78eac,0,2);put(0x1789c,0x78eb9,0,1);
        put(0x178a4,0x789dc,0,4);put(0x178ac,0x789e0,0,4);
        if(arguments[0]==1&&arguments[1]==1&&(arguments[2]==7||arguments[2]==9)){
            next.special_scene=1;put(0x178e8,0x78eb4,1,1);
        }
        constexpr std::array<std::uint32_t,9> pcs{
            0x178f4,0x178f8,0x178fc,0x17900,0x17904,0x17908,0x1790c,0x17910,0x17914};
        constexpr std::array<std::uint32_t,9> addresses{
            0x79180,0x7915c,0x79190,0x7918c,0x79184,0x79170,0x79160,0x79194,0x79174};
        for(std::size_t i=0;i<pcs.size();++i)put(pcs[i],addresses[i],0,4);
        constexpr char kinds[]="LBSI";
        next.filename="T"+decimal(arguments[0],1)+kinds[arguments[3]]+
            decimal(arguments[1],1)+"M"+decimal(arguments[2],3)+".WAD";
        // SP40 has20 bytes before the next source local atSP54. The original
        // has no bound check; native code refuses overflow of that source slot.
        if(next.filename.size()>=20)return fail(error,"Scene loader filename exceeds native source slot");
        out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene loader entry native allocation refused");}
}
}
