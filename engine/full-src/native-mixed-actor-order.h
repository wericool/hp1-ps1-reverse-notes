#pragma once
#include "actor_update_order.h"
#include "native-dynamic-actor-vm.h"
#include <algorithm>
#include <tuple>
#include <vector>
namespace hp1native {
struct NativeDynamicActorMembershipAccess {
    static WordArenaAllocationLifetime lifetime(const NativeDynamicActorVmBinding& b,const ActorPoolBootstrapSnapshot& ps,const WordArenaProfile& profile,const OwnedWordArena& arena){
        if(!b.ready_||b.generation_!=ps.generation||b.map_identity_!=ps.map_identity||(!b.publication_revision_||b.publication_revision_>ps.last_sequence)||b.slot_index_>=ps.normal.count||b.slot_!=ps.normal.base+b.slot_index_*364)return WordArenaAllocationLifetime::Invalid;
        return observe_word_arena_allocation_lifetime(profile,arena,b.allocation_);
    }
    static bool validate(const NativeDynamicActorVmBinding& b,const ActorPoolBootstrapSnapshot& ps,const WordArenaProfile& profile,
        const OwnedWordArena& arena,std::string& error){
        if(!b.ready_||b.generation_!=ps.generation||b.map_identity_!=ps.map_identity||(!b.publication_revision_||b.publication_revision_>ps.last_sequence)||
           b.slot_index_>=ps.normal.count||b.slot_!=ps.normal.base+b.slot_index_*364){error="Dynamic membership owner/lifetime differs";return false;}
        std::uint32_t diagnostic=0;
        if(!encode_word_arena_reference(profile,arena,b.allocation_,b.storage_,diagnostic,error))return false;
        const auto at=std::size_t(b.slot_index_)*364+8;std::uint32_t payload=0;
        if(at>ps.normal.bytes.size()||4>ps.normal.bytes.size()-at||ps.normal.byte_known.size()!=ps.normal.bytes.size())return false;
        for(unsigned i=0;i<4;++i){if(!ps.normal.byte_known[at+i])return false;payload|=std::uint32_t(ps.normal.bytes[at+i])<<(8*i);}
        if(payload!=b.storage_.raw_coordinate()){error="Dynamic membership allocation alias differs";return false;}
        return true;
    }
    // r607 item 102: the owner part of lifetime() (Invalid when false) and the allocation it then observes.
    static bool basic(const NativeDynamicActorVmBinding& b,const ActorPoolBootstrapSnapshot& ps){
        return b.ready_&&b.generation_==ps.generation&&b.map_identity_==ps.map_identity&&b.publication_revision_&&b.publication_revision_<=ps.last_sequence&&
            b.slot_index_<ps.normal.count&&b.slot_==ps.normal.base+b.slot_index_*364;
    }
    static const WordArenaAllocation* allocation_ptr(const NativeDynamicActorVmBinding& b){return &b.allocation_;}
    static std::uint32_t local_count(const NativeDynamicActorVmBinding& b){return b.locals_;}
    static std::uint32_t trigger_count(const NativeDynamicActorVmBinding& b){return b.descriptor_.trigger_count_raw&255u;}
    static std::uint32_t collision_capacity(const NativeDynamicActorVmBinding& b){return b.descriptor_.collision_words_raw&0x3fffffffu;} // r607 item 193
    static WordArenaAllocation allocation(const NativeDynamicActorVmBinding& b){return b.allocation_;}
    static const WordArenaBuffer& storage(const NativeDynamicActorVmBinding& b){return b.storage_;}
    static std::uint32_t slot_index(const NativeDynamicActorVmBinding& b){return b.slot_index_;}
};
// Read current links, authenticate BOTH receipt types. This is not actor dispatch.
inline bool observe_native_mixed_actor_order(const ActorUpdateOrderProfile& profile,const WordArenaProfile& arenaProfile,
    const OwnedActorPoolBootstrap& owner,const OwnedWordArena& arena,const std::vector<StaticActorPrefixSnapshot>& receipts,
    const std::vector<NativeDynamicActorVmBinding>& births,std::uint64_t revision,NativeActorUpdateOrder& out,std::string& error){
    error.clear();const auto& pools=owner.snapshot();
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!pools.known||!pools.generation||!pools.map_identity||revision<pools.last_sequence||
       arena.snapshot().generation!=pools.generation||pools.shared_words[10][0]!=0x78a34||pools.shared_words[12][0]!=0x78a3c)
        return fail("Mixed actor order current world/head coordinates unavailable");
    try{
        // r607 item 102 (performance): every lifetime is observed ONCE per call (batched receipt index) and slot ownership is
        // looked up by slot; the checks and their failure texts are unchanged (the former loops were O(births^2 x receipts)).
        std::vector<const WordArenaAllocation*> query;query.reserve(births.size()+receipts.size());
        std::vector<bool> birthBasic(births.size());
        for(std::size_t i=0;i<births.size();++i){
            birthBasic[i]=NativeDynamicActorMembershipAccess::basic(births[i],pools);
            query.push_back(birthBasic[i]?NativeDynamicActorMembershipAccess::allocation_ptr(births[i]):nullptr);
        }
        for(const auto& r:receipts)query.push_back(&r.allocation);
        std::vector<WordArenaAllocationLifetime> life;
        observe_word_arena_allocation_lifetimes(arenaProfile,arena,query,life);
        const auto birthLife=[&](std::size_t i){return birthBasic[i]?life[i]:WordArenaAllocationLifetime::Invalid;};
        const auto receiptLife=[&](std::size_t i){return life[births.size()+i];};
        // Duplicate checks on small sorted vectors (same order of failure: validation of birth i precedes its duplicate test).
        std::vector<std::uint32_t> runtimeIds,liveSlots;runtimeIds.reserve(births.size());liveSlots.reserve(births.size());
        const auto insertUnique=[](std::vector<std::uint32_t>& set,std::uint32_t value){
            const auto it=std::lower_bound(set.begin(),set.end(),value);
            if(it!=set.end()&&*it==value){return false;}
            set.insert(it,value);return true;
        };
        for(std::size_t i=0;i<births.size();++i){
            const auto lifetime=birthLife(i);
            if(births[i].runtime_id()<receipts.size()||lifetime==WordArenaAllocationLifetime::Invalid)return fail("Dynamic allocation lifetime invalid");
            if(lifetime==WordArenaAllocationLifetime::Live&&!NativeDynamicActorMembershipAccess::validate(births[i],pools,arenaProfile,arena,error))return false;
            if(!insertUnique(runtimeIds,births[i].runtime_id()))return fail("Duplicate dynamic actor identity/slot");
            if(lifetime==WordArenaAllocationLifetime::Live&&!insertUnique(liveSlots,births[i].slot()))return fail("Duplicate dynamic actor identity/slot");
        }
        NativeActorUpdateOrder next;next.known=true;next.generation=pools.generation;next.map_identity=pools.map_identity;next.world_revision=revision;
        // r607 item 209: owners of BOTH pools first; then walk the normal list [0x78A34] and the special list [0x78A3C]. The special list
        // may host normal-pool actors (D9 children of special parents, 34C44): they are owned by the normal pool and listed in `hosted` (special_list
        // set; `normal` stays the normal LIST) and in `special_pass` at their link position.
        std::vector<std::tuple<std::uint32_t,bool,std::size_t>> owners[2];
        for(unsigned group=0;group<2;++group){
            const auto& region=group?pools.special:pools.normal;const auto used=group?pools.special_used:pools.normal_used;
            if(region.stride!=(group?200u:364u)||used>region.count||region.byte_known.size()!=region.bytes.size()||
               std::uint64_t(region.count)*region.stride!=region.bytes.size())return fail("Mixed actor order region extent differs");
            unsigned admitted=0;
            // slot -> live owners (static receipt index or dynamic birth index) for this group
            // (slot, dynamic?, index) sorted by slot; lookups take the equal range (statics before births inside it).
            if(!group)for(std::size_t i=0;i<births.size();++i)if(birthLife(i)==WordArenaAllocationLifetime::Live){++admitted;owners[group].emplace_back(births[i].slot(),true,i);}
            for(std::size_t ri=0;ri<receipts.size();++ri){const auto& r=receipts[ri];
                if(r.outcome!=StaticActorPrefixSnapshot::Outcome::Constructed||r.special!=bool(group))continue;
                if(!r.known||r.pending||!r.list_completed||r.generation!=pools.generation||r.map_identity!=pools.map_identity)return fail("Mixed static receipt lifetime differs");
                const auto lifetime=receiptLife(ri);
                if(lifetime==WordArenaAllocationLifetime::Invalid)return fail("Static allocation lifetime invalid");
                if(lifetime==WordArenaAllocationLifetime::Live){++admitted;owners[group].emplace_back(r.slot,false,ri);}
            }
            std::sort(owners[group].begin(),owners[group].end());
            if(admitted!=used)return fail("Mixed active owner count differs");
        }
        next.normal.reserve(pools.normal_used);next.special.reserve(pools.special_used);
        std::vector<unsigned char> visited[2]{std::vector<unsigned char>(pools.normal.count,0),std::vector<unsigned char>(pools.special.count,0)};
        const auto total=std::size_t(pools.normal_used)+pools.special_used;std::size_t walked=0;
        std::vector<NativeActorUpdateMember> hosted;
        for(unsigned list=0;list<2;++list){
            auto cursor=pools.shared_words[list?12:10][1];
            while(cursor){
                const auto inRegion=[&](const ActorPoolRegion& region){return cursor>=region.base&&(cursor-region.base)%region.stride==0&&std::uint64_t(cursor-region.base)+region.stride<=region.bytes.size();};
                unsigned group=0;
                if(list==0){if(!inRegion(pools.normal))return fail("Mixed actor order cycle/foreign slot");}
                else if(inRegion(pools.special))group=1;
                else if(!inRegion(pools.normal))return fail("Mixed actor order cycle/foreign slot");
                if(walked>=total)return fail("Mixed actor order cycle/foreign slot");
                const auto& region=group?pools.special:pools.normal;
                const auto at=std::size_t(cursor-region.base);const auto index=std::uint32_t(at/region.stride);
                if(visited[group][index]){return fail("Mixed actor link cycle");}
                visited[group][index]=1;++walked;
                bool found=false;std::uint32_t runtime=0;
                const auto lo=std::lower_bound(owners[group].begin(),owners[group].end(),std::make_tuple(cursor,false,std::size_t(0)));
                {
                    // statics first, then births (the former scan order), same ambiguity tests
                    for(auto e=lo;e!=owners[group].end()&&std::get<0>(*e)==cursor;++e)if(!std::get<1>(*e)){const auto& r=receipts[std::get<2>(*e)];
                        if(found||r.slot_index!=index||r.record_index>=receipts.size()||&receipts[r.record_index]!=&r)return fail("Mixed static membership ambiguous");
                        found=true;runtime=r.record_index;}
                    for(auto e=lo;e!=owners[group].end()&&std::get<0>(*e)==cursor;++e)if(std::get<1>(*e)){const auto& b=births[std::get<2>(*e)];
                        if(found||NativeDynamicActorMembershipAccess::slot_index(b)!=index)return fail("Mixed dynamic membership ambiguous");
                        found=true;runtime=b.runtime_id();}
                }
                if(!found)return fail("Mixed current actor lacks authenticated owner");
                const auto read=[&](unsigned off,std::uint32_t& value){value=0;for(unsigned i=0;i<4;++i){
                    if(!region.byte_known[at+off+i])return false;
                    value|=std::uint32_t(region.bytes[at+off+i])<<(8*i);}return true;};
                NativeActorUpdateMember member;member.special=bool(group);member.special_list=list==1&&group==0;member.record_index=runtime;member.slot=cursor;member.slot_index=index;
                if(!read(0xc,member.next)||!read(0x9c,member.flags_9c)||!read(0xa0,member.flags_a0))return fail("Mixed current links/flags unknown");
                if(list==1)next.special_pass.push_back(member);
                if(group)next.special.push_back(member);else if(list==1)hosted.push_back(member);else next.normal.push_back(member);
                cursor=member.next;
            }
        }
        next.hosted=std::move(hosted);
        if(next.normal.size()+next.hosted.size()!=pools.normal_used||next.special.size()!=pools.special_used)return fail("Mixed actor owner unreachable from current head");
        out=std::move(next);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
