#pragma once
#include "actor_pool_bootstrap.h"
#include "native-actor-camera-bind.h"
#include <algorithm>
namespace hp1native {
// Source 0x3FF14 (ASL 0x1E7): walk actor+0xC to the tail of the normal list; when the executing actor is not already the tail,
// unlink it (next.prev = prev, prev.next = next or head 0x78A34 = next) and append it after the tail (tail.next = actor,
// actor.prev = tail, actor.next = NULL). A tail actor is a no-op. Caller authenticates active runtime membership.
// Works on a local snapshot: even a late failure publishes nothing.
inline bool native_actor_move_to_tail(const NativeActorCameraBindProfile& profile,std::uint32_t actor,
    std::uint64_t sequence,ActorPoolBootstrapSnapshot& owner,std::string& error){
    error.clear();
    const auto fail=[&](const char* message){error=message;return false;};
    if(!profile.ready()||!owner.known||!actor||sequence<=owner.last_sequence||
       owner.shared_words[10][0]!=0x78a34||owner.normal.stride!=364||
       owner.normal.bytes.size()!=std::uint64_t(owner.normal.count)*364||
       owner.normal.byte_known.size()!=owner.normal.bytes.size())return fail("Move-to-tail owner/identity unavailable");
    auto next=owner;
    const auto read=[&](std::uint32_t slot,unsigned off,std::uint32_t& value){
        if(slot<next.normal.base||(slot-next.normal.base)%364||
           std::uint64_t(slot-next.normal.base)+364>next.normal.bytes.size())return false;
        const auto at=std::size_t(slot-next.normal.base)+off;value=0;
        for(unsigned i=0;i<4;++i){if(!next.normal.byte_known[at+i])return false;value|=std::uint32_t(next.normal.bytes[at+i])<<(8*i);}return true;};
    const auto write=[&](std::uint32_t slot,unsigned off,std::uint32_t value){
        const auto at=std::size_t(slot-next.normal.base)+off;
        for(unsigned i=0;i<4;++i){next.normal.bytes[at+i]=std::uint8_t(value>>(8*i));next.normal.byte_known[at+i]=1;}};
    std::vector<std::uint32_t> active;std::uint32_t hostedNormal=0; // r607 item 211
    std::uint32_t cursor=next.shared_words[10][1],previous=0;
    while(cursor){
        std::uint32_t following=0,back=0;
        if(!native_hosted_normal_count(next,hostedNormal)||active.size()+hostedNormal>=next.normal_used||!read(cursor,12,following)||!read(cursor,16,back)||back!=previous)return fail("Move-to-tail current chain differs");
        active.push_back(cursor);previous=cursor;cursor=following;
    }
    if(active.size()+hostedNormal!=next.normal_used||std::find(active.begin(),active.end(),actor)==active.end())return fail("Move-to-tail requires a current member");
    if(active.back()==actor){next.last_sequence=sequence;owner=std::move(next);return true;}
    const auto tail=active.back();
    std::uint32_t back=0,following=0;
    if(!read(actor,16,back)||!read(actor,12,following))return fail("Move-to-tail caller links unknown");
    write(following,16,back);
    if(back)write(back,12,following);else next.shared_words[10][1]=following;
    write(tail,12,actor);write(actor,16,tail);write(actor,12,0);
    next.last_sequence=sequence;owner=std::move(next);return true;
}
// r607: source 0x3FECC (ASL 0x181): a member with prev (+10) == 0 stays; otherwise prev->next = next, next->prev = prev (when next),
// actor->prev = 0, actor->next = old head, old head->prev = actor, head 0x78A34 = actor.
inline bool native_actor_move_to_head(const NativeActorCameraBindProfile& profile,std::uint32_t actor,
    std::uint64_t sequence,ActorPoolBootstrapSnapshot& owner,std::string& error){
    error.clear();
    const auto fail=[&](const char* message){error=message;return false;};
    if(!profile.ready()||!owner.known||!actor||sequence<=owner.last_sequence||
       owner.shared_words[10][0]!=0x78a34||owner.normal.stride!=364||
       owner.normal.bytes.size()!=std::uint64_t(owner.normal.count)*364||
       owner.normal.byte_known.size()!=owner.normal.bytes.size())return fail("Move-to-head owner/identity unavailable");
    auto next=owner;
    const auto read=[&](std::uint32_t slot,unsigned off,std::uint32_t& value){
        if(slot<next.normal.base||(slot-next.normal.base)%364||
           std::uint64_t(slot-next.normal.base)+364>next.normal.bytes.size())return false;
        const auto at=std::size_t(slot-next.normal.base)+off;value=0;
        for(unsigned i=0;i<4;++i){if(!next.normal.byte_known[at+i])return false;value|=std::uint32_t(next.normal.bytes[at+i])<<(8*i);}return true;};
    const auto write=[&](std::uint32_t slot,unsigned off,std::uint32_t value){
        const auto at=std::size_t(slot-next.normal.base)+off;
        for(unsigned i=0;i<4;++i){next.normal.bytes[at+i]=std::uint8_t(value>>(8*i));next.normal.byte_known[at+i]=1;}};
    std::vector<std::uint32_t> active;std::uint32_t hostedNormal=0; // r607 item 211
    std::uint32_t cursor=next.shared_words[10][1],previous=0;
    while(cursor){
        std::uint32_t following=0,back=0;
        if(!native_hosted_normal_count(next,hostedNormal)||active.size()+hostedNormal>=next.normal_used||!read(cursor,12,following)||!read(cursor,16,back)||back!=previous)return fail("Move-to-head current chain differs");
        active.push_back(cursor);previous=cursor;cursor=following;
    }
    if(active.size()+hostedNormal!=next.normal_used||std::find(active.begin(),active.end(),actor)==active.end())return fail("Move-to-head requires a current member");
    std::uint32_t back=0,following=0;
    if(!read(actor,16,back)||!read(actor,12,following))return fail("Move-to-head caller links unknown");
    if(!back){next.last_sequence=sequence;owner=std::move(next);return true;}
    write(back,12,following);if(following)write(following,16,back);
    const auto head=next.shared_words[10][1];
    write(actor,16,0);next.shared_words[10][1]=actor;write(actor,12,head);write(head,16,actor);
    next.last_sequence=sequence;owner=std::move(next);return true;
}
}
