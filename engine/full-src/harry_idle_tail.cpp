#include "harry_idle_tail.h"
#include <fstream>
namespace hp1native { namespace {
std::uint64_t hash(const std::uint8_t* b,std::size_t n){std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<n;++i)h=(h^b[i])*1099511628211ULL;return h;}
bool source(const CastleHubLevelRecords& l){
 if(l.scripts.size()!=64||l.actors.size()!=120)return false;
 const auto& s=l.scripts[11];if(s.payload.offset!=0x709A4||s.payload.size!=22908||s.words.size()!=5727||s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset||hash(l.dpsx.data()+s.payload.offset,s.payload.size)!=0xF5BA7ADCF075B246ULL)return false;
 for(std::size_t i=0;i<s.words.size();++i){const auto* b=l.dpsx.data()+s.payload.offset+i*4;const auto w=std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);if(w!=s.words[i])return false;}
 return s.words[0x3A3C/4]==0xF75C0011&&s.words[0x3A40/4]==0xFEEE002B;
}
}
bool prepare_harry_idle_tail(const std::filesystem::path& path,const CastleHubLevelRecords& l,HarryIdleTailProfile& p,std::string& e){
 p=HarryIdleTailProfile{};std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f){e="Original Harry tail executable unavailable";return false;}const auto n=f.tellg();if(n<=0||n>0x180000){e="Original Harry tail executable extent differs";return false;}std::vector<std::uint8_t> b(static_cast<std::size_t>(n));f.seekg(0);f.read(reinterpret_cast<char*>(b.data()),n);if(!f||hash(b.data(),b.size())!=0x01AC5FBD8197D1C9ULL||!source(l)){e="Original Harry tail executable/script differs";return false;}p.ready_=true;e.clear();return true;
}
HarryAnimationCommandStatus apply_harry_idle_tail(const HarryIdleTailProfile& p,const CastleHubLevelRecords& l,bool admitted,bool observed,std::uint32_t boundary,ActorInstance& actor,const hp1_native::gameplay::Globals& globals,std::uint32_t& next,std::string& e){
 using S=HarryAnimationCommandStatus;
 if(!p.ready_||!source(l)){e="Harry tail source/profile differs";return S::UnqualifiedSource;}
 if(!admitted||!observed){e="Harry tail preceding body or current globals unobserved";return S::UnknownObservations;}
 if(actor.actor_id!=13||actor.entry.script_index!=11||actor.entry.word_offset!=0x2F04/4||actor.entry.dpsx_offset!=0x738A8||actor.model_index!=6||!actor.normal_defaults_initialized||actor.construction_pool!=ActorInstance::ConstructionPool::Normal){e="Harry tail actor differs";return S::InvalidActor;}
 if(boundary!=0x3A3C||globals.values[89]!=0||(std::uint32_t(globals.values[87])&0x04000000u)){e="Harry tail input/audio routine route is outside finite admission";return S::UnsupportedRoute;}
 actor.flags_9c|=2u;next=0x35FC;e.clear();return S::Applied;
}
}
