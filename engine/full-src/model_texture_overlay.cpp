#include "model_texture_overlay.h"
#include <utility>
namespace hp1native { namespace {
using Descriptor=std::array<std::uint8_t,12>;
unsigned half(const Descriptor& d,unsigned offset){return d[offset]|unsigned(d[offset+1])<<8;}
void put_half(Descriptor& d,unsigned offset,unsigned n){d[offset]=std::uint8_t(n);d[offset+1]=std::uint8_t(n>>8);}
bool valid(const ModelTextureOverlay& s,std::uint64_t owner,std::uint64_t lifetime){
    if(!s.ready||!owner||!lifetime||s.owner!=owner||s.lifetime!=lifetime||s.journal_count>16||
        s.temporary_base>65519||s.descriptors.size()!=std::size_t(s.temporary_base)+16)return false;
    for(const auto& faces:s.face_textures)for(auto texture:faces)if(texture>=s.temporary_base+s.journal_count)return false;
    for(unsigned i=0;i<s.journal_count;++i){const auto& e=s.journal[i];
        if(e.model>=s.face_textures.size()||e.face>=s.face_textures[e.model].size()||e.previous_texture>=s.temporary_base+i)return false;
    }
    auto restored=s.face_textures;
    for(unsigned i=s.journal_count;i;--i){const auto& entry=s.journal[i-1];
        if(restored[entry.model][entry.face]!=s.temporary_base+i-1)return false;
        restored[entry.model][entry.face]=entry.previous_texture;
    }
    for(const auto& faces:restored)for(auto texture:faces)if(texture>=s.temporary_base)return false;
    return true;
}
bool fail(std::string& error,const char* why){error=why;return false;}
}
bool validate_model_texture_overlay(const ModelTextureOverlay& current,std::uint64_t owner,std::uint64_t lifetime,std::string& error){
    if(!valid(current,owner,lifetime))return fail(error,"Texture overlay journal history/ownership invalid");
    error.clear();return true;
}
bool prepare_texture_descriptor_overlay(const TpsxImage& image,std::uint64_t owner,std::uint64_t lifetime,ModelTextureOverlay& out,std::string& error){
    if(!owner||!lifetime||!valid_tpsx_image_extent(image)||
        image.descriptors.size()!=std::size_t(image.stored_descriptor_count)+16||image.stored_descriptor_count>65519)
        return fail(error,"Texture descriptor resource ownership/count unavailable");
    ModelTextureOverlay result;result.ready=true;result.owner=owner;result.lifetime=lifetime;
    result.temporary_base=image.stored_descriptor_count;result.descriptors=image.descriptors;
    out=std::move(result);error.clear();return true;
}
bool prepare_model_texture_overlay(const ActorArchive& archive,const TpsxImage& image,std::uint64_t owner,std::uint64_t lifetime,ModelTextureOverlay& out,std::string& error){
    if(!owner||!lifetime||!valid_tpsx_image_extent(image)||archive.textures.size()!=image.stored_descriptor_count||
        image.descriptors.size()!=std::size_t(image.stored_descriptor_count)+16||image.stored_descriptor_count>65519)
        return fail(error,"Texture overlay resource ownership/count unavailable");
    for(unsigned i=0;i<image.stored_descriptor_count;++i)if(archive.textures[i].raw!=image.descriptors[i])return fail(error,"Texture overlay descriptor binding differs");
    ModelTextureOverlay result;
    if(!prepare_texture_descriptor_overlay(image,owner,lifetime,result,error))return false;
    for(const auto& model:archive.models){std::vector<std::uint16_t> faces;
        for(const auto& face:model.faces){if(face.texture>=result.temporary_base)return fail(error,"Texture overlay original face lacks descriptor");faces.push_back(face.texture);}
        result.face_textures.push_back(std::move(faces));
    }
    out=std::move(result);error.clear();return true;
}
bool plan_model_texture_remap(const ModelTextureOverlay& current,std::uint64_t owner,std::uint64_t lifetime,std::uint32_t model,std::uint32_t start_face_q12,std::uint32_t target,ModelTextureOverlay& out,std::string& error){
    const auto start=start_face_q12>>12;
    if(!valid(current,owner,lifetime)||model>=current.face_textures.size()||start>=current.face_textures[model].size()||target>=current.temporary_base)
        return fail(error,"Texture remap lacks owned model/face/descriptor/journal");
    auto result=current;
    const auto anchor=result.face_textures[model][start];
    const auto anchor_at=std::size_t(anchor);
    for(std::size_t face=start;face<result.face_textures[model].size();++face){
        const auto old=result.face_textures[model][face];
        const auto& source=result.descriptors[old];const auto& a=result.descriptors[anchor_at];
        const bool compatible=old==anchor||(half(source,6)==half(a,6)&&half(source,2)==half(a,2)&&
            (half(source,4)==half(a,4)||half(source,4)==half(a,0)||half(source,4)==half(a,10)||half(source,4)==half(a,8)));
        if(!compatible||result.journal_count==16)continue;
        auto& destination=result.descriptors[result.temporary_base+result.journal_count];
        const auto& replacement=result.descriptors[target];
        // Only original target descriptors are admitted in this bounded API;
        // source may be an already occupied temporary slot from an earlier call.
        put_half(destination,2,half(replacement,2));
        const auto page=half(replacement,6);put_half(destination,6,page&0x40?page-0x20:page);
        const unsigned xs[4]={0,4,8,10},ys[4]={1,5,9,11};
        const unsigned swapped_x[4]={4,0,10,8},swapped_y[4]={5,1,11,9};
        for(unsigned i=0;i<4;++i){
            destination[xs[i]]=replacement[source[10]<source[0]?xs[i]:swapped_x[i]];
            destination[ys[i]]=replacement[source[11]<source[9]?ys[i]:swapped_y[i]];
        }
        const auto index=result.journal_count;
        result.journal[index]={model,std::uint32_t(face),old};
        ++result.journal_count;
        result.face_textures[model][face]=std::uint16_t(result.temporary_base+index);
    }
    out=std::move(result);error.clear();return true;
}
bool plan_model_texture_restore(const ModelTextureOverlay& current,std::uint64_t owner,std::uint64_t lifetime,ModelTextureOverlay& out,std::string& error){
    if(!valid(current,owner,lifetime))return fail(error,"Texture restore lacks owned journal/resource lifetime");
    auto result=current;
    for(unsigned i=result.journal_count;i;--i){const auto& entry=result.journal[i-1];result.face_textures[entry.model][entry.face]=entry.previous_texture;}
    result.journal_count=0;
    out=std::move(result);error.clear();return true;
}
}
