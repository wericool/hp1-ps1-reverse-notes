#pragma once
#include "static_actor_prefix.h"
#include "front_end_heap.h"
#include <algorithm>
#include <exception>
#include <utility>
namespace hp1native {
class ActorUpdateOrderProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_actor_update_order(const std::filesystem::path&,ActorUpdateOrderProfile&,std::string&);
};
struct NativeActorUpdateMember {
    bool special=false;
    // r607 item 209: a NORMAL-pool actor (364 bytes) that a special parent spawned with D9 (346B0 -> 34C44: inserted after the parent,
    // i.e. into the SPECIAL list [0x78A3C]). It is listed in `hosted` (its pool, not the normal list) and in `special_pass` (its list).
    bool special_list=false;
    std::uint32_t record_index=0,slot_index=0,slot=0,next=0,flags_9c=0,flags_a0=0;
};
struct NativeActorUpdateOrder {
    bool known=false;
    std::uint64_t generation=0,map_identity=0,world_revision=0;
    std::vector<NativeActorUpdateMember> normal,special;
    // r607 item 209: the special LIST in link order (35E48/35E68 visit order): special-pool members and hosted normal-pool members.
    std::vector<NativeActorUpdateMember> special_pass;
    // r607 item 209: normal-pool members hosted in the special list (not in the normal LIST `normal`): normal_used = normal + hosted.
    std::vector<NativeActorUpdateMember> hosted;
};
inline bool prepare_actor_update_order(const std::filesystem::path& gam,ActorUpdateOrderProfile& out,std::string& error){
    FrontEndHeapProfile p;if(!prepare_front_end_heap(gam,p,error))return false;
    ActorUpdateOrderProfile next;next.ready_=true;out=next;return true;
}
// Source35CDC/35E4C read78A34/78A3C;35D60/35E6C read current actor+C.
// This observes current owned links only. It does NOT run35CD0's prefix/callees,
// publish7B590, increment the clock, or predict links after callbacks.
inline bool observe_native_actor_update_order(const ActorUpdateOrderProfile& profile,const ActorPoolBootstrapSnapshot& pools,
    const std::vector<StaticActorPrefixSnapshot>& receipts,std::uint64_t revision,NativeActorUpdateOrder& out,std::string& error){
    error.clear();
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!pools.known||!pools.generation||!pools.map_identity||revision<pools.last_sequence||
       pools.shared_words[10][0]!=0x78a34||pools.shared_words[12][0]!=0x78a3c)
        return fail("Actor order source/current world/head coordinates unavailable");
    try{
        NativeActorUpdateOrder next;next.generation=pools.generation;next.map_identity=pools.map_identity;next.world_revision=revision;
        for(unsigned group=0;group<2;++group){
            const auto& region=group?pools.special:pools.normal;const auto used=group?pools.special_used:pools.normal_used;
            auto& members=group?next.special:next.normal;auto cursor=pools.shared_words[group?12:10][1];
            if(region.stride!=(group?200u:364u)||used>region.count||std::uint64_t(region.count)*region.stride!=region.bytes.size()||
               region.byte_known.size()!=region.bytes.size()||used>receipts.size())return fail("Actor order owned pool extent/count unavailable");
            std::size_t receiptCount=0;
            for(const auto& receipt:receipts)if(receipt.outcome==StaticActorPrefixSnapshot::Outcome::Constructed&&receipt.special==bool(group)){
                if(!receipt.known||receipt.pending||!receipt.list_completed||receipt.generation!=pools.generation||receipt.map_identity!=pools.map_identity)
                    return fail("Actor order current constructed receipt differs");
                ++receiptCount;
            }
            if(receiptCount!=used)return fail("Actor order static membership count differs; dynamic ownership required");
            members.reserve(used);
            while(cursor){
                if(members.size()>=used||cursor<region.base||(cursor-region.base)%region.stride||
                   std::uint64_t(cursor-region.base)+region.stride>region.bytes.size())return fail("Actor order cycle or foreign/unaligned slot");
                for(const auto& prior:members)if(prior.slot==cursor)return fail("Actor order link cycle");
                const auto at=std::size_t(cursor-region.base);const auto index=std::uint32_t(at/region.stride);
                const StaticActorPrefixSnapshot* found=nullptr;
                for(const auto& receipt:receipts)if(receipt.outcome==StaticActorPrefixSnapshot::Outcome::Constructed&&receipt.special==bool(group)&&receipt.slot==cursor){
                    if(found)return fail("Actor order slot has ambiguous receipt");
                    found=&receipt;
                }
                if(!found||found->slot_index!=index||found->record_index>=receipts.size()||&receipts[found->record_index]!=found)return fail("Actor order slot lacks current receipt");
                const auto read=[&](unsigned field,std::uint32_t& raw){raw=0;for(unsigned byte=0;byte<4;++byte){if(!region.byte_known[at+field+byte])return false;raw|=std::uint32_t(region.bytes[at+field+byte])<<(8*byte);}return true;};
                NativeActorUpdateMember member;member.special=bool(group);member.slot=cursor;member.slot_index=index;member.record_index=found->record_index;
                if(!read(12,member.next)||!read(0x9c,member.flags_9c)||!read(0xa0,member.flags_a0))return fail("Actor order current next/flags bytes unknown");
                members.push_back(member);cursor=member.next;
            }
            if(members.size()!=used)return fail("Actor order unreachable owned membership");
        }
        next.known=true;out=std::move(next);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
