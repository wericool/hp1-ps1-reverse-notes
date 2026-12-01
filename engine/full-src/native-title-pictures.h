#pragma once
#include "native-front-end-title.h"
#include "front_end_heap.h"
#include <optional>
#include <fstream>
namespace hp1native {
// Persistent process words retained from the FINAL existing title/front-end.
// Current UI fade/input/audio are deliberately owned by their existing owners.
struct NativeTitleLogoBuffer {std::uint32_t coordinate=0;std::vector<std::uint8_t> bytes,known;};
struct NativeTitleProcessState {
    bool known=false;std::uint64_t process=0,origin_sequence=0,origin_enters=0,sequence=0;
    std::uint32_t item_78af4=0;std::uint8_t boot_79458=0,delay_79454=0;
    bool pause_wrapper_known=false;std::uint32_t pause_wrapper_77b7c=0; //actual retainedGP584,not the audio graph pause flag
    bool load_request_known=false;std::uint32_t load_request_7847c=0;
    bool idle_known=false;std::uint32_t idle_77608=0;std::uint64_t idle_source_sequence=0;
    NativeFrontEndBackdrop backdrop;
    std::array<std::uint8_t,1024> palette_bytes{},palette_known{}; //actual7B610/7B810 process CLUT copies
    bool logo_prepared=false;std::uint32_t logo_flag_78ef0=0,logo_scene=0;
    std::uint64_t logo_heap_generation=0,logo_sequence=0;
    NativeTitleLogoBuffer vectors,projected;
    bool logo_translation_known=false;std::array<std::uint32_t,3> logo_translation{};
};
struct NativeTitlePictureCall {
    std::uint32_t pc=0,target=0x1183c;std::array<std::uint32_t,9> arguments{};
    std::string filename;
};
class NativeTitlePicturesProfile {
    bool ready_=false;std::array<std::string,7> names_;
    friend bool prepare_native_title_pictures(const std::filesystem::path&,NativeTitlePicturesProfile&,std::string&);
    friend bool plan_native_title_picture_calls(const NativeTitlePicturesProfile&,std::optional<std::uint32_t>,std::optional<std::uint32_t>,std::optional<std::uint32_t>,std::optional<std::uint32_t>,std::vector<NativeTitlePictureCall>&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_title_pictures(const std::filesystem::path& gam,NativeTitlePicturesProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Title pictures source unavailable";return false;}
    for(const auto& span:std::array<std::array<std::uint64_t,3>,3>{{{{0x25d18,0x25f04,1300872168497947745ull}},{{0x16504,0x16534,16166778862813765000ull}},{{0x1183c,0x11c44,4590375830376698442ull}}}}){
        f.seekg(span[0]-0xf800);std::uint64_t hash=14695981039346656037ull;
        for(auto pc=span[0];pc<span[1];++pc){const int c=f.get();if(c<0){error="Title pictures source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}
        if(hash!=span[2]){error="Title pictures source differs";return false;}
    }
    NativeTitlePicturesProfile next;const std::array<std::uint32_t,7> names{{0x77be0,0x77be8,0x77bf8,0x77c08,0x77b80,0x77ba0,0x77bc0}};
    const std::array<std::string,7> expected{{"SKY.IMG","FORKLIGT.IMG","PLAYGAME.IMG","PLAYQUID.IMG","UK_TEXT.IMG","FR_TEXT.IMG","GE_TEXT.IMG"}};
    for(unsigned j=0;j<names.size();++j){f.seekg(names[j]-0xf800);for(unsigned k=0;k<32;++k){const int c=f.get();if(c<=0)break;next.names_[j]+=char(c);}if(next.names_[j]!=expected[j]){error="Title image source name differs";return false;}}
    next.ready_=true;out=std::move(next);error.clear();return true;
}
//1183C preserves these caller control globals. Calls below are requests ONLY;
//no file/GPU/parent completion is implied before their real native returns.
inline bool plan_native_title_picture_calls(const NativeTitlePicturesProfile& source,
    std::optional<std::uint32_t> fresh,std::optional<std::uint32_t> policy,std::optional<std::uint32_t> mode,
    std::optional<std::uint32_t> language,std::vector<NativeTitlePictureCall>& out,std::string& error){
    if(!source.ready_||!fresh){error="Title25D18 needs actual fresh word";return false;}
    std::vector<NativeTitlePictureCall> calls;
    const auto append=[&](unsigned pc,unsigned name,std::array<std::uint32_t,9> args){calls.push_back({pc,0x1183c,args,source.names_[name]});};
    if(*fresh){
        if(!policy){error="Title25D18 picture policy79448 unknown";return false;}
        if(!*policy)append(0x25dd8,0,{0x77be0,256,512,256,768,0,512,250,2});
        append(0x25e14,1,{0x77be8,256,218,128,576,122,512,255,0});
        if(!mode){error="Title25D18 current mode unknown";return false;}
        if(*mode!=11){
            append(0x25e58,2,{0x77bf8,256,256,80,512,420,512,501,0});
            append(0x25e8c,3,{0x77c08,256,256,80,640,420,512,502,0});
            if(!language||*language>=3){error="Title25D18 actual language selector unavailable";return false;}
            append(0x25ee4,4+*language,{0x77b80+32u * *language,256,448,160,512,256,512,511,1});
        }
    }
    out=std::move(calls);error.clear();return true;
}
// Whole16504. Allocate source RAM with the existing heap leaves. Raw payload
// bytes remain UNKNOWN until16534/16588 write them;host zeros are not evidence.
inline bool birth_native_title_logo(const NativeTitlePicturesProfile& source,const FrontEndHeapProfile& heapSource,
    std::uint32_t scene,std::uint64_t sequence,const OwnedFrontEndHeap& before,OwnedFrontEndHeap& after,
    NativeTitleProcessState& state,std::string& error){
    if(!source.ready()||!state.known||!state.process||!scene||!sequence||sequence<=before.snapshot().last_sequence||sequence==UINT64_MAX){error="Title16504 needs qualified process/heap and fresh sequence";return false;}
    auto heap=before;auto next=state;next.logo_flag_78ef0=0;
    const std::array<unsigned,2> sizes{{0x908,0xd8c}};
    for(unsigned j=0;j<2;++j){FrontEndHeapCall call;call.observed=true;call.source_address=0x107d4;call.argument=sizes[j];call.generation=heap.snapshot().generation;call.sequence=sequence+j;FrontEndHeapResult returned;
        if(!execute_front_end_heap(heapSource,call,heap,returned,error))return false;
        if(returned.division_break||returned.value<heap.snapshot().lower||std::uint64_t(returned.value)+sizes[j]>heap.snapshot().upper){error="Title logo source allocation not owned";return false;}
        auto& buffer=j?next.projected:next.vectors;buffer.coordinate=returned.value;buffer.bytes.assign(sizes[j],0);buffer.known.assign(sizes[j],0);
    }
    next.logo_scene=scene;next.logo_heap_generation=heap.snapshot().generation;next.logo_sequence=sequence+1;next.logo_prepared=true;
    after=std::move(heap);state=std::move(next);error.clear();return true;
}
}
