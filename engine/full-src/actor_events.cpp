#include "actor_events.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace hp1native {
namespace {
std::uint32_t word(const std::vector<std::uint8_t>& bytes,std::size_t offset) {
    if(offset>bytes.size()||bytes.size()-offset<4)throw std::runtime_error("Event source extent");
    return std::uint32_t(bytes[offset])|(std::uint32_t(bytes[offset+1])<<8)|
           (std::uint32_t(bytes[offset+2])<<16)|(std::uint32_t(bytes[offset+3])<<24);
}
ActorEventStatus fail(ActorEventStatus status,std::string& error,const char* detail) {
    error=detail;return status;
}
} //namespace
bool prepare_actor_event_service(const std::filesystem::path& path,
    ActorEventServiceProfile& out,std::string& error) {
    error.clear();
    try {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file)throw std::runtime_error("Event executable open failed");
        const auto size=file.tellg();
        if(size<0x800||size>4*1024*1024)throw std::runtime_error("Event executable size");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));file.seekg(0);
        file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        if(!file||!std::equal(bytes.begin(),bytes.begin()+8,"PS-X EXE"))throw std::runtime_error("Event executable format");
        struct Original {std::uint32_t address,extent;std::uint64_t checksum;};
        const Original bodies[]={
            {0x41A24,0xA4,0x5DBD58A9508C065CULL},
            {0x41AC8,0x1C8,0xA68B537B2BE967B2ULL},
            {0x41C90,0x1DC,0x777A461977B7BF7EULL}};
        for(const auto& body:bodies) {
            const auto offset=body.address-0x10000+0x800;
            if(offset>bytes.size()||body.extent>bytes.size()-offset)throw std::runtime_error("Event leaf extent");
            std::uint64_t hash=14695981039346656037ULL;
            for(std::uint32_t i=0;i<body.extent;++i)hash=(hash^bytes[offset+i])*1099511628211ULL;
            if(hash!=body.checksum)throw std::runtime_error("Original event leaf differs");
        }
        const std::pair<std::uint32_t,std::uint32_t> originals[]={
            {0x6B76C,0x41A24},{0x6B770,0x41AC8},{0x6B7A8,0x41C90},
            {0x348AC,0xAE00009C},{0x348B0,0xAE0000A0},{0x348BC,0xAE0000A4},
            {0x34840,0xAE00009C},{0x34848,0xAE0200A0},{0x34A98,0xAC600000}};
        for(const auto& original:originals)
            if(word(bytes,original.first-0x10000+0x800)!=original.second)
                throw std::runtime_error("Original event dispatch/constructor differs");
        ActorEventServiceProfile profile;profile.ready=true;out=profile;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
ActorEventRecipient constructor_actor_event_recipient(ActorInstance& actor) noexcept {
    return {&actor,0,actor.construction_pool==ActorInstance::ConstructionPool::Normal&&actor.normal_defaults_initialized};
}
ActorEventStatus enqueue_actor_event(const ActorEventServiceProfile& profile,
    const ActorEventRequest& request,const ActorEventEnvironment& environment,
    ActorEventResult& out,std::string& error) {
    error.clear();
    if(!profile.ready)return fail(ActorEventStatus::InvalidProfile,error,"Event source profile is not ready");
    if(request.opcode!=0x1E5&&request.opcode!=0x1E6&&request.opcode!=0x1F4)
        return fail(ActorEventStatus::UnsupportedOpcode,error,"Event opcode outside qualified leaves");
    const bool targeted=request.opcode==0x1E5,filtered=request.opcode==0x1F4;
    if(!targeted&&(!environment.normal_complete||!environment.special_complete))
        return fail(ActorEventStatus::IncompleteLists,error,"Event broadcasts require actual normal and special lists");
    try {
        if(environment.recipients.size()>profile.max_active_actors)
            return fail(ActorEventStatus::InvalidActor,error,"Event actor capacity");
        std::unordered_map<std::int32_t,std::size_t> ids;
        for(std::size_t i=0;i<environment.recipients.size();++i) {
            const auto* actor=environment.recipients[i].actor;
            if(!actor||actor->actor_id<0||!ids.emplace(actor->actor_id,i).second)
                return fail(ActorEventStatus::InvalidActor,error,"Event actor ID missing or duplicate");
        }
        std::vector<std::size_t> order;order.reserve(environment.recipients.size());
        ActorEventResult result;
        if(targeted) {
            const auto target=ids.find(request.target_actor_id);
            if(target==ids.end())return fail(ActorEventStatus::MissingTarget,error,"Targeted event actor is absent");
            order.push_back(target->second);
        } else {
            std::vector<bool> visited(environment.recipients.size(),false);
            for(unsigned pool=0;pool<2;++pool) {
                auto id=pool?environment.special_head:environment.normal_head;
                while(id!=-1) {
                    const auto found=ids.find(id);
                    if(found==ids.end()||visited[found->second])
                        return fail(ActorEventStatus::InvalidList,error,"Event list absent actor, cycle or cross-pool duplicate");
                    const auto index=found->second;const auto& actor=*environment.recipients[index].actor;
                    const bool special=actor.construction_pool==ActorInstance::ConstructionPool::Special;
                    if(special!=bool(pool))
                        return fail(ActorEventStatus::InvalidList,error,"Event list pool differs");
                    visited[index]=true;order.push_back(index);
                    if(pool)++result.visited_special;else ++result.visited_normal;
                    id=actor.next_actor_id;
                }
            }
            if(order.size()!=environment.recipients.size())
                return fail(ActorEventStatus::InvalidList,error,"Event recipient omitted from actual lists");
        }
        // Validate every potentially used record before any mutation. A0/9C/mask
        // eligibility does not execute a callback; irrelevant unknown A4 is safe.
        std::vector<std::pair<std::uint32_t*,std::uint32_t>> writes;
        for(const auto index:order) {
            const auto& recipient=environment.recipients[index];auto& actor=*recipient.actor;
            if(!(actor.flags_9c&0x100))continue;
            if(!targeted) {
                if(request.mask&&!recipient.category_mask_known)
                    return fail(ActorEventStatus::UnknownCategoryMask,error,"Active event category mask unknown");
                if(request.mask&&!(recipient.category_mask_a4&request.mask))continue;
                if(filtered&&((actor.flags_a0&0x18000)==0x18000||(actor.flags_a0&0x880)==0x880))continue;
            }
            const auto count=actor.trigger_count_raw&255u;
            if(actor.triggers.size()<count)
                return fail(ActorEventStatus::InvalidTriggerStorage,error,"Event AE count exceeds owned trigger storage");
            if(!count)continue;
            ++result.eligible_recipients;
            for(std::size_t i=0;i<count;++i) {
                auto& trigger=actor.triggers[i];
                if(trigger[0]!=8||trigger[1]!=request.message)continue;
                ++result.matching_records;
                if(!targeted&&!filtered&&trigger[3]&&(actor.flags_a0&0x18000)==0x18000) {
                    ++result.blocked_repeats;continue;
                }
                const auto next=trigger[3]+1u;writes.emplace_back(&trigger[3],next);
                ++result.enqueued_records;if(!next)++result.wrapped_records;
            }
        }
        for(const auto& write:writes)*write.first=write.second;
        result.applied=true;out=result;return ActorEventStatus::Ok;
    }catch(const std::bad_alloc&){return fail(ActorEventStatus::AllocationFailure,error,"Event enqueue allocation");}
     catch(const std::exception& ex){error=ex.what();return ActorEventStatus::InvalidList;}
}
} //namespace hp1native
