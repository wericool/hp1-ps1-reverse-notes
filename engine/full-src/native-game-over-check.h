#pragma once
#include "native-game-over.h"
#include "native-mode-pad-edges.h"
#include <bitset>
#include <fstream>
#include <stdexcept>
namespace hp1native {
class NativeGameOverCheckProfile {
    bool ready_=false;
    friend bool prepare_native_game_over_check(const std::filesystem::path&,NativeGameOverCheckProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_game_over_check(const std::filesystem::path& gam,NativeGameOverCheckProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x2516c,0x380,1276928737802333370ull}},{{0x279d0,0x20,13366988798606722335ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned j=0;j<span[1];++j){const int c=f.get();if(c<0){error="Game over2516C source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Game over2516C source differs";return false;}
    }
    NativeGameOverCheckProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct NativeGameOverCheckWords {
    bool pad_known=false,selection_known=false,controller_known=false,callback_known=false;
    bool clock_known=false,stamp_known=false,fade_complete_known=false,mode_known=false;
    std::uint32_t pad=0,controller=0,callback=0,clock=0,stamp=0,fade_complete=0,current=0,next=0;
    std::uint8_t selection=0;
    // Actual7D350 table entries127,128,193,150,147, not guessed host pointers.
    std::array<std::uint32_t,5> strings{};std::bitset<5> strings_known;
};
struct NativeGameOverCheckEffect {
    enum class Kind {Store,Call};Kind kind=Kind::Store;
    std::uint32_t pc=0,address=0,value=0;unsigned width=0,argument_count=0;
    std::array<std::uint32_t,13> arguments{};
    std::uint32_t string_id=UINT32_MAX;
};
struct NativeGameOverCheckPlan {
    bool returned=false;std::uint32_t return_value=0;
    NativeGameOverCheckWords before,after;
    std::vector<NativeGameOverCheckEffect> effects;
};
// Entire2516C control/data. Children (glyphs,picture,sound,fade) retain their
// own shared owners. In particular AFTER.callback does not overwrite a real
//2A2C8 child's callback writes. No host countdown or fabricated clock exists.
inline bool plan_native_game_over_check(const NativeGameOverCheckProfile& profile,const NativeGameOverCheckWords& in,
    NativeGameOverCheckPlan& out,std::string& error){
    if(!profile.ready()||!in.pad_known||!in.controller_known||!in.callback_known){error="Game over2516C needs qualified source and actual pad/controller/callback";return false;}
    try{
        NativeGameOverCheckPlan p;p.before=p.after=in;p.effects.reserve(32);
        const auto store=[&](unsigned pc,unsigned at,unsigned value,unsigned width=4){NativeGameOverCheckEffect e;e.pc=pc;e.address=at;e.value=value;e.width=width;p.effects.push_back(e);};
        const auto call=[&](unsigned pc,unsigned target,std::initializer_list<std::uint32_t> args,unsigned id=UINT32_MAX){NativeGameOverCheckEffect e;e.kind=NativeGameOverCheckEffect::Kind::Call;e.pc=pc;e.address=target;e.argument_count=unsigned(args.size());std::copy(args.begin(),args.end(),e.arguments.begin());e.string_id=id;p.effects.push_back(e);};
        const auto selection=[&](){if(!p.after.selection_known)throw std::runtime_error("Game over2516C selection byte unknown");return p.after.selection;};
        const auto clock=[&](){if(!in.clock_known)throw std::runtime_error("Game over2516C clock read unknown");p.after.stamp=in.clock;p.after.stamp_known=true;return in.clock;};
        const auto text=[&](unsigned pc,unsigned slot,unsigned id,unsigned y){if(!in.strings_known[slot])throw std::runtime_error("Game over2516C consumed language pointer unknown");call(pc,0x1a044,{in.strings[slot],y},id);};
        if((in.pad&0x80)&&selection()!=0){
            store(0x251b8,0x7b5c0,9);store(0x251c4,0x7b5ce,0xffffffffu,2);
            p.after.selection=0;store(0x251cc,0x77b78,0,1);store(0x251d4,0x7b5d0,127);store(0x251dc,0x77608,clock());
            call(0x251e0,0x4cdd0,{0,0,0x7b5c0});call(0x251ec,0x4cd3c,{0,0x7b5c0});
        }
        if((in.pad&0x20)&&selection()==0){
            p.after.selection=1;store(0x25238,0x77b78,1,1);store(0x25244,0x7b5c0,9);store(0x25250,0x7b5ce,0xffffffffu,2);
            store(0x2525c,0x7b5d0,127);store(0x25264,0x77608,clock());call(0x25268,0x4cdd0,{0,0,0x7b5c0});call(0x25274,0x4cd3c,{0,0x7b5c0});
        }
        if(in.controller==0){text(0x252b0,0,127,100);text(0x252c8,1,128,120);}
        else if(in.controller==1)text(0x252e8,2,193,100);
        else{
            const bool quit=selection()!=0;if(!in.strings_known[3]||!in.strings_known[4])throw std::runtime_error("Game over2516C option pointers unknown");
            const unsigned left=quit?64:160,right=quit?160:64;
            call(quit?0x2536c:0x25330,0x19d98,{in.strings[3],205,left,left,left,0,120},150);
            call(0x253a0,0x19d98,{in.strings[4],205,right,right,right,0,300},147);
        }
        call(0x253e4,0x11d4c,{16,0,512,256,512,256,0,0,0,0,0,0,128});
        if(!in.callback){
            if(in.pad&0x4000){
                call(0x25418,0x2a2c8,{1});store(0x25438,0x7b5c0,9);store(0x25444,0x7b5ce,0xffffffffu,2);store(0x25450,0x7b5d0,127);
                call(0x25454,0x4cdd0,{0,1,0x7b5c0});call(0x25460,0x4cd3c,{0,0x7b5c0});
            }
        }else{
            if(!in.fade_complete_known)throw std::runtime_error("Game over2516C requires actual28734 result");
            call(0x25470,0x28734,{});
            if(in.fade_complete){const auto selected=selection();
                //2548C leaves v0=1 even for selection bytes other than0/1.
                //Those bytes return1 without changing775F8/77600.
                p.return_value=1;
                if(selected==0){p.after.current=p.after.next=3;p.after.mode_known=true;store(0x254a8,0x775f8,3);store(0x254b0,0x77600,3);p.return_value=1;}
                else if(selected==1){p.after.current=p.after.next=2;p.after.mode_known=true;store(0x254c4,0x775f8,2);store(0x254cc,0x77600,2);call(0x254d0,0x2a2c8,{1});p.return_value=1;}
            }
        }
        p.returned=true;out=std::move(p);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
//279D0 is only the actual13A20 wrapper. No actor/camera return is minted.
inline bool plan_native_game_over_pad_edges(const NativeGameOverCheckProfile& check,const NativeModePadEdgesProfile& source,
    const NativePrimaryInputState& input,const NativePadWords& pad,NativeModePadEdgesReceipt& out,std::string& error){
    if(!check.ready()){error="Game over279D0 source unavailable";return false;}
    NativeModePadEdgesReceipt next;if(!plan_native_mode_pad_edges(source,input,pad,next,error))return false;
    next.source_call=0x279d8;next.source_return=0x279e0;out=next;error.clear();return true;
}
// Preserve source text-call order and full19D98 RGB/right/x arguments while
// adapting ONLY the pointer argument to the existing common-string ID API.
inline bool native_game_over_text_calls(const NativeGameOverCheckPlan& plan,NativeSaveMenuResult& out,std::string& error){
    if(!plan.returned){error="Game over text requires returned2516C plan";return false;}
    NativeSaveMenuResult next;for(const auto& e:plan.effects)if(e.kind==NativeGameOverCheckEffect::Kind::Call&&(e.address==0x1a044||e.address==0x19d98)){
        if(e.string_id==UINT32_MAX){error="Game over text pointer lacks original string binding";return false;}
        NativeSaveMenuCall c;c.pc=e.address;c.a[0]=e.string_id;for(unsigned j=1;j<std::min(e.argument_count,6u);++j)c.a[j]=e.arguments[j];if(e.argument_count==7)c.arg6=e.arguments[6];next.calls.push_back(c);
    }out=std::move(next);error.clear();return true;
}
}
