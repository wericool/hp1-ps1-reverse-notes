#pragma once
#include "native-actor-camera-bind.h"
#include "harry_idle_context.h"
namespace hp1native {
// Projection of actual52F70/52F44 freshboot into EXISTING text-state type.
// Other text structures/fields are not declared initialized by this leaf.
inline bool initialize_native_world_text_byte(const NativeActorCameraBindProfile& source,bool admitted,
    std::uint32_t address,std::uint64_t process_generation,HarryWorldTextState& state,std::string& error){
    if(!source.ready()||!admitted||address!=0x52f70||!process_generation||state.initialized||state.known){error="Worldtext byte freshboot source/lifetime unavailable or already initialized";return false;}
    state={true,true,0};error.clear();return true;
}
struct NativeWorldTextBridge {
    const NativeActorCameraBindProfile* source=nullptr;
    const HarryWorldTextState* state=nullptr; // Borrowed live process state, never a private copy.
    std::uint64_t process_generation=0;
    static bool read(void* p,std::int8_t& out){
        if(!p)return false;
        const auto& self=*static_cast<NativeWorldTextBridge*>(p);
        if(!self.source||!self.source->ready()||!self.state||!self.process_generation||!self.state->initialized||!self.state->known)return false;
        out=self.state->active;return true;
    }
};
}
