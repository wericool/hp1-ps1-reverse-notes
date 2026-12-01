#include "audio_disc_read.h"
#include "process_frame_budget.h"
#include "audio_stream_start.h"
#include "audio_stream_refill.h"
#include "audio_stream_progress.h"
#include "audio_stream_dispatch.h"
#include "audio_frame_schedule.h"
#include "native-sound-descriptor.h"
#include "audio_menu_bank.h"
#include "native-scene-sound-stop.h"
#include "audio_resource_manager.h"
#include "audio_bank_group.h"
#include "audio_manager_queue.h"
#include "audio_bank_request.h"
#include "audio_manager_dispatch.h"
#include "audio_bank_physical.h"
#include "audio_bank_active_gain.h"
#include "audio_bank_active_rate.h"
#include "audio_bank_channel_launch.h"
#include "audio_manager_child_return.h"
#include "audio_kind1_cold_dispatch.h"
#include "audio_frame_prefix.h"
#include <fstream>
#include <algorithm>
#include "audio_bank_load_prefix.h"
#include "audio_kind1_irq.h"
#include <limits>
#include <new>
#include <type_traits>
#include <stdexcept>
namespace hp1native {
struct AudioResourceManagerAccess {
    static auto& frame_tick(OwnedAudioFrameTick& o){return o.state_;}
    static auto& schedule(OwnedAudioManagerSchedule& o){return o.state_;}
    static auto& stream_dispatch(OwnedAudioStreamDispatch& o){return o.state_;}
    static auto& disc_tick(OwnedAudioDiscTick& o){return o.state_;}
    static auto& sample_queue(OwnedAudioStreamQueue& o){return o.state_;}
    static auto& activation(OwnedAudioStreamActivation& o){return o.state_;}
    static auto& file(OwnedAudioDiscFile& o){return o.state_;}
    static auto& native_read(OwnedNativeAudioDiscRead& o){return o.state_;}
    static auto& disc(OwnedAudioDiscQueue& o){return o.state_;}
    static auto& read(OwnedAudioStreamRead& o){return o.state_;}
    static auto& start(OwnedAudioStreamStart& o){return o.state_;}
    static auto& refill(OwnedAudioStreamRefill& o){return o.state_;}

    static bool ready(const AudioFramePrefixProfile& p){return p.ready_;}
    static bool ready(const AudioKind1ColdDispatchProfile& p){return p.ready_;}
    static bool ready(const AudioBankChannelLaunchProfile& p){return p.ready_;}
    static bool ready(const AudioBankActiveRateProfile& p){return p.ready_;}
    static bool ready(const AudioBankActiveGainProfile& p){return p.ready_;}
    static bool ready(const AudioBankPhysicalProfile& p){return p.ready_;}
    static bool ready(const AudioManagerDispatchProfile& p){return p.ready_;}
    static const auto& repeat_pitch(const AudioManagerDispatchProfile& p){return p.repeat_pitch_;}
    static bool ready(const AudioBankRequestProfile& p){return p.ready_;}
    static auto& group(OwnedAudioBankGroup& g){return g.state_;}
    static bool ready(const AudioResourceManagerProfile& p){return p.ready_;}
    static const auto& heap(const AudioResourceManagerProfile& p){return p.heap_;}
    static auto& tail(OwnedAudioServiceTail& t){return t.state_;}
    static auto& services(OwnedAudioStreamingServices& s){return s.state_;}
    static auto& state(OwnedAudioResourceManager& m){return m.state_;}
    static auto& irq(OwnedAudioKind1IRQ& o){return o.state_;}
    static auto& prefix(OwnedAudioKind1Prefix& o){return o.state_;}
    static auto& voice(OwnedAudioKind1Voice& o){return o.state_;}
    static auto& caller(OwnedAudioCallerReturn& o){return o.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool backing(std::uint32_t a,std::size_t size){
    return a&&(a&3u)==0&&(a&0xE0000000u)==0&&std::uint64_t(a)+size<=0x200000;
}
AudioEngineRegion region(std::uint32_t coordinate,std::size_t size){
    AudioEngineRegion r;r.coordinate=coordinate;r.bytes.resize(size);r.known.resize(size);return r;
}
struct Memory {
    AudioResourceManagerSnapshot& n;
    AudioEngineRegion* physical=nullptr;
    AudioEngineRegion* secondary=nullptr;
    AudioEngineRegion* room=nullptr;
    AudioEngineRegion& locate(std::uint32_t a,std::size_t size){
        for(auto* r:{&n.manager,&n.commands,&n.logical_records,&n.engine,&n.scratch,&n.auxiliary})
            if(a>=r->coordinate&&std::uint64_t(a-r->coordinate)+size<=r->bytes.size())return *r;
        if(physical&&physical->bytes.size()==physical->known.size()&&a>=physical->coordinate&&std::uint64_t(a-physical->coordinate)+size<=physical->bytes.size())return *physical;
        if(secondary&&secondary->bytes.size()==secondary->known.size()&&a>=secondary->coordinate&&std::uint64_t(a-secondary->coordinate)+size<=secondary->bytes.size())return *secondary;
        if(room&&room->bytes.size()==room->known.size()&&a>=room->coordinate&&std::uint64_t(a-room->coordinate)+size<=room->bytes.size())return *room;
        throw std::logic_error("Audio manager native coordinate outside owned regions");
    }
    std::uint32_t read(std::uint32_t a){
        auto& r=locate(a,4);const auto at=a-r.coordinate;std::uint32_t v=0;
        for(unsigned i=0;i<4;++i){if(!r.known[at+i])throw std::logic_error("Audio manager required word unknown at "+std::to_string(a)+" byte "+std::to_string(i));v|=std::uint32_t(r.bytes[at+i])<<(8*i);}return v;
    }
    std::uint32_t read(std::uint32_t a,unsigned width){
        if(width!=1&&width!=2)throw std::logic_error("Audio manager bounded narrow read width differs");
        auto& r=locate(a,width);const auto at=a-r.coordinate;std::uint32_t value=0;
        if(r.bytes.size()!=r.known.size())throw std::logic_error("Audio manager byte knownness extent differs");
        for(unsigned i=0;i<width;++i){if(!r.known[at+i])throw std::logic_error("Audio manager required narrow field unknown at "+std::to_string(a)+" width "+std::to_string(width)+" byte "+std::to_string(i));value|=std::uint32_t(r.bytes[at+i])<<(8*i);}
        return value;
    }
    void copy_byte_to_self(std::uint32_t a,std::uint32_t pc){
        auto& r=locate(a,1);const auto at=a-r.coordinate;
        if(r.bytes.size()!=r.known.size()||r.known[at]>1)throw std::logic_error("Audio manager byte transport knowledge invalid");
        // LBU499C0 -> SB47F54 copies the identical symbolic byte. No branch,
        // index or arithmetic consumes its value in this47F28 allocation path.
        // Keep unknownness: the STORE log records bytes, never certifies them.
        n.writes.push_back({pc,a,r.bytes[at],1});
    }
    void write(std::uint32_t a,std::uint32_t v,std::uint32_t pc,unsigned width=4){
        auto& r=locate(a,width);const auto at=a-r.coordinate;
        for(unsigned i=0;i<width;++i){r.bytes[at+i]=std::uint8_t(v>>(8*i));r.known[at+i]=1;}
        n.writes.push_back({pc,a,v,std::uint8_t(width)});
    }
    void add_opaque_word(std::uint32_t address,std::uint32_t increment,std::uint32_t pc){
        auto& r=locate(address,4);const auto at=address-r.coordinate;
        if(r.known.size()!=r.bytes.size())throw std::logic_error("Opaque word knownness extent differs");
        std::uint32_t backing=0;std::array<std::uint8_t,4> mask{};
        bool carry_zero=true,carry_one=false;
        for(unsigned b=0;b<4;++b){
            if(r.known[at+b]>1)throw std::logic_error("Opaque word byte mask invalid");
            backing|=std::uint32_t(r.bytes[at+b])<<(8*b);
            // Track all possible carries. The backing value of an unknown
            // byte is opaque storage, never a source zero or branch input.
            bool next_zero=false,next_one=false,unique=true,first=true;unsigned value=0;
            const unsigned begin=r.known[at+b]?r.bytes[at+b]:0,end=r.known[at+b]?begin:255;
            for(unsigned input=begin;input<=end;++input)for(unsigned carry=0;carry<2;++carry){
                if((carry==0&&!carry_zero)||(carry==1&&!carry_one))continue;
                const auto sum=input+((increment>>(8*b))&255)+carry;
                if(first){value=sum&255;first=false;}else if(value!=(sum&255))unique=false;
                if(sum>255)next_one=true;else next_zero=true;
            }
            mask[b]=unique?1:0;carry_zero=next_zero;carry_one=next_one;
        }
        backing+=increment;
        for(unsigned b=0;b<4;++b){r.bytes[at+b]=std::uint8_t(backing>>(8*b));r.known[at+b]=mask[b];}
        // Exact source store; byte validity is in the region mask, not this log.
        n.writes.push_back({pc,address,backing,4});
    }
    void prepend(std::uint32_t node,std::uint32_t sentinel){
        const auto old=read(sentinel);write(node+4,sentinel,0x47750);write(node,old,0x47754);
        if(old)write(old+4,node,0x47768);
        write(sentinel,node,0x47770);
    }
    void unlink(std::uint32_t node){
        const auto next=read(node),prev=read(node+4);
        if(next)write(next+4,prev,0x4778C);
        if(prev)write(prev,next,0x477A8);
    }
    void copy16(std::uint32_t dst,std::uint32_t src){
        for(unsigned j=0;j<4;++j){
            auto& from=locate(src+4*j,4);auto& to=locate(dst+4*j,4);
            std::uint32_t value=0;
            for(unsigned i=0;i<4;++i){
                const auto fi=src+4*j+i-from.coordinate,ti=dst+4*j+i-to.coordinate;
                to.bytes[ti]=from.bytes[fi];to.known[ti]=from.known[fi];value|=std::uint32_t(from.bytes[fi])<<(8*i);
            }
            // Partial-word knownness resides in the region mask, not this log value.
            n.writes.push_back({0x477C4,dst+4*j,value,4});
        }
    }
};
// Original480D0/481F8. Shared by release48348 and state2 cleanup48450.
bool enqueue_audio_manager_cached_command(const AudioResourceManagerProfile&,std::uint64_t,std::uint32_t,
    OwnedAudioResourceManager&,AudioManagerQueueReceipt&,std::string&);
void source_audio_keyoff(Memory& memory,const AudioEngineRegion& pool,std::uint32_t logical,std::uint32_t physical){
    if(!physical)return;
    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||physical<pool.coordinate||(physical-pool.coordinate)%84||std::uint64_t(physical-pool.coordinate)+84>pool.bytes.size()||memory.read(physical+8)!=logical)throw std::logic_error("Source keyoff requires current physical/logical backlink");
    const auto engine=memory.n.engine.coordinate,mask=memory.read(physical+0x14),keyon=memory.read(engine+0x24);
    if(keyon&mask)memory.write(engine+0x24,keyon&~mask,0x480F8);
    memory.write(engine+0x28,memory.read(engine+0x28)|mask,0x48108);
    if(memory.read(physical+0x34)!=0x1000){memory.write(physical+0x34,0x1000,0x48214);memory.write(physical+0x18,memory.read(physical+0x18)|0x10000u,0x4821C);}
}
void source_audio_frame_tick(Memory& engine,AudioFrameTickSnapshot& receipt){
    const auto base=engine.n.engine.coordinate;
        receipt.old_tick=engine.read(base+0xA8);receipt.raw_step=engine.read(base+0xAC);receipt.tick=receipt.old_tick+receipt.raw_step;
        engine.write(base+0xA8,receipt.tick,0x4A35C);receipt.writes.push_back(engine.n.writes.back());
        const auto fade=engine.read(base+0xBC);
        if(fade){const auto sum=engine.read(base+0xC0)+fade;const auto clamped=(sum&0x80000000u)?0u:std::min(sum,4096u);
            engine.write(base+0xC0,clamped,0x4A3A0);receipt.writes.push_back(engine.n.writes.back());
            if(clamped==engine.read(base+0xB8)){engine.write(base+0xBC,0,0x4A3B8);receipt.writes.push_back(engine.n.writes.back());}
        }
    receipt.manager_head=engine.read(base);receipt.next_source_address=receipt.manager_head?0x46fe8:0x4a454;
}
std::uint32_t source_audio_manager_delay(Memory& memory,std::uint32_t manager,std::uint32_t delay){
    const auto due=memory.read(manager+0x54)+delay;memory.write(manager+0x54,due,0x4a424);return due;
}
// Original48180, including the NULL delay-slot arithmetic and wrapped shift.
void source_audio_pitch(Memory& mem,const AudioEngineRegion& pool,std::uint32_t logical,std::uint32_t physical,std::uint32_t rate){
    const auto shifted=std::uint32_t(rate<<12);
    const auto pitch=std::uint32_t((std::uint64_t(shifted)*0xbe37c63bull)>>32)>>15;
    const auto half=std::uint16_t(pitch);const auto signedHalf=std::uint32_t(half&0x8000u?0xffff0000u|half:half);
    if(!physical)return;
    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||physical<pool.coordinate||(physical-pool.coordinate)%84||std::uint64_t(physical-pool.coordinate)+84>pool.bytes.size()||mem.read(physical+8)!=logical)
        throw std::logic_error("Source pitch requires current physical/logical owner");
    if(mem.read(physical+0x28,2)!=signedHalf){mem.write(physical+0x28,pitch,0x481b4,2);mem.write(physical+0x18,mem.read(physical+0x18)|0x10u,0x481bc);}
}
// Shared original488C4/48820 leaves for both manager kinds. Bank gain reads
// the retained descriptor; stream gain takes the original kind1 branch.
void execute_stream_parameter(Memory& mem,const AudioEngineRegion& pool,unsigned opcode,const AudioEngineRegion* descriptors=nullptr){
    auto& n=mem.n;const auto base=n.manager.coordinate,member=mem.read(base+0x48),engine=n.engine.coordinate;
    if(mem.read(base+0x4c)>1||member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||
       std::uint64_t(member-n.logical_records.coordinate)+76>n.logical_records.bytes.size()||mem.read(member+8)!=base)
        throw std::logic_error("Audio parameter requires own kind0/1 logical target");
    const auto asr=[](std::uint32_t v,unsigned bits){return (v>>bits)|((v&0x80000000u)?(~std::uint32_t(0)<<(32-bits)):0u);};
    const auto checkedPhysical=[&](std::uint32_t p){if(p&&(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||p<pool.coordinate||(p-pool.coordinate)%84||std::uint64_t(p-pool.coordinate)+84>pool.bytes.size()))throw std::logic_error("Stream parameter physical pointer outside current24 pool");return p;};
    if(opcode==6||opcode==7){
        const bool pause=opcode==6;const auto flags=mem.read(member+0x1c);
        if(bool(flags&2u)==pause)return;
        if(mem.read(member+0x3a,1)){
            if(mem.read(base+0x4c)==0){
                const auto descriptor=mem.read(member+0x44);
                if(!descriptors||descriptors->known.size()!=descriptors->bytes.size()||descriptor<descriptors->coordinate||std::uint64_t(descriptor-descriptors->coordinate)+10>descriptors->bytes.size())
                    throw std::logic_error("Source pause requires current bank descriptor flags");
                const auto at=descriptor-descriptors->coordinate+8;
                if(!descriptors->known[at]||!descriptors->known[at+1])throw std::logic_error("Source pause bank descriptor flags unknown");
                if((unsigned(descriptors->bytes[at])|(unsigned(descriptors->bytes[at+1])<<8))&8u)return;
            }
            const auto channels=mem.read(member+0x3e,1);
            if(channels>2)throw std::logic_error("Source pause channels exceed mono/stereo ownership");
            for(unsigned lane=0;lane<channels;++lane){
                const auto physical=checkedPhysical(mem.read(member+0x10+4*lane));
                const auto rate=pause?0u:mem.read(member+0x24);
                source_audio_pitch(mem,pool,member,physical,rate);
            }
        }
        mem.write(member+0x1c,pause?flags|2u:flags&~2u,pause?0x48dd8:0x48ea4);
    }else if(opcode==9||opcode==10){
        if(opcode==9)mem.write(member+0x3b,mem.read(base+0x40,1),0x488ec,1);
        else mem.write(member+0x30,mem.read(base+0x40),0x48a9c);
        const auto active=mem.read(member+0x3a,1);
        if(opcode==10)mem.write(member+0x34,mem.read(base+0x44),0x48ab0);
        if(active)for(std::uint32_t lane=0;lane<mem.read(member+0x3e,1);++lane){
            if(lane>=2)throw std::logic_error("Native stream tail channel domain exceeds mono/stereo source ownership");
            auto volume=std::uint32_t(mem.read(base+0x5c)*mem.read(member+0x3b,1))>>7;
            bool skipFade=false;
            if(mem.read(base+0x4c)==0){
                const auto descriptor=mem.read(member+0x44);
                if(!descriptors||descriptors->known.size()!=descriptors->bytes.size()||descriptor<descriptors->coordinate||std::uint64_t(descriptor-descriptors->coordinate)+10>descriptors->bytes.size())throw std::logic_error("Bank gain descriptor outside retained metadata");
                const auto at=descriptor-descriptors->coordinate;
                const auto half=[&](unsigned offset){std::uint32_t v=0;for(unsigned i=0;i<2;++i){if(!descriptors->known[at+offset+i])throw std::logic_error("Bank gain descriptor half unknown");v|=std::uint32_t(descriptors->bytes[at+offset+i])<<(8*i);}return v;};
                const auto raw=half(6),gain=(raw&0x8000u)?raw|0xffff0000u:raw;
                const auto scaled=std::uint32_t(volume*gain);skipFade=(half(8)&8)!=0;
                volume=asr(scaled,7);
                if((mem.read(engine+0x90)&4)&&!skipFade)volume=asr(scaled,8);
            }
            if(!skipFade)volume=asr(std::uint32_t(volume*mem.read(engine+0xc0)),12);
            const auto left=std::uint16_t(mem.read(member+0x30)*asr(std::uint32_t(volume*mem.read(member+0x28)),7));
            const auto right=std::uint16_t(mem.read(member+0x34)*asr(std::uint32_t(volume*mem.read(member+0x2c)),7));
            const auto magnitude=[](std::uint16_t v){return std::uint16_t(v<0x8000u?v:0x10000u-v);};
            bool modeKnown=true;for(unsigned b=0;b<4;++b)modeKnown=modeKnown&&n.engine.known.at(0xa4+b)==1;
            if(!modeKnown&&(left!=magnitude(left)||right!=magnitude(right)))throw std::logic_error("Stream gain source modeA4 unknown with divergent signed outputs");
            const bool absolute=modeKnown&&mem.read(engine+0xa4)!=2;std::uint16_t l=absolute?magnitude(left):left,r=absolute?magnitude(right):right;
            const auto p=checkedPhysical(mem.read(member+0x10+4*lane));
            if(opcode==10&&!mem.read(engine+0xbc)&&(mem.read(member+0x1c)&0x40u)){
                const auto slew=[](std::uint16_t desired,std::uint16_t previous){
                    const auto signed_half=[](std::uint16_t v){return v<0x8000u?std::int32_t(v):std::int32_t(v)-65536;};
                    const auto want=signed_half(desired),old=signed_half(previous);
                    if(want<old&&want+256<old)return std::uint16_t(old-256);
                    if(old<want&&old<want-256)return std::uint16_t(old+256);
                    return desired;
                };
                l=slew(l,p?std::uint16_t(mem.read(p+0x1c,2)):0);
                r=slew(r,p?std::uint16_t(mem.read(p+0x1e,2)):0);
            }
            if(mem.read(member+0x3e,1)>=2){if(lane)l=0;else r=0;}
            if(p){if(mem.read(p+0x1c,2)!=l){const auto dirty=mem.read(p+0x18);mem.write(p+0x1c,l,0x48148,2);mem.write(p+0x18,dirty|1u,0x48150);}if(mem.read(p+0x1e,2)!=r){const auto dirty=mem.read(p+0x18);mem.write(p+0x1e,r,0x4816c,2);mem.write(p+0x18,dirty|2u,0x48174);}}
        }
        if(opcode==10&&active)mem.write(member+0x1c,mem.read(member+0x1c)|0x40u,0x48d08);
    }else if(opcode==8){
        const auto frequency=mem.read(base+0x40),flags=mem.read(member+0x1c);mem.write(member+0x24,frequency,0x4884c);
        if(!(flags&2u)&&mem.read(member+0x3a,1))for(std::uint32_t lane=0;lane<mem.read(member+0x3e,1);++lane){
            if(lane>=2)throw std::logic_error("Native stream pitch channel domain exceeds mono/stereo");
            const auto rate=std::uint32_t(mem.read(member+0x24)*mem.read(member+0x20))>>12;const auto p=checkedPhysical(mem.read(member+0x10+4*lane));
            const auto shifted=std::uint32_t(rate<<12),pitch=std::uint32_t((std::uint64_t(shifted)*0xbe37c63bull)>>32)>>15;const auto half=std::uint16_t(pitch);const auto sign=(half&0x8000u)?std::uint32_t(half)|0xffff0000u:std::uint32_t(half);
            if(p&&mem.read(p+0x28,2)!=sign){const auto dirty=mem.read(p+0x18);mem.write(p+0x28,pitch,0x481b4,2);mem.write(p+0x18,dirty|0x10u,0x481bc);}
        }
    }else throw std::logic_error("Stream parameter opcode differs");
}
}
bool execute_audio_member_pause(const AudioManagerDispatchProfile& profile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,AudioEngineRegion& physical,const AudioEngineRegion* descriptors,std::string& error){
    if(!AudioResourceManagerAccess::ready(profile)||!manager.snapshot().known||!manager.snapshot().returned||!sequence||sequence<=manager.snapshot().last_sequence)
        return fail(error,"Source member pause requires current qualified manager/order");
    try{auto next=manager;auto pool=physical;Memory memory{AudioResourceManagerAccess::state(next),&pool};
        const auto opcode=memory.read(next.snapshot().manager.coordinate+0x3c,2);
        if(opcode!=6&&opcode!=7)return fail(error,"Source member pause requires actual cached6/7 command");
        execute_stream_parameter(memory,pool,opcode,descriptors);AudioResourceManagerAccess::state(next).last_sequence=sequence;
        manager=std::move(next);physical=std::move(pool);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool enqueue_audio_manager_pause(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& queueProfile,
    std::uint64_t sequence,bool paused,OwnedAudioResourceManager& manager,AudioEngineRegion& clockLogical,
    AudioEngineRegion& physical,AudioManagerPauseReceipt& receipt,std::string& error){
    const auto& current=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!AudioResourceManagerAccess::ready(queueProfile)||!current.known||!current.returned||
       !sequence||sequence<=current.last_sequence||sequence>UINT64_MAX-4096||current.logical_records.bytes.size()%76||current.logical_records.bytes.size()>128*76||current.scratch.coordinate!=0x79484||current.scratch.bytes.size()!=16||current.scratch.known.size()!=16)
        return fail(error,"Source manager pause entry requires current source owners/order/scratch");
    try{auto next=manager;auto clock=clockLogical;auto pool=physical;auto& n=AudioResourceManagerAccess::state(next);Memory mem{n,&pool,&clock};AudioManagerPauseReceipt out;
        const auto engine=n.engine.coordinate;if(mem.read(n.manager.coordinate+8)!=engine)throw std::logic_error("Source manager pause engine backlink differs");const auto logical=mem.read(engine+0x40);
        if(logical){
            if(logical!=clock.coordinate||clock.bytes.size()!=76||clock.known.size()!=76)throw std::logic_error("Source manager pause clock owner differs");
            const auto flags=mem.read(logical+0x1c);
            if(bool(flags&2u)!=paused){source_audio_pitch(mem,pool,logical,mem.read(logical+0x10),paused?0u:11025u);mem.write(logical+0x1c,paused?flags|2u:flags&~2u,paused?0x4af8c:0x4b064);out.clock_changed=true;}
        }
        mem.write(engine+0x90,paused?mem.read(engine+0x90)|2u:mem.read(engine+0x90)&~2u,paused?0x4afa4:0x4b07c);
        const auto scratch=n.scratch.coordinate;mem.write(scratch,paused?6u:7u,paused?0x4afac:0x4b084,2);
        auto member=mem.read(n.manager.coordinate+0x18);const auto capacity=n.logical_records.bytes.size()/76;std::vector<bool> visited(capacity);
        while(member){
            if(member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||(member-n.logical_records.coordinate)/76>=capacity)
                throw std::logic_error("Source manager pause busy member outside current owner");
            const auto index=(member-n.logical_records.coordinate)/76;if(visited[index]||mem.read(member+8)!=n.manager.coordinate)throw std::logic_error("Source manager pause busy list cycle/backlink differs");visited[index]=true;
            mem.write(scratch+12,member,paused?0x4afc8:0x4b0a0);NativeAudioCommandCapture packet;
            for(unsigned b=0;b<16;++b){packet.bytes[b]=n.scratch.bytes[b];packet.known[b]=n.scratch.known[b];}
            AudioManagerQueueReceipt queued;if(!enqueue_audio_manager_command(queueProfile,sequence++,packet,0,next,queued,error))return false;
            ++out.attempted;if(queued.queued)++out.queued;else ++out.dropped;
            member=mem.read(member);
        }
        n.last_sequence=std::max(n.last_sequence,sequence);out.last_sequence=n.last_sequence;out.known=true;
        manager=std::move(next);clockLogical=std::move(clock);physical=std::move(pool);receipt=out;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool enqueue_audio_group_pause(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& queueProfile,
    std::uint64_t sequence,bool paused,std::array<OwnedAudioResourceManager,3>& managers,AudioEngineRegion& clockLogical,
    AudioEngineRegion& physical,AudioEngineRegion& sharedScratch,AudioGroupPauseReceipt& receipt,std::string& error){
    try{auto next=managers;auto clock=clockLogical;auto pool=physical;auto scratch=sharedScratch;auto engine=next[0].snapshot().engine;AudioGroupPauseReceipt out;
        if(sequence>UINT64_MAX-4096)return fail(error,"Source group pause sequence exhausted");
        for(unsigned i=0;i<3;++i){const auto& m=next[i].snapshot();if(!m.published||m.generation!=next[0].snapshot().generation||m.tail_generation!=next[0].snapshot().tail_generation||m.published_coordinate!=0x78878+4*i||m.engine.coordinate!=engine.coordinate||m.engine.bytes!=engine.bytes||m.engine.known!=engine.known||sequence<=m.last_sequence)
            return fail(error,"Source group pause requires all THREE current published canonical owners");}
        for(unsigned i=0;i<3;++i){auto& m=AudioResourceManagerAccess::state(next[i]);m.engine=engine;m.scratch=scratch;
            if(!enqueue_audio_manager_pause(profile,queueProfile,sequence,paused,next[i],clock,pool,out.managers[i],error))return false;
            sequence=out.managers[i].last_sequence+1;engine=m.engine;scratch=m.scratch;out.attempted+=out.managers[i].attempted;out.queued+=out.managers[i].queued;out.dropped+=out.managers[i].dropped;
        }
        for(auto& m:next){AudioResourceManagerAccess::state(m).engine=engine;AudioResourceManagerAccess::state(m).scratch=scratch;}
        out.known=true;out.last_sequence=sequence-1;managers=std::move(next);clockLogical=std::move(clock);physical=std::move(pool);sharedScratch=std::move(scratch);receipt=out;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool enqueue_audio_options_entry(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& queueProfile,
    std::uint64_t sequence,const AudioOptionsEntryCall& call,std::array<OwnedAudioResourceManager,3>& managers,
    AudioEngineRegion& sharedScratch,AudioOptionsEntryReceipt& receipt,std::string& error){
    if(!AudioResourceManagerAccess::ready(profile)||!AudioResourceManagerAccess::ready(queueProfile)||receipt.known||!sequence||sequence>UINT64_MAX-4096||
       (call.source!=0x4c770&&call.source!=0x4c810)||(call.source==0x4c770&&(call.channel>2||!call.scale)))return fail(error,"Source options entry needs qualified bounded original call/order");
    try{auto next=managers;auto engine=next[0].snapshot().engine;auto scratch=sharedScratch;AudioOptionsEntryReceipt out;
        for(unsigned i=0;i<3;++i){const auto& m=next[i].snapshot();if(!m.known||!m.returned||!m.published||m.generation!=next[0].snapshot().generation||m.tail_generation!=next[0].snapshot().tail_generation||m.published_coordinate!=0x78878+4*i||m.engine.coordinate!=engine.coordinate||m.engine.bytes!=engine.bytes||m.engine.known!=engine.known||m.scratch.coordinate!=scratch.coordinate||m.scratch.bytes!=scratch.bytes||m.scratch.known!=scratch.known||sequence<=m.last_sequence)return fail(error,"Source options entry requires THREE coherent current published manager owners");}
        auto& n=AudioResourceManagerAccess::state(next[call.source==0x4c770?call.channel:0]);Memory mem{n};
        if(call.source==0x4c810){mem.write(engine.coordinate+0xa4,call.value,0x4c524);out.value=call.value;}
        else{if(n.scratch.coordinate!=0x79484||n.scratch.bytes.size()!=16||n.scratch.known.size()!=16||n.logical_records.bytes.size()%76||n.logical_records.bytes.size()>128*76)throw std::logic_error("Source options gain current scratch/member extents differ");
            if(mem.read(n.manager.coordinate+8)!=engine.coordinate)throw std::logic_error("Source options manager engine backlink differs");
            const auto scaled=(call.value<<7)/call.scale;out.value=std::min(scaled,128u);mem.write(n.manager.coordinate+0x5c,out.value,0x4c47c);mem.write(n.scratch.coordinate,9,0x4c480,2);
            auto member=mem.read(n.manager.coordinate+0x18);std::vector<bool> visited(n.logical_records.bytes.size()/76);
            while(member){if(member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||(member-n.logical_records.coordinate)/76>=visited.size())throw std::logic_error("Source options busy member outside current owner");const auto index=(member-n.logical_records.coordinate)/76;if(visited[index]||mem.read(member+8)!=n.manager.coordinate)throw std::logic_error("Source options busy list cycle/backlink differs");visited[index]=true;
                if(!(mem.read(member+0x1c)&0x100)){mem.write(n.scratch.coordinate+12,member,0x4c4b0);mem.write(n.scratch.coordinate+4,mem.read(member+0x3b,1),0x4c4bc);NativeAudioCommandCapture packet;for(unsigned j=0;j<16;++j){packet.bytes[j]=n.scratch.bytes[j];packet.known[j]=n.scratch.known[j];}AudioManagerQueueReceipt queued;if(!enqueue_audio_manager_command(queueProfile,sequence++,packet,0,next[call.channel],queued,error))return false;++out.attempted;if(queued.queued)++out.queued;else ++out.dropped;}
                member=mem.read(member);
            }
        }
        n.last_sequence=std::max(n.last_sequence,sequence);engine=n.engine;scratch=n.scratch;out.last_sequence=n.last_sequence;out.known=true;
        for(auto& m:next){auto& state=AudioResourceManagerAccess::state(m);state.engine=engine;state.scratch=scratch;state.last_sequence=out.last_sequence;}
        managers=std::move(next);sharedScratch=std::move(scratch);receipt=out;error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool prepare_audio_resource_manager(const std::filesystem::path& gam,AudioResourceManagerProfile& out,std::string& e){
    AudioResourceManagerProfile p;if(!prepare_front_end_heap(gam,p.heap_,e))return false;
    p.ready_=true;out=p;return true;
}
bool prepare_audio_stream_progress(const std::filesystem::path& gam,AudioStreamProgressProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);std::array<std::uint8_t,276> body{};
    if(!file||!file.seekg(0x49e5c-0xf800)||!file.read(reinterpret_cast<char*>(body.data()),body.size())){error="Original49E5C source bytes unavailable";return false;}
    std::uint64_t hash=14695981039346656037ull;for(auto b:body)hash=(hash^b)*1099511628211ull;
    if(hash!=0x1170f0798720cf87ull){error="Original49E5C source fingerprint differs";return false;}
    std::array<std::uint8_t,188> tick{};file.clear();file.seekg(0x49f70-0xf800);
    if(!file.read(reinterpret_cast<char*>(tick.data()),tick.size())){error="Original49F70 source bytes unavailable";return false;}
    hash=14695981039346656037ull;for(auto b:tick)hash=(hash^b)*1099511628211ull;
    if(hash!=0xfd4b158500324aa5ull){error="Original49F70 source fingerprint differs";return false;}
    AudioStreamProgressProfile next;next.ready_=true;out=next;error.clear();return true;
}
bool prepare_audio_stream_start(const std::filesystem::path& gam,AudioStreamStartProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);std::array<unsigned char,540> bytes{};
    if(!file||!file.seekg(0x4995c-0xf800)||!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))return fail(error,"Original4995C source unavailable");
    std::uint64_t hash=14695981039346656037ull;for(auto b:bytes){hash^=b;hash*=1099511628211ull;}
    if(hash!=4267432451052144426ull)return fail(error,"Original4995C source fingerprint differs");
    std::array<unsigned char,192> acquire{};
    if(!file.seekg(0x47f28-0xf800)||!file.read(reinterpret_cast<char*>(acquire.data()),acquire.size()))return fail(error,"Original47F28 source unavailable");
    hash=14695981039346656037ull;for(auto b:acquire){hash^=b;hash*=1099511628211ull;}
    if(hash!=5501465158829166296ull)return fail(error,"Original47F28 source fingerprint differs");
    struct Span{unsigned address,size;std::uint64_t hash;};const Span tailSpans[]={{296992,600,9842586208694903131ull},{295208,456,6889391248699474700ull},{302476,208,4875250960942623115ull},{295052,68,11234791514410004617ull},
        {0x49778,92,2853030809173587609ull},{0x48450,232,3842112670966957683ull},{0x479c4,180,8248898933023771212ull},{0x4724c,48,11335330317891954324ull},{0x47fe8,164,8742752024744390287ull}};
    for(const auto& span:tailSpans){std::vector<unsigned char> body(span.size);if(!file.seekg(span.address-0xf800)||!file.read(reinterpret_cast<char*>(body.data()),body.size()))return fail(error,"Original stream register source unavailable");hash=14695981039346656037ull;for(auto b:body){hash^=b;hash*=1099511628211ull;}if(hash!=span.hash)return fail(error,"Original stream register source differs");}
    AudioStreamStartProfile n;n.ready_=true;out=n;error.clear();return true;
}
bool begin_audio_stream_start(const AudioStreamStartProfile& profile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioEngineRegion& physical,
    const OwnedAudioBankLoadPrefix& bank,OwnedAudioStreamStart& out,std::string& error,
    const AudioManagerDispatchProfile* cleanup_source,const AudioResourceManagerProfile* cleanup_profile){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||out.snapshot().known||!m.known||!m.returned||!m.published||(m.published_coordinate!=0x7887c&&m.published_coordinate!=0x78880)||
       !s.known||!s.returned||m.tail_generation!=s.tail_generation||m.engine.coordinate!=s.engine.coordinate||m.engine.bytes!=s.engine.bytes||m.engine.known!=s.engine.known||
       !sequence||sequence<=m.last_sequence||sequence<=s.last_sequence){error="Stream start requires SAME current kind1 manager/services and fresh entry";return false;}
    try{
        auto n=m;auto ns=s;auto pool=physical;Memory mem{n,&ns.records,&pool};
        const std::array<const AudioEngineRegion*,8> owners{{&n.manager,&n.logical_records,&n.commands,&n.engine,&n.scratch,&n.auxiliary,&ns.records,&pool}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Stream start knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Stream start knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Stream start regions alias");}
        const auto base=n.manager.coordinate;
        if(mem.read(base+0x4c)!=1||mem.read(base+0x3c,2)!=2)throw std::logic_error("Stream start requires actual cached kind1 command2");
        AudioStreamStartSnapshot state;state.engine_before_parent=state.engine_before=m.engine;state.member=mem.read(base+0x48);
        if(state.member<n.logical_records.coordinate||(state.member-n.logical_records.coordinate)%76||std::uint64_t(state.member-n.logical_records.coordinate)+76>n.logical_records.bytes.size())throw std::logic_error("Stream start logical outside owner");
        const auto member=state.member;state.service=mem.read(member+0x18);const auto beforeState=mem.read(member+0x3a,1);state.header=mem.read(member+0x44);
        if(beforeState==2){state.returned=true;}
        else{
            const auto service=state.service;
            if(service<ns.records.coordinate||(service-ns.records.coordinate)%104||std::uint64_t(service-ns.records.coordinate)+104>ns.records.bytes.size())throw std::logic_error("Stream start service outside owner");
            if(mem.read(member+8)!=base)throw std::logic_error("Stream start member manager differs");
            if(!beforeState){
                for(std::uint32_t lane=0;lane<mem.read(member+0x3e,1);++lane){
                    // Original47F28 supports indexed logical lanes; layout overlap
                    // beyond the actual logical record is a native ownership refusal.
                    if(lane>=15)throw std::logic_error("Stream start lane slot exceeds logical ownership");
                    mem.copy_byte_to_self(member+0x3c,0x47f54);mem.write(member+0x3a,0,0x47f58,1);mem.write(member+0x10+4*lane,0,0x47f5c);
                    auto selected=mem.read(n.engine.coordinate+8);if(!selected)selected=mem.read(n.engine.coordinate+0x10);
                    if(!selected){
                        if(!cleanup_source||!cleanup_profile)throw std::logic_error("Original499D8 allocation failure requires qualified49778 cleanup profiles");
                        // Preserve actual47F28 stores, including a possible
                        // earlier stereo lane. Source48450 sees state3A=0;
                        // it must not invent an active voice or KEYOFF.
                        auto failedManager=manager;auto failedServices=services;
                        ns.engine=n.engine;
                        AudioResourceManagerAccess::state(failedManager)=std::move(n);
                        AudioResourceManagerAccess::services(failedServices)=std::move(ns);
                        AudioKind1StreamCompletionReceipt cleanup;
                        if(!complete_audio_kind1_stream_source(*cleanup_source,*cleanup_profile,sequence,member,pool,failedManager,failedServices,cleanup,error))return false;
                        state.known=state.returned=state.allocation_failed=true;
                        state.allocation_cleanup=std::move(cleanup);state.engine_after=failedManager.snapshot().engine;
                        state.last_sequence=sequence;state.manager_generation=m.generation;state.services_generation=s.generation;
                        // Unlike the already-state2 no-op return, this returned
                        // branch has real cleanup effects to publish atomically.
                        manager=std::move(failedManager);services=std::move(failedServices);physical=std::move(pool);
                        AudioResourceManagerAccess::start(out)=std::move(state);error.clear();return true;
                    }
                    if(pool.bytes.size()!=24*84||selected<pool.coordinate||(selected-pool.coordinate)%84||std::uint64_t(selected-pool.coordinate)+84>pool.bytes.size())throw std::logic_error("Stream start selected physical outside current24 pool");
                    mem.unlink(selected);mem.prepend(selected,n.engine.coordinate+0x18);
                    mem.write(selected+8,member,0x47fa4);mem.write(member+0x10+4*lane,selected,0x47fa8);mem.write(selected+0x10,0xffffffffu,0x47fb0);
                    mem.write(n.engine.coordinate+0x20,mem.read(n.engine.coordinate+0x20)|mem.read(selected+0x14),0x47fc4);++state.acquired_channels;
                }
            }
            mem.write(member+0x3a,1,0x49a00,1);
            auto stride=mem.read(service+0x50);const auto channels=mem.read(member+0x3e,1),buffer=mem.read(service+0x4c);
            for(auto at:{0x28u,0x2cu,0x24u,0x38u,0x3cu,0x40u,0x34u}){
                const auto pc=at==0x28?0x49a14:at==0x2c?0x49a18:at==0x24?0x49a1c:at==0x38?0x49a20:at==0x3c?0x49a24:at==0x40?0x49a28:0x49a2c;
                mem.write(service+at,0,pc);
            }
            mem.write(service+0x48,4,0x49a30);mem.write(service+0x60,0,0x49a34);mem.write(service+0x0c,channels,0x49a3c);mem.write(service+0x20,buffer,0x49a40);mem.write(service+0x30,buffer,0x49a44);
            const auto& chunk=bank.snapshot().chunk;const auto address=std::uint32_t(state.header+12);std::uint32_t headerLength=0;
            if(!bank.snapshot().known||chunk.bytes.size()!=chunk.known.size()||address<chunk.coordinate||std::uint64_t(address-chunk.coordinate)+4>chunk.bytes.size())throw std::logic_error("Stream start actual selected header outside owned bank");
            for(unsigned i=0;i<4;++i){if(chunk.known[address-chunk.coordinate+i]!=1)throw std::logic_error("Stream start header length unknown");headerLength|=std::uint32_t(chunk.bytes[address-chunk.coordinate+i])<<(8*i);}
            stride=std::min(stride,headerLength);mem.write(service+0x44,stride,0x49a68);mem.write(service+8,mem.read(service+8)&1u,0x49a70);mem.write(base+0x3c,5,0x49a7c,2);
            state.awaiting_read_scheduler=true;state.next_source_address=0x497d4;
        }
        state.engine_after=n.engine;state.known=true;state.last_sequence=sequence;state.manager_generation=m.generation;state.services_generation=s.generation;
        if(!state.returned){n.last_sequence=ns.last_sequence=sequence;ns.engine=n.engine;AudioResourceManagerAccess::state(manager)=std::move(n);AudioResourceManagerAccess::services(services)=std::move(ns);physical=std::move(pool);}
        AudioResourceManagerAccess::start(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool reconcile_disc_engine_after_stream_start(std::uint64_t sequence,
    const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,
    OwnedAudioDiscQueue& queue,OwnedAudioStreamStart& start,std::string& error,OwnedAudioStreamQueue* sample){
    const auto& state=start.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=queue.snapshot();
    const auto same=[](const AudioEngineRegion& a,const AudioEngineRegion& b){return a.coordinate==b.coordinate&&a.bytes==b.bytes&&a.known==b.known;};
    if(!state.known||state.engine_reconciled||(!state.awaiting_read_scheduler&&!state.returned)||!q.known||!sequence||sequence<=q.last_sequence||sequence<=state.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||m.last_sequence!=state.last_sequence||m.generation!=state.manager_generation||s.generation!=state.services_generation||q.tail_generation!=s.tail_generation||(state.disc_queue_generation&&q.generation!=state.disc_queue_generation)||!same(q.engine,state.engine_before)||!same(m.engine,state.engine_after)||!same(s.engine,m.engine)){error="Disc engine bridge requires exact SAME opaque source span/current before-after owners";return false;}
    if(sample&&(!state.returned||!sample->snapshot().known||sample->snapshot().tail_generation!=s.tail_generation||sequence<=sample->snapshot().last_sequence||!same(sample->snapshot().engine,state.engine_before_parent))){error="Whole stream-start sample alias requires exact parent entry preimage";return false;}
    try{auto nextSample=sample?*sample:OwnedAudioStreamQueue{};auto next=queue;auto after=state;if(sample){AudioResourceManagerAccess::sample_queue(nextSample).engine=state.engine_after;AudioResourceManagerAccess::sample_queue(nextSample).last_sequence=sequence;}AudioResourceManagerAccess::disc(next).engine=state.engine_after;AudioResourceManagerAccess::disc(next).last_sequence=sequence;after.engine_reconciled=true;after.bridge_sequence=sequence;after.disc_queue_generation=q.generation;queue=std::move(next);if(sample)*sample=std::move(nextSample);AudioResourceManagerAccess::start(start)=std::move(after);error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_stream_start(const AudioStreamStartProfile& profile,const AudioResourceManagerProfile& managerProfile,
    std::uint64_t sequence,const OwnedAudioStreamRead& child,OwnedAudioResourceManager& manager,
    OwnedAudioStreamingServices& services,AudioEngineRegion& physical,OwnedAudioStreamStart& start,std::string& error){
    const auto& before=start.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||!m.known||!m.returned||!m.published||!s.known||!s.returned||m.engine.coordinate!=s.engine.coordinate||m.engine.bytes!=s.engine.bytes||m.engine.known!=s.engine.known||!before.known||before.returned||!before.awaiting_read_scheduler||!before.engine_reconciled||!c.known||c.queue_generation!=before.disc_queue_generation||c.phase!=AudioStreamReadPhase::Complete||c.last_sequence<=before.last_sequence||c.member!=before.member||c.service!=before.service||c.manager!=m.manager.coordinate||c.manager_generation!=before.manager_generation||c.services_generation!=before.services_generation||m.generation!=before.manager_generation||s.generation!=before.services_generation||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence<=c.last_sequence){error="Stream start tail requires SAME genuine completed497D4 child and fresh owners";return false;}
    try{
        auto nm=manager;auto ns=services;auto pool=physical;auto state=before;auto& n=AudioResourceManagerAccess::state(nm);auto& ss=AudioResourceManagerAccess::services(ns);Memory mem{n,&ss.records,&pool};const auto base=n.manager.coordinate,member=state.member,service=state.service,engine=n.engine.coordinate;state.engine_before=n.engine;
        const std::array<const AudioEngineRegion*,8> owners{{&n.manager,&n.logical_records,&n.commands,&n.engine,&n.scratch,&n.auxiliary,&ss.records,&pool}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Stream tail knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Stream tail knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Stream tail owners alias");}
        if(mem.read(base+0x4c)!=1||mem.read(base+8)!=engine||mem.read(base+0x3c,2)!=5||mem.read(base+0x48)!=member||mem.read(member+8)!=base||mem.read(member+0x18)!=service||mem.read(member+0x3a,1)!=1)throw std::logic_error("Stream tail current source cached/member ownership differs");
        const auto checkedPhysical=[&](std::uint32_t p){if(p&&(pool.bytes.size()!=24*84||p<pool.coordinate||(p-pool.coordinate)%84||std::uint64_t(p-pool.coordinate)+84>pool.bytes.size()))throw std::logic_error("Stream tail physical pointer outside current24 pool");return p;};
        //49A80 ->488C4, source kind1 path (no kind0 descriptor attenuation).
        mem.write(base+0x40,mem.read(member+0x3b,1),0x49a90);execute_stream_parameter(mem,pool,9);
        //49A94 ->48820: the shared leaf retains the original delay-slot store.
        mem.write(base+0x40,mem.read(member+0x24),0x49aa4);execute_stream_parameter(mem,pool,8);
        for(std::uint32_t lane=0;lane<mem.read(member+0x3e,1);++lane){
            if(lane>=2)throw std::logic_error("Native stream launch channel domain exceeds mono/stereo");
            const auto stride=mem.read(service+0x50),p=checkedPhysical(mem.read(member+0x10+4*lane));const auto target=std::uint32_t(mem.read(service+0x58)+std::uint32_t(lane*stride));
            if(p&&mem.read(p+0x34)!=target){const auto dirty=mem.read(p+0x18);mem.write(p+0x34,target,0x48214);mem.write(p+0x18,dirty|0x10000u,0x4821c);}
            const auto startAddress=std::uint32_t(mem.read(service+0x58)+std::uint32_t(lane*mem.read(service+0x50)));
            if(p&&mem.read(p+0x30)!=startAddress){const auto dirty=mem.read(p+0x18);mem.write(p+0x30,startAddress,0x481e4);mem.write(p+0x18,dirty|0x80u,0x481ec);}
            if(p){if(mem.read(p+0x4e,2)!=0x1f1fu){const auto dirty=mem.read(p+0x18);mem.write(p+0x4e,0x1f1f,0x48248,2);mem.write(p+0x18,dirty|0x20000u,0x48250);}if(mem.read(p+0x50,2)!=0x1fc8u){const auto dirty=mem.read(p+0x18);mem.write(p+0x50,0x1fc8,0x48268,2);mem.write(p+0x18,dirty|0x40000u,0x48270);}}
            const auto option=mem.read(member+0x42,2);if(mem.read(engine+0x80)&&p){const auto mask=mem.read(p+0x14),old=mem.read(engine+0x2c);if(option){if(!(old&mask))mem.write(engine+0x2c,old|0x80000000u|mask,0x482c0);}else if(old&mask)mem.write(engine+0x2c,(old&~mask)|0x80000000u,0x482e4);}
        }
        mem.write(base+0x3c,4,0x49b40,2);const auto delay=mem.read(base+0x58);const auto scratch=n.scratch;NativeAudioCommandCapture packet;
        for(unsigned b=0;b<16;++b){packet.bytes[b]=n.manager.bytes.at(0x3c+b);packet.known[b]=n.manager.known.at(0x3c+b);}AudioManagerQueueReceipt queued;
        if(!enqueue_audio_manager_command(managerProfile,sequence,packet,delay,nm,queued,error))return false;
        n.scratch=scratch;
        n.last_sequence=ss.last_sequence=sequence;ss.engine=n.engine;state.engine_after=n.engine;state.engine_reconciled=false;state.bridge_sequence=0;state.last_sequence=sequence;state.returned=true;state.awaiting_read_scheduler=false;state.next_source_address=0;
        manager=std::move(nm);services=std::move(ns);physical=std::move(pool);AudioResourceManagerAccess::start(start)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool begin_audio_stream_activation(const AudioStreamStartProfile& profile,const AudioStreamRefillProfile& refillProfile,
    std::uint64_t sequence,const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,
    const OwnedAudioStreamQueue& queue,OwnedAudioStreamActivation& out,OwnedAudioStreamRefill& child,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||out.snapshot().known||child.snapshot().known||!m.known||!s.known||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence){error="Stream activation requires fresh actual cached4/child owners";return false;}
    try{auto n=m;auto records=s.records;Memory mem{n,&records};const auto base=n.manager.coordinate;
        if(mem.read(base+0x4c)!=1||mem.read(base+0x3c,2)!=4||mem.read(base+8)!=n.engine.coordinate)throw std::logic_error("Stream activation cached kind1 command4 differs");
        AudioStreamActivationSnapshot state;state.member=mem.read(base+0x48);state.service=mem.read(state.member+0x18);state.manager=base;state.manager_generation=m.generation;state.services_generation=s.generation;state.sample_queue_generation=queue.snapshot().generation;state.engine_before=m.engine;
        OwnedAudioStreamRefill next;if(!begin_audio_stream_refill(refillProfile,sequence,state.member,true,manager,services,queue,next,error))return false;
        state.known=true;state.last_sequence=sequence;AudioResourceManagerAccess::activation(out)=std::move(state);child=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_stream_activation(const AudioStreamStartProfile& profile,const AudioResourceManagerProfile& managerProfile,
    std::uint64_t sequence,const OwnedAudioStreamRefill& child,const OwnedAudioStreamQueue& sampleQueue,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioEngineRegion& physical,
    OwnedAudioStreamActivation& out,std::string& error){
    const auto& before=out.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=sampleQueue.snapshot();
    if(!profile.ready()||!m.known||!m.returned||!m.published||!s.known||!s.returned||m.engine.coordinate!=s.engine.coordinate||m.engine.bytes!=s.engine.bytes||m.engine.known!=s.engine.known||!before.known||before.returned||!c.known||c.phase!=AudioStreamRefillPhase::Complete||c.last_sequence<=before.last_sequence||c.member!=before.member||c.service!=before.service||c.manager!=before.manager||c.manager_generation!=before.manager_generation||c.services_generation!=before.services_generation||m.generation!=before.manager_generation||s.generation!=before.services_generation||c.queue_generation!=before.sample_queue_generation||q.generation!=before.sample_queue_generation||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence<=c.last_sequence||(q.known&&sequence<=q.last_sequence)){error="Stream activation needs SAME genuine returned49B78 child/current owners";return false;}
    try{
        auto nm=manager;auto ns=services;auto pool=physical;auto state=before;auto& n=AudioResourceManagerAccess::state(nm);auto& ss=AudioResourceManagerAccess::services(ns);Memory mem{n,&ss.records,&pool};const auto base=state.manager,member=state.member,service=state.service,engine=n.engine.coordinate;
        const std::array<const AudioEngineRegion*,8> owners{{&n.manager,&n.commands,&n.logical_records,&n.engine,&n.scratch,&n.auxiliary,&ss.records,&pool}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Activation knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Activation knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Activation owned regions alias");}
        if(n.manager.coordinate!=base||mem.read(base+0x3c,2)!=4||mem.read(base+0x48)!=member||mem.read(base+0x4c)!=1||mem.read(base+8)!=engine)throw std::logic_error("Activation current cached member differs");
        if(q.known&&(q.engine.coordinate!=engine||q.engine.bytes!=n.engine.bytes||q.engine.known!=n.engine.known))throw std::logic_error("Activation canonical sample engine not reconciled");
        state.engine_after_refill=n.engine;
        if(mem.read(member+0x3a,1)==1&&mem.read(service+0x34)>=mem.read(service+0x44)){
            for(std::uint32_t lane=0;lane<mem.read(member+0x3e,1);++lane){
                if(lane>=2)throw std::logic_error("Activation physical lane domain exceeds mono/stereo");
                if(mem.read(base+8)!=engine)throw std::logic_error("Activation engine owner changed");
                const auto p=mem.read(member+0x10+lane*4);
                if(p){if(pool.bytes.size()!=24*84||p<pool.coordinate||(p-pool.coordinate)%84||std::uint64_t(p-pool.coordinate)+84>pool.bytes.size())throw std::logic_error("Activation physical outside owned24 pool");
                    mem.write(p+0x10,1,0x48094);const auto mask=mem.read(p+0x14),off=mem.read(engine+0x28);if(off&mask)mem.write(engine+0x28,off&~mask,0x480b4);mem.write(engine+0x24,mem.read(engine+0x24)|mask,0x480c4);}
                ++state.keyon_calls;
            }
            mem.write(member+0x3a,2,0x49e28,1);state.activated=true;
        }
        const auto delay=mem.read(base+0x58);const auto scratch=n.scratch;NativeAudioCommandCapture packet;for(unsigned b=0;b<16;++b){packet.bytes[b]=n.manager.bytes.at(0x3c+b);packet.known[b]=n.manager.known.at(0x3c+b);}AudioManagerQueueReceipt queued;
        if(!enqueue_audio_manager_command(managerProfile,sequence,packet,delay,nm,queued,error))return false;
        n.scratch=scratch;n.last_sequence=ss.last_sequence=sequence;ss.engine=n.engine;state.engine_after=n.engine;state.last_sequence=sequence;state.returned=true;
        manager=std::move(nm);services=std::move(ns);physical=std::move(pool);AudioResourceManagerAccess::activation(out)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool reconcile_stream_activation_engines(std::uint64_t sequence,
    const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,
    OwnedAudioDiscQueue& disc,OwnedAudioStreamQueue& sample,OwnedAudioStreamActivation& activation,std::string& error){
    const auto& a=activation.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& d=disc.snapshot();const auto& q=sample.snapshot();const auto same=[](const AudioEngineRegion& x,const AudioEngineRegion& y){return x.coordinate==y.coordinate&&x.bytes==y.bytes&&x.known==y.known;};
    if(!a.known||!a.returned||a.engine_reconciled||!d.known||q.generation!=a.sample_queue_generation||!sequence||sequence<=a.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence<=d.last_sequence||(q.known&&sequence<=q.last_sequence)||m.last_sequence!=a.last_sequence||s.last_sequence!=a.last_sequence||m.generation!=a.manager_generation||s.generation!=a.services_generation||d.tail_generation!=s.tail_generation||(q.known&&q.tail_generation!=s.tail_generation)||!same(m.engine,a.engine_after)||!same(s.engine,a.engine_after)||!same(d.engine,a.engine_before)||(q.known&&!same(q.engine,a.engine_after_refill))){error="Activation engine aliases require exact genuine whole parent/child source span";return false;}
    try{auto nd=disc;auto nq=sample;auto state=a;AudioResourceManagerAccess::disc(nd).engine=a.engine_after;AudioResourceManagerAccess::disc(nd).last_sequence=sequence;if(q.known){AudioResourceManagerAccess::sample_queue(nq).engine=a.engine_after;AudioResourceManagerAccess::sample_queue(nq).last_sequence=sequence;}state.engine_reconciled=true;disc=std::move(nd);sample=std::move(nq);AudioResourceManagerAccess::activation(activation)=std::move(state);error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}
}
bool transfer_pending_stream_sample(const AudioSampleTransferProfile& transferProfile,const AudioTransferContinuationProfile& continuationProfile,
    std::uint64_t sequence,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamQueue& queue,
    OwnedAudioSampleBackend& backend,OwnedAudioSampleSource& source,OwnedAudioSampleTransfer& transfer,std::string& error,OwnedAudioDiscQueue* disc){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();
    if(!m.known||!s.known||!s.returned||!q.known||!q.pending_transfer||q.next_source_address!=0x5fda8||!b.known||!sequence||sequence>UINT64_MAX-2||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence||sequence<=source.snapshot().sequence||sequence<=transfer.snapshot().sequence||source.snapshot().generation==UINT64_MAX||transfer.snapshot().generation==UINT64_MAX||m.tail_generation!=q.tail_generation||s.tail_generation!=q.tail_generation||m.engine.coordinate!=q.engine.coordinate||m.engine.bytes!=q.engine.bytes||m.engine.known!=q.engine.known||s.engine.coordinate!=q.engine.coordinate||s.engine.bytes!=q.engine.bytes||s.engine.known!=q.engine.known){error="Stream transfer bridge requires SAME actual pending SDK/current canonical owners";return false;}
    if(disc&&(!disc->snapshot().known||disc->snapshot().tail_generation!=q.tail_generation||disc->snapshot().engine.coordinate!=m.engine.coordinate||disc->snapshot().engine.bytes!=m.engine.bytes||disc->snapshot().engine.known!=m.engine.known)){error="Stream SDK bridge current disc engine differs";return false;}
    try{auto nd=disc?*disc:OwnedAudioDiscQueue{};auto nm=manager;auto ns=services;auto nq=queue;auto nb=backend;auto nsource=source;auto nt=transfer;const auto& callBefore=nq.snapshot();
        if(callBefore.pending_node<callBefore.ring.coordinate||(callBefore.pending_node-callBefore.ring.coordinate)%28||std::uint64_t(callBefore.pending_node-callBefore.ring.coordinate)+28>callBefore.ring.bytes.size())throw std::logic_error("Stream SDK pending node outside current ring");
        std::uint32_t service=0;for(unsigned i=0;i<4;++i){const auto at=callBefore.pending_node-callBefore.ring.coordinate+0x18+i;if(callBefore.ring.known.at(at)!=1)throw std::logic_error("Stream SDK service owner unknown");service|=std::uint32_t(callBefore.ring.bytes.at(at))<<(8*i);}
        if(!capture_audio_stream_sample_source(transferProfile,nsource.snapshot().generation+1,sequence,ns,service,callBefore.pending_source_coordinate,callBefore.pending_length,nsource,error))return false;
        AudioSampleTransferCall call;call.current_queue_and_source_observed=call.exclusive_source_observed=true;call.generation=nt.snapshot().generation+1;call.queue_generation=callBefore.generation;call.queue_sequence=callBefore.pending_call_sequence;call.source_generation=nsource.snapshot().generation;call.backend_generation=nb.snapshot().generation;call.sequence=sequence+1;
        if(!transfer_audio_sample(transferProfile,call,nq,nsource,nb,nt,error))return false;
        AudioTransferContinuationCall returned;returned.current_transfer_and_queue_observed=returned.exclusive_queue_observed=true;returned.queue_generation=nq.snapshot().generation;returned.transfer_generation=nt.snapshot().generation;returned.backend_generation=nb.snapshot().generation;returned.sequence=sequence+2;
        if(!resume_audio_transfer_caller(continuationProfile,returned,nt,nb,nq,error))return false;
        auto& n=AudioResourceManagerAccess::state(nm);auto& ss=AudioResourceManagerAccess::services(ns);n.engine=ss.engine=nq.snapshot().engine;n.last_sequence=ss.last_sequence=sequence+2;
        if(disc){AudioResourceManagerAccess::disc(nd).engine=n.engine;AudioResourceManagerAccess::disc(nd).last_sequence=sequence+2;}
        manager=std::move(nm);services=std::move(ns);queue=std::move(nq);backend=std::move(nb);source=std::move(nsource);transfer=std::move(nt);if(disc)*disc=std::move(nd);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool deliver_stream_sample_completion(const AudioTransferCompletionProfile& profile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamQueue& queue,
    OwnedAudioSampleBackend& backend,OwnedAudioTransferServices& captures,AudioTransferCompletionResult& out,std::string& error,OwnedAudioDiscQueue* disc){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=queue.snapshot();const auto& b=backend.snapshot();
    if(!m.known||!s.known||!s.returned||!q.known||!b.known||!sequence||sequence==UINT64_MAX||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence<=q.last_sequence||sequence<=b.last_sequence||sequence<=captures.snapshot().last_sequence||captures.snapshot().generation==UINT64_MAX||s.records.bytes.size()!=s.records.known.size()||s.records.bytes.size()%104||m.tail_generation!=q.tail_generation||s.tail_generation!=q.tail_generation||m.engine.coordinate!=q.engine.coordinate||m.engine.bytes!=q.engine.bytes||m.engine.known!=q.engine.known||s.engine.coordinate!=q.engine.coordinate||s.engine.bytes!=q.engine.bytes||s.engine.known!=q.engine.known){error="Stream completion bridge requires actual current event/canonical service/engine owners";return false;}
    if(disc&&(!disc->snapshot().known||disc->snapshot().tail_generation!=q.tail_generation||disc->snapshot().engine.coordinate!=m.engine.coordinate||disc->snapshot().engine.bytes!=m.engine.bytes||disc->snapshot().engine.known!=m.engine.known)){error="Stream event bridge current disc engine differs";return false;}
    try{auto nd=disc?*disc:OwnedAudioDiscQueue{};auto nm=manager;auto ns=services;auto nq=queue;auto nb=backend;auto nc=captures;std::vector<AudioTransferServiceCapture> records;
        for(std::size_t at=0;at<s.records.bytes.size();at+=104){AudioTransferServiceCapture capture;capture.current_observed=true;capture.region.coordinate=s.records.coordinate+std::uint32_t(at);capture.region.bytes.assign(s.records.bytes.begin()+at,s.records.bytes.begin()+at+104);capture.region.known.assign(s.records.known.begin()+at,s.records.known.begin()+at+104);records.push_back(std::move(capture));}
        if(audio_room_transfer_owned(s)&&!s.room_record.bytes.empty()){
            AudioTransferServiceCapture room;room.current_observed=true;room.region=s.room_record;records.push_back(std::move(room));
        }
        if(!capture_audio_transfer_services(profile,nc.snapshot().generation+1,sequence,records,nc,error))return false;
        AudioTransferCompletionCall call;call.current_queue_and_backend_observed=call.current_global_engine_observed=call.exclusive_services_observed=true;call.queue_generation=nq.snapshot().generation;call.backend_generation=nb.snapshot().generation;call.services_generation=nc.snapshot().generation;call.sequence=sequence+1;AudioTransferCompletionResult result;
        if(!deliver_audio_transfer_completion(profile,call,nb,nq,nc,result,error))return false;
        auto& n=AudioResourceManagerAccess::state(nm);auto& ss=AudioResourceManagerAccess::services(ns);
        for(const auto& region:nc.snapshot().regions){if(audio_room_transfer_owned(ss)&&region.coordinate==ss.room_record.coordinate&&region.bytes.size()==104){ss.room_record=region;continue;}const auto at=region.coordinate-ss.records.coordinate;if(region.bytes.size()!=104||std::uint64_t(at)+104>ss.records.bytes.size())throw std::logic_error("Completion receipt service outside current owner");std::copy(region.bytes.begin(),region.bytes.end(),ss.records.bytes.begin()+at);std::copy(region.known.begin(),region.known.end(),ss.records.known.begin()+at);}
        n.engine=ss.engine=nq.snapshot().engine;n.last_sequence=ss.last_sequence=sequence+1;
        if(disc){AudioResourceManagerAccess::disc(nd).engine=n.engine;AudioResourceManagerAccess::disc(nd).last_sequence=sequence+1;}
        manager=std::move(nm);services=std::move(ns);queue=std::move(nq);backend=std::move(nb);captures=std::move(nc);if(disc)*disc=std::move(nd);out=result;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool prepare_audio_disc_read(const std::filesystem::path& gam,AudioDiscReadProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original disc read source unavailable");
    struct Span{unsigned address,size;std::uint64_t hash;};const Span spans[]={{301012,392,2154121851593664703ull},{292500,184,16671403760497261952ull},{291672,244,14467823675974071219ull},{291916,584,10637655165707899887ull},{289952,104,8124005417723597447ull},{379976,260,3964369162806304384ull},{290792,332,14989888099737684774ull}};
    for(const auto& span:spans){std::vector<unsigned char> bytes(span.size);if(!file.seekg(span.address-0xf800)||!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))return fail(error,"Original disc read source truncated");std::uint64_t hash=14695981039346656037ull;for(auto b:bytes){hash^=b;hash*=1099511628211ull;}if(hash!=span.hash)return fail(error,"Original disc read source changed");}
    AudioDiscReadProfile n;n.ready_=true;out=n;error.clear();return true;
}
bool bind_audio_disc_queue(const AudioDiscReadProfile& profile,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioEngineBootstrap& boot,const OwnedAudioServiceTail& tail,OwnedAudioDiscQueue& out,std::string& error){
    const auto& b=boot.snapshot();const auto& t=tail.snapshot();
    if(!profile.ready()||out.snapshot().known||!b.known||!t.known||!t.returned||!generation||!sequence||sequence<=b.last_sequence||sequence<=t.last_sequence||
       b.engine.coordinate!=t.engine.coordinate||b.ring.bytes.size()!=64*28||b.ring.known.size()!=b.ring.bytes.size()||t.engine.bytes.size()!=0x160||t.engine.known.size()!=0x160){error="Disc queue requires fresh genuine bootstrap ring/current engine owner";return false;}
    try{
        AudioResourceManagerSnapshot m;m.engine=t.engine;m.auxiliary=b.ring;Memory mem{m};
        if(mem.read(m.engine.coordinate+0x158)!=b.ring.coordinate||mem.read(m.engine.coordinate+0x15c)!=b.ring.coordinate)throw std::logic_error("Disc ring already advanced; cannot reseed historical bootstrap");
        for(unsigned n=0;n<64;++n){const auto at=b.ring.coordinate+28*n;if(mem.read(at)!=b.ring.coordinate+28*((n+1)%64)||mem.read(at+4)||mem.read(at+0x18))throw std::logic_error("Disc bootstrap ring is not genuine unused source ring");}
        if(std::uint64_t(m.engine.coordinate)<std::uint64_t(b.ring.coordinate)+b.ring.bytes.size()&&std::uint64_t(b.ring.coordinate)<std::uint64_t(m.engine.coordinate)+m.engine.bytes.size())throw std::logic_error("Disc ring aliases engine");
        AudioDiscQueueSnapshot q;q.known=true;q.generation=generation;q.bootstrap_generation=b.generation;q.tail_generation=t.generation;q.last_sequence=sequence;q.engine=m.engine;q.ring=b.ring;AudioResourceManagerAccess::disc(out)=std::move(q);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool enqueue_audio_disc_read(const AudioDiscReadProfile& profile,std::uint64_t sequence,const OwnedAudioStreamingServices& services,
    std::uint32_t service,std::uint32_t offset,std::uint32_t bufferOffset,std::uint32_t length,OwnedAudioDiscQueue& out,std::string& error){
    const auto& before=out.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||!before.known||before.pending_start||!s.known||!s.returned||s.tail_generation!=before.tail_generation||
       !sequence||sequence<=before.last_sequence||sequence<=s.last_sequence||!audio_streaming_service_owned(s,service)){error="Disc47694 requires current owned service/queue and no pending SDK start";return false;}
    try{
        auto q=before;AudioResourceManagerSnapshot m;m.engine=q.engine;m.auxiliary=q.ring;auto records=s.records,room=s.room_record;Memory mem{m,&records};mem.room=audio_room_transfer_owned(s)?&room:nullptr;
        for(const auto* region:{&m.engine,&m.auxiliary,&records}){if(region->known.size()!=region->bytes.size())throw std::logic_error("Disc queue knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Disc queue knowledge mask invalid");}
        const std::array<const AudioEngineRegion*,3> owners{{&m.engine,&m.auxiliary,&records}};
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j)if(!owners[i]->bytes.empty()&&!owners[j]->bytes.empty()&&std::uint64_t(owners[i]->coordinate)<std::uint64_t(owners[j]->coordinate)+owners[j]->bytes.size()&&std::uint64_t(owners[j]->coordinate)<std::uint64_t(owners[i]->coordinate)+owners[i]->bytes.size())throw std::logic_error("Disc queue owner regions alias");
        q.returned=false;q.pending_start=false;q.return_value=0;q.next_source_address=0;q.pending_node=0;q.call_sequence=sequence;q.service=service;q.offset=offset;q.buffer_offset=bufferOffset;q.length=length;
        if(mem.read(service)){
            const auto node=mem.read(m.engine.coordinate+0x15c);
            if(q.ring.bytes.size()!=64*28||node<q.ring.coordinate||(node-q.ring.coordinate)%28||std::uint64_t(node-q.ring.coordinate)+28>q.ring.bytes.size())throw std::logic_error("Disc47694 tail outside current64-node ring");
            if(!mem.read(node+4)){
                mem.write(node+0xc,offset>>11,0x476d0);mem.write(node+8,(length+2047u)&0xfffff800u,0x476e0);mem.write(node+0x18,service,0x476e8);mem.write(node+0x10,bufferOffset,0x476ec);mem.write(node+4,1,0x476f4);
                mem.write(node+0x14,mem.read(service+0x5c),0x47700);
                const auto next=mem.read(node);const auto head=mem.read(m.engine.coordinate+0x158);mem.write(m.engine.coordinate+0x15c,next,0x4771c);
                if(head==node){mem.write(node+4,2,0x47724);q.pending_start=true;q.pending_node=node;q.next_source_address=0x47358;}
            }
        }
        q.returned=!q.pending_start;q.last_sequence=sequence;q.engine=std::move(m.engine);q.ring=std::move(m.auxiliary);q.writes.insert(q.writes.end(),m.writes.begin(),m.writes.end());AudioResourceManagerAccess::disc(out)=std::move(q);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
namespace {
void validate_native_disc_regions(const AudioEngineRegion& engine,const AudioEngineRegion& ring,const AudioStreamingServicesSnapshot& services){
    std::vector<const AudioEngineRegion*> owners{&engine,&ring,&services.records};visit_audio_streaming_buffers(services,[&](const auto& buffer){owners.push_back(&buffer);});if(audio_room_transfer_owned(services)&&!services.room_record.bytes.empty())owners.push_back(&services.room_record);
    for(const auto* region:owners){if(region->known.size()!=region->bytes.size())throw std::logic_error("Native disc knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Native disc knowledge mask invalid");}
    for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Native disc owner regions alias");}
}
}
bool begin_native_audio_disc_read(const AudioDiscReadProfile& profile,std::uint64_t sequence,
    const OwnedAudioDiscFile& file,OwnedAudioStreamingServices& services,OwnedAudioDiscQueue& queue,
    OwnedNativeAudioDiscRead& out,std::string& error){
    const auto& q=queue.snapshot();const auto& s=services.snapshot();const auto& f=file.snapshot();
    if(!profile.ready()||out.snapshot().known||!q.known||!q.pending_start||q.next_source_address!=0x47358||!s.known||!s.returned||s.tail_generation!=q.tail_generation||!sequence||sequence<=q.last_sequence||sequence<=s.last_sequence){error="Native disc start requires genuine pending47358/current service owner";return false;}
    try{
        auto nq=queue;auto ns=services;auto& n=AudioResourceManagerAccess::disc(nq);auto& serviceState=AudioResourceManagerAccess::services(ns);AudioResourceManagerSnapshot m;m.engine=n.engine;m.auxiliary=n.ring;Memory mem{m,&serviceState.records};mem.room=audio_room_transfer_owned(serviceState)?&serviceState.room_record:nullptr;
        validate_native_disc_regions(n.engine,n.ring,serviceState);
        const auto node=q.pending_node;if(node<q.ring.coordinate||(node-q.ring.coordinate)%28||std::uint64_t(node-q.ring.coordinate)+28>q.ring.bytes.size())throw std::logic_error("Native disc start node outside ring");
        NativeAudioDiscReadSnapshot state;state.engine_before=q.engine;state.known=true;state.queue_generation=q.generation;state.call_sequence=q.call_sequence;state.last_sequence=sequence;state.node=node;state.service=mem.read(node+0x18);if(!audio_streaming_service_owned(serviceState,state.service))throw std::logic_error("Native disc service outside current owner");state.slot=mem.read(state.service);
        if(state.slot&&mem.read(state.slot+0x20)==mem.read(node+0x14)){
            state.identity=mem.read(node+0x14);
            if(!f.known||!f.native_owner||!f.image_generation||!f.image||f.slot!=state.slot||f.identity!=state.identity)throw std::logic_error("Native disc start actual retained file identity unavailable");
            const auto sector=mem.read(node+0xc),length=mem.read(node+8),buffer=mem.read(state.slot+0x1c),extent=mem.read(state.slot+0x18),offset=mem.read(node+0x10);
            if(!length||(length&2047u)||std::uint64_t(sector)*2048+length>f.image->size()||extent<2048||offset>=extent||(offset&2047u)||extent%2048||length>extent)throw std::logic_error("Native disc start file sector/ring-buffer extent unqualified");
            unsigned matches=0;visit_audio_streaming_buffers(serviceState,[&](const auto& owned){if(owned.coordinate==buffer&&owned.bytes.size()==extent&&owned.known.size()==extent)++matches;});
            if(matches!=1)throw std::logic_error("Native disc start buffer is not uniquely owned by current services");
            // Exact5CC48 positive bounded LBA conversion. Native file offsets are
            // decoded2048-byte sectors; physical SDK control/interrupts are replaced.
            const auto absolute=sector+150u;if(absolute<sector||absolute>0x7fffffffu)throw std::logic_error("Native disc sector outside qualified positive5CC48 domain");
            const auto frames=absolute%75u,seconds=(absolute/75u)%60u,minutes=absolute/4500u;
            const auto bcd=[](std::uint32_t value){return ((value/10u)<<4)+(value%10u);};
            mem.write(m.engine.coordinate+0xd2,bcd(frames),0x5ccf4,1);mem.write(m.engine.coordinate+0xd1,bcd(seconds),0x5cd1c,1);mem.write(m.engine.coordinate+0xd0,bcd(minutes),0x5cd48,1);
            // Normal native-file path corresponds to60338 returning0. These are
            // source stores, not a fabricated SDK acknowledgement or CDDA mode.
            mem.write(m.engine.coordinate+0xd4,0x40,0x473f0);mem.write(m.engine.coordinate+0xd8,mem.read(state.service+4),0x47400);
            n.active_start_sequence=state.active_start_sequence=sequence;state.active=true;state.native_file_policy=true;state.image=f.image;state.native_owner=f.native_owner;state.image_generation=f.image_generation;n.return_value=0;
        }else{state.source_rejected=true;n.return_value=0xffffffffu;}
        state.engine_after=m.engine;n.pending_start=false;n.returned=true;n.next_source_address=0;n.last_sequence=sequence;n.engine=std::move(m.engine);n.writes.insert(n.writes.end(),m.writes.begin(),m.writes.end());serviceState.engine=n.engine;serviceState.last_sequence=sequence;
        queue=std::move(nq);services=std::move(ns);AudioResourceManagerAccess::native_read(out)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool consume_native_audio_disc_sector(const AudioDiscReadProfile& profile,std::uint64_t sequence,
    const OwnedAudioDiscFile& file,OwnedAudioStreamingServices& services,OwnedAudioDiscQueue& queue,
    OwnedNativeAudioDiscRead& read,std::string& error){
    const auto& q=queue.snapshot();const auto& s=services.snapshot();const auto& f=file.snapshot();const auto& before=read.snapshot();
    if(!profile.ready()||!before.known||!before.active||!before.native_file_policy||!q.known||q.pending_start||q.generation!=before.queue_generation||q.active_start_sequence!=before.active_start_sequence||!s.known||!s.returned||s.tail_generation!=q.tail_generation||!sequence||sequence<=q.last_sequence||sequence<=s.last_sequence||sequence<=before.last_sequence||!f.known||!f.image||f.image!=before.image||f.native_owner!=before.native_owner||f.image_generation!=before.image_generation||f.slot!=before.slot||f.identity!=before.identity){error="Native sector requires SAME active file/request/owner and fresh event";return false;}
    try{
        auto nq=queue;auto ns=services;auto state=before;state.engine_before=q.engine;state.manager_bridge_sequence=0;auto& n=AudioResourceManagerAccess::disc(nq);auto& ss=AudioResourceManagerAccess::services(ns);AudioResourceManagerSnapshot m;m.engine=n.engine;m.auxiliary=n.ring;Memory mem{m,&ss.records};mem.room=audio_room_transfer_owned(ss)?&ss.room_record:nullptr;
        validate_native_disc_regions(n.engine,n.ring,ss);
        const auto node=mem.read(m.engine.coordinate+0x158);if(node!=state.node)throw std::logic_error("Native sector current queue head differs");
        const auto service=mem.read(node+0x18),sector=mem.read(node+0xc);if(!audio_streaming_service_owned(ss,service))throw std::logic_error("Native sector service outside current owner");const auto slot=mem.read(service);
        bool valid=false;if(slot&&(mem.read(slot+4)&1u)&&mem.read(service+0x5c)==mem.read(node+0x14))valid=true;
        if(valid){
            if(slot!=state.slot||mem.read(node+0x14)!=state.identity)throw std::logic_error("Native sector source file binding changed");
            const auto base=mem.read(slot+0x1c),offset=mem.read(node+0x10),extent=mem.read(slot+0x18);const auto destination=std::uint32_t(base+offset);
            if(offset>=extent||extent-offset<2048||std::uint64_t(base)+extent>0x200000||std::uint64_t(sector)*2048+2048>f.image->size())throw std::logic_error("Native sector actual WAD/buffer bounds unavailable");
            AudioEngineRegion* buffer=nullptr;visit_audio_streaming_buffers(ss,[&](auto& owned){if(owned.coordinate==base&&owned.bytes.size()==extent){if(buffer)throw std::logic_error("Native sector buffer ownership ambiguous");buffer=&owned;}});
            if(!buffer||buffer->known.size()!=buffer->bytes.size())throw std::logic_error("Native sector source buffer missing");
            // This is actual retained WAD data, not zero fill or an SDK success flag.
            const auto begin=f.image->begin()+std::size_t(sector)*2048;
            std::copy_n(begin,2048,buffer->bytes.begin()+offset);std::fill_n(buffer->known.begin()+offset,2048,1);mem.secondary=buffer;
            mem.write(node+0xc,sector+1u,0x47524);const auto advanced=offset+2048u;mem.write(node+0x10,advanced,0x4752c);if(advanced>=extent)mem.write(node+0x10,0,0x47544);
            mem.write(node+8,mem.read(node+8)-2048u,0x47554);mem.write(service+0x24,mem.read(service+0x24)+2048u,0x47564);
            const auto flags=mem.read(service+8);mem.add_opaque_word(service+0x60,2048u,0x47578);
            if(flags&1u){
                const auto channels=mem.read(service+0xc);if(channels>64)throw std::logic_error("Native sector marker channel domain exceeds owned source buffer");
                auto first=destination,last=std::uint32_t(destination+2048u);
                for(std::uint32_t lane=0;lane<channels;++lane){
                    if(!offset)mem.write(first+1,6,0x475a4,1);
                    if(!mem.read(node+0x10)){
                        if(mem.read(service+0x60)<mem.read(service+0x18)||(mem.read(service+8)&2u)==0)mem.write(last-15u,3,0x475e4,1);
                    }
                    last-=1024u;first+=1024u;
                }
            }
            ++state.sectors_copied;
        }else mem.write(node+8,0,0x47608);
        if(!mem.read(node+8)){
            mem.write(node+4,0,0x47620);
            // Exact46CA0 scan; stale/missing service identities clear node4.
            auto candidate=mem.read(node);unsigned visits=0;
            for(;;){if(++visits>64||candidate<n.ring.coordinate||(candidate-n.ring.coordinate)%28||std::uint64_t(candidate-n.ring.coordinate)+28>n.ring.bytes.size())throw std::logic_error("Native source46CA0 ring traversal invalid");
                if(!mem.read(candidate+4))break;
                const auto other=mem.read(candidate+0x18);if(other&&mem.read(other)&&mem.read(other+0x5c)==mem.read(candidate+0x14))break;
                mem.write(candidate+4,0,0x46ce4);candidate=mem.read(candidate);
            }
            mem.write(m.engine.coordinate+0x158,candidate,0x47634);mem.write(m.engine.coordinate+0xd4,0,0x4764c);
            if(candidate!=mem.read(m.engine.coordinate+0x15c)){mem.write(m.engine.coordinate+0xc8,6,0x47658);state.next_source_address=0x46fe8;}
            state.active=false;n.active_start_sequence=0;
        }
        mem.write(m.engine.coordinate+0xcc,0,0x47670);
        state.engine_after=m.engine;state.last_sequence=sequence;n.last_sequence=sequence;n.engine=std::move(m.engine);n.ring=std::move(m.auxiliary);n.writes.insert(n.writes.end(),m.writes.begin(),m.writes.end());ss.engine=n.engine;ss.last_sequence=sequence;
        services=std::move(ns);queue=std::move(nq);AudioResourceManagerAccess::native_read(read)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool reconcile_manager_after_native_disc_read(std::uint64_t sequence,const OwnedAudioDiscQueue& queue,
    OwnedNativeAudioDiscRead& read,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,std::string& error,OwnedAudioStreamQueue* sample){
    const auto& state=read.snapshot();const auto& q=queue.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto same=[](const AudioEngineRegion& a,const AudioEngineRegion& b){return a.coordinate==b.coordinate&&a.bytes==b.bytes&&a.known==b.known;};
    if(!state.known||!state.native_file_policy||state.manager_bridge_sequence||!q.known||q.generation!=state.queue_generation||q.last_sequence!=state.last_sequence||s.last_sequence!=state.last_sequence||m.last_sequence>state.last_sequence||!m.known||!m.returned||!s.known||!s.returned||m.tail_generation!=q.tail_generation||s.tail_generation!=q.tail_generation||!sequence||sequence<=q.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||!same(q.engine,state.engine_after)||!same(s.engine,state.engine_after)||!same(m.engine,state.engine_before)){error="Disc manager bridge requires exact actual current file-event before/after receipt";return false;}
    if(sample&&(!sample->snapshot().known||sample->snapshot().tail_generation!=s.tail_generation||sequence<=sample->snapshot().last_sequence||!same(sample->snapshot().engine,state.engine_before))){error="Disc event sample alias requires exact source preimage";return false;}
    try{auto nextSample=sample?*sample:OwnedAudioStreamQueue{};auto nm=manager;auto ns=services;auto after=state;if(sample){AudioResourceManagerAccess::sample_queue(nextSample).engine=state.engine_after;AudioResourceManagerAccess::sample_queue(nextSample).last_sequence=sequence;}AudioResourceManagerAccess::state(nm).engine=state.engine_after;AudioResourceManagerAccess::state(nm).last_sequence=sequence;AudioResourceManagerAccess::services(ns).last_sequence=sequence;after.manager_bridge_sequence=sequence;manager=std::move(nm);services=std::move(ns);if(sample)*sample=std::move(nextSample);AudioResourceManagerAccess::native_read(read)=std::move(after);error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}
}
bool tick_native_audio_disc_queue(const AudioDiscReadProfile& profile,std::uint64_t sequence,
    const std::vector<OwnedAudioDiscFile>& files,OwnedAudioStreamingServices& services,OwnedAudioDiscQueue& queue,
    OwnedNativeAudioDiscRead& active,OwnedAudioDiscTick& out,std::string& error){
    const auto& q=queue.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||out.snapshot().known||!q.known||q.pending_start||!s.known||!s.returned||s.tail_generation!=q.tail_generation||!sequence||sequence>UINT64_MAX-132||sequence<=q.last_sequence||sequence<=s.last_sequence||sequence<=active.snapshot().last_sequence||s.engine.coordinate!=q.engine.coordinate||s.engine.bytes!=q.engine.bytes||s.engine.known!=q.engine.known){error="Native disc tick requires actual current canonical queue/services and fresh phase";return false;}
    try{
        auto nq=queue;auto ns=services;auto nextActive=active;auto& n=AudioResourceManagerAccess::disc(nq);auto& ss=AudioResourceManagerAccess::services(ns);AudioResourceManagerSnapshot m;m.engine=n.engine;m.auxiliary=n.ring;Memory mem{m,&ss.records};mem.room=audio_room_transfer_owned(ss)?&ss.room_record:nullptr;validate_native_disc_regions(m.engine,m.auxiliary,ss);
        AudioDiscTickSnapshot state;state.known=true;state.native_file_policy=true;state.queue_generation=q.generation;state.tail_generation=q.tail_generation;state.engine_before=q.engine;const auto engine=m.engine.coordinate;auto order=sequence;
        const auto nodeInRing=[&](std::uint32_t node){if(n.ring.bytes.size()!=64*28||node<n.ring.coordinate||(node-n.ring.coordinate)%28||std::uint64_t(node-n.ring.coordinate)+28>n.ring.bytes.size())throw std::logic_error("Disc tick selected node outside actual64 ring");};
        const auto scan=[&](std::uint32_t old){auto node=mem.read(old);for(unsigned visits=0;visits<64;++visits){nodeInRing(node);if(!mem.read(node+4))return node;const auto service=mem.read(node+0x18);if(service){if(!audio_streaming_service_owned(ss,service))throw std::logic_error("Disc tick scan service outside owner");if(mem.read(service)&&mem.read(service+0x5c)==mem.read(node+0x14))return node;}mem.write(node+4,0,0x46ce4);node=mem.read(node);}throw std::logic_error("Disc tick46CA0 scan did not terminate");};
        const auto invoke=[&](std::uint32_t node){
            nodeInRing(node);if(++state.attempts>64)throw std::logic_error("Disc tick retry traversal exceeds actual ring");
            // These are actual source call inputs. Stale identity needs NO file
            // view; a valid source identity must have exactly one retained image.
            const auto service=mem.read(node+0x18);if(!audio_streaming_service_owned(ss,service))throw std::logic_error("Disc tick47358 service outside owner");
            const auto slot=mem.read(service);const OwnedAudioDiscFile* selected=nullptr;OwnedAudioDiscFile absent;
            if(slot&&mem.read(slot+0x20)==mem.read(node+0x14)){for(const auto& file:files){const auto& f=file.snapshot();if(f.known&&f.slot==slot&&f.identity==mem.read(node+0x14)){if(selected)throw std::logic_error("Disc tick retained file identity ambiguous");selected=&file;}}if(!selected)throw std::logic_error("Disc tick actual retained file binding missing");}
            n.engine=m.engine;n.ring=m.auxiliary;n.writes.insert(n.writes.end(),m.writes.begin(),m.writes.end());m.writes.clear();n.pending_start=true;n.pending_node=node;n.next_source_address=0x47358;n.last_sequence=order;ss.engine=n.engine;ss.last_sequence=order;
            OwnedNativeAudioDiscRead returned;if(!begin_native_audio_disc_read(profile,order+1,selected?*selected:absent,ns,nq,returned,error))throw std::runtime_error(error);
            const auto value=nq.snapshot().return_value;nextActive=std::move(returned);m.engine=nq.snapshot().engine;m.auxiliary=nq.snapshot().ring;order+=2;return value;
        };
        state.control=mem.read(engine+0xc8);
        if(state.control){
            auto node=mem.read(engine+0x158);nodeInRing(node);
            if(state.control==1)++state.status_polls; // Native retained-file status0: no physical seek wait.
            mem.write(engine+0xc8,0,0x47060);
            auto value=invoke(node);
            if(value){
                ++state.rejected_heads;mem.write(node+4,0,0x47070);node=scan(node);mem.write(engine+0x158,node,0x47088);
                if(node!=mem.read(engine+0x15c))for(;;){
                    mem.write(node+4,2,0x47090);value=invoke(node);if(!value)break;
                    ++state.rejected_heads;mem.write(node+4,0,0x470a8);node=scan(node);mem.write(engine+0x158,node,0x470c0);if(node==mem.read(engine+0x15c))break;
                }
            }
        }
        if(mem.read(engine+0x90)&2u){if(mem.read(engine+0x158)==mem.read(engine+0x15c)){++state.status_polls;state.pause_requested=true;}}
        n.engine=std::move(m.engine);n.ring=std::move(m.auxiliary);n.writes.insert(n.writes.end(),m.writes.begin(),m.writes.end());
        //47358 calls above are owned by46FE8. Never relabel them as the latest
        //47694 caller's returned value, pending frame, arguments or sequence.
        n.returned=q.returned;n.return_value=q.return_value;n.pending_start=q.pending_start;n.pending_node=q.pending_node;n.next_source_address=q.next_source_address;n.call_sequence=q.call_sequence;n.service=q.service;n.offset=q.offset;n.buffer_offset=q.buffer_offset;n.length=q.length;
        if(state.attempts&&!nextActive.snapshot().active)n.active_start_sequence=0;
        n.last_sequence=order;ss.engine=n.engine;ss.last_sequence=order;state.engine_after=n.engine;state.last_sequence=order;state.returned=true;
        queue=std::move(nq);services=std::move(ns);active=std::move(nextActive);AudioResourceManagerAccess::disc_tick(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool reconcile_manager_after_native_disc_tick(std::uint64_t sequence,const OwnedAudioDiscQueue& queue,
    OwnedAudioDiscTick& tick,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,std::string& error,OwnedAudioStreamQueue* sample){
    const auto& state=tick.snapshot();const auto& q=queue.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto same=[](const AudioEngineRegion& x,const AudioEngineRegion& y){return x.coordinate==y.coordinate&&x.bytes==y.bytes&&x.known==y.known;};
    if(!state.known||!state.returned||state.manager_bridge_sequence||!state.native_file_policy||!q.known||q.generation!=state.queue_generation||q.last_sequence!=state.last_sequence||s.last_sequence!=state.last_sequence||m.last_sequence>state.last_sequence||!m.known||!m.returned||!s.known||!s.returned||m.tail_generation!=state.tail_generation||s.tail_generation!=state.tail_generation||q.tail_generation!=state.tail_generation||!sequence||sequence<=q.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||!same(q.engine,state.engine_after)||!same(s.engine,state.engine_after)||!same(m.engine,state.engine_before)||(sample&&(!sample->snapshot().known||sample->snapshot().tail_generation!=state.tail_generation||sequence<=sample->snapshot().last_sequence||!same(sample->snapshot().engine,state.engine_before)))){error="Disc tick bridge requires exact genuine source before/after owner receipt";return false;}
    try{auto nm=manager;auto ns=services;auto nq=sample?*sample:OwnedAudioStreamQueue{};auto after=state;AudioResourceManagerAccess::state(nm).engine=state.engine_after;AudioResourceManagerAccess::state(nm).last_sequence=sequence;AudioResourceManagerAccess::services(ns).last_sequence=sequence;if(sample){AudioResourceManagerAccess::sample_queue(nq).engine=state.engine_after;AudioResourceManagerAccess::sample_queue(nq).last_sequence=sequence;}after.manager_bridge_sequence=sequence;manager=std::move(nm);services=std::move(ns);if(sample)*sample=std::move(nq);AudioResourceManagerAccess::disc_tick(tick)=std::move(after);error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}
}
bool begin_audio_stream_read(const AudioDiscReadProfile& profile,std::uint64_t sequence,
    const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,const OwnedAudioDiscQueue& queue,
    OwnedAudioStreamRead& out,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||out.snapshot().known||!m.known||!m.returned||!m.published||(m.published_coordinate!=0x7887c&&m.published_coordinate!=0x78880)||!s.known||!s.returned||m.tail_generation!=s.tail_generation||m.engine.coordinate!=s.engine.coordinate||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence){error="Read scheduler requires current kind1 manager/services and fresh entry";return false;}
    try{auto n=m;auto records=s.records;Memory mem{n,&records};const auto base=m.manager.coordinate;
        if(mem.read(base+0x4c)!=1||mem.read(base+0x3c,2)!=5)throw std::logic_error("Read scheduler requires actual cached kind1 command5");
        AudioStreamReadSnapshot state;state.member=mem.read(base+0x48);state.engine_before=m.engine;state.engine_after=m.engine;
        if(state.member<m.logical_records.coordinate||(state.member-m.logical_records.coordinate)%76||std::uint64_t(state.member-m.logical_records.coordinate)+76>m.logical_records.bytes.size())throw std::logic_error("Read scheduler member outside current manager");
        state.service=mem.read(state.member+0x18);if(state.service<records.coordinate||(state.service-records.coordinate)%104||std::uint64_t(state.service-records.coordinate)+104>records.bytes.size())throw std::logic_error("Read scheduler service outside owner");
        state.known=true;state.last_sequence=sequence;state.manager_generation=m.generation;state.services_generation=s.generation;state.queue_generation=queue.snapshot().generation;state.manager=base;AudioResourceManagerAccess::read(out)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool step_audio_stream_read(const AudioDiscReadProfile& profile,const AudioResourceManagerProfile& managerProfile,std::uint64_t sequence,
    const OwnedAudioBankLoadPrefix& bank,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,
    OwnedAudioDiscQueue& queue,OwnedAudioStreamRead& read,AudioStreamReadReceipt& out,std::string& error){
    const auto& before=read.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=queue.snapshot();
    if(!profile.ready()||!before.known||before.phase==AudioStreamReadPhase::Complete||!sequence||sequence<=before.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||(q.known&&sequence<=q.last_sequence)||m.generation!=before.manager_generation||s.generation!=before.services_generation||q.generation!=before.queue_generation||m.manager.coordinate!=before.manager){error="Read scheduler continuation owner/generation/order differs";return false;}
    try{
        auto nm=manager;auto ns=services;auto nq=queue;auto state=before;auto& n=AudioResourceManagerAccess::state(nm);auto& serviceState=AudioResourceManagerAccess::services(ns);Memory mem{n,&serviceState.records};AudioStreamReadReceipt receipt;receipt.known=true;const auto service=state.service;
        const std::array<const AudioEngineRegion*,8> owners{{&n.manager,&n.logical_records,&n.commands,&n.engine,&n.scratch,&n.auxiliary,&serviceState.records,&nq.snapshot().ring}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Read scheduler knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Read scheduler knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Read scheduler owned regions alias");}

        if(state.phase==AudioStreamReadPhase::Entry){
            if(mem.read(service+8)&2u){state.phase=AudioStreamReadPhase::Complete;}
            else{
                const auto scratch=n.scratch;AudioManagerQueueReceipt queued;const auto delay=mem.read(n.manager.coordinate+0x58);
                NativeAudioCommandCapture packet;for(unsigned b=0;b<16;++b){packet.bytes[b]=n.manager.bytes.at(0x3c+b);packet.known[b]=n.manager.known.at(0x3c+b);}
                if(!enqueue_audio_manager_command(managerProfile,sequence,packet,delay,nm,queued,error))return false;
                // Capture adapter temporarily uses shared scratch; source497D4 passes cached manager packet directly.
                n.scratch=scratch;
                const auto freeAligned=mem.read(service+0x20)&0xfffff800u;
                if(freeAligned<mem.read(service+0x44)||(state.remaining=mem.read(service+0x50))==0)state.phase=AudioStreamReadPhase::Complete;
                else state.phase=AudioStreamReadPhase::Chunk;
            }
        }
        if(state.phase==AudioStreamReadPhase::AwaitDisc){
            if(q.pending_start){receipt.pending_start=true;receipt.source_pc=0x47358;out=receipt;error.clear();return true;}
            if(!q.returned||q.call_sequence!=state.disc_call_sequence)throw std::logic_error("Read scheduler disc caller has not returned");
            n.engine=q.engine;receipt.raw_return=q.return_value;receipt.call_returned=true;
        }
        if(state.phase==AudioStreamReadPhase::Chunk){
            state.amount=std::min(state.remaining,(mem.read(service+0x10)-mem.read(service+0x14)+2047u)&0xfffff800u);
            mem.write(service+0x20,mem.read(service+0x20)-state.amount,0x49880);
            if(std::uint32_t(mem.read(service+0x14)+state.amount)>=mem.read(service+0x10)&&mem.read(state.member+0x40,2))mem.write(service+8,mem.read(service+8)|2u,0x498b8);
            const auto offset=mem.read(service+0x14),bufferOffset=mem.read(service+0x28);
            if(!nq.snapshot().known||nq.snapshot().engine.coordinate!=n.engine.coordinate||nq.snapshot().engine.bytes!=n.engine.bytes||nq.snapshot().engine.known!=n.engine.known)throw std::logic_error("Read scheduler canonical disc engine differs");
            // The private service changes are the actual pre-call source writes.
            if(!enqueue_audio_disc_read(profile,sequence,ns,service,offset,bufferOffset,state.amount,nq,error))return false;
            state.disc_call_sequence=sequence;++state.calls;receipt.call_submitted=true;n.engine=nq.snapshot().engine;
            if(nq.snapshot().pending_start){state.phase=AudioStreamReadPhase::AwaitDisc;receipt.pending_start=true;receipt.source_pc=0x47358;}
            else{receipt.call_returned=true;receipt.raw_return=nq.snapshot().return_value;}
        }
        if(receipt.call_returned){
            const auto buffer=mem.read(service+0x4c);if(!buffer)throw std::logic_error("Original498E4 DIVU by zero");
            const auto nextOffset=std::uint32_t(mem.read(service+0x28)+state.amount)%buffer;state.remaining-=state.amount;
            const auto fileOffset=std::uint32_t(mem.read(service+0x14)+state.amount),end=mem.read(service+0x10);mem.write(service+0x14,fileOffset,0x498fc);mem.write(service+0x28,nextOffset,0x49908);
            if(fileOffset>=end){
                if(mem.read(state.member+0x40,2))state.phase=AudioStreamReadPhase::Complete;
                else{
                    const auto header=mem.read(state.member+0x44);const auto& chunk=bank.snapshot().chunk;
                    const auto readHeader=[&](unsigned offset){const auto at=std::uint32_t(header+offset);if(!bank.snapshot().known||chunk.known.size()!=chunk.bytes.size()||at<chunk.coordinate||std::uint64_t(at-chunk.coordinate)+4>chunk.bytes.size())throw std::logic_error("Read scheduler loop header outside current bank");std::uint32_t value=0;for(unsigned i=0;i<4;++i){if(chunk.known[at-chunk.coordinate+i]!=1)throw std::logic_error("Read scheduler loop header unknown");value|=std::uint32_t(chunk.bytes[at-chunk.coordinate+i])<<(8*i);}return value;};
                    const auto loop=readHeader(8);const auto start=readHeader(0);mem.write(service+0x14,start+std::uint32_t(loop<<11),0x49934);state.phase=state.remaining?AudioStreamReadPhase::Chunk:AudioStreamReadPhase::Complete;
                }
            }else state.phase=state.remaining?AudioStreamReadPhase::Chunk:AudioStreamReadPhase::Complete;
        }
        state.last_sequence=sequence;n.last_sequence=serviceState.last_sequence=sequence;serviceState.engine=n.engine;state.engine_after=n.engine;receipt.complete=state.phase==AudioStreamReadPhase::Complete;
        manager=std::move(nm);services=std::move(ns);queue=std::move(nq);AudioResourceManagerAccess::read(read)=std::move(state);out=receipt;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool reconcile_stream_read_engines(std::uint64_t sequence,const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,
    OwnedAudioDiscQueue& disc,OwnedAudioStreamQueue& sample,OwnedAudioStreamRead& read,std::string& error){
    const auto& c=read.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& d=disc.snapshot();const auto& q=sample.snapshot();
    const auto same=[](const AudioEngineRegion& a,const AudioEngineRegion& b){return a.coordinate==b.coordinate&&a.bytes==b.bytes&&a.known==b.known;};
    if(!c.known||c.phase!=AudioStreamReadPhase::Complete||c.bridge_sequence||!m.known||!s.known||!d.known||!q.known||c.manager_generation!=m.generation||c.services_generation!=s.generation||
       c.queue_generation!=d.generation||c.manager!=m.manager.coordinate||m.last_sequence!=c.last_sequence||s.last_sequence!=c.last_sequence||
       !sequence||sequence<=c.last_sequence||sequence<=d.last_sequence||sequence<=q.last_sequence||
       !same(m.engine,c.engine_after)||!same(s.engine,c.engine_after)||!same(d.engine,c.engine_after)||
       (!same(q.engine,c.engine_before)&&!same(q.engine,c.engine_after))){
        error="Read engine bridge needs SAME genuine completed497D4 span and actual aliases: phase="+std::to_string(unsigned(c.phase))+
            " bridged="+std::to_string(c.bridge_sequence)+" manager_seq="+std::to_string(m.last_sequence)+" services_seq="+std::to_string(s.last_sequence)+" read_seq="+std::to_string(c.last_sequence)+
            " manager_after="+std::to_string(same(m.engine,c.engine_after))+" services_after="+std::to_string(same(s.engine,c.engine_after))+
            " disc_after="+std::to_string(same(d.engine,c.engine_after))+" sample_before="+std::to_string(same(q.engine,c.engine_before))+" sample_after="+std::to_string(same(q.engine,c.engine_after));
        return false;
    }
    try{auto nq=q;auto nd=d;auto nc=c;nq.engine=c.engine_after;nq.last_sequence=sequence;nd.last_sequence=sequence;nc.bridge_sequence=sequence;
        AudioResourceManagerAccess::sample_queue(sample)=std::move(nq);AudioResourceManagerAccess::disc(disc)=std::move(nd);AudioResourceManagerAccess::read(read)=std::move(nc);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool advance_audio_stream_progress(const AudioStreamProgressProfile& profile,std::uint64_t sequence,
    std::uint32_t member,std::uint32_t delta,const AudioEngineRegion& hardware,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioStreamProgressReceipt& out,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||!m.known||!m.returned||!m.published||(m.published_coordinate!=0x7887c&&m.published_coordinate!=0x78880)||
       !sequence||sequence<=m.last_sequence||member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||
       std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||hardware.bytes.size()!=24*84||hardware.known.size()!=hardware.bytes.size()){
        error="Stream progress requires actual current kind1 manager/member and cached physical pool";return false;
    }
    try{
        auto next=m;auto ns=s;auto cached=hardware;
        // Original native owners are disjoint. Never resolve a fabricated alias by region search order.
        std::array<const AudioEngineRegion*,8> owners{{&next.manager,&next.commands,&next.logical_records,&next.engine,&next.scratch,&next.auxiliary,&ns.records,&cached}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Stream progress knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Stream progress knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];
            if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Stream progress owner regions alias");}
        Memory mem{next,&ns.records,&cached};
        if(mem.read(m.manager.coordinate+0x4c)!=1||mem.read(member+8)!=m.manager.coordinate)throw std::logic_error("Stream progress member/kind owner differs");
        AudioStreamProgressReceipt receipt;receipt.sequence=sequence;receipt.member=member;
        receipt.hardware=mem.read(member+0x10);
        if(receipt.hardware<cached.coordinate||(receipt.hardware-cached.coordinate)%84||std::uint64_t(receipt.hardware-cached.coordinate)+84>cached.bytes.size())throw std::logic_error("Stream progress hardware link unavailable");
        const auto status=mem.read(receipt.hardware+0x10);receipt.service=mem.read(member+0x18); // Source delay slot reads18 even on fast return.
        if(status&0x80000000u||status<2){receipt.hardware_fast=true;receipt.raw_return=status;}
        else{
            if(!s.known||!s.returned||m.tail_generation!=s.tail_generation||m.engine.coordinate!=s.engine.coordinate||sequence<=s.last_sequence||
               receipt.service<ns.records.coordinate||(receipt.service-ns.records.coordinate)%104||std::uint64_t(receipt.service-ns.records.coordinate)+104>ns.records.bytes.size())throw std::logic_error("Stream progress current service unavailable");
            const auto service=receipt.service,warm=mem.read(service+0x48);
            if(warm&&!(warm&0x80000000u)){
                mem.write(service+0x48,warm-delta,0x49E8C);receipt.warmup=true;receipt.raw_return=0xffffffffu;
            }else{
                const auto channels=mem.read(member+0x3e,1);if(!channels)throw std::logic_error("Original49E5C channel DIVU by zero");
                const auto buffer=mem.read(service+0x4c),perChannel=buffer/channels;
                const auto product=std::uint32_t(delta*(mem.read(member+0x24)<<9));
                const auto frames=std::uint32_t((std::uint64_t(product)*0xbe37c63bull)>>32)>>13;
                const auto remainder=mem.read(service+0x40)+frames;
                if(!perChannel)throw std::logic_error("Original49E5C buffer DIVU by zero");
                mem.write(service+0x40,remainder%perChannel,0x49F00);
                const auto bytes=std::uint32_t(frames*channels),used=mem.read(service+0x34)-bytes;
                mem.write(service+0x34,used,0x49F1C);
                const auto free=mem.read(service+0x30)+bytes;mem.write(service+0x30,free,0x49F40);
                if(used&0x80000000u)mem.write(service+0x34,0,0x49F44);
                if(free>buffer)mem.write(service+0x30,buffer,0x49F60);
                receipt.frames=frames;receipt.bytes=bytes;receipt.advanced=true;receipt.raw_return=mem.read(receipt.hardware+0x10);
            }
            ns.last_sequence=sequence;
        }
        receipt.known=true;next.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::services(services)=std::move(ns);out=receipt;error.clear();return true;
    }catch(const std::bad_alloc&){error="Stream progress staging allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}
bool execute_first_audio_resource_manager(const AudioResourceManagerProfile& p,std::uint64_t generation,
    std::uint64_t sequence,const AudioEngineRegion& scratch,OwnedAudioServiceTail& tail,
    OwnedFrontEndHeap& heap,OwnedAudioStreamingServices& services,OwnedAudioResourceManager& out,std::string& e){
    e.clear();const auto& s=services.snapshot();const auto& t=tail.snapshot();const auto& h=heap.snapshot();
    if(!AudioResourceManagerAccess::ready(p)||!s.known||!s.headers_factory_executed||s.next_source_address!=0x4C5C0||
        s.tail_generation!=t.generation||s.heap_generation!=h.generation||!h.known||h.execution_stopped||
        !t.known||!t.returned||s.engine.coordinate!=t.engine.coordinate||s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
        t.engine.bytes.size()!=0x160||t.engine.known.size()!=0x160||!backing(t.engine.coordinate,0x160)||
        scratch.coordinate!=0x79484||scratch.bytes.size()!=16||scratch.known.size()!=16||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=s.last_sequence||sequence<=t.last_sequence||
        sequence<=h.last_sequence||sequence<=out.snapshot().last_sequence||sequence>std::numeric_limits<std::uint64_t>::max()-5)
        return fail(e,"Audio manager private post-header phase/current owners/order unavailable");
    try {
        auto nh=heap;auto nt=t;auto ns=s;AudioResourceManagerSnapshot n;
        n.engine=t.engine;n.scratch=scratch;n.generation=generation;n.tail_generation=t.generation;n.heap_generation=h.generation;
        n.last_sequence=sequence;Memory mem{n};
        // Modern owned-storage admission: constructor allocations must not
        // alias the existing engine or shared scratch capture.
        const std::uint64_t begin=h.frontier,end=begin+100+112*128+76*128;
        if((begin<std::uint64_t(t.engine.coordinate)+0x160&&t.engine.coordinate<end)||
           (begin<0x79494&&0x79484<end))return fail(e,"Audio manager source storage aliases current owned regions");
        // Only the first actual manager is admitted: its prior engine list is empty.
        // Refuse a mismatched capture, rather than dereference a foreign manager.
        if(mem.read(n.engine.coordinate)!=0)return fail(e,"Audio first manager prior engine list differs");
        const auto delay=mem.read(n.engine.coordinate+0xAC),a8=mem.read(n.engine.coordinate+0xA8);
        FrontEndHeapCall call;call.observed=true;call.generation=h.generation;call.sequence=sequence;
        FrontEndHeapResult got;
        auto alloc=[&](std::uint32_t pc,std::uint32_t arg){
            call.source_address=pc;call.argument=arg;
            if(!execute_front_end_heap(AudioResourceManagerAccess::heap(p),call,nh,got,e))return false;
            n.last_sequence=call.sequence++;return true;
        };
        if(!alloc(0x10804,0))return false;
        n.saved_heap_frontier=got.value;
        if(!alloc(0x107D4,100))return false;
        if(!got.value)n.source_allocation_failed=true;
        else {
            if(!backing(got.value,100))return fail(e,"Audio manager RAM bounds: modern atomic refusal");
            n.manager=region(got.value,100);const auto m=n.manager.coordinate,q=m+0x20;
            if(!alloc(0x107D4,112*128))return false;
            if(!got.value)n.source_allocation_failed=true;
            else {
                if(!backing(got.value,112*128))return fail(e,"Audio command pool RAM bounds: modern atomic refusal");
                n.commands=region(got.value,112*128);
                for(const auto& w:std::array<std::array<std::uint32_t,2>,6>{{{{4,0x47804}},{{0,0x47808}},{{12,0x4780C}},{{8,0x47810}},{{20,0x47814}},{{16,0x47818}}}})
                    mem.write(q+w[0],0,w[1]);
                mem.write(q+24,512,0x47820);
                for(unsigned i=0;i<512;++i)mem.prepend(n.commands.coordinate+28*i,q);
                if(!alloc(0x107D4,76*128))return false;
                if(!got.value)n.source_allocation_failed=true;
                else {
                    if(!backing(got.value,76*128))return fail(e,"Audio logical pool RAM bounds: modern atomic refusal");
                    n.logical_records=region(got.value,76*128);
                    mem.write(m+0x14,0,0x4ADB8);mem.write(m+0x10,0,0x4ADBC);
                    mem.write(m+0x1C,0,0x4ADC0);mem.write(m+0x18,0,0x4ADC4);
                    for(unsigned i=0;i<128;++i){
                        const auto r=n.logical_records.coordinate+76*i;
                        mem.write(r+0x3A,0,0x4ADF0,1);mem.write(r+0x3E,1,0x4ADF4,1);
                        mem.write(r+0x1C,0,0x4ADF8);mem.write(r+0x18,0,0x4ADFC);
                        mem.write(r+0x10,0,0x4AE00);mem.write(r+0x14,0,0x4AE04);
                        mem.write(r+0x28,128,0x4AE08);mem.write(r+0x2C,128,0x4AE0C);
                        mem.write(r+0x20,4096,0x4AE14);mem.prepend(r,m+0x10);
                    }
                    mem.write(m+8,n.engine.coordinate,0x4AE34);mem.write(m+0x58,delay,0x4AE40);
                    mem.write(m+0x4C,0,0x4AE4C);mem.write(m,0,0x4AE58);mem.write(m+0x5C,128,0x4AE5C);
                    mem.write(m+0x50,128,0x4AE60);mem.write(m+4,0,0x4AE6C);mem.write(m+0x54,a8,0x4AE74);
                    mem.write(m+0xC,0x496F8,0x4AEBC);
                    const auto oldhead=mem.read(n.engine.coordinate);
                    mem.write(m,oldhead,0x47A80);mem.write(n.engine.coordinate,m,0x47A88);
                    mem.write(0x79484,0,0x4AED0,2);mem.write(0x79490,0,0x4AED4);
                    const auto node=mem.read(q);mem.unlink(node);mem.copy16(node+12,0x79484);
                    mem.write(node+8,delay,0x47948);mem.write(q+16,1,0x47998);mem.write(q+20,1,0x4799C);
                    mem.prepend(node,q+8);
                    const auto pending=mem.read(q+8);mem.unlink(pending);mem.copy16(m+0x3C,pending+12);
                    mem.prepend(pending,q);mem.write(q+16,0,0x478B8);
                    n.return_value=m;
                }
            }
            if(n.source_allocation_failed){if(!alloc(0x1082C,n.saved_heap_frontier))return false;}
        }
        n.known=true;n.returned=true;n.published=true;n.published_coordinate=0x78878;n.published_value=n.return_value;
        n.writes.push_back({0x4C5DC,0x78878,n.return_value,4});n.next_source_address=0x4C5E0;
        nt.engine=n.engine;nt.last_sequence=n.last_sequence;ns.engine=n.engine;ns.last_sequence=n.last_sequence;
        ns.next_source_address=n.next_source_address;
        heap=std::move(nh);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio manager native storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool finish_second_audio_resource_manager(const AudioResourceManagerProfile& p,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedFrontEndHeap& heap,
    OwnedAudioKind1IRQ& irq,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1Voice& voice,OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& services,OwnedAudioResourceManager& out,std::string& e){
    e.clear();const auto& f=first.snapshot();const auto& i=irq.snapshot();const auto& k=prefix.snapshot();const auto& v=voice.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& h=heap.snapshot();
    if(!AudioResourceManagerAccess::ready(p)||&first==&out||!f.known||!f.returned||!f.published||f.published_coordinate!=0x78878||f.next_source_address!=0x4C5E0||
        !i.known||!i.returned||i.execution_stopped||i.return_value!=1||i.next_source_address!=0x4AEA0||
        !k.known||!k.producer_completed||k.source_failed||k.next_source_address!=0x4AEA0||k.first_manager_generation!=f.generation||
        i.prefix_generation!=k.generation||i.voice_generation!=v.generation||!v.known||v.next_source_address!=0x4AEA0||v.prefix_generation!=k.generation||
        !t.known||!s.known||s.next_source_address!=0x4AEA0||!h.known||h.execution_stopped||h.generation!=k.heap_generation||k.tail_generation!=t.generation||
        t.engine.coordinate!=i.engine.coordinate||t.engine.bytes!=i.engine.bytes||t.engine.known!=i.engine.known||
        t.engine.bytes!=k.storage.engine.bytes||t.engine.known!=k.storage.engine.known||t.engine.bytes!=v.engine.bytes||t.engine.known!=v.engine.known||
        t.engine.bytes!=s.engine.bytes||t.engine.known!=s.engine.known||t.backend.registers!=i.controls.registers||t.backend.register_known!=i.controls.register_known||
        f.scratch.coordinate!=0x79484||f.scratch.bytes.size()!=16||f.scratch.known.size()!=16||k.storage.manager.bytes.size()!=100||k.storage.commands.bytes.size()!=128*28||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=f.last_sequence||sequence<=i.last_sequence||sequence<=k.last_sequence||
        sequence<=v.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=h.last_sequence||sequence<=out.snapshot().last_sequence)
        return fail(e,"Second audio manager actual private kind1 return/current owners/order unavailable");
    try {
        auto ni=i;auto nk=k;auto nv=v;auto nt=t;auto ns=s;auto n=k.storage;
        // The private normal spine has no intervening scratch writer. Reject
        // exotic captured aliases rather than borrowing a stale preimage.
        for(const auto& w:i.writes)
            if(!w.control&&std::uint64_t(w.coordinate)<0x79494&&std::uint64_t(w.coordinate)+w.width>0x79484)
                return fail(e,"Second manager scratch affected by an unsupported captured IRQ alias");
        for(const auto* r:std::array<const AudioEngineRegion*,12>{{&n.manager,&n.commands,&n.logical_records,&n.engine,&k.auxiliary,&v.physical_records,&v.logical_record,&t.ring,&s.records,&f.manager,&f.commands,&f.logical_records}})
            if(std::uint64_t(r->coordinate)<0x79494&&std::uint64_t(r->coordinate)+r->bytes.size()>0x79484)
                return fail(e,"Second manager scratch aliases current native owned storage");
        for(const auto& r:s.buffers)
            if(std::uint64_t(r.coordinate)<0x79494&&std::uint64_t(r.coordinate)+r.bytes.size()>0x79484)
                return fail(e,"Second manager scratch aliases current native streaming buffer");
        if(!k.producer_source_coordinate||
            (std::uint64_t(k.producer_source_coordinate)<0x79494&&std::uint64_t(k.producer_source_coordinate)+64>0x79484))
            return fail(e,"Second manager scratch affected by unqualified prior producer buffer");
        n.generation=generation;n.engine=t.engine;n.scratch=f.scratch;n.last_sequence=sequence;Memory mem{n};const auto m=n.manager.coordinate,q=m+0x20;
        if(mem.read(n.engine.coordinate)!=f.return_value||mem.read(m+0x4C)!=1||mem.read(m+0x50)!=32||
            mem.read(q+24)!=128||mem.read(q+8)||mem.read(q+16)||mem.read(q+20)||mem.read(m+4)!=k.auxiliary.coordinate||
            mem.read(m+8)!=n.engine.coordinate)return fail(e,"Second manager genuine firstkind1 constructor state differs");
        mem.write(m+0xC,0x4A2B4,0x4AEBC);
        const auto oldhead=mem.read(n.engine.coordinate);mem.write(m,oldhead,0x47A80);mem.write(n.engine.coordinate,m,0x47A88);
        mem.write(0x79484,0,0x4AED0,2);mem.write(0x79490,0,0x4AED4);
        const auto node=mem.read(q);mem.unlink(node);mem.copy16(node+12,0x79484);
        mem.write(node+8,mem.read(m+0x58),0x47948);mem.write(q+16,1,0x47998);mem.write(q+20,1,0x4799C);mem.prepend(node,q+8);
        const auto pending=mem.read(q+8);mem.unlink(pending);mem.copy16(m+0x3C,pending+12);mem.prepend(pending,q);mem.write(q+16,0,0x478B8);
        n.known=true;n.returned=true;n.return_value=m;n.published=true;n.published_coordinate=0x7887C;n.published_value=m;n.next_source_address=0x4C5FC;
        n.writes.push_back({0x4C5F8,0x7887C,m,4});
        nk.storage=n;nk.last_sequence=sequence;nk.next_source_address=0x4C5FC;
        ni.engine=n.engine;ni.last_sequence=sequence;ni.next_source_address=0x4C5FC;
        nv.engine=n.engine;nv.last_sequence=sequence;nv.next_source_address=0x4C5FC;
        nt.engine=n.engine;nt.last_sequence=sequence;ns.engine=n.engine;ns.last_sequence=sequence;ns.next_source_address=0x4C5FC;
        AudioResourceManagerAccess::irq(irq)=std::move(ni);AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::tail(tail)=std::move(nt);AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Second audio manager native continuation storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool execute_third_audio_resource_manager(const AudioResourceManagerProfile& p,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedAudioResourceManager& second,
    OwnedFrontEndHeap& heap,OwnedAudioKind1IRQ& irq,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1Voice& voice,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,OwnedAudioResourceManager& out,std::string& e){
    e.clear();const auto& f=first.snapshot();const auto& o=second.snapshot();const auto& h=heap.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();const auto& k=prefix.snapshot();const auto& i=irq.snapshot();const auto& v=voice.snapshot();
    if(!AudioResourceManagerAccess::ready(p)||&first==&out||&second==&out||!f.known||!o.known||!o.returned||!o.published||o.published_coordinate!=0x7887C||o.next_source_address!=0x4C5FC||
        !t.known||!s.known||!h.known||h.execution_stopped||h.generation!=o.heap_generation||k.next_source_address!=0x4C5FC||i.next_source_address!=0x4C5FC||v.next_source_address!=0x4C5FC||s.next_source_address!=0x4C5FC||
        k.first_manager_generation!=f.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||t.generation!=o.tail_generation||
        o.engine.bytes!=t.engine.bytes||o.engine.known!=t.engine.known||o.engine.coordinate!=t.engine.coordinate||t.engine.bytes!=s.engine.bytes||t.engine.known!=s.engine.known||
        t.engine.bytes!=k.storage.engine.bytes||t.engine.known!=k.storage.engine.known||t.engine.bytes!=i.engine.bytes||t.engine.known!=i.engine.known||t.engine.bytes!=v.engine.bytes||t.engine.known!=v.engine.known||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=o.last_sequence||sequence<=h.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=k.last_sequence||sequence<=i.last_sequence||sequence<=v.last_sequence||sequence<=out.snapshot().last_sequence||sequence>std::numeric_limits<std::uint64_t>::max()-6)
        return fail(e,"Third manager genuine completed second/current caller/owners/order unavailable");
    try {
        auto nh=heap;auto ni=i;auto nk=k;auto nv=v;auto nt=t;auto ns=s;AudioResourceManagerSnapshot n;
        n.engine=t.engine;n.scratch=o.scratch;n.generation=generation;n.tail_generation=t.generation;n.heap_generation=h.generation;Memory mem{n};
        if(mem.read(n.engine.coordinate)!=o.return_value||!(mem.read(n.engine.coordinate+4)&1u)||n.scratch.coordinate!=0x79484||n.scratch.bytes.size()!=16||n.scratch.known.size()!=16)
            return fail(e,"Third manager current initialized flag/head/scratch differs");
        const std::uint64_t begin=h.frontier,end=begin+100+112*16+76*16+40;
        if(begin<0x79494&&0x79484<end){return fail(e,"Third manager allocations alias shared scratch");}
        for(const auto* r:std::array<const AudioEngineRegion*,13>{{&t.engine,&t.ring,&s.records,&f.manager,&f.commands,&f.logical_records,&o.manager,&o.commands,&o.logical_records,&k.auxiliary,&v.physical_records,&v.logical_record,&o.scratch}})
            if(begin<std::uint64_t(r->coordinate)+r->bytes.size()&&r->coordinate<end){return fail(e,"Third manager allocations alias current owned storage");}
        for(const auto& r:s.buffers)if(begin<std::uint64_t(r.coordinate)+r.bytes.size()&&r.coordinate<end){return fail(e,"Third manager allocations alias current streaming buffers");}
        FrontEndHeapCall c;c.observed=true;c.generation=h.generation;c.sequence=sequence;FrontEndHeapResult got;
        auto alloc=[&](std::uint32_t pc,std::uint32_t arg){c.source_address=pc;c.argument=arg;if(!execute_front_end_heap(AudioResourceManagerAccess::heap(p),c,nh,got,e)){return false;}n.last_sequence=c.sequence++;return true;};
        if(!alloc(0x10804,0)){return false;}n.saved_heap_frontier=got.value;
        if(!alloc(0x107D4,100)){return false;}
        bool rewind=false;
        if(!got.value)n.source_allocation_failed=true;
        else {
            if(!backing(got.value,100)){return fail(e,"Third manager native RAM bounds refused");}n.manager=region(got.value,100);const auto m=got.value,q=m+0x20;
            if(!alloc(0x107D4,112*16)){return false;}
            if(!got.value){n.source_allocation_failed=true;rewind=true;}
            else {
                if(!backing(got.value,112*16)){return fail(e,"Third command native RAM bounds refused");}n.commands=region(got.value,112*16);
                for(const auto& w:std::array<std::array<std::uint32_t,2>,6>{{{{4,0x47804}},{{0,0x47808}},{{12,0x4780C}},{{8,0x47810}},{{20,0x47814}},{{16,0x47818}}}})mem.write(q+w[0],0,w[1]);
                mem.write(q+24,64,0x47820);for(unsigned j=0;j<64;++j)mem.prepend(n.commands.coordinate+j*28,q);
                if(!alloc(0x107D4,76*16)){return false;}
                if(!got.value){n.source_allocation_failed=true;rewind=true;}
                else {
                    if(!backing(got.value,76*16)){return fail(e,"Third logical native RAM bounds refused");}n.logical_records=region(got.value,76*16);
                    mem.write(m+0x14,0,0x4ADB8);mem.write(m+0x10,0,0x4ADBC);mem.write(m+0x1C,0,0x4ADC0);mem.write(m+0x18,0,0x4ADC4);
                    for(unsigned j=0;j<16;++j){const auto r=n.logical_records.coordinate+j*76;
                        mem.write(r+0x3A,0,0x4ADF0,1);mem.write(r+0x3E,1,0x4ADF4,1);mem.write(r+0x1C,0,0x4ADF8);mem.write(r+0x18,0,0x4ADFC);mem.write(r+0x10,0,0x4AE00);mem.write(r+0x14,0,0x4AE04);
                        mem.write(r+0x28,128,0x4AE08);mem.write(r+0x2C,128,0x4AE0C);mem.write(r+0x20,4096,0x4AE14);mem.prepend(r,m+0x10);}
                    mem.write(m+8,n.engine.coordinate,0x4AE34);mem.write(m+0x58,mem.read(n.engine.coordinate+0xAC),0x4AE40);mem.write(m+0x4C,1,0x4AE4C);mem.write(m,0,0x4AE58);mem.write(m+0x5C,128,0x4AE5C);mem.write(m+0x50,16,0x4AE60);mem.write(m+4,0,0x4AE6C);mem.write(m+0x54,mem.read(n.engine.coordinate+0xA8),0x4AE74);
                    if(!alloc(0x107D4,40)){return false;}
                    if(!got.value){n.source_allocation_failed=true;rewind=true;}
                    else {
                        if(!backing(got.value,40)){return fail(e,"Third auxiliary native RAM bounds refused");}n.auxiliary=region(got.value,40);
                        // Real already-set4A184 ->4A28C, not a no-op initializer.
                        mem.write(n.auxiliary.coordinate+0xC,mem.read(n.engine.coordinate+0x48),0x4A294);mem.write(m+4,n.auxiliary.coordinate,0x4A298);
                        mem.write(m+0xC,0x4A2B4,0x4AEBC);mem.write(m,mem.read(n.engine.coordinate),0x47A80);mem.write(n.engine.coordinate,m,0x47A88);
                        mem.write(0x79484,0,0x4AED0,2);mem.write(0x79490,0,0x4AED4);
                        const auto node=mem.read(q);mem.unlink(node);mem.copy16(node+12,0x79484);mem.write(node+8,mem.read(m+0x58),0x47948);mem.write(q+16,1,0x47998);mem.write(q+20,1,0x4799C);mem.prepend(node,q+8);
                        const auto pending=mem.read(q+8);mem.unlink(pending);mem.copy16(m+0x3C,pending+12);mem.prepend(pending,q);mem.write(q+16,0,0x478B8);n.return_value=m;
                    }
                }
            }
        }
        if(rewind&&!alloc(0x1082C,n.saved_heap_frontier)){return false;}
        n.known=true;n.returned=true;n.published=true;n.published_coordinate=0x78880;n.published_value=n.return_value;n.next_source_address=0x4C610;n.writes.push_back({0x4C60C,0x78880,n.return_value,4});
        nk.storage.engine=n.engine;nk.storage.last_sequence=n.last_sequence;nk.storage.next_source_address=0x4C610;nk.last_sequence=n.last_sequence;nk.next_source_address=0x4C610;ni.engine=n.engine;ni.last_sequence=n.last_sequence;ni.next_source_address=0x4C610;nv.engine=n.engine;nv.last_sequence=n.last_sequence;nv.next_source_address=0x4C610;
        nt.engine=n.engine;nt.last_sequence=n.last_sequence;ns.engine=n.engine;ns.last_sequence=n.last_sequence;ns.next_source_address=0x4C610;
        heap=std::move(nh);AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::irq(irq)=std::move(ni);AudioResourceManagerAccess::voice(voice)=std::move(nv);AudioResourceManagerAccess::tail(tail)=std::move(nt);AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Third audio manager native storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool finish_audio_resource_caller(const AudioResourceManagerProfile& p,std::uint64_t generation,
    std::uint64_t sequence,const OwnedAudioResourceManager& first,const OwnedAudioResourceManager& second,
    const OwnedAudioResourceManager& third,OwnedFrontEndHeap& heap,OwnedAudioKind1IRQ& irq,
    OwnedAudioKind1Prefix& prefix,OwnedAudioKind1Voice& voice,OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& services,OwnedAudioCallerReturn& out,std::string& e){
    e.clear();const auto& f=first.snapshot();const auto& b=second.snapshot();const auto& m=third.snapshot();
    const auto& h=heap.snapshot();const auto& k=prefix.snapshot();const auto& v=voice.snapshot();
    const auto& i=irq.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    if(!AudioResourceManagerAccess::ready(p)||!m.known||!m.returned||!m.published||m.next_source_address!=0x4C610||
        m.published_coordinate!=0x78880||!h.known||h.execution_stopped||h.generation!=m.heap_generation||
        !t.known||!s.known||!k.known||!v.known||!i.known||!f.known||!b.known||
        s.next_source_address!=0x4C610||k.next_source_address!=0x4C610||v.next_source_address!=0x4C610||i.next_source_address!=0x4C610||
        m.tail_generation!=t.generation||k.first_manager_generation!=f.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
        m.engine.coordinate!=t.engine.coordinate||m.engine.bytes!=t.engine.bytes||m.engine.known!=t.engine.known||
        s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||
        v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||i.engine.bytes!=t.engine.bytes||i.engine.known!=t.engine.known||
        !generation||generation<=out.snapshot().generation||!sequence||sequence<=h.last_sequence||sequence<=m.last_sequence||
        sequence<=t.last_sequence||sequence<=s.last_sequence||sequence<=k.last_sequence||sequence<=v.last_sequence||sequence<=i.last_sequence||
        sequence<=out.snapshot().last_sequence||sequence==std::numeric_limits<std::uint64_t>::max())
        return fail(e,"Final audio caller genuine third/current owners/order unavailable");
    try {
        auto nh=heap;auto nk=k;auto nv=v;auto ni=i;auto nt=t;auto ns=s;AudioCallerReturnSnapshot n;
        n.generation=generation;n.heap_generation=h.generation;n.third_generation=m.generation;
        FrontEndHeapCall c;c.observed=true;c.generation=h.generation;c.sequence=sequence;c.source_address=0x107D4;
        FrontEndHeapResult got;
        auto overlaps=[&](std::uint32_t a,std::size_t size){
            for(const auto* r:std::array<const AudioEngineRegion*,17>{{&t.engine,&t.ring,&s.records,&f.manager,&f.commands,&f.logical_records,&b.manager,&b.commands,&b.logical_records,&m.manager,&m.commands,&m.logical_records,&m.auxiliary,&k.auxiliary,&v.physical_records,&v.logical_record,&m.scratch}})
                if(a<std::uint64_t(r->coordinate)+r->bytes.size()&&r->coordinate<std::uint64_t(a)+size)return true;
            for(const auto& r:s.buffers)if(a<std::uint64_t(r.coordinate)+r.bytes.size()&&r.coordinate<std::uint64_t(a)+size)return true;
            return false;
        };
        c.argument=104;if(!execute_front_end_heap(AudioResourceManagerAccess::heap(p),c,nh,got,e))return false;
        if(got.value){if(!backing(got.value,104)||overlaps(got.value,104))return fail(e,"Final small buffer native bounds/alias refused");n.small_buffer=region(got.value,104);}
        n.writes.push_back({0x4C618,0x78874,got.value,4});
        c.sequence++;c.argument=0x4000;if(!execute_front_end_heap(AudioResourceManagerAccess::heap(p),c,nh,got,e))return false;
        if(got.value){if(!backing(got.value,0x4000)||overlaps(got.value,0x4000)||
            (got.value<std::uint64_t(n.small_buffer.coordinate)+n.small_buffer.bytes.size()&&n.small_buffer.coordinate<std::uint64_t(got.value)+0x4000))
            {return fail(e,"Final large buffer native bounds/alias refused");}
            n.large_buffer=region(got.value,0x4000);
        }
        // Original does not clear either allocation and does not rewind/test NULL.
        n.writes.push_back({0x4C630,0x788A8,got.value,4});n.return_value=got.value;n.source_return_instruction=0x4C634;
        n.known=true;n.returned=true;n.last_sequence=c.sequence;
        n.engine=t.engine;n.ring=t.ring;n.completed_heap_frontier=nh.snapshot().frontier;
        nk.last_sequence=n.last_sequence;nk.next_source_address=0;nk.storage.last_sequence=n.last_sequence;nk.storage.next_source_address=0;
        nv.last_sequence=n.last_sequence;nv.next_source_address=0;ni.last_sequence=n.last_sequence;ni.next_source_address=0;
        // Adopt the actual factory allocations, including their unknown masks.
        // No source clear/store or stream-pool entry is added here.
        ns.room_transfer_generation=n.generation;ns.room_heap_generation=n.heap_generation;ns.room_factory_sequence=n.last_sequence;
        ns.room_record=n.small_buffer;ns.room_buffer=n.large_buffer;
        nt.last_sequence=n.last_sequence;ns.last_sequence=n.last_sequence;ns.next_source_address=0;
        heap=std::move(nh);AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::irq(irq)=std::move(ni);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::caller(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Final audio caller native storage refused");}
}
static bool source_audio_manager_coordinate(std::uint32_t p){return p==0x78878||p==0x7887c||p==0x78880;}
static bool source_audio_stream_manager_coordinate(std::uint32_t p){return p==0x7887c||p==0x78880;}
static unsigned source_audio_logical_capacity(std::uint32_t p){return p==0x78878?128u:p==0x7887c?32u:16u;}
static unsigned source_audio_command_capacity(std::uint32_t p){return p==0x78878?512u:p==0x7887c?128u:64u;}
static bool allocate_audio_logical_group(const AudioResourceManagerProfile& p,std::uint64_t generation,std::uint64_t sequence,
    unsigned channels,unsigned managerIndex,const OwnedAudioServiceTail& tail,OwnedAudioResourceManager& manager,OwnedAudioBankGroup& out,std::string& e){
    e.clear();const auto& m=manager.snapshot();const auto& t=tail.snapshot();
    const auto capacity=source_audio_logical_capacity(0x78878u+4*managerIndex);
    if(managerIndex>2)return fail(e,"Logical group manager index unqualified");
    if(!AudioResourceManagerAccess::ready(p)||!m.known||!m.published||!m.returned||m.source_allocation_failed||
       m.published_coordinate!=(0x78878u+4*managerIndex)||m.published_value!=m.manager.coordinate||!t.known||!t.returned||
       m.tail_generation!=t.generation||m.engine.coordinate!=t.engine.coordinate||out.snapshot().known||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||
       !generation||!sequence||sequence<=m.last_sequence||sequence<=t.last_sequence)
        return fail(e,"Logical group requires genuine current selected manager/native engine/fresh owner/order");
    try {
        auto n=m;n.engine=t.engine;Memory mem{n};const auto base=n.manager.coordinate;
        if(mem.read(base+8)!=t.engine.coordinate||mem.read(base+0x50)!=capacity||mem.read(base+0x4c)!=(managerIndex==0?0u:1u))return fail(e,"Logical group selected manager engine/capacity/kind differs");
        const auto root=mem.read(base+0x10);unsigned made=0;
        while(made<channels){
            const auto logical=mem.read(base+0x10);if(!logical)break;
            mem.unlink(logical);mem.prepend(logical,base+0x18);
            mem.write(logical+0x38,made,0x4B228,2);++made;
            mem.write(logical+0x3E,1,0x4B234,1);mem.write(logical+0x24,44100,0x4B23C);
            mem.write(logical+0x3B,128,0x4B244,1);mem.write(logical+0x40,1,0x4B24C,2);
            mem.write(logical+0x20,4096,0x4B254);mem.write(logical+8,base,0x4B25C);
            mem.write(logical+12,root,0x4B260);mem.write(logical+0x3D,channels,0x4B264,1);
            mem.write(logical+0x1C,0,0x4B268);mem.write(logical+0x30,127,0x4B26C);
            mem.write(logical+0x34,127,0x4B270);mem.write(logical+0x3A,0,0x4B274,1);
            mem.write(logical+0x28,128,0x4B278);mem.write(logical+0x2C,128,0x4B280);
        }
        AudioBankGroupSnapshot group;group.known=true;group.allocated=channels&&made==channels;
        group.partial_failure=made<channels;group.generation=generation;group.manager_generation=m.generation;
        group.last_sequence=sequence;group.requested_channels=channels;group.completed_channels=made;
        group.root_coordinate=root;group.return_value=made==channels?root:0;group.source_return_instruction=0x4B2B4;
        n.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(n);AudioResourceManagerAccess::group(out)=group;
        return true;
    }catch(const std::bad_alloc&){return fail(e,"Native logical group bookkeeping allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}

bool allocate_audio_bank_group(const AudioResourceManagerProfile& p,std::uint64_t generation,std::uint64_t sequence,
    unsigned channels,const OwnedAudioServiceTail& tail,OwnedAudioResourceManager& manager,OwnedAudioBankGroup& out,std::string& e){
    return allocate_audio_logical_group(p,generation,sequence,channels,0,tail,manager,out,e);
}
bool allocate_audio_scene_group(const AudioResourceManagerProfile& p,std::uint64_t generation,std::uint64_t sequence,
    unsigned channels,const OwnedAudioServiceTail& tail,OwnedAudioResourceManager& manager,OwnedAudioBankGroup& out,std::string& e,unsigned managerIndex){
    if(managerIndex!=1&&managerIndex!=2)return fail(e,"Stream group requires manager1/2");
    return allocate_audio_logical_group(p,generation,sequence,channels,managerIndex,tail,manager,out,e);
}

bool select_audio_group_channel(const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    const OwnedAudioServiceTail& tail,const OwnedAudioBankGroup& group,OwnedAudioResourceManager& manager,
    AudioGroupChannelSelection& out,std::string& error){
    const auto& m=manager.snapshot();const auto& ts=tail.snapshot();const auto& g=group.snapshot();
    const auto capacity=source_audio_logical_capacity(m.published_coordinate);
    const auto kind=m.published_coordinate==0x78878?0u:1u;
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.published_value!=m.manager.coordinate||
       !ts.known||!ts.returned||m.tail_generation!=ts.generation||m.engine.coordinate!=ts.engine.coordinate||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!g.known||!g.allocated||
       g.manager_generation!=m.generation||g.return_value!=g.root_coordinate||!g.root_coordinate||
       !sequence||sequence<=m.last_sequence||sequence<=ts.last_sequence||sequence<=g.last_sequence){error="Group channel selection requires current owned manager/group/sequence";return false;}
    try{
        auto next=m;next.engine=ts.engine;Memory mem{next};const auto base=next.manager.coordinate,root=g.root_coordinate;
        if(mem.read(base+8)!=ts.engine.coordinate||mem.read(base+0x50)!=capacity||mem.read(base+0x4c)!=kind){error="Group channel manager engine/capacity/kind differs";return false;}
        const auto node=[&](std::uint32_t p){return p>=next.logical_records.coordinate&&(p-next.logical_records.coordinate)%76==0&&std::uint64_t(p-next.logical_records.coordinate)+76<=next.logical_records.bytes.size();};
        if(!node(root)||mem.read(root+8)!=base||mem.read(root+12)!=root){error="Group channel root authority differs";return false;}
        AudioGroupChannelSelection result;result.known=true;std::uint32_t current=root,count=0;unsigned steps=0;
        bool grow=true;
        while(current){
            if(++steps>capacity||!node(current)){error="Group channel current traversal invalid/cyclic";return false;}
            if(mem.read(current+12)==root){
                if(!(mem.read(current+0x1c)&8)){result.raw_return=mem.read(current+0x38,2);grow=false;break;}
                ++count;if(count==mem.read(current+0x3d,1))break;
            }
            current=mem.read(current+4);
        }
        if(grow){
            const auto free=mem.read(base+0x10);result.raw_return=0xffffffffu;
            if(free&&count<32){
                if(!node(free)){error="Group channel free node outside owned records";return false;}
                mem.unlink(free);mem.prepend(free,base+0x18);
                mem.write(free+8,base,0x4B38C);mem.write(free+0x3e,1,0x4B390,1);mem.write(free+12,root,0x4B394);
                const auto oldCount=mem.read(root+0x3d,1);mem.write(free+0x38,count,0x4B39C,2);
                mem.write(free+0x24,44100,0x4B3A4);mem.write(free+0x20,4096,0x4B3AC);
                mem.write(free+0x2c,128,0x4B3B4);mem.write(free+0x28,128,0x4B3B8);mem.write(free+0x3b,128,0x4B3BC,1);
                mem.write(free+0x34,127,0x4B3C4);mem.write(free+0x30,127,0x4B3C8);mem.write(free+0x1c,0,0x4B3D0);
                mem.write(free+0x3a,0,0x4B3D4,1);mem.write(free+0x40,1,0x4B3D8,2);mem.write(free+0x3d,oldCount,0x4B3DC,1);
                current=root;count=0;steps=0;
                while(current){
                    if(++steps>capacity||!node(current)){error="Group channel grown traversal invalid/cyclic";return false;}
                    if(mem.read(current+12)==root){
                        ++count;const auto updated=(mem.read(current+0x3d,1)+1)&255u;mem.write(current+0x3d,updated,0x4B408,1);
                        if(count==updated)break;
                    }
                    current=mem.read(current+4);
                }
                result.raw_return=count-1;result.grew=true;
            }
        }
        next.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(next);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Group channel plan allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool resolve_audio_group_member(const AudioResourceManagerProfile& profile,const OwnedAudioBankGroup& group,
    const OwnedAudioResourceManager& manager,std::int32_t index,std::uint32_t& out,std::string& error){
    const auto& m=manager.snapshot();const auto& g=group.snapshot();const auto capacity=source_audio_logical_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.published_value!=m.manager.coordinate||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!g.known||!g.allocated||g.manager_generation!=m.generation||
       !g.root_coordinate||g.return_value!=g.root_coordinate){error="Group member lookup requires current owned group/manager";return false;}
    try{
        auto snapshot=m;Memory mem{snapshot};const auto root=g.root_coordinate;
        const auto node=[&](std::uint32_t p){return p>=m.logical_records.coordinate&&(p-m.logical_records.coordinate)%76==0&&std::uint64_t(p-m.logical_records.coordinate)+76<=m.logical_records.bytes.size();};
        if(!node(root)||mem.read(root+8)!=m.manager.coordinate||mem.read(root+12)!=root){error="Group member root authority differs";return false;}
        auto current=mem.read(m.manager.coordinate+0x18);std::uint32_t result=0,count=0;unsigned steps=0;
        const auto bits=std::uint32_t(index)&65535u;const auto wanted=bits<32768?std::int32_t(bits):std::int32_t(bits)-65536;
        while(current){
            if(++steps>capacity||!node(current)){error="Group member traversal invalid/cyclic";return false;}
            if(mem.read(current+12)==root){
                if(wanted==-1){result=root;break;}
                if(mem.read(current+0x38,2)==std::uint32_t(wanted)){result=current;break;}
                ++count;if(count==mem.read(root+0x3d,1))break;
            }
            current=mem.read(current);
        }
        out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Group member snapshot allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool release_audio_group(const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioServiceTail& tail,
    OwnedAudioResourceManager& manager,std::uint32_t root,unsigned& released,std::string& error){
    const auto& m=manager.snapshot();const auto& ts=tail.snapshot();const auto capacity=source_audio_logical_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.published_value!=m.manager.coordinate||
       !ts.known||!ts.returned||m.tail_generation!=ts.generation||m.engine.coordinate!=ts.engine.coordinate||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!root||
       !sequence||sequence<=m.last_sequence||sequence<=ts.last_sequence||sequence>UINT64_MAX-capacity-1){error="Group release requires current owned manager/root/sequence";return false;}
    try{
        auto owner=manager;auto& next=AudioResourceManagerAccess::state(owner);next.engine=ts.engine;Memory mem{next};const auto base=next.manager.coordinate;
        const auto node=[&](std::uint32_t p){return p>=next.logical_records.coordinate&&(p-next.logical_records.coordinate)%76==0&&std::uint64_t(p-next.logical_records.coordinate)+76<=next.logical_records.bytes.size();};
        if(!node(root)||mem.read(root+8)!=base||mem.read(root+12)!=root){error="Group release root authority differs";return false;}
        if(next.scratch.coordinate!=0x79484||next.scratch.bytes.size()!=16||next.scratch.known.size()!=16){error="Group release needs current shared command scratch";return false;}
        mem.write(next.scratch.coordinate,3,0x4B114,2);
        std::uint64_t step=sequence;std::uint32_t current=root;unsigned count=0,steps=0;
        while(current){
            if(++steps>capacity||!node(current)){error="Group release traversal invalid/cyclic";return false;}
            const auto following=mem.read(current+4);
            if(mem.read(current+12)==root){
                if(mem.read(current+0x3a,1)){
                    //4B13C/478E4 queue command3 BEFORE unlinking/recycling the
                    //logical member. Do not stop/destroy its native voice here:
                    //the ordinary source manager later consumes this command.
                    mem.write(next.scratch.coordinate+12,current,0x4B13C);
                    NativeAudioCommandCapture command;
                    std::copy(next.scratch.bytes.begin(),next.scratch.bytes.end(),command.bytes.begin());
                    std::copy(next.scratch.known.begin(),next.scratch.known.end(),command.known.begin());
                    AudioManagerQueueReceipt queued;
                    if(!enqueue_audio_manager_command(profile,step++,command,0,owner,queued,error))return false;
                }
                mem.write(current+12,0,0x4B158);mem.unlink(current);mem.prepend(current,base+0x10);
                ++count;if(count==mem.read(current+0x3d,1))break;
            }
            current=following;
        }
        next.last_sequence=step;manager=std::move(owner);released=count;error.clear();return true;
    }catch(const std::bad_alloc&){error="Group release allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}
bool adopt_audio_live_group(const AudioResourceManagerProfile& profile,const OwnedAudioResourceManager& manager,std::uint64_t generation,
    std::uint32_t root,OwnedAudioBankGroup& out,std::string& error){
    const auto& m=manager.snapshot();const auto capacity=source_audio_logical_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.published_value!=m.manager.coordinate||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!root){error="Live group adoption requires current owned manager and root";return false;}
    try{
        auto snapshot=m;Memory mem{snapshot};
        const auto node=[&](std::uint32_t p){return p>=m.logical_records.coordinate&&(p-m.logical_records.coordinate)%76==0&&std::uint64_t(p-m.logical_records.coordinate)+76<=m.logical_records.bytes.size();};
        if(!node(root)||mem.read(root+8)!=m.manager.coordinate||mem.read(root+12)!=root){error="Live group root authority differs";return false;}
        OwnedAudioBankGroup next;auto& g=AudioResourceManagerAccess::group(next);
        g.known=true;g.allocated=true;g.generation=generation;g.manager_generation=m.generation;g.last_sequence=0;
        g.root_coordinate=root;g.return_value=root;g.requested_channels=g.completed_channels=mem.read(root+0x3d,1);
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool adopt_bound_audio_bank_member(const AudioResourceManagerProfile& profile,std::uint64_t generation,std::uint64_t sequence,
    const OwnedAudioBankHeaders& headers,const OwnedAudioBankLoadPrefix& bank,const OwnedAudioResourceManager& manager,
    std::uint32_t member,OwnedAudioBankGroup& out,std::string& error,const OwnedAudioMenuBank* menu,const AudioEngineRegion* physical){
    const auto& m=manager.snapshot();
    if(m.published_coordinate!=0x78878||!sequence||sequence<=m.last_sequence||out.snapshot().known){error="Bound bank adoption needs fresh actual kind0 member authority";return false;}
    try{auto copy=m;Memory mem{copy};OwnedAudioBankGroup next;
        const auto capacity=source_audio_logical_capacity(m.published_coordinate);
        const auto node=[&](std::uint32_t at){return at>=m.logical_records.coordinate&&(at-m.logical_records.coordinate)%76==0&&
            std::uint64_t(at-m.logical_records.coordinate)+76<=m.logical_records.bytes.size();};
        if(!AudioResourceManagerAccess::ready(profile)||!generation||!m.known||!m.returned||!m.published||m.source_allocation_failed||
           m.published_value!=m.manager.coordinate||m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!node(member)||
           mem.read(member+8)!=m.manager.coordinate)throw std::logic_error("Bound bank member current manager extent/owner differs");
        const auto root=mem.read(member+12);
        if(root){
            if(!adopt_audio_live_group(profile,manager,generation,root,next,error))return false;
            const auto& g=next.snapshot();std::uint32_t selectedMember=0;
            if(!g.completed_channels||g.completed_channels>32||g.requested_channels!=g.completed_channels||mem.read(member+0x3e,1)!=1||
               !resolve_audio_group_member_at_root(profile,manager,root,std::int32_t(mem.read(member+0x38,2)),selectedMember,error)||selectedMember!=member)
                throw std::logic_error("Bound bank adoption needs genuine selected mono member in actual group");
        }else{
            //4B0D4/4B158 clears+C and returns the logical node to manager+10;
            // an earlier queued48538 still consumes THAT node. The original
            // handler uses manager/packet/member, never a live group root.
            const auto base=m.manager.coordinate;bool listed=false;unsigned steps=0;
            for(auto at=mem.read(base+0x10);at;at=mem.read(at)){
                if(++steps>capacity||!node(at))throw std::logic_error("Detached bank member free list invalid/cyclic");
                if(at==member){listed=true;break;}
            }
            // A released multi-member group leaves its old channel index and
            // root channel-count byte in each node. Original48538 addresses
            // this actual queued member directly; neither field is consumed.
            // Retain its mono sample-lane and genuine free-list authority.
            if(!listed||mem.read(member+0x3e,1)!=1)
                throw std::logic_error("Detached bank member requires actual retained mono member on the free list");
            const auto state=mem.read(member+0x3a,1);
            const auto cached=mem.read(base+0x3c,2);
            const bool queued=state==0&&mem.read(base+0xc)==0x496f8&&mem.read(base+0x4c)==0&&
                (cached==2||cached==12)&&mem.read(base+0x48)==member&&!(mem.read(member+0x1c)&0x10u);
            // An inactive free-list node may retain an old+10 pointer.47F5C
            // clears it before acquisition; it is NOT a consumed owner here.
            bool active=false;
            if(state==2&&physical){
                const auto at=mem.read(member+0x10);
                if(physical->bytes.size()!=24*84||physical->known.size()!=physical->bytes.size()||at<physical->coordinate||
                   (at-physical->coordinate)%84||std::uint64_t(at-physical->coordinate)+84>physical->bytes.size())
                    throw std::logic_error("Detached bank member actual physical extent differs");
                const auto off=at-physical->coordinate;
                for(unsigned n=0;n<4;++n)if(physical->known[off+8+n]!=1)throw std::logic_error("Detached bank physical backlink unknown");
                std::uint32_t backlink=0;for(unsigned n=0;n<4;++n)backlink|=std::uint32_t(physical->bytes[off+8+n])<<(8*n);
                active=backlink==member;
            }
            if(!queued&&!active)throw std::logic_error("Detached bank member lacks actual queued-start/physical authority");
            auto& g=AudioResourceManagerAccess::group(next);g.known=true;g.detached_member=true;g.generation=generation;
            g.manager_generation=m.generation;g.requested_channels=g.completed_channels=1;
        }
        const auto descriptor=mem.read(member+0x44);unsigned matches=0,selectedBank=0,index=0;
        const auto read=[](const AudioEngineRegion& r,unsigned at){if(r.bytes.size()!=r.known.size()||std::uint64_t(at)+4>r.bytes.size())throw std::logic_error("Bound bank header extent differs");std::uint32_t v=0;for(unsigned b=0;b<4;++b){if(r.known.at(at+b)!=1)throw std::logic_error("Bound bank header word unknown");v|=std::uint32_t(r.bytes.at(at+b))<<(8*b);}return v;};
        for(unsigned i=0;i<headers.snapshot().headers.size();++i){
            if(!read(headers.snapshot().table,4*i))continue;
            const auto& header=headers.snapshot().headers[i];const auto count=read(header,0),base=read(header,12);
            if(descriptor<base||(descriptor-base)%20||(descriptor-base)/20>=count||(descriptor-base)/20>=32768)continue;
            NativeSoundDescriptorSelection found;if(i==0&&menu){if(!select_native_menu_sound_descriptor(headers.snapshot(),menu->snapshot(),std::int32_t((descriptor-base)/20),found,error))return false;}
            else if(!select_native_sound_descriptor(headers.snapshot(),bank.snapshot(),i,0,std::int32_t((descriptor-base)/20),found,error))return false;
            if(found.coordinate==descriptor){++matches;selectedBank=i;index=(descriptor-base)/20;}
        }
        if(matches!=1)throw std::logic_error("Bound bank member descriptor has no unique current retained header");
        auto& state=AudioResourceManagerAccess::group(next);state.selected_member_coordinate=member;state.sample_bound=true;state.bank=selectedBank;state.sample_index=index;
        state.descriptor_coordinate=descriptor;state.logical_frequency_raw=mem.read(member+0x24);state.last_sequence=sequence;
        out=std::move(next);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resolve_audio_group_member_at_root(const AudioResourceManagerProfile& profile,const OwnedAudioResourceManager& manager,
    std::uint32_t root,std::int32_t index,std::uint32_t& out,std::string& error){
    const auto& m=manager.snapshot();const auto capacity=source_audio_logical_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.published_value!=m.manager.coordinate||
       m.manager.bytes.size()!=100||m.logical_records.bytes.size()!=capacity*76||!root){error="Group member lookup requires current owned manager and live group root";return false;}
    try{
        auto snapshot=m;Memory mem{snapshot};
        const auto node=[&](std::uint32_t p){return p>=m.logical_records.coordinate&&(p-m.logical_records.coordinate)%76==0&&std::uint64_t(p-m.logical_records.coordinate)+76<=m.logical_records.bytes.size();};
        // Source4B448 compares the root value; its +8/+12 words are not read.
        // Bound the root to this current arena, and require only consumed bytes.
        if(!node(root)){error="Group member root outside current owned logical records";return false;}
        auto current=mem.read(m.manager.coordinate+0x18);std::uint32_t result=0,count=0;unsigned steps=0;
        const auto bits=std::uint32_t(index)&65535u;const auto wanted=bits<32768?std::int32_t(bits):std::int32_t(bits)-65536;
        while(current){
            if(++steps>capacity||!node(current)){error="Group member traversal invalid/cyclic";return false;}
            if(mem.read(current+12)==root){
                if(wanted==-1){result=root;break;}
                if(mem.read(current+0x38,2)==std::uint32_t(wanted)){result=current;break;}
                ++count;if(count==mem.read(root+0x3d,1))break;
            }
            current=mem.read(current);
        }
        out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Group member snapshot allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_stream_open_prefix(const AudioResourceManagerProfile& profile,AudioEngineRegion& engine,
    std::uint32_t argument5,std::uint32_t argument6,AudioStreamOpenPrefix& out,std::string& error){
    if(!AudioResourceManagerAccess::ready(profile)||!engine.coordinate||engine.bytes.size()!=0x160||engine.known.size()!=0x160||std::uint64_t(engine.coordinate)+0x160>0x200000){error="Stream-open prefix requires qualified current source engine";return false;}
    try{
        AudioResourceManagerSnapshot holder;holder.engine=engine;Memory mem{holder};AudioStreamOpenPrefix result;result.known=true;const auto base=engine.coordinate;
        if(mem.read(base+0x9c)!=1){result.returned=true;result.raw_return=0xffffffffu;out=result;error.clear();return true;}
        unsigned index=0;for(;index<3;++index)if(!mem.read(base+0xe0+36*index))break;
        if(index==3){result.returned=true;result.raw_return=0;out=result;error.clear();return true;}
        const auto record=base+0xdc+36*index;const auto flags=mem.read(record+4);
        mem.write(record+0x1c,argument5,0x471C8);mem.write(record+0x18,argument6,0x471CC);
        mem.write(record+0x14,0,0x471D0);mem.write(record+8,0,0x471D4);mem.write(record+12,0,0x471D8);mem.write(record+16,0,0x471DC);
        mem.write(record+4,flags|1,0x471E4);const auto identifier=mem.read(base+0xc4);mem.write(record+0x20,identifier,0x471F0);mem.write(base+0xc4,identifier+1,0x47204);
        result.record_coordinate=record;result.identifier=identifier;result.next_source_pc=0x47208;
        engine=std::move(holder.engine);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Stream-open prefix allocation refused";return false;}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_kind1_stream_bind(const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    const OwnedAudioBankGroup& group,std::uint32_t member,const NativeSoundDescriptorSelection& descriptor,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioKind1StreamBindReceipt& out,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& g=group.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.published||!source_audio_stream_manager_coordinate(m.published_coordinate)||
       !g.known||!g.allocated||g.manager_generation!=m.generation||!s.known||!s.returned||s.source_allocation_failed||
       m.tail_generation!=s.tail_generation||m.engine.coordinate!=s.engine.coordinate||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||
       !descriptor.coordinate||descriptor.stride!=16||member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||
       std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()){error="Kind1 binding requires current owned scene manager/member/services/descriptor";return false;}
    try{
        auto next=m;auto ns=s;Memory mem{next,&ns.records};AudioKind1StreamBindReceipt result;result.known=true;result.member=member;
        if(mem.read(m.manager.coordinate+0x4c)!=1||mem.read(member+8)!=m.manager.coordinate||mem.read(member+12)!=g.root_coordinate){error="Kind1 bind member/kind authority differs";return false;}
        mem.write(member+0x44,descriptor.coordinate,0x4B580);
        const auto count=mem.read(next.engine.coordinate+0x94);
        if(count){
            const auto records=mem.read(next.engine.coordinate+0x98);
            if(records!=ns.records.coordinate||ns.records.bytes.size()!=std::uint64_t(count)*104){error="Kind1 bind service extent/engine alias differs";return false;}
            for(unsigned i=0;i<count;++i)if(!mem.read(records+104*i+8)){result.service=records+104*i;break;}
        }
        if(!result.service||(mem.read(member+0x1c)&8)){mem.write(member+0x44,0,result.service?0x4B5F8:0x4B6D8);}
        else{
            const auto read=[&](unsigned offset,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(descriptor.known[offset+b]!=1)throw std::logic_error("Kind1 bind consumed descriptor byte unknown");value|=std::uint32_t(descriptor.bytes[offset+b])<<(8*b);}return value;};
            mem.write(result.service+8,1,0x4B604);
            const auto offset=mem.read(member+0x48),start=read(0,4),length=read(12,4),flags=read(4,4);
            mem.write(result.service+0x14,start+(offset<<11),0x4B618);mem.write(result.service+0x10,start+length,0x4B62C);mem.write(result.service+0x18,length,0x4B638);mem.write(member+0x18,result.service,0x4B63C);
            mem.write(member+0x40,((flags>>18)^1)&1,0x4B654,2);mem.write(member+0x24,((flags&65535u)*44100u)>>12,0x4B688);
            mem.write(member+0x42,(flags>>17)&1,0x4B69C,2);mem.write(member+0x3e,((read(6,2)&1)+1),0x4B6B0,1);
            result.argument5=mem.read(result.service+0x54);result.argument6=mem.read(result.service+0x4c);result.needs_open=true;
        }
        next.last_sequence=ns.last_sequence=sequence;ns.engine=next.engine;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::services(services)=std::move(ns);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Kind1 bind preparation allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}
bool finish_audio_kind1_stream_bind(const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    const AudioStreamOpenPrefix& open,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,
    AudioKind1StreamBindReceipt& receipt,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!receipt.known||!receipt.needs_open||!open.known||!open.returned||
       !sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||m.engine.coordinate!=s.engine.coordinate){error="Kind1 bind finish needs actual pending preparation/open return";return false;}
    try{
        auto next=m;auto ns=s;auto result=receipt;Memory mem{next,&ns.records};
        if(!m.known||!s.known||!source_audio_stream_manager_coordinate(m.published_coordinate)||m.tail_generation!=s.tail_generation||
           receipt.member<m.logical_records.coordinate||(receipt.member-m.logical_records.coordinate)%76||std::uint64_t(receipt.member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||
           receipt.service<ns.records.coordinate||(receipt.service-ns.records.coordinate)%104||std::uint64_t(receipt.service-ns.records.coordinate)+104>ns.records.bytes.size()||
           mem.read(receipt.member+8)!=m.manager.coordinate||!mem.read(receipt.member+0x44)||mem.read(receipt.service+8)!=1){error="Kind1 bind finish prepared member/service authority differs";return false;}
        mem.write(receipt.service,open.raw_return,0x4B6CC);
        if(!open.raw_return||open.raw_return>0x7fffffffu){mem.write(receipt.service+8,0,0x4B6D0);mem.write(receipt.member+0x44,0,0x4B6D8);}
        else{
            const auto begin=next.engine.coordinate+0xdc;
            if(open.raw_return!=open.record_coordinate||open.raw_return<begin||(open.raw_return-begin)%36||(open.raw_return-begin)/36>=3){error="Kind1 bind open coordinate outside SAME command rows";return false;}
            const auto identifier=mem.read(open.raw_return+0x20);if(identifier!=open.identifier){error="Kind1 bind open identifier differs";return false;}
            mem.write(receipt.service+0x5c,identifier,0x4B6E8);
            mem.write(receipt.member+0x3b,128,0x4B744,1);mem.write(receipt.member+0x34,127,0x4B74C);mem.write(receipt.member+0x30,127,0x4B750);
            mem.write(receipt.member+0x28,128,0x4B758);mem.write(receipt.member+0x2c,128,0x4B75C);mem.write(receipt.member+0x3f,0,0x4B764,1);
            mem.write(receipt.member+0x1c,0,0x4B768);mem.write(receipt.member+0x20,4096,0x4B76C);result.bound=true;
        }
        result.needs_open=false;next.last_sequence=ns.last_sequence=sequence;ns.engine=next.engine;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::services(services)=std::move(ns);receipt=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Kind1 bind finish allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

static void bind_kind0_descriptor_stores(Memory& mem,std::uint32_t logical,const NativeSoundDescriptorSelection& d){
    const auto half=[&](unsigned at){std::uint32_t value=0;for(unsigned b=0;b<2;++b){if(d.known[at+b]!=1)throw std::logic_error("Kind0 binding descriptor half unknown");value|=std::uint32_t(d.bytes[at+b])<<(8*b);}return value;};
    const auto pitch=half(4);const auto signed_pitch=pitch<0x8000?std::int32_t(pitch):std::int32_t(pitch)-65536;
    const auto product=signed_pitch*44100;const auto frequency=product>=0?product/4096:-((-product+4095)/4096);
    mem.write(logical+0x44,d.coordinate,0x4B580);mem.write(logical+0x40,half(10)==0,0x4B6F8,2);
    mem.write(logical+0x24,std::uint32_t(frequency),0x4B72C);mem.write(logical+0x3E,1,0x4B734,1);
    mem.write(logical+0x42,half(8)&1,0x4B73C,2);mem.write(logical+0x3B,128,0x4B744,1);
    mem.write(logical+0x34,127,0x4B74C);mem.write(logical+0x30,127,0x4B750);
    mem.write(logical+0x28,128,0x4B758);mem.write(logical+0x2C,128,0x4B75C);
    mem.write(logical+0x3F,0,0x4B764,1);mem.write(logical+0x1C,0,0x4B768);mem.write(logical+0x20,4096,0x4B76C);
}
bool bind_audio_bank_group_sample(const AudioResourceManagerProfile& p,std::uint64_t sequence,unsigned bank,std::int32_t index,
    const OwnedAudioBankLoadPrefix& prefix,const OwnedAudioBankHeaders& headers,const OwnedAudioSampleBackend& backend,
    const OwnedAudioBankUploadEntry& upload,const OwnedAudioServiceTail& tail,OwnedAudioResourceManager& manager,
    OwnedAudioBankGroup& owner,std::string& e){
    e.clear();const auto& m=manager.snapshot();const auto& g=owner.snapshot();const auto& f=prefix.snapshot();
    const auto& h=headers.snapshot();const auto& b=backend.snapshot();const auto& u=upload.snapshot();const auto& t=tail.snapshot();
    if(!AudioResourceManagerAccess::ready(p)||bank<1||bank>2||!m.known||!g.known||!g.allocated||g.sample_bound||
       g.requested_channels!=1||g.completed_channels!=1||g.manager_generation!=m.generation||
       !f.known||!f.heap_rewind_performed||!h.known||!b.known||!u.known||u.index!=bank||!u.table_mutated||!u.postwait_finished||
       !u.event_delivered||u.prefix_generation!=f.generation||u.headers_generation!=h.generation||
       !t.known||m.tail_generation!=t.generation||m.engine.coordinate!=t.engine.coordinate||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence||sequence<=f.last_sequence||
       sequence<=h.last_sequence||sequence<=b.last_sequence||sequence<=t.last_sequence)
        return fail(e,"Sample20 binding needs genuine current completed bank and fresh single-member group");
    const auto& layout=f.original_layout.banks[bank-1];const auto& header=h.headers[bank];
    if(std::uint32_t(index)>=layout.count||!layout.source_upload_called||layout.descriptors.size()!=layout.count||u.count!=layout.count)
        return fail(e,"Sample20 own bank unsigned index bound rejected");
    auto known=[](const AudioEngineRegion& r,std::size_t at,std::size_t size){
        if(r.bytes.size()!=r.known.size()||at>r.bytes.size()||size>r.bytes.size()-at)return false;
        for(std::size_t i=0;i<size;++i)if(!r.known[at+i])return false;
        return true;
    };
    auto word=[](const std::uint8_t* v){return std::uint32_t(v[0])|(std::uint32_t(v[1])<<8)|(std::uint32_t(v[2])<<16)|(std::uint32_t(v[3])<<24);};
    if(!known(header,0,16)||header.coordinate!=u.header_coordinate||word(header.bytes.data())!=layout.count||
       word(header.bytes.data()+12)!=u.table_coordinate||u.table_coordinate<f.chunk.coordinate||
       u.table_coordinate-f.chunk.coordinate!=layout.table.offset)return fail(e,"Sample20 current header/table binding differs");
    const auto at=std::size_t(layout.table.offset)+std::size_t(index)*20;
    if(!known(f.chunk,at,20))return fail(e,"Sample20 current mutated descriptor unknown");
    std::uint64_t before=0;for(std::int32_t i=0;i<index;++i)before+=word(layout.descriptors[std::size_t(i)].data()+16)&0xFFFFFu;
    const auto length=word(layout.descriptors[std::size_t(index)].data()+16)&0xFFFFFu;
    const auto start=std::uint64_t(u.sample_target)+before;
    if(before+length>layout.declared_bytes||start+length>std::uint64_t(u.sample_target)+u.rounded_length||
       b.sample_bytes.size()!=b.sample_known.size()||start+length>b.sample_bytes.size()||
       word(f.chunk.bytes.data()+at)!=((length>>4)*28u)||word(f.chunk.bytes.data()+at+16)!=start)
        return fail(e,"Sample20 actual copied sample and mutated frame/start extent differs");
    for(unsigned i=0;i<length;++i)if(!b.sample_known[std::size_t(start)+i])return fail(e,"Sample20 copied byte unknown");
    try {
        auto n=m;auto group=g;n.engine=t.engine;Memory mem{n};const auto logical=g.root_coordinate;
        if(mem.read(n.manager.coordinate+0x4C)!=0||mem.read(n.manager.coordinate+8)!=t.engine.coordinate||
           mem.read(n.manager.coordinate+0x18)!=logical||mem.read(logical+8)!=n.manager.coordinate||
           mem.read(logical+12)!=logical||mem.read(logical+0x38,2)||mem.read(logical+0x3A,1)||mem.read(logical+0x1C))
            return fail(e,"Sample20 fresh ordinary channel0/group/kind0 membership differs");
        NativeSoundDescriptorSelection selected;selected.coordinate=f.chunk.coordinate+std::uint32_t(at);selected.stride=20;
        std::copy_n(f.chunk.bytes.begin()+at,20,selected.bytes.begin());std::copy_n(f.chunk.known.begin()+at,20,selected.known.begin());
        bind_kind0_descriptor_stores(mem,logical,selected);
        const auto descriptor=selected.coordinate;const auto frequency=std::int32_t(mem.read(logical+0x24));
        n.last_sequence=sequence;group.sample_bound=true;group.bank=bank;group.sample_index=std::uint32_t(index);
        group.descriptor_coordinate=descriptor;group.logical_frequency_raw=std::uint32_t(frequency);
        group.binding_return_value=0x1000;group.binding_return_instruction=0x4B77C;group.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(n);AudioResourceManagerAccess::group(owner)=group;return true;
    }catch(const std::bad_alloc&){return fail(e,"Native sample20 binding storage refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}

bool enqueue_audio_manager_command(const AudioResourceManagerProfile& p,std::uint64_t sequence,
    const NativeAudioCommandCapture& command,std::uint32_t delay,OwnedAudioResourceManager& manager,
    AudioManagerQueueReceipt& result,std::string& e){
    e.clear();const auto& m=manager.snapshot();
    const auto capacity=source_audio_command_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(p)||!m.known||!m.returned||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.commands.bytes.size()!=capacity*28||m.scratch.coordinate!=0x79484||m.scratch.bytes.size()!=16||
       !sequence||sequence<=m.last_sequence)return fail(e,"Manager queue requires genuine selected queue owner/current order");
    try {
        auto n=m;Memory mem{n};const auto q=n.manager.coordinate+0x20;
        if(mem.read(q+24)!=capacity||mem.read(q+16)>capacity||mem.read(q+20)>capacity)return fail(e,"Manager queue current capacity/count differs");
        AudioManagerQueueReceipt out;out.known=true;out.sequence=sequence;out.source_return_instruction=0x479BC;
        const auto node=mem.read(q);
        if(node){
    for(auto k:command.known)if(k>1)return fail(e,"Manager command capture knownness is not a byte mask");
            // Actual captured adapter preimage, not fabricated source writes.
            n.scratch.bytes.assign(command.bytes.begin(),command.bytes.end());n.scratch.known.assign(command.known.begin(),command.known.end());
            mem.unlink(node);mem.copy16(node+12,n.scratch.coordinate);
            const auto signed_value=[](std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;};
            std::uint32_t previous=q+8;unsigned visited=0;
            for(;;){
                const auto current=mem.read(previous);
                if(!current){mem.write(node+8,delay,0x47948);break;}
                if(++visited>capacity)return fail(e,"Manager queue current pending list cycle differs");
                const auto old=mem.read(current+8);
                if(signed_value(delay)<signed_value(old)){
                    mem.write(node+8,delay,0x47960);mem.write(current+8,old-delay,0x47974);break;
                }
                delay-=old;previous=current;
            }
            const auto count=mem.read(q+16)+1,highwater=mem.read(q+20);
            mem.write(q+16,count,0x47998);if(signed_value(highwater)<signed_value(count))mem.write(q+20,count,0x4799C);
            mem.prepend(node,previous);out.queued=true;out.node=node;out.relative_delay=delay;out.command=command;
        }
        n.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(n);result=out;return true;
    }catch(const std::bad_alloc&){return fail(e,"Manager queue native enqueue allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}
bool enqueue_native_scene_sound_stop(const AudioResourceManagerProfile& p,std::uint64_t sequence,
    std::uint32_t group,std::int32_t channel,OwnedAudioResourceManager& manager,
    NativeSceneSoundStopReceipt& out,std::string& error){
    const auto& before=manager.snapshot();
    if(!sequence||sequence<=before.last_sequence){error="Sound stop requires fresh manager order";return false;}
    try{
        std::uint32_t member=0;
        if(!resolve_audio_group_member_at_root(p,manager,group,channel,member,error))return false;
        NativeSceneSoundStopReceipt receipt;receipt.member=member;
        if(!member){out=receipt;error.clear();return true;}
        auto next=manager;auto& state=AudioResourceManagerAccess::state(next);
        if(state.scratch.coordinate!=0x79484||state.scratch.bytes.size()!=16||state.scratch.known.size()!=16){
            error="Sound stop requires SAME shared command scratch";return false;
        }
        for(auto k:state.scratch.known)if(k>1){error="Sound stop scratch knowledge is not a byte mask";return false;}
        // Source4C0B0/4C0B4 happen even if enqueue subsequently finds no free node.
        state.scratch.bytes[0]=(std::uint32_t(channel)&65535u)==65535u?14u:1u;
        state.scratch.bytes[1]=0;state.scratch.known[0]=state.scratch.known[1]=1;
        for(unsigned b=0;b<4;++b){state.scratch.bytes[12+b]=std::uint8_t(member>>(8*b));state.scratch.known[12+b]=1;}
        NativeAudioCommandCapture capture;
        std::copy(state.scratch.bytes.begin(),state.scratch.bytes.end(),capture.bytes.begin());
        std::copy(state.scratch.known.begin(),state.scratch.known.end(),capture.known.begin());
        if(!enqueue_audio_manager_command(p,sequence,capture,0,next,receipt.command,error))return false;
        manager=std::move(next);out=std::move(receipt);error.clear();return true;
    }catch(const std::bad_alloc&){error="Sound stop private staging allocation refused";return false;}
}
namespace {
bool complete_audio_kind1_stream_impl(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioKind1StreamCompletionReceipt& out,std::string& error,AudioEngineRegion* current_physical_pool){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||!source_audio_stream_manager_coordinate(m.published_coordinate)||
       m.commands.bytes.size()!=source_audio_command_capacity(m.published_coordinate)*28||!s.known||!s.returned||m.engine.coordinate!=s.engine.coordinate||m.tail_generation!=s.tail_generation||
       member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||
       !sequence||sequence<=m.last_sequence||sequence<=s.last_sequence){error="Stream completion requires SAME current scene manager/member/services/order";return false;}
    try{
        auto next=m;auto ns=s;AudioEngineRegion pool;if(current_physical_pool)pool=*current_physical_pool;Memory mem{next,current_physical_pool?&pool:&ns.records,current_physical_pool?&ns.records:nullptr};AudioKind1StreamCompletionReceipt result;result.known=true;result.member=member;
        if(mem.read(m.manager.coordinate+0x4c)!=1||mem.read(member+8)!=m.manager.coordinate){error="Stream completion member/kind authority differs";return false;}
        const auto service=mem.read(member+0x18);result.service=service;
        if(service){
            if(service<ns.records.coordinate||(service-ns.records.coordinate)%104||std::uint64_t(service-ns.records.coordinate)+104>ns.records.bytes.size()){error="Stream completion service lifetime/boundary differs";return false;}
            const auto flags=mem.read(member+0x1c);result.flags_before=flags;
            if(!current_physical_pool&&!(flags&8)){error="Legacy stream completion of a member without active 8";return false;}
            const auto active=mem.read(member+0x3a,1);
            if(!current_physical_pool&&active){error="Legacy stream completion requires its existing unmodelled hardware boundary";return false;}
            // 479C4(manager+20, member)
            const auto q=m.manager.coordinate+0x20;auto pending=mem.read(q+8);std::array<bool,128> seen{};
            for(unsigned visits=0;pending;++visits){
                if(visits>=source_audio_command_capacity(m.published_coordinate)||pending<m.commands.coordinate||(pending-m.commands.coordinate)%28){error="Stream completion pending queue outside owned records";return false;}
                const auto index=(pending-m.commands.coordinate)/28;
                if(index>=source_audio_command_capacity(m.published_coordinate)||seen[index]){error="Stream completion pending queue cycle";return false;}
                seen[index]=true;
                const auto following=mem.read(pending);
                if(mem.read(pending+0x18)==member){
                    if(following)mem.write(following+8,mem.read(following+8)+mem.read(pending+8),0x47A28);
                    mem.unlink(pending);mem.prepend(pending,q);
                    const auto count=mem.read(q+0x10);if(!count){error="Stream completion queue count underflow";return false;}
                    mem.write(q+0x10,count-1,0x47A4C);++result.removed_commands;
                }
                pending=following;
            }
            if(current_physical_pool&&active){
                const auto channels=mem.read(member+0x3e,1);
                if(channels>2)throw std::logic_error("Source stream cleanup exceeds mono/stereo physical ownership");
                for(unsigned lane=0;lane<channels;++lane){
                    const auto physical=mem.read(member+0x10+4*lane);if(!physical)continue;
                    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||physical<pool.coordinate||(physical-pool.coordinate)%84||std::uint64_t(physical-pool.coordinate)+84>pool.bytes.size()||mem.read(physical+8)!=member)throw std::logic_error("Source stream cleanup physical backlink differs");
                    const auto mask=mem.read(physical+0x14);
                    result.detach_receipts.push_back({member,physical,mem.read(physical+0x10),active==2,(mem.read(next.engine.coordinate+0x24)&mask)!=0});
                }
                if(active==2)for(unsigned lane=0;lane<channels;++lane)source_audio_keyoff(mem,pool,member,mem.read(member+0x10+4*lane));
                for(unsigned lane=0;lane<channels;++lane){const auto slot=member+0x10+4*lane,physical=mem.read(slot);if(!physical)continue;
                    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||physical<pool.coordinate||(physical-pool.coordinate)%84||std::uint64_t(physical-pool.coordinate)+84>pool.bytes.size()||mem.read(physical+8)!=member)throw std::logic_error("Source stream cleanup physical backlink differs");
                    mem.write(next.engine.coordinate+0x20,mem.read(next.engine.coordinate+0x20)&~mem.read(physical+0x14),0x48044);
                    mem.unlink(physical);mem.prepend(physical,next.engine.coordinate+0x10);mem.write(slot,0,0x48054);
                    result.detached_physical.push_back(physical);
                }
            }
            // The compatibility entry keeps its documented native-voice boundary.
            // The source entry follows the actual48484 state0 branch exactly.
            if(!current_physical_pool||active){
                if(flags&0x80)mem.write(next.engine.coordinate+0x90,mem.read(next.engine.coordinate+0x90)&0xfffffffbu,0x48500);
                mem.write(member+0x3a,0,0x48510,1);mem.write(member+0x1c,flags&0x9FFFFE05u,0x48518);
            }
            const auto command=mem.read(service);result.command=command;
            if(mem.read(next.engine.coordinate+0x9c)==1&&command){
                const auto first=next.engine.coordinate+0xdc;
                if(command<first||(command-first)%36||(command-first)/36>=3){error="Stream completion command outside SAME source rows";return false;}
                mem.write(command+4,0,0x4726C);mem.write(command+0x20,0,0x47270);result.closed_command=true;
            }
            mem.write(service,0,0x497B4);mem.write(service+8,0,0x497B8);mem.write(member+0x18,0,0x497BC);
        }
        next.last_sequence=ns.last_sequence=sequence;ns.engine=next.engine;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::services(services)=std::move(ns);if(current_physical_pool)*current_physical_pool=std::move(pool);out=std::move(result);error.clear();return true;
    }catch(const std::bad_alloc&){error="Stream completion allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}
}
bool complete_audio_kind1_stream(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioKind1StreamCompletionReceipt& out,std::string& error){
    return complete_audio_kind1_stream_impl(profile,sequence,member,manager,services,out,error,nullptr);
}
bool complete_audio_kind1_stream_source(const AudioManagerDispatchProfile& source,const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    AudioEngineRegion& physical,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,AudioKind1StreamCompletionReceipt& out,std::string& error){
    if(!AudioResourceManagerAccess::ready(source)){error="Source stream completion requires qualified original cleanup/keyoff spans";return false;}
    return complete_audio_kind1_stream_impl(profile,sequence,member,manager,services,out,error,&physical);
}
static bool tick_audio_stream_manager_impl(const AudioStreamProgressProfile& progress,const AudioResourceManagerProfile& profile,
    std::uint64_t sequence,const AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,
    OwnedAudioStreamingServices& services,AudioStreamTickReceipt& out,std::string& error,
    const AudioManagerDispatchProfile* source,AudioEngineRegion* updatedPhysical,
    std::vector<AudioKind1StreamCompletionReceipt>* completedSource){
    const auto& original=manager.snapshot();
    if(!progress.ready()||!AudioResourceManagerAccess::ready(profile)||!original.known||!source_audio_stream_manager_coordinate(original.published_coordinate)||
       sequence>UINT64_MAX-66||!sequence||sequence<=original.last_sequence){error="Stream command0 needs actual current manager1/2 and ordered source sequence";return false;}
    try{
        auto next=manager;auto pendingServices=services;auto pool=hardware;
        auto completions=completedSource?*completedSource:std::vector<AudioKind1StreamCompletionReceipt>{};
        auto& n=AudioResourceManagerAccess::state(next);Memory mem{n};
        for(const auto* region:{&n.manager,&n.commands,&n.logical_records,&n.engine,&n.scratch,&n.auxiliary}){
            if(region->bytes.size()!=region->known.size())throw std::logic_error("Stream command0 knowledge extent differs");
            for(auto k:region->known)if(k>1)throw std::logic_error("Stream command0 knowledge mask invalid");
        }
        if(mem.read(n.manager.coordinate+8)!=n.engine.coordinate)throw std::logic_error("Stream command0 engine owner differs");
        if(n.auxiliary.bytes.size()!=40||n.auxiliary.known.size()!=40||mem.read(n.manager.coordinate+4)!=n.auxiliary.coordinate||
           mem.read(n.manager.coordinate+0x4c)!=1||mem.read(n.manager.coordinate+0x3c,2)!=0)throw std::logic_error("Stream command0 current cached command/auxiliary differs");
        AudioStreamTickReceipt receipt;receipt.sequence=sequence;
        NativeAudioCommandCapture packet;
        for(unsigned b=0;b<16;++b){packet.bytes[b]=n.manager.bytes.at(0x3c+b);packet.known[b]=n.manager.known.at(0x3c+b);}
        const auto delay=mem.read(n.manager.coordinate+0x58);const auto scratch=n.scratch;
        AudioManagerQueueReceipt queued;
        if(!enqueue_audio_manager_command(profile,sequence,packet,delay,next,queued,error))return false;
        // Enqueue's capture adapter borrows shared scratch; source49F70 actually passes
        // the cached manager packet, so its original scratch bytes/knowledge survive.
        n.scratch=scratch;receipt.periodic_queued=queued.queued;
        receipt.clock=mem.read(n.engine.coordinate+0x48);receipt.previous_clock=mem.read(n.auxiliary.coordinate+0xc);
        receipt.delta=receipt.clock-receipt.previous_clock;
        mem.write(n.auxiliary.coordinate+0xc,receipt.clock,0x49FBC);
        auto order=sequence;
        if(receipt.delta){
            auto node=mem.read(n.manager.coordinate+0x18);std::array<bool,32> seen{};const auto capacity=source_audio_logical_capacity(n.published_coordinate);
            while(node){
                if(node<n.logical_records.coordinate||(node-n.logical_records.coordinate)%76||std::uint64_t(node-n.logical_records.coordinate)+76>n.logical_records.bytes.size())throw std::logic_error("Stream command0 busy member outside owner");
                const auto index=(node-n.logical_records.coordinate)/76;if(index>=capacity||seen[index])throw std::logic_error("Stream command0 busy list cycle");seen[index]=true;++receipt.visited;
                if(mem.read(node+0x3a,1)==2){
                    AudioStreamProgressReceipt leaf;
                    if(!advance_audio_stream_progress(progress,++order,node,receipt.delta,pool,next,pendingServices,leaf,error))return false;
                    ++receipt.updated;
                    if(!leaf.raw_return){
                        mem.write(n.manager.coordinate+0x48,node,0x49FF0);
                        //49FF4 calls the SAME49778 completion as opcode3.
                        // Canonical source dispatch owns its real physical pool;
                        // retain the legacy caller's strict boundary otherwise.
                        AudioKind1StreamCompletionReceipt completed;
                        if(source){
                            if(!complete_audio_kind1_stream_source(*source,profile,++order,node,pool,next,pendingServices,completed,error))return false;
                            completions.push_back(std::move(completed));
                        }else if(!complete_audio_kind1_stream(profile,++order,node,next,pendingServices,completed,error))return false;
                        ++receipt.null_terminals;
                    }
                }
                node=mem.read(node);
            }
        }
        receipt.known=true;n.last_sequence=order;manager=std::move(next);services=std::move(pendingServices);
        if(updatedPhysical)*updatedPhysical=std::move(pool);
        if(completedSource)*completedSource=std::move(completions);
        out=receipt;error.clear();return true;
    }catch(const std::bad_alloc&){error="Stream command0 staging allocation refused";return false;}
    catch(const std::exception& e){error=e.what();return false;}
}
bool tick_audio_stream_manager(const AudioStreamProgressProfile& progress,const AudioResourceManagerProfile& profile,
    std::uint64_t sequence,const AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,
    OwnedAudioStreamingServices& services,AudioStreamTickReceipt& out,std::string& error){
    return tick_audio_stream_manager_impl(progress,profile,sequence,hardware,manager,services,out,error,nullptr,nullptr,nullptr);
}
namespace {
bool run_stream_dispatch(const AudioKind1ColdDispatchProfile& dispatcher,const AudioManagerDispatchProfile& parameters,const AudioStreamStartProfile& streamProfile,const AudioStreamProgressProfile& progress,
    const AudioResourceManagerProfile& profile,std::uint64_t sequence,AudioEngineRegion& hardware,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,
    AudioStreamDispatchSnapshot& state,bool pop_first,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!AudioResourceManagerAccess::ready(dispatcher)||!AudioResourceManagerAccess::ready(parameters)||!streamProfile.ready()||!progress.ready()||!AudioResourceManagerAccess::ready(profile)||
       !m.known||!m.returned||!m.published||m.source_allocation_failed||!s.known||!s.returned||
       !source_audio_stream_manager_coordinate(m.published_coordinate)||m.tail_generation!=s.tail_generation||
       !sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||sequence>UINT64_MAX-2304){
        error="Stream dispatcher requires current kind1 owners/source profiles/order";return false;
    }
    auto next=manager;auto nextServices=services;auto pool=hardware;auto& n=AudioResourceManagerAccess::state(next);Memory mem{n,&pool};
    const auto base=n.manager.coordinate,capacity=source_audio_command_capacity(n.published_coordinate);
    if(mem.read(base+0xc)!=0x4a2b4||mem.read(base+0x4c)!=1||mem.read(base+8)!=n.engine.coordinate||
       mem.read(base+0x38)!=capacity||n.commands.bytes.size()!=capacity*28||n.engine.coordinate!=s.engine.coordinate||
       n.engine.bytes!=s.engine.bytes||n.engine.known!=s.engine.known)
        throw std::logic_error("Stream dispatcher canonical callback/queue/engine differs");
    static constexpr std::array<std::uint32_t,11> handlers{{0x49f70,0x48348,0x4995c,0x49778,0x49d8c,0x497d4,0x48d28,0x48df4,0x48820,0x488c4,0x48a78}};
    // The existing dispatcher profile pins both128 source bytes and this44-byte table.
    state.known=true;state.handler_pending=state.callback_returned=state.native_limit_reached=false;
    state.manager=base;state.manager_generation=m.generation;state.services_generation=s.generation;
    for(unsigned calls=0;calls<32;++calls){
        if(!pop_first){
            const auto op=mem.read(base+0x3c,2);state.cached_opcode=op;
            bool parameter_returned=false;
            if(op==6||op==7||op==8||op==9||op==10){
                execute_stream_parameter(mem,pool,op);parameter_returned=true;++state.handlers_executed;
            }
            if(op==1){
                const auto member=mem.read(base+0x48);
                if(member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||std::uint64_t(member-n.logical_records.coordinate)+76>n.logical_records.bytes.size()||mem.read(member+8)!=base)throw std::logic_error("Stream release member outside current manager");
                if(mem.read(member+0x3a,1)){
                    const auto channels=mem.read(member+0x3e,1);if(channels>2)throw std::logic_error("Stream release exceeds mono/stereo ownership");
                    for(unsigned lane=0;lane<channels;++lane)source_audio_keyoff(mem,pool,member,mem.read(member+0x10+4*lane));
                    mem.write(member+0x3a,3,0x483bc,1);
                }
                mem.write(member+0x1c,(mem.read(member+0x1c)&~0x10u)|0x20u,0x483d0);
                if(mem.read(member+0x3a,1)){
                    mem.write(base+0x3c,3,0x483f4,2);AudioManagerQueueReceipt queued;
                    if(!enqueue_audio_manager_cached_command(profile,sequence++,0,next,queued,error))return false;
                }
                parameter_returned=true;++state.handlers_executed;
            }else if(op==3){
                AudioKind1StreamCompletionReceipt completed;
                if(!complete_audio_kind1_stream_source(parameters,profile,sequence++,mem.read(base+0x48),pool,next,nextServices,completed,error))return false;
                state.completions.push_back(std::move(completed));parameter_returned=true;++state.handlers_executed;
            }
            // These inline source handlers write the SAME engine through mem.
            // Keep its services view coherent before popping another command,
            // including when a resumed read selects a new start in this call.
            // Entry already proved exact engine identity and byte equality.
            if(op==1||op==6||op==7||op==8||op==9||op==10)
                AudioResourceManagerAccess::services(nextServices).engine=n.engine;
            if(op&&op<handlers.size()&&!parameter_returned){
                state.handler_pending=true;state.next_source_address=handlers[op];state.callback_delay=0;
                state.member=mem.read(base+0x48);
                n.last_sequence=sequence;state.last_sequence=sequence;
                manager=std::move(next);services=std::move(nextServices);hardware=std::move(pool);return true;
            }
            if(!op){
                AudioStreamTickReceipt tick;
                if(!tick_audio_stream_manager_impl(progress,profile,sequence,pool,next,nextServices,tick,error,
                    &parameters,&pool,&state.completions))return false;
                sequence=std::max(n.last_sequence,nextServices.snapshot().last_sequence)+1;++state.handlers_executed;
            }
        }
        pop_first=false;
        AudioManagerQueueReceipt popped;
        if(!pop_audio_manager_command(profile,sequence++,next,popped,error))return false;
        ++state.commands_popped;mem.write(base+0x60,popped.relative_delay,0x4a318);
        state.callback_delay=popped.relative_delay;state.cached_opcode=mem.read(base+0x3c,2);
        n.last_sequence=sequence;state.last_sequence=sequence;
        if(popped.relative_delay){
            state.callback_returned=true;state.next_source_address=0x4a32c;
            manager=std::move(next);services=std::move(nextServices);hardware=std::move(pool);return true;
        }
        ++sequence;
    }
    state.native_limit_reached=true;state.next_source_address=0x4a2d8;
    manager=std::move(next);services=std::move(nextServices);hardware=std::move(pool);return true;
}
}
bool begin_audio_stream_dispatch(const AudioKind1ColdDispatchProfile& dispatcher,const AudioManagerDispatchProfile& parameters,const AudioStreamStartProfile& streamProfile,const AudioStreamProgressProfile& progress,
    const AudioResourceManagerProfile& profile,std::uint64_t sequence,AudioEngineRegion& hardware,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamDispatch& out,std::string& error){
    if(out.snapshot().known){error="Stream dispatcher entry requires a fresh continuation";return false;}
    try{auto state=out.snapshot();
        if(!run_stream_dispatch(dispatcher,parameters,streamProfile,progress,profile,sequence,hardware,manager,services,state,false,error))return false;
        AudioResourceManagerAccess::stream_dispatch(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_stream_dispatch_after_start(const AudioKind1ColdDispatchProfile& dispatcher,const AudioManagerDispatchProfile& parameters,const AudioStreamStartProfile& streamProfile,const AudioStreamProgressProfile& progress,
    const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioStreamStart& child,
    AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,
    OwnedAudioStreamDispatch& out,std::string& error){
    const auto& before=out.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!before.known||!before.handler_pending||before.callback_returned||before.cached_opcode!=2||before.next_source_address!=0x4995c||
       !c.known||!c.returned||c.awaiting_read_scheduler||c.last_sequence<=before.last_sequence||
       c.manager_generation!=before.manager_generation||c.services_generation!=before.services_generation||
       m.generation!=before.manager_generation||s.generation!=before.services_generation||m.manager.coordinate!=before.manager||
       c.member!=before.member||(m.last_sequence<c.last_sequence&&m.last_sequence!=before.last_sequence)||m.engine.coordinate!=c.engine_after.coordinate||
       m.engine.bytes!=c.engine_after.bytes||m.engine.known!=c.engine_after.known||!sequence||sequence<=c.last_sequence){
        error="Stream callback pop requires SAME genuine returned4995C pending handler";return false;
    }
    try{auto state=before;auto nm=manager;auto ns=services;auto currentPool=hardware;auto copy=m;Memory mem{copy};
        if(mem.read(m.manager.coordinate+0x48)!=c.member||mem.read(c.member+8)!=m.manager.coordinate)
            throw std::logic_error("Stream callback returned member authority changed");
        if(m.last_sequence<c.last_sequence&&(mem.read(c.member+0x3a,1)!=2||mem.read(m.manager.coordinate+0x3c,2)!=2||c.acquired_channels))
            throw std::logic_error("Stream callback no-write child must be genuine already-playing early return");
        if(c.allocation_failed){
            if(!c.allocation_cleanup.known||c.allocation_cleanup.member!=c.member||c.allocation_cleanup.service!=c.service)
                throw std::logic_error("Failed stream start lost its genuine49778 completion receipt");
            state.completions.push_back(c.allocation_cleanup);
        }
        ++state.handlers_executed;
        if(!run_stream_dispatch(dispatcher,parameters,streamProfile,progress,profile,sequence,currentPool,nm,ns,state,true,error))return false;
        manager=std::move(nm);services=std::move(ns);hardware=std::move(currentPool);AudioResourceManagerAccess::stream_dispatch(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_stream_dispatch_after_read(const AudioKind1ColdDispatchProfile& dispatcher,const AudioManagerDispatchProfile& parameters,const AudioStreamStartProfile& streamProfile,const AudioStreamProgressProfile& progress,
    const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioStreamRead& child,
    AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamDispatch& out,std::string& error){
    const auto& before=out.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!before.known||!before.handler_pending||before.callback_returned||before.cached_opcode!=5||before.next_source_address!=0x497d4||
       !c.known||c.phase!=AudioStreamReadPhase::Complete||c.last_sequence<=before.last_sequence||c.bridge_sequence<=c.last_sequence||
       c.manager_generation!=before.manager_generation||c.services_generation!=before.services_generation||
       m.generation!=before.manager_generation||s.generation!=before.services_generation||c.manager!=before.manager||m.manager.coordinate!=before.manager||
       c.member!=before.member||m.last_sequence!=c.last_sequence||s.last_sequence!=c.last_sequence||!sequence||sequence<=c.bridge_sequence||
       m.engine.coordinate!=c.engine_after.coordinate||m.engine.bytes!=c.engine_after.bytes||m.engine.known!=c.engine_after.known){error="Stream callback pop requires SAME genuine returned/bridged497D4 handler5";return false;}
    try{auto state=before;auto nm=manager;auto ns=services;auto pool=hardware;auto copy=m;auto records=s.records;Memory mem{copy,&records};
        if(mem.read(m.manager.coordinate+0x3c,2)!=5||mem.read(m.manager.coordinate+0x48)!=c.member||mem.read(c.member+8)!=m.manager.coordinate||mem.read(c.member+0x18)!=c.service)
            throw std::logic_error("Stream returned read packet/member authority changed");
        ++state.handlers_executed;
        //4A308 ignores the child's volatile V0; only real47860's relative delay
        // controls4A318/4A424. No external raw handler return is accepted.
        if(!run_stream_dispatch(dispatcher,parameters,streamProfile,progress,profile,sequence,pool,nm,ns,state,true,error))return false;
        manager=std::move(nm);services=std::move(ns);hardware=std::move(pool);AudioResourceManagerAccess::stream_dispatch(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_stream_dispatch_after_activation(const AudioKind1ColdDispatchProfile& dispatcher,const AudioManagerDispatchProfile& parameters,const AudioStreamStartProfile& streamProfile,const AudioStreamProgressProfile& progress,
    const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioStreamActivation& child,
    AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamDispatch& out,std::string& error){
    const auto& before=out.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!before.known||!before.handler_pending||before.callback_returned||before.cached_opcode!=4||before.next_source_address!=0x49d8c||
       !c.known||!c.returned||!c.engine_reconciled||c.last_sequence<=before.last_sequence||c.manager_generation!=before.manager_generation||c.services_generation!=before.services_generation||
       m.generation!=before.manager_generation||s.generation!=before.services_generation||c.manager!=before.manager||m.manager.coordinate!=before.manager||c.member!=before.member||
       m.last_sequence!=c.last_sequence||s.last_sequence!=c.last_sequence||!sequence||sequence<=c.last_sequence||
       m.engine.coordinate!=c.engine_after.coordinate||m.engine.bytes!=c.engine_after.bytes||m.engine.known!=c.engine_after.known){error="Stream callback needs SAME actual returned/reconciled49D8C child";return false;}
    try{auto state=before;auto nm=manager;auto ns=services;auto pool=hardware;auto copy=m;auto records=s.records;Memory mem{copy,&records};
        if(mem.read(m.manager.coordinate+0x3c,2)!=4||mem.read(m.manager.coordinate+0x48)!=c.member||mem.read(c.member+8)!=m.manager.coordinate||mem.read(c.member+0x18)!=c.service)
            throw std::logic_error("Activation returned packet/member changed");
        ++state.handlers_executed;
        if(!run_stream_dispatch(dispatcher,parameters,streamProfile,progress,profile,sequence,pool,nm,ns,state,true,error))return false;
        manager=std::move(nm);services=std::move(ns);hardware=std::move(pool);AudioResourceManagerAccess::stream_dispatch(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool prepare_audio_stream_refill(const std::filesystem::path& gam,AudioStreamRefillProfile& out,std::string& error){
    std::ifstream file(gam,std::ios::binary);std::array<std::uint8_t,532> body{};
    if(!file||!file.seekg(0x49b78-0xf800)||!file.read(reinterpret_cast<char*>(body.data()),body.size())){error="Original49B78 source unavailable";return false;}
    std::uint64_t hash=14695981039346656037ull;for(auto b:body)hash=(hash^b)*1099511628211ull;
    if(hash!=0xc26e12bb05ae2f53ull){error="Original49B78 source fingerprint differs";return false;}
    AudioStreamRefillProfile next;next.ready_=true;out=next;error.clear();return true;
}
bool begin_audio_stream_refill(const AudioStreamRefillProfile& profile,std::uint64_t sequence,std::uint32_t member,
    bool globalBound,const OwnedAudioResourceManager& manager,const OwnedAudioStreamingServices& services,
    const OwnedAudioStreamQueue& queue,OwnedAudioStreamRefill& out,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!profile.ready()||out.snapshot().known||!m.known||!m.returned||!m.published||!source_audio_stream_manager_coordinate(m.published_coordinate)||
       !s.known||!s.returned||m.tail_generation!=s.tail_generation||m.engine.coordinate!=s.engine.coordinate||!sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||
       member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()){
        error="Refill needs actual current kind1 manager/member/services and fresh locals";return false;
    }
    try{
        auto n=m;auto records=s.records;Memory mem{n,&records};
        const std::array<const AudioEngineRegion*,4> owners{{&n.manager,&n.logical_records,&n.engine,&records}};
        for(const auto* region:owners){if(region->bytes.size()!=region->known.size())throw std::logic_error("Refill knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Refill knowledge mask invalid");}
        for(unsigned i=0;i<owners.size();++i)for(unsigned j=i+1;j<owners.size();++j){const auto& a=*owners[i];const auto& b=*owners[j];if(!a.bytes.empty()&&!b.bytes.empty()&&std::uint64_t(a.coordinate)<std::uint64_t(b.coordinate)+b.bytes.size()&&std::uint64_t(b.coordinate)<std::uint64_t(a.coordinate)+a.bytes.size())throw std::logic_error("Refill owned regions alias");}
        if(mem.read(m.manager.coordinate+0x4c)!=1||mem.read(member+8)!=m.manager.coordinate)throw std::logic_error("Refill member/kind owner differs");
        AudioStreamRefillSnapshot state;state.member=member;state.service=mem.read(member+0x18);
        if(state.service<records.coordinate||(state.service-records.coordinate)%104||std::uint64_t(state.service-records.coordinate)+104>records.bytes.size())throw std::logic_error("Refill service outside current owner");
        state.source_cursor=mem.read(state.service+0x2c);state.remaining=mem.read(state.service+0x30)&0xfffff800u;state.target_cursor=mem.read(state.service+0x38);
        state.known=true;state.global_engine_bound=globalBound;state.last_sequence=sequence;state.manager_generation=m.generation;state.services_generation=s.generation;state.queue_generation=queue.snapshot().generation;state.manager=m.manager.coordinate;state.engine=m.engine.coordinate;
        AudioResourceManagerAccess::refill(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool step_audio_stream_refill(const AudioStreamRefillProfile& profile,const AudioStreamEnqueueProfile& enqueueProfile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,OwnedAudioStreamQueue& queue,
    OwnedAudioStreamRefill& refill,AudioStreamRefillReceipt& out,std::string& error){
    const auto& before=refill.snapshot();const auto& m=manager.snapshot();const auto& s=services.snapshot();const auto& q=queue.snapshot();
    if(!profile.ready()||!before.known||before.phase==AudioStreamRefillPhase::Complete||!sequence||sequence<=before.last_sequence||sequence<=m.last_sequence||sequence<=s.last_sequence||
       (q.known&&sequence<=q.last_sequence)||m.generation!=before.manager_generation||s.generation!=before.services_generation||q.generation!=before.queue_generation||m.manager.coordinate!=before.manager||m.engine.coordinate!=before.engine){error="Refill continuation owner/generation/order differs";return false;}
    try{
        auto nextManager=manager;auto nextServices=services;auto nextQueue=queue;auto state=before;auto& n=AudioResourceManagerAccess::state(nextManager);auto& ns=AudioResourceManagerAccess::services(nextServices);Memory mem{n,&ns.records};AudioStreamRefillReceipt receipt;receipt.known=true;
        for(const auto* region:{&n.manager,&n.logical_records,&ns.records}){if(region->bytes.size()!=region->known.size())throw std::logic_error("Refill continuation knowledge extent differs");for(auto k:region->known)if(k>1)throw std::logic_error("Refill continuation knowledge mask invalid");}
        const auto signedDivide=[](std::uint32_t value,std::uint32_t divisor){if(!divisor)throw std::logic_error("Original49B78 signed DIV by zero");const auto v=value<0x80000000u?std::int64_t(value):std::int64_t(value)-0x100000000ll;return std::uint32_t(v/divisor);};
        if(state.phase==AudioStreamRefillPhase::AwaitSdk){
            if(q.pending_transfer){receipt.pending_sdk=true;receipt.source_pc=0x49cb4;out=receipt;return true;}
            if(!q.returned||!q.return_value_known||q.next_source_address||q.last_sequence<=state.last_sequence||q.engine.coordinate!=state.pending_engine.coordinate||q.engine.bytes.size()!=state.pending_engine.bytes.size()||q.engine.known.size()!=state.pending_engine.known.size()||q.ring.coordinate!=state.pending_ring.coordinate||q.ring.bytes!=state.pending_ring.bytes||q.ring.known!=state.pending_ring.known)throw std::logic_error("Refill SDK caller has not genuinely returned or ring changed");
            const auto loadCount=[](const AudioEngineRegion& region){std::uint32_t v=0;for(unsigned b=0;b<4;++b){if(region.known.at(0x30+b)!=1)throw std::logic_error("Refill SDK counter unknown");v|=std::uint32_t(region.bytes.at(0x30+b))<<(8*b);}return v;};
            const auto expected=loadCount(state.pending_engine)-1u;
            if(loadCount(q.engine)!=expected||q.return_value!=expected)throw std::logic_error("Refill SDK46ED4 critical-counter return differs");
            for(unsigned b=0;b<q.engine.bytes.size();++b)if((b<0x30||b>=0x34)&&(q.engine.bytes[b]!=state.pending_engine.bytes[b]||q.engine.known[b]!=state.pending_engine.known[b]))throw std::logic_error("Refill SDK intervening engine mutation unqualified");
            n.engine=ns.engine=q.engine;state.phase=AudioStreamRefillPhase::AfterCall;receipt.resumed_sdk=true;
        }
        for(unsigned transitions=0;transitions<8;++transitions){
            if(state.phase==AudioStreamRefillPhase::AfterCall){
                const auto channels=mem.read(state.member+0x3e,1);++state.lane;
                if(state.lane<channels)state.phase=AudioStreamRefillPhase::Call;
                else{
                    const auto buffer=mem.read(state.service+0x4c);if(!buffer)throw std::logic_error("Original49B78 source cursor DIVU by zero");
                    state.source_cursor=std::uint32_t(state.source_cursor+state.amount)%buffer;
                    const auto perChannel=channels?buffer/channels:0;if(!perChannel)throw std::logic_error("Original49B78 target cursor DIVU by zero");
                    const auto quotient=signedDivide(state.amount,channels);state.remaining-=state.amount;
                    state.target_cursor=std::uint32_t(state.target_cursor+quotient)%perChannel;state.phase=AudioStreamRefillPhase::Select;
                }
            }
            if(state.phase==AudioStreamRefillPhase::Select){
                if(!state.remaining)state.phase=AudioStreamRefillPhase::Finish;
                else{
                    const auto channels=mem.read(state.member+0x3e,1),buffer=mem.read(state.service+0x4c),available=mem.read(state.service+0x24);
                    auto amount=std::uint32_t(buffer-state.target_cursor*channels);if(available<amount)amount=available;
                    // Original SLTI is SIGNED here, unlike the surrounding unsigned min comparisons.
                    if(channels>=2&&!(amount&0x80000000u)&&amount>=0x801)amount=0x800;
                    if(state.remaining<amount)amount=state.remaining;
                    if(!amount)state.phase=AudioStreamRefillPhase::Finish;
                    else{
                        state.amount=amount;state.lane=0;
                        const auto currentAvailable=mem.read(state.service+0x24),free=mem.read(state.service+0x30);
                        mem.write(state.service+0x24,currentAvailable-amount,0x49c34);mem.write(state.service+0x30,free-amount,0x49c38);
                        if(!mem.read(state.member+0x3e,1))throw std::logic_error("Original49B78 zero channels after accounting");
                        state.phase=AudioStreamRefillPhase::Call;
                    }
                }
            }
            if(state.phase==AudioStreamRefillPhase::Call){
                const auto channels=mem.read(state.member+0x3e,1),length=signedDivide(state.amount,channels);
                const auto stride=mem.read(state.service+0x50),sourceBase=mem.read(state.service+0x54),targetBase=mem.read(state.service+0x58);
                if(mem.read(state.manager+8)!=state.engine||!q.known||q.engine.coordinate!=state.engine)throw std::logic_error("Refill46E14 engine/queue owner differs");
                AudioStreamEnqueueInput input;input.actual46E14_call_observed=true;input.current_global_engine_binding_observed=state.global_engine_bound;input.generation=q.generation;input.sequence=sequence;
                input.service_coordinate=state.service;const auto idAt=std::size_t(state.service-ns.records.coordinate)+0x5c;input.current_service_identity_known=true;
                for(unsigned b=0;b<4;++b){if(ns.records.known.at(idAt+b)!=1)input.current_service_identity_known=false;input.service_identity|=std::uint32_t(ns.records.bytes.at(idAt+b))<<(8*b);}
                input.source_coordinate=sourceBase+state.source_cursor+(state.lane<<10);input.spu_coordinate=targetBase+state.target_cursor+state.lane*stride;input.length=length;
                if(!enqueue_audio_stream(enqueueProfile,input,nextQueue,error))return false;
                state.call=input;++state.calls;receipt.call=input;receipt.call_submitted=true;receipt.pending_sdk=nextQueue.snapshot().pending_transfer;receipt.call_returned=nextQueue.snapshot().returned;receipt.raw_return=nextQueue.snapshot().return_value;receipt.source_pc=0x49cb4;
                n.engine=ns.engine=nextQueue.snapshot().engine;
                if(receipt.pending_sdk){state.phase=AudioStreamRefillPhase::AwaitSdk;state.pending_engine=nextQueue.snapshot().engine;state.pending_ring=nextQueue.snapshot().ring;}
                else state.phase=AudioStreamRefillPhase::AfterCall;
                state.last_sequence=sequence;n.last_sequence=ns.last_sequence=sequence;
                manager=std::move(nextManager);services=std::move(nextServices);queue=std::move(nextQueue);AudioResourceManagerAccess::refill(refill)=std::move(state);out=receipt;error.clear();return true;
            }
            if(state.phase==AudioStreamRefillPhase::Finish){
                mem.write(state.service+0x2c,state.source_cursor,0x49d58);mem.write(state.service+0x38,state.target_cursor,0x49d5c);
                state.phase=AudioStreamRefillPhase::Complete;state.last_sequence=sequence;n.last_sequence=ns.last_sequence=sequence;receipt.complete=true;receipt.source_pc=0x49d84;
                manager=std::move(nextManager);services=std::move(nextServices);queue=std::move(nextQueue);AudioResourceManagerAccess::refill(refill)=std::move(state);out=receipt;error.clear();return true;
            }
        }
        throw std::logic_error("Refill continuation phase invalid");
    }catch(const std::exception& e){error=e.what();return false;}
}
bool stop_audio_sample_member(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager& manager,AudioSampleMemberStopReceipt& out,std::string& error){
    const auto& m=manager.snapshot();
    const unsigned capacity=source_audio_command_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||!source_audio_manager_coordinate(m.published_coordinate)||
       m.commands.bytes.size()!=std::size_t(capacity)*28||member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||
       std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||!sequence||sequence<=m.last_sequence){
        error="Sample member stop requires SAME current manager 0/2 member/order";return false;}
    try{
        auto next=m;Memory mem{next};AudioSampleMemberStopReceipt result;result.known=true;result.member=member;
        if(mem.read(member+8)!=m.manager.coordinate){error="Sample member stop member/manager authority differs";return false;}
        const auto flags=mem.read(member+0x1c);result.flags_before=flags;
        if(!(flags&8)){result.inactive=true;out=result;error.clear();return true;}
        if(source_audio_stream_manager_coordinate(m.published_coordinate)&&mem.read(member+0x18)){error="Sample member stop on a stream member (+18 service): item 79 path";return false;}
        const auto group=mem.read(member+0x0c);
        if(group){const auto g10=mem.read(group+0x10);if(g10&&mem.read(g10+0x10)){result.deferred=true;out=result;error.clear();return true;}}
        if(flags&0x10){result.held=true;out=result;error.clear();return true;}
        if(mem.read(member+0x3a,1)){error="Sample member stop with a modelled state3A voice is not composed";return false;}
        const auto q=m.manager.coordinate+0x20;auto pending=mem.read(q+8);std::vector<bool> seen(capacity,false);
        for(unsigned visits=0;pending;++visits){
            if(visits>=capacity||pending<m.commands.coordinate||(pending-m.commands.coordinate)%28){error="Sample member stop pending queue outside owned records";return false;}
            const auto index=(pending-m.commands.coordinate)/28;
            if(index>=capacity||seen[index]){error="Sample member stop pending queue cycle";return false;}
            seen[index]=true;const auto following=mem.read(pending);
            if(mem.read(pending+0x18)==member){
                if(following)mem.write(following+8,mem.read(following+8)+mem.read(pending+8),0x47A28);
                mem.unlink(pending);mem.prepend(pending,q);
                const auto count=mem.read(q+0x10);if(!count){error="Sample member stop queue count underflow";return false;}
                mem.write(q+0x10,count-1,0x47A4C);++result.removed_commands;
            }
            pending=following;
        }
        if(flags&0x80)mem.write(next.engine.coordinate+0x90,mem.read(next.engine.coordinate+0x90)&0xfffffffbu,0x48500);
        mem.write(member+0x3a,0,0x48510,1);mem.write(member+0x1c,flags&0x9FFFFE05u,0x48518);
        result.applied=true;next.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(next);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Sample member stop allocation refused";return false;}catch(const std::logic_error& e){error=std::string("Sample member stop: ")+e.what();return false;}
}
bool drain_audio_manager_queue(const AudioResourceManagerProfile& profile,std::uint64_t sequence,OwnedAudioResourceManager& manager,std::int64_t& budget,
    AudioQueueDrainReceipt& out,std::string& error){
    const auto& m=manager.snapshot();
    const unsigned capacity=source_audio_command_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||!source_audio_manager_coordinate(m.published_coordinate)||
       m.commands.bytes.size()!=std::size_t(capacity)*28||!sequence||sequence<=m.last_sequence||budget<0){
        error="Queue drain requires SAME current manager 0/2 / order";return false;}
    try{
        auto next=m;Memory mem{next};AudioQueueDrainReceipt result;result.known=true;
        const auto q=m.manager.coordinate+0x20;
        for(unsigned visits=0;;++visits){
            const auto head=mem.read(q+8);
            if(!head){budget=0;break;}
            if(visits>=capacity||head<m.commands.coordinate||(head-m.commands.coordinate)%28||(head-m.commands.coordinate)/28>=capacity){error="Queue drain head outside owned records";return false;}
            const auto delay=mem.read(head+8);
            if(std::int64_t(delay)>budget)break;
            const auto op=mem.read(head+0x0c,2),member=mem.read(head+0x18);
            if(op!=1&&op!=2&&op!=4&&op!=8&&op!=9){result.blocked=true;result.blocked_opcode=op;break;}
            if(op==8||op==9){
                if(member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()){error="Queue drain op 8/9 member outside owned records";return false;}
                if(op==8)mem.write(member+0x24,mem.read(head+0x10),0x4884C);
                else mem.write(member+0x3b,mem.read(head+0x10)&0xffu,0x488EC,1);
            }
            budget-=std::int64_t(delay);
            mem.unlink(head);mem.prepend(head,q);
            const auto count=mem.read(q+0x10);if(!count){error="Queue drain count underflow";return false;}
            mem.write(q+0x10,count-1,0x478B8);
            ++result.popped;result.nodes.push_back(head);
        }
        if(result.popped){next.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(next);}
        out=std::move(result);error.clear();return true;
    }catch(const std::bad_alloc&){error="Queue drain allocation refused";return false;}catch(const std::logic_error& e){error=std::string("Queue drain: ")+e.what();return false;}
}
bool release_audio_sample_member(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    OwnedAudioResourceManager& manager,std::uint32_t& out_h40,std::string& error){
    const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||!source_audio_manager_coordinate(m.published_coordinate)||
       member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||
       std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||!sequence||sequence<=m.last_sequence){
        error="Sample member release requires SAME current manager 0/2 member/order";return false;}
    try{
        auto next=m;Memory mem{next};
        if(mem.read(member+8)!=m.manager.coordinate){error="Sample member release member/manager authority differs";return false;}
        if(mem.read(member+0x3a,1)){error="Sample member release with a modelled state3A voice is not composed";return false;}
        mem.write(member+0x1c,(mem.read(member+0x1c)&0xFFFFFFEFu)|0x20u,0x483D0);out_h40=mem.read(member+0x40,2);
        next.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Sample member release allocation refused";return false;}catch(const std::logic_error& e){error=std::string("Sample member release: ")+e.what();return false;}
}
bool pop_audio_manager_command(const AudioResourceManagerProfile& p,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,AudioManagerQueueReceipt& result,std::string& e){
    e.clear();const auto& m=manager.snapshot();
    const auto capacity=source_audio_command_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(p)||!m.known||!m.returned||m.source_allocation_failed||
       !source_audio_manager_coordinate(m.published_coordinate)||m.commands.bytes.size()!=capacity*28||!sequence||sequence<=m.last_sequence)
        return fail(e,"Manager queue pop requires genuine current selected manager/order");
    try {
        auto n=m;Memory mem{n};const auto q=n.manager.coordinate+0x20;
        AudioManagerQueueReceipt out;out.known=true;out.sequence=sequence;out.source_return_instruction=0x478DC;
        const auto node=mem.read(q+8);
        if(node){
            const auto count=mem.read(q+16);
            if(!count||count>capacity)return fail(e,"Manager queue underflow original nonreturning branch unqualified");
            mem.unlink(node);mem.copy16(n.manager.coordinate+0x3C,node+12);mem.prepend(node,q);
            out.found=true;out.node=node;out.relative_delay=mem.read(node+8);mem.write(q+16,count-1,0x478B8);
            for(unsigned i=0;i<16;++i){out.command.bytes[i]=n.manager.bytes[0x3C+i];out.command.known[i]=n.manager.known[0x3C+i];}
        }
        n.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(n);result=out;return true;
    }catch(const std::bad_alloc&){return fail(e,"Manager queue native pop allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}

// r607 item 120: source 4BB2C/4BD44 is manager-agnostic; manager 0 (0x78878, actor AF 0) is admitted like the scene manager.
bool enqueue_audio_sound_parameters(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    const NativeSoundDescriptorSelection& descriptor,const AudioSoundRequestCapture& request,OwnedAudioResourceManager& manager,
    AudioSoundParameterReceipt& out,std::string& error){
    const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!source_audio_manager_coordinate(m.published_coordinate)||member<m.logical_records.coordinate||
       (member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||
       m.scratch.coordinate!=0x79484||m.scratch.bytes.size()!=16||m.scratch.known.size()!=16||!sequence||sequence<=m.last_sequence||sequence>UINT64_MAX-3){error="Sound parameter producer needs current owned third member/scratch/order";return false;}
    try{
        auto next=manager;Memory mem{AudioResourceManagerAccess::state(next)};AudioSoundParameterReceipt result;
        const auto read=[&](unsigned at){std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(request.known[at+b]!=1)throw std::logic_error("Sound parameter consumed request word unknown");value|=std::uint32_t(request.bytes[at+b])<<(8*b);}return value;};
        if(mem.read(member+8)!=m.manager.coordinate||mem.read(member+0x44)!=descriptor.coordinate||!descriptor.coordinate){error="Sound parameter bound member/descriptor authority differs";return false;}
        const auto flags=read(0);mem.write(m.scratch.coordinate+12,member,0x4BD44);
        const auto emit=[&](unsigned opcode,std::uint32_t a,bool second,std::uint32_t c){
            auto& state=AudioResourceManagerAccess::state(next);Memory scratch{state};
            scratch.write(state.scratch.coordinate,opcode,opcode==9?0x4BD54:opcode==10?0x4BD98:0x4BE50,2);
            scratch.write(state.scratch.coordinate+4,a,opcode==9?0x4BD70:opcode==10?0x4BDC0:0x4BE5C);
            if(second)scratch.write(state.scratch.coordinate+8,c,0x4BDE8);
            NativeAudioCommandCapture capture;std::copy_n(state.scratch.bytes.begin(),16,capture.bytes.begin());std::copy_n(state.scratch.known.begin(),16,capture.known.begin());
            AudioManagerQueueReceipt receipt;
            if(!enqueue_audio_manager_command(profile,sequence+result.attempted,capture,0,next,receipt,error))return false;
            result.commands[result.attempted++]=receipt;if(receipt.queued)++result.queued;else ++result.dropped;return true;
        };
        if(flags&8){const auto volume=read(16);if(!emit(9,std::min(volume,128u),false,0))return false;}
        if(flags&2){const auto clamp=[](std::uint32_t bits){const auto signedValue=bits<0x80000000u?std::int64_t(bits):std::int64_t(bits)-0x100000000ll;return std::uint32_t(std::max<std::int64_t>(-128,std::min<std::int64_t>(127,signedValue)));};if(!emit(10,clamp(read(20)),true,clamp(read(24))))return false;}
        if(flags&4){
            if(descriptor.known[4]!=1||descriptor.known[5]!=1){error="Sound parameter descriptor pitch half unknown";return false;}
            const auto half=std::uint32_t(descriptor.bytes[4])|(std::uint32_t(descriptor.bytes[5])<<8);const auto signedHalf=half<32768?std::int32_t(half):std::int32_t(half)-65536;
            const auto baseRate=(std::uint32_t(signedHalf)*44100u)>>12;const auto rate=(read(28)*baseRate)>>12;
            if(!emit(8,rate,false,0))return false;
        }
        AudioResourceManagerAccess::state(next).last_sequence=sequence+result.attempted;
        manager=std::move(next);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Sound parameter command staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool enqueue_audio_sound_distance_transition(const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    std::uint32_t member,const AudioSoundRequestCapture& request,OwnedAudioResourceManager& manager,
    AudioManagerQueueReceipt& out,std::string& error){
    const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||
       !source_audio_manager_coordinate(m.published_coordinate)||!sequence||sequence<=m.last_sequence||
       member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||
       std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()){
        error="Sound distance transition requires current admitted member/order";return false;
    }
    try{
        auto next=manager;Memory mem{AudioResourceManagerAccess::state(next)};AudioManagerQueueReceipt receipt;
        if(mem.read(member+8)!=m.manager.coordinate||mem.read(m.scratch.coordinate+12)!=member)
            throw std::logic_error("Sound distance transition parameter scratch/member differs");
        std::uint32_t requestFlags=0;
        for(unsigned b=0;b<4;++b){if(request.known[b]!=1)throw std::logic_error("Sound distance request flags unknown");requestFlags|=std::uint32_t(request.bytes[b])<<(8*b);}
        const auto flags=mem.read(member+0x1c),sign=requestFlags&0x80000000u;
        if(sign!=(flags&0x80000000u)){
            mem.write(member+0x1c,flags&0x7fffffffu,0x4be8c);
            if(sign)mem.write(member+0x1c,(flags&0x7fffffffu)|sign,0x4be94);
            if(!mem.read(member+0x40,2)){
                mem.write(m.scratch.coordinate,12,0x4bea8,2);
                const auto& scratch=next.snapshot().scratch;NativeAudioCommandCapture command;
                std::copy_n(scratch.bytes.begin(),16,command.bytes.begin());std::copy_n(scratch.known.begin(),16,command.known.begin());
                if(!enqueue_audio_manager_command(profile,sequence,command,0,next,receipt,error))return false;
            }
        }
        AudioResourceManagerAccess::state(next).last_sequence=sequence;
        manager=std::move(next);out=std::move(receipt);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool apply_audio_sound_start(const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioBankGroup& group,
    std::uint32_t member,const AudioSoundRequestCapture& request,OwnedAudioResourceManager& manager,AudioSoundStartReceipt& out,std::string& error){
    const auto& m=manager.snapshot();const auto& g=group.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!source_audio_manager_coordinate(m.published_coordinate)||!g.known||!g.allocated||g.manager_generation!=m.generation||
       member<m.logical_records.coordinate||(member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||
       !sequence||sequence<=m.last_sequence){error="Sound start tail requires SAME admitted bound group/member";return false;}
    try{
        auto next=manager;Memory mem{AudioResourceManagerAccess::state(next)};std::uint32_t flags=0;
        for(unsigned b=0;b<4;++b){if(request.known[b]!=1)throw std::logic_error("Sound start flags unknown");flags|=std::uint32_t(request.bytes[b])<<(8*b);}
        if(request.known[14]!=1||request.known[15]!=1){error="Sound start channel selector unknown";return false;}
        if(mem.read(member+8)!=m.manager.coordinate||mem.read(member+12)!=g.root_coordinate||!mem.read(member+0x44)){error="Sound start bound member authority differs";return false;}
        AudioSoundStartReceipt result;result.member_return=member;
        const auto selector=std::uint32_t(request.bytes[14])|(std::uint32_t(request.bytes[15])<<8);result.opcode=selector==65535?13:2;
        if(flags&0x20){mem.write(member+0x1c,mem.read(member+0x1c)|0x80,0x4BF9C);mem.write(m.engine.coordinate+0x90,mem.read(m.engine.coordinate+0x90)|4,0x4BFAC);}
        if(flags&0x40000000u)mem.write(member+0x1c,mem.read(member+0x1c)|0x40000000u,0x4BFD0);
        if(flags&0x20000000u)mem.write(member+0x1c,mem.read(member+0x1c)|0x20000000u,0x4BFF4);
        mem.write(member+0x1c,mem.read(member+0x1c)|8,0x4C010);mem.write(m.scratch.coordinate,result.opcode,0x4C014,2);mem.write(m.scratch.coordinate+12,member,0x4C018);
        const auto& scratch=next.snapshot().scratch;NativeAudioCommandCapture capture;
        std::copy_n(scratch.bytes.begin(),16,capture.bytes.begin());std::copy_n(scratch.known.begin(),16,capture.known.begin());
        if(!enqueue_audio_manager_command(profile,sequence,capture,0,next,result.queue,error))return false;
        manager=std::move(next);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Sound start tail storage refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool admit_audio_sound_parameters(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    const AudioSoundRequestCapture& request,OwnedAudioResourceManager& manager,OwnedAudioStreamingServices& services,
    AudioSoundAdmissionReceipt& out,std::string& error){
    const auto& m=manager.snapshot();const auto& s=services.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!s.known||!source_audio_manager_coordinate(m.published_coordinate)||
       m.engine.coordinate!=s.engine.coordinate||m.tail_generation!=s.tail_generation||member<m.logical_records.coordinate||
       (member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||
       !sequence||sequence<=m.last_sequence||sequence<=s.last_sequence){error="Sound admission requires SAME current member/services/order";return false;}
    try{
        auto next=m;auto ns=s;Memory mem{next,&ns.records};AudioSoundAdmissionReceipt result;result.known=true;result.admitted=true;
        if(mem.read(member+8)!=m.manager.coordinate){error="Sound admission member owner differs";return false;}
        if(!(mem.read(member+0x1c)&8)){
            std::uint32_t flags=0;for(unsigned b=0;b<4;++b){if(request.known[b]!=1)throw std::logic_error("Sound admission request flags unknown");flags|=std::uint32_t(request.bytes[b])<<(8*b);}
            if((flags&0x80000000u)&&mem.read(member+0x40,2)==1){
                result.admitted=false;
                if(mem.read(m.manager.coordinate+0x4c)==1){
                    const auto service=mem.read(member+0x18);result.service=service;
                    if(service){
                        if(service<ns.records.coordinate||(service-ns.records.coordinate)%104||std::uint64_t(service-ns.records.coordinate)+104>ns.records.bytes.size()){error="Sound admission service lifetime/boundary differs";return false;}
                        const auto command=mem.read(service);
                        // Literal4724C: mode !=1 and NULL skip command dereference.
                        if(mem.read(next.engine.coordinate+0x9c)==1&&command){
                            const auto first=next.engine.coordinate+0xdc;
                            if(command<first||(command-first)%36||(command-first)/36>=3){error="Sound close command outside SAME source rows";return false;}
                            mem.write(command+4,0,0x4726C);mem.write(command+0x20,0,0x47270);
                        }
                        mem.write(service+8,0,0x4BD34);mem.write(service,0,0x4BD38);mem.write(member+0x18,0,0x4BD40);result.closed=true;
                    }
                }
            }
        }
        next.last_sequence=ns.last_sequence=sequence;ns.engine=next.engine;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::services(services)=std::move(ns);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Sound admission staging allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_sound_early(const AudioResourceManagerProfile& profile,std::uint64_t sequence,std::uint32_t member,
    const AudioSoundRequestCapture& request,const NativeSoundDescriptorSelection& selected,OwnedAudioResourceManager& manager,
    AudioSoundEarlyReceipt& out,std::string& error){
    const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!source_audio_manager_coordinate(m.published_coordinate)||member<m.logical_records.coordinate||
       (member-m.logical_records.coordinate)%76||std::uint64_t(member-m.logical_records.coordinate)+76>m.logical_records.bytes.size()||!sequence||sequence<=m.last_sequence){error="Early sound request requires actual owned member/order";return false;}
    try{
        auto next=manager;Memory mem{AudioResourceManagerAccess::state(next)};AudioSoundEarlyReceipt result;result.known=true;
        const auto read=[&](unsigned at){std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(request.known[at+b]!=1)throw std::logic_error("Early sound consumed request word unknown");value|=std::uint32_t(request.bytes[at+b])<<(8*b);}return value;};
        if(mem.read(member+8)!=m.manager.coordinate){error="Early sound member authority differs";return false;}
        const auto flags=read(0);
        if(!(flags&1)){result.descriptor=mem.read(member+0x44);result.source_failed=!result.descriptor;}
        else{
            result.descriptor=selected.coordinate;
            if(!result.descriptor){result.source_failed=true;}
            else{
                result.offset=flags&0x10?read(40):0;
                mem.write(member+0x48,result.offset,flags&0x10?0x4BC80:0x4BC84);
                if(mem.read(member+0x1c)&8){if(mem.read(m.manager.coordinate+0x4c)==1)result.source_failed=true;}
                else result.needs_bind=true;
            }
        }
        AudioResourceManagerAccess::state(next).last_sequence=sequence;manager=std::move(next);out=result;error.clear();return true;
    }catch(const std::bad_alloc&){error="Early sound request allocation refused";return false;}catch(const std::logic_error& e){error=e.what();return false;}
}

bool enqueue_audio_menu_sound(const AudioResourceManagerProfile& profile,std::uint64_t sequence,const OwnedAudioMenuBank& menu,
    const OwnedAudioBankHeaders& headers,const OwnedAudioBankUploadEntry& upload,const OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& services,OwnedAudioResourceManager& manager,AudioSoundRequestCapture& request,
    AudioMenuSoundReceipt& out,std::string& error){
    const auto& m=menu.snapshot();const auto& u=upload.snapshot();const auto& ms=manager.snapshot();const auto& ts=tail.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||out.known||!m.known||!m.loader_returned||!m.heap_rewound||!m.group_root||
       !u.known||u.index!=0||u.count!=3||!u.table_mutated||!u.postwait_finished||!u.event_delivered||
       u.prefix_generation!=m.generation||u.headers_generation!=headers.snapshot().generation||u.heap_generation!=m.heap_generation||
       !ms.known||!ms.returned||!ms.published||ms.published_coordinate!=0x78878||!ts.known||ms.tail_generation!=ts.generation||
       ms.engine.coordinate!=ts.engine.coordinate||ms.engine.bytes!=ts.engine.bytes||ms.engine.known!=ts.engine.known||
       services.snapshot().engine.bytes!=ts.engine.bytes||services.snapshot().engine.known!=ts.engine.known||
       !sequence||sequence<=ms.last_sequence||sequence<=services.snapshot().last_sequence||sequence<=m.last_sequence||sequence>UINT64_MAX-32){error="Menu request requires actual completed bank0/shared current manager and ordered source owners";return false;}
    try{
        const auto read=[&](unsigned at,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(request.known.at(at+b)!=1)throw std::logic_error("Menu source request field unknown");value|=std::uint32_t(request.bytes.at(at+b))<<(8*b);}return value;};
        if(read(0,4)!=9||read(8,4)!=m.group_root||read(4,4)!=headers.snapshot().headers[0].coordinate||read(14,2)!=65535u||read(16,4)!=127){error="Menu source packet must retain flags9/header0/shared root/channelFFFF/volume127";return false;}
        auto next=manager;auto ns=services;auto packet=request;AudioMenuSoundReceipt result;OwnedAudioBankGroup group;
        if(!adopt_audio_live_group(profile,next,m.generation,m.group_root,group,error))return false;
        AudioGroupChannelSelection channel;if(!select_audio_group_channel(profile,sequence++,tail,group,next,channel,error))return false;
        result.channel=channel.raw_return&65535u;
        result.channel_selection_writes=std::uint32_t(next.snapshot().writes.size()-ms.writes.size());
        for(unsigned b=0;b<2;++b){packet.bytes[14+b]=std::uint8_t(result.channel>>(8*b));packet.known[14+b]=1;}
        result.request_writes.push_back({0x4CD84,0x7B5CE,result.channel,2});
        const auto signedChannel=std::int16_t(result.channel);std::uint32_t member=0;
        if(!resolve_audio_group_member_at_root(profile,next,m.group_root,signedChannel,member,error))return false;
        result.member=member;
        if(member){
            NativeSoundDescriptorSelection descriptor;
            if(!select_native_menu_sound_descriptor(headers.snapshot(),m,std::int16_t(read(12,2)),descriptor,error))return false;
            AudioSoundEarlyReceipt early;if(!prepare_audio_sound_early(profile,sequence++,member,packet,descriptor,next,early,error))return false;
            if(!early.source_failed){
                if(early.needs_bind){
                    auto& state=AudioResourceManagerAccess::state(next);Memory mem{state};
                    if(descriptor.stride!=20||mem.read(state.manager.coordinate+0x4C)!=0||mem.read(member+8)!=state.manager.coordinate||
                       mem.read(member+12)!=m.group_root)throw std::logic_error("Menu kind0 selected member/root binding differs");
                    bind_kind0_descriptor_stores(mem,member,descriptor);state.last_sequence=sequence++;
                }
                AudioSoundAdmissionReceipt admission;
                if(!admit_audio_sound_parameters(profile,sequence++,member,packet,next,ns,admission,error))return false;
                if(admission.admitted){
                    if(!enqueue_audio_sound_parameters(profile,sequence,member,descriptor,packet,next,result.parameters,error))return false;
                    sequence=next.snapshot().last_sequence+1;
                    if(!apply_audio_sound_start(profile,sequence++,group,member,packet,next,result.start,error))return false;
                    result.raw_return=signedChannel;
                }else result.source_refused=true;
            }else result.source_refused=true;
        }else result.source_refused=true;
        result.known=true;result.last_sequence=std::max(next.snapshot().last_sequence,ns.snapshot().last_sequence);
        manager=std::move(next);services=std::move(ns);request=packet;out=std::move(result);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool prepare_audio_bank_request(const std::filesystem::path& gam,AudioBankRequestProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);std::array<unsigned char,1304> bytes{};
    if(!file){return fail(error,"Original bank request source unavailable");}
    file.seekg(0x4BB2C-0xF800);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    if(file.gcount()!=std::streamsize(bytes.size()))return fail(error,"Original bank request source span truncated");
    std::uint64_t hash=14695981039346656037ull;for(auto b:bytes){hash^=b;hash*=1099511628211ull;}
    if(hash!=16138262469343106007ull)return fail(error,"Original bank request source span differs");
    profile.ready_=true;return true;
}
bool execute_audio_source_bank_request(const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    const NativeSoundDescriptorSelection& descriptor,const AudioEngineRegion& metadata,AudioSoundRequestCapture& request,const OwnedAudioServiceTail& tail,
    OwnedAudioStreamingServices& services,OwnedAudioResourceManager& manager,const OwnedAudioBankGroup& group,
    AudioSourceBankRequestReceipt& out,std::string& error){
    const auto& before=manager.snapshot();const auto& gs=group.snapshot();const auto& ts=tail.snapshot();const auto& ss=services.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||out.known||!before.known||!before.returned||!before.published||before.published_coordinate!=0x78878||
       !gs.known||!gs.allocated||gs.manager_generation!=before.generation||!ts.known||!ss.known||before.tail_generation!=ts.generation||
       before.engine.coordinate!=ts.engine.coordinate||before.engine.bytes!=ts.engine.bytes||before.engine.known!=ts.engine.known||
       ss.engine.coordinate!=ts.engine.coordinate||ss.engine.bytes!=ts.engine.bytes||ss.engine.known!=ts.engine.known||
       !sequence||sequence<=before.last_sequence||sequence<=gs.last_sequence||sequence<=ss.last_sequence||sequence<=ts.last_sequence||sequence>UINT64_MAX-64){
        error="Source bank request needs current same-owner kind0 group/tail/services/order";return false;
    }
    try{
        auto next=manager;auto nextServices=services;auto packet=request;AudioSourceBankRequestReceipt result;
        const auto read=[&](unsigned at,unsigned width){std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(packet.known.at(at+b)!=1)throw std::logic_error("Source bank request consumed unknown field");value|=std::uint32_t(packet.bytes.at(at+b))<<(8*b);}return value;};
        const auto flags=read(0,4);
        if(!(flags&1u)||(flags&~0x8000001fu)||read(8,4)!=gs.root_coordinate)throw std::logic_error("Source bank start requires actual indexed root and D0/DE descriptor flags");
        if(descriptor.coordinate&&descriptor.stride!=20)throw std::logic_error("Source bank descriptor is not retained sample20");
        {auto copy=before;Memory mem{copy};if(mem.read(before.manager.coordinate+0x4c)!=0)throw std::logic_error("Source bank request manager kind differs");}
        result.channel=read(14,2);
        if(result.channel==65535u){
            AudioGroupChannelSelection selected;if(!select_audio_group_channel(profile,sequence++,tail,group,next,selected,error))return false;
            result.channel=selected.raw_return&65535u;
            for(unsigned b=0;b<2;++b){packet.bytes[14+b]=std::uint8_t(result.channel>>(8*b));packet.known[14+b]=1;}
        }
        if(!resolve_audio_group_member_at_root(profile,next,gs.root_coordinate,std::int16_t(result.channel),result.member,error))return false;
        if(result.member){
            AudioSoundEarlyReceipt early;if(!prepare_audio_sound_early(profile,sequence++,result.member,packet,descriptor,next,early,error))return false;
            if(!early.source_failed){
                if(early.needs_bind){
                    auto& state=AudioResourceManagerAccess::state(next);Memory mem{state};
                    if(!descriptor.coordinate||descriptor.stride!=20||mem.read(result.member+8)!=state.manager.coordinate||mem.read(result.member+12)!=gs.root_coordinate)
                        throw std::logic_error("Source bank descriptor binding lost actual member/root");
                    bind_kind0_descriptor_stores(mem,result.member,descriptor);state.last_sequence=sequence++;
                }
                // Active kind0 starts can retain their previous descriptor:
                //4BC98 skips4B56C even when the new request selected another
                // sample. Parameters use the ACTUAL member+44 binding.
                auto boundDescriptor=descriptor;
                {auto copy=next.snapshot();Memory mem{copy};const auto coordinate=mem.read(result.member+0x44);
                 if(coordinate!=boundDescriptor.coordinate){
                    if(!coordinate||metadata.bytes.size()!=metadata.known.size()||coordinate<metadata.coordinate||std::uint64_t(coordinate-metadata.coordinate)+20>metadata.bytes.size())
                        throw std::logic_error("Source bank retained descriptor outside current metadata");
                    boundDescriptor={};boundDescriptor.coordinate=coordinate;boundDescriptor.stride=20;
                    const auto at=std::size_t(coordinate-metadata.coordinate);
                    std::copy_n(metadata.bytes.begin()+at,20,boundDescriptor.bytes.begin());std::copy_n(metadata.known.begin()+at,20,boundDescriptor.known.begin());
                 }}
                AudioSoundAdmissionReceipt admitted;
                if(!admit_audio_sound_parameters(profile,sequence++,result.member,packet,next,nextServices,admitted,error))return false;
                if(admitted.admitted){
                    if(!enqueue_audio_sound_parameters(profile,sequence,result.member,boundDescriptor,packet,next,result.parameters,error))return false;
                    sequence=next.snapshot().last_sequence+1;
                    if(!apply_audio_sound_start(profile,sequence++,group,result.member,packet,next,result.start,error))return false;
                    result.raw_return=std::int16_t(result.channel);
                }else result.source_refused=true;
            }else result.source_refused=true;
        }else result.source_refused=true;
        result.known=true;result.last_sequence=std::max(next.snapshot().last_sequence,nextServices.snapshot().last_sequence);
        manager=std::move(next);services=std::move(nextServices);request=packet;out=std::move(result);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool execute_first_audio_bank_request(const AudioBankRequestProfile& rp,const AudioResourceManagerProfile& p,std::uint64_t sequence,
    const NativeAudioBankRequest& request,const OwnedAudioBankLoadPrefix& prefix,const OwnedAudioBankHeaders& headers,
    const OwnedAudioSampleBackend& backend,const OwnedAudioBankUploadEntry& upload,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioResourceManager& manager,OwnedAudioBankGroup& owner,AudioBankRequestReceipt& result,std::string& error){
    error.clear();const auto& original=manager.snapshot();const auto& group=owner.snapshot();
    if(!AudioResourceManagerAccess::ready(rp)||!AudioResourceManagerAccess::ready(p)||request.bank<1||request.bank>2||
       !(request.flags&1)||!group.known||!group.allocated||group.sample_bound||group.requested_channels!=1||
       group.completed_channels!=1||group.manager_generation!=original.generation||!sequence||
       sequence<=original.last_sequence||sequence<=group.last_sequence||sequence>std::numeric_limits<std::uint64_t>::max()-8)
        return fail(error,"Bank request requires original source profile and fresh own kind0 channel0 adaptation");
    try {
        const auto& f=prefix.snapshot();const auto& hs=headers.snapshot();const auto& upload_state=upload.snapshot();const auto& ts=tail.snapshot();
        if(!original.known||!original.returned||original.source_allocation_failed||original.published_coordinate!=0x78878||
           !f.known||!f.heap_rewind_performed||!hs.known||!backend.snapshot().known||!upload_state.known||
           upload_state.index!=request.bank||!upload_state.table_mutated||!upload_state.postwait_finished||!upload_state.event_delivered||
           upload_state.prefix_generation!=f.generation||upload_state.headers_generation!=hs.generation||!ts.known||
           original.tail_generation!=ts.generation||original.engine.coordinate!=ts.engine.coordinate||
           sequence<=f.last_sequence||sequence<=hs.last_sequence||sequence<=backend.snapshot().last_sequence||sequence<=ts.last_sequence||
           !services.snapshot().known||sequence<=services.snapshot().last_sequence||services.snapshot().engine.coordinate!=ts.engine.coordinate||
           services.snapshot().engine.bytes!=ts.engine.bytes||services.snapshot().engine.known!=ts.engine.known)
            return fail(error,"Bank request current completed bank/header/tail admission differs");
        const auto& header=hs.headers[request.bank];
        if(header.bytes.size()!=16||header.known.size()!=16||header.coordinate!=upload_state.header_coordinate)
            return fail(error,"Bank request current own header extent differs");
        std::uint32_t count=0;
        for(unsigned i=0;i<4;++i){if(!header.known[i])return fail(error,"Bank request header count unknown");count|=std::uint32_t(header.bytes[i])<<(8*i);}
        if(count!=f.original_layout.banks[request.bank-1].count||count!=upload_state.count)
            return fail(error,"Bank request current count differs from owned completed upload");
        auto membership=original;Memory membership_memory{membership};
        const auto root=group.root_coordinate;
        if(membership_memory.read(original.manager.coordinate+0x4C)!=0||membership_memory.read(original.manager.coordinate+8)!=ts.engine.coordinate||
           membership_memory.read(original.manager.coordinate+0x18)!=root||membership_memory.read(root+8)!=original.manager.coordinate||
           membership_memory.read(root+12)!=root||membership_memory.read(root+0x38,2)||membership_memory.read(root+0x3A,1)||membership_memory.read(root+0x1C))
            return fail(error,"Bank request fresh own manager/group/channel membership differs");
        if(std::uint32_t(std::int32_t(request.sample_index))>=count){
            AudioBankRequestReceipt refused;refused.known=true;refused.source_refused=true;
            membership.last_sequence=sequence;auto next_group=group;next_group.last_sequence=sequence;
            AudioResourceManagerAccess::state(manager)=std::move(membership);AudioResourceManagerAccess::group(owner)=next_group;
            result=refused;return true; // Original 4BC10/4BC50/4BC5C return0, no frame or binding effects.
        }
        // Validation branch never publishes source effects. The actual branch
        // below writes frame48 BEFORE binding, matching 4BC84/4BCBC order.
        auto checked_manager=manager;auto checked_group=owner;
        if(!bind_audio_bank_group_sample(p,sequence,request.bank,request.sample_index,prefix,headers,backend,upload,tail,
              checked_manager,checked_group,error))return false;
        auto next=manager;auto next_group=owner;auto next_tail=tail;auto next_services=services;AudioBankRequestReceipt receipt;receipt.known=true;
        const auto logical=group.root_coordinate;
        {Memory memory{AudioResourceManagerAccess::state(next)};
         memory.write(logical+0x48,(request.flags&0x10)?request.frame:0,(request.flags&0x10)?0x4BC80:0x4BC84);}
        if(!bind_audio_bank_group_sample(p,sequence,request.bank,request.sample_index,prefix,headers,backend,upload,tail,next,next_group,error))return false;
        auto write=[&](std::uint32_t address,std::uint32_t value,std::uint32_t pc,unsigned width=4){Memory{AudioResourceManagerAccess::state(next)}.write(address,value,pc,width);};
        auto read=[&](std::uint32_t address){return Memory{AudioResourceManagerAccess::state(next)}.read(address);};
        auto half=[&](std::uint32_t address){return Memory{AudioResourceManagerAccess::state(next)}.read(address,2);};
        auto enqueue=[&](){
            const auto& scratch=next.snapshot().scratch;NativeAudioCommandCapture capture;
            for(unsigned i=0;i<16;++i){capture.bytes[i]=scratch.bytes[i];capture.known[i]=scratch.known[i];}
            AudioManagerQueueReceipt command;
            if(!enqueue_audio_manager_command(p,++sequence,capture,0,next,command,error))return false;
            receipt.attempted_opcodes[receipt.attempts]=std::uint16_t(capture.bytes[0])|(std::uint16_t(capture.bytes[1])<<8);
            receipt.commands[receipt.attempts++]=command;if(command.queued)++receipt.enqueued;else ++receipt.dropped;
            return true;
        };
        if((request.flags&0x80000000u)&&half(logical+0x40)==1){
            // Original finite kind0 distance failure after frame/binding;
            // retain source effects and group, not an atomic fake success.
            receipt.source_refused=true;
        }else{
            const auto scratch=next.snapshot().scratch.coordinate;
            write(scratch+12,logical,0x4BD44);
            if(request.flags&8){
                write(scratch,9,0x4BD54,2);write(scratch+4,std::min(request.volume,128u),0x4BD70);
                if(!enqueue())return false;
            }
            if(request.flags&2){
                auto clamp=[](std::int32_t v){return std::uint32_t(std::max(-128,std::min(v,127)));};
                write(scratch,10,0x4BD98,2);write(scratch+4,clamp(request.pan_left),0x4BDC0);
                write(scratch+8,clamp(request.pan_right),0x4BDE8);if(!enqueue())return false;
            }
            if(request.flags&4){
                const auto descriptor=next_group.snapshot().descriptor_coordinate;
                const auto offset=std::size_t(descriptor-prefix.snapshot().chunk.coordinate)+4;
                const auto& bytes=prefix.snapshot().chunk.bytes;
                const auto raw=std::uint32_t(bytes[offset])|(std::uint32_t(bytes[offset+1])<<8);
                const auto signed_raw=raw<0x8000?std::int32_t(raw):std::int32_t(raw)-65536;
                const auto nominal=std::uint32_t(signed_raw*44100)>>12;
                const auto frequency=std::uint32_t(std::uint64_t(nominal)*request.pitch_factor)>>12;
                write(scratch,8,0x4BE50,2);write(scratch+4,frequency,0x4BE5C);if(!enqueue())return false;
            }
            const auto flags=read(logical+0x1C),sign=request.flags&0x80000000u;
            if(sign!=(flags&0x80000000u)){
                write(logical+0x1C,flags&0x7FFFFFFFu,0x4BE8C);
                if(sign)write(logical+0x1C,(flags&0x7FFFFFFFu)|sign,0x4BE94);
                if(!half(logical+0x40)){write(scratch,12,0x4BEA8,2);if(!enqueue())return false;}
            }
            receipt.apply_return=1u<<(half(logical+0x38)&31);
            if(request.flags&0x20){
                write(logical+0x1C,read(logical+0x1C)|0x80,0x4BF9C);
                write(next.snapshot().engine.coordinate+0x90,read(next.snapshot().engine.coordinate+0x90)|4,0x4BFAC);
            }
            if(request.flags&0x40000000u)write(logical+0x1C,read(logical+0x1C)|0x40000000u,0x4BFD0);
            if(request.flags&0x20000000u)write(logical+0x1C,read(logical+0x1C)|0x20000000u,0x4BFF4);
            write(logical+0x1C,read(logical+0x1C)|8,0x4C010);
            write(scratch,2,0x4C014,2);write(scratch+12,logical,0x4C018);if(!enqueue())return false;
            receipt.raw_return=logical;
        }
        if(request.flags&0x20){
            AudioResourceManagerAccess::tail(next_tail).engine=next.snapshot().engine;
            AudioResourceManagerAccess::tail(next_tail).last_sequence=next.snapshot().last_sequence;
            AudioResourceManagerAccess::services(next_services).engine=next.snapshot().engine;
            AudioResourceManagerAccess::services(next_services).last_sequence=next.snapshot().last_sequence;
        }
        AudioResourceManagerAccess::group(next_group).last_sequence=next.snapshot().last_sequence;
        AudioResourceManagerAccess::state(manager)=std::move(AudioResourceManagerAccess::state(next));
        AudioResourceManagerAccess::group(owner)=AudioResourceManagerAccess::group(next_group);
        AudioResourceManagerAccess::tail(tail)=std::move(AudioResourceManagerAccess::tail(next_tail));
        AudioResourceManagerAccess::services(services)=std::move(AudioResourceManagerAccess::services(next_services));
        result=receipt;error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Native original request allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

namespace {
bool enqueue_audio_manager_cached_command(const AudioResourceManagerProfile& p,std::uint64_t sequence,
    std::uint32_t delay,OwnedAudioResourceManager& manager,
    AudioManagerQueueReceipt& result,std::string& e){
    e.clear();const auto& m=manager.snapshot();const auto capacity=source_audio_command_capacity(m.published_coordinate);
    if(!AudioResourceManagerAccess::ready(p)||!m.known||!m.returned||m.source_allocation_failed||
       !capacity||m.commands.bytes.size()!=capacity*28||m.scratch.coordinate!=0x79484||m.scratch.bytes.size()!=16||
       !sequence||sequence<=m.last_sequence)return fail(e,"Manager cached queue requires genuine source owner/capacity/order");
    try {
        auto n=m;Memory mem{n};const auto q=n.manager.coordinate+0x20;
        if(mem.read(q+24)!=capacity||mem.read(q+16)>capacity||mem.read(q+20)>capacity)return fail(e,"Manager queue current capacity/count differs");
        AudioManagerQueueReceipt out;out.known=true;out.sequence=sequence;out.source_return_instruction=0x479BC;
        const auto node=mem.read(q);
        if(node){
            mem.unlink(node);mem.copy16(node+12,n.manager.coordinate+0x3C);
            const auto signed_value=[](std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;};
            std::uint32_t previous=q+8;unsigned visited=0;
            for(;;){
                const auto current=mem.read(previous);
                if(!current){mem.write(node+8,delay,0x47948);break;}
                if(++visited>capacity)return fail(e,"Manager queue current pending list cycle differs");
                const auto old=mem.read(current+8);
                if(signed_value(delay)<signed_value(old)){
                    mem.write(node+8,delay,0x47960);mem.write(current+8,old-delay,0x47974);break;
                }
                delay-=old;previous=current;
            }
            const auto count=mem.read(q+16)+1,highwater=mem.read(q+20);
            mem.write(q+16,count,0x47998);if(signed_value(highwater)<signed_value(count))mem.write(q+20,count,0x4799C);
            mem.prepend(node,previous);out.queued=true;out.node=node;out.relative_delay=delay;for(unsigned i=0;i<16;++i){out.command.bytes[i]=n.manager.bytes[0x3C+i];out.command.known[i]=n.manager.known[0x3C+i];}
        }
        n.last_sequence=sequence;AudioResourceManagerAccess::state(manager)=std::move(n);result=out;return true;
    }catch(const std::bad_alloc&){return fail(e,"Manager queue native enqueue allocation refused");}
    catch(const std::logic_error& x){e=x.what();return false;}
}

}
bool prepare_audio_manager_dispatch(const std::filesystem::path& gam,AudioManagerDispatchProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original manager dispatcher source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};
    const Span spans[]={{0x4c458-0xf800,152,12899507178850633811ull},{0x4c514-0xf800,28,12692971261758130927ull},{0x4c770-0xf800,92,6092035178141924021ull},{0x4c810-0xf800,32,7272936558302062674ull},{232760,628,1088556096094145921ull},{235200,236,11556269913614307403ull},{249516,152,249825712014784607ull},{243492,432,2601615508506251815ull},{234792,408,2470224173264820491ull},{231808,72,8624921392998063474ull},{237432,92,2853030809173587609ull},{227916,48,11335330317891954324ull},{232264,264,11142028368077832869ull},{231632,88,498861563330900385ull},{231928,48,7658565372480904230ull},{232224,40,3930883349765762808ull},{233504,164,1733060569676565994ull},{233668,436,5758129882509102472ull},{237304,128,2126984522943189997ull},{377104,68,4787542484750268509ull},{233388,116,7716426842368096078ull},{232528,232,3842112670966957683ull},{229828,180,8248898933023771212ull},{231400,164,8742752024744390287ull},{229196,132,14293339476973741115ull},{236868,208,15385343981596582943ull},{236180,40,16280020316905196442ull},{237076,220,3216244964807591571ull},{236220,200,15952676790365364052ull},{234104,688,3777897835138187941ull},{237296,8,6381643345684475716ull},{236420,448,6189164982708328317ull},{235436,744,4980321830132722442ull},{430036,148,15197719113165943162ull},{231208,192,5501465158829166296ull},{231564,68,11234791514410004617ull},{231880,296,18346767308367784150ull}};
    std::array<unsigned char,744> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original manager dispatcher source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned i=0;i<span.size;++i){hash^=bytes[i];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original manager dispatcher source or table differs");
    }
    file.seekg(0x787d4-0xf800);file.read(reinterpret_cast<char*>(bytes.data()),148);
    for(unsigned i=0;i<37;++i){std::uint32_t value=0;for(unsigned j=0;j<4;++j)value|=std::uint32_t(bytes[4*i+j])<<(8*j);profile.repeat_pitch_[i]=value;}
    profile.ready_=true;return true;
}
// Original48348: stop one cached bank member, then retain the source's
// delayed completion packet. No physical channel is detached here.
static bool release_audio_bank_member(const AudioResourceManagerProfile& profile,std::uint64_t& sequence,
    OwnedAudioResourceManager& manager,AudioEngineRegion* physical,std::uint32_t logical,std::string& error){
    auto& n=AudioResourceManagerAccess::state(manager);Memory memory{n,physical};const auto base=n.manager.coordinate;
    if(logical<n.logical_records.coordinate||(logical-n.logical_records.coordinate)%76||
       std::uint64_t(logical-n.logical_records.coordinate)+76>n.logical_records.bytes.size()||memory.read(logical+8)!=base)
        return fail(error,"Release queued member outside current manager");
    if(memory.read(logical+0x3a,1)){
        const auto channels=memory.read(logical+0x3e,1);
        if(channels>2)return fail(error,"Release channel count exceeds owned physical slots");
        for(unsigned lane=0;lane<channels;++lane){const auto voice=memory.read(logical+0x10+4*lane);if(!voice)continue;
            if(!physical)return fail(error,"Active bank release needs current physical owner");
            source_audio_keyoff(memory,*physical,logical,voice);
        }
        memory.write(logical+0x3a,3,0x483bc,1);
    }
    memory.write(logical+0x1c,(memory.read(logical+0x1c)&~0x10u)|0x20u,0x483d0);
    if(!memory.read(logical+0x40,2)){
        memory.write(base+0x3c,4,0x4841c,2);AudioManagerQueueReceipt queued;
        if(!enqueue_audio_manager_cached_command(profile,sequence++,memory.read(base+0x58),manager,queued,error))return false;
    }
    return true;
}
// Original479C4: delete commands owned by this member, preserving each
// removed node's relative time in its successor before returning it to free.
static void remove_audio_bank_member_commands(Memory& memory,std::uint32_t member){
    const auto& n=memory.n;const auto q=n.manager.coordinate+0x20;auto pending=memory.read(q+8);std::array<bool,512> seen{};
    for(unsigned visits=0;pending;++visits){
        if(visits>=512||pending<n.commands.coordinate||(pending-n.commands.coordinate)%28)
            throw std::logic_error("Group stop pending queue outside owned records");
        const auto index=(pending-n.commands.coordinate)/28;
        if(index>=seen.size()||seen[index])throw std::logic_error("Group stop pending queue cycle");
        seen[index]=true;const auto following=memory.read(pending);
        if(memory.read(pending+0x18)==member){
            if(following)memory.write(following+8,memory.read(following+8)+memory.read(pending+8),0x47a28);
            memory.unlink(pending);memory.prepend(pending,q);
            const auto count=memory.read(q+0x10);if(!count)throw std::logic_error("Group stop pending count underflow");
            memory.write(q+0x10,count-1,0x47a4c);
        }
        pending=following;
    }
}
// Original48450. Queue deletion precedes even the inactive-state early return.
// Active channels move to the source inactive list, retaining their genuine
// native release tails through the same detach provenance used by48EC0.
static void cleanup_audio_bank_member(Memory& memory,AudioEngineRegion* physical,
    std::uint32_t member,std::vector<AudioBankToggleDetach>& detached){
    const auto& n=memory.n;const auto base=n.manager.coordinate,engine=n.engine.coordinate;
    if(member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||
       std::uint64_t(member-n.logical_records.coordinate)+76>n.logical_records.bytes.size()||memory.read(member+8)!=base)
        throw std::logic_error("Immediate bank cleanup lost current logical owner");
    remove_audio_bank_member_commands(memory,member);
    const auto state=memory.read(member+0x3a,1);if(!state)return;
    const auto channels=memory.read(member+0x3e,1);
    if(channels>2)throw std::logic_error("Immediate bank cleanup exceeds mono/stereo slots");
    std::vector<AudioBankToggleDetach> events;
    for(unsigned lane=0;lane<channels;++lane){const auto voice=memory.read(member+0x10+4*lane);if(!voice)continue;
        if(!physical||physical->bytes.size()!=24*84||physical->known.size()!=physical->bytes.size()||
           voice<physical->coordinate||(voice-physical->coordinate)%84||std::uint64_t(voice-physical->coordinate)+84>physical->bytes.size()||memory.read(voice+8)!=member)
            throw std::logic_error("Immediate bank cleanup lost physical backlink");
        AudioBankToggleDetach event;event.logical=member;event.physical=voice;event.source_state=memory.read(voice+0x10);event.keyoff_queued=state==2;
        if(state==2)event.pending_keyon=(memory.read(engine+0x24)&memory.read(voice+0x14))!=0;
        events.push_back(event);
    }
    if(state==2)for(unsigned lane=0;lane<channels;++lane){const auto voice=memory.read(member+0x10+4*lane);
        if(voice)source_audio_keyoff(memory,*physical,member,voice);
    }
    for(unsigned lane=0;lane<channels;++lane){const auto slot=member+0x10+4*lane,voice=memory.read(slot);if(!voice)continue;
        memory.write(engine+0x20,memory.read(engine+0x20)&~memory.read(voice+0x14),0x48044);
        memory.unlink(voice);memory.prepend(voice,engine+0x10);memory.write(slot,0,0x48054);
    }
    if(memory.read(member+0x1c)&0x80u)memory.write(engine+0x90,memory.read(engine+0x90)&~4u,0x48500);
    const auto flags=memory.read(member+0x1c);
    memory.write(member+0x3a,0,0x48510,1);memory.write(member+0x1c,flags&0x9ffffe05u,0x48518);
    detached.insert(detached.end(),events.begin(),events.end());
}
// Original49544/492BC/49614 group packet continuations. Group+0C identifies each
// member; source+3D bounds matching members, not arbitrary list visits.
static bool execute_audio_bank_group_cycle(const AudioManagerDispatchProfile& source,const AudioResourceManagerProfile& profile,
    std::uint64_t sequence,OwnedAudioResourceManager& manager,AudioEngineRegion* physical,
    const AudioEngineRegion* metadata,AudioManagerDispatchReceipt& result,std::string& error){
    const auto& old=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(source)||!AudioResourceManagerAccess::ready(profile)||!old.known||!old.returned||
       old.published_coordinate!=0x78878||!sequence||sequence<=old.last_sequence||sequence>UINT64_MAX-260)
        return fail(error,"Group cycle needs qualified source manager and ordered sequence");
    try{auto next=manager;AudioEngineRegion pool;if(physical)pool=*physical;
        AudioEngineRegion retained;if(metadata)retained=*metadata;
        Memory mem{AudioResourceManagerAccess::state(next),physical?&pool:nullptr,metadata?&retained:nullptr};
        const auto base=next.snapshot().manager.coordinate,opcode=mem.read(base+0x3c,2),group=mem.read(base+0x48);
        if((opcode!=13&&opcode!=14&&opcode!=15)||mem.read(base+0x4c)||mem.read(base+0xc)!=0x496f8)
            return fail(error,"Group cycle requires actual kind0 cached13/14/15 packet");
        AudioManagerDispatchReceipt receipt;receipt.known=true;receipt.cached_opcode=opcode;
        auto member=mem.read(base+0x18);unsigned matched=0;std::array<bool,128> seen{};
        for(unsigned visits=0;member;++visits){
            const auto& records=next.snapshot().logical_records;
            if(visits>=128||member<records.coordinate||(member-records.coordinate)%76||
               std::uint64_t(member-records.coordinate)+76>records.bytes.size())
                return fail(error,"Group cycle busy list outside owned logical records");
            const auto index=(member-records.coordinate)/76;
            if(index>=seen.size()||seen[index]||mem.read(member+8)!=base)return fail(error,"Group cycle list cycle or manager mismatch");
            seen[index]=true;
            if(mem.read(member+0xc)==group){
                if(opcode==14){
                    remove_audio_bank_member_commands(mem,member);
                    mem.write(base+0x48,member,0x49324);
                    if(!release_audio_bank_member(profile,sequence,next,physical?&pool:nullptr,member,error))return false;
                    mem.write(base+0x3c,4,0x4932c,2);AudioManagerQueueReceipt queued;
                    if(!enqueue_audio_manager_cached_command(profile,sequence++,mem.read(base+0x58),next,queued,error))return false;
                }else if(opcode==13){
                    const auto descriptor=mem.read(member+0x18);
                    if(descriptor&&!(mem.read(descriptor+2,2)&0x10u)){
                        mem.write(base+0x48,member,0x495a0);mem.write(base+0x3c,16,0x495a4,2);
                        AudioManagerQueueReceipt queued;
                        if(!enqueue_audio_manager_cached_command(profile,sequence++,mem.read(base+0x58),next,queued,error))return false;
                    }
                }else{
                    const auto first=mem.read(member+0x10);
                    if(first){
                        if(!physical||first<pool.coordinate||(first-pool.coordinate)%84||std::uint64_t(first-pool.coordinate)+84>pool.bytes.size())
                            return fail(error,"Group cycle physical member outside current pool");
                        if(!mem.read(first+0x10)&&mem.read(member+0x3a,1)){
                            const auto channels=mem.read(member+0x3e,1);if(channels>2)return fail(error,"Group cycle channel count exceeds source slots");
                            for(unsigned lane=0;lane<channels;++lane){const auto slot=member+0x10+4*lane,voice=mem.read(slot);if(!voice)continue;
                                if(voice<pool.coordinate||(voice-pool.coordinate)%84||std::uint64_t(voice-pool.coordinate)+84>pool.bytes.size()||mem.read(voice+8)!=member)
                                    return fail(error,"Group cycle physical backlink differs");
                                AudioBankCompletionEvent event;event.logical=member;event.physical=voice;event.previous_envelope=mem.read(voice+0x10);event.detached=true;
                                mem.write(next.snapshot().engine.coordinate+0x20,mem.read(next.snapshot().engine.coordinate+0x20)&~mem.read(voice+0x14),0x48044);
                                mem.unlink(voice);mem.prepend(voice,next.snapshot().engine.coordinate+0x10);mem.write(slot,0,0x48054);
                                receipt.completion_events.push_back(event);
                            }
                            mem.write(member+0x3a,0,0x49698,1);
                        }
                    }
                }
                ++matched;if(matched==mem.read(member+0x3d,1))break;
            }
            member=mem.read(member);
        }
        if(opcode==13){mem.write(base+0x48,group,0x495dc);mem.write(base+0x3c,15,0x495e0,2);}
        if(opcode!=14){AudioManagerQueueReceipt queued;
            if(!enqueue_audio_manager_cached_command(profile,sequence++,mem.read(base+0x58),next,queued,error))return false;}
        AudioResourceManagerAccess::state(next).last_sequence=sequence;
        manager=std::move(next);if(physical)*physical=std::move(pool);result=std::move(receipt);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool execute_audio_bank_toggle(const AudioManagerDispatchProfile& profile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,AudioEngineRegion& physical,AudioBankToggleReceipt& out,std::string& error){
    const auto& old=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!old.known||!old.returned||old.published_coordinate!=0x78878||
       !sequence||sequence<=old.last_sequence){error="Bank toggle requires actual current source manager/order";return false;}
    try{auto next=manager;auto pool=physical;Memory memory{AudioResourceManagerAccess::state(next),&pool};
        const auto base=next.snapshot().manager.coordinate,logical=memory.read(base+0x48);const auto& records=next.snapshot().logical_records;
        if(memory.read(base+0x3C,2)!=12||memory.read(base+0x4C)||logical<records.coordinate||
           (logical-records.coordinate)%76||std::uint64_t(logical-records.coordinate)+76>records.bytes.size()||memory.read(logical+8)!=base)
            throw std::logic_error("Bank toggle current packet/member differs");
        AudioBankToggleReceipt result;result.known=true;const auto flags=memory.read(logical+0x1C);
        if((flags&0x20u)||!(flags&8u))result.skipped=true;
        else{const auto state=memory.read(logical+0x3A,1);
            if(state==3)result.skipped=true;
            else if(flags&0x10u){memory.write(logical+0x1C,flags&~0x10u,0x48F1C);result.needs_start=true;}
            else{
                const auto channels=memory.read(logical+0x3E,1);if(channels>2)throw std::logic_error("Bank toggle exceeds actual two physical slots");
                if(state==2)for(unsigned lane=0;lane<channels;++lane)source_audio_keyoff(memory,pool,logical,memory.read(logical+0x10+4*lane));
                for(unsigned lane=0;lane<channels;++lane){const auto slot=logical+0x10+4*lane,voice=memory.read(slot);if(!voice)continue;
                    if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||voice<pool.coordinate||
                       (voice-pool.coordinate)%84||std::uint64_t(voice-pool.coordinate)+84>pool.bytes.size()||memory.read(voice+8)!=logical)
                        throw std::logic_error("Bank toggle lost actual physical backlink");
                    AudioBankToggleDetach event;event.logical=logical;event.physical=voice;event.source_state=memory.read(voice+0x10);event.keyoff_queued=state==2;
                    // KEYOFF already cleared any pending KEYON. Retain its
                    // genuine pre-call bit from the immutable source preimage.
                    auto preimage=old;Memory prior{preimage,&physical};
                    event.pending_keyon=(prior.read(old.engine.coordinate+0x24)&memory.read(voice+0x14))!=0;
                    memory.write(next.snapshot().engine.coordinate+0x20,memory.read(next.snapshot().engine.coordinate+0x20)&~memory.read(voice+0x14),0x48044);
                    memory.unlink(voice);memory.prepend(voice,next.snapshot().engine.coordinate+0x10);memory.write(slot,0,0x48054);
                    result.detached.push_back(event);
                }
                memory.write(logical+0x3A,0,0x48F84,1);memory.write(logical+0x1C,memory.read(logical+0x1C)|0x10u,0x48F8C);
            }
        }
        AudioResourceManagerAccess::state(next).last_sequence=sequence;
        manager=std::move(next);physical=std::move(pool);out=std::move(result);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
// Original49384 and48FAC/4907C/49158. Platform rand consumes the SAME process
// owner as scripts/menu, under the caller's private transaction. Retail BIOS
// startup seed/order remains the existing explicit native platform policy.
static bool repeat_audio_bank_member(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& resource,
    std::uint64_t& sequence,OwnedAudioResourceManager& manager,AudioEngineRegion& pool,
    const AudioEngineRegion* metadata,OwnedProcessFrameBudget* process,AudioManagerDispatchReceipt& receipt,std::string& error){
    auto& n=AudioResourceManagerAccess::state(manager);Memory mem{n,&pool};
    const auto base=n.manager.coordinate,engine=n.engine.coordinate,member=mem.read(base+0x48);
    if(member<n.logical_records.coordinate||(member-n.logical_records.coordinate)%76||
       std::uint64_t(member-n.logical_records.coordinate)+76>n.logical_records.bytes.size()||mem.read(member+8)!=base)
        throw std::logic_error("Bank repeat requires current cached logical owner");
    const auto raw=[&](std::uint32_t at,unsigned width){
        if(!metadata||metadata->bytes.size()!=metadata->known.size()||at<metadata->coordinate||std::uint64_t(at-metadata->coordinate)+width>metadata->bytes.size())
            throw std::logic_error("Bank repeat metadata outside retained source bytes");
        std::uint32_t value=0;for(unsigned i=0;i<width;++i){const auto offset=at-metadata->coordinate+i;
            if(!metadata->known[offset])throw std::logic_error("Bank repeat consumed metadata unknown");
            value|=std::uint32_t(metadata->bytes[offset])<<(8*i);
        }return value;
    };
    const auto draw=[&](){std::uint32_t value=0;
        if(!process||!next_process_native_random(process->snapshot().process_id,*process,value))
            throw std::logic_error("Bank repeat rand needs current initialized shared process owner");
        return value;
    };
    const auto signed32=[](std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;};
    const auto signed16=[](std::uint32_t v){return v<0x8000u?v:v|0xffff0000u;};
    const auto descriptor=mem.read(member+0x44);
    const auto delay=[&](){
        const auto parameters=mem.read(member+0x18);std::uint32_t offset=0;
        if(parameters){const auto range=raw(parameters+12,4),first=range>>16,span=(range&65535u)-first;
            if(raw(parameters+2,2)&8u)offset=span?first+draw()%span:first;else offset=span;
        }
        auto duration=std::uint32_t(raw(descriptor,4)*1000u);const auto frequency=mem.read(member+0x24);
        if(frequency)duration/=frequency;
        return offset+duration;
    };
    if(mem.read(member+0x1c)&2u){
        auto interval=delay();if(!interval)interval=mem.read(base+0x58);
        AudioManagerQueueReceipt queued;return enqueue_audio_manager_cached_command(resource,sequence++,interval,manager,queued,error);
    }
    if(!mem.read(member+0x3a,1)){
        // Exact47F28 lane0 allocation, including failed allocator stores.
        mem.copy_byte_to_self(member+0x3c,0x47f54);mem.write(member+0x3a,0,0x47f58,1);mem.write(member+0x10,0,0x47f5c);
        auto selected=mem.read(engine+8);if(!selected)selected=mem.read(engine+0x10);
        if(!selected){cleanup_audio_bank_member(mem,&pool,member,receipt.toggle_detached);return true;}
        if(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||selected<pool.coordinate||(selected-pool.coordinate)%84||std::uint64_t(selected-pool.coordinate)+84>pool.bytes.size())
            throw std::logic_error("Bank repeat allocation selected foreign physical node");
        mem.unlink(selected);mem.prepend(selected,engine+0x18);mem.write(selected+8,member,0x47fa4);
        mem.write(member+0x10,selected,0x47fa8);mem.write(selected+0x10,0xffffffffu,0x47fb0);
        mem.write(engine+0x20,mem.read(engine+0x20)|mem.read(selected+0x14),0x47fc4);mem.write(member+0x3a,2,0x4942c,1);
    }
    const auto physical=mem.read(member+0x10),parameters=mem.read(member+0x18);
    if(parameters){
        const auto first=raw(parameters+5,1),span=raw(parameters+4,1)-first;
        const auto volume=(raw(parameters+2,2)&1u)?(span?first+draw()%span:first):span;
        const auto packed=raw(parameters+4,4),panFirst=packed>>24,panSpan=((packed>>16)&255u)-panFirst;
        const auto pan=(raw(parameters+2,2)&2u)?(panSpan?panFirst+draw()%panSpan:panFirst):panSpan;
        const auto fixed=std::uint32_t(volume*127u)>>8;
        if(pan<128){mem.write(member+0x28,fixed,0x4923c);mem.write(member+0x2c,std::uint32_t(volume*pan)>>8,0x49270);}
        else{mem.write(member+0x28,std::uint32_t(volume*(255u-pan))>>8,0x49260);mem.write(member+0x2c,fixed,0x49270);}
    }
    std::uint32_t semitone=0xffffffe8u;
    if(parameters){const auto first=signed16(raw(parameters+10,2)),span=signed16(raw(parameters+8,2))-first;
        if(raw(parameters+2,2)&4u)semitone=span?first+std::uint32_t(std::int64_t(draw())%signed32(span)):first;
        else semitone=span;
    }
    const auto index=signed32(semitone+24u);const auto pitchIndex=index<0?0u:index<37?unsigned(index):36u;
    mem.write(member+0x20,AudioResourceManagerAccess::repeat_pitch(profile)[pitchIndex],0x4913c);
    auto interval=mem.read(member+0x40,2)==1?delay():1000u;if(!interval)interval=mem.read(base+0x58);
    if(mem.read(member+0x40,2)==1){AudioManagerQueueReceipt queued;if(!enqueue_audio_manager_cached_command(resource,sequence++,interval,manager,queued,error))return false;}
    mem.write(base+0x40,mem.read(member+0x3b,1),0x494a4);execute_stream_parameter(mem,pool,9,metadata);
    mem.write(base+0x40,mem.read(member+0x24),0x494b8);execute_stream_parameter(mem,pool,8,metadata);
    const auto checkedPhysical=[&](){if(physical&&(pool.bytes.size()!=24*84||pool.known.size()!=pool.bytes.size()||physical<pool.coordinate||
        (physical-pool.coordinate)%84||std::uint64_t(physical-pool.coordinate)+84>pool.bytes.size()||mem.read(physical+8)!=member))
            throw std::logic_error("Bank repeat KEYON lost physical owner");};checkedPhysical();
    const auto loopAddress=mem.read(member+0x40,2)==1?0x1000u:raw(descriptor+0x10,4);
    if(physical&&mem.read(physical+0x34)!=loopAddress){const auto dirty=mem.read(physical+0x18);mem.write(physical+0x34,loopAddress,0x48214);mem.write(physical+0x18,dirty|0x10000u,0x4821c);}
    const auto startAddress=raw(descriptor+0x10,4);
    if(physical&&mem.read(physical+0x30)!=startAddress){const auto dirty=mem.read(physical+0x18);mem.write(physical+0x30,startAddress,0x481e4);mem.write(physical+0x18,dirty|0x80u,0x481ec);}
    const auto adsr1=raw(descriptor+12,2),adsr2=raw(descriptor+14,2);
    if(physical){
        if(mem.read(physical+0x4e,2)!=adsr1){const auto dirty=mem.read(physical+0x18);mem.write(physical+0x4e,adsr1,0x48248,2);mem.write(physical+0x18,dirty|0x20000u,0x48250);}
        if(mem.read(physical+0x50,2)!=adsr2){const auto dirty=mem.read(physical+0x18);mem.write(physical+0x50,adsr2,0x48268,2);mem.write(physical+0x18,dirty|0x40000u,0x48270);}
    }
    const auto reverb=mem.read(member+0x42,2);
    if(mem.read(engine+0x80)&&physical){const auto mask=mem.read(physical+0x14),old=mem.read(engine+0x2c);
        if(reverb){if(!(old&mask))mem.write(engine+0x2c,old|0x80000000u|mask,0x482c0);}
        else if(old&mask)mem.write(engine+0x2c,(old&~mask)|0x80000000u,0x482e4);
    }
    if(physical){mem.write(physical+0x10,1,0x48094);const auto mask=mem.read(physical+0x14),keyoff=mem.read(engine+0x28);
        if(keyoff&mask)mem.write(engine+0x28,keyoff&~mask,0x480b4);
        mem.write(engine+0x24,mem.read(engine+0x24)|mask,0x480c4);
    }
    return true;
}
bool dispatch_audio_manager_prefix(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& p,std::uint64_t sequence,
    const OwnedAudioBankGroup& /*group*/,OwnedAudioResourceManager& manager,AudioManagerDispatchReceipt& result,std::string& error,AudioEngineRegion* current_physical_pool,const AudioEngineRegion* bank_descriptors,OwnedProcessFrameBudget* current_process){
    error.clear();const auto& original=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!AudioResourceManagerAccess::ready(p)||!original.known||!original.returned||
       original.source_allocation_failed||original.published_coordinate!=0x78878||!sequence||sequence<=original.last_sequence||
       sequence>std::numeric_limits<std::uint64_t>::max()-1024)
        return fail(error,"Native dispatcher needs genuine current first manager/source profile/order");
    try {
        auto next=manager;OwnedProcessFrameBudget process;if(current_process)process=*current_process;AudioManagerDispatchReceipt receipt;receipt.known=true;
        AudioEngineRegion pool;if(current_physical_pool)pool=*current_physical_pool;
        const std::uint32_t targets[]={0x48320,0x48348,0x48538,0x48450,0x487ac,0x496f0,0x48d28,0x48df4,0x48820,0x488c4,0x48a78,0x496f0,0x48ec0,0x49544,0x492bc,0x49614,0x49384};
        for(unsigned step=0;step<512;++step){
            Memory memory{AudioResourceManagerAccess::state(next),current_physical_pool?&pool:nullptr};const auto base=next.snapshot().manager.coordinate;
            if(memory.read(base+0x4C)!=0||memory.read(base+0x0C)!=0x496F8)return fail(error,"Native dispatcher current kind0 callback differs");
            const auto opcode=memory.read(base+0x3C,2);receipt.cached_opcode=opcode;
            if(opcode<17){
                if(opcode==0){
                    const auto delay=memory.read(base+0x58);AudioManagerQueueReceipt queued;
                    if(!enqueue_audio_manager_cached_command(p,sequence++,delay,next,queued,error))return false;
                    ++receipt.handlers_executed;
                }else if(opcode==1&&current_physical_pool){
                    const auto logical=memory.read(base+0x48);
                    if(!release_audio_bank_member(p,sequence,next,&pool,logical,error))return false;
                    ++receipt.handlers_executed;
                }else if(opcode==2){
                    const auto logical=memory.read(base+0x48);const auto& records=next.snapshot().logical_records;
                    if(logical<records.coordinate||(logical-records.coordinate)%76||std::uint64_t(logical-records.coordinate)+76>records.bytes.size()||memory.read(logical+8)!=base)
                        return fail(error,"Bank start packet has no actual logical owner");
                    //48570..48578: a toggled-off member returns BEFORE acquire,
                    // gain/rate and KEYON. It still consumes the real packet.
                    if(memory.read(logical+0x1C)&0x10u)++receipt.handlers_executed;
                    else{receipt.handler_pending=true;receipt.next_handler=0x48538;break;}
                }else if(opcode==16&&current_physical_pool){
                    if(!repeat_audio_bank_member(profile,p,sequence,next,pool,bank_descriptors,current_process?&process:nullptr,receipt,error))return false;
                    ++receipt.handlers_executed;
                }else if(opcode==3){
                    cleanup_audio_bank_member(memory,current_physical_pool?&pool:nullptr,memory.read(base+0x48),receipt.toggle_detached);
                    ++receipt.handlers_executed;
                }else if(opcode==5||opcode==11){
                    // Both table entries select the original496F0 JR RA/NOP.
                    ++receipt.handlers_executed;
                }else if(opcode==13||opcode==14||opcode==15){
                    AudioManagerDispatchReceipt cycle;
                    if(!execute_audio_bank_group_cycle(profile,p,sequence,next,current_physical_pool?&pool:nullptr,bank_descriptors,cycle,error))return false;
                    sequence=next.snapshot().last_sequence+1;
                    receipt.completion_events.insert(receipt.completion_events.end(),cycle.completion_events.begin(),cycle.completion_events.end());
                    ++receipt.handlers_executed;
                }else if(opcode==12&&current_physical_pool){
                    AudioBankToggleReceipt toggled;
                    if(!execute_audio_bank_toggle(profile,sequence++,next,pool,toggled,error))return false;
                    receipt.toggle_detached.insert(receipt.toggle_detached.end(),toggled.detached.begin(),toggled.detached.end());
                    if(toggled.needs_start){receipt.handler_pending=true;receipt.next_handler=0x48538;break;}
                    ++receipt.handlers_executed;
                }else if(opcode==6||opcode==7){
                    if(!current_physical_pool){receipt.handler_pending=true;receipt.next_handler=targets[opcode];break;}
                    execute_stream_parameter(memory,pool,opcode,bank_descriptors);++receipt.handlers_executed;
                }else if(opcode==8||opcode==9||opcode==10){
                    const auto logical=memory.read(base+0x48);const auto& records=next.snapshot().logical_records;
                    //48820/488C4 consume this cached packet's member, not the
                    // native startup preview's one group. Inactive parameter
                    // stores need no group/header/physical capability.
                    if(logical<records.coordinate||(logical-records.coordinate)%76||
                       std::uint64_t(logical-records.coordinate)+76>records.bytes.size()||memory.read(logical+8)!=base)
                        return fail(error,"Native dispatcher parameter target outside current logical owner");
                    const bool active=memory.read(logical+0x3A,1)!=0;
                    const bool physicalNeeded=active&&(opcode==9||(opcode==10?memory.read(logical+0x3e,1)!=0:!(memory.read(logical+0x1C)&2u)));
                    if(physicalNeeded&&(!current_physical_pool||((opcode==9||opcode==10)&&!bank_descriptors))){receipt.handler_pending=true;receipt.next_handler=targets[opcode];break;}
                    execute_stream_parameter(memory,pool,opcode,bank_descriptors);
                    ++receipt.handlers_executed;
                }else if(opcode==4&&current_physical_pool){
                    const auto logical=memory.read(base+0x48);const auto& records=next.snapshot().logical_records;
                    //487AC releases the queued member's current source binding;
                    // it does not use the startup preview's last bank group.
                    const auto node=[&](std::uint32_t address){return address>=records.coordinate&&(address-records.coordinate)%76==0&&std::uint64_t(address-records.coordinate)+76<=records.bytes.size();};
                    if(!node(logical))return fail(error,"Completion queued member outside owned records");
                    // A queued487AC may outlive4B0D4/4B158 group removal too.
                    // It consumes this packet's member, not old+C/+38/+3D.
                    if(memory.read(logical+8)!=base||memory.read(logical+0x3E,1)!=1||pool.bytes.size()!=24*84||pool.known.size()!=24*84)
                        return fail(error,"Completion handler needs owned queued mono member/current physical pool");
                    AudioBankCompletionEvent event;event.logical=logical;event.physical=memory.read(logical+0x10);
                    if(event.physical){
                        if(event.physical<pool.coordinate||(event.physical-pool.coordinate)%84||(event.physical-pool.coordinate)/84>=24)
                            return fail(error,"Completion physical member outside owned pool");
                        if(memory.read(event.physical+8)!=logical)return fail(error,"Completion physical/logical backlink differs");
                        event.previous_envelope=memory.read(event.physical+0x10);
                    }
                    if(event.physical&&event.previous_envelope){
                        //487CC nonzero -> actual478E4 cached-packet transport.
                        event.requested_delay=memory.read(base+0x58);AudioManagerQueueReceipt queued;
                        if(!enqueue_audio_manager_cached_command(p,sequence++,event.requested_delay,next,queued,error))return false;
                        event.requeued=true;
                    }else if(memory.read(logical+0x1C)&0x10){event.flag_skipped=true;}
                    else{
                        memory.write(logical+0x3A,3,0x48804,1);
                        // Actual479C4: delete matching payload-owner records,
                        // preserving their relative time in the next node.
                        const auto q=base+0x20;auto pending=memory.read(q+8);std::array<bool,512> seen{};
                        for(unsigned visits=0;pending;++visits){
                            if(visits>=512||pending<next.snapshot().commands.coordinate||(pending-next.snapshot().commands.coordinate)%28)
                                return fail(error,"Completion pending queue outside owned records");
                            const auto index=(pending-next.snapshot().commands.coordinate)/28;
                            if(index>=512||seen[index])return fail(error,"Completion pending queue cycle");
                            seen[index]=true;
                            const auto following=memory.read(pending);
                            if(memory.read(pending+0x18)==logical){
                                if(following)memory.write(following+8,memory.read(following+8)+memory.read(pending+8),0x47A28);
                                memory.unlink(pending);memory.prepend(pending,q);
                                const auto count=memory.read(q+0x10);if(!count)return fail(error,"Completion queue count underflow");
                                memory.write(q+0x10,count-1,0x47A4C);++event.removed_commands;
                            }
                            pending=following;
                        }
                        // SB3 makes the selected48450 skip its state2 keyoff
                        // loop. Actual47FE8 clears reservation and relocates the
                        // physical node active->inactive; it is not free yet.
                        if(memory.read(logical+0x3A,1)!=3)return fail(error,"Completion state3 producer lost");
                        if(event.physical){
                            const auto engine=next.snapshot().engine.coordinate;
                            memory.write(engine+0x20,memory.read(engine+0x20)&~memory.read(event.physical+0x14),0x48044);
                            memory.unlink(event.physical);memory.prepend(event.physical,engine+0x10);
                            memory.write(logical+0x10,0,0x48054);event.detached=true;
                        }
                        if(memory.read(logical+0x1C)&0x80){
                            const auto engine=next.snapshot().engine.coordinate;
                            memory.write(engine+0x90,memory.read(engine+0x90)&0xFFFFFFFBu,0x48500);
                        }
                        const auto flags=memory.read(logical+0x1C);
                        memory.write(logical+0x3A,0,0x48510,1);memory.write(logical+0x1C,flags&0x9FFFFE05u,0x48518);
                    }
                    receipt.completion_events.push_back(event);++receipt.handlers_executed;
                }else{receipt.handler_pending=true;receipt.next_handler=targets[opcode];break;}
            }
            AudioManagerQueueReceipt popped;
            if(!pop_audio_manager_command(p,sequence++,next,popped,error))return false;
            ++receipt.commands_popped;
            Memory{AudioResourceManagerAccess::state(next)}.write(base+0x60,popped.relative_delay,0x4975C);
            if(popped.relative_delay){receipt.returned=true;receipt.callback_delay=popped.relative_delay;break;}
            if(step==511)receipt.native_limit_reached=true;
        }
        if(sequence>next.snapshot().last_sequence)AudioResourceManagerAccess::state(next).last_sequence=sequence;
        static_assert(std::is_nothrow_move_assignable_v<AudioResourceManagerSnapshot> && std::is_nothrow_move_assignable_v<AudioEngineRegion> && std::is_nothrow_move_assignable_v<AudioManagerDispatchReceipt>);
        AudioResourceManagerAccess::state(manager)=std::move(AudioResourceManagerAccess::state(next));if(current_physical_pool)*current_physical_pool=std::move(pool);result=std::move(receipt);if(current_process)*current_process=std::move(process);return true;
    }catch(const std::bad_alloc&){return fail(error,"Native dispatcher allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_bank_physical(const std::filesystem::path& gam,AudioBankPhysicalProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original bank physical source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};const Span spans[]={{232760,628,1088556096094145921ull},{231208,192,5501465158829166296ull},{229196,104,1051424939427072940ull}};
    std::array<unsigned char,628> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original bank physical source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned j=0;j<span.size;++j){hash^=bytes[j];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original bank physical source differs");
    }
    profile.ready_=true;return true;
}
namespace {
struct BankPhysicalMemory {
    AudioResourceManagerSnapshot& manager;AudioEngineRegion& physical;
    AudioEngineRegion& region(std::uint32_t coordinate,unsigned width){
        for(auto* r:{&manager.manager,&manager.logical_records,&manager.engine,&physical})
            if(r->bytes.size()==r->known.size()&&coordinate>=r->coordinate&&std::uint64_t(coordinate-r->coordinate)+width<=r->bytes.size())return *r;
        throw std::logic_error("Bank physical coordinate outside actual owned regions");
    }
    std::uint32_t read(std::uint32_t coordinate,unsigned width=4){
        auto& r=region(coordinate,width);const auto at=coordinate-r.coordinate;std::uint32_t value=0;
        for(unsigned j=0;j<width;++j){if(!r.known[at+j])throw std::logic_error("Bank physical required scalar unknown");value|=std::uint32_t(r.bytes[at+j])<<(8*j);}return value;
    }
    void write(std::uint32_t coordinate,std::uint32_t value,std::uint32_t pc,unsigned width=4){
        auto& r=region(coordinate,width);const auto at=coordinate-r.coordinate;
        for(unsigned j=0;j<width;++j){r.bytes[at+j]=std::uint8_t(value>>(8*j));r.known[at+j]=1;}
        manager.writes.push_back({pc,coordinate,value,std::uint8_t(width)});
    }
    void priority_passthrough(std::uint32_t logical){
        auto& r=region(logical+0x3C,1);const auto at=logical+0x3C-r.coordinate;
        // LBU485A4 -> SB47F54 transports the same symbolic byte. The free or
        // inactive-head branch never uses priority for a decision. Preserve
        // both actual byte preimage and its unknown mask; log is not knownness.
        manager.writes.push_back({0x47F54,logical+0x3C,r.bytes[at],1});
    }
    void unlink(std::uint32_t node){
        const auto next=read(node),previous=read(node+4);
        if(next)write(next+4,previous,0x4778C);
        if(previous)write(previous,next,0x477A8);
    }
    void prepend(std::uint32_t node,std::uint32_t sentinel){
        const auto old=read(sentinel);write(node+4,sentinel,0x47750);write(node,old,0x47754);
        if(old)write(old+4,node,0x47768);
        write(sentinel,node,0x47770);
    }
};
}
bool build_retained_audio_bank_metadata(const OwnedAudioBankLoadPrefix& bank,const OwnedAudioMenuBank* menu,AudioEngineRegion& out,std::string& error){
    const auto& b=bank.snapshot();if(!b.known||!b.heap_rewind_performed){error="Retained metadata needs genuine completed scene bank";return false;}
    try{if(!menu){out=b.chunk;error.clear();return true;}const auto& m=menu->snapshot();
        if(!m.known||!m.loader_returned||!m.heap_rewound||m.generation!=b.generation||m.heap_generation!=b.heap_generation||m.headers_generation!=b.headers_generation){error="Retained menu/scene metadata lifetime differs";return false;}
        const auto begin=std::min(m.chunk.coordinate,b.chunk.coordinate);const auto end=std::max(std::uint64_t(m.chunk.coordinate)+m.chunk.bytes.size(),std::uint64_t(b.chunk.coordinate)+b.chunk.bytes.size());
        if(!begin||end<begin||end-begin>0x200000){error="Retained metadata view extent refused";return false;}
        AudioEngineRegion view;view.coordinate=begin;view.bytes.resize(std::size_t(end-begin));view.known.resize(view.bytes.size());
        for(const auto* region:{&m.chunk,&b.chunk}){if(region->bytes.size()!=region->known.size())throw std::logic_error("Retained metadata knownness extent differs");for(std::size_t i=0;i<region->bytes.size();++i){const auto at=region->coordinate-begin+i;
            if(region->known[i]>1||(view.known[at]&&region->known[i]&&view.bytes[at]!=region->bytes[i]))throw std::logic_error("Retained metadata overlaps inconsistently");
            if(region->known[i]){view.bytes[at]=region->bytes[i];view.known[at]=1;}
        }}out=std::move(view);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
static std::uint32_t selected_bank_member(const AudioBankGroupSnapshot& g){return g.selected_member_coordinate?g.selected_member_coordinate:g.root_coordinate;}
static bool selected_bank_group(const AudioBankGroupSnapshot& g){
    if(g.detached_member)return !g.allocated&&!g.root_coordinate&&!g.return_value&&g.selected_member_coordinate&&g.requested_channels==1&&g.completed_channels==1;
    return g.allocated&&g.completed_channels&&g.completed_channels<=32&&g.requested_channels==g.completed_channels&&(g.selected_member_coordinate||g.completed_channels==1);
}
bool prepare_first_audio_bank_physical(const AudioBankPhysicalProfile& profile,std::uint64_t sequence,
    OwnedAudioResourceManager& manager,const OwnedAudioBankGroup& group,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioKind1Voice& voice,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1IRQ& irq,AudioBankPhysicalReceipt& result,std::string& error){
    error.clear();const auto& m=manager.snapshot();const auto& g=group.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    const auto& v=voice.snapshot();const auto& k=prefix.snapshot();const auto& i=irq.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||m.source_allocation_failed||m.published_coordinate!=0x78878||
       !g.known||!g.sample_bound||!selected_bank_group(g)||g.manager_generation!=m.generation||
       !t.known||!s.known||!v.known||!v.voice_acquired||!k.known||!i.known||!i.returned||i.execution_stopped||
       m.tail_generation!=t.generation||k.tail_generation!=t.generation||v.prefix_generation!=k.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
       m.engine.coordinate!=t.engine.coordinate||s.engine.coordinate!=t.engine.coordinate||v.engine.coordinate!=t.engine.coordinate||
       m.engine.bytes!=t.engine.bytes||m.engine.known!=t.engine.known||s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||
       v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||i.engine.bytes!=t.engine.bytes||i.engine.known!=t.engine.known||
       k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||v.physical_records.bytes.size()!=24*84||v.physical_records.known.size()!=24*84||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||
       sequence<=v.last_sequence||sequence<=k.last_sequence||sequence<=i.last_sequence)
        return fail(error,"Bank physical requires genuine current private kind0 singleton and canonical clock/pool owners");
    try {
        auto nm=m;auto nt=t;auto ns=s;auto nv=v;auto nk=k;auto ni=i;nm.engine=t.engine;
        BankPhysicalMemory memory{nm,nv.physical_records};const auto base=nm.manager.coordinate,engine=nm.engine.coordinate,logical=selected_bank_member(g);
        if((memory.read(base+0x3C,2)!=2&&memory.read(base+0x3C,2)!=12)||memory.read(base+0x48)!=logical||memory.read(base+0x4C)!=0||memory.read(base+8)!=engine||
           memory.read(logical+8)!=base||memory.read(logical+12)!=g.root_coordinate||(!g.detached_member&&memory.read(logical+0x38,2)>=g.completed_channels)||memory.read(logical+0x3A,1)||
           memory.read(logical+0x3E,1)!=1||(memory.read(logical+0x1C)&0x10))
            return fail(error,"Bank physical needs actual cached2/12 mono member and fresh source acquire phase");
        AudioBankPhysicalReceipt receipt;receipt.known=true;receipt.logical_coordinate=logical;receipt.next_channel_index=1;
        auto& priority=memory.region(logical+0x3C,1);receipt.priority_known=priority.known[logical+0x3C-priority.coordinate]!=0;
        memory.priority_passthrough(logical);memory.write(logical+0x3A,0,0x47F58,1);memory.write(logical+0x10,0,0x47F5C);
        auto physical=memory.read(engine+8);if(!physical)physical=memory.read(engine+0x10);
        if(physical){
            if(physical<nv.physical_records.coordinate||(physical-nv.physical_records.coordinate)%84||
               std::uint64_t(physical-nv.physical_records.coordinate)+84>nv.physical_records.bytes.size())
                return fail(error,"Bank physical selected list node outside actual24-record pool");
            const auto index=memory.read(physical+0xC),mask=memory.read(physical+0x14);
            if(index>=24||mask!=(1u<<index))return fail(error,"Bank physical current record index/mask differs");
            memory.unlink(physical);memory.prepend(physical,engine+0x18);
            memory.write(physical+8,logical,0x47FA4);memory.write(logical+0x10,physical,0x47FA8);
            memory.write(physical+0x10,0xFFFFFFFFu,0x47FB0);memory.write(engine+0x20,memory.read(engine+0x20)|mask,0x47FC4);
            receipt.acquired=true;receipt.allocator_return_value=1;receipt.physical_coordinate=physical;receipt.physical_index=index;receipt.physical_mask=mask;
            memory.write(logical+0x3A,2,0x485FC,1);
            memory.write(base+0x40,memory.read(logical+0x3B,1),0x48610);
            receipt.next_source_address=0x488C4; // 4860C actual next callee, before gain entry.
        }else{receipt.allocator_return_value=0;receipt.next_source_address=0x485B8;}
        // Explicit native publication of the same canonical engine to closed
        // aliases, not additional source stores or a universal lease factory.
        nm.last_sequence=sequence;nt.engine=nm.engine;ns.engine=nm.engine;nv.engine=nm.engine;
        nk.storage.engine=nm.engine;nk.storage.last_sequence=sequence;ni.engine=nm.engine;
        nt.last_sequence=ns.last_sequence=nv.last_sequence=nk.last_sequence=ni.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(nm);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::irq(irq)=std::move(ni);
        result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Native bank physical storage refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}


bool prepare_audio_bank_active_gain(const std::filesystem::path& gam,AudioBankActiveGainProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original active bank gain source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};const Span spans[]={{233668,436,5758129882509102472ull},{231720,88,16086175097315399820ull},{232980,20,5506063021217886334ull}};
    std::array<unsigned char,436> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original active bank gain source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<span.size;++n){hash^=bytes[n];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original active bank gain source differs");
    }
    profile.ready_=true;return true;
}
bool apply_first_audio_bank_active_gain(const AudioBankActiveGainProfile& profile,std::uint64_t sequence,
    const AudioBankPhysicalReceipt& physical,const OwnedAudioBankLoadPrefix& bank,OwnedAudioResourceManager& manager,
    const OwnedAudioBankGroup& group,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioKind1Voice& voice,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1IRQ& irq,AudioBankActiveGainReceipt& result,std::string& error,const OwnedAudioMenuBank* menu){
    error.clear();const auto& m=manager.snapshot();const auto& g=group.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    const auto& v=voice.snapshot();const auto& k=prefix.snapshot();const auto& i=irq.snapshot();const auto& b=bank.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||m.source_allocation_failed||m.published_coordinate!=0x78878||
       !g.known||!g.sample_bound||!selected_bank_group(g)||g.manager_generation!=m.generation||
       !physical.known||!physical.acquired||physical.next_source_address!=0x488C4||physical.logical_coordinate!=selected_bank_member(g)||
       !b.known||!b.heap_rewind_performed||!t.known||!s.known||!v.known||!v.voice_acquired||!k.known||!i.known||!i.returned||i.execution_stopped||
       m.tail_generation!=t.generation||k.tail_generation!=t.generation||v.prefix_generation!=k.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
       m.engine.coordinate!=t.engine.coordinate||s.engine.coordinate!=t.engine.coordinate||v.engine.coordinate!=t.engine.coordinate||
       s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||
       i.engine.bytes!=t.engine.bytes||i.engine.known!=t.engine.known||k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||
       v.physical_records.bytes.size()!=24*84||v.physical_records.known.size()!=24*84||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||
       sequence<=v.last_sequence||sequence<=k.last_sequence||sequence<=i.last_sequence)
        return fail(error,"Active gain needs current private acquired singleton/canonical pool/retained descriptor");
    try {
        AudioEngineRegion metadata;if(!build_retained_audio_bank_metadata(bank,menu,metadata,error))return false;
        auto nm=m;auto nt=t;auto ns=s;auto nv=v;auto nk=k;auto ni=i;nm.engine=t.engine;
        BankPhysicalMemory memory{nm,nv.physical_records};const auto base=nm.manager.coordinate,engine=nm.engine.coordinate,logical=selected_bank_member(g);
        const auto channel=physical.physical_coordinate;
        if((memory.read(base+0x3C,2)!=2&&memory.read(base+0x3C,2)!=12)||memory.read(base+0x48)!=logical||memory.read(base+0x4C)!=0||memory.read(base+8)!=engine||
           memory.read(logical+8)!=base||memory.read(logical+12)!=g.root_coordinate||memory.read(logical+0x3A,1)!=2||memory.read(logical+0x3E,1)!=1||
           memory.read(logical+0x10)!=channel||memory.read(channel+8)!=logical||memory.read(channel+0xC)!=physical.physical_index||
           memory.read(channel+0x14)!=physical.physical_mask)
            return fail(error,"Active gain cached2/physical/logical continuation differs");
        const auto descriptor=memory.read(logical+0x44);
        if(descriptor!=g.descriptor_coordinate||descriptor<metadata.coordinate||std::uint64_t(descriptor-metadata.coordinate)+20>metadata.bytes.size()||metadata.bytes.size()!=metadata.known.size())
            return fail(error,"Active gain descriptor outside current retained bank metadata");
        const auto at=descriptor-metadata.coordinate;
        auto descriptor_half=[&](unsigned offset){std::uint32_t value=0;for(unsigned n=0;n<2;++n){if(!metadata.known[at+offset+n])throw std::logic_error("Active gain descriptor half unknown");value|=std::uint32_t(metadata.bytes[at+offset+n])<<(8*n);}return value;};
        auto multiply=[](std::uint32_t a,std::uint32_t b){return std::uint32_t(std::uint64_t(a)*b);};
        auto signed_word=[](std::uint32_t a){return a<0x80000000u?std::int64_t(a):std::int64_t(a)-0x100000000ll;};
        auto arithmetic_right=[&](std::uint32_t a,unsigned bits){const auto v=signed_word(a),unit=std::int64_t(1)<<bits;return std::uint32_t(v>=0?v/unit:-((-v+unit-1)/unit));};
        auto signed_half=[](std::uint32_t a){return (a&0x8000u)?std::int32_t(a&0xFFFFu)-65536:std::int32_t(a&0xFFFFu);};
        const auto gain=memory.read(base+0x40,1);memory.write(logical+0x3B,gain,0x488EC,1);
        auto volume=multiply(memory.read(base+0x5C),gain)>>7;
        const auto gain_half=descriptor_half(6);const auto scaled=multiply(std::uint32_t(signed_half(gain_half)),volume);
        const bool skip_fade=(descriptor_half(8)&8)!=0;
        volume=arithmetic_right(scaled,7);
        if((memory.read(engine+0x90)&4)&&!skip_fade)volume=arithmetic_right(scaled,8);
        if(!skip_fade)volume=arithmetic_right(multiply(volume,memory.read(engine+0xC0)),12);
        const auto left=std::uint16_t(multiply(memory.read(logical+0x30),arithmetic_right(multiply(volume,memory.read(logical+0x28)),7)));
        const auto right=std::uint16_t(multiply(memory.read(logical+0x34),arithmetic_right(multiply(volume,memory.read(logical+0x2C)),7)));
        auto magnitude=[&](std::uint16_t raw){const auto value=signed_half(raw);return std::uint16_t(value<0?-value:value);};
        const auto abs_left=magnitude(left),abs_right=magnitude(right);
        bool mode_known=true;for(unsigned n=0;n<4;++n)mode_known=mode_known&&nm.engine.known[0xA4+n];
        const bool equivalent=left==abs_left&&right==abs_right;
        if(!mode_known&&!equivalent)return fail(error,"Active gain modeA4 unknown and signed/absolute outputs differ");
        const bool signed_mode=mode_known&&memory.read(engine+0xA4)==2;
        const auto final_left=(mode_known&&!signed_mode)?abs_left:left;
        const auto final_right=(mode_known&&!signed_mode)?abs_right:right;
        if(memory.read(channel+0x1C,2)!=final_left){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x1C,final_left,0x48148,2);memory.write(channel+0x18,dirty|1,0x48150);
        }
        if(memory.read(channel+0x1E,2)!=final_right){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x1E,final_right,0x4816C,2);memory.write(channel+0x18,dirty|2,0x48174);
        }
        memory.write(base+0x40,memory.read(logical+0x24),0x48624);
        AudioBankActiveGainReceipt receipt;receipt.known=true;receipt.mode_known=mode_known;receipt.equivalent_mode_outputs=equivalent;
        receipt.gain_returned=true;receipt.left=final_left;receipt.right=final_right;receipt.physical_coordinate=channel;receipt.next_source_address=0x48820;
        nm.last_sequence=sequence;nt.engine=nm.engine;ns.engine=nm.engine;nv.engine=nm.engine;nk.storage.engine=nm.engine;ni.engine=nm.engine;
        nt.last_sequence=ns.last_sequence=nv.last_sequence=nk.last_sequence=nk.storage.last_sequence=ni.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(nm);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::irq(irq)=std::move(ni);
        result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Active gain allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_bank_active_rate(const std::filesystem::path& gam,AudioBankActiveRateProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original active bank rate source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};const Span spans[]={{233504,164,1733060569676565994ull},{231808,72,8624921392998063474ull}};
    std::array<unsigned char,436> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original active bank rate source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<span.size;++n){hash^=bytes[n];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original active bank rate source differs");
    }
    profile.ready_=true;return true;
}
bool apply_first_audio_bank_active_rate(const AudioBankActiveRateProfile& profile,std::uint64_t sequence,
    const AudioBankPhysicalReceipt& physical,const AudioBankActiveGainReceipt& gain,OwnedAudioResourceManager& manager,
    const OwnedAudioBankGroup& group,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioKind1Voice& voice,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1IRQ& irq,AudioBankActiveRateReceipt& result,std::string& error){
    error.clear();const auto& m=manager.snapshot();const auto& g=group.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    const auto& v=voice.snapshot();const auto& k=prefix.snapshot();const auto& i=irq.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||m.source_allocation_failed||m.published_coordinate!=0x78878||
       !g.known||!g.sample_bound||!selected_bank_group(g)||g.manager_generation!=m.generation||
       !physical.known||!physical.acquired||physical.next_source_address!=0x488C4||physical.logical_coordinate!=selected_bank_member(g)||
       !gain.known||!gain.gain_returned||gain.next_source_address!=0x48820||gain.physical_coordinate!=physical.physical_coordinate||!t.known||!s.known||!v.known||!v.voice_acquired||!k.known||!i.known||!i.returned||i.execution_stopped||
       m.tail_generation!=t.generation||k.tail_generation!=t.generation||v.prefix_generation!=k.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
       m.engine.coordinate!=t.engine.coordinate||s.engine.coordinate!=t.engine.coordinate||v.engine.coordinate!=t.engine.coordinate||
       s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||
       i.engine.bytes!=t.engine.bytes||i.engine.known!=t.engine.known||k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||
       v.physical_records.bytes.size()!=24*84||v.physical_records.known.size()!=24*84||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||
       sequence<=v.last_sequence||sequence<=k.last_sequence||sequence<=i.last_sequence)
        return fail(error,"Active rate needs current private acquired singleton/canonical pool/retained descriptor");
    try {
        auto nm=m;auto nt=t;auto ns=s;auto nv=v;auto nk=k;auto ni=i;nm.engine=t.engine;
        BankPhysicalMemory memory{nm,nv.physical_records};const auto base=nm.manager.coordinate,engine=nm.engine.coordinate,logical=selected_bank_member(g);
        const auto channel=physical.physical_coordinate;
        if((memory.read(base+0x3C,2)!=2&&memory.read(base+0x3C,2)!=12)||memory.read(base+0x48)!=logical||memory.read(base+0x4C)!=0||memory.read(base+8)!=engine||
           memory.read(logical+8)!=base||memory.read(logical+12)!=g.root_coordinate||memory.read(logical+0x3A,1)!=2||memory.read(logical+0x3E,1)!=1||
           memory.read(logical+0x10)!=channel||memory.read(channel+8)!=logical||memory.read(channel+0xC)!=physical.physical_index||
           memory.read(channel+0x14)!=physical.physical_mask)
            return fail(error,"Active rate cached2/physical/logical continuation differs");
        AudioBankActiveRateReceipt receipt;receipt.known=true;receipt.physical_coordinate=channel;
        const auto frequency=memory.read(base+0x40);const auto flags=memory.read(logical+0x1C);
        memory.write(logical+0x24,frequency,0x4884C);receipt.frequency=frequency;
        if(!(flags&2)){
            const auto physical_frequency=std::uint32_t(std::uint64_t(frequency)*memory.read(logical+0x20))>>12;
            const auto shifted=std::uint32_t(physical_frequency<<12);
            const auto high=std::uint32_t((std::uint64_t(shifted)*0xBE37C63Bull)>>32);
            const auto derived=high>>15;const auto half=std::uint16_t(derived);
            const auto signed_derived=(half&0x8000u)?std::int32_t(half)-65536:std::int32_t(half);
            // Source compares LHU old against sign-extended new, so a high-bit
            // new half forces dirty even when raw16 bits already match.
            if(std::int64_t(memory.read(channel+0x28,2))!=signed_derived){
                const auto dirty=memory.read(channel+0x18);memory.write(channel+0x28,derived,0x481B4,2);memory.write(channel+0x18,dirty|0x10,0x481BC);
            }
            receipt.physical_rate_applied=true;receipt.physical_frequency=physical_frequency;receipt.pitch=half;
        }
        receipt.rate_returned=true;receipt.next_source_address=0x48628;
        nm.last_sequence=sequence;nt.engine=nm.engine;ns.engine=nm.engine;nv.engine=nm.engine;nk.storage.engine=nm.engine;ni.engine=nm.engine;
        nt.last_sequence=ns.last_sequence=nv.last_sequence=nk.last_sequence=nk.storage.last_sequence=ni.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(nm);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::irq(irq)=std::move(ni);
        result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Active rate allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_bank_channel_launch(const std::filesystem::path& gam,AudioBankChannelLaunchProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original bank channel launch source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};const Span spans[]={{233000,388,11213714384596569332ull},{231880,296,18346767308367784150ull},{231564,68,11234791514410004617ull}};
    std::array<unsigned char,436> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original bank channel launch source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<span.size;++n){hash^=bytes[n];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original bank channel launch source differs");
    }
    profile.ready_=true;return true;
}
bool launch_first_audio_bank_channel(const AudioBankChannelLaunchProfile& profile,const AudioResourceManagerProfile& manager_profile,std::uint64_t sequence,
    const AudioBankPhysicalReceipt& physical,const AudioBankActiveRateReceipt& rate,const OwnedAudioBankLoadPrefix& bank,OwnedAudioResourceManager& manager,
    const OwnedAudioBankGroup& group,OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,
    OwnedAudioKind1Voice& voice,OwnedAudioKind1Prefix& prefix,OwnedAudioKind1IRQ& irq,AudioBankChannelLaunchReceipt& result,std::string& error,const OwnedAudioMenuBank* menu){
    error.clear();const auto& m=manager.snapshot();const auto& g=group.snapshot();const auto& t=tail.snapshot();const auto& s=services.snapshot();
    const auto& v=voice.snapshot();const auto& k=prefix.snapshot();const auto& i=irq.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||m.source_allocation_failed||m.published_coordinate!=0x78878||
       !g.known||!g.sample_bound||!selected_bank_group(g)||g.manager_generation!=m.generation||
       !physical.known||!physical.acquired||physical.next_source_address!=0x488C4||physical.logical_coordinate!=selected_bank_member(g)||
       !rate.known||!rate.rate_returned||rate.next_source_address!=0x48628||rate.physical_coordinate!=physical.physical_coordinate||!bank.snapshot().known||!bank.snapshot().heap_rewind_performed||!AudioResourceManagerAccess::ready(manager_profile)||sequence==std::numeric_limits<std::uint64_t>::max()||!t.known||!s.known||!v.known||!v.voice_acquired||!k.known||!i.known||!i.returned||i.execution_stopped||
       m.tail_generation!=t.generation||k.tail_generation!=t.generation||v.prefix_generation!=k.generation||i.prefix_generation!=k.generation||i.voice_generation!=v.generation||
       m.engine.coordinate!=t.engine.coordinate||s.engine.coordinate!=t.engine.coordinate||v.engine.coordinate!=t.engine.coordinate||
       s.engine.bytes!=t.engine.bytes||s.engine.known!=t.engine.known||v.engine.bytes!=t.engine.bytes||v.engine.known!=t.engine.known||
       i.engine.bytes!=t.engine.bytes||i.engine.known!=t.engine.known||k.storage.engine.bytes!=t.engine.bytes||k.storage.engine.known!=t.engine.known||
       v.physical_records.bytes.size()!=24*84||v.physical_records.known.size()!=24*84||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence||sequence<=t.last_sequence||sequence<=s.last_sequence||
       sequence<=v.last_sequence||sequence<=k.last_sequence||sequence<=i.last_sequence)
        return fail(error,"Channel launch needs current private acquired singleton/canonical pool/retained descriptor");
    try {
        auto nm=m;auto nt=t;auto ns=s;auto nv=v;auto nk=k;auto ni=i;nm.engine=t.engine;
        BankPhysicalMemory memory{nm,nv.physical_records};const auto base=nm.manager.coordinate,engine=nm.engine.coordinate,logical=selected_bank_member(g);
        const auto channel=physical.physical_coordinate;
        if((memory.read(base+0x3C,2)!=2&&memory.read(base+0x3C,2)!=12)||memory.read(base+0x48)!=logical||memory.read(base+0x4C)!=0||memory.read(base+8)!=engine||
           memory.read(logical+8)!=base||memory.read(logical+12)!=g.root_coordinate||memory.read(logical+0x3A,1)!=2||memory.read(logical+0x3E,1)!=1||
           memory.read(logical+0x10)!=channel||memory.read(channel+8)!=logical||memory.read(channel+0xC)!=physical.physical_index||
           memory.read(channel+0x14)!=physical.physical_mask)
            return fail(error,"Channel launch cached2/physical/logical continuation differs");
        AudioEngineRegion chunk;if(!build_retained_audio_bank_metadata(bank,menu,chunk,error))return false;const auto descriptor=memory.read(logical+0x44);
        if(descriptor!=g.descriptor_coordinate||descriptor<chunk.coordinate||std::uint64_t(descriptor-chunk.coordinate)+20>chunk.bytes.size()||chunk.bytes.size()!=chunk.known.size())
            return fail(error,"Channel launch descriptor outside genuine retained bank metadata");
        const auto at=descriptor-chunk.coordinate;
        auto descriptor_read=[&](unsigned offset,unsigned width){std::uint32_t value=0;for(unsigned n=0;n<width;++n){if(!chunk.known[at+offset+n])throw std::logic_error("Channel launch descriptor field unknown");value|=std::uint32_t(chunk.bytes[at+offset+n])<<(8*n);}return value;};
        AudioBankChannelLaunchReceipt receipt;receipt.known=true;receipt.physical_coordinate=channel;
        if(descriptor_read(8,2)&8)memory.write(logical+0x1C,memory.read(logical+0x1C)|0x100,0x48664);
        const auto one_shot=memory.read(logical+0x40,2);
        const auto start_address=descriptor_read(16,4);const auto loop_address=one_shot==1?0x1000u:start_address;
        receipt.start=start_address;receipt.loop=loop_address;
        if(memory.read(channel+0x34)!=loop_address){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x34,loop_address,0x48214);memory.write(channel+0x18,dirty|0x10000,0x4821C);
        }
        if(memory.read(channel+0x30)!=start_address){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x30,start_address,0x481E4);memory.write(channel+0x18,dirty|0x80,0x481EC);
        }
        const auto adsr1=descriptor_read(12,2),adsr2=descriptor_read(14,2);receipt.adsr1=std::uint16_t(adsr1);receipt.adsr2=std::uint16_t(adsr2);
        if(memory.read(channel+0x4E,2)!=adsr1){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x4E,adsr1,0x48248,2);memory.write(channel+0x18,dirty|0x20000,0x48250);
        }
        if(memory.read(channel+0x50,2)!=adsr2){
            const auto dirty=memory.read(channel+0x18);memory.write(channel+0x50,adsr2,0x48268,2);memory.write(channel+0x18,dirty|0x40000,0x48270);
        }
        // Original4827C checks engine80 before any further reverb mask reads.
        const auto reverb=memory.read(logical+0x42,2);
        if(memory.read(engine+0x80)){
            const auto mask=memory.read(channel+0x14),old=memory.read(engine+0x2C);
            if(reverb){if(!(old&mask))memory.write(engine+0x2C,old|0x80000000u|mask,0x482C0);}
            else if(old&mask)memory.write(engine+0x2C,(old&~mask)|0x80000000u,0x482E4);
        }
        memory.write(channel+0x10,1,0x48094);const auto mask=memory.read(channel+0x14),keyoff=memory.read(engine+0x28);
        if(keyoff&mask)memory.write(engine+0x28,keyoff&~mask,0x480B4);
        memory.write(engine+0x24,memory.read(engine+0x24)|mask,0x480C4);receipt.source_keyon_requested=true;
        auto queued_manager=manager;
        if(one_shot){
            const auto frequency=memory.read(logical+0x24),minimum=memory.read(base+0x58);
            const auto frames=descriptor_read(0,4);
            auto delay=frequency?std::uint32_t(std::uint64_t(frames)*1000)/frequency:minimum;
            if(delay<minimum)delay=minimum;
            memory.write(base+0x3C,4,0x4876C,2);receipt.completion_attempted=true;receipt.completion_delay=delay;
            nm.last_sequence=sequence;AudioResourceManagerAccess::state(queued_manager)=std::move(nm);
            AudioManagerQueueReceipt queued;
            if(!enqueue_audio_manager_cached_command(manager_profile,sequence+1,delay,queued_manager,queued,error))return false;
            nm=std::move(AudioResourceManagerAccess::state(queued_manager));receipt.completion_queued=queued.queued;receipt.completion_dropped=!queued.queued;
        }
        receipt.handler_returned=true;receipt.next_source_address=0x4974C;
        nm.last_sequence=receipt.completion_attempted?sequence+1:sequence;nt.engine=nm.engine;ns.engine=nm.engine;nv.engine=nm.engine;nk.storage.engine=nm.engine;ni.engine=nm.engine;
        nt.last_sequence=ns.last_sequence=nv.last_sequence=nk.last_sequence=nk.storage.last_sequence=ni.last_sequence=nm.last_sequence;
        AudioResourceManagerAccess::state(manager)=std::move(nm);AudioResourceManagerAccess::tail(tail)=std::move(nt);
        AudioResourceManagerAccess::services(services)=std::move(ns);AudioResourceManagerAccess::voice(voice)=std::move(nv);
        AudioResourceManagerAccess::prefix(prefix)=std::move(nk);AudioResourceManagerAccess::irq(irq)=std::move(ni);
        result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Channel launch allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool finish_failed_audio_bank_start(const AudioManagerDispatchProfile& source,const AudioResourceManagerProfile& profile,std::uint64_t sequence,
    const AudioBankPhysicalReceipt& failed,OwnedAudioResourceManager& manager,AudioBankChannelLaunchReceipt& out,std::string& error){
    const auto& old=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(source)||!AudioResourceManagerAccess::ready(profile)||!old.known||!old.returned||old.published_coordinate!=0x78878||
       !failed.known||failed.acquired||failed.allocator_return_value||failed.next_source_address!=0x485b8||!sequence||sequence<=old.last_sequence){
        error="Bank retry requires actual failed singleton47F28/current manager order";return false;}
    try{auto next=manager;auto& state=AudioResourceManagerAccess::state(next);Memory mem{state};
        const auto base=state.manager.coordinate,member=failed.logical_coordinate;const auto& records=state.logical_records;
        if(member<records.coordinate||(member-records.coordinate)%76||std::uint64_t(member-records.coordinate)+76>records.bytes.size()||
           mem.read(base+0xc)!=0x496f8||mem.read(base+0x4c)||mem.read(base+0x48)!=member||
           (mem.read(base+0x3c,2)!=2&&mem.read(base+0x3c,2)!=12)||mem.read(member+8)!=base||mem.read(member+0x3a,1)||
           mem.read(member+0x10)||mem.read(state.engine.coordinate+8)||mem.read(state.engine.coordinate+0x10))
            throw std::logic_error("Bank retry lost actual failed allocator preimage");
        AudioBankChannelLaunchReceipt result;result.known=result.handler_returned=result.allocation_failed=true;
        result.failed_logical_coordinate=member;result.next_source_address=0x4974c;
        const auto prior=mem.read(member+0x3f,1);result.allocation_retry_count=(prior+1)&255u;
        mem.write(member+0x3f,prior+1,0x485d0,1); // SB retains raw register in journal, low byte in RAM.
        if(prior<4){
            const auto delay=mem.read(base+0x58);AudioManagerQueueReceipt queued;
            if(!enqueue_audio_manager_cached_command(profile,sequence,delay,next,queued,error))return false;
            result.allocation_retry_attempted=true;result.allocation_retry_queued=queued.queued;
        }else{
            //48450 calls479C4 before testing state3A. Failed47F28 left state0,
            // so there is no keyoff/detach/flag clear after this queue cleanup.
            const auto q=base+0x20,capacity=source_audio_command_capacity(state.published_coordinate);auto pending=mem.read(q+8);
            if(!capacity||state.commands.bytes.size()!=capacity*28)throw std::logic_error("Bank failure cleanup queue extent differs");
            std::vector<bool> seen(capacity,false);
            for(unsigned visits=0;pending;++visits){
                if(visits>=capacity||pending<state.commands.coordinate||(pending-state.commands.coordinate)%28)
                    throw std::logic_error("Bank failure cleanup queue member invalid");
                const auto index=(pending-state.commands.coordinate)/28;
                if(index>=capacity||seen[index])throw std::logic_error("Bank failure cleanup queue cycle");
                seen[index]=true;const auto following=mem.read(pending);
                if(mem.read(pending+0x18)==member){
                    if(following)mem.write(following+8,mem.read(following+8)+mem.read(pending+8),0x47a28);
                    mem.unlink(pending);mem.prepend(pending,q);const auto count=mem.read(q+0x10);
                    if(!count)throw std::logic_error("Bank failure cleanup count underflow");
                    mem.write(q+0x10,count-1,0x47a4c);++result.allocation_removed_commands;
                }
                pending=following;
            }
            result.allocation_cleanup=true;
        }
        AudioResourceManagerAccess::state(next).last_sequence=sequence;manager=std::move(next);out=std::move(result);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

bool resume_first_audio_manager_after_child(const AudioManagerDispatchProfile& profile,const AudioResourceManagerProfile& manager_profile,
    std::uint64_t sequence,const AudioBankChannelLaunchReceipt& child,const OwnedAudioBankGroup& group,
    OwnedAudioResourceManager& manager,AudioManagerChildReturnReceipt& result,std::string& error){
    error.clear();const auto& m=manager.snapshot();const auto& g=group.snapshot();
    const bool failed=child.allocation_failed&&!child.source_keyon_requested&&!child.physical_coordinate&&!child.completion_attempted&&
        child.failed_logical_coordinate==selected_bank_member(g)&&(child.allocation_retry_attempted!=child.allocation_cleanup);
    if(!AudioResourceManagerAccess::ready(profile)||!AudioResourceManagerAccess::ready(manager_profile)||!m.known||!m.returned||m.source_allocation_failed||
       m.published_coordinate!=0x78878||!g.known||!g.sample_bound||g.manager_generation!=m.generation||!selected_bank_group(g)||
       !child.known||!child.handler_returned||(!child.source_keyon_requested&&!failed)||child.next_source_address!=0x4974C||
       !sequence||sequence<=m.last_sequence||sequence<=g.last_sequence)
        return fail(error,"Native parent requires current private command2 child return and original4974C pop");
    try {
        auto next=manager;Memory memory{AudioResourceManagerAccess::state(next)};const auto base=m.manager.coordinate,logical=selected_bank_member(g);
        if(memory.read(base+0x0C)!=0x496F8||memory.read(base+0x4C)||memory.read(base+0x48)!=logical||
           (child.completion_attempted?memory.read(base+0x3C,2)!=4u:
            (memory.read(base+0x3C,2)!=2u&&memory.read(base+0x3C,2)!=12u))||memory.read(logical+8)!=base||memory.read(logical+12)!=g.root_coordinate||
           memory.read(logical+0x3A,1)!=(failed?0u:2u)||memory.read(logical+0x10)!=child.physical_coordinate)
            return fail(error,"Native parent cached child result/current logical ownership differs");
        AudioManagerQueueReceipt pop;if(!pop_audio_manager_command(manager_profile,sequence,next,pop,error))return false;
        Memory after{AudioResourceManagerAccess::state(next)};after.write(base+0x60,pop.relative_delay,0x4975C);
        AudioManagerChildReturnReceipt receipt;receipt.known=true;receipt.callback_delay=pop.relative_delay;
        receipt.callback_returned=pop.relative_delay!=0;receipt.zero_delay_pending=!receipt.callback_returned;
        receipt.cached_opcode=after.read(base+0x3C,2);receipt.next_source_address=receipt.callback_returned?0x49770:0x4971C;
        AudioResourceManagerAccess::state(manager)=std::move(AudioResourceManagerAccess::state(next));result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Native parent pop allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

bool prepare_audio_kind1_cold_dispatch(const std::filesystem::path& gam,AudioKind1ColdDispatchProfile& profile,std::string& error){
    error.clear();std::ifstream file(gam,std::ios::binary);if(!file)return fail(error,"Original kind1 cold dispatcher source unavailable");
    struct Span {unsigned offset,size;std::uint64_t hash;};const Span spans[]={{240308,128,8726965498576203523ull},{239472,188,18251705575827196581ull},{229472,356,17821725449795248954ull},{229196,104,1051424939427072940ull},{377172,44,14202189906447442615ull}};
    std::array<unsigned char,356> bytes{};
    for(const auto& span:spans){file.seekg(span.offset);file.read(reinterpret_cast<char*>(bytes.data()),span.size);
        if(file.gcount()!=std::streamsize(span.size))return fail(error,"Original kind1 cold dispatcher source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<span.size;++n){hash^=bytes[n];hash*=1099511628211ull;}
        if(hash!=span.hash)return fail(error,"Original kind1 cold dispatcher source differs");
    }
    profile.ready_=true;return true;
}
bool dispatch_cold_audio_kind1_manager(const AudioKind1ColdDispatchProfile& profile,std::uint64_t sequence,
    const OwnedAudioServiceTail& tail,OwnedAudioResourceManager& manager,AudioKind1ColdDispatchReceipt& result,std::string& error){
    error.clear();const auto& m=manager.snapshot();const auto& t=tail.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||m.source_allocation_failed||
       (m.published_coordinate!=0x7887C&&!source_audio_stream_manager_coordinate(m.published_coordinate))||m.published_value!=m.manager.coordinate||
       !t.known||!t.returned||m.tail_generation!=t.generation||m.engine.coordinate!=t.engine.coordinate||
       m.manager.bytes.size()!=100||m.auxiliary.bytes.size()!=40||!sequence||sequence<=m.last_sequence||sequence<=t.last_sequence||
       sequence>std::numeric_limits<std::uint64_t>::max()-1024)
        return fail(error,"Cold kind1 dispatcher needs genuine current second/third manager/canonical engine/order");
    try {
        auto n=m;n.engine=t.engine;Memory mem{n};const auto base=n.manager.coordinate,q=base+0x20;
        const auto cap=mem.read(q+24),expected=m.published_coordinate==0x7887C?128u:64u;
        if(cap!=expected||n.commands.bytes.size()!=std::size_t(cap)*28||mem.read(q+16)>cap||mem.read(q+20)>cap||
           mem.read(base+8)!=t.engine.coordinate||mem.read(base+0x0C)!=0x4A2B4||mem.read(base+0x4C)!=1||
           mem.read(base+4)!=n.auxiliary.coordinate||mem.read(base+0x18)!=0)
            return fail(error,"Cold kind1 requires original capacity128/64/callback4A2B4 and empty active logical list");
        auto signed_value=[](std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;};
        AudioKind1ColdDispatchReceipt receipt;receipt.known=true;receipt.capacity=cap;
        for(unsigned step=0;step<512;++step){
            if(mem.read(base+0x3C,2)!=0)return fail(error,"Cold kind1 cached handler outside qualified opcode0 domain");
            auto delay=mem.read(base+0x58);const auto node=mem.read(q);
            if(node){
                mem.unlink(node);mem.copy16(node+12,base+0x3C);std::uint32_t previous=q+8;unsigned visited=0;
                for(;;){
                    const auto current=mem.read(previous);
                    if(!current){mem.write(node+8,delay,0x47948);break;}
                    if(++visited>cap)return fail(error,"Cold kind1 pending queue cycle differs");
                    const auto old=mem.read(current+8);
                    if(signed_value(delay)<signed_value(old)){mem.write(node+8,delay,0x47960);mem.write(current+8,old-delay,0x47974);break;}
                    delay-=old;previous=current;
                }
                const auto count=mem.read(q+16)+1,highwater=mem.read(q+20);
                mem.write(q+16,count,0x47998);if(signed_value(highwater)<signed_value(count))mem.write(q+20,count,0x4799C);
                mem.prepend(node,previous);
            }
            ++sequence;
            const auto counter=mem.read(n.engine.coordinate+0x48),old_counter=mem.read(n.auxiliary.coordinate+0xC);
            receipt.counter=counter;receipt.counter_delta=counter-old_counter;
            mem.write(n.auxiliary.coordinate+0xC,counter,0x49FBC);
            // Active-group head is genuinely zero:49E5C/49778 are not skipped.
            ++receipt.handlers_executed;
            std::uint32_t returned=0;const auto pending=mem.read(q+8);
            if(pending){
                const auto count=mem.read(q+16);if(!count||count>cap)return fail(error,"Cold kind1 pop underflow/capacity unqualified");
                mem.unlink(pending);mem.copy16(base+0x3C,pending+12);mem.prepend(pending,q);
                returned=mem.read(pending+8);mem.write(q+16,count-1,0x478B8);
            }
            ++sequence;++receipt.commands_popped;mem.write(base+0x60,returned,0x4A318);
            if(returned){receipt.callback_returned=true;receipt.callback_delay=returned;receipt.next_source_address=0x4A32C;break;}
            if(step==511){receipt.native_limit_reached=true;receipt.next_source_address=0x4A2D8;}
        }
        n.last_sequence=sequence;receipt.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(n);result=receipt;return true;
    }catch(const std::bad_alloc&){return fail(error,"Cold kind1 allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}
bool bind_cold_audio_kind1_auxiliary(const OwnedAudioKind1Prefix& prefix,OwnedAudioResourceManager& manager,std::string& error){
    const auto& k=prefix.snapshot();const auto& m=manager.snapshot();
    if(!k.known||!m.known||!m.returned||m.published_coordinate!=0x7887C||m.generation!=k.storage.generation||
       m.manager.coordinate!=k.storage.manager.coordinate||!m.auxiliary.bytes.empty()||k.auxiliary.bytes.size()!=40||k.auxiliary.known.size()!=40)
        return fail(error,"Cold kind1 auxiliary needs genuine prior prefix-owned second-manager view");
    try {auto n=m;Memory memory{n};
        if(memory.read(n.manager.coordinate+4)!=k.auxiliary.coordinate)return fail(error,"Cold kind1 current auxiliary pointer differs from genuine prefix owner");
        n.auxiliary=k.auxiliary;AudioResourceManagerAccess::state(manager)=std::move(n);error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Cold kind1 auxiliary view binding allocation refused");}
    catch(const std::logic_error& e){error=e.what();return false;}
}
bool reconcile_cold_audio_kind1_prefix(const OwnedAudioResourceManager& manager,const OwnedAudioServiceTail& tail,OwnedAudioKind1Prefix& prefix,std::string& error){
    const auto& m=manager.snapshot();const auto& k=prefix.snapshot();const auto& t=tail.snapshot();
    if(!t.known||m.tail_generation!=t.generation||m.engine.coordinate!=t.engine.coordinate||!m.known||!m.returned||m.published_coordinate!=0x7887C||!k.known||m.manager.coordinate!=k.storage.manager.coordinate||
       m.generation!=k.storage.generation||m.auxiliary.coordinate!=k.auxiliary.coordinate||m.auxiliary.bytes.size()!=k.auxiliary.bytes.size())
        return fail(error,"Cold kind1 prefix alias requires actual same second manager/auxiliary");
    try {auto n=k;n.storage=m;
        // A third-callback yield may leave the second historical engine copy.
        // Keep canonical IRQ state even though that second callback did not run.
        n.storage.engine=t.engine;n.storage.last_sequence=std::max(k.storage.last_sequence,m.last_sequence);
        n.auxiliary=m.auxiliary;n.last_sequence=std::max(k.last_sequence,m.last_sequence);
        AudioResourceManagerAccess::prefix(prefix)=std::move(n);error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Cold kind1 prefix alias allocation refused");}
}

bool plan_audio_frame_tick(const AudioFramePrefixProfile& profile,std::uint64_t sequence,
    const OwnedAudioServiceTail& tail,OwnedAudioFrameTick& out,std::string& error){
    const auto& t=tail.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!t.known||!t.returned||!t.engine.coordinate||out.snapshot().known||
       !sequence||sequence<=t.last_sequence){error="Frame tick requires current nonnull source owner and fresh continuation";return false;}
    try{AudioResourceManagerSnapshot work;work.engine=t.engine;
        if(work.engine.bytes.size()!=work.engine.known.size())throw std::logic_error("Frame tick engine knowledge extent differs");
        for(auto k:work.engine.known)if(k>1)throw std::logic_error("Frame tick engine knowledge invalid");
        Memory memory{work};AudioFrameTickSnapshot state;state.engine_before=t.engine;
        source_audio_frame_tick(memory,state);state.engine_after=std::move(work.engine);
        state.known=true;state.tail_generation=t.generation;state.last_sequence=sequence;
        AudioResourceManagerAccess::frame_tick(out)=std::move(state);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool capture_audio_manager_schedule(const AudioFramePrefixProfile& profile,std::uint64_t sequence,
    const OwnedAudioResourceManager& manager,OwnedAudioManagerSchedule& out,std::string& error){
    const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!m.known||!m.returned||!m.published||
       !source_audio_manager_coordinate(m.published_coordinate)||out.snapshot().known||!sequence||sequence<=m.last_sequence){error="Manager schedule requires current source owner and fresh capture";return false;}
    try{auto copy=m;Memory memory{copy};const auto base=m.manager.coordinate;
        if(memory.read(base+8)!=m.engine.coordinate)throw std::logic_error("Manager schedule engine authority differs");
        AudioManagerScheduleSnapshot state;state.tick=memory.read(m.engine.coordinate+0xa8);state.old_due=memory.read(base+0x54);
        state.eligible=state.old_due<state.tick;
        const auto kind=m.published_coordinate==0x78878?0u:1u,callback=kind?0x4a2b4u:0x496f8u;
        if(state.eligible&&(memory.read(base+0xc)!=callback||memory.read(base+0x4c)!=kind))throw std::logic_error("Manager schedule eligible source callback/kind differs");
        state.known=true;state.manager=base;state.manager_generation=m.generation;state.entry_manager_sequence=m.last_sequence;state.last_sequence=sequence;
        state.next_source_address=state.eligible?0x4a410:0x4a43c;
        AudioResourceManagerAccess::schedule(out)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_audio_manager_schedule_after_stream(const AudioFramePrefixProfile& profile,std::uint64_t sequence,
    const OwnedAudioStreamDispatch& child,OwnedAudioResourceManager& manager,OwnedAudioManagerSchedule& out,std::string& error){
    const auto& before=out.snapshot();const auto& c=child.snapshot();const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!before.known||!before.eligible||before.resumed||!c.known||
       !c.callback_returned||c.handler_pending||c.native_limit_reached||c.next_source_address!=0x4a32c||!c.callback_delay||
       c.manager!=before.manager||c.manager_generation!=before.manager_generation||m.manager.coordinate!=before.manager||
       m.generation!=before.manager_generation||m.last_sequence!=c.last_sequence||c.last_sequence<=before.last_sequence||
       !sequence||sequence<=c.last_sequence){error="Manager scheduler needs SAME eligible genuine returned4A2B4 callback";return false;}
    try{auto next=m;Memory memory{next};auto state=before;
        if(memory.read(m.engine.coordinate+0xa8)!=before.tick||memory.read(before.manager+0x54)!=before.old_due)
            throw std::logic_error("Manager scheduler tick/due changed during pending callback");
        state.returned_delay=c.callback_delay;state.next_due=source_audio_manager_delay(memory,before.manager,c.callback_delay);
        state.callback_due_again=state.next_due<memory.read(m.engine.coordinate+0xa8);
        state.next_source_address=state.callback_due_again?0x4a408:0x4a43c;state.resumed=true;state.last_sequence=sequence;next.last_sequence=sequence;
        AudioResourceManagerAccess::state(manager)=std::move(next);AudioResourceManagerAccess::schedule(out)=state;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool dispatch_scheduled_audio_bank(const AudioFramePrefixProfile& profile,std::uint64_t sequence,
    const OwnedAudioBankGroup& group,AudioEngineRegion& hardware,OwnedAudioResourceManager& manager,
    OwnedAudioManagerSchedule& out,AudioManagerDispatchReceipt& receipt,std::string& error,const AudioEngineRegion* bank_descriptors,OwnedProcessFrameBudget* current_process){
    const auto& before=out.snapshot();const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!before.known||!before.eligible||before.resumed||
       m.published_coordinate!=0x78878||m.manager.coordinate!=before.manager||m.generation!=before.manager_generation||
       m.last_sequence!=before.entry_manager_sequence||!sequence||sequence<=before.last_sequence){error="Bank scheduler requires SAME eligible captured native callback";return false;}
    try{auto next=manager;OwnedProcessFrameBudget process;if(current_process)process=*current_process;auto pool=hardware;auto state=before;AudioManagerDispatchReceipt result;
        if(!dispatch_audio_manager_prefix(profile.dispatch,profile.manager,sequence,group,next,result,error,&pool,bank_descriptors,current_process?&process:nullptr))return false;
        if(result.returned){
            auto& n=AudioResourceManagerAccess::state(next);Memory memory{n};
            if(memory.read(n.engine.coordinate+0xa8)!=before.tick||memory.read(before.manager+0x54)!=before.old_due)
                throw std::logic_error("Bank callback changed pending scheduler tick/due");
            state.returned_delay=result.callback_delay;state.next_due=source_audio_manager_delay(memory,before.manager,result.callback_delay);
            state.callback_due_again=state.next_due<memory.read(n.engine.coordinate+0xa8);
            state.next_source_address=state.callback_due_again?0x4a408:0x4a43c;state.resumed=true;
            if(n.last_sequence==UINT64_MAX)throw std::logic_error("Bank schedule return sequence exhausted");
            state.last_sequence=++n.last_sequence;
        }
        manager=std::move(next);hardware=std::move(pool);AudioResourceManagerAccess::schedule(out)=state;receipt=std::move(result);if(current_process)*current_process=std::move(process);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool resume_scheduled_audio_bank_child(const AudioFramePrefixProfile& profile,std::uint64_t sequence,
    const AudioBankChannelLaunchReceipt& child,const OwnedAudioBankGroup& group,AudioEngineRegion& hardware,
    OwnedAudioResourceManager& manager,OwnedAudioManagerSchedule& out,AudioManagerDispatchReceipt& receipt,std::string& error,const AudioEngineRegion* bank_descriptors,OwnedProcessFrameBudget* current_process){
    const auto& before=out.snapshot();const auto& m=manager.snapshot();
    if(!AudioResourceManagerAccess::ready(profile)||!before.known||!before.eligible||before.resumed||m.published_coordinate!=0x78878||
       m.manager.coordinate!=before.manager||m.generation!=before.manager_generation||!sequence||sequence<=before.last_sequence){error="Bank child needs SAME pending eligible source scheduler";return false;}
    try{auto next=manager;OwnedProcessFrameBudget process;if(current_process)process=*current_process;auto pool=hardware;auto state=before;AudioManagerChildReturnReceipt parent;
        if(!resume_first_audio_manager_after_child(profile.dispatch,profile.manager,sequence,child,group,next,parent,error))return false;
        AudioManagerDispatchReceipt result;result.known=true;result.commands_popped=1;
        if(parent.callback_returned){result.returned=true;result.callback_delay=parent.callback_delay;result.cached_opcode=parent.cached_opcode;}
        else if(!dispatch_audio_manager_prefix(profile.dispatch,profile.manager,next.snapshot().last_sequence+1,group,next,result,error,&pool,bank_descriptors,current_process?&process:nullptr))return false;
        if(result.returned){auto& n=AudioResourceManagerAccess::state(next);Memory memory{n};
            if(memory.read(n.engine.coordinate+0xa8)!=before.tick||memory.read(before.manager+0x54)!=before.old_due)
                throw std::logic_error("Bank child scheduler tick/due changed");
            state.returned_delay=result.callback_delay;state.next_due=source_audio_manager_delay(memory,before.manager,result.callback_delay);
            state.callback_due_again=state.next_due<memory.read(n.engine.coordinate+0xa8);state.next_source_address=state.callback_due_again?0x4a408:0x4a43c;state.resumed=true;
            if(n.last_sequence==UINT64_MAX)throw std::logic_error("Bank child return sequence exhausted");
            state.last_sequence=++n.last_sequence;
        }
        manager=std::move(next);hardware=std::move(pool);AudioResourceManagerAccess::schedule(out)=state;receipt=std::move(result);if(current_process)*current_process=std::move(process);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool prepare_audio_frame_prefix(const std::filesystem::path& gam,AudioFramePrefixProfile& out,std::string& error){
    AudioFramePrefixProfile p;
    if(!prepare_audio_resource_manager(gam,p.manager,error)||!prepare_audio_manager_dispatch(gam,p.dispatch,error)||
       !prepare_audio_kind1_cold_dispatch(gam,p.cold,error)||!prepare_audio_bank_physical(gam,p.physical,error)||
       !prepare_audio_bank_active_gain(gam,p.gain,error)||!prepare_audio_bank_active_rate(gam,p.rate,error)||
       !prepare_audio_bank_channel_launch(gam,p.launch,error))return false;
    std::ifstream file(gam,std::ios::binary);std::array<unsigned char,332> bytes{};
    const std::array<std::array<std::uint64_t,3>,2> spans{{{{0x4A334-0xF800,308,14918099816150721434ull}},{{0x46FE8-0xF800,332,14989888099737684774ull}}}};
    for(const auto& span:spans){file.seekg(std::streamoff(span[0]));file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(span[1]));
        if(file.gcount()!=std::streamsize(span[1]))return fail(error,"Original frame source truncated");
        std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<span[1];++n)hash=(hash^bytes[n])*1099511628211ull;
        if(hash!=span[2])return fail(error,"Original frame source changed");
    }
    p.ready_=true;out=std::move(p);error.clear();return true;
}
bool execute_audio_frame_prefix(const AudioFramePrefixProfile& p,std::uint64_t sequence,
    const OwnedAudioBankLoadPrefix& bank,const OwnedAudioBankGroup& group,
    OwnedAudioResourceManager& first,OwnedAudioResourceManager& second,OwnedAudioResourceManager& third,
    OwnedAudioServiceTail& tail,OwnedAudioStreamingServices& services,OwnedAudioKind1Voice& voice,
    OwnedAudioKind1Prefix& prefix,OwnedAudioKind1IRQ& irq,AudioFramePrefixReceipt& result,std::string& error){
    const auto& t=tail.snapshot();const auto& ss=services.snapshot();const auto& v=voice.snapshot();
    const auto& k=prefix.snapshot();const auto& i=irq.snapshot();
    const auto last=std::max({t.last_sequence,ss.last_sequence,v.last_sequence,k.last_sequence,i.last_sequence,
        first.snapshot().last_sequence,second.snapshot().last_sequence,third.snapshot().last_sequence});
    if(!AudioResourceManagerAccess::ready(p)||!t.known||!t.returned||!ss.known||!v.known||!k.known||!i.known||
       !sequence||sequence<=last||sequence>std::numeric_limits<std::uint64_t>::max()-0x400000ull)
        return fail(error,"Frame needs genuine current owners and bounded sequence");
    for(const auto* view:{&ss.engine,&v.engine,&k.storage.engine,&i.engine})
        if(view->coordinate!=t.engine.coordinate||view->bytes!=t.engine.bytes||view->known!=t.engine.known)
            return fail(error,"Frame canonical engine aliases differ");
    const OwnedAudioResourceManager* originals[]={&third,&second,&first};
    const std::uint32_t publications[]={0x78880,0x7887C,0x78878};
    for(unsigned n=0;n<3;++n){const auto& m=originals[n]->snapshot();
        if(!m.known||!m.returned||m.tail_generation!=t.generation||m.engine.coordinate!=t.engine.coordinate||m.published_coordinate!=publications[n])
            return fail(error,"Frame three published same-engine managers unavailable");
    }
    try {
        auto nf=first;auto ns=second;auto nd=third;auto nt=tail;auto nservices=services;
        auto nv=voice;auto nk=prefix;auto ni=irq;AudioFramePrefixReceipt receipt;receipt.known=true;
        auto& f=AudioResourceManagerAccess::state(nf);f.engine=t.engine;Memory engine{f};const auto base=f.engine.coordinate;
        AudioFrameTickSnapshot tick;source_audio_frame_tick(engine,tick);
        receipt.old_tick=tick.old_tick;receipt.raw_step=tick.raw_step;receipt.tick=tick.tick;receipt.writes=tick.writes;
        if(engine.read(base)!=nd.snapshot().manager.coordinate||
           Memory{AudioResourceManagerAccess::state(nd)}.read(nd.snapshot().manager.coordinate)!=ns.snapshot().manager.coordinate||
           Memory{AudioResourceManagerAccess::state(ns)}.read(ns.snapshot().manager.coordinate)!=nf.snapshot().manager.coordinate||
           engine.read(nf.snapshot().manager.coordinate)!=0)
            return fail(error,"Frame actual third-second-first list differs");
        // Real46FE8 branches skip unavailable resource/CD work ONLY in this
        // current idle domain. This is not a replacement for that work.
        if(engine.read(base+0xC8)!=0||(engine.read(base+0x90)&2))
            return fail(error,"Frame46FE8 active resource/CD path not restored");
        AudioResourceManagerAccess::tail(nt).engine=f.engine;
        AudioResourceManagerAccess::tail(nt).last_sequence=sequence++;
        AudioResourceManagerAccess::services(nservices).engine=f.engine;
        AudioResourceManagerAccess::voice(nv).engine=f.engine;
        AudioResourceManagerAccess::prefix(nk).storage.engine=f.engine;
        AudioResourceManagerAccess::irq(ni).engine=f.engine;
        if(ns.snapshot().auxiliary.bytes.empty()&&!bind_cold_audio_kind1_auxiliary(nk,ns,error))return false;
        OwnedAudioResourceManager* managers[]={&nd,&ns,&nf};
        bool yielded=false;
        for(unsigned index=0;index<3&&!yielded;++index){
            auto& current=*managers[index];auto& state=AudioResourceManagerAccess::state(current);state.engine=nt.snapshot().engine;
            Memory mem{state};const auto address=state.manager.coordinate;
            while(mem.read(address+0x54)<receipt.tick){
                if(receipt.callbacks>=512){yielded=true;receipt.native_yield=true;receipt.next_source_address=0x4A408;break;}
                std::uint32_t delay=0;bool returned=false;
                const auto write_begin=state.writes.size();
                if(index<2){
                    AudioKind1ColdDispatchReceipt cold;
                    if(!dispatch_cold_audio_kind1_manager(p.cold,sequence,nt,current,cold,error))return false;
                    sequence=cold.last_sequence+1;delay=cold.callback_delay;returned=cold.callback_returned;
                }else{
                    AudioManagerDispatchReceipt dispatch;
                    if(!dispatch_audio_manager_prefix(p.dispatch,p.manager,sequence,group,current,dispatch,error,&AudioResourceManagerAccess::voice(nv).physical_records))return false;
                    sequence=current.snapshot().last_sequence+1;delay=dispatch.callback_delay;returned=dispatch.returned;
                    receipt.completion_events.insert(receipt.completion_events.end(),dispatch.completion_events.begin(),dispatch.completion_events.end());
                    AudioResourceManagerAccess::tail(nt).engine=state.engine;
                    AudioResourceManagerAccess::services(nservices).engine=state.engine;
                    AudioResourceManagerAccess::voice(nv).engine=state.engine;
                    AudioResourceManagerAccess::prefix(nk).storage.engine=state.engine;
                    AudioResourceManagerAccess::irq(ni).engine=state.engine;
                    if(dispatch.handler_pending){
                        if(dispatch.next_handler!=0x48538)return fail(error,"Frame actual first callback handler not restored");
                        if(!prepare_first_audio_bank_physical(p.physical,sequence++,current,group,nt,nservices,nv,nk,ni,receipt.physical,error))return false;
                        if(!receipt.physical.acquired){
                            receipt.writes.insert(receipt.writes.end(),state.writes.begin()+write_begin,state.writes.end());
                            yielded=true;receipt.native_yield=true;receipt.next_source_address=receipt.physical.next_source_address;break;
                        }
                        if(!apply_first_audio_bank_active_gain(p.gain,sequence++,receipt.physical,bank,current,group,nt,nservices,nv,nk,ni,receipt.gain,error)||
                           !apply_first_audio_bank_active_rate(p.rate,sequence++,receipt.physical,receipt.gain,current,group,nt,nservices,nv,nk,ni,receipt.rate,error)||
                           !launch_first_audio_bank_channel(p.launch,p.manager,sequence,receipt.physical,receipt.rate,bank,current,group,nt,nservices,nv,nk,ni,receipt.launch,error))return false;
                        sequence=current.snapshot().last_sequence+1;
                        if(!resume_first_audio_manager_after_child(p.dispatch,p.manager,sequence++,receipt.launch,group,current,receipt.parent,error))return false;
                        delay=receipt.parent.callback_delay;returned=receipt.parent.callback_returned;
                    }
                }
                ++receipt.callbacks;++receipt.manager_callbacks[index];
                receipt.writes.insert(receipt.writes.end(),state.writes.begin()+write_begin,state.writes.end());
                if(!returned){yielded=true;receipt.native_yield=true;receipt.next_source_address=0x4A410;break;}
                // Read M54 AFTER callback, then add raw returnedV0, wrapped.
                source_audio_manager_delay(mem,address,delay);receipt.writes.push_back(state.writes.back());
                state.last_sequence=sequence++;
            }
        }
        // Historical manager mirrors always receive the final current engine.
        for(auto* owner:managers)AudioResourceManagerAccess::state(*owner).engine=nt.snapshot().engine;
        if(!reconcile_cold_audio_kind1_prefix(ns,nt,nk,error))return false;
        receipt.callbacks_completed=!yielded;receipt.flush_pending=!yielded;
        if(!yielded)receipt.next_source_address=0x47D78;
        receipt.last_sequence=sequence;
        AudioResourceManagerAccess::tail(nt).last_sequence=sequence;
        AudioResourceManagerAccess::services(nservices).last_sequence=sequence;
        AudioResourceManagerAccess::voice(nv).last_sequence=sequence;
        AudioResourceManagerAccess::prefix(nk).last_sequence=sequence;
        AudioResourceManagerAccess::irq(ni).last_sequence=sequence;
        first=std::move(nf);second=std::move(ns);third=std::move(nd);tail=std::move(nt);
        services=std::move(nservices);voice=std::move(nv);prefix=std::move(nk);irq=std::move(ni);
        result=std::move(receipt);error.clear();return true;
    }catch(const std::bad_alloc&){return fail(error,"Frame allocation refused before publication");}
    catch(const std::logic_error& e){error=e.what();return false;}
}

}
