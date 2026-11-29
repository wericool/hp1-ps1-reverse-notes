#include "audio_key_command.h"
#include <fstream>
#include <iterator>
#include <new>
#include <utility>
namespace hp1native {
struct AudioKeyCommandAccess {static bool ready(const AudioKeyCommandProfile& p){return p.ready_;}};
bool prepare_audio_key_command(const std::filesystem::path& gam,AudioKeyCommandProfile& out,std::string& e){
 try{std::ifstream f(gam,std::ios::binary);if(!f){e="Key-command source unavailable";return false;}
 const std::vector<std::uint8_t>b((std::istreambuf_iterator<char>(f)),{});
 std::uint64_t hash=14695981039346656037ULL;for(auto v:b)hash=(hash^v)*1099511628211ULL;
 if(b.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){e="Key-command Europe source differs";return false;}
 AudioKeyCommandProfile n;n.ready_=true;out=n;e.clear();return true;
 }catch(const std::bad_alloc&){e="Key-command source allocation refused";return false;}
}
bool plan_audio_key_command(const AudioKeyCommandProfile& p,unsigned mode,std::uint32_t input,
 const AudioKeyCommandControls& c,AudioKeyCommandPlan& out,std::string& e){
 e.clear();if(!AudioKeyCommandAccess::ready(p)){e="Key-command profile unavailable";return false;}
 try{
 AudioKeyCommandPlan n;n.mode=mode;n.mask=input&0xFFFFFF;n.controls=c;
 if(mode!=0&&mode!=1){n.returned=true;n.return_value=1;out=std::move(n);return true;}
 if(!c.route_known){e="Key-command current route unknown";return false;}
 const auto mask=n.mask;const auto high=std::uint16_t(mask>>16);const auto low=std::uint16_t(mask);
 n.buffered_route=(c.route&1)!=0;
 auto write=[&](unsigned pc,unsigned at,unsigned value,unsigned width,bool control=false){n.writes.push_back({pc,at,value,width,control});};
 if(n.buffered_route){
 const unsigned selected=mode==1?0:2,opposite=mode==1?2:0;
 if(!c.pending_flags_known||!c.pending_key_mask_known||!c.buffered_known[opposite]||!c.buffered_known[opposite+1]){
 e="Key-command buffered software state unknown";return false;}
 n.controls.buffered[selected]=low;n.controls.buffered[selected+1]=high;
 n.controls.buffered_known[selected]=n.controls.buffered_known[selected+1]=true;
 write(mode==1?0x608E8:0x609AC,0x886D0+selected*2,low,2);
 write(mode==1?0x608EC:0x609B0,0x886D2+selected*2,high,2);
 n.controls.pending_flags=c.pending_flags|1;
 write(mode==1?0x60904:0x609C8,0x70F34,n.controls.pending_flags,4);
 n.controls.pending_key_mask=mode==1?(c.pending_key_mask|mask):(c.pending_key_mask&~mask);
 write(mode==1?0x6091C:0x609E0,0x70F30,n.controls.pending_key_mask,4);
 if(c.buffered[opposite]&low){n.controls.buffered[opposite]=std::uint16_t(c.buffered[opposite]&~mask);
 write(mode==1?0x60940:0x60A04,0x886D0+opposite*2,n.controls.buffered[opposite],2);}
 n.return_value=c.buffered[opposite+1]&high;
 if(n.return_value){n.controls.buffered[opposite+1]=std::uint16_t(c.buffered[opposite+1]&~high);
 n.return_value=n.controls.buffered[opposite+1];
 write(mode==1?0x60968:0x60A2C,0x886D2+opposite*2,n.return_value,2);}
 }else{
 if(!c.key_cache_known||!c.sdk_base_known||!c.sdk_base||(c.sdk_base&1)){
 e="Key-command immediate cache/current native control binding unavailable";return false;}
 write(mode==1?0x60980:0x60A3C,mode==1?0x188:0x18C,low,2,true);
 write(mode==1?0x60988:0x60A40,mode==1?0x18A:0x18E,high,2,true);
 n.controls.key_cache=mode==1?(c.key_cache|mask):(c.key_cache&~mask);
 write(0x60A58,0x70F08,n.controls.key_cache,4);n.return_value=n.controls.key_cache;
 }
 n.returned=true;out=std::move(n);return true;
 }catch(const std::bad_alloc&){e="Key-command plan allocation refused";return false;}
}
}
