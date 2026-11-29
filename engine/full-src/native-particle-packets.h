#pragma once
#include "native-particle-sprite.h"
#include "native-particle-trail.h"
#include "native-particle-cell-elision.h"
#include "native-particle-cell.h"
#include "native-untextured-packet.h"
#include "native-packet-storage.h"
namespace hp1native {
class NativeParticlePacketProfile {
    bool ready_=false;SourceCameraTables tables_;NativeUntexturedPacketProfile flat_;
    friend bool prepare_native_particle_packets(const std::filesystem::path&,NativeParticlePacketProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    const SourceCameraTables& tables()const noexcept{return tables_;}
    const NativeUntexturedPacketProfile& flat()const noexcept{return flat_;}
};
inline bool prepare_native_particle_packets(const std::filesystem::path& gam,NativeParticlePacketProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);file.seekg(0x4fd2c-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned j=0;j<7416;++j){const auto v=file.get();if(v<0){error="Particle draw source truncated";return false;}hash=(hash^std::uint8_t(v))*1099511628211ull;}
    if(hash!=1245147340624227820ull){error="Particle draw source differs";return false;}
    file.seekg(0x78904-0xf800);hash=14695981039346656037ull;for(unsigned j=0;j<96;++j){const auto v=file.get();if(v<0){error="Particle static geometry truncated";return false;}hash=(hash^std::uint8_t(v))*1099511628211ull;}
    if(hash!=12810166432580934581ull){error="Particle static identity/corner data differs";return false;}
    NativeParticlePacketProfile next;if(!load_source_camera_tables(gam,next.tables_,error)||!prepare_native_untextured_packet(gam,next.flat_,error))return false;next.ready_=true;out=std::move(next);error.clear();return true;
}
struct NativeParticlePacketInput {
    const ParticleBootSnapshot* pool=nullptr;const DpsxLoadPrefixSnapshot* scene=nullptr;const DpsxTailPoolSnapshot* tail=nullptr;
    NativeSourceProjection camera;std::uint16_t stamp=0;std::vector<std::array<std::uint8_t,12>> descriptors;
    const NativePacketBuffer* buffer=nullptr;std::uint32_t cursor=0,ordering_table=0;NativeOrderingTable table;
};
struct NativeParticlePacketPlan {
    NativeActorNormalPacketPlan packets;unsigned members=0,cell_culled=0,body_culled=0,trail_culled=0,lines=0,ft4=0,xz=0,flat=0,empty_cell_reads=0,dma_nodes=0;
    std::uint32_t start_cursor=0;std::uint16_t stamp=0;std::uint64_t pool_generation=0,pool_revision=0;
    std::vector<std::uint32_t> slots;
};
// Complete4FD80 suffix after its existing51D44 counter receipt. Geometry and
// cell reads use the recovered native producers. This only appends source
// packets;it never ages,updates,relinks or fabricates the live particle pool.
inline bool plan_native_particle_packets(const NativeParticlePacketProfile& profile,const NativeParticlePacketInput& in,NativeParticlePacketPlan& out,std::string& error){
    if(!profile.ready()||!in.pool||!in.pool->known||!in.scene||!in.scene->known||!in.ordering_table||(in.ordering_table&3u)||!in.buffer||in.buffer->bytes.size()!=in.buffer->known.size()||in.cursor<in.buffer->base||(in.cursor&3u)||std::uint64_t(in.cursor-in.buffer->base)>in.buffer->bytes.size()||in.buffer->base<0x88744||std::uint64_t(in.buffer->base)+in.buffer->bytes.size()>0x200000){error="Particle draw requires bounded SAME owned pool/scene/arena";return false;}
    try{
        NativeParticlePacketPlan next;next.start_cursor=in.cursor;next.stamp=in.stamp;next.pool_generation=in.pool->generation;next.pool_revision=in.pool->last_sequence;next.packets.cursor=in.cursor;next.packets.table=in.table;
        TpsxImage image;image.descriptors=in.descriptors;image.stored_descriptor_count=unsigned(in.descriptors.size());
        const auto emit=[&](unsigned offset,unsigned width,std::uint32_t value){const auto at=std::uint64_t(next.packets.cursor-in.buffer->base)+offset;if(at+width>in.buffer->bytes.size())throw std::runtime_error("Particle packet exceeds SAME arena");const auto off=next.packets.cursor-in.cursor+offset;next.packets.writes.push_back({off,value,width});next.packets.high_water=std::max(next.packets.high_water,off+width);};
        const auto bucket=[](bool screen,unsigned depth){return screen?1u:(depth>>5)<=256u?depth>>5:224u+(depth>>8);};
        const auto link=[&](unsigned key,unsigned count,unsigned bytes){if(std::uint64_t(next.packets.cursor-in.buffer->base)+bytes>in.buffer->bytes.size())throw std::runtime_error("Particle complete node exceeds SAME arena");if(key>=1024||!next.packets.table.known.test(key))throw std::runtime_error("Particle OT bucket unknown");const auto old=next.packets.table.words[key];emit(0,4,(count<<24)|(old&0xffffffu));next.packets.table.words[key]=(old&0xff000000u)|(next.packets.cursor&0xffffffu);next.packets.cursor+=bytes;++next.packets.emitted;++next.dma_nodes;};
        const auto xy=[](const auto& point){return std::uint32_t(std::uint16_t(point[0]))|(std::uint32_t(std::uint16_t(point[1]))<<16);};
        std::vector<bool> seen(in.pool->records.size());auto cursor=in.pool->active_head;
        while(cursor){
            if(cursor<in.pool->allocation_base||(cursor-in.pool->allocation_base)%68){throw std::runtime_error("Particle active pointer outside aligned pool");}const auto index=(cursor-in.pool->allocation_base)/68;
            if(index>=in.pool->records.size()||seen[index]){throw std::runtime_error("Particle active list outside pool or cyclic");}seen[index]=true;next.slots.push_back(cursor);++next.members;
            const auto& record=in.pool->records[index];const auto get=[&](unsigned at,unsigned width){std::uint32_t v=0;if(at>68||width>68-at)throw std::runtime_error("Particle consumed field outside record");for(unsigned j=0;j<width;++j){if(!record.known.test(at+j))throw std::runtime_error("Particle consumed record byte unknown");v|=std::uint32_t(record.bytes[at+j])<<(8*j);}return v;};
            const auto flags=get(0x14,4);cursor=get(0,4);
            if(!(flags&0x10000u)){
                bool visible=false;if(!native_particle_cell_visible(*in.scene,get(0x18,4),get(0x20,4),in.stamp,visible,error)){
                    bool empty=false;if(!in.tail||!native_particle_tail_cell_body_empty(*in.scene,*in.tail,record,image,profile.tables(),in.camera,empty)||!empty)return false;++next.empty_cell_reads;++next.cell_culled;continue;
                }
                if(!visible){++next.cell_culled;continue;}
            }
            NativeParticleTrail trail;if(!prepare_native_particle_trail(record,in.camera,trail,error))return false;
            if(trail.visible){
                emit(4,1,trail.colour[0]);emit(5,1,trail.colour[1]);emit(3,1,3);emit(7,1,0x40);emit(6,1,trail.colour[2]);emit(8,4,xy(trail.xy[0]));emit(12,4,xy(trail.xy[1]));if(trail.semi)emit(7,1,0x42);link(bucket(trail.screen,trail.depth),3,16);++next.lines;
            }else if(flags&0x20000u)++next.trail_culled;
            NativeParticleSprite body;if(!prepare_native_particle_sprite(record,image,profile.tables(),in.camera,body,error))return false;
            if(!body.visible){++next.body_culled;continue;}
            if(body.untextured){
                NativeUntexturedPacketInput flat;flat.packet=next.packets.cursor;flat.ordering_table=in.ordering_table;flat.xy=xy(body.xy[0]);flat.depth=body.depth;const auto key=bucket(body.screen,body.depth);if(key>=1024||!next.packets.table.known.test(key))throw std::runtime_error("Flat particle OT unavailable");flat.ordering_head_known=true;flat.ordering_head=next.packets.table.words[key];
                const auto at=flat.packet-in.buffer->base;for(unsigned j=0;j<32&&at+j<in.buffer->bytes.size();++j){flat.bytes[j]=in.buffer->bytes[at+j];flat.known[j]=in.buffer->known[at+j]!=0;}
                NativeUntexturedPacketPlan planned;if(!plan_native_untextured_packet(profile.flat(),record,flat,planned,error))return false;
                if(std::uint64_t(at)+planned.packet_bytes>in.buffer->bytes.size())throw std::runtime_error("Flat particle exceeds SAME arena");
                for(const auto& w:planned.writes){if(w.address==planned.ordering_address)next.packets.table.words[key]=w.value;else emit(w.address-flat.packet,w.width,w.value);}
                next.packets.cursor=planned.next_packet;next.dma_nodes+=planned.writes_blend?2:1;++next.packets.emitted;++next.flat;continue;
            }
            const auto& d=in.descriptors.at(body.texture);const auto half=[&](unsigned at){return std::uint32_t(d[at])|(std::uint32_t(d[at+1])<<8);};const bool plane=flags&0x1000u;
            emit(4,1,body.colour[0]);emit(5,1,body.colour[1]);emit(22,2,(d[6]&0x9fu)|((flags>>16)&0x60u));emit(6,1,body.colour[2]);emit(14,2,half(2));emit(12,2,half(4));emit(20,2,half(0));emit(28,2,half(10));emit(36,2,half(8));
            emit(8,4,xy(body.xy[0]));emit(16,4,xy(body.xy[1]));emit(24,4,xy(body.xy[2]));if(plane)emit(32,4,xy(body.xy[3]));emit(3,1,9);emit(7,1,plane?(body.semi?0x2e:0x2c):0x2c);if(!plane){emit(32,4,xy(body.xy[3]));if(body.semi)emit(7,1,0x2e);}
            link(bucket(body.screen,body.depth),9,40);++next.ft4;next.xz+=plane;
        }
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
