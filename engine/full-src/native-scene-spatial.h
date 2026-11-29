#pragma once
#include "native-distance12c.h"
#include "source_audio_spatial.h"
#include "actor-frame-callback-leaves.h"
#include "dpsx_load_prefix.h"
#include "native-sound-pan-volume.h"
#include "audio_engine_bootstrap.h"
namespace hp1native {
//4D054 with NULL optional angle output: CPU MULT/LO XZ squares, original5DA54*2.
inline bool native_scene_sound_distance(const NativeDistance12CProfile& profile,
    const SourceAudioListener& listener,std::uint32_t x,std::uint32_t z,std::uint32_t& out){
    if(!listener.known||!listener.owner||!listener.generation)return false;
    const auto shifted=[](std::uint32_t v){const auto bits=(v>>6)|((v&0x80000000u)?0xfc000000u:0u);std::int32_t result;std::memcpy(&result,&bits,4);return result;};
    const auto dx=shifted(x-std::uint32_t(listener.position[0])),dz=shifted(z-std::uint32_t(listener.position[2]));
    const auto squared=std::uint32_t(std::int64_t(dx)*dx)+std::uint32_t(std::int64_t(dz)*dz);
    std::int32_t root=0;if(!native_sqrt_q12_word(profile,squared,root))return false;out=std::uint32_t(root)<<1;return true;
}

struct NativeSpatialWrite {std::uint32_t pc=0,coordinate=0,value=0;};
struct NativeSpatialFirstPass {std::uint32_t count=0;std::vector<NativeSpatialWrite> writes;};
//4D278..4D350: ordered distance/mask stores, including later rows reset on visit.
inline bool native_scene_spatial_first_pass(const NativeDistance12CProfile& profile,const SourceAudioListener& listener,
    const DpsxLoadPrefixSnapshot& scene,std::uint32_t secondary,NativeSpatialFirstPass& out,std::string& error){
    if(!scene.known||secondary<scene.base||scene.bytes.size()!=scene.known_bytes.size()){error="Spatial current scene extent unavailable";return false;}
    const auto base=std::uint64_t(secondary)-scene.base;auto bytes=scene.bytes,known=scene.known_bytes;
    const auto read=[&](std::uint64_t at,std::uint32_t& word){if(at>bytes.size()||4>bytes.size()-at||!callback_bytes_known(bytes,known,std::size_t(at),4)){error="Spatial consumed row field unknown";return false;}word=callback_read(bytes,std::size_t(at),4);return true;};
    NativeSpatialFirstPass next;std::uint32_t count=0;if(!read(base,count))return false;std::int32_t signedCount=0;std::memcpy(&signedCount,&count,4);
    if(signedCount<=0){out=next;error.clear();return true;}
    if(base+4+40ull*count>bytes.size()){error="Spatial source row extent unavailable";return false;}next.count=count;
    const auto put=[&](std::uint64_t at,std::uint32_t word,std::uint32_t pc){for(unsigned b=0;b<4;++b){bytes[std::size_t(at)+b]=std::uint8_t(word>>(8*b));known[std::size_t(at)+b]=1;}next.writes.push_back({pc,scene.base+std::uint32_t(at),word});};
    for(std::uint32_t i=0;i<count;++i){const auto row=base+4+40ull*i;put(row+32,0,0x4d2a4);
        std::uint32_t x=0,z=0,distance=0,flags=0,range=0;
        if(!read(row,x)||!read(row+8,z)||!native_scene_sound_distance(profile,listener,x,z,distance)){if(error.empty())error="Spatial retained listener/root unavailable";return false;}
        if(!read(row+24,flags)){return false;}put(row+12,distance,0x4d2bc);
        if(flags&0x10000u){continue;}if(!read(row+20,range))return false;
        if(distance>=range){continue;}const auto bit=1u<<(i&31u);
        for(std::uint32_t j=0;j<count;++j){const auto other=base+4+40ull*j;std::uint32_t otherFlags=0,mask=0;
            if(!read(other+24,otherFlags)){return false;}if(otherFlags!=flags)continue;
            if(!read(other+32,mask)){return false;}put(other+32,mask|bit,0x4d318);
        }
    }
    out=std::move(next);error.clear();return true;
}

struct NativeSceneEnvironmentPlan {NativeSpatialFirstPass rows;std::uint32_t left=0,right=0;AudioEngineRegion request;std::uint32_t silent_emitters=0;};
inline bool native_scene_environment_plan(const NativeDistance12CProfile& profile,const SourceAudioListener& listener,
    const DpsxLoadPrefixSnapshot& scene,std::uint32_t secondary,std::uint32_t volume,NativeSceneEnvironmentPlan& out,std::string& error){
    NativeSceneEnvironmentPlan next;if(!native_scene_spatial_first_pass(profile,listener,scene,secondary,next.rows,error))return false;
    auto bytes=scene.bytes,known=scene.known_bytes;
    for(const auto& w:next.rows.writes){const auto at=w.coordinate-scene.base;for(unsigned b=0;b<4;++b){bytes[at+b]=std::uint8_t(w.value>>(8*b));known[at+b]=1;}}
    next.left=next.right=volume;next.request.coordinate=0x7c89c;next.request.bytes.resize(44);next.request.known.assign(44,0);
    const auto read=[&](std::size_t at,std::uint32_t& word){if(!callback_bytes_known(bytes,known,at,4)){error="Spatial environment consumed field unknown";return false;}word=callback_read(bytes,at,4);return true;};
    const auto request=[&](unsigned off,std::uint32_t word){for(unsigned b=0;b<4;++b){next.request.bytes[off+b]=std::uint8_t(word>>(8*b));next.request.known[off+b]=1;}};
    const auto signedBits=[](std::uint32_t bits){std::int32_t v;std::memcpy(&v,&bits,4);return v;};
    const auto absBits=[&](std::uint32_t bits){return signedBits(bits)<0?0u-bits:bits;};
    const auto accumulate=[&](std::uint32_t prior,std::uint32_t gain,std::uint32_t coefficient){const auto low=std::uint32_t(std::int64_t(signedBits(gain))*signedBits(coefficient));const auto value=std::uint32_t(signedBits(low)/127);return signedBits(absBits(prior))<signedBits(absBits(value))?value:prior;};
    for(std::uint32_t i=0;i<next.rows.count;++i){const auto row=std::size_t(secondary-scene.base)+4+40ull*i;
        std::uint32_t nearWord=0,farWord=0,distance=0,flags=0,coefficient=0;
        if(!read(row+16,nearWord)||!read(row+20,farWord)||!read(row+12,distance)||!read(row+24,flags))return false;

        // 4D384..4D3B8 run for EVERY row: request +0 = 2, +32 / +36 = near / far, 4D0EC pan -> +20 / +24.
        const auto pan=native_sound_pan_volume(0,0,nearWord,farWord,distance,0);
        request(0,2);request(32,nearWord);request(36,farWord);request(20,pan.left);request(24,pan.right);
        // r607 item 160 NATIVE POLICY (audio backend only): a row without 0x10000 is a positional emitter; 4D490..4D64C picks the
        // nearest row of its group (+24), then queries / allocates / starts / releases an SPU voice (4C14C / 4CE6C / 4BEEC) and copies
        // the voice handle (+36) to the group. Only the audio backend reads +36 and it never feeds the environment sum, so the native
        // keeps the original first pass (+12 / +32) and skips the voice service (the emitter stays silent). TODO: native emitter voices.
        if(!(flags&0x10000u)){
            // 4D494..4D4A8 (unconditional head of 4D490): request +14 (halfword) = -1, request +8 = row +36.
            std::uint32_t handle=0;if(!read(row+36,handle))return false;
            next.request.bytes[14]=0xff;next.request.bytes[15]=0xff;next.request.known[14]=next.request.known[15]=1;request(8,handle);
            ++next.silent_emitters;continue;}
        if(!read(row+28,coefficient))return false;
        next.left=accumulate(next.left,pan.left,coefficient);next.right=accumulate(next.right,pan.right,coefficient);
    }
    out=std::move(next);error.clear();return true;
}
}
