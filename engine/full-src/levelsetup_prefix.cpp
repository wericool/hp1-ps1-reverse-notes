#include "levelsetup_prefix.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
struct LevelSetupPrefixAccess {
    static auto& state(OwnedSelectedProgressImage& p){return p.state_;}
    static bool ready(const LevelSetupPrefixProfile& p){return p.ready_;}
    static const auto& source(const LevelSetupPrefixProfile& p){return p.source_;}
    static auto actor(const LevelSetupPrefixProfile& p){return p.actor_;}
    static auto script(const LevelSetupPrefixProfile& p){return p.script_;}
};
namespace {
using namespace hp1_native::gameplay;
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i){h=(h^p[i])*1099511628211ULL;}return h;}
bool source(const CastleHubLevelRecords& l,std::uint32_t& script,std::uint32_t& actor,std::string& e){
    unsigned candidates=0,owners=0;
    for(std::uint32_t i=0;i<l.scripts.size();++i){
        const auto& s=l.scripts[i];
        if(s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset){return fail(e,"LevelSetup script extent differs");}
        const auto* p=l.dpsx.data()+s.payload.offset;
        const char name[]="LevelSetup";
        if(s.payload.size<sizeof(name)||!std::equal(name,name+sizeof(name),p)){continue;}
        ++candidates;script=i;
        if(s.payload.size!=0x7FC||s.words.size()!=0x7FC/4||hash(p+0x680,0x68)!=0xAE34D115255F6348ULL){return fail(e,"LevelSetup complete prefix differs");}
        for(unsigned j=0;j<s.words.size();++j){if(s.words[j]!=word(p+j*4)){return fail(e,"LevelSetup source word cache differs");}}
        for(std::uint32_t j=0;j<l.actors.size();++j){
            const auto& a=l.actors[j];if(a.script_index!=i){continue;}++owners;actor=j;
            if(a.offset>l.dpsx.size()||64>l.dpsx.size()-a.offset||!std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)||
                a.entry_byte_offset!=0x680||a.entry_offset!=s.payload.offset+0x680||word(a.raw.data()+24)!=a.entry_offset||
                a.locals!=2||word(a.raw.data()+36)!=2||a.triggers||a.collision_flags||a.collision_bones||
                word(a.raw.data()+40)||word(a.raw.data()+44)||word(a.raw.data()+48)||
                word(a.raw.data()+60)!=0x007F0000u||a.flags||a.wait!=127){
                return fail(e,"LevelSetup own normal carrier differs");
            }
        }
    }
    if(candidates!=1||owners!=1){return fail(e,candidates==0?"LevelSetup absent":"LevelSetup ambiguous carrier/program");}
    return true;
}
bool coherent(const SelectedProgressImage& s,const ProgressState& p){
    if(!p.ready||!s.row_known||(s.episode_row_bits&7)){return false;}
    const auto row=0x3F8u+s.episode_row_bits/8;
    if(row+7>s.primary.size()){return false;}
    for(unsigned i=0;i<p.scalars.size();++i){if(s.primary_known[0x59+i]&&s.primary[0x59+i]!=std::uint8_t(p.scalars[i])){return false;}}
    for(unsigned i=0;i<p.general_bits.size();++i){if(s.primary_known[0x275+i]&&s.primary[0x275+i]!=p.general_bits[i]){return false;}}
    for(unsigned i=0;i<7;++i){if(s.primary_known[row+i]&&s.primary[row+i]!=p.episode_bits[i]){return false;}}
    return true;
}
bool known(const SelectedProgressImage& s,unsigned at,unsigned size){for(unsigned i=0;i<size;++i){if(!s.primary_known[at+i]){return false;}}return true;}
void write(SelectedProgressImage& s,unsigned at,std::uint32_t v){for(unsigned i=0;i<4;++i){s.primary[at+i]=std::uint8_t(v>>(i*8));s.primary_known.set(at+i);}}
bool allocate(SelectedProgressImage& image,ProgressState& p,ProgressAllocation& slots,ActorState& frame,LevelSetupPrefixResult& result){
    if(frame.progress_slot_c2){return true;}
    const auto capacity=p.general_bits.size()*8;
    if(!slots.ready||slots.current_bit>=capacity||slots.previous_bit>=capacity||
        !known(image,0x275+slots.current_bit/8,1)||!known(image,0x275+slots.previous_bit/8,1)){return false;}
    const auto destination=slots.previous_bit;
    std::int32_t id=0;if(!allocate_progress_bit(p,slots,id)){return false;}
    image.primary[0x275+destination/8]=p.general_bits[destination/8];image.primary_known.set(0x275+destination/8);
    frame.progress_slot_c2=std::uint16_t(id);++result.lazy_allocations;return true;
}
unsigned bit_offset(const SelectedProgressImage& image,unsigned id){return id>=200&&id<256?0x3F8u+(image.episode_row_bits+id-200)/8:0x275u+id/8;}
}
bool prepare_levelsetup_prefix(const std::filesystem::path& original,const CastleHubLevelRecords& l,LevelSetupPrefixProfile& out,std::string& e){
    e.clear();std::uint32_t script=0,actor=0;if(!source(l,script,actor,e)){return false;}
    try{
        std::ifstream f(original,std::ios::binary);if(!f){return fail(e,"LevelSetup original unavailable");}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        if(bytes.size()!=0x69800||hash(bytes.data(),bytes.size())!=0x01AC5FBD8197D1C9ULL){return fail(e,"LevelSetup original Europe source differs");}
        LevelSetupPrefixProfile next;next.ready_=true;next.source_=l.dpsx;next.script_=script;next.actor_=actor;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(e,"LevelSetup source host allocation refused");}
}
bool observe_selected_progress_image(const SelectedProgressImage& observation,const ProgressState& p,OwnedSelectedProgressImage& out,std::string& e){
    e.clear();const auto& old=out.snapshot();
    if(!observation.observed||!observation.generation||!observation.last_sequence||
        observation.generation<old.generation||observation.last_sequence<=old.last_sequence||!coherent(observation,p)){
        return fail(e,"Selected progress image observation/order/typed alias differs");
    }
    LevelSetupPrefixAccess::state(out)=observation;return true;
}
void invalidate_selected_progress_image(OwnedSelectedProgressImage& out) noexcept{
    auto& s=LevelSetupPrefixAccess::state(out);s.observed=false;s.row_known=false;
    s.primary_known.reset();s.backup_known.reset();s.raw_known=s.dirty_known=false;
}
bool execute_levelsetup_prefix(const LevelSetupPrefixProfile& p,const CastleHubLevelRecords& l,const LevelSetupPrefixCall& call,
    ActorInstance& actor,ActorState& frame,OwnedSelectedProgressImage& image,ProgressState& progress,ProgressAllocation& slots,
    LevelSetupPrefixLedger& ledger,LevelSetupPrefixResult& output,std::string& e){
    e.clear();std::uint32_t script=0,owner=0;
    if(!LevelSetupPrefixAccess::ready(p)||l.dpsx!=LevelSetupPrefixAccess::source(p)||!source(l,script,owner,e)||
        script!=LevelSetupPrefixAccess::script(p)||owner!=LevelSetupPrefixAccess::actor(p)){return fail(e,"LevelSetup current own source differs");}
    if(!call.observed||call.source_byte!=0x680||call.actor_id!=std::int32_t(owner)||!call.lifetime||!call.sequence||
        call.sequence<=image.snapshot().last_sequence||
        (ledger.visited&&(ledger.actor_id!=call.actor_id||ledger.lifetime!=call.lifetime||call.sequence<=ledger.last_sequence))){return fail(e,"LevelSetup current dispatch/owner/order differs");}
    const auto& bank=l.scripts[script];
    if(actor.actor_id!=call.actor_id||actor.entry.script_index!=script||actor.entry.word_offset!=0x680/4||actor.entry.dpsx_offset!=bank.payload.offset+0x680||
        !actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.locals.size()!=2||actor.map_locals_raw!=2||actor.allocation_word_count!=22||
        actor.opaque_extra_raw||actor.trigger_count_raw||actor.collision_words_raw||actor.collision_extra_descriptor_present||
        !actor.triggers.empty()||!actor.collision_extra_words.empty()||
        frame.local_count!=2||frame.stack_size||frame.cursor!=0x680/4||frame.wait||actor.wait||frame.flags!=actor.flags_9c||(frame.flags&0x12)||
        frame.locals[0]!=actor.locals[0]||frame.locals[1]!=actor.locals[1]){return fail(e,"LevelSetup owned frame/storage/cursor differs");}
    const auto& old=image.snapshot();
    if(!old.observed||!coherent(old,progress)||!known(old,2,1)||!known(old,4,2)){return fail(e,"LevelSetup selected fields/image knowledge differs");}
    auto next=old;auto state=frame;auto typed=progress;auto cursors=slots;
    LevelSetupPrefixResult result;result.metadata_present=true;result.metadata={script,0,bank.payload.offset};result.source_next=0x6E8;result.sequence=call.sequence;
    // Original86 always copies the WHOLE pre-write image, including unknowns.
    next.backup=old.primary;next.backup_known=old.primary_known;
    for(unsigned i=0;i<4;++i){next.backup[0x560+i]=std::uint8_t(0x4000u>>(8*i));next.backup_known.set(0x560+i);}
    const auto episode=old.primary[2];const auto level=unsigned(old.primary[4])|unsigned(old.primary[5])<<8;
    state.stack[1]=std::int32_t(level<<12);
    if(episode&&level){
        state.stack[1]=0x9000;
        if(episode!=9){
            result.progress_lane=true;
            if(!allocate(next,typed,cursors,state,result)){return fail(e,"LevelSetup lazy allocation storage/knowledge refused");}
            const auto id=state.progress_slot_c2;
            if(id>=typed.general_bits.size()*8||!known(next,bit_offset(next,id),1)){return fail(e,"LevelSetup current progression query unknown/out of bounds");}
            bool value=false;if(!progress_bit(typed,id,value)){return fail(e,"LevelSetup current progression query refused");}
            if(!value){
                if(!known(next,0x3E4,4)){return fail(e,"LevelSetup counter preimage unknown");}
                write(next,0x3E4,word(next.primary.data()+0x3E4)+0x1000u);result.counter_incremented=true;
                if(!allocate(next,typed,cursors,state,result)){return fail(e,"LevelSetup second lazy allocation storage/knowledge refused");}
                const auto target=state.progress_slot_c2;
                if(target>=typed.general_bits.size()*8||!known(next,bit_offset(next,target),1)||!set_progress_bit(typed,target,true)){return fail(e,"LevelSetup progression store unknown/out of bounds");}
                const auto at=bit_offset(next,target);
                next.primary[at]=(target>=200&&target<256)?typed.episode_bits[(target-200)/8]:typed.general_bits[target/8];next.primary_known.set(at);
            }
        }
    }
    state.stack[0]=0x01BC7818;state.stack_kind[0]=state.stack_kind[1]=ValueKind::Integer;
    state.stack_script[0]=state.stack_script[1]=0;state.debug_name_offset=0;state.cursor=0x6E8/4;
    next.dirty_7ba68=1;next.dirty_known=true;next.raw_789b8=0x01BC7818;next.raw_known=true;next.last_sequence=call.sequence;
    if(!coherent(next,typed)){return fail(e,"LevelSetup final typed/raw progression aliases differ");}
    LevelSetupPrefixLedger next_ledger;next_ledger.visited=true;next_ledger.actor_id=call.actor_id;next_ledger.lifetime=call.lifetime;next_ledger.last_sequence=call.sequence;
    frame=state;progress=typed;slots=cursors;LevelSetupPrefixAccess::state(image)=next;ledger=next_ledger;output=result;return true;
}
} // namespace hp1native
