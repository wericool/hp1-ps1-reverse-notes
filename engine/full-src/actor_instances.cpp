#include "actor_instances.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <new>

namespace hp1native {
namespace {
ActorInstantiationStatus fail(ActorInstantiationStatus status, const char* stage,
                              std::uint32_t offset, ActorInstantiationError* error) {
    if (error) *error = {status, offset, stage};
    return status;
}
void success(ActorInstantiationError* error) { if (error) *error = {}; }
std::uint32_t read32(const std::vector<std::uint8_t>& bytes, std::size_t offset) {
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8) |
           (std::uint32_t(bytes[offset + 2]) << 16) | (std::uint32_t(bytes[offset + 3]) << 24);
}
bool range(const CastleHubLevelRecords& level, std::uint32_t offset, std::uint32_t size) {
    return offset <= level.dpsx.size() && size <= level.dpsx.size() - offset;
}
// r69: this replaced a whole-map equality gate (scripts==64, models==33,
// animations==119, actors==120, waypoints==293, max_actors>=120).  Measured over
// the 61 shipped maps, the most-holding of those equalities holds TWICE and the
// rest ONCE, so they were T1L1M001's OWN counts, not a rule.  The original has no
// such comparison: it reads every pool size from the map's own header (level+8
// normal actors, level+0x34 special capacity), allocates exactly those counts and
// loops exactly those counts (0x36CDC; the 0x400 map-record skip loop is 0x36B5C),
// and sizes the descriptor/word copies from the record's own fields.  What is kept
// here is only what THIS module needs from ANY map, and each refusal keeps a NAME.
// Nothing is weakened: every structural check in the consumers (script_valid,
// overlapping_scripts, d9_word, script_word_copy, model/animation extents, waypoint
// chain) is still exact and still driven by the map's own bytes.
enum class ActorLevelSupport { Resolvable, LevelBytesAbsent };
const char* level_support_stage(ActorLevelSupport support) {
    return support == ActorLevelSupport::LevelBytesAbsent ? "level_bytes_absent" : "supported_level";
}
bool supported_level(const CastleHubLevelRecords& level, const char** stage) {
    if (!level.dpsx.empty()) return true;
    if (stage) *stage = level_support_stage(ActorLevelSupport::LevelBytesAbsent);
    return false;
}
bool script_valid(const CastleHubLevelRecords& level, const LevelScriptRecord& script) {
    return script.payload.size != 0 && !(script.payload.size & 3) &&
           script.words.size() == script.payload.size / 4 &&
           range(level, script.payload.offset, script.payload.size);
}
bool entry_equal(const ActorScriptEntry& a, const ActorScriptEntry& b) {
    return a.script_index == b.script_index && a.word_offset == b.word_offset && a.dpsx_offset == b.dpsx_offset;
}
bool descriptor_equal(const ActorD9Descriptor& a, const ActorD9Descriptor& b) {
    return a.source_script_index == b.source_script_index && a.instruction_word == b.instruction_word &&
           entry_equal(a.entry, b.entry) && a.parameter_count == b.parameter_count &&
           a.local_count == b.local_count && a.trigger_count_raw == b.trigger_count_raw &&
           a.extra_raw == b.extra_raw && a.collision_words_raw == b.collision_words_raw &&
           a.next_source_word == b.next_source_word && a.parent_stack_values_consumed == b.parent_stack_values_consumed;
}
bool valid_waypoints(const CastleHubLevelRecords& level, const ActorWaypointLinks& links) {
    if (links.first == -1) return links.last == -1 && links.current == -1;
    if (links.first < 0 || links.last < 0 || links.current < 0 ||
        std::size_t(links.first) >= level.waypoints.size() ||
        std::size_t(links.last) >= level.waypoints.size() ||
        std::size_t(links.current) >= level.waypoints.size()) return false;
    std::int32_t cursor = links.first;
    bool current_found = false;
    for (std::size_t visits = 0; visits < level.waypoints.size(); ++visits) {
        if (cursor < 0 || std::size_t(cursor) >= level.waypoints.size()) return false;
        current_found = current_found || cursor == links.current;
        const auto next = level.waypoints[std::size_t(cursor)].next_index;
        if (next == -1) return current_found && cursor == links.last;
        cursor = next;
    }
    return false;
}
// Source inputs from original EURO1.GAM, not generated C. Guard all of the
// descriptor+parameter-order bodies, and the important constructor branches.
struct CodeWord { std::uint32_t address, word; };
constexpr CodeWord source_words[] = {
    {0x6b33c,0x0003e314},{0x3e230,0xaca40000},{0x3e244,0xaca30004},
    {0x3e254,0xacc30000},{0x3e268,0xaca30008},{0x3e27c,0xaca3000c},
    {0x3e290,0xaca30010},{0x3e29c,0xa0a20016},{0x3e2a0,0xa0a00017},{0x3e2a8,0xaca00018},
    {0x3e334,0x2462fffc},{0x3e338,0xae020004},{0x3e33c,0x8c71fffc},
    {0x3e340,0x0c00f88c},{0x3e34c,0x26050024},{0x3e350,0x8fa70038},
    {0x3e354,0x24020001},{0x3e358,0xa7a2002c},{0x3e360,0xafa20010},
    {0x3e364,0x0c00d1ac},{0x3e368,0x02203021},
    {0x346e4,0x96420014},{0x346ec,0x10430009},{0x346f4,0x8e420018},
    {0x347ac,0x94420008},{0x347b4,0x0082102a},{0x347c4,0x8c428a38},
    {0x3480c,0x8c8200a0},{0x34820,0xac9000dc},{0x34830,0xae060000},
    {0x3484c,0x260200e8},{0x34850,0xae0200e4},{0x3485c,0xa60000ee},{0x34860,0xa462000c},
    {0x3486c,0xac440010},{0x34878,0xa4400026},{0x34884,0xac430028},{0x34890,0xa040001e},
    {0x348a4,0xae00015c},{0x348b8,0xae0000dc},{0x348c0,0xae000160},
    {0x348ac,0xae00009c},{0x348b0,0xae0000a0},{0x348e0,0xae0200d8},
    {0x34920,0xae0000c8},{0x34924,0xae0000cc},{0x34928,0xae000138},
    {0x3492c,0xa6020140},{0x34930,0xae000144},{0x34938,0xae040148},
    {0x349e0,0x92420008},{0x349e8,0xa20200ae},{0x349f8,0x00021080},{0x34a00,0x00022082},
    {0x34a1c,0x24420014},{0x34a24,0x02828821},{0x34a2c,0x0c010a80},
    {0x34a78,0xae020004},{0x34a80,0x24630050},{0x34a88,0xae0300a8},
    {0x34ab0,0x8e470004},{0x34ac0,0x8e430000},{0x34ac4,0x24a50001},
    {0x34ac8,0x8c640004},{0x34acc,0x8e060008},{0x34ad0,0x2482fffc},
    {0x34ad4,0xac620004},{0x34ad8,0x00e51023},{0x34adc,0x00021080},
    {0x34ae0,0x8c83fffc},{0x34ae4,0x00461021},{0x34ae8,0xac430000},
    {0x34aec,0x8e470004},{0x34af4,0x00a7102b},{0x34af8,0x1440fff1},
    {0x34b10,0xae020014},{0x34b24,0xae020018},{0x34b38,0xae02001c},
    {0x34b4c,0xae080024},{0x34b58,0xae0b0030},{0x34b6c,0xae080034},{0x34b78,0xae0b0040},
    {0x34b8c,0xae080044},{0x34bb8,0xae0b0060},{0x34bbc,0x0c00ed89},{0x34bcc,0xa60000ac},
    {0x34c38,0x00000000},{0x34c3c,0x14820015},{0x34c4c,0xae020010},
    {0x34c60,0xae02000c},{0x34c7c,0xac500010},{0x34c88,0xac30b590},{0x34c90,0xac50000c},
    {0x3b63c,0xac820090},{0x3b648,0xac860084},{0x3b654,0xac88008c},
    {0x36c58,0x86220000},{0x36c60,0x00021300},{0x36c70,0x00021300},{0x36c80,0x00021300},
    {0x42a04,0xafb10014},{0x42a28,0x0c017ef2},{0x42a2c,0x00113080}
    ,{0x36bb4,0x30420400},{0x36bb8,0x14400038},{0x36bc8,0xafa20020}
    ,{0x36bf0,0xafa2001c},{0x36c10,0xafa20024},{0x36c1c,0xafa20028}
    ,{0x36c20,0x92020026},{0x36c28,0xa3a2002e},{0x36c2c,0x92020027}
    ,{0x36c34,0xa3a2002f},{0x36c88,0x9607000c},{0x36c94,0x0c00d1ac}
    ,{0x34704,0x94420026},{0x34840,0xae00009c},{0x34848,0xae0200a0}
    ,{0x3498c,0x9442003c},{0x349bc,0xa20200c0},{0x349dc,0xa20300c1}
};
} // namespace

