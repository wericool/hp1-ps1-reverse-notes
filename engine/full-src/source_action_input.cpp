#include "source_action_input.h"
#include <fstream>

namespace hp1native {
namespace {
bool fail(std::string& error,const char* message){error=message;return false;}
}
bool prepare_source_action_input(const std::filesystem::path& gam,SourceActionInputProfile& out,std::string& error) {
    std::ifstream source(gam,std::ios::binary);
    if(!source)return fail(error,"Action input original executable unavailable");
    std::uint64_t hash=14695981039346656037ull,count=0;
    char byte=0;
    while(source.get(byte)){hash=(hash^static_cast<unsigned char>(byte))*1099511628211ull;++count;}
    // Full Europe EnFrDe fingerprint binds primary13A64 and actual field table.
    if(!source.eof()||count!=432128||hash!=0x01AC5FBD8197D1C9ull)
        return fail(error,"Action input original executable fingerprint differs");
    SourceActionInputProfile value;value.ready_=true;out=value;error.clear();return true;
}
bool initialize_native_action_input(const SourceActionInputProfile& profile,std::uint64_t owner,
    std::uint64_t lifetime,SourceActionInputState& out,std::string& error) {
    if(!profile.ready_||!owner||!lifetime||out.initialized)
        return fail(error,"Native input reset requires qualified fresh owned session");
    SourceActionInputState value;value.initialized=true;value.owner=owner;value.lifetime=lifetime;
    out=value;error.clear();return true;
}
bool advance_source_action_input(const SourceActionInputProfile& profile,const SourceActionHeldSample& sample,
    SourceActionInputState& state,SourceActionInputSnapshot& out,std::string& error) {
    if(!profile.ready_||!state.initialized||!sample.held_observed||!sample.actual_actor_pass_admitted
       ||!sample.owner||!sample.lifetime||sample.owner!=state.owner||sample.lifetime!=state.lifetime
       ||(state.has_pass&&sample.quantum<=state.last_quantum))
        return fail(error,"Action edges require a current owned actual primary input pass");
    SourceActionInputSnapshot value;
    value.observed=true;value.owner=sample.owner;value.lifetime=sample.lifetime;value.quantum=sample.quantum;
    value.held=sample.held;value.previous_held=state.previous_held;
    value.pressed=~state.previous_held&sample.held; //13A7C
    value.released=~sample.held&state.previous_held; //13A88
    state.previous_held=sample.held;state.last_quantum=sample.quantum;state.has_pass=true;
    out=value;error.clear();return true;
}
}
