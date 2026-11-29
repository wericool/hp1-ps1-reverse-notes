#pragma once
#include "native-packet-arenas.h"
#include "native-ordering-frame.h"
#include "native-untextured-packet.h"
#include "native-mode5-map-packets.h"
#include "native-mode5-map-near.h"
#include "native-actor-model-packets.h"
#include "front_end_heap_identity.h"
#include <algorithm>
namespace hp1native {
class NativeParticlePacketProfile;struct NativeParticlePacketInput;struct NativeParticlePacketPlan;
class NativeCounterPacketProfile;struct NativeCounterPacketInput;struct NativeCounterPacketPlan;struct NativeCounterEffectFrame;
class NativeGroundShadowProfile;struct NativeGroundShadowInput;struct NativeGroundShadowPlan;
struct NativePacketBuffer {
    std::uint32_t base=0;
    std::vector<std::uint8_t> bytes,known;
};
struct NativePacketStorageSnapshot {
    bool allocated=false;
    std::uint64_t heap_generation=0,allocation_sequence=0,emitted_packets=0,revision=0;
    std::array<NativePacketBuffer,2> buffers;std::vector<NativePacketBuffer> auxiliary;
};
class OwnedNativePacketStorage {
    friend class NativeGraphicsPacketFrame;
    friend class NativeColdSceneContext;
    NativePacketStorageSnapshot state_;
    OwnedFrontEndHeap allocation_heap_;
    friend bool initialize_native_packet_storage(const OwnedFrontEndHeap&,const OwnedFrontEndHeap&,
        const NativePacketArenasReceipt&,OwnedNativePacketStorage&,std::string&);
    friend bool append_native_particle_packets(const NativeParticlePacketProfile&,const NativeParticlePacketInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeParticlePacketPlan&,std::string&);
    friend bool append_native_counter_packets(const NativeCounterPacketProfile&,const NativeCounterEffectFrame&,const NativeCounterPacketInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeCounterPacketPlan&,std::string&);
    friend bool append_native_ground_shadow_packet(const NativeGroundShadowProfile&,const NativeGroundShadowInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeGroundShadowPlan&,std::string&);
    friend bool append_native_actor_model_packets(const NativeRigidActorOrderProfile&,const NativeActorEnvironmentPacketProfile&,const NativeActorModelPacketInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeActorModelPacketPlan&,std::string&);
    friend bool append_native_actor_normal_packets(const NativeRigidActorOrderProfile&,const NativeActorNormalPacketInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeActorNormalPacketPlan&,std::string&);
    friend bool append_native_mode5_near(const NativeMode5MapProfile&,const NativeMode5ProjectionInput&,const NativeMode5PacketInput&,const NativeMode5PacketPlan&,const NativeMode5NearPadding&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeMode5NearPlan&,std::string&);
    friend bool append_native_mode5_packet(const NativeMode5MapProfile&,const NativeMode5PacketInput&,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeMode5PacketPlan&,std::string&);
    friend bool append_native_untextured_packet(const NativeUntexturedPacketProfile&,const ParticleLiveRecord&,
        std::uint32_t,std::uint32_t,NativeOrderingFrameState&,OwnedNativePacketStorage&,NativeUntexturedPacketPlan&,std::string&);
public:
    const NativePacketStorageSnapshot& snapshot()const noexcept{return state_;}
};
// Host backing for the SAME source allocation transaction. The source107D4
// allocator does not clear payloads: every fresh byte is unknown. Coordinates
// outside native RAM, wrapped/noncontiguous buffers and forged store receipts
// refuse; this platform ownership policy does not change source scalar leaves.
inline bool initialize_native_packet_storage(const OwnedFrontEndHeap& before,const OwnedFrontEndHeap& after,
    const NativePacketArenasReceipt& receipt,OwnedNativePacketStorage& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    const auto& a=before.snapshot();const auto& b=after.snapshot();const auto size=receipt.bytes_each;
    if(out.state_.allocated||!a.known||!b.known||a.execution_stopped||b.execution_stopped||
       !shares_front_end_heap_identity(before,after)||a.generation!=b.generation||a.generation!=receipt.heap_generation||
       a.lower!=b.lower||a.upper!=b.upper||receipt.last_sequence<2||receipt.last_sequence-1<=a.last_sequence||
       b.last_sequence!=receipt.last_sequence||(size&3u)||(a.frontier&3u)||a.frontier<a.lower||
       std::uint64_t(a.frontier)+2ull*size>0x200000u||
       receipt.bases[0]!=a.frontier||receipt.bases[1]!=std::uint64_t(a.frontier)+size||
       b.frontier!=std::uint64_t(a.frontier)+2ull*size||receipt.writes.size()!=4){
        return fail("Packet storage requires current contiguous source allocation/heap identity and native RAM extent");
    }
    const NativePacketArenaWrite expected[]{{0x10790,0x78b0c,receipt.bases[1]},
        {receipt.header_sized?0x13b8cu:0x13bfcu,0x78e90,receipt.bases[0]},
        {0x10790,0x78b0c,b.frontier},{0x13c08,0x78e94,receipt.bases[1]}};
    for(unsigned i=0;i<4;++i){const auto& x=receipt.writes[i];const auto& y=expected[i];
        if(x.pc!=y.pc||x.address!=y.address||x.value!=y.value){return fail("Packet storage allocation store receipt differs");}
    }
    // Static OT/SDK globals are a separate owner, never a writable packet arena.
    for(auto base:receipt.bases){if(size&&base<0x811a0u&&std::uint64_t(base)+size>0x6fb68u){return fail("Packet storage aliases source ordering/SDK globals");}}
    try {
        OwnedNativePacketStorage next;next.state_.allocated=true;next.state_.revision=1;
        next.state_.heap_generation=b.generation;next.state_.allocation_sequence=b.last_sequence;next.allocation_heap_=after;
        for(unsigned i=0;i<2;++i){auto& buffer=next.state_.buffers[i];buffer.base=receipt.bases[i];
            buffer.bytes.resize(size);buffer.known.assign(size,0);}
        static_assert(std::is_nothrow_move_assignable_v<OwnedNativePacketStorage>);
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Packet storage host backing allocation refused before publication");}
}
// Bounded native writer joins the source packet planner to its real owned
// buffers and the SAME source OT. Never submits a GPU command or derives an
// inherited mode. Frame cadence/service payloads remain caller obligations.
inline bool append_native_untextured_packet(const NativeUntexturedPacketProfile& profile,const ParticleLiveRecord& record,
    std::uint32_t xy,std::uint32_t depth,NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,
    NativeUntexturedPacketPlan& out,std::string& error){
    const auto fail=[&](const char* s){error=s;return false;};
    if(!storage.state_.allocated||!frame.index_known||frame.index>1||!frame.current_table_known||
       frame.current_table!=0x7f1a0+4096*frame.index||!frame.packet_bases_known.test(frame.index)||
       !frame.packet_cursors_known.test(frame.index)){
        return fail("Packet append requires owned storage and authenticated current frame/table/cursor");
    }
    if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets==UINT64_MAX){error="Packet storage revision/ordinal exhausted";return false;}
    const auto index=frame.index;auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||cursor<buffer.base||std::uint64_t(cursor)-buffer.base>buffer.bytes.size()||
       buffer.known.size()!=buffer.bytes.size()){
        return fail("Packet append current cursor/base differs from owned allocation");
    }
    for(unsigned at=0x14;at<0x18;++at){if(!record.known.test(at)){return fail("Packet append consumed source flags unknown");}}
    const auto flags=std::uint32_t(record.bytes[0x14])|std::uint32_t(record.bytes[0x15])<<8|
        std::uint32_t(record.bytes[0x16])<<16|std::uint32_t(record.bytes[0x17])<<24;
    const auto bucket=(flags&0x10000u)?1u:(depth>>5)<=256?(depth>>5):224+(depth>>8);
    if(bucket>=1024||!frame.tables[index].known.test(bucket)){return fail("Packet append consumed source ordering head unknown/outside owner");}
    const auto offset=std::size_t(cursor-buffer.base);
    NativeUntexturedPacketInput in;in.packet=cursor;in.ordering_table=frame.current_table;
    in.ordering_head=frame.tables[index].words[bucket];in.ordering_head_known=true;in.xy=xy;in.depth=depth;
    const auto copied=std::min<std::size_t>(32,buffer.bytes.size()-offset);
    for(unsigned i=0;i<copied;++i){in.bytes[i]=buffer.bytes[offset+i];in.known.set(i,buffer.known[offset+i]!=0);}
    try {
        NativeUntexturedPacketPlan next;
        if(!plan_native_untextured_packet(profile,record,in,next,error)){return false;}
        if(next.packet_bytes>buffer.bytes.size()-offset){return fail("Packet append exceeds selected native arena capacity");}
        // All fallible planning precedes mutation. Unwritten bytes, the other
        // buffer/table and unknown masks survive; starting a frame is no clear.
        static_assert(std::is_nothrow_move_assignable_v<NativeUntexturedPacketPlan>);
        out=std::move(next);
        for(unsigned i=0;i<out.packet_bytes;++i){buffer.bytes[offset+i]=out.bytes[i];buffer.known[offset+i]=out.known.test(i)?1:0;}
        frame.tables[index].words[bucket]=out.ordering_head;frame.tables[index].known.set(bucket);
        frame.packet_cursors[index]=out.next_packet;++storage.state_.emitted_packets;++storage.state_.revision;error.clear();return true;
    }catch(const std::bad_alloc&){return fail("Packet append planning allocation refused before publication");}
}
// Complete ordinary5804C batch serialized into the SAME source allocation.
// The terminal near-count occupies four bytes but never advances the cursor.
// Face-control mutations/near-clipped continuation remain in returned plan;
// the frame executor must publish/execute them before claiming completion.
inline bool append_native_mode5_packet(const NativeMode5MapProfile& profile,const NativeMode5PacketInput& input,NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeMode5PacketPlan& out,std::string& error){
    if(!storage.state_.allocated||!frame.index_known||frame.index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*frame.index||!frame.packet_bases_known.test(frame.index)||!frame.packet_cursors_known.test(frame.index)){
        error="Map append requires current selected table/cursor and allocated storage";return false;}
    if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets==UINT64_MAX){error="Packet storage revision/ordinal exhausted";return false;}
    const auto index=frame.index;auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.known.size()!=buffer.bytes.size()||!input.cursor_known||input.cursor!=cursor||input.capacity!=buffer.bytes.size()-(cursor-buffer.base)||input.table.words!=frame.tables[index].words||input.table.known!=frame.tables[index].known){
        error="Map batch cursor/capacity/table preimage differs from same owned buffer";return false;}
    NativeMode5PacketPlan next;if(!plan_native_mode5_packets(profile,input,next,error))return false;
    const auto offset=std::size_t(cursor-buffer.base);const auto bytes=next.words.size()*4ull;
    if(next.words.empty()||next.cursor<cursor||next.cursor-cursor!=bytes-4||bytes>buffer.bytes.size()-offset){error="Map batch serialized extent/terminal differs from owned backing";return false;}
    unsigned packets=0;for(const auto& key:next.keys)packets+=key.emits;
    if(storage.state_.emitted_packets>UINT64_MAX-packets){error="Map packet ordinal exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeMode5PacketPlan>);out=std::move(next);
    for(std::size_t j=0;j<out.words.size();++j)for(unsigned k=0;k<4;++k){buffer.bytes[offset+4*j+k]=std::uint8_t(out.words[j]>>(8*k));buffer.known[offset+4*j+k]=1;}
    frame.tables[index]=out.table;frame.packet_cursors[index]=out.cursor;storage.state_.emitted_packets+=packets;++storage.state_.revision;error.clear();return true;
}

