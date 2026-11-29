#include "cutscene_parent_continuation.h"
#include "cutscene_program_site.h"
#include <fstream>
#include <cstring>
#include <stdexcept>

namespace hp1native {namespace {
using S=CutsceneParentContinuationStatus;
// Used ONLY by the EXE-region fingerprints below (allowed kind: engine
// fingerprints {addr,size,hash}); the scene's whole-bank FNV-1a is gone.
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
bool valid(CutsceneParentOwnerToken a){return a.owner&&a.generation;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool pose(const ActorInstancePose& a,const ActorInstancePose& b){return a.position==b.position&&a.angles_q12==b.angles_q12&&a.position_padding==b.position_padding&&a.rotation_padding==b.rotation_padding&&a.rotation_padding_known==b.rotation_padding_known;}
S fail(S s,std::string& e,const char* text){e=text;return s;}
// The parent identity and its expected local6 are the PROFILE's map-read values,
// never T1L1M001's actor index or the constant 32.
bool parent_valid(const ActorInstance& a,const ActorScriptEntry& source,std::int32_t parent_actor_id,std::int32_t expected_local6){return a.actor_id==parent_actor_id&&a.normal_defaults_initialized&&a.construction_pool==ActorInstance::ConstructionPool::Normal&&entry(a.entry,source)&&a.locals.size()==15&&a.locals[6]==expected_local6;}
const ActorInstance* find(const std::vector<ActorInstance>& actors,int id){const ActorInstance* found=nullptr;for(const auto& a:actors)if(a.actor_id==id){if(found)return nullptr;found=&a;}return found;}
} // namespace
CutsceneParentSiteStatus discover_cutscene_parent_continuation(
    const CastleHubLevelRecords& level,CutsceneParentSite& output,std::string& error) {
    CutsceneProgramSite program;
    const auto status=discover_cutscene_program_site(level,program,error);
    CutsceneParentSite site;
    switch(status){
    case CutsceneProgramPresence::Absent:
        site.status=CutsceneParentSiteStatus::Absent;
        site.reason="Cutscene parent continuation identity is absent from this map";break;
    case CutsceneProgramPresence::Ambiguous:
        site.status=CutsceneParentSiteStatus::Ambiguous;
        site.reason="Cutscene parent continuation program is ambiguous in this map";break;
    case CutsceneProgramPresence::UnsupportedProgram:
        site.status=CutsceneParentSiteStatus::UnsupportedProgram;
        site.reason="Cutscene parent continuation program is unsupported in this map";break;
    case CutsceneProgramPresence::InvalidLevel:
        site.status=CutsceneParentSiteStatus::InvalidLevel;
        site.reason="Cutscene parent continuation source ownership differs";break;
    case CutsceneProgramPresence::Present:
        site.script_index=program.entry.script_index;
        if(program.static_entry_owners.empty()){
            site.status=CutsceneParentSiteStatus::UnsupportedProgram;
            site.reason="Cutscene parent continuation program has no static entry owner";
        }else{
            site.actor_index=program.static_entry_owners.front();
            site.status=program.static_entry_owners.size()==1?CutsceneParentSiteStatus::Present:CutsceneParentSiteStatus::Ambiguous;
            site.reason=program.static_entry_owners.size()==1?"":"Cutscene parent continuation identity is ambiguous in this map";
        }break;
    }
    output=site;
    if(site.status==CutsceneParentSiteStatus::Present||site.status==CutsceneParentSiteStatus::Absent)error.clear();
    else if(error.empty())error=site.reason;
    return site.status;
}
bool prepare_cutscene_parent_continuation(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,CutsceneParentContinuationProfile& output,std::string& error){
    error.clear();try{
        // PRESENCE FROM THE MAP. The former check here was T1L1M001's OWN scene
        // data asserted as universal - scripts.size()==64 and actors.size()==120
        // hold in exactly ONE of the 59 shipped maps, and scripts[13] /
        // payload.offset==0x78594 are that one map's record numbers.
        CutsceneParentSite site;
        const auto site_status=discover_cutscene_parent_continuation(level,site,error);
        if(site_status==CutsceneParentSiteStatus::Absent) {
            // TYPED ABSENCE: THIS map carries no cutscene-parent continuation.
            // NAMED and COUNTED, never a silent skip, no other map's values
            // substituted. The consumers below refuse BY NAME for such a map.
            CutsceneParentContinuationProfile absent;
            absent.present_=false;absent.absent_reason_=site.reason;
            output=std::move(absent);error.clear();return true;
        }
        if(site_status!=CutsceneParentSiteStatus::Present)
            // Ambiguous owner is NOT absence: two actors enter the identified
            // bank, so which parameters drive the parent is unknown. Refusing is
            // exactly the strictness the former record-index check had.
            throw std::runtime_error(site.reason);
        const auto& script=level.scripts[site.script_index];
        const auto& record=level.actors[site.actor_index];
        // PRESENT: every remaining check stays exactly as strict as before, but
        // the values are the MAP'S OWN. Measured on all 13 carriers: the program
        // is always 264 words / 0x420 bytes; the entry is always bank word
        // 0x12c/4; 11 parameters and 15 locals; and both child entries are
        // pushed by a 0xB1 immediately before each D9. The whole-bank FNV-1a
        // 0x8fba4acd0ffa9324 is DELETED, not turned into a list: it is that one
        // scene's own value and it differs in EVERY carrier, because its only
        // variable words are the two map-specific push operands below. Its
        // coverage is replaced by the exact word leaves asserted here.
        if(script.words.size()!=0x420/4)
            throw std::runtime_error("Original parent continuation program length differs");
        if(script.payload.offset>level.dpsx.size()||script.payload.size>level.dpsx.size()-script.payload.offset||script.payload.size!=0x420)
            throw std::runtime_error("Original parent continuation script extent differs");
        if(script.payload.size!=script.words.size()*4)
            throw std::runtime_error("Original parent continuation words/provenance differ");
        for(std::size_t i=0;i<script.words.size();++i)
            for(unsigned j=0;j<4;++j)
                if(std::uint8_t(script.words[i]>>(8*j))!=level.dpsx[script.payload.offset+i*4+j])
                    throw std::runtime_error("Parent script words/provenance differ");
        CutsceneParentContinuationProfile p;ActorInstantiationError failure;
        p.present_=true;p.absent_reason_="";p.script_index_=site.script_index;
        p.parent_actor_id_=static_cast<std::int32_t>(site.actor_index);
        if(resolve_actor_script_entry(level,record.entry_offset,p.parent_entry_,&failure)!=ActorInstantiationStatus::Ok||
           p.parent_entry_.script_index!=site.script_index||p.parent_entry_.word_offset!=0x12c/4||
           p.parent_entry_.dpsx_offset!=script.payload.offset+0x12c||
           record.parameters.size()!=11||record.locals!=15)
            throw std::runtime_error("Actual parent entry/parameters differ");
        // CONSUMED, not compared: the parent's own parameter 6 is the value the
        // second spawn passes on (parameter[0] below). It is 32 in T1L1M001 and
        // 5, 9, 13 or -4096 in other carriers, so it is map data, not identity.
        p.expected_local6_=record.parameters[6];
        if(script.words[0x334/4-2]!=0xB1||script.words[0x3b0/4-2]!=0xB1)
            throw std::runtime_error("Original parent D9 push opcodes differ");
        const std::uint32_t first_entry=script.words[0x334/4-1],second_entry=script.words[0x3b0/4-1];
        const std::uint32_t first_d9[]={0xD9,1,46,0,0x8000,0},second_d9[]={0xD9,5,16,3,0,0};
        for(unsigned i=0;i<6;++i)
            if(script.words[0x334/4+i]!=first_d9[i]||script.words[0x3b0/4+i]!=second_d9[i])
                throw std::runtime_error("Original parent D9 immediates differ");
        if(decode_actor_d9(level,static_cast<std::uint32_t>(site.script_index),0x334/4,first_entry,p.first_spawn_,&failure)!=ActorInstantiationStatus::Ok||
           decode_actor_d9(level,static_cast<std::uint32_t>(site.script_index),0x3b0/4,second_entry,p.second_spawn_,&failure)!=ActorInstantiationStatus::Ok||
           p.first_spawn_.entry.word_offset!=0x11f0/4||
           p.second_spawn_.entry.word_offset!=0x414/4||p.second_spawn_.entry.dpsx_offset!=second_entry)
            throw std::runtime_error("Original parent D9 descriptors differ");
        if(!prepare_native_actor_selector(executable,level,p.selector_,error))return false;
        std::ifstream f(executable,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128)throw std::runtime_error("Parent original executable differs");
        std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size())))throw std::runtime_error("Parent source read");
        if(std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("Parent source executable header");
        const unsigned counter_table=0x800+0x766b0-0x10000;
        if(b[counter_table]!=0xb8||b[counter_table+1]!=0xc7||b[counter_table+2]!=3||b[counter_table+3]!=0)throw std::runtime_error("Parent shared137 address dispatch changed");
        struct Body{unsigned address,size;std::uint64_t hash;};for(auto body:{Body{0x3c7b8,0x10,0xd2b37cce8acfa6fdull},Body{0x3c8e0,0x10,0xb634972af99f74efull},Body{0x3b7f8,0x2c,0xb5c6d7a2036055e7ull},Body{0x40da0,0x2c,0x71ace7ba4e0aa9ddull}})
            if(fnv(b.data()+0x800+body.address-0x10000,body.size)!=body.hash)throw std::runtime_error("Parent scalar producer changed");
        p.ready_=true;output=std::move(p);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
S begin_cutscene_parent_continuation(const CutsceneParentContinuationProfile& p,
    const CutsceneTriggerState& trigger,ActorInstance& parent,const ActorInstance& child,
    const CutsceneParentFirstChildCommit& commit,const CutsceneParentDispatchObservation& dispatch,
    const NativeActorSelectorObservation& pool,CutsceneParentSharedCounter& counter,
    CutsceneParentContinuationState& state,CutsceneParentContinuationResult& output,std::string& error){
    error.clear();
    if(!p.present_)return fail(S::InvalidProfile,error,"Cutscene parent continuation absent from this map");
    if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified parent continuation required");
    if(!parent_valid(parent,p.parent_entry_,p.parent_actor_id_,p.expected_local6_))return fail(S::InvalidParent,error,"Actual parent actor/script entry/locals required");
    if(state.phase!=CutsceneParentContinuationPhase::Unstarted||!trigger.initialized||trigger.actor_id!=parent.actor_id||trigger.phase!=CutsceneTriggerPhase::Requested||trigger.source_word!=0x34c/4||trigger.yielded_at_last_quantum)
        return fail(S::InvalidState,error,"First D9 requested continuation34C required once");
    if(dispatch.quantum!=trigger.last_quantum||commit.quantum!=dispatch.quantum)return fail(S::InvalidQuantum,error,"Continuation must follow first D9 in same dispatch quantum");
    if(!valid(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||!same(dispatch.current_owner,commit.owner))return fail(S::StaleObservation,error,"Current owner/selector/commit generation differs");
    if(!commit.committed||!commit.child_not_dispatched||child.actor_id<0||child.parent_actor_id!=parent.actor_id||!entry(child.entry,p.first_spawn_.entry)||!child.normal_defaults_initialized||child.construction_pool!=ActorInstance::ConstructionPool::Normal||child.locals.size()!=p.first_spawn_.local_count||child.locals.empty()||child.locals[0]!=parent.locals[13]||parent.next_actor_id!=child.actor_id||child.previous_actor_id!=parent.actor_id)
        return fail(S::MissingFirstCommit,error,"Actual committed undispatched first child and applied parent links required");
    if(!counter.available||counter.owner!=dispatch.current_owner.owner)return fail(S::MissingSharedCounter,error,"Actual owned shared7C6E4 counter required");
    if(pool.parent_actor_id!=parent.actor_id||pool.parent_position!=parent.pose.position)return fail(S::StaleObservation,error,"Selector parent snapshot differs");
    bool has_parent=false,has_child=false;
    for(const auto& a:pool.actors){if(a.actor_id==parent.actor_id){has_parent=true;if(a.next_actor_id!=parent.next_actor_id||a.position!=parent.pose.position||a.flags_9c!=parent.flags_9c)return fail(S::StaleObservation,error,"Selector parent member stale");}if(a.actor_id==child.actor_id){has_child=true;if(a.next_actor_id!=child.next_actor_id||a.position!=child.pose.position||a.flags_9c!=child.flags_9c)return fail(S::StaleObservation,error,"Selector first-child member stale");}}
    if(!has_parent||!has_child)return fail(S::SelectorRefused,error,"Current selector pool must include parent and committed child");
    NativeActorSelectorResult selection;if(select_native_actor(p.selector_,pool,selection,error)!=NativeActorSelectorStatus::Ok)return S::SelectorRefused;
    CutsceneParentContinuationState next;next.phase=CutsceneParentContinuationPhase::ZeroWait;next.parent_actor_id=parent.actor_id;next.first_child_id=child.actor_id;next.owner=dispatch.current_owner.owner;next.zero_wait_quantum=next.last_quantum=dispatch.quantum;next.source_word=0x360/4;
    if(selection.selected_actor_id>=0)next.selected_actor=selection.selected_actor_id;
    CutsceneParentContinuationResult result;result.source_byte=0x35c;result.selector=selection;result.shared_counter_written=true;
    // No admission failures or allocations remain after this commit boundary.
    counter.value=4096;if(selection.selected_metric_written)parent.locals[12]=selection.selected_metric;
    parent.wait=0;parent.flags_9c|=2;state=next;output=result;return S::YieldedZeroWait;
}
S request_cutscene_parent_next_phase(const CutsceneParentContinuationProfile& p,
    const ActorInstance& parent,const std::vector<ActorInstance>& actors,
    const CutsceneParentDispatchObservation& dispatch,const CutsceneParentTargetCommit& commit,
    CutsceneParentContinuationState& state,CutsceneParentContinuationResult& output,std::string& error){
    error.clear();
    if(!p.present_)return fail(S::InvalidProfile,error,"Cutscene parent continuation absent from this map");
    if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified parent continuation required");
    if(!parent_valid(parent,p.parent_entry_,p.parent_actor_id_,p.expected_local6_)||state.parent_actor_id!=parent.actor_id)return fail(S::InvalidParent,error,"Current actual parent required");
    if(state.phase==CutsceneParentContinuationPhase::Unstarted)return fail(S::InvalidState,error,"First continuation has not yielded");
    if(dispatch.quantum<=state.zero_wait_quantum)return fail(S::AwaitingNextQuantum,error,"Source35C wait0 forbids same-quantum revisit");
    if(dispatch.quantum<state.last_quantum)return fail(S::InvalidQuantum,error,"Parent quantum regressed");
    if(!valid(dispatch.current_owner)||dispatch.current_owner.owner!=state.owner||!same(dispatch.current_owner,dispatch.selector_snapshot_owner))return fail(S::StaleObservation,error,"Current owner/pool observation differs");
    const auto* actual_parent=find(actors,parent.actor_id);
    if(!actual_parent||actual_parent->next_actor_id!=parent.next_actor_id||actual_parent->flags_a0!=parent.flags_a0||actual_parent->flags_9c!=parent.flags_9c||!pose(actual_parent->pose,parent.pose)||actual_parent->waypoints.first!=parent.waypoints.first||actual_parent->waypoints.last!=parent.waypoints.last||actual_parent->waypoints.current!=parent.waypoints.current||actual_parent->locals!=parent.locals)
        return fail(S::StaleObservation,error,"Current parent differs from owned normal pool");
    if(state.phase==CutsceneParentContinuationPhase::AwaitingSecondChildCommit)return fail(S::AwaitingSecondChildCommit,error,"Actual second-child commit and later registration service required");
    if(state.phase!=CutsceneParentContinuationPhase::ZeroWait&&state.phase!=CutsceneParentContinuationPhase::AwaitingTargetCommit)return fail(S::InvalidState,error,"Unknown parent continuation phase");
    if(state.phase==CutsceneParentContinuationPhase::AwaitingTargetCommit&&dispatch.quantum!=state.last_quantum)return fail(S::InvalidQuantum,error,"Target service continuation has no source yield between request and acknowledgement");
    auto next=state;CutsceneParentContinuationResult result;
    if(next.selected_actor){const auto* target=find(actors,*next.selected_actor);
        if(!target||target->construction_pool!=ActorInstance::ConstructionPool::Normal)return fail(S::MissingTarget,error,"Selected actual current target is missing or duplicated");
        if(next.phase==CutsceneParentContinuationPhase::ZeroWait){result.target_request_ready=true;result.source_byte=0x36c;result.target.target_actor_id=target->actor_id;result.target.flags_a0_before=target->flags_a0;result.target.flags_a0_after=target->flags_a0&~0x10080u;
            next.expected_target_flags_after=result.target.flags_a0_after;next.phase=CutsceneParentContinuationPhase::AwaitingTargetCommit;next.last_quantum=dispatch.quantum;next.source_word=0x36c/4;state=next;output=result;return S::TargetActionRequired;}
        if(!commit.enqueued||!commit.queue_sequence||commit.quantum!=dispatch.quantum||commit.target_actor_id!=*next.selected_actor||commit.raw_message!=0x44d000||!same(commit.owner,dispatch.current_owner)||target->flags_a0!=next.expected_target_flags_after)
            return fail(S::MissingTargetCommit,error,"Actual target flags-clear and44D000 enqueue acknowledgement required");
    }
    result.source_byte=0x3b0;result.second_spawn_ready=true;result.second_spawn.descriptor=p.second_spawn_;result.second_spawn.parameters={{parent.locals[6],409600,4096,0,4096}};
    auto& snapshot=result.second_spawn.parent;snapshot.available=true;snapshot.actor_id=parent.actor_id;snapshot.next_actor_id=parent.next_actor_id;snapshot.flags_a0=parent.flags_a0;snapshot.pose=parent.pose;snapshot.waypoints=parent.waypoints;
    next.phase=CutsceneParentContinuationPhase::AwaitingSecondChildCommit;next.source_word=0x3b0/4;next.last_quantum=dispatch.quantum;state=next;output=result;return S::SecondSpawnRequired;
}
} // namespace hp1native
