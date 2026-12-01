#pragma once
#include "native-title-world-tail.h"
#include "native-title-geometry.h"
#include "native-actor-zone-mask.h"
#include "native-title-world-prefix.h"
#include "native-title-backdrop.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>
namespace hp1native {
class NativeTitleDrawProfile {
    bool ready_=false;
    friend bool prepare_native_title_draw(const std::filesystem::path&,NativeTitleDrawProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_title_draw(const std::filesystem::path& gam,NativeTitleDrawProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x26e54-0xf800);
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0x1d4;++n){const int c=file.get();if(c<0){error="Title26E54 source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
    if(hash!=17328571128444453367ull){error="Title26E54 source differs";return false;}
    NativeTitleDrawProfile next;next.ready_=true;out=next;error.clear();return true;
}
enum class NativeTitleDrawPhase {Start,Debug,DebugReset,DebugHud,Controller,UnsupportedSecond,Menu,OptionSecond,Backdrop,Logo,Copyright,World,Done};
enum class NativeTitleDrawOperation {Cheat,DebugPrint,DebugReset,DebugHud,Text,Option,Backdrop,Logo,World};
struct NativeTitleDrawCall {
    NativeTitleDrawOperation operation=NativeTitleDrawOperation::Text;
    std::uint64_t invocation=0,serial=0;
    std::uint32_t pc=0,target=0,string_id=UINT32_MAX;
    unsigned argument_count=0;std::array<std::uint32_t,5> arguments{};
};
struct NativeTitleDrawCursor {
    NativeTitleDrawPhase phase=NativeTitleDrawPhase::Start;
    bool begun=false,awaiting=false,completed=false;
    std::uint64_t invocation=0,serial=0;
    std::optional<NativeTitleDrawCall> pending;
};
struct NativeTitleDrawWords {
    std::optional<std::uint32_t> held,pressed,flags_77620,debug_7ba38,controller,item;
    std::optional<std::uint8_t> delay;
    // Actual language7D350 entries127,128,193,144,135,68. Resampled after
    // each returned child; a plan never assumes its children preserve globals.
    std::array<std::optional<std::uint32_t>,6> strings;
};
struct NativeTitleDrawStore {std::uint32_t pc=0,address=0,value=0,width=0;};
struct NativeTitleDrawStep {
    NativeTitleDrawCursor cursor;std::optional<NativeTitleDrawCall> call;
    std::vector<NativeTitleDrawStore> stores;
};
inline bool advance_native_title_draw(const NativeTitleDrawProfile& profile,const NativeTitleDrawCursor& before,
    const NativeTitleDrawWords& words,std::uint64_t invocation,const std::optional<NativeTitleDrawCall>& returned,
    NativeTitleDrawStep& out,std::string& error){
    if(!profile.ready()||!invocation||before.completed||
       (before.begun&&before.invocation!=invocation)||before.awaiting!=bool(before.pending)||
       before.awaiting!=bool(returned)){error="Title draw needs same invocation and exact pending child return";return false;}
    if(returned){const auto& a=*before.pending;const auto& b=*returned;
        if(a.invocation!=b.invocation||a.serial!=b.serial||a.pc!=b.pc||a.target!=b.target||a.operation!=b.operation||
           a.arguments!=b.arguments||a.argument_count!=b.argument_count||a.string_id!=b.string_id){error="Title draw child return differs";return false;}}
    try{
        NativeTitleDrawStep next;next.cursor=before;auto& c=next.cursor;c.begun=true;c.invocation=invocation;c.awaiting=false;c.pending.reset();
        const auto need=[&](bool known,const char* name){if(!known){error=std::string("Title26E54 consumed unknown ")+name;return false;}return true;};
        const auto call=[&](NativeTitleDrawOperation op,unsigned pc,unsigned target,std::array<std::uint32_t,5> args,unsigned count,unsigned id=UINT32_MAX){
            NativeTitleDrawCall child;child.operation=op;child.pc=pc;child.target=target;child.arguments=args;child.argument_count=count;child.string_id=id;
            child.invocation=invocation;child.serial=++c.serial;c.awaiting=true;c.pending=child;next.call=child;
        };
        const auto text=[&](unsigned slot,unsigned id,unsigned pc,unsigned y){if(!need(bool(words.strings[slot]),"language pointer"))return false;
            call(NativeTitleDrawOperation::Text,pc,0x1a044,{*words.strings[slot],y},2,id);return true;};
        for(unsigned guard=0;guard<16&&!next.call&&!c.completed;++guard){
            switch(c.phase){
            case NativeTitleDrawPhase::Start:{
                if(!need(bool(words.delay),"79454")||!need(bool(words.held),"78D90"))return false;
                if(*words.delay)next.stores.push_back({0x26e6c,0x79454,std::uint8_t(*words.delay-1),1});
                c.phase=NativeTitleDrawPhase::Debug;
                if(*words.held&0xc00u){if(!need(bool(words.pressed),"78E38"))return false;
                    const auto masked=*words.pressed&~0xc00u;next.stores.push_back({0x26e9c,0x78e38,masked,4});
                    if(masked)call(NativeTitleDrawOperation::Cheat,0x26ea8,0x10268,{},1);
                }break;}
            case NativeTitleDrawPhase::Debug:
                if(!need(bool(words.flags_77620),"77620"))return false;
                c.phase=NativeTitleDrawPhase::Controller;
                if(*words.flags_77620&2u){if(!need(bool(words.debug_7ba38),"7BA38"))return false;
                    if(!*words.debug_7ba38){c.phase=NativeTitleDrawPhase::DebugReset;call(NativeTitleDrawOperation::DebugPrint,0x26edc,0x5b508,{0x781ac},1);}}
                break;
            case NativeTitleDrawPhase::DebugReset:c.phase=NativeTitleDrawPhase::DebugHud;call(NativeTitleDrawOperation::DebugReset,0x26eec,0x16f48,{0,55,1},3);break;
            case NativeTitleDrawPhase::DebugHud:c.phase=NativeTitleDrawPhase::Controller;call(NativeTitleDrawOperation::DebugHud,0x26ef4,0x339f8,{},0);break;
            case NativeTitleDrawPhase::Controller:
                if(!need(bool(words.controller),"78DE4"))return false;
                c.phase=NativeTitleDrawPhase::Menu;
                if(*words.controller==0){next.stores.push_back({0x26f34,0x7d304,0,4});c.phase=NativeTitleDrawPhase::UnsupportedSecond;if(!text(0,127,0x26f38,186))return false;}
                else if(*words.controller==1){next.stores.push_back({0x26f74,0x7d304,0,4});c.phase=NativeTitleDrawPhase::Backdrop;if(!text(2,193,0x26f78,191))return false;}
                break;
            case NativeTitleDrawPhase::UnsupportedSecond:c.phase=NativeTitleDrawPhase::Backdrop;if(!text(1,128,0x26f50,202))return false;break;
            case NativeTitleDrawPhase::Menu:{
                if(!need(bool(words.delay),"79454"))return false;
                // Delay was decremented at26E6C in this same call. Only before
                // the first child can that store still be an unpublished plan.
                auto delay=*words.delay;for(const auto& w:next.stores)if(w.address==0x79454)delay=std::uint8_t(w.value);
                c.phase=NativeTitleDrawPhase::Backdrop;
                if(!delay){if(!need(bool(words.item),"78AF4")||!need(bool(words.strings[3]),"language144"))return false;
                    c.phase=NativeTitleDrawPhase::OptionSecond;call(NativeTitleDrawOperation::Option,0x26fb4,0x19f04,{*words.strings[3],186,0,*words.item,400},5,144);}
                break;}
            case NativeTitleDrawPhase::OptionSecond:
                if(!need(bool(words.item),"78AF4")||!need(bool(words.strings[4]),"language135"))return false;
                c.phase=NativeTitleDrawPhase::Backdrop;call(NativeTitleDrawOperation::Option,0x26fd8,0x19f04,{*words.strings[4],206,1,*words.item,400},5,135);break;
            case NativeTitleDrawPhase::Backdrop:c.phase=NativeTitleDrawPhase::Logo;call(NativeTitleDrawOperation::Backdrop,0x26fe0,0x12660,{},0);break;
            case NativeTitleDrawPhase::Logo:c.phase=NativeTitleDrawPhase::Copyright;call(NativeTitleDrawOperation::Logo,0x26ff0,0x169a4,{0,0xfffffe70u,0x800},3);break;
            case NativeTitleDrawPhase::Copyright:c.phase=NativeTitleDrawPhase::World;if(!text(5,68,0x27008,236))return false;break;
            case NativeTitleDrawPhase::World:c.phase=NativeTitleDrawPhase::Done;call(NativeTitleDrawOperation::World,0x27010,0x27028,{},0);break;
            case NativeTitleDrawPhase::Done:c.completed=true;break;
            }
        }
        if(!next.call&&!c.completed){error="Title draw control did not reach a child/return";return false;}
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
struct NativeMenuWorldFrame {
    NativeTitleWorldTailReceipt world_tail;
    NativeTitleGeometryReceipt geometry;
    NativeTitleWorldPrefixReceipt world_prefix;NativeActorZoneMaskReceipt actor_zones;
    bool backdrop_returned=false;
    std::uint64_t backdrop_sequence=0,backdrop_random_before=0,backdrop_random_after=0;
    unsigned backdrop_strips=0;NativeTitleBackdropPlan backdrop;
    std::vector<std::uint32_t> backdrop_commands;
};
struct NativeTitleFrameReceipt : NativeMenuWorldFrame {
    bool begun=false,failed=false,text_returned=false;
    std::uint64_t process=0,ordinal=0,sequence=0;std::uint32_t scene=0;
    NativeTitleDrawCursor cursor;std::optional<NativeTitleDrawCall> pending;
    bool logo_returned=false;std::uint64_t logo_sequence=0;
    unsigned logo_points=0,logo_quads=0,logo_unknown_ir0=0;std::size_t logo_particle_alias=0;
    std::uint16_t logo_focal=0;std::vector<std::uint32_t> logo_commands;
    unsigned labels=0,glyphs=0;std::vector<NativeTitleDrawStore> stores;
};
}
