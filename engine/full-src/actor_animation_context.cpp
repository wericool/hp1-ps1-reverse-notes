#include "actor_animation_context.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>

namespace hp1native {
struct ActorAnimationContextAccess {static bool ready(const ActorAnimationContextProfile& p){return p.ready_;}};
namespace {
using S=ActorAnimationContextStatus;using A=ActorAnimationContextAllocation;using K=ActorAnimationLayerReference::Kind;
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
S fail(S s,std::string& e,const char* m){e=m;return s;}
bool same(ActorAnimationContextOwner a,ActorAnimationContextOwner b){return a.actor_id>=0&&a.lifetime&&a.actor_id==b.actor_id&&a.lifetime==b.lifetime;}
std::uint32_t address(ActorAnimationContextCallKind k){switch(k){case ActorAnimationContextCallKind::NormalConstructor34930:return 0x34930;case ActorAnimationContextCallKind::Ensure344AC:return 0x344AC;case ActorAnimationContextCallKind::ClearSecondary1D8:return 0x41714;case ActorAnimationContextCallKind::ReadPrimary8C:return 0x3D74C;case ActorAnimationContextCallKind::SecondaryWriter1D5:return 0x41540;case ActorAnimationContextCallKind::SecondaryWriter1ED:return 0x4183C;case ActorAnimationContextCallKind::MaskWriter1D4:return 0x41460;case ActorAnimationContextCallKind::ClearPrimary1D1:return 0x41348;case ActorAnimationContextCallKind::SecondarySeek1D6:return 0x415F0;case ActorAnimationContextCallKind::SecondaryRate1D9:return 0x41754;case ActorAnimationContextCallKind::ReadSecondaryTotal145:return 0x3D7E4;case ActorAnimationContextCallKind::WriteSecondaryBlend146:return 0x3C7C8;case ActorAnimationContextCallKind::ReadSecondaryBlend146:return 0x3D80C;case ActorAnimationContextCallKind::PrimaryWriter1CE:return 0x4117C;case ActorAnimationContextCallKind::PrimaryRate1D2:return 0x41388;}return 0;}
S admit(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& call,const ActorAnimationContextOwnerObservation& o,ActorAnimationContextCallKind expected,std::string& error){
    if(!ActorAnimationContextAccess::ready(p))return fail(S::UnqualifiedSource,error,"Animation context original profile is unqualified");
    if(!call.observed||!call.admitted)return fail(S::NotAdmitted,error,"Actual animation context source call is not observed/admitted");
    if(!o.observed||!same(o.current,call.owner))return fail(S::InvalidOwner,error,"Animation context current owned actor lifetime differs");
    if(call.kind!=expected||call.source_address!=address(expected)||!call.sequence)return fail(S::InvalidCall,error,"Animation context source call kind/address/sequence differs");
    return S::Applied;
}
bool canonical_null(const ActorAnimationLayerReference& r){return r.kind!=K::Null||(!r.archive_clip&&!r.source_header);}
S current(const OwnedActorAnimationContext& s,const ActorAnimationContextCallReceipt& c,std::string& error){
    if(!same(s.owner,c.owner))return fail(S::InvalidOwner,error,"Animation context tracked owner differs");
    if(c.sequence<=s.last_call_sequence)return fail(S::InvalidCall,error,"Animation context source call repeated/out of order");
    if(s.allocation==A::Unknown)return fail(S::UnknownLifetime,error,"Animation context lifetime is unknown; defaults/previous clip cannot admit it");
    if((s.allocation==A::SourceKnownAbsent&&s.allocation_generation)||
       (s.allocation==A::OwnedPresent&&!s.allocation_generation)||!canonical_null(s.primary)||!canonical_null(s.secondary))return fail(S::InvalidState,error,"Animation context current allocation/reference state is malformed");
    return S::Applied;
}
S ensure_candidate(OwnedActorAnimationContext& s,ActorAnimationContextHostCapacity& capacity,bool& allocated,std::string& error){
    allocated=false;
    if(s.allocation==A::OwnedPresent)return S::Retained;
    if(s.allocation!=A::SourceKnownAbsent)return fail(S::UnknownLifetime,error,"Animation context lifetime is unknown");
    if(!capacity.observed||!capacity.inline_slot_available||!same(capacity.owner,s.owner)||!capacity.policy_generation||capacity.available_bytes<32||capacity.reservations==std::numeric_limits<std::uint64_t>::max())return fail(S::CapacityRefused,error,"Native inline animation context capacity policy refuses creation");
    //344D8..34514, exactly the initialized source fields. All frame/fraction
    //storage is a native default with known=false; no heap/pointer is copied.
    s.primary={K::Null,0,0};s.secondary={K::Null,0,0};
    s.primary_frame={};s.secondary_frame={};s.primary_fraction={};s.secondary_fraction={};
    s.primary_rate={true,4096};s.secondary_rate={true,4096};s.source_word_0c={true,0};s.blend_weight={true,0};
    s.allocation=A::OwnedPresent;s.allocation_generation=1;
    capacity.inline_slot_available=false;capacity.available_bytes-=32;++capacity.reservations;
    allocated=true;return S::Applied;
}
ActorAnimationContextResult receipt(const OwnedActorAnimationContext& s,const ActorAnimationContextCallReceipt& c,bool allocated,bool cleared){
    ActorAnimationContextResult r;r.owner=s.owner;r.call_kind=c.kind;r.call_sequence=c.sequence;r.source_address=c.source_address;r.allocation_generation=s.allocation_generation;r.known_bytes=actor_animation_context_known_bytes(s);r.allocated=allocated;r.secondary_cleared=cleared;return r;
}
}
bool prepare_actor_animation_context(const std::filesystem::path& path,ActorAnimationContextProfile& output,std::string& error){
    error.clear();try{
        std::ifstream f(path,std::ios::binary);if(!f){error="Original animation context executable unavailable";return false;}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:bytes)hash=(hash^b)*1099511628211ULL;
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){error="Original Europe animation context source version differs";return false;}
        constexpr std::array<std::array<std::uint32_t,2>,38> guards{{
            {{0x41488,0x0C00D12B}},{{0x4148C,0x00108302}},{{0x41498,0xAC40000C}},
            {{0x4149C,0x2E020020}},{{0x414B0,0x02051804}},{{0x414C0,0xAC82000C}},
            {{0x34928,0xAE000138}},{{0x3492C,0xA6020140}},{{0x3536C,0xA6000114}},
            {{0x34930,0xAE000144}},{{0x344BC,0x8E020144}},{{0x344CC,0x0C010A16}},
            {{0x344D0,0x24040008}},{{0x344D4,0xAE020144}},{{0x344D8,0xAC400000}},
            {{0x344E4,0xA4430008}},{{0x344F0,0xAC40000C}},{{0x344FC,0xAC400010}},
            {{0x34508,0xA4430018}},{{0x34514,0xAC40001C}},{{0x41720,0x0C00D12B}},
            {{0x41730,0xAC400010}},{{0x3D74C,0x0C00D12B}},{{0x3D75C,0x8C420000}},
            {{0x76980,0x0003D74C}},{{0x6B738,0x00041714}},
            {{0x6B72C,0x00041540}},{{0x6B78C,0x0004183C}},{{0x4156C,0x1220001B}},
            {{0x41574,0x0C00D12B}},{{0x41584,0xAC510010}},{{0x41868,0x12200026}},
            {{0x41870,0x0C00D12B}},{{0x41884,0xAC620010}},
            {{0x6B71C,0x00041348}},{{0x41354,0x0C00D12B}},{{0x41364,0xAC400000}},{{0x41374,0xAE02009C}}
        }};
        for(const auto& g:guards)if(word(bytes.data()+g[0]-0xF800)!=g[1]){error="Animation context literal producer/getter guard differs";return false;}
        ActorAnimationContextProfile next;next.ready_=true;output=next;return true;
    }catch(const std::exception& x){error=x.what();return false;}
}
std::uint32_t actor_animation_context_known_bytes(const OwnedActorAnimationContext& s) noexcept {
    if(s.allocation!=A::OwnedPresent)return 0;
    std::uint32_t m=0;
    if(s.primary.kind!=K::Unknown)m|=0xF;
    if(s.primary_frame.known)m|=0xF0;
    if(s.primary_rate.known)m|=0x300;
    if(s.primary_fraction.known)m|=0xC00;
    if(s.source_word_0c.known)m|=0xF000;
    if(s.secondary.kind!=K::Unknown)m|=0xF0000;
    if(s.secondary_frame.known)m|=0xF00000;
    if(s.secondary_rate.known)m|=0x3000000;
    if(s.secondary_fraction.known)m|=0xC000000;
    if(s.blend_weight.known)m|=0xF0000000;
    return m;
}
S initialize_actor_animation_context_absence(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,OwnedActorAnimationContext& state,ActorAnimationContextResult& output,std::string& error){
    error.clear();const auto a=admit(p,c,o,ActorAnimationContextCallKind::NormalConstructor34930,error);if(a!=S::Applied)return a;
    if(!c.normal_constructor_admitted)return fail(S::NotAdmitted,error,"Actual normal34930 constructor producer not admitted");
    if(state.owner.actor_id!=-1||state.owner.lifetime||state.last_call_sequence||state.allocation_generation||state.allocation!=A::Unknown)return fail(S::InvalidState,error,"Animation context absence requires a fresh untracked lifetime");
    OwnedActorAnimationContext next;next.owner=o.current;next.allocation=A::SourceKnownAbsent;next.last_call_sequence=c.sequence;
    auto r=receipt(next,c,false,false);state=next;output=r;return S::Applied;
}
S ensure_actor_animation_context(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::Ensure344AC,error);if(a!=S::Applied)return a;a=current(state,c,error);if(a!=S::Applied)return a;
    auto next=state;auto next_capacity=capacity;bool allocated=false;a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.last_call_sequence=c.sequence;auto r=receipt(next,c,allocated,false);state=next;capacity=next_capacity;output=r;return a;
}
S write_actor_animation_context_mask(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorAnimationContextMaskArgument& argument,ActorAnimationContextHostCapacity& capacity,
    OwnedActorAnimationContext& state,ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::MaskWriter1D4,error);if(a!=S::Applied)return a;
    a=current(state,c,error);if(a!=S::Applied)return a;
    if(!argument.observed||!same(argument.owner,o.current))
        return fail(S::NotAdmitted,error,"Actual1D4 mask operand owner/observation unavailable");
    auto next=state;auto next_capacity=capacity;bool allocated=false;
    a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    //4148C uses SRL, not signed Q12 rounding.41498 replaces the old mask;
    //4149C unsigned>=32 skips the loop, avoiding undefined native shifts.
    const auto first=argument.raw_q12>>12;
    const std::uint32_t mask=first<32?(~std::uint32_t(0)<<first):0u;
    next.source_word_0c={true,mask};next.last_call_sequence=c.sequence;
    auto result=receipt(next,c,allocated,false);result.mask_written=true;
    result.mask_first_bit=first;result.mask_value=mask;
    state=next;capacity=next_capacity;output=result;return S::Applied;
}
S clear_actor_secondary_animation_context(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,const ActorAnimationContextFlagsObservation& flags,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,std::uint32_t& current_flags,ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::ClearSecondary1D8,error);if(a!=S::Applied)return a;a=current(state,c,error);if(a!=S::Applied)return a;
    if(!flags.observed||!same(flags.owner,o.current)||flags.flags_9c!=current_flags)return fail(S::InvalidFlags,error,"Current animation context actor flags observation differs");
    auto next=state;auto next_capacity=capacity;bool allocated=false;a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.secondary={K::Null,0,0};next.last_call_sequence=c.sequence;auto r=receipt(next,c,allocated,true);
    state=next;capacity=next_capacity;current_flags&=~0x10000u;output=r;return S::Applied;
}
S clear_actor_primary_animation_context(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,const ActorAnimationContextFlagsObservation& flags,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,std::uint32_t& current_flags,ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::ClearPrimary1D1,error);if(a!=S::Applied)return a;a=current(state,c,error);if(a!=S::Applied)return a;
    if(!flags.observed||!same(flags.owner,o.current)||flags.flags_9c!=current_flags)return fail(S::InvalidFlags,error,"Current animation context actor flags observation differs");
    auto next=state;auto next_capacity=capacity;bool allocated=false;a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.primary={K::Null,0,0};next.last_call_sequence=c.sequence;auto r=receipt(next,c,allocated,false);
    state=next;capacity=next_capacity;current_flags&=~0x4000u;output=r;return S::Applied;
}
S read_actor_primary_animation_context(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,const ActorArchive& archive,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,ActorAnimationLayerReference& output_ref,ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::ReadPrimary8C,error);if(a!=S::Applied)return a;a=current(state,c,error);if(a!=S::Applied)return a;
    auto next=state;auto next_capacity=capacity;bool allocated=false;a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    if(next.primary.kind==K::Unknown)return fail(S::UnknownPrimary,error,"Source8C primary reference is unknown, not a default null");
    if(next.primary.kind==K::ArchiveClip){
        const auto id=next.primary.archive_clip;
        if(id>=archive.animations.size()||archive.animations[id].source.offset<archive.dpsx.offset||archive.animations[id].source.offset-archive.dpsx.offset!=next.primary.source_header)return fail(S::InvalidAsset,error,"Source8C typed primary archive binding differs");
    }else if(next.primary.kind!=K::Null)return fail(S::InvalidState,error,"Source8C primary reference kind differs");
    next.last_call_sequence=c.sequence;auto r=receipt(next,c,allocated,false);state=next;capacity=next_capacity;output_ref=next.primary;output=r;return a;
}
S mark_actor_secondary_animation_writer_unknown(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,ActorAnimationContextResult& output,std::string& error){
    error.clear();
    if(c.kind!=ActorAnimationContextCallKind::SecondaryWriter1D5&&c.kind!=ActorAnimationContextCallKind::SecondaryWriter1ED)return fail(S::InvalidCall,error,"Secondary invalidation requires actual1D5/1ED writer receipt");
    auto a=admit(p,c,o,c.kind,error);if(a!=S::Applied)return a;
    if(!c.context_ensure_observed)return fail(S::NotAdmitted,error,"Actual nonnull secondary writer344AC call is not observed");
    a=current(state,c,error);if(a!=S::Applied)return a;
    auto next=state;auto next_capacity=capacity;bool allocated=false;a=ensure_candidate(next,next_capacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    // Knowledge invalidation only: native caller already owns the actual writer
    // group. Preserve every primary field and allocation lifetime; never claim
    // the resulting secondary values or simulate events/base clip changes.
    next.secondary={};next.secondary_frame={};next.secondary_rate={};next.secondary_fraction={};next.blend_weight={};
    next.last_call_sequence=c.sequence;auto r=receipt(next,c,allocated,false);r.secondary_writer_invalidated=true;
    state=next;capacity=next_capacity;output=r;return S::Applied;
}
void invalidate_actor_animation_context(OwnedActorAnimationContext& state) noexcept {
    const auto owner=state.owner;const auto generation=state.allocation_generation;const auto sequence=state.last_call_sequence;
    state={};state.owner=owner;state.allocation_generation=generation;state.last_call_sequence=sequence;
}
}

