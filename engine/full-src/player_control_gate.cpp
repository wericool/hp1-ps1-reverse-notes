#include "player_control_gate.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace hp1native {
namespace {
std::uint32_t read32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
std::int32_t signed_bits(std::uint32_t bits) noexcept {
    std::int32_t out;std::memcpy(&out,&bits,4);return out;
}
std::uint64_t hash(const std::uint8_t* p,std::size_t n) noexcept {
    std::uint64_t h=14695981039346656037ULL;
    for(std::size_t i=0;i<n;++i)h=(h^p[i])*1099511628211ULL;
    return h;
}
// Locates THIS map's own player bank and its entering actor by SOURCE SHAPE:
// the original0xCF debug header whose embedded string is "HarryPotter", the very
// evidence castle_player.cpp accepts the player record on. It is never a record
// index, actor index, payload offset or word count. Measured over all 59 shipped
// levels: 36 identify exactly ONE such actor and the other 23 none at all, and in
// every one of the 36 the entry byte is0x2F04 with raw locals108 and triggers35.
// The accepted scene's 0x709A4/22908/5727/0x738A8 and its whole-bank FNV-1a
// 0xF5BA7ADCF075B246 were that one scene's own values, not identity.
const char* locate_player_bank(const CastleHubLevelRecords& level,
                               std::size_t& script,std::size_t& actor) noexcept {
    static constexpr char player_name[]="HarryPotter";
    script=level.scripts.size();actor=level.actors.size();
    for(std::size_t i=0;i<level.actors.size();++i) {
        const auto& record=level.actors[i];
        if(record.script_index>=level.scripts.size())continue;
        const auto& words=level.scripts[record.script_index].words;
        const std::size_t entry=record.entry_byte_offset/4;
        if((record.entry_byte_offset&3)||entry+3>=words.size()||words[entry]!=0xCF)continue;
        std::int32_t displacement;std::memcpy(&displacement,&words[entry+2],sizeof(displacement));
        const auto name_offset=std::int64_t((entry+3)*4)+displacement;
        if(name_offset<0||std::uint64_t(name_offset)+sizeof(player_name)>words.size()*4)continue;
        bool named=true;
        for(std::size_t c=0;c<sizeof(player_name);++c) {
            const auto byte=std::size_t(name_offset)+c;
            if(((words[byte/4]>>((byte%4)*8))&255)!=static_cast<unsigned char>(player_name[c])) {
                named=false;break;
            }
        }
        if(!named)continue;
        if(script!=level.scripts.size())return "Harry control player identity is ambiguous";
        script=record.script_index;actor=i;
    }
    if(script==level.scripts.size())return "Harry control player identity is absent";
    return nullptr;
}
const char* source(const CastleHubLevelRecords& level) noexcept {
    std::size_t script=0,actor=0;
    if(const char* why=locate_player_bank(level,script,actor))return why;
    const auto& s=level.scripts[script];const auto& a=level.actors[actor];
    if(s.payload.size!=s.words.size()*4||s.payload.offset>level.dpsx.size()||
       s.payload.size>level.dpsx.size()-s.payload.offset)
        return "Harry control script payload differs";
    // The identified player bank must also own the idle consumer site
    // B1 <idle> 0xBA .. B1 <same idle> 0x7D that player_pose.cpp locates inside
    // it. Only its PRESENCE is required here: a non-player bank may repeat the
    // shape (measured for T1L1M004 and T1L2M001), so a global shape scan would
    // be ambiguous while membership in the name-identified bank is exact.
    bool idle_consumer=false;
    for(std::size_t i=5;i+2<s.words.size();++i)
        if(s.words[i]==0xB1&&s.words[i+2]==0x7D&&s.words[i-5]==0xB1&&s.words[i-3]==0xBA&&
           s.words[i-4]==s.words[i+1]) { idle_consumer=true;break; }
    if(!idle_consumer)return "Harry control idle consumer is absent";
    const auto* raw=level.dpsx.data()+s.payload.offset;
    // The parsed words and the owned DPSX bytes must agree word for word. This
    // is the parser cross-check the whole-bank FNV-1a used to stand in for.
    for(std::size_t i=0;i<s.words.size();++i)
        if(s.words[i]!=read32(raw+i*4))return "Harry control script words differ from DPSX";
    if(a.entry_offset!=s.payload.offset+a.entry_byte_offset)
        return "Harry control actor entry offset differs";
    if((a.entry_byte_offset&3)||a.entry_byte_offset/4>=s.words.size()||
       s.words[a.entry_byte_offset/4]!=0xCF)
        return "Harry control entry header differs";
    if(a.triggers!=35||(a.locals&0xFFFF)<76)return "Harry control actor record differs";
    return nullptr;
}
bool actor_valid(const CastleHubLevelRecords& level,const ActorInstance& a) noexcept {
    std::size_t script=0,actor=0;
    if(locate_player_bank(level,script,actor))return false;
    const auto& record=level.actors[actor];const auto& s=level.scripts[script];
    return a.actor_id==static_cast<std::int32_t>(actor)&&
        a.entry.script_index==script&&a.entry.word_offset==record.entry_byte_offset/4&&
        a.entry.dpsx_offset==s.payload.offset+record.entry_byte_offset&&
        a.locals.size()==(record.locals&0xFFFF)&&
        a.construction_pool==ActorInstance::ConstructionPool::Normal&&a.normal_defaults_initialized;
}
PlayerControlGateStatus fail(PlayerControlGateStatus s,std::string& e,const char* reason) {
    e=reason;return s;
}
PlayerControlGateStatus admit(const PlayerControlGateProfile& p,const CastleHubLevelRecords& l,
    const ActorInstance& a,std::string& error) {
    if(!p.ready)return fail(PlayerControlGateStatus::InvalidProfile,error,"Harry control profile not qualified");
    if(const char* why=source(l))return fail(PlayerControlGateStatus::UnsupportedSource,error,why);
    if(!actor_valid(l,a))return fail(PlayerControlGateStatus::InvalidActor,error,"actual player entry/locals unavailable");
    return PlayerControlGateStatus::Ok;
}
bool animation_valid(const CastleHubLevelRecords& l,const ActorArchive& archive,
    const PlayerGroundAnimationProfile& p,const ActorInstance& a,const PlayerTransitionState& s) noexcept {
    if(p.model>=archive.models.size()||s.current_clip>=archive.animations.size()||
       s.current_clip>=l.animations.size()||a.model_index<0||std::uint32_t(a.model_index)!=p.model||
       a.animation_index<0||std::uint32_t(a.animation_index)!=s.current_clip)return false;
    const auto& clip=archive.animations[s.current_clip];
    if(clip.source.offset<archive.dpsx.offset||
       clip.source.offset-archive.dpsx.offset!=l.animations[s.current_clip].entire.offset||
       !clip.total_frames||s.current.frame>=clip.total_frames||s.current.fraction_q12>=4096||
       a.animation_frame<0||std::uint32_t(a.animation_frame)!=s.current.frame||
       a.animation_rate!=s.current.rate_q12||bool(a.flags_9c&8)!=s.current.playing||
       clip.group_count!=archive.models[p.model].group_count)return false;
    for(const auto id:p.idle_entry_hold_clips) {
        if(id>=archive.animations.size()||id>=l.animations.size())return false;
    }
    // The three idle-entry hold clips were resolved from THIS map's own leaves
    // by player_motion_animation.cpp. Their identity is therefore re-checked as
    // a cross-parser agreement between this map's actor archive and its level
    // records, instead of the accepted scene's absolute headers 34274/34C18/35040.
    for(const auto id:p.idle_entry_hold_clips) {
        const auto& c=archive.animations[id];
        if(c.source.offset<archive.dpsx.offset||
           c.source.offset-archive.dpsx.offset!=l.animations[id].entire.offset)return false;
    }
    return true;
}
} //namespace

