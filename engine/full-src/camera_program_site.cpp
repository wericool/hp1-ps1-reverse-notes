#include "camera_program_site.h"
#include <algorithm>
#include <cstring>
namespace hp1native { namespace {
struct Span {std::uint32_t begin,end;std::uint64_t hash;};
struct Shape {
    CameraProgramIdentity kind;const char* name;std::uint32_t size,entry;
    std::array<std::uint32_t,12> prefix;
    std::vector<Span> spans;
    std::vector<std::uint32_t> c6,variables;
};
const Shape shapes[]={
 {CameraProgramIdentity::Camera,"Camera",0x1744,0x13d0,
  {{2,0x1000,0xfffffee3u,0x200,0,0xffffff96u,8,0x2000,0xffffff79u,8,0x3000,0xffffff7eu}},
  {{0,0x3a0,0x8f19ead288fad95cull},{0x3a4,0x1744,0x16bd5af53d731652ull}}, {0x13dc},{0x3a0}},
 {CameraProgramIdentity::CameraBroomBehind,"CameraBroomBehind",0x7e8,0x108,
  {{8,0xaed000,0xffffffe3u,8,0x2000,0xffffffebu,8,0x3000,0xffffffe8u,8,0xaea000,0xffffffe8u}},
  {{0,0x7e8,0x5603371d04cb5cdcull}}, {0x114,0x660},{}},
 {CameraProgramIdentity::TitleScreenCamera,"TitleScreenCamera",0x124,0x64,
  {{6,0x45,0x1000,1,0x45,0x2000,6,0x45,0x3000,11,0x45,0x4000}},
  {{0,0x78,0xe1b642f7005c6b2cull},{0x7c,0xac,0xc7c19de99987f27bull},
   {0xb0,0xc0,0x25a128a098fa3927ull},{0xc4,0xd4,0x0a9f543cac0a8538ull},
   {0xd8,0xe8,0xac20636a3c613cddull},{0xec,0xfc,0x77a68dc01c86e8deull},
   {0x100,0x124,0x6622042c5a560386ull}}, {0x80},{0x78,0xac,0xc0,0xd4,0xe8,0xfc}}
};
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
std::int32_t signed_word(std::uint32_t bits){std::int32_t value;std::memcpy(&value,&bits,4);return value;}
bool valid(const CastleHubLevelRecords& l,const LevelScriptRecord& s){
 if(s.payload.size%4||s.words.size()!=s.payload.size/4||s.payload.offset>l.dpsx.size()||s.payload.size>l.dpsx.size()-s.payload.offset)return false;
 for(std::size_t i=0;i<s.words.size();++i)for(unsigned j=0;j<4;++j)if(std::uint8_t(s.words[i]>>(8*j))!=l.dpsx[s.payload.offset+i*4+j])return false;
 return true;
}
bool own_name(const CastleHubLevelRecords& l,const LevelScriptRecord& s,std::uint32_t entry,const char* name,std::uint32_t& metadata){
 if(entry%4||entry/4>s.words.size()||s.words.size()-entry/4<3||s.words[entry/4]!=0xcf||s.words[entry/4+1]!=0xe2)return false;
 const auto at=std::int64_t(entry)+12+signed_word(s.words[entry/4+2]);const auto count=std::strlen(name)+1;
 if(at<0||std::uint64_t(at)>s.payload.size||count>s.payload.size-std::uint64_t(at)||std::memcmp(l.dpsx.data()+s.payload.offset+at,name,count))return false;
 metadata=s.payload.offset+std::uint32_t(at);return true;
}
} // namespace
CameraProgramPresence discover_camera_program_site(const CastleHubLevelRecords& l,CameraProgramSite& output,std::string& error){
 error.clear();const auto fail=[&](CameraProgramPresence s,const char* reason){error=reason;return s;};
 for(std::size_t i=0;i<l.scripts.size();++i){
  const auto& s=l.scripts[i];if(!valid(l,s))return fail(CameraProgramPresence::InvalidLevel,"Camera program own extent/word provenance differs");
  for(std::size_t j=0;j<i;++j){const auto& b=l.scripts[j];if(s.payload.size&&b.payload.size&&std::uint64_t(s.payload.offset)<std::uint64_t(b.payload.offset)+b.payload.size&&std::uint64_t(b.payload.offset)<std::uint64_t(s.payload.offset)+s.payload.size)return fail(CameraProgramPresence::InvalidLevel,"Camera script extents overlap");}
 }
 CameraProgramSite site;const Shape* selected=nullptr;
 for(std::size_t i=0;i<l.scripts.size();++i){const auto& s=l.scripts[i];
  for(const auto& shape:shapes){std::uint32_t metadata=0;
   bool named=false;for(std::size_t p=0;p+3<=s.words.size();++p){std::uint32_t ignored=0;if(own_name(l,s,std::uint32_t(p*4),shape.name,ignored)){named=true;break;}}
   const bool prefix=s.words.size()>=shape.prefix.size()&&std::equal(shape.prefix.begin(),shape.prefix.end(),s.words.begin());
   if(!named&&!prefix)continue;
   if(selected)return fail(CameraProgramPresence::Ambiguous,"Multiple camera program candidates");
   if(s.payload.size!=shape.size)return fail(CameraProgramPresence::UnsupportedProgram,"Camera named/shaped program size differs");
   for(const auto& span:shape.spans)if(fnv(l.dpsx.data()+s.payload.offset+span.begin,span.end-span.begin)!=span.hash)return fail(CameraProgramPresence::UnsupportedProgram,"Camera common program bytes differ");
   if(!own_name(l,s,shape.entry,shape.name,metadata))return fail(CameraProgramPresence::UnsupportedProgram,"Camera own CF metadata differs");
   selected=&shape;site.identity=shape.kind;site.payload=s.payload.offset;site.metadata_dpsx=metadata;
   ActorInstantiationError failure;
   if(resolve_actor_script_entry(l,s.payload.offset+shape.entry,site.entry,&failure)!=ActorInstantiationStatus::Ok||site.entry.script_index!=i)return fail(CameraProgramPresence::InvalidLevel,"Camera entry ownership differs");
   for(auto at:shape.c6){ActorScriptEntry entry;if(s.words[at/4]!=0xc6||resolve_actor_script_entry(l,s.payload.offset+at,entry,&failure)!=ActorInstantiationStatus::Ok||entry.script_index!=i)return fail(CameraProgramPresence::InvalidLevel,"Camera C6 source ownership differs");site.c6_sites.push_back(entry);}
   for(auto at:shape.variables)site.variable_operands.emplace_back(at/4,s.words[at/4]);
  }
 }
 if(!selected)return fail(CameraProgramPresence::Absent,"Camera program absent from map");
 for(std::size_t i=0;i<l.scripts.size();++i){const auto& s=l.scripts[i];
  for(std::size_t p=2;p+6<=s.words.size();++p){if(s.words[p]!=0xd9||s.words[p-2]!=0xb1||s.words[p-1]!=site.entry.dpsx_offset)continue;
   ActorD9Descriptor d;ActorInstantiationError failure;
   if(decode_actor_d9(l,std::uint32_t(i),std::uint32_t(p),site.entry.dpsx_offset,d,&failure)!=ActorInstantiationStatus::Ok)return fail(CameraProgramPresence::UnsupportedProgram,"Camera own D9 source differs");
   const bool ordinary=site.identity==CameraProgramIdentity::Camera;
   if(site.identity==CameraProgramIdentity::TitleScreenCamera||d.parameter_count!=(ordinary?0u:6u)||d.local_count!=(ordinary?15u:27u)||d.trigger_count_raw!=(ordinary?6u:8u)||d.extra_raw!=(ordinary?0x248000u:0x40200u)||d.collision_words_raw)return fail(CameraProgramPresence::UnsupportedProgram,"Camera constructor descriptor differs");
   site.creation_sites.push_back(d);
  }
 }
 for(std::size_t i=0;i<l.actors.size();++i){const auto& a=l.actors[i];if(a.script_index==site.entry.script_index&&a.entry_byte_offset==site.entry.word_offset*4)site.static_entry_owners.push_back(std::uint32_t(i));}
 output=std::move(site);return CameraProgramPresence::Present;
}
} // namespace hp1native
