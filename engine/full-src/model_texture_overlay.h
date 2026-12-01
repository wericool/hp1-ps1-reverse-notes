#pragma once
#include "actor_asset.h"
#include "tpsx_image.h"
namespace hp1native {
// One shared resource set, not a private material override per actor.
// Stable model/face IDs replace original journal pointers.
struct ModelTextureJournalEntry {
    std::uint32_t model=0,face=0;
    std::uint16_t previous_texture=0;
};
struct ModelTextureOverlay {
    bool ready=false;
    std::uint64_t owner=0,lifetime=0;
    std::uint32_t temporary_base=0,journal_count=0;
    std::vector<std::vector<std::uint16_t>> face_textures;
    std::vector<std::array<std::uint8_t,12>> descriptors;
    std::array<ModelTextureJournalEntry,16> journal{};
};
// The caller supplies resource lifetime identity; no guest address is retained.
// Bind the actual loaded TPSX descriptors independently of actor face journals.
bool prepare_texture_descriptor_overlay(const TpsxImage&,std::uint64_t owner,
    std::uint64_t lifetime,ModelTextureOverlay&,std::string&);
bool prepare_model_texture_overlay(const ActorArchive&,const TpsxImage&,
    std::uint64_t owner,std::uint64_t lifetime,ModelTextureOverlay&,std::string&);
bool validate_model_texture_overlay(const ModelTextureOverlay&,std::uint64_t owner,
    std::uint64_t lifetime,std::string& error);
// Original42270 semantics, with owned-range preflight and atomic output.
// Raw target index is NOT Q12. Source face operand is unsigned SRL12.
// Only original target slots admitted; occupied temporary slots may be sources.
bool plan_model_texture_remap(const ModelTextureOverlay&,std::uint64_t owner,
    std::uint64_t lifetime,std::uint32_t model,std::uint32_t start_face_q12,
    std::uint32_t raw_target,ModelTextureOverlay&,std::string&);
// Original34E64 restores in reverse order; retained descriptor/journal bytes
// are not erased. This does not run the scheduler or callback itself.
bool plan_model_texture_restore(const ModelTextureOverlay&,std::uint64_t owner,
    std::uint64_t lifetime,ModelTextureOverlay&,std::string&);
}
