#include "audio_reverb_mask.h"
#include <fstream>
#include <iterator>
#include <new>
#include <utility>
namespace hp1native {
struct AudioReverbMaskAccess {static bool ready(const AudioReverbMaskProfile& p){return p.ready_;}};
bool prepare_audio_reverb_mask(const std::filesystem::path& gam,AudioReverbMaskProfile& out,std::string& e){
 try{std::ifstream f(gam,std::ios::binary);if(!f){e="Reverb mask source unavailable";return false;}
 const std::vector<std::uint8_t>b((std::istreambuf_iterator<char>(f)),{});
 std::uint64_t hash=14695981039346656037ULL;for(auto v:b)hash=(hash^v)*1099511628211ULL;
 if(b.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){e="Reverb mask Europe source differs";return false;}
 AudioReverbMaskProfile n;n.ready_=true;out=n;e.clear();return true;
 }catch(const std::bad_alloc&){e="Reverb mask source allocation refused";return false;}
}
bool plan_audio_reverb_mask(const AudioReverbMaskProfile& p,unsigned mode,std::uint32_t input,
 const AudioKeyCommandControls& commands,const AudioReverbMaskPair& pair,AudioReverbMaskPlan& out,std::string& e){
 e.clear();if(!AudioReverbMaskAccess::ready(p)||!commands.route_known||!pair.known[0]||!pair.known[1]){
 e="Reverb mask profile/current route or unconditional pair reads unavailable";return false;}
 const bool buffered=(commands.route&1)!=0,valid=mode==0||mode==1||mode==8;
 if(!buffered&&(!commands.sdk_base_known||!commands.sdk_base||(commands.sdk_base&1))){e="Reverb mask native control binding unavailable";return false;}
 if(buffered&&valid&&!commands.pending_flags_known){e="Reverb mask buffered pending flags unknown";return false;}
 try{
 AudioReverbMaskPlan n;n.mode=mode;n.requested_mask=input&0xFFFFFF;n.commands=commands;n.pair=pair;n.buffered_route=buffered;
 const std::uint32_t low=pair.value[0],high=pair.value[1],old=low|((high&255)<<16);
 const std::uint32_t at=buffered?0x886E0:0x198;
 auto read=[&](unsigned pc,unsigned index){n.reads.push_back({pc,at+2*index,pair.value[index],!buffered});};
 auto write=[&](unsigned pc,unsigned index){n.writes.push_back({pc,at+2*index,n.pair.value[index],2,!buffered});};
 read(0x6A194,1);read(0x6A1A0,0);n.return_value=old;
 if(valid){
 if(mode==8){n.pair.value[0]=std::uint16_t(input);n.pair.value[1]=std::uint16_t((input>>16)&255);n.return_value=n.requested_mask;
 write(buffered?0x6A3A0:0x6A3F0,0);write(buffered?0x6A3AC:0x6A3FC,1);
 }else{
 read(mode==1?(buffered?0x6A20C:0x6A268):(buffered?0x6A2C4:0x6A32C),0);
 n.pair.value[0]=std::uint16_t(mode==1?(low|input):(low&~input));
 write(mode==1?(buffered?0x6A218:0x6A274):(buffered?0x6A2D8:0x6A340),0);
 read(mode==1?(buffered?0x6A220:0x6A27C):(buffered?0x6A2E4:0x6A34C),1);
 const auto high_bits=(input>>16)&255;
 n.pair.value[1]=std::uint16_t(mode==1?(high|high_bits):(high&~high_bits));
 write(mode==1?(buffered?0x6A234:0x6A288):(buffered?0x6A2F8:0x6A358),1);
 n.return_value=mode==1?(old|n.requested_mask):(old&~n.requested_mask);
 }
 if(buffered){n.commands.pending_flags|=8;n.writes.push_back({mode==1?0x6A24CU:mode==0?0x6A310U:0x6A3CCU,0x70F34,n.commands.pending_flags,4,false});}
 }
 n.return_value&=0xFFFFFF;n.returned=true;out=std::move(n);return true;
 }catch(const std::bad_alloc&){e="Reverb mask plan allocation refused";return false;}
}
}