bool prepare_player_control_gate(const std::filesystem::path& path,const CastleHubLevelRecords& level,
    PlayerControlGateProfile& output,std::string& error) {
    error.clear();
    try {
        if(const char* why=source(level))throw std::runtime_error(why);
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)throw std::runtime_error("Harry control original open");
        const auto size=in.tellg();if(size!=0x69800)throw std::runtime_error("Harry control original size");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))throw std::runtime_error("Harry control original read");
        if(!std::equal(bytes.begin(),bytes.begin()+8,"PS-X EXE")||read32(bytes.data()+0x18)!=0x10000||
           read32(bytes.data()+0x1C)!=0x69000)throw std::runtime_error("Harry control original header");
        struct Body {std::uint32_t address,extent;std::uint64_t checksum;};
        const Body bodies[]={
            {0x3C604,0x14,0xF5339A5F411D20A1ULL}, // field1A/A4 +dirty producer
            {0x3D534,0x14,0x17B9086A5460CDA2ULL}, // raw update counter field78
            {0x3CFF4,0x64,0xB72BD55D838A7A77ULL}, // routed analog strength44
            {0x3D058,0x24,0xAA5465A45D6A9FDFULL}, // routed heading46
            {0x3ED88,0x30,0x7146CBAA2F674A69ULL}, // signed less4F
            {0x3ECF0,0x30,0x8942BBBAAB8F1A52ULL}, // signed greater53
            {0x3EBA0,0x2C,0xAB0BC6949555D382ULL}, // local decrement48 by1000
            {0x55DB4,0x28,0x2F20E6E3761DBA24ULL}, // equality4E
            {0x55EA4,0x30,0x3474B2B22F3D7047ULL}, // booleanAND B5
            {0x55E7C,0x28,0xAA5AAFD6C6F98992ULL}, // OR B6
            {0x55ED4,0x28,0x253170D2A6DD7057ULL}, // AND B7
            {0x3B88C,0x28,0x1CC076F553515FE8ULL}, // bitwiseNOT117
            {0x3B094,0x14,0x192BE38048F8988EULL}, //7E playing clear
            {0x41714,0x40,0x4A281F84BB41CD6DULL} //1D8 secondary reference clear
        };
        for(const auto& b:bodies)if(hash(bytes.data()+0x800+b.address-0x10000,b.extent)!=b.checksum)
            throw std::runtime_error("Harry control original body differs");
        const std::pair<std::uint32_t,std::uint32_t> guards[]={
            {0x764F4,0x3C604},{0x76930,0x3D534},{0x76860,0x3CFF4},{0x76868,0x3D058},
            {0x6B1D0,0x3B094},{0x6B738,0x41714},{0x6B434,0x3B88C},
            {0x3D058,0x3C020008},{0x3D05C,0x84428D8C},{0x3D060,0x3C040008},
            {0x3D064,0x84848DD8},{0x3D068,0x8E230004},{0x3D06C,0x00441021},
            {0x3D070,0x30420FFF},{0x3D074,0x0800F6FF},{0x3D078,0x00021300},
            {0x35D08,0x24420001},{0x35D10,0xAC22CCD0}
        };
        for(const auto& g:guards)if(read32(bytes.data()+0x800+g.first-0x10000)!=g.second)
            throw std::runtime_error("Harry control dispatch/source guard differs");
        output.ready=true;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

