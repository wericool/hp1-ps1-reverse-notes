#pragma once
#include "word_arena.h"
#include "particle_reference_bank.h"
#include "global_word_reference.h"
#include <limits>
namespace hp1native {
constexpr std::uint32_t word_arena_reference_origin=0x1ad;
struct WordArenaReference {WordArenaAllocation allocation;WordArenaBuffer buffer;std::uint32_t encoded_offset=0;
    // r607 item 172: ASL 0x1AE (0x40304 -> 0x4275C) frees the buffer, but the source local / stack cell keeps the raw pointer word.
    // released_raw is that word, captured at release; only the actor VM writeback (encode_word) may re-emit it. Every dereference /
    // store / offset path still uses WordArenaReferenceResolver::encode, which refuses a released allocation.
    bool released=false;std::uint32_t released_raw=0;};
struct WordArenaSceneCell {
    WordArenaAllocation allocation;
    std::uint32_t word=0,scene_owner=0; // Type/lifetime only; value remains in SAME raw arena.
    // r607 item 176: the cell holds a raw actor word (normal-pool slot address or NULL) stored by 0x1B0 of an actor reference.
    bool actor=false;
};
struct WordArenaReferenceBank {
    std::uint64_t world_generation=0,operation_sequence=0;
    std::vector<WordArenaSceneCell> scene_cells;
    std::vector<WordArenaReference> handles; // Immutable positive tokens, never recycled.
};
struct WordArenaReferenceResolver {
    const WordArenaProfile* profile=nullptr;
    const OwnedWordArena* arena=nullptr;
    const WordArenaReferenceBank* references=nullptr;
    std::uint64_t world_generation=0;
    static bool encode(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user||token<=0||origin!=word_arena_reference_origin)return false;
        const auto& self=*static_cast<WordArenaReferenceResolver*>(user);
        if(!self.profile||!self.arena||!self.references||!self.world_generation||
            self.references->world_generation!=self.world_generation||self.arena->snapshot().generation!=self.world_generation||
            std::size_t(token)>self.references->handles.size())return false;
        return encode_reference(self,self.references->handles[std::size_t(token)-1],raw);
    }
    static bool encode_reference(const WordArenaReferenceResolver& self,const WordArenaReference& h,std::uint32_t& raw)noexcept{
        try{std::string error;
            std::uint32_t base=0;if(!encode_word_arena_reference(*self.profile,*self.arena,h.allocation,h.buffer,base,error))return false;
            if(!h.allocation.present&&h.encoded_offset)return false;
            const auto encoded=base+h.encoded_offset;
            if(h.allocation.present){const auto coordinate=h.allocation.raw_coordinate&0x1fffffffu;
                const auto decoded=encoded>>10;const auto end=std::uint64_t(coordinate)+std::uint64_t(h.buffer.words())*4;
                if(decoded<coordinate||std::uint64_t(decoded)>end)return false;
            }
            raw=encoded;return true;
        }catch(...){return false;}
    }
};
struct NativeReferenceResolver {
    // Appended domain is initialized from the SAME NativeColdScene lifetime.
    ParticleReferenceResolver templates;
    WordArenaReferenceResolver words;
    GlobalWordReferenceResolver globals;
    void* local_user=nullptr;
    bool (*local_encoder)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    void* actor_user=nullptr;
    bool (*actor_encoder)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*actor_field_encoder)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*waypoint_encoder)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    hp1_native::gameplay::SceneReferenceDomain scene_references{};
    bool (*waypoint_word_encoder)(void*,std::int32_t,std::uint32_t,std::uint32_t&)=nullptr;
    static bool encode_waypoint_word(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeReferenceResolver*>(user);
        return self.waypoint_word_encoder&&self.waypoint_word_encoder(self.actor_user,value,origin,raw);
    }

    static bool encode_scene(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        return user&&static_cast<NativeReferenceResolver*>(user)->scene_references.encode(value,origin,raw);
    }
    static bool encode_waypoint(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeReferenceResolver*>(user);return self.waypoint_encoder&&self.waypoint_encoder(self.actor_user,value,origin,raw);
    }
    static bool encode_actor_field(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeReferenceResolver*>(user);
        return self.actor_field_encoder&&self.actor_field_encoder(self.actor_user,value,origin,raw);
    }
    static bool encode_actor(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user){return false;}const auto& self=*static_cast<NativeReferenceResolver*>(user);
        return self.actor_encoder&&self.actor_encoder(self.actor_user,value,origin,raw);
    }
    static bool encode_local(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user)return false;
        const auto& self=*static_cast<NativeReferenceResolver*>(user);return self.local_encoder&&self.local_encoder(self.local_user,value,origin,raw);
    }
    static bool encode_global(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        return user&&GlobalWordReferenceResolver::encode(&static_cast<NativeReferenceResolver*>(user)->globals,value,origin,raw);
    }
    static bool encode_template(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        return user&&ParticleReferenceResolver::encode(&static_cast<NativeReferenceResolver*>(user)->templates,value,origin,raw);
    }
    static bool encode_template_historical(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        return user&&ParticleReferenceResolver::encode_historical(&static_cast<NativeReferenceResolver*>(user)->templates,value,origin,raw);
    }
    static bool encode_word(void* user,std::int32_t value,std::uint32_t origin,std::uint32_t& raw)noexcept{
        if(!user)return false;
        const auto& w=static_cast<NativeReferenceResolver*>(user)->words;
        if(WordArenaReferenceResolver::encode(const_cast<WordArenaReferenceResolver*>(&w),value,origin,raw))return true;
        // r607 item 172: historical (released) buffer reference held by a local / stack cell: the stale raw pointer word.
        if(value<=0||origin!=word_arena_reference_origin||!w.references||w.references->world_generation!=w.world_generation||
           std::size_t(value)>w.references->handles.size())return false;
        const auto& h=w.references->handles[std::size_t(value)-1];
        if(!h.released)return false;
        raw=h.released_raw;return true;
    }
};
// Internal unpublished-quantum clock access. Allocation ledger sequences remain unique;
// only the clone's publication revision is restored before common actor writeback.
struct WordArenaQuantumAccess {
    static void revision(OwnedWordArena& arena,std::uint64_t revision)noexcept{arena.state_.last_sequence=revision;}
};
}
