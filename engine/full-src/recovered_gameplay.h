#pragma once
#include "actor_instances.h"
#include "level_records.h"

#include <array>
#include <vector>
#include <cstddef>
#include <cstdint>

// Recovered EU SLES03662 ASL data operations, not a MIPS/device runtime.
// This intentionally executes a qualified subset, not a complete actor script.
namespace hp1_native::gameplay {
// Research-only: when set, every executed ASL operation appends (instruction_cursor<<16)|opcode.
inline std::vector<std::uint64_t>* g_op_trace=nullptr;
inline constexpr std::size_t max_locals = 256;
inline constexpr std::size_t max_stack = 128;
inline constexpr std::size_t global_count = 256;
inline constexpr std::size_t max_events = 16;
inline constexpr std::size_t progress_scalar_count = 0x21C;
inline constexpr std::size_t progress_general_bytes = 0x160;
enum class ValueKind : std::uint8_t { Integer, ScriptReturn, SceneReference, CanonicalSaveWordReference, ParticleTemplateReference, WordArenaBufferReference, GlobalWordReference, ActorLocalReference, ActorReference, ActorFieldWordReference, WaypointReference, SceneSharedWordReference, WaypointWordReference, CounterEffectReference };
inline constexpr std::uint32_t counter_reference_origin=0x00770147u;
inline bool encode_counter_reference(std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept{
    if(token<1||token>4||origin!=counter_reference_origin)return false;
    raw=0x82f24u+588u*std::uint32_t(token-1);return true;
}

struct ScriptView {
    const std::uint32_t* words = nullptr; // decoded little-endian asset words
    std::size_t count = 0;
    std::uint32_t dpsx_byte_offset = 0; // provenance only, never a pointer
};
// Original actor+C8 (model) and actor+CC (animation) resource reference. The
// original constructor writes the NULL resource, which is not the same value as
// the DPSX offset0, so absence is explicit instead of a zero sentinel.
struct ActorResourceBinding {
    bool present = false;          // false: original NULL / no reference stored
    std::uint32_t dpsx_offset = 0; // scene-relative DPSX offset when present
};
struct ActorState {
    std::array<std::int32_t, max_locals> locals{};
    std::size_t local_count = 0;
    std::array<std::int32_t, max_stack> stack{};
    // Return locations occupy the same original data stack, but are typed
    // native script word indices. They are never host/guest pointer integers.
    std::array<ValueKind, max_stack> stack_kind{};
    std::array<std::uint32_t, max_stack> stack_script{};
    std::array<ValueKind, max_locals> local_kind{};
    std::array<std::uint32_t, max_locals> local_script{};
    std::size_t stack_size = 0;
    std::size_t cursor = 0; // word offset within this script
    std::uint32_t flags = 0; // original actor+9C bits
    std::uint32_t flags_a0 = 0; // distinct original actor+A0 properties
    std::uint16_t wait = 0; // original actor+AC dispatch countdown
    std::array<std::int32_t, 3> position_q12{}; // original actor+34,+38,+3C
    std::size_t debug_name_offset = 0; // CF header's bounded script byte offset
    // Original actor+C8 (model) and actor+CC (animation). The original
    // constructor stores the NULL resource, so "no reference" and "a reference
    // whose DPSX offset is the scene base (0)" are distinct native states. A
    // zero dpsx_offset is never a valid asset and is only meaningful together
    // with present==true.
    ActorResourceBinding model_reference;     // +C8, written by operation0x54
    ActorResourceBinding animation_reference; // +CC, written by operation0x1E4. r607 item 192: despite the name, a far/LOD MODEL reference (0x1F8E4)
    // Original actor byte fields that the extended operation subset reads or
    // writes. Offsets are original actor byte offsets; every value is a plain
    // word/offset and is never a host or guest pointer, so none is dereferenced
    // natively. The caller owns their initial values from the actor constructor.
    std::uint32_t waypoint_field_14 = 0; // +14: nonzero means a waypoint chain is attached
    std::uint32_t link_field_1c = 0;     // +1C: link slot; operation72 copies +14 here
    std::int32_t field_a4 = 0;           // +A4
    std::int32_t field_b0 = 0;           // +B0
    std::int32_t field_b4 = 0;           // +B4
    std::uint16_t progress_slot_c2 = 0;  // +C2: lazily allocated progress bit id
    std::array<std::uint32_t,3> rotation_words{}; // Exact actor24/28/2C, including opaque padding.
    std::array<std::uint8_t,12> rotation_known{}; // Per-byte knowledge, never default known zero.
    bool field_a4_known=true; // Special constructors may leave this common word unknown.
    bool normal_tail_present=true; // C8/CC and later normal-only storage do NOT exist in Special200.
    bool debug_name_bound=false; // CF has produced a source name pointer; offset0 can be valid.
};
struct Globals {
    std::array<std::int32_t, global_count> values{};
    // Original RAM789AC: the ASL "a script owns the frame" nesting counter.
    // Opcode0x118 (handler37AC0) increments it and opcode0x119 (handler37AE0)
    // saturating-decrements it; both handlers touch no other word. The native
    // port owns no guest RAM, so this caller-owned VM global word IS the counter,
    // exactly replacing0x789AC, and it survives across dispatch quanta with the
    // rest of Globals.
    //
    // The original field-0xAE getter3DB90 returns
    // ((0x789AC != 0) OR (signed byte0x7C0E8 != 0)), i.e. it also treats an
    // active worldtext/dialogue box as "the script owns the frame". That OR is
    // deliberately NOT reproduced here: the product's widescreen decision must
    // not narrow the viewport for every dialogue box, so the predicate below is
    // exactly "the nesting counter is nonzero" and nothing else.
    std::int32_t script_frame_counter = 0;
    std::array<ValueKind,global_count> value_kind{};
    std::array<std::uint32_t,global_count> value_origin{};
    // r607: ASL 0x1B5 (0x305B4 "setpanel") HUD panel settings at GP 0x775F8: flags +D14, modes +D7C/+D7E/+D80, bytes +D82/+D83/+D84.
    // Values are the level-start producer 0x2D3A4 (flags 0x1100, everything else 0). The HUD module (0x2B000..0x30600) that reads
    // and also toggles these is not ported: this is the VM-visible store only, no native consumer yet.
    struct HudPanel {
        std::uint16_t flags=0x1100;
        std::array<std::uint16_t,3> mode{};
        std::array<std::uint8_t,3> bytes{};
        // r607 item 119: [0x7B554] HUD meter word (ASL write selector 160, 0x3C804). 0x2D3A4 zeroes it (0x2D448); the HUD module copies
        // [0x7C874] into it when that is nonzero (0x2F870) and draws the bar from it. r607 item 174: read selector 160 (0x3DA34, raw
        // [0x7B554]) is answered only while the level's [0x7C874] is a known zero (the HUD copy is then a no-op), else refused.
        std::uint32_t meter_7b554=0;
    } hud_panel{};
    // r607: ASL 0x150 (0x379C8) / 0x151 (0x37A10) screen colour overlay drawn each frame by 0x2A594 while 789D0 != 0: enabled = 789D0,
    // words = GP+BEC/BF0/BF4/BF8. Executable data is 0 for all; the native presentation does not draw it yet.
    struct ScreenOverlay {
        std::uint32_t enabled=0;
        std::array<std::uint32_t,4> words{};
    } screen_overlay{};
};
// r607: 0x305B4 body. selector = popped >> 12 (below), value = popped >> 12 (top). 1..3: mode[sel-1] := value < 2 ? 64 : value;
// flag selectors set (value != 0) or clear their mask in flags; 26/28: byte 0/2 := 128; 27: byte 1 := value != 0; every other
// selector only prints "setpanel with unsupported parameter" (BIOS printf) and changes nothing.
inline void apply_hud_panel_setting(Globals::HudPanel& panel,std::uint32_t selector,std::uint32_t value)noexcept{
    if(selector>=1&&selector<=3){panel.mode[selector-1]=std::uint16_t(value<2u?64u:value);return;}
    std::uint16_t mask=0;
    switch(selector){
    case 13:mask=0x1000;break;case 15:mask=0x1;break;case 16:mask=0x2;break;case 17:mask=0x4;break;case 18:mask=0x8;break;
    case 19:mask=0x10;break;case 20:mask=0x21;break;case 21:mask=0x40;break;case 22:mask=0x80;break;case 23:mask=0x100;break;
    case 24:mask=0x200;break;case 25:mask=0x400;break;case 29:mask=0x800;break;
    case 26:panel.bytes[0]=128;return;
    case 27:panel.bytes[1]=value?1:0;return;
    case 28:panel.bytes[2]=128;return;
    default:return;
    }
    panel.flags=std::uint16_t(value?panel.flags|mask:panel.flags&~mask);
}
// The simple "a script owns the frame" predicate: original RAM789AC != 0.
// Nest-safe because0x118/0x119 are a depth counter. Reads only the counter word;
// the worldtext byte0x7C0E8 is intentionally not consulted (see above).
inline bool script_owns_frame(const Globals& globals) noexcept {
    return globals.script_frame_counter != 0;
}
struct ProgressState {
    // Caller-owned native progression. ready must be explicit: an omitted
    // progress context is not silently replaced with zero-valued test data.
    bool ready = false;
    std::array<std::int8_t, progress_scalar_count> scalars{};
    std::array<std::uint8_t, progress_general_bytes> general_bits{};
    // IDs200..255 use the current episode's bank (1706C/16F48), not the
    // general bitmap. Caller selects/loads that native episode separately.
    std::array<std::uint8_t, 7> episode_bits{};
};
struct ProgressAllocation {
    bool ready = false;
    std::uint16_t previous_scalar = 0, current_scalar = 0;
    std::uint16_t previous_bit = 0, current_bit = 0;
};
// Original340F8..34120 zero producer followed by original16E30..16E3C, which
// copies the selected cursor pair into BOTH the previous and the current slot.
// The pair is an argument: it is derived from the ORIGINAL's own row table by
// progression_seed.h, so no map's values are baked in here. This does not claim
// that original NewGame's earlier level7/cutscene was played.
void initialize_fresh_progress(ProgressState&, ProgressAllocation&,
                               std::uint16_t scalar_cursor, std::uint16_t bit_cursor) noexcept;
// Original16E48/16E88 read current (+334/+336), write previous (+330/+332)
// and return that destination ID; both cursors advance. The names preserve
// existing save/seed terminology; they do not describe copy direction.
// The caller owns allocation order; failure consumes no cursor or storage.
bool allocate_progress_scalar(ProgressState&, ProgressAllocation&,
                              std::int32_t& logical_id) noexcept;
bool allocate_progress_bit(ProgressState&, ProgressAllocation&,
                           std::int32_t& logical_id) noexcept;
enum class DialogueChannel { Narration, Dialogue };
struct Event {
    DialogueChannel channel = DialogueChannel::Dialogue;
    std::uint32_t string_id = 0; // zero-based index consumed by original52804
    std::int32_t source_value = 0; // exact original operand, Q12 for1DF/1E0
    std::size_t instruction_word = 0;
    std::uint32_t original_handler = 0;
    std::int32_t dialogue_owner = -1; // stable native actor ID, not old pointer
    bool modal_counter_known=false;
    std::uint32_t modal_counter=0; // actual789AC at this starter, before later opcodes
    // Event requests52804 semantics. Text/audio/page timing is a separate API.
};
// Caller-owned original shared draw (original5D1D8). The native port does not
// claim the retail BIOS sequence, seed or draw order; the caller supplies the
// owned stream, exactly as the project's other owned-RNG seams do.
struct RandomSource {
    std::uint32_t (*draw)(void* owner) noexcept = nullptr;
    void* owner = nullptr;
};
// Caller-owned world service for operation0xD9 (original3E314: spawn one
// normal-pool actor). The handler pops the script entry from the actor's data
// stack, consumes the five inline descriptor words through3E230 and calls
// constructor346B0, which allocates the child's own locals,20-word stack, four
// words per trigger and the optional collision words, copies the parent pose
// and links the child into the original active-actor list. The native VM owns
// none of that storage or list order, so the caller supplies the qualified
// source profile, the live parent snapshot, the admission capacity and the two
// output slots; the VM calls the recovered instantiate_actor_d9 and publishes
// the link effects the caller must apply. Every member is mandatory: an absent
// one refuses the whole operation as MissingService instead of guessing a pool,
// an actor id or a free slot. Both output slots are written only on Ok.
struct OwnedActorSpawnService {
    void* user=nullptr;
    bool (*apply)(void*,const ActorState&,const hp1native::ActorD9Descriptor&,std::uint32_t&)=nullptr;
};
struct ActorSpawnService {
    const hp1native::ActorInstantiationProfile* profile = nullptr;
    const hp1native::ActorParentSnapshot* parent = nullptr;
    const hp1native::ActorInstantiationCapacity* capacity = nullptr;
    hp1native::ActorInstance* instance = nullptr;
    hp1native::ActorD9LinkEffects* link_effects = nullptr;
};
// Caller-owned active-actor list order for operation0xEC (original3E5A8 loads
// the root global RAM78A1C and calls3E458(actor, root)). The native VM never
// dereferences a guest list, so it publishes a typed move that the caller
// applies to its own list. ready==false means no list service is supplied
// (MissingService). ready==true with root_actor_id<0 is the genuine original
// NULL root global: 3E458 then rewinds the instruction cursor by one word and
// sets actor+9C bit2 (3E4B0..3E4C8), so the instruction is retried on a later
// quantum instead of being skipped. root_next_actor_id is the anchor's
// following actor (anchor+0x0C) at execution time; original3E4A0 dereferences
// it unconditionally, so a tail anchor has no faithful native result and is
// refused rather than silently treated as an append.
enum class ActorListApplyOutcome { Applied, Retry, Refused };
struct ActorDirectionReadService {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t,const ActorState&,std::int32_t&)=nullptr;
    bool (*camera_read)(void*,std::int32_t,const ActorState&,std::int32_t&)=nullptr;
};
struct PlayerFieldReadService {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t,const ActorState&,std::int32_t&)=nullptr;
};
struct ActorListApplyService {
    void* user=nullptr;
    ActorListApplyOutcome (*apply)(void*,ActorState&)=nullptr;
};
struct ActorListService {
    bool ready = false;
    std::int32_t root_actor_id = -1;
    std::int32_t root_next_actor_id = -1;
};
// One published operation0xEC move. Original3E460..3E4AC unlinks the executing
// actor and inserts it immediately after the anchor: anchor.next=actor,
// actor.prev=anchor, actor.next=oldAnchorNext, oldAnchorNext.prev=actor.
struct ActorListMoveRequest {
    std::int32_t actor_id = -1;
    std::int32_t anchor_actor_id = -1;
    std::int32_t anchor_next_actor_id = -1;
    std::size_t instruction_word = 0;
    std::uint32_t original_handler = 0;
};
// Native bound on the number of list moves one dispatch quantum may publish.
// The original has no such bound; this is a native storage bound, and exceeding
// it refuses ServiceOverflow instead of dropping a move.
inline constexpr std::size_t max_actor_list_moves = 8;
// Copies the current canonical save at this instruction, after preceding progress
// writes. Callback failure must leave its caller-owned transaction unchanged.
struct SaveBackupService {
    void* user=nullptr;
    bool (*copy)(void*,const ProgressState*)=nullptr;
};
// Derived from the same canonical primary save; masks are independent of values.
// Original07 selectors88/89 read82422 as unsigned byte and82424 as unsigned half.
struct SaveLevelIdentityService {
    bool byte_82422_known=false;
    std::uint8_t byte_82422=0;
    bool half_82424_known=false;
    std::uint16_t half_82424=0;
};
// Native bounded reference service; values are primary offsets, never host pointers.
struct SaveWordService {
    void* user=nullptr;
    bool (*add_q12)(void*,std::uint32_t)=nullptr;
    bool (*read)(void*,std::uint32_t,std::uint32_t&)=nullptr;
    bool (*subtract_q12)(void*,std::uint32_t)=nullptr;
    bool (*store)(void*,std::uint32_t offset,std::uint32_t value)=nullptr; // ASL 0x40/111 (0x3C6A8 -> save image +0x560), appended ABI
    bool (*read_byte)(void*,std::uint32_t offset,std::uint32_t& value)=nullptr; // r607 item 112: 0x07/87 lbu save image +1 (0x82421), appended ABI
};
struct WordArenaService {
    void* user=nullptr;
    bool (*allocate)(void*,std::uint32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*offset)(void*,std::int32_t,std::uint32_t,std::uint32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*store)(void*,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*copy)(void*,std::int32_t,std::uint32_t,std::int32_t,std::uint32_t,std::int32_t)=nullptr;
    bool (*store_value)(void*,std::int32_t,std::uint32_t,std::int32_t,ValueKind,std::uint32_t)=nullptr;
    bool (*read_value)(void*,std::int32_t,std::uint32_t,std::int32_t&,ValueKind&,std::uint32_t&)=nullptr;
    bool (*find_value)(void*,std::int32_t,std::uint32_t,std::int32_t,ValueKind,std::uint32_t,std::int32_t&)=nullptr;
    bool (*release)(void*,std::int32_t,std::uint32_t)=nullptr; // r607: ASL 0x1AE (0x40304 -> 0x4275C) free a 0x1AD buffer (appended ABI)
};
struct SaveControlService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t)=nullptr;
};
// r607 item 112: 0x3D440 (read selector 110): byte of the 0x7B5FC cell-zone table at (x >> 12) + width * (z >> 12), width = map
// header +0x10 (0x78AE0); the same lookup as the post actor pairs. x / z are the read actor's raw +34 / +3C words.
struct CellZoneService {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t x,std::int32_t z,std::uint32_t& byte)=nullptr;
};
struct SceneSharedWordService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t)=nullptr;
    bool (*read)(void*,std::int32_t&)=nullptr;
};
struct StartupBlockService {
    void* user=nullptr;
    bool (*reset)(void*)=nullptr;
    bool (*append)(void*,std::uint32_t)=nullptr;
    bool (*set_triple)(void*,std::uint8_t,std::uint8_t,std::uint8_t)=nullptr;
    bool (*set_byte44)(void*,std::uint8_t)=nullptr;
    bool (*set_half)(void*,std::uint16_t,std::uint16_t)=nullptr;
    bool (*intern)(void*,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*allocate_unique)(void*,std::int32_t&,std::uint32_t&)=nullptr; // ASL 0x1F3 (0x4EC90), appended (ABI)
    bool (*clear_textures)(void*)=nullptr; // ASL 0x18C (0x4E624), appended (ABI)
    bool (*set_word)(void*,std::uint16_t op,std::uint32_t raw)=nullptr; // ASL 0x1A2 FlagsSet, 0x1AC FlagsClear, 0x19A/0x19B spread bytes (raw popped word), appended (ABI)
};
// ASL 0x1A7 (0x4F600): normalize the builder (0x4D970) and emit it at the executing actor (0x4E430). Native policy: recorded, not drawn.
struct ParticleBuilderEmitService {
    void* user=nullptr;
    bool (*emit)(void*,const ActorState&)=nullptr;
    // r607: ASL 0x1A8 (0x4F644): same normalized builder, emitted at an explicit point (x,y,z popped) through 0x4E0E8
    bool (*emit_at)(void*,const ActorState&,const std::array<std::int32_t,3>&)=nullptr;
    // r607: ASL 0x1A9 (0x4F6D8 -> 0x4E248): same normalized builder from the actor position with an explicit vector (appended ABI)
    bool (*emit_vector)(void*,const ActorState&,const std::array<std::int32_t,3>&)=nullptr;
    // r607: ASL 0x1AA (0x4F77C -> 0x4DBC8): same normalized builder at an explicit point with an explicit vector (appended ABI)
    bool (*emit_point_vector)(void*,const ActorState&,const std::array<std::int32_t,3>& point,const std::array<std::int32_t,3>& vector)=nullptr;
};
// Qualified reference producer and in-place OR consumer on the SAME Globals owner.
struct GlobalWordService {
    void* user=nullptr;
    bool (*reference)(void*,Globals&,std::uint32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*or_word)(void*,Globals&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*increment_q12)(void*,Globals&,std::int32_t,std::uint32_t)=nullptr;
    bool (*and_word)(void*,Globals&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*subtract_q12)(void*,Globals&,std::int32_t,std::uint32_t)=nullptr;
    // 1C3/1C4: raw full-word addition; subtraction passes wrapped -amount.
    bool (*add_raw)(void*,Globals&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    // r607 item 177: 1C5 (0x40E7C) signed Q12 multiply of the referenced global word (appended ABI).
    bool (*multiply_q12)(void*,Globals&,std::int32_t,std::uint32_t,std::int32_t)=nullptr;
};
//135 mutates the process-owned frame budget, never an actor or scene counter.
struct ProcessBudgetService {
    void* user=nullptr;
    bool (*increment)(void*)=nullptr;
    bool (*set_effect_words_c2)(void*,std::uint32_t,std::uint32_t)=nullptr;
    bool (*timer_c3)(void*,std::uint32_t)=nullptr; // r607 item 101: ASL 0xC3 (0x39740) rumble timer max (appended ABI)
};
struct PrimaryInputReadService {
    void* user=nullptr;
    bool (*read)(void*,std::uint16_t,std::int32_t&)=nullptr;
};
struct StoryBookLoadService {
    void* user=nullptr;
    bool (*load)(void*,std::uint32_t)=nullptr;
    bool (*close)(void*,std::uint32_t)=nullptr; // r607: ASL 0x203 (0x421B4 -> 0x1437C) close the book on chapter n (appended ABI)
};
enum class ActorIteratorOutcome { Applied,Underflow,Overflow,BadReference,Unavailable };
struct ActorTriggerEventService {
    void* user=nullptr;
    bool (*notify)(void*,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*notify_raw)(void*,std::int32_t,std::uint32_t)=nullptr; // r607 item 147
};
struct ActorTriggerPresenceService {
    void* user=nullptr;
    bool (*read)(void*,const ActorState&,std::int32_t,std::uint32_t,std::uint32_t,std::int32_t&)=nullptr;
};
struct BoundActorWordBorrowService {
    void* user=nullptr;
    bool (*reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
};
struct ActorWaypointLinkBackupService {
    void* user=nullptr;
    bool (*copy)(void*,ActorState&,bool)=nullptr;
    bool (*read)(void*,const ActorState&,std::uint16_t,std::int32_t&)=nullptr;
    bool (*advance)(void*,ActorState&)=nullptr;
    bool (*reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*store)(void*,ActorState&,std::int32_t,std::uint32_t)=nullptr;
    bool (*rectangle)(void*,const ActorState&,std::int32_t,std::int32_t,std::int32_t&)=nullptr;
    bool (*load_pose)(void*,ActorState&)=nullptr; // opcode 0xF6 (source 0x384A4)
    bool (*store_half)(void*,ActorState&,std::uint16_t field,std::uint16_t value)=nullptr; // op 0x17B: current waypoint halfword (ABI)
    bool (*store_word)(void*,ActorState&,std::uint16_t selector,std::uint32_t value)=nullptr; // op 0x40 selectors 36..38 (current waypoint +0x10/+0x14/+0x18), appended (ABI)
    bool (*to_last)(void*,ActorState&)=nullptr; // r607: op 0x73 (source 0x3A5D0): actor+1C := actor+18 (last waypoint), appended (ABI)
    bool (*retreat)(void*,ActorState&)=nullptr; // 75/3AD88, previous+4 or actor18(last)
    bool (*clamp_rectangle)(void*,ActorState&,std::int32_t,std::int32_t&)=nullptr; //205/3A9E4 paired rectangles
    bool (*search_rectangle)(void*,ActorState&,std::int32_t,std::int32_t,std::int32_t&)=nullptr; //1F5/3A6A4 search pairs for a rectangle holding (x,z) (appended ABI)
    bool (*word_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr; //0B selector35, borrowed current waypoint+1C
    bool (*or_word)(void*,std::int32_t,std::uint32_t,std::uint32_t)=nullptr; //1DB, authenticated borrowed waypoint, not current cursor
    // ASL 0x3C selectors 34..38 (0x3E11C): the same waypoint word stores on the CURRENT waypoint of the actor at caller+0xE0 (appended ABI)
    bool (*store_word_e0)(void*,ActorState&,std::uint16_t selector,std::uint32_t value)=nullptr;
    // r607: ASL 0x78 (0x3ABA8): actor+1C := the waypoint of the +14 chain nearest to the actor (4534C, UNSIGNED strict minimum) (appended ABI)
    bool (*nearest)(void*,ActorState&)=nullptr;
    // r607: ASL 0x16F (0x3A928): clamp actor X/Z into the box of the current waypoint (+1C) and its next (or +14 when last) (appended ABI)
    bool (*clamp_segment)(void*,ActorState&)=nullptr;
    // 79/3AD0C: strict unsigned maximum, stopping before actor+18.
    bool (*farthest)(void*,ActorState&)=nullptr;
    // 163/3AC90: horizontal nearest to the current root, with live root-field service.
    bool (*nearest_root)(void*,ActorState&,const PlayerFieldReadService&)=nullptr;
};
struct SourceTrigonometryService {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t,bool,std::int32_t&)=nullptr;
};
struct ActorBroadcastEventService {
    void* user=nullptr;
    bool (*notify)(void*,std::uint32_t,std::uint32_t)=nullptr;
    bool (*notify_filtered)(void*,std::uint32_t,std::uint32_t)=nullptr;
};
struct ActorFieldWordService {
    void* user=nullptr;
    bool (*reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*or_word)(void*,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*camera_reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*add_pose)(void*,ActorState&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*self_reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*and_word)(void*,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    // r607 item 182: ASL 0x1D (0x3E0D8): &field of the ROOT actor [0x78A1C] (write table 0x3C560), selectors 1..6 (appended ABI)
    bool (*root_reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*parent_reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*transient_reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*selected_reference)(void*,const ActorState&,std::uint16_t,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
};
//3D/3F call3C560 then SW;4D stores through a typed address already on the stack.
struct RawWordStoreService {
    void* user=nullptr;
    bool (*selected)(void*,ActorState&,std::uint16_t,std::uint16_t,std::int32_t,ValueKind,std::uint32_t)=nullptr;
    bool (*indirect)(void*,ActorState&,Globals&,std::int32_t,ValueKind,std::uint32_t,std::int32_t,ValueKind,std::uint32_t)=nullptr;
    bool (*literal_minus_word)(void*,const ActorState&,Globals&,std::int32_t,ValueKind,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t&)=nullptr;
};
struct ActorReferenceService {
    void* user=nullptr;
    bool (*reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*clear_flags)(void*,ActorState&,std::int32_t,std::uint32_t)=nullptr;
    bool (*truth)(void*,std::int32_t,std::uint32_t,bool&)=nullptr;
    bool (*store_cursor)(void*,std::int32_t,std::uint32_t)=nullptr;
    bool (*book_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*book_field)(void*,const ActorState&,std::uint16_t,std::int32_t&)=nullptr;
    bool (*root_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*camera_store_position)(void*,ActorState&,std::uint16_t,std::int32_t)=nullptr;
    bool (*camera_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    // 154/3FCF4 pushes the executing actor, independently of selected actorDC.
    bool (*self_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    // Compare resolved current actors; tokens alone are not pointer identity.
    bool (*equal)(void*,std::int32_t,std::uint32_t,std::int32_t,std::uint32_t,bool&)=nullptr;
    // Read selector 132 (0x3D614): the executing actor's word +0xE0 (per-frame transient actor reference, cleared after the visit) as a reference (appended ABI).
    bool (*e0_reference)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    // Write selector 131 (0x3C770): store the popped actor reference (or NULL) into the shared book-actor word 0x78A2C (appended ABI).
    bool (*store_book)(void*,std::int32_t,std::uint32_t)=nullptr;
    //37/3E068 stores a raw word through3C560 into current ROOT78A1C.
    bool (*root_store_position)(void*,ActorState&,std::uint16_t,std::int32_t)=nullptr;
    //3B/3DFB4 writes through the distinct shared bound actor78A2C.
    bool (*bound_store_position)(void*,ActorState&,std::uint16_t,std::int32_t)=nullptr;
    //22/3E15C reads via executing actor+E0, not shared ROOT/iterator/book.
    bool (*e0_field)(void*,const ActorState&,std::uint16_t,std::int32_t&)=nullptr;
    bool (*store_parent)(void*,std::int32_t,std::uint32_t)=nullptr;
    // ASL 0x1F7 (0x42148): target+0xE0 = caller, target+0x9C |= 0x04000000 (appended ABI)
    bool (*notify_e0)(void*,ActorState&,std::int32_t,std::uint32_t)=nullptr; // ASL 0x40/130 (write table 0x76490[129] -> actor+0xD8), appended ABI
    // r607: ASL 0x153 (0x3FD0C): read the referenced actor's position words +0x34 (x) and +0x3C (z) (appended ABI)
    bool (*position_xz)(void*,const ActorState&,std::int32_t,std::uint32_t,std::int32_t&,std::int32_t&)=nullptr;
    // r607: ASL 0x207 (0x3BC90): the 0x11D byte store (+158/+159/+15A, +15B := 1) on the POPPED actor (appended ABI)
    bool (*set_bytes158)(void*,std::int32_t,std::uint32_t,std::uint8_t,std::uint8_t,std::uint8_t)=nullptr;
    // r607: ASL 0x1B7/0x1B8: the executing actor's lazily allocated progress SCALAR id halfword +0x152 (pool bytes only, normal
    // actors). write=false reads into value, write=true stores value (appended ABI).
    bool (*progress_slot152)(void*,bool,std::uint16_t&)=nullptr;
    //3A/3DE54 writes through3C560 into the caller's iterator actor (+0xDC), as 37 does for ROOT (appended ABI).
    bool (*iterator_store_position)(void*,ActorState&,std::uint16_t,std::int32_t)=nullptr;
    // r607 item 112: read selector 159 (0x3D9F4): [0x7A4AC] + 364 * lhu(*(actor+E4) + 8), the actor indexed by the collision block (appended ABI)
    bool (*contact_reference159)(void*,const ActorState&,std::int32_t&,std::uint32_t&)=nullptr;
    // r607 item 158: 0x3A selectors 27 / 28 with an actor reference on the stack: 3DE80 stores the raw actor word (encoded slot or
    // NULL) at iterator+0x160 / +0x15C (3C618 / 3C620) (appended ABI).
    bool (*iterator_store_reference)(void*,std::uint16_t,std::int32_t,std::uint32_t)=nullptr;
    // r607 item 159: 0x40 129 / 130 of a RAW non-zero actor word (e.g. 0x07/27 = own +0x160, pushed raw): the word must be the
    // normal-pool slot address of a live actor; it is stored raw at caller+0xDC / +0xD8 (appended ABI).
    bool (*store_link_raw)(void*,std::uint16_t,std::uint32_t)=nullptr;
    // r607 item 175: 39/3DF00 writes a raw word through 3C560 into the PLAYER actor [0x78A30] (as 37 does for ROOT) (appended ABI).
    bool (*player_store_position)(void*,ActorState&,std::uint16_t,std::int32_t)=nullptr;
    bool (*root_present)(void*,bool&)=nullptr; //30/3B6D8 reads78A1C without dereferencing or minting an actor handle.
};
struct ActorIteratorService {
    void* user=nullptr;
    ActorIteratorOutcome (*apply)(void*,ActorState&,std::uint16_t)=nullptr;
};
struct SceneTextureRelativeService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t raw_selector,std::uint32_t raw_value)=nullptr;
};
struct ActorCameraBindService {
    void* user=nullptr;
    bool (*bind)(void*,ActorState&)=nullptr;
};
// Opcode 0x206 (source 0x39090): operand word = scene string index; pushes the voice id of the string ("#<hex>" prefix parsed by
// 0x52580) or -1 when the string does not start with '#'. Caller owns the scene string table and language.
struct ActorStringVoiceService {
    void* user=nullptr;
    bool (*read)(void*,std::uint32_t string_index,std::int32_t& out)=nullptr;
};
// ASL 0x5F (0x3C074 -> 0x3BFF0): move the actor along a vector rotated by its own 3D angles. The caller owns the original sine
// table; the service adds the rotated vector to the actor position (typed state), nothing else changes.
struct ActorMotion3DService {
    void* user=nullptr;
    bool (*move)(void*,ActorState&,const std::array<std::int32_t,3>&)=nullptr;
    // Source45548: pitch angle from a wrapping waypoint-minus-actor delta.
    // Uses original low16 SQR(sf=1), source square-root and ratan2 tables.
    bool (*pitch)(void*,const std::array<std::int32_t,3>&,std::int32_t&)=nullptr;
};
// ASL 0x1FC (source 0x42270): pops the raw target descriptor index (top) and the start face (Q12, SRL12), then remaps the faces of the
// executing actor's bound model that share the start face's texture class onto journaled temporary descriptors. The caller owns the
// shared model texture overlay and the 0x7B5B4 journal counter; false = refusal, nothing published.
struct ActorTextureRemap1FCService {
    void* user=nullptr;
    bool (*remap)(void*,const ActorState&,std::uint32_t start_face_q12,std::uint32_t raw_target)=nullptr;
};
// ASL 0x11E (source 0x3BC88): stores the byte 0 at executing-actor +0x15B (normal actors only; no typed alias exists). The caller owns the
// staged pool; false = refusal.
struct ActorByteClear11EService {
    void* user=nullptr;
    bool (*clear)(void*,const ActorState&)=nullptr;
    // ASL 0x11D (0x3BC30): bytes +0x158,+0x159,+0x15A := low bytes of the popped words >> 12 (logical) and +0x15B := 1 (appended ABI).
    bool (*set3)(void*,const ActorState&,std::uint8_t b158,std::uint8_t b159,std::uint8_t b15a)=nullptr;
};
// ASL 0x1D1 (source 0x41348): ensure the owned animation context, primary layer := NULL, actor 9C &= ~0x4000 (typed flags). Caller owns the bank.
// ASL 0x164 (source 0x4F86C): release every live particle/effect record owned by the executing actor. Caller owns the staged particle pool.
struct ActorParticleRelease164Service {
    void* user=nullptr;
    bool (*release)(void*,const ActorState&)=nullptr;
};
// ASL 0xBE (source 0x3ADE0): when the mode word 0x775F8 == 3 and bit0 of 0x77620 is clear: save word 0x560 != 0 -> -= 4096, else 0x78ADC := 2.
// The caller owns mode, the 0x77620 image word and the canonical save image; false = refusal (nothing published).
struct ActorLivesStepBEService {
    void* user=nullptr;
    bool (*step)(void*)=nullptr;
};
struct ActorAnimationClear1D1Service {
    void* user=nullptr;
    bool (*clear)(void*,ActorState&)=nullptr;
};
struct ActorAudioQuery121Service {
    void* user=nullptr;
    bool (*query)(void*,std::int32_t,std::int32_t&)=nullptr;
};
// Opcode 0x99 (source 0x38ED8): pops one raw sound id, pushes the source return
// (-1 or a group member). Caller owns every audio/actor effect; false = refusal.
// ASL 0x42 (source 0x3ECA4): *(PC_after_op + imm*4) = popped word. The script image is shared mutable data; the caller owns the staged
// store for the executing actor's script and publishes it with the quantum. false = refusal (word outside the script).
struct ScriptWordStoreService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t word_index,std::uint32_t value)=nullptr;
    // r607 item 120: current word of the executing script image including stores staged earlier in the same quantum.
    bool (*read)(void*,std::uint32_t word_index,std::uint32_t& value)=nullptr;
    // r607 item 135: a typed handle store (0x42 of a 0x18E template / 0x1AD word buffer reference) and the kind a 0x05 read pushes.
    bool (*store_typed)(void*,std::uint32_t word_index,std::uint32_t value,ValueKind kind,std::uint32_t origin)=nullptr;
    // value = the CURRENT word (a store staged earlier in this quantum included: 0x3E9F8 reads the self-modified image).
    bool (*kind)(void*,std::uint32_t word_index,ValueKind& kind,std::uint32_t& origin,std::uint32_t& value)=nullptr;
};
// ASL 0x10F (source 0x3F2B8): per-map piece swap at the executing actor's cell; the caller owns the staged map piece state; false = refusal.
struct ActorMapPieceSwapService {
    void* user=nullptr;
    bool (*apply)(void*,const ActorState&)=nullptr;
    bool (*revert)(void*,const ActorState&)=nullptr; // ASL 0x10E (0x3F134): the same loop with record value +0x10, appended ABI
};
struct SceneTransition201Service {
    void* user=nullptr;
    bool (*request)(void*,std::uint32_t raw_q12)=nullptr;
};
struct ActorSoundStartDEService {
    void* user=nullptr;
    bool (*start)(void*,const ActorState&,std::int32_t,std::uint32_t,std::int32_t&)=nullptr;
};
struct ActorSoundStart99Service {
    void* user=nullptr;
    bool (*start)(void*,const ActorState&,std::int32_t raw_id,std::int32_t& result)=nullptr;
};
// Opcode 0xD0 (source 0x389EC): pops one sound id, starts it on audio manager 0 (front-end manager), no result.
struct ActorSoundStartD0Service {
    void* user=nullptr;
    bool (*start)(void*,const ActorState&,std::int32_t raw_id,std::uint32_t volume)=nullptr; // volume: 0x7F for 0xD0, popped>>12 for 0xDD
};
// Opcode 0xE1 (source 0x386B4): pops volume word (top) and channel; no result.
// Opcode 0xA7 (source 0x38D08): pops pitch word (top), volume word (>>12 logical) and sound id; manager 0, no result.
// Opcode 0x98 (source 0x3873C): pops one channel word; stops that channel of the actor's sound group (no result).
struct ActorSoundStop98Service {
    void* user=nullptr;
    bool (*stop)(void*,const ActorState&,std::int32_t channel)=nullptr;
};
struct ActorSoundStartA7Service {
    void* user=nullptr;
    bool (*start)(void*,const ActorState&,std::int32_t raw_id,std::uint32_t volume,std::int32_t pitch)=nullptr;
};
struct ActorSoundVolumeE1Service {
    void* user=nullptr;
    bool (*set)(void*,std::int32_t channel,std::int32_t volume_word)=nullptr;
};
// r607 item 100: ASL 0xE5 (0x385DC) live channel pitch for channel >= 0 (a negative channel stays a source no-op).
struct ActorSoundPitchE5Service {
    void* user=nullptr;
    bool (*set)(void*,std::int32_t channel,std::int32_t pitch)=nullptr;
};
// Opcode 0x1A3 (source 0x4F410): pops a particle template reference and requests the effect.
struct ActorParticleEmit1A4Service {
    void* user=nullptr;
    bool (*emit)(void*,const ActorState&,std::int32_t,std::uint32_t,const std::array<std::int32_t,3>&)=nullptr;
    // r607: ASL 0x1A6 (0x4F544): template, point and an explicit vector (appended ABI)
    bool (*emit_vector)(void*,const ActorState&,std::int32_t,std::uint32_t,const std::array<std::int32_t,3>&,const std::array<std::int32_t,3>&)=nullptr;
    // r607: ASL 0x1A5 (0x4F4D0 -> 0x4E248): template from the actor position with an explicit vector (appended ABI)
    bool (*emit_actor_vector)(void*,const ActorState&,std::int32_t,std::uint32_t,const std::array<std::int32_t,3>&)=nullptr;
};
struct ActorParticleEmit1A3Service {
    void* user=nullptr;
    bool (*emit)(void*,const ActorState&,std::int32_t token,std::uint32_t origin)=nullptr;
};
// Selector-addressed original RAM words with a native owner (source 0x3C560/0x3C8F0 tables). Selector 170 = [0x7C6A8],
// the dialogue prompt scalar written by 0x52D54 (=4096) and by scripts. Unknown value refuses on read.
// Original202 world XYZ anchor and1B3 inline centered scene label. Caller owns
// current process projection/anchor and frame-scoped native presentation queue.
struct WorldLabelService {
    void* user=nullptr;
    bool (*project)(void*,std::int32_t,std::int32_t,std::int32_t)=nullptr;
    bool (*centered_text)(void*,std::uint32_t)=nullptr;
    bool (*set_anchor)(void*,std::int32_t x,std::int32_t y)=nullptr; // ASL 0x1B4 (0x40A18): label anchor words 0x78728/0x7872C, appended ABI
    bool (*right_text)(void*,std::uint32_t)=nullptr; // r607: ASL 0x1EF (0x40928): the 0x1B3 draw at anchor x - full width (appended ABI)
    bool (*left_text)(void*,std::uint32_t)=nullptr; // r607: ASL 0x1EE (0x40858): the 0x1B3 draw at anchor x (appended ABI)
    bool (*string_empty)(void*,std::uint32_t,bool&)=nullptr; // r607: ASL 0x208 (0x40A60) string emptiness (appended ABI)
    bool (*string_number)(void*,std::uint32_t,std::int32_t&)=nullptr; // r607: ASL 0x1B2 (0x405EC) '$NN' string number (appended ABI)
};
struct ActorMiscWordService {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t selector,std::int32_t&)=nullptr;
    bool (*store)(void*,std::int32_t selector,std::uint32_t)=nullptr;
};
struct ActorAnimationMaskService {
    void* user=nullptr;
    bool (*write)(void*,std::uint32_t)=nullptr;
};
struct ActorPhysicalWordService {
    void* user=nullptr;
    bool (*store)(void*,std::uint16_t,std::uint32_t)=nullptr;
};
struct ActorLocalReferenceService {
    void* user=nullptr;
    bool (*reference)(void*,const ActorState&,std::int32_t,std::int32_t&,std::uint32_t&)=nullptr;
    bool (*subtract)(void*,ActorState&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*multiply_q12)(void*,ActorState&,std::int32_t,std::uint32_t,std::int32_t)=nullptr;
    bool (*and_word)(void*,ActorState&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*or_word)(void*,ActorState&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    // r607: 0x1C7 (0x40F34, SLLV) / 0x1C8 (0x40F6C, SRAV): *local = *local <</>> ((popped>>>12)&31)
    bool (*shift_word)(void*,ActorState&,std::int32_t,std::uint32_t,std::uint32_t,bool)=nullptr;
};
enum class ActorFloorOutcome { Applied, Unsupported, Refused };
// Caller keeps the canonical text owner alive; callback observes current state.
struct TriggerRegistration;
struct TriggerStorageService {
    void* user=nullptr;
    bool (*store)(void*,const ScriptView&,const TriggerRegistration&)=nullptr;
};
struct WorldTextReadService {
    void* user=nullptr;
    bool (*read)(void*,std::int8_t&)=nullptr;
};
struct Angle138Service {
    void* user=nullptr;
    bool (*read)(void*,std::int32_t,std::int32_t,std::int32_t&)=nullptr;
};
struct ActorPointC5Service {
    void* user=nullptr;
    bool (*apply)(void*,const ActorState&,std::uint32_t)=nullptr;
};
struct ActorDistance12CService {
    void* user=nullptr;
    bool (*read)(void*,const ActorState&,std::int32_t,std::int32_t,std::int32_t&)=nullptr;
    //177/3AE3C uses the same immutable5DA54 table as12C, with a raw word input.
    bool (*square_root)(void*,std::uint32_t,std::int32_t&)=nullptr;
};
struct ActorWallService {
    void* user=nullptr;
    ActorFloorOutcome (*query)(void*,ActorState&)=nullptr;
};
struct ActorFloorService {
    void* user=nullptr;
    ActorFloorOutcome (*query)(void*,ActorState&)=nullptr;
    bool (*read_surface)(void*,std::int32_t&)=nullptr;
    bool (*read_word)(void*,std::int32_t&)=nullptr;
    bool (*read_ceiling_word)(void*,std::int32_t&)=nullptr;
    bool (*read_ceiling_surface)(void*,std::int32_t&)=nullptr;
    bool (*read_wall_angle)(void*,std::int32_t&)=nullptr; // selector 51, appended (ABI)
    bool (*read_contact_slope)(void*,const ActorState&,std::uint16_t,std::int32_t&)=nullptr; //95..98 shared45BC8 cache, appended ABI
    bool (*read_word58)(void*,std::int32_t&)=nullptr; // selector 58 (0x3CE00): *(actor+0xE4 + 0x18), appended ABI
    bool (*read_word56)(void*,std::int32_t&)=nullptr; // r607: selector 56 (0x3CDD0): *(actor+0xE4 + 0x14), appended ABI
    bool (*read_word61)(void*,std::int32_t&)=nullptr; // r607 item 101: selector 61 (0x3CE4C): *(actor+0xE4 + 0x28), appended ABI
    bool (*read_byte)(void*,unsigned,std::int32_t&)=nullptr; // r607 item 101: byte *(actor+0xE4 + off) (selectors 59 / 60: +1D / +1E), appended ABI
    bool (*unqueried_surface)(void*)=nullptr; // r607 item 104: own binding known but collision byte +4 never written (no floor query yet), appended ABI
};
// r607: ASL 0xC4 (0x3960C): set/append a collision sphere radius in the actor's +0x118 table (see native-collision-c4.h).
// r607: the progress dirty word 0x7BA68 := 1 (ASL 0x81 modes outside 1..4); same owner as the 0x40 selector 0x1A/0x85/0x86 stores.
struct ProgressDirtyService {
    void* user=nullptr;
    bool (*mark)(void*)=nullptr;
};
// r607: ASL 0xD (0x37C94: type := 0), 0xE (0x37CCC: type |= 0x80000000), 0xF (0x37CA8: type &= 0x7FFFFFFF) on trigger slot `slot`
// (actor+A8 + 16*slot), mode 0/1/2.
// r607: the parent actor's locals (parent = actor+D8, locals at parent+8): ASL 0x18 (0x3E960 read), 0x19 (0x3E98C reference),
// 0x3E (0x3EBCC write).
struct ParentLocalService {
    void* user=nullptr;
    bool (*read)(void*,const ActorState&,std::uint32_t index,std::int32_t& value,ValueKind& kind,std::uint32_t& script)=nullptr;
    bool (*reference)(void*,const ActorState&,std::uint32_t index,std::int32_t& token,std::uint32_t& origin)=nullptr;
    bool (*write)(void*,ActorState&,std::uint32_t index,std::int32_t value)=nullptr;
};
struct TriggerSlotWordService {
    void* user=nullptr;
    bool (*update)(void*,ActorState&,std::uint32_t slot,unsigned mode)=nullptr;
};
struct ActorCollisionC4Service {
    void* user=nullptr;
    bool (*store)(void*,ActorState&,std::uint32_t key,std::uint32_t value)=nullptr;
    bool (*remove)(void*,ActorState&,std::uint32_t key)=nullptr; // r607: ASL 0x136 (0x39688) (appended ABI)
};
struct ActorStartup40Service {
    void* user=nullptr;
    bool (*store)(void*,ActorState&,unsigned,std::uint32_t)=nullptr;
};
struct ActorCollision14CService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t)=nullptr;
};
struct ActorField82Service {
    void* user=nullptr;
    bool (*store)(void*,ActorState&,std::uint32_t)=nullptr;
};
struct ActorHalfTripleService {
    void* user=nullptr;
    bool (*store)(void*,std::uint32_t,std::uint32_t,std::uint32_t)=nullptr;
};
struct PoseRestoreService {
    void* user=nullptr;
    bool (*restore)(void*,ActorState&)=nullptr;
};
struct PoseBackupService {
    void* user=nullptr;
    bool (*copy)(void*,const ActorState&)=nullptr;
};
struct ParticleTemplateCopyService {
    void* user=nullptr;
    bool (*copy)(void*,std::int32_t,std::uint32_t)=nullptr;
};
struct ParticleBuilderVectorService {
    void* user=nullptr;
    bool (*set)(void*,std::uint16_t,std::uint32_t,std::uint32_t,std::uint32_t)=nullptr;
};
struct ParticleBuilderScalarService {
    void* user=nullptr;
    bool (*set)(void*,std::uint16_t,std::uint32_t)=nullptr;
};
struct BaseAnimation7DService {
    void* user=nullptr;
    bool (*bind)(void*,ActorState&,std::uint32_t)=nullptr;
    bool (*total_frames)(void*,std::int32_t&)=nullptr;
    bool (*seek_frame52)(void*,std::uint32_t)=nullptr;
    bool (*current_reference30)(void*,std::uint32_t&)=nullptr;
    bool (*transition1ed)(void*,ActorState&,std::uint32_t)=nullptr;
    bool (*primary_reference140)(void*,std::uint32_t&)=nullptr;
    bool (*clear)(void*,ActorState&)=nullptr; // r607: ASL 0x7F (0x3B0A8): +138 := 0 and 9C &= ~8 (appended ABI)
    bool (*seek166)(void*,ActorState&,std::uint32_t)=nullptr; // r607 item 101: ASL 0x166 (0x3FDD8) direct base frame set (appended ABI)
};
struct SecondaryAnimationService {
    void* user=nullptr;
    bool (*start)(void*,ActorState&,std::uint32_t)=nullptr;
    bool (*seek)(void*,std::uint32_t)=nullptr;
    bool (*rate)(void*,std::uint32_t)=nullptr;
    bool (*total)(void*,std::int32_t&)=nullptr;
    bool (*write_blend)(void*,std::uint32_t)=nullptr;
    bool (*read_blend)(void*,std::int32_t&)=nullptr;
    bool (*start_primary)(void*,ActorState&,std::uint32_t)=nullptr; // r607: ASL 0x1CE (0x4117C), primary twin of 0x1D5 (appended ABI)
    bool (*rate_primary)(void*,std::uint32_t)=nullptr; // r607: ASL 0x1D2 (0x41388: 344AC, ctx+8 := u16 pop), primary twin of 0x1D9 (appended ABI)
};
// Same current scene authority, borrowed for one quantum; no host pointers.
struct SceneReferenceDomain {
    bool known=false;
    std::uint32_t base=0,size=0;
    std::uint64_t owner=0;
    bool encode(std::int32_t offset,std::uint32_t origin,std::uint32_t& out)const noexcept {
        if(!known||!base||!owner||owner>0xffffffffu||origin!=owner||
           std::uint32_t(offset)>size||std::uint64_t(base)+std::uint32_t(offset)>0xffffffffu)return false;
        out=base+std::uint32_t(offset);return true;
    }
};
struct ProcessProjectionService {void* user=nullptr;bool(*set_scale_q12)(void*,std::uint32_t)=nullptr;};
struct CounterEffectService {
    void* user=nullptr;
    bool (*allocate)(void*,const ActorState&,std::uint32_t,std::uint32_t,std::int32_t&)=nullptr;
    bool (*append)(void*,const ActorState&,std::int32_t,std::uint32_t,std::uint32_t)=nullptr;
    bool (*stop)(void*,std::int32_t)=nullptr;
};
inline constexpr std::uint32_t resource_shared_address(unsigned selector)noexcept{return selector==115?0x7d340u:selector==116?0x7d348u:selector==117?0x7c7a8u:selector==118?0x7d404u:0u;}
inline constexpr bool is_scene_shared_address(std::int32_t token)noexcept{return token==0x7c6e4||token==0x7ba88||token==0x7d340||token==0x7d348||token==0x7c7a8||token==0x7d404;}
struct Context {
    struct {void* user=nullptr;bool (*change)(void*,bool restore)=nullptr;} actor_context_stack{};
    CounterEffectService counter_effects{};
    SceneReferenceDomain scene_references{};
    std::uint32_t dialogue_string_count = 0; // actual level LPSX table, required
    std::int32_t actor_id = -1;
    std::int32_t dialogue_owner = -1;
    ProgressState* progress = nullptr;
    // Required by operation1B9: the original allocates the actor's progress bit
    // lazily through16E88 and stores the returned id in actor+C2.
    ProgressAllocation* progress_slots = nullptr;
    // Required by operation54 whenever it stores a nonzero model reference: the
    // caller-owned level records resolve the scene-relative DPSX offset to an
    // archive model and expose the loaded model header. The VM never receives
    // the level implicitly; a null pointer refuses with MissingService instead
    // of assuming an offset. Operation1E4 stores the animation offset without
    // dereferencing it, so it needs no service.
    const hp1native::CastleHubLevelRecords* level = nullptr;
    // Required by operations0C (trigger type10 delay) and BD (range draw).
    RandomSource random{};
    // Caller-owned world services for the two operations that change original
    // RAM the native port does not own. An absent service refuses the
    // corresponding operation as MissingService instead of inventing a pool, an
    // actor id or a list order.
    StartupBlockService startup_block{};
    WordArenaService word_arena{};
    SaveControlService save_control{};
    SaveControlService scene_e3{}; // Same-world7C874 word, original3ADB4.
    SceneSharedWordService scene_shared_ba88{}; // 0x7BA88 scalar (reference selector 135), appended ABI
    CellZoneService cell_zone{}; // r607 item 112: read selector 110 (0x07 / 0x1C / 0x1E)
    SceneSharedWordService category_mask_7d3f8{}; // r607 item 112: 0x7D3F8 actor category mask (write selector 125), next frame prefix
    SceneSharedWordService scene_shared137{}; // Same-world7C6E4 scalar, distinct from ASL globals/save.
    SaveWordService save_words{};
    SaveLevelIdentityService level_identity{};
    SaveBackupService save_backup{}; //86 ->42030, data effect; handler return is discarded.
    ActorSpawnService spawn{};
    OwnedActorSpawnService owned_spawn{};
    ActorListService actor_list{}; // EC anchor source78A1C
    GlobalWordService global_words{};
    ProcessBudgetService process_budget{};
    BaseAnimation7DService base_animation7d{};
    SecondaryAnimationService secondary_animation{};
    ActorPhysicalWordService physical_words{};
    ActorAnimationMaskService animation_mask{};
    PrimaryInputReadService primary_input{};
    PrimaryInputReadService actor_contact_halves{};
    StoryBookLoadService story_1f8{};
    ActorIteratorService actor_iterator{};
    ActorReferenceService actor_refs{};
    ActorFieldWordService actor_field_words{};
    RawWordStoreService raw_word_store{};
    ActorTriggerEventService actor_trigger_event{};
    ActorBroadcastEventService actor_broadcast_event{};
    SourceTrigonometryService source_trigonometry{};
    ActorWaypointLinkBackupService actor_waypoint_link_backup{};
    ActorListService actor_list_171{}; // 171 anchor source78A28, deliberately distinct
    SceneTextureRelativeService scene_texture_relative{};
    ActorCameraBindService camera_c6{};
    ActorCameraBindService dialogue_109{};
    ActorCameraBindService root_b4{};
    ActorCameraBindService player_c7{};
    ParticleTemplateCopyService template_copy_18d{};
    ParticleBuilderVectorService particle_builder_vector{};
    ParticleBuilderScalarService particle_builder_scalar{};
    ActorStartup40Service startup40{};
    ActorCollision14CService collision14c{};
    ActorField82Service field82{};
    ActorHalfTripleService half_triple_d3{};
    PoseRestoreService pose_restore70{};
    PoseRestoreService camera_pose_copy1ab{};
    PoseRestoreService root_pose_copyf5{}; //381C0: full ROOT78A1C pose, not camera78A28.
    ActorLocalReferenceService actor_local_refs{};
    ActorAudioQuery121Service audio_query121{};
    struct {void* user=nullptr;bool (*query)(void*,std::int32_t,std::int32_t&)=nullptr;bool (*invalidate_request)(void*)=nullptr;} audio_position9b{};
    SceneTransition201Service scene_transition201{};
    ActorSoundStart99Service sound_start99{};
    struct {void* user=nullptr;bool (*resume)(void*,const ActorState&,std::int32_t,std::uint32_t,std::int32_t&)=nullptr;} sound_resume9c{};
    ActorSoundStartDEService sound_startde{};
    ActorMotion3DService motion3d{};
    ActorStringVoiceService string_voice{};
    ActorSoundStartD0Service sound_startd0{};
    ActorSoundStartDEService sound_start9d{};
    struct {void* user=nullptr;bool (*resume)(void*,const ActorState&,std::int32_t,std::uint32_t,std::int32_t&)=nullptr;} sound_resume9e{}; // ASL 0x9D (0x391C4): the D0 request shape on audio manager 1 with the 0x99-style pushed result (appended ABI)
    ActorSoundVolumeE1Service sound_volume_e1{};
    ActorSoundPitchE5Service sound_pitch_e5{};
    ActorParticleEmit1A3Service particle_emit1a3{};
    ActorParticleEmit1A4Service particle_emit1a4{};
    ParticleBuilderEmitService particle_emit1a7{};
    ActorMiscWordService misc_words{};
    TriggerStorageService trigger_storage{};
    WorldTextReadService world_text{};
    Angle138Service angle138{};
    ActorDistance12CService distance12c{};
    ActorPointC5Service point_c5{};
    ActorWallService wall1b6{};
    ActorFloorService floor_c0{};
    ActorDirectionReadService direction_fields{};
    PoseBackupService pose_backup71{};
    PlayerFieldReadService player_field20{};
    PlayerFieldReadService root_field1c{};
    PlayerFieldReadService shared_field26{}; //3DD30: target is [78A24], independently of root/player.
    PlayerFieldReadService parent_field1a{}; // Source3DCC4 reads callerD8, independently of selectedDC.
    PlayerFieldReadService iterator_field24{};
    ActorListApplyService actor_list_ec_apply{}; // Immediate EC effect on unpublished canonical owner.
    ActorListApplyService actor_list_ed_apply{}; // Immediate insert-before root.
    ActorListApplyService actor_list_170_apply{}; // Immediate insert-before current camera anchor.
    ActorListApplyService actor_list_171_apply{}; // Immediate171 effect using current camera anchor.
    ActorParticleRelease164Service particle_release164{}; // ASL 0x164 (appended ABI)
    ActorLivesStepBEService lives_be{}; // ASL 0xBE (appended ABI)
    ScriptWordStoreService script_word_store42{}; // ASL 0x42 (appended ABI)
    ActorMapPieceSwapService map_piece_swap10f{}; // ASL 0x10F (appended ABI)
    SceneTransition201Service fade_request_f9{}; // ASL 0xF9 (appended ABI)
    SceneTransition201Service fade_request_fa{}; // r607: ASL 0xFA (0x37874) fade-in cases of 2A2C8 (appended ABI)
    // r607: ASL 0x172 (0x375FC) direct scene change (episode, level, map raw words, bottom to top) (appended ABI)
    struct {void* user=nullptr;bool (*request)(void*,std::uint32_t,std::uint32_t,std::uint32_t)=nullptr;} scene_transition172{};
    ParticleTemplateCopyService template_release_18f{}; // ASL 0x18F (appended ABI)
    PoseRestoreService parent_pose_copye9{}; // ASL 0xE9 (0x38504): pose words +0x24..+0x43 copied from the actor stored at +0xD8 (appended ABI)
    ActorAnimationClear1D1Service animation_clear1d1{};
    ActorAnimationClear1D1Service animation_clear1d8{}; // ASL 0x1D8 (appended ABI) // ASL 0x1D1 (appended ABI)
    ActorByteClear11EService byte_clear11e{}; // ASL 0x11E (appended ABI)
    ActorSoundStop98Service sound_stop98{}; // ASL 0x98 (appended ABI)
    ActorSoundStartA7Service sound_starta7{}; // ASL 0xA7 (appended ABI)
    ActorTextureRemap1FCService texture_remap1fc{}; // ASL 0x1FC (appended ABI)
    ActorListApplyService actor_list_1e7_apply{}; // ASL 0x1E7 (0x3FF14): move the executing actor to the normal list tail (appended ABI).
    ProcessProjectionService projection1c0{}; // Appended service; same process projection, staged by native actor transaction.
    ActorTriggerPresenceService trigger_presence1f9{}; // Appended ABI: read-only41E6C on SAME staged trigger arena.
    BoundActorWordBorrowService book_field29{}; // Appended ABI:3E024/3C560 reference through current78A2C.
    WorldLabelService world_labels{}; // Appended Context ABI, original202/1B3.
    ActorCollisionC4Service collision_c4{}; // r607: ASL 0xC4 (appended ABI)
    ProgressDirtyService progress_dirty{}; // r607: ASL 0x81 other modes (appended ABI)
    TriggerSlotWordService trigger_slot_word{}; // r607: ASL 0xD/0xE/0xF (appended ABI)
    ParentLocalService parent_locals{}; // r607: ASL 0x18/0x19/0x3E (appended ABI)
    ActorListApplyService actor_list_181_apply{}; // r607: ASL 0x181 (0x3FECC): move the executing actor to the normal list head (appended ABI)
    // r607: ASL 0x3 (0x3EA3C) debug block skip side effect: the debug text line word 0x7C7E4 (frame prefix raw_7c7e4) += 12 (appended ABI)
    struct {void* user=nullptr;bool (*advance)(void*)=nullptr;} debug_line{};
    // r607: ASL 0x152 (0x420D4 -> 0x1E0E0): add a per-frame light owned by the executing actor at its position: (type = popped >> 12,
    // raw radius word, count = popped >> 12) (appended ABI)
    struct {void* user=nullptr;bool (*add)(void*,const ActorState&,std::uint32_t,std::int32_t,std::uint32_t)=nullptr;} actor_lights{};
    // r607: ASL 0x13D (0x3F45C) scene light record (records 0x79438, grid 0x79174) nearest the popped (x,y,z): the exact original
    // record address or 0; ASL 0x13E (0x3F5B4) validates a record address for the popped intensity (lighting presentation only).
    struct {void* user=nullptr;bool (*find)(void*,const std::array<std::int32_t,3>&,std::uint32_t&)=nullptr;
        bool (*set)(void*,std::uint32_t,std::int32_t)=nullptr;} scene_lights{};
    // r607: ASL 0x1EC (0x41F88) save point: progression marks + 339F8, then the in-game save screen (77610 := 2) (appended ABI)
    struct {void* user=nullptr;bool (*open)(void*)=nullptr;} save_screen{};
    // r607 item 156: level-setup scalars 0x7BA74 / 0x7C844 (read 0x07 161 / 162, write 0x40 161 / 162) (appended ABI)
    struct {void* user=nullptr;bool (*read)(void*,std::int32_t,std::int32_t&)=nullptr;bool (*store)(void*,std::int32_t,std::uint32_t)=nullptr;} scene_shared161{};
    // r607 item 174: raw [0x7C874] (last E3 store of the current level) for read selector 160 (appended ABI)
    struct {void* user=nullptr;bool (*read)(void*,std::uint32_t&)=nullptr;} scene_e3_read{};
    std::array<SceneSharedWordService,4> resource_words{}; // Same initialized resource owner
};
inline const SceneSharedWordService* scene_shared_service(const Context& c,std::int32_t token)noexcept{if(token==0x7c6e4)return &c.scene_shared137;if(token==0x7ba88)return &c.scene_shared_ba88;for(unsigned n=0;n<4;++n)if(std::uint32_t(token)==resource_shared_address(115+n))return &c.resource_words[n];return nullptr;}
enum class Status {
    Yielded, Waiting, Disabled, Stopped, ScriptEnd,
    UnsupportedOpcode, InvalidArgument, TruncatedOperand, BadLocal,
    BadGlobal, StackUnderflow, StackOverflow, InvalidTarget,
    InvalidDialogue, EventOverflow, BudgetExceeded, BadReference, BadProgress,
    Planned, // only NpcDialoguePlan: data ready, no script/audio phase executed
    // Named refusals for the extended operation subset. A registered operation
    // whose remaining effect cannot be completed natively never degrades into a
    // silent no-op; it refuses with the specific reason below.
    UnsupportedActorField, // 07/40 selector has no established native meaning
    MissingService,        // operation needs a caller-owned service not supplied
    UnsupportedService,    // remaining effect is original RAM/hardware state
    ServiceOverflow,       // bounded trigger-registration list is full
    ArithmeticTrap        // original checked arithmetic BREAK, refused atomically
};
// Operation0C copies a trigger descriptor out of the script into the actor's
// original trigger slot (actor+A8) and rewrites the slot's continuation. The
// native port owns no original trigger table, so it publishes the proven
// descriptor as a typed record; the caller owns slot storage and scheduling.
struct TriggerRegistration {
    std::uint16_t slot = 0;            // original actor+A8 slot index (operand2)
    std::size_t target_word = 0;       // script word of the copied descriptor
    std::uint32_t type = 0;            // original slot+0
    std::int32_t argument = 0;         // original slot+4 after the type transform
    std::size_t continuation_word = 0; // original slot+8 as a script word index
    std::uint32_t fourth = 0;          // original slot+C (pre-transform slot+4)
    std::size_t instruction_word = 0;
    std::uint32_t original_handler = 0;
};
// Allocation hint only; registration count is bounded by this tick's opcode budget.
inline constexpr std::size_t initial_trigger_registration_reserve = 8;
// Native bound on the original actor trigger-slot index (actor+A8, 16 bytes per
// slot). The original capacity comes from the actor record; the native model has
// no trigger table, so a slot at or above this bound refuses as InvalidArgument.
inline constexpr std::size_t max_trigger_slots = 64;
struct Result {
    Status status = Status::InvalidArgument;
    std::size_t executed = 0, instruction_word = 0, event_count = 0;
    std::uint16_t opcode = 0;
    std::array<Event, max_events> events{};
    std::vector<TriggerRegistration> triggers;
    std::size_t trigger_count = 0,trigger_applied_count=0;
    //109 assigns original8A2C. Apply this typed assignment before requests;
    // retain it in Context for subsequent dispatch quanta. No host side effect.
    bool dialogue_owner_assigned = false;
    bool dialogue_owner_applied = false;
    std::int32_t dialogue_owner = -1;
    // D9: any successful births, count, and most recent id/instruction.
    // OwnedActorSpawnService retains ALL births in its canonical transaction;
    // it must admit fresh allocator state on each invocation and publish only
    // after the whole quantum is accepted. Legacy ActorSpawnService has one
    // capacity/output snapshot and still permits at most one birth per tick.
    bool actor_spawn_owned=false;
    bool actor_spawned = false;
    std::uint32_t actor_spawn_count = 0;
    std::uint32_t animation_mask_count = 0; // Pending successful1D4 writes, not publication.
    std::uint32_t random_draw_count = 0; // Pending callback calls; publication belongs to process owner.
    std::int32_t spawned_actor_id = -1;
    std::size_t spawn_instruction_word = 0;
    hp1native::ActorD9LinkEffects spawn_link_effects{};
    // Operation0xEC published list moves in execution order. The caller applies
    // them to its own active-actor list; the VM changed no list itself.
    std::array<ActorListMoveRequest, max_actor_list_moves> list_moves{};
    std::size_t list_move_count = 0;
    // Opcodes0x118/0x119 publish the original RAM789AC nesting counter as it
    // stands after this quantum, so a caller that keeps only the Result can read
    // "a script owns the frame" as the simple predicate (!= 0). The value always
    // mirrors the caller-owned Globals word on every return path.
    std::int32_t script_frame_counter = 0;
    std::array<ValueKind,global_count> value_kind{};
    std::array<std::uint32_t,global_count> value_origin{};
    bool script_owns_frame = false;
    // Host writeback receipt: a push/replacement writes its source cell even
    // if it stores the same typed value, or is popped before tick returns.
    std::array<bool,max_stack> stack_written{};
};
struct OperationEvidence {
    std::uint16_t opcode = 0;
    std::uint8_t following_words = 0;
    std::uint32_t original_handler = 0;
    const char* name = nullptr;
};
// Null means unsupported. No Croc/HP2 opcode numbering is substituted.
const OperationEvidence* operation_evidence(std::uint16_t opcode) noexcept;
// One original36EC4 dispatch quantum, bounded by budget<=65536.
// Earlier completed operations remain on refusal; the failing operation does
// not consume its opcode/operands or mutate stack/locals/globals/events.
// No unsupported command is ignored. The caller owns scheduling/trigger state;
// this function alone does not prove a whole NPC/player interaction.
Result tick(const ScriptView&, ActorState&, Globals&, const Context&,
            std::size_t budget = 256) noexcept;