namespace hp1native {
namespace {
ActorAnimationContextStatus base_call(const ActorAnimationContextProfile& p,
    const ActorBaseAnimationCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    ActorBaseAnimationCallKind kind,std::string& e){
    if(!ActorAnimationContextAccess::ready(p))return fail(S::UnqualifiedSource,e,"Base animation original profile unqualified");
    if(!c.observed||!c.admitted)return fail(S::NotAdmitted,e,"Actual base animation source call unadmitted");
    if(!o.observed||!same(o.current,c.owner))return fail(S::InvalidOwner,e,"Base animation owned lifetime differs");
    const auto source=kind==ActorBaseAnimationCallKind::NormalConstructor34928?0x34928u:0x3534cu;
    if(c.kind!=kind||c.source_address!=source||!c.sequence)return fail(S::InvalidCall,e,"Base animation source call kind/address/sequence differs");
    return S::Applied;
}
bool is_null(const ActorAnimationLayerReference& r){return r.kind==K::Null&&!r.archive_clip&&!r.source_header;}
}
S initialize_actor_base_animation_null(const ActorAnimationContextProfile& p,
    const ActorBaseAnimationCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    OwnedActorBaseAnimation& state,ActorBaseAnimationResult& output,std::string& e){
    auto a=base_call(p,c,o,ActorBaseAnimationCallKind::NormalConstructor34928,e);if(a!=S::Applied)return a;
    if(!c.normal_constructor_admitted)return fail(S::NotAdmitted,e,"Base animation normal constructor writer unadmitted");
    if(state.owner.actor_id!=-1||state.owner.lifetime||state.reference.kind!=K::Unknown||
       state.reference.archive_clip||state.reference.source_header||state.rate.known||
       state.constructor_null_observed||state.last_call_sequence||state.clock_visited||state.last_clock_quantum)
        return fail(S::InvalidState,e,"Base animation constructor cannot reset existing lifetime");
    OwnedActorBaseAnimation next;next.owner=o.current;next.reference={K::Null,0,0};
    next.rate={true,4096};next.constructor_null_observed=true;next.last_call_sequence=c.sequence;
    ActorBaseAnimationResult result;result.owner=o.current;result.sequence=c.sequence;
    result.source_address=0x34928;result.constructor_null=true;
    state=next;output=result;e.clear();return S::Applied;
}
S tick_actor_inactive_null_base_animation(const ActorAnimationContextProfile& p,
    const ActorBaseAnimationCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorBaseAnimationObservation& observed,OwnedActorBaseAnimation& state,
    std::uint16_t& triggers,ActorBaseAnimationResult& output,std::string& e){
    auto a=base_call(p,c,o,ActorBaseAnimationCallKind::InactiveClock3534C,e);if(a!=S::Applied)return a;
    if(!same(state.owner,c.owner)||!observed.observed||!same(observed.owner,c.owner))
        return fail(S::InvalidOwner,e,"Base animation current observation/state owner differs");
    if(!state.constructor_null_observed||!is_null(state.reference)||!is_null(observed.reference)||
       !observed.no_intervening_base_writer||observed.last_base_call_sequence!=state.last_call_sequence||
       !state.rate.known||state.rate.value!=4096)
        return fail(S::UnknownPrimary,e,"Current base animation NULL constructor provenance unavailable");
    if(c.sequence<=state.last_call_sequence||(state.clock_visited&&c.quantum<=state.last_clock_quantum))
        return fail(S::InvalidCall,e,"Base animation clock repeated/out of order");
    if(!observed.flags_observed||!observed.rate_observed||observed.rate!=state.rate.value||
       !observed.triggers_observed||observed.trigger_flags!=triggers)
        return fail(S::InvalidState,e,"Base animation current flags/rate/trigger aliases unknown or different");
    //35368 skips base on!8;355A4 skips override on!4000;356F0 skips
    //secondary and fade on!10000. Raw20000 alone is retained, not cleared.
    if(observed.flags_9c&(8u|0x4000u|0x10000u))
        return fail(S::InvalidFlags,e,"Base animation active primary/override/secondary clock unsupported");
    auto next=state;next.last_call_sequence=c.sequence;next.clock_visited=true;next.last_clock_quantum=c.quantum;
    ActorBaseAnimationResult result;result.owner=c.owner;result.sequence=c.sequence;result.quantum=c.quantum;
    result.source_address=0x3534c;result.trigger_flags_before=triggers;result.inactive_clock=true;
    state=next;triggers=0;output=result;e.clear();return S::Applied;
}
void invalidate_actor_base_animation(OwnedActorBaseAnimation& state) noexcept{
    state.reference={};state.rate.known=false;
}
}

