#include "actor_message_handlers.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace hp1native {
namespace {
std::uint32_t read32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
std::uint32_t word(const std::vector<std::uint8_t>& data,std::size_t offset) {
    if(offset>data.size()||data.size()-offset<4)throw std::runtime_error("message source extent");
    return read32(data.data()+offset);
}
bool entry_equal(const ActorScriptEntry& a,const ActorScriptEntry& b){
    return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;
}
bool source(const CastleHubLevelRecords& level,const ActorMessageHandlersProfile& profile) {
    HarryMessageServiceSite current;std::string error;
    if(discover_harry_message_service(level,current,error)!=HarryMessageServicePresence::Present)return false;
    const auto& site=profile.source_site();
    if(current.actor_id!=site.actor_id||current.payload!=site.payload||current.metadata_dpsx!=site.metadata_dpsx||
       current.local_count!=site.local_count||current.inbox_count!=site.inbox_count||!entry_equal(current.entry,site.entry))return false;
    for(unsigned k=0;k<2;++k){const auto& a=current.registrations[k];const auto& b=site.registrations[k];
        if(a.slot!=b.slot||a.message!=b.message||!entry_equal(a.create_site,b.create_site)||!entry_equal(a.callback,b.callback))return false;
    }
    return true;
}
bool actor_valid(const ActorMessageHandlersProfile& profile,const ActorInstance& actor) noexcept {
    const auto& site=profile.source_site();
    return actor.actor_id==site.actor_id&&entry_equal(actor.entry,site.entry)&&actor.locals.size()==site.local_count&&
        actor.construction_pool==ActorInstance::ConstructionPool::Normal&&actor.normal_defaults_initialized;
}
ActorMessageRegistration registration(const ActorMessageHandlersProfile& profile,std::uint32_t message) {
    return profile.source_site().registrations[message==0x1000?0:1];
}
ActorMessageHandlerStatus fail(ActorMessageHandlerStatus status,std::string& error,const char* message) {
    error=message;return status;
}
} //namespace
bool prepare_actor_message_handlers(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    ActorMessageHandlersProfile& output,std::string& error) {
    error.clear();
    try {
        HarryMessageServiceSite site;
        if(discover_harry_message_service(level,site,error)!=HarryMessageServicePresence::Present)return false;
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)throw std::runtime_error("message original open");
        const auto size=in.tellg();if(size!=0x69800)throw std::runtime_error("message original size");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))throw std::runtime_error("message original read");
        if(!std::equal(bytes.begin(),bytes.begin()+8,"PS-X EXE")||word(bytes,0x18)!=0x10000||word(bytes,0x1C)!=0x69000)
            throw std::runtime_error("message original header");
        struct Body {std::uint32_t address,extent;std::uint64_t checksum;};
        const Body bodies[]={
            {0x3B8B4,0x178,0xDD10295764442F11ULL}, // actual CreateTrigger, type8 branch only
            {0x55DDC,0x28,0xB5EA3C58B829C7FDULL}, // BA boolean not-equal
            {0x3ECC8,0x28,0x02EED935BAE52E2DULL}, // Global setter43
            {0x3EA20,0x1C,0x12973F84397AD48BULL}, // B2
            {0x35A2C,0x74,0x0D4A6CE7F646FCFCULL}, // type8 pending scheduling
        };
        for(const auto& body:bodies) {
            const auto begin=0x800+body.address-0x10000;
            std::uint64_t hash=14695981039346656037ULL;
            for(std::uint32_t i=0;i<body.extent;++i)hash=(hash^bytes.at(begin+i))*1099511628211ULL;
            if(hash!=body.checksum)throw std::runtime_error("message original body differs");
        }
        const std::pair<std::uint32_t,std::uint32_t> guards[]={
            {0x6B82C,0x3B8B4},{0x6B2C0,0x55DDC},{0x6B908,0x3ECC8},
            {0x6B2A0,0x3EA20},{0x358E8,0x8E02009C},{0x358F0,0x30420040},
            {0x358FC,0x960200AC},{0x35904,0x144000E7}};
        for(const auto& g:guards)if(word(bytes,0x800+g.first-0x10000)!=g.second)throw std::runtime_error("message dispatch guard differs");
        ActorMessageHandlersProfile candidate;candidate.site_=std::move(site);candidate.qualified_=true;candidate.ready=true;output=std::move(candidate);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
