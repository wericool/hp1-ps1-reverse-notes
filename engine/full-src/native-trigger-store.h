#pragma once
#include <cstring>
#include "native-actor-camera-bind.h"
#include "recovered_gameplay.h"
namespace hp1native {
struct NativeTriggerRandomReceipt {bool observed=false;std::uint64_t process=0,draw=0;std::uint32_t value=0;};
inline bool plan_native_trigger_words(const NativeActorCameraBindProfile& source,const hp1_native::gameplay::ScriptView& script,
    const hp1_native::gameplay::TriggerRegistration& r,std::uint32_t scene,std::array<std::uint32_t,4>& out,std::string& error,const NativeTriggerRandomReceipt* random=nullptr){
    const auto fail=[&](const char* text){error=text;return false;};
    if(!source.ready()||!script.words||r.original_handler!=0x3b8b4||r.instruction_word>=script.count||script.count-r.instruction_word<3||
       (script.words[r.instruction_word]&65535u)!=0xc||script.words[r.instruction_word+2]!=r.slot)return fail("Trigger instruction/source tuple differs");
    const auto signedBits=[](std::uint32_t bits){std::int32_t v;std::memcpy(&v,&bits,4);return v;};
    const auto target=std::int64_t(r.instruction_word+2)+signedBits(script.words[r.instruction_word+1]);
    if(target<0||std::uint64_t(target)+3>script.count||r.target_word!=std::size_t(target))return fail("Trigger descriptor target differs");
    const auto type=script.words[r.target_word],raw=script.words[r.target_word+1];
    const auto continuation=std::int64_t(r.instruction_word+2)+signedBits(script.words[r.target_word+2]);
    if(type==0x10&&(!random||!random->observed||!random->process||!random->draw||random->value>32767))return fail("Trigger RNG producer requires actual current process draw receipt");
    const auto argument=type==0x40?(raw-1u)>>12:type==0x10?random->value%90u+2u:raw;const auto fourth=type==8?0u:raw;
    if(continuation<0||std::uint64_t(continuation)>=script.count||r.continuation_word!=std::size_t(continuation)||r.type!=type||std::uint32_t(r.argument)!=argument||r.fourth!=fourth)return fail("Trigger transformed fields/continuation differ");
    const auto coordinate=std::uint64_t(scene)+script.dpsx_byte_offset+4*std::uint64_t(r.continuation_word);
    if(!scene||coordinate>UINT32_MAX)return fail("Trigger current scene script coordinate overflow");
    out={{type,argument,std::uint32_t(coordinate),fourth}};error.clear();return true;
}
bool store_native_trigger_words(const WordArenaProfile&,const OwnedActorPoolBootstrap&,OwnedWordArena&,
    const WordArenaAllocation&,const WordArenaBuffer&,std::uint32_t,const std::array<std::uint32_t,4>&,std::string&);
}
