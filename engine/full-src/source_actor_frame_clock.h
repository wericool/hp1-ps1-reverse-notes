#pragma once
#include "source_audio_query.h"

namespace hp1native {
struct SourceActorFrameClock {
    bool initialized=false,visited=false;
    std::uint64_t owner=0,last_quantum=0;
    std::uint32_t value=0;
};
class SourceActorFrameClockProfile {
    bool ready_=false;
    friend bool prepare_source_actor_frame_clock(const std::filesystem::path&,SourceActorFrameClockProfile&,std::string&);
    friend bool initialize_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t,SourceActorFrameClock&,std::string&);
    friend bool advance_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t,SourceActorFrameClock&,std::string&);
    friend bool reset_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t,SourceActorFrameClock&,std::string&);
};
bool prepare_source_actor_frame_clock(const std::filesystem::path&,SourceActorFrameClockProfile&,std::string&);
// Original10110 clears7CCD0. Runtime35CF0..35D10 increments once before actors.
// Native actor-update visits, not renderer frames/audio samples/wall-clock time.
bool initialize_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t owner,
    SourceActorFrameClock&,std::string&);
// Main10110 clears the existing process counter. Native scheduler ownership and
// the last admitted visit survive a scene change; initialization is not replayed.
bool reset_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t owner,
    SourceActorFrameClock&,std::string&);
// Native scheduler policy admits sequential quantum0..N. Duplicate/skipped visits
// refuse; no increment is inferred from elapsed time or a resumed save file.
bool advance_source_actor_frame_clock(const SourceActorFrameClockProfile&,std::uint64_t quantum,
    SourceActorFrameClock&,std::string&);
}
