#pragma once
#include "levelsetup_prefix.h"
#include "audio_engine_bootstrap.h"
#include "crt_save_data.h"
#include <fstream>

namespace hp1native {
class NativeSceneTransitionProfile {
    bool ready_=false;
    std::array<std::uint32_t,5> initial_data_{};
public:
    bool ready()const noexcept{return ready_;}
    const std::array<std::uint32_t,5>& initial_data()const noexcept{return initial_data_;}
    friend bool prepare_native_scene_transition(const std::filesystem::path&,NativeSceneTransitionProfile&,std::string&);
};
inline bool prepare_native_scene_transition(const std::filesystem::path& gam,NativeSceneTransitionProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);
    if(!file){error="Scene transition source unavailable";return false;}
    const std::array<std::array<std::uint64_t,3>,10> spans{{
        {{0x339f8,0x33ae0,4908919977735654312ull}},
        {{0x376bc,0x377c8,15293154660221012808ull}},
        {{0x377c8,0x377f4,16395470081493515024ull}},
        {{0x2a2c8,0x2a34c,5439525593132285234ull}},
        {{0x2a518,0x2a538,5741783133899086026ull}},
        {{0x4c744,0x4c770,675799077503500235ull}},
        {{0x4c2cc,0x4c2fc,7672999496580201523ull}},
        {{0x5fbb8,0x5fbc4,4316365902413133786ull}},
        {{0x28734,0x28740,7303767697795949522ull}},
        {{0x3d358,0x3d380,670571916146279130ull}}}};
    for(const auto& span:spans){
        file.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(auto at=span[0];at<span[1];++at){char b;if(!file.get(b)){error="Scene transition source truncated";return false;}hash=(hash^std::uint8_t(b))*1099511628211ull;}
        if(hash!=span[2]){error="Scene transition source differs";return false;}
    }
    file.seekg(0x762e0-0xf800);std::uint32_t entry=0;
    for(unsigned b=0;b<4;++b){char v;if(!file.get(v)){error="Transition dispatch table truncated";return false;}entry|=std::uint32_t(std::uint8_t(v))<<(8*b);}
    if(entry!=0x2a328){error="Transition dispatch table differs";return false;}
    NativeSceneTransitionProfile next;
    const std::array<std::uint32_t,5> data{{0x789cc,0x781d0,0x781d4,0x781d8,0x781dc}};
    for(unsigned i=0;i<data.size();++i){
        file.seekg(data[i]-0xf800);std::uint32_t value=0;
        for(unsigned b=0;b<4;++b){char v;if(!file.get(v)){error="Transition initial data truncated";return false;}value|=std::uint32_t(std::uint8_t(v))<<(8*b);}
        if(value){error="Transition initial retail data differs";return false;}
        next.initial_data_[i]=value;
    }
    next.ready_=true;out=next;error.clear();return true;
}
// Owned caller preimages, NOT defaults for the canonical world. The caller must
// bind these to SAME summary/progression/globals and publish atomically with the
// actor. This leaf does not initialize absent globals from fabricated zeroes.
struct NativeSceneTransitionGlobals {
    std::uint64_t generation=0,last_sequence=0;
    std::array<std::uint8_t,6> summary{},summary_known{}; // 7A4A4..7A4A9
    std::uint32_t word_7ba38=0,word_7d2e0=0,mode_78adc=0;
    bool known_7ba38=false,known_7d2e0=false,known_78adc=false;
    // Additional 33AE0 summary table stores for this process.
    std::array<std::uint32_t,2> summary_flags{}; // 7C798, 7B608
    std::array<std::array<std::uint32_t,6>,3> summary_tables{}; // 7D328, 7C6C4, 7C7B0
    bool summary_tables_known=false;
    std::uint32_t callback_789cc=0;
    bool callback_known=false;
    bool known_789d0=false;std::uint32_t word_789d0=0; //2A55C completion store, not callback789CC
    bool known_79448=false;std::uint32_t word_79448=0; //actual264B0 retained title image policy
    bool known_7944c=false;std::uint32_t word_7944c=0; //confirmed2B698 Quit store
    // SAME canonical process fields at GP775F8+BD8/BDC/BE0/BE4.
    std::array<std::uint32_t,4> fade{};
    std::array<std::uint8_t,4> fade_known{};
    std::uint32_t word_1e64=0;bool known_1e64=false; // GP+0x1E64, written by 2A2C8 cases 13/15/11 (consumer not recovered yet)
};
//07/101:3D358 calls28734 (raw GP+BD8), then SLTIU1 and SLL12.
// Read the SAME staged process owner as201, including preceding201 writes in
// this actor quantum. No callback/projection/phase fields are consumed here.
inline bool read_native_scene_fade101(const NativeSceneTransitionProfile& source,
    std::uint64_t generation,const NativeSceneTransitionGlobals& current,std::int32_t& out){
    if(!source.ready()||!generation||current.generation!=generation||current.fade_known[0]!=1){return false;}
    out=current.fade[0]==0?4096:0;return true;
}
struct NativeSceneTransitionReceipt {
    bool prefix_complete=false;
    bool handler_effects_complete=false,fade_scheduled=false;
    bool native_projection_policy=false;
    std::uint32_t source_return_site=0;
    std::uint32_t target=0,next_source_pc=0;
    std::uint64_t sequence=0;
};
// One-time native producers: actual CRT-covered fields and qualified initial
// executable DATA below the CRT clear. This is not a runtime observer or reset.
inline bool initialize_native_scene_transition_globals(const NativeSceneTransitionProfile& profile,
    const CrtSaveDataSnapshot& crt,std::uint64_t sequence,NativeSceneTransitionGlobals& out,std::string& error){
    const auto covers=[&](std::uint32_t at,unsigned n){return at>=crt.source_clear_begin&&std::uint64_t(at)+n<=crt.source_clear_end;};
    if(!profile.ready()||!crt.known||!crt.generation||out.generation||sequence<=crt.last_sequence||
       !covers(0x7a4a4,6)||!covers(0x7ba38,4)||!covers(0x7d2e0,4)||!crt.raw_78adc_known){error="Transition boot producers unavailable or already initialized";return false;}
    NativeSceneTransitionGlobals next;next.generation=crt.generation;next.last_sequence=sequence;
    next.summary.fill(0);next.summary_known.fill(1);next.word_7ba38=next.word_7d2e0=0;next.known_7ba38=next.known_7d2e0=true;
    next.mode_78adc=crt.raw_78adc;next.known_78adc=true;
    next.callback_789cc=profile.initial_data()[0];next.callback_known=true;
    for(unsigned i=0;i<4;++i){next.fade[i]=profile.initial_data()[i+1];next.fade_known[i]=1;}
    out=next;error.clear();return true;
}
// Entire339F8 plus376BC..377C8, stopping BEFORE the consumed789CC gate and
// scheduler/fade call2A2C8(1). This is not the full ASL201 implementation and
// must not be published as a completed scene change or used to advance its PC.
inline bool plan_native_scene_transition_prefix(const NativeSceneTransitionProfile& profile,
    std::uint32_t raw_q12,std::uint64_t sequence,const SelectedProgressImage& before,
    const NativeSceneTransitionGlobals& globals,SelectedProgressImage& after,
    NativeSceneTransitionGlobals& after_globals,NativeSceneTransitionReceipt& receipt,std::string& error){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!before.generation||globals.generation!=before.generation||
       !sequence||sequence<=before.last_sequence||sequence<=globals.last_sequence)return refuse("Scene transition prefix source/owner/order differs");
    auto next=before;auto shared=globals;
    const auto read=[&](unsigned at,std::uint32_t& value){
        if(!next.primary_known[at])return false;
        value=next.primary[at];return true;
    };
    const auto put=[&](unsigned at,std::uint32_t value){next.primary[at]=std::uint8_t(value);next.primary_known.set(at);};
    std::uint32_t flags=0,current=0;
    if(!read(0x27b,flags))return refuse("Scene transition progression flags unknown");
    if(flags&128){
        if(!read(0x572,current))return refuse("Scene transition completion byte unknown");
        if(!current)put(0x572,1);
        if(!shared.known_7ba38)return refuse("Scene transition global7BA38 unknown");
        if(!shared.word_7ba38)shared.word_7ba38=1;
    }
    shared.word_7d2e0=0;shared.known_7d2e0=true;
    for(unsigned i=0;i<6;++i){
        if(!read(0x572+i,current)||shared.summary_known[i]!=1)return refuse("Scene transition progression/summary byte unknown");
        if(current)shared.word_7d2e0=i;
        if(current==2||shared.summary[i]==2){current=3;put(0x572+i,3);shared.summary[i]=3;shared.summary_known[i]=1;}
        if(shared.summary[i]<current){shared.summary[i]=std::uint8_t(current);shared.summary_known[i]=1;}
    }
    std::uint32_t old_episode=0,old_level=0,old_map=0,old_aux=0;
    if(!read(1,old_episode)||!read(3,old_aux))return refuse("Scene transition previous episode/aux unknown");
    put(3,0);put(6,old_episode);put(9,old_aux);
    const auto target=raw_q12>>12;
    const auto episode=std::uint8_t(target/100u);put(1,episode);
    // Original division uses the byte-truncated episode and level, even for
    // non-map inputs. Do not replace with ordinary decimal digits for all u32.
    const auto remainder=target-100u*episode;
    if(!read(2,old_level))return refuse("Scene transition previous level unknown");
    const auto level=std::uint8_t(remainder/10u);
    if(!read(4,old_map))return refuse("Scene transition previous map unknown");
    put(8,old_map);put(7,old_level);put(2,level);
    const auto map=remainder-10u*level;put(4,map);put(5,map>>8);
    if(!episode)put(1,old_episode);
    shared.mode_78adc=old_episode==1&&old_level==9?10u:(target?7u:11u);shared.known_78adc=true;
    next.observed=false;next.last_sequence=sequence;shared.last_sequence=sequence;
    NativeSceneTransitionReceipt result;result.prefix_complete=true;result.target=target;result.next_source_pc=0x377c8;result.sequence=sequence;
    after=next;after_globals=shared;receipt=result;error.clear();return true;
}
// Complete scalar/progression/audio effects of376BC..377F0, including source
// 2A2C8(1) when789CC==0. CFC2 register26 is GTE projection H, NOT a timer.
// Caller owns stack pop and must atomically bind/publish all returned images.
// This does not execute the later2879C fade callback, load a scene or render.
inline bool plan_native_scene_transition_effects(const NativeSceneTransitionProfile& profile,
    std::uint32_t raw_q12,std::uint64_t sequence,const SelectedProgressImage& before,
    const NativeSceneTransitionGlobals& globals,bool projection_known,std::uint32_t projection_h,
    bool engine_slot_known,const AudioEngineRegion& before_engine,SelectedProgressImage& after,
    NativeSceneTransitionGlobals& after_globals,AudioEngineRegion& after_engine,
    NativeSceneTransitionReceipt& receipt,std::string& error,bool native_projection_policy=false){
    try{
        SelectedProgressImage next;NativeSceneTransitionGlobals shared;NativeSceneTransitionReceipt result;
        if(!plan_native_scene_transition_prefix(profile,raw_q12,sequence,before,globals,next,shared,result,error))return false;
        if(!globals.callback_known){error="Transition current callback789CC unknown";return false;}
        auto engine=before_engine;
        if(!globals.callback_789cc){
            if(!projection_known&&!native_projection_policy){error="Transition retained GTE projection H unknown";return false;}
            if(!engine_slot_known){error="Transition actual audio engine slot unknown";return false;}
            shared.fade[1]=0;shared.fade[2]=32;shared.fade[0]=0;
            for(unsigned i=0;i<3;++i)shared.fade_known[i]=1;
            if(projection_known){shared.fade[3]=projection_h;shared.fade_known[3]=1;}
            else{shared.fade_known[3]=0;result.native_projection_policy=true;}
            shared.callback_789cc=0x2879c;shared.callback_known=true;
            if(engine.coordinate){
                if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0){error="Transition audio engine fade extent unavailable";return false;}
                for(unsigned b=0;b<4;++b){engine.bytes[0xb8+b]=0;engine.known[0xb8+b]=1;engine.bytes[0xbc+b]=std::uint8_t(0xfffffe00u>>(8*b));engine.known[0xbc+b]=1;}
            }
            result.fade_scheduled=true;
        }
        result.handler_effects_complete=true;result.next_source_pc=0;result.source_return_site=0x377ec;
        after=next;after_globals=shared;after_engine=std::move(engine);receipt=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene transition effect staging allocation refused";return false;}
}
// Shared literal2A2C8 fade-out cases. Caller-specific78ADC stores stay
// with201/F9/post24790, not with this recovered child.
inline bool plan_native_fade_out_case(const NativeSceneTransitionProfile& profile,std::uint32_t selected,std::uint64_t sequence,
    const NativeSceneTransitionGlobals& globals,bool projection_known,std::uint32_t projection_h,
    bool engine_slot_known,const AudioEngineRegion& before_engine,NativeSceneTransitionGlobals& after_globals,
    AudioEngineRegion& after_engine,NativeSceneTransitionReceipt& receipt,std::string& error,bool native_projection_policy=false){
    const auto refuse=[&](const char* why){error=why;return false;};
    if(!profile.ready()||!globals.generation||!sequence||sequence<=globals.last_sequence||!globals.callback_known||
       (!projection_known&&!native_projection_policy)||!engine_slot_known||
       (selected!=1&&selected!=3&&selected!=11&&selected!=13&&selected!=15))return refuse("Fade-out source/case/process predecessor unavailable");
    auto shared=globals;auto engine=before_engine;NativeSceneTransitionReceipt result;
    if(projection_known){shared.fade[3]=projection_h;shared.fade_known[3]=1;}else{shared.fade_known[3]=0;result.native_projection_policy=true;}
    shared.callback_789cc=selected==11?0x28c9cu:selected==15?0x2a178u:(selected==1||selected==3)?0x2879cu:0x2a0c0u;shared.callback_known=true;
    if(selected==13||selected==15){shared.word_1e64=11;shared.known_1e64=true;}
    shared.fade[1]=0;shared.fade[2]=32;shared.fade[0]=0;
    for(unsigned i=0;i<3;++i)shared.fade_known[i]=1;
    if(engine.coordinate){
        if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0)return refuse("Fade request F9 audio engine fade extent unavailable");
        for(unsigned b=0;b<4;++b){engine.bytes[0xb8+b]=0;engine.known[0xb8+b]=1;engine.bytes[0xbc+b]=std::uint8_t(0xfffffe00u>>(8*b));engine.known[0xbc+b]=1;}
    }
    result.fade_scheduled=true;result.sequence=sequence;
    after_globals=shared;after_engine=std::move(engine);receipt=result;error.clear();return true;
}
// ASL 0xF9 (source 0x37910): pop raw, idx=raw>>12 selects the 2A2C8 case (1->1,2->5,3->11,4->13,5->15,6->7, otherwise 3), call 2A2C8(case)
// UNCONDITIONALLY (201 only does it while 789CC==0), then 78ADC := 6 unless it is already 7. Only the recovered case 13 (raw 4.0, the door
// transition) is composed: 789CC=0x2A0C0, GP+1E64=11, fade BDC=0/BE0=32 (BD8 cleared on return), BE4=projection H, and 4C744(24576,-512)
// = the same audio-engine fade words as 201's case 1. Other cases refuse until their bodies are ported.
inline bool plan_native_fade_request_f9(const NativeSceneTransitionProfile& profile,std::uint32_t raw_q12,std::uint64_t sequence,
    const NativeSceneTransitionGlobals& globals,bool projection_known,std::uint32_t projection_h,
    bool engine_slot_known,const AudioEngineRegion& before_engine,NativeSceneTransitionGlobals& after_globals,
    AudioEngineRegion& after_engine,NativeSceneTransitionReceipt& receipt,std::string& error,bool native_projection_policy=false){
    const auto refuse=[&](const char* why){error=why;return false;};
    const auto index=raw_q12>>12;
    const std::uint32_t selected=index==1?1u:index==2?5u:index==3?11u:index==4?13u:index==5?15u:index==6?7u:3u;
    // r607 item 127: case 11 (raw 3.0, 0x2A438) = case 13 with callback 0x28C9C (iris close) and NO GP+1E64 store.
    // r607 item 215: case 15 (raw 5.0, 0x2A4C0) = case 13 with callback 0x2A178 (same BD8/BDC/BE0 flow as 0x28C9C, draw 2945C).
    // r607 item 221: cases 1 / 3 (raw 1.0 / other, 0x2A328 / 0x2A36C) = case 13's body with callback 0x2879C (fade-out quad 284F4) and
    // NO GP+1E64 store (the 201 case-1 block). First hit: T1L3M001 s36 DoorwayLong record 95 word 231.
    if(selected!=13&&selected!=11&&selected!=15&&selected!=1&&selected!=3)return refuse("Fade request F9 case other than 1 / 3 / 11 / 13 / 15 is not composed");
    if(!profile.ready()||!globals.generation||!sequence||sequence<=globals.last_sequence)return refuse("Fade request F9 source/owner/order differs");
    if(!globals.callback_known||!globals.known_78adc)return refuse("Fade request F9 current callback/mode unknown");
    if(!projection_known&&!native_projection_policy)return refuse("Fade request F9 retained GTE projection H unknown");
    if(!engine_slot_known)return refuse("Fade request F9 actual audio engine slot unknown");
    NativeSceneTransitionGlobals shared;AudioEngineRegion engine;NativeSceneTransitionReceipt result;
    if(!plan_native_fade_out_case(profile,selected,sequence,globals,projection_known,projection_h,engine_slot_known,
        before_engine,shared,engine,result,error,native_projection_policy))return false;
    if(shared.mode_78adc!=7)shared.mode_78adc=6;
    // last_sequence is left to the following 201 of the SAME quantum (it requires sequence > last_sequence).
    result.fade_scheduled=true;result.sequence=sequence;
    after_globals=shared;after_engine=std::move(engine);receipt=result;error.clear();return true;
}
// r607: the fade-in bodies of 2A2C8 reached by ASL 0xFA (source 0x37874): idx = raw >> 12 selects 1 -> case 2, 3 -> 10, 4 -> 14,
// 5 -> 16, otherwise 4 (case 4 = case 2's body). Every case: BE4 := 5FBB8 (projection H), 4C744(28672, 512) -> audio engine
// +B8 := 28672 & 0x1FFF, +BC := 512, BDC := 303 (cases 2/4) or 335, BE0 := 32, and the callback 789CC := 0x2A230 (2/4), 0x29088
// (10), 0x2A128 (14, GP+1E64 := 11), 0x2A1E0 (16, GP+1E64 := 11); BD8 := 0 on return; then 0xFA sets 78ADC := 0.
inline bool plan_native_fade_request_fa(const NativeSceneTransitionProfile& profile,std::uint32_t raw_q12,std::uint64_t sequence,
    const NativeSceneTransitionGlobals& globals,bool projection_known,std::uint32_t projection_h,
    bool engine_slot_known,const AudioEngineRegion& before_engine,NativeSceneTransitionGlobals& after_globals,
    AudioEngineRegion& after_engine,NativeSceneTransitionReceipt& receipt,std::string& error,bool native_projection_policy=false){
    const auto refuse=[&](const char* why){error=why;return false;};
    const auto index=raw_q12>>12;
    const std::uint32_t selected=index==1?2u:index==3?10u:index==4?14u:index==5?16u:4u;
    if(!profile.ready()||!globals.generation||!sequence||sequence<=globals.last_sequence)return refuse("Fade request FA source/owner/order differs");
    if(!projection_known&&!native_projection_policy)return refuse("Fade request FA retained GTE projection H unknown");
    if(!engine_slot_known)return refuse("Fade request FA actual audio engine slot unknown");
    auto shared=globals;auto engine=before_engine;NativeSceneTransitionReceipt result;
    if(projection_known){shared.fade[3]=projection_h;shared.fade_known[3]=1;}else{shared.fade_known[3]=0;result.native_projection_policy=true;}
    shared.callback_789cc=selected==10?0x29088u:selected==14?0x2a128u:selected==16?0x2a1e0u:0x2a230u;shared.callback_known=true;
    if(selected==14||selected==16){shared.word_1e64=11;shared.known_1e64=true;}
    shared.fade[1]=selected==10||selected==14||selected==16?335u:303u;shared.fade[2]=32;shared.fade[0]=0;
    for(unsigned i=0;i<3;++i)shared.fade_known[i]=1;
    if(engine.coordinate){
        if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0)return refuse("Fade request FA audio engine fade extent unavailable");
        for(unsigned b=0;b<4;++b){engine.bytes[0xb8+b]=std::uint8_t(0x1000u>>(8*b));engine.known[0xb8+b]=1;engine.bytes[0xbc+b]=std::uint8_t(512u>>(8*b));engine.known[0xbc+b]=1;}
    }
    shared.mode_78adc=0;shared.known_78adc=true;
    result.fade_scheduled=true;result.sequence=sequence;
    after_globals=shared;after_engine=std::move(engine);receipt=result;error.clear();return true;
}
// r607: ASL 0x172 (source 0x375FC): direct scene change to (episode, level, map) without 201's 339F8 summary pass. primary[6..9] :=
// old primary[1], [2], [4], [3]; then the popped values (srl 12): top -> halfword primary[4..5] (map), next -> primary[2] (level),
// primary[3] := 0, 78ADC := 7, third -> primary[1] (episode). While 789CC == 0 it runs 2A2C8(1), the same fade-out block as 201.
// Caller owns the three pops and must atomically bind/publish all returned images.
inline bool plan_native_scene_transition_172(const NativeSceneTransitionProfile& profile,
    std::uint32_t episode_raw,std::uint32_t level_raw,std::uint32_t map_raw,std::uint64_t sequence,const SelectedProgressImage& before,
    const NativeSceneTransitionGlobals& globals,bool projection_known,std::uint32_t projection_h,
    bool engine_slot_known,const AudioEngineRegion& before_engine,SelectedProgressImage& after,
    NativeSceneTransitionGlobals& after_globals,AudioEngineRegion& after_engine,
    NativeSceneTransitionReceipt& receipt,std::string& error,bool native_projection_policy=false){
    const auto refuse=[&](const char* why){error=why;return false;};
    try{
        if(!profile.ready()||!before.generation||globals.generation!=before.generation||
           !sequence||sequence<=before.last_sequence||sequence<=globals.last_sequence)return refuse("Scene transition 172 source/owner/order differs");
        if(!globals.callback_known)return refuse("Scene transition 172 current callback 789CC unknown");
        for(unsigned at=1;at<=4;++at)if(!before.primary_known[at])return refuse("Scene transition 172 previous episode/level/map/aux unknown");
        auto next=before;auto shared=globals;auto engine=before_engine;NativeSceneTransitionReceipt result;
        const auto put=[&](unsigned at,std::uint32_t value){next.primary[at]=std::uint8_t(value);next.primary_known.set(at);};
        const auto e=before.primary[1],l=before.primary[2],m=before.primary[4],x=before.primary[3];
        put(6,e);put(7,l);put(8,m);put(9,x);
        const auto map=map_raw>>12;put(4,map);put(5,map>>8);
        put(2,level_raw>>12);put(3,0);put(1,episode_raw>>12);
        shared.mode_78adc=7;shared.known_78adc=true;
        if(!globals.callback_789cc){
            if(!projection_known&&!native_projection_policy)return refuse("Scene transition 172 retained GTE projection H unknown");
            if(!engine_slot_known)return refuse("Scene transition 172 actual audio engine slot unknown");
            shared.fade[1]=0;shared.fade[2]=32;shared.fade[0]=0;
            for(unsigned i=0;i<3;++i)shared.fade_known[i]=1;
            if(projection_known){shared.fade[3]=projection_h;shared.fade_known[3]=1;}
            else{shared.fade_known[3]=0;result.native_projection_policy=true;}
            shared.callback_789cc=0x2879c;shared.callback_known=true;
            if(engine.coordinate){
                if(engine.bytes.size()!=engine.known.size()||engine.bytes.size()<0xc0)return refuse("Scene transition 172 audio engine fade extent unavailable");
                for(unsigned b=0;b<4;++b){engine.bytes[0xb8+b]=0;engine.known[0xb8+b]=1;engine.bytes[0xbc+b]=std::uint8_t(0xfffffe00u>>(8*b));engine.known[0xbc+b]=1;}
            }
            result.fade_scheduled=true;
        }
        next.observed=false;next.last_sequence=sequence;shared.last_sequence=sequence;
        result.prefix_complete=result.handler_effects_complete=true;result.source_return_site=0x376ac;result.sequence=sequence;
        after=next;after_globals=shared;after_engine=std::move(engine);receipt=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Scene transition 172 staging allocation refused";return false;}
}
}
