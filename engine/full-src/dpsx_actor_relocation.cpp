#include "dpsx_actor_relocation.h"
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
namespace hp1native {
namespace {
struct Image {
    std::vector<std::uint8_t> bytes;
    std::uint32_t base;
    DpsxActorRelocationResult result;
    std::size_t at(std::uint32_t coordinate,unsigned width=4) const {
        const auto offset=coordinate-base;
        if(offset>bytes.size()||width>bytes.size()-offset)
            throw std::out_of_range("DPSX relocation coordinate outside owned image");
        return offset;
    }
    std::uint32_t read(std::uint32_t coordinate,unsigned width=4) const {
        const auto offset=at(coordinate,width);std::uint32_t value=0;
        for(unsigned i=0;i<width;++i)value|=std::uint32_t(bytes[offset+i])<<(8*i);
        return value;
    }
    void write(std::uint32_t pc,std::uint32_t coordinate,std::uint32_t value) {
        const auto offset=at(coordinate);
        result.writes.push_back({pc,static_cast<std::uint32_t>(offset),value});
        for(unsigned i=0;i<4;++i)bytes[offset+i]=std::uint8_t(value>>(8*i));
    }
};
}
bool relocate_dpsx_actor_links_bounded(std::vector<std::uint8_t>& image,
    std::uint32_t scene_base,std::uint32_t map_offset,std::uint32_t incoming_previous,
    std::uint64_t max_steps,DpsxActorRelocationResult& result,std::string& error) {
    error.clear();
    try {
        if(image.size()>std::numeric_limits<std::uint32_t>::max()||
           std::uint64_t(scene_base)+image.size()>0x100000000ULL)
            throw std::out_of_range("DPSX relocation image extent wraps");
        if(map_offset>image.size()||0x34u>image.size()-map_offset)
            throw std::out_of_range("DPSX relocation map header outside owned image");
        Image memory{image,scene_base,{incoming_previous,{}}};
        std::uint64_t steps=0;
        auto step=[&](){if(steps>=max_steps)throw std::out_of_range("DPSX actor links modern operation budget refused");++steps;};
        const auto map=scene_base+map_offset;
        const auto actors=memory.read(map+4,2);
        const auto actor_table=memory.read(map+0x30);
        const auto waypoint_count=memory.read(map+0x20);
        const auto waypoint_table=memory.read(map+0x24);
        // These are separate tables in the parsed shipped layout. Refuse an
        // overlapping malformed image instead of silently replacing original
        // live header reads with fixed native counts in an aliasing case.
        const auto actor_bytes=std::uint64_t(actors)*64;
        const auto waypoint_bytes=std::uint64_t(waypoint_count)*36;
        auto range=[&](std::uint32_t coordinate,std::uint64_t size) {
            if(!size)return std::uint64_t(0);
            const auto offset=std::uint64_t(coordinate-scene_base);
            if(offset>memory.bytes.size()||size>memory.bytes.size()-offset)
                throw std::out_of_range("DPSX relocation table outside owned image");
            if(offset<std::uint64_t(map_offset)+0x34&&map_offset<offset+size)
                throw std::out_of_range("DPSX relocation table aliases map header");
            return offset;
        };
        const auto actor_begin=range(actor_table,actor_bytes);
        const auto waypoint_begin=range(waypoint_table,waypoint_bytes);
        if(actor_bytes&&waypoint_bytes&&actor_begin<waypoint_begin+waypoint_bytes&&
           waypoint_begin<actor_begin+actor_bytes)
            throw std::out_of_range("DPSX actor and waypoint tables overlap");
        // Original actor loop: entry, first waypoint, then parameter pointer.
        for(std::uint32_t i=0;i<actors;++i) {
            step();
            const auto record=actor_table+i*64;
            memory.write(0x18D18,record+0x18,memory.read(record+0x18)+scene_base);
            const auto waypoint=memory.read(record+0x34);
            memory.write(waypoint==0xFFFFFFFFu?0x18D3C:0x18D4C,record+0x34,
                waypoint==0xFFFFFFFFu?0u:waypoint+memory.read(map+0x24));
            const auto parameter=memory.read(record+0x20);
            memory.write(parameter==0xFFFFFFFFu?0x18D70:0x18D80,record+0x20,
                parameter==0xFFFFFFFFu?0u:parameter+memory.read(map+0x28));
        }
        auto previous=incoming_previous;
        for(std::uint32_t i=0;i<waypoint_count;++i) {
            step();
            const auto waypoint=waypoint_table+i*36;
            if(previous)memory.write(0x18DB8,waypoint+4,previous);
            if(memory.read(waypoint)) {
                memory.write(0x18DCC,waypoint,waypoint_table+(i+1)*36);
                previous=waypoint;
            } else previous=0;
        }
        memory.result.previous_waypoint=previous;
        for(std::uint32_t i=0;i<actors;++i) {
            step();
            const auto record=actor_table+i*64;
            auto waypoint=memory.read(record+0x34);
            if(!waypoint)continue; // No store to raw last-waypoint placeholder.
            std::size_t visited=0;
            for(;;) {
                step();
                const auto next=memory.read(waypoint);
                if(!next)break;
                if(++visited>memory.bytes.size()/4)
                    throw std::out_of_range("DPSX waypoint chain is cyclic");
                waypoint=next;
            }
            memory.write(0x18E4C,record+0x38,waypoint);
        }
        static_assert(noexcept(image.swap(memory.bytes)),"Image publication must not throw");
        static_assert(noexcept(result=std::move(memory.result)),"Receipt publication must not throw");
        image.swap(memory.bytes);result=std::move(memory.result);return true;
    } catch(const std::bad_alloc&) {error="DPSX relocation native allocation refused";}
      catch(const std::out_of_range& problem) {error=problem.what();}
    return false;
}
bool relocate_dpsx_actor_links(std::vector<std::uint8_t>& image,
    std::uint32_t scene_base,std::uint32_t map_offset,std::uint32_t incoming_previous,
    DpsxActorRelocationResult& result,std::string& error){
    return relocate_dpsx_actor_links_bounded(image,scene_base,map_offset,incoming_previous,
        std::numeric_limits<std::uint64_t>::max(),result,error);
}
}
