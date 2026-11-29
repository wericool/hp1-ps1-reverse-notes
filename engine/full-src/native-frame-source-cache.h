#pragma once
#include "actor-frame-callback-leaves.h"
#include "actor_update_gate.h"
#include <algorithm>
#include <type_traits>
namespace hp1native {
struct NativeFrameSourceCounters {
    std::uint64_t attempts=0,qualified=0,hits=0,failures=0;
    std::uint32_t aliases=0;
    bool ready=false;
};
// Per-world frozen code qualification, never a global filename cache. Both
// factories admit the supported Europe code; callback qualification includes
// the entire original image fingerprint. A new locator must qualify before it
// can name that SAME loaded native code version. Later file deletion/mutation
// cannot hot-reload the already compiled code or its retained tables.
class NativeFrameSourceCache {
    ActorFrameCallbackProfile callbacks_;
    ActorUpdateGateProfile gate_;
    std::vector<std::filesystem::path> aliases_;
    NativeFrameSourceCounters counters_;
public:
    const NativeFrameSourceCounters& counters()const noexcept{return counters_;}
    bool acquire(const std::filesystem::path& path,ActorFrameCallbackProfile& callbacks,
        ActorUpdateGateProfile& gate,std::string& error){
        static_assert(std::is_nothrow_copy_assignable<ActorFrameCallbackProfile>::value&&
            std::is_nothrow_copy_assignable<ActorUpdateGateProfile>::value,"Profile publication must not throw");
        error.clear();
        if(counters_.ready&&std::find(aliases_.begin(),aliases_.end(),path)!=aliases_.end()){
            ++counters_.hits;callbacks=callbacks_;gate=gate_;return true;
        }
        ++counters_.attempts;
        try{
            ActorFrameCallbackProfile nextCallbacks;ActorUpdateGateProfile nextGate;
            if(!prepare_actor_frame_callbacks(path,nextCallbacks,error)||!prepare_actor_update_gate(path,nextGate,error)){
                ++counters_.failures;return false;
            }
            auto nextAliases=aliases_;
            // Bound locator metadata. Further valid aliases still qualify and
            // work; they simply do not receive a cache entry.
            if(nextAliases.size()<8)nextAliases.push_back(path);
            callbacks_=nextCallbacks;gate_=nextGate;aliases_.swap(nextAliases);
            counters_.ready=true;counters_.aliases=std::uint32_t(aliases_.size());++counters_.qualified;
            callbacks=callbacks_;gate=gate_;return true;
        }catch(...){++counters_.failures;return false;}
    }
};
}
