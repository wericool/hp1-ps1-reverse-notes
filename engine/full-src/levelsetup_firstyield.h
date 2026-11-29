#pragma once
#include "levelsetup_template.h"
#include "word_arena.h"
namespace hp1native {
class LevelSetupFirstYieldProfile {
    struct Store {std::uint32_t buffer=0,word=0,value=0;};
    bool ready_=false;
    CastleHubLevelRecords source_;
    WordArenaProfile arena_;
    std::uint32_t owner_=0,script_=0;
    std::array<std::uint32_t,8> selectors_{};
    std::array<std::array<Store,6>,8> stores_{};
    friend struct LevelSetupFirstYieldAccess;
    friend bool prepare_levelsetup_firstyield(const std::filesystem::path&,const CastleHubLevelRecords&,LevelSetupFirstYieldProfile&,std::string&);
};
struct LevelSetupFirstYieldCall {
    bool observed=false;
    ParticleTemplateOwner owner;
    std::uint32_t source_byte=0;
    std::uint64_t sequence=0,arena_generation=0;
};
struct LevelSetupSharedWords {
    bool field89_known=false,e3_known=false,ba88_known=false; // ba88: same-world scalar 0x7BA88 (zeroed by the 0x2D440 level-setup store)
    std::uint32_t raw_7c6e4=0,raw_7c874=0,raw_7ba88=0;
    // r607 item 156: 0x7BA74 / 0x7C844 (read 0x07 161 / 162, write 0x40 161 / 162), zeroed by the same level-setup function (0x2D4E0 / 0x2D4D8).
    bool w161_known=false;std::array<std::uint32_t,2> raw_161_162{};
    std::uint64_t last_sequence=0;
    std::uint64_t generation=0; // Native same-world admission, not source RAM.
    // Original1FA's seven distinct GP words; no initial value is fabricated.
    std::array<std::uint32_t,7> texture_relative_words{};
    std::array<bool,7> texture_relative_known{};
};
class OwnedLevelSetupSharedWords {
    LevelSetupSharedWords state_;
    friend struct LevelSetupFirstYieldAccess;
    friend struct SceneSharedStoreAccess;
public:
    const LevelSetupSharedWords& snapshot() const noexcept{return state_;}
};
struct LevelSetupTables {
    bool known=false;
    // G2C,G31,G32,G2D,G2E: independent owned allocations, never host pointers.
    std::array<WordArenaBuffer,5> buffers;
    ParticleTemplateOwner producer;
    std::uint64_t sequence=0;
};
struct LevelSetupFirstYieldResult {
    bool yielded=false;
    std::uint32_t source_next=0,allocations=0,stores=0,copies=0;
    std::uint64_t sequence=0;
};
bool prepare_levelsetup_firstyield(const std::filesystem::path&,const CastleHubLevelRecords&,LevelSetupFirstYieldProfile&,std::string&);
// Complete own778..7D0 including both mandatory helpers and8A's zero-wait
// yield. Caller must establish actual save/boot/normal-queue/arena provenance.
// NULL allocation or unknown source refuses this whole host transaction; the
// allocator leaf itself retains its original busy-before-NULL semantics.
bool execute_levelsetup_firstyield(const LevelSetupFirstYieldProfile&,const CastleHubLevelRecords&,
    const LevelSetupFirstYieldCall&,const LevelSetupTemplateResult&,const LevelSetupGlobal0&,
    ActorInstance&,hp1_native::gameplay::ActorState&,const OwnedSelectedProgressImage&,
    const hp1_native::gameplay::ProgressState&,hp1_native::gameplay::Globals&,
    OwnedWordArena&,OwnedLevelSetupSharedWords&,LevelSetupTables&,LevelSetupFirstYieldResult&,std::string&);
}
