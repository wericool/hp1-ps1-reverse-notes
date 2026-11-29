#include "audio_voice_readback.h"
namespace hp1native { namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
void put(AudioVoiceAttributeBytes& a,unsigned offset,std::uint32_t value,unsigned width){
    for(unsigned i=0;i<width;++i){a.bytes[offset+i]=std::uint8_t(value>>(8*i));a.known[offset+i]=1;}
}
std::uint32_t word(const AudioVoiceAttributeBytes& a){
    return std::uint32_t(a.bytes[0])|(std::uint32_t(a.bytes[1])<<8)|(std::uint32_t(a.bytes[2])<<16)|(std::uint32_t(a.bytes[3])<<24);
}
std::array<std::uint16_t,2> volume(std::uint16_t raw){
    const unsigned mode=raw&0x8000?((raw>>12)==15?7:(raw>>12)-7):0;
    const auto value=std::uint32_t(raw&0x8000?raw&0xFFF:raw);
    return {std::uint16_t(value>=0x4000?value-0x8000:value),std::uint16_t(mode)};
}
}
bool read_audio_voice_attributes(const AudioPitchConversionProfile& profile,const AudioVoiceAttributeBytes& input,
    const AudioVoiceReadObservations& observed,AudioVoiceReadbackResult& out,std::string& error){
    error.clear();for(unsigned i=0;i<4;++i){if(!input.known[i]){return fail(error,"Audio voice selector unknown");}}
    const auto mask=word(input)&0xFFFFFF;AudioVoiceReadbackResult result;result.attributes=input;
    if(!mask){result.returned=true;result.value=0xFFFFFFFF;out=result;return true;}
    unsigned voice=0;while(!(mask&(1u<<voice))){++voice;}
    if(!observed.ordered_reads_observed||observed.voice!=voice){return fail(error,"Audio voice ordered read identity unavailable");}
    for(unsigned i=0;i<6;++i){if(!observed.known[i]){return fail(error,"Audio voice pre-conversion read unavailable");}}
    result.voice=voice;const auto& values=observed.values;
    const auto left=volume(values[0]),right=volume(values[1]);auto& a=result.attributes;
    put(a,8,left[0],2);put(a,10,right[0],2);put(a,14,right[1],2);put(a,12,left[1],2);
    put(a,16,values[2],2);put(a,18,values[3],2);put(a,20,values[4],2);
    auto conversion=observed.conversion;conversion.base_note=values[5]>>8;conversion.fine_note=values[5]&0xFF;conversion.pitch=values[4];
    if(!convert_audio_pitch(profile,conversion,result.conversion,error)){return false;}
    if(result.conversion.division_break){result.division_break=true;out=result;return true;}
    if(!result.conversion.returned){return fail(error,"Audio voice conversion did not return");}
    for(unsigned i=6;i<12;++i){if(!observed.known[i]){return fail(error,"Audio voice post-conversion read unavailable");}}
    if(!observed.shift_known){return fail(error,"Audio voice address shift unknown");}
    put(a,22,result.conversion.value,2);put(a,24,values[6],2);put(a,26,values[7],2);
    put(a,28,std::uint32_t(values[8])<<(observed.address_shift&31),4);
    put(a,32,std::uint32_t(values[9])<<(observed.address_shift&31),4);
    const auto adsr1=values[10],adsr2=values[11];const unsigned sustain_mode=adsr2&0xE000;
    put(a,36,adsr1&0x8000?5:1,4);
    put(a,40,sustain_mode==0xC000?7:sustain_mode==0x8000?5:sustain_mode==0x4000?3:1,4);
    put(a,44,adsr2&0x20?7:3,4);
    put(a,48,(adsr1>>8)&0x3F,2);put(a,50,(adsr1>>4)&15,2);
    put(a,52,(adsr2>>6)&0x7F,2);put(a,54,adsr2&31,2);
    put(a,56,adsr1&15,2);put(a,58,adsr1,2);put(a,60,adsr2,2);
    result.returned=true;result.value=adsr1&15;out=result;return true;
}
}
