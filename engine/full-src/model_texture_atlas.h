#pragma once
#include "model_texture_overlay.h"
namespace hp1native {
struct ModelTextureAtlas {
    ActorRenderMesh mesh;
    std::uint32_t width=0,height=0;
    std::vector<std::uint8_t> rgba,stp;
};
// Windows atlas policy: original unrounded texels, inclusive bounds, one-pixel
// edge gutters and texel-center UVs. Descriptor identity separates CLUT variants.
// Raw STP is retained independently of binary-alpha RGB projection.
// Input mesh must be the existing evaluated face-expanded model topology.
// Authored archive/image descriptors establish source provenance; the shared
// overlay supplies current animated/remapped UVs, CLUTs and page selections.
bool prepare_model_texture_atlas(const ActorArchive&,std::uint32_t model,
    const ActorRenderMesh&,const ModelTextureOverlay&,const TpsxImage&,
    ModelTextureAtlas&,std::string&);
}
