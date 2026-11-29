#include "actor_registry.h"
#include <limits>
#include <stdexcept>
#include <fstream>
#include <algorithm>

namespace hp1native {
const ActorInstance* find_archived_native_actor(const NativeActorRegistry& registry,std::int32_t id) noexcept {
    for(const auto& value:registry.retired_actors)if(value.actor_id==id)return &value;
    return nullptr;
}
bool snapshot_native_normal_deletion_domain(const NativeActorRegistry& registry,std::int32_t target,
    NormalDeletionDomain& out,std::string& error) {
    NormalDeletionDomain value;
    value.ownership=value.attachment_ownership=NormalDeletionOwnership::NativeOwnedPolicy;
    value.complete_attachment_domain=registry.native_empty_auxiliary_policy;
    if(!value.complete_attachment_domain){error="Deletion auxiliary native policy is not owned";return false;}
    value.normal_head=registry.head_actor_id;value.global_78a2c=registry.normal_global_78a2c;
    value.global_7ba68=registry.normal_global_7ba68;
    value.nodes.reserve(registry.actors.size());
    for(const auto& actor:registry.actors) {
        if(actor.actor_id<0||static_cast<std::size_t>(actor.actor_id)>=registry.normal_contexts.size()
           ||static_cast<std::size_t>(actor.actor_id)>=registry.last_child.size()) {
            error="Deletion normal actor companion missing";return false;
        }
        const auto& owned=registry.normal_contexts[static_cast<std::size_t>(actor.actor_id)];
        if(owned.actor_id!=actor.actor_id||owned.owner!=1||!owned.lifetime||!owned.allocated
           ||!owned.references_known||!actor.normal_defaults_initialized
           ||actor.construction_pool!=ActorInstance::ConstructionPool::Normal) {
            error="Deletion current normal references are unknown";return false;
        }
        value.nodes.push_back({actor.actor_id,actor.previous_actor_id,actor.next_actor_id,
            owned.current_parent_d8,registry.last_child[static_cast<std::size_t>(actor.actor_id)],
            owned.current_e0,actor.flags_9c,actor.flags_a0});
        if(actor.actor_id==target)value.preloaded_update_next_7b590=actor.next_actor_id;
    }
    int previous=-1,id=registry.head_actor_id;std::size_t visited=0;
    while(id!=-1) {
        const auto current=std::find_if(value.nodes.begin(),value.nodes.end(),[&](const auto& n){return n.id==id;});
        if(current==value.nodes.end()||current->previous!=previous||++visited>value.nodes.size()) {
            error="Deletion current normal list is not complete/reciprocal";return false;
        }
        previous=id;id=current->next;
    }
    if(visited!=value.nodes.size()||std::none_of(value.nodes.begin(),value.nodes.end(),[&](const auto& n){return n.id==target;})) {
        error="Deletion current normal pool has unreachable/missing target";return false;
    }
    value.complete_normal_links=value.dc_d8_owned=value.e0_owned=true;
    out=std::move(value);error.clear();return true;
}
ActorInstance* find_native_actor(NativeActorRegistry& registry,std::int32_t id) noexcept {
    for(auto& actor:registry.actors)if(actor.actor_id==id)return &actor;
    for(auto& actor:registry.special_actors)if(actor.actor_id==id)return &actor;
    return nullptr;
}
const ActorInstance* find_native_actor(const NativeActorRegistry& registry,std::int32_t id) noexcept {
    for(const auto& actor:registry.actors)if(actor.actor_id==id)return &actor;
    for(const auto& actor:registry.special_actors)if(actor.actor_id==id)return &actor;
    return nullptr;
}
bool initialize_native_actor_registry(const std::filesystem::path& executable,
    const CastleHubLevelRecords& level,NativeActorRegistry& output,std::string& error) {
    error.clear();
    try {
        NativeActorRegistry registry;ActorInstantiationError failure;
        if(load_actor_instantiation_profile(executable,registry.profile,&failure)!=ActorInstantiationStatus::Ok)
            throw std::runtime_error(std::string("Original actor constructor: ")+failure.stage);
        if(!prepare_source_audio_query(executable,registry.audio_profile,error))return false;
        // Qualify the original pool producer/consumer, rather than interpreting
        // the legacy parser field name as KiB. 187D8 shifts the raw count by
        // ten in WORDS; 429B4 converts those words to bytes for allocation.
        std::ifstream original(executable,std::ios::binary);
        const auto source_word=[&](std::uint32_t address) {
            unsigned char bytes[4]{};
            original.seekg(0x800+address-0x10000);
            original.read(reinterpret_cast<char*>(bytes),4);
            if(!original)throw std::runtime_error("Original pool source read");
            return std::uint32_t(bytes[0])|(std::uint32_t(bytes[1])<<8)|
                (std::uint32_t(bytes[2])<<16)|(std::uint32_t(bytes[3])<<24);
        };
        if(source_word(0x187A4)!=0x8E220000u||source_word(0x187AC)!=0xAF821B60u||
           source_word(0x187D8)!=0x00021280u||source_word(0x187DC)!=0xAF821B60u||
           source_word(0x36CEC)!=0x8C849158u||source_word(0x36D9C)!=0x8E430034u||
           source_word(0x429B4)!=0x00102080u||source_word(0x429BC)!=0xA4430008u||
           source_word(0x348B4)!=0xAE0000E0u||source_word(0x348B8)!=0xAE0000DCu||
           source_word(0x348E0)!=0xAE0200D8u||source_word(0x348E4)!=0xAE0000D8u||
           source_word(0x34928)!=0xAE000138u||source_word(0x34930)!=0xAE000144u||
           source_word(0x34BD0)!=0x12600011u||source_word(0x34BEC)!=0xAE00000Cu||
           source_word(0x34BF4)!=0xAC308A3Cu||source_word(0x34C00)!=0xAE02000Cu||
           source_word(0x34C04)!=0xAC500010u||source_word(0x34C0C)!=0xAC308A3Cu||
           source_word(0x34C9C)!=0x12A00004u||source_word(0x34CCC)!=0xAC70000Cu||
           source_word(0x34CD0)!=0xAE00000Cu||source_word(0x34CD8)!=0xAE030010u)
            throw std::runtime_error("Original pool producer differs");
        const std::uint64_t storage=std::uint64_t(level.local_pool_kib)*1024;
        const auto* special_bytes=level.raw_map_header.data()+0x34;
        const std::uint32_t special_capacity=std::uint32_t(special_bytes[0])|
            (std::uint32_t(special_bytes[1])<<8)|(std::uint32_t(special_bytes[2])<<16)|
            (std::uint32_t(special_bytes[3])<<24);
        if(!level.max_actors||storage>std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("Native normal actor pool bounds");
        if(storage<3||!special_capacity||special_capacity>4096)
            throw std::runtime_error("Original pool capacity bounds");
        // Native append-only accounting includes the original three-word
        // allocation headers; this does not implement the full guest heap.
        registry.storage_limit_words=static_cast<std::uint32_t>(storage)-3;
        registry.actors.reserve(level.max_actors);registry.special_actors.reserve(special_capacity);
        const std::uint64_t handles=std::uint64_t(level.actors.size())+level.max_actors;
        if(handles>std::uint64_t(std::numeric_limits<std::int32_t>::max()))
            throw std::runtime_error("Native stable actor handle bounds");
        registry.last_child.assign(static_cast<std::size_t>(handles),-1);
        registry.audio_contexts.resize(static_cast<std::size_t>(handles));
        registry.normal_contexts.resize(static_cast<std::size_t>(handles));
        registry.retired_actors.reserve(level.max_actors);
        // This finite native engine owns no auxiliary attachment producer yet.
        // Empty native domain is declared policy, not an original NULL receipt.
        registry.native_empty_auxiliary_policy=true;
        for(std::size_t i=0;i<level.actors.size();++i) {
            ActorInstance actor;
            const auto status=instantiate_actor_from_map(registry.profile,level,static_cast<std::uint32_t>(i),actor,&failure);
            if(status==ActorInstantiationStatus::Skipped){++registry.skipped_map_records;continue;}
            if(status!=ActorInstantiationStatus::Ok)
                throw std::runtime_error(std::string("Original static actor constructor: ")+failure.stage);
            const bool special=(level.actors[i].locals>>16)!=0;
            auto& list=special?registry.special_actors:registry.actors;
            const auto max_count=special?special_capacity:level.max_actors;
            if(list.size()>=max_count||
               actor.allocation_word_count+3>registry.storage_limit_words-registry.storage_used_words)
                throw std::runtime_error(std::string("Native static actor pool capacity at record ")+std::to_string(i)+
                    " list="+std::to_string(list.size())+" limit="+std::to_string(max_count)+
                    " words="+std::to_string(registry.storage_used_words)+" add="+std::to_string(actor.allocation_word_count)+
                    " word_limit="+std::to_string(registry.storage_limit_words));
            // Static normal descriptors (type0, s5=0) append at34CCC;
            // special actors prepend at34C00..34C0C. Keep vector storage in
            // construction order; only the linked list represents source order.
            actor.previous_actor_id=special||list.empty()?-1:list.back().actor_id;
            actor.next_actor_id=special?registry.special_head_actor_id:-1;
            SourceAudioActorContext context;
            const bool audio_ready=special
                ?initialize_source_special_actor_audio_context(registry.audio_profile,actor,1,1,context,error)
                :initialize_source_actor_audio_context(registry.audio_profile,actor,1,1,context,error);
            if(!audio_ready)return false;
            registry.audio_contexts.at(static_cast<std::size_t>(actor.actor_id))=context;
            if(!special)registry.normal_contexts.at(static_cast<std::size_t>(actor.actor_id))=
                {actor.actor_id,-1,-1,1,1,static_cast<std::uint64_t>(actor.actor_id)+1,
                 actor.allocation_word_count,true,true,true,true};
            if(special) {
                if(registry.special_head_actor_id!=-1)
                    find_native_actor(registry,registry.special_head_actor_id)->previous_actor_id=actor.actor_id;
                registry.special_head_actor_id=actor.actor_id;
            } else if(!list.empty())list.back().next_actor_id=actor.actor_id;
            else registry.head_actor_id=actor.actor_id;
            registry.storage_used_words+=actor.allocation_word_count+3;
            list.push_back(std::move(actor));
        }
        output=std::move(registry);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool spawn_native_actor(NativeActorRegistry& registry,const CastleHubLevelRecords& level,
    const ActorD9Descriptor& descriptor,const ActorParentSnapshot& parent,
    const std::int32_t* parameters,std::size_t count,std::int32_t& new_id,std::string& error) {
    error.clear();
    try {
        const auto* actual_parent=find_native_actor(registry,parent.actor_id);
        bool normal_parent=false;
        for(const auto& value:registry.actors)if(value.actor_id==parent.actor_id)normal_parent=true;
        if(!normal_parent || (parent.flags_a0&0x20000u))
            throw std::runtime_error("D9 special-parent list insertion is outside this finite registry");
        if(!actual_parent||!parent.available||actual_parent->next_actor_id!=parent.next_actor_id||
           actual_parent->flags_a0!=parent.flags_a0||actual_parent->pose.position!=parent.pose.position||
           actual_parent->pose.angles_q12!=parent.pose.angles_q12||
           actual_parent->pose.rotation_padding!=parent.pose.rotation_padding||
           actual_parent->pose.position_padding!=parent.pose.position_padding||
           actual_parent->pose.rotation_padding_known!=parent.pose.rotation_padding_known||
           actual_parent->waypoints.first!=parent.waypoints.first||
           actual_parent->waypoints.last!=parent.waypoints.last||
           actual_parent->waypoints.current!=parent.waypoints.current)
            throw std::runtime_error("D9 parent snapshot is stale");
        if(parent.next_actor_id!=-1) {
            const auto* following=find_native_actor(registry,parent.next_actor_id);
            if(!following||following->previous_actor_id!=parent.actor_id)
                throw std::runtime_error("D9 following actor link is not reciprocal");
        }
        if(registry.storage_used_words>registry.storage_limit_words)
            throw std::runtime_error("D9 native storage accounting");
        const auto handles=registry.normal_contexts.size();
        if(handles!=registry.audio_contexts.size()||handles!=registry.last_child.size()||
           handles!=std::uint64_t(level.actors.size())+level.max_actors)
            throw std::runtime_error("D9 owned handle sidecars differ");
        std::int32_t candidate=-1;
        // Initial map IDs remain reserved even when a source record is skipped.
        // Stable IDs simplify provenance; this allocation policy is native.
        for(std::uint32_t i=static_cast<std::uint32_t>(level.actors.size());i<handles;++i)
            if(!find_native_actor(registry,static_cast<std::int32_t>(i))
               &&!find_archived_native_actor(registry,static_cast<std::int32_t>(i))){candidate=static_cast<std::int32_t>(i);break;}
        ActorInstantiationCapacity capacity;
        capacity.normal_handle_capacity=static_cast<std::uint32_t>(handles);
        capacity.active_actor_count=static_cast<std::uint32_t>(registry.actors.size());
        capacity.free_slot_available=candidate>=0;capacity.new_actor_id=candidate;
        const auto remaining=registry.storage_limit_words-registry.storage_used_words;
        capacity.available_storage_words=remaining>3?remaining-3:0;
        ActorInstance actor;ActorD9LinkEffects effects;ActorInstantiationError failure;
        if(instantiate_actor_d9(registry.profile,level,descriptor,parent,parameters,count,capacity,actor,effects,&failure)
           !=ActorInstantiationStatus::Ok)
            throw std::runtime_error(std::string("Original D9: ")+failure.stage);
        if(effects.insert_after_actor!=parent.actor_id||effects.following_actor!=parent.next_actor_id||
           parent.actor_id<0||std::size_t(parent.actor_id)>=registry.last_child.size())
            throw std::runtime_error("D9 constructor link effects differ");
        SourceAudioActorContext context;
        if(candidate<0||static_cast<std::size_t>(candidate)>=registry.audio_contexts.size()
           ||registry.audio_contexts[static_cast<std::size_t>(candidate)].actor_id!=-1)
            throw std::runtime_error("D9 audio companion slot is not fresh");
        if(!initialize_source_actor_audio_context(registry.audio_profile,actor,1,1,context,error))return false;
        // All checks precede insertion. Reserved vector storage prevents reference
        // invalidation; nevertheless look actors up again after insertion.
        registry.actors.push_back(std::move(actor));
        registry.audio_contexts[static_cast<std::size_t>(candidate)]=context;
        registry.normal_contexts[static_cast<std::size_t>(candidate)]=
            {candidate,parent.actor_id,-1,1,1,static_cast<std::uint64_t>(candidate)+1,
             registry.actors.back().allocation_word_count,true,true,true,true};
        auto* inserted=find_native_actor(registry,candidate);
        find_native_actor(registry,parent.actor_id)->next_actor_id=candidate;
        if(parent.next_actor_id!=-1)find_native_actor(registry,parent.next_actor_id)->previous_actor_id=candidate;
        if(effects.set_parent_last_child)registry.last_child[std::size_t(parent.actor_id)]=candidate;
        if(effects.set_update_new_actor_cursor)registry.new_actor_cursor=candidate;
        registry.storage_used_words+=inserted->allocation_word_count+3;
        new_id=candidate;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} // namespace hp1native
