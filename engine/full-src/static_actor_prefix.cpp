#include "static_actor_prefix.h"
#include "native-spawn-list.h"
#include <limits>
#include <new>
namespace hp1native {
struct StaticActorPrefixAccess {
    static bool ready(const StaticActorPrefixProfile& p){return p.ready_;}
    static const auto& records(const StaticActorPrefixProfile& p){return p.records_;}
    static const auto& arena(const StaticActorPrefixProfile& p){return p.arena_;}
    static auto map(const StaticActorPrefixProfile& p){return p.map_identity_;}
    static auto waypoints(const StaticActorPrefixProfile& p){return p.waypoint_offset_;}
    static const auto& tables(const StaticActorPrefixProfile& p){return p.pose_tables_;}
    static auto actors(const StaticActorPrefixProfile& p){return p.actor_offset_;}
    static auto& normal_list(OwnedStaticActorPrefix& p){return p.published_normal_;}
    static auto& special_list(OwnedStaticActorPrefix& p){return p.published_special_;}
    static const auto& normal_list(const OwnedStaticActorPrefix& p){return p.published_normal_;}
    static const auto& special_list(const OwnedStaticActorPrefix& p){return p.published_special_;}
    static void clear_lists(OwnedStaticActorPrefix& p){p.published_normal_.clear();p.published_special_.clear();}
    static auto parameters(const StaticActorPrefixProfile& p){return p.parameter_offset_;}
    static auto& state(OwnedActorPoolBootstrap& p){return p.state_;}
    static auto& state(OwnedStaticActorPrefix& p){return p.state_;}
    static auto& state(OwnedWordArena& p){return p.state_;}
    static auto scene(const OwnedStaticActorPrefix& p){return p.scene_coordinate_;}
    static void scene(OwnedStaticActorPrefix& p,std::uint32_t v){p.scene_coordinate_=v;}
    static bool owns(const OwnedActorPoolBootstrap& pools,const OwnedWordArena& arena){
        return pools.arena_identity_&&pools.arena_identity_==arena.identity_;}
    static void bind(OwnedStaticActorPrefix& prefix,const OwnedActorPoolBootstrap& pools){prefix.arena_identity_=pools.arena_identity_;}
    static bool owns(const OwnedStaticActorPrefix& prefix,const OwnedActorPoolBootstrap& pools){
        return prefix.arena_identity_&&prefix.arena_identity_==pools.arena_identity_;}
};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint64_t identity(const std::vector<std::uint8_t>& bytes){
    std::uint64_t h=14695981039346656037ULL;
    for(auto b:bytes){h=(h^b)*1099511628211ULL;}return h;
}
struct Store {unsigned offset,width;std::uint32_t value;};
//Actual normal3485C..34978 stores. Embedded collision offsets include E8.
constexpr Store normal_stores[]={
    {0xEE,2,0},{0xF4,2,0xFFFE},{0xF8,4,0x1000},{0x10E,2,0},{0x110,4,0x400},{0x106,1,0},
    {0x120,2,0},{0x11E,2,0},{0x11C,2,0},{0x122,2,0x400},{0x15C,4,0},{0x14C,4,0x1000},
    {0x9C,4,0},{0xA0,4,0},{0xE0,4,0},{0xDC,4,0},{0xA4,4,0},{0x160,4,0},{0x164,4,0},
    {0x168,4,0},{0x152,2,0},{0x116,2,0},{0xD8,4,0},{0x157,1,0xFF},{0x156,1,0xFF},
    {0x154,1,0},{0x134,4,0x1000},{0xD4,2,0x1000},{0xD2,2,0x1000},{0xD0,2,0x1000},
    {0xC8,4,0},{0xCC,4,0},{0x138,4,0},{0x140,2,0x1000},{0x144,4,0},{0x15B,1,0},{0x130,2,0}};
void put(ActorPoolRegion& r,std::size_t slot,unsigned off,unsigned width,std::uint32_t v){
    for(unsigned j=0;j<width;++j){r.bytes[slot+off+j]=std::uint8_t(v>>(8*j));r.byte_known[slot+off+j]=1;}
}
bool free_slot(const ActorPoolRegion& r,std::uint32_t raw,std::uint32_t& index,std::uint32_t& next){
    if(!r.stride||raw<r.base||(raw-r.base)%r.stride){return false;}
    index=(raw-r.base)/r.stride;
    if(index>=r.count||r.bytes.size()!=std::uint64_t(r.count)*r.stride||r.byte_known.size()!=r.bytes.size()){return false;}
    const auto at=std::size_t(index)*r.stride+12;next=0;
    for(unsigned j=0;j<4;++j){if(!r.byte_known[at+j]){return false;}next|=std::uint32_t(r.bytes[at+j])<<(8*j);}
    if(next&&(next<r.base||(next-r.base)%r.stride||(next-r.base)/r.stride>=r.count)){return false;}
    return next!=raw;
}
bool coordinate(std::uint32_t base,std::uint32_t offset,std::uint32_t& out){
    const auto segment=base&0xE0000000u,physical=base&0x1FFFFFFFu;
    if((base&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||physical<0x88744||
        std::uint64_t(physical)+offset+4>0x200000){return false;}
    out=base+offset;return true;
}
bool parameter_span(std::uint32_t base,std::uint64_t offset,std::uint64_t words,std::uint32_t& begin,std::uint32_t& end){
    const auto segment=base&0xE0000000u,physical=base&0x1FFFFFFFu;
    if((base&3)||(offset&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
        physical<0x88744||std::uint64_t(physical)+offset+words*4>0x200000){return false;}
    begin=base+std::uint32_t(offset);end=begin+std::uint32_t(words*4);return true;
}
void unknown_word(ActorPoolRegion& r,std::size_t slot,unsigned off){
    for(unsigned j=0;j<4;++j){r.bytes[slot+off+j]=0;r.byte_known[slot+off+j]=0;}
}
std::int64_t signed_word(std::uint32_t v){return v<0x80000000u?std::int64_t(v):std::int64_t(v)-0x100000000LL;}
}
bool prepare_static_actor_prefix(const std::filesystem::path& gam,const CastleHubLevelRecords& level,
    StaticActorPrefixProfile& out,std::string& error){
    error.clear();try{
        ActorPoolBootstrapProfile pool;
        if(!prepare_actor_pool_bootstrap(gam,level,pool,error)){return false;}
        CastleHubLevelRecords actual;LevelRecordsError failure;
        if(load_castle_hub_records(level.source,actual,&failure)!=LevelRecordsStatus::Ok||actual.dpsx!=level.dpsx){
            return fail(error,"Static prefix own source binding differs");}
        StaticActorPrefixProfile next;
        if(!prepare_word_arena(gam,next.arena_,error)){return false;}
        if(!load_player_pose_tables(gam,next.pose_tables_,error)){return false;}
        next.records_=std::move(actual.actors);next.waypoint_offset_=actual.waypoint_offset;
        const auto parameter_bytes=std::uint64_t(actual.parameters.size())*4;
        if(parameter_bytes>actual.map_offset){return fail(error,"Static parameter table structural extent unavailable");}
        next.parameter_offset_=actual.map_offset-std::uint32_t(parameter_bytes);next.actor_offset_=actual.actor_offset;
        next.map_identity_=identity(actual.dpsx);next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Static prefix profile host allocation refused");}
}
bool begin_static_actor_pass(const StaticActorPrefixProfile& p,const StaticActorPassBeginCall& c,
    OwnedActorPoolBootstrap& pools,OwnedStaticActorPrefix& prefix,std::string& error){
    error.clear();const auto& old=pools.snapshot();
    if(!StaticActorPrefixAccess::ready(p)||!c.observed||c.source_address!=0x36B5C||!old.known||
        !old.globals_reset_sequence||old.next_source_address!=0x36E90||old.static_counters_known||
        c.generation!=old.generation||old.map_identity!=StaticActorPrefixAccess::map(p)||
        !c.sequence||c.sequence<=old.last_sequence||prefix.snapshot().known){
        return fail(error,"Static pass globals/map/phase/generation/order unavailable");}
    StaticActorPrefixSnapshot next;next.known=true;next.generation=c.generation;next.map_identity=old.map_identity;
    next.last_sequence=c.sequence;next.next_source_address=StaticActorPrefixAccess::records(p).empty()?0x36CB8:0x36BAC;
    auto& state=StaticActorPrefixAccess::state(pools);state.static_counters_known=true;state.normal_used=state.special_used=0;
    state.last_sequence=c.sequence;state.next_source_address=next.next_source_address;
    StaticActorPrefixAccess::state(prefix)=next;StaticActorPrefixAccess::clear_lists(prefix);StaticActorPrefixAccess::bind(prefix,pools);return true;
}
bool execute_static_actor_prefix(const StaticActorPrefixProfile& p,const StaticActorPrefixCall& c,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,OwnedStaticActorPrefix& prefix,std::string& error){
    error.clear();const auto& old=pools.snapshot();const auto& previous=prefix.snapshot();const auto& records=StaticActorPrefixAccess::records(p);
    if(!StaticActorPrefixAccess::ready(p)||!c.observed||c.source_address!=0x36BAC||!old.known||!old.static_counters_known||
        !previous.known||previous.pending||!arena.snapshot().known||!StaticActorPrefixAccess::owns(pools,arena)||
        !StaticActorPrefixAccess::owns(prefix,pools)||c.sequence<=arena.snapshot().last_sequence||
        c.generation!=old.generation||c.generation!=previous.generation||c.generation!=arena.snapshot().generation||
        old.map_identity!=StaticActorPrefixAccess::map(p)||previous.map_identity!=old.map_identity||
        c.record_index!=previous.next_record||c.record_index>=records.size()||!c.sequence||
        c.sequence<=old.last_sequence||c.sequence<=previous.last_sequence||
        previous.next_source_address!=0x36BAC||old.next_source_address!=0x36BAC){
        return fail(error,"Static prefix current record/map/phase/generation/order unavailable");}
    const auto& record=records[c.record_index];
    try{
        auto next_pools=pools;auto next_arena=arena;auto next=previous;auto& ps=StaticActorPrefixAccess::state(next_pools);
        next.record_index=c.record_index;next.last_sequence=c.sequence;next.discarded_parameter_words=0;
        next.rotation_padding_known=false;next.matrix_produced=false;next.list_completed=false;next.returned_slot=0;
        next.next_source_record_known=false;next.next_source_record=next.next_source_record_fields=0;
        next.matrix_rotation_known=false;next.matrix_padding_known=false;
        next.matrix_scale_values_known=false;next.matrix_unity_branch_known=false;
        next.matrix_unity_branch=false;next.matrix_gte_invalidated=false;
        next.matrix_unscaled_rotation={};next.matrix_scale_addresses={};next.matrix_scale_values={};
        next.scratch_parameter_cursor_known=false;
        next.scratch_child_output_known=false;next.native_scratch_output_discarded=false;
        next.scratch_child_written=false;next.scratch_child=0;
        if(record.flags&0x400u){
            next.outcome=StaticActorPrefixSnapshot::Outcome::Skipped;next.next_record++;
            //Record-loop continuation is native ownership bookkeeping. No42B60.
            next.next_source_address=next.next_record==records.size()?0x36CB8:0x36BAC;
            ps.last_sequence=c.sequence;ps.next_source_address=next.next_source_address;
            pools=std::move(next_pools);StaticActorPrefixAccess::state(prefix)=next;return true;
        }
        next.special=(record.locals>>16)!=0;
        auto& region=next.special?ps.special:ps.normal;auto& head=next.special?ps.special_free_head:ps.normal_free_head;
        auto& used=next.special?ps.special_used:ps.normal_used;
        const bool capacity=next.special?used<region.count:signed_word(used)<signed_word(region.count);
        if(!capacity||!head){
            if(!record.parameters.empty()&&!c.parameter_cursor_observed){return fail(error,"Static pool exhaustion temporary parameter cursor unavailable");}
            next.outcome=StaticActorPrefixSnapshot::Outcome::PoolExhausted;
            next.discarded_parameter_words=std::uint32_t(record.parameters.size());next.next_record++;
            next.scratch_parameter_cursor=c.parameter_cursor-4*next.discarded_parameter_words;
            next.scratch_parameter_cursor_known=c.parameter_cursor_observed;
            next.next_source_address=next.next_record==records.size()?0x36CB8:0x36BAC;
            ps.last_sequence=c.sequence;ps.next_source_address=next.next_source_address;
            pools=std::move(next_pools);StaticActorPrefixAccess::state(prefix)=next;return true;
        }
        //A source record/waypoint relocation is an explicit caller observation,
        //never a conversion from a host pointer or a fabricated loader receipt.
        std::uint32_t entry=0,waypoint=0;
        if(!c.relocation_observed||(!c.scratch_flags_observed&&!c.discard_temporary_parent_child_output)||!coordinate(c.scene_coordinate,record.entry_offset,entry)||
            (record.first_waypoint_index>=0&&!coordinate(c.scene_coordinate,
                StaticActorPrefixAccess::waypoints(p)+std::uint32_t(record.first_waypoint_index)*36,waypoint))){
            return fail(error,"Static prefix relocation/scratch preimage unavailable");}
        std::uint32_t index=0,following=0;
        if(!free_slot(region,head,index,following)){return fail(error,"Static prefix current free slot unknown/outside pool");}
        next.slot=head;next.slot_index=index;head=following;++used;
        ps.shared_words[next.special?13:11][1]=head;
        next.scratch_child_output_known=c.scratch_flags_observed;
        next.native_scratch_output_discarded=!c.scratch_flags_observed&&c.discard_temporary_parent_child_output;
        next.scratch_child_written=c.scratch_flags_observed&&(c.scratch_flags_a0&0x20000u)==0;
        next.scratch_child=next.scratch_child_written?next.slot:0;
        const auto at=std::size_t(index)*region.stride;
        put(region,at,0,4,entry);put(region,at,0x20,4,0x78A44); //Address of shared base word, not its value.
        if(next.special){put(region,at,0x9C,4,0);put(region,at,0xA0,4,0x20000);}
        else{
            if(ps.shared_words[1][0]!=0x7D3FC||ps.shared_words[1][1]!=0){return fail(error,"Static prefix nonzero colour producer unsupported");}
            put(region,at,0xE4,4,next.slot+0xE8);
            for(const auto& s:normal_stores){put(region,at,s.offset,s.width,s.value);}
            put(region,at,0x148,4,waypoint);
        }
        if(record.flags&4u){put(region,at,0xA0,4,(next.special?0x20000u:0u)|0x800000u);}
        const auto triggers=record.triggers&0xFFu;
        put(region,at,0xC2,2,0);put(region,at,0xC0,1,record.wait&0xFFu);put(region,at,0xC1,1,record.wait>>8);
        put(region,at,0xB0,4,0x1000);put(region,at,0xB4,4,0x8000);put(region,at,0xB8,4,0);put(region,at,0xBC,4,0);
        put(region,at,0xAE,1,triggers);
        next.requested_words=(record.locals&0xFFFFu)+20+4*triggers+(record.collision_bones&0x3FFFFFFFu);
        WordArenaAllocateCall allocation;allocation.observed=true;allocation.source_address=0x42A00;
        allocation.words=next.requested_words;allocation.generation=c.generation;allocation.sequence=c.sequence;
        if(!allocate_word_arena(StaticActorPrefixAccess::arena(p),allocation,next_arena,next.allocation,error)){return false;}
        if(!next.allocation.present){return fail(error,"Static prefix NULL storage: modern atomic refusal; original partial writes retained");}
        if(!bind_word_arena_buffer(StaticActorPrefixAccess::arena(p),next_arena,next.allocation,next.storage,error)){return false;}
        put(region,at,8,4,next.allocation.raw_coordinate);
        next.pending=true;next.outcome=StaticActorPrefixSnapshot::Outcome::StoragePending;
        next.next_source_address=next.special?0x34A60:0x34A40;
        ps.last_sequence=c.sequence;ps.next_source_address=next.next_source_address;
        pools=std::move(next_pools);arena=std::move(next_arena);StaticActorPrefixAccess::state(prefix)=next;
        StaticActorPrefixAccess::scene(prefix,c.scene_coordinate);return true;
    }catch(const std::bad_alloc&){return fail(error,"Static prefix transaction host allocation refused");}
}
bool continue_static_actor_storage(const StaticActorPrefixProfile& p,const StaticActorStorageCall& c,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,OwnedStaticActorPrefix& prefix,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& prior=prefix.snapshot();const auto& as=arena.snapshot();
    const auto& records=StaticActorPrefixAccess::records(p);
    if(!StaticActorPrefixAccess::ready(p)||!c.observed||!prior.known||!prior.pending||
        prior.outcome!=StaticActorPrefixSnapshot::Outcome::StoragePending||!ps.known||!as.known||
        !StaticActorPrefixAccess::owns(prefix,pools)||!StaticActorPrefixAccess::owns(pools,arena)||
        c.generation!=prior.generation||c.generation!=ps.generation||c.generation!=as.generation||
        prior.map_identity!=StaticActorPrefixAccess::map(p)||ps.map_identity!=prior.map_identity||
        c.source_address!=(prior.special?0x34A60u:0x34A40u)||prior.next_source_address!=c.source_address||
        ps.next_source_address!=c.source_address||ps.last_sequence!=prior.last_sequence||
        as.last_sequence!=prior.last_sequence||!c.sequence||c.sequence<=prior.last_sequence||
        prior.record_index>=records.size()||!prior.allocation.present||
        prior.allocation.requested_words!=prior.requested_words||prior.storage.words()!=prior.requested_words||
        prior.storage.raw_coordinate()!=prior.allocation.raw_coordinate){
        return fail(error,"Static storage current slot/arena/map/phase/generation/order unavailable");}
    std::uint32_t validation_word=0;
    if(!read_word_arena_buffer(StaticActorPrefixAccess::arena(p),arena,prior.storage,0,validation_word,error)){return false;}
    const auto& record=records[prior.record_index];const auto count=std::uint64_t(record.parameters.size());
    const auto locals=record.locals&0xFFFFu,triggers=record.triggers&0xFFu;
    const auto words=locals+20+4*triggers+(record.collision_bones&0x3FFFFFFFu);
    if(words!=prior.requested_words||count>words){return fail(error,"Static parameters exceed requested live storage: modern extent refusal");}
    const auto& region=prior.special?ps.special:ps.normal;
    const auto slot=std::size_t(prior.slot_index)*region.stride;
    if(region.stride!=(prior.special?200u:364u)||prior.slot_index>=region.count||
        region.bytes.size()!=std::uint64_t(region.count)*region.stride||region.byte_known.size()!=region.bytes.size()||
        prior.slot!=region.base+std::uint32_t(slot)){
        return fail(error,"Static storage consumed slot extent differs");}
    std::uint32_t first=0,last=0,parameter_begin=0,parameter_end=0;
    const auto scene=StaticActorPrefixAccess::scene(prefix);
    if(record.first_waypoint_index>=0&&(!coordinate(scene,StaticActorPrefixAccess::waypoints(p)+std::uint32_t(record.first_waypoint_index)*36,first)||
        !coordinate(scene,StaticActorPrefixAccess::waypoints(p)+std::uint32_t(record.last_waypoint_index)*36,last))){
        return fail(error,"Static storage own waypoint relocation unavailable");}
    if(count&&(!c.parameter_cursor_observed||record.parameters_byte_offset<0||
        !parameter_span(scene,std::uint64_t(StaticActorPrefixAccess::parameters(p))+std::uint32_t(record.parameters_byte_offset),count,parameter_begin,parameter_end)||
        c.parameter_cursor!=parameter_end)){
        return fail(error,"Static storage observed temporary cursor differs from own parameter table");}
    const auto payload=prior.storage.raw_coordinate();
    if(payload<as.base||std::uint64_t(payload-as.base)+std::uint64_t(words)*4>as.bytes.size()||as.byte_known.size()!=as.bytes.size()){
        return fail(error,"Static storage live payload backing unavailable");}
    try{
        auto next_pools=pools;auto next_arena=arena;auto next=prior;
        auto& pool_state=StaticActorPrefixAccess::state(next_pools);
        auto& target=prior.special?pool_state.special:pool_state.normal;
        auto& arena_state=StaticActorPrefixAccess::state(next_arena);
        const auto payload_offset=std::size_t(payload-as.base);
        //Qualified constructor writes34A98/34AE8, never fabricated ASL store calls.
        auto storage_word=[&](std::uint32_t word,std::uint32_t value){
            const auto at=payload_offset+std::size_t(word)*4;
            for(unsigned j=0;j<4;++j){arena_state.bytes[at+j]=std::uint8_t(value>>(8*j));arena_state.byte_known[at+j]=1;}
        };
        if(!prior.special){put(target,slot,0x118,4,record.collision_bones?payload+4*(locals+20+4*triggers):0);}
        put(target,slot,4,4,payload+4*locals);put(target,slot,0xA8,4,payload+4*(locals+20));
        for(std::uint32_t j=0;j<triggers;++j){storage_word(locals+20+4*j,0);}
        //Reverse pop/destination indices produce the source table's natural order.
        for(std::size_t j=record.parameters.size();j>0;--j){storage_word(std::uint32_t(j-1),std::uint32_t(record.parameters[j-1]));}
        next.scratch_parameter_cursor_known=count!=0||c.parameter_cursor_observed;
        next.scratch_parameter_cursor=count?parameter_begin:c.parameter_cursor;
        put(target,slot,0x14,4,first);put(target,slot,0x18,4,last);put(target,slot,0x1C,4,first);
        for(unsigned j=0;j<3;++j){
            const auto half=std::uint32_t(record.pose.rotation[j]);
            const auto signed_bits=(half&0x8000u)?half|0xFFFF0000u:half;
            const auto rotation=signed_bits<<12,position=std::uint32_t(record.pose.position[j]);
            put(target,slot,0x24+4*j,4,rotation);put(target,slot,0x44+4*j,4,rotation);
            put(target,slot,0x34+4*j,4,position);put(target,slot,0x54+4*j,4,position);
            put(target,slot,0x84+4*j,4,rotation);put(target,slot,0x90+4*j,4,position); //Actual3B624.
        }
        next.rotation_padding_known=c.rotation_padding_observed;
        if(c.rotation_padding_observed){put(target,slot,0x30,4,c.rotation_padding);put(target,slot,0x50,4,c.rotation_padding);}
        else{unknown_word(target,slot,0x30);unknown_word(target,slot,0x50);}
        put(target,slot,0x40,4,record.pose.position_padding);put(target,slot,0x60,4,record.pose.position_padding);
        put(target,slot,0xAC,2,0); //Actual34BCC matrix-call delay, BEFORE34528.
        next.outcome=StaticActorPrefixSnapshot::Outcome::MatrixPending;next.next_source_address=0x34528;
        next.last_sequence=c.sequence;pool_state.last_sequence=c.sequence;pool_state.next_source_address=0x34528;
        arena_state.last_sequence=c.sequence;
        pools=std::move(next_pools);arena=std::move(next_arena);StaticActorPrefixAccess::state(prefix)=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Static storage transaction host allocation refused");}
}
bool continue_static_actor_matrix(const StaticActorPrefixProfile& p,const StaticActorMatrixCall& c,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,OwnedStaticActorPrefix& prefix,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& prior=prefix.snapshot();const auto& as=arena.snapshot();
    if(!StaticActorPrefixAccess::ready(p)||!c.observed||c.source_address!=0x34528||!ps.known||!as.known||
        !prior.known||!prior.pending||prior.outcome!=StaticActorPrefixSnapshot::Outcome::MatrixPending||
        prior.next_source_address!=0x34528||ps.next_source_address!=0x34528||
        !StaticActorPrefixAccess::owns(prefix,pools)||!StaticActorPrefixAccess::owns(pools,arena)||
        prior.map_identity!=StaticActorPrefixAccess::map(p)||ps.map_identity!=prior.map_identity||
        c.generation!=ps.generation||c.generation!=prior.generation||c.generation!=as.generation||
        ps.last_sequence!=prior.last_sequence||as.last_sequence!=prior.last_sequence||
        !c.sequence||c.sequence<=prior.last_sequence||prior.record_index>=StaticActorPrefixAccess::records(p).size()){
        return fail(error,"Static matrix current slot/map/arena/phase/generation/order unavailable");}
    std::uint32_t validation=0;
    if(!read_word_arena_buffer(StaticActorPrefixAccess::arena(p),arena,prior.storage,0,validation,error)){return false;}
    const auto& region=prior.special?ps.special:ps.normal;const auto slot=std::size_t(prior.slot_index)*region.stride;
    if(region.stride!=(prior.special?200u:364u)||prior.slot_index>=region.count||
        region.bytes.size()!=std::uint64_t(region.stride)*region.count||region.byte_known.size()!=region.bytes.size()||
        prior.slot!=region.base+std::uint32_t(slot)){
        return fail(error,"Static matrix consumed slot extent differs");}
    auto read_known=[&](unsigned off,std::uint32_t& value){
        value=0;for(unsigned j=0;j<4;++j){if(!region.byte_known[slot+off+j]){return false;}
            value|=std::uint32_t(region.bytes[slot+off+j])<<(8*j);}return true;
    };
    LevelSourcePose pose;
    for(unsigned j=0;j<3;++j){
        std::uint32_t angle=0,position=0;
        if(!read_known(0x24+4*j,angle)||!read_known(0x34+4*j,position)){
            return fail(error,"Static matrix known angle/position producer unavailable");}
        pose.rotation[j]=std::uint16_t(angle>>12);
        const auto signed_bits=(std::uint32_t(pose.rotation[j])&0x8000u)?std::uint32_t(pose.rotation[j])|0xFFFF0000u:std::uint32_t(pose.rotation[j]);
        if((signed_bits<<12)!=angle){return fail(error,"Static matrix original signed16 angle producer differs");}
        pose.position[j]=std::int32_t(signed_word(position));
    }
    SourceActorMatrix unscaled;
    if(!prepare_player_world_matrix(pose,StaticActorPrefixAccess::tables(p),unscaled,error)){return false;}
    std::array<std::uint16_t,3> scales{};std::array<std::uint32_t,3> addresses{};
    bool scales_known=true;
    auto scale_half=[&](std::uint32_t raw,std::uint16_t& value){
        const ActorPoolRegion* backing=nullptr;std::size_t at=0;
        for(const auto* candidate:{&ps.normal,&ps.special,&ps.auxiliary}){
            if(raw>=candidate->base&&std::uint64_t(raw-candidate->base)+2<=candidate->bytes.size()){
                if(candidate->byte_known.size()!=candidate->bytes.size()){return false;}
                backing=candidate;at=raw-candidate->base;break;
            }
        }
        if(!backing){return false;}
        const bool known=backing->byte_known[at]&&backing->byte_known[at+1];
        if(known){value=std::uint16_t(backing->bytes[at])|(std::uint16_t(backing->bytes[at+1])<<8);}
        else{scales_known=false;}return true;
    };
    for(unsigned j=0;j<3;++j){
        const auto segment=prior.slot&0xE0000000u;
        if((segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
            std::uint64_t(prior.slot&0x1FFFFFFFu)+0xD0+2*j+2>0x200000){
            return fail(error,"Static matrix scale address outside source RAM");}
        addresses[j]=prior.slot+0xD0+2*j;
        if(!scale_half(addresses[j],scales[j])){return fail(error,"Static matrix scale reads require actual owned backing");}
    }
    const bool unity=scales_known&&std::uint16_t(scales[0]|scales[1]|scales[2])==0x1000;
    try{
        auto next_pools=pools;auto next_arena=arena;auto next=prior;
        auto& pool_state=StaticActorPrefixAccess::state(next_pools);
        auto& target=prior.special?pool_state.special:pool_state.normal;
        next.matrix_produced=true;next.matrix_unscaled_rotation=unscaled.rotation;
        next.matrix_scale_addresses=addresses;next.matrix_scale_values=scales;
        next.matrix_scale_values_known=scales_known;next.matrix_unity_branch_known=scales_known;
        next.matrix_unity_branch=unity;next.matrix_rotation_known=unity;
        //Whole-service invalidation records3454C CTC2 and34598 MTC2 effects;
        //no caller can use it as a ready GTE service or retained control image.
        next.matrix_gte_invalidated=true;
        if(unity){
            for(unsigned j=0;j<9;++j){put(target,slot,0x64+2*j,2,std::uint16_t(unscaled.rotation[j]));}
            next.matrix_padding_known=target.byte_known[slot+0x76]&&target.byte_known[slot+0x77];
        }else{
            //Exact final scaled arithmetic is a separate qualification. Never
            //replace unknown raw neighbouring-slot scale values with unity.
            for(unsigned j=0;j<20;++j){target.bytes[slot+0x64+j]=0;target.byte_known[slot+0x64+j]=0;}
            next.matrix_padding_known=false;
        }
        for(unsigned j=0;j<3;++j){put(target,slot,0x78+4*j,4,std::uint32_t(unscaled.translation[j]));}
        next.outcome=StaticActorPrefixSnapshot::Outcome::ListPending;
        next.next_source_address=0x34BD0;next.last_sequence=c.sequence;
        pool_state.next_source_address=0x34BD0;pool_state.last_sequence=c.sequence;
        StaticActorPrefixAccess::state(next_arena).last_sequence=c.sequence;
        pools=std::move(next_pools);arena=std::move(next_arena);StaticActorPrefixAccess::state(prefix)=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Static matrix transaction host allocation refused");}
}
bool continue_static_actor_list(const StaticActorPrefixProfile& p,const StaticActorListCall& c,
    OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,OwnedStaticActorPrefix& prefix,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& prior=prefix.snapshot();const auto& as=arena.snapshot();
    const auto& records=StaticActorPrefixAccess::records(p);
    if(!StaticActorPrefixAccess::ready(p)||!c.observed||c.source_address!=0x34BD0||!ps.known||!as.known||
        !prior.known||!prior.pending||!prior.matrix_produced||prior.outcome!=StaticActorPrefixSnapshot::Outcome::ListPending||
        prior.next_source_address!=0x34BD0||ps.next_source_address!=0x34BD0||
        !StaticActorPrefixAccess::owns(prefix,pools)||!StaticActorPrefixAccess::owns(pools,arena)||
        prior.map_identity!=StaticActorPrefixAccess::map(p)||ps.map_identity!=prior.map_identity||
        c.generation!=prior.generation||c.generation!=ps.generation||c.generation!=as.generation||
        ps.last_sequence!=prior.last_sequence||as.last_sequence!=prior.last_sequence||
        !c.sequence||c.sequence<=prior.last_sequence||prior.record_index>=records.size()||
        prior.next_record!=prior.record_index){return fail(error,"Static list own pending matrix/slot/map/order unavailable");}
    std::uint32_t validation=0;
    if(!read_word_arena_buffer(StaticActorPrefixAccess::arena(p),arena,prior.storage,0,validation,error)){return false;}
    const auto& region=prior.special?ps.special:ps.normal;
    const auto& members=prior.special?StaticActorPrefixAccess::special_list(prefix):StaticActorPrefixAccess::normal_list(prefix);
    const auto slot=std::size_t(prior.slot_index)*region.stride;
    if(region.stride!=(prior.special?200u:364u)||prior.slot_index>=region.count||
        region.bytes.size()!=std::uint64_t(region.count)*region.stride||region.byte_known.size()!=region.bytes.size()||
        prior.slot!=region.base+std::uint32_t(slot)||members.size()>=region.count){
        return fail(error,"Static list consumed slot/extent/published membership unavailable");}
    for(auto published:members){if(published==prior.slot){return fail(error,"Static list consumed slot already published");}}
    if((prior.special?ps.special_used:ps.normal_used)!=members.size()+1){
        return fail(error,"Static list current consumed counter differs from completed membership");}
    const unsigned head_index=prior.special?12:10;
    if(ps.shared_words[head_index][0]!=(prior.special?0x78A3Cu:0x78A34u)){
        return fail(error,"Static list own source head unavailable");}
    const auto head=ps.shared_words[head_index][1];
    if((head==0)!=members.empty()||(!members.empty()&&head!=members.front())){
        return fail(error,"Static list current head differs from published membership");}
    auto node_offset=[&](std::uint32_t raw,std::size_t& at){
        if(raw<region.base||(raw-region.base)%region.stride||
            std::uint64_t(raw-region.base)+region.stride>region.bytes.size()||raw==prior.slot){return false;}
        bool found=false;for(const auto member:members){if(member==raw){found=true;break;}}
        if(!found){return false;}at=raw-region.base;return true;
    };
    std::size_t previous_at=0;
    if(head&&!node_offset(head,previous_at)){return fail(error,"Static list head is not an owned published slot");}
    std::uint32_t last=head;
    if(!prior.special&&head){
        std::vector<std::uint32_t> visited;
        try{visited.reserve(members.size());
            for(;;){
                if(!node_offset(last,previous_at)){return fail(error,"Static list link is not an owned published slot");}
                for(auto seen:visited){if(seen==last){return fail(error,"Static list link cycle: modern atomic refusal");}}
                visited.push_back(last);std::uint32_t following=0;
                for(unsigned j=0;j<4;++j){if(!region.byte_known[previous_at+12+j]){return fail(error,"Static list link bytes unknown");}
                    following|=std::uint32_t(region.bytes[previous_at+12+j])<<(8*j);}
                if(!following){break;}last=following;
            }
            if(visited.size()!=members.size()){return fail(error,"Static list unreachable published membership");}
        }catch(const std::bad_alloc&){return fail(error,"Static list validation host allocation refused");}
    }
    try{
        auto next_pools=pools;auto next_arena=arena;auto next_prefix=prefix;
        auto& next=StaticActorPrefixAccess::state(next_prefix);auto& pool_state=StaticActorPrefixAccess::state(next_pools);
        auto& target=prior.special?pool_state.special:pool_state.normal;
        auto& published=prior.special?StaticActorPrefixAccess::special_list(next_prefix):StaticActorPrefixAccess::normal_list(next_prefix);
        if(prior.special){
            put(target,slot,12,4,head);if(head){put(target,previous_at,16,4,prior.slot);}
            pool_state.shared_words[12][1]=prior.slot;published.insert(published.begin(),prior.slot);
        }else if(!head){
            put(target,slot,12,4,0);pool_state.shared_words[10][1]=prior.slot;published.push_back(prior.slot);
            //No7B590 read/write on this source path. Its independent preimage stays unknown.
        }else{
            put(target,previous_at,12,4,prior.slot);put(target,slot,12,4,0);put(target,slot,16,4,last);
            if(next.normal_tail_known&&next.normal_tail_coordinate==0){next.normal_tail_coordinate=prior.slot;}
            //Unknown zero branch writesnonnullslot, nonzero branch preservesnonnull.
            //Keep raw7B590 unknown rather than infer a tail coordinate from vectors.
            next.normal_tail_nonzero_known=true;published.push_back(prior.slot);
        }
        next.list_completed=true;next.returned_slot=prior.slot;next.pending=false;
        next.outcome=StaticActorPrefixSnapshot::Outcome::Constructed;
        //Actual caller36C9C..36CB4 includes BOTH64-byte advances and unsigned test.
        next.next_record=prior.record_index+1;
        const auto record=StaticActorPrefixAccess::scene(prefix)+StaticActorPrefixAccess::actors(p)+64*next.next_record;
        next.next_source_record_known=true;next.next_source_record=record;next.next_source_record_fields=record+24;
        next.next_source_address=next.next_record<records.size()?0x36BAC:0x36CB8;
        next.last_sequence=c.sequence;pool_state.last_sequence=c.sequence;pool_state.next_source_address=next.next_source_address;
        StaticActorPrefixAccess::state(next_arena).last_sequence=c.sequence;
        pools=std::move(next_pools);arena=std::move(next_arena);prefix=std::move(next_prefix);return true;
    }catch(const std::bad_alloc&){return fail(error,"Static list transaction host allocation refused");}
}
void invalidate_static_actor_prefix(OwnedStaticActorPrefix& p) noexcept{StaticActorPrefixAccess::state(p).known=false;}
}

#include "native-d9-prefix.h"
namespace hp1native {
bool execute_native_d9_prefix(const StaticActorPrefixProfile& p,const CastleHubLevelRecords& level,const ActorD9Descriptor& d,
    const StaticActorPrefixSnapshot& parent,std::uint32_t scene,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,
    OwnedWordArena& arena,NativeD9PrefixReceipt& out,std::string& error){
    error.clear();const auto& old=pools.snapshot();
    if(!StaticActorPrefixAccess::ready(p)||!StaticActorPrefixAccess::owns(pools,arena)||!old.known||!old.static_counters_known||
       old.map_identity!=StaticActorPrefixAccess::map(p)||!parent.known||parent.pending||!parent.list_completed||
       parent.generation!=old.generation||parent.map_identity!=old.map_identity||sequence<=old.last_sequence||sequence<=arena.snapshot().last_sequence){
        error="D9 prefix current owner/caller/order unavailable parent_record="+std::to_string(parent.record_index)+" special="+std::to_string(parent.special)+" known="+std::to_string(parent.known)+" pending="+std::to_string(parent.pending)+" listed="+std::to_string(parent.list_completed)+" slot="+std::to_string(parent.slot)+" gen="+std::to_string(parent.generation==old.generation)+" seq="+std::to_string(sequence>old.last_sequence);return false;
    }
    ActorD9Descriptor checked;
    if(identity(level.dpsx)!=StaticActorPrefixAccess::map(p)||decode_actor_spawn(level,d.source_script_index,d.instruction_word,d.entry.dpsx_offset,d.opcode,checked)!=ActorInstantiationStatus::Ok||
       d.parameter_count!=checked.parameter_count||d.local_count!=checked.local_count||d.trigger_count_raw!=checked.trigger_count_raw||
       d.extra_raw!=checked.extra_raw||d.collision_words_raw!=checked.collision_words_raw){error="D9 descriptor source differs";return false;}
    // r607 item 209: a special (200-byte) parent: 346B0 reads the SAME header words (+4, +0x14..+0x1C, +0x24.., +0xA0) at the parent
    // pointer, so they come from the special pool. Its +0xDC last-child store (34820) would land past the 200-byte slot; the special
    // constructor (34830..34848) sets +A0 = 0x20000, which skips it; a special parent without that bit is refused.
    const auto& parentRegion=parent.special?old.special:old.normal;const unsigned parentStride=parent.special?200u:364u;
    const auto parentAt=std::size_t(parent.slot_index)*parentRegion.stride;
    if(parentRegion.stride!=parentStride||parent.slot!=parentRegion.base+parentAt||parentAt>parentRegion.bytes.size()||parentRegion.bytes.size()-parentAt<parentStride||
       parentRegion.byte_known.size()!=parentRegion.bytes.size()||old.normal.byte_known.size()!=old.normal.bytes.size()||old.shared_words[1]!=std::array<std::uint32_t,2>{0x7d3fc,0}){
        error="D9 parent/colour source unavailable";return false;
    }
    const auto readParent=[&](unsigned field,std::uint32_t& value){value=0;for(unsigned b=0;b<4;++b){
        if(!parentRegion.byte_known[parentAt+field+b])return false;
        value|=std::uint32_t(parentRegion.bytes[parentAt+field+b])<<(8*b);}return true;};
    std::uint32_t flags=0,waypoint=0;
    if(!readParent(0xa0,flags)||!readParent(0x1c,waypoint)){error="D9 current parent fields unknown";return false;}
    if(parent.special&&!(flags&0x20000u)){error="D9 special parent without A0 0x20000 (+0xDC store past its slot)";return false;}
    std::uint32_t slotIndex=0,following=0,entry=0;
    if(old.normal_used>=old.normal.count||!old.normal_free_head||!free_slot(old.normal,old.normal_free_head,slotIndex,following)||
       old.shared_words[11]!=std::array<std::uint32_t,2>{0x78a38,old.normal_free_head}||!coordinate(scene,d.entry.dpsx_offset,entry)){
        error="D9 normal free slot/capacity/entry unavailable used="+std::to_string(old.normal_used)+" count="+std::to_string(old.normal.count)+" head="+std::to_string(old.normal_free_head)+" sw11="+std::to_string(old.shared_words[11][0])+","+std::to_string(old.shared_words[11][1])+" scene="+std::to_string(scene)+" entry_dpsx="+std::to_string(d.entry.dpsx_offset);return false;
    }
    try{
        auto nextPools=pools;auto nextArena=arena;auto& ps=StaticActorPrefixAccess::state(nextPools);
        auto& region=ps.normal;const auto at=std::size_t(slotIndex)*region.stride;NativeD9PrefixReceipt result;
        result.slot=old.normal_free_head;result.slot_index=slotIndex;result.parent=parent.slot;result.placement=d.placement;result.parent_special=parent.special;
        ps.normal_free_head=following;ps.shared_words[11][1]=following;++ps.normal_used;
        result.parent_last_child_written=(flags&0x20000u)==0;
        if(result.parent_last_child_written)put(region,parentAt,0xdc,4,result.slot);
        put(region,at,0,4,entry);put(region,at,0x20,4,0x78a44);put(region,at,0xe4,4,result.slot+0xe8);
        for(const auto& store:normal_stores)put(region,at,store.offset,store.width,store.value);
        put(region,at,0xd8,4,parent.slot);put(region,at,0x148,4,waypoint);
        put(region,at,0xc2,2,0);put(region,at,0xc0,1,127);put(region,at,0xc1,1,0);
        put(region,at,0xb0,4,0x1000);put(region,at,0xb4,4,0x8000);put(region,at,0xb8,4,0);put(region,at,0xbc,4,0);
        const auto triggers=d.trigger_count_raw&255u;put(region,at,0xae,1,triggers);
        result.requested_words=d.local_count+20+triggers*4+(d.collision_words_raw&0x3fffffffu);
        if(!allocate_word_arena(StaticActorPrefixAccess::arena(p),{true,0x42a00,result.requested_words,old.generation,sequence},nextArena,result.allocation,error))return false;
        if(!result.allocation.present){error="D9 NULL storage modern atomic refusal";return false;}
        if(!bind_word_arena_buffer(StaticActorPrefixAccess::arena(p),nextArena,result.allocation,result.storage,error))return false;
        put(region,at,8,4,result.allocation.raw_coordinate);ps.last_sequence=sequence;
        result.known=true;result.next_source_pc=0x34a40;
        out=result;pools=std::move(nextPools);arena=std::move(nextArena);return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

namespace hp1native {
bool continue_native_d9_storage(const StaticActorPrefixProfile& p,const CastleHubLevelRecords& level,const ActorD9Descriptor& d,
    const StaticActorPrefixSnapshot& parent,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,OwnedWordArena& arena,
    NativeD9PrefixReceipt& receipt,std::string& error){
    error.clear();const auto& ps=pools.snapshot();const auto& as=arena.snapshot();
    if(!receipt.known||receipt.next_source_pc!=0x34a40||!StaticActorPrefixAccess::owns(pools,arena)||
       !StaticActorPrefixAccess::ready(p)||sequence<=ps.last_sequence||sequence<=as.last_sequence||
       receipt.parent!=parent.slot||receipt.slot!=ps.normal.base+std::uint64_t(receipt.slot_index)*ps.normal.stride||
       receipt.allocation.generation!=ps.generation||receipt.requested_words!=d.local_count+20+4*(d.trigger_count_raw&255u)+(d.collision_words_raw&0x3fffffffu)){
        error="D9 storage current prefix/owner/order differs";return false;
    }
    ActorD9Descriptor checked;
    if(decode_actor_spawn(level,d.source_script_index,d.instruction_word,d.entry.dpsx_offset,d.opcode,checked)!=ActorInstantiationStatus::Ok||
       checked.local_count!=d.local_count||checked.parameter_count!=d.parameter_count||checked.trigger_count_raw!=d.trigger_count_raw||
       checked.collision_words_raw!=d.collision_words_raw){error="D9 storage source descriptor differs";return false;}
    std::uint32_t diagnostic=0;
    if(!encode_word_arena_reference(StaticActorPrefixAccess::arena(p),arena,receipt.allocation,receipt.storage,diagnostic,error))return false;
    const auto& parentRegion=parent.special?ps.special:ps.normal;const unsigned parentStride=parent.special?200u:364u; // r607 item 209
    const auto slot=std::size_t(receipt.slot_index)*ps.normal.stride,parentAt=std::size_t(parent.slot_index)*parentRegion.stride;
    if(receipt.parent_special!=parent.special||parentRegion.stride!=parentStride||parent.slot!=parentRegion.base+parentAt||
       slot>ps.normal.bytes.size()||ps.normal.bytes.size()-slot<364||parentAt>parentRegion.bytes.size()||parentRegion.bytes.size()-parentAt<parentStride||
       ps.normal.byte_known.size()!=ps.normal.bytes.size()||parentRegion.byte_known.size()!=parentRegion.bytes.size()){error="D9 storage slot extent unavailable";return false;}
    const auto payload=receipt.storage.raw_coordinate();
    if(payload<as.base||std::uint64_t(payload-as.base)+std::uint64_t(receipt.requested_words)*4>as.bytes.size()){
        error="D9 storage payload extent unavailable";return false;
    }
    const auto getParent=[&](unsigned off,std::uint32_t& value){value=0;for(unsigned b=0;b<4;++b){
        if(!parentRegion.byte_known[parentAt+off+b])return false;
        value|=std::uint32_t(parentRegion.bytes[parentAt+off+b])<<(8*b);}return true;};
    std::array<std::uint32_t,3> links{};
    for(unsigned i=0;i<3;++i)if(!getParent(0x14+i*4,links[i])){error="D9 current waypoint bytes unknown";return false;}
    std::uint32_t cursor=0;
    if(!getParent(4,cursor)||cursor<parent.storage.raw_coordinate()||(cursor-parent.storage.raw_coordinate())%4||
       (cursor-parent.storage.raw_coordinate())/4>parent.storage.words()||(!parent.dynamic_parent&&parent.record_index>=level.actors.size())||
       (cursor-parent.storage.raw_coordinate())/4<(parent.dynamic_parent?parent.dynamic_locals:(level.actors[parent.record_index].locals&0xffffu))+d.parameter_count){
        error="D9 current caller parameter cursor unavailable";return false;
    }
    try{
        std::vector<std::uint32_t> parameters(d.parameter_count);
        for(unsigned i=0;i<d.parameter_count;++i)if(!read_word_arena_buffer(StaticActorPrefixAccess::arena(p),arena,parent.storage,
            (cursor-parent.storage.raw_coordinate())/4-1-i,parameters[d.parameter_count-1-i],error))return false;
        auto nextPools=pools;auto nextArena=arena;auto next=receipt;
        auto& region=StaticActorPrefixAccess::state(nextPools).normal;auto& state=StaticActorPrefixAccess::state(nextArena);
        const auto storeWord=[&](unsigned word,std::uint32_t value){const auto at=std::size_t(payload-as.base)+word*4;
            for(unsigned b=0;b<4;++b){state.bytes[at+b]=std::uint8_t(value>>(8*b));state.byte_known[at+b]=1;}};
        put(region,slot,0x118,4,d.collision_words_raw?payload+4*(d.local_count+20+4*(d.trigger_count_raw&255u)):0);
        put(region,slot,4,4,payload+4*d.local_count);put(region,slot,0xa8,4,payload+4*(d.local_count+20));
        for(unsigned i=0;i<(d.trigger_count_raw&255u);++i)storeWord(d.local_count+20+4*i,0);
        for(unsigned i=0;i<parameters.size();++i)storeWord(i,parameters[i]);
        if(d.parameter_count)put(parent.special?StaticActorPrefixAccess::state(nextPools).special:region,parentAt,4,4,cursor-4*d.parameter_count);
        for(unsigned i=0;i<3;++i)put(region,slot,0x14+i*4,4,links[i]);
        // Source copies all8 pose words to both current and backup images.
        for(unsigned b=0;b<32;++b){
            region.bytes[slot+0x24+b]=parentRegion.bytes[parentAt+0x24+b];region.byte_known[slot+0x24+b]=parentRegion.byte_known[parentAt+0x24+b];
            region.bytes[slot+0x44+b]=parentRegion.bytes[parentAt+0x24+b];region.byte_known[slot+0x44+b]=parentRegion.byte_known[parentAt+0x24+b];
        }
        for(unsigned i=0;i<3;++i)for(unsigned b=0;b<4;++b){
            for(const auto pair:{std::pair<unsigned,unsigned>{0x84,0x24},{0x90,0x34}}){
                region.bytes[slot+pair.first+i*4+b]=parentRegion.bytes[parentAt+pair.second+i*4+b];
                region.byte_known[slot+pair.first+i*4+b]=parentRegion.byte_known[parentAt+pair.second+i*4+b];
            }
        }
        put(region,slot,0xac,2,0);StaticActorPrefixAccess::state(nextPools).last_sequence=sequence;state.last_sequence=sequence;
        next.next_source_pc=0x34528;pools=std::move(nextPools);arena=std::move(nextArena);receipt=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}

namespace hp1native {
bool finish_native_d9_constructor(const StaticActorPrefixProfile& p,std::uint64_t sequence,OwnedActorPoolBootstrap& pools,
    OwnedWordArena& arena,NativeD9PrefixReceipt& receipt,std::string& error){
    error.clear();const auto& ps=pools.snapshot();
    if(!StaticActorPrefixAccess::ready(p)||!StaticActorPrefixAccess::owns(pools,arena)||!receipt.known||receipt.next_source_pc!=0x34528||
       sequence<=ps.last_sequence||sequence<=arena.snapshot().last_sequence||receipt.slot_index>=ps.normal.count||
       receipt.slot!=ps.normal.base+std::uint64_t(receipt.slot_index)*ps.normal.stride||ps.normal.stride!=364){
        error="D9 matrix/list current prefix/owner/order unavailable";return false;
    }
    std::uint32_t diagnostic=0;
    if(!encode_word_arena_reference(StaticActorPrefixAccess::arena(p),arena,receipt.allocation,receipt.storage,diagnostic,error))return false;
    const auto& region=ps.normal;const auto slot=std::size_t(receipt.slot_index)*region.stride;
    const auto read=[&](std::size_t at,unsigned off,unsigned width,std::uint32_t& value){
        value=0;if(at>region.bytes.size()||off+width>region.bytes.size()-at||region.byte_known.size()!=region.bytes.size())return false;
        for(unsigned b=0;b<width;++b){if(!region.byte_known[at+off+b])return false;value|=std::uint32_t(region.bytes[at+off+b])<<(8*b);}return true;
    };
    LevelSourcePose pose;unsigned scaleOr=0;
    for(unsigned i=0;i<3;++i){std::uint32_t angle=0,position=0,scale=0;
        if(!read(slot,0x24+i*4,4,angle)||!read(slot,0x34+i*4,4,position)||!read(slot,0xd0+i*2,2,scale)){
            error="D9 live matrix pose/scale unknown";return false;
        }
        // Original13E0C shifts long angles by12, masks each lookup by4095.
        pose.rotation[i]=std::uint16_t(angle>>12);pose.position[i]=std::int32_t(signed_word(position));scaleOr|=scale;
    }
    if(scaleOr!=0x1000){error="D9 scaled matrix branch requires further qualification";return false;}
    SourceActorMatrix matrix;
    if(!prepare_player_world_matrix(pose,StaticActorPrefixAccess::tables(p),matrix,error))return false;
    const auto offset=[&](std::uint32_t raw,std::size_t& at){
        if(raw<region.base||(raw-region.base)%364||std::uint64_t(raw-region.base)+364>region.bytes.size())return false;
        at=raw-region.base;return true;
    };
    if(ps.shared_words[10][0]!=0x78a34){error="D9 normal list head unavailable";return false;}
    if(receipt.placement!=1){
        // r607: 0x93 / 0x1E8 (record flag 0 / 2), source 34C18..34CF4: native-spawn-list.h plans the link words.
        NativeSpawnListPlan plan;
        const auto link=[&](std::uint32_t node,unsigned off,std::uint32_t& value){std::size_t at=0;return offset(node,at)&&read(at,off,4,value);};
        if(!plan_native_spawn_list_insert(receipt.placement,receipt.slot,ps.shared_words[10][1],ps.normal_used,link,plan,error))return false;
        for(const auto& w:plan.writes){std::size_t at=0;if(!offset(w.node,at)){error="Spawn list node outside the normal pool";return false;}}
        try{
            auto nextPools=pools;auto nextArena=arena;auto next=receipt;auto& state=StaticActorPrefixAccess::state(nextPools);auto& target=state.normal;
            for(unsigned i=0;i<9;++i)put(target,slot,0x64+i*2,2,std::uint16_t(matrix.rotation[i]));
            for(unsigned i=0;i<3;++i)put(target,slot,0x78+i*4,4,std::uint32_t(matrix.translation[i]));
            for(const auto& w:plan.writes){std::size_t at=0;offset(w.node,at);put(target,at,w.offset,4,w.value);}
            state.shared_words[10][1]=plan.head;next.cursor_mode=plan.cursor_mode;
            next.matrix_produced=true;next.gte_invalidated=true;next.returned=true;next.next_source_pc=receipt.placement==0?0x3e300:0x3e3d8;next.new_cursor_7b590=receipt.slot;
            state.last_sequence=sequence;StaticActorPrefixAccess::state(nextArena).last_sequence=sequence;
            pools=std::move(nextPools);arena=std::move(nextArena);receipt=next;return true;
        }catch(const std::exception& ex){error=ex.what();return false;}
    }
    if(!ps.shared_words[10][1]){error="D9 normal list head unavailable";return false;}
    if(receipt.parent_special){
        // r607 item 209: source 34C44..34C90 with a SPECIAL parent: the child is linked after the parent in the special list [0x78A3C]
        // (child+10 = parent, child+C = parent+C, (parent+C)+10 = child, parent+C = child, 7B590 = child). The special list may already
        // host normal-pool children (earlier D9s of the same parent), so each link node is resolved in the special or the normal pool.
        if(ps.shared_words[12][0]!=0x78a3c||ps.special.stride!=200||ps.special.byte_known.size()!=ps.special.bytes.size()){error="D9 special list head unavailable";return false;}
        struct Node{bool special=false;std::size_t at=0;};
        const auto node=[&](std::uint32_t raw,Node& out){
            if(raw>=ps.special.base&&(raw-ps.special.base)%200==0&&std::uint64_t(raw-ps.special.base)+200<=ps.special.bytes.size()){out={true,std::size_t(raw-ps.special.base)};return true;}
            std::size_t at=0;if(!offset(raw,at))return false;out={false,at};return true;};
        const auto readNode=[&](const Node& n,unsigned off,std::uint32_t& value){
            const auto& r=n.special?ps.special:region;value=0;
            for(unsigned b=0;b<4;++b){if(!r.byte_known[n.at+off+b])return false;value|=std::uint32_t(r.bytes[n.at+off+b])<<(8*b);}return true;};
        std::uint32_t cursor=ps.shared_words[12][1];Node parentNode;bool found=false;
        for(unsigned visited=0;cursor&&visited<ps.special_used+ps.normal_used;++visited){Node n;std::uint32_t next=0;
            if(cursor==receipt.slot||!node(cursor,n)||!readNode(n,0x0c,next)){error="D9 current special parent list malformed";return false;}
            if(cursor==receipt.parent){if(!n.special){error="D9 special parent is not in the special pool";return false;}found=true;parentNode=n;break;}cursor=next;
        }
        if(!found){error="D9 current parent no longer belongs to special list";return false;}
        std::uint32_t following=0;Node followingNode;
        if(!readNode(parentNode,0xc,following)||following==receipt.slot||following==receipt.parent||(following&&!node(following,followingNode))){error="D9 following list actor unavailable";return false;}
        if(following){std::uint32_t previous=0;
            if(!readNode(followingNode,0x10,previous)||previous!=receipt.parent){error="D9 successor previous link differs";return false;}
        }
        try{
            auto nextPools=pools;auto nextArena=arena;auto next=receipt;auto& state=StaticActorPrefixAccess::state(nextPools);auto& target=state.normal;
            for(unsigned i=0;i<9;++i)put(target,slot,0x64+i*2,2,std::uint16_t(matrix.rotation[i]));
            for(unsigned i=0;i<3;++i)put(target,slot,0x78+i*4,4,std::uint32_t(matrix.translation[i]));
            put(target,slot,0x10,4,receipt.parent);put(target,slot,0xc,4,following);
            if(following)put(followingNode.special?state.special:target,followingNode.at,0x10,4,receipt.slot);
            put(state.special,parentNode.at,0xc,4,receipt.slot);
            next.matrix_produced=true;next.gte_invalidated=true;next.returned=true;next.next_source_pc=0x3e36c;next.new_cursor_7b590=receipt.slot;
            state.last_sequence=sequence;StaticActorPrefixAccess::state(nextArena).last_sequence=sequence;
            pools=std::move(nextPools);arena=std::move(nextArena);receipt=next;return true;
        }catch(const std::exception& ex){error=ex.what();return false;}
    }
    std::uint32_t cursor=ps.shared_words[10][1];std::size_t parentAt=0;bool found=false;
    for(unsigned visited=0;cursor&&visited<ps.normal_used;++visited){std::size_t at=0;std::uint32_t next=0;
        if(cursor==receipt.slot||!offset(cursor,at)||!read(at,0x0c,4,next)){error="D9 current parent list malformed";return false;}
        if(cursor==receipt.parent){found=true;parentAt=at;break;}cursor=next;
    }
    if(!found){error="D9 current parent no longer belongs to normal list";return false;}
    std::uint32_t following=0;std::size_t followingAt=0;
    if(!read(parentAt,0xc,4,following)||following==receipt.slot||following==receipt.parent||
       (following&&!offset(following,followingAt))){error="D9 following list actor unavailable";return false;}
    if(following){std::uint32_t previous=0;
        if(!read(followingAt,0x10,4,previous)||previous!=receipt.parent){error="D9 successor previous link differs";return false;}
    }
    try{
        auto nextPools=pools;auto nextArena=arena;auto next=receipt;auto& target=StaticActorPrefixAccess::state(nextPools).normal;
        for(unsigned i=0;i<9;++i)put(target,slot,0x64+i*2,2,std::uint16_t(matrix.rotation[i]));
        for(unsigned i=0;i<3;++i)put(target,slot,0x78+i*4,4,std::uint32_t(matrix.translation[i]));
        // Source34C44..34C90, descriptor type1; do not append to the map tail.
        put(target,slot,0x10,4,receipt.parent);put(target,slot,0xc,4,following);
        if(following)put(target,followingAt,0x10,4,receipt.slot);
        put(target,parentAt,0xc,4,receipt.slot);
        next.matrix_produced=true;next.gte_invalidated=true;next.returned=true;next.next_source_pc=0x3e36c;next.new_cursor_7b590=receipt.slot;
        StaticActorPrefixAccess::state(nextPools).last_sequence=sequence;StaticActorPrefixAccess::state(nextArena).last_sequence=sequence;
        pools=std::move(nextPools);arena=std::move(nextArena);receipt=next;return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