ActorInstantiationStatus load_actor_instantiation_profile(const std::filesystem::path& path,
    ActorInstantiationProfile& output, ActorInstantiationError* error) noexcept {
    try {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) return fail(ActorInstantiationStatus::IoFailure, "open", 0, error);
        const auto length = input.tellg();
        if (length < 2048 || length > 1024 * 1024)
            return fail(ActorInstantiationStatus::UnsupportedSource, "source_size", 0, error);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
        input.seekg(0);
        if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
            return fail(ActorInstantiationStatus::IoFailure, "read", 0, error);
        const std::array<std::uint8_t, 8> magic{{'P','S','-','X',' ','E','X','E'}};
        if (!std::equal(magic.begin(), magic.end(), bytes.begin()) || read32(bytes, 0x18) != 0x10000)
            return fail(ActorInstantiationStatus::UnsupportedSource, "ps_x_exe", 0, error);
        for (const auto& word : source_words) {
            const std::size_t offset = 2048u + word.address - 0x10000u;
            if (offset > bytes.size() || bytes.size() - offset < 4 || read32(bytes, offset) != word.word)
                return fail(ActorInstantiationStatus::UnsupportedSource, "original_code_word", word.address, error);
        }
        output.ready = true; success(error); return ActorInstantiationStatus::Ok;
    } catch (const std::bad_alloc&) { return fail(ActorInstantiationStatus::AllocationFailure, "allocation", 0, error); }
      catch (...) { return fail(ActorInstantiationStatus::IoFailure, "filesystem", 0, error); }
}

