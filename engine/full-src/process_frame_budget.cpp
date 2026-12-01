#include "native-ui-tail-stamp.h"
#include "process_frame_budget.h"
#include "front_end_heap.h"
#include "trop_load.h"
#include <array>
#include <fstream>
#include <iterator>
#include <vector>
namespace hp1native {
struct ProcessFrameBudgetAccess {
    static bool ready(const ProcessFrameBudgetProfile& p){return p.ready_;}
    static auto& state(OwnedProcessFrameBudget& p){return p.state_;}
};
namespace {
bool fail(std::string& e,const char* why){e=why;return false;}
bool admit(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,const OwnedProcessFrameBudget& o,std::uint32_t pc,std::string& e){
    const auto& s=o.snapshot();return (ProcessFrameBudgetAccess::ready(p)&&c.observed&&c.source_pc==pc&&c.process_id&&
        s.initialized&&s.process_id==c.process_id&&c.sequence>s.last_sequence&&(!s.main_preparation_open||pc==0x1013c))||fail(e,"Process budget requires qualified source/current process/order");
}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::uint32_t pc){
    const auto at=std::size_t(pc-0xf800);if(at+4>b.size())return 0;
    return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
}
}
bool prepare_process_frame_budget(const std::filesystem::path& path,ProcessFrameBudgetProfile& out,std::string& error){
    FrontEndHeapProfile original;if(!prepare_front_end_heap(path,original,error))return false;
    std::ifstream f(path,std::ios::binary);std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)),{});
    const std::array<std::uint32_t,9> crt{{0x3c020008,0x24428ad4,0x3c030009,0x24638744,0xac400000,0x24420004,0x0043082b,0x1420fffc,0}};
    for(std::size_t i=0;i<crt.size();++i)if(word(b,0x5b2d0+std::uint32_t(i)*4)!=crt[i])return fail(error,"Process budget CRT source differs");
    const std::array<std::uint32_t,8> add{{0x3c020008,0x8c428ae4,0,0x24420100,0x3c010008,0xac228ae4,0x03e00008,0}};
    for(std::size_t i=0;i<add.size();++i)if(word(b,0x4255c+std::uint32_t(i)*4)!=add[i])return fail(error,"Process budget ASL source differs");
    if(word(b,0x54044)!=0x28820101||word(b,0x54074)!=0x2c420201||word(b,0x27648)!=0x24020004)return fail(error,"Process budget signed/unsigned/mode source differs");
    const std::array<std::array<std::uint32_t,2>,7> word167{{
        {{0x76728,0x3c864}},{{0x3c864,0x3c020008}},{{0x3c868,0x2442b584}},
        {{0x3c86c,0x0800f238}},{{0x3ec6c,0xac430000}},{{0x769ec,0x3dac0}},{{0x3dac8,0x8c63b584}}
    }};
    for(const auto& g:word167)if(word(b,g[0])!=g[1])return fail(error,"Process word167 original source differs");
    // Qualified original actor-context handlers; CRT loop above covers the stack prefix and7CCCC.
    {constexpr std::array<std::uint32_t,29> expected{{0x3c050008,0x8ca58a18,0x0,0x10a00017,0x24a6ffff,0x3c040008,0x2484c878,0x61880,0x641821,0x24a5fffe,0x51080,0x441021,0x8c630000,0x8c440000,0x3c020008,0x8c42cccc,0x3c010008,0xac268a18,0x3c010008,0xac258a18,0x24420001,0x3c010008,0xac238a30,0x3c010008,0xac248a28,0x3c010008,0xac22cccc,0x3e00008,0x0}};
     for(std::size_t i=0;i<expected.size();++i)if(word(b,0x37b34+std::uint32_t(i)*4)!=expected[i])return fail(error,"Actor context source differs");}
    {constexpr std::array<std::uint32_t,21> expected{{0x3c050008,0x24a5c878,0x3c030008,0x8c638a18,0x3c040008,0x8c848a28,0x31080,0x24630001,0x451021,0xac440000,0x31080,0x3c040008,0x8c848a30,0x451021,0x3c010008,0xac238a18,0x24630001,0x3c010008,0xac238a18,0x3e00008,0xac440000}};
     for(std::size_t i=0;i<expected.size();++i)if(word(b,0x37c2c+std::uint32_t(i)*4)!=expected[i])return fail(error,"Actor context source differs");}
    static_assert(0x7c878>=0x78ad4&&0x7c89c<=0x88744&&0x7cccc+4<=0x88744,"Actor context process bytes are CRT-cleared");
    {constexpr std::array<std::uint32_t,15> tail{{0x8f821504,0x3c010008,0xac20ccd0,0xaf821508,0x0c004eae,0x240400a0,
        0x8f820000,0,0x00021080,0x00531021,0x8c430000,0x24020001,0x3c010008,0xac22d36c,0x0060f809}};
     for(std::size_t i=0;i<tail.size();++i)if(word(b,0x10108+std::uint32_t(i)*4)!=tail[i])return fail(error,"Main process preparation source differs");
     if(word(b,0x26104)!=0xac20d36c)return fail(error,"Scene reuse fresh store source differs");}
    {constexpr std::array<std::uint32_t,4> begin{{0x8f831504,0x24020100,0xaf8214ec,0xaf8314f8}};
     for(unsigned n=0;n<begin.size();++n)if(word(b,0x101a8+4*n)!=begin[n])return fail(error,"Main frame budget entry source differs");
     if(word(b,0x1934c)!=0xac227b08)return fail(error,"Scene finish texture relocation producer differs");}
    if(word(b,0x77b08)!=0)return fail(error,"Original static texture effect relocation word differs");
    ProcessFrameBudgetProfile qualified;qualified.ready_=true;out=qualified;error.clear();return true;
}
bool initialize_process_frame_budget(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!ProcessFrameBudgetAccess::ready(p)||!c.observed||c.source_pc!=0x5b2d0||!c.process_id||!c.sequence||owner.snapshot().initialized)
        return fail(e,"Process budget initializes once through qualified CRT, never per scene");
    ProcessFrameBudgetSnapshot s;s.initialized=true;s.actor_tail_known=true;s.texture_effect_relocation_known=true;s.process_id=c.process_id;s.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=s;return true;
}
bool stamp_process_main_presentation(const ProcessFrameBudgetProfile& p,const ProcessMainStampCall& c,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c.order,owner,0x10114,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||!c.sample_known||c.order.sequence==UINT64_MAX)return fail(error,"Main stamp requires closed process and actual presentation sample");
    auto next=before;next.main_stamp_known=true;next.main_stamp_78b00=c.presentation_counter_78afc;
    next.main_stamp_sequence=next.last_sequence=c.order.sequence;next.main_preparation_open=true;
    ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool finish_process_main_preparation(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,std::uint64_t projection_sequence,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c,owner,0x1013c,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||!before.main_preparation_open||!before.main_stamp_known||
       before.last_sequence!=before.main_stamp_sequence||projection_sequence<=before.main_stamp_sequence||
       projection_sequence>=c.sequence||c.sequence==UINT64_MAX)return fail(error,"Main fresh flag requires this stamp and intervening projection return");
    auto next=before;next.fresh_known=true;next.fresh_7d36c=1;next.fresh_sequence=next.last_sequence=c.sequence;next.main_preparation_open=false;
    ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool clear_process_scene_reuse_fresh(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c,owner,0x26104,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||c.sequence==UINT64_MAX)return fail(error,"Scene reuse fresh clear requires a closed process boundary");
    auto next=before;next.fresh_known=true;next.fresh_7d36c=0;next.fresh_sequence=next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool finish_process_texture_effect_boot(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c,owner,0x23440,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||c.sequence==UINT64_MAX)return fail(error,"Texture effect return requires a closed same-process boundary");
    auto next=before;next.texture_effect_relocation_known=true;next.texture_effect_relocation_77b08=0;
    next.texture_effect_boot_sequence=next.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool adopt_process_texture_effect_load(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,
    std::uint32_t scene_owner,const SceneFinishSnapshot& finish,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c,owner,0x1934c,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||c.sequence==UINT64_MAX||!scene_owner||scene_owner<=before.texture_effect_load_owner||
       !finish.known||!finish.returned||!finish.generation||finish.source_return!=0x19410||finish.stack_restore!=0x98||finish.next_source_address||
       !finish.sequence||finish.sequence<=before.texture_effect_load_finish_sequence||c.sequence<finish.sequence){
        return fail(error,"Texture flag adoption requires a new returned scene finish and closed same process");
    }
    unsigned stores=0;
    for(const auto& w:finish.writes)if(w.coordinate==0x77b08){
        if(w.pc!=0x1934c||w.width!=4||w.value!=1)return fail(error,"Texture relocation producer is not original1934C");
        ++stores;
    }
    if(stores!=1)return fail(error,"Texture relocation requires exactly one actual scene-finish store");
    auto next=before;next.texture_effect_relocation_known=true;next.texture_effect_relocation_77b08=1;
    next.texture_effect_load_owner=scene_owner;next.texture_effect_load_finish_sequence=finish.sequence;
    next.texture_effect_load_sequence=next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool begin_process_main_frame_loop(const ProcessFrameBudgetProfile& p,const ProcessMainStampCall& c,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(p,c.order,owner,0x101b0,error))return false;
    const auto& before=owner.snapshot();
    if(before.step_open||before.loop_open||!c.sample_known||c.order.sequence==UINT64_MAX)return fail(error,"Main frame entry needs a closed process and sampled presentation counter");
    auto next=before;next.budget=256;next.previous_sample=c.presentation_counter_78afc;
    next.main_loop_entry_sequence=next.last_sequence=c.order.sequence;ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool stamp_process_frame_previous(const ProcessFrameBudgetProfile& source,const ProcessMainStampCall& call,OwnedProcessFrameBudget& owner,std::string& error){
    if(!admit(source,call.order,owner,0x54094,error))return false;
    const auto& old=owner.snapshot();
    if(!call.sample_known||old.step_open||old.loop_open||call.order.sequence==UINT64_MAX){error="UI54094 requires actual sample and same closed process";return false;}
    auto next=old;next.previous_sample=call.presentation_counter_78afc;next.last_sequence=call.order.sequence;
    ProcessFrameBudgetAccess::state(owner)=std::move(next);error.clear();return true;
}
bool initialize_process_native_random(const ProcessFrameBudgetProfile& profile,std::uint64_t process,
    std::uint32_t seed,OwnedProcessFrameBudget& owner,std::string& error){
    const auto& before=owner.snapshot();
    if(!ProcessFrameBudgetAccess::ready(profile)||!before.initialized||!process||before.process_id!=process||
       before.step_open||before.loop_open||before.main_preparation_open||before.native_random.ready)return fail(error,"Native process random requires one explicit seed at fresh closed process boundary");
    auto next=before;seed_native_random(seed,next.native_random);next.native_random_seed=seed;
    ProcessFrameBudgetAccess::state(owner)=next;error.clear();return true;
}
bool next_process_native_random(std::uint64_t process,OwnedProcessFrameBudget& owner,std::uint32_t& out)noexcept{
    const auto& before=owner.snapshot();if(!before.initialized||!process||before.process_id!=process||before.main_preparation_open||!before.native_random.ready)return false;
    auto next=before.native_random;std::uint32_t value=0;if(!next_native_random15(next,value))return false;
    ProcessFrameBudgetAccess::state(owner).native_random=next;out=value;return true;
}
bool produce_process_frame_budget(const ProcessFrameBudgetProfile& p,const ProcessBudgetFrameCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c.order,owner,0x53fec,e))return false;
    if((owner.snapshot().step_open||owner.snapshot().loop_open)||!c.sample_known||!c.control_known)return fail(e,"Process frame requires closed world step and known native clock/control inputs");
    auto s=owner.snapshot();
    if(!c.control_word_77610){
        const auto scaled=(c.current_sample-s.previous_sample)<<7;
        s.budget=s.backlog?s.budget+scaled:256u;
        // Signed SLTI, including high-bit scaled values. Avoid implementation-defined cast.
        s.backlog=((scaled&0x80000000u)||scaled<257u)?0:1;
    }
    if(s.budget>=513u)s.budget=512u;
    s.previous_sample=c.current_sample;s.last_sequence=c.order.sequence;
    ProcessFrameBudgetAccess::state(owner)=s;return true;
}
ProcessBudgetStepResult begin_process_budget_step(const ProcessFrameBudgetProfile& p,const ProcessBudgetStepCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c.order,owner,0x2764c,e)||(owner.snapshot().step_open||owner.snapshot().loop_open)||!c.mode_known||!c.control_known||c.control_word_77610){if(e.empty())e="Process step requires closed budget and known source mode";return ProcessBudgetStepResult::Refused;}
    auto s=owner.snapshot();s.batch_index_known=true;s.batch_index_7ba6c=0;if(c.mode==4)s.budget=256;s.last_sequence=c.order.sequence;s.step_open=s.budget>=256u;s.loop_open=s.step_open;
    ProcessFrameBudgetAccess::state(owner)=s;return s.step_open?ProcessBudgetStepResult::Ready:ProcessBudgetStepResult::NoStep;
}
ProcessBudgetStepResult continue_process_budget_step(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x276d8,e))return ProcessBudgetStepResult::Refused;
    const auto& old=owner.snapshot();if(old.step_open||!old.loop_open||old.budget<256u){e="Process continuation requires returned batch with remaining budget";return ProcessBudgetStepResult::Refused;}
    auto s=old;s.step_open=true;s.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=s;return ProcessBudgetStepResult::Ready;
}
bool increment_process_script_budget(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x4255c,e))return false;
    if(!owner.snapshot().step_open)return fail(e,"ASL135 needs same admitted process world step");
    auto s=owner.snapshot();s.budget+=256u;s.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=s;return true;
}
bool set_process_effect_words_c2(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,
    std::uint32_t word78df8,std::uint32_t word78dfc,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x3977c,e))return false;
    if(!owner.snapshot().step_open||!owner.snapshot().loop_open||!owner.snapshot().actor_tail_known)
        return fail(e,"ASLC2 requires same admitted process actor step and known tail words");
    auto next=owner.snapshot();next.brightness_78df8=word78df8;next.brightness_delta_78dfc=word78dfc;
    next.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool set_process_timer_c3(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,std::uint32_t value,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x39740,e))return false;
    if(!owner.snapshot().step_open||!owner.snapshot().loop_open||!owner.snapshot().actor_tail_known)
        return fail(e,"ASLC3 requires same admitted process actor step and known tail words");
    auto next=owner.snapshot();const auto frames=value>>12;
    if(next.timer_78e0c<frames)next.timer_78e0c=frames;
    next.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool finish_process_budget_step(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,bool returned,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x276b8,e))return false;
    if(!owner.snapshot().step_open||!returned)return fail(e,"Process budget cannot drain before actual world-call batch returns");
    auto s=owner.snapshot();if(s.batch_index_known){++s.batch_index_7ba6c;}s.budget-=256u;s.step_open=false;s.loop_open=s.budget>=256u;s.last_sequence=c.sequence;ProcessFrameBudgetAccess::state(owner)=s;return true;
}
bool finish_process_actor_tail(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,
    std::uint64_t ordinal,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x35edc,e))return false;
    const auto& before=owner.snapshot();
    if(!before.step_open||!before.loop_open||!before.actor_tail_known||
       (!before.actor_tail_visited&&ordinal!=0)||
       (before.actor_tail_visited&&(before.actor_tail_ordinal==UINT64_MAX||ordinal!=before.actor_tail_ordinal+1)))return fail(e,"Actor tail requires same process step/known scalars/next actor pass");
    auto next=before;
    if(next.timer_78e0c){
        const auto timer=next.timer_78e0c;
        // Signed SLTI; high-bit raw words are less than91 and decrement wraps.
        if(!(timer&0x80000000u)&&timer>=91)next.timer_78e0c=90;
        --next.timer_78e0c;
    }
    if(next.brightness_78df8){
        auto& delta=next.brightness_delta_78dfc;
        if(delta&&!(delta&0x80000000u))delta=0xffffff01u;
        auto value=next.brightness_78df8+delta;
        if(value&0x80000000u)value=0;
        if(value>=256)value=255;
        next.brightness_78df8=value;
    }
    next.actor_tail_visited=true;next.actor_tail_ordinal=ordinal;next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;return true;
}

}

