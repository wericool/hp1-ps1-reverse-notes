#include "levelsetup_template.h"
#include <algorithm>
#include <limits>
#include <new>
namespace hp1native {
struct LevelSetupTemplateAccess {
    static bool ready(const LevelSetupTemplateProfile& p){return p.ready_;}
    static const auto& kernel(const LevelSetupTemplateProfile& p){return p.kernel_;}
    static const auto& source(const LevelSetupTemplateProfile& p){return p.source_;}
    static auto script(const LevelSetupTemplateProfile& p){return p.script_;}
    static auto owner(const LevelSetupTemplateProfile& p){return p.owner_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
bool shape(const CastleHubLevelRecords& l,std::uint32_t s){
    if(s>=l.scripts.size()){return false;}
    const auto& b=l.scripts[s];
    if(b.payload.size!=0x7FC||b.words.size()!=0x7FC/4||b.payload.offset>l.dpsx.size()||b.payload.size>l.dpsx.size()-b.payload.offset){return false;}
    for(unsigned i=0;i<b.words.size();++i){if(b.words[i]!=word(l.dpsx.data()+b.payload.offset+i*4)){return false;}}
    std::uint64_t h=14695981039346656037ULL;
    for(unsigned i=0x6E8;i<0x778;++i){
        const bool operand=(i>=0x6F0&&i<0x6F4)||(i>=0x6FC&&i<0x700)||(i>=0x708&&i<0x70C)||(i>=0x714&&i<0x718);
        h=(h^(operand?0:l.dpsx[b.payload.offset+i]))*1099511628211ULL;
    }
    return h==0xA23624A80D159991ULL;
}
bool carrier(const CastleHubLevelRecords& l,std::uint32_t owner,std::uint32_t script){
    if(owner>=l.actors.size()||script>=l.scripts.size()){return false;}
    const auto& a=l.actors[owner];const auto& b=l.scripts[script];
    return a.script_index==script&&a.entry_byte_offset==0x680&&a.entry_offset==b.payload.offset+0x680&&
        a.offset<=l.dpsx.size()&&64<=l.dpsx.size()-a.offset&&std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)&&
        word(a.raw.data()+24)==a.entry_offset&&a.locals==2&&word(a.raw.data()+36)==2&&
        !a.triggers&&!a.collision_flags&&!a.collision_bones&&!a.flags&&a.wait==127&&
        !word(a.raw.data()+40)&&!word(a.raw.data()+44)&&!word(a.raw.data()+48)&&word(a.raw.data()+60)==0x007F0000u;
}
}
bool prepare_levelsetup_template(const std::filesystem::path& original,const CastleHubLevelRecords& l,LevelSetupTemplateProfile& out,std::string& e){
    e.clear();LevelSetupPrefixProfile prefix;
    if(!prepare_levelsetup_prefix(original,l,prefix,e)){return false;}
    try{
        LevelSetupTemplateProfile next;
        unsigned matches=0;
        for(std::uint32_t i=0;i<l.scripts.size();++i){
            const auto& b=l.scripts[i];const char name[]="LevelSetup";
            if(b.payload.size>=sizeof(name)&&std::equal(name,name+sizeof(name),l.dpsx.begin()+b.payload.offset)){
                ++matches;next.script_=i;
            }
        }
        if(matches!=1||!shape(l,next.script_)){return fail(e,"LevelSetup template own producer differs");}
        unsigned owners=0;for(std::uint32_t i=0;i<l.actors.size();++i){if(l.actors[i].script_index==next.script_){++owners;next.owner_=i;}}
        if(owners!=1||!carrier(l,next.owner_,next.script_)){return fail(e,"LevelSetup template own carrier differs");}
        if(!prepare_particle_template_source(original,next.kernel_,e)){return false;}
        next.source_=l;next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"LevelSetup template host allocation refused");}
}
bool execute_levelsetup_template(const LevelSetupTemplateProfile& p,const CastleHubLevelRecords& l,
    const LevelSetupTemplateCall& call,const LevelSetupPrefixLedger& prior,const LevelSetupPrefixResult& prefix,
    ActorInstance& actor,hp1_native::gameplay::ActorState& frame,OwnedParticleTemplates& pool,
    LevelSetupGlobal0& global,LevelSetupTemplateResult& output,std::string& e){
    using namespace hp1_native::gameplay;e.clear();
    const auto script=LevelSetupTemplateAccess::script(p),owner=LevelSetupTemplateAccess::owner(p);
    if(!LevelSetupTemplateAccess::ready(p)||l.dpsx!=LevelSetupTemplateAccess::source(p).dpsx||
        !shape(l,script)||!carrier(l,owner,script)){return fail(e,"LevelSetup template current own source differs");}
    if(!call.observed||call.owner.actor_id!=std::int32_t(owner)||!call.owner.lifetime||!call.owner.source_identity||
        !call.sequence||call.sequence>std::numeric_limits<std::uint64_t>::max()-11||
        !prior.visited||prior.actor_id!=call.owner.actor_id||prior.lifetime!=call.owner.lifetime||
        !prefix.metadata_present||prefix.metadata.script_index!=script||prefix.metadata.word_offset||
        prefix.metadata.dpsx_offset!=l.scripts[script].payload.offset||prefix.source_next!=0x6E8||
        prefix.sequence!=prior.last_sequence||call.sequence<=prefix.sequence||
        call.sequence<=pool.snapshot().last_sequence||call.sequence<=global.sequence){return fail(e,"LevelSetup template prefix/owner/order differs");}
    if(actor.actor_id!=call.owner.actor_id||actor.entry.script_index!=script||actor.entry.word_offset!=0x680/4||
        actor.entry.dpsx_offset!=l.scripts[script].payload.offset+0x680||
        !actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.locals.size()!=2||actor.map_locals_raw!=2||actor.allocation_word_count!=22||actor.opaque_extra_raw||
        actor.trigger_count_raw||actor.collision_words_raw||actor.collision_extra_descriptor_present||
        !actor.triggers.empty()||!actor.collision_extra_words.empty()||frame.local_count!=2||frame.stack_size||
        frame.cursor!=0x6E8/4||frame.wait||actor.wait||frame.flags!=actor.flags_9c||(frame.flags&0x12)||
        frame.locals[0]!=actor.locals[0]||frame.locals[1]!=actor.locals[1]){return fail(e,"LevelSetup template current frame/storage differs");}
    try{
        auto next=pool;auto state=frame;ParticleTemplateResult result;std::uint64_t sequence=call.sequence;
        const auto apply=[&](ParticleTemplateOperation op,const std::vector<std::uint32_t>& args){
            ParticleTemplateCall c;c.observed=c.admitted=c.owner_observed=true;c.operation=op;
            c.source_address=std::uint32_t(op);c.owner=call.owner;c.sequence=sequence++;
            return apply_particle_template_operation(LevelSetupTemplateAccess::kernel(p),c,args,{},next,result,e);
        };
        using O=ParticleTemplateOperation;
        if(!apply(O::ResetBuilder,{})){return false;}
        for(unsigned at:{0x6F0u,0x6FCu,0x708u,0x714u}){if(!apply(O::Texture,{l.scripts[script].words[at/4]})){return false;}}
        if(!apply(O::ColorDelta,{0xE0,0xE0,0xE0})||!apply(O::Count,{8})||!apply(O::Lifetime,{0})||
            !apply(O::LifetimeRange,{0x1000})||!apply(O::SignedScalar,{0xFFFFFE00})||
            !apply(O::SignedScalarRange,{512})||!apply(O::Intern,{})){return false;}
        LevelSetupGlobal0 g;g.known=true;g.handle=result.handle;g.outcome=result.outcome;
        g.producer=call.owner;g.sequence=result.sequence;
        if(g.handle.present){g.raw_coordinate=0x6B980+g.handle.slot*84;}
        // Popped original stack storage survives the empty depth. The pointer
        // word is diagnostic only; all consumers must use the typed G0 handle.
        state.stack[0]=std::int32_t(g.raw_coordinate);state.stack[1]=state.stack[2]=std::int32_t(0xFFFE0000u);
        for(unsigned i=0;i<3;++i){state.stack_kind[i]=ValueKind::Integer;state.stack_script[i]=0;}
        state.cursor=0x778/4;
        LevelSetupTemplateResult r;r.source_next=0x778;r.kernel_calls=12;r.sequence=result.sequence;
        pool=std::move(next);frame=state;global=g;output=r;return true;
    }catch(const std::bad_alloc&){return fail(e,"LevelSetup template transaction host allocation refused");}
}
}
