#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
namespace hp1native {
inline bool qualify_native_title_geometry(const std::filesystem::path& gam,std::string& error){
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,4>{{{{0x36a60,0x30,10744064075912068788ull}},{{0x21fe0,0x4c,16441950800582462296ull}},{{0x5faa8,0xc,3419849567177408037ull}},{{0x2734c,0x3c,7556552579243126240ull}}}}){
        f.seekg(span[0]-0xf800);std::uint64_t h=14695981039346656037ull;
        for(unsigned n=0;n<span[1];++n){const int c=f.get();if(c<0){error="Title geometry caller truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Title geometry caller differs";return false;}
    }
    error.clear();return true;
}
struct NativeTitleGeometryReceipt {
    bool begun=false,visibility_returned=false,models_prepared=false,counters_returned=false,cpu_published=false;
    std::uint64_t process=0,ordinal=0,pool_generation=0,actor_revision=0,visibility_sequence=0,sequence=0;
    std::uint64_t random_before=0,random_after=0,counter_update=0,counter_sequence=0;
    std::uint32_t scene=0,render_word=0,tail_word=0,next_pc=0x2734c,next_target=0x36a60;
    unsigned model_members=0,models=0,model_skipped=0,model_packets=0,shadow_members=0,shadow_packets=0;
    unsigned counter_quads=0,particle_members=0,particle_nodes=0,resource_quads=0,resource_triangles=0;
    bool map_caller_skipped=false,resource_caller_skipped=false;
};
}
