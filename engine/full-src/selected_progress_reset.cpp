#include "selected_progress_reset.h"
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
void bytes(SelectedProgressImage& s,unsigned offset,unsigned count,std::uint8_t value){
    for(unsigned i=0;i<count;++i){s.primary[offset+i]=value;s.primary_known.set(offset+i);}
}
void word(SelectedProgressImage& s,unsigned offset,std::uint32_t value){
    for(unsigned i=0;i<4;++i){bytes(s,offset+i,1,std::uint8_t(value>>(8*i)));}
}
}
bool prepare_selected_progress_reset(const std::filesystem::path& path,SelectedProgressResetProfile& out,std::string& e){
    e.clear();try{
        std::ifstream file(path,std::ios::binary);if(!file){return fail(e,"Selected progress reset original unavailable");}
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(file)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:image){hash=(hash^b)*1099511628211ULL;}
        if(image.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){return fail(e,"Selected progress reset Europe source differs");}
        SelectedProgressResetProfile next;next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(e,"Selected progress reset source host allocation refused");}
}
bool apply_selected_progress_reset(const SelectedProgressResetProfile& profile,const SelectedProgressResetCall& call,
    const SelectedProgressImage& before,SelectedProgressImage& after,SelectedProgressResetShared& shared,
    SelectedProgressResetResult& result,std::string& e){
    e.clear();
    if(!profile.ready_||!call.observed||call.source_address!=0x340C4||!call.sequence||call.sequence<=before.last_sequence){
        return fail(e,"Selected progress reset current source/order unavailable");
    }
    auto next=before;
    // Source order: two whole32-bit stores, then halfword and byte clears.
    word(next,0x564,0x8000);word(next,0x560,0x8000);
    bytes(next,0x10,2,0);bytes(next,0x58,1,0);
    SelectedProgressResetShared next_shared;next_shared.known=true;next_shared.raw_78adc=0;
    if(!call.argument_s1){
        // The skipped JAL's delay-slot clear is not executed when s1!=0.
        bytes(next,6,1,0);
        bytes(next,1,1,1);bytes(next,2,1,1);bytes(next,4,1,7);bytes(next,5,1,0);bytes(next,3,1,0);
        bytes(next,6,1,1);bytes(next,7,1,1);bytes(next,8,1,7);bytes(next,9,1,0);
        bytes(next,10,1,1);bytes(next,11,1,1);bytes(next,12,1,7);bytes(next,13,1,0);
    }
    bytes(next,0x59,540,0);bytes(next,0x275,352,0);bytes(next,0x3F8,329,0);
    bytes(next,14,1,1);bytes(next,15,1,1);
    for(unsigned offset:{0x3E8u,0x3ECu,0x3F0u,0x3F4u,0x3DCu,0x3D8u,0x3E0u,0x3E4u}){word(next,offset,0);}
    word(next,0x568,0);next.last_sequence=call.sequence;
    // A raw execution receipt is not an observation of all typed aliases.
    next.observed=false;
    SelectedProgressResetResult receipt;receipt.source_next=0x34158;receipt.new_game_keys_written=!call.argument_s1;receipt.sequence=call.sequence;
    after=next;shared=next_shared;result=receipt;return true;
}
}
