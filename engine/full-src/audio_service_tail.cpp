#include "audio_service_tail.h"
#include "audio_reverb_mode.h"
#include <fstream>
#include <new>
namespace hp1native {
struct AudioServiceTailAccess {
    static bool ready(const AudioReverbModeProfile& p){return p.ready_;}
    static const auto& mode_workspace(const AudioReverbModeProfile& p){return p.workspace_;}
    static const auto& mode_reserve(const AudioReverbModeProfile& p){return p.reserve_;}
    static const auto& mode_preset(const AudioReverbModeProfile& p){return p.preset_;}
    static bool ready(const AudioServiceTailProfile& p){return p.ready_;}
    static const auto& heap(const AudioServiceTailProfile& p){return p.heap_;}
    static auto workspace(const AudioServiceTailProfile& p){return p.workspace1_;}
    static const auto& preset(const AudioServiceTailProfile& p){return p.preset1_;}
    static const auto& reserve(const AudioServiceTailProfile& p){return p.reserve_;}
    static auto& state(OwnedAudioServiceTail& x){return x.state_;}
    static auto& arena(OwnedAudioAddressArena& x){return x.state_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
void store(AudioEngineRegion& x,std::size_t o,std::uint32_t v,unsigned n=4){
    for(unsigned j=0;j<n;++j){x.bytes[o+j]=std::uint8_t(v>>(8*j));x.known[o+j]=1;}
}
bool backing(std::uint32_t a,std::uint32_t n){const auto s=a&0xE0000000u;
    return a&&(a&3u)==0&&(s==0||s==0x80000000u||s==0xA0000000u)&&std::uint64_t(a&0x1FFFFFFFu)+n<=0x200000;}
bool overlaps(std::uint32_t a,std::uint32_t n,std::uint32_t b,std::uint32_t m){
    const auto x=std::uint64_t(a&0x1FFFFFFFu),y=std::uint64_t(b&0x1FFFFFFFu);return x<y+m&&y<x+n;}
bool query(const AudioTailBackendState& b,std::uint32_t workspace,std::uint32_t& out,std::string& e){
    if(!b.shift_known||!b.list_binding_known)return fail(e,"Audio tail SDK query shift/list binding unknown");
    const auto target=workspace<<(b.shift&31);out=0;
    if(!b.sdk_list_coordinate)return true;
    if(b.sdk_entries.size()!=b.sdk_entry_known.size()||!backing(b.sdk_list_coordinate,8))return fail(e,"Audio tail SDK list capture unavailable");
    for(std::size_t i=0;i<b.sdk_entries.size();++i){
        if(std::uint64_t(b.sdk_list_coordinate&0x1FFFFFFFu)+(i+1)*8>0x200000)return fail(e,"Audio tail SDK list bounded extent exceeded");
        if(!b.sdk_entry_known[i][0])return fail(e,"Audio tail SDK entry flags unknown");
        const auto w=b.sdk_entries[i][0];
        if(w&0x80000000u)continue;
        if(w&0x40000000u)return true;
        const auto address=w&0x0FFFFFFFu;
        if(address>=target){out=1;return true;}
        if(!b.sdk_entry_known[i][1])return fail(e,"Audio tail SDK entry size unknown");
        if(target<address+b.sdk_entries[i][1]){out=1;return true;}
    }
    return fail(e,"Audio tail SDK list terminator/query result outside capture");
}
}
bool prepare_audio_reverb_mode(const std::filesystem::path& gam,AudioReverbModeProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);const std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)),{});
    std::uint64_t hash=14695981039346656037ull;for(auto v:b)hash=(hash^v)*1099511628211ull;
    if(b.size()!=432128||hash!=0x01ac5fbd8197d1c9ull)return fail(error,"Original reverb mode/SDK/table source mismatch");
    const auto word=[&](unsigned at){const auto off=at-0xf800;std::uint32_t v=0;for(unsigned j=0;j<4;++j)v|=std::uint32_t(b.at(off+j))<<(8*j);return v;};
    AudioReverbModeProfile p;for(unsigned i=0;i<10;++i){p.workspace_[i]=word(0x7599c+4*i);p.reserve_[i]=word(0x787ac+4*i);
        if(word(0x759cc+68*i)!=0)return fail(error,"Original reverb preset mask differs from qualified all-field table");
        for(unsigned j=0;j<32;++j){const auto at=0x759d0-0xf800+68*i+2*j;p.preset_[i][j]=std::uint16_t(b.at(at)|(std::uint16_t(b.at(at+1))<<8));}}
    p.ready_=true;out=std::move(p);error.clear();return true;
}
bool plan_audio_reverb_workspace(const AudioReverbModeProfile& p,std::uint32_t mode,const OwnedAudioAddressArena& arena,
    AudioReverbWorkspacePlan& out,std::string& error){
    const auto& a=arena.snapshot();
    if(!AudioServiceTailAccess::ready(p)||!a.known||a.descriptor_coordinate!=0x7879c||mode>=10)return fail(error,"Reverb workspace requires current arena and bounded source table index");
    AudioReverbWorkspacePlan n;n.old_limit=a.head_limit;n.return_value=AudioServiceTailAccess::mode_reserve(p)[mode];n.next_limit=a.upper-n.return_value;
    n.writes.push_back({0x46C70,a.descriptor_coordinate+12,n.next_limit,4,false});
    if(n.next_limit<a.head){n.next_limit=a.upper;n.return_value=AudioServiceTailAccess::mode_reserve(p)[0];n.writes.push_back({0x46C88,a.descriptor_coordinate+12,n.next_limit,4,false});}
    n.returned=true;out=std::move(n);error.clear();return true;
}
bool execute_audio_reverb_workspace(const AudioReverbModeProfile& p,std::uint32_t mode,std::uint64_t sequence,
    OwnedAudioAddressArena& arena,AudioReverbWorkspacePlan& out,std::string& error){
    if(!sequence||sequence<=arena.snapshot().last_sequence)return fail(error,"Reverb arena source store sequence stale");
    AudioReverbWorkspacePlan plan;if(!plan_audio_reverb_workspace(p,mode,arena,plan,error))return false;
    const auto limit=plan.next_limit;out=std::move(plan);auto& a=AudioServiceTailAccess::arena(arena);a.head_limit=limit;a.last_sequence=sequence;return true;
}
bool plan_audio_reverb_mode(const AudioReverbModeProfile& p,const AudioEngineRegion& attrs,
    const AudioTailBackendState& before,AudioReverbModePlan& out,std::string& error){
    if(!AudioServiceTailAccess::ready(p)||attrs.bytes.size()!=20||attrs.known.size()!=20)return fail(error,"Reverb mode needs qualified source/current20-byte attributes");
    try{
        const auto read=[&](unsigned at,unsigned width=4){std::uint32_t v=0;for(unsigned j=0;j<width;++j){if(attrs.known.at(at+j)!=1)throw std::logic_error("Reverb mode consumed attribute unknown");v|=std::uint32_t(attrs.bytes.at(at+j))<<(8*j);}return v;};
        for(auto k:attrs.known)if(k>1)throw std::logic_error("Reverb mode knowledge mask invalid");
        AudioReverbModePlan n;n.backend=before;auto& b=n.backend;const auto flags=read(0);const bool all=flags==0,setMode=all||(flags&1);
        bool changed=false,delay=false,feedback=false,clear=false,leftKnown=before.volumes_known,rightKnown=before.volumes_known;std::uint32_t presetMask=0;std::array<std::uint16_t,32> preset{};
        const auto cache=[&](unsigned pc,unsigned address,unsigned value,unsigned width=4){n.writes.push_back({pc,address,value,width,false});};
        const auto control=[&](unsigned pc,unsigned offset,unsigned value){b.registers.at(offset/2)=std::uint16_t(value);b.register_known.at(offset/2)=1;n.writes.push_back({pc,offset,value,2,true});};
        const auto finish=[&](std::uint32_t value){n.returned=true;n.return_value=value;out=std::move(n);error.clear();return true;};
        if(setMode){auto mode=read(4);clear=(mode&0x100)!=0;mode&=~0x100u;
            if(mode>=10)return finish(0xffffffffu);
            n.query_observed=true;n.query_argument=AudioServiceTailAccess::mode_workspace(p)[mode];
            if(!query(before,n.query_argument,n.query_return,error))return false;
            if(n.query_return)return finish(0xffffffffu);
            changed=n.mode_changed=true;b.mode=mode;b.mode_known=true;cache(0x5ff18,0x70f20,mode);
            b.workspace=n.query_argument;b.workspace_known=true;cache(0x5ff50,0x70f18,b.workspace);preset=AudioServiceTailAccess::mode_preset(p)[mode];
            b.delay_known=b.feedback_known=true;
            if(mode==7){b.delay=b.feedback=127;cache(0x5ff98,0x70f2c,127);cache(0x5ffa0,0x70f28,127);}
            else if(mode==8){b.feedback=0;b.delay=127;cache(0x5ffa4,0x70f2c,0);cache(0x5ffac,0x70f28,127);}
            else{b.feedback=b.delay=0;cache(0x5ffb8,0x70f2c,0);cache(0x5ffbc,0x70f28,0);}
        }
        const auto special_mode=[&](){if(!b.mode_known)throw std::logic_error("Reverb current cached mode unknown");return b.mode>=7&&b.mode<9;};
        const auto asr=[](std::uint32_t v,unsigned shift){return(v>>shift)|((v&0x80000000u)?(~std::uint32_t(0)<<(32-shift)):0u);};
        const auto divide=[&](std::uint32_t v){const auto a=v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000ll;
            const auto product=a*(std::int64_t(0x81020409u)-0x100000000ll);const auto high=std::uint32_t(std::uint64_t(product)>>32);
            return std::uint32_t(asr(high+v,6)-asr(v,31));};
        if((all||(flags&8))&&special_mode()){
            delay=true;if(!changed){preset=AudioServiceTailAccess::mode_preset(p)[b.mode];presetMask=0x0c011c00;}
            const auto value=read(12);b.delay=value;b.delay_known=true;cache(0x60070,0x70f28,value);
            const auto twice=divide(value<<13),once=divide(value<<12);
            preset[10]=std::uint16_t(twice-preset[0]);preset[11]=std::uint16_t(once-preset[1]);preset[16]=std::uint16_t(preset[17]+once);
            preset[12]=std::uint16_t(preset[13]+once);preset[27]=std::uint16_t(preset[29]+once);preset[26]=std::uint16_t(preset[28]+once);
        }
        if((all||(flags&16))&&special_mode()){
            feedback=true;if(!changed){if(!delay){preset=AudioServiceTailAccess::mode_preset(p)[b.mode];presetMask=0x80;}else presetMask|=0x80;}
            const auto value=read(16);b.feedback=value;b.feedback_known=true;cache(0x60198,0x70f2c,value);
            preset[7]=std::uint16_t(divide(std::uint32_t((value<<7)+value)<<8));
        }
        bool restore=false;
        if(changed){
            if(!b.register_known[0x1aa/2])throw std::logic_error("Reverb current write-control unknown");
            restore=(b.registers[0x1aa/2]&0x80)!=0;
            if(restore)control(0x601f0,0x1aa,b.registers[0x1aa/2]&0xff7f);
            control(0x60264,0x184,0);control(0x60268,0x186,0);b.volume_left=b.volume_right=0;leftKnown=rightKnown=true;
            cache(0x60274,0x70f24,0,2);cache(0x60278,0x70f26,0,2);
        }else{
            if(all||(flags&2)){const auto v=read(8,2);control(0x60214,0x184,v);b.volume_left=std::uint16_t(v);leftKnown=true;cache(0x60220,0x70f24,v,2);}
            if(all||(flags&4)){const auto v=read(10,2);control(0x60244,0x186,v);b.volume_right=std::uint16_t(v);rightKnown=true;cache(0x60254,0x70f26,v,2);}
        }
        if(changed||delay||feedback){n.preset_written=true;
            for(unsigned j=0;j<32;++j)if(!presetMask||(presetMask&(1u<<j))){const auto pc=j<16?0x69aec+36*j:j==31?0x69f84:0x69d30+40*(j-16);control(pc,0x1c0+2*j,preset[j]);}
        }
        if(clear){n.sample_clear_requested=true;n.sample_clear_mode=b.mode;n.sample_clear_after_writes=n.writes.size();}
        if(changed){control(0x69854,0x1a2,b.workspace);if(restore)control(0x602f4,0x1aa,b.registers[0x1aa/2]|0x80);
            b.reverb_enabled=(b.registers[0x1aa/2]>>7)&1;b.enabled_known=true;}
        b.volumes_known=leftKnown&&rightKnown;return finish(0);
    }catch(const std::exception& e){error=e.what();return false;}
}
bool prepare_audio_service_tail(const std::filesystem::path& gam,AudioServiceTailProfile& out,std::string& e){
    AudioServiceTailProfile p;if(!prepare_front_end_heap(gam,p.heap_,e))return false;
    std::ifstream f(gam,std::ios::binary);std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
    if(b.size()!=432128)return fail(e,"Audio tail qualified GAM read unavailable");
    // Recheck the second read against the same complete source qualification.
    std::uint64_t hash=14695981039346656037ull;for(auto x:b){hash^=x;hash*=1099511628211ull;}
    if(hash!=0x01AC5FBD8197D1C9ull)return fail(e,"Audio tail original source mismatch");
    auto word=[&](std::size_t pc){const auto o=pc-0xF800;return std::uint32_t(b[o])|(std::uint32_t(b[o+1])<<8)|(std::uint32_t(b[o+2])<<16)|(std::uint32_t(b[o+3])<<24);};
    p.workspace1_=word(0x759A0);
    for(unsigned j=0;j<32;++j){const auto o=0x75A14-0xF800+2*j;p.preset1_[j]=std::uint16_t(b[o]|(std::uint16_t(b[o+1])<<8));}
    for(unsigned j=0;j<10;++j)p.reserve_[j]=word(0x787AC+4*j);
    p.ready_=true;out=std::move(p);e.clear();return true;
}
bool execute_audio_service_tail(const AudioServiceTailProfile& p,const AudioServiceTailInput& in,
    const OwnedAudioServiceRecords& prefix,OwnedFrontEndHeap& heap,OwnedAudioAddressArena& arena,
    OwnedAudioServiceTail& out,std::string& e){
    e.clear();const auto& pre=prefix.snapshot();const auto& hs=heap.snapshot();const auto& as=arena.snapshot();
    if(!AudioServiceTailAccess::ready(p)||!in.current_prefix_observed||!in.exclusive_stable_backend_observed||
       !in.current_tables_match_shipped_observed||!in.current_arena_binding_observed||
       !pre.known||pre.execution_stopped||pre.next_source_address!=0x47B64||pre.completed_records!=24||
       in.prefix_generation!=pre.generation||in.heap_generation!=pre.heap_generation||in.heap_generation!=hs.generation||!hs.known||hs.execution_stopped||
       !as.known||as.descriptor_coordinate!=0x7879C||in.arena_generation!=as.generation||
       !in.generation||in.generation<=out.snapshot().generation||!in.sequence||
       in.sequence<=hs.last_sequence||in.sequence<=as.last_sequence||in.sequence<=pre.last_sequence||in.sequence<=out.snapshot().last_sequence||
       pre.engine.bytes.size()!=0x160||pre.engine.known.size()!=0x160||!backing(pre.engine.coordinate,0x160))
        return fail(e,"Audio tail normal prefix/current backend/table/arena/storage/order unavailable");
    try{
        auto nh=heap;auto na=arena;AudioServiceTailSnapshot n;n.engine=pre.engine;n.backend=in.backend;
        n.generation=in.generation;n.last_sequence=in.sequence;n.prefix_generation=pre.generation;
        auto& b=n.backend;
        auto wr=[&](std::uint32_t pc,unsigned o,std::uint16_t v){b.registers[o/2]=v;b.register_known[o/2]=1;n.register_writes.push_back({pc,o,v});};
        auto control=[&](std::uint32_t pc,std::uint16_t mask,std::uint16_t add){
            if(!b.register_known[0x1AA/2])return fail(e,"Audio tail current control halfword unknown");
            wr(pc,0x1AA,std::uint16_t((b.registers[0x1AA/2]&mask)|add));return true;};
        store(n.engine,0x54,0x303);store(n.engine,0x5A,0x3FFF,2);store(n.engine,0x58,0x3FFF,2);
        store(n.engine,0x6C,0);store(n.engine,0x68,0);
        //60508 actual303: main volumes, separate ordered control RMWs.
        wr(0x60508,0x180,0x3FFF);wr(0x60508,0x182,0x3FFF);
        if(!control(0x60508,0xFFFB,0)||!control(0x60508,0xFFFE,0))return false;
        FrontEndHeapCall call;call.observed=true;call.source_address=0x107D4;call.argument=0x700;
        call.generation=in.heap_generation;call.sequence=in.sequence;FrontEndHeapResult alloc;
        if(!execute_front_end_heap(AudioServiceTailAccess::heap(p),call,nh,alloc,e))return false;
        if(!backing(alloc.value,0x700)||overlaps(alloc.value,0x700,n.engine.coordinate,0x160)||
           overlaps(alloc.value,0x700,pre.records.coordinate,std::uint32_t(pre.records.bytes.size())))
            return fail(e,"Audio tail ring RAM/backing overlap: modern atomic refusal");
        n.ring.coordinate=alloc.value;n.ring.bytes.resize(0x700);n.ring.known.resize(0x700);
        store(n.engine,0x38,alloc.value);store(n.engine,0x3C,alloc.value);store(n.engine,0x34,0);store(n.engine,0x30,0);
        for(unsigned i=0;i<64;++i){const auto at=i*28;store(n.ring,at+0x18,0);store(n.ring,at+4,0);store(n.ring,at,alloc.value+(i==63?0:(i+1)*28));}
        //60358(0,0) writes registers followed by shared software volume halves.
        wr(0x60358,0x184,0);wr(0x60358,0x186,0);b.volume_left=b.volume_right=0;b.volumes_known=true;
        //60B78(1): gate equality bypasses query, otherwise complete69A30.
        if(!b.gate_known)return fail(e,"Audio tail reverb gate unknown");
        std::uint32_t q=0;
        if(b.reverb_gate!=1){if(!b.workspace_known)return fail(e,"Audio tail current query workspace unknown");if(!query(b,b.workspace,q,e))return false;}
        b.reverb_enabled=q?0:1;b.enabled_known=true;n.enable_return_value=b.reverb_enabled;
        if(!control(0x60B78,q?0xFF7F:0xFFFF,q?0:0x80))return false;
        //61118(1): query rejection returnsFFFFFFFF and caller still continues.
        if(!query(b,AudioServiceTailAccess::workspace(p),q,e))return false;
        n.preset_return_value=q?0xFFFFFFFFu:0;
        if(!q){
            b.mode=1;b.mode_known=true;b.workspace=AudioServiceTailAccess::workspace(p);b.workspace_known=true;
            b.feedback=0;b.feedback_known=true;b.delay=0;b.delay_known=true;
            const bool restore=(b.registers[0x1AA/2]&0x80)!=0;
            if(restore&&!control(0x61118,0xFF7F,0))return false;
            wr(0x61118,0x184,0);wr(0x61118,0x186,0);b.volume_left=b.volume_right=0;b.volumes_known=true;
            for(unsigned j=0;j<32;++j)wr(0x69AC0,0x1C0+2*j,AudioServiceTailAccess::preset(p)[j]);
            wr(0x69838,0x1A2,std::uint16_t(b.workspace));
            if(restore&&!control(0x61118,0xFFFF,0x80))return false;
        }
        //46C04(7879C,1), wrapped subtraction and unsigned fallback.
        auto& a=AudioServiceTailAccess::arena(na);n.reserve_return_value=AudioServiceTailAccess::reserve(p)[1];
        a.head_limit=a.upper-n.reserve_return_value;
        if(a.head_limit<a.head){a.head_limit=a.upper;n.reserve_return_value=AudioServiceTailAccess::reserve(p)[0];}
        a.last_sequence=in.sequence;
        //5FE08 ignores flags, reads actual software caches. No guessed preset.
        store(n.engine,0x7C,0x1F);
        if(!b.mode_known||!b.delay_known||!b.feedback_known||!b.volumes_known||!b.callback_known)
            return fail(e,"Audio tail retained getter caches/callback unknown");
        store(n.engine,0x80,b.mode);store(n.engine,0x88,b.delay);store(n.engine,0x8C,b.feedback);
        store(n.engine,0x84,b.volume_left,2);store(n.engine,0x86,b.volume_right,2);
        store(n.engine,0x7C,0);n.return_value=b.callback;b.callback=0x46EF8;
        for(auto o:{0x20u,0x24u,0x28u,0x2Cu})store(n.engine,o,0);
        n.known=true;n.returned=true;n.last_completed_source_address=0x47C58;
        heap=std::move(nh);arena=std::move(na);AudioServiceTailAccess::state(out)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio tail native capture/allocation refused");}
}
}
