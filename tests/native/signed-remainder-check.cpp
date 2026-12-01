#include "recovered_gameplay.h"
#include "signed-remainder-source-oracle.h"
#include <limits>
using namespace hp1_native::gameplay;
static unsigned checks=0;
static void ck(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static bool same(const ActorState& a,const ActorState& b){return a.stack_size==b.stack_size&&a.stack==b.stack&&a.stack_kind==b.stack_kind&&a.stack_script==b.stack_script&&a.cursor==b.cursor&&a.flags==b.flags&&a.locals==b.locals;}
int main(int argc,char** argv){if(argc!=2)return 2;try{
    RemainderOriginal original(argv[1]);std::mt19937 random(0x5841f6);Globals globals;Context context;
    original.reset({});ck(original.read(0x6b7b0)==0x41f20,"actual opcode1F6 table points to whole decoded function");
    const auto* evidence=operation_evidence(0x1f6);ck(evidence&&evidence->original_handler==0x41f20,"native registry has exact original handler");
    unsigned cases=0,negative=0,rawFraction=0;
    for(unsigned trial=0;trial<8192;++trial){
        const std::int32_t lhs[]={2220032,3,-3,3,-3,INT32_MIN,INT32_MAX,0,4097,-4097};
        const std::int32_t rhs[]={12288,2,2,-2,-2,1,INT32_MIN,INT32_MAX,4096,4096};
        const auto left=trial<10?lhs[trial]:signed_word(random()),right=trial<10?rhs[trial]:signed_word(random());
        if(!right||(left==INT32_MIN&&right==-1))continue;
        ActorState actor;actor.stack_size=3;actor.stack[0]=987;actor.stack_kind[0]=ValueKind::ScriptReturn;actor.stack_script[0]=77;
        actor.stack[1]=left;actor.stack[2]=right;actor.flags=random()&~0x12u;const auto before=actor;
        const std::uint32_t program=(trial%2?0x9abc0000u:0u)|0x1f6;
        const auto result=tick({&program,1,0},actor,globals,context,1);
        original.reset({});original.write(0x1c0004,0x1d000c);original.write(0x1d0000,987);original.write(0x1d0004,std::uint32_t(left));original.write(0x1d0008,std::uint32_t(right));
        original.write_events.clear();original.write_ranges.clear();original.r[4]=0x1c0000;original.call(0x41f20);
        ck(result.status==Status::BudgetExceeded&&result.executed==1&&actor.cursor==1,"one command consumes no inline operand or implicit yield");
        ck(actor.stack_size==2&&original.read(0x1c0004)==0x1d0008,"native and original pop two raw integers and push one");
        ck(std::uint32_t(actor.stack[1])==original.read(0x1d0004),"signed raw remainder equals original DIV/MFHI");
        ck(actor.stack_kind[1]==ValueKind::Integer&&actor.stack_script[1]==0&&actor.stack[0]==before.stack[0]&&actor.stack_kind[0]==before.stack_kind[0]&&actor.stack_script[0]==before.stack_script[0],"lower typed return remains intact; result is integer");
        ck(actor.flags==before.flags&&result.random_draw_count==0&&original.random_calls==0,"no actor flag or random effect");
        const std::vector<std::tuple<std::uint32_t,unsigned,std::uint32_t>> writes{{0x1c0004,4,0x1d0008},{0x1c0004,4,0x1d0004},{0x1d0004,4,std::uint32_t(actor.stack[1])},{0x1c0004,4,0x1d0008}};
        ck(original.write_events==writes,"complete ordered source stores have no hidden side effect");
        if(trial==0)ck(actor.stack[1]==8192,"actual movement barrier pair has remainder8192");
        negative+=left<0;rawFraction+=(std::uint32_t(left)&4095u)!=0;++cases;
    }
    for(const auto right:{0,-1}){
        ActorState actor;actor.stack_size=2;actor.stack[0]=right?INT32_MIN:12345;actor.stack[1]=right;const auto before=actor;const std::uint32_t code=0x1f6;
        const auto result=tick({&code,1,0},actor,globals,context,1);
        ck(result.status==Status::ArithmeticTrap&&result.executed==0&&same(actor,before),"zero divisor and MIN/-1 BREAK refuse atomically");
        original.reset({});original.write(0x1c0004,0x1d0008);original.write(0x1d0000,std::uint32_t(before.stack[0]));original.write(0x1d0004,std::uint32_t(right));original.r[4]=0x1c0000;
        original.call(0x41f20,right?0x41f68:0x41f44);
        ck(right?original.read(original.pc)==0x0006000d:original.r[3]==0,"original overflow reaches BREAK6; zero division is observed before its guarded DIV");
    }
    for(unsigned count=0;count<2;++count){ActorState actor;actor.stack_size=count;actor.stack[0]=7;const auto before=actor;const std::uint32_t code=0x1f6;const auto r=tick({&code,1,0},actor,globals,context,1);ck(r.status==Status::StackUnderflow&&r.executed==0&&same(actor,before),"underflow refuses before opcode effects");}
    for(unsigned kind=1;kind<=unsigned(ValueKind::SceneSharedWordReference);++kind)for(unsigned side=0;side<2;++side){ActorState actor;actor.stack_size=2;actor.stack[0]=11;actor.stack[1]=3;actor.stack_kind[side]=ValueKind(kind);actor.stack_script[side]=999;const auto before=actor;const std::uint32_t code=0x1f6;const auto r=tick({&code,1,0},actor,globals,context,1);ck(r.status==Status::BadReference&&r.executed==0&&same(actor,before),"all typed reference kinds refuse in either raw arithmetic operand");}
    ck(cases==8192&&negative>0&&rawFraction>0,"positive/negative and unscaled fractional raw operands covered");
    std::cout<<"SUMMARY checks="<<checks<<" failures=0 original_calls="<<cases<<" negative_dividends="<<negative<<" raw_fractional="<<rawFraction<<" original_instructions="<<original_instructions<<" arithmetic_traps=2 typed_refusals=22\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
