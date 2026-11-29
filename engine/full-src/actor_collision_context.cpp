#include "actor_collision_context.h"
#include <fstream>
#include <iterator>
#include <cstring>
#include <limits>

namespace hp1native {
struct ActorCollisionContextAccess {
    static bool ready(const ActorCollisionContextProfile& p){return p.ready_;}
};
namespace {
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b) noexcept {
    return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;
}
bool binding(const ActorInstance& a) noexcept {
    return a.actor_id>=0&&a.construction_pool==ActorInstance::ConstructionPool::Normal&&
        a.normal_defaults_initialized&&
        a.collision_context.kind==ActorCollisionContextBinding::Kind::OwnPrimaryCollision&&
        a.collision_context.owner_actor_id==a.actor_id&&a.collision_context.generation;
}
std::uint32_t word(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
}
bool prepare_actor_collision_context(const std::filesystem::path& path,
    ActorCollisionContextProfile& output,std::string& error) {
    error.clear();
    try {
        std::ifstream in(path,std::ios::binary);
        if(!in){error="Primary collision source unavailable";return false;}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        std::uint64_t hash=14695981039346656037ULL;
        for(auto b:bytes)hash=(hash^b)*1099511628211ULL;
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL) {
            error="Primary collision source version differs";return false;
        }
        // Normal constructor self-target arithmetic, field-address getter,
        // actual root setter store and primary C0 stores/sentinel source.
        constexpr std::array<std::array<std::uint32_t,2>,14> expected{{
            {{0x3484C,0x260200E8}},{{0x34850,0xAE0200E4}},
            {{0x3C664,0x8E0200E4}},{{0x3E098,0xAC500000}},
            {{0x6B8D8,0x0003E068}},{{0x76548,0x0003C664}},
            {{0x42FC0,0xAC440000}},{{0x43040,0xAC430000}},
            {{0x43180,0xAC430000}},{{0x432D4,0xAC820000}},
            {{0x3485C,0xA60000EE}},{{0x4306C,0xA0620004}},
            {{0x3CD34,0x90420004}},{{0x3CD3C,0x3042000F}}
        }};
        for(const auto& e:expected)if(word(bytes.data()+2048+e[0]-0x10000)!=e[1]) {
            error="Primary collision source word differs";return false;
        }
        ActorCollisionContextProfile next;next.ready_=true;output=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool observe_actor_primary_collision(const ActorInstance& a,
    NpcFloorDomainOwnerToken owner,ActorPrimaryCollisionObservation& output) noexcept {
    if(!binding(a)||!owner.owner||!owner.generation)return false;
    ActorPrimaryCollisionObservation next;
    next.actor_id=a.actor_id;next.binding_generation=a.collision_context.generation;
    next.owner_token=owner;next.floor_known=a.collision.floor_height_known;
    next.floor_height=a.collision.floor_height;output=next;return true;
}
void invalidate_actor_collision_context(ActorInstance& a) noexcept {
    a.collision_context.kind=ActorCollisionContextBinding::Kind::Unknown;
    a.collision_context.owner_actor_id=-1;
    if(a.collision_context.generation!=std::numeric_limits<std::uint64_t>::max())
        ++a.collision_context.generation;
}
bool write_actor_primary_collision_floor(const ActorCollisionContextProfile& p,
    const ActorPrimaryCollisionObservation& o,NpcFloorDomainOwnerToken current,
    NpcFloorDomainOwnerToken after,std::int32_t value,ActorInstance& a,
    NativeActorCollisionSnapshot& raw,ActorPrimaryFloorWriteReceipt& output,std::string& error) {
    error.clear();
    if(!ActorCollisionContextAccess::ready(p)||!binding(a)||o.actor_id!=a.actor_id||
        o.binding_generation!=a.collision_context.generation||!same(o.owner_token,current)||
        !same(raw.owner_token,current)||raw.actor_id!=a.actor_id||after.owner!=current.owner||
        after.generation<=current.generation||
        o.floor_known!=a.collision.floor_height_known||o.floor_height!=a.collision.floor_height) {
        error="Primary collision current binding/owner observation differs";return false;
    }
    // If either alias has a known word, both must describe the same current word.
    const bool raw_known=(raw.known_bytes&15)==15;
    std::uint32_t old_bits=0;std::memcpy(&old_bits,&a.collision.floor_height,4);
    if(raw_known!=a.collision.floor_height_known||(raw_known&&word(raw.bytes.data())!=old_bits)) {
        error="Primary collision raw and semantic aliases differ";return false;
    }
    ActorPrimaryFloorWriteReceipt receipt;
    receipt.actor_id=a.actor_id;receipt.binding_generation=o.binding_generation;
    receipt.before_owner=current;receipt.after_owner=after;
    receipt.old_word_known=a.collision.floor_height_known;
    receipt.old_storage_word=a.collision.floor_height;receipt.new_word=value;
    receipt.original_store_address=0x3E098;
    std::uint32_t bits=0;std::memcpy(&bits,&value,4);
    for(unsigned i=0;i<4;++i)raw.bytes[i]=static_cast<std::uint8_t>(bits>>(i*8));
    raw.known_bytes|=15;raw.owner_token=after;
    a.collision.floor_height=value;a.collision.floor_height_known=true;
    output=receipt;return true;
}
bool commit_actor_primary_static_floor(const ActorCollisionContextProfile& p,
    const ActorPrimaryCollisionObservation& before,NpcFloorDomainOwnerToken after,
    bool observed,const TerrainContact& selected,ActorInstance& a,
    NativeActorCollisionSnapshot& raw,ActorPrimaryStaticFloorReceipt& output,std::string& error) {
    error.clear();
    if(!ActorCollisionContextAccess::ready(p)||!binding(a)||!observed||!selected.found||
        before.actor_id!=a.actor_id||before.binding_generation!=a.collision_context.generation||
        before.floor_known!=a.collision.floor_height_known||before.floor_height!=a.collision.floor_height||
        raw.actor_id!=a.actor_id||!same(raw.owner_token,before.owner_token)||
        after.owner!=before.owner_token.owner||after.generation<=before.owner_token.generation) {
        error="Primary static selection/current binding unavailable";return false;
    }
    // The selected-floor stores replace unknown old bytes. Contradictory
    // already-known aliases still indicate an untracked intervening writer.
    std::uint32_t old_bits=0;std::memcpy(&old_bits,&a.collision.floor_height,4);
    if((raw.known_bytes&15)==15&&(!a.collision.floor_height_known||word(raw.bytes.data())!=old_bits)) {
        error="Primary static selection aliases contradict current ownership";return false;
    }
    auto next=raw;std::uint32_t bits=0;std::memcpy(&bits,&selected.height,4);
    for(unsigned i=0;i<4;++i)next.bytes[i]=static_cast<std::uint8_t>(bits>>(8*i));
    next.bytes[4]=selected.surface;next.known_bytes|=31;next.owner_token=after;
    ActorPrimaryStaticFloorReceipt receipt;
    receipt.actor_id=a.actor_id;receipt.before_owner=before.owner_token;receipt.after_owner=after;
    receipt.piece=selected.piece;receipt.face=selected.face;receipt.geometry_offset=selected.dpsx_offset;
    receipt.height=selected.height;receipt.surface=selected.surface;receipt.written_bytes=31;
    receipt.native_static_selection_committed=true;
    a.collision.floor_height=selected.height;a.collision.floor_height_known=true;
    raw=next;output=receipt;return true;
}
}