namespace hp1native {
bool store_process_asl_word167(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,
    std::uint32_t value,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();if(!admit(p,c,owner,0x3ec6c,e))return false;
    if(!owner.snapshot().step_open||!owner.snapshot().loop_open)return fail(e,"ASL40/167 requires same admitted process actor step");
    auto next=owner.snapshot();next.word_7b584_known=true;next.word_7b584=value;next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool seed_front_end_word_7b584(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();const auto& s=owner.snapshot();
    if(!ProcessFrameBudgetAccess::ready(p)||!c.observed||c.source_pc!=0x25d50||!s.initialized||!c.process_id||s.process_id!=c.process_id||
       c.sequence<=s.last_sequence||s.step_open||s.loop_open)return fail(e,"25D18 word 0x7B584 requires the initialized process at a closed boundary");
    auto next=s;next.word_7b584_known=true;next.word_7b584=0;next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool inherit_process_word167(const ProcessFrameBudgetProfile& p,const OwnedProcessFrameBudget& predecessor,OwnedProcessFrameBudget& owner,std::string& e){
    const auto& before=predecessor.snapshot();const auto& current=owner.snapshot();
    if(!ProcessFrameBudgetAccess::ready(p)||!before.initialized||!current.initialized||!before.process_id||before.process_id!=current.process_id||before.step_open||before.loop_open||current.step_open||current.loop_open||current.word_7b584_known){e="Process word167 continuity requires closed same-process predecessor and unbound destination";return false;}
    auto next=current;next.word_7b584_known=before.word_7b584_known;next.word_7b584=before.word_7b584_known?before.word_7b584:0;
    ProcessFrameBudgetAccess::state(owner)=next;e.clear();return true;
}
bool store_front_end_word_7b584(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,std::uint32_t value,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();const auto& s=owner.snapshot();
    if(!ProcessFrameBudgetAccess::ready(p)||!c.observed||(c.source_pc!=0x1271c&&c.source_pc!=0x1280c&&c.source_pc!=0x24478&&c.source_pc!=0x244d8&&c.source_pc!=0x25d50)||
       !s.initialized||!c.process_id||s.process_id!=c.process_id||c.sequence<=s.last_sequence||s.step_open||s.loop_open)
        return fail(e,"Title word 0x7B584 requires the initialized process at a closed boundary");
    auto next=s;next.word_7b584_known=true;next.word_7b584=value;next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool set_process_motor_words(const ProcessFrameBudgetProfile& p,const ProcessBudgetCall& c,std::uint32_t timer,
    std::uint32_t level,std::uint32_t delta,OwnedProcessFrameBudget& owner,std::string& e){
    e.clear();const auto& s=owner.snapshot();
    if(!ProcessFrameBudgetAccess::ready(p)||!c.observed||(c.source_pc!=0x2b5c8&&c.source_pc!=0x2b698&&c.source_pc!=0x318b8)||(c.source_pc==0x318b8&&(timer||level||delta))||!s.initialized||!s.actor_tail_known||
       !c.process_id||s.process_id!=c.process_id||c.sequence<=s.last_sequence||s.step_open||s.loop_open)
        return fail(e,"Menu motor words require the initialized process at a closed boundary");
    auto next=s;next.timer_78e0c=timer;next.brightness_78df8=level;next.brightness_delta_78dfc=delta;next.last_sequence=c.sequence;
    ProcessFrameBudgetAccess::state(owner)=next;return true;
}
bool read_process_asl_word167(const ProcessFrameBudgetProfile& p,std::uint64_t process,
    const OwnedProcessFrameBudget& owner,std::int32_t& out) noexcept{
    const auto& s=owner.snapshot();if(!ProcessFrameBudgetAccess::ready(p)||!process||!s.initialized||s.process_id!=process||!s.word_7b584_known)return false;
    const auto bits=s.word_7b584;out=bits<0x80000000u?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000ll);return true;
}
}

namespace hp1native {
bool change_process_actor_context(const ProcessFrameBudgetProfile& profile,const ProcessBudgetCall& call,
    bool restore,std::uint32_t& depth,std::uint32_t& camera,std::uint32_t& player,
    OwnedProcessFrameBudget& owner,std::string& error){
    const auto& before=owner.snapshot();
    if(!admit(profile,call,owner,restore?0x37b34:0x37c2c,error)||!before.step_open||!before.loop_open)
        return fail(error,"Actor context requires the current open process step");
    if(restore&&depth==0){error.clear();return true;}
    // Refuse crossings into audio or other owners, including wrapped indices.
    const auto count=before.actor_context_words.size();
    if((restore&&(depth<2||depth>count))||(!restore&&(depth>=count||count-depth<2)))
        return fail(error,"Actor context index leaves qualified7C878 prefix");
    auto next=before;
    if(restore){player=next.actor_context_words[depth-1];camera=next.actor_context_words[depth-2];depth-=2;++next.actor_context_restore_count_7cccc;}
    else{next.actor_context_words[depth]=camera;next.actor_context_words[depth+1]=player;depth+=2;}
    next.last_sequence=call.sequence;ProcessFrameBudgetAccess::state(owner)=std::move(next);error.clear();return true;
}
}
