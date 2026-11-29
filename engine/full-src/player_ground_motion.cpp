#include "player_ground_motion.h"

#include <algorithm>
#include <fstream>
#include <initializer_list>
#include <limits>

namespace hp1native {
namespace {
struct Words { std::uint32_t offset; std::initializer_list<std::uint32_t> values; };
// Literal original source inputs, not emitted code or an executable VM.
const Words script_guards[] = {
    {0x1128, {0x003f0006,0x00110014,0x000f0006,0x00050006,0x000000ac,0x000e0006,0x0000004b,0x00510044,0x0000015b,0x000f0043,0x00110006,0x00050006,0x000000ad,0x000e0006,0x0000004b,0x00510044,0x0000015b,0x00110043,0x000a0016,0x00050007,0x000000ac,0x000e0006,0x0000004b,0x000f0043,0x00050007,0x000000ad,0x000e0006,0x0000004b,0x00110043,0x0001000b,0x000f0006,0x000001c3,0x0003000b,0x00110006,0x000001c3,0x000000b2}},
    {0x3a9c, {0x000e0006,0x00060006,0x007b0044,0x0000004b,0x00100044,0x0000015b,0x000e0043,0x00170016}},
    {0x3abc, {0x000e0006,0x00060006,0x00b50044,0x0000004b,0x0000004f,0x00090014,0x000e0006,0x00100044,0x00000049,0x00060006,0x00b50044,0x0000004b,0x000000d6,0x000e0043,0x00080016,0x000e0006,0x00100044,0x0000004a,0x00060006,0x00b50044,0x0000004b,0x000000d7,0x000e0043}},
    {0x3b20, {0x000e0006,0x00180044,0x000000d6,0x000e0043,0x00060006,0x022a0044,0x000000d6,0x00060043}},
    {0x3b48, {0x000e0006,0x00140044,0x000000d6,0x000e0043,0x00060006,0x01d50044,0x000000d6,0x00060043}},
    {0x3b70, {0x00330007,0xf0000044,0x000000ba,0x00000045,0x00800000,0x00330007,0x0000004a,0x00050007,0x0000014d,0x000000d4,0x00000045,0x00100000,0x0000004f,0x000000b5,0x001e0007,0x000000b1,0x000355c8,0x0000004e,0x000000b6,0x00050007,0x00050006,0x0000014d,0x000000d4,0x00000045,0x00400000,0x00000053,0x000000b6,0x00080014}},
    {0x3be0, {0x000e0006,0x002b0044,0x000000d6,0x000e0043,0x00060006,0x03dc0044,0x000000d6,0x00060043}},
    {0x3c00, {0x002f0007,0x00020007,0x01990044,0x0000004a,0x0000004f,0x003b0014}},
    {0x3d04, {0x002f0007,0x00020040}},
    {0x3d58, {0x000e0006,0x002b0044,0x00000053,0x000c0014,0x00050006,0x00000045,0x00100000,0x000e0006,0x002b0044,0x0000004a,0x00000045,0x00edcfe7,0x0000004b,0x0000004a,0x0000015d,0x00040016,0x00050006,0x00000045,0x00100000,0x0000015d}},
    {0x3dc0, {0x00300007,0x00000045,0x0000c000,0x0000004e,0x00000004,0x20000044,0x0000004e,0x000000b5,0x00000004,0x10000044,0x0000004e,0x000000b6,0x000c0006,0x000000ae,0x000000b5,0x003e0014}}
};
const Words code_guards[] = {
    {0x36f4c,{0x0040f809,0x00052c03}}, // small operands are signed16, not<<12
    {0x3e7d4,{0x8c820004,0x00000000,0xac450000,0x24420004,0x03e00008,0xac820004}},
    {0x6b104,{0x00055e04}}, {0x6b114,{0x0003ed88}},
    {0x6b288,{0x000397bc,0x000397f4}}, {0x6b54c,{0x0003a470}},
    {0x6b6e4,{0x00040e0c}},
    {0x55e1c,{0x014c0018,0x00005012,0x00006810,0x000a5302,0x000d6d00,0x014d5025,0xad0afff8,0x03e00008}},
    {0x40e30,{0x8c620000,0x00000000,0x00451021,0x03e00008,0xac620000}},
    {0x3a474,{0x3c04007f}},
    {0x3a49c,{0x00451823,0x0083202a,0x10800002,0x3c02ff00,0x00621821,0x3c02ff80,0x34421000,0x0062102a,0x10400002,0x3c020100,0x00621821,0x04610002,0x00602021,0x00042023,0x00e4102b,0x10400002,0x00000000,0x00e02021,0x18600004,0x3c0300ff,0x3463ffff,0x0800e940,0x00a41021,0x3463ffff,0x00a41023,0x00431024,0x03e00008,0xacc20028}},
    {0x397d0,{0x2463c940,0x000212c3,0x30421ffe,0x00431021,0x84420000}},
    {0x39808,{0x2463c940,0x00021303,0x24420400,0x30420fff,0x00021040,0x00431021,0x84420000}},
    {0x3d000,{0x2c62002d,0x10400004,0x2c62007e}},
    {0x3d06c,{0x00441021,0x30420fff,0x0800f6ff,0x00021300}},
    {0x37b04,{0x3c0200ff,0x3442ffff,0x00852023,0x00822024,0x3c02007f,0x3442f000,0x0044102a,0x10400002,0x3c02ff00,0x00822021,0x03e00008,0x00801021}},
    {0x36098,{0x8e8300e4,0x00000000,0x94620006,0x00000000,0x3042fff3,0xa4620006}},
    {0x27684,{0x0c004e99,0x00000000,0x0c00d734,0x00000000,0x0c00d7ea,0x00000000,0x0c00d93a}}
};
std::uint32_t read32(const std::vector<std::uint8_t>& b, std::size_t off) {
    return std::uint32_t(b[off]) | (std::uint32_t(b[off+1])<<8) |
           (std::uint32_t(b[off+2])<<16) | (std::uint32_t(b[off+3])<<24);
}
std::int32_t signed_bits(std::uint32_t v) {
    return v<=0x7fffffff ? static_cast<std::int32_t>(v)
                        : -1-static_cast<std::int32_t>(0xffffffffu-v);
}
std::int32_t add32(std::int32_t a, std::int32_t b) {
    return signed_bits(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
std::int32_t q12_product(std::int32_t a, std::int32_t b) {
    const auto p=std::int64_t(a)*b;
    const auto q=p/4096-(p<0 && p%4096!=0 ? 1:0);
    return signed_bits(static_cast<std::uint32_t>(q));
}
std::uint32_t turn_yaw(std::uint32_t current,std::uint32_t target,std::uint32_t step) {
    auto diff=std::int32_t(target)-std::int32_t(current);
    if(diff>0x7ff000) diff-=0x1000000;
    if(diff<-0x7ff000) diff+=0x1000000;
    const auto magnitude=std::uint32_t(diff<0 ? -diff:diff);
    const auto applied=std::min(step,magnitude);
    return (diff>0 ? current+applied:current-applied)&0xffffff;
}
std::int32_t wrapped_difference(std::uint32_t a,std::uint32_t b) {
    const auto bits=(a-b)&0xffffff;
    return bits>0x7ff000 ? std::int32_t(bits)-0x1000000 : std::int32_t(bits);
}
// The loader below is the only producer of source_qualified, and the actor and
// script it records come from THIS map's own records. The runtime gate therefore
// checks that the loader resolved an identity at all instead of re-asserting the
// accepted scene's record13/script11, which can only ever hold for T1L1M001.
// Every original behavioral parameter stays an exact comparison.
constexpr std::uint32_t unresolved_identity = 0xFFFFFFFFu;
bool qualified_profile(const PlayerGroundProfile& p) {
    return p.source_qualified && p.actor_id!=unresolved_identity &&
           p.script_id!=unresolved_identity &&
           p.normal_target==181 && p.animation_target==123 && p.speed_step==16 &&
           p.turn_threshold==43 && p.turn_base_q12==0x100000 &&
           p.turn_reduction_q12==0xedcfe7 && p.airborne_gap==409;
}
} // namespace

bool load_player_ground_profile(const std::filesystem::path& exe,
                                const CastleHubLevelRecords& level,
                                PlayerGroundProfile& output,std::string& error) {
    // The accepted scene's ground program sat in script record11, entered by
    // actor13 at byte0x2F04. That is SCENE DATA, not identity: 36 of the 59
    // shipped levels carry the same program in a bank of their own, and in every
    // one of them exactly one actor enters it at byte0x2F04 behind the0xCF debug
    // header. The bank is therefore located by SOURCE SHAPE inside this map's own
    // scripts - never by record index, actor index or a word count - and it must
    // be unique. Every opcode and immediate below is still compared exactly; the
    // only relaxed word is the operand after ASL0xB1, which 0x3E810 rewrites to
    // DPSX_base+operand at load time and which is therefore read from THIS map.
    std::size_t script_id=level.scripts.size();
    std::vector<std::uint32_t> dpsx_operands;
    for(std::size_t s=0;s<level.scripts.size();++s) {
        const auto& words=level.scripts[s].words;
        std::vector<std::uint32_t> operands; bool matches=true;
        for(const auto& g:script_guards) {
            std::size_t at=g.offset/4,i=0;
            for(const auto v:g.values) {
                if(at>=words.size()) { matches=false; break; }
                // The operand decision comes from the FIXED reference shape, so a
                // scene value that happens to equal0xB1 cannot shift the skeleton.
                if(i && *(g.values.begin()+(i-1))==0xB1) operands.push_back(words[at]);
                else if(words[at]!=v) { matches=false; break; }
                ++at; ++i;
            }
            if(!matches) break;
        }
        if(!matches) continue;
        if(script_id!=level.scripts.size()) {
            error="Harry ground script source shape is ambiguous"; return false;
        }
        script_id=s; dpsx_operands=operands;
    }
    if(script_id==level.scripts.size()) {
        error="Harry ground script source shape is absent"; return false;
    }
    std::size_t actor_id=level.actors.size(); std::uint32_t entry=0;
    for(std::size_t i=0;i<level.actors.size();++i) {
        if(level.actors[i].script_index!=script_id) continue;
        if(actor_id!=level.actors.size()) { error="Harry ground actor is ambiguous"; return false; }
        actor_id=i; entry=level.actors[i].entry_byte_offset;
    }
    if(actor_id==level.actors.size()) { error="Harry ground actor is absent"; return false; }
    const auto& words=level.scripts[script_id].words;
    // Identity evidence is the original debug header at the actor's OWN entry,
    // the same test resolve_castle_player applies, never an assumed index.
    if(entry%4 || entry/4>=words.size() || words[entry/4]!=0xcf) {
        error="Harry ground entry header differs"; return false;
    }
    // The guards carry exactly one scene-relative reference (0x3B70..0x3BDC).
    // 0xB1 has no zero branch, so a zero operand would mean DPSX_base+0, and no
    // shipped animation starts there: that is a TYPED ABSENCE, refused by name
    // rather than turned into a fabricated clip. A real operand must name a word
    // of THIS map's own DPSX payload.
    if(dpsx_operands.size()!=1 || !dpsx_operands[0] || (dpsx_operands[0]&3) ||
       dpsx_operands[0]+4>level.dpsx.size()) {
        error="Harry ground animation reference is unbound"; return false;
    }
    std::ifstream stream(exe,std::ios::binary|std::ios::ate);
    if(!stream) { error="Cannot read original ground-handler executable"; return false; }
    const auto length=stream.tellg();
    if(length<2048 || length>32*1024*1024) { error="Ground-handler executable size"; return false; }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    stream.seekg(0); stream.read(reinterpret_cast<char*>(bytes.data()),length);
    if(!stream || std::string(reinterpret_cast<char*>(bytes.data()),8)!="PS-X EXE" ||
       read32(bytes,0x18)!=0x10000) { error="Ground-handler executable header"; return false; }
    for(const auto& g:code_guards) {
        std::size_t at=2048+g.offset-0x10000;
        for(const auto v:g.values) {
            if(at>bytes.size() || bytes.size()-at<4 || read32(bytes,at)!=v) {
                error="EU ground-handler source mismatch at "+std::to_string(g.offset); return false;
            }
            at+=4;
        }
    }
    PlayerGroundProfile p; p.source_qualified=true;
    p.actor_id=static_cast<std::uint32_t>(actor_id);
    p.script_id=static_cast<std::uint32_t>(script_id);
    output=p; error.clear(); return true;
}

PlayerGroundInput decode_player_ground_input(std::uint32_t radial,std::int16_t camera,
                                             std::int16_t stick) noexcept {
    PlayerGroundInput out;
    out.strength_q12=radial<45 ? 0 : radial>=126 ? 4096 : std::int32_t(radial-32)*40;
    out.heading_q12=(std::uint32_t(std::int32_t(camera)+stick)&0xfff)<<12;
    return out;
}

bool evaluate_player_ground_wall_speed_cap(std::int16_t wall_angle,std::uint32_t yaw,
                                           std::uint32_t heading,bool animation,bool& output) noexcept {
    if(yaw>0xffffff || heading>0xffffff) return false;
    const auto wall=std::uint32_t(std::int32_t(wall_angle)*4096);
    const auto from_wall=wrapped_difference(0x800000-wall,yaw);
    const auto from_input=wrapped_difference(yaw,heading);
    const auto wall_magnitude=from_wall<0 ? -from_wall:from_wall;
    const auto input_magnitude=from_input<0 ? -from_input:from_input;
    output=(wall_angle!=-1 && wall_magnitude<0x100000) || animation || input_magnitude>0x400000;
    return true;
}

bool tick_player_ground_motion(const PlayerGroundProfile& p,const PlayerPoseTables& tables,
                               const PlayerGroundCommand& command,const PlayerGroundState& before,
                               PlayerGroundTick& output,std::string& error) {
    if(!qualified_profile(p)) { error="Unqualified ground profile"; return false; }
    if(command.global63) { error="Ground actor-relative153 path is not restored"; return false; }
    if((((before.ground_surface&15)==12 && command.local0==0x2000) || command.local0==0x1000) &&
       command.global12==0) { error="Special surface F78 path is not ordinary ground motion"; return false; }
    if(command.input.strength_q12<0 || command.input.strength_q12>4096 ||
       command.input.heading_q12>0xffffff || before.yaw_q12>0xffffff ||
       before.speed<0 || before.speed>181 || tables.sine[0]!=0 ||
       tables.sine[1024]!=4096 || tables.sine[2048]!=0 || tables.sine[3072]!=-4096) {
        error="Invalid ground motion state/input/table"; return false;
    }
    PlayerGroundTick out; out.state=before; out.strength_q12=command.input.strength_q12;
    out.target_speed=q12_product(out.strength_q12,
                                command.animation_reference_3a910?p.animation_target:p.normal_target);
    out.state.speed=before.speed<out.target_speed ? std::min(before.speed+p.speed_step,out.target_speed)
                                                : std::max(before.speed-p.speed_step,out.target_speed);
    if(command.global10) { out.state.speed=std::min(out.state.speed,24); out.strength_q12=std::min(out.strength_q12,554); }
    if(command.global148) { out.state.speed=std::min(out.state.speed,20); out.strength_q12=std::min(out.strength_q12,469); }
    if(command.source_wall_speed_cap) { out.state.speed=std::min(out.state.speed,43); out.strength_q12=std::min(out.strength_q12,988); }
    if(before.ground_height<add32(before.position[1],-p.airborne_gap)) {
        out.disposition=PlayerGroundDisposition::AirborneTransition;
        //3C18..3C50 writes airborne g15/g17 differently. Do not substitute the
        // grounded helper; that state's full effects are outside this result.
        output=out; error.clear(); return true;
    }
    out.state.position[1]=before.ground_height;
    if(out.state.speed==0) {
        out.disposition=PlayerGroundDisposition::IdleTransition;
        output=out; error.clear(); return true;
    }
    if(out.strength_q12!=0) {
        out.turn_step_q12=std::uint32_t(p.turn_base_q12);
        if(out.state.speed>p.turn_threshold) out.turn_step_q12-=std::uint32_t(
            q12_product(out.state.speed-p.turn_threshold,p.turn_reduction_q12));
        out.state.yaw_q12=turn_yaw(before.yaw_q12,command.input.heading_q12,out.turn_step_q12);
    }
    const auto index=(out.state.yaw_q12>>12)&0xfff;
    const auto sx=tables.sine[index],cz=tables.sine[(index+1024)&0xfff];
    if(sx<-4096 || sx>4096 || cz<-4096 || cz>4096) { error="Ground sine sample out of range"; return false; }
    out.state.velocity_x=q12_product(sx,out.state.speed);
    out.state.velocity_z=q12_product(cz,out.state.speed);
    out.state.position[0]=add32(out.state.position[0],out.state.velocity_x);
    out.state.position[2]=add32(out.state.position[2],out.state.velocity_z);
    output=out; error.clear(); return true;
}

TerrainStatus apply_player_ground_contacts(const TerrainCollision& scene,const SourceAngleTable& angles,
                                           const PlayerGroundCollisionProfile& profile,
                                           const TerrainPosition& previous,const TerrainPosition& moved,
                                           const PlayerGroundContactState& old,
                                           PlayerGroundContactStep& output,TerrainError* error) noexcept {
    auto fail=[&](TerrainStatus status,const char* stage) {
        if(error) *error={status,0,stage};
        return status;
    };
    if(profile.radius<0 || profile.radius>4096 || profile.height<0 || profile.height>131072)
        return fail(TerrainStatus::InvalidArgument,"player_ground_profile");
    PlayerGroundContactStep out; out.position=moved; out.contact=old;
    if(profile.actor_flags&0x48000) out.contact.flags=std::uint16_t(out.contact.flags&0xfff3);
    if(profile.actor_flags&0x40000) {
        TerrainWallContacts walls;
        const TerrainWallQuery query{previous,moved,profile.radius,profile.vertical_offset,
                                     profile.actor_flags,profile.interaction_flags};
        const auto status=query_terrain_walls(scene,query,walls,error);
        if(status!=TerrainStatus::Ok) return status;
        out.wall_contacts=static_cast<std::uint32_t>(walls.contacts.size());
        if(out.wall_contacts) {
            out.contact.flags=std::uint16_t(out.contact.flags|4);
            if(!(profile.actor_flags&0x100000)) {
                std::int32_t angle=0;
                if(!source_atan2(angles,walls.correction_sum[0],walls.correction_sum[2],angle))
                    return fail(TerrainStatus::ArithmeticFailure,"player_wall_angle");
                out.contact.wall_angle=static_cast<std::int16_t>(-angle);
                out.applied_push=walls.average_correction;
                out.position[0]=add32(out.position[0],out.applied_push[0]);
                out.position[2]=add32(out.position[2],out.applied_push[2]);
            }
        } else out.contact.wall_angle=-1; //44374 no collision
    }
    if(profile.actor_flags&0x8000) {
        TerrainVerticalContacts contacts;
        const auto bias=(profile.actor_flags&0x200000) ? profile.height/2 : 1024;
        const TerrainVerticalQuery query{out.position,profile.actor_flags,bias};
        const auto status=query_terrain_vertical(scene,query,contacts,error);
        if(status!=TerrainStatus::Ok) return status;
        TerrainContact selected;
        if(contacts.floor_below_probe.found) selected=contacts.floor_below_probe;
        else if(!(profile.actor_flags&0x40000) && contacts.floor_above_probe.found)
            selected=contacts.floor_above_probe;
        if(selected.found) {
            out.floor_selected=true; out.contact.floor=selected;
            out.contact.height=selected.height; out.contact.surface=selected.surface;
            out.contact.flags=std::uint16_t((out.contact.flags&~2)|1);
        } else {
            out.missing_floor=true;
            if(!(profile.interaction_flags&0x100) && (profile.actor_flags&0x40000)) {
                std::int32_t angle=0;
                const auto dx=add32(previous[0],signed_bits(0u-static_cast<std::uint32_t>(out.position[0])));
                const auto dz=add32(previous[2],signed_bits(0u-static_cast<std::uint32_t>(out.position[2])));
                if(!source_atan2(angles,dx,dz,angle))
                    return fail(TerrainStatus::ArithmeticFailure,"player_ledge_angle");
                out.contact.wall_angle=static_cast<std::int16_t>(-angle);
                out.position[0]=previous[0]; out.position[2]=previous[2];
                out.contact.flags=std::uint16_t((out.contact.flags&~2)|5);
                out.rolled_back_xz=true;
            }
            // No eligible static floor keeps the earlier height/surface just
            // like43220; later aerial/interaction states may replace them.
        }
    }
    output=out;
    if(error) *error={TerrainStatus::Ok,0,""};
    return TerrainStatus::Ok;
}
} // namespace hp1native
