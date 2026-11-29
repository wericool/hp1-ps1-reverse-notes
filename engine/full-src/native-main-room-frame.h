#pragma once
#include <cstdint>
namespace hp1native {
// Historical10730 result for the pending/current CPU ordinal. Audio owners
// retain the running bank, file, queues and sample memory.
struct NativeMainRoomFrameReceipt {
    bool known=false;
    std::uint64_t process_id=0,ordinal=0,view_sequence=0,source_sequence=0,audio_steps=0;
    std::uint64_t frames=0,opens=0,reads=0,sample_enqueues=0,closes=0;
    std::uint32_t scene_owner=0,index=0,mask_before=0,mask_after=0,samples=0;
};
}
