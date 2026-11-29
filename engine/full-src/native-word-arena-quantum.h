#pragma once
#include <cstdio>
#include "word_arena_reference_bank.h"
#include "recovered_gameplay.h"
#include <algorithm>
#include <cstring>
#include <utility>
namespace hp1native {
struct QuantumWordArena {
    const WordArenaProfile* profile=nullptr;
    OwnedWordArena* arena=nullptr;
    WordArenaReferenceBank* references=nullptr;
    std::uint64_t world_generation=0,published_before=0,publication_sequence=0;
    unsigned calls=0;bool staged=false;
    hp1_native::gameplay::SceneReferenceDomain scene_references{};
    // r607 item 176: actor bridge (caller-owned QuantumActorReferences): encode a token to its raw slot word, issue a token for a raw slot.
    void* actor_user=nullptr;
    bool (*actor_encode)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*actor_issue)(void*,std::uint32_t,std::int32_t&,std::uint32_t&)=nullptr;
    static bool allocate(void* user,std::uint32_t words,std::int32_t& token,std::uint32_t& origin){
        if(!user)return false;
        auto& self=*static_cast<QuantumWordArena*>(user);
        if(self.staged||!self.profile||!self.arena||!self.references||!self.world_generation||
            self.arena->snapshot().generation!=self.world_generation||
            (self.references->world_generation&&self.references->world_generation!=self.world_generation)||
            self.publication_sequence<=self.published_before)return false;
        try{
            auto next=*self.arena;auto bank=*self.references;
            const auto previous=std::max(next.snapshot().last_sequence,bank.operation_sequence);
            if(previous==std::numeric_limits<std::uint64_t>::max()||bank.handles.size()>=std::size_t(std::numeric_limits<std::int32_t>::max()))return false;
            WordArenaAllocation allocation;std::string error;
            if(!allocate_word_arena(*self.profile,{true,0x42a00,words,self.world_generation,previous+1},next,allocation,error))return false;
            WordArenaBuffer buffer;
            if(allocation.present&&!bind_word_arena_buffer(*self.profile,next,allocation,buffer,error))return false;
            bank.world_generation=self.world_generation;bank.operation_sequence=previous+1;
            bank.handles.push_back({allocation,buffer});const auto value=std::int32_t(bank.handles.size());
            WordArenaReferenceResolver resolver{self.profile,&next,&bank,self.world_generation};std::uint32_t raw=0;
            if(!WordArenaReferenceResolver::encode(&resolver,value,word_arena_reference_origin,raw))return false;
            *self.arena=std::move(next);*self.references=std::move(bank);++self.calls;
            token=value;origin=word_arena_reference_origin;return true;
        }catch(...){return false;}
    }
    // r607: ASL 0x1AE: release the buffer a base (offset 0) 0x1AD reference names through 0x4275C; a derived (offset) reference or a
    // NULL allocation refuses (the source would free an interior pointer).
    static bool release(void* user,std::int32_t token,std::uint32_t origin){
        if(!user)return false;
        auto& self=*static_cast<QuantumWordArena*>(user);
        if(self.staged||!self.profile||!self.arena||!self.references||self.publication_sequence<=self.published_before)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t raw=0;
        if(!WordArenaReferenceResolver::encode(&resolver,token,origin,raw))return false;
        try{
            const auto handle=self.references->handles[std::size_t(token)-1];
            if(handle.encoded_offset||!handle.allocation.present)return false;
            auto next=*self.arena;auto bank=*self.references;std::string error;
            const auto previous=std::max(next.snapshot().last_sequence,bank.operation_sequence);
            if(previous==std::numeric_limits<std::uint64_t>::max())return false;
            // r607 item 172: capture the raw pointer word of every live handle (base and derived) on this allocation before it is freed.
            for(std::size_t i=0;i<bank.handles.size();++i){auto& h=bank.handles[i];
                if(h.released||!h.allocation.present||h.allocation.raw_coordinate!=handle.allocation.raw_coordinate||h.allocation.sequence!=handle.allocation.sequence||h.allocation.generation!=handle.allocation.generation)continue;
                std::uint32_t hr=0;if(!WordArenaReferenceResolver::encode(&resolver,std::int32_t(i+1),word_arena_reference_origin,hr))return false;
                h.released=true;h.released_raw=hr;}
            if(!release_word_arena(*self.profile,{true,0x4275c,self.world_generation,previous+1},next,handle.allocation,error))return false;
            bank.operation_sequence=previous+1;*self.arena=std::move(next);*self.references=std::move(bank);++self.calls;return true;
        }catch(...){return false;}
    }
    static bool offset(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t delta,std::int32_t& out,std::uint32_t& outOrigin){
        if(!user)return false;
        auto& self=*static_cast<QuantumWordArena*>(user);
        if(self.staged||!self.references||self.publication_sequence<=self.published_before)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t raw=0;
        if(!WordArenaReferenceResolver::encode(&resolver,token,origin,raw))return false;
        try{
            auto& handles=self.references->handles;
            auto derived=handles[std::size_t(token)-1];derived.encoded_offset+=delta;
            if(!WordArenaReferenceResolver::encode_reference(resolver,derived,raw))return false;
            // The receipt sequence distinguishes a new allocation at a reused address.
            const auto found=std::find_if(handles.begin(),handles.end(),[&](const auto& current){
                return !current.released&&current.encoded_offset==derived.encoded_offset&&
                       same_allocation(current.allocation,derived.allocation);
            });
            const auto index=std::size_t(found-handles.begin());
            if(found==handles.end()){
                if(index>=std::size_t(std::numeric_limits<std::int32_t>::max()))return false;
                handles.push_back(derived);
            }
            out=std::int32_t(index+1);outOrigin=word_arena_reference_origin;return true;
        }catch(...){return false;}
    }
    static bool store(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t value){
        std::int32_t scalar;std::memcpy(&scalar,&value,4);return store_value(user,token,origin,scalar,hp1_native::gameplay::ValueKind::Integer,0);
    }
    static bool store_value(void* user,std::int32_t token,std::uint32_t origin,std::int32_t value,hp1_native::gameplay::ValueKind kind,std::uint32_t valueOrigin){
        if(!user)return false;
        auto& self=*static_cast<QuantumWordArena*>(user);
        if(self.staged||!self.references||self.publication_sequence<=self.published_before)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t encoded=0;
        if(!WordArenaReferenceResolver::encode(&resolver,token,origin,encoded))return false;
        const auto& h=self.references->handles[std::size_t(token)-1];if(!h.allocation.present)return false;
        const auto address=encoded>>10,base=h.allocation.raw_coordinate&0x1fffffffu;
        if(address<base||(address-base)%4)return false;
        const auto index=(address-base)/4;
        std::uint32_t encodedValue=std::uint32_t(value);
        const bool actor=kind==hp1_native::gameplay::ValueKind::ActorReference;
        if(kind==hp1_native::gameplay::ValueKind::SceneReference){if(!self.scene_references.encode(value,valueOrigin,encodedValue))return false;}
        else if(actor){if(!self.actor_encode||!self.actor_encode(self.actor_user,value,valueOrigin,encodedValue))return false;} // r607 item 176: raw slot / NULL
        else if(kind!=hp1_native::gameplay::ValueKind::Integer||valueOrigin)return false;
        try{auto arena=*self.arena;auto bank=*self.references;const auto previous=std::max(arena.snapshot().last_sequence,bank.operation_sequence);
            if(previous==std::numeric_limits<std::uint64_t>::max())return false;
            std::string error;if(!store_word_arena_buffer(*self.profile,{true,0x40368,self.world_generation,previous+1},arena,h.buffer,index,encodedValue,error))return false;
            set_scene_cell(bank,h.allocation,index,kind==hp1_native::gameplay::ValueKind::SceneReference?valueOrigin:0,actor);
            bank.operation_sequence=previous+1;*self.arena=std::move(arena);*self.references=std::move(bank);++self.calls;return true;
        }catch(...){return false;}
    }
    static bool same_allocation(const WordArenaAllocation& a,const WordArenaAllocation& b)noexcept{
        return a.present==b.present&&a.raw_coordinate==b.raw_coordinate&&a.requested_words==b.requested_words&&a.generation==b.generation&&a.sequence==b.sequence;
    }
    static void set_scene_cell(WordArenaReferenceBank& bank,const WordArenaAllocation& allocation,std::uint32_t word,std::uint32_t owner,bool actor=false){
        auto found=std::find_if(bank.scene_cells.begin(),bank.scene_cells.end(),[&](const auto& cell){return same_allocation(cell.allocation,allocation)&&cell.word==word;});
        if(found!=bank.scene_cells.end()){if(owner||actor){found->scene_owner=owner;found->actor=actor;}else{bank.scene_cells.erase(found);}}
        else if(owner||actor){bank.scene_cells.push_back({allocation,word,owner,actor});}
    }
    static bool read_cell(const WordArenaProfile& profile,const OwnedWordArena& arena,const WordArenaReferenceBank& bank,const WordArenaReference& h,std::uint32_t index,
        const hp1_native::gameplay::SceneReferenceDomain& domain,std::int32_t& value,hp1_native::gameplay::ValueKind& kind,std::uint32_t& origin){
        std::uint32_t raw=0;std::string error;if(!read_word_arena_buffer(profile,arena,h.buffer,index,raw,error))return false;
        const auto found=std::find_if(bank.scene_cells.begin(),bank.scene_cells.end(),[&](const auto& cell){return same_allocation(cell.allocation,h.allocation)&&cell.word==index;});
        auto nextKind=hp1_native::gameplay::ValueKind::Integer;std::uint32_t nextOrigin=0,logical=raw;
        if(found!=bank.scene_cells.end()&&found->actor){
            // r607 item 176: raw actor word; value = the raw slot (or 0), the caller converts it to a token through actor_issue.
            nextKind=hp1_native::gameplay::ValueKind::ActorReference;nextOrigin=0;
        }else if(found!=bank.scene_cells.end()){
            if(raw<domain.base)return false;
            logical=raw-domain.base;std::int32_t offset;std::memcpy(&offset,&logical,4);std::uint32_t projected=0;
            if(!domain.encode(offset,found->scene_owner,projected)||projected!=raw)return false;
            nextKind=hp1_native::gameplay::ValueKind::SceneReference;nextOrigin=found->scene_owner;
        }
        std::memcpy(&value,&logical,4);kind=nextKind;origin=nextOrigin;return true;
    }
    static bool read_value(void* user,std::int32_t token,std::uint32_t origin,std::int32_t& value,hp1_native::gameplay::ValueKind& kind,std::uint32_t& valueOrigin){
        if(!user)return false;
        const auto& self=*static_cast<QuantumWordArena*>(user);if(!self.profile||!self.arena||!self.references||self.staged)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t encoded=0;
        if(!WordArenaReferenceResolver::encode(&resolver,token,origin,encoded))return false;
        const auto& h=self.references->handles[std::size_t(token)-1];if(!h.allocation.present)return false;
        const auto address=encoded>>10,base=h.allocation.raw_coordinate&0x1fffffffu;
        if(address<base||(address-base)%4)return false;
        std::int32_t v=0;hp1_native::gameplay::ValueKind k{};std::uint32_t o=0;const auto word=(address-base)/4;
        if(word>=h.allocation.requested_words){
            // r607 item 224: source 0x1AF is a plain lw at buffer + 4*index with no bound. T1L3M001 s19 (DADA lesson manager) keeps its
            // round counter (script word 290) across a lesson restart and reads round-length buffer word 256 at index 4 of 4. The word past
            // the logical end is read from the known arena bytes as an Integer (no scene/actor cell can live outside the allocation).
            std::uint32_t raw=0;std::string error;
            if(!read_word_arena_past_buffer(*self.profile,*self.arena,h.buffer,word,raw,error))return false;
            std::memcpy(&value,&raw,4);kind=hp1_native::gameplay::ValueKind::Integer;valueOrigin=0;
            std::fprintf(stderr,"WORD_ARENA_PAST_END token=%d index=%u words=%u value=%08X\n",token,word,unsigned(h.allocation.requested_words),raw);
            return true;
        }
        if(!read_cell(*self.profile,*self.arena,*self.references,h,word,self.scene_references,v,k,o))return false;
        if(k==hp1_native::gameplay::ValueKind::ActorReference){ // r607 item 176
            if(!self.actor_issue||!self.actor_issue(self.actor_user,std::uint32_t(v),v,o))return false;
        }
        value=v;kind=k;valueOrigin=o;return true;
    }
    // Original 40398: unsigned Q12 count, first equal source word, index Q12.
    // Only visited cells are read: an early match does not depend on later data.
    static bool find_value(void* user,std::int32_t token,std::uint32_t origin,std::int32_t needle,
        hp1_native::gameplay::ValueKind needleKind,std::uint32_t needleOrigin,std::int32_t& result){
        using Kind=hp1_native::gameplay::ValueKind;
        if(!user)return false;
        const auto& self=*static_cast<QuantumWordArena*>(user);
        if(!self.profile||!self.arena||!self.references||self.staged)return false;
        std::uint32_t wanted=std::uint32_t(needle);
        if(needleKind==Kind::SceneReference){if(!self.scene_references.encode(needle,needleOrigin,wanted))return false;}
        else if(needleKind==Kind::ActorReference){if(!self.actor_encode||!self.actor_encode(self.actor_user,needle,needleOrigin,wanted))return false;} // r607 item 176
        else if(needleKind!=Kind::Integer||needleOrigin)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t encoded=0;
        if(!WordArenaReferenceResolver::encode(&resolver,token,origin,encoded))return false;
        const auto& h=self.references->handles[std::size_t(token)-1];if(!h.allocation.present)return false;
        const auto address=encoded>>10,base=h.allocation.raw_coordinate&0x1fffffffu;
        if(address<base||(address-base)%4)return false;
        const auto first=(address-base)/4;
        std::int32_t count=0;Kind kind{};std::uint32_t owner=0;
        if(!read_cell(*self.profile,*self.arena,*self.references,h,first,self.scene_references,count,kind,owner)||kind!=Kind::Integer||owner)return false;
        const auto limit=std::uint32_t(count);std::uint32_t index=4096;
        for(std::uint64_t cell=std::uint64_t(first)+1;limit>=index;++cell,index+=4096u){
            if(cell>std::numeric_limits<std::uint32_t>::max())return false;
            std::int32_t value=0;std::uint32_t valueOrigin=0;Kind valueKind{};
            if(!read_cell(*self.profile,*self.arena,*self.references,h,std::uint32_t(cell),self.scene_references,value,valueKind,valueOrigin))return false;
            std::uint32_t raw=std::uint32_t(value);
            if(valueKind==Kind::SceneReference){if(!self.scene_references.encode(value,valueOrigin,raw))return false;}
            else if(valueKind==Kind::ActorReference){} // r607 item 176: raw slot word as stored
            else if(valueKind!=Kind::Integer||valueOrigin)return false;
            if(raw==wanted){std::memcpy(&result,&index,4);return true;}
        }
        result=0;return true;
    }
    static bool copy(void* user,std::int32_t src,std::uint32_t srcOrigin,std::int32_t dst,std::uint32_t dstOrigin,std::int32_t words){
        if(!user||words<0)return false; // Native bounds policy; original byte count can wrap.
        auto& self=*static_cast<QuantumWordArena*>(user);
        if(self.staged||!self.references||self.publication_sequence<=self.published_before)return false;
        WordArenaReferenceResolver resolver{self.profile,self.arena,self.references,self.world_generation};std::uint32_t srcEncoded=0,dstEncoded=0;
        if(!WordArenaReferenceResolver::encode(&resolver,src,srcOrigin,srcEncoded)||!WordArenaReferenceResolver::encode(&resolver,dst,dstOrigin,dstEncoded))return false;
        const auto& source=self.references->handles[std::size_t(src)-1];const auto& destination=self.references->handles[std::size_t(dst)-1];
        if(!source.allocation.present||!destination.allocation.present)return false;
        const auto srcAddress=srcEncoded>>10,dstAddress=dstEncoded>>10;
        const auto srcBase=source.allocation.raw_coordinate&0x1fffffffu,dstBase=destination.allocation.raw_coordinate&0x1fffffffu;
        if(srcAddress<srcBase||dstAddress<dstBase||(srcAddress-srcBase)%4||(dstAddress-dstBase)%4)return false;
        try{auto arena=*self.arena;auto bank=*self.references;const auto previous=std::max(arena.snapshot().last_sequence,bank.operation_sequence);
            if(previous==std::numeric_limits<std::uint64_t>::max())return false;
            std::vector<std::pair<std::uint32_t,std::uint32_t>> tags;std::vector<std::uint32_t> actorTags; // r607 item 176
            const auto firstSource=(srcAddress-srcBase)/4,firstDestination=(dstAddress-dstBase)/4;
            for(const auto& cell:bank.scene_cells){
                if(!same_allocation(cell.allocation,source.allocation)||cell.word<firstSource||std::uint64_t(cell.word)>=std::uint64_t(firstSource)+std::uint32_t(words))continue;
                std::int32_t logical=0;hp1_native::gameplay::ValueKind kind{};std::uint32_t owner=0;
                if(!read_cell(*self.profile,arena,bank,source,cell.word,self.scene_references,logical,kind,owner))return false;
                if(cell.actor){actorTags.push_back(cell.word-firstSource);}else{tags.push_back({cell.word-firstSource,owner});}
            }
            std::string error;if(!copy_word_arena_range(*self.profile,{true,0x40418,self.world_generation,previous+1},arena,
                source.buffer,(srcAddress-srcBase)/4,destination.buffer,(dstAddress-dstBase)/4,std::uint32_t(words),error))return false;
            bank.scene_cells.erase(std::remove_if(bank.scene_cells.begin(),bank.scene_cells.end(),[&](const auto& cell){return same_allocation(cell.allocation,destination.allocation)&&cell.word>=firstDestination&&std::uint64_t(cell.word)<std::uint64_t(firstDestination)+std::uint32_t(words);}),bank.scene_cells.end());
            for(const auto& tag:tags){set_scene_cell(bank,destination.allocation,firstDestination+tag.first,tag.second);}
            for(const auto word:actorTags){set_scene_cell(bank,destination.allocation,firstDestination+word,0,true);}
            bank.operation_sequence=previous+1;*self.arena=std::move(arena);*self.references=std::move(bank);++self.calls;return true;
        }catch(...){return false;}
    }
    bool stage_writeback()noexcept{
        if(staged)return false;
        if(!calls){staged=true;return true;}
        if(!arena||!references||references->world_generation!=world_generation||
            arena->snapshot().generation!=world_generation||arena->snapshot().last_sequence!=references->operation_sequence||
            publication_sequence<=published_before)return false;
        WordArenaQuantumAccess::revision(*arena,published_before);staged=true;return true;
    }
};
}
