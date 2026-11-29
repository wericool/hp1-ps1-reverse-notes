#pragma once
#include "source_audio_query.h"
#include <array>

namespace hp1native {
// Stable native ownership replaces payload+C's source pointer. A known null
// value is valid, but still carries the queue owner and generation.
struct SourceAudioCommandOwner {
    std::uint64_t owner=0,value=0,generation=0;
};
struct SourceAudioCommand {
    std::array<std::uint32_t,3> words{}; // opaque source payload+0/+4/+8
    SourceAudioCommandOwner target;
};
struct SourceAudioQueueNodeSnapshot {
    int next=-1,previous=-1; // -1 is the appropriate free/busy head slot
    bool busy=false,delay_known=false,command_known=false;
    std::uint32_t relative_delay=0;
    SourceAudioCommand command;
};
struct SourceAudioQueueSnapshot {
    bool initialized=false;
    std::uint64_t owner=0,generation=0,mutation=0;
    int free_head=-1,busy_head=-1;
    std::uint32_t count=0,highwater=0;
    std::array<SourceAudioQueueNodeSnapshot,64> nodes{};
};
class SourceAudioQueueProfile {
    bool ready_=false;
    friend bool prepare_source_audio_queue(const std::filesystem::path&,SourceAudioQueueProfile&,std::string&);
    friend class SourceAudioQueue;
};
struct SourceAudioQueueEnqueueResult { bool queued=false; int node=-1; };
struct SourceAudioQueuePopResult {
    bool found=false;
    std::uint32_t relative_delay=0;
    SourceAudioCommand command; // preserved when the original queue is empty
};
class SourceAudioQueue {
    SourceAudioQueueSnapshot state_;
    bool valid(const SourceAudioQueueProfile&,std::string&) const;
    void unlink(int node,bool busy);
    void prepend_free(int node);
public:
    // Literal477DC manager2 shape:64 nodes, free63..0, busyempty/highwater0.
    // This is NOT the later manager constructor return (whose highwater is1).
    // Constructor-only: refuses reinitialization of an existing owned queue.
    bool initialize(const SourceAudioQueueProfile&,std::uint64_t owner,
        std::uint64_t generation,std::string&);
    SourceAudioQueueSnapshot snapshot() const { return state_; }
    // Literal478E4. Exhaustion is qualified silent drop, preserving state.
    // Signed comparisons and 32-bit wrap are retained, including negative delay.
    bool enqueue(const SourceAudioQueueProfile&,const SourceAudioCommand&,
        std::uint32_t delay,SourceAudioQueueEnqueueResult&,std::string&);
    // Literal47860 removes the head and returns its relative delay; it does
    // not independently wait, use a gameplay timer, or consume other commands.
    bool pop(const SourceAudioQueueProfile&,SourceAudioQueuePopResult&,std::string&);
    // Literal479C4 transfers cancelled delay to the next node, wrapping words.
    // Null target refuses rather than reproducing the original infinite loop.
    bool cancel_target(const SourceAudioQueueProfile&,SourceAudioCommandOwner,
        std::uint32_t& cancelled,std::string&);
};
bool prepare_source_audio_queue(const std::filesystem::path&,SourceAudioQueueProfile&,std::string&);
}
