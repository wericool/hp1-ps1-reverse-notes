#pragma once
#include "native-gameplay-mode-post.h"
#include "native-game-over-check.h"
#include "trop_load.h"
#include "native-title-post.h"
#include <tuple>
namespace hp1native {
class NativePcSession;
struct NativeMainModeDispatch {std::uint32_t enter=0,draw=0,check=0;};
struct NativeMainModeSnapshot {
    bool known=false,awaiting_entry=false;
    std::uint64_t process=0,last_post_ordinal=0,post_calls=0;
    std::uint64_t last_mode8_ordinal=0,mode8_check_calls=0;
    std::uint32_t current=0,next=0;
    NativeMainModeDispatch dispatch;
    std::uint64_t last_title_ordinal=0,title_check_calls=0;
    std::uint64_t last_load_ordinal=0,last_story_ordinal=0;
};
class NativeMainModeProfile {
    bool ready_=false;
    NativeTitlePostProfile title_;
    NativeSoftResetPostProfile post_;
    NativeGameOverCheckProfile game_over_;
    std::array<NativeMainModeDispatch,15> dispatch_{};
    friend bool prepare_native_main_mode(const std::filesystem::path&,NativeMainModeProfile&,std::string&);
    friend bool plan_native_main_mode_post(const NativeMainModeProfile&,const NativeMainModeSnapshot&,const NativeGameplayModePostPlan&,std::uint64_t,NativeMainModeSnapshot&,std::string&);
    friend bool plan_native_main_mode_game_over(const NativeMainModeProfile&,const NativeMainModeSnapshot&,const NativeGameOverCheckPlan&,std::uint64_t,NativeMainModeSnapshot&,std::string&);
    friend bool plan_native_main_mode_title(const NativeMainModeProfile&,const NativeMainModeSnapshot&,const NativeTitlePostReceipt&,std::uint64_t,NativeMainModeSnapshot&,std::string&);
    friend class NativeMainModeOwner;
public:bool ready()const noexcept{return ready_;}
    const auto& dispatch()const noexcept{return dispatch_;}
};
inline bool prepare_native_main_mode(const std::filesystem::path& gam,NativeMainModeProfile& out,std::string& error){
    NativeMainModeProfile next;if(!prepare_native_title_post(gam,next.title_,error)||!prepare_native_soft_reset_post(gam,next.post_,error)||!prepare_native_game_over_check(gam,next.game_over_,error))return false;
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,2>{{{{0x10044,0x224,1357080028073331491ull}},{{0x6af98,0xb4,17453836928045159688ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned j=0;j<span[1];++j){const int c=f.get();if(c<0){error="Main mode source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Main mode source/table differs";return false;}
    }
    const auto word=[&](unsigned a){f.seekg(a-0xf800);std::uint32_t v=0;for(unsigned j=0;j<4;++j)v|=std::uint32_t(std::uint8_t(f.get()))<<(8*j);return v;};
    for(unsigned m=0;m<15;++m)next.dispatch_[m]={word(0x6afd4+4*m),word(0x6b010+4*m),word(0x6af98+4*m)};
    next.ready_=true;out=next;error.clear();return true;
}
// A transaction plan does not confer a mode-entry or child-completion proof.
// The sole live owner is committed only by NativePcSession, after its real
// post children, against the current source CPU ordinal.
inline bool plan_native_main_mode_post(const NativeMainModeProfile& profile,const NativeMainModeSnapshot& before,
    const NativeGameplayModePostPlan& post,std::uint64_t ordinal,NativeMainModeSnapshot& out,std::string& error){
    if(!profile.ready_||!before.known||!before.process||before.awaiting_entry||before.current!=3||
       before.current!=post.before.current||before.next!=post.before.next||!ordinal||ordinal<=std::max(before.last_post_ordinal,before.last_mode8_ordinal)||
       before.post_calls==UINT64_MAX||!post.returned){error="Main mode post needs same active owner/current words and fresh source ordinal";return false;}
    NativeGameplayModePostPlan expected;if(!plan_native_gameplay_mode_post(profile.post_,post.before,expected,error))return false;
    const auto words=[](const NativeGameplayModePostWords& w){return std::tie(w.known,w.fade_complete_known,w.callback,w.requested,w.current,w.next,w.counter,w.controller,w.direction,w.fade_complete);};
    if(words(post.after)!=words(expected.after)||post.return_value!=expected.return_value||post.cleanup!=expected.cleanup||
       post.call_count!=expected.call_count||post.store_count!=expected.store_count||post.after.current>=15){error="Main mode post receipt differs from actual24790 plan";return false;}
    for(unsigned j=0;j<post.call_count;++j)if(std::tie(post.calls[j].pc,post.calls[j].target,post.calls[j].argument)!=std::tie(expected.calls[j].pc,expected.calls[j].target,expected.calls[j].argument)){error="Main mode post child receipt differs";return false;}
    for(unsigned j=0;j<post.store_count;++j)if(std::tie(post.stores[j].pc,post.stores[j].address,post.stores[j].value)!=std::tie(expected.stores[j].pc,expected.stores[j].address,expected.stores[j].value)){error="Main mode post store receipt differs";return false;}
    auto next=before;next.current=post.after.current;next.next=post.after.next;next.awaiting_entry=post.return_value!=0;
    next.dispatch=profile.dispatch_[next.current];next.last_post_ordinal=ordinal;++next.post_calls;
    out=next;error.clear();return true;
}
//2516C's actual775F8/77600 writes join the SAME mode owner. Its read-only
// planner cannot acknowledge mode8 entry or publish a live owner by itself.
inline bool plan_native_main_mode_game_over(const NativeMainModeProfile& source,const NativeMainModeSnapshot& before,
    const NativeGameOverCheckPlan& check,std::uint64_t ordinal,NativeMainModeSnapshot& out,std::string& error){
    if(!source.ready_||!before.known||!before.process||before.awaiting_entry||before.current!=8||
       !check.returned||!check.before.mode_known||check.before.current!=before.current||check.before.next!=before.next||
       !ordinal||ordinal<=std::max(before.last_post_ordinal,before.last_mode8_ordinal)||before.mode8_check_calls==UINT64_MAX){error="Main2516C adoption requires actual entered mode8, same words/process and fresh ordinal";return false;}
    NativeGameOverCheckPlan expected;if(!plan_native_game_over_check(source.game_over_,check.before,expected,error))return false;
    const auto words=[](const NativeGameOverCheckWords& w){return std::tie(w.pad_known,w.selection_known,w.controller_known,w.callback_known,w.clock_known,w.stamp_known,w.fade_complete_known,w.mode_known,w.pad,w.controller,w.callback,w.clock,w.stamp,w.fade_complete,w.current,w.next,w.selection,w.strings,w.strings_known);};
    if(words(check.after)!=words(expected.after)||check.return_value!=expected.return_value||check.effects.size()!=expected.effects.size()){error="Main2516C receipt differs from original control plan";return false;}
    for(unsigned j=0;j<check.effects.size();++j){const auto& a=check.effects[j];const auto& b=expected.effects[j];
        if(std::tie(a.kind,a.pc,a.address,a.value,a.width,a.argument_count,a.arguments,a.string_id)!=std::tie(b.kind,b.pc,b.address,b.value,b.width,b.argument_count,b.arguments,b.string_id)){error="Main2516C effect receipt differs";return false;}}
    auto next=before;next.current=check.after.current;next.next=check.after.next;next.awaiting_entry=check.return_value!=0;
    if(next.current>=15){error="Main2516C mode outside original callback table";return false;}
    next.dispatch=source.dispatch_[next.current];next.last_mode8_ordinal=ordinal;++next.mode8_check_calls;out=next;error.clear();return true;
}
inline bool plan_native_main_mode_title(const NativeMainModeProfile& profile,const NativeMainModeSnapshot& before,
    const NativeTitlePostReceipt& receipt,std::uint64_t ordinal,NativeMainModeSnapshot& out,std::string& error){
    if(!profile.ready()||!before.known||before.awaiting_entry||before.current!=2||!receipt.returned||receipt.child_failed||
       receipt.process!=before.process||receipt.ordinal!=ordinal||!ordinal||ordinal<=before.last_title_ordinal||before.title_check_calls==UINT64_MAX||
       receipt.committed!=receipt.plan.events.size()||receipt.current>=15){error="Main24418 requires actual same-owner returned Title check";return false;}
    NativeTitlePostPlan expected;if(!plan_native_title_post(profile.title_,receipt.before,expected,error))return false;
    if(expected.returned!=receipt.plan.returned||expected.events.size()!=receipt.plan.events.size()||
       (receipt.before.next&&*receipt.before.next!=before.next)){error="Main24418 control plan differs";return false;}
    auto current=before.current,requested=before.next;
    for(std::size_t n=0;n<expected.events.size();++n){const auto& a=expected.events[n];const auto& b=receipt.plan.events[n];
        if(std::tie(a.call,a.pc,a.address,a.value,a.width,a.args)!=std::tie(b.call,b.pc,b.address,b.value,b.width,b.args)){error="Main24418 effects differ";return false;}
        if(!a.call&&a.address==0x775f8)current=a.value;
        if(!a.call&&a.address==0x77600)requested=a.value;
    }
    if(current!=receipt.current||requested!=receipt.next){error="Main24418 result differs from source writes";return false;}
    auto next=before;next.current=receipt.current;next.next=receipt.next;next.awaiting_entry=receipt.plan.returned!=0;
    next.dispatch=profile.dispatch()[next.current];next.last_title_ordinal=ordinal;++next.title_check_calls;out=next;error.clear();return true;
}
class NativeMainModeOwner {
    NativeMainModeSnapshot state_;
    friend class NativePcSession;
    bool birth(const NativeMainModeProfile& source,std::uint64_t process,const SceneFinishSnapshot& finish,std::string& error){
        // Existing qualified gameplay entry only. Front-end/cold Main and
        // other entry callbacks are not silently qualified by this birth.
        if(state_.known||!source.ready_||!process||!finish.known||!finish.returned||finish.mode!=3){error="Main mode owner birth needs actual returned mode3 entry and existing process";return false;}
        NativeMainModeSnapshot next;next.known=true;next.process=process;next.current=next.next=finish.mode;next.dispatch=source.dispatch_[finish.mode];state_=next;error.clear();return true;
    }
public:const NativeMainModeSnapshot& snapshot()const noexcept{return state_;}
};
}
