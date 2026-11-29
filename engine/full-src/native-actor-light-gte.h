#pragma once
// r607 item 98: actor GTE lighting (presentation). Integer port of the per-actor light setup 1FE50..203EC and the
// per-normal NCT / NCDT colour pass 20B3C..20F3C of the actor draw 1F6xx. Nothing here writes game state.
//   defaults (1B5A0, per level): light matrix 0x79274 = map header +0x58, colour matrix 0x79254 = map header +0x78
//   (row-major Q12, 9 halves), FC = 0 (1B840), RGBC = word 0x77A70 (EURO1.GAM data: 255, 255, 255).
//   per actor: copy defaults to 0x79314 / 0x79338; for the selected lights actor +0x156 / +0x157 (255 = none, records
//   [0x79438] stride 32) row `slot` of the light matrix = -(P - Lpos) * 4096 / SquareRoot12(sum SQR sf=1) and column
//   `slot` of the colour matrix = (byte +0x10.. * att) >> 8 (slot 2 when only one light, else i + 1); LLM = L * M
//   (MVMVA RT x IR sf=1 lm=0) with M the actor rotation; BK = actor +0x158.. << 4 when +0x15B, else [0x78AD4] +0x44.. << 4.
//   per normal (model +0x50, group runs by countdown): LLM_g = LLM * R_group (group 0 keeps LLM when the base clip header
//   +0x10 is non-zero), NCT (NCDT when IR0 is used), colour per model vertex (faces fetch colour[vertex index]).
#include "native-model-light.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <vector>
namespace hp1native {
struct NativeActorLightTables {bool known=false;std::array<std::int16_t,192> sqrt12{};std::array<std::uint8_t,3> rgb{};};
inline bool load_native_actor_light_tables(const std::filesystem::path& gam,NativeActorLightTables& out,std::string& error){
    std::ifstream file(gam,std::ios::binary|std::ios::ate);
    if(!file||file.tellg()<std::streamoff(0x77a74-0xf800)||file.tellg()>std::streamoff(8*1024*1024)){error="Actor light tables: cannot read EURO1.GAM";return false;}
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file.tellg()));file.seekg(0);file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
    const auto at=[](std::uint32_t pc){return std::size_t(pc-0xf800);};
    const auto word=[&](std::uint32_t pc){const auto o=at(pc);return std::uint32_t(bytes[o])|std::uint32_t(bytes[o+1])<<8|std::uint32_t(bytes[o+2])<<16|std::uint32_t(bytes[o+3])<<24;};
    if(!file||bytes.size()<at(0x77a74)||word(0x5dab8)!=0x85ad0f8cu||word(0x1f74c)!=0x24e77a70u||word(0x1f750)!=0xc8e60000u){error="Actor light tables: EURO1.GAM code signature differs";return false;}
    NativeActorLightTables next;next.known=true;
    for(unsigned i=0;i<192;++i){const auto o=at(0x70f8c+2*i);next.sqrt12[i]=std::int16_t(std::uint16_t(bytes[o]|bytes[o+1]<<8));}
    for(unsigned k=0;k<3;++k)next.rgb[k]=bytes[at(0x77a70)+k];
    out=next;error.clear();return true;
}
// 5DA54 SquareRoot12 (LZCS + table 0x70F8C): about sqrt(x) * 64.
inline std::int32_t native_square_root12(const NativeActorLightTables& t,std::int32_t a){
    if(a==0)return 0;
    const std::uint32_t u=std::uint32_t(a<0?~a:a);std::int32_t lz=0;while(lz<32&&!(u&(0x80000000u>>lz)))++lz;
    if(lz==32)return 0;
    const std::int32_t t2=lz&~1,t1=(0x13-t2)>>1;
    std::int32_t m=t2-0x18>=0?std::int32_t(std::uint32_t(a)<<((t2-0x18)&31)):(a>>((0x18-t2)&31));
    const std::int32_t index=m-0x40;if(index<0||index>=192)return 0;   // positive inputs normalise to 0x40..0xFF
    const std::int32_t v=t.sqrt12[std::size_t(index)];
    return t1>=0?std::int32_t(std::uint32_t(v)<<(t1&31)):std::int32_t(std::uint32_t(v)>>((-t1)&31));
}
inline std::int16_t native_gte_ir(std::int64_t mac,bool lm){const std::int64_t lo=lm?0:-0x8000;return std::int16_t(mac<lo?lo:mac>0x7fff?0x7fff:mac);}
// MVMVA sf=1 lm=0 with a matrix and IR = column j of B, for each column: out = A * B.
inline std::array<std::int16_t,9> native_gte_matrix_product(const std::array<std::int16_t,9>& a,const std::array<std::int16_t,9>& b){
    std::array<std::int16_t,9> out{};
    for(unsigned j=0;j<3;++j)for(unsigned r=0;r<3;++r){std::int64_t mac=0;for(unsigned k=0;k<3;++k)mac+=std::int64_t(a[r*3+k])*b[k*3+j];out[r*3+j]=native_gte_ir(mac>>12,false);}
    return out;
}
struct NativeActorLightState {
    std::array<std::int16_t,9> llm{},lcm{};std::array<std::int32_t,3> bk{};std::array<std::uint8_t,3> rgb{};
    std::int32_t ir0=0;bool depth_cue=false,fog=false,fog_hidden=false;std::int32_t fog_near=0,fog_far=0;
};
struct NativeActorLightInput {
    std::array<std::uint8_t,2> indices{{255,255}};          // actor +0x156 / +0x157
    std::array<std::uint8_t,4> own_bk{};                     // actor +0x158..+0x15B
    std::array<std::int16_t,9> rotation{};                   // actor matrix (0x79418)
    std::array<std::int32_t,3> translation{};                // 0x7942C
    std::uint32_t word_134=0x1000,flags_a0=0;                // fade, flags (bit 0x10 keep at fade 0, bit 0x400000 fog pair)
    bool fog_ranges_known=false;std::array<std::int32_t,4> fog_ranges{}; // owned current normal/alternate near/far
    bool depth_known=false;std::int32_t depth_sz=0;          // $fp = SZ of model header point 0 (1FC94 RTPT)
};
// 1FA00..1FC1C + 1FCB4: RT = camera 78E40 rotation * actor rotation (MVMVA sf=1 lm=0), TR = camera R * t split at bit 15
// (high part sf=0 then << 3, low part sf=1 + camera TR), then RTPT sf=1 of model header point 0: SZ1 = clamp(MAC3, 0, 0xFFFF).
inline std::int32_t native_actor_depth_sz(const std::array<std::int16_t,9>& cameraR,const std::array<std::int32_t,3>& cameraT,
    const std::array<std::int16_t,9>& rotation,const std::array<std::int32_t,3>& translation,const std::array<std::int16_t,3>& point){
    const auto rt=native_gte_matrix_product(cameraR,rotation);
    std::array<std::int32_t,3> hi{},lo{};
    for(unsigned k=0;k<3;++k){std::int32_t t=translation[k];
        if(t<0){const std::int32_t n=std::int32_t(0u-std::uint32_t(t));hi[k]=-(n>>15);lo[k]=-(n&0x7fff);}else{hi[k]=t>>15;lo[k]=t&0x7fff;}}
    std::int64_t tz=0;
    {   std::int64_t mh=0,ml=std::int64_t(cameraT[2])*0x1000;
        for(unsigned k=0;k<3;++k){mh+=std::int64_t(cameraR[6+k])*std::int16_t(std::uint16_t(hi[k]));ml+=std::int64_t(cameraR[6+k])*std::int16_t(std::uint16_t(lo[k]));}
        tz=std::int64_t(std::int32_t(std::uint32_t(std::int32_t(ml>>12))+(std::uint32_t(std::int32_t(mh))<<3)));
    }
    std::int64_t mac=tz*0x1000;for(unsigned k=0;k<3;++k)mac+=std::int64_t(rt[6+k])*point[k];
    mac>>=12;return std::int32_t(mac<0?0:mac>0xffff?0xffff:mac);
}
// Light record +0x1C as last set by 0x13E (presentation log) or else the scene bytes.
inline bool native_actor_light_setup(const DpsxLoadPrefixSnapshot& scene,const NativeModelLightView& view,const NativeActorLightTables& t,
    const NativeActorLightInput& in,std::uint32_t marker,std::uint32_t word78a08,const std::vector<std::pair<std::uint32_t,std::int32_t>>* log,
    NativeActorLightState& out,bool& visible,std::string& error){
    if(!t.known||!scene.map.present){error="Actor light tables / map header unavailable";return false;}
    const auto h=std::uint64_t(scene.map.header);
    if(h+0x98>scene.bytes.size()||marker<scene.base||std::uint64_t(marker-scene.base)+0x47>scene.bytes.size()){error="Actor light header / marker outside the scene";return false;}
    const auto half=[&](std::uint64_t at){return std::int16_t(std::uint16_t(scene.bytes[at]|scene.bytes[at+1]<<8));};
    std::array<std::int16_t,9> L{},C{};for(unsigned i=0;i<9;++i){L[i]=half(h+0x58+2*i);C[i]=half(h+0x78+2*i);}
    for(unsigned i=0;i<2;++i){
        const std::uint32_t idx=in.indices[i];if(idx==255)continue;
        const unsigned slot=in.indices[i^1u]==255?2u:i+1u;
        std::uint32_t x=0,y=0,z=0,c0=0,c1=0,c2=0,type=0,a=0,b=0,intensity=0;
        if(!view.row(idx,0,4,x,error)||!view.row(idx,4,4,y,error)||!view.row(idx,8,4,z,error)||!view.row(idx,0x10,1,c0,error)||
           !view.row(idx,0x11,1,c1,error)||!view.row(idx,0x12,1,c2,error)||!view.row(idx,0x13,1,type,error)||!view.row(idx,0x14,4,a,error)||
           !view.row(idx,0x18,4,b,error)||!view.row(idx,0x1c,4,intensity,error))return false;
        if(log){const auto address=scene.base+view.records+32u*idx;for(const auto& e:*log)if(e.first==address)intensity=std::uint32_t(e.second);}
        const std::array<std::int32_t,3> d{{std::int32_t(std::uint32_t(in.translation[0])-x),std::int32_t(std::uint32_t(in.translation[1])-y),std::int32_t(std::uint32_t(in.translation[2])-z)}};
        std::int32_t sum=0;for(auto v:d){const std::int64_t ir=std::int16_t(std::uint16_t(v));sum=std::int32_t(std::uint32_t(sum)+std::uint32_t((ir*ir)>>12));}
        std::int32_t len=sum;
        if(sum>0){len=native_square_root12(t,sum);if(!len){error="Actor light SquareRoot12 is zero (original divide break)";return false;}
            for(unsigned k=0;k<3;++k){const std::int32_t n=std::int32_t(0u-(std::uint32_t(d[k])<<12));
                if(n==std::int32_t(0x80000000u)&&len==-1){error="Actor light divide overflow";return false;}
                L[slot*3+k]=std::int16_t(n/len);}}
        else for(unsigned k=0;k<3;++k)L[slot*3+k]=0;
        const std::int32_t sa=std::int32_t(a),sb=std::int32_t(b);
        const std::int32_t outer=std::int32_t((((std::uint32_t(sb)&1u)+2u)<<((std::uint32_t((sb>>1)+8))&31u))+std::uint32_t(sa));
        std::int32_t att=0;
        if(len<outer){
            if(sa<len){const std::int32_t num=std::int32_t(std::uint32_t(len-sa)<<12),den=outer-sa;att=0x1000-num/den;}
            else att=0x1000;
        }
        if(type==1){if(word78a08==1)att+=att>>1;if(word78a08==3)att-=att>>1;}
        else if(type==2)att=std::int32_t(std::uint32_t(att*std::int32_t(intensity))>>12);
        C[0*3+slot]=std::int16_t(std::int32_t(c0)*att>>8);C[1*3+slot]=std::int16_t(std::int32_t(c1)*att>>8);C[2*3+slot]=std::int16_t(std::int32_t(c2)*att>>8);
    }
    NativeActorLightState next;next.lcm=C;next.llm=native_gte_matrix_product(L,in.rotation);next.rgb=t.rgb;
    const auto mk=std::uint64_t(marker-scene.base);
    for(unsigned k=0;k<3;++k)next.bk[k]=in.own_bk[3]?std::int32_t(in.own_bk[k])<<4:std::int32_t(scene.bytes[mk+0x44+k])<<4;
    // 20408..204C8: fog range from the marker record (42B78: +0x3C near / +0x40 encoded far, or +0x34 / +0x38 with +0xA0 bit
    // 0x400000); $fp >= far skips the draw, $fp > near gives IR0 = ((fp - near) << 12) / (far - near) and NCDT.
    // NATIVE POLICY when the depth is not known: $fp taken as near (no fog).
    visible=true;
    if(in.depth_known){
        const auto word=[&](std::uint64_t at){return std::int32_t(std::uint32_t(scene.bytes[at])|std::uint32_t(scene.bytes[at+1])<<8|std::uint32_t(scene.bytes[at+2])<<16|std::uint32_t(scene.bytes[at+3])<<24);};
        const bool pair=(in.flags_a0&0x400000u)!=0;const std::int32_t nearZ=in.fog_ranges_known?in.fog_ranges[pair?2:0]:word(mk+(pair?0x34:0x3c)),code=word(mk+(pair?0x38:0x40));
        const std::int32_t farZ=in.fog_ranges_known?in.fog_ranges[pair?3:1]:std::int32_t((((std::uint32_t(code)&1u)+2u)<<((std::uint32_t((code>>1)+8))&31u))+std::uint32_t(nearZ));
        const std::int32_t fp=in.depth_sz;next.fog_near=nearZ;next.fog_far=farZ;
        if(!(fp<farZ)){visible=false;next.fog_hidden=true;out=next;error.clear();return true;}
        if(nearZ<fp){const std::int32_t den=farZ-nearZ;if(!den){error="Actor fog range is empty (original divide break)";return false;}
            next.ir0=std::int32_t(std::uint32_t(fp-nearZ)<<12)/den;next.depth_cue=true;next.fog=true;}
    }
    // 204CC: fade word +0x134 below 0x1000: zero hides the actor unless flags +0xA0 bit 0x10; else IR0 toward FC = 0.
    if(in.word_134<0x1000){
        if(!in.word_134&&!(in.flags_a0&0x10u)){visible=false;}
        next.ir0=0x1000-std::int32_t(std::uint32_t((0x1000-next.ir0)*std::int32_t(in.word_134))>>12);next.depth_cue=true;
    }
    out=next;error.clear();return true;
}
// One NCT / NCDT colour (R, G, B) for a normal with the current LLM.
inline std::array<std::uint8_t,3> native_actor_nct(const NativeActorLightState& s,const std::array<std::int16_t,9>& llm,const std::array<std::int16_t,3>& n){
    std::array<std::int64_t,3> ir{};
    for(unsigned r=0;r<3;++r){std::int64_t mac=0;for(unsigned k=0;k<3;++k)mac+=std::int64_t(llm[r*3+k])*n[k];ir[r]=native_gte_ir(mac>>12,true);}
    std::array<std::int64_t,3> c{};
    for(unsigned r=0;r<3;++r){std::int64_t mac=std::int64_t(s.bk[r])*0x1000;for(unsigned k=0;k<3;++k)mac+=std::int64_t(s.lcm[r*3+k])*ir[k];c[r]=native_gte_ir(mac>>12,true);}
    std::array<std::uint8_t,3> out{};
    for(unsigned r=0;r<3;++r){
        // Source212DC uses NCT(20),which outputs the colour-matrix MAC
        // directly. Only21260 NCDT(16) multiplies RGBC before depth cue.
        std::int64_t mac=c[r];
        if(s.depth_cue){const auto base=(std::int64_t(s.rgb[r])*c[r])<<4;
            const std::int64_t t=native_gte_ir((0-base)>>12,false);
            mac=(t*std::int16_t(std::uint16_t(s.ir0))+base)>>12;}
        const std::int64_t v=mac>>4;out[r]=std::uint8_t(v<0?0:v>255?255:v);
    }
    return out;
}
// Colours per model vertex (normal) with group runs; groups are the pose's row-major Q12 group rotations.
inline bool native_actor_normal_colours(const NativeActorLightState& s,const std::vector<std::array<std::int16_t,3>>& normals,
    const std::vector<std::uint32_t>& normalGroup,const std::vector<std::array<std::int16_t,9>>& groups,bool keepGroup0,
    std::vector<std::array<std::uint8_t,3>>& out){
    if(normals.size()!=normalGroup.size())return false;
    out.resize(normals.size());std::uint32_t current=0xffffffffu;std::array<std::int16_t,9> llm{};
    for(std::size_t i=0;i<normals.size();++i){
        const auto g=normalGroup[i];if(g>=groups.size())return false;
        if(g!=current){llm=g==0&&keepGroup0?s.llm:native_gte_matrix_product(s.llm,groups[g]);current=g;}
        out[i]=native_actor_nct(s,llm,normals[i]);
    }
    return true;
}
}