ActorInstantiationStatus resolve_actor_script_entry(const CastleHubLevelRecords& level,
    std::uint32_t offset, ActorScriptEntry& output, ActorInstantiationError* error) noexcept {
    const char* gate = nullptr;
    if (!supported_level(level, &gate)) return fail(ActorInstantiationStatus::InvalidLevel, gate, offset, error);
    if (level.scripts.empty())
        return fail(ActorInstantiationStatus::InvalidLevel, "level_script_table_absent", offset, error);
    if (offset & 3) return fail(ActorInstantiationStatus::InvalidEntry, "unaligned_entry", offset, error);
    bool found = false; ActorScriptEntry candidate;
    for (std::size_t index = 0; index < level.scripts.size(); ++index) {
        const auto& script = level.scripts[index];
        if (!script_valid(level, script)) return fail(ActorInstantiationStatus::InvalidLevel, "script_extent", script.payload.offset, error);
        if (offset >= script.payload.offset && offset - script.payload.offset < script.payload.size) {
            if (found) return fail(ActorInstantiationStatus::InvalidLevel, "overlapping_scripts", offset, error);
            candidate = {static_cast<std::uint32_t>(index), (offset - script.payload.offset) / 4, offset}; found = true;
        }
    }
    if (!found) return fail(ActorInstantiationStatus::InvalidEntry, "script_entry", offset, error);
    output = candidate; success(error); return ActorInstantiationStatus::Ok;
}

ActorInstantiationStatus resolve_actor_resource_reference(const CastleHubLevelRecords& level,
    ActorResourceReference::Kind kind, std::uint32_t offset,
    ActorResourceReference& output, ActorInstantiationError* error) noexcept {
    const char* gate = nullptr;
    if (!supported_level(level, &gate)) return fail(ActorInstantiationStatus::InvalidLevel, gate, offset, error);
    if (kind == ActorResourceReference::Kind::Model) {
        for (std::size_t i = 0; i < level.models.size(); ++i) {
            const auto& record = level.models[i];
            if (record.header.offset == offset && record.header.size == 104 && range(level, offset, 104)) {
                output = {kind, static_cast<std::uint32_t>(i), offset}; success(error); return ActorInstantiationStatus::Ok;
            }
        }
    } else if (kind == ActorResourceReference::Kind::Animation) {
        for (std::size_t i = 0; i < level.animations.size(); ++i) {
            const auto& record = level.animations[i];
            if (record.entire.offset == offset && record.entire.size >= 48 && range(level, offset, record.entire.size)) {
                output = {kind, static_cast<std::uint32_t>(i), offset}; success(error); return ActorInstantiationStatus::Ok;
            }
        }
    }
    return fail(ActorInstantiationStatus::InvalidResource, "resource_header", offset, error);
}

