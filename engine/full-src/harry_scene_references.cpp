#include "harry_scene_references.h"
#include "actor_message_handlers.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
std::uint64_t hash(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
bool refuse(std::string& e,const char* message){e=message;return false;}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool source(const CastleHubLevelRecords& l,HarryMessageServiceSite& site,
    std::array<std::uint32_t,12>& offsets,std::string& e){
    if(discover_harry_message_service(l,site,e)!=HarryMessageServicePresence::Present)return false;
    const auto& s=l.scripts[site.entry.script_index];
    const auto& a=l.actors[static_cast<std::size_t>(site.actor_id)];
    if(a.raw.size()<44||a.offset>l.dpsx.size()||a.raw.size()>l.dpsx.size()-a.offset||
       !std::equal(a.raw.begin(),a.raw.end(),l.dpsx.begin()+a.offset)||
       word(a.raw.data()+24)!=site.entry.dpsx_offset||word(a.raw.data()+36)!=108||word(a.raw.data()+40)!=35)
        return refuse(e,"Harry scene-reference own raw actor source differs");
    std::uint64_t normalized=14695981039346656037ULL;
    for(unsigned at=0x2f04;at<0x2fa0;++at){
        const bool operand=at>=0x2f14&&((at-0x2f14)%12)<4;
        normalized=(normalized^(operand?0:l.dpsx[s.payload.offset+at]))*1099511628211ULL;
    }
    if(normalized!=0xb224e97fe85afdf8ULL)return refuse(e,"Harry scene-reference complete own producer differs");
    for(unsigned i=0;i<12;++i){const auto at=0x2f10/4+i*3;
        if(s.words[at]!=0xb1||s.words[at+2]!=((67u+i)<<16|0x41u))
            return refuse(e,"Harry scene-reference own B1/local store differs");
        offsets[i]=s.words[at+1];
        // Zero remains an actual scene-base reference, not pointer-NULL.
        if(offsets[i]>=l.dpsx.size())return refuse(e,"Harry scene-reference own header outside scene");
    }
    return true;
}
}
bool prepare_harry_scene_references(const std::filesystem::path& exe,const CastleHubLevelRecords& l,
    HarrySceneReferenceProfile& p,std::string& e){
    PlayerScriptedGroundProfile guard;HarryMessageServiceSite site;std::array<std::uint32_t,12> offsets;
    if(!load_player_scripted_ground_profile(exe,l,guard,e)||!source(l,site,offsets,e))return false;
    HarrySceneReferenceProfile next;next.ready_=true;next.source_hash_=hash(l.dpsx.data(),l.dpsx.size());
    next.actor_id_=site.actor_id;next.entry_=site.entry;next.offsets_=offsets;p=next;e.clear();return true;
}
bool initialize_harry_scene_references(const HarrySceneReferenceProfile& profile,const CastleHubLevelRecords& l,
    bool fresh,HarrySceneReferenceOwner owner,ActorInstance& actor,hp1_native::gameplay::ActorState& state,
    HarrySceneReferences& refs,std::string& error){
    HarryMessageServiceSite site;std::array<std::uint32_t,12> offsets;
    if(!profile.ready_||hash(l.dpsx.data(),l.dpsx.size())!=profile.source_hash_||!source(l,site,offsets,error)||
       site.actor_id!=profile.actor_id_||!same_entry(site.entry,profile.entry_)||offsets!=profile.offsets_)
        return refuse(error,"Harry scene-reference current owned profile differs");
    if(!fresh||!owner.scene||!owner.generation||refs.initialized||state.cursor!=site.entry.word_offset||state.stack_size||state.wait||
        actor.actor_id!=site.actor_id||!same_entry(actor.entry,site.entry)||!actor.normal_defaults_initialized||
        actor.construction_pool!=ActorInstance::ConstructionPool::Normal||
        actor.locals.size()!=std::size_t(l.actors[static_cast<std::size_t>(site.actor_id)].locals&65535)||actor.locals.size()<=78||
        state.local_count!=actor.locals.size())return refuse(error,"Harry scene-reference fresh owned startup not admitted");
    for(unsigned i=67;i<=78;++i)
        if(state.local_kind[i]!=hp1_native::gameplay::ValueKind::Integer||state.local_script[i]||
            actor.locals[i]!=state.locals[i])return refuse(error,"Harry fresh native local storage/type aliases differ");
    auto a=actor;auto s=state;HarrySceneReferences next;next.initialized=true;next.actor_id=site.actor_id;next.owner=owner;
    s.debug_name_offset=0x322;next.debug_name=0x322;
    for(unsigned i=0;i<12;++i){const auto local=67+i;std::int32_t storage;std::memcpy(&storage,&offsets[i],4);
        a.locals[local]=s.locals[local]=storage;s.local_kind[local]=hp1_native::gameplay::ValueKind::SceneReference;
        s.local_script[local]=0;
        next.locals[i]={true,owner,local,0x2f18u+i*12u,offsets[i],storage};}
    s.cursor=0x2fa0/4;next.source_next=0x2fa0;
    actor=std::move(a);state=s;refs=next;error.clear();return true;
}
}
