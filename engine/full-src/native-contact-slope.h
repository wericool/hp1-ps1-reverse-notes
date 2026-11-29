#include "native-inverse-trigonometry.h"
#pragma once
#include "native-actor-reference.h"
#include "native-floor-observation.h"
#include "actor_frame_prefix.h"
#include "terrain_collision.h"
#include "camera_pose.h"
#include "source_angles.h"
#include <fstream>
namespace hp1native {
class NativeContactSlopeProfile {
    bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    friend bool prepare_native_contact_slope(const std::filesystem::path&,const SourceCameraTables&,const SourceAngleTable&,NativeContactSlopeProfile&,std::string&);
};
//45BC8 globals in this order:7C790,7B53C,7BA78,7C868,7BA4C,7BA50.
struct NativeContactSlopeValues {std::array<std::int32_t,6> words{};};
struct NativeContactSlopeCache {
    bool owner_known=false,values_known=false;
    std::uint32_t owner=0;
    std::uint64_t generation=0,pool=0,map=0;
    NativeContactSlopeValues values;
};
struct NativeContactSlopeInput {
    bool enabled=false;
    std::array<std::int8_t,3> packed_normal{};
    std::int32_t reference_yaw=0; //static signed half;dynamic (piece half+800h)&FFF
    std::uint32_t actor_yaw=0;    //raw actor+28, original SRA12
};
struct NativeContactSlopeReadReceipt {
    bool known=false,cache_hit=false,input_known=false;
    unsigned domain=0; //0outer clear,1static,2dynamic zero,3dynamic model
    std::uint32_t caller=0,previous_owner=0,contact_flags=0,piece=0,face=0,target=0;
    std::uint16_t selector=0;
    NativeContactSlopeInput input;
    NativeContactSlopeValues values;
};
namespace contact_slope_detail {
inline std::int32_t bits(std::uint32_t raw){std::int32_t value;std::memcpy(&value,&raw,4);return value;}
inline std::int32_t sra(std::uint32_t raw,unsigned shift){
    return bits((raw>>shift)|((raw&0x80000000u)?(~std::uint32_t(0)<<(32-shift)):0u));
}
inline std::int32_t decode(std::int8_t value){return std::int32_t(value)*32+sra(std::uint32_t(std::int32_t(value)),2);}
//5FBD8(rcos)/5FC78(rsin) use the SDK table, NOT eye_sine6C940.
inline std::array<std::int32_t,2> sdk(const SourceCameraTables& tables,std::int32_t angle){
    const auto magnitude=angle<0?0u-std::uint32_t(angle):std::uint32_t(angle);
    const auto pair=tables.sdk_sine_cosine[magnitude&4095u];
    return {angle<0?-std::int32_t(pair[0]):std::int32_t(pair[0]),pair[1]};
}
//45ED8: strict comparisons and the incremented loop's OLD index are significant.
inline std::int32_t quantize(const SourceCameraTables& tables,std::int32_t y){
    std::int32_t result=0;
    quantize_original_sine45ed8(y,[&](std::uint32_t i,std::int32_t& sample){sample=tables.eye_sine[i];return true;},result);
    return result;
}
}
inline bool prepare_native_contact_slope(const std::filesystem::path& path,const SourceCameraTables& tables,const SourceAngleTable& angles,NativeContactSlopeProfile& out,std::string& error){
    error.clear();try{
        if(!tables.ready||!angles.ready){error="Contact slope source tables unavailable";return false;}
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=432128){error="Contact slope Europe source extent";return false;}
        std::vector<std::uint8_t> bytes(432128);file.seekg(0);file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        std::uint64_t hash=14695981039346656037ull;for(auto byte:bytes){hash=(hash^byte)*1099511628211ull;}
        if(!file||hash!=0x01ac5fbd8197d1c9ull){error="Contact slope full original source differs";return false;}
        const auto half=[&](std::uint32_t at){const auto n=std::uint32_t(bytes[at-0xf800])|(std::uint32_t(bytes[at-0xf800+1])<<8);return n<32768?std::int32_t(n):std::int32_t(n)-65536;};
        const auto sine=[&](unsigned i){i&=4095;return i<=1024?half(0x7512c+2*i):i<=2048?half(0x7512c+2*(2048-i)):i<=3072?-half(0x7512c+2*(i-2048)):-half(0x7512c+2*(4096-i));};
        for(unsigned i=0;i<4096;++i){
            if(tables.eye_sine[i]!=half(0x6c940+2*i)||tables.sdk_sine_cosine[i][0]!=sine(i)||tables.sdk_sine_cosine[i][1]!=sine(i+1024)){
                error="Contact slope eye/SDK table identity differs";return false;
            }
        }
        for(unsigned i=0;i<1025;++i){if(angles.values[i]!=half(0x6fe14+2*i)){error="Contact slope atan table identity differs";return false;}}
        NativeContactSlopeProfile next;next.ready_=true;out=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
inline bool compute_native_contact_slope(const SourceCameraTables& tables,const SourceAngleTable& angles,const NativeContactSlopeInput& input,NativeContactSlopeValues& out){
    if(!tables.ready||!angles.ready){return false;}NativeContactSlopeValues next;
    if(input.enabled){
        using namespace contact_slope_detail;
        const auto x=decode(input.packed_normal[0]),y=decode(input.packed_normal[1]),z=decode(input.packed_normal[2]);
        const auto delta=bits(std::uint32_t(input.reference_yaw)-std::uint32_t(sra(input.actor_yaw,12)));const auto trig=sdk(tables,delta);
        const auto sine=std::uint32_t(trig[0]),cosine=std::uint32_t(trig[1]);
        next.words[0]=sra(std::uint32_t(z)*cosine-std::uint32_t(x)*sine,12);
        next.words[1]=sra(0u-(std::uint32_t(z)*sine+std::uint32_t(x)*cosine),12);
        std::int32_t angle=0;if(!source_atan2(angles,x,z,angle)){return false;}
        next.words[2]=std::int32_t((std::uint32_t(angle)+std::uint32_t(input.reference_yaw))&4095u);
        next.words[3]=quantize(tables,y);next.words[4]=x;next.words[5]=z;
    }
    out=next;return true;
}
inline bool native_contact_slope_value(const NativeContactSlopeValues& values,std::uint16_t selector,std::int32_t& out){
    if(selector==95){out=values.words[1];return true;}if(selector==96){out=values.words[0];return true;}
    if(selector==97||selector==98){out=contact_slope_detail::bits(std::uint32_t(values.words[selector==97?2:3])<<12);return true;}
    return false;
}
//Only the genuine frame prefix35D38 produces the zero cache owner. Cached
//outputs themselves retain their old values, as in the original.
inline bool reset_native_contact_slope_cache(const NativeActorFramePrefixSnapshot& frame,const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena,NativeContactSlopeCache& cache){
    std::uint64_t identity=0;if(!frame.known||!frame.active||frame.raw_789b4!=0||frame.generation!=pools.snapshot().generation||!observe_native_pool_identity(pools,arena,identity)){return false;}
    if(cache.generation!=frame.generation||cache.pool!=identity||cache.map!=pools.snapshot().map_identity){cache.values_known=false;}
    cache.generation=frame.generation;cache.pool=identity;cache.map=pools.snapshot().map_identity;cache.owner=0;cache.owner_known=true;return true;
}
inline bool read_native_contact_slope(const NativeContactSlopeProfile& profile,const SourceCameraTables& tables,const SourceAngleTable& angles,
    const NativeLocalReferenceWorld& world,const DpsxLoadPrefixSnapshot& scene,const CastleHubLevelRecords& level,const TerrainCollision& terrain,
    std::uint32_t caller,const hp1_native::gameplay::ActorState& actor,NativeContactSlopeCache& cache,std::uint16_t selector,std::int32_t& out,std::string& error,NativeContactSlopeReadReceipt* receipt=nullptr){
    error.clear();const auto fail=[&](const char* why){error=why;return false;};
    try{
        std::uint64_t identity=0,generation=0;
        if(!profile.ready()||selector<95||selector>98||!world.pools||!world.arena||!world.states||!scene.known||!same_native_scene_image(scene.original_bytes,level.dpsx)||scene.bytes.size()!=scene.known_bytes.size()||
           world.pools->snapshot().map_identity!=dynamic_scene_identity(level.dpsx)||!observe_native_pool_identity(*world.pools,*world.arena,identity)||
           !qualify_native_actor_subject(world,caller,generation)||scene.heap_generation!=generation){return fail("Slope current source/world/subject scope unavailable");}
        if(!cache.owner_known||cache.generation!=generation||cache.pool!=identity||cache.map!=world.pools->snapshot().map_identity){return fail("Slope cache owner was not produced by current frame prefix");}
        NativeContactSlopeReadReceipt proof;proof.caller=caller;proof.previous_owner=cache.owner;proof.selector=selector;
        if(cache.owner==caller){
            if(!cache.values_known){return fail("Slope matching cache value unknown");}
            if(!native_contact_slope_value(cache.values,selector,out)){return false;}
            proof.known=proof.cache_hit=true;proof.values=cache.values;if(receipt){*receipt=proof;}return true;
        }
        NativeContactSlopeInput input;
        if(actor.flags_a0&2u){
            NativeActorReferenceLease lease;
            if(!lease_native_actor_reference(world,caller,lease)){return fail("Slope contact needs current normal actor tail");}
            const auto& region=world.pools->snapshot().normal;const auto at=std::size_t(caller-region.base);
            if(region.stride!=364||!callback_bytes_known(region.bytes,region.byte_known,at+0xe4,4)||callback_read(region.bytes,at+0xe4,4)!=caller+0xe8||
               !callback_bytes_known(region.bytes,region.byte_known,at+0xee,2)){return fail("Slope current collision binding/flags unknown");}
            const auto flags=callback_read(region.bytes,at+0xee,2);
            proof.contact_flags=flags;
            if(flags&3u){
                input.enabled=true;for(unsigned b=4;b<8;++b){if(actor.rotation_known[b]!=1){return fail("Slope pending actor yaw unknown");}}input.actor_yaw=actor.rotation_words[1];
                const auto sourceHalf=[&](std::size_t offset,std::uint32_t& value){if(!callback_bytes_known(scene.bytes,scene.known_bytes,offset,2)){return false;}value=callback_read(scene.bytes,offset,2);return true;};
                const auto normal=[&](std::size_t offset){
                    if(!callback_bytes_known(scene.bytes,scene.known_bytes,offset,3)){return false;}
                    for(unsigned axis=0;axis<3;++axis){const auto raw=scene.bytes[offset+axis];input.packed_normal[axis]=std::int8_t(raw<128?std::int32_t(raw):std::int32_t(raw)-256);}return true;
                };
                if(flags&1u){
                    if(!terrain.matches_source(level)||!callback_bytes_known(region.bytes,region.byte_known,at+0xf4,4)){return fail("Slope static contact provenance unknown");}
                    const auto piece=callback_read(region.bytes,at+0xf4,2),face=callback_read(region.bytes,at+0xf6,2);
                    proof.domain=1;proof.piece=piece;proof.face=face;
                    if(piece>=0x8000u||piece>=terrain.pieces.size()){return fail("Slope static contact piece invalid");}const auto& p=terrain.pieces[piece];
                    if(p.model>=terrain.models.size()||face>=terrain.models[p.model].faces.size()){return fail("Slope static contact face invalid");}
                    std::uint32_t yaw=0;if(!sourceHalf(std::size_t(p.pose_offset)+2,yaw)||!normal(std::size_t(terrain.models[p.model].faces[face].dpsx_offset)+2)){return fail("Slope static pose/normal bytes unknown");}
                    input.reference_yaw=yaw<32768?std::int32_t(yaw):std::int32_t(yaw)-65536;
                }else{
                    if(!callback_bytes_known(region.bytes,region.byte_known,at+0xf0,4)){return fail("Slope dynamic contact index/face unknown");}
                    const auto index=callback_read(region.bytes,at+0xf0,2),face=callback_read(region.bytes,at+0xf2,2);const auto target64=std::uint64_t(region.base)+364ull*index;
                    if(target64>UINT32_MAX){return fail("Slope dynamic actor slot overflows");}const auto target=std::uint32_t(target64);NativeActorReferenceLease targetLease;
                    proof.domain=2;proof.piece=index;proof.face=face;proof.target=target;
                    if(!lease_native_actor_reference(world,target,targetLease)){return fail("Slope dynamic contact actor is no longer live");}
                    const auto targetAt=std::size_t(target-region.base);const auto& typed=world.states->at(targetLease.owner).state;
                    std::uint32_t targetFlags=0;if(target==caller){targetFlags=actor.flags_a0;}
                    else{if(!callback_bytes_known(region.bytes,region.byte_known,targetAt+0xa0,4)){return fail("Slope dynamic model flags unknown");}targetFlags=callback_read(region.bytes,targetAt+0xa0,4);if(targetFlags!=typed.flags_a0){return fail("Slope dynamic flags preimage differs");}}
                    if(targetFlags&0x20u){
                        if(!callback_bytes_known(region.bytes,region.byte_known,targetAt+0xc8,4)){return fail("Slope dynamic model word unknown");}
                        const auto rawModel=callback_read(region.bytes,targetAt+0xc8,4);const auto& pending=target==caller?actor:typed;std::int32_t model=-1;
                        if(!resolve_native_floor_model_view(level,scene.base,rawModel,typed.model_reference,pending.model_reference,model,error)){return false;}
                        if(model>=0){
                            proof.domain=3;
                            if(!terrain.matches_source(level)||index>=terrain.pieces.size()||std::size_t(model)>=level.models.size()){return fail("Slope dynamic model/source pose table unavailable");}
                            const auto& m=level.models[std::size_t(model)];
                            if(m.bound_data.size%32||face>=m.bound_data.size/32||!callback_bytes_known(scene.bytes,scene.known_bytes,std::size_t(m.header.offset)+0x64,4)||
                               callback_read(scene.bytes,std::size_t(m.header.offset)+0x64,4)!=std::uint64_t(scene.base)+m.bound_data.offset){return fail("Slope dynamic model collision payload unqualified");}
                            std::uint32_t yaw=0;if(!sourceHalf(std::size_t(terrain.pieces[index].pose_offset)+2,yaw)||!normal(std::size_t(m.bound_data.offset)+32u*face+2)){return fail("Slope dynamic source pose/normal bytes unknown");}
                            //45D74 intentionally indexes the scene PIECE pose table by
                            //the normal POOL slot index, not the target actor's yaw.
                            input.reference_yaw=std::int32_t((yaw+2048u)&4095u);
                        }
                    }
                    //No20 flag or NULL model -> zero normal, but STILL run the
                    //math/quantizer. This yields7C868=1023, not outer-clear0.
                }
            }
        }
        NativeContactSlopeValues values;if(!compute_native_contact_slope(tables,angles,input,values)){return fail("Slope exact source arithmetic refused");}
        std::int32_t value=0;if(!native_contact_slope_value(values,selector,value)){return fail("Slope getter domain unqualified");}
        auto next=cache;next.owner=caller;next.values=values;next.values_known=true;
        proof.known=proof.input_known=true;proof.input=input;proof.values=values;
        cache=next;out=value;if(receipt){*receipt=proof;}return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
