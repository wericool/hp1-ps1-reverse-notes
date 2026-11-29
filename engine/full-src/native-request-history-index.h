#pragma once
#include "recovered_gameplay.h"
#include <map>
#include <vector>
#include <cstddef>
#include <cstdint>

namespace hp1native {
inline bool native_history_needs_request_validation(const hp1_native::gameplay::Result& result)noexcept{
    return result.trigger_count!=result.trigger_applied_count||result.event_count||result.actor_spawned||
        result.list_move_count||(result.dialogue_owner_assigned&&!result.dialogue_owner_applied);
}
// Derived lookup over an owner-private APPEND-ONLY immutable history. It never
// changes/drops evidence or caches birth validity: every actor_spawned entry
// remains a candidate and is checked against the CURRENT birth ledger.
// Explicit history assignment/replacement MUST reset this cache, even if the
// new history happens to have the same size and final sequence.
class NativeRequestHistoryIndex {
    std::size_t observed_=0;
    std::uint64_t boundary_sequence_=0,inspected_=0;
    std::uint32_t boundary_record_=0;
    std::map<std::uint32_t,std::vector<std::size_t>> by_actor_;
public:
    void reset()noexcept{observed_=0;boundary_sequence_=0;boundary_record_=0;by_actor_.clear();}
    template<class Entry> void synchronize(const std::vector<Entry>& history){
        if(observed_>history.size()||(observed_&&
            (history[observed_-1].sequence!=boundary_sequence_||history[observed_-1].record_index!=boundary_record_)))reset();
        while(observed_<history.size()){
            const auto& item=history[observed_];
            if(native_history_needs_request_validation(item.result))by_actor_[item.record_index].push_back(observed_);
            // Advance only after successful allocation. A failed insertion can
            // leave an empty bucket, but cannot skip or duplicate an entry.
            ++observed_;++inspected_;boundary_sequence_=item.sequence;boundary_record_=item.record_index;
        }
    }
    const std::vector<std::size_t>* candidates(std::uint32_t record)const noexcept{
        const auto found=by_actor_.find(record);return found==by_actor_.end()?nullptr:&found->second;
    }
    std::size_t observed()const noexcept{return observed_;}
    std::uint64_t inspected()const noexcept{return inspected_;}
};
}