// Same selected owned arena/OT continues immediately after its5804C prefix.
// Preflight includes rejected speculative writes;all fallible work precedes
// private storage publication. Face-control changes stay in returned journal.
inline bool append_native_mode5_near(const NativeMode5MapProfile& profile,const NativeMode5ProjectionInput& projection,
    const NativeMode5PacketInput& input,const NativeMode5PacketPlan& ordinary,const NativeMode5NearPadding& padding,
    NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeMode5NearPlan& out,std::string& error){
    const auto index=frame.index;
    if(!storage.state_.allocated||!frame.index_known||index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*index||!frame.packet_bases_known.test(index)||!frame.packet_cursors_known.test(index)||frame.packet_cursors[index]!=ordinary.cursor||frame.tables[index].words!=ordinary.table.words||frame.tables[index].known!=ordinary.table.known){error="Mode5 near does not follow SAME ordinary packet prefix";return false;}
    auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(buffer.base!=frame.packet_bases[index]||cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.bytes.size()!=buffer.known.size()||buffer.bytes.size()-(cursor-buffer.base)>UINT32_MAX){error="Mode5 near current cursor/backing differs";return false;}
    NativeMode5NearPlan next;if(!plan_native_mode5_near(profile,projection,input,ordinary,cursor,std::uint32_t(buffer.bytes.size()-(cursor-buffer.base)),frame.tables[index],padding,next,error))return false;
    const auto emitted=std::uint64_t(next.triangles)+next.quads;
    if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-emitted){error="Mode5 near storage revision/ordinal exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeMode5NearPlan>);out=std::move(next);
    if(ordinary.near_count){const auto offset=cursor-buffer.base;for(const auto& w:out.writes)for(unsigned j=0;j<w.width;++j){buffer.bytes[offset+w.offset+j]=std::uint8_t(w.value>>(8*j));buffer.known[offset+w.offset+j]=std::uint8_t((w.known>>j)&1);}
        frame.tables[index]=out.table;frame.packet_cursors[index]=out.cursor;storage.state_.emitted_packets+=emitted;++storage.state_.revision;}
    error.clear();return true;
}

