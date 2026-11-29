#include "audio_pitch_conversion.h"
#include <fstream>
#include <iterator>
#include <new>
#include <vector>
namespace hp1native {
struct AudioPitchConversionAccess {
    static bool ready(const AudioPitchConversionProfile& p){return p.ready_;}
    static const auto& semitone(const AudioPitchConversionProfile& p){return p.semitone_;}
    static const auto& fine(const AudioPitchConversionProfile& p){return p.fine_;}
};
namespace {bool fail(std::string& e,const char* s){e=s;return false;}
std::uint16_t half(const std::uint8_t* p){return std::uint16_t(p[0])|std::uint16_t(std::uint16_t(p[1])<<8);}}
bool prepare_audio_pitch_conversion(const std::filesystem::path& gam,AudioPitchConversionProfile& out,std::string& error){
    error.clear();try{
        std::ifstream f(gam,std::ios::binary);if(!f){return fail(error,"Audio pitch Europe source unavailable");}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:bytes){hash=(hash^b)*1099511628211ULL;}
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){return fail(error,"Audio pitch Europe source differs");}
        AudioPitchConversionProfile next;
        for(unsigned i=0;i<12;++i){next.semitone_[i]=half(bytes.data()+(0x75C7C-0xF800)+2*i);}
        for(unsigned i=0;i<128;++i){next.fine_[i]=half(bytes.data()+(0x75C94-0xF800)+2*i);}
        next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Audio pitch source allocation refused");}
}
bool convert_audio_pitch(const AudioPitchConversionProfile& profile,const AudioPitchConversionInput& input,
    AudioPitchConversionResult& out,std::string& error){
    error.clear();if(!AudioPitchConversionAccess::ready(profile)||!input.current_tables_match_shipped_observed){
        return fail(error,"Audio pitch current table source unavailable");}
    const auto pitch=std::uint32_t((input.pitch&0xFFFF)>=0x4000?0x3FFF:input.pitch&0xFFFF);
    unsigned highest=0;for(unsigned bit=0;bit<14;++bit){if((pitch>>bit)&1){highest=bit;}}
    const auto normalized=std::uint32_t((pitch<<(15-highest))&0xFFFF);
    AudioPitchConversionResult result;std::uint32_t semitone=0,fine=0,denominator=0;
    if(!pitch){
        if(!input.zero_temporaries_known||!input.zero_denominator_known){return fail(error,"Audio zero pitch temporary/denominator preimage unavailable");}
        semitone=input.incoming_t2;fine=input.incoming_t1;denominator=input.zero_denominator;
        result.zero_denominator_coordinate=0x75C7C+2*(semitone&0xFFFF);
        const auto index=semitone&0xFFFF;
        if(index<140){const auto expected=index<12?AudioPitchConversionAccess::semitone(profile)[index]:AudioPitchConversionAccess::fine(profile)[index-12];
            if(denominator!=expected){return fail(error,"Audio zero pitch denominator contradicts captured tables");}}
        if(!denominator){result.division_break=true;result.stop_source_address=0x6A5F0;result.t1=fine;result.t2=semitone;out=result;return true;}
    }else{
        const auto& tables=AudioPitchConversionAccess::semitone(profile);
        bool found=false;for(int i=11;i>=0;--i){if(normalized>=tables[unsigned(i)]){semitone=unsigned(i);found=true;break;}}
        if(!found){return fail(error,"Audio pitch shipped semitone search unavailable");}
        denominator=tables[semitone];
        if(!denominator){return fail(error,"Audio pitch shipped denominator unavailable");}
        const auto quotient=((normalized<<15)/denominator)&0xFFFF;
        const auto& fine_table=AudioPitchConversionAccess::fine(profile);found=false;
        for(int i=127;i>=0;--i){if(quotient>=fine_table[unsigned(i)]){fine=unsigned(i);found=true;break;}}
        if(!found){return fail(error,"Audio pitch shipped fine search unavailable");}
    }
    // Unsigned32 math reproduces ADDIU/ADDU wrap, including inherited zero-pitch
    // temporaries. Fine carry uses low16, final note stores low16<<8|fine&7E.
    result.t1=input.fine_note+fine+1;
    result.t2=input.base_note+12u*(std::uint32_t(highest)-12u)+semitone+((result.t1&0xFFFF)>>7);
    result.value=((result.t2&0xFFFF)<<8)|(result.t1&0x7E);result.returned=true;
    out=result;return true;
}
}
