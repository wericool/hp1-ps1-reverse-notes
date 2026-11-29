#pragma once
#include <cstdint>
#include <array>
#include <filesystem>
#include <string>
#include <vector>
#include "front_end_heap.h"
namespace hp1native {
class WordArenaProfile {
    bool ready_=false;
    friend struct WordArenaAccess;
    friend bool prepare_word_arena(const std::filesystem::path&,WordArenaProfile&,std::string&);
};
struct WordArenaSnapshot {
    bool known=false;
    std::uint64_t generation=0,last_sequence=0;
    std::uint32_t base=0,words=0,head=0,head_copy=0,diagnostic_bound=0;
    std::vector<std::uint8_t> bytes,byte_known;
};
class OwnedWordArena {
    WordArenaSnapshot state_;
    std::uint64_t identity_=0;
    // Coordinate (including authenticated NULL0), requested words, generation, allocation sequence.
    std::vector<std::array<std::uint64_t,4>> allocations_;
    // Immutable confirmed release history; absence from the live ledger alone
    // does not authorize classifying a receipt as retired.
    std::vector<std::array<std::uint64_t,4>> released_allocations_;
    friend struct WordArenaAccess;
    friend struct ActorPoolBootstrapAccess;
    friend struct StaticActorPrefixAccess;
    friend struct WordArenaQuantumAccess;
public:
    const WordArenaSnapshot& snapshot() const noexcept{return state_;}
};
struct WordArenaInitializeCall {
    bool observed=false,allocation_observed=false;
    std::uint32_t source_address=0,words=0,base=0;
    std::uint64_t generation=0,sequence=0;
};
struct WordArenaAllocateCall {
    bool observed=false;
    std::uint32_t source_address=0,words=0; //42858 or42A00
    std::uint64_t generation=0,sequence=0;
};
struct WordArenaHeapInitializeCall {
    bool observed=false;
    std::uint32_t source_address=0,words=0; //Actual429A0 invocation.
    std::uint64_t generation=0,heap_generation=0,sequence=0;
};
struct WordArenaAllocation {
    bool present=false;
    std::uint32_t raw_coordinate=0,requested_words=0;
    std::uint64_t generation=0,sequence=0;
    WordArenaAllocation()=default;
    WordArenaAllocation(bool p,std::uint32_t coordinate,std::uint32_t words,std::uint64_t g,std::uint64_t s)
        :present(p),raw_coordinate(coordinate),requested_words(words),generation(g),sequence(s){}
private:
    std::uint64_t arena_identity_=0;
    friend struct WordArenaAccess;
};
class WordArenaBuffer {
    std::uint64_t identity_=0;
    std::array<std::uint64_t,4> allocation_{};
    friend struct WordArenaAccess;
public:
    std::uint32_t raw_coordinate() const noexcept{return std::uint32_t(allocation_[0]);}
    std::uint32_t words() const noexcept{return std::uint32_t(allocation_[1]);}
};
struct WordArenaBufferCall {
    bool observed=false;
    std::uint32_t source_address=0; //40368 store,40418 copy
    std::uint64_t generation=0,sequence=0;
};
// Bind only a successful allocation in this arena's current ledger. Handles
// retain host ownership independently of the lossy ASL pointer encoding.
bool bind_word_arena_buffer(const WordArenaProfile&,const OwnedWordArena&,const WordArenaAllocation&,WordArenaBuffer&,std::string&);
// Validate ownership/ledger/header without reading payload (including zero-word buffers).
bool encode_word_arena_reference(const WordArenaProfile&,const OwnedWordArena&,const WordArenaAllocation&,
    const WordArenaBuffer&,std::uint32_t& diagnostic,std::string&);
bool read_word_arena_buffer(const WordArenaProfile&,const OwnedWordArena&,const WordArenaBuffer&,std::uint32_t word,std::uint32_t&,std::string&);
// r607 item 224: the source 0x1AF (lw at buffer + 4*index) reads past a live buffer's logical end; only known arena bytes are returned.
bool read_word_arena_past_buffer(const WordArenaProfile&,const OwnedWordArena&,const WordArenaBuffer&,std::uint32_t word,std::uint32_t&,std::string&);
bool store_word_arena_buffer(const WordArenaProfile&,const WordArenaBufferCall&,OwnedWordArena&,const WordArenaBuffer&,std::uint32_t word,std::uint32_t value,std::string&);
bool copy_word_arena_range(const WordArenaProfile&,const WordArenaBufferCall&,OwnedWordArena&,
    const WordArenaBuffer& source,std::uint32_t source_word,const WordArenaBuffer& destination,
    std::uint32_t destination_word,std::uint32_t words,std::string&);
bool copy_word_arena_buffer(const WordArenaProfile&,const WordArenaBufferCall&,OwnedWordArena&,const WordArenaBuffer& source,const WordArenaBuffer& destination,std::uint32_t words,std::string&);
bool prepare_word_arena(const std::filesystem::path&,WordArenaProfile&,std::string&);
//429A0 with caller-observed successful107D4 allocation. Unknown payload bytes
// remain unknown. Original coordinates are diagnostics, never host pointers.
bool initialize_word_arena(const WordArenaProfile&,const WordArenaInitializeCall&,OwnedWordArena&,std::string&);
// Full429A0 composition: derive its internal107D4 request/returned base from
// the current owned front-end heap. Commit descriptor and arena together.
// This does not establish the loader/bootstrap call or ownership of overlaps.
// Native backing refusal rolls back both owners (the original is unchecked).
bool initialize_word_arena_from_heap(const WordArenaProfile&,const FrontEndHeapProfile&,
    const WordArenaHeapInitializeCall&,OwnedFrontEndHeap&,OwnedWordArena&,
    std::uint32_t& returned_diagnostic_bound,std::string&);
// Full42858 first-fit effects, plus42A00 conditional zeroing when selected.
// Known NULL is a successful operation result; original header writes survive it.
// Caller must not use an absent allocation as an admitted script buffer.
bool allocate_word_arena(const WordArenaProfile&,const WordArenaAllocateCall&,OwnedWordArena&,WordArenaAllocation&,std::string&);
struct WordArenaReleaseCall {
    bool observed=false;
    std::uint32_t source_address=0; //4275C
    std::uint64_t generation=0,sequence=0;
};
// Original4275C coalescing plus native retirement of this allocation's lease.
// Other allocations retain their identity and generation; stale buffers refuse.
bool release_word_arena(const WordArenaProfile&,const WordArenaReleaseCall&,OwnedWordArena&,const WordArenaAllocation&,std::string&);
enum class WordArenaAllocationLifetime { Invalid, Live, Released };
WordArenaAllocationLifetime observe_word_arena_allocation_lifetime(const WordArenaProfile&,const OwnedWordArena&,const WordArenaAllocation&) noexcept;
// r607 item 102 (performance): the same lifetime for many allocations against one arena state; the allocation / release receipt
// lists are indexed once per call instead of a linear search per allocation. out[i] == observe_word_arena_allocation_lifetime(*in[i]).
void observe_word_arena_allocation_lifetimes(const WordArenaProfile&,const OwnedWordArena&,const std::vector<const WordArenaAllocation*>& in,
    std::vector<WordArenaAllocationLifetime>& out);
void invalidate_word_arena(OwnedWordArena&) noexcept;
}