// Confirmed3C560/3C8F0 field subset. Values already use original Q12 units.
bool read_position_field(const ActorState&, std::uint16_t field,
                         std::int32_t& value) noexcept;
bool write_position_field(ActorState&, std::uint16_t field,
                          std::int32_t value) noexcept;
bool read_rotation_field(const ActorState&,std::uint16_t,std::int32_t&) noexcept;
bool write_rotation_field(ActorState&,std::uint16_t,std::int32_t) noexcept;
// Static-map36B54..36C98 + constructor34AB0..34AF8 copy the parameter
// prefix in natural order. Remaining locals are zeroed by original42A00.
// This initializer owns no renderer/model/trigger/scheduler effects.
bool initialize_actor_locals(ActorState&, std::size_t local_count,
                             const std::int32_t* parameters,
                             std::size_t parameter_count) noexcept;
// Only the exact script6+1924..19BC talk-radius/state selection. This does
// not execute earlier animation, model, progression-allocation or trigger
// initialization. The caller retains their distinct native responsibilities.
bool initialize_npc_talk_radius(const ScriptView&, ActorState&) noexcept;
enum class NpcProgressGate {
    UnsupportedScript, InvalidState, MissingProgress, InvalidProgressId,
    StoppedByBit, WaitingForBit, Admitted
};
struct NpcProgressDecision {
    NpcProgressGate gate = NpcProgressGate::UnsupportedScript;
    std::size_t source_byte = 0;
    std::int32_t progress_id = -1;
};
// Only startup16FC..1728: a positive local2 bit terminates the actor,
// nonzero local1 waits until its bit is set. Admitted is this checkpoint,
// not a claim that remaining model/path/animation/trigger init completed.
NpcProgressDecision evaluate_npc_progress_gate(const ScriptView&,
                                              const ActorState&,
                                              const Context&) noexcept;