ActorInstantiationStatus decode_actor_d9(const CastleHubLevelRecords& level,
    std::uint32_t script_index, std::uint32_t instruction_word, std::uint32_t entry_offset,
    ActorD9Descriptor& output, ActorInstantiationError* error) noexcept {
    return decode_actor_spawn(level, script_index, instruction_word, entry_offset, 0xd9, output, error);
}

ActorInstantiationStatus decode_actor_spawn(const CastleHubLevelRecords& level,
    std::uint32_t script_index, std::uint32_t instruction_word, std::uint32_t entry_offset, std::uint32_t opcode,
    ActorD9Descriptor& output, ActorInstantiationError* error) noexcept {
    const char* gate = nullptr;
    if (!supported_level(level, &gate))
        return fail(ActorInstantiationStatus::InvalidLevel, gate, script_index, error);
    if (script_index >= level.scripts.size())
        return fail(ActorInstantiationStatus::InvalidLevel, "source_script", script_index, error);
    const auto& script = level.scripts[script_index];
    if (!script_valid(level, script)) return fail(ActorInstantiationStatus::InvalidLevel, "script_extent", script.payload.offset, error);
    if (instruction_word > script.words.size() || script.words.size() - instruction_word < 6)
        return fail(ActorInstantiationStatus::TruncatedDescriptor, "inline_words", script.payload.offset, error);
    const auto source_offset = script.payload.offset + instruction_word * 4;
    if ((opcode != 0xd9 && opcode != 0x93 && opcode != 0x1e8) || script.words[instruction_word] != opcode)
        return fail(ActorInstantiationStatus::UnsupportedOpcode, "d9_word", source_offset, error);
    for (std::uint32_t n = 0; n < 6; ++n)
        if (script.words[instruction_word + n] != read32(level.dpsx, source_offset + n * 4))
            return fail(ActorInstantiationStatus::InvalidLevel, "script_word_copy", source_offset + n * 4, error);
    ActorD9Descriptor candidate;
    candidate.source_script_index = script_index; candidate.instruction_word = instruction_word;
    candidate.opcode = opcode; candidate.placement = std::uint16_t(opcode == 0x93 ? 0 : opcode == 0x1e8 ? 2 : 1);
    const auto status = resolve_actor_script_entry(level, entry_offset, candidate.entry, error);
    if (status != ActorInstantiationStatus::Ok) return status;
    candidate.parameter_count = script.words[instruction_word + 1];
    candidate.local_count = script.words[instruction_word + 2];
    candidate.trigger_count_raw = script.words[instruction_word + 3];
    candidate.extra_raw = script.words[instruction_word + 4];
    candidate.collision_words_raw = script.words[instruction_word + 5];
    if (candidate.parameter_count > candidate.local_count)
        return fail(ActorInstantiationStatus::InvalidDescriptor, "parameter_local_extent", source_offset, error);
    if (candidate.local_count > max_instance_locals ||
        (candidate.collision_words_raw & 0x3fffffffu) > max_instance_extra_words)
        return fail(ActorInstantiationStatus::UnsupportedStorage, "native_storage_limit", source_offset, error);
    candidate.next_source_word = instruction_word + 6;
    candidate.parent_stack_values_consumed = candidate.parameter_count + 1;
    output = candidate; success(error); return ActorInstantiationStatus::Ok;
}

