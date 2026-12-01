#pragma once
#include "native-title-pictures.h"
#include "native-source-projection.h"
#include "native-process-projection.h"
#include "native-finu-glyph.h"
#include "camera_pose.h"
#include <optional>
namespace hp1native {
class NativeTitleLogoProfile {
    bool ready_=false;std::array<std::int16_t,9> rotation_{};
    friend bool prepare_native_title_logo(const std::filesystem::path&,NativeTitleLogoProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
    const auto& rotation()const noexcept{return rotation_;}
};
inline bool prepare_native_title_logo(const std::filesystem::path& gam,NativeTitleLogoProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);NativeTitleLogoProfile next;
    for(const auto& span:std::array<std::array<std::uint64_t,3>,5>{{{{0x16534,0x710,333149502419224986ull}},{{0x77908,32,4269439434665171957ull}},{{0x6c940,8192,5964674496695772237ull}},{{0x5d218,24,7134440655206303940ull}},{{0x5e3a4,44,5072201200774537071ull}}}}){
        file.seekg(span[0]-0xf800);std::uint64_t hash=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=file.get();if(c<0){error="Title logo original source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;
            if(span[0]==0x77908&&n<18){auto bits=std::uint16_t(next.rotation_[n/2]);bits|=std::uint16_t(std::uint8_t(c))<<(8*(n%2));std::memcpy(&next.rotation_[n/2],&bits,2);}}
        if(hash!=span[2]){error="Title logo source/matrix/table differs";return false;}
    }
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeTitleLogoStore {std::uint32_t pc=0,address=0,value=0;unsigned width=0;bool known=true;};
struct NativeTitleLogoInput {
    const NativeTitleProcessState* title=nullptr;
    NativeProcessProjection projection; // actual process13AB8/2408C,never the old PC logo projection
    bool clock_known=false,state_known=false,frame_known=false;
    std::uint32_t clock=0,state_7c7dc=0,index=0,table=0,cursor=0,head128=0;
    //5E3A4 also stores IR0. It has no reader in169A4,whose colours use1697C.
    //Keep that table unknown if its DQA/DQB producers are not composed.
    std::optional<std::int16_t> dqa;std::optional<std::int32_t> dqb;
    FinuRegion packet;
};
struct NativeTitleLogoPlan {
    bool returned=false;NativeTitleProcessState title;FinuRegion packet;
    std::vector<NativeTitleLogoStore> writes;std::vector<std::uint32_t> commands;
    NativeSourceProjection projection;std::array<std::uint32_t,3> translation{};
    std::uint32_t cursor=0,head128=0;unsigned points=0,quads=0,unknown_ir0=0;
};
inline bool plan_native_title_logo(const NativeTitleLogoProfile& profile,const SourceCameraTables& tables,
    const NativeTitleLogoInput& in,NativeTitleLogoPlan& out,std::string& error){
    if(!profile.ready()||!tables.ready||!in.title||!in.title->known||!in.title->logo_prepared||
       !in.projection.known||!in.projection.width||!in.projection.height||!in.clock_known||!in.state_known||!in.frame_known||
       in.index>1||in.table!=0x7f1a0+4096*in.index||in.cursor%4||in.cursor<in.packet.coordinate||
       in.packet.bytes.size()!=in.packet.known.size()||std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()>0x200000u||std::uint64_t(in.cursor)+256*52>std::uint64_t(in.packet.coordinate)+in.packet.bytes.size()||
       in.title->vectors.bytes.size()!=0x908||in.title->vectors.known.size()!=0x908||
       in.title->projected.bytes.size()!=0xd8c||in.title->projected.known.size()!=0xd8c){
        error="Title logo needs current process projection/clock/logo buffers and actual bounded OT128 arena";return false;}
    try{
        using namespace native_cell_detail;
        NativeTitleLogoPlan next;next.title=*in.title;next.packet=in.packet;next.cursor=in.cursor;next.head128=in.head128;
        next.translation={0,0xfffffe70u,2048};
        next.writes.push_back({0x169ac,0x78ee0,0xfffffe70u,4,true});
        next.writes.push_back({0x169dc,0x78edc,0,4,true});next.writes.push_back({0x169e0,0x78ee4,2048,4,true});
        const auto put=[&](NativeTitleLogoBuffer& b,unsigned pc,unsigned offset,std::uint32_t value,unsigned width,bool known=true){
            for(unsigned n=0;n<width;++n){if(known)b.bytes.at(offset+n)=std::uint8_t(value>>(8*n));b.known.at(offset+n)=known?1:0;}
            next.writes.push_back({pc,b.coordinate+offset,value,width,known});
        };
        //16534's source order is column-major SVECTOR storage,with pad unwritten.
        for(unsigned col=0;col<17;++col)for(unsigned row=0;row<17;++row){const auto at=8*(17*col+row);
            put(next.title.vectors,0x1654c,at+2,std::uint16_t(-1000+125*int(row)),2);
            put(next.title.vectors,0x16550,at,std::uint16_t(-1920+240*int(col)),2);put(next.title.vectors,0x16554,at+4,0,2);}
        //16870 writes the third289-word table,even though169A4 does not read it.
        //Its LAST512 bytes alias the particle allocation after IMG scratch-512.
        for(unsigned row=0;row<17;++row)for(unsigned col=0;col<17;++col){std::uint32_t colour=0;unsigned pc=0x16898;
            if(in.state_7c7dc!=1){
                const auto angle=(in.clock*32u-((row+col)*256u+2048u))&4095u;
                const auto shade=std::uint32_t(int(tables.eye_sine[angle])/48+128);
                colour=shade+(shade<<8)+(shade<<16);pc=0x16960;
            }
            put(next.title.projected,pc,0x908+4*(17*row+col),colour,4);
        }
        //16588 rotates the fixed(0,-400,2048) by source77908 and installs it
        //before RTPS. All components fit the low split; the high MVMVA is0.
        next.projection.rotation=profile.rotation();
        for(unsigned r=0;r<3;++r){std::int64_t sum=0;for(unsigned c=0;c<3;++c)sum+=std::int64_t(profile.rotation()[3*r+c])*s32(next.translation[c]);
            next.projection.translation[r]=std::uint32_t(floor12(sum));}
        next.projection.focal=in.projection.h_focal;
        next.projection.offset_x=std::int32_t(std::uint32_t(in.projection.width/2)<<16);
        next.projection.offset_y=std::int32_t(std::uint32_t(in.projection.height/2)<<16);
        std::array<std::uint32_t,289> xy{};
        for(unsigned col=0;col<17;++col)for(unsigned row=0;row<17;++row){
            const std::array<std::int16_t,3> vertex{std::int16_t(-1920+240*int(col)),std::int16_t(-1000+125*int(row)),0};
            const auto point=project_native_source_point(next.projection,vertex);const auto n=17*row+col;
            const auto screen=std::uint32_t(std::uint16_t(point.x))|(std::uint32_t(std::uint16_t(point.y))<<16);
            put(next.title.projected,0x5e3b4,4*n,screen,4);
            std::uint32_t ir0=0;const bool known=bool(in.dqa)&&bool(in.dqb);
            if(known){const auto mac=std::int64_t(*in.dqb)+std::int64_t(*in.dqa)*point.factor;
                ir0=std::uint32_t(std::clamp<std::int64_t>(floor12(mac),0,4096));}
            else ++next.unknown_ir0;
            put(next.title.projected,0x5e3b8,0x484+4*n,ir0,4,known);
            const auto y=native_title_logo_squash(point.y);put(next.title.projected,0x16830,4*n+2,std::uint16_t(y),2);
            xy[n]=(screen&65535u)|(std::uint32_t(std::uint16_t(y))<<16);++next.points;
        }
        std::array<NativeTitleLogoQuad,256> quads{};native_title_logo_quads(xy,in.clock,quads);
        const auto packet=[&](unsigned pc,unsigned at,std::uint32_t value,unsigned width){
            const auto offset=at-next.packet.coordinate;
            for(unsigned n=0;n<width;++n){next.packet.bytes.at(offset+n)=std::uint8_t(value>>(8*n));next.packet.known.at(offset+n)=1;}
            next.writes.push_back({pc,at,value,width,true});};
        constexpr std::array<std::array<unsigned,3>,4> rgbPC{{{{0x16a44,0x16a48,0x16a50}},{{0x16a5c,0x16a60,0x16a68}},{{0x16a74,0x16a78,0x16a80}},{{0x16a8c,0x16a90,0x16a98}}}};
        for(unsigned n=0;n<256;++n){const auto a=next.cursor;const auto& q=quads[n];
            for(unsigned v=0;v<4;++v)for(unsigned c=0;c<3;++c)packet(rgbPC[v][c],a+4+12*v+2-c,q.shade[v],1);
            packet(0x16a9c,a+14,0x7fe0,2);
            // Initial u1 write precedes the wrap correction exactly as source.
            packet(0x16ac8,a+24,(28*(n%16)+28)&127u,1);packet(0x16ad0,a+12,q.u0,1);packet(0x16ae0,a+26,q.tpage,2);
            packet(0x16ae4,a+36,q.u0,1);packet(0x16ae8,a+48,(28*(n%16)+28)&127u,1);
            packet(0x16aec,a+25,q.v0,1);packet(0x16af0,a+13,q.v0,1);packet(0x16af4,a+49,q.v1,1);packet(0x16afc,a+37,q.v1,1);
            if(((28*(n%16)+28)&127u)<q.u0){packet(0x16b08,a+24,q.u1,1);packet(0x16b0c,a+48,q.u1,1);}
            packet(0x16b2c,a+8,q.xy[0]&65535u,2);packet(0x16b3c,a+10,q.xy[0]>>16,2);
            packet(0x16b4c,a+20,q.xy[1]&65535u,2);packet(0x16b68,a+22,q.xy[1]>>16,2);
            packet(0x16b74,a+32,q.xy[2]&65535u,2);packet(0x16b80,a+34,q.xy[2]>>16,2);
            packet(0x16b8c,a+44,q.xy[3]&65535u,2);packet(0x16b98,a+3,12,1);packet(0x16ba0,a+7,0x3c,1);packet(0x16bb4,a+46,q.xy[3]>>16,2);
            packet(0x16bc8,a,0x0c000000u|(next.head128&0xffffffu),4);
            next.head128=(next.head128&0xff000000u)|(a&0xffffffu);next.writes.push_back({0x16bec,in.table+512,next.head128,4,true});
            next.cursor+=52;next.writes.push_back({0x16bf8,0x78e80+4*in.index,next.cursor,4,true});next.commands.push_back(a+4);++next.quads;
        }
        next.title.logo_translation=next.translation;next.title.logo_translation_known=true;
        next.returned=true;out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
