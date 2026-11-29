#pragma once
#include "native_audio_startup.h"
namespace hp1native {
// Source39014..3902C: preserve prepared flags, add seek bit, store RAW sector.
inline bool prepare_native_sound_resume(AudioSoundRequestCapture& request,std::uint32_t sector){
    std::uint32_t flags=0;
    for(unsigned b=0;b<4;++b){if(request.known[b]!=1)return false;flags|=std::uint32_t(request.bytes[b])<<(8*b);}
    flags|=0x10;
    for(unsigned b=0;b<4;++b){request.bytes[b]=std::uint8_t(flags>>(8*b));request.bytes[40+b]=std::uint8_t(sector>>(8*b));request.known[40+b]=1;}
    return true;
}
}
