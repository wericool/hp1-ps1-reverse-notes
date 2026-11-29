#pragma once
#include "native-static-floor.h"
#include "native-floor-observation.h"
#include "camera_pose.h"
#include "npc_floor_domain.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
// Original 0x43A78 (dynamic actor-model collision of the normal floor query 0x42CC8) and the merge of its three contact groups
// with the static 0x434D0 contacts (0x42E44..0x4349C). Native port of the recovered arithmetic: every multiply keeps the original
// 32-bit wrap, every division truncates toward zero, all face/edge bytes are the actor model's own collision payload from the owned
// level data. Nothing is invented: any structurally unexpected input refuses (the original would trap or read NULL).
struct NativeDynamicContact {
    bool found=false;
    std::uint32_t actor_index=0,face=0; // actor index = (slot - normal pool base) / 364 (original E4+8), face index in the model payload
    std::uint8_t surface=0;             // face byte 1
    std::int32_t height=0,delta=0;
};
struct NativeDynamicContacts {
    NativeDynamicContact below,above,ceiling;
    bool any()const noexcept{return below.found||above.found||ceiling.found;}
};
struct NativeDynamicFloorInput {
    const CastleHubLevelRecords* level=nullptr;
    const SourceCameraTables* tables=nullptr;          // eye_sine = original 0x6C940 halfword table
    const NativeOwnedFloorObservation* observation=nullptr;
    const NpcFloorDomainResult* domain=nullptr;        // surviving candidates in actual normal-list order
    const std::vector<NativeActorVmSnapshot>* states=nullptr;
    std::uint32_t pool_base=0;                         // [0x7A4AC]
    std::int32_t bias=0;                               // [0x7A4B4]
    std::uint32_t query_flags_9c=0;
};
namespace dynamic_floor_detail {
inline std::int32_t mul(std::int32_t a,std::int32_t b){return std::int32_t(std::uint32_t(a)*std::uint32_t(b));}
inline std::int32_t add(std::int32_t a,std::int32_t b){return std::int32_t(std::uint32_t(a)+std::uint32_t(b));}
inline std::int32_t sub(std::int32_t a,std::int32_t b){return std::int32_t(std::uint32_t(a)-std::uint32_t(b));}
inline std::int32_t sra(std::int32_t a,unsigned n){return a>=0?std::int32_t(std::uint32_t(a)>>n):~std::int32_t(~std::uint32_t(a)>>n);}
inline std::int32_t s8(std::uint8_t v){return v<0x80?std::int32_t(v):std::int32_t(v)-256;}
inline std::int32_t s16(std::uint8_t lo,std::uint8_t hi){const auto v=std::uint32_t(lo)|(std::uint32_t(hi)<<8);return v<0x8000u?std::int32_t(v):std::int32_t(v)-65536;}
inline bool divide(std::int32_t numerator,std::int32_t denominator,std::int32_t& out){
    if(denominator==0||(denominator==-1&&numerator==INT32_MIN)){return false;} // the original executes `break`
    out=numerator/denominator;return true;
}
}
// Plain-data candidate for the arithmetic core (testable against the original 0x43A78 without any level objects).
struct NativeDynamicCandidateData {
    std::int32_t actor_id=-1;
    std::array<std::int32_t,3> position{};
    std::array<std::int16_t,3> scale{};
    std::int32_t yaw_word=0;            // raw actor+0x28 word
    const std::uint8_t* faces=nullptr;  // model collision payload, 32 bytes per face
    unsigned total=0;                   // floor + ceiling + wall counts
};
// Raw result of the three contact groups exactly as 0x43A78 leaves its 0x44-byte buffer (sp58).
struct NativeDynamicRaw {
    std::int32_t aHeight=-0x10000,aDelta=1000000,aFace=-1,aActor=-1;
    std::int32_t bHeight=10000000,bDelta=-1000000,bFace=-1,bActor=-1;
    std::int32_t cHeight=0,cDelta=0,cFace=0,cActor=-1;
    std::uint8_t aSurface=0,bSurface=0,cSurface=0;
};
inline bool query_native_dynamic_floor_core(const std::vector<NativeDynamicCandidateData>& candidates,const std::int16_t* sineTable,
    const std::array<std::int32_t,3>& probe,std::int32_t bias,std::uint32_t queryFlags,NativeDynamicRaw& out,std::string& error){
    using namespace dynamic_floor_detail;
    const auto fail=[&](const std::string& why){error=why;return false;};
    const unsigned filterMask=(queryFlags&0x08000000u)?0x10u:0x20u;
    const bool ceilingMode=(queryFlags&0x200000u)!=0;
    NativeDynamicRaw raw;
    if(ceilingMode){raw.cHeight=10000000;raw.cDelta=-10000000;raw.cFace=-1;}
    bool stopped=false;
    for(const auto& candidate:candidates){
        if(stopped){break;}
        if(!candidate.total){continue;}
        if(!candidate.faces){return fail("Dynamic candidate has no face payload");}
        const std::int32_t dx=sub(probe[0],candidate.position[0]),dz=sub(probe[2],candidate.position[2]);
        const std::int32_t angle=sub(0,sra(candidate.yaw_word,12));
        const std::int32_t sine=sineTable[std::size_t(angle&0xfff)];
        const std::int32_t cosine=sineTable[std::size_t((std::int32_t(std::int16_t(angle))+1024)&0xfff)];
        std::int32_t px=add(mul(dz,sine),mul(dx,cosine));
        std::int32_t pz=sub(mul(dz,cosine),mul(dx,sine));
        std::int32_t py=0;
        const std::int32_t scaleX=candidate.scale[0],scaleY=candidate.scale[1],scaleZ=candidate.scale[2];
        if(scaleY!=0){if(!divide(std::int32_t(std::uint32_t(sub(probe[1],candidate.position[1]))<<12),scaleY,py)){return fail("Dynamic candidate Y scale division traps");}}
        py=add(py,bias);
        if(scaleX!=0x1000){if(!divide(px,scaleX,px)){return fail("Dynamic candidate X scale division traps (scale 0 with nonzero Z scale)");}}else{px=sra(px,12);}
        if(scaleZ!=0x1000){if(!divide(pz,scaleZ,pz)){return fail("Dynamic candidate Z scale division traps (scale 0 with nonzero X scale)");}}else{pz=sra(pz,12);}
        for(unsigned index=0;index<candidate.total&&!stopped;++index){
            const std::uint8_t* face=candidate.faces+std::size_t(index)*32;
            if(face[1]&filterMask){continue;}
            const std::int32_t ny=s8(face[3])*32; // plane normal Y << 5; its sign selects floor/ceiling
            if(ny==0){continue;}
            if(!ceilingMode&&ny<0){continue;}
            const std::int32_t nx=s8(face[2])*32,nzv=s8(face[4])*32;
            const std::int32_t planeD=std::int32_t(std::uint32_t(s16(face[6],face[7]))<<12);
            const std::int32_t numerator=sub(planeD,add(add(mul(nx,px),mul(ny,py)),mul(nzv,pz)));
            std::int32_t lo=0;
            if(!divide(numerator,sub(0,ny),lo)){return fail("Dynamic face plane division traps");}
            const std::int32_t atPlane=sub(py,lo);
            const std::int32_t height=add(sra(mul(atPlane,scaleY),12),candidate.position[1]);
            const unsigned edges=(face[0]&1u)?4u:3u;
            const std::int32_t threshold=sub(-64,sra(sub(4096,ny),6));
            const auto edgesPass=[&]{
                for(unsigned edge=0;edge<edges;++edge){
                    const std::uint8_t* e=face+6*edge;
                    const std::int32_t value=sub(sra(add(add(mul(s8(e[8])*32,px),mul(s8(e[9])*32,atPlane)),mul(s8(e[10])*32,pz)),12),s16(e[12],e[13]));
                    if(value<threshold){return false;}
                }
                return true;
            };
            if(lo>=-128){
                if(!(lo<raw.aDelta&&ny>0)){continue;}
                if(!(raw.aHeight<height)){continue;}
                if(!edgesPass()){continue;}
                raw.aHeight=height;raw.aDelta=lo;raw.aActor=candidate.actor_id;raw.aFace=std::int32_t(index);raw.aSurface=face[1];
                if(queryFlags&0x100000u){stopped=true;} // 0x43ED0: the first accepted floor ends the whole query
            }else{
                const bool floorSide=ny>0&&height<raw.bHeight;
                if(!(floorSide||height<raw.cHeight)){continue;}
                if(!edgesPass()){continue;}
                if(floorSide){raw.bHeight=height;raw.bDelta=lo;raw.bActor=candidate.actor_id;raw.bFace=std::int32_t(index);raw.bSurface=face[1];}
                else{raw.cActor=candidate.actor_id;raw.cFace=std::int32_t(index);raw.cHeight=height;raw.cDelta=lo;raw.cSurface=face[1];}
            }
        }
    }
    out=raw;error.clear();return true;
}
inline bool query_native_dynamic_floor(const NativeDynamicFloorInput& in,NativeDynamicContacts& out,std::string& error){
    const auto fail=[&](const std::string& why){error=why;return false;};
    if(!in.level||!in.tables||!in.tables->ready||!in.observation||!in.observation->known||!in.domain||!in.states){return fail("Dynamic floor inputs unavailable");}
    const auto& pool=in.observation->pool;
    const auto& query=in.observation->query;
    std::vector<NativeDynamicCandidateData> candidates;
    for(const auto& candidate:in.domain->geometry_candidates){
        const auto actorIt=std::find_if(pool.normal_actors.begin(),pool.normal_actors.end(),[&](const auto& a){return a.actor_id==candidate.actor_id;});
        if(actorIt==pool.normal_actors.end()||candidate.actor_id<0||std::size_t(candidate.actor_id)>=in.states->size()){return fail("Dynamic candidate actor is not in the observed pool");}
        const auto& actor=*actorIt;const auto& snapshot=(*in.states)[std::size_t(candidate.actor_id)];
        if(!snapshot.known||!actor.position_observed||!actor.scales_observed){return fail("Dynamic candidate state unknown");}
        for(unsigned b=4;b<8;++b){if(!snapshot.state.rotation_known[b]){return fail("Dynamic candidate yaw word unknown");}}
        if(candidate.model_index<0||std::size_t(candidate.model_index)>=in.level->models.size()){return fail("Dynamic candidate model index invalid");}
        const auto& model=in.level->models[std::size_t(candidate.model_index)];
        const unsigned total=unsigned(candidate.collision_counts[0])+candidate.collision_counts[1]+candidate.collision_counts[2];
        if(!total){continue;}
        if(model.raw_header.size()<0x68||model.bound_data.size!=std::uint64_t(total)*32||model.bound_data.offset>in.level->dpsx.size()||
           in.level->dpsx.size()-model.bound_data.offset<model.bound_data.size){return fail("Dynamic model collision payload is not the counted face array");}
        const std::uint32_t facePointer=std::uint32_t(model.raw_header[0x64])|(std::uint32_t(model.raw_header[0x65])<<8)|(std::uint32_t(model.raw_header[0x66])<<16)|(std::uint32_t(model.raw_header[0x67])<<24);
        // The file stores 0 (relocated by the loader); a nonzero stored value must equal the payload offset.
        if(facePointer!=0&&facePointer!=model.bound_data.offset){return fail("Dynamic model face pointer "+std::to_string(facePointer)+" differs from payload offset "+std::to_string(model.bound_data.offset));}
        NativeDynamicCandidateData data;data.actor_id=candidate.actor_id;data.position=actor.position;
        data.scale={actor.scale[0],actor.scale[1],actor.scale[2]};data.yaw_word=std::int32_t(snapshot.state.rotation_words[1]);
        data.faces=in.level->dpsx.data()+model.bound_data.offset;data.total=total;
        candidates.push_back(data);
    }
    NativeDynamicRaw raw;
    if(!query_native_dynamic_floor_core(candidates,in.tables->eye_sine.data(),query.probe,in.bias,in.query_flags_9c,raw,error)){return false;}
    const bool ceilingMode=(in.query_flags_9c&0x200000u)!=0;
    const auto make=[&](std::int32_t actorId,std::int32_t face,std::int32_t height,std::int32_t delta,std::uint8_t surface,NativeDynamicContact& contact){
        contact=NativeDynamicContact{};
        if(face<0||actorId<0){return true;}
        if(std::size_t(actorId)>=in.states->size()){return false;}
        const auto slot=(*in.states)[std::size_t(actorId)].slot;
        if(slot<in.pool_base||(slot-in.pool_base)%364){return false;}
        contact.found=true;contact.actor_index=(slot-in.pool_base)/364;contact.face=std::uint32_t(face);contact.surface=surface;contact.height=height;contact.delta=delta;
        return true;
    };
    NativeDynamicContacts next;
    if(!make(raw.aActor,raw.aFace,raw.aHeight,raw.aDelta,raw.aSurface,next.below)||!make(raw.bActor,raw.bFace,raw.bHeight,raw.bDelta,raw.bSurface,next.above)||
       !make(raw.cActor,ceilingMode?raw.cFace:-1,raw.cHeight,raw.cDelta,raw.cSurface,next.ceiling)){return fail("Dynamic contact actor slot/index unavailable");}
    out=next;error.clear();return true;
}
// Full merge of 0x42CC8 (after the static 0x434D0 and dynamic 0x43A78 queries) for the caller 0x39934 (+9C bit 0x40000 cleared):
// writes the 44 collision bytes of the primary record exactly like the original; bytes the original does not touch keep their
// knownness. Supersedes plan_native_static_floor_contacts when dynamic contacts exist.
inline bool plan_native_floor_contacts(const NativeActorCameraBindProfile& source,
    std::uint32_t queryFlags,std::uint32_t flagsA0,const std::array<std::int32_t,3>& position,
    const TerrainVerticalContacts& contacts,const NativeDynamicContacts& dynamic,const NativeActorCollisionSnapshot& before,
    NativeActorCollisionSnapshot& after,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!source.ready()||before.actor_id<0||!before.owner_token.owner||!before.owner_token.generation||
       (before.known_bytes>>44)||(queryFlags&0x40000u))return fail("Floor merge needs qualified39934 cleared40000/current collision owner");
    auto next=before;
    const auto write=[&](unsigned at,unsigned width,std::uint32_t value){
        for(unsigned b=0;b<width;++b){next.bytes[at+b]=std::uint8_t(value>>(8*b));next.known_bytes|=std::uint64_t{1}<<(at+b);}
    };
    const auto read=[&](unsigned at,unsigned width,std::uint32_t& value){
        value=0;for(unsigned b=0;b<width;++b){if(!(next.known_bytes&(std::uint64_t{1}<<(at+b))))return false;value|=std::uint32_t(next.bytes[at+b])<<(8*b);}return true;
    };
    const auto flags=[&](std::uint32_t clear,std::uint32_t set){
        std::uint32_t value=0;if(!read(6,2,value))return false;write(6,2,(value&~clear)|set);return true;
    };
    const auto& sBelow=contacts.floor_below_probe;const auto& sAbove=contacts.floor_above_probe;const auto& sCeiling=contacts.ceiling_above_probe;
    const bool sA=sBelow.found,sB=sAbove.found,sC=sCeiling.found,dA=dynamic.below.found,dB=dynamic.above.found,dC=dynamic.ceiling.found;
    if(queryFlags&0x200000u){
        if(!flags(0x10,0))return fail("Floor ceiling prior collision flags unknown");
        write(32,4,0x3e8000);write(5,1,14);
        if(sC||dC){
            const std::int32_t staticHeight=sC?sCeiling.height:10000000,dynamicHeight=dC?dynamic.ceiling.height:10000000;
            const bool useStatic=staticHeight<dynamicHeight;
            if((useStatic&&!sC)||(!useStatic&&!dC))return fail("Floor ceiling selects an absent source group");
            const auto height=useStatic?staticHeight:dynamicHeight;
            write(32,4,std::uint32_t(height));write(5,1,useStatic?sCeiling.surface:dynamic.ceiling.surface);
            std::uint32_t actorHeight=0;if(!read(16,4,actorHeight))return fail("Floor ceiling current actor height unknown");
            const auto bits=std::uint32_t(position[1])+actorHeight;std::int32_t top=0;std::memcpy(&top,&bits,4);
            if(top>=height&&!flags(0,0x10))return fail("Floor ceiling collision flags unavailable");
        }
    }
    const auto writeStatic=[&](const TerrainContact& c){
        write(0,4,std::uint32_t(c.height));write(4,1,c.surface);
        if(!flags(2,1))return false;
        write(12,2,c.piece);write(14,2,c.face);return true;
    };
    const auto writeDynamic=[&](const NativeDynamicContact& c){
        write(0,4,std::uint32_t(c.height));write(4,1,c.surface);
        if(!flags(1,2))return false;
        write(8,2,c.actor_index);write(10,2,c.face);return true;
    };
    if(sA||dA){
        const std::int32_t staticHeight=sA?sBelow.height:-0x10000,dynamicHeight=dA?dynamic.below.height:-0x10000;
        const bool useStatic=(dynamicHeight<staticHeight)||!dA;
        if(useStatic){if(!sA)return fail("Floor selects an absent static below group");if(!writeStatic(sBelow))return fail("Floor prior collision flags unknown");}
        else if(!writeDynamic(dynamic.below))return fail("Floor prior collision flags unknown");
    }else if(sB||dB){
        const std::int32_t staticHeight=sB?sAbove.height:10000000,dynamicHeight=dB?dynamic.above.height:10000000;
        if(staticHeight<dynamicHeight){if(!sB)return fail("Floor selects an absent static above group");if(!writeStatic(sAbove))return fail("Floor prior collision flags unknown");}
        else{if(!dB)return fail("Floor selects an absent dynamic above group");if(!writeDynamic(dynamic.above))return fail("Floor prior collision flags unknown");}
    }else if(!(flagsA0&0x100u))write(4,1,14);
    std::uint32_t surface=0;
    if(!read(4,1,surface))return fail("Retained floor surface unknown");
    if(surface==14){write(0,4,0xffff0000u);if(!flags(3,0))return fail("No floor prior collision flags unknown");}
    const auto* staticSelected=sA?&sBelow:(sB?&sAbove:nullptr);
    if(staticSelected){write(20,4,std::uint32_t(staticSelected->height));write(28,1,staticSelected->surface);}
    else{write(20,4,0xffff0000u);write(28,1,14);}
    if(!read(28,1,surface))return fail("Floor secondary surface unavailable");
    if(surface==14)write(20,4,0xffff0000u);
    const auto* dynamicSelected=dA?&dynamic.below:(dB?&dynamic.above:nullptr);
    if(dynamicSelected){write(24,4,std::uint32_t(dynamicSelected->height));write(29,1,dynamicSelected->surface);}
    else{write(24,4,0xffff0000u);write(29,1,14);}
    if(!read(29,1,surface))return fail("Floor dynamic surface unavailable");
    if(surface==14)write(24,4,0xffff0000u);
    after=next;error.clear();return true;
}
}