ActorInstantiationStatus instantiate_actor_d9(const ActorInstantiationProfile& profile,
    const CastleHubLevelRecords& level, const ActorD9Descriptor& descriptor, const ActorParentSnapshot& parent,
    const std::int32_t* parameters, std::size_t parameter_count, const ActorInstantiationCapacity& capacity,
    ActorInstance& output, ActorD9LinkEffects& effects, ActorInstantiationError* error) noexcept {
    if (!profile.ready) return fail(ActorInstantiationStatus::UnsupportedSource, "source_not_qualified", 0, error);
    ActorD9Descriptor checked;
    const auto decoded = decode_actor_d9(level, descriptor.source_script_index, descriptor.instruction_word,
                                        descriptor.entry.dpsx_offset, checked, error);
    if (decoded != ActorInstantiationStatus::Ok) return decoded;
    if (!descriptor_equal(descriptor, checked))
        return fail(ActorInstantiationStatus::InvalidDescriptor, "descriptor_changed", descriptor.entry.dpsx_offset, error);
    const auto handles = capacity.normal_handle_capacity ? capacity.normal_handle_capacity : level.max_actors;
    if (std::uint64_t(handles) > std::uint64_t(level.actors.size()) + level.max_actors)
        return fail(ActorInstantiationStatus::ActorCapacity, "native_handle_bounds", 0, error);
    if (!parent.available || parent.actor_id < 0 || parent.next_actor_id < -1 ||
        std::uint32_t(parent.actor_id) >= handles ||
        (parent.next_actor_id >= 0 && std::uint32_t(parent.next_actor_id) >= handles) ||
        parent.next_actor_id == parent.actor_id)
        return fail(ActorInstantiationStatus::InvalidParent, "live_parent", 0, error);
    if (!valid_waypoints(level, parent.waypoints))
        return fail(ActorInstantiationStatus::InvalidWaypoint, "parent_waypoint_chain", 0, error);
    if (parameter_count != descriptor.parameter_count || (parameter_count && !parameters))
        return fail(ActorInstantiationStatus::InvalidParameters, "parameter_count", 0, error);
    if (!capacity.free_slot_available || capacity.active_actor_count == 0 ||
        capacity.active_actor_count >= level.max_actors || capacity.new_actor_id < 0 ||
        std::uint32_t(capacity.new_actor_id) >= handles || capacity.new_actor_id == parent.actor_id ||
        capacity.new_actor_id == parent.next_actor_id)
        return fail(ActorInstantiationStatus::ActorCapacity, "normal_actor_pool", 0, error);
    const auto triggers = descriptor.trigger_count_raw & 255u;
    const auto extra = descriptor.collision_words_raw & 0x3fffffffu;
    const auto words = descriptor.local_count + instance_stack_words + triggers * 4 + extra;
    if (capacity.available_storage_words < words)
        return fail(ActorInstantiationStatus::StorageCapacity, "local_pool_words", words, error);
    try {
        ActorInstance candidate;
        candidate.stream_selector_fields_known=true;
        candidate.actor_id = capacity.new_actor_id; candidate.parent_actor_id = parent.actor_id;
        candidate.collision_context={ActorCollisionContextBinding::Kind::OwnPrimaryCollision,candidate.actor_id,1};
        candidate.previous_actor_id = parent.actor_id; candidate.next_actor_id = parent.next_actor_id;
        candidate.entry = descriptor.entry; candidate.pose = candidate.previous_pose = parent.pose;
        candidate.backup_pose = {parent.pose.angles_q12, parent.pose.position};
        candidate.waypoints = parent.waypoints; candidate.animation_waypoint = parent.waypoints.current;
        candidate.locals.resize(descriptor.local_count, 0);
        if (parameter_count) std::copy_n(parameters, parameter_count, candidate.locals.begin());
        candidate.triggers.resize(triggers); candidate.collision_extra_words.resize(extra, 0);
        candidate.allocation_word_count = words; candidate.opaque_extra_raw = descriptor.extra_raw;
        candidate.trigger_count_raw = descriptor.trigger_count_raw;
        candidate.collision_words_raw = descriptor.collision_words_raw;
        candidate.collision_extra_descriptor_present = descriptor.collision_words_raw != 0;
        const ActorD9LinkEffects links{parent.actor_id, parent.next_actor_id, (parent.flags_a0 & 0x20000u) == 0, true};
        output = std::move(candidate); effects = links; success(error); return ActorInstantiationStatus::Ok;
    } catch (const std::bad_alloc&) { return fail(ActorInstantiationStatus::AllocationFailure, "allocation", 0, error); }
      catch (...) { return fail(ActorInstantiationStatus::InvalidArgument, "unexpected", 0, error); }
}

ActorInstantiationStatus actor_parent_from_map(const CastleHubLevelRecords& level, std::uint32_t index,
    ActorParentSnapshot& output, ActorInstantiationError* error) noexcept {
    const char* gate = nullptr;
    if (!supported_level(level, &gate) || index >= level.actors.size())
        return fail(ActorInstantiationStatus::InvalidLevel, gate ? gate : "map_actor", index, error);
    const auto& record = level.actors[index];
    if (record.flags & 0x400u)
        return fail(ActorInstantiationStatus::InvalidParent, "unsupported_map_actor", record.offset, error);
    ActorParentSnapshot candidate; candidate.available = true; candidate.actor_id = static_cast<std::int32_t>(index);
    candidate.flags_a0 = ((record.locals >> 16) ? 0x20000u : 0) |
                         ((record.flags & 4u) ? 0x800000u : 0);
    for (std::size_t n = 0; n < 3; ++n) {
        const auto raw = record.pose.rotation[n];
        const auto value = raw < 0x8000u ? std::int32_t(raw) : std::int32_t(raw) - 65536;
        candidate.pose.angles_q12[n] = value * 4096;
    }
    // Static36B5C's angle padding is not explicitly initialized. Map's u16
    // padding is retained as data provenance; it is not an original longword.
    candidate.pose.rotation_padding = 0;
    candidate.pose.position = record.pose.position; candidate.pose.position_padding = record.pose.position_padding;
    candidate.waypoints = {record.first_waypoint_index, record.last_waypoint_index, record.first_waypoint_index};
    if (!valid_waypoints(level, candidate.waypoints))
        return fail(ActorInstantiationStatus::InvalidWaypoint, "map_waypoint_chain", record.offset, error);
    output = candidate; success(error); return ActorInstantiationStatus::Ok;
}

