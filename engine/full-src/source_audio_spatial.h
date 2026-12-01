#pragma once
#include "source_audio_query.h"
#include <array>

namespace hp1native {
struct SourceAudioListener {
    bool known=false;
    // Source camera RAM outlives actor visits. quantum identifies its last
    // full camera write, not a required write on every actor iteration.
    bool process_cache=false,yaw_known=false;
    std::uint64_t owner=0,generation=0,quantum=0;
    int camera_actor_id=-1;
    std::array<std::int16_t,2> angles{};
    std::array<std::int32_t,3> position{};
};
inline bool source_audio_listener_owned_at(const SourceAudioListener& value,
    std::uint64_t owner,std::uint64_t lifetime,std::uint64_t quantum)noexcept{
    return value.known&&owner&&lifetime&&value.owner==owner&&value.generation==lifetime&&
        (value.process_cache?value.quantum<=quantum:value.quantum==quantum);
}
struct SourceAudioRequestScalars {
    std::uint32_t distance=0,volume=0;
    std::int32_t pitch=0;
    bool outside_range=false;
};
class SourceAudioSpatialProfile {
    bool ready_=false;
    std::array<std::int16_t,4096> sine_{};
    std::array<std::int16_t,192> sqrt_{};
    friend bool prepare_source_audio_spatial(const std::filesystem::path&,SourceAudioSpatialProfile&,std::string&);
    friend bool update_source_audio_listener(const SourceAudioSpatialProfile&,const ActorInstance*,
        std::uint64_t,std::uint64_t,std::uint64_t,SourceAudioListener&,std::string&);
    friend bool source_audio_distance(const SourceAudioSpatialProfile&,const SourceAudioListener&,
        const std::array<std::int32_t,3>&,std::uint32_t&,std::string&);
};
bool prepare_source_audio_spatial(const std::filesystem::path&,SourceAudioSpatialProfile&,std::string&);
// Literal240D4 from the caller's actual bound current camera. A null camera
// preserves the prior listener, including unknown initial state; no invented0.
bool update_source_audio_listener(const SourceAudioSpatialProfile&,const ActorInstance* camera,
    std::uint64_t owner,std::uint64_t generation,std::uint64_t quantum,
    SourceAudioListener&,std::string&);
// Literal4CF7C/SQR/5DA54 bounded scalar port. Refuses shifted components outside
// signed16 and sums above INT32_MAX; wide GTE IR wrapping is not yet qualified.
// Uses the original approximate sqrt table, not host floating-point sqrt.
bool source_audio_distance(const SourceAudioSpatialProfile&,const SourceAudioListener&,
    const std::array<std::int32_t,3>& actor_position,std::uint32_t&,std::string&);
// Actual99's fixed volume127/pitch0 path through3879C. Actor metadata must
// come from the current qualified normal instance, not UI/output defaults.
bool source_audio_raw32_request_scalars(const SourceAudioSpatialProfile&,
    const ActorInstance&,const SourceAudioListener&,std::uint64_t owner,
    std::uint64_t generation,std::uint64_t quantum,SourceAudioRequestScalars&,std::string&);
}
