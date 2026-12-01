#include "native-graphics-game-frame.h"
#include "native-world-renderer.h"
#include "actor_asset.h"
#include "camera_pose.h"
#include "player_pose.h"
#include "scene_asset.h"
#include "model_texture_atlas.h"
#include "tpsx_wad.h"
#include "native-map-light.h"
#include "native-map-colour.h"
#include "native-map-pieces.h"
#include "native-map-piece-mesh.h"
#include "native-map-scene.h"
#include "native-particle-sprite.h"
#include "native-particle-trail.h"
#include "native-particle-cell.h"
#include "native-particle-cell-elision.h"
#include "native-effect-line.h"
#include "native-world-blend.h"
#include "native-actor-model-packets.h"
#include "native-actor-light-gte.h"
#include "native-actor-box-clip.h"
#include "native-rigid-actor-order.h"
#include "native-mode5-map-witness.h"
#include <map>
#include <set>
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <iostream>
namespace hp1native {
namespace {
std::uint32_t read_word(const ActorPoolRegion& region,std::uint32_t slot,unsigned offset,unsigned size=4){
    if(slot<region.base||!region.stride||(slot-region.base)%region.stride||offset+size>region.stride)
        throw std::runtime_error("Native render actor field layout unavailable");
    const auto at=std::size_t(slot-region.base)+offset;
    if(region.bytes.size()!=region.byte_known.size()||at+size>region.bytes.size())throw std::runtime_error("Native render actor field extent unavailable");
    std::uint32_t result=0;
    for(unsigned i=0;i<size;++i){if(region.byte_known[at+i]!=1)throw std::runtime_error("Native render consumed actor field unknown: "+std::to_string(offset+i));result|=std::uint32_t(region.bytes[at+i])<<(8*i);}
    return result;
}
std::int32_t signed_word(std::uint32_t v){std::int32_t r;std::memcpy(&r,&v,4);return r;}
std::uint32_t raw_word(const std::array<std::uint8_t,0x68>& v,unsigned at){return std::uint32_t(v[at])|std::uint32_t(v[at+1])<<8|std::uint32_t(v[at+2])<<16|std::uint32_t(v[at+3])<<24;}
std::vector<std::uint8_t> material_key(const ModelTextureOverlay& overlay,std::uint32_t model){
    if(!overlay.ready||model>=overlay.face_textures.size())throw std::runtime_error("Native render current model material unavailable");
    const auto& faces=overlay.face_textures[model];std::vector<std::uint8_t> key;key.reserve(2*faces.size()+16);
    std::set<std::uint16_t> used;
    for(auto id:faces){key.push_back(std::uint8_t(id));key.push_back(std::uint8_t(id>>8));used.insert(id);}
    for(auto id:used){if(id>=overlay.descriptors.size())throw std::runtime_error("Native render texture descriptor outside current overlay");
        key.insert(key.end(),overlay.descriptors[id].begin(),overlay.descriptors[id].end());}
    return key;
}
// Model vertex (normal) behind every mesh corner, in the face / perimeter order of player_pose assemble().
std::vector<std::uint32_t> corner_vertices(const ActorModel& model){
    constexpr unsigned perimeter[4]={1,0,2,3};std::vector<std::uint32_t> out;out.reserve(model.faces.size()*4);
    for(const auto& face:model.faces)for(unsigned c=0;c<(face.quad()?4u:3u);++c)out.push_back(face.vertices[perimeter[c]]);
    return out;
}
std::vector<Vertex> vertices(const ActorRenderMesh& mesh){
    std::vector<Vertex> out;out.reserve(mesh.vertices.size());for(const auto& v:mesh.vertices)out.push_back({v.x,v.y,v.z,v.u,v.v});return out;
}
}
struct NativeWorldRenderer::Impl {
    NativeActorBoxProfile box_profile;
    NativeRigidActorOrderProfile rigid_profile;
    NativeMode5MapProfile mode5_profile;
    std::set<std::uint32_t> box_cull_logged;
    RendererD3D11* renderer=nullptr;
    std::uint32_t owner=0,scene_base=0;std::uint64_t generation=0,last_ordinal=0,last_revision=0,process_id=0;
    std::uint64_t overlay_owner=0,overlay_lifetime=0;
    bool ready=false,map_uploaded=false;RendererD3D11::MeshId map=0;
    std::filesystem::path gam;
    CastleHubLevelRecords level;ActorArchive assets;TpsxImage texture;
    SourceCameraTables tables;Mat4 view{};
    NativeWorldRenderStats stats;
    struct ParticleImage {RendererD3D11::MeshId id=0;unsigned left=0,top=0,width=0,height=0;};
    std::map<std::array<std::uint8_t,12>,ParticleImage> particle_images;
    RendererD3D11::MeshId particle_flat=0;bool particle_flat_uploaded=false;
    bool world_blend_logged=false;
    std::uint64_t particle_cell_reads_elided=0;
    bool draw_particles(RendererD3D11& device,const NativeSourceViewState& view,const NativeWorldBlendDomain& worldBlend,std::string& error){
        const auto* particles=world?world->particle_boot():nullptr;const auto* scene=world?world->scene():nullptr;
        const auto* visibility=world?world->source_visibility():nullptr;
        if(!particles||!particles->known||!scene||!visibility||!visibility->known){error="Particle sprite current world resources unavailable";return false;}
        NativeSourceProjection camera;camera.focal=view.projection.h_focal;camera.offset_x=256*65536;camera.offset_y=205*65536;
        for(unsigned i=0;i<32;++i)if((i<18||i>=20)&&view.view_known[i]!=1){error="Particle sprite current view byte unknown";return false;}
        for(unsigned i=0;i<9;++i)camera.rotation[i]=native_frustum_detail::s16(native_cell_detail::word(view.view.data(),2*i,2));
        for(unsigned i=0;i<3;++i)camera.translation[i]=native_cell_detail::word(view.view.data(),20+4*i);
        const auto record_index=[&](std::uint32_t pointer)->std::size_t{
            if(pointer<particles->allocation_base||(pointer-particles->allocation_base)%68)throw std::runtime_error("Particle sprite active pointer outside pool");
            const auto index=(pointer-particles->allocation_base)/68;if(index>=particles->records.size())throw std::runtime_error("Particle sprite active index outside pool");return index;};
        struct Pending {NativeParticleSprite sprite;unsigned order=0,bucket=0;std::vector<std::array<std::int16_t,2>> line;const NativeCounterEffectQuad* gouraud=nullptr;};std::vector<Pending> pending;
        std::vector<bool> seen(particles->records.size(),false);auto cursor=particles->active_head;unsigned ordinal=0;
        const auto* counterFrame=world->counter_effect_frame();
        if(counterFrame&&counterFrame->known&&counterFrame->pool_generation==particles->generation){
            if(counterFrame->process!=view.process_id){error="Counter draw process differs from source frame";return false;}
            // Coordinates were baked at51D44. A later fade/presentation callback
            // may change the current camera; never reproject or age them here.
            for(const auto& quad:counterFrame->quads){
                NativeParticleSprite sprite;sprite.xy=quad.xy;sprite.depth=quad.depth;sprite.semi=true;sprite.blend=1;
                pending.push_back({sprite,ordinal++,quad.bucket,{},&quad});
            }
        }else if(!native_counter_effects_empty(*particles)){error="Active counter draw has no completed source frame";return false;}

        while(cursor){const auto at=record_index(cursor);if(seen[at]){error="Particle sprite active list cyclic";return false;}seen[at]=true;
            const auto& r=particles->records[at];
            const auto get=[&](unsigned offset,unsigned size){std::uint32_t v=0;for(unsigned k=0;k<size;++k){if(!r.known.test(offset+k))throw std::runtime_error("Particle sprite consumed record byte unknown");v|=std::uint32_t(r.bytes[offset+k])<<(8*k);}return v;};
            const auto flags=get(0x14,4);cursor=get(0,4);
            if(!(flags&0x10000u)){
                bool visible=false;if(!native_particle_cell_visible(*scene,get(0x18,4),get(0x20,4),visibility->stamp,visible,error)){
                    bool irrelevant=false;
                    const auto* tail=world->scene_tail_pool();
                    if(!tail||!native_particle_tail_cell_body_empty(*scene,*tail,r,texture,tables,camera,irrelevant)||!irrelevant)return false;
                    if(!particle_cell_reads_elided++)std::cout<<"PC_PARTICLE_CELL_READ_ELIDED slot="<<at<<" original_body_empty=1 near_or_clip=1 both_cell_results_emit_zero=1 source_memory_fabricated=0\n";
                    error.clear();++stats.particle_sprite_culled;continue;
                }
                if(!visible){++stats.particle_sprite_culled;continue;}
            }
            if(flags&0x20000u){
                NativeParticleTrail trail;
                if(!prepare_native_particle_trail(r,camera,trail,error))return false;
                auto pixels=trail.visible?native_effect_line_pixels(trail.xy[0],trail.xy[1]):std::vector<std::array<std::int16_t,2>>{};
                if(!pixels.empty()){
                    NativeParticleSprite line;line.untextured=true;line.screen=trail.screen;line.depth=trail.depth;
                    line.semi=trail.semi;line.colour=trail.colour;line.writes_blend=false;line.inherits_blend=trail.semi;
                    const unsigned bucket=trail.screen?1u:(trail.depth>>5)<=256u?(trail.depth>>5):224u+(trail.depth>>8);
                    pending.push_back({line,ordinal++,bucket,std::move(pixels)});
                }else ++stats.particle_trail_culled;
            }
            NativeParticleSprite sprite;if(!prepare_native_particle_sprite(r,texture,tables,camera,sprite,error)){
                error+=" flags="+std::to_string(flags)+" slot="+std::to_string(at);return false;}
            if(!sprite.visible){++stats.particle_sprite_culled;continue;}
            const unsigned bucket=sprite.screen?1u:(sprite.depth>>5)<=256u?(sprite.depth>>5):224u+(sprite.depth>>8);
            pending.push_back({sprite,ordinal++,bucket,{}});
        }
        std::sort(pending.begin(),pending.end(),[](const auto& a,const auto& b){return a.bucket!=b.bucket?a.bucket>b.bucket:a.order>b.order;});
        unsigned blendMode=0,particleMode=0,particleBucket=0;bool particleKnown=false;
        for(auto& p:pending){
            bool blendKnown=worldBlend.select_before(p.bucket,particleKnown,particleMode,particleBucket,blendMode);
            if(!resolve_native_particle_blend(p.sprite,blendKnown,blendMode,error)){
                error+=" world_mask="+std::to_string(worldBlend.mask)+" uncertain="+std::to_string(worldBlend.uncertain)+" counters_empty="+std::to_string(native_counter_effects_empty(*particles))+" bucket="+std::to_string(p.bucket);return false;
            }
            if(p.sprite.inherits_blend&&std::getenv("HP1_LOG_MODE5_MAP_WRITERS"))std::cout<<"PC_MODE5_PARTICLE_BLEND render="<<view.renders<<" bucket="<<p.bucket<<" mode="<<p.sprite.blend<<" world_mask="<<worldBlend.mask<<" uncertain="<<worldBlend.uncertain<<" source_fields_forced=0\n";
            if(p.sprite.writes_blend){particleKnown=true;particleMode=p.sprite.blend;particleBucket=p.bucket;}
            if(!world_blend_logged&&p.sprite.inherits_blend){
                std::cout<<"PC_PARTICLE_ORDERED_BLEND mode="<<p.sprite.blend<<" bucket="<<p.bucket<<" world_mask="<<worldBlend.mask<<" bounded_writers="<<std::count_if(worldBlend.definite.begin(),worldBlend.definite.end(),[](unsigned m){return m!=0;})<<" unbounded_mask="<<worldBlend.unbounded_mask<<" source_fields_forced=0\n";world_blend_logged=true;
            }
        }
        if(!world_blend_logged&&worldBlend.select(blendMode)&&std::any_of(pending.begin(),pending.end(),[](const auto& p){return p.sprite.inherits_blend;})){
            std::cout<<"PC_PARTICLE_WORLD_BLEND mode="<<blendMode<<" writers="<<worldBlend.writers<<" mask="<<worldBlend.mask<<" counters_empty="<<native_counter_effects_empty(*particles)<<'\n';world_blend_logged=true;
        }
        constexpr unsigned xs[4]={4,0,10,8},ys[4]={5,1,11,9};
        for(const auto& p:pending){const auto& sprite=p.sprite;
            std::array<Vertex,4> corners;const float scale=float(device.height())/410.f;
            const float depth=sprite.screen?0.f:1.0000200004f-.020000400008f/(float(sprite.depth)/1024.f);
            for(unsigned c=0;c<4;++c)corners[c]={sprite.screen?float(sprite.xy[c][0])*float(device.width())/512.f:float(device.width())*.5f+(sprite.xy[c][0]-256.f)*scale,
                float(sprite.xy[c][1])*float(device.height())/256.f,depth,.5f,.5f};
            if(p.gouraud){
                if(!device.draw_effect_gouraud_quad(corners,p.gouraud->colour,true,1,true,error))return false;
                ++stats.counter_effect_draws;continue;
            }
            if(!p.line.empty()){
                if(!particle_flat_uploaded){if(!device.upload_effect_image(1,1,{128,128,128,255},{1},particle_flat,error))return false;particle_flat_uploaded=true;++stats.particle_image_uploads;}
                std::vector<std::array<Vertex,4>> quads;quads.reserve(p.line.size());
                const float sx=sprite.screen?float(device.width())/512.f:scale,sy=float(device.height())/256.f;
                const float ox=sprite.screen?0.f:float(device.width())*.5f-256.f*scale;
                for(const auto& pixel:p.line){const float x=ox+pixel[0]*sx,y=pixel[1]*sy;
                    quads.push_back({{{x,y,depth,.5f,.5f},{x+sx,y,depth,.5f,.5f},
                        {x,y+sy,depth,.5f,.5f},{x+sx,y+sy,depth,.5f,.5f}}});}
                if(!device.draw_effect_quads(particle_flat,quads,sprite.colour,sprite.semi,sprite.blend,!sprite.screen,error))return false;
                ++stats.particle_trail_draws;continue;
            }
            if(sprite.untextured){
                if(!particle_flat_uploaded){if(!device.upload_effect_image(1,1,{128,128,128,255},{1},particle_flat,error))return false;particle_flat_uploaded=true;++stats.particle_image_uploads;}
                if(!device.draw_effect_quad(particle_flat,corners,sprite.colour,sprite.semi,sprite.blend,!sprite.screen,error))return false;
                ++stats.particle_sprite_draws;continue;
            }
            const auto& descriptor=texture.descriptors[sprite.texture];
            auto it=particle_images.find(descriptor);
            if(it==particle_images.end()){
                ParticleImage next;unsigned right=0,bottom=0;next.left=next.top=255;
                for(unsigned c=0;c<4;++c){next.left=std::min(next.left,unsigned(descriptor[xs[c]]));right=std::max(right,unsigned(descriptor[xs[c]]));next.top=std::min(next.top,unsigned(descriptor[ys[c]]));bottom=std::max(bottom,unsigned(descriptor[ys[c]]));}
                next.width=right-next.left+1;next.height=bottom-next.top+1;
                std::vector<std::uint8_t> rgba(next.width*next.height*4),stp(next.width*next.height);
                for(unsigned y=0;y<next.height;++y)for(unsigned x=0;x<next.width;++x){TpsxPixel pixel;
                    if(!sample_tpsx_pixel(texture,descriptor,next.left+x,next.top+y,pixel,error))return false;
                    const auto at=y*next.width+x;std::copy(pixel.rgba.begin(),pixel.rgba.end(),rgba.begin()+4*at);stp[at]=pixel.stp?1:0;}
                if(!device.upload_effect_image(next.width,next.height,rgba,stp,next.id,error))return false;
                it=particle_images.emplace(descriptor,next).first;++stats.particle_image_uploads;
            }
            const auto& image=it->second;
            for(unsigned c=0;c<4;++c){corners[c].u=(float(descriptor[xs[c]]-image.left)+.5f)/image.width;corners[c].v=(float(descriptor[ys[c]]-image.top)+.5f)/image.height;}
            if(!device.draw_effect_quad(image.id,corners,sprite.colour,sprite.semi,sprite.blend,!sprite.screen,error))return false;
            ++stats.particle_sprite_draws;
        }
        return true;
    }
    struct Slot {
        bool uploaded=false;RendererD3D11::MeshId id=0;
        std::uint32_t model=0,base=0,frame=0;
        std::array<std::uint32_t,6> secondary{}; // r607: [3..5] = primary layer (clip+1, frame, mask)
        ActorRenderMesh authored;
        std::vector<Vertex> mapped;
        std::vector<std::uint8_t> material;
        std::vector<std::array<std::int16_t,9>> groups;bool keep_group0=false; // r607 item 98: pose group rotations for normals
        std::vector<std::uint32_t> corners,colours;
    };
    std::map<std::uint32_t,Slot> slots;
    struct OrderedFace {unsigned face=0,bucket=0;};
    struct Draw {RendererD3D11::MeshId id;Mat4 world;std::uint32_t record=0;bool lit=false;NativeActorLightInput light;bool rigid_order=false;std::vector<OrderedFace> faces;};std::vector<Draw> draws;
    NativeActorLightTables light_tables;
    NativeMapColourBinding map_colours;std::vector<std::uint32_t> map_vertex_position,map_rgba;std::vector<std::uint8_t> map_frames;std::vector<std::int32_t> map_intensity;
    const NativeColdSceneContext* world=nullptr;bool map_colours_uploaded=false;
    std::array<RendererD3D11::MapLight,4> lights{};unsigned light_count=0; // r607 0x152 lights of the last actor frame
    // r607 item 184: visual map piece swaps. The OBJ is the load-time piece set; a piece whose live model (map+0x4C) or table
    // entry (map+0x54) differs from the level file is drawn from its DPSX model instead (build_native_map_piece_mesh, exact vs
    // every level OBJ). swap_ready only when every OBJ triangle maps to one piece and the file / scene tables agree.
    SceneAsset map_geometry;NativeMapColourBinding map_base_colours;std::vector<std::uint32_t> map_base_vertex_position;
    std::vector<std::int32_t> map_tri_piece;std::vector<std::uint32_t> file_models,file_table,scene_table,drawn_models,drawn_table;
    bool swap_ready=false;
    bool prepare_piece_swaps(const CastleHubLevelRecords& lvl,const DpsxLoadPrefixSnapshot& sc,const SceneAsset& geometry){
        swap_ready=false;map_tri_piece.clear();file_models.clear();file_table.clear();scene_table.clear();stats.map_piece_swap_state=0;
        NativeMapPieceData data;NativeMapPieceState st;std::string why;
        if(!build_native_map_piece_state(lvl,data,st,why)||!data.ready||data.records.empty()||!sc.map.present)return false;
        const auto& b=sc.bytes;const auto room=[&](std::uint64_t at,std::uint64_t n){return at+n<=b.size();};
        const auto word=[&](std::uint64_t at){std::uint32_t v=0;for(unsigned k=0;k<4;++k)v|=std::uint32_t(b[std::size_t(at)+k])<<(8*k);return v;};
        const auto n=std::size_t(data.pieces);
        if(!room(sc.map.model_indices,4ull*n)||!room(sc.map.positions,24ull*n))return false;
        for(std::size_t j=0;j<n;++j)if(word(sc.map.model_indices+4*j)!=st.models[j])return false;
        // tri -> piece from the exact builder (multiset of corner positions + UVs)
        using Key=std::array<long long,15>;
        const auto key=[](const Vertex& a,const Vertex& c,const Vertex& d){Key k{};const Vertex* v[3]={&a,&c,&d};
            for(unsigned i=0;i<3;++i){k[i*5]=std::llround(double(v[i]->x)*1024);k[i*5+1]=std::llround(double(v[i]->y)*1024);k[i*5+2]=std::llround(double(v[i]->z)*1024);
                k[i*5+3]=std::llround(double(v[i]->u)*65536);k[i*5+4]=std::llround(double(v[i]->v)*65536);}return k;};
        std::map<Key,std::vector<std::int32_t>> owner;
        for(std::size_t j=0;j<n;++j){const auto model=st.models[j];if(model>=sc.terrain_models.size())return false;const auto& m=sc.terrain_models[model];
            NativeMapPieceMesh pm;if(!build_native_map_piece_mesh(b,sc.map.positions+24ull*j,m.vertices,m.vertex_count,m.faces,m.face_count,geometry.texcoords,false,pm,why))return false;
            for(std::size_t t=0;t+2<pm.indices.size();t+=3)owner[key(pm.vertices[pm.indices[t]],pm.vertices[pm.indices[t+1]],pm.vertices[pm.indices[t+2]])].push_back(std::int32_t(j));}
        const auto& gi=geometry.mesh.indices;const auto& gv=geometry.mesh.vertices;std::vector<std::int32_t> tri(gi.size()/3,-1);
        for(std::size_t t=0;t+2<gi.size();t+=3){auto it=owner.find(key(gv[gi[t]],gv[gi[t+1]],gv[gi[t+2]]));if(it==owner.end()||it->second.empty())return false;tri[t/3]=it->second.back();it->second.pop_back();}
        for(const auto& entry:owner)if(!entry.second.empty())return false;
        stats.map_piece_swap_state|=1u;
        // the loaded table at [map+0x54] (pieces + records entries; the level file holds placeholders the loader fills). The live
        // state reports which loaded entry each slot holds (table_origin), so a swapped slot uses that entry's colour stream.
        if(!data.table_present||st.table.size()!=n+data.records.size()||!room(sc.map.header,152))return false;
        if(word(sc.map.header+84)<sc.base)return false;
        const auto tableAt=std::uint64_t(word(sc.map.header+84))-sc.base;if(!room(tableAt,4ull*st.table.size()))return false;
        std::vector<std::uint32_t> loaded(st.table.size());for(std::size_t k=0;k<loaded.size();++k)loaded[k]=word(tableAt+4*k);
        std::vector<std::uint32_t> identity(st.table.size());for(std::size_t k=0;k<identity.size();++k)identity[k]=std::uint32_t(k);
        stats.map_piece_swap_state|=2u;
        map_tri_piece=std::move(tri);file_models=st.models;file_table=std::move(identity);scene_table=std::move(loaded);
        drawn_models=file_models;drawn_table=file_table;swap_ready=true;return true;
    }
    bool apply_piece_swaps(RendererD3D11& device,const NativeColdSceneContext& w,std::string& error){
        const auto* models=w.map_piece_models();const auto* table=w.map_piece_table();const auto* sc=w.scene();
        if(!swap_ready||!models||!table||!sc||models->size()!=file_models.size()||table->size()!=file_table.size())return true;
        if(*models==drawn_models&&*table==drawn_table)return true;
        const auto n=file_models.size();std::vector<char> changed(n,0);std::uint32_t count=0;
        for(std::size_t j=0;j<n;++j){changed[j]=(*models)[j]!=file_models[j]||(*table)[j]!=file_table[j];count+=changed[j]?1u:0u;}
        Mesh mesh;mesh.vertices=map_geometry.mesh.vertices;mesh.rgba=map_geometry.mesh.rgba;mesh.texture_width=map_geometry.mesh.texture_width;mesh.texture_height=map_geometry.mesh.texture_height;
        const auto& gi=map_geometry.mesh.indices;mesh.indices.reserve(gi.size());
        for(std::size_t t=0;t+2<gi.size();t+=3)if(!changed[std::size_t(map_tri_piece[t/3])])mesh.indices.insert(mesh.indices.end(),{gi[t],gi[t+1],gi[t+2]});
        auto binding=map_base_colours;auto vpos=map_base_vertex_position;
        for(std::size_t j=0;j<n;++j){if(!changed[j])continue;
            const auto model=(*models)[j];if(model>=sc->terrain_models.size()){error="Swapped map piece model outside the terrain models";return false;}
            const auto& m=sc->terrain_models[model];NativeMapPieceMesh pm;
            if(!build_native_map_piece_mesh(sc->bytes,sc->map.positions+24ull*j,m.vertices,m.vertex_count,m.faces,m.face_count,map_geometry.texcoords,false,pm,error))return false;
            // colour stream of the live table entry (same relocation as the loaded table)
            std::uint32_t colours=0;bool coloured=false;
            if(!binding.piece_stream.empty()){
                const std::size_t k=(*table)[j];
                if(k>=scene_table.size()){error="Swapped map piece table origin outside the loaded table";return false;}
                const auto pointer=scene_table[k];
                if(pointer){if(pointer<sc->base||std::uint64_t(pointer-sc->base)+4ull*m.vertex_count>sc->bytes.size()){error="Swapped map piece colour stream outside the DPSX";return false;}
                    colours=pointer-sc->base;coloured=true;binding.piece_stream[j]={colours,m.vertex_count};}
                else binding.piece_stream[j]={0,0};
            }
            const auto base=std::uint32_t(mesh.vertices.size());
            for(std::size_t i=0;i<pm.vertices.size();++i){mesh.vertices.push_back(pm.vertices[i]);
                const auto P=std::uint32_t(binding.position_vertex.size());
                if(coloured){binding.position_vertex.push_back(std::int32_t(binding.vertices.size()));binding.vertices.push_back({std::uint32_t(j),pm.model_vertex[i],colours+4u*pm.model_vertex[i]});}
                else binding.position_vertex.push_back(-1);
                vpos.push_back(P);}
            for(const auto index:pm.indices)mesh.indices.push_back(base+index);
        }
        RendererD3D11::MeshId next=0;if(!device.upload_mesh(mesh,next,error))return false;
        if(map_uploaded)device.release_mesh(map);
        map=next;map_uploaded=true;
        map_colours=std::move(binding);map_vertex_position=std::move(vpos);map_colours_uploaded=false;map_frames.clear();
        drawn_models=*models;drawn_table=*table;++stats.map_piece_rebuilds;stats.map_pieces_swapped=count;return true;
    }
    void clear()noexcept{
        if(renderer&&particle_flat_uploaded)renderer->release_mesh(particle_flat);
        particle_flat_uploaded=false;
        world_blend_logged=false;
        box_cull_logged.clear();box_profile={};
        if(renderer)for(const auto& entry:particle_images)renderer->release_mesh(entry.second.id);
        particle_images.clear();
        ready=false;
        if(renderer){if(map_uploaded)renderer->release_mesh(map);for(auto& entry:slots)if(entry.second.uploaded)renderer->release_mesh(entry.second.id);}
        slots.clear();draws.clear();map_uploaded=false;world=nullptr;map_colours_uploaded=false;light_count=0;owner=scene_base=0;generation=last_ordinal=last_revision=0;
        level=CastleHubLevelRecords{};assets=ActorArchive{};texture=TpsxImage{};overlay_owner=overlay_lifetime=0;
        map_geometry=SceneAsset{};map_base_colours=NativeMapColourBinding{};map_base_vertex_position.clear();map_tri_piece.clear();swap_ready=false; // r607 item 184
    }
    ~Impl(){clear();}
    bool load(const std::filesystem::path& root,const NativeColdSceneContext& world,RendererD3D11& device,std::string& error){
        // This private owner is published only after every immutable-source
        // check and GPU map upload succeeds. It contains presentation data only.
        const auto wad=root/"extracted/archive"/world.entry()->filename;
        CastleHubLevelRecords nextLevel;LevelRecordsError detail;ActorArchive nextAssets;TpsxImage nextTexture;SourceCameraTables nextTables;SceneAsset geometry;
        const auto nextGam=root/"extracted/disc/EURO1.GAM";
        NativeActorBoxProfile nextBox;if(!prepare_native_actor_box(nextGam,nextBox,error))return false;
        NativeRigidActorOrderProfile nextRigid;if(!prepare_native_rigid_actor_order(nextGam,nextRigid,error))return false;
        NativeMode5MapProfile nextMode5;if(!prepare_native_mode5_map(nextGam,nextMode5,error))return false;
        if(load_castle_hub_records(wad,nextLevel,&detail)!=LevelRecordsStatus::Ok||nextLevel.dpsx!=world.scene()->original_bytes){error="Native render WAD does not match actual owned scene DPSX";return false;}
        if(!load_actor_archive(wad,nextAssets,error)||!load_tpsx_wad(wad,nextTexture,error)||!load_source_camera_tables(nextGam,nextTables,error))return false;
        const auto* activeTexture=world.source_texture_image();if(!activeTexture||activeTexture->stored_descriptor_count!=nextTexture.stored_descriptor_count||activeTexture->descriptors.size()!=nextTexture.descriptors.size()){error="Native render current source texture owner unavailable";return false;}
        nextTexture=*activeTexture;for(unsigned n=0;n<nextAssets.textures.size();++n)nextAssets.textures[n].raw=nextTexture.descriptors[n];
        NativeActorLightTables nextLight;if(!load_native_actor_light_tables(nextGam,nextLight,error))return false;
        std::vector<std::array<std::uint32_t,2>> mapOrigins;
        if(!build_native_map_scene(*world.scene(),nextTexture,geometry,error,&mapOrigins))return false;
        const auto* overlay=world.frame_texture_resources();
        if(!overlay||!validate_model_texture_overlay(*overlay,overlay->owner,overlay->lifetime,error)||overlay->face_textures.size()!=nextAssets.models.size())return false;
        NativeMapColourBinding binding;if(!bind_native_map_scene_colours(*world.scene(),mapOrigins,binding,error))return false;
        RendererD3D11::MeshId nextMap=0;if(!device.upload_mesh(geometry.mesh,nextMap,error))return false;
        map_base_colours=binding;map_base_vertex_position=geometry.vertex_position; // r607 item 184
        map_colours=std::move(binding);map_vertex_position=geometry.vertex_position;map_frames.clear();map_colours_uploaded=false;
        stats.map_piece_vertices=map_colours.piece_vertices;stats.map_matched=map_colours.matched;stats.map_unmatched=map_colours.unmatched;stats.map_ambiguous=map_colours.ambiguous;stats.map_unresolved=map_colours.unresolved;
        renderer=&device;map=nextMap;map_uploaded=true;level=std::move(nextLevel);assets=std::move(nextAssets);texture=std::move(nextTexture);tables=nextTables;gam=nextGam;light_tables=nextLight;
        owner=world.scene_reference_owner();scene_base=world.scene()->base;generation=world.actor_pools()->generation;
        box_profile=std::move(nextBox);
        rigid_profile=std::move(nextRigid);
        mode5_profile=std::move(nextMode5);
        prepare_piece_swaps(level,*world.scene(),geometry);map_geometry=std::move(geometry); // r607 item 184
        overlay_owner=overlay->owner;overlay_lifetime=overlay->lifetime;++stats.scene_loads;return true;
    }
};
NativeWorldRenderer::NativeWorldRenderer():impl_(std::make_unique<Impl>()){}
NativeWorldRenderer::~NativeWorldRenderer()=default;
void NativeWorldRenderer::reset()noexcept{impl_->clear();}
bool NativeWorldRenderer::ready()const noexcept{return impl_->ready;}
const NativeWorldRenderStats& NativeWorldRenderer::stats()const noexcept{return impl_->stats;}
bool NativeWorldRenderer::synchronize(const std::filesystem::path& root,const NativeColdSceneContext& world,RendererD3D11& device,std::string& error,const NativeSourceViewState* view){
    error.clear();auto& s=*impl_;
    try{
        if(world.finished()&&world.finished()->mode==8){
            const auto* ui=world.source_game_over_frame();const auto* cpu=world.source_cpu_frame();const auto* gpu=device.source_game_frame();
            if(!ui||ui->failed||!ui->effects_returned||!ui->cpu_published||!cpu||!cpu->ui_prefix||cpu->ordinal!=ui->ordinal||
               !gpu||!gpu->display_completed||!gpu->framebuffer_committed||device.source_game_frame_pending()||
               (!ui->return_value&&gpu->cpu_ordinal!=ui->ordinal)||(ui->return_value&&gpu->cpu_ordinal>=ui->ordinal)){
                error="UI host compositor needs actual completed same-frame UI GPU or returned last publication";return false;
            }
            s.clear();return true; // actual UI has no legacy world meshes/camera
        }
        const auto* scene=world.scene();const auto* pool=world.actor_pools();const auto* frame=world.actor_frame_prefix();
        if(!scene||!pool||!world.entry()||!world.scene_reference_owner()){error="Native render current scene owner unavailable";return false;}
        if(s.owner&&s.owner!=world.scene_reference_owner())s.clear();
        if(!frame||!frame->known){s.ready=false;return true;} // successor bootstrap, not an invented frame
        const auto* post=world.post_actor_pass();
        if(frame->active||frame->next_source_pc!=0x27748||!post||post->active||post->next_source_pc!=0x27748){error="Native render requires a completed current world";return false;}
        if(s.ready&&s.owner==world.scene_reference_owner()&&s.last_ordinal==frame->actor_pass_ordinal&&s.last_revision==pool->last_sequence)return true;
        if(s.owner&&(s.renderer!=&device||s.scene_base!=scene->base||s.generation!=pool->generation)){error="Native render current resource identity changed without a new scene owner";return false;}
        NativeActorUpdateOrder order;if(!world.snapshot_actor_update_order(order,error))return false;
        std::uint32_t camera=0;bool cameraWord=false;
        for(const auto& word:pool->shared_words)if(word[0]==0x78a28){camera=word[1];cameraWord=true;}
        if(!cameraWord){error="Native render current camera shared field unavailable";return false;}
        if(!camera){s.ready=false;return true;} // known NULL: scripts may bind it on a later game update
        unsigned matches=0;bool special=false;std::uint32_t cameraRecord=0;
        for(const auto& m:order.normal)if(m.slot==camera){++matches;cameraRecord=m.record_index;}
        for(const auto& m:order.special)if(m.slot==camera){++matches;cameraRecord=m.record_index;special=true;}
        if(matches!=1){error="Native render camera has no unique current membership";return false;}
        if(!s.owner&&!s.load(root,world,device,error))return false;
        NativeActorVmSnapshot sourceWitness;if(!world.snapshot_actor_vm(s.gam,cameraRecord,sourceWitness,error))return false;
        const auto& cr=special?pool->special:pool->normal;ActorInstancePose cameraPose;
        for(unsigned i=0;i<3;++i){cameraPose.position[i]=signed_word(read_word(cr,camera,0x34+4*i));cameraPose.angles_q12[i]=signed_word(read_word(cr,camera,0x24+4*i));}
        SourceCameraView cameraView;if(!prepare_source_camera_view(s.tables,cameraPose,cameraView,error))return false;
        const auto* overlay=world.frame_texture_resources();
        if(!overlay||!validate_model_texture_overlay(*overlay,s.overlay_owner,s.overlay_lifetime,error))return false;
        struct Prepared {
            std::uint32_t record=0,model=0,base=0,frame=0;bool pose=false,material=false;
            std::array<std::uint32_t,6> secondary{};
            Mat4 matrix{};ActorRenderMesh authored;std::vector<Vertex> mapped;std::vector<std::uint8_t> key;
            std::vector<std::array<std::int16_t,9>> groups;bool keep0=false,lit=false;NativeActorLightInput light;
            std::uint32_t width=0,height=0;std::vector<std::uint8_t> rgba;
            bool rigid_order=false;std::vector<Impl::OrderedFace> faces;
        };
        std::vector<Prepared> prepared;std::map<std::uint32_t,std::vector<std::uint8_t>> keys;
        std::uint32_t bound=0,hidden=0,animated=0;
        // Entire CPU/source preflight precedes any modification of live mesh
        // buffers. Unsupported layers/mappings cannot leave a half-updated draw.
        for(const auto& member:order.normal){
            if(member.flags_a0&0x800u){++hidden;continue;}
            const auto& r=pool->normal;const auto slot=member.slot;const auto modelRaw=read_word(r,slot,0xc8);if(!modelRaw)continue;
            ++bound;std::uint32_t model=0;unsigned count=0;
            for(std::size_t i=0;i<s.assets.models.size();++i){const auto& span=s.assets.models[i].source;
                if(span.offset>=s.assets.dpsx.offset&&s.scene_base+span.offset-s.assets.dpsx.offset==modelRaw){model=std::uint32_t(i);++count;}}
            if(count!=1)throw std::runtime_error("Native render current model mapping is ambiguous");
            // Original1F8C0..1F8DC: zero model faces or9C mask01000084 skip
            // geometry. A0 now comes from the admitted pre-quantum world phase.
            if(!raw_word(s.assets.models[model].raw_header,0x54)||(member.flags_9c&0x01000084u)){++hidden;continue;}
            // r607 item 203: 0x1F8E4: a nonzero +CC (far / LOD model, ASL 0x1E4) replaces the drawn model when [0x7B60C] <u the sum of the
            // three low-32 squared deltas actor +34/+38/+3C minus the eye [0x78994..0x7899C]; 0x205C0 then skips the clip (base and the
            // +0x144 layers) for it. [0x7B60C] is the scene marker word (0x42BD4 / 0x42BEC: 0x09000000 or radius squared).
            bool lod=false;
            if(const auto lodRaw=read_word(r,slot,0xcc)){
                bool thresholdKnown=false;std::uint32_t threshold=0;
                for(const auto& w:world.scene()->writes)if(w.width==4&&w.coordinate==0x7b60c){threshold=w.value;thresholdKnown=true;}
                if(!view||!view->known||!thresholdKnown){error="Native render far model (+CC) needs the current eye / [0x7B60C]: actor "+std::to_string(member.record_index);return false;}
                std::uint32_t sum=0;
                for(unsigned i=0;i<3;++i){const auto d=read_word(r,slot,0x34+4*i)-view->eye[i];sum+=std::uint32_t(std::uint64_t(d)*d);}
                if(threshold<sum){
                    unsigned lodCount=0;
                    for(std::size_t i=0;i<s.assets.models.size();++i){const auto& span=s.assets.models[i].source;
                        if(span.offset>=s.assets.dpsx.offset&&s.scene_base+span.offset-s.assets.dpsx.offset==lodRaw){model=std::uint32_t(i);++lodCount;}}
                    if(lodCount!=1){error="Native render far model (+CC) mapping is ambiguous: actor "+std::to_string(member.record_index);return false;}
                    lod=true;
                }
                if(lodRaw==modelRaw)lod=true; // 0x205C0 compares the DRAWN model word with +CC
            }
            // Source1F96C..1FE3C rejects the selected model BEFORE pose and
            // face packets. D3D clipping alone cannot replace this: a culled
            // actor must not be counted as a preceding TPAGE mode writer.
            if(!view||!view->known||!view->projection.known){error="Actor box requires current process projection/view";return false;}
            NativeActorBoxInput box;box.projection_known=true;box.focal=view->projection.h_focal;
            box.offset_x=256*65536;box.offset_y=205*65536;
            for(unsigned i=0;i<32;++i){box.camera[i]=view->view[i];box.camera_known.set(i,view->view_known[i]!=0);
                const auto at=std::size_t(slot-r.base)+0x64+i;box.actor[i]=r.bytes.at(at);box.actor_known.set(i,r.byte_known.at(at)!=0);}
            const auto header=s.assets.models[model].source.offset-s.assets.dpsx.offset;
            if(std::uint64_t(header)+72>scene->bytes.size()||scene->known_bytes.size()!=scene->bytes.size()){
                error="Actor box selected current model header outside owned DPSX";return false;}
            for(unsigned i=0;i<72;++i){box.header[i]=scene->bytes[header+i];box.header_known.set(i,scene->known_bytes[header+i]!=0);}
            NativeActorBoxPlan boxPlan;if(!plan_native_actor_box(s.box_profile,box,boxPlan,error))return false;
            if(boxPlan.clipped){
                ++hidden;++s.stats.actor_box_culled;
                if(s.box_cull_logged.insert(member.record_index).second)std::cout<<"PC_ACTOR_BOX_CULLED source=1FE3C record="<<member.record_index<<" model="<<model<<" common="<<boxPlan.common_mask<<" source_fields_forced=0\n";
                continue;
            }
            ActorSecondaryPose secondary;bool useSecondary=false;ActorPrimaryPose primary;bool usePrimary=false;
            const auto at=std::size_t(slot-r.base)+0x144;bool absent=true;
            for(unsigned i=0;i<4;++i)absent=absent&&r.bytes[at+i]==0&&r.byte_known[at+i]==1;
            if(lod)absent=true;
            if(!absent){OwnedActorAnimationContext extra;
                if(!world.snapshot_actor_animation_context(member.record_index,extra,error))return false;
                if(extra.primary.kind!=ActorAnimationLayerReference::Kind::Null){
                    // r607: masked primary layer of the original render pose 0x22C2C (evaluate_actor_layered_pose).
                    const auto& ref=extra.primary;
                    if(ref.kind!=ActorAnimationLayerReference::Kind::ArchiveClip||ref.archive_clip>=s.assets.animations.size()||
                       s.assets.animations[ref.archive_clip].source.offset<s.assets.dpsx.offset||
                       s.assets.animations[ref.archive_clip].source.offset-s.assets.dpsx.offset!=ref.source_header||
                       !extra.primary_frame.known||!extra.source_word_0c.known){
                        error="Native render primary layer source/frame/mask unavailable: actor "+std::to_string(member.record_index);return false;
                    }
                    primary={ref.archive_clip,extra.primary_frame.value,extra.source_word_0c.value};usePrimary=true;
                }
                if(extra.secondary.kind!=ActorAnimationLayerReference::Kind::Null){
                    const auto& ref=extra.secondary;
                    if(ref.kind!=ActorAnimationLayerReference::Kind::ArchiveClip||ref.archive_clip>=s.assets.animations.size()||
                       s.assets.animations[ref.archive_clip].source.offset<s.assets.dpsx.offset||
                       s.assets.animations[ref.archive_clip].source.offset-s.assets.dpsx.offset!=ref.source_header||
                       !extra.blend_weight.known||extra.blend_weight.value>4096){
                        error="Native render secondary layer source/weight unavailable: actor "+std::to_string(member.record_index);return false;
                    }
                    if(extra.blend_weight.value){
                        if(!extra.secondary_frame.known){error="Native render secondary pose frame unknown";return false;}
                        secondary={ref.archive_clip,extra.secondary_frame.value,extra.blend_weight.value};useSecondary=true;
                    }
                }
            }
            Prepared p;p.record=member.record_index;p.model=model;p.base=lod?0:read_word(r,slot,0x138);p.frame=lod?0:read_word(r,slot,0x13c);animated+=p.base!=0;
            if(useSecondary){p.secondary[0]=secondary.clip+1;p.secondary[1]=secondary.frame;p.secondary[2]=secondary.weight_q12;}
            if(usePrimary){p.secondary[3]=primary.clip+1;p.secondary[4]=primary.frame;p.secondary[5]=primary.mask;}
            // Source205B8/205C0 selects210B0 for a null base or selected LOD.
            // Only the normal pass is qualified here. Other poses/pass types
            // retain their conservative, unbounded material domain.
            if(!p.base&&!usePrimary&&!useSecondary&&!(member.flags_a0&0x10u)&&read_word(r,slot,0x134)==4096){
                const auto sourceWord=[&](std::uint64_t at,unsigned n){std::uint32_t v=0;
                    if(at+n>scene->bytes.size())throw std::runtime_error("Rigid actor source range outside current DPSX");
                    for(unsigned i=0;i<n;++i){if(!scene->known_bytes[at+i])throw std::runtime_error("Rigid actor consumed source byte unknown");v|=std::uint32_t(scene->bytes[at+i])<<(8*i);}return v;};
                const auto local=[&](std::uint32_t pointer){if(pointer<scene->base)throw std::runtime_error("Rigid actor source pointer outside current DPSX");return std::uint64_t(pointer-scene->base);};
                NativeRigidProjectionInput input;input.projection=boxPlan.composed;input.projection_known=input.count_known=true;input.count=sourceWord(header+0x48,4);
                if(input.count>65535){error="Rigid actor vertex count outside source format";return false;}
                const auto vertex=local(sourceWord(header+0x4c,4));const auto bytes=8ull*((input.count+2)/3*3);
                if(vertex+bytes>scene->bytes.size()){error="Rigid actor rounded vertices outside current owner";return false;}
                input.bytes.assign(scene->bytes.begin()+vertex,scene->bytes.begin()+vertex+bytes);input.known.assign(scene->known_bytes.begin()+vertex,scene->known_bytes.begin()+vertex+bytes);
                NativeRigidProjectionPlan projected;if(!project_native_rigid_actor(s.rigid_profile,input,projected,error))return false;
                const auto faceCount=sourceWord(header+0x54,4);const auto face=local(sourceWord(header+0x58,4));
                if(faceCount!=overlay->face_textures.at(model).size()||face+20ull*faceCount>scene->bytes.size()){error="Rigid actor current face/material extent differs";return false;}
                for(unsigned f=0;f<faceCount;++f){NativeActorFaceKeyInput key;key.flags_known=true;key.flags=std::uint16_t(sourceWord(face+20ull*f+18,2));
                    for(unsigned c=0;c<(key.flags&0x800u?4u:3u);++c){const auto index=sourceWord(face+20ull*f+8+2*c,2);
                        if(index>=input.count){error="Rigid actor face vertex outside logical source count";return false;}key.vertices[c]=projected.vertices[index];key.known.set(c);}
                    NativeActorFaceKeyPlan plan;if(!plan_native_actor_face_key(s.rigid_profile,key,plan,error))return false;
                    if(plan.emits)p.faces.push_back({f,plan.bucket});
                }
                p.rigid_order=true;
            }
            SourceActorMatrix matrix;
            for(unsigned i=0;i<9;++i){const auto h=std::uint16_t(read_word(r,slot,0x64+2*i,2));std::memcpy(&matrix.rotation[i],&h,2);}
            for(unsigned i=0;i<3;++i)matrix.translation[i]=signed_word(read_word(r,slot,0x78+4*i));
            p.matrix=source_actor_matrix(matrix);
            {   // r607 item 98 inputs of 1FE50 / 204CC (a byte not yet known leaves this actor unlit, never guessed).
                const auto at0=std::size_t(slot-r.base);bool known=true;
                for(unsigned o:{0x156u,0x157u,0x15bu,0x134u,0x135u,0x136u,0x137u})known=known&&r.byte_known[at0+o]==1;
                if(known&&r.bytes[at0+0x15b])for(unsigned o:{0x158u,0x159u,0x15au})known=known&&r.byte_known[at0+o]==1; // read only when +0x15B
                if(known){auto& l=p.light;l.indices={{r.bytes[at0+0x156],r.bytes[at0+0x157]}};l.own_bk[3]=r.bytes[at0+0x15b];if(l.own_bk[3])for(unsigned k=0;k<3;++k)l.own_bk[k]=r.bytes[at0+0x158+k];
                    l.rotation=matrix.rotation;l.translation=matrix.translation;l.word_134=read_word(r,slot,0x134);l.flags_a0=member.flags_a0;p.lit=true;
                    // Source1FD50 retains SZ(point0) from this SAME header
                    // projection as $fp for the later lighting/fog pass.
                    l.depth_sz=boxPlan.points[0].depth;l.depth_known=true;}
            }
            const auto old=s.slots.find(p.record);const bool existing=old!=s.slots.end()&&old->second.uploaded&&old->second.model==model;
            auto key=keys.find(model);if(key==keys.end())key=keys.emplace(model,material_key(*overlay,model)).first;
            p.key=key->second;p.material=!existing||p.key!=old->second.material;
            p.pose=!existing||p.base!=old->second.base||p.frame!=old->second.frame||p.secondary!=old->second.secondary;
            if(p.pose){
                if(p.base){std::uint32_t clip=0;count=0;
                    for(std::size_t i=0;i<s.assets.animations.size();++i){const auto& span=s.assets.animations[i].source;
                        if(span.offset>=s.assets.dpsx.offset&&s.scene_base+span.offset-s.assets.dpsx.offset==p.base){clip=std::uint32_t(i);++count;}}
                    if(count!=1)throw std::runtime_error("Native render base animation mapping is ambiguous");
                    PlayerEvaluatedPose pose;if(!evaluate_actor_layered_pose(s.assets,model,clip,p.frame,usePrimary?&primary:nullptr,useSecondary?&secondary:nullptr,pose,error)){error="Native render actor "+std::to_string(p.record)+": "+error;return false;}p.authored=std::move(pose.mesh);
                    for(const auto& g:pose.groups){p.groups.push_back(g.rotation);}p.keep0=s.assets.animations[clip].raw_header[4]!=0;
                }else{if(useSecondary||usePrimary){error="Native render secondary/primary pose lacks a source base clip";return false;}if(!pose_actor_bind(s.assets,model,p.authored,error))return false;for(auto& v:p.authored.vertices)v.y=-v.y;
                    p.groups.assign(s.assets.models[model].group_count,std::array<std::int16_t,9>{{0x1000,0,0,0,0x1000,0,0,0,0x1000}});}
            }else if(p.material)p.authored=old->second.authored;
            if(!p.pose){p.groups=old->second.groups;p.keep0=old->second.keep_group0;}
            if(p.material){ModelTextureAtlas atlas;if(!prepare_model_texture_atlas(s.assets,model,p.authored,*overlay,s.texture,atlas,error))return false;
                p.mapped=vertices(atlas.mesh);p.rgba=std::move(atlas.rgba);p.width=atlas.width;p.height=atlas.height;
            }else if(p.pose){
                p.mapped=old->second.mapped;
                if(p.authored.indices!=old->second.authored.indices||p.authored.vertices.size()!=p.mapped.size()){error="Native render current model topology changed outside material transaction";return false;}
                for(std::size_t i=0;i<p.mapped.size();++i){p.mapped[i].x=p.authored.vertices[i].x;p.mapped[i].y=p.authored.vertices[i].y;p.mapped[i].z=p.authored.vertices[i].z;}
            }
            prepared.push_back(std::move(p));
        }
        // GPU failure disables drawing until a complete retry succeeds. This
        // avoids showing mixed frame buffers; it never rewinds/replays the game.
        s.ready=false;std::vector<Impl::Draw> nextDraws;nextDraws.reserve(prepared.size());std::set<std::uint32_t> live;
        for(auto& p:prepared){
            auto& slot=s.slots[p.record];live.insert(p.record);
            if(slot.uploaded&&slot.model!=p.model){device.release_mesh(slot.id);slot.uploaded=false;}
            if(!slot.uploaded){Mesh mesh;mesh.vertices=p.mapped;mesh.indices=p.authored.indices;mesh.rgba=std::move(p.rgba);mesh.texture_width=p.width;mesh.texture_height=p.height;
                if(!device.upload_mesh(mesh,slot.id,error))return false;
                slot.corners=corner_vertices(s.assets.models[p.model]);slot.colours.clear();
                slot.uploaded=true;++s.stats.pose_uploads;++s.stats.material_uploads;
            }else if(p.material){if(!device.replace_mesh_material(slot.id,p.mapped,p.width,p.height,p.rgba,error))return false;slot.colours.clear();++s.stats.pose_uploads;++s.stats.material_uploads;}
            else if(p.pose){if(!device.update_vertices(slot.id,p.mapped,error))return false;++s.stats.pose_uploads;}
            if(p.pose||p.material){slot.authored=std::move(p.authored);slot.mapped=std::move(p.mapped);}
            if(p.pose&&p.secondary[0])++s.stats.secondary_pose_uploads;
            if(p.pose&&p.secondary[3])++s.stats.primary_pose_uploads;
            slot.material=std::move(p.key);slot.model=p.model;slot.base=p.base;slot.frame=p.frame;slot.secondary=p.secondary;
            slot.groups=std::move(p.groups);slot.keep_group0=p.keep0;
            nextDraws.push_back({slot.id,p.matrix,p.record,p.lit,p.light,p.rigid_order,std::move(p.faces)});
        }
        for(auto i=s.slots.begin();i!=s.slots.end();){if(!live.count(i->first)){if(i->second.uploaded)device.release_mesh(i->second.id);i=s.slots.erase(i);}else ++i;}
        s.world=&world;
        if(!s.apply_piece_swaps(device,world,error))return false; // r607 item 184
        {   // 0x1E368 reads the 0x7C6F4 table filled by this frame's actors (before 0x1E0B4 clears it).
            const auto* prefix=world.actor_frame_prefix();std::array<NativeMapLightParameters,4> params{};
            s.light_count=prefix&&prefix->known?native_map_light_parameters(prefix->actor_lights,params):0;
            for(unsigned i=0;i<s.light_count;++i){auto& l=s.lights[i];const auto& p=params[i];
                for(unsigned k=0;k<3;++k){l.position[k]=p.position_world[k];l.channels[k]=p.channels[k];}
                l.radius=p.radius_source;l.shift_distance=p.shift_distance;l.shift_intensity=p.shift_intensity;}
            if(s.light_count)++s.stats.lit_frames;
        }
        s.draws=std::move(nextDraws);s.view=cameraView.view;s.process_id=frame->process_id;s.last_ordinal=frame->actor_pass_ordinal;s.last_revision=pool->last_sequence;
        ++s.stats.refreshes;s.stats.model_bound=bound;s.stats.eligible=std::uint32_t(s.draws.size());s.stats.source_hidden=hidden;s.stats.animated=animated;s.ready=true;return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeWorldRenderer::draw(RendererD3D11& renderer,const NativeSourceViewState& sourceView,std::string& error){
    auto& s=*impl_;if(!s.ready)return true;
    if(s.renderer!=&renderer){error="Native render frame belongs to a different device";return false;}
    if(!sourceView.known||sourceView.process_id!=s.process_id){error="Native draw projection belongs to another process";return false;}
    Mat4 projection;if(!native_projection_d3d_matrix(sourceView.projection,renderer.width(),renderer.height(),.02f,1000.f,projection,error))return false;
    const auto vp=multiply(projection,s.view);
    NativeWorldBlendDomain worldBlend;
    if(s.world&&s.world->scene()&&s.map_colours.known&&!s.map_colours.piece_stream.empty()){
        // Frame choice per piece as 1E368 (word 0x78A08 from the same process view); upload only when it changes.
        const auto& bytes=s.world->scene()->bytes;std::vector<std::uint8_t> frames(s.map_colours.piece_stream.size(),0);
        // 0x13E (3F5B4) presentation: replay the call log for the byte 7 high bits / frame 2 intensity per piece.
        NativeMapRelight relight;const auto* log=s.world->scene_light_log();const std::vector<std::pair<std::uint32_t,std::int32_t>> none;
        if(!native_map_relight_3f5b4(*s.world->scene(),s.map_colours,log?*log:none,relight)){error="Map relight 3F5B4 outside the loaded DPSX";return false;}
        for(std::size_t j=0;j<frames.size();++j){const auto& st=s.map_colours.piece_stream[j];
            if(st[1]>1&&std::uint64_t(st[0])+7<bytes.size()){
                auto byte7=bytes[st[0]+7];if(relight.flag[j]>=0)byte7=std::uint8_t((byte7&0x3f)|relight.flag[j]);
                frames[j]=std::uint8_t(native_map_colour_frame(byte7,sourceView.word_78a08));
                if(frames[j]==2&&relight.flag[j]==0x80)frames[j]=3;
            }}
        if(!s.map_colours_uploaded||frames!=s.map_frames||relight.intensity!=s.map_intensity){
            if(!native_map_vertex_colours(s.map_colours,bytes,s.map_vertex_position,frames,s.map_rgba,&relight.intensity)){error="Map colour stream outside the loaded DPSX";return false;}
            s.map_intensity=relight.intensity;
            if(!renderer.set_mesh_colours(s.map,s.map_rgba,error))return false;
            s.map_frames=std::move(frames);s.map_colours_uploaded=true;++s.stats.map_colour_uploads;
        }
    }
    // r607 item 99: map fog range = marker record +0x34 near / +0x38 code (42B78: [0x7C784] / [0x7C7E0], [0x7D2F8]).
    RendererD3D11::MapFog mapFog{};bool fogReady=false;
    if(s.world&&s.world->scene()&&s.world->scene()->known){const auto& sc=*s.world->scene();std::uint32_t mark=0;bool found=false;
        for(const auto& w:sc.writes)if(w.coordinate==0x78ad4&&w.width==4){mark=w.value;found=true;}
        if(found&&mark>=sc.base&&std::uint64_t(mark-sc.base)+0x3c<=sc.bytes.size()){
            const auto at=std::size_t(mark-sc.base);
            const auto word=[&](std::size_t o){return std::int32_t(std::uint32_t(sc.bytes[o])|std::uint32_t(sc.bytes[o+1])<<8|std::uint32_t(sc.bytes[o+2])<<16|std::uint32_t(sc.bytes[o+3])<<24);};
            const std::int32_t nearZ=word(at+0x34),code=word(at+0x38);
            const std::int32_t farZ=std::int32_t((((std::uint32_t(code)&1u)+2u)<<((std::uint32_t((code>>1)+8))&31u))+std::uint32_t(nearZ));
            const std::uint32_t s7=(std::uint32_t(code)+1u)>>1;
            for(unsigned k=0;k<4;++k)mapFog.row[k]=s.view[k*4+2]*1024.f;
            mapFog.near_z=float(nearZ);mapFog.far_z=float(farZ);mapFog.shift=float(s7&31u);mapFog.third=float(s7&1u);
            fogReady=farZ>nearZ&&farZ>0;s.stats.map_fog_near=nearZ;s.stats.map_fog_far=farZ;}}
    if(!renderer.draw_mesh_lit(s.map,vp.data(),s.lights.data(),s.light_count,error,fogReady?&mapFog:nullptr))return false;
    ++s.stats.draw_calls;
    if(s.world&&s.world->scene()){
        const auto* overlay=s.world->frame_texture_resources();
        if(!overlay||!validate_model_texture_overlay(*overlay,s.overlay_owner,s.overlay_lifetime,error))return false;
        if(!observe_native_map_blends(*s.world->scene(),overlay->descriptors,worldBlend,error))return false;
        const auto* visibility=s.world->source_visibility();
        if(visibility&&visibility->known&&visibility->mode==5){
            if(visibility->scene_owner!=s.owner){error="Map mode5 witness belongs to another scene owner";return false;}
            NativeMode5MapWitnessPlan map;if(!plan_native_mode5_map_witness(s.mode5_profile,*s.world->scene(),*visibility,sourceView,overlay->descriptors,map,error))return false;
            for(const auto& writer:map.writers)worldBlend.observe_ordered_tpage(writer.tpage,writer.bucket);
            if(std::getenv("HP1_LOG_MODE5_MAP_WRITERS")){
                unsigned maximum=0;for(const auto& w:map.writers)maximum=std::max(maximum,w.bucket);
                std::cout<<"PC_MODE5_MAP_WRITERS render="<<sourceView.renders<<" candidates="<<visibility->candidates<<" writers="<<map.writers.size()<<" LOD_unqualified="<<map.lod_unqualified<<" LOD_selected="<<map.lod_selected<<" deferred_near="<<map.deferred_near<<" max_bucket="<<maximum<<" scene_owner="<<visibility->scene_owner<<" source_fields_forced=0\n";
            }
        }
    }
    // r607 item 98: actor colours per model normal (1FE50 lights + NCT / NCDT), texel * colour / 128 in the map shader.
    const DpsxLoadPrefixSnapshot* scene=s.world?s.world->scene():nullptr;NativeModelLightView lightView;bool lightReady=false;std::uint32_t marker=0;
    if(scene&&scene->known&&scene->map.present&&s.light_tables.known){bool found=false;
        for(const auto& w:scene->writes)if(w.coordinate==0x78ad4&&w.width==4){marker=w.value;found=true;}
        std::string why;lightReady=found&&prepare_native_model_lights(*scene,lightView,why);
        s.stats.actor_light_state=7u|(found?8u:0u)|(lightReady?16u:0u);}
    else s.stats.actor_light_state=(scene&&scene->known?1u:0u)|(scene&&scene->map.present?2u:0u)|(s.light_tables.known?4u:0u);
    for(const auto& draw:s.draws)if(draw.lit)s.stats.actor_light_state|=32u;
    const auto* lightLog=s.world?s.world->scene_light_log():nullptr;
    std::vector<std::array<std::int16_t,3>> normals;std::vector<std::uint32_t> normalGroup;std::vector<std::array<std::uint8_t,3>> colours;
    for(const auto& draw:s.draws){
        const auto mvp=multiply(vp,draw.world);auto slot=s.slots.find(draw.record);
        if(lightReady&&draw.lit&&slot!=s.slots.end()&&slot->second.model<s.assets.models.size()){
            auto& sl=slot->second;NativeActorLightState state;bool visible=true;
            if(!native_actor_light_setup(*scene,lightView,s.light_tables,draw.light,marker,sourceView.word_78a08,lightLog,state,visible,error))return false;
            if(!visible){s.stats.actor_fog_near=state.fog_near;s.stats.actor_fog_far=state.fog_far;if(state.fog_hidden)++s.stats.actor_fog_hidden;else ++s.stats.actor_fade_hidden;continue;}
            if(state.fog)++s.stats.actor_fog_draws;
            s.stats.actor_fog_near=state.fog_near;s.stats.actor_fog_far=state.fog_far;s.stats.actor_depth_max=std::max(s.stats.actor_depth_max,draw.light.depth_sz);
            const auto& model=s.assets.models[sl.model];normals.clear();normalGroup.clear();
            for(const auto& n:model.normals){normals.push_back(n.position);normalGroup.push_back(n.group);}
            if(!native_actor_normal_colours(state,normals,normalGroup,sl.groups,sl.keep_group0,colours)){error="Actor normal groups differ from the pose";return false;}
            std::vector<std::uint32_t> rgba(sl.corners.size());
            for(std::size_t i=0;i<rgba.size();++i){if(sl.corners[i]>=colours.size()){error="Actor face vertex outside the normals";return false;}
                const auto& c=colours[sl.corners[i]];rgba[i]=std::uint32_t(c[0])|std::uint32_t(c[1])<<8|std::uint32_t(c[2])<<16|0xff000000u;}
            if(rgba!=sl.colours){if(!renderer.set_mesh_colours(sl.id,rgba,error))return false;sl.colours=std::move(rgba);++s.stats.actor_colour_uploads;}
            if(!renderer.draw_mesh_lit(draw.id,mvp.data(),nullptr,0,error)){return false;}++s.stats.actor_lit_draws;
        }else{if(!renderer.draw_mesh(draw.id,mvp.data(),error))return false;++s.stats.actor_unlit_draws;}
        ++s.stats.draw_calls;
        if(slot!=s.slots.end()){
            const auto* overlay=s.world?s.world->frame_texture_resources():nullptr;
            const auto model=slot->second.model;
            if(!overlay||model>=overlay->face_textures.size()){error="World blend current actor materials unavailable";return false;}
            const auto observe=[&](unsigned id,bool bounded,unsigned bucket){
                if(id>=overlay->descriptors.size()){error="World blend current actor descriptor unavailable";return false;}
                const auto& d=overlay->descriptors[id];const auto tpage=std::uint16_t(d[6]|unsigned(d[7])<<8);
                if(bounded)worldBlend.observe_ordered_tpage(tpage,bucket);else worldBlend.observe_tpage(tpage);return true;};
            if(draw.rigid_order&&lightReady&&draw.lit){for(const auto& face:draw.faces)if(!observe(overlay->face_textures[model].at(face.face),true,face.bucket))return false;}
            else for(auto id:overlay->face_textures[model])if(!observe(id,false,0))return false;
            // The paired fading packet executes BEFORE its textured suffix,
            // so it cannot leak mode2 into the following native particle batch.
            if(!native_actor_material_suffix_known(draw.lit,draw.light.word_134)){
                worldBlend.uncertain=true;
            }else if(draw.light.flags_a0&0x10u){
                // Reflection packets can land in a different OT bucket from the
                // normal pass. This possible writer cannot establish a predecessor.
                worldBlend.observe_tpage(native_actor_reflection_tpage);
            }
        }else worldBlend.uncertain=true;
    }
    return s.draw_particles(renderer,sourceView,worldBlend,error);
}
}
