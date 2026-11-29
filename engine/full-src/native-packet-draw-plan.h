#pragma once
#include "native-graphics-packet-frame.h"
#include "native-graphics-frame.h"
#include <unordered_set>
#include "native-effect-line.h"
namespace hp1native {
struct NativePacketVertex {float x=0,y=0,u=0,v=0,r=0,g=0,b=0;};
struct NativePacketDrawOp {
    std::uint32_t source_address=0; // actual DMA node payload word, not a palette heuristic
    enum Kind{Primitive,Fill,Copy}kind=Primitive;
    std::array<NativePacketVertex,6> vertices{};std::vector<NativePacketVertex> line_vertices;unsigned vertex_count=0;
    const NativePacketVertex& vertex_at(unsigned index)const noexcept{return line_vertices.empty()?vertices[index]:line_vertices[index];}
    std::array<std::uint32_t,6> state{};std::array<unsigned,6> rectangle{};
    std::array<std::uint8_t,3> colour{};std::uint16_t clut=0;
    bool textured=false,raw=false,semi=false,dither=false;
};
struct NativePacketDrawPlan {
    std::vector<NativePacketDrawOp> operations;
    NativeGraphicsFramePlan frame;NativeGraphicsLayoutState layout;
    std::array<std::uint32_t,6> draw_after{};
    unsigned nodes=0,commands=0,primitives=0,triangles=0,textured=0,semi=0;
};
// Compile owned source data into native draws. No hardware registers, CPU or
// GTE runtime. Unsupported operations never become silent omissions.
inline bool plan_native_packet_draws(const std::filesystem::path& gam,const NativeOrderingFrameState& order,const NativePacketStorageSnapshot& storage,const NativeGraphicsLiveLayoutSnapshot& bank,const NativeGraphicsSdkSnapshot& sdk,const std::array<std::uint32_t,6>& draw,NativePacketDrawPlan& out,std::string& error,bool prefix_completed=false){
    NativeGraphicsFrameProfile profile;if(!prepare_native_graphics_frame(gam,profile,error))return false;
    const auto fail=[&](const char* why){error=why;return false;};
    try{NativePacketDrawPlan next;NativeGraphicsFrameInput frame;frame.layout=bank.layout;frame.ordering=order;frame.display_index=bank.display_index;frame.display_index_known=bank.display_index_known;frame.platform_quiescent_known=frame.platform_quiescent=true;
        if(prefix_completed){next.frame.layout=bank.layout;next.frame.ordering=order;next.frame.display_index=bank.display_index;}
        else if(!plan_native_graphics_frame(profile,frame,next.frame,error))return false;
        next.layout=next.frame.layout;next.draw_after=draw;
        // This is private draw-list rendering,not a whole source-frame receipt:
        // wait/GP1 display requests remain caller obligations before publishing.
        for(const auto& call:next.frame.platform_calls)if(call.target==0x58f60){NativePacketDrawOp op;op.kind=NativePacketDrawOp::Fill;
            const auto at=call.arguments[0]-NativeGraphicsLayoutState::base;const auto half=[&](unsigned i){return unsigned(bank.layout.bytes[at+i])|(unsigned(bank.layout.bytes[at+i+1])<<8);};
            if(half(0)%64||half(4)%64||half(4)>1023||half(6)>511)return fail("Frame clear requires qualified aligned bounded Fill02");
            op.rectangle={half(0),half(2),half(4),half(6),0,0};for(unsigned c=0;c<3;++c)op.colour[c]=std::uint8_t(call.arguments[c+1]);next.operations.push_back(op);}
        const auto index=order.index;if(index>1||!storage.allocated||storage.buffers[index].base!=order.packet_bases[index])return fail("Packet draw has no current selected backing");
        const auto& buffer=storage.buffers[index];const auto end=order.packet_cursors[index];
        const auto read=[&](std::uint32_t address,std::uint32_t& value,std::uint8_t* available=nullptr){
            value=0;if(available)*available=15;if(address&3u)return false;
            if(address>=next.frame.ordering.current_table&&address<next.frame.ordering.current_table+4096){const auto slot=(address-next.frame.ordering.current_table)/4;if(!next.frame.ordering.tables[index].known.test(slot))return false;value=next.frame.ordering.tables[index].words[slot];return true;}
            if(address>=NativeGraphicsLayoutState::base&&address+4<=NativeGraphicsLayoutState::base+next.layout.bytes.size()){const auto at=address-NativeGraphicsLayoutState::base;for(unsigned j=0;j<4;++j){if(!next.layout.known.test(at+j))return false;value|=std::uint32_t(next.layout.bytes[at+j])<<(8*j);}return true;}
            if(address==0x6fc70){if(!order.sdk_link_known)return false;value=order.sdk_link;return true;}
            if(address>=0x6fc74&&address<=0x6fc80){if(!sdk.service_payloads_known)return false;value=sdk.service_copy[(address-0x6fc74)/4];return true;}
            if(address>=0x6fc5c&&address<=0x6fc6c){if(!sdk.service_payloads_known)return false;value=sdk.service_tail[(address-0x6fc5c)/4];return true;}
            const NativePacketBuffer* backing=nullptr;if(address>=buffer.base&&std::uint64_t(address)+4<=end)backing=&buffer;
            for(const auto& candidate:storage.auxiliary)if(address>=candidate.base&&std::uint64_t(address)+4<=std::uint64_t(candidate.base)+candidate.bytes.size()){if(backing)return false;backing=&candidate;}
            if(!backing||backing->known.size()!=backing->bytes.size()){return false;}const auto at=address-backing->base;if(std::uint64_t(at)+4>backing->bytes.size())return false;
            std::uint8_t mask=0;for(unsigned j=0;j<4;++j){if(backing->known[at+j])mask|=std::uint8_t(1u<<j);value|=std::uint32_t(backing->bytes[at+j])<<(8*j);}if(available){*available=mask;return true;}return mask==15;
        };
        const auto signed11=[](unsigned v){v&=2047;return v&1024?int(v)-2048:int(v);};
        const auto vertex=[&](std::uint32_t xy,std::uint32_t colour,std::uint32_t uv){NativePacketVertex v;v.x=float(signed11(xy)+signed11(next.draw_after[2]));v.y=float(signed11(xy>>16)+signed11(next.draw_after[2]>>11));v.u=float(uv&255);v.v=float((uv>>8)&255);v.r=float(colour&255);v.g=float((colour>>8)&255);v.b=float((colour>>16)&255);return v;};
        std::unordered_set<std::uint32_t> visited;auto address=next.frame.ordering.current_table+4092;const auto limit=buffer.bytes.size()/4+1200;
        while(address!=0xffffff){if(visited.size()>=limit||!visited.insert(address).second)return fail("Native packet draw list is cyclic or unbounded");std::uint32_t tag;if(!read(address,tag))return fail("Native packet tag outside known owned nodes");++next.nodes;
            std::vector<std::uint32_t> words(tag>>24);std::vector<std::uint8_t> available(words.size(),15);for(unsigned i=0;i<words.size();++i)if(!read(address+4+4*i,words[i],&available[i]))return fail("Native packet payload outside known owned backing");
            for(unsigned cursor=0;cursor<words.size();){if(!(available[cursor]&8u))return fail("Native packet opcode byte unknown");const auto command=words[cursor]>>24;const auto remaining=words.size()-cursor;const auto* w=words.data()+cursor;++next.commands;const auto known=[&](unsigned at,unsigned mask){return at<remaining&&(available[cursor+at]&mask)==mask;};
                if(command==0){++cursor;continue;}
                if(command>=0xe1&&command<=0xe6){if(!known(0,15))return fail("Native draw state word unknown");const unsigned slot=command==0xe1?3:command==0xe2?4:command==0xe3?0:command==0xe4?1:command==0xe5?2:5;
                    if(command==0xe6&&(w[0]&3u))return fail("Native packet pixel-mask path is not yet qualified");
                    next.draw_after[slot]=w[0];++cursor;continue;}
                NativePacketDrawOp op;op.source_address=address+4u+4u*unsigned(cursor);unsigned consumed=0;op.state=next.draw_after;
                if(command==0x80){for(unsigned j=0;j<4;++j)if(!known(j,15))return fail("Native copy parameter unknown");if(remaining<4)return fail("Truncated native image copy");op.kind=NativePacketDrawOp::Copy;op.rectangle={w[1]&1023u,(w[1]>>16)&511u,w[2]&1023u,(w[2]>>16)&511u,((w[3]-1)&1023u)+1,(((w[3]>>16)-1)&511u)+1};
                    if(op.rectangle[0]+op.rectangle[4]>1024||op.rectangle[2]+op.rectangle[4]>1024||op.rectangle[1]+op.rectangle[5]>512||op.rectangle[3]+op.rectangle[5]>512)return fail("Wrapped native framebuffer copy requires qualification");
                    consumed=4;
                }else if(command>=0x20&&command<0x40){const bool shaded=command&16u,quad=command&8u;op.textured=command&4u;op.raw=command&1u;op.semi=command&2u;const unsigned n=quad?4:3;consumed=1+n+(shaded?n-1:0)+(op.textured?n:0);if(remaining<consumed)return fail("Truncated native polygon");
                    if(!known(0,op.textured&&op.raw?8u:15u)){return fail("Native primitive consumed colour/opcode unknown");}
                    std::array<NativePacketVertex,4> v{};std::uint32_t colour=w[0],uv=0;unsigned at=1;std::uint16_t tpage=0;
                    for(unsigned i=0;i<n;++i){if(i&&shaded){if(!(op.textured&&op.raw)&&!known(at,7))return fail("Native shaded RGB unknown");colour=w[at++];}if(!known(at,15))return fail("Native primitive XY unknown");const auto xy=w[at++];if(op.textured){if(!known(at,i<2?15:3))return fail("Native consumed UV/CLUT/TPAGE unknown");uv=w[at++];if(!i)op.clut=std::uint16_t(uv>>16);if(i==1)tpage=std::uint16_t(uv>>16);}v[i]=vertex(xy,colour,uv);}
                    if(op.textured){next.draw_after[3]=(next.draw_after[3]&~0x9ffu)|(tpage&0x9ffu);op.state=next.draw_after;}
                    const unsigned indices[6]{0,1,2,2,1,3};for(unsigned t=0;t<(quad?2u:1u);++t){const auto& a=v[indices[3*t]];const auto& b=v[indices[3*t+1]];const auto& c=v[indices[3*t+2]];const auto width=std::max({a.x,b.x,c.x})-std::min({a.x,b.x,c.x}),height=std::max({a.y,b.y,c.y})-std::min({a.y,b.y,c.y});if(width>1023||height>511)continue;for(unsigned k=0;k<3;++k)op.vertices[op.vertex_count++]=v[indices[3*t+k]];}
                    op.dither=(op.state[3]&512u)&&(shaded||(op.textured&&!op.raw));
                }else if(command==0x40||command==0x42){
                    if(remaining<3||!known(0,15)||!known(1,15)||!known(2,15))return fail("Native line colour/XY unknown or truncated");
                    if(op.state[5]&3u)return fail("Native line mask mode requires qualification");
                    op.semi=command&2u;const std::array<std::int16_t,2> a{std::int16_t(std::uint16_t(w[1])),std::int16_t(std::uint16_t(w[1]>>16))},b{std::int16_t(std::uint16_t(w[2])),std::int16_t(std::uint16_t(w[2]>>16))};
                    const auto pixels=native_effect_line_samples(a,b);op.line_vertices.reserve(6*pixels.size());
                    for(const auto& pixel:pixels){auto q=vertex(std::uint32_t(std::uint16_t(pixel[0]))|(std::uint32_t(std::uint16_t(pixel[1]))<<16),w[0],0);auto r=q,s=q,t=q;r.x+=1;s.y+=1;t.x+=1;t.y+=1;for(const auto& v:std::array<NativePacketVertex,6>{q,r,s,s,r,t})op.line_vertices.push_back(v);}
                    op.vertex_count=unsigned(op.line_vertices.size());consumed=3;
                }else if(command>=0x60&&command<0x80){const unsigned size=(command>>3)&3;op.textured=command&4u;op.raw=command&1u;op.semi=command&2u;consumed=2+(op.textured?1:0)+(size?0:1);if(remaining<consumed)return fail("Truncated native rectangle");
                    if(!known(0,15)||!known(1,15)||(op.textured&&!known(2,15))||(!size&&!known(consumed-1,15))){return fail("Native rectangle parameter unknown");}
                    const auto uv=op.textured?w[2]:0;op.clut=std::uint16_t(uv>>16);const unsigned sizes[4]{0,1,8,16};const auto width=size?sizes[size]:w[consumed-1]&1023u,height=size?sizes[size]:(w[consumed-1]>>16)&511u;
                    auto a=vertex(w[1],w[0],uv);auto b=a,c=a,d=a;b.x+=float(width);c.y+=float(height);d.x+=float(width);d.y+=float(height);
                    const float ux=(op.state[3]&4096u)?-1.f:1.f,vy=(op.state[3]&8192u)?-1.f:1.f;b.u+=ux*float(width);c.v+=vy*float(height);d.u=b.u;d.v=c.v;op.vertices={a,b,c,c,b,d};op.vertex_count=width&&height?6:0;
                }else return fail("Native packet opcode has no qualified consumer");
                if((op.state[5]&3u)|| (op.textured&&(op.state[3]&0x800u)))return fail("Native mask/Y2 texture mode requires qualification");
                if(op.kind==NativePacketDrawOp::Primitive){++next.primitives;next.triangles+=op.vertex_count/3;next.textured+=op.textured;next.semi+=op.semi;}
                next.operations.push_back(op);cursor+=consumed;
            }address=tag&0xffffffu;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Native draw compilation allocation refused";return false;}
}
}
