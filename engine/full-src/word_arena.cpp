#include "word_arena.h"
#include <fstream>
#include <iterator>
#include <limits>
#include <new>
#include <algorithm>
#include <set>
#include <atomic>
namespace hp1native {
struct WordArenaAccess {
    static bool ready(const WordArenaProfile& p){return p.ready_;}
    static auto& state(OwnedWordArena& a){return a.state_;}
    static auto& allocations(OwnedWordArena& a){return a.allocations_;}
    static const auto& allocations(const OwnedWordArena& a){return a.allocations_;}
    static auto& released(OwnedWordArena& a){return a.released_allocations_;}
    static const auto& released(const OwnedWordArena& a){return a.released_allocations_;}
    static auto& identity(OwnedWordArena& a){return a.identity_;}
    static auto identity(const OwnedWordArena& a){return a.identity_;}
    static auto& record(WordArenaBuffer& b){return b.allocation_;}
    static const auto& record(const WordArenaBuffer& b){return b.allocation_;}
    static auto& identity(WordArenaBuffer& b){return b.identity_;}
    static auto identity(const WordArenaBuffer& b){return b.identity_;}
    static auto& identity(WordArenaAllocation& a){return a.arena_identity_;}
    static auto identity(const WordArenaAllocation& a){return a.arena_identity_;}
};
namespace {
std::atomic<std::uint64_t> next_identity{1};
bool fail(std::string& e,const char* s){e=s;return false;}
bool index(const WordArenaSnapshot& s,std::uint32_t address,unsigned n,unsigned& at){
    const auto physical=address&0x1FFFFFFFu,base=s.base&0x1FFFFFFFu;
    const auto segment=address&0xE0000000u;
    if((segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||physical<base){return false;}at=physical-base;
    return at<=s.bytes.size()&&n<=s.bytes.size()-at;
}
bool get(const WordArenaSnapshot& s,std::uint32_t address,unsigned n,std::uint32_t& v){
    unsigned at=0;if(!index(s,address,n,at)){return false;}v=0;
    for(unsigned i=0;i<n;++i){if(!s.byte_known[at+i]){return false;}v|=std::uint32_t(s.bytes[at+i])<<(8*i);}return true;
}
bool put(WordArenaSnapshot& s,std::uint32_t address,std::uint32_t v,unsigned n=4){
    unsigned at=0;if(!index(s,address,n,at)){return false;}
    for(unsigned i=0;i<n;++i){s.bytes[at+i]=std::uint8_t(v>>(8*i));s.byte_known[at+i]=1;}return true;
}
}
bool prepare_word_arena(const std::filesystem::path& path,WordArenaProfile& out,std::string& e){
    e.clear();try{
        std::ifstream f(path,std::ios::binary);if(!f){return fail(e,"Word arena source unavailable");}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t h=14695981039346656037ULL;for(auto b:bytes){h=(h^b)*1099511628211ULL;}
        if(bytes.size()!=0x69800||h!=0x01AC5FBD8197D1C9ULL){return fail(e,"Word arena Europe source differs");}
        WordArenaProfile next;next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(e,"Word arena source host allocation refused");}
}
bool initialize_word_arena(const WordArenaProfile& p,const WordArenaInitializeCall& c,OwnedWordArena& arena,std::string& e){
    e.clear();const auto& old=arena.snapshot();
    const auto bytes=std::uint64_t(c.words)*4;
    const auto physical=c.base&0x1FFFFFFFu,segment=c.base&0xE0000000u;
    // Modern physical backing limit, not the original unchecked NULL behavior.
    if(!WordArenaAccess::ready(p)||!c.observed||!c.allocation_observed||c.source_address!=0x429A0||
        !c.generation||c.generation<=old.generation||!c.sequence||c.sequence<=old.last_sequence||c.words<3||
        (c.base&3)||(segment!=0&&segment!=0x80000000u&&segment!=0xA0000000u)||
        physical<0x88744||physical>=0x200000||bytes>0x200000-physical){return fail(e,"Word arena initialization provenance/backing/order differs");}
    try{
        WordArenaSnapshot s;s.known=true;s.generation=c.generation;s.last_sequence=c.sequence;
        s.base=s.head=s.head_copy=c.base;s.words=c.words;s.diagnostic_bound=c.base+c.words*48u;
        s.bytes.resize(std::size_t(bytes));s.byte_known.resize(std::size_t(bytes));
        put(s,c.base,0);put(s,c.base+4,0);put(s,c.base+8,c.words-3,2);put(s,c.base+10,0,2);
        const auto identity=next_identity.fetch_add(1);
        if(!identity){return fail(e,"Word arena host identity exhausted");}
        WordArenaAccess::state(arena)=std::move(s);
        WordArenaAccess::allocations(arena).clear();WordArenaAccess::released(arena).clear();WordArenaAccess::identity(arena)=identity;return true;
    }catch(const std::bad_alloc&){return fail(e,"Word arena backing host allocation refused");}
}
bool initialize_word_arena_from_heap(const WordArenaProfile& arena_profile,const FrontEndHeapProfile& heap_profile,
    const WordArenaHeapInitializeCall& call,OwnedFrontEndHeap& heap,OwnedWordArena& arena,
    std::uint32_t& returned_diagnostic_bound,std::string& error){
    error.clear();
    if(!call.observed||call.source_address!=0x429A0||!heap.snapshot().known||
        call.heap_generation!=heap.snapshot().generation){return fail(error,"Word arena actual heap constructor admission unavailable");}
    try{
        auto next_heap=heap;auto next_arena=arena;
        // Original JAL429B0 and delay429B4:107D4(words << 2).
        FrontEndHeapCall allocation;allocation.observed=true;allocation.source_address=0x107D4;
        allocation.argument=call.words<<2;allocation.generation=call.heap_generation;allocation.sequence=call.sequence;
        FrontEndHeapResult result;
        if(!execute_front_end_heap(heap_profile,allocation,next_heap,result,error)){return false;}
        WordArenaInitializeCall constructor;constructor.observed=constructor.allocation_observed=true;
        constructor.source_address=0x429A0;constructor.words=call.words;constructor.base=result.value;
        constructor.generation=call.generation;constructor.sequence=call.sequence;
        if(!initialize_word_arena(arena_profile,constructor,next_arena,error)){return false;}
        // Original429F0 returns the diagnostic base+48*words, not the base.
        const auto returned=next_arena.snapshot().diagnostic_bound;
        heap=std::move(next_heap);arena=std::move(next_arena);
        returned_diagnostic_bound=returned;return true;
    }catch(const std::bad_alloc&){return fail(error,"Word arena heap transaction host allocation refused");}
}
bool allocate_word_arena(const WordArenaProfile& p,const WordArenaAllocateCall& c,OwnedWordArena& arena,WordArenaAllocation& out,std::string& e){
    e.clear();const auto& old=arena.snapshot();
    if(!WordArenaAccess::ready(p)||!old.known||!c.observed||c.generation!=old.generation||!c.sequence||
        c.sequence<=old.last_sequence||(c.source_address!=0x42858&&c.source_address!=0x42A00)){
        return fail(e,"Word arena current source/generation/order unavailable");
    }
    try{
        auto s=old;std::uint32_t block=s.head,returned=0;unsigned visits=0;
        const auto read=[&](std::uint32_t a,unsigned n,std::uint32_t& v){return get(s,a,n,v);};
        const auto write=[&](std::uint32_t a,std::uint32_t v,unsigned n=4){return put(s,a,v,n);};
        while(block){
            if(++visits>s.bytes.size()/12+1){return fail(e,"Word arena linked-list cycle");}
            std::uint32_t busy=0,size=0,next=0;
            if(!read(block+10,2,busy)||!read(block+8,2,size)||!read(block,4,next)){return fail(e,"Word arena current header unknown/outside backing");}
            if(busy||size<c.words){block=next;continue;}
            if(!write(block+10,1,2)){return fail(e,"Word arena busy store outside backing");}
            if(std::uint64_t(size)<std::uint64_t(c.words)+3){returned=next?block+12:0;break;}
            const auto split=block+12+c.words*4;
            if(!write(split+4,block)||!write(split,next)||!write(block,split)||
                !write(split+8,size-c.words-3,2)||!write(block+8,c.words,2)||!write(split+10,0,2)){
                return fail(e,"Word arena split stores outside backing");
            }
            if(next){
                if(!write(next+4,split)){return fail(e,"Word arena next link outside backing");}
                std::uint32_t next_busy=0;if(!read(next+10,2,next_busy)){return fail(e,"Word arena successor header unknown");}
                if(!next_busy){
                    std::uint32_t next_size=0,following=0;
                    if(!read(next+8,2,next_size)||!read(next,4,following)||
                        !write(split+8,size-c.words+next_size,2)||!write(split,following)||
                        (following&&!write(following+4,split))){return fail(e,"Word arena merge header unknown/outside backing");}
                }
            }
            returned=block+12;break;
        }
        if(returned&&c.source_address==0x42A00){
            unsigned at=0;const auto bytes=std::uint64_t(c.words)*4;
            if(bytes>std::numeric_limits<unsigned>::max()||!index(s,returned,unsigned(bytes),at)){return fail(e,"Word arena zero payload outside backing");}
            for(unsigned i=0;i<bytes;++i){s.bytes[at+i]=0;s.byte_known[at+i]=1;}
        }
        WordArenaAllocation result;result.present=returned!=0;result.raw_coordinate=returned;
        result.requested_words=c.words;result.generation=c.generation;result.sequence=c.sequence;
        WordArenaAccess::identity(result)=WordArenaAccess::identity(arena);
        auto allocations=WordArenaAccess::allocations(arena);
        // Retain authentic NULL receipts too; no live buffer is admitted for coordinate0.
        allocations.push_back({returned,c.words,c.generation,c.sequence});
        s.last_sequence=c.sequence;WordArenaAccess::state(arena)=std::move(s);
        WordArenaAccess::allocations(arena)=std::move(allocations);out=result;return true;
    }catch(const std::bad_alloc&){return fail(e,"Word arena transaction host allocation refused");}
}
void invalidate_word_arena(OwnedWordArena& arena) noexcept{WordArenaAccess::state(arena).known=false;}
namespace {
bool live_buffer(const WordArenaProfile& p,const OwnedWordArena& arena,const WordArenaBuffer& b){
    const auto& s=arena.snapshot();const auto& record=WordArenaAccess::record(b);
    if(!WordArenaAccess::ready(p)||!s.known||!WordArenaAccess::identity(b)||
        WordArenaAccess::identity(b)!=WordArenaAccess::identity(arena)||record[2]!=s.generation||
        std::find(WordArenaAccess::allocations(arena).begin(),WordArenaAccess::allocations(arena).end(),record)==WordArenaAccess::allocations(arena).end()){
        return false;
    }
    std::uint32_t busy=0,size=0;unsigned at=0;
    return record[0]>=12&&get(s,std::uint32_t(record[0])-2,2,busy)&&busy==1&&
        get(s,std::uint32_t(record[0])-4,2,size)&&size>=record[1]&&
        record[1]<=std::numeric_limits<unsigned>::max()/4&&index(s,std::uint32_t(record[0]),unsigned(record[1]*4),at);
}
bool buffer_call(const WordArenaProfile& p,const WordArenaBufferCall& c,const OwnedWordArena& a,const WordArenaBuffer& b,std::uint32_t source){
    return c.observed&&c.source_address==source&&c.generation==a.snapshot().generation&&
        c.sequence>a.snapshot().last_sequence&&live_buffer(p,a,b);
}
}
bool bind_word_arena_buffer(const WordArenaProfile& p,const OwnedWordArena& a,const WordArenaAllocation& allocation,WordArenaBuffer& out,std::string& e){
    e.clear();WordArenaBuffer b;WordArenaAccess::identity(b)=WordArenaAccess::identity(a);
    WordArenaAccess::record(b)={allocation.raw_coordinate,allocation.requested_words,allocation.generation,allocation.sequence};
    if(!allocation.present||!WordArenaAccess::identity(allocation)||
        WordArenaAccess::identity(allocation)!=WordArenaAccess::identity(a)||!live_buffer(p,a,b)){
        return fail(e,"Word buffer allocation not live in this arena");
    }
    out=b;return true;
}
bool release_word_arena(const WordArenaProfile& p,const WordArenaReleaseCall& call,OwnedWordArena& arena,const WordArenaAllocation& allocation,std::string& error){
    error.clear();const auto& old=arena.snapshot();WordArenaBuffer buffer;
    if(!call.observed||call.source_address!=0x4275c||call.generation!=old.generation||!call.sequence||call.sequence<=old.last_sequence||
       !bind_word_arena_buffer(p,arena,allocation,buffer,error))return fail(error,"Word arena release source/order/live allocation differs");
    try{
        auto next=old;auto ledger=WordArenaAccess::allocations(arena);auto released=WordArenaAccess::released(arena);const auto record=WordArenaAccess::record(buffer);
        const auto live=std::find(ledger.begin(),ledger.end(),record);
        if(live==ledger.end())return fail(error,"Word arena release ledger differs");
        const auto block=allocation.raw_coordinate-12;
        std::uint32_t following=0,previous=0,busy=0,size=0;
        if(!get(next,block,4,following)||!get(next,block+4,4,previous)||!get(next,block+8,2,size)||!get(next,block+10,2,busy)||busy!=1||following==block||previous==block)
            return fail(error,"Word arena release header unknown/cyclic");
        if(!put(next,block+10,0,2))return fail(error,"Word arena release backing unavailable");
        if(following){
            std::uint32_t back=0;
            if(!get(next,following+4,4,back)||back!=block||!get(next,following+10,2,busy))return fail(error,"Word arena release successor link differs");
            if(!busy){
                std::uint32_t followingSize=0,after=0;
                if(!get(next,following+8,2,followingSize)||!get(next,following,4,after)||after==block||after==following)return fail(error,"Word arena release free successor unknown/cyclic");
                if(!put(next,block+8,size+followingSize+3,2)||(after&&!put(next,after+4,block))||!put(next,block,after))return fail(error,"Word arena release successor merge outside backing");
            }
        }
        if(previous){
            std::uint32_t forward=0;
            if(!get(next,previous,4,forward)||forward!=block||!get(next,previous+10,2,busy))return fail(error,"Word arena release predecessor link differs");
            if(!busy){
                std::uint32_t previousSize=0,currentSize=0,after=0;
                if(!get(next,previous+8,2,previousSize)||!get(next,block+8,2,currentSize)||!get(next,block,4,after))return fail(error,"Word arena release free predecessor unknown");
                if(!put(next,previous+8,previousSize+currentSize+3,2)||!put(next,previous,after)||(after&&!put(next,after+4,previous)))return fail(error,"Word arena release predecessor merge outside backing");
            }
        }
        released.push_back(record);ledger.erase(live);next.last_sequence=call.sequence;
        WordArenaAccess::state(arena)=std::move(next);WordArenaAccess::allocations(arena)=std::move(ledger);WordArenaAccess::released(arena)=std::move(released);return true;
    }catch(const std::bad_alloc&){return fail(error,"Word arena release host allocation refused");}
}
WordArenaAllocationLifetime observe_word_arena_allocation_lifetime(const WordArenaProfile& profile,const OwnedWordArena& arena,const WordArenaAllocation& allocation) noexcept {
    using L=WordArenaAllocationLifetime;
    const auto& state=arena.snapshot();
    if(!WordArenaAccess::ready(profile)||!state.known||!allocation.present||!allocation.sequence||allocation.generation!=state.generation||
       !WordArenaAccess::identity(allocation)||WordArenaAccess::identity(allocation)!=WordArenaAccess::identity(arena))return L::Invalid;
    const std::array<std::uint64_t,4> record{{allocation.raw_coordinate,allocation.requested_words,allocation.generation,allocation.sequence}};
    if(std::find(WordArenaAccess::released(arena).begin(),WordArenaAccess::released(arena).end(),record)!=WordArenaAccess::released(arena).end())return L::Released;
    WordArenaBuffer buffer;
    WordArenaAccess::identity(buffer)=WordArenaAccess::identity(arena);WordArenaAccess::record(buffer)=record;
    return live_buffer(profile,arena,buffer)?L::Live:L::Invalid;
}
void observe_word_arena_allocation_lifetimes(const WordArenaProfile& profile,const OwnedWordArena& arena,
    const std::vector<const WordArenaAllocation*>& in,std::vector<WordArenaAllocationLifetime>& out){
    using L=WordArenaAllocationLifetime;
    out.assign(in.size(),L::Invalid);
    const auto& state=arena.snapshot();
    if(!WordArenaAccess::ready(profile)||!state.known)return;
    // The receipt ledgers only grow; index the (few) queried records and scan each ledger once.
    using R=std::array<std::uint64_t,4>;
    std::vector<std::pair<R,std::size_t>> queries;queries.reserve(in.size());
    for(std::size_t i=0;i<in.size();++i){
        if(!in[i]){continue;}
        const auto& allocation=*in[i];
        if(!allocation.present||!allocation.sequence||allocation.generation!=state.generation||
           !WordArenaAccess::identity(allocation)||WordArenaAccess::identity(allocation)!=WordArenaAccess::identity(arena))continue;
        queries.push_back({R{{allocation.raw_coordinate,allocation.requested_words,allocation.generation,allocation.sequence}},i});
    }
    std::sort(queries.begin(),queries.end());
    std::vector<unsigned char> isReleased(in.size(),0),isAllocated(in.size(),0);
    const auto mark=[&](const auto& ledger,std::vector<unsigned char>& hit){
        for(const auto& receipt:ledger){
            const R key=receipt;
            for(auto it=std::lower_bound(queries.begin(),queries.end(),std::make_pair(key,std::size_t(0)));
                it!=queries.end()&&it->first==key;++it)hit[it->second]=1;
        }
    };
    if(!queries.empty()){
        // The released ledger is append-only (release push_back; only a fresh arena clears it) and every record carries a
        // unique allocation sequence. Keep a sorted index of the last ledger seen and extend it while the new ledger still
        // starts with the indexed prefix (first and last indexed records equal); otherwise rebuild it.
        struct ReleasedIndex{std::vector<R> sorted;std::size_t count=0;R first{},last{};std::uint64_t identity=0;};
        thread_local ReleasedIndex index;
        const auto& released=WordArenaAccess::released(arena);const auto identity=WordArenaAccess::identity(arena);
        const bool prefix=index.count&&index.identity==identity&&released.size()>=index.count&&
            R(released[0])==index.first&&R(released[index.count-1])==index.last;
        if(!prefix){index.sorted.clear();index.count=0;index.identity=identity;}
        if(released.size()>index.count){
            const auto middle=index.sorted.size();
            for(std::size_t k=index.count;k<released.size();++k)index.sorted.push_back(R(released[k]));
            std::sort(index.sorted.begin()+std::ptrdiff_t(middle),index.sorted.end());
            std::inplace_merge(index.sorted.begin(),index.sorted.begin()+std::ptrdiff_t(middle),index.sorted.end());
            index.count=released.size();index.first=R(released[0]);index.last=R(released[index.count-1]);
        }
        for(const auto& query:queries)if(std::binary_search(index.sorted.begin(),index.sorted.end(),query.first))isReleased[query.second]=1;
        mark(WordArenaAccess::allocations(arena),isAllocated);
    }
    for(const auto& query:queries){
        const std::size_t i=query.second;const R& record=query.first;
        if(isReleased[i]){out[i]=L::Released;continue;}
        // live_buffer() with the indexed receipt lookup (identity / generation already checked above).
        if(!isAllocated[i]){continue;}
        std::uint32_t busy=0,size=0;unsigned at=0;
        if(record[0]>=12&&get(state,std::uint32_t(record[0])-2,2,busy)&&busy==1&&get(state,std::uint32_t(record[0])-4,2,size)&&size>=record[1]&&
           record[1]<=std::numeric_limits<unsigned>::max()/4&&index(state,std::uint32_t(record[0]),unsigned(record[1]*4),at))out[i]=L::Live;
    }
}
bool encode_word_arena_reference(const WordArenaProfile& p,const OwnedWordArena& a,const WordArenaAllocation& allocation,
    const WordArenaBuffer& buffer,std::uint32_t& diagnostic,std::string& error){
    error.clear();const auto& state=a.snapshot();
    if(!WordArenaAccess::ready(p)||!state.known||!state.generation||allocation.generation!=state.generation||
        !allocation.sequence||!WordArenaAccess::identity(allocation)||WordArenaAccess::identity(allocation)!=WordArenaAccess::identity(a)){
        return fail(error,"Word reference current arena identity/generation unavailable");
    }
    if(!allocation.present){
        const std::array<std::uint64_t,4> receipt{0,allocation.requested_words,allocation.generation,allocation.sequence};
        if(allocation.raw_coordinate||buffer.raw_coordinate()||buffer.words()||WordArenaAccess::identity(buffer)||
            std::find(WordArenaAccess::allocations(a).begin(),WordArenaAccess::allocations(a).end(),receipt)==WordArenaAccess::allocations(a).end())
            return fail(error,"Nullable word reference lacks authentic allocation receipt");
        diagnostic=0;return true;
    }
    if(!live_buffer(p,a,buffer)||buffer.raw_coordinate()!=allocation.raw_coordinate||buffer.words()!=allocation.requested_words||
        WordArenaAccess::record(buffer)[3]!=allocation.sequence)return fail(error,"Word reference allocation ledger differs");
    diagnostic=allocation.raw_coordinate<<10;return true; // Diagnostic serialization only.
}
bool read_word_arena_buffer(const WordArenaProfile& p,const OwnedWordArena& a,const WordArenaBuffer& b,std::uint32_t word,std::uint32_t& out,std::string& e){
    e.clear();std::uint32_t v=0;
    if(!live_buffer(p,a,b)||word>=b.words()||!get(a.snapshot(),b.raw_coordinate()+word*4,4,v)){
        return fail(e,"Word buffer read outside live known payload");
    }
    out=v;return true;
}
bool read_word_arena_past_buffer(const WordArenaProfile& p,const OwnedWordArena& a,const WordArenaBuffer& b,std::uint32_t word,std::uint32_t& out,std::string& e){
    e.clear();std::uint32_t v=0;
    if(!live_buffer(p,a,b)||word<b.words()||word>0x3FFFFFFFu||!get(a.snapshot(),b.raw_coordinate()+word*4,4,v)){
        return fail(e,"Word buffer past-end read outside known arena bytes");
    }
    out=v;return true;
}
bool store_word_arena_buffer(const WordArenaProfile& p,const WordArenaBufferCall& c,OwnedWordArena& a,const WordArenaBuffer& b,std::uint32_t word,std::uint32_t value,std::string& e){
    e.clear();if(!buffer_call(p,c,a,b,0x40368)||word>=b.words()){return fail(e,"Word buffer store source/order/extent differs");}
    // Four-byte indexed stores cannot overlap a header; validation precedes all writes.
    if(!put(WordArenaAccess::state(a),b.raw_coordinate()+word*4,value)){return fail(e,"Word buffer store backing unavailable");}
    WordArenaAccess::state(a).last_sequence=c.sequence;return true;
}
bool copy_word_arena_buffer(const WordArenaProfile& p,const WordArenaBufferCall& c,OwnedWordArena& a,const WordArenaBuffer& source,const WordArenaBuffer& destination,std::uint32_t words,std::string& e){
    return copy_word_arena_range(p,c,a,source,0,destination,0,words,e);
}
bool copy_word_arena_range(const WordArenaProfile& p,const WordArenaBufferCall& c,OwnedWordArena& a,
    const WordArenaBuffer& source,std::uint32_t source_word,const WordArenaBuffer& destination,
    std::uint32_t destination_word,std::uint32_t words,std::string& e){
    e.clear();if(!buffer_call(p,c,a,destination,0x40418)||!live_buffer(p,a,source)||
        source_word>source.words()||words>source.words()-source_word||
        destination_word>destination.words()||words>destination.words()-destination_word){
        return fail(e,"Word buffer copy source/order/extent differs");
    }
    auto& s=WordArenaAccess::state(a);unsigned from=0,to=0;const unsigned bytes=words*4;
    if(!index(s,source.raw_coordinate()+source_word*4,bytes,from)||!index(s,destination.raw_coordinate()+destination_word*4,bytes,to)){
        return fail(e,"Word buffer copy backing unavailable");
    }
    if(from!=to&&std::uint64_t(from)<std::uint64_t(to)+bytes&&std::uint64_t(to)<std::uint64_t(from)+bytes){
        return fail(e,"Word buffer memcpy overlapping spans unsupported");
    }
    for(unsigned i=0;i<bytes;++i){if(!s.byte_known[from+i]){return fail(e,"Word buffer copy source payload unknown");}}
    if(from!=to){for(unsigned i=0;i<bytes;++i){s.bytes[to+i]=s.bytes[from+i];s.byte_known[to+i]=1;}}
    s.last_sequence=c.sequence;return true;
}
}
