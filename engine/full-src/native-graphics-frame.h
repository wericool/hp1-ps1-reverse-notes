#pragma once
#include "native-graphics-layout.h"
#include "native-ordering-frame.h"
namespace hp1native {
class NativeGraphicsFrameProfile {
    bool ready_=false;
    friend bool prepare_native_graphics_frame(const std::filesystem::path&,NativeGraphicsFrameProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_graphics_frame(const std::filesystem::path& gam,NativeGraphicsFrameProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);f.seekg(0x1150c-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<500;++i){const auto b=f.get();if(b<0){error="Graphics frame source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
    if(hash!=3198750878305873731ull){error="Graphics frame source differs";return false;}
    NativeGraphicsFrameProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeGraphicsFrameInput {
    NativeGraphicsLayoutState layout;
    NativeOrderingFrameState ordering;
    unsigned display_index=0;
    bool display_index_known=false,alternate=false;
    // Explicit native platform contract: waits/display/clear calls do not
    // reenter or mutate this owner during the planned CPU continuation.
    bool platform_quiescent_known=false,platform_quiescent=false;
};
struct NativeGraphicsPlatformCall {
    std::uint32_t pc=0,target=0;
    std::array<std::uint32_t,4> arguments{};std::bitset<4> known;
};
struct NativeGraphicsFramePlan {
    NativeGraphicsLayoutState layout;
    NativeOrderingFrameState ordering;
    unsigned display_index=0;
    std::vector<NativeDrawEnvPacketWrite> writes;
    std::vector<NativeGraphicsPlatformCall> platform_calls;
    // One ordered stream: {is_platform_call,index into corresponding vector}.
    // Do not apply all stores before executing the platform requests.
    std::vector<std::pair<bool,unsigned>> events;
};
// Complete game1150C or11630 CPU stores and ordered platform-call requests
// under the explicit quiescent platform contract. No SDK queue/cache effects,
// wait, display switch, clear, frame submission or callback completion is
// fabricated here. Native backend must execute the request protocol in order.
inline bool plan_native_graphics_frame(const NativeGraphicsFrameProfile& profile,const NativeGraphicsFrameInput& in,
    NativeGraphicsFramePlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!profile.ready()||!in.display_index_known||in.display_index>1||!in.platform_quiescent_known||!in.platform_quiescent||
       !in.ordering.index_known||in.ordering.index>1||!in.ordering.current_table_known||
       in.ordering.current_table!=0x7f1a0+4096*in.ordering.index||!in.ordering.tables[in.ordering.index].known.test(1023)){
        return fail("Graphics frame requires authenticated distinct display/OT indices, owned top head and quiescent native platform");
    }
    try {
        NativeGraphicsFramePlan next;next.layout=in.layout;next.ordering=in.ordering;next.display_index=in.display_index^1u;
        const auto read=[&](std::uint32_t address,unsigned n){const auto at=address-NativeGraphicsLayoutState::base;std::uint32_t v=0;
            for(unsigned i=0;i<n;++i){if(at+i>=next.layout.bytes.size()||!next.layout.known.test(at+i)){throw "Graphics frame consumed layout byte unknown";}v|=std::uint32_t(next.layout.bytes[at+i])<<(8*i);}return v;};
        const auto store=[&](std::uint32_t pc,std::uint32_t address,std::uint32_t value){
            const auto at=address-NativeGraphicsLayoutState::base;if(at+4>next.layout.bytes.size()){throw "Graphics frame tag outside owned layout";}
            next.writes.push_back({pc,address,value,4});for(unsigned i=0;i<4;++i){next.layout.bytes[at+i]=std::uint8_t(value>>(8*i));next.layout.known.set(at+i);}
            next.events.emplace_back(false,unsigned(next.writes.size()-1));
        };
        const auto request=[&](std::uint32_t pc,std::uint32_t target,std::uint32_t a0){
            NativeGraphicsPlatformCall call;call.pc=pc;call.target=target;call.arguments[0]=a0;call.known.set(0);next.platform_calls.push_back(call);
            next.events.emplace_back(true,unsigned(next.platform_calls.size()-1));
        };
        next.writes.push_back({in.alternate?0x11654u:0x1151cu,0x7781c,next.display_index,4});
        next.events.emplace_back(false,0);
        if(!in.alternate){request(0x11520,0x5b5f8,0);}
        request(in.alternate?0x11658u:0x11540u,0x593d8,0x78bd0+20*next.display_index);
        if(!in.alternate){const auto environment=0x78c10+92*next.display_index;
            if(read(environment+24,1)){
                request(0x11588,0x58f60,environment);auto& call=next.platform_calls.back();
                for(unsigned i=0;i<3;++i){call.arguments[i+1]=read(environment+25+i,1);call.known.set(i+1);}
            }
        }
        const auto first=0x78bb8+12*next.display_index,second=0x78bf8+12*next.display_index;
        const auto ot_index=in.ordering.index,top_address=in.ordering.current_table+4092;
        auto& head=next.ordering.tables[ot_index].words[1023];
        // Each source read/modify/write preserves only count byte3 of the
        // node, overwriting all unknown link bits. Payloads are not consumed.
        store(in.alternate?0x116a4u:0x115d4u,first,(read(first+3,1)<<24)|(head&0xffffffu));
        head=(head&0xff000000u)|(first&0xffffffu);
        next.writes.push_back({in.alternate?0x116c4u:0x115f4u,top_address,head,4});
        next.events.emplace_back(false,unsigned(next.writes.size()-1));
        store(in.alternate?0x116d8u:0x11608u,second,(read(second+3,1)<<24)|(head&0xffffffu));
        head=(head&0xff000000u)|(second&0xffffffu);
        next.writes.push_back({in.alternate?0x116ecu:0x1161cu,top_address,head,4});
        next.events.emplace_back(false,unsigned(next.writes.size()-1));
        static_assert(std::is_nothrow_move_assignable_v<NativeGraphicsFramePlan>);
        out=std::move(next);error.clear();return true;
    }catch(const char* s){return fail(s);}catch(const std::bad_alloc&){return fail("Graphics frame plan allocation refused before publication");}
}
}