inline bool append_native_actor_normal_packets(const NativeRigidActorOrderProfile& profile,const NativeActorNormalPacketInput& input,
    NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeActorNormalPacketPlan& out,std::string& error){
    const auto index=frame.index;
    if(!storage.state_.allocated||!frame.index_known||index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*index||!frame.packet_bases_known.test(index)||!frame.packet_cursors_known.test(index)){error="Actor writer requires SAME current owned arena/OT";return false;}
    auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.bytes.size()!=buffer.known.size()||!input.cursor_known||input.cursor!=cursor||input.capacity!=buffer.bytes.size()-(cursor-buffer.base)||input.table.words!=frame.tables[index].words||input.table.known!=frame.tables[index].known){error="Actor writer packet cursor/capacity/OT preimage differs";return false;}
    NativeActorNormalPacketPlan next;if(!plan_native_actor_normal_packets(profile,input,next,error))return false;
    const auto packets=std::uint64_t(next.emitted)+next.shadow_packets;if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="Actor packet storage metadata exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeActorNormalPacketPlan>);out=std::move(next);
    const auto offset=cursor-buffer.base;for(const auto& w:out.writes)for(unsigned j=0;j<w.width;++j){buffer.bytes[offset+w.offset+j]=std::uint8_t(w.value>>(8*j));buffer.known[offset+w.offset+j]=1;}
    frame.tables[index]=out.table;frame.packet_cursors[index]=out.cursor;storage.state_.emitted_packets+=packets;++storage.state_.revision;error.clear();return true;
}

