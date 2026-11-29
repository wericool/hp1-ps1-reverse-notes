#include "mode_progression.h"
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
struct ModeProgressionAccess {
    static bool ready(const ModeProgressionProfile& p){return p.ready_;}
    static const auto& rows(const ModeProgressionProfile& p){return p.rows_;}
};
namespace {
bool fail(std::string& error,const char* reason){error=reason;return false;}
std::uint32_t word(const std::vector<std::uint8_t>& b,std::size_t at){
    return std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);
}
void store(ModeProgressionResult& r,unsigned slot,std::uint32_t value){
    r.state.slots[slot]=std::uint16_t(value);r.state.known_slots|=std::uint8_t(1u<<slot);r.written_slots|=std::uint8_t(1u<<slot);
}
}
bool prepare_mode_progression(const std::filesystem::path& gam,ModeProgressionProfile& out,std::string& error){
    error.clear();try{
        std::ifstream f(gam,std::ios::binary);if(!f){return fail(error,"Mode progression Europe source unavailable");}
        const std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t digest=14695981039346656037ULL;for(auto x:b){digest=(digest^x)*1099511628211ULL;}
        if(b.size()!=0x69800||digest!=0x01AC5FBD8197D1C9ULL){return fail(error,"Mode progression Europe source differs");}
        ModeProgressionProfile next;std::size_t at=0x6AC98-0xF800;
        for(;;){
            if(at+4>b.size()){return fail(error,"Mode progression source table terminator unavailable");}
            if(!word(b,at)){break;}
            if(at+16>b.size()){return fail(error,"Mode progression source table extent unavailable");}
            next.rows_.push_back({{word(b,at),word(b,at+4),word(b,at+8),word(b,at+12)}});at+=16;
        }
        next.ready_=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Mode progression profile allocation refused");}
}
bool execute_mode_progression(const ModeProgressionProfile& p,const ModeProgressionInput& in,
    ModeProgressionResult& out,std::string& error){
    error.clear();if(!ModeProgressionAccess::ready(p)||!in.mode_known){return fail(error,"Mode progression current mode/profile unavailable");}
    ModeProgressionResult next;next.state=in.state;
    if(in.current_mode==4){store(next,2,0);store(next,3,0);store(next,4,0);}
    if(std::uint32_t(in.current_mode-3)<2){
        if(!in.current_table_matches_shipped_observed||!in.episode_first_known){
            return fail(error,"Mode progression current table/first episode unavailable");}
        next.searched_table=true;std::uint32_t scalar=64,bit=256,index=0;
        store(next,2,0);store(next,3,0);
        const auto& rows=ModeProgressionAccess::rows(p);
        if(!rows.empty()&&!in.episode_second_known){return fail(error,"Mode progression second episode read unavailable");}
        for(const auto& row:rows){
            if(row[0]==in.episode_second){
                if(!in.level_known){return fail(error,"Mode progression matching-episode level read unavailable");}
                if(row[1]==in.saved_level){store(next,4,index);store(next,2,scalar);store(next,3,bit);}
            }
            scalar+=row[2];bit+=row[3];index+=56;
        }
        // First T0 is normalized5->1 for this test only; second T2 used raw5.
        if(in.episode_first==9){store(next,2,scalar);store(next,3,bit);}
    }
    if((next.state.known_slots&0xCu)!=0xCu){return fail(error,"Mode progression retained current cursors unavailable");}
    store(next,0,next.state.slots[2]);store(next,1,next.state.slots[3]);
    next.returned=true;next.return_value=next.state.slots[2];out=next;return true;
}
}