PlayerControlGateStatus apply_harry_startup_event_category(const PlayerControlGateProfile& p,
    const CastleHubLevelRecords& l,ActorInstance& actor,ActorEventRecipient& output,std::string& error) {
    error.clear();const auto status=admit(p,l,actor,error);if(status!=PlayerControlGateStatus::Ok)return status;
    output={&actor,1,true};return PlayerControlGateStatus::Ok;
}

PlayerControlGateStatus apply_harry_input_gate(const PlayerControlGateProfile& p,
    const CastleHubLevelRecords& l,ActorInstance& actor,hp1_native::gameplay::Globals& globals,
    const HarryInputSample& sample,HarryInputGateResult& output,std::string& error) {
    error.clear();const auto status=admit(p,l,actor,error);if(status!=PlayerControlGateStatus::Ok)return status;
    if(!sample.observed||sample.strength<0||sample.strength>0x1000||
       sample.heading_q12<0||sample.heading_q12>0xFFF000||(sample.heading_q12&0xFFF))
        return fail(PlayerControlGateStatus::InvalidInput,error,"routed fields44/46/counter observation unavailable");
    if(globals.values[31])return fail(PlayerControlGateStatus::ControlResetRequired,error,"actual E20 reset required before input core");
    auto& g=globals.values;HarryInputGateResult result;
    result.strength_before=g[6];result.heading_before=g[5];
    result.previous_global12=actor.locals[63];result.current_global12=g[12];
    auto clear_buttons=[&](){g[7]=g[8]=g[9]=0;};
    if(g[4]) {
        result.reason=HarryInputGateReason::Global4;clear_buttons();g[6]=0;
        g[5]=signed_bits(std::uint32_t(actor.pose.angles_q12[1])&0xFFFFFF);actor.locals[58]=0x19000;
    }else if(std::uint32_t(g[2])&0x100) {
        result.reason=HarryInputGateReason::CameraFlags100;
        g[9]=signed_bits(std::uint32_t(g[7])&~sample.held&0x4000);
        g[8]=signed_bits(sample.pressed&0x4000);g[7]=signed_bits(sample.held&0x4000);
        g[6]=0;g[5]=signed_bits(std::uint32_t(actor.pose.angles_q12[1])&0xFFFFFF);
    }else if(actor.locals[63]||g[12]) {
        result.reason=HarryInputGateReason::PreviousOrCurrentGlobal12;
        clear_buttons();actor.locals[58]=0x19000;
    }else if(sample.actor_update_counter<15) {
        result.reason=HarryInputGateReason::First15Updates;clear_buttons();
        g[6]=0;g[5]=signed_bits(std::uint32_t(actor.pose.angles_q12[1])&0xFFFFFF);
    }else {
        if(g[1]) {result.reason=HarryInputGateReason::ButtonsMuted;clear_buttons();}
        else {
            result.reason=HarryInputGateReason::Normal;
            g[9]=signed_bits(std::uint32_t(g[7])&~sample.held);
            g[8]=signed_bits(sample.pressed);g[7]=signed_bits(sample.held);
        }
        g[6]=sample.strength;if(g[6])g[5]=sample.heading_q12;
        result.analog_sample_used=true;
    }
    if(actor.locals[58]>0)actor.locals[58]=signed_bits(std::uint32_t(actor.locals[58])-0x1000u);
    actor.locals[63]=g[12];result.strength_after=g[6];result.heading_after=g[5];
    output=result;return PlayerControlGateStatus::Ok;
}

