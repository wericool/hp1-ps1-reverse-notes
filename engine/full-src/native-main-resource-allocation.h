#pragma once
#include "dpsx_load_prefix.h"
#include "particle_boot.h"
#include "native-packet-storage.h"
namespace hp1native {
// Main10188/10190 consume the loaded scene, not an actor return. Both the
// gameplay caller and UI callers use these same unpublished transactions.
inline bool allocate_native_main_particles(const ParticleBootSource& source,const FrontEndHeapProfile& heapSource,
    const CastleHubLevelRecords& records,const DpsxLoadPrefixSnapshot& scene,std::uint64_t sequence,
    std::uint32_t limit,OwnedFrontEndHeap& heap,OwnedParticleBoot& particles,OwnedParticleTemplates& templates,std::string& error,
    const std::vector<ParticleLiveRecord>& preimage={}){
    const auto& before=heap.snapshot();
    if(!scene.known||!before.known||before.execution_stopped||scene.heap_generation!=before.generation||
       scene.original_bytes!=records.dpsx||scene.particle_count!=records.max_particles||
       particles.snapshot().known||templates.snapshot().pool_known||!sequence||
       sequence<=before.last_sequence||sequence<=scene.last_sequence){error="Main particles require current loaded scene/count and fresh same heap";return false;}
    unsigned publications=0;
    for(const auto& w:scene.writes)if(w.coordinate==0x79188&&w.width==4){
        if(w.pc!=0x187cc||w.value!=scene.particle_count){error="Main particle count producer differs from187CC";return false;}
        ++publications;
    }
    if(publications!=1){error="Main particles need exactly one actual187CC count publication";return false;}
    try{
        auto stagedHeap=heap;auto stagedParticles=particles;auto stagedTemplates=templates;
        ParticleBootCall call;call.observed=call.count_publication_observed=call.heap_observed=true;
        call.source_address=0x4dab4;call.sequence=sequence;call.count_publication_address=0x187cc;
        call.published_count=scene.particle_count;call.heap_generation=before.generation;
        call.heap_frontier=before.frontier;call.host_record_limit=limit;ParticleBootResult boot;
        if(!apply_particle_boot(source,records,call,preimage,stagedParticles,stagedTemplates,boot,error))return false;
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107d4;
        allocation.argument=boot.allocated_bytes;allocation.generation=before.generation;allocation.sequence=sequence;
        FrontEndHeapResult result;
        if(!execute_front_end_heap(heapSource,allocation,stagedHeap,result,error))return false;
        if(result.division_break||result.value!=before.frontier||result.advance!=boot.allocated_bytes||
           stagedHeap.snapshot().frontier!=stagedParticles.snapshot().heap_frontier){error="Main particle allocation differs from same107D4 heap";return false;}
        heap=std::move(stagedHeap);particles=std::move(stagedParticles);templates=std::move(stagedTemplates);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
inline bool allocate_native_main_packets(const NativePacketArenasProfile& source,const DpsxLoadPrefixSnapshot& scene,
    const SceneMarkerHelperSnapshot& marker,std::uint64_t sequence,OwnedFrontEndHeap& heap,
    NativePacketArenasReceipt& arenas,OwnedNativePacketStorage& storage,std::string& error){
    if(!scene.known||!marker.known||!marker.returned||scene.heap_generation!=heap.snapshot().generation||
       arenas.heap_generation||storage.snapshot().allocated||sequence<=scene.last_sequence){error="Main packets require current loaded scene/marker and fresh same heap";return false;}
    NativePacketArenasInput call;call.select_mode=call.flags_known=call.scene_gate_known=true;
    call.flags=scene.flags;call.generation=heap.snapshot().generation;call.sequence=sequence;
    unsigned flags=0,gates=0;
    for(const auto& w:scene.writes)if(w.coordinate==0x7915c&&w.width==4){
        if(w.pc!=0x18428||w.value!=scene.flags){error="Main packet flags producer differs";return false;}++flags;
    }
    for(const auto& w:marker.shared_words)if(w[0]==0x7c78c){call.scene_gate=w[1];++gates;}
    if(flags!=1||gates!=1){error="Main packet flags/gate publication absent or ambiguous";return false;}
    if(call.flags&0x20000u){
        const auto at=std::size_t(scene.map.header);
        if(!scene.map.present||at>scene.bytes.size()||8>scene.bytes.size()-at||
           scene.known_bytes.size()!=scene.bytes.size()||!scene.known_bytes[at+6]||!scene.known_bytes[at+7]||
           std::uint64_t(scene.base)+at>UINT32_MAX){error="Main packets consumed unknown current map size";return false;}
        call.header_known=call.header_size_known=true;call.header=scene.base+std::uint32_t(at);
        call.header_kib=std::uint16_t(scene.bytes[at+6])|(std::uint16_t(scene.bytes[at+7])<<8);
    }
    try{
        auto stagedHeap=heap;NativePacketArenasReceipt receipt;OwnedNativePacketStorage backing;
        if(!execute_native_packet_arenas(source,call,stagedHeap,receipt,error)||
           !initialize_native_packet_storage(heap,stagedHeap,receipt,backing,error))return false;
        heap=std::move(stagedHeap);arenas=std::move(receipt);storage=std::move(backing);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
