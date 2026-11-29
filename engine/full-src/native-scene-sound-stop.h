#pragma once
#include <vector>
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
namespace hp1native {
struct NativeSceneSoundStopReceipt {
    std::uint32_t member=0;
    AudioManagerQueueReceipt command;
};
// Source4C044 with a current enabled native audio owner. Narrow channel to signed16
// as the source request+0E load does. Only command code and member are written to
// the SAME shared scratch; all other payload bytes and their knowledge survive.
// Caller stages/publishes the returned manager through its existing transaction.
bool enqueue_native_scene_sound_stop(const AudioResourceManagerProfile&,std::uint64_t,
    std::uint32_t group,std::int32_t channel,OwnedAudioResourceManager&,
    NativeSceneSoundStopReceipt&,std::string&);
struct AudioStreamPhysicalDetach {
    std::uint32_t logical=0,physical=0,source_state=0;
    bool keyoff_queued=false,pending_keyon=false;
};
struct AudioKind1StreamCompletionReceipt {
    bool known=false,closed_command=false;
    std::uint32_t member=0,service=0,command=0,removed_commands=0,flags_before=0;
    std::vector<std::uint32_t> detached_physical;
    // Original pre-cleanup ownership, including channels reserved before KEYON.
    // These receipts never imply a host voice existed or reached native EOS.
    std::vector<AudioStreamPhysicalDetach> detach_receipts;
};
// r607 item 79: terminal cleanup of one scene-manager (kind1, 78880) stream member after its NATIVE voice ended naturally.
// Source 49778 (payload+0C = member): NULL member+18 -> no effect. Otherwise 48450: 479C4 deletes the member's pending
// manager+20 commands (relative delay moved into the following node, node back to the free list, count - 1); the hardware
// part (state 2 keyoff 480D0 / 47FE8 channel unlink) is the native voice's release (NATIVE POLICY: the native voice stands in
// for state3A 2, which this model never sets, so 3A must still read 0); flags & 0x80 -> engine+90 &= ~4; 3A = 0;
// flags1C &= 0x9FFFFE05 (clears active 8). Then 4724C(service+0) (engine+9C == 1 and nonnull: row+4 = row+20 = 0), service+0 =
// service+8 = 0, member+18 = 0. Descriptor +44, group +0C and busy membership survive (121 then answers -1).
bool complete_audio_kind1_stream(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioKind1StreamCompletionReceipt&,std::string&);
class AudioManagerDispatchProfile;
// Exact original49778/48450 including state2 keyoff and47FE8 active->inactive.
// Detached source channels are NOT proof of completed native release tails.
bool complete_audio_kind1_stream_source(const AudioManagerDispatchProfile&,const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    AudioEngineRegion& current_physical_pool,OwnedAudioResourceManager&,OwnedAudioStreamingServices&,AudioKind1StreamCompletionReceipt&,std::string&);
struct AudioSampleMemberStopReceipt {
    bool known=false,applied=false,deferred=false,inactive=false,held=false;
    std::uint32_t member=0,flags_before=0,removed_commands=0;
};
// r607 item 123: the stop command (opcode 4, handler 0x487AC) of a SAMPLE member on manager 0 (0x78878) or 2 (0x78880): the
// start handler 0x48538 queues it after max(1000 * descriptor frames / member+24, manager+58) ticks, 0x98 queues it at once.
// 487AC: group(+0C)+10 and its +10 nonzero -> re-queued (deferred); member flags & 0x10 -> no effect (held); else 3A = 3 and
// 48450: 479C4 drops the member's pending manager+20 commands, (3A 3: no 480D0 keyoff) 47FE8 channel unlink = the native voice
// release (NATIVE POLICY, as item 79), flags & 0x80 -> engine+90 &= ~4, 3A = 0, flags1C &= 0x9FFFFE05 (clears active 8).
// A member without active 8 is already stopped (inactive, no effect). A stream member (+18 service) refuses (item 79 path).
bool stop_audio_sample_member(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager&,AudioSampleMemberStopReceipt&,std::string&);
// r607 item 217: the manager callback 0x496F8 (engine tick 0x4A3EC: while manager+54 < engine+A8, call +0C) pops the queue head
// (0x47860: 47774 unlink, 4774C free to the q+0 list, q+10 count - 1; no delay folding: the popped delay is consumed by the clock)
// and runs its handler (table 0x6B910). The native model never ran it, so op-9 volume nodes filled the 512 / 64 queues (T1L2M007:
// full ~300 frames after entry), later commands were dropped, no start-stop was scheduled, B8 stayed set and retained hoops filled
// the actor pool. Drained here with an elapsed-tick budget: op 8 (0x48820) member+24 = payload; op 9 (0x488C4) member+3B = payload
// byte (their voice updates need 3A != 0, which the native model never sets); ops 1 / 2 / 4 are only unlinked (their effects are
// the item 123 schedule). Any other opcode stops the drain (blocked) and stays queued.
struct AudioQueueDrainReceipt {
    bool known=false,blocked=false;std::uint32_t popped=0,blocked_opcode=0;std::vector<std::uint32_t> nodes;
};
bool drain_audio_manager_queue(const AudioResourceManagerProfile&,std::uint64_t sequence,OwnedAudioResourceManager&,std::int64_t& budget,
    AudioQueueDrainReceipt&,std::string&);
// r607 item 123: the release command (opcode 1, handler 0x48348) of a SAMPLE member: 3A != 0 -> 480D0 keyoff per voice and 3A = 3
// (refused here: the native model keeps 3A 0), then flags1C = (flags1C & ~0x10) | 0x20 (0x483D0). The kind0 follow-up stop
// (member+40 == 0 -> opcode 4 after manager+58) is scheduled by the caller; out_h40 returns member+40.
bool release_audio_sample_member(const AudioResourceManagerProfile&,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager&,std::uint32_t& out_h40,std::string&);
}
