#include "camera_service.h"
#include "camera_program_site.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <unordered_map>

namespace hp1native {
namespace {
std::uint32_t word(const std::vector<std::uint8_t>& bytes,std::size_t offset) {
    if(offset>bytes.size()||bytes.size()-offset<4) throw std::runtime_error("Camera source extent");
    return std::uint32_t(bytes[offset])|(std::uint32_t(bytes[offset+1])<<8)|
           (std::uint32_t(bytes[offset+2])<<16)|(std::uint32_t(bytes[offset+3])<<24);
}
template<std::size_t N>
void code(const std::vector<std::uint8_t>& exe,std::uint32_t address,const std::uint32_t(&expected)[N]) {
    if(address<0x10000) throw std::runtime_error("Camera executable address");
    for(std::size_t i=0;i<N;++i)
        if(word(exe,address-0x10000+0x800+i*4)!=expected[i])
            throw std::runtime_error("Original camera opcode implementation differs");
}
template<std::size_t N>
void script_words(const LevelScriptRecord& s,std::uint32_t byte,const std::uint32_t(&expected)[N]) {
    if(byte%4||byte/4>s.words.size()||s.words.size()-byte/4<N||
       !std::equal(expected,expected+N,s.words.begin()+byte/4))
        throw std::runtime_error("Original camera startup words differ");
}
std::string debug_name(const CastleHubLevelRecords& level,const ActorScriptEntry& entry) {
    if(entry.script_index>=level.scripts.size()) throw std::runtime_error("Camera script entry");
    const auto& script=level.scripts[entry.script_index];
    const auto index=entry.word_offset;
    if(index>script.words.size()||script.words.size()-index<3||
       script.words[index]!=0xCF||script.words[index+1]!=0xE2)
        throw std::runtime_error("Camera actor debug header");
    std::int32_t relative;const auto bits=script.words[index+2];std::memcpy(&relative,&bits,4);
    const auto start=std::int64_t(entry.dpsx_offset)+12+relative;
    if(start<0||std::uint64_t(start)>=level.dpsx.size()) throw std::runtime_error("Camera actor name extent");
    std::string result;
    for(std::size_t i=std::size_t(start);i<level.dpsx.size()&&result.size()<64;++i) {
        const auto c=level.dpsx[i];if(!c) return result;
        if(c<32||c>126) throw std::runtime_error("Camera actor name encoding");
        result.push_back(char(c));
    }
    throw std::runtime_error("Camera actor name unterminated");
}
bool same_entry(const ActorScriptEntry& a,const ActorScriptEntry& b) {
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
CameraServiceStatus failure(CameraServiceStatus status,std::string& error,const char* detail) {
    error=detail;return status;
}
struct Links {std::int32_t id,previous,next;};
using Indices=std::unordered_map<std::int32_t,std::size_t>;
std::size_t locate(const Indices& indices,std::int32_t id) {
    const auto found=indices.find(id);
    if(found==indices.end()) throw std::runtime_error("Actor order references an absent ID");
    return found->second;
}
void validate_order(const std::vector<Links>& links,const Indices& indices,std::int32_t head) {
    if(links.empty()) throw std::runtime_error("Actor order is empty");
    if(links[locate(indices,head)].previous!=-1) throw std::runtime_error("Actor head has predecessor");
    for(const auto& item:links) {
        if(item.previous!=-1&&links[locate(indices,item.previous)].next!=item.id)
            throw std::runtime_error("Actor previous link is not reciprocal");
        if(item.next!=-1&&links[locate(indices,item.next)].previous!=item.id)
            throw std::runtime_error("Actor next link is not reciprocal");
    }
    std::vector<bool> visited(links.size(),false);
    auto id=head;std::size_t count=0;
    while(id!=-1) {
        const auto i=locate(indices,id);
        if(visited[i]) throw std::runtime_error("Actor order has a cycle");
        visited[i]=true;++count;id=links[i].next;
    }
    if(count!=links.size()) throw std::runtime_error("Actor order is disconnected");
}
} // namespace

bool prepare_camera_binding_leaves(const std::filesystem::path& path,CameraBindingLeafProfile& out,std::string& error) {
    error.clear();
    try {
        std::ifstream stream(path,std::ios::binary|std::ios::ate);
        if(!stream) throw std::runtime_error("Camera executable open failed");
        const auto size=stream.tellg();
        if(size<0x800||size>4*1024*1024) throw std::runtime_error("Camera executable size");
        std::vector<std::uint8_t> exe(static_cast<std::size_t>(size));stream.seekg(0);
        stream.read(reinterpret_cast<char*>(exe.data()),std::streamsize(exe.size()));
        if(!stream||std::memcmp(exe.data(),"PS-X EXE",8)) throw std::runtime_error("Camera executable data");
        const std::uint32_t bind_camera[]={0x8C82009C,0x3C030800,0x3C010008,0xAC248A28,0x00431025,0x03E00008,0xAC82009C};
        const std::uint32_t bind_root[]={0x8C82009C,0x3C010008,0xAC248A1C,0x34420800,0x03E00008,0xAC82009C};
        const std::uint32_t bind_player[]={0x3C010008,0xAC248A30,0x03E00008,0};
        const std::uint32_t order_after_root[]={0x3C050008,0x8CA58A1C,0x27BDFFE8,0xAFBF0010,0x0C00F916,0,
            0x8FBF0010,0,0x03E00008,0x27BD0018};
        const std::uint32_t order_before_camera[]={0x3C050008,0x8CA58A28,0x27BDFFE8,0xAFBF0010,0x0C00F933,0,
            0x8FBF0010,0,0x03E00008,0x27BD0018};
        const std::uint32_t list_after[]={
            0x10A00015,0,0x8C820010,0x8C83000C,0x10400003,0,0x0800F920,0xAC43000C,
            0x3C010008,0xAC238A34,0x10600004,0,0x8C820010,0,0xAC620010,0x8CA2000C,0,
            0xAC82000C,0xAC440010,0xAC850010,0x03E00008,0xACA4000C,0x8C820000,0x8C83009C,
            0x2442FFFC,0x34630002,0xAC820000,0x03E00008,0xAC83009C};
        const std::uint32_t list_before[]={
            0x10A0001B,0,0x8C820010,0x8C83000C,0x10400003,0,0x0800F93D,0xAC43000C,
            0x3C010008,0xAC238A34,0x10600004,0,0x8C820010,0,0xAC620010,0x8CA20010,0,
            0x10400003,0,0x0800F94A,0xAC44000C,0x3C010008,0xAC248A34,0x8CA20010,
            0xAC85000C,0xAC820010,0x03E00008,0xACA40010,0x8C820000,0x8C83009C,
            0x2442FFFC,0x34630002,0xAC820000,0x03E00008,0xAC83009C};
        const std::uint32_t debug_cf[]={0x8c820000,0,0x24430004,0xac830000,0x8c430004,0x24420008,0xac820000,0x00431021,0x03e00008,0xac820020};
        code(exe,0x3f10c,debug_cf);
        code(exe,0x3BF08,bind_camera);code(exe,0x3BF60,bind_root);
        const std::uint32_t reset_root[]={0x3C010008,0xAC208A1C};
        const std::uint32_t reset_camera[]={0x3C010008,0xAC208A28};
        const std::uint32_t reset_player[]={0x3C010008,0xAC208A30};
        code(exe,0x36D1C,reset_root);code(exe,0x36D2C,reset_camera);code(exe,0x36D44,reset_player);
        code(exe,0x3BEF0,bind_player);
        code(exe,0x3E5A8,order_after_root);code(exe,0x3FF88,order_before_camera);
        code(exe,0x3E458,list_after);code(exe,0x3E4CC,list_before);
        const std::pair<std::uint32_t,std::uint32_t> dispatches[]={
            {0x6B314,0x3f10c},{0x6B2A8,0x3BF60},{0x6B2F0,0x3BF08},{0x6B2F4,0x3BEF0},
            {0x6B388,0x3E5A8},{0x6B598,0x3FF88}};
        for(const auto& dispatch:dispatches)
            if(word(exe,dispatch.first-0x10000+0x800)!=dispatch.second)
                throw std::runtime_error("Camera opcode dispatch differs");
        CameraBindingLeafProfile value;value.ready_=true;out=value;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}

bool prepare_harry_camera_creation(const CastleHubLevelRecords& level,CastleCameraServiceProfile& out,std::string& error) {
    error.clear();try {
        CameraProgramSite camera;
        if(discover_camera_program_site(level,camera,error)!=CameraProgramPresence::Present)return false;
        if(camera.identity!=CameraProgramIdentity::Camera)throw std::runtime_error("Camera Harry creator requires ordinary Camera program");
        if(camera.creation_sites.size()!=1)throw std::runtime_error("Camera Harry creator D9 is absent or ambiguous");
        if(!level.max_actors||level.max_actors>4096)throw std::runtime_error("Camera normal pool capacity differs");
        CastleCameraServiceProfile value;value.camera_spawn=camera.creation_sites.front();
        const auto script=value.camera_spawn.source_script_index;
        if(value.camera_spawn.instruction_word!=0x3138/4)throw std::runtime_error("Camera creator path is not recovered Harry D9");
        const auto& bank=level.scripts.at(script);
        if(resolve_actor_script_entry(level,bank.payload.offset+0x2f04,value.root_entry)!=ActorInstantiationStatus::Ok||value.root_entry.script_index!=script||debug_name(level,value.root_entry)!="HarryPotter")throw std::runtime_error("Camera creator own Harry entry/metadata differs");
        const std::uint32_t spawn[]={0xB1,camera.entry.dpsx_offset,0xD9,0,15,6,0x248000,0,0xC7,0xB4};
        script_words(bank,0x3130,spawn);
        std::int32_t owner=-1;
        for(std::size_t i=0;i<level.actors.size();++i){const auto& actor=level.actors[i];
            if(actor.script_index!=script||actor.entry_byte_offset!=0x2f04)continue;
            if(owner!=-1)throw std::runtime_error("Camera Harry creator static entry owner is ambiguous");
            if(actor.entry_offset!=value.root_entry.dpsx_offset)throw std::runtime_error("Camera Harry creator map entry provenance differs");
            owner=static_cast<std::int32_t>(i);
        }
        if(owner<0)throw std::runtime_error("Camera Harry creator static entry owner absent");
        value.root_actor_id=owner;value.camera_entry=camera.entry;value.camera_debug_name="Camera";
        value.root_bind_word=0x3154/4;value.player_bind_word=0x3150/4;
        value.camera_bind_word=0x13dc/4;value.camera_order_word=0x13e0/4;value.camera_continuation_word=0x13e4/4;
        value.max_active_actors=level.max_actors;out=std::move(value);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool prepare_castle_camera_service(const std::filesystem::path& path,const CastleHubLevelRecords& level,CastleCameraServiceProfile& out,std::string& error) {
    CameraBindingLeafProfile leaves;CastleCameraServiceProfile value;
    if(!prepare_camera_binding_leaves(path,leaves,error)||!prepare_harry_camera_creation(level,value,error))return false;
    value.binding_leaves=leaves;value.ready=true;out=std::move(value);return true;
}

CameraServiceStatus reset_camera_binding_leaves(const CameraBindingLeafProfile& profile,CameraServiceBindings& bindings,std::string& error) {
    error.clear();
    if(!profile.ready())return failure(CameraServiceStatus::InvalidProfile,error,"Qualified binding reset leaves required");
    if(bindings.camera_write.sequence==std::numeric_limits<std::uint64_t>::max()||bindings.root_write.sequence==std::numeric_limits<std::uint64_t>::max()||bindings.player_write.sequence==std::numeric_limits<std::uint64_t>::max())return failure(CameraServiceStatus::InvalidSource,error,"Binding write sequence exhausted");
    CameraServiceBindings value;
    value.camera_write.producer=value.root_write.producer=value.player_write.producer=CameraServiceBindings::CameraWrite::Producer::SceneReset;
    value.camera_write.sequence=bindings.camera_write.sequence+1;
    value.root_write.sequence=bindings.root_write.sequence+1;value.player_write.sequence=bindings.player_write.sequence+1;
    bindings=value;return CameraServiceStatus::Ok;
}
CameraServiceStatus reset_camera_service_bindings(const CastleCameraServiceProfile& profile,CameraServiceBindings& bindings,std::string& error) {
    if(!profile.ready)return failure(CameraServiceStatus::InvalidProfile,error,"Qualified camera reset source required");
    return reset_camera_binding_leaves(profile.binding_leaves,bindings,error);
}
CameraServiceStatus invalidate_camera_binding_restore(std::uint32_t opcode,CameraServiceBindings& bindings,std::string& error) {
    error.clear();if(opcode!=0xca&&opcode!=0x127)return failure(CameraServiceStatus::InvalidSource,error,"Unknown binding restore opcode");
    auto value=bindings;auto& first=opcode==0xca?value.camera_write:value.root_write;
    if(first.sequence==std::numeric_limits<std::uint64_t>::max()||value.player_write.sequence==std::numeric_limits<std::uint64_t>::max())return failure(CameraServiceStatus::InvalidSource,error,"Binding invalidation sequence exhausted");
    const auto seq=first.sequence+1,playerseq=value.player_write.sequence+1;
    first={};first.sequence=seq;value.player_write={};value.player_write.sequence=playerseq;
    bindings=value;return CameraServiceStatus::Ok;
}

CameraServiceStatus apply_camera_binding(const CastleCameraServiceProfile& profile,
    CameraBindCall call,ActorInstance& actor,CameraServiceBindings& bindings,
    CameraServiceCallResult& out,std::string& error) {
    error.clear();
    if(!profile.ready) return failure(CameraServiceStatus::InvalidProfile,error,"Camera profile is not ready");
    if(profile.root_actor_id!=13||profile.root_entry.script_index!=11||profile.root_entry.dpsx_offset!=0x738a8||profile.camera_entry.script_index!=53||profile.camera_entry.dpsx_offset!=0x92cd0)
        return failure(CameraServiceStatus::InvalidSource,error,"Cursorless binding adapter supports historical first-map fixture only");
    if(actor.actor_id<0) return failure(CameraServiceStatus::InvalidActor,error,"Camera binding requires actual actor ID");
    const bool camera=call==CameraBindCall::CameraChildC6;
    const bool player=call==CameraBindCall::HarryPlayerC7;
    if(!camera&&!player&&call!=CameraBindCall::HarryRootB4)
        return failure(CameraServiceStatus::InvalidSource,error,"Camera binding opcode");
    if(!same_entry(actor.entry,camera?profile.camera_entry:profile.root_entry))
        return failure(CameraServiceStatus::InvalidSource,error,"Camera binding actor source entry differs");
    const auto source_offset=std::uint64_t(actor.entry.dpsx_offset)+
        (camera&&profile.camera_bind_word>=actor.entry.word_offset?
         std::uint64_t(profile.camera_bind_word-actor.entry.word_offset)*4:0);
    if(camera&&(profile.camera_bind_word<actor.entry.word_offset||source_offset>std::numeric_limits<std::uint32_t>::max()||
       bindings.camera_write.sequence==std::numeric_limits<std::uint64_t>::max()))
        return failure(CameraServiceStatus::InvalidSource,error,"Camera C6 source/write sequence invalid");
    CameraServiceCallResult result;result.caller_actor_id=actor.actor_id;result.target_actor_id=actor.actor_id;
    result.bound=true;result.resume_word=(camera?profile.camera_bind_word:player?profile.player_bind_word:profile.root_bind_word)+1;
    if(!player) actor.flags_9c|=camera?0x08000000:0x800;
    if(camera) {
        bindings.camera_actor_id=actor.actor_id;
        bindings.camera_write.producer=CameraServiceBindings::CameraWrite::Producer::C6;
        ++bindings.camera_write.sequence;bindings.camera_write.actor_id=actor.actor_id;
        bindings.camera_write.source={actor.entry.script_index,profile.camera_bind_word,std::uint32_t(source_offset)};
    }
    else if(player) bindings.player_actor_id=actor.actor_id;
    else bindings.root_actor_id=actor.actor_id;
    out=result;return CameraServiceStatus::Ok;
}

CameraServiceStatus apply_camera_order(const CastleCameraServiceProfile& profile,
    const CastleHubLevelRecords& level,CameraOrderCall call,const ActorScriptEntry& site,
    std::int32_t caller_id,const CameraServiceBindings& bindings,
    std::vector<ActorInstance>& actors,ActorOrderState& order,CameraServiceCallResult& out,
    std::string& error) {
    error.clear();
    try {
        if(!profile.ready) return failure(CameraServiceStatus::InvalidProfile,error,"Camera profile is not ready");
        const bool after=call==CameraOrderCall::CameraAfterRootEC;
        if(!after&&call!=CameraOrderCall::ActorBeforeCamera170)
            return failure(CameraServiceStatus::InvalidSource,error,"Camera order opcode");
        if(site.script_index>=level.scripts.size())
            return failure(CameraServiceStatus::InvalidSource,error,"Camera order script index");
        const auto& script=level.scripts[site.script_index];
        if(site.word_offset>=script.words.size()||site.dpsx_offset!=script.payload.offset+site.word_offset*4||
           script.words[site.word_offset]!=(after?0xECu:0x170u))
            return failure(CameraServiceStatus::InvalidSource,error,"Camera order source call differs");
        if(actors.empty()||actors.size()>profile.max_active_actors)
            return failure(CameraServiceStatus::InvalidActor,error,"Camera order active actor capacity");
        Indices indices;std::vector<Links> links;links.reserve(actors.size());
        for(std::size_t i=0;i<actors.size();++i) {
            const auto& actor=actors[i];
            if(actor.actor_id<0||!indices.emplace(actor.actor_id,i).second)
                return failure(CameraServiceStatus::InvalidActor,error,"Camera order duplicate or absent actor ID");
            links.push_back({actor.actor_id,actor.previous_actor_id,actor.next_actor_id});
        }
        const auto found=indices.find(caller_id);
        if(found==indices.end()) return failure(CameraServiceStatus::InvalidActor,error,"Camera order caller is absent");
        const auto caller=found->second;
        if(actors[caller].entry.script_index!=site.script_index||
           (after&&(!same_entry(actors[caller].entry,profile.camera_entry)||site.word_offset!=profile.camera_order_word)))
            return failure(CameraServiceStatus::InvalidSource,error,"Camera order caller entry differs");
        const auto target_id=after?bindings.root_actor_id:bindings.camera_actor_id;
        CameraServiceCallResult result;result.caller_actor_id=caller_id;result.target_actor_id=target_id;
        if(target_id==-1) {
            result.status=CameraServiceStatus::RetryTargetMissing;result.retry=true;result.resume_word=site.word_offset;
            actors[caller].flags_9c|=2;out=result;return result.status;
        }
        if(target_id==caller_id) return failure(CameraServiceStatus::UnsupportedSelfTarget,error,"Camera order self target");
        const auto target_found=indices.find(target_id);
        if(target_found==indices.end()) return failure(CameraServiceStatus::InvalidActor,error,"Camera binding ID is stale");
        const auto target=target_found->second;
        validate_order(links,indices,order.head_actor_id);
        auto head=order.head_actor_id;
        const auto previous=links[caller].previous,next=links[caller].next;
        if(previous!=-1) links[locate(indices,previous)].next=next;else head=next;
        if(next!=-1) links[locate(indices,next)].previous=previous;
        if(after) {
            const auto following=links[target].next;
            if(following==-1)
                return failure(CameraServiceStatus::UnsupportedListBoundary,error,"Original EC null-successor write is outside this service");
            links[caller].next=following;links[locate(indices,following)].previous=caller_id;
            links[caller].previous=target_id;links[target].next=caller_id;
        } else {
            const auto preceding=links[target].previous;
            if(preceding!=-1) links[locate(indices,preceding)].next=caller_id;else head=caller_id;
            links[caller].previous=preceding;links[caller].next=target_id;links[target].previous=caller_id;
        }
        validate_order(links,indices,head);
        for(std::size_t i=0;i<actors.size();++i) {
            actors[i].previous_actor_id=links[i].previous;actors[i].next_actor_id=links[i].next;
        }
        order.head_actor_id=head;result.reordered=true;result.resume_word=site.word_offset+1;
        out=result;return CameraServiceStatus::Ok;
    } catch(const std::bad_alloc&) {return failure(CameraServiceStatus::AllocationFailure,error,"Camera order allocation");}
    catch(const std::exception& ex) {error=ex.what();return CameraServiceStatus::InvalidOrder;}
}
} // namespace hp1native