struct NpcModelReference {
    std::uint32_t dpsx_offset = 0;
    std::size_t reference_byte = 0, consumer_byte = 0;
};
// Typed original17BC B1 operand2458 ->17C4op54 (model+C8). Caller must
// resolve the offset against the owned native model archive; no pointer cast.
// Success alone does not select an animation or render an actor.
bool npc_model_reference(const ScriptView&, NpcModelReference&) noexcept;
struct NpcProgressInitObservation {
    bool available = false;
    bool has_waypoints = false; // original actor+14 via field100
    std::uint16_t saved_level_number = 0; // field89 LHU82424, not mode flag
};
enum class NpcProgressInitStatus {
    Applied, UnsupportedScript, InvalidState, MissingProgress, AllocationLimit
};
struct NpcProgressInitResult {
    NpcProgressInitStatus status = NpcProgressInitStatus::UnsupportedScript;
    std::size_t scalar_allocations = 0, bit_allocations = 0;
};
// Only162C..16FC, before the stop/wait checkpoint; no model/pose/path init.
// Includes original field126/127 side effects in source order, atomically.
NpcProgressInitResult initialize_npc_progress_slots(const ScriptView&,
    ActorState&, ProgressState&, ProgressAllocation&,
    const NpcProgressInitObservation&) noexcept;
