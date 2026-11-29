#pragma once
#include "native-front-end-sound.h"
#include <map>
#include <tuple>
#include <vector>

namespace hp1native {

// A processed request remains recorded for as long as the owner publishes it.
// A request removed from the snapshot cannot become live again: a new request
// receives a new sequence, even when the slot, manager and sample are reused.
class NativeEffectRequestHistory {
    using Key = std::tuple<std::uint64_t,std::uint32_t,std::uint32_t,std::int32_t>;
    std::map<Key,bool> processed_;

    static Key key(const NativeFrontEndSoundRequest& request) noexcept {
        return {request.quantum_sequence,request.slot,request.manager,request.raw_id};
    }

public:
    void retain_published(const std::vector<NativeFrontEndSoundRequest>& requests) {
        for (const auto& request : requests) {
            const auto entry = processed_.find(key(request));
            if (entry != processed_.end()) entry->second = true;
        }
        for (auto entry = processed_.begin(); entry != processed_.end();) {
            if (!entry->second) {
                entry = processed_.erase(entry);
            } else {
                entry->second = false;
                ++entry;
            }
        }
    }

    bool contains(const NativeFrontEndSoundRequest& request) const {
        return processed_.find(key(request)) != processed_.end();
    }

    void record(const NativeFrontEndSoundRequest& request) {
        processed_.try_emplace(key(request),false);
    }

    void clear() noexcept { processed_.clear(); }
    std::size_t size() const noexcept { return processed_.size(); }
};

}
