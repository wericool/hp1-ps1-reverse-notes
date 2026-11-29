#pragma once
#include <cstdint>
namespace hp1native {
// Shared literal quarter-table scan; callers retain the two original comparison policies.
template<class Read>
inline bool scan_original_sine(std::int32_t input,bool strict,Read&& read,bool& found,std::uint32_t& index){
    const bool negative=input<0;bool match=false;std::uint32_t selected=0;
    for(std::uint32_t i=negative?2048u:0u;i<(negative?3072u:1024u);++i){
        std::int32_t sample=0;if(!read(i,sample))return false;
        const bool accepts=negative?(strict?sample<input:sample<=input):(strict?input<sample:input<=sample);
        if(accepts){match=true;selected=i;break;}
    }
    found=match;index=selected;return true;
}
//41918: inclusive search; a miss consumes the input and pushes nothing.
template<class Read>
inline bool inverse_original_sine41918(std::int32_t input,Read&& read,bool& found,std::int32_t& angle){
    bool match=false;std::uint32_t index=0;
    if(!scan_original_sine(input,false,read,match,index))return false;
    found=match;if(match)angle=std::int32_t(index<<12);return true;
}
//45ED8: strict search, source early4095 threshold and wrapped remapping.
// Result is an angle INDEX;41A04 applies the final<<12 in ASL1DE.
template<class Read>
inline bool quantize_original_sine45ed8(std::int32_t input,Read&& read,std::int32_t& angle){
    if(input>=4095){angle=0;return true;}
    bool match=false;std::uint32_t index=0;
    if(!scan_original_sine(input,true,read,match,index))return false;
    angle=match?std::int32_t((5120u-index)&4095u):0;return true;
}
}
