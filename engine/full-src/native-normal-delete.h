#pragma once
#include "native-actor-camera-bind.h"
#include "particle_boot.h"
#include "particle_templates.h"
#include "levelsetup_prefix.h"
#include <algorithm>
namespace hp1native {
// Source 0x4DAEC (called by 0x3515C through 0x34DE0's tail): walks the live particle/effect list from gp+0x12C0 (0x788B8) through
// the +0 next links and zeroes every record's owner word (+8) that equals the deleted actor. Unknown link/owner bytes refuse.
inline bool project_native_particle_owner_clear(const ParticleBootSnapshot& in,std::uint32_t slot,ParticleBootSnapshot& out,
    unsigned& cleared,std::string& error){
    error.clear();cleared=0;
    const auto fail=[&](const char* text){error=text;return false;};
    if(!in.known||!in.generation||(in.active_head&&!in.allocation_base)||std::uint64_t(in.allocation_base)+in.records.size()*68!=in.heap_frontier)
        return fail("Particle owner clear effect registry unavailable");
    const auto index=[&](std::uint32_t address)->int{
        if(address<in.allocation_base||(address-in.allocation_base)%68)return -1;
        const auto i=(address-in.allocation_base)/68;return i<in.records.size()?int(i):-1;};
    auto next=in;auto cursor=in.active_head;std::size_t visited=0;
    while(cursor){
        const auto at=index(cursor);
        if(at<0||++visited>in.records.size())return fail("Particle owner clear active chain outside owned allocation or cyclic");
        auto& record=next.records[std::size_t(at)];std::uint32_t following=0,owner=0;
        for(unsigned b=0;b<4;++b){if(!record.known.test(b)||!record.known.test(8+b))return fail("Particle owner clear link/owner byte unknown");
            following|=std::uint32_t(record.bytes[b])<<(8*b);owner|=std::uint32_t(record.bytes[8+b])<<(8*b);}
        if(owner==slot){for(unsigned b=0;b<4;++b)record.bytes[8+b]=0;++cleared;}
        cursor=following;
    }
    out=std::move(next);return true;
}
// Source 0x4F86C (ASL 0x164): walk the live particle list (gp+0x12C0) and, for every record whose owner word (+8) is the calling actor,
// unlink it (prev.next = next / head, next.prev = prev) and push it on the free list head (gp+0x12C4): rec.prev=0, rec.next=old head,
// oldhead.prev=rec. The walk continues from the removed record's old next. A NULL free head would make the original store to NULL+4,
// and unknown link/owner bytes cannot be walked: both refuse with nothing published.
inline bool project_native_particle_release_owner(const ParticleBootSnapshot& in,std::uint32_t owner,ParticleBootSnapshot& out,
    unsigned& released,std::string& error,ParticleTemplateSnapshot* null_alias=nullptr){
    error.clear();released=0;
    const auto fail=[&](const char* text){error=text;return false;};
    if(!in.known||!in.generation||(in.active_head&&!in.allocation_base)||std::uint64_t(in.allocation_base)+in.records.size()*68!=in.heap_frontier)
        return fail("Particle release effect registry unavailable");
    const auto index=[&](std::uint32_t address)->int{
        if(address<in.allocation_base||(address-in.allocation_base)%68)return -1;
        const auto i=(address-in.allocation_base)/68;return i<in.records.size()?int(i):-1;};
    auto next=in;auto cursor=in.active_head;std::size_t visited=0;
    const auto get=[&](ParticleLiveRecord& r,unsigned at,std::uint32_t& value){
        value=0;for(unsigned b=0;b<4;++b){if(!r.known.test(at+b))return false;value|=std::uint32_t(r.bytes[at+b])<<(8*b);}return true;};
    const auto put=[&](ParticleLiveRecord& r,unsigned at,std::uint32_t value){
        for(unsigned b=0;b<4;++b){r.bytes[at+b]=std::uint8_t(value>>(8*b));r.known.set(at+b);}};
    while(cursor){
        const auto at=index(cursor);
        if(at<0||++visited>in.records.size()+1u)return fail("Particle release active chain outside owned allocation or cyclic");
        auto& record=next.records[std::size_t(at)];std::uint32_t following=0,previous=0,recordOwner=0;
        if(!get(record,0,following)||!get(record,4,previous)||!get(record,8,recordOwner))return fail("Particle release link/owner byte unknown");
        if(recordOwner!=owner){cursor=following;continue;}
        if((following&&index(following)<0)||(previous&&index(previous)<0))return fail("Particle release link outside owned allocation");
        if(!previous){next.active_head=following;}else{put(next.records[std::size_t(index(previous))],0,following);}
        if(following)put(next.records[std::size_t(index(following))],4,previous);
        const auto oldFree=next.free_head;
        // r607 item 223: an EMPTY free list (head 0: nothing released yet, the allocator still takes fresh records from the heap
        // frontier) is the normal first release. The original then stores rec to NULL+4 (word 0x00000004): that is the SAME alias
        // word the particle point allocator already models (ParticleTemplateSnapshot::null_link_word4), so it is written there.
        // Without the alias owner, or with a nonzero head outside the owned allocation, it still refuses.
        if(oldFree&&index(oldFree)<0)return fail("Particle release free head outside owned allocation");
        if(!oldFree&&!null_alias)return fail("Particle release free head NULL without the NULL+4 alias owner");
        put(record,4,0);next.free_head=cursor;put(record,0,oldFree);
        if(oldFree)put(next.records[std::size_t(index(oldFree))],4,cursor);else{null_alias->null_link_known=true;null_alias->null_link_word4=cursor;}
        ++released;cursor=following;
    }
    out=std::move(next);return true;
}
struct NormalActorDeletionProjection {
    bool known=false;
    std::uint32_t slot=0,captured_next=0,storage_coordinate=0,remaining_live=0;
    unsigned references_cleared=0;
};
// Qualified normal3515C projection with B8/BC/144 zero and an empty live
// effect registry. Storage release is a separate REQUIRED action if nonzero;
// no live owned pool is published by this projection.
inline bool project_native_normal_delete(const NativeActorCameraBindProfile& profile,
    const ActorPoolBootstrapSnapshot& before,const ParticleBootSnapshot& effects,
    std::uint32_t slot,ActorPoolBootstrapSnapshot& out,SelectedProgressImage& progress,
    NormalActorDeletionProjection& receipt,std::string& error,bool effects_handled=false,bool* retainedOut=nullptr,bool group_release_handled=false){
    if(retainedOut)*retainedOut=false;
    error.clear();const auto fail=[&](const char* text){error=text;return false;};
    const auto& region=before.normal;
    if(!profile.ready()||!before.known||!before.generation||!before.map_identity||!before.static_counters_known||!before.normal_used||region.stride!=364||
       std::uint64_t(region.count)*364!=region.bytes.size()||region.byte_known.size()!=region.bytes.size()||
       before.shared_words[10][0]!=0x78a34||before.shared_words[11][0]!=0x78a38||before.shared_words[8][0]!=0x78a2c||before.normal_free_head!=before.shared_words[11][1])return fail("Normal deletion source/owner/count/head unavailable");
    try{
        auto next=before;auto nextProgress=progress;NormalActorDeletionProjection result;result.slot=slot;
        const auto valid=[&](std::uint32_t actor){return actor>=region.base&&(actor-region.base)%364==0&&std::uint64_t(actor-region.base)+364<=region.bytes.size();};
        const auto read=[&](std::uint32_t actor,unsigned field,std::uint32_t& value){if(!valid(actor))return false;const auto at=std::size_t(actor-region.base)+field;value=0;for(unsigned b=0;b<4;++b){if(!next.normal.byte_known[at+b])return false;value|=std::uint32_t(next.normal.bytes[at+b])<<(8*b);}return true;};
        const auto write=[&](std::uint32_t actor,unsigned field,std::uint32_t value){const auto at=std::size_t(actor-region.base)+field;for(unsigned b=0;b<4;++b){next.normal.bytes[at+b]=std::uint8_t(value>>(8*b));next.normal.byte_known[at+b]=1;}};
        std::uint32_t hostedNormal=0;if(!native_hosted_normal_count(before,hostedNormal))return fail("Normal deletion special list malformed"); // r607 item 211
        std::vector<std::uint32_t> active;auto cursor=before.shared_words[10][1];std::uint32_t previous=0;
        while(cursor){std::uint32_t back=0,following=0;if(active.size()+hostedNormal>=before.normal_used||!read(cursor,16,back)||back!=previous||!read(cursor,12,following))return fail("Normal deletion current chain differs");active.push_back(cursor);previous=cursor;cursor=following;}
        if(active.size()+hostedNormal!=before.normal_used||std::find(active.begin(),active.end(),slot)==active.end())return fail("Normal deletion actor lacks live membership");
        if(before.normal_free_head&&(!valid(before.normal_free_head)||std::find(active.begin(),active.end(),before.normal_free_head)!=active.end()))return fail("Normal deletion free head overlaps live chain");
        std::uint32_t flags=0,a0=0,b8=0,bc=0,aux=0,back=0;
        // Source 0x3515C order: the 9C prefix always runs; B8 != 0 (a sound still owns the actor) RETAINS the actor after it.
        if(!read(slot,0x9c,flags)||!read(slot,0xa0,a0)||!read(slot,0xb8,b8)||!read(slot,12,result.captured_next))return fail("Normal deletion resource preimage unknown");
        if(!(flags&4)||(a0&0x20000))return fail("Normal deletion special/unflagged actor unsupported");
        const bool retain=b8!=0;
        if(retain&&!retainedOut)return fail("Normal deletion retained (B8) path needs caller support");
        if(!retain){
            std::string missing;
            const std::pair<unsigned,std::uint32_t*> fields[]={{0xbc,&bc},{0x144,&aux},{8,&result.storage_coordinate},{16,&back}};
            // r607 item 166: source 0x35204 frees a nonzero +144 animation context through 0x4275C. The native bank owns that context
            // (native_context_pointer_matches(owned): four zero bytes, all UNKNOWN, written only by the bank writers); its entry is
            // keyed by the actor lease, which this deletion ends, so the bank drops it on its next lifetime cleanup. Any other
            // unknown +144 still refuses.
            bool ownedContext=false;
            {const auto at=std::size_t(slot-region.base)+0x144;if(valid(slot)){ownedContext=true;for(unsigned b=0;b<4;++b)if(region.bytes[at+b]!=0||region.byte_known[at+b]!=0)ownedContext=false;}}
            for(const auto& field:fields)if(!(field.first==0x144&&ownedContext)&&!read(slot,field.first,*field.second))missing+=" +"+std::to_string(field.first);
            if(!missing.empty()){error="Normal deletion resource preimage unknown fields"+missing;return false;}
            if((bc&&!group_release_handled)||aux){error="Normal deletion retained/special/aux/effect resource path unsupported slot="+std::to_string(slot)+" bc="+std::to_string(bc)+" aux="+std::to_string(aux)+" af="+std::to_string(next.normal.bytes[std::size_t(slot-region.base)+0xaf]);return false;}
        }
        auto retainedFlags=flags;
        if(!(flags&0x20000000u)){
            if(flags&0x40000000u){if(!nextProgress.observed||!nextProgress.generation)return fail("Normal deletion dirty owner unavailable");nextProgress.dirty_7ba68=1;nextProgress.dirty_known=true;retainedFlags&=~0x40000000u;}
            for(auto actor:active)for(unsigned field:{0xdcu,0xd8u,0xe0u}){std::uint32_t value=0;if(!read(actor,field,value))return fail("Normal deletion actor reference preimage unknown");if(value==slot){write(actor,field,0);++result.references_cleared;}}
            // Original34DE40 compares this word with the completed traversal's
            // NULL v1, not the deleted actor. The value is preserved either way.
            if(!effects.known||!effects.generation||(effects.active_head&&!effects_handled))return fail("Normal deletion live effect registry unavailable/nonempty");
            retainedFlags|=0x20000000u;
        }
        if(retain){
            write(slot,0x9c,retainedFlags);*retainedOut=true;result.remaining_live=next.normal_used;result.known=true;
            out=std::move(next);progress=std::move(nextProgress);receipt=result;return true;
        }
        write(slot,0xbc,0);write(slot,0xb8,0);write(slot,0xa0,0);write(slot,0x9c,0);
        if(result.captured_next)write(result.captured_next,16,back);
        if(back)write(back,12,result.captured_next);else next.shared_words[10][1]=result.captured_next;
        write(slot,16,0);write(slot,12,before.normal_free_head);
        next.normal_free_head=slot;next.shared_words[11][1]=slot;--next.normal_used;
        result.remaining_live=next.normal_used;result.known=true;
        out=std::move(next);progress=std::move(nextProgress);receipt=result;return true;
    }catch(const std::exception&){return fail("Normal deletion projection host allocation refused");}
}
// Source 0x3515C for a SPECIAL actor (A0 bit 0x20000, 200-byte record, list head 0x78A3C / free head 0x78A40 / count special_used).
// 1) when 9C lacks 0x20000000: clear 9C bit 0x40000000 (+dirty 0x7BA68), 0x34DE0 clears every NORMAL actor's DC/D8/E0 reference to the
//    deleted actor, 0x4DAEC clears the owner of its live effects (project_native_particle_owner_clear, caller), then 9C |= 0x20000000;
// 2) B8 != 0: the sound is still active, the actor is RETAINED (nothing else changes, repeated visits repeat only this check);
// 3) otherwise storage release (caller), a nonzero BC requires the caller's
//    staged 0x4CEAC group release, B8=BC=A0=9C=0, unlink from the special
//    list and push on the special free list.
inline bool project_native_special_delete(const NativeActorCameraBindProfile& profile,
    const ActorPoolBootstrapSnapshot& before,const ParticleBootSnapshot& effects,
    std::uint32_t slot,ActorPoolBootstrapSnapshot& out,SelectedProgressImage& progress,
    NormalActorDeletionProjection& receipt,bool& retained,std::string& error,bool group_release_handled=false){
    error.clear();retained=false;const auto fail=[&](const char* text){error=text;return false;};
    const auto& special=before.special;const auto& normal=before.normal;
    if(!profile.ready()||!before.known||!before.generation||!before.map_identity||!before.static_counters_known||!before.special_used||
       special.stride!=200||std::uint64_t(special.count)*200!=special.bytes.size()||special.byte_known.size()!=special.bytes.size()||
       normal.stride!=364||std::uint64_t(normal.count)*364!=normal.bytes.size()||normal.byte_known.size()!=normal.bytes.size()||
       before.shared_words[12][0]!=0x78a3c||before.shared_words[13][0]!=0x78a40||before.shared_words[10][0]!=0x78a34||
       before.special_free_head!=before.shared_words[13][1])return fail("Special deletion source/owner/count/head unavailable");
    try{
        auto next=before;auto nextProgress=progress;NormalActorDeletionProjection result;result.slot=slot;
        const auto validS=[&](std::uint32_t a){return a>=special.base&&(a-special.base)%200==0&&std::uint64_t(a-special.base)+200<=special.bytes.size();};
        const auto validN=[&](std::uint32_t a){return a>=normal.base&&(a-normal.base)%364==0&&std::uint64_t(a-normal.base)+364<=normal.bytes.size();};
        const auto readS=[&](std::uint32_t a,unsigned field,std::uint32_t& value){if(!validS(a))return false;const auto at=std::size_t(a-special.base)+field;value=0;for(unsigned b=0;b<4;++b){if(!next.special.byte_known[at+b])return false;value|=std::uint32_t(next.special.bytes[at+b])<<(8*b);}return true;};
        const auto writeS=[&](std::uint32_t a,unsigned field,std::uint32_t value){const auto at=std::size_t(a-special.base)+field;for(unsigned b=0;b<4;++b){next.special.bytes[at+b]=std::uint8_t(value>>(8*b));next.special.byte_known[at+b]=1;}};
        const auto readN=[&](std::uint32_t a,unsigned field,std::uint32_t& value){if(!validN(a))return false;const auto at=std::size_t(a-normal.base)+field;value=0;for(unsigned b=0;b<4;++b){if(!next.normal.byte_known[at+b])return false;value|=std::uint32_t(next.normal.bytes[at+b])<<(8*b);}return true;};
        const auto writeN=[&](std::uint32_t a,unsigned field,std::uint32_t value){const auto at=std::size_t(a-normal.base)+field;for(unsigned b=0;b<4;++b){next.normal.bytes[at+b]=std::uint8_t(value>>(8*b));next.normal.byte_known[at+b]=1;}};
        // r607 item 211: the special list may host normal-pool D9 children (34C44): list links resolve in either pool.
        const auto readL=[&](std::uint32_t a,unsigned field,std::uint32_t& value){return validS(a)?readS(a,field,value):readN(a,field,value);};
        const auto writeL=[&](std::uint32_t a,unsigned field,std::uint32_t value){if(validS(a))writeS(a,field,value);else writeN(a,field,value);};
        std::vector<std::uint32_t> active;auto cursor=before.shared_words[12][1];std::uint32_t previous=0;std::size_t listed=0;
        while(cursor){std::uint32_t back=0,following=0;if(listed>=std::size_t(before.special_used)+before.normal_used||!readL(cursor,16,back)||back!=previous||!readL(cursor,12,following))return fail("Special deletion current chain differs");++listed;if(validS(cursor))active.push_back(cursor);previous=cursor;cursor=following;}
        if(active.size()!=before.special_used||std::find(active.begin(),active.end(),slot)==active.end())return fail("Special deletion actor lacks live membership");
        if(before.special_free_head&&(!validS(before.special_free_head)||std::find(active.begin(),active.end(),before.special_free_head)!=active.end()))return fail("Special deletion free head overlaps live chain");
        std::uint32_t flags=0,a0=0,b8=0,bc=0,back=0;
        // r607 item 171: source order 0x3515C - BC is consumed only after the B8 != 0 retain check (step 3), so a retained actor whose
        // BC is the deliberately unknown Windows policy group (native-actor-sound-start99, manager 0/1) no longer refuses here.
        if(!readS(slot,0x9c,flags)||!readS(slot,0xa0,a0)||!readS(slot,0xb8,b8)||!readS(slot,8,result.storage_coordinate)||!readS(slot,12,result.captured_next)||!readS(slot,16,back))
            {std::string m="Special deletion resource preimage unknown slot="+std::to_string(slot);std::uint32_t v=0; // diagnostic field list
             for(unsigned f:{0x9cu,0xa0u,0xb8u,8u,12u,16u}){if(!readS(slot,f,v))m+=" +"+std::to_string(f);}
             error=m;return false;}
        if(!(flags&4)||!(a0&0x20000))return fail("Special deletion requires a flagged special200 actor");
        if(!(flags&0x20000000u)){
            auto newFlags=flags;
            if(flags&0x40000000u){if(!nextProgress.observed||!nextProgress.generation)return fail("Special deletion dirty owner unavailable");nextProgress.dirty_7ba68=1;nextProgress.dirty_known=true;newFlags&=~0x40000000u;}
            std::uint32_t hostedLive=0;if(!native_hosted_normal_count(before,hostedLive))return fail("Special deletion special list malformed"); // r607 item 211
            std::vector<std::uint32_t> live;auto cur=before.shared_words[10][1];std::uint32_t prev=0;
            while(cur){std::uint32_t back2=0,following2=0;if(live.size()+hostedLive>=before.normal_used||!readN(cur,16,back2)||back2!=prev||!readN(cur,12,following2))return fail("Special deletion normal chain differs");live.push_back(cur);prev=cur;cur=following2;}
            if(live.size()+hostedLive!=before.normal_used)return fail("Special deletion normal chain count differs");
            for(auto actor:live)for(unsigned field:{0xdcu,0xd8u,0xe0u}){std::uint32_t value=0;if(!readN(actor,field,value))return fail("Special deletion actor reference preimage unknown");if(value==slot){writeN(actor,field,0);++result.references_cleared;}}
            if(!effects.known||!effects.generation)return fail("Special deletion live effect registry unavailable");
            flags=newFlags|0x20000000u;writeS(slot,0x9c,flags);
        }
        if(b8){
            retained=true;result.remaining_live=next.special_used;result.known=true;
            out=std::move(next);progress=std::move(nextProgress);receipt=result;return true;
        }
        if(!readS(slot,0xbc,bc))return fail("Special deletion resource preimage unknown +188 (B8 == 0)");
        if(bc&&!group_release_handled)return fail("Special deletion needs staged sound group release (0x4CEAC)");
        writeS(slot,0xbc,0);writeS(slot,0xb8,0);writeS(slot,0xa0,0);writeS(slot,0x9c,0);
        if(result.captured_next)writeL(result.captured_next,16,back);
        if(back)writeL(back,12,result.captured_next);else next.shared_words[12][1]=result.captured_next;
        writeS(slot,16,0);writeS(slot,12,before.special_free_head);
        next.special_free_head=slot;next.shared_words[13][1]=slot;--next.special_used;
        result.remaining_live=next.special_used;result.known=true;
        out=std::move(next);progress=std::move(nextProgress);receipt=result;return true;
    }catch(const std::exception&){return fail("Special deletion projection host allocation refused");}
}
}
