#pragma once
#include "native-map-depth-binding.h"
#include <set>
namespace hp1native {
struct NativeMapDepthPublication {
    DpsxLoadPrefixSnapshot before_scene;
    NativeMapDepthScenePlan map;
    NativeOrderingFrameState ordering;
    NativePacketStorageSnapshot storage;
    std::uint64_t process=0,view_sequence=0;
    unsigned dma_nodes=0,fixed_palette_nodes=0;
};
// Stage the complete caller into copies of the SAME current allocation/OT.
// Count actual DMA nodes, including the second fog primitive. Logical face
// counts alone are insufficient for storage and sampled-resource metadata.
inline bool prepare_native_map_depth_publication(const NativeMapDepthSceneProfile& profile,
    const DpsxLoadPrefixSnapshot& scene,const NativeSourceVisibilityState& visibility,
    const NativeSourceViewState& view,const NativeOrderingFrameState& ordering,
    const OwnedNativePacketStorage& storage,const NativeMapDepthBinding& binding,
    NativeMapDepthPublication& out,std::string& error){
    try{
        NativeMapDepthPublication next;
        if(!plan_native_map_depth_bound_frame(profile,scene,visibility,view,ordering,storage,binding,next.map,error))return false;
        next.before_scene=scene;next.ordering=ordering;next.storage=storage.snapshot();
        next.process=view.process_id;next.view_sequence=view.sequence;
        const auto index=ordering.index,base=next.storage.buffers[index].base,start=ordering.packet_cursors[index];
        const auto word=[&](std::uint32_t address){
            if(address<base||std::uint64_t(address-base)+4>next.map.backing.size())throw std::runtime_error("Map depth DMA word escaped actual arena");
            std::uint32_t value=0;for(unsigned j=0;j<4;++j){if(next.map.known[address-base+j]!=1)throw std::runtime_error("Map depth DMA word unavailable");value|=std::uint32_t(next.map.backing[address-base+j])<<(8*j);}return value;
        };
        std::set<std::uint32_t> nodes;
        for(unsigned bucket=0;bucket<1024;++bucket){
            if(!ordering.tables[index].known.test(bucket)||!next.map.table.known.test(bucket))throw std::runtime_error("Map depth current OT knowledge unavailable");
            auto node=next.map.table.words[bucket]&0xffffffu;const auto stop=ordering.tables[index].words[bucket]&0xffffffu;
            while(node!=stop){
                if(node%4||node<start||node>=next.map.cursor||!nodes.insert(node).second)throw std::runtime_error("Map depth DMA chain escaped new source prefix or aliases another bucket");
                const auto tag=word(node),words=tag>>24;
                if(!words||std::uint64_t(node)+4ull+4ull*words>next.map.cursor)throw std::runtime_error("Map depth DMA payload exceeds published cursor");
                const auto command=word(node+4)>>24;
                if((command&0xfcu)==0x34||(command&0xfcu)==0x3c){
                    if(words<3)throw std::runtime_error("Map depth textured DMA payload truncated");
                    if(word(node+12)>>16==0x3fe0u)++next.fixed_palette_nodes;
                }
                ++next.dma_nodes;node=tag&0xffffffu;
            }
        }
        if(next.storage.revision==UINT64_MAX||next.storage.emitted_packets>UINT64_MAX-next.dma_nodes)throw std::runtime_error("Map depth packet publication metadata exhausted");
        next.ordering.tables[index]=next.map.table;next.ordering.packet_cursors[index]=next.map.cursor;
        auto& buffer=next.storage.buffers[index];
        // Source stores still publish a new revision when their values happen
        // to equal an earlier frame's payload. Equality is not a skipped call.
        if(!next.map.batches.empty()){++next.storage.revision;buffer.bytes=next.map.backing;buffer.known=next.map.known;}
        next.storage.emitted_packets+=next.dma_nodes;
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
// First CPU publication requires the exact preimage. A GPU retry requires
// the exact already-published image and cannot replay controls or source work.
inline bool prepare_native_map_depth_scene_commit(const NativeMapDepthPublication& publication,
    const DpsxLoadPrefixSnapshot& current,bool already_published,DpsxLoadPrefixSnapshot& out,std::string& error){
    const auto& expected=already_published?publication.map.scene:publication.before_scene;
    if(!current.known||current.base!=expected.base||current.heap_generation!=expected.heap_generation||
       current.generation!=expected.generation||current.bytes!=expected.bytes||current.known_bytes!=expected.known_bytes){
        error="Map depth scene commit has stale DPSX preimage or retry image";return false;
    }
    try{auto next=current;next.bytes=publication.map.scene.bytes;next.known_bytes=publication.map.scene.known_bytes;
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