ActorInstantiationStatus instantiate_actor_from_map(const ActorInstantiationProfile& profile,
    const CastleHubLevelRecords& level, std::uint32_t index, ActorInstance& output,
    ActorInstantiationError* error) noexcept {
    if (!profile.ready) return fail(ActorInstantiationStatus::UnsupportedSource, "source_not_qualified", 0, error);
    const char* gate = nullptr;
    if (!supported_level(level, &gate) || index >= level.actors.size())
        return fail(ActorInstantiationStatus::InvalidLevel, gate ? gate : "map_actor", index, error);
    const auto& record = level.actors[index];
    if (record.flags & 0x400u) {
        success(error);
        return ActorInstantiationStatus::Skipped;
    }
    const auto locals = record.locals & 0xffffu;
    const auto triggers = record.triggers & 0xffu;
    const auto extra = record.collision_bones & 0x3fffffffu;
    if (locals > max_instance_locals || extra > max_instance_extra_words)
        return fail(ActorInstantiationStatus::UnsupportedStorage, "static_local_storage", record.offset, error);
    if (record.parameters.size() > locals)
        return fail(ActorInstantiationStatus::InvalidParameters, "static_parameters", record.offset, error);
    ActorScriptEntry entry;
    const auto resolved = resolve_actor_script_entry(level, record.entry_offset, entry, error);
    if (resolved != ActorInstantiationStatus::Ok) return resolved;
    if (entry.script_index != record.script_index || entry.word_offset * 4 != record.entry_byte_offset)
        return fail(ActorInstantiationStatus::InvalidEntry, "static_entry_metadata", record.offset, error);
    ActorParentSnapshot map;
    const auto mapped = actor_parent_from_map(level, index, map, error);
    if (mapped != ActorInstantiationStatus::Ok) return mapped;
    try {
        ActorInstance candidate;
        candidate.actor_id = static_cast<std::int32_t>(index);
        candidate.entry = entry; candidate.pose = candidate.previous_pose = map.pose;
        candidate.backup_pose = {map.pose.angles_q12, map.pose.position};
        candidate.waypoints = map.waypoints; candidate.flags_a0 = map.flags_a0;
        candidate.map_locals_raw = record.locals;
        if (record.locals >> 16) {
            candidate.construction_pool = ActorInstance::ConstructionPool::Special;
            candidate.normal_defaults_initialized = false;
        } else {
            candidate.stream_selector_fields_known=true;
            candidate.collision_context={ActorCollisionContextBinding::Kind::OwnPrimaryCollision,candidate.actor_id,1};
            candidate.animation_waypoint = map.waypoints.current;
            candidate.collision_extra_descriptor_present = record.collision_bones != 0;
        }
        candidate.locals.resize(locals, 0);
        std::copy(record.parameters.begin(), record.parameters.end(), candidate.locals.begin());
        candidate.triggers.resize(triggers);
        candidate.collision_extra_words.resize(extra, 0);
        candidate.allocation_word_count = locals + instance_stack_words + triggers * 4 + extra;
        candidate.opaque_extra_raw = record.collision_flags;
        candidate.trigger_count_raw = record.triggers;
        candidate.collision_words_raw = record.collision_bones;
        candidate.raw_c0 = static_cast<std::uint8_t>(record.wait);
        candidate.raw_c1 = static_cast<std::uint8_t>(record.wait >> 8);
        output = std::move(candidate); success(error); return ActorInstantiationStatus::Ok;
    } catch (const std::bad_alloc&) { return fail(ActorInstantiationStatus::AllocationFailure, "allocation", 0, error); }
      catch (...) { return fail(ActorInstantiationStatus::InvalidArgument, "unexpected", 0, error); }
}
} // namespace hp1native