PlayerControlGateStatus apply_harry_idle_entry(const PlayerControlGateProfile& p,
    const CastleHubLevelRecords& l,const ActorArchive& archive,const PlayerGroundAnimationProfile& animation,
    ActorInstance& actor,hp1_native::gameplay::Globals& globals,PlayerTransitionState& state,
    HarryIdleEntryOrigin origin,HarryIdleEntryResult& output,std::string& error) {
    error.clear();const auto status=admit(p,l,actor,error);if(status!=PlayerControlGateStatus::Ok)return status;
    if(actor.locals[12]!=0x1000)return fail(PlayerControlGateStatus::UnsupportedMode,error,"11B8 is grounded1000 entry only");
    if(origin!=HarryIdleEntryOrigin::ModeEntry&&origin!=HarryIdleEntryOrigin::Global31LoopBreak)
        return fail(PlayerControlGateStatus::InvalidEntryOrigin,error,"idle entry origin invalid");
    if(origin==HarryIdleEntryOrigin::Global31LoopBreak&&!globals.values[31])
        return fail(PlayerControlGateStatus::InvalidEntryOrigin,error,"idle loop did not break on global31");
    if(globals.values[148]||std::any_of(actor.locals.begin()+68,actor.locals.begin()+76,[](auto x){return x!=0;}))
        return fail(PlayerControlGateStatus::UnsupportedAnimationSelector,error,"custom source selectors require their original typed refs");
    if(!animation_valid(l,archive,animation,actor,state))
        return fail(PlayerControlGateStatus::InvalidAnimation,error,"idle current clip/clock/source hold refs differ");
    auto& g=globals.values;HarryIdleEntryResult result;result.global31_before=g[31];
    if(origin==HarryIdleEntryOrigin::Global31LoopBreak){g[43]=0;g[54]=0;result.blocked_loop_applied=true;}
    if(g[31]) {
        g[31]=0;result.global31_cleared=true;actor.pose.angles_q12[0]=0;actor.pose.angles_q12[2]=0;
        state.has_previous=false;state.previous_weight_q12=0;state.previous.playing=false;state.fade_previous=false;
        //1D8 does not clear raw20000. The inactive typed payload is dropped,
        // while the actual actor flag is retained until its genuine producer.
        actor.flags_9c&=~0x10000u;result.secondary_cleared=true;
        state.current.playing=false;actor.flags_9c&=~8u;result.playing_cleared=true;
    }else if(std::find(animation.idle_entry_hold_clips.begin(),animation.idle_entry_hold_clips.end(),state.current_clip)==animation.idle_entry_hold_clips.end()) {
        state.current.playing=false;actor.flags_9c&=~8u;result.playing_cleared=true;
    }
    actor.locals[11]=actor.locals[12];g[14]=0;g[43]=0;actor.locals[15]=g[43];
    output=result;return PlayerControlGateStatus::Ok;
}
} //namespace hp1native
