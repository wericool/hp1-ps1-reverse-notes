#include "cutscene_trigger.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <new>

namespace hp1native {
namespace {
namespace gp = hp1_native::gameplay;
// Exact original EU words; generated once from the untouched PS-X EXE and
// script13 asset as source evidence, never a runtime code/packet replacement.
struct CodeWord { std::uint32_t address, word; };
constexpr CodeWord code_words[] = {
    {0x00039A90u,0x8C820014u},
    {0x00039A94u,0x03E00008u},
    {0x00039A98u,0xAC82001Cu},
    {0x000349B0u,0xA60000C2u},
    {0x00036E88u,0x0C00FA2Bu},
    {0x00036E8Cu,0x00000000u},
    {0x00036E90u,0x0C00DAD7u},
    {0x00036E94u,0x02402021u},
    {0x00037E90u,0x27BDFFE0u},
    {0x00037E94u,0xAFB00010u},
    {0x00037E98u,0x00808021u},
    {0x00037E9Cu,0xAFBF0018u},
    {0x00037EA0u,0xAFB10014u},
    {0x00037EA4u,0x8E020004u},
    {0x00037EA8u,0x00000000u},
    {0x00037EACu,0x2443FFFCu},
    {0x00037EB0u,0xAE030004u},
    {0x00037EB4u,0x960300C2u},
    {0x00037EB8u,0x8C51FFFCu},
    {0x00037EBCu,0x14600004u},
    {0x00037EC0u,0x00000000u},
    {0x00037EC4u,0x0C005BA2u},
    {0x00037EC8u,0x00000000u},
    {0x00037ECCu,0xA60200C2u},
    {0x00037ED0u,0x02002021u},
    {0x00037ED4u,0x960500C2u},
    {0x00037ED8u,0x0C005BD2u},
    {0x00037EDCu,0x02203021u},
    {0x00037EE0u,0x8FBF0018u},
    {0x00037EE4u,0x8FB10014u},
    {0x00037EE8u,0x8FB00010u},
    {0x00037EECu,0x03E00008u},
    {0x00037EF0u,0x27BD0020u},
    {0x00037F50u,0x27BDFFE8u},
    {0x00037F54u,0xAFB00010u},
    {0x00037F58u,0x00808021u},
    {0x00037F5Cu,0xAFBF0014u},
    {0x00037F60u,0x960200C2u},
    {0x00037F64u,0x00000000u},
    {0x00037F68u,0x14400004u},
    {0x00037F6Cu,0x00000000u},
    {0x00037F70u,0x0C005BA2u},
    {0x00037F74u,0x00000000u},
    {0x00037F78u,0xA60200C2u},
    {0x00037F7Cu,0x960500C2u},
    {0x00037F80u,0x0C005C1Bu},
    {0x00037F84u,0x02002021u},
    {0x00037F88u,0x8E030004u},
    {0x00037F8Cu,0x00021300u},
    {0x00037F90u,0xAC620000u},
    {0x00037F94u,0x24630004u},
    {0x00037F98u,0xAE030004u},
    {0x00037F9Cu,0x8FBF0014u},
    {0x00037FA0u,0x8FB00010u},
    {0x00037FA4u,0x03E00008u},
    {0x00037FA8u,0x27BD0018u},
    {0x0003AF9Cu,0x10A00006u},
    {0x0003AFA0u,0x3C03FFFEu},
    {0x0003AFA4u,0x8C8200A0u},
    {0x0003AFA8u,0x3C030001u},
    {0x0003AFACu,0x00431025u},
    {0x0003AFB0u,0x03E00008u},
    {0x0003AFB4u,0xAC8200A0u},
    {0x0003AFB8u,0x8C8200A0u},
    {0x0003AFBCu,0x3463FFFFu},
    {0x0003AFC0u,0x00431024u},
    {0x0003AFC4u,0x03E00008u},
    {0x0003AFC8u,0xAC8200A0u},
    {0x0003B7F8u,0x8C830004u},
    {0x0003B7FCu,0x00000000u},
    {0x0003B800u,0x2462FFFCu},
    {0x0003B804u,0xAC820004u},
    {0x0003B808u,0x8C82009Cu},
    {0x0003B80Cu,0x8C63FFFCu},
    {0x0003B810u,0x34420002u},
    {0x0003B814u,0x00031B02u},
    {0x0003B818u,0xAC82009Cu},
    {0x0003B81Cu,0x03E00008u},
    {0x0003B820u,0xA48300ACu},
    {0x0003B824u,0x8C850004u},
    {0x0003B828u,0x00000000u},
    {0x0003B82Cu,0x24A6FFFCu},
    {0x0003B830u,0xAC860004u},
    {0x0003B834u,0x8CA3FFFCu},
    {0x0003B838u,0x24A2FFF8u},
    {0x0003B83Cu,0xAC820004u},
    {0x0003B840u,0x8CA2FFF8u},
    {0x0003B844u,0x00031B02u},
    {0x0003B848u,0x00621004u},
    {0x0003B84Cu,0xACA2FFF8u},
    {0x0003B850u,0x03E00008u},
    {0x0003B854u,0xAC860004u},
    {0x0003BE5Cu,0x00052880u},
    {0x0003BE60u,0x8C820000u},
    {0x0003BE64u,0x8C830004u},
    {0x0003BE68u,0x00A22821u},
    {0x0003BE6Cu,0x24A50004u},
    {0x0003BE70u,0x2462FFFCu},
    {0x0003BE74u,0xAC820004u},
    {0x0003BE78u,0x8CA70000u},
    {0x0003BE7Cu,0x8C68FFFCu},
    {0x0003BE80u,0x10E00017u},
    {0x0003BE84u,0x24A50004u},
    {0x0003BE88u,0x240A0044u},
    {0x0003BE8Cu,0x24090045u},
    {0x0003BE90u,0x8CA60000u},
    {0x0003BE94u,0x00000000u},
    {0x0003BE98u,0x30C2FFFFu},
    {0x0003BE9Cu,0x144A0003u},
    {0x0003BEA0u,0x24A50004u},
    {0x0003BEA4u,0x0800EFADu},
    {0x0003BEA8u,0x00063403u},
    {0x0003BEACu,0x8CA60000u},
    {0x0003BEB0u,0x24A50004u},
    {0x0003BEB4u,0x8CA30000u},
    {0x0003BEB8u,0x15060006u},
    {0x0003BEBCu,0x24A50004u},
    {0x0003BEC0u,0x8C820000u},
    {0x0003BEC4u,0x00031880u},
    {0x0003BEC8u,0x00431021u},
    {0x0003BECCu,0x03E00008u},
    {0x0003BED0u,0xAC820000u},
    {0x0003BED4u,0x24E7FFFFu},
    {0x0003BED8u,0x14E0FFEDu},
    {0x0003BEDCu,0x00000000u},
    {0x0003BEE0u,0x03E00008u},
    {0x0003BEE4u,0x00000000u},
    {0x0003D1D4u,0x3C020008u},
    {0x0003D1D8u,0x90422422u},
    {0x0003D1DCu,0x8E230004u},
    {0x0003D1E0u,0x0800F6FFu},
    {0x0003D1E4u,0x00021300u},
    {0x0003D5D4u,0x8E220004u},
    {0x0003D5D8u,0x0800F711u},
    {0x0003D5DCu,0xAC400000u},
    {0x0003E880u,0x3C020008u},
    {0x0003E884u,0x2442C8C8u},
    {0x0003E888u,0x00052880u},
    {0x0003E88Cu,0x00A22821u},
    {0x0003E890u,0x8C830004u},
    {0x0003E894u,0x8CA20000u},
    {0x0003E898u,0x00000000u},
    {0x0003E89Cu,0xAC620000u},
    {0x0003E8A0u,0x24630004u},
    {0x0003E8A4u,0x03E00008u},
    {0x0003E8A8u,0xAC830004u},
    {0x0003E8ACu,0x00002021u},
    {0x0003E8B0u,0x3C030008u},
    {0x0003E8B4u,0x2463C8C8u},
    {0x0003E8B8u,0xAC600000u},
    {0x0003E8BCu,0x24840001u},
    {0x0003E8C0u,0x2C820100u},
    {0x0003E8C4u,0x1440FFFCu},
    {0x0003E8C8u,0x24630004u},
    {0x0003E8CCu,0x03E00008u},
    {0x0003E8D0u,0x00000000u},
    {0x0003ECF0u,0x8C830004u},
    {0x0003ECF4u,0x00000000u},
    {0x0003ECF8u,0x2466FFFCu},
    {0x0003ECFCu,0xAC860004u},
    {0x0003ED00u,0x8C65FFFCu},
    {0x0003ED04u,0x2462FFF8u},
    {0x0003ED08u,0xAC820004u},
    {0x0003ED0Cu,0x8C62FFF8u},
    {0x0003ED10u,0xAC860004u},
    {0x0003ED14u,0x00A2282Au},
    {0x0003ED18u,0x03E00008u},
    {0x0003ED1Cu,0xAC65FFF8u},
    {0x00040E7Cu,0x8C830004u},
    {0x00040E80u,0x00000000u},
    {0x00040E84u,0x2462FFFCu},
    {0x00040E88u,0xAC820004u},
    {0x00040E8Cu,0x8C65FFFCu},
    {0x00040E90u,0x2462FFF8u},
    {0x00040E94u,0xAC820004u},
    {0x00040E98u,0x8C62FFF8u},
    {0x00040E9Cu,0x00003821u},
    {0x00040EA0u,0x8C460000u},
    {0x00040EA4u,0x00000000u},
    {0x00040EA8u,0x00C50018u},
    {0x00040EACu,0x00003012u},
    {0x00040EB0u,0x00003810u},
    {0x00040EB4u,0x00063302u},
    {0x00040EB8u,0x00073D00u},
    {0x00040EBCu,0x00C73025u},
    {0x00040EC0u,0x03E00008u},
    {0x00040EC4u,0xAC460000u},
    {0x0004534Cu,0x27BDFFC8u},
    {0x00045350u,0xAFBF0030u},
    {0x00045354u,0x8C820000u},
    {0x00045358u,0x8CA30000u},
    {0x0004535Cu,0x00000000u},
    {0x00045360u,0x00431023u},
    {0x00045364u,0x00021183u},
    {0x00045368u,0xAFA20010u},
    {0x0004536Cu,0x8C820004u},
    {0x00045370u,0x8CA30004u},
    {0x00045374u,0x00000000u},
    {0x00045378u,0x00431023u},
    {0x0004537Cu,0x00021183u},
    {0x00045380u,0xAFA20014u},
    {0x00045384u,0x8C820008u},
    {0x00045388u,0x27A40010u},
    {0x0004538Cu,0x8CA30008u},
    {0x00045390u,0x27A50020u},
    {0x00045394u,0x00431023u},
    {0x00045398u,0x00021183u},
    {0x0004539Cu,0x0C017F56u},
    {0x000453A0u,0xAFA20018u},
    {0x000453A4u,0x8FA20020u},
    {0x000453A8u,0x8FA30024u},
    {0x000453ACu,0x8FA40028u},
    {0x000453B0u,0x8FBF0030u},
    {0x000453B4u,0x00431021u},
    {0x000453B8u,0x00441021u},
    {0x000453BCu,0x03E00008u},
    {0x000453C0u,0x27BD0038u},
    {0x0005FD58u,0xC8890000u},
    {0x0005FD5Cu,0xC88A0004u},
    {0x0005FD60u,0xC88B0008u},
    {0x0005FD64u,0x00000000u},
    {0x0005FD68u,0x4AA00428u},
    {0x0005FD6Cu,0xE8B90000u},
    {0x0005FD70u,0xE8BA0004u},
    {0x0005FD74u,0xE8BB0008u},
    {0x0005FD78u,0x03E00008u},
    {0x0005FD7Cu,0x00A01021u},
    {0x0006B118u,0x0003B824u},
    {0x0006B6BCu,0x00037F50u},
    {0x0006B6C0u,0x00037E90u},
    {0x0006B6ECu,0x00040E7Cu},
    {0x0006B858u,0x0003BE5Cu},
    {0x000768B0u,0x0003D1D4u},
    {0x00076950u,0x0003D5D4u},
};
constexpr std::uint32_t trigger_words[] = {
    0x00000008u,0x00A5A000u,0xFFFFFF54u,0x00000006u,0x00000045u,0x00000000u,
    0x00000001u,0x00000045u,0x00001000u,0x00000002u,0x00000045u,0x00002000u,
    0x00000007u,0x00000045u,0x00003000u,0x0000000Bu,0x00000045u,0x00004000u,
    0x0000000Fu,0x00000045u,0x00005000u,0x00000013u,0x53747543u,0x656E6563u,
    0x67697254u,0x00726567u,0x73747543u,0x656E6563u,0x69727420u,0x72656767u,
    0x61747320u,0x43007472u,0x63737475u,0x20656E65u,0x67697274u,0x20726567u,
    0x00646E65u,0xCDCDCDCDu,0x00000044u,0x000B0041u,0x00000045u,0x00800000u,
    0x00000189u,0x001B0014u,0x001B0024u,0x00000044u,0x0000004Eu,0x00130014u,
    0x000B0004u,0x00090014u,0x004E0024u,0x000C0004u,0x0000004Fu,0x00040014u,
    0x00810007u,0x000B0041u,0x004E0024u,0x000C0041u,0x00080016u,0x004E0024u,
    0x40000044u,0x0000004Fu,0x00040014u,0x00810007u,0x000B0041u,0x004E0024u,
    0x000C0041u,0x00000045u,0x00800000u,0x0000018Au,0xFFE50015u,0x000000B2u,
    0x10000044u,0x000E0041u,0x000000B2u,0x000000CFu,0x000000E2u,0xFFFFFF20u,
    0x0001002Fu,0x00580007u,0x00030014u,0x000001B9u,0x00010014u,0x0000008Du,
    0x00000044u,0x0000008Au,0x00000170u,0x00010004u,0x20000044u,0x0000004Eu,
    0x00070014u,0x00800007u,0x00030014u,0x10000044u,0x00010041u,0x00020016u,
    0x00000044u,0x00010041u,0x00000008u,0x00000004u,0x000001C5u,0x00010004u,
    0x00020004u,0x10000044u,0x00000050u,0x000000B6u,0x00030004u,0x20000044u,
    0x00000050u,0x000000B6u,0x00050004u,0x00000045u,0x02000000u,0x0000004Bu,
    0x000000B6u,0x00080004u,0x00000045u,0x0000A000u,0x00000050u,0x000000B6u,
    0x00090004u,0x00000045u,0x0000B000u,0x00000050u,0x000000B6u,0x00000045u,
    0x00010000u,0x000000B6u,0x000D0041u,0x00070004u,0xFF7F0017u,0x00150016u,
    0x00140016u,0x000D0008u,0x00000045u,0x00100000u,0x000001DBu,0x000F0016u,
    0x000D0008u,0x08000044u,0x000001DBu,0x000B0016u,0x000D0008u,0x04000044u,
    0x000001DBu,0x00070016u,0x000D0008u,0x02000044u,0x000001DBu,0x00030016u,
    0x000D0008u,0x01000044u,0x000001DBu,0x00040004u,0x10000044u,0x0000004Eu,
    0x00050014u,0x000D0008u,0x00000045u,0x00008000u,0x000001DBu,0x00110016u,
    0x00040004u,0x20000044u,0x0000004Eu,0x00050014u,0x000D0008u,0x00000045u,
    0x00200000u,0x000001DBu,0x00080016u,0x00040004u,0x30000044u,0x0000004Eu,
    0x00040014u,0x000D0008u,0x00000045u,0x04000000u,0x000001DBu,0x000A0004u,
    0x00040014u,0x000A0004u,0x00000174u,0x00010015u,0xFFFC002Bu,0x004D001Cu,
    0x00000004u,0x00000053u,0x00040006u,0x000000B6u,0x00010014u,0xFFF9002Bu,
    0x0000002Fu,0x00580007u,0x00020014u,0x10000044u,0x000001BAu,0x00000002u,
    0x00000001u,0x000000E2u,0xFFFFFD44u,0x00000072u,0x000D0004u,0x000000B1u,
    0x0008DC8Cu,0x000000D9u,0x00000001u,0x0000002Eu,0x00000000u,0x00008000u,
    0x00000000u,0x10000044u,0x00890040u,0xFF500011u,0x00000044u,0x0000008Au,
    0x000B0004u,0x00060014u,0x000B0004u,0x000001C1u,0x000B0004u,0x00000045u,
    0x0044D000u,0x000001E5u,0x00060004u,0x00000044u,0x000000BBu,0x000E0014u,
    0x00060004u,0x00000045u,0x00064000u,0x10000044u,0x00000044u,0x10000044u,
    0x000000B1u,0x0008E660u,0x000000D9u,0x00000005u,0x00000010u,0x00000003u,
    0x00000000u,0x00000000u,0x0000000Cu,0xFFFFFF0Cu,0x00000000u,0x00000044u,
    0x000E0041u,0x000E0004u,0x00020015u,0x000001ABu,0xFFFC002Bu,0x00000002u,
    0x00000001u,0x000000E2u,0xFFFFFC83u,0x00060004u,0x00000044u,0x000000BBu,
    0x00040014u,0x00810007u,0x00000045u,0x0044E000u,0x000001E5u,0x000000B3u,
};

CutsceneTriggerStatus fail(CutsceneTriggerStatus status, std::uint32_t byte,
                          const char* stage, CutsceneTriggerError* error) noexcept {
    if (error) *error = {status, byte, stage};
    return status;
}
void clear_error(CutsceneTriggerError* error) noexcept { if (error) *error = {}; }
std::uint32_t read32(const std::uint8_t* p) noexcept {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}
std::int32_t signed_bits(std::uint32_t bits) noexcept {
    std::int32_t value; std::memcpy(&value, &bits, sizeof(value)); return value;
}
std::int32_t arithmetic_shift12(std::int32_t value) noexcept {
    if (value >= 0) return value / 4096;
    return static_cast<std::int32_t>(-((-std::int64_t(value) + 4095) / 4096));
}
std::int32_t product_q12(std::int32_t a, std::int32_t b) noexcept {
    const auto product = std::int64_t(a) * std::int64_t(b);
    return signed_bits(static_cast<std::uint32_t>(static_cast<std::uint64_t>(product) >> 12));
}
bool entry_equal(const ActorScriptEntry& a, const ActorScriptEntry& b) noexcept {
    return a.script_index == b.script_index && a.word_offset == b.word_offset &&
           a.dpsx_offset == b.dpsx_offset;
}
bool descriptor_equal(const ActorD9Descriptor& a, const ActorD9Descriptor& b) noexcept {
    return a.source_script_index == b.source_script_index && a.instruction_word == b.instruction_word &&
        entry_equal(a.entry, b.entry) && a.parameter_count == b.parameter_count &&
        a.local_count == b.local_count && a.trigger_count_raw == b.trigger_count_raw &&
        a.extra_raw == b.extra_raw && a.collision_words_raw == b.collision_words_raw &&
        a.next_source_word == b.next_source_word &&
        a.parent_stack_values_consumed == b.parent_stack_values_consumed;
}
bool source_level(const CastleHubLevelRecords& level) noexcept {
    if (level.scripts.size() != 64 || level.actors.size() != 120 ||
        level.waypoints.size() != 293 || level.max_actors < 120) return false;
    const auto& script = level.scripts[13];
    if (script.payload.offset != 0x78594 || script.payload.size != sizeof(trigger_words) ||
        script.words.size() != sizeof(trigger_words) / sizeof(trigger_words[0]) ||
        script.payload.offset > level.dpsx.size() ||
        script.payload.size > level.dpsx.size() - script.payload.offset) return false;
    for (std::size_t i = 0; i < script.words.size(); ++i) {
        if (script.words[i] != trigger_words[i] ||
            read32(level.dpsx.data() + script.payload.offset + i * 4) != trigger_words[i]) return false;
    }
    const auto& actor = level.actors[15];
    constexpr std::int32_t parameters[] = {8192,0,0,0,0,0,32,0,0,0,0};
    return actor.script_index == 13 && actor.entry_byte_offset == 0x12C &&
        actor.entry_offset == 0x786C0 && (actor.locals & 0xffffu) == 15 &&
        actor.parameters.size() == std::size(parameters) &&
        std::equal(std::begin(parameters), std::end(parameters), actor.parameters.begin()) &&
        actor.first_waypoint_index == 56 && actor.last_waypoint_index == 60;
}
bool profile_valid(const CutsceneTriggerProfile& profile) noexcept {
    const ActorScriptEntry trigger{13,0x12C/4,0x786C0};
    const ActorScriptEntry order{13,0x158/4,0x786EC};
    const ActorScriptEntry child{44,0x11F0/4,0x8DC8C};
    const auto& d = profile.first_spawn;
    return profile.ready && entry_equal(profile.trigger_entry, trigger) &&
        entry_equal(profile.camera_order_site, order) && profile.continuation_word == 0x34C/4 &&
        d.source_script_index == 13 && d.instruction_word == 0x334/4 && entry_equal(d.entry, child) &&
        d.parameter_count == 1 && d.local_count == 46 && d.trigger_count_raw == 0 &&
        d.extra_raw == 0x8000 && d.collision_words_raw == 0 && d.next_source_word == 0x34C/4 &&
        d.parent_stack_values_consumed == 2;
}
bool camera_profile_valid(const CastleCameraServiceProfile& camera) noexcept {
    return camera.ready && camera.camera_entry.script_index == 53 &&
        camera.camera_entry.word_offset == 0x13D0/4 && camera.camera_entry.dpsx_offset == 0x92CD0 &&
        camera.camera_bind_word == 0x13DC/4 && camera.camera_order_word == 0x13E0/4 &&
        camera.root_entry.script_index == 11 && camera.root_entry.word_offset == 0x2F04/4 &&
        camera.root_entry.dpsx_offset == 0x738A8 && camera.root_bind_word == 0x3154/4 &&
        camera.player_bind_word == 0x3150/4;
}
bool actor_valid(const CutsceneTriggerProfile& profile, const ActorInstance& actor) noexcept {
    return actor.actor_id == 15 && entry_equal(actor.entry, profile.trigger_entry);
}
bool reset_waypoints_valid(const CastleHubLevelRecords& level, const ActorWaypointLinks& links) noexcept {
    if (links.first != 56 || links.last != 60) return false;
    for (std::int32_t i = links.first; i <= links.last; ++i) {
        if (static_cast<std::size_t>(i) >= level.waypoints.size()) return false;
        const auto& point = level.waypoints[static_cast<std::size_t>(i)];
        const auto expected_next = i < links.last ? i + 1 : -1;
        if (point.next_index != expected_next || point.offset > level.dpsx.size() ||
            point.raw.size() > level.dpsx.size() - point.offset ||
            !std::equal(point.raw.begin(), point.raw.end(), level.dpsx.begin() + point.offset)) return false;
    }
    return true;
}
std::uint32_t packed_flags(const std::vector<std::int32_t>& locals, std::int32_t local1) noexcept {
    // Original50 uses right>>12 as a masked MIPS shift count:1/2/10/11.
    auto flags = std::uint32_t(local1) | (std::uint32_t(locals[2]) << 1) |
        (std::uint32_t(locals[3]) << 2) | std::uint32_t(product_q12(locals[5], 0x02000000)) |
        (std::uint32_t(locals[8]) << 10) | (std::uint32_t(locals[9]) << 11) | 0x10000u;
    switch (locals[7]) {
    case 0x1000: flags |= 0x100000; break;
    case 0x2000: flags |= 0x800; break;
    case 0x3000: flags |= 0x400; break;
    case 0x4000: flags |= 0x200; break;
    case 0x5000: flags |= 0x100; break;
    default: break; // actual0 jumps210->264; unmatched cases use20C->264
    }
    if (locals[4] == 0x1000) flags |= 0x8000;
    else if (locals[4] == 0x2000) flags |= 0x200000;
    else if (locals[4] == 0x3000) flags |= 0x04000000;
    return flags;
}
CutsceneTriggerResult result(CutsceneTriggerStatus status, std::uint32_t byte,
                            CutsceneTriggerError* error, const char* detail = "") noexcept {
    CutsceneTriggerResult out; out.status = status; out.source_byte = byte;
    if (*detail) fail(status, byte, detail, error); else clear_error(error);
    return out;
}
} // namespace

CutsceneTriggerStatus prepare_cutscene_trigger(const std::filesystem::path& path,
    const CastleHubLevelRecords& level, const CastleCameraServiceProfile& camera,
    CutsceneTriggerProfile& output, CutsceneTriggerError* error) noexcept {
    if (!camera_profile_valid(camera)) return fail(CutsceneTriggerStatus::InvalidProfile, 0x158, "camera_profile", error);
    if (!source_level(level)) return fail(CutsceneTriggerStatus::UnsupportedSource, 0x12C, "script13_source", error);
    try {
        std::ifstream stream(path, std::ios::binary | std::ios::ate);
        if (!stream) return fail(CutsceneTriggerStatus::IoFailure, 0, "original_open", error);
        const auto size = stream.tellg();
        if (size < 0x800 || size > 1024 * 1024)
            return fail(CutsceneTriggerStatus::UnsupportedSource, 0, "original_extent", error);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
        stream.seekg(0);
        if (!stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
            return fail(CutsceneTriggerStatus::IoFailure, 0, "original_read", error);
        if (std::memcmp(bytes.data(), "PS-X EXE", 8) || read32(bytes.data()+0x18) != 0x10000 ||
            read32(bytes.data()+0x1C) != 0x69000 || bytes.size() != 0x800+0x69000)
            return fail(CutsceneTriggerStatus::UnsupportedSource, 0, "original_header", error);
        for (const auto& check : code_words) {
            const auto at = std::size_t(0x800) + check.address - 0x10000;
            if (at > bytes.size() || bytes.size()-at < 4 || read32(bytes.data()+at) != check.word)
                return fail(CutsceneTriggerStatus::UnsupportedSource, check.address, "original_word", error);
        }
        CutsceneTriggerProfile candidate;
        candidate.trigger_entry = {13,0x12C/4,0x786C0};
        candidate.camera_order_site = {13,0x158/4,0x786EC};
        ActorInstantiationError decoded;
        if (decode_actor_d9(level,13,0x334/4,0x8DC8C,candidate.first_spawn,&decoded) != ActorInstantiationStatus::Ok)
            return fail(CutsceneTriggerStatus::UnsupportedSource,0x334,"first_d9",error);
        candidate.continuation_word = 0x34C/4; candidate.ready = true;
        if (!profile_valid(candidate)) return fail(CutsceneTriggerStatus::UnsupportedSource,0x334,"first_d9_shape",error);
        output = candidate; clear_error(error); return CutsceneTriggerStatus::Ok;
    } catch (const std::bad_alloc&) { return fail(CutsceneTriggerStatus::AllocationFailure,0,"allocation",error); }
      catch (...) { return fail(CutsceneTriggerStatus::IoFailure,0,"original_filesystem",error); }
}

CutsceneTriggerStatus initialize_cutscene_level_context(const CutsceneTriggerProfile& profile,
    std::uint32_t episode, gp::Globals& globals, CutsceneLevelContext& output,
    CutsceneTriggerError* error) noexcept {
    if (!profile_valid(profile)) return fail(CutsceneTriggerStatus::InvalidProfile,0,"profile",error);
    if (output.ready || episode > 255) return fail(CutsceneTriggerStatus::InvalidContext,0,"level_context",error);
    globals.values.fill(0); output.ready = true; output.saved_episode = static_cast<std::uint8_t>(episode);
    clear_error(error); return CutsceneTriggerStatus::Ok;
}

CutsceneTriggerStatus initialize_cutscene_trigger_state(const CutsceneTriggerProfile& profile,
    const ActorInstance& actor, CutsceneTriggerState& output, CutsceneTriggerError* error) noexcept {
    if (!profile_valid(profile)) return fail(CutsceneTriggerStatus::InvalidProfile,0,"profile",error);
    if (!actor_valid(profile,actor)) return fail(CutsceneTriggerStatus::InvalidActor,0x12C,"actor15_entry",error);
    if (actor.locals.size()!=15) return fail(CutsceneTriggerStatus::InvalidLocals,0x12C,"constructor_locals",error);
    if (output.initialized) return fail(CutsceneTriggerStatus::InvalidState,0x12C,"already_initialized",error);
    CutsceneTriggerState state; state.initialized = true; state.actor_id = actor.actor_id;
    state.source_word = profile.trigger_entry.word_offset; // constructor349B0 C2=0
    output = state; clear_error(error); return CutsceneTriggerStatus::Ok;
}

CutsceneTriggerResult advance_cutscene_trigger(const CutsceneTriggerProfile& profile,
    const CastleHubLevelRecords& level, ActorInstance& actor, CutsceneTriggerState& state,
    const CutsceneLevelContext& context, const gp::Globals& globals,
    gp::ProgressState& progress, gp::ProgressAllocation& allocation,
    std::uint64_t quantum, const CameraServiceBindings& bindings,
    const CameraServiceCallResult* order, const CutscenePlayerObservation& player,
    CutsceneTriggerError* error) noexcept {
    if (!profile_valid(profile)) return result(CutsceneTriggerStatus::InvalidProfile,0,error,"profile");
    if (!source_level(level)) return result(CutsceneTriggerStatus::UnsupportedSource,0x12C,error,"script13_source");
    if (!state.initialized || state.actor_id!=actor.actor_id)
        return result(CutsceneTriggerStatus::InvalidState,0x12C,error,"actor_state");
    if (!actor_valid(profile,actor)) return result(CutsceneTriggerStatus::InvalidActor,0x12C,error,"actor15_entry");
    if (actor.locals.size()!=15) return result(CutsceneTriggerStatus::InvalidLocals,0x12C,error,"locals_extent");
    if (!context.ready || (state.phase!=CutsceneTriggerPhase::Constructed && state.saved_episode!=context.saved_episode))
        return result(CutsceneTriggerStatus::InvalidContext,0,error,"selected_level_context");
    if (state.phase!=CutsceneTriggerPhase::Constructed && quantum<state.last_quantum)
        return result(CutsceneTriggerStatus::InvalidQuantum,state.source_word*4,error,"quantum_regressed");
    if (state.phase==CutsceneTriggerPhase::Requested)
        return result(CutsceneTriggerStatus::ContinuationUnsupported,0x34C,error);
    if (state.phase==CutsceneTriggerPhase::Stopped)
        return result(CutsceneTriggerStatus::AlreadyPlayed,0x14C,error);

    if (state.phase==CutsceneTriggerPhase::Constructed) {
        if (state.source_word!=0x12C/4 || state.persistent_bit!=0 || order)
            return result(CutsceneTriggerStatus::InvalidState,0x12C,error,"fresh_constructor_state");
        auto next = state; auto p = progress; auto cursor = allocation;
        next.saved_episode = context.saved_episode;
        bool played = false;
        if (context.saved_episode) {
            if (!p.ready || !cursor.ready) return result(CutsceneTriggerStatus::MissingProgress,0x144,error,"progress_context");
            std::int32_t id = 0;
            if (!gp::allocate_progress_bit(p,cursor,id) || id<=0 || id>65535)
                return result(CutsceneTriggerStatus::AllocationLimit,0x144,error,"c2_allocation");
            next.persistent_bit = static_cast<std::uint16_t>(id);
            if (!gp::progress_bit(p,id,played))
                return result(CutsceneTriggerStatus::InvalidProgressId,0x144,error,"c2_bit");
        }
        next.last_quantum = quantum;
        actor.flags_a0 |= 0x10000;
        if (context.saved_episode) { progress = p; allocation = cursor; }
        if (played) {
            actor.flags_9c |= 6; next.phase = CutsceneTriggerPhase::Stopped; next.source_word = 0x150/4;
            state = next; return result(CutsceneTriggerStatus::AlreadyPlayed,0x14C,error);
        }
        actor.wait = 0; actor.flags_9c |= 2;
        next.zero_wait_quantum = quantum; next.source_word = 0x158/4; next.phase = CutsceneTriggerPhase::ZeroWait;
        next.yielded_at_last_quantum = true;
        state = next; return result(CutsceneTriggerStatus::YieldedZeroWait,0x154,error);
    }

    if (state.phase==CutsceneTriggerPhase::ZeroWait && quantum==state.zero_wait_quantum) {
        if (order) return result(CutsceneTriggerStatus::InvalidCameraCall,0x158,error,"before_zero_wait_completed");
        return result(CutsceneTriggerStatus::YieldedZeroWait,0x154,error);
    }
    if (state.phase!=CutsceneTriggerPhase::ZeroWait && state.yielded_at_last_quantum && quantum==state.last_quantum)
        return result(CutsceneTriggerStatus::AwaitingNextQuantum,state.source_word*4,error);
    if (state.phase==CutsceneTriggerPhase::ZeroWait || state.phase==CutsceneTriggerPhase::CameraOrder) {
        if (state.source_word!=0x158/4) return result(CutsceneTriggerStatus::InvalidState,0x158,error,"camera_phase_cursor");
        if (!order) {
            state.phase = CutsceneTriggerPhase::CameraOrder; state.last_quantum = quantum;
            state.yielded_at_last_quantum = false;
            auto out = result(CutsceneTriggerStatus::AwaitingCameraOrder,0x158,error);
            out.camera_order_required = true; out.camera_order_site = profile.camera_order_site; return out;
        }
        if (order->caller_actor_id!=actor.actor_id || order->bound)
            return result(CutsceneTriggerStatus::InvalidCameraCall,0x158,error,"camera_call_identity");
        if (order->status==CameraServiceStatus::RetryTargetMissing) {
            if (!order->retry || order->reordered || order->resume_word!=0x158/4 ||
                order->target_actor_id!=-1 || bindings.camera_actor_id!=-1)
                return result(CutsceneTriggerStatus::InvalidCameraCall,0x158,error,"camera_retry_shape");
            actor.flags_9c |= 2; state.phase = CutsceneTriggerPhase::CameraOrder; state.last_quantum = quantum;
            state.yielded_at_last_quantum = true;
            auto out = result(CutsceneTriggerStatus::RetryCameraMissing,0x158,error);
            out.camera_order_required = true; out.camera_order_site = profile.camera_order_site; return out;
        }
        if (order->status!=CameraServiceStatus::Ok)
            return result(CutsceneTriggerStatus::CameraServiceRefused,0x158,error,"camera_service_refusal");
        if (!order->reordered || order->retry || order->resume_word!=0x15C/4 ||
            bindings.camera_actor_id<0 || bindings.camera_actor_id==actor.actor_id ||
            order->target_actor_id!=bindings.camera_actor_id || actor.next_actor_id!=bindings.camera_actor_id)
            return result(CutsceneTriggerStatus::InvalidCameraCall,0x158,error,"camera_order_not_admitted");
        const auto local1 = actor.locals[1]==0x2000 ? 0 : actor.locals[1]; // field128 is original literal0
        const auto radius = product_q12(actor.locals[0],actor.locals[0]);
        const auto flags = packed_flags(actor.locals,local1);
        actor.locals[0] = radius; actor.locals[1] = local1; actor.locals[13] = signed_bits(flags);
        actor.flags_9c &= ~std::uint32_t{2};
        state.phase = CutsceneTriggerPhase::Active; state.source_word = 0x2CC/4; state.last_quantum = quantum;
        state.yielded_at_last_quantum = false;
    } else if (order) return result(CutsceneTriggerStatus::InvalidCameraCall,state.source_word*4,error,"camera_call_already_consumed");

    if (state.phase!=CutsceneTriggerPhase::Active ||
        (state.source_word!=0x2CC/4 && state.source_word!=0x2D4/4 && state.source_word!=0x2E4/4))
        return result(CutsceneTriggerStatus::InvalidState,state.source_word*4,error,"active_phase");
    // Source2CC tests whether to enter2D4 only once. A2B radius/global
    // yield resumes2E4, so it must not re-enter an already passed start gate.
    if (state.source_word==0x2CC/4 && !actor.locals[10]) state.source_word=0x2E4/4;
    if (state.source_word!=0x2E4/4) {
        const auto id = arithmetic_shift12(actor.locals[10]); bool started = false;
        if (!progress.ready) return result(CutsceneTriggerStatus::MissingProgress,0x2D4,error,"start_bit_context");
        if (!gp::progress_bit(progress,id,started))
            return result(CutsceneTriggerStatus::InvalidProgressId,0x2D4,error,"start_bit_id");
        if (!started) {
            state.source_word=0x2D4/4;state.last_quantum=quantum;state.yielded_at_last_quantum=true;actor.flags_9c|=2;
            return result(CutsceneTriggerStatus::WaitingStartBit,0x2D4,error);
        }
        state.source_word=0x2E4/4;
    }
    if (!player.available) return result(CutsceneTriggerStatus::MissingPlayer,0x2E4,error,"other_player_observation");
    auto out = result(CutsceneTriggerStatus::Ok,0x2E4,error);
    out.squared_distance = gp::squared_distance_q12(player.position_q12,actor.pose.position);
    out.squared_threshold = actor.locals[0]; out.global4 = globals.values[4];
    if (out.squared_distance>out.squared_threshold || out.global4!=0) {
        out.status = out.squared_distance>out.squared_threshold ? CutsceneTriggerStatus::OutsideRadius : CutsceneTriggerStatus::Global4Busy;
        out.source_byte = out.status==CutsceneTriggerStatus::OutsideRadius ? 0x2EC : 0x2F0;
        state.source_word=0x2E4/4;state.last_quantum=quantum;state.yielded_at_last_quantum=true;actor.flags_9c|=2;return out;
    }
    if (context.saved_episode && (!progress.ready || state.persistent_bit==0))
        return result(CutsceneTriggerStatus::MissingProgress,0x310,error,"c2_mark_context");
    if (!reset_waypoints_valid(level,actor.waypoints))
        return result(CutsceneTriggerStatus::InvalidWaypoint,0x324,error,"first_waypoint_chain");
    ActorD9Descriptor checked;
    if (decode_actor_d9(level,13,0x334/4,0x8DC8C,checked)!=ActorInstantiationStatus::Ok ||
        !descriptor_equal(checked,profile.first_spawn))
        return result(CutsceneTriggerStatus::UnsupportedSource,0x334,error,"first_d9_changed");
    if (context.saved_episode) {
        bool current=false;
        if (!gp::progress_bit(progress,state.persistent_bit,current))
            return result(CutsceneTriggerStatus::InvalidProgressId,0x310,error,"c2_mark_id");
        gp::set_progress_bit(progress,state.persistent_bit,true);
    }
    actor.flags_a0 &= ~std::uint32_t{0x10000}; actor.flags_9c &= ~std::uint32_t{2};
    actor.waypoints.current = actor.waypoints.first;
    out.spawn.descriptor = checked;
    out.spawn.parent.available = true; out.spawn.parent.actor_id = actor.actor_id;
    out.spawn.parent.next_actor_id = actor.next_actor_id; out.spawn.parent.flags_a0 = actor.flags_a0;
    out.spawn.parent.pose = actor.pose; out.spawn.parent.waypoints = actor.waypoints;
    out.spawn.parameters[0] = actor.locals[13]; out.spawn_ready = true;
    out.status = CutsceneTriggerStatus::SpawnRequested; out.source_byte = 0x334;
    state.phase = CutsceneTriggerPhase::Requested; state.source_word = profile.continuation_word; state.last_quantum = quantum;
    state.yielded_at_last_quantum = false;
    return out;
}
} // namespace hp1native
