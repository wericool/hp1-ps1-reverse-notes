#pragma once
#include "native-audio-room-bank.h"
namespace hp1native {
struct NativeAudioRoomBankRuntimeReceipt {
    bool known=false,returned=false;
    std::uint64_t sequence=0,steps=0;
    std::uint32_t index=0,mask_before=0,mask_after=0,samples=0;
    unsigned opens=0,reads=0,sample_enqueues=0,copied_bytes=0,closes=0;
    NativeAudioRoomBankPlan source;
};
}
