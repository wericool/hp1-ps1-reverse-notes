#pragma once
#include "native-camera-no-floor.h"
namespace hp1native {
// Original42E44..4349C for the caller39934 (40000 temporarily CLEAR), after
// genuine434D0 static contacts and a proven empty43A78 dynamic domain.
// No position rollback/GTE/SDK output is invented; all unmodified bytes retain
// their original knownness. Contacts come from this world's real terrain query.
inline bool plan_native_static_floor_contacts(const NativeActorCameraBindProfile& source,
    std::uint32_t queryFlags,std::uint32_t flagsA0,const std::array<std::int32_t,3>& position,
    const TerrainVerticalContacts& contacts,const NativeActorCollisionSnapshot& before,
    NativeActorCollisionSnapshot& after,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!source.ready()||before.actor_id<0||!before.owner_token.owner||!before.owner_token.generation||
       (before.known_bytes>>44)||(queryFlags&0x40000u))return fail("Static floor needs qualified39934 cleared40000/current collision owner");
    // With no dynamic geometry, these heights select the absent dynamic
    // sentinel branch in the original; no null model read is invented.
    if(((queryFlags&0x200000u)&&contacts.ceiling_above_probe.found&&contacts.ceiling_above_probe.height>=10000000)||
       (!contacts.floor_below_probe.found&&contacts.floor_above_probe.found&&contacts.floor_above_probe.height>=10000000))
        return fail("Static floor selects absent dynamic sentinel path");
    auto next=before;
    const auto write=[&](unsigned at,unsigned width,std::uint32_t value){
        for(unsigned b=0;b<width;++b){next.bytes[at+b]=std::uint8_t(value>>(8*b));next.known_bytes|=std::uint64_t{1}<<(at+b);}
    };
    const auto read=[&](unsigned at,unsigned width,std::uint32_t& value){
        value=0;for(unsigned b=0;b<width;++b){if(!(next.known_bytes&(std::uint64_t{1}<<(at+b))))return false;value|=std::uint32_t(next.bytes[at+b])<<(8*b);}return true;
    };
    const auto flags=[&](std::uint32_t clear,std::uint32_t set){
        std::uint32_t value=0;if(!read(6,2,value))return false;write(6,2,(value&~clear)|set);return true;
    };
    if(queryFlags&0x200000u){
        if(!flags(0x10,0))return fail("Static ceiling prior collision flags unknown");
        write(32,4,0x3e8000);write(5,1,14);
        const auto& ceiling=contacts.ceiling_above_probe;
        if(ceiling.found){
            write(32,4,std::uint32_t(ceiling.height));write(5,1,ceiling.surface);
            std::uint32_t height=0;if(!read(16,4,height))return fail("Static ceiling current actor height unknown");
            const auto bits=std::uint32_t(position[1])+height;std::int32_t top=0;std::memcpy(&top,&bits,4);
            if(top>=ceiling.height&&!flags(0,0x10))return fail("Static ceiling collision flags unavailable");
        }
    }
    const auto& below=contacts.floor_below_probe;const auto& above=contacts.floor_above_probe;
    const auto* selected=below.found?&below:(above.found?&above:nullptr);
    if(selected){
        write(0,4,std::uint32_t(selected->height));write(4,1,selected->surface);
        if(!flags(2,1))return fail("Static floor prior collision flags unknown");
        write(12,2,selected->piece);write(14,2,selected->face);
    }else if(!(flagsA0&0x100u))write(4,1,14);
    std::uint32_t surface=0;
    if(!read(4,1,surface))return fail("Retained static floor surface unknown");
    if(surface==14){write(0,4,0xffff0000u);if(!flags(3,0))return fail("No static floor prior collision flags unknown");}
    if(selected){write(20,4,std::uint32_t(selected->height));write(28,1,selected->surface);}
    else{write(20,4,0xffff0000u);write(28,1,14);}
    if(!read(28,1,surface))return fail("Static floor secondary surface unavailable");
    if(surface==14)write(20,4,0xffff0000u);
    // The dynamic provider was genuinely empty: no dynamic source surface.
    write(24,4,0xffff0000u);write(29,1,14);
    after=next;error.clear();return true;
}
}
