#pragma once
#include "actor_pool_bootstrap.h"
#include "native-actor-camera-bind.h"
#include <algorithm>
namespace hp1native {
// Source3E458 nonnull branch. Caller must authenticate active runtime membership.
// Work on a local snapshot; qualify the whole chain before publishing.
// Original3E4A0 unconditionally stores actor at successor+10hex. A null
// successor is a real tail insertion plus a write to low RAM0x10, not a fault.
inline bool native_actor_insert_after(const NativeActorCameraBindProfile& profile,std::uint32_t actor,std::uint32_t anchor,
    std::uint64_t sequence,ActorPoolBootstrapSnapshot& owner,std::string& error){
    error.clear();
    const auto fail=[&](const char* message){error=message;return false;};
    if(!profile.ready()||!owner.known||!actor||!anchor||actor==anchor||sequence<=owner.last_sequence||
       owner.shared_words[10][0]!=0x78a34||owner.normal.stride!=364||
       owner.normal.bytes.size()!=std::uint64_t(owner.normal.count)*364||
       owner.normal.byte_known.size()!=owner.normal.bytes.size())return fail("Insert-after owner/identity unavailable");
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
        if(!native_hosted_normal_count(next,hostedNormal)||active.size()+hostedNormal>=next.normal_used||!read(cursor,12,following)||!read(cursor,16,back)||back!=previous)return fail("Insert-after current chain differs");
        active.push_back(cursor);previous=cursor;cursor=following;
    }
    if(active.size()+hostedNormal!=next.normal_used||std::find(active.begin(),active.end(),actor)==active.end()||
       std::find(active.begin(),active.end(),anchor)==active.end())return fail("Insert-after requires current members");
    std::uint32_t back=0,following=0;
    if(!read(actor,16,back)||!read(actor,12,following))return fail("Insert-after caller links unknown");
    if(back)write(back,12,following);else next.shared_words[10][1]=following;
    if(following)write(following,16,back);
    // Original3E494 reads anchor+C AFTER unlink. Actor may already follow anchor.
    std::uint32_t successor=0;
    if(!read(anchor,12,successor))return fail("Insert-after anchor successor unknown");
    write(actor,12,successor);
    if(successor)write(successor,16,actor);
    else{next.null_successor_backlink_10=actor;next.null_successor_backlink_10_known=true;}
    write(actor,16,anchor);write(anchor,12,actor);
    next.last_sequence=sequence;owner=std::move(next);return true;
}
}
