#pragma once
#include "front_end_heap.h"
namespace hp1native {
class AudioAddressArenaProfile {
    bool ready_=false;
    friend struct AudioAddressArenaAccess;
    friend bool prepare_audio_address_arena(const std::filesystem::path&,AudioAddressArenaProfile&,std::string&);
};
struct AudioAddressArenaSnapshot {
    bool known=false;
    std::uint32_t descriptor_coordinate=0,lower=0,upper=0,head=0,head_limit=0;
    std::uint64_t generation=0,last_sequence=0;
};
class OwnedAudioAddressArena {
    AudioAddressArenaSnapshot state_;
    friend struct AudioAddressArenaAccess;
    friend struct AudioServiceTailAccess;
public:const AudioAddressArenaSnapshot& snapshot()const noexcept{return state_;}
};
struct AudioAddressArenaInitializeCall {
    bool observed=false;
    std::uint32_t source_address=0,descriptor_coordinate=0,lower=0,upper=0;
    std::uint64_t generation=0,sequence=0;
};
struct AudioAddressArenaCall {
    bool observed=false;
    std::uint32_t source_address=0,descriptor_coordinate=0,argument=0;
    std::uint64_t generation=0,sequence=0;
};
struct AudioAddressArenaResult {
    bool return_value_known=false,wrote_head=false;
    std::uint32_t value=0,rounded_request=0;
};
bool prepare_audio_address_arena(const std::filesystem::path&,AudioAddressArenaProfile&,std::string&);
//Exact descriptor stores of46B6C. Arguments are source coordinates, not host
//memory. Observed caller admission remains external; this creates no SPU backing.
bool initialize_audio_address_arena(const AudioAddressArenaProfile&,const AudioAddressArenaInitializeCall&,
    OwnedAudioAddressArena&,AudioAddressArenaResult&,std::string&);
//46B88 rounds with wrapped(a1+63)&~63, compares unsigned wrapped head+request
//against head_limit, returns0 on exhaustion without changing head.46BBC moves
//head backward only for lower<=a1<=head_limit and a1<head. Its raw V0 is1 for
//either bound rejection or a successful rewind, and0 for a bounded non-rewind;
//it must not be interpreted as a generic success flag. Order/binding refusals are
//modern provenance policy and leave owner/output unchanged. No allocation
//ledger, actual7879C writer history, SPU capacity or whole engine readiness.
bool execute_audio_address_arena(const AudioAddressArenaProfile&,const AudioAddressArenaCall&,
    OwnedAudioAddressArena&,AudioAddressArenaResult&,std::string&);
}
