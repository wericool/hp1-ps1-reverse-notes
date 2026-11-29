#include "scene_resource_program.h"
#include <new>
namespace hp1native {
struct SceneResourceProgramAccess {
    static bool ready(const SceneResourceProgramProfile& p){return p.ready_;}
    static auto& state(OwnedSceneResourceProgram& o){return o.state_;}
    static auto& input(OwnedSceneResourceProgram& o){return o.input_;}
};
namespace {
bool fail(std::string& e,const char* message){e=message;return false;}
std::uint16_t half(const std::uint8_t* p){return std::uint16_t(p[0])|std::uint16_t(std::uint16_t(p[1])<<8);}
bool known(const SceneResourceTexturePreimage& t,unsigned at,unsigned n){
    for(unsigned i=0;i<n;++i){if(!t.known[at+i]){return false;}}return true;
}
void output(SceneResourcePacketBuffer& b,unsigned at,std::uint32_t value,unsigned width){
    for(unsigned i=0;i<width;++i){b.bytes[at+i]=std::uint8_t(value>>(8*i));b.known[at+i]=1;}
}
void driver_request(SceneResourceProgramSnapshot& s,const SceneResourceTexturePreimage& t){
    auto& d=s.driver;d.pending=true;d.source_x=std::uint16_t(t.bytes[4]+s.captured_page_x);
    d.ordinal=(d.row*8+d.column)*3+d.phase;
    d.source_y=std::uint16_t(t.bytes[5]+s.captured_page_y);d.destination_x=std::uint16_t(1016+d.column);
    d.destination_y=std::uint16_t(504+d.row);d.rectangle_argument=d.phase==1;
    if(d.phase==0){d.callee_address=0x58DDC;d.caller_address=0x469B0;d.delay_address=0x469B4;d.return_address=0x469B8;}
    else if(d.phase==1){d.callee_address=0x590E8;d.caller_address=0x469C0;d.delay_address=0x469C4;d.return_address=0x469C8;}
    else{d.callee_address=0x58DDC;d.caller_address=0x469C8;d.delay_address=0x469CC;d.return_address=0x469D0;}
    s.next_source_address=d.callee_address;
}
void mutate(SceneResourceTexturePreimage& t){
    t.bytes[10]=0x39;t.bytes[4]=0x39;const auto h=half(t.bytes.data()+6);
    t.bytes[11]=0xF9;t.bytes[9]=0xF9;t.bytes[8]=0x3E;t.bytes[5]=0xFE;t.bytes[0]=0x3E;t.bytes[1]=0xFE;
    const auto updated=std::uint16_t(h|0x1F);t.bytes[6]=std::uint8_t(updated);t.bytes[7]=std::uint8_t(updated>>8);
    for(unsigned i:{0u,1u,4u,5u,6u,7u,8u,9u,10u,11u}){t.known[i]=1;}
}
bool write_packet(SceneResourceProgramSnapshot& s,SceneResourceTexturePreimage& t,bool quad,std::string& error){
    if(!known(t,2,10)||(quad&&!known(t,0,2))){return fail(error,"Scene packet required texture halfword unknown");}
    auto& b=s.buffers[s.pass];const unsigned at=52*s.face;
    output(b,at+0x16,half(t.bytes.data()+6),2);output(b,at+0x0E,half(t.bytes.data()+2),2);
    output(b,at+0x0C,half(t.bytes.data()+(quad?0:8)),2);output(b,at+0x14,half(t.bytes.data()+(quad?4:10)),2);
    output(b,at+0x1C,half(t.bytes.data()+(quad?8:4)),2);
    if(quad){output(b,at+0x24,half(t.bytes.data()+10),2);}
    return true;
}
bool run(SceneResourceProgramSnapshot& s,const SceneResourceProgramInput& input,std::string& error){
    while(s.pass<2){
        if(s.face==input.face_count){++s.pass;s.face=0;continue;}
        const auto& face=input.faces[s.face];if(!face.selector_fields_known){return fail(error,"Scene face index/flags unknown");}
        const auto index=half(face.bytes.data()+0x10); //Original offsets are hexadecimal.
        if(index>=s.textures.size()){return fail(error,"Scene texture index out of captured bounds");}
        auto& t=s.textures[index];const bool quad=(half(face.bytes.data()+0x12)&0x800)!=0;
        if(quad){
            if(!known(t,0,1)||!known(t,4,1)){return fail(error,"Scene quad predicate texture byte unknown");}
            const int difference=int(t.bytes[0])-int(t.bytes[4]);
            if(difference>-2&&difference<2){
                if(!known(t,6,2)){return fail(error,"Scene special texture page unknown");}
                if(!s.special_sequence_started){
                    if(!known(t,5,1)){return fail(error,"Scene special rectangle y unknown");}
                    s.special_sequence_started=true;const auto page=half(t.bytes.data()+6);
                    s.captured_page_x=(page&15u)<<6;s.captured_page_y=(std::uint32_t(page)<<4)&0x100;
                    s.driver={};driver_request(s,t);return true;
                }
                mutate(t);
            }
        }
        if(!write_packet(s,t,quad,error)){return false;}
        auto& b=s.buffers[s.pass];const unsigned at=52*s.face;
        output(b,at+3,quad?9:7,1);output(b,at+4,input.color,4);output(b,at+7,quad?0x2C:0x24,1);++s.face;
    }
    s.completed=true;s.driver.pending=false;s.next_source_address=0x42CB8;s.return_value=0;return true;
}
}
bool prepare_scene_resource_program(const std::filesystem::path& gam,SceneResourceProgramProfile& out,std::string& error){
    SceneResourceProgramProfile next;if(!prepare_front_end_heap(gam,next.source_,error)){return false;}next.ready_=true;out=next;return true;
}
bool begin_scene_resource_program(const SceneResourceProgramProfile& p,const SceneResourceProgramCall& c,
    const SceneResourceProgramInput& input,const OwnedSceneResourceBuffers& buffers,OwnedSceneResourceProgram& out,std::string& error){
    error.clear();const auto& bs=buffers.snapshot();const auto& old=out.snapshot();
    if(!SceneResourceProgramAccess::ready(p)||!c.observed||c.source_address!=0x46810||c.caller_address!=0x42CB0||
        !input.nonnull_resource_observed||!input.stable_source_memory_observed||!input.color_known||!bs.known||
        !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||c.sequence<=bs.last_sequence||
        input.face_count>140||input.faces.size()!=input.face_count){return fail(error,"Scene resource captured inputs/caller/buffers/order unavailable");}
    for(const auto& b:bs.buffers){if(b.bytes.size()!=0x1C70||b.known.size()!=0x1C70){return fail(error,"Scene resource buffer extent unavailable");}}
    try{
        SceneResourceProgramSnapshot next;next.generation=c.generation;next.last_sequence=c.sequence;next.buffer_generation=bs.generation;
        next.buffers=bs.buffers;next.textures=input.textures;
        next.shared_words={{{0x7D340,0x7D000},{0x7D348,0x7D000},{0x7C7A8,0x7D000},{0x7D404,0},{0x7C6F0,0},{0x7D344,0x7D000},{0x7D34C,0x7D000},{0x7C7AC,0x7D000}}};
        if(!run(next,input,error)){return false;}next.known=true;auto captured=input;
        SceneResourceProgramAccess::input(out)=std::move(captured);SceneResourceProgramAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene resource captured host allocation refused");}
}
bool resume_scene_resource_program(const SceneResourceProgramProfile& p,const SceneResourceDriverReturn& c,
    OwnedSceneResourceProgram& out,std::string& error){
    error.clear();const auto& old=out.snapshot();const auto& d=old.driver;
    if(!SceneResourceProgramAccess::ready(p)||!old.known||old.completed||!d.pending||!c.observed||!c.callee_effects_observed||
        !c.stable_source_memory_observed||c.generation!=old.generation||!c.sequence||c.sequence<=old.last_sequence||
        c.callee_address!=d.callee_address||c.caller_address!=d.caller_address||c.request_ordinal!=d.ordinal){return fail(error,"Scene resource actual driver return/effects/order unavailable");}
    try{
        auto next=old;next.last_sequence=c.sequence;const auto& input=SceneResourceProgramAccess::input(out);
        auto& request=next.driver;const auto index=half(input.faces[next.face].bytes.data()+0x10);auto& t=next.textures[index];
        if(request.phase<2){++request.phase;driver_request(next,t);}
        else{
            request.phase=0;++request.column;if(request.column==8){request.column=0;++request.row;}
            if(request.row<8){driver_request(next,t);}else{request.pending=false;if(!run(next,input,error)){return false;}}
        }
        SceneResourceProgramAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Scene resource continuation host allocation refused");}
}
}
