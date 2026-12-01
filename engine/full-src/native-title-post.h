#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <stdexcept>
namespace hp1native {
// Literal24418 scalar control. Children publish only through canonical owners.
struct NativeTitlePostValues {
    std::uint8_t delay=0;std::uint32_t callback=0,clock=0,idle=0,pressed=0,item=0,next=0;
    std::uint32_t fade_done=0,callback_after_fade=0,demo_index=0;
    std::array<std::uint8_t,16> demo_entry{};
};
struct NativeTitlePostEvent {
    bool call=false;std::uint32_t pc=0,address=0,value=0,width=0;
    std::array<std::uint32_t,3> args{};
};
struct NativeTitlePostPlan {std::vector<NativeTitlePostEvent> events;std::uint32_t returned=0;};
inline NativeTitlePostPlan native_title_post_values(const NativeTitlePostValues& w){
    NativeTitlePostPlan p;if(w.delay)return p;
    const auto store=[&](unsigned pc,unsigned at,unsigned v,unsigned width=4){p.events.push_back({false,pc,at,v,width,{}});};
    const auto call=[&](unsigned pc,unsigned at,std::array<std::uint32_t,3> args={}){p.events.push_back({true,pc,at,0,0,args});};
    const auto sound=[&](unsigned scratch,unsigned channel,unsigned volume,unsigned c0,unsigned c1,unsigned kind){
        store(scratch,0x7b5c0,9);store(channel,0x7b5ce,0xffff,2);store(volume,0x7b5d0,127);
        call(c0,0x4cdd0,{0,kind,0x7b5c0});call(c1,0x4cd3c,{0,0x7b5c0,0});
    };
    auto callback=w.callback,item=w.item;
    if(callback){
        call(0x24538,0x28734);
        if(w.fade_done){
            if(w.next==4){
                store(0x24570,0x775f8,4);
                store(0x24584,0x82421,w.demo_entry[4],1);store(0x24590,0x82422,w.demo_entry[8],1);
                store(0x2459c,0x82424,unsigned(w.demo_entry[12])|(unsigned(w.demo_entry[13])<<8),2);
                const auto next=w.demo_index+1;store(0x245a8,0x77b20,next);store(0x245ac,0x82423,w.demo_entry[0],1);
                if(next==5)store(0x245bc,0x77b20,0);
            }else if(w.next==10)store(0x245d4,0x775f8,10);
            else if(item==0){store(0x24614,0x7847c,1);store(0x24630,0x775f8,6);}
            else if(item==1)store(0x24630,0x775f8,5);
            else if(item==2)store(0x24630,0x775f8,12);
            p.returned=1;return p;
        }
    }else if(std::uint32_t(w.clock-w.idle)>=3001){
        store(0x24478,0x7b584,0x6000);store(0x24480,0x77608,w.clock);
        call(0x24484,0x2a2c8,{1,0,0});store(0x24494,0x77600,4);callback=w.callback_after_fade;
    }else if(w.pressed&0x4000){
        store(0x244d8,0x7b584,0x6000);
        store(0x244e4,0x7b5c0,9);store(0x244f0,0x7b5ce,0xffff,2);store(0x244fc,0x7b5d0,127);store(0x24504,0x77608,w.clock);
        call(0x24508,0x4cdd0,{0,1,0x7b5c0});call(0x24514,0x4cd3c,{0,0x7b5c0,0});call(0x2451c,0x2a2c8,{1,0,0});store(0x2452c,0x77600,3);callback=w.callback_after_fade;
    }
    if(callback)return p;
    if((w.pressed&0x10)&&item){
        sound(0x24690,0x2469c,0x246a8,0x246ac,0x246b8,0);
        --item;store(0x246d8,0x77608,w.clock);store(0x246e0,0x78af4,item);
    }
    if((w.pressed&0x40)&&!item){
        sound(0x24728,0x24734,0x24740,0x24744,0x24750,0);
        ++item;store(0x24770,0x77608,w.clock);store(0x24778,0x78af4,item);
    }
    return p;
}
class NativeTitlePostProfile {
    bool ready_=false;
    friend bool prepare_native_title_post(const std::filesystem::path&,NativeTitlePostProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_title_post(const std::filesystem::path& gam,NativeTitlePostProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x24418,0x378,7605966324507056974ull}},{{0x28734,12,7303767697795949522ull}}}}){
        f.seekg(span[0]-0xf800);std::uint64_t h=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=f.get();if(c<0){error="Title24418 truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Title24418/28734 source differs";return false;}
    }
    NativeTitlePostProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeTitlePostWords {
    std::optional<std::uint8_t> delay;
    std::optional<std::uint32_t> callback,clock,idle,pressed,item,next,fade_done,callback_after_fade,demo_index;
    std::optional<std::array<std::uint8_t,16>> demo_entry;
};
inline bool plan_native_title_post(const NativeTitlePostProfile& profile,const NativeTitlePostWords& w,NativeTitlePostPlan& out,std::string& error){
    if(!profile.ready()){error="Title post source not qualified";return false;}
    try{
        const auto read=[&](const auto& value,const char* name){if(!value)throw std::runtime_error(std::string("Title24418 consumed unknown ")+name);return *value;};
        NativeTitlePostValues v;v.delay=read(w.delay,"79454");
        if(!v.delay){
            v.callback=read(w.callback,"789CC");
            if(v.callback){
                v.fade_done=read(w.fade_done,"GP+BD8");
                if(v.fade_done){v.next=read(w.next,"77600");
                    if(v.next==4){v.demo_index=read(w.demo_index,"77B20");v.demo_entry=read(w.demo_entry,"77B24 entry");}
                    else if(v.next!=10)v.item=read(w.item,"78AF4");
                    out=native_title_post_values(v);error.clear();return true;
                }
            }else{
                v.clock=read(w.clock,"78AFC");v.idle=read(w.idle,"77608");
                if(std::uint32_t(v.clock-v.idle)>=3001)v.callback_after_fade=read(w.callback_after_fade,"2A2C8 callback return");
                else{v.pressed=read(w.pressed,"78E38");if(v.pressed&0x4000)v.callback_after_fade=read(w.callback_after_fade,"2A2C8 callback return");}
            }
            const auto callback=v.callback?v.callback:v.callback_after_fade;
            if(!callback){
                v.pressed=read(w.pressed,"78E38");
                if(v.pressed&(0x10|0x40))v.item=read(w.item,"78AF4");
            }
        }
        auto next=native_title_post_values(v);out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
struct NativeTitlePostReceipt {
    bool planned=false,returned=false,child_failed=false;
    std::uint64_t process=0,ordinal=0,sequence=0;std::uint32_t scene=0,current=0,next=0;
    NativeTitlePostWords before;NativeTitlePostPlan plan;std::size_t committed=0;
    unsigned sounds=0,fades=0;
};

}
