#include "native_random.h"
#include <limits>
namespace hp1native {
void seed_native_random(std::uint32_t seed,NativeRandomState& out) noexcept {
 out={true,seed,0};
}
bool next_native_random15(NativeRandomState& state,std::uint32_t& out) noexcept {
 if(!state.ready||state.draws==std::numeric_limits<std::uint64_t>::max())return false;
 state.value=state.value*std::uint32_t{1103515245}+std::uint32_t{12345};
 ++state.draws;out=(state.value>>16)&0x7FFFu;return true;
}
bool next_native_distinct_index_q12(std::uint32_t count_q12,
    std::uint32_t current_q12,NativeRandomState& state,std::uint32_t& out) noexcept {
 const auto count=count_q12>>12,current=current_q12>>12;
 if(count<2){out=current<<12;return true;}
 if(count==2){out=(std::uint32_t{1}-current)<<12;return true;}
 auto next=state;std::uint32_t draw=0;
 if(!next_native_random15(next,draw))return false;
 auto index=current+1+draw%(count-1);
 if(index>=count)index-=count; // source subtracts once, with unsigned comparison
 out=index<<12;state=next;return true;
}
}