inline bool append_native_actor_model_packets(const NativeRigidActorOrderProfile& profile,const NativeActorEnvironmentPacketProfile& environmentProfile,const NativeActorModelPacketInput& source,
    NativeOrderingFrameState& frame,OwnedNativePacketStorage& storage,NativeActorModelPacketPlan& out,std::string& error){
    if(!source.normal){error="Model packet normal input unavailable";return false;}const auto& input=*source.normal;
    const auto index=frame.index;
    if(!storage.state_.allocated||!frame.index_known||index>1||!frame.current_table_known||frame.current_table!=0x7f1a0+4096*index||!frame.packet_bases_known.test(index)||!frame.packet_cursors_known.test(index)){error="Actor writer requires SAME current owned arena/OT";return false;}
    auto& buffer=storage.state_.buffers[index];const auto cursor=frame.packet_cursors[index];
    if(frame.packet_bases[index]!=buffer.base||cursor<buffer.base||std::uint64_t(cursor-buffer.base)>buffer.bytes.size()||buffer.bytes.size()!=buffer.known.size()||!input.cursor_known||input.cursor!=cursor||input.capacity!=buffer.bytes.size()-(cursor-buffer.base)||input.table.words!=frame.tables[index].words||input.table.known!=frame.tables[index].known){error="Actor writer packet cursor/capacity/OT preimage differs";return false;}
    NativeActorModelPacketPlan next;if(!plan_native_actor_model_packets(profile,environmentProfile,source,next,error))return false;
    const auto packets=std::uint64_t(next.packets.emitted)+next.packets.shadow_packets;if(storage.state_.revision==UINT64_MAX||storage.state_.emitted_packets>UINT64_MAX-packets){error="Actor packet storage metadata exhausted";return false;}
    static_assert(std::is_nothrow_move_assignable_v<NativeActorModelPacketPlan>);out=std::move(next);
    const auto offset=cursor-buffer.base;for(const auto& w:out.packets.writes)for(unsigned j=0;j<w.width;++j){buffer.bytes[offset+w.offset+j]=std::uint8_t(w.value>>(8*j));buffer.known[offset+w.offset+j]=1;}
    frame.tables[index]=out.packets.table;frame.packet_cursors[index]=out.packets.cursor;storage.state_.emitted_packets+=packets;++storage.state_.revision;error.clear();return true;
}

}
