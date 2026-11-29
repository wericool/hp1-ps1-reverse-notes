#include "actor_primary_contact_fields.h"
#include <fstream>
#include <iterator>
#include <cstring>
namespace hp1native {
struct ActorPrimaryContactFieldsAccess {static bool ready(const ActorPrimaryContactFieldsProfile& p){return p.ready_;}};
namespace {
bool same(NpcFloorDomainOwnerToken a,NpcFloorDomainOwnerToken b){return a.owner&&a.generation&&a.owner==b.owner&&a.generation==b.generation;}
bool binding(const ActorInstance& a){return a.actor_id>=0&&a.construction_pool==ActorInstance::ConstructionPool::Normal&&a.normal_defaults_initialized&&a.collision_context.kind==ActorCollisionContextBinding::Kind::OwnPrimaryCollision&&a.collision_context.owner_actor_id==a.actor_id&&a.collision_context.generation;}
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
std::uint16_t half(const std::uint8_t* p){return std::uint16_t(std::uint16_t(p[0])|(std::uint16_t(p[1])<<8));}
bool fail(std::string& e,const char* m){e=m;return false;}
}
bool prepare_actor_primary_contact_fields(const std::filesystem::path& path,ActorPrimaryContactFieldsProfile& output,std::string& error){
    error.clear();try{
        std::ifstream in(path,std::ios::binary);if(!in)return fail(error,"Primary contact original source unavailable");
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:bytes)hash=(hash^b)*1099511628211ULL;
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL)return fail(error,"Primary contact Europe source version differs");
        constexpr std::array<std::array<std::uint32_t,2>,21> guards{{
            {{0x3485C,0xA60000EE}},{{0x7681C,0x0003CD78}},{{0x3CD78,0x8E0200E4}},
            {{0x3CD80,0x84420024}},{{0x3CD8C,0x00021300}},{{0x36088,0x34638000}},
            {{0x360A8,0x3042FFF3}},{{0x360AC,0xA4620006}},{{0x360B4,0x3C030004}},
            {{0x441A8,0x34420004}},{{0x441AC,0xA4620006}},{{0x442B4,0x3C030010}},
            {{0x442C4,0x14400031}},{{0x442E4,0xA4620024}},{{0x44378,0x2402FFFF}},
            {{0x4437C,0xA4620024}},{{0x4326C,0xA4620024}},{{0x4328C,0x3042FFFD}},
            {{0x432A4,0x34420005}},{{0x42FF8,0x3042FFFD}},{{0x43010,0x34420001}}
        }};
        for(const auto& g:guards)if(word(bytes.data()+g[0]-0xF800)!=g[1])return fail(error,"Primary contact source flag/wall/getter literal differs");
        ActorPrimaryContactFieldsProfile next;next.ready_=true;output=next;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool commit_actor_primary_contact_fields(const ActorPrimaryContactFieldsProfile& profile,const ActorPrimaryCollisionObservation& o,NpcFloorDomainOwnerToken after,bool observed,const PlayerGroundCollisionProfile& query,const PlayerGroundContactState& old,bool flags_observed,const PlayerGroundContactStep& step,ActorInstance& a,NativeActorCollisionSnapshot& raw,ActorPrimaryContactFieldsReceipt& output,std::string& error){
    error.clear();
    if(!ActorPrimaryContactFieldsAccess::ready(profile))return fail(error,"Primary contact source profile unqualified");
    if(!observed||!flags_observed)return fail(error,"Actual successful static contact phase/old flags are unobserved");
    if(!binding(a)||o.actor_id!=a.actor_id||o.binding_generation!=a.collision_context.generation||raw.actor_id!=a.actor_id||!same(raw.owner_token,o.owner_token)||after.owner!=o.owner_token.owner||after.generation<=o.owner_token.generation||o.floor_known!=a.collision.floor_height_known||o.floor_height!=a.collision.floor_height)return fail(error,"Primary contact current binding/owner observation differs");
    // Only bits actually consumed by this static contact implementation are
    // compared. Unrelated live animation/yield flags need not match an earlier
    // constructor query profile. Surface20/10 choice also consumes08000000.
    constexpr std::uint32_t query_mask=0x08348000u;
    if(((query.actor_flags^a.flags_9c)&query_mask)||((query.interaction_flags^a.flags_a0)&0x100u)||query.radius!=a.collision.radius||query.height!=a.collision.height||query.vertical_offset!=a.collision.vertical_offset||query.radius<0||query.radius>4096||query.height<0||query.height>131072)return fail(error,"Primary contact current query gates/dimensions differ");
    const auto floor_bits=raw.known_bytes&15u;
    std::uint32_t height_bits=0;std::memcpy(&height_bits,&a.collision.floor_height,4);
    if((floor_bits!=0&&floor_bits!=15)||((floor_bits==15)!=a.collision.floor_height_known)||(floor_bits==15&&word(raw.bytes.data())!=height_bits))return fail(error,"Primary contact floor aliases differ");
    constexpr std::uint64_t flag_mask=std::uint64_t(3)<<6,wall_mask=std::uint64_t(3)<<36;
    const auto flag_bits=raw.known_bytes&flag_mask,wall_bits=raw.known_bytes&wall_mask;
    std::uint16_t angle_bits=0;std::memcpy(&angle_bits,&a.collision.wall_angle,2);
    if(a.collision.flags!=old.flags||(flag_bits!=0&&flag_bits!=flag_mask)||(flag_bits==flag_mask&&half(raw.bytes.data()+6)!=old.flags))return fail(error,"Primary contact old flag aliases differ");
    if((wall_bits!=0&&wall_bits!=wall_mask)||((wall_bits==wall_mask)!=a.collision.wall_angle_known)||(wall_bits==wall_mask&&(half(raw.bytes.data()+36)!=angle_bits||old.wall_angle!=a.collision.wall_angle)))return fail(error,"Primary contact wall aliases/knownness differ");
    const bool walls=(query.actor_flags&0x40000)!=0,floors=(query.actor_flags&0x8000)!=0;
    const bool clear=(query.actor_flags&0x48000)!=0;
    const bool rollback=step.missing_floor&&walls&&!(query.interaction_flags&0x100);
    if((!walls&&step.wall_contacts)||(step.floor_selected&&step.missing_floor)||(!floors&&(step.floor_selected||step.missing_floor))||(floors&&!step.floor_selected&&!step.missing_floor)||step.rolled_back_xz!=rollback)return fail(error,"Primary contact result branches contradict actual query gates");
    //Source432B0/432D4 can replace missing-floor surface/height, and surface14
    //can clear low flags. Those effects are outside this sparse retained-floor
    //service; refuse rather than import the native subset's old-floor policy.
    if((step.missing_floor&&!walls&&!(query.interaction_flags&0x100))||(floors&&step.contact.surface==14))return fail(error,"Primary contact missing/sentinel floor requires separate source writer");
    if(floors&&(!(raw.known_bytes&(std::uint64_t(1)<<4))||raw.bytes[4]!=step.contact.surface))return fail(error,"Primary contact live surface alias must be observed before flag mirror");
    if(step.floor_selected&&(!step.contact.floor.found||step.contact.floor.height!=step.contact.height||step.contact.floor.surface!=step.contact.surface||!a.collision.floor_height_known||a.collision.floor_height!=step.contact.height||!(raw.known_bytes&(std::uint64_t(1)<<4))||raw.bytes[4]!=step.contact.surface))return fail(error,"Primary contact selected floor must already be atomically mirrored");
    std::uint16_t expected=old.flags;
    if(clear)expected=std::uint16_t(expected&0xFFF3);
    if(walls&&step.wall_contacts)expected=std::uint16_t(expected|4);
    if(step.floor_selected)expected=std::uint16_t((expected&~2u)|1u);
    if(rollback)expected=std::uint16_t((expected&~2u)|5u);
    if(step.contact.flags!=expected)return fail(error,"Primary contact actual flag result differs from source stores");
    const bool wall_write=rollback||(walls&&(!step.wall_contacts||!(query.actor_flags&0x100000)));
    if(!wall_write&&step.contact.wall_angle!=old.wall_angle)return fail(error,"Primary contact unexecuted wall store changed angle");
    if(walls&&!step.wall_contacts&&!rollback&&step.contact.wall_angle!=-1)return fail(error,"Primary contact real no-hit writer requires signedminus1");
    auto next=raw;ActorPrimaryContactFieldsReceipt receipt;
    receipt.actor_id=a.actor_id;receipt.binding_generation=o.binding_generation;receipt.before_owner=o.owner_token;receipt.after_owner=after;receipt.flags_before=old.flags;receipt.flags_after=expected;receipt.wall_angle_before=a.collision.wall_angle;receipt.wall_known_before=a.collision.wall_angle_known;receipt.wall_angle_after=wall_write?step.contact.wall_angle:a.collision.wall_angle;receipt.wall_known_after=wall_write||a.collision.wall_angle_known;receipt.flags_written=clear;receipt.wall_angle_written=wall_write;
    if(clear){next.bytes[6]=std::uint8_t(expected);next.bytes[7]=std::uint8_t(expected>>8);next.known_bytes|=flag_mask;receipt.written_bytes|=flag_mask;}
    if(wall_write){std::uint16_t bits=0;std::memcpy(&bits,&step.contact.wall_angle,2);next.bytes[36]=std::uint8_t(bits);next.bytes[37]=std::uint8_t(bits>>8);next.known_bytes|=wall_mask;receipt.written_bytes|=wall_mask;receipt.wall_store_address=rollback?0x4326C:step.wall_contacts?0x442E4:0x4437C;}
    next.owner_token=after;
    a.collision.flags=expected;if(wall_write){a.collision.wall_angle=step.contact.wall_angle;a.collision.wall_angle_known=true;}
    raw=next;output=receipt;return true;
}
}

