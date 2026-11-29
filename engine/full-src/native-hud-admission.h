#pragma once
#include "native-story-book.h"
namespace hp1native {
// Only the30394->2E520 admission. The later framebuffer/menu effects remain
// separate callers; this receipt never claims that whole30394 was executed.
inline bool native_hud_admission(std::uint32_t mode,bool modeKnown,std::uint32_t control,bool controlKnown,
    const NativeStoryBookSnapshot* book,bool& admitted,std::string& error){
    if(!modeKnown){error="HUD admission current775F8 unknown";return false;}
    if(mode!=3){admitted=false;error.clear();return true;}
    if(!controlKnown){error="HUD admission current77610 unknown";return false;}
    if(control==2){admitted=false;error.clear();return true;}
    std::uint32_t gate=0;
    if(!book||!book->initialized||!story_read(*book,0x21,1,gate)){error="HUD admission actual StoryBook78EB9 unknown";return false;}
    admitted=gate==0;error.clear();return true;
}
inline bool qualify_native_hud_admission(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="HUD admission source unavailable";return false;}
    f.seekg(0x30394-0xf800);std::uint64_t hash=14695981039346656037ull;
    for(unsigned n=0;n<0x104;++n){const auto v=f.get();if(v<0){error="HUD admission source truncated";return false;}hash=(hash^std::uint8_t(v))*1099511628211ull;}
    if(hash!=8479606631349326416ull){error="HUD admission source differs";return false;}error.clear();return true;
}
}
