#include "audio_attribute_lowering.h"
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
struct AudioAttributeLoweringAccess {static bool ready(const AudioAttributeLoweringProfile& p){return p.ready_;}};
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
bool read(const AudioEngineRegion& r,unsigned offset,unsigned width,std::uint32_t& value){
    if(r.bytes.size()!=r.known.size()||offset>r.bytes.size()||width>r.bytes.size()-offset)return false;
    value=0;for(unsigned i=0;i<width;++i){if(!r.known[offset+i])return false;value|=std::uint32_t(r.bytes[offset+i])<<(8*i);}return true;
}
std::uint16_t volume(std::uint32_t raw,bool use_mode,std::uint32_t mode){
    if(!use_mode||mode<1||mode>7)return std::uint16_t(raw&0x7FFF);
    const auto signed_rate=raw>=0x8000?std::int32_t(raw)-0x10000:std::int32_t(raw);
    const auto rate=signed_rate<0?0:signed_rate>127?127:signed_rate;
    return std::uint16_t((0x8000+((mode-1)<<12))|std::uint32_t(rate));
}
}
bool prepare_audio_attribute_lowering(const std::filesystem::path& gam,AudioAttributeLoweringProfile& out,std::string& error){
    error.clear();try{
        std::ifstream f(gam,std::ios::binary);if(!f)return fail(error,"Audio attributes Europe source unavailable");
        const std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto v:b)hash=(hash^v)*1099511628211ULL;
        if(b.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL)return fail(error,"Audio attributes Europe source differs");
        AudioAttributeLoweringProfile next;next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Audio attribute source allocation refused");}
}
bool lower_audio_physical_attributes(const AudioAttributeLoweringProfile& profile,const AudioEngineRegion& physical,
    const AudioAttributeAddressControls& controls,AudioAttributeLoweringResult& out,std::string& error){
    error.clear();if(!AudioAttributeLoweringAccess::ready(profile))return fail(error,"Audio attribute source profile unavailable");
    std::uint32_t flags=0,mask=0;
    if(!read(physical,0x18,4,flags)||!read(physical,0x14,4,mask))return fail(error,"Audio attribute selector/flags unknown");
    if((mask&0xFFFFFF)&&(!flags||(flags&0xF860)))return fail(error,"Audio note/ADSR subfield lowering remains unsupported");
    try {
        AudioAttributeLoweringResult next;next.physical_coordinate=physical.coordinate;next.dirty_flags=flags;next.voice_mask=mask;
        for(unsigned voice=0;voice<24;++voice){
            if(!(mask&(1u<<voice)))continue;
            const auto push=[&](AudioAttributeKind kind,std::uint32_t pc,unsigned reg,std::uint32_t value,std::uint32_t adjusted=0){
                next.requests.push_back({kind,pc,voice,16*voice+reg,std::uint16_t(value),adjusted});
            };
            std::uint32_t raw=0,mode=0;
            if(flags&0x10){if(!read(physical,0x28,2,raw))return fail(error,"Audio physical pitch unknown");push(AudioAttributeKind::Pitch,0x61360,4,raw);}
            if(flags&1){if(!read(physical,0x1C,2,raw)||((flags&4)&&!read(physical,0x20,2,mode)))return fail(error,"Audio left volume/mode unknown");push(AudioAttributeKind::LeftVolume,0x6149C,0,volume(raw,(flags&4)!=0,mode));}
            if(flags&2){if(!read(physical,0x1E,2,raw)||((flags&8)&&!read(physical,0x22,2,mode)))return fail(error,"Audio right volume/mode unknown");push(AudioAttributeKind::RightVolume,0x6157C,2,volume(raw,(flags&8)!=0,mode));}
            for(unsigned loop=0;loop<2;++loop){
                if(!(flags&(loop?0x10000:0x80)))continue;
                if(!read(physical,loop?0x34:0x30,4,raw)||!controls.alignment_known)return fail(error,"Audio source address/alignment unknown");
                if(controls.alignment){
                    if(!controls.unit_known)return fail(error,"Audio address unit unknown");
                    if(!controls.unit){next.address_division_break=true;next.stop_source_address=0x698A8;out=std::move(next);return true;}
                    if(raw%controls.unit){if(!controls.mask_known)return fail(error,"Audio address rounding mask unknown");raw=(raw+controls.unit)&~controls.mask;}
                }
                if(!controls.shift_known)return fail(error,"Audio address shift unknown");
                push(loop?AudioAttributeKind::LoopAddress:AudioAttributeKind::StartAddress,0x69914,loop?14:6,raw>>(controls.shift&31),raw);
            }
            if(flags&0x20000){if(!read(physical,0x4E,2,raw))return fail(error,"Audio packed ADSR1 unknown");push(AudioAttributeKind::Adsr1,0x615E4,8,raw);}
            if(flags&0x40000){if(!read(physical,0x50,2,raw))return fail(error,"Audio packed ADSR2 unknown");push(AudioAttributeKind::Adsr2,0x61610,10,raw);}
        }
        next.lowering_returned=true;out=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Audio attribute plan allocation refused");}
}
}
