#pragma once
#include "actor_frame_prefix.h"
#include <cstring>
namespace hp1native {
//3D534/3D548 read the SAME source7CCD0 owned by35D08/10110 frame receipts.
inline bool read_native_actor_clock_word(const NativeActorFramePrefixSnapshot& frame,std::int32_t selector,std::int32_t& out){
    if(!frame.known||!frame.active||!frame.generation||!frame.sequence||!frame.process_id||(selector!=120&&selector!=121))return false;
    const std::uint32_t bits=selector==120?frame.clock_7ccd0:frame.clock_7ccd0<<12;
    std::memcpy(&out,&bits,4);return true;
}
}