ActorMessageHandlerStatus validate_harry_message_owner(const ActorMessageHandlersProfile& profile,
    const CastleHubLevelRecords& level,const ActorInstance& actor,std::string& error) {
    error.clear();
    if(!profile.qualified())return fail(ActorMessageHandlerStatus::InvalidProfile,error,"message profile not qualified");
    if(!source(level,profile))return fail(ActorMessageHandlerStatus::UnsupportedSource,error,"message own source differs");
    if(!actor_valid(profile,actor))return fail(ActorMessageHandlerStatus::InvalidActor,error,"actual Harry entry/locals unavailable");
    if((actor.trigger_count_raw&255)!=profile.source_site().inbox_count||actor.triggers.size()!=profile.source_site().inbox_count)
        return fail(ActorMessageHandlerStatus::InvalidStorage,error,"actual35 trigger records unavailable");
    return ActorMessageHandlerStatus::Ok;
}
ActorMessageHandlerStatus register_harry_cutscene_messages(const ActorMessageHandlersProfile& profile,
    const CastleHubLevelRecords& level,ActorInstance& actor,std::string& error) {
    error.clear();
    const auto admitted=validate_harry_message_owner(profile,level,actor,error);
    if(admitted!=ActorMessageHandlerStatus::Ok)return admitted;
    if((actor.trigger_count_raw&255)!=35||actor.triggers.size()!=35)
        return fail(ActorMessageHandlerStatus::InvalidStorage,error,"actual35 trigger records unavailable");
    const std::array<std::uint32_t,4> empty{};
    if(actor.triggers[12]!=empty||actor.triggers[13]!=empty)
        return fail(ActorMessageHandlerStatus::AlreadyRegistered,error,"live registration cannot be reset");
    for(const auto message:{0x1000u,0x2000u}) {
        const auto r=registration(profile,message);
        actor.triggers[r.slot]={8,message,r.callback.dpsx_offset,0};
    }
    actor.flags_9c|=0x100;
    return ActorMessageHandlerStatus::Ok;
}
ActorMessageHandlerStatus dispatch_harry_cutscene_message(const ActorMessageHandlersProfile& profile,
    const CastleHubLevelRecords& level,ActorInstance& actor,hp1_native::gameplay::Globals& globals,
    std::uint32_t message,ActorMessageHandlerResult& output,std::string& error) {
    error.clear();
    const auto admitted=validate_harry_message_owner(profile,level,actor,error);
    if(admitted!=ActorMessageHandlerStatus::Ok)return admitted;
    if(message!=0x1000&&message!=0x2000)
        return fail(ActorMessageHandlerStatus::UnsupportedMessage,error,"message has no qualified native callback");
    if((actor.trigger_count_raw&255)!=35||actor.triggers.size()!=35)
        return fail(ActorMessageHandlerStatus::InvalidStorage,error,"actual35 trigger records unavailable");
    const auto r=registration(profile,message);auto& inbox=actor.triggers[r.slot];
    if(!(actor.flags_9c&0x100)||inbox[0]!=8||inbox[1]!=message||inbox[2]!=r.callback.dpsx_offset)
        return fail(ActorMessageHandlerStatus::NotRegistered,error,"exact typed callback not registered");
    if(actor.wait||(actor.flags_9c&0x40))return fail(ActorMessageHandlerStatus::DispatchBlocked,error,"original trigger wait/hold gate");
    if(!inbox[3])return fail(ActorMessageHandlerStatus::NoPending,error,"no actual queued message");
    for(std::size_t i=0;i<actor.triggers.size();++i)
        if(i!=r.slot&&actor.triggers[i][0]==8&&actor.triggers[i][3])
            return fail(ActorMessageHandlerStatus::ConcurrentPendingUnsupported,error,"mixed callback order not implemented");
    ActorMessageHandlerResult result;result.status=ActorMessageHandlerStatus::Ok;result.registration=r;
    result.pending_before=inbox[3];result.pending_consumed=inbox[3];result.callbacks_applied=1;
    result.global31_before=globals.values[31];
    if(message==0x1000) {
        result.locals_changed=actor.locals[11]!=0x6000||actor.locals[12]!=0x6000;
        actor.locals[11]=0x6000;actor.locals[12]=0x6000;globals.values[31]=0;
    } else if(actor.locals[11]!=0xC000)globals.values[31]=0x1000;
    result.global31_after=globals.values[31];result.global31_changed=result.global31_before!=result.global31_after;
    inbox[3]=0;output=result;return ActorMessageHandlerStatus::Ok;
}
} //namespace hp1native
