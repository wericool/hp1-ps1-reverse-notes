#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "recovered_gameplay.h"
namespace hp1native {
// ASL opcode 0x1A3 (source 0x4F410 -> 0x4E430(actor, template+16)): spawn a particle effect from a
// ParticleTemplateReference. NATIVE POLICY (documented difference, visual only): the original particle
// pool/active list bytes are NOT written; the request is recorded here, owned by the same quantum
// transaction, so a native renderer can later consume it. The empty-particle frame model stays valid.
struct NativeParticleEmitRequest {
    std::uint64_t quantum_sequence=0;
    std::uint32_t runtime=0,slot=0;
    std::int32_t template_token=0;std::uint32_t template_origin=0;
    bool from_builder=false;               // ASL 0x1A7: emitted from the live builder block (0x788C0), not from a template reference
    std::array<std::uint8_t,68> builder{}; // builder snapshot after 0x4D970 normalization (from_builder only)
    bool at_point=false;std::array<std::int32_t,3> point{}; // r607: ASL 0x1A8 explicit emission point
};
struct QuantumParticleEmit {
    std::vector<NativeParticleEmitRequest>* staged=nullptr;
    std::uint64_t sequence=0;std::uint32_t runtime=0,slot=0;
    static constexpr std::size_t capacity=4096;
    static bool emit(void* p,const hp1_native::gameplay::ActorState&,std::int32_t token,std::uint32_t origin){
        if(!p){return false;}
        auto& self=*static_cast<QuantumParticleEmit*>(p);
        if(!self.staged||self.staged->size()>=capacity){return false;}
        self.staged->push_back({self.sequence,self.runtime,self.slot,token,origin});return true;
    }
    static bool emit_builder(void* p,const std::array<std::uint8_t,68>& builder){
        if(!p){return false;}
        auto& self=*static_cast<QuantumParticleEmit*>(p);
        if(!self.staged||self.staged->size()>=capacity){return false;}
        NativeParticleEmitRequest request;request.quantum_sequence=self.sequence;request.runtime=self.runtime;request.slot=self.slot;
        request.template_origin=0x1A7;request.from_builder=true;request.builder=builder;
        self.staged->push_back(request);return true;
    }
    static bool emit_builder_at(void* p,const std::array<std::uint8_t,68>& builder,const std::array<std::int32_t,3>& point){
        if(!emit_builder(p,builder))return false;
        auto& request=static_cast<QuantumParticleEmit*>(p)->staged->back();request.template_origin=0x1A8;request.at_point=true;request.point=point;return true;
    }
};
}