// Only19C0..19E8, after actual stop/wait admission and talk-radius selection.
// Seeds the source auto-request scalar; does not request/play dialogue.
bool initialize_npc_auto_request(const ScriptView&, const ActorState&,
                                 ProgressState&) noexcept;
bool progress_bit(const ProgressState&, std::int32_t id, bool& value) noexcept;
bool set_progress_bit(ProgressState&, std::int32_t id, bool value) noexcept;

// Source4534C/5FD58: wrapped position differences >>6, signed16 squares,
// low32 sum. Returns the exact scalar read by original actor field77.
std::int32_t squared_distance_q12(const std::array<std::int32_t,3>&,
                                  const std::array<std::int32_t,3>&) noexcept;
// Source37B04 masks subtraction to24bits, subtracting0x1000000 when the
// result exceeds0x7FF000 (the original threshold, including fractional bits).
std::int32_t angle_difference_q12(std::int32_t, std::int32_t) noexcept;
// Harry script11+4588..45BC: global8 Square bit + local58<=0 => global54.
// action_edges is a logical action mask supplied by the native input layer.
std::int32_t manual_talk_request(std::uint32_t action_edges,
                                 std::int32_t player_local58) noexcept;

struct NpcObservation {
    bool available = false; // complete native observation, never assumed
    std::array<std::int32_t,3> player_position_q12{};
    std::int32_t npc_yaw_q12 = 0, player_yaw_q12 = 0;
    // Original field74/4547C = ratan2(playerX-npcX,playerZ-npcZ)&FFF <<12.
    // Native caller supplies its bearing; approximation must be labelled by
    // the caller if it uses a different angle quantization than original.
    std::int32_t bearing_npc_to_player_q12 = 0;
    std::uint32_t player_flags_a0 = 0;
    bool dialogue_active = false, dialogue_target_active = false;
};
enum class NpcGate {
    UnsupportedScript, MissingObservation, InvalidState, MissingProgress,
    State4, TooFar, DialogueBusy, PlayerFlag2Clear, NoLines,
    Global4, Global2Bit100, Type2, NpcFacing, PlayerFacing, NpcState,
    InvalidProgressId, Eligible, Requested
};
struct NpcDecision {
    NpcGate gate = NpcGate::UnsupportedScript;
    std::size_t source_byte = 0; // first original condition/call location
    std::int32_t squared_distance = 0;
    bool eligible = false, requested = false;
    // Requested names the original conversation entry, not an assertion
    // that its camera/animation/audio setup has already executed.
    std::size_t conversation_entry_byte = 0;
};
NpcDecision evaluate_npc_request(const ScriptView&, const ActorState&,
                                 const Globals&, const Context&,
                                 const NpcObservation&) noexcept;
// On Requested, the caller consumes global54 (sets it to0) as original1C50
// does, then starts its native conversation. Merely observing Requested
// neither consumes input nor executes the original camera/animation setup.
struct NpcDialoguePlan {
    Status status = Status::InvalidArgument;
    std::int32_t owner = -1;
    std::size_t event_count = 0;
    std::array<Event,6> events{};
    // Apply only after the native dialogue sequence completes; original
    //6E4/700 update the progression bit after displaying the selected lines.
    bool completion_bit_valid = false;
    std::int32_t completion_bit_id = -1;
    bool completion_marks_local29 = false; // original first/second groups
};
// Original script6 selector738..800 and guarded request654..664, ported as
// a native whole-conversation data plan. Status::Planned is success; zero
// events means no displayed lines. No ASL completion prerequisite;
// camera/animation, input routing and page/audio scheduling remain caller-owned.
NpcDialoguePlan plan_npc_dialogue(const ScriptView&, const ActorState&,
                                  const Context&) noexcept;
} // namespace hp1_native::gameplay