namespace hp1native {
ActorAnimationContextStatus capture_actor_previous_base_animation_context(
    const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,
    const ActorAnimationContextOwnerObservation& o,const ActorPreviousBaseAnimationObservation& old,
    ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    ActorAnimationContextResult& output,std::string& error){
    error.clear();auto a=admit(p,c,o,ActorAnimationContextCallKind::SecondaryWriter1ED,error);if(a!=S::Applied)return a;
    if(!c.context_ensure_observed||!old.observed||!same(old.owner,o.current)||!canonical_null(old.reference))return fail(S::NotAdmitted,error,"1ED previous base observation/ensure unavailable");
    a=current(state,c,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.secondary=old.reference;next.secondary_frame=old.frame;next.secondary_rate=old.rate;next.secondary_fraction=old.fraction;
    next.blend_weight={true,4096};next.last_call_sequence=c.sequence;
    auto r=receipt(next,c,allocated,false);state=next;capacity=nextCapacity;output=r;return S::Applied;
}
}

namespace hp1native {
namespace {
const ActorAnimation* secondary_clip(const ActorArchive& archive,const ActorAnimationLayerReference& ref){
    if(ref.kind!=K::ArchiveClip||ref.archive_clip>=archive.animations.size())return nullptr;
    const auto& clip=archive.animations[ref.archive_clip];
    if(clip.source.offset<archive.dpsx.offset||clip.source.offset-archive.dpsx.offset!=ref.source_header||
       clip.raw_header[2]!=clip.total_frames)return nullptr;
    return &clip;
}
S secondary_admission(const ActorAnimationContextProfile& p,const ActorAnimationContextCallReceipt& c,
    const ActorAnimationContextOwnerObservation& o,const OwnedActorAnimationContext& state,
    ActorAnimationContextCallKind kind,std::string& error){
    error.clear();auto a=admit(p,c,o,kind,error);if(a!=S::Applied)return a;
    if(!c.context_ensure_observed)return fail(S::NotAdmitted,error,"Secondary operation344AC not admitted");
    return current(state,c,error);
}
}
S start_actor_secondary_animation_context(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorArchive& archive,const ActorAnimationLayerReference& ref,const ActorAnimationContextFlagsObservation& flags,
    ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,std::uint32_t& current_flags,
    ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::SecondaryWriter1D5,error);if(a!=S::Applied)return a;
    if(!flags.observed||!same(flags.owner,o.current)||flags.flags_9c!=current_flags)return fail(S::InvalidFlags,error,"1D5 current actor flags differ");
    const auto* clip=secondary_clip(archive,ref);
    if(!clip)return fail(S::InvalidAsset,error,"1D5 actual nonnull secondary clip identity unavailable");
    if(clip->raw_header[4])return fail(S::InvalidAsset,error,"1D5 vertex stream requires actual22B28 deformation");
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.secondary=ref;next.secondary_frame={true,0};next.secondary_fraction={true,0};next.secondary_rate={true,4096};
    next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;current_flags|=0x10000u;output=result;return S::Applied;
}
S start_actor_primary_animation_context(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorArchive& archive,const ActorAnimationLayerReference& ref,const ActorAnimationContextFlagsObservation& flags,
    ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,std::uint32_t& current_flags,
    ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::PrimaryWriter1CE,error);if(a!=S::Applied)return a;
    if(!flags.observed||!same(flags.owner,o.current)||flags.flags_9c!=current_flags)return fail(S::InvalidFlags,error,"1CE current actor flags differ");
    const auto* clip=secondary_clip(archive,ref);
    if(!clip)return fail(S::InvalidAsset,error,"1CE actual nonnull primary clip identity unavailable");
    if(clip->raw_header[4])return fail(S::InvalidAsset,error,"1CE vertex stream requires actual22B28 deformation");
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.primary=ref;next.primary_frame={true,0};next.primary_fraction={true,0};next.primary_rate={true,4096};
    next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;current_flags|=0x4000u;output=result;return S::Applied;
}
S seek_actor_secondary_animation_context(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorArchive& archive,std::uint32_t raw,ActorAnimationContextHostCapacity& capacity,
    OwnedActorAnimationContext& state,ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::SecondarySeek1D6,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    if(next.secondary.kind!=K::Null){
        const auto* clip=secondary_clip(archive,next.secondary);
        if(!clip)return fail(S::InvalidAsset,error,"1D6 current secondary clip unknown or foreign");
        if(!clip->total_frames||clip->total_frames>0x7fffffffu||!next.secondary_frame.known||next.secondary_frame.value>=clip->total_frames)
            return fail(S::InvalidState,error,"1D6 finite current frame/count unavailable");
        const auto target=std::min(raw>>12,clip->total_frames-1);
        if(next.secondary_frame.value!=target){
            if(clip->raw_header[4])return fail(S::InvalidAsset,error,"1D6 advance requires actual22B28 deformation");
            next.secondary_frame={true,target}; // Fraction1A is NOT written by415F0.
        }
    }
    next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;output=result;return S::Applied;
}
S set_actor_secondary_animation_rate(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    std::uint32_t raw,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::SecondaryRate1D9,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.secondary_rate={true,std::uint16_t(raw)};next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;output=result;return S::Applied;
}
S set_actor_primary_animation_rate(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    std::uint32_t raw,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::PrimaryRate1D2,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.primary_rate={true,std::uint16_t(raw)};next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;output=result;return S::Applied;
}
S read_actor_secondary_animation_total(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    const ActorArchive& archive,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    std::int32_t& value,ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::ReadSecondaryTotal145,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    const auto* clip=secondary_clip(archive,next.secondary);
    if(!clip)return fail(S::InvalidAsset,error,"145 requires actual nonnull current secondary clip");
    const std::uint32_t bits=clip->total_frames<<12;std::int32_t scalar;std::memcpy(&scalar,&bits,4);
    next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;value=scalar;output=result;return S::Applied;
}
S write_actor_secondary_animation_blend(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    std::uint32_t value,ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::WriteSecondaryBlend146,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    next.blend_weight={true,value};next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;output=result;return S::Applied;
}
S read_actor_secondary_animation_blend(const ActorAnimationContextProfile& p,
    const ActorAnimationContextCallReceipt& c,const ActorAnimationContextOwnerObservation& o,
    ActorAnimationContextHostCapacity& capacity,OwnedActorAnimationContext& state,
    std::int32_t& value,ActorAnimationContextResult& output,std::string& error){
    auto a=secondary_admission(p,c,o,state,ActorAnimationContextCallKind::ReadSecondaryBlend146,error);if(a!=S::Applied)return a;
    auto next=state;auto nextCapacity=capacity;bool allocated=false;
    a=ensure_candidate(next,nextCapacity,allocated,error);if(a!=S::Applied&&a!=S::Retained)return a;
    if(!next.blend_weight.known)return fail(S::InvalidState,error,"146 current blend word unknown");
    const std::uint32_t bits=next.blend_weight.value;std::int32_t scalar;std::memcpy(&scalar,&bits,4);
    next.last_call_sequence=c.sequence;auto result=receipt(next,c,allocated,false);
    state=next;capacity=nextCapacity;value=scalar;output=result;return S::Applied;
}
}
