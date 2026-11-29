#include "levelsetup_firstyield.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
namespace hp1native {
struct LevelSetupFirstYieldAccess {
    static bool ready(const LevelSetupFirstYieldProfile& p){return p.ready_;}
    static const auto& source(const LevelSetupFirstYieldProfile& p){return p.source_;}
    static const auto& arena(const LevelSetupFirstYieldProfile& p){return p.arena_;}
    static auto owner(const LevelSetupFirstYieldProfile& p){return p.owner_;}
    static auto script(const LevelSetupFirstYieldProfile& p){return p.script_;}
    static const auto& selectors(const LevelSetupFirstYieldProfile& p){return p.selectors_;}
    static const auto& stores(const LevelSetupFirstYieldProfile& p){return p.stores_;}
    static auto& shared(OwnedLevelSetupSharedWords& w){return w.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::int32_t signed_word(std::uint32_t v){std::int32_t s;std::memcpy(&s,&v,4);return s;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
constexpr std::array<unsigned,8> starts{0x24,0xC0,0x160,0x1FC,0x298,0x334,0x3D0,0x46C};
bool shape(const CastleHubLevelRecords& l,unsigned script){
    if(script>=l.scripts.size()){return false;}const auto& b=l.scripts[script];
    if(b.payload.size!=0x7FC||b.words.size()!=0x7FC/4||b.payload.offset>l.dpsx.size()||b.payload.size>l.dpsx.size()-b.payload.offset){return false;}
    for(unsigned i=0;i<b.words.size();++i){if(b.words[i]!=word(l.dpsx.data()+b.payload.offset+i*4)){return false;}}
    std::uint64_t helper=14695981039346656037ULL,tail=helper;
    for(unsigned i=0x24;i<0x680;++i){
        bool operand=false;for(auto start:starts){operand|=i>=start+4&&i<start+8;}
        helper=(helper^(operand?0:l.dpsx[b.payload.offset+i]))*1099511628211ULL;
    }
    for(unsigned i=0x778;i<0x7D0;++i){tail=(tail^l.dpsx[b.payload.offset+i])*1099511628211ULL;}
    return helper==0x29A88499E1B8216BULL&&tail==0xEC4B1D58EB8892AAULL;
}
bool carrier(const CastleHubLevelRecords& l,unsigned owner,unsigned script){
    if(owner>=l.actors.size()||script>=l.scripts.size()){return false;}
    const auto& a=l.actors[owner];const auto& b=l.scripts[script];
    return a.script_index==script&&a.entry_byte_offset==0x680&&a.entry_offset==b.payload.offset+0x680&&
        a.offset<=l.dpsx.size()&&64<=l.dpsx.size()-a.offset&&std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)&&
        word(a.raw.data()+24)==a.entry_offset&&a.locals==2&&word(a.raw.data()+36)==2&&
        !a.triggers&&!a.collision_flags&&!a.collision_bones&&!a.flags&&a.wait==127&&
        !word(a.raw.data()+40)&&!word(a.raw.data()+44)&&!word(a.raw.data()+48)&&word(a.raw.data()+60)==0x007F0000u;
}
}
bool prepare_levelsetup_firstyield(const std::filesystem::path& gam,const CastleHubLevelRecords& l,LevelSetupFirstYieldProfile& out,std::string& e){
    e.clear();LevelSetupTemplateProfile prior;if(!prepare_levelsetup_template(gam,l,prior,e)){return false;}
    try{
        LevelSetupFirstYieldProfile p;unsigned scripts=0,owners=0;
        for(unsigned i=0;i<l.scripts.size();++i){const auto& b=l.scripts[i];const char name[]="LevelSetup";
            if(b.payload.size>=sizeof(name)&&std::equal(name,name+sizeof(name),l.dpsx.begin()+b.payload.offset)){++scripts;p.script_=i;}}
        for(unsigned i=0;i<l.actors.size();++i){if(l.actors[i].script_index==p.script_){++owners;p.owner_=i;}}
        if(scripts!=1||owners!=1||!shape(l,p.script_)||!carrier(l,p.owner_,p.script_)){return fail(e,"LevelSetup firstyield own source/carrier differs");}
        const auto& w=l.scripts[p.script_].words;
        // Compile the qualified straight-line helper expressions into ordered
        // native stores. This parser never executes unqualified ASL or MIPS.
        struct Token {bool address=false;unsigned buffer=0;std::uint32_t raw=0;};
        for(unsigned helper=0;helper<8;++helper){
            const auto start=starts[helper],end=helper==7?0x514:starts[helper+1];
            if(w[start/4]!=0xD2||w[start/4+2]!=0x10041){return fail(e,"LevelSetup selector assignment differs");}
            const auto selector=w[start/4+1];if(selector!=0xFFFFFFFFu&&selector>4){return fail(e,"LevelSetup selector data differs");}
            p.selectors_[helper]=selector;std::array<Token,4> stack{};unsigned depth=0,writes=0;
            for(unsigned at=start+12;at<end;at+=4){
                const auto raw=w[at/4],op=raw&65535;const auto high=raw>>16;
                const auto immediate=(high&0x8000u)?(high|0xFFFF0000u):high;
                if(op==6||op==4||op==0x44||op==0x45){
                    if(depth==stack.size()){return fail(e,"LevelSetup helper compile depth differs");}
                    Token value;
                    if(op==6){value.address=true;if(high==0x2C){value.buffer=0;}else if(high==0x31){value.buffer=1;}else if(high==0x32){value.buffer=2;}else{return fail(e,"LevelSetup helper buffer operand differs");}}
                    else if(op==4){if(high!=1){return fail(e,"LevelSetup helper local operand differs");}value.raw=selector;}
                    else if(op==0x44){value.raw=immediate;}
                    else{at+=4;if(at>=end){return fail(e,"LevelSetup helper inline operand absent");}value.raw=w[at/4];}
                    stack[depth++]=value;
                }else if(op==0x49){
                    if(depth<2||!stack[depth-2].address||stack[depth-1].address){return fail(e,"LevelSetup helper address add differs");}
                    const auto value=stack[--depth].raw;stack[depth-1].raw+=value;
                }else if(op==0x46){
                    if(!depth||stack[depth-1].address){return fail(e,"LevelSetup helper negation differs");}stack[depth-1].raw=0u-stack[depth-1].raw;
                }else if(op==0x1B0){
                    if(depth!=2||!stack[0].address||stack[1].address||stack[0].raw%0x1000||stack[0].raw/0x1000>=17||writes>=6){return fail(e,"LevelSetup helper store expression differs");}
                    p.stores_[helper][writes++]={stack[0].buffer,stack[0].raw/0x1000,stack[1].raw};depth=0;
                }else if(op==0xB2){if(depth||writes!=6||at+4!=end){return fail(e,"LevelSetup helper return differs");}}
                else{return fail(e,"LevelSetup helper operation differs");}
            }
            if(writes!=6){return fail(e,"LevelSetup helper store count differs");}
        }
        if(!prepare_word_arena(gam,p.arena_,e)){return false;}p.source_=l;p.ready_=true;out=std::move(p);return true;
    }catch(const std::bad_alloc&){return fail(e,"LevelSetup firstyield profile allocation refused");}
}
bool execute_levelsetup_firstyield(const LevelSetupFirstYieldProfile& p,const CastleHubLevelRecords& l,
    const LevelSetupFirstYieldCall& c,const LevelSetupTemplateResult& prior,const LevelSetupGlobal0& g0,
    ActorInstance& actor,hp1_native::gameplay::ActorState& frame,const OwnedSelectedProgressImage& image,
    const hp1_native::gameplay::ProgressState& progress,hp1_native::gameplay::Globals& globals,
    OwnedWordArena& arena,OwnedLevelSetupSharedWords& shared,LevelSetupTables& tables,LevelSetupFirstYieldResult& out,std::string& e){
    using namespace hp1_native::gameplay;e.clear();const auto owner=LevelSetupFirstYieldAccess::owner(p),script=LevelSetupFirstYieldAccess::script(p);
    if(!LevelSetupFirstYieldAccess::ready(p)||l.dpsx!=LevelSetupFirstYieldAccess::source(p).dpsx||!shape(l,script)||!carrier(l,owner,script)){
        return fail(e,"LevelSetup firstyield current own source differs");}
    if(!c.observed||c.source_byte!=0x778||c.owner.actor_id!=std::int32_t(owner)||!c.owner.lifetime||!c.owner.source_identity||
        (shared.snapshot().generation&&shared.snapshot().generation!=c.arena_generation)||
        !c.sequence||c.sequence>std::numeric_limits<std::uint64_t>::max()-64||!c.arena_generation||c.arena_generation!=arena.snapshot().generation||
        !g0.known||g0.producer.actor_id!=c.owner.actor_id||g0.producer.lifetime!=c.owner.lifetime||g0.producer.source_identity!=c.owner.source_identity||
        prior.source_next!=0x778||prior.kernel_calls!=12||prior.sequence!=g0.sequence||c.sequence<=prior.sequence||
        globals.values[0]!=signed_word(g0.raw_coordinate)||
        c.sequence<=arena.snapshot().last_sequence||c.sequence<=shared.snapshot().last_sequence||c.sequence<=tables.sequence){
        return fail(e,"LevelSetup firstyield producer/owner/arena/order differs");}
    if(actor.actor_id!=c.owner.actor_id||actor.entry.script_index!=script||actor.entry.word_offset!=0x680/4||
        actor.entry.dpsx_offset!=l.scripts[script].payload.offset+0x680||!actor.normal_defaults_initialized||
        actor.construction_pool!=ActorInstance::ConstructionPool::Normal||actor.locals.size()!=2||actor.map_locals_raw!=2||
        actor.allocation_word_count!=22||actor.opaque_extra_raw||actor.trigger_count_raw||actor.collision_words_raw||
        actor.collision_extra_descriptor_present||!actor.triggers.empty()||!actor.collision_extra_words.empty()||
        frame.local_count!=2||frame.stack_size||frame.cursor!=0x778/4||frame.wait||actor.wait||
        frame.flags!=actor.flags_9c||frame.flags_a0!=actor.flags_a0||(frame.flags&0x12)||
        frame.locals[0]!=actor.locals[0]||frame.locals[1]!=actor.locals[1]){return fail(e,"LevelSetup firstyield current frame/storage differs");}
    const auto& save=image.snapshot();
    if(!progress.ready||!save.observed||!save.generation||save.last_sequence>=c.sequence||
        !save.primary_known[0x59+25]||!save.primary_known[0x275+100/8]||
        save.primary[0x59+25]!=std::uint8_t(progress.scalars[25])||save.primary[0x275+100/8]!=progress.general_bits[100/8]){
        return fail(e,"LevelSetup firstyield selected progression aliases unknown/differ");}
    try{
        auto heap=arena;auto state=frame;auto next_globals=globals;LevelSetupTables t;LevelSetupFirstYieldResult result;
        auto words=shared.snapshot();words.generation=c.arena_generation;words.field89_known=true;words.raw_7c6e4=0;
        std::uint64_t sequence=c.sequence;
        next_globals.values[0x51]=signed_word(std::uint32_t(state.locals[0])+0x1000u);
        constexpr unsigned indexes[]={0x2C,0x31,0x32,0x2D,0x2E};
        for(unsigned i=0;i<5;++i){
            WordArenaAllocateCall call{true,0x42A00,17,c.arena_generation,++sequence};WordArenaAllocation allocation;
            if(!allocate_word_arena(LevelSetupFirstYieldAccess::arena(p),call,heap,allocation,e)){return false;}
            if(!allocation.present){return fail(e,"LevelSetup firstyield required buffer allocation NULL");}
            if(!bind_word_arena_buffer(LevelSetupFirstYieldAccess::arena(p),heap,allocation,t.buffers[i],e)){return false;}
            next_globals.values[indexes[i]]=signed_word(allocation.raw_coordinate<<10);++result.allocations;
        }
        for(unsigned helper=0;helper<8;++helper){
            state.locals[1]=signed_word(LevelSetupFirstYieldAccess::selectors(p)[helper]);
            state.local_kind[1]=ValueKind::Integer;state.local_script[1]=0;
            for(const auto& write:LevelSetupFirstYieldAccess::stores(p)[helper]){
                WordArenaBufferCall call{true,0x40368,c.arena_generation,++sequence};
                if(!store_word_arena_buffer(LevelSetupFirstYieldAccess::arena(p),call,heap,t.buffers[write.buffer],write.word,write.value,e)){return false;}++result.stores;
            }
        }
        for(unsigned source:{1u,2u}){
            WordArenaBufferCall call{true,0x40418,c.arena_generation,++sequence};
            if(!copy_word_arena_buffer(LevelSetupFirstYieldAccess::arena(p),call,heap,t.buffers[source],t.buffers[source+2],17,e)){return false;}++result.copies;
        }
        next_globals.values[0x20]=progress.scalars[25]?0x2000:0x1000;
        next_globals.values[0x45]=progress.scalars[25]?0x2E1:0x1EB;next_globals.values[0x4D]=0;
        constexpr unsigned masks[]={0x1000,0x2000,0x800,0x4000};unsigned mask=0,last_mask=0;
        bool final_bit=false;for(unsigned i=0;i<4;++i){bool bit=false;if(!progress_bit(progress,100+i,bit)){return fail(e,"LevelSetup firstyield general bit read refused");}
            if(!bit){mask|=masks[i];last_mask=masks[i];}if(i==3){final_bit=bit;}}
        next_globals.values[0x3D]=std::int32_t(mask);next_globals.values[0x46]=0;
        words.e3_known=true;words.raw_7c874=0;words.ba88_known=true;words.raw_7ba88=0;words.w161_known=true;words.raw_161_162={0,0};words.last_sequence=++sequence;
        next_globals.values[0x88]=0x32000;next_globals.values[0x89]=0x46000;
        next_globals.values[0x8A]=0x50000;next_globals.values[0x8B]=0x64000;
        state.stack[0]=0;state.stack[1]=final_bit?0x1000:0x7C9BC;
        state.stack[2]=last_mask?std::int32_t(last_mask):next_globals.values[0x2E];state.stack[3]=0x11000;
        for(unsigned i=0;i<4;++i){state.stack_kind[i]=ValueKind::Integer;state.stack_script[i]=0;}
        state.flags|=2;state.wait=0;state.cursor=0x7D0/4;
        t.known=true;t.producer=c.owner;t.sequence=sequence;
        result.yielded=true;result.source_next=0x7D0;result.sequence=sequence;
        // No allocation can fail after this commit boundary.
        actor.locals[1]=state.locals[1];actor.flags_9c=state.flags;actor.wait=state.wait;
        arena=std::move(heap);frame=state;globals=next_globals;LevelSetupFirstYieldAccess::shared(shared)=words;tables=t;out=result;return true;
    }catch(const std::bad_alloc&){return fail(e,"LevelSetup firstyield transaction allocation refused");}
}
}
