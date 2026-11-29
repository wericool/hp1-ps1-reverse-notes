#pragma once
#include "levelsetup_prefix.h"
#include "particle_templates.h"
namespace hp1native {
class LevelSetupTemplateProfile {
    bool ready_=false;
    ParticleTemplateSourceProfile kernel_;
    CastleHubLevelRecords source_;
    std::uint32_t script_=0,owner_=0;
    friend struct LevelSetupTemplateAccess;
    friend bool prepare_levelsetup_template(const std::filesystem::path&,
        const CastleHubLevelRecords&,LevelSetupTemplateProfile&,std::string&);
};
struct LevelSetupTemplateCall {
    bool observed=false;
    ParticleTemplateOwner owner;
    std::uint64_t sequence=0;
};
struct LevelSetupGlobal0 {
    bool known=false;
    ParticleTemplateHandle handle; // absent is a known NULL only when known=true
    ParticleTemplateOutcome outcome=ParticleTemplateOutcome::Written;
    ParticleTemplateOwner producer;
    std::uint64_t sequence=0;
    std::uint32_t raw_coordinate=0; // original diagnostic coordinate, never dereferenced
};
struct LevelSetupTemplateResult {
    std::uint32_t source_next=0,kernel_calls=0;
    std::uint64_t sequence=0;
};
bool prepare_levelsetup_template(const std::filesystem::path&,
    const CastleHubLevelRecords&,LevelSetupTemplateProfile&,std::string&);
// Own6E8..778 after a current prefix receipt. Current pool/writer order must be
// established separately. Atomically commits the pool, frame, typed G0 and result.
// Does not execute the later field89 store, helpers, scheduler or main boot.
bool execute_levelsetup_template(const LevelSetupTemplateProfile&,
    const CastleHubLevelRecords&,const LevelSetupTemplateCall&,
    const LevelSetupPrefixLedger&,const LevelSetupPrefixResult&,ActorInstance&,
    hp1_native::gameplay::ActorState&,OwnedParticleTemplates&,LevelSetupGlobal0&,
    LevelSetupTemplateResult&,std::string&);
}
