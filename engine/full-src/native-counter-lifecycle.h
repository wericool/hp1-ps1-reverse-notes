#pragma once
#include "native-actor-c5-point.h"
#include "native-particle-point.h"
#include <fstream>
namespace hp1native {
inline bool initialize_native_counter_region(const std::filesystem::path& gam,std::uint64_t process,
    ParticleCounterRegion& output,std::string& error){
    if(!process){error="Counter CRT requires a process identity";return false;}
    std::ifstream file(gam,std::ios::binary);std::array<std::uint32_t,9> words{};
    file.seekg(0x5b2d0-0xf800);file.read(reinterpret_cast<char*>(words.data()),sizeof(words));
    constexpr std::array<std::uint32_t,9> expected={0x3c020008,0x24428ad4,0x3c030009,0x24638744,
        0xac400000,0x24420004,0x0043082b,0x1420fffc,0};
    if(!file||words!=expected){error="Counter CRT zero-range source differs";return false;}
    static_assert(0x82f24>=0x78ad4&&0x82f24+4*588<=0x88744,"Counter region belongs to the qualified CRT zero loop");
    ParticleCounterRegion next;next.process=process;
    for(auto& record:next.records){record.bytes.fill(0);record.known.set();}
    output=next;error.clear();return true;
}
inline bool read_native_counter_word(const ParticleCounterRecord& record,unsigned at,std::uint32_t& value){
    if(at>record.bytes.size()-4)return false;
    value=0;
    for(unsigned i=0;i<4;++i){if(!record.known.test(at+i))return false;value|=std::uint32_t(record.bytes[at+i])<<(8*i);}return true;
}
inline void store_native_counter_word(ParticleCounterRecord& record,unsigned at,std::uint32_t value){
    for(unsigned i=0;i<4;++i){record.bytes[at+i]=std::uint8_t(value>>(8*i));record.known.set(at+i);}
}
// Original520B8, including the full 16-byte endpoint and four-byte colour.
inline bool append_native_counter_point(ParticleCounterRecord& record,const std::array<std::uint32_t,4>& point,
    std::uint32_t colour,std::string& error){
    std::uint32_t count=0;if(!read_native_counter_word(record,0x230,count)||count>20){error="Counter append count unavailable/outside20";return false;}
    if(count<20){for(unsigned i=0;i<4;++i)store_native_counter_word(record,count*16+4*i,point[i]);
        store_native_counter_word(record,0x1e0+4*count,colour);store_native_counter_word(record,0x230,count+1);return true;}
    for(unsigned i=0;i<19;++i){
        for(unsigned b=0;b<16;++b){record.bytes[16*i+b]=record.bytes[16*(i+1)+b];record.known[16*i+b]=record.known[16*(i+1)+b];}
        for(unsigned b=0;b<4;++b){record.bytes[0x1e0+4*i+b]=record.bytes[0x1e0+4*(i+1)+b];record.known[0x1e0+4*i+b]=record.known[0x1e0+4*(i+1)+b];}
    }
    for(unsigned i=0;i<4;++i)store_native_counter_word(record,0x130+4*i,point[i]);
    store_native_counter_word(record,0x22c,colour);return true;
}
struct QuantumCounterLifecycle {
    OwnedParticleBoot* particles=nullptr;QuantumActorPointC5* model=nullptr;
    std::uint64_t process=0,sequence=0;std::string refusal;
    bool ready()const{return particles&&model&&process&&particles->snapshot().counter_process==process;}
    static bool allocate(void* user,const hp1_native::gameplay::ActorState&,std::uint32_t first,std::uint32_t second,std::int32_t& token){
        if(!user)return false;
        auto& self=*static_cast<QuantumCounterLifecycle*>(user);
        if(!self.ready()||!self.model->slot){self.refusal="Counter allocation process/actor unavailable";return false;}
        auto next=self.particles->snapshot();
        for(unsigned i=0;i<4;++i){std::uint32_t active=0;if(!read_native_counter_word(next.counters[i],0x234,active))return false;
            if(active)continue;
            auto& record=next.counters[i];
            store_native_counter_word(record,0x234,self.model->slot);store_native_counter_word(record,0x230,0);store_native_counter_word(record,0x238,64);
            store_native_counter_word(record,0x23c,first>>12);store_native_counter_word(record,0x240,second>>12);
            next.last_sequence=self.sequence;NativeParticlePointAccess::pool(*self.particles)=std::move(next);token=std::int32_t(i+1);return true;}
        token=0;return true;
    }
    static bool stop(void* user,std::int32_t token){
        if(!user)return false;
        auto& self=*static_cast<QuantumCounterLifecycle*>(user);
        if(!self.ready()||token<1||token>4)return false;
        auto next=self.particles->snapshot();store_native_counter_word(next.counters[unsigned(token-1)],0x234,0);
        next.last_sequence=self.sequence;NativeParticlePointAccess::pool(*self.particles)=std::move(next);return true;
    }
    static bool append(void* user,const hp1_native::gameplay::ActorState& pending,std::int32_t token,std::uint32_t firstColour,std::uint32_t secondColour){
        if(!user)return false;
        auto& self=*static_cast<QuantumCounterLifecycle*>(user);
        if(!self.ready()||token<1||token>4)return false;
        auto next=self.particles->snapshot();auto& record=next.counters[unsigned(token-1)];
        std::uint32_t first=0,second=0;if(!read_native_counter_word(record,0x23c,first)||!read_native_counter_word(record,0x240,second))return false;
        auto& model=*self.model;
        if(!model.world||!model.pools||!model.profile||!model.tables||!model.scene||!model.level||!model.contexts||model.world->pools!=model.pools)return false;
        const auto& pools=model.pools->snapshot();const ActorPoolRegion* source=nullptr;bool special=false;
        for(const auto* region:{&pools.normal,&pools.special})if(region->stride&&model.slot>=region->base&&(model.slot-region->base)%region->stride==0&&std::uint64_t(model.slot-region->base)+region->stride<=region->bytes.size()){source=region;special=region==&pools.special;break;}
        NativeActorReferenceLease lease;
        if(!source||!lease_native_actor_reference(*model.world,model.slot,lease)||lease.owner!=model.runtime)return false;
        const auto at=std::size_t(model.slot-source->base);
        const bool absent=callback_bytes_known(source->bytes,source->byte_known,at+0x144,4)&&callback_read(source->bytes,at+0x144,4)==0;
        OwnedActorAnimationContext observed;const OwnedActorAnimationContext* context=nullptr;
        if(!absent){if(!snapshot_native_actor_animation_context(*model.world,*model.contexts,model.runtime,model.slot,observed,self.refusal))return false;context=&observed;}
        NativeC5PointPlan plans[2];
        const std::uint32_t groups[2]={first,second};
        for(unsigned i=0;i<2;++i)if(!plan_native_actor_c5_point(*model.profile,*model.tables,*model.scene,*model.level,source->bytes,source->byte_known,at,pending,context,absent,groups[i]<<12,plans[i],self.refusal))return false;
        // 5DBA4 writes XYZ only; the fourth stack word at+3C was not written.
        // Keep that source padding unknown in each appended16-byte record.
        const std::uint32_t colours[2]={firstColour,secondColour};
        for(unsigned i=0;i<2;++i){std::array<std::uint32_t,4> point={plans[i].point[0],plans[i].point[1],plans[i].point[2],0};
            if(!append_native_counter_point(record,point,colours[i],self.refusal))return false;
            std::uint32_t count=0;if(!read_native_counter_word(record,0x230,count))return false;
            const unsigned index=count<20?count-1:19;for(unsigned b=0;b<4;++b)record.known.reset(16*index+12+b);
        }
        auto& destination=special?NativeActorFramePrefixAccess::pools(*model.pools).special:NativeActorFramePrefixAccess::pools(*model.pools).normal;
        const auto put=[&](unsigned field,unsigned width,std::uint32_t value){for(unsigned b=0;b<width;++b){destination.bytes[at+field+b]=std::uint8_t(value>>(8*b));destination.byte_known[at+field+b]=1;}};
        const auto& plan=plans[1];for(unsigned i=0;i<9;++i)put(0x64+2*i,2,std::uint16_t(plan.matrix.rotation[i]));
        if(plan.padding_written)put(0x76,2,plan.padding);
        for(unsigned i=0;i<3;++i)put(0x78+4*i,4,std::uint32_t(plan.matrix.translation[i]));
        next.last_sequence=self.sequence;NativeParticlePointAccess::pool(*self.particles)=std::move(next);return true;
    }
};
}
