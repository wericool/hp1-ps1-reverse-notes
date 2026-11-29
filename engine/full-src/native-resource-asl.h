#pragma once
#include "scene_resource_program.h"
#include "recovered_gameplay.h"
#include <fstream>
#include <cstring>
namespace hp1native {
class NativeResourceAslProfile {
 bool ready_=false;
 friend bool prepare_native_resource_asl(const std::filesystem::path&,NativeResourceAslProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}
};
inline bool prepare_native_resource_asl(const std::filesystem::path& gam,NativeResourceAslProfile& out,std::string& error){
 const std::array<std::array<std::uint32_t,2>,44> guards{{{{0x3c6d8u,0x3c020008u}},{{0x3c6dcu,0x2442d340u}},{{0x3c6e0u,0x800f238u}},{{0x3c6e4u,0x0u}},{{0x3c6e8u,0x3c020008u}},{{0x3c6ecu,0x2442d348u}},{{0x3c6f0u,0x800f238u}},{{0x3c6f4u,0x0u}},{{0x3c6f8u,0x3c020008u}},{{0x3c6fcu,0x2442c7a8u}},{{0x3c700u,0x800f238u}},{{0x3c704u,0x0u}},{{0x3c708u,0x3c020008u}},{{0x3c70cu,0x2442d404u}},{{0x3c710u,0x800f238u}},{{0x3c714u,0x0u}},{{0x3d4d4u,0x8e220004u}},{{0x3d4d8u,0x3c030008u}},{{0x3d4dcu,0x8c63d340u}},{{0x3d4e0u,0x800f711u}},{{0x3d4e4u,0xac430000u}},{{0x3d4e8u,0x8e220004u}},{{0x3d4ecu,0x3c030008u}},{{0x3d4f0u,0x8c63d348u}},{{0x3d4f4u,0x800f711u}},{{0x3d4f8u,0xac430000u}},{{0x3d4fcu,0x8e220004u}},{{0x3d500u,0x3c030008u}},{{0x3d504u,0x8c63c7a8u}},{{0x3d508u,0x800f711u}},{{0x3d50cu,0xac430000u}},{{0x3d510u,0x8e220004u}},{{0x3d514u,0x3c030008u}},{{0x3d518u,0x8c63d404u}},{{0x3d51cu,0x800f711u}},{{0x3d520u,0xac430000u}},{{0x76658u,0x3c6d8u}},{{0x7665cu,0x3c6e8u}},{{0x76660u,0x3c6f8u}},{{0x76664u,0x3c708u}},{{0x7691cu,0x3d4d4u}},{{0x76920u,0x3d4e8u}},{{0x76924u,0x3d4fcu}},{{0x76928u,0x3d510u}}}};
 std::ifstream f(gam,std::ios::binary);for(const auto& g:guards){std::array<unsigned char,4>b{};f.seekg(g[0]-0xf800);if(!f.read(reinterpret_cast<char*>(b.data()),4)){error="Resource ASL source read failed";return false;}std::uint32_t v=0;for(unsigned j=0;j<4;++j)v|=std::uint32_t(b[j])<<(8*j);if(v!=g[1]){error="Resource ASL table/case differs from original";return false;}}
 NativeResourceAslProfile next;next.ready_=true;out=next;error.clear();return true;
}
struct SceneResourceAslAccess {static auto& state(OwnedSceneResourceProgram& p){return p.state_;}};
struct NativeResourceAslWord {
 const NativeResourceAslProfile* profile=nullptr;OwnedSceneResourceProgram* program=nullptr;unsigned selector=0;std::uint64_t generation=0,sequence=0;
 bool ready()const noexcept{return profile&&profile->ready()&&program&&program->snapshot().known&&program->snapshot().completed&&program->snapshot().generation==generation&&selector>=115&&selector<=118;}
 static bool read(void* user,std::int32_t& value){if(!user)return false;auto& w=*static_cast<NativeResourceAslWord*>(user);if(!w.ready())return false;const auto address=hp1_native::gameplay::resource_shared_address(w.selector);for(const auto& pair:w.program->snapshot().shared_words)if(pair[0]==address){std::memcpy(&value,&pair[1],4);return true;}return false;}
 static bool store(void* user,std::uint32_t value){if(!user)return false;auto& w=*static_cast<NativeResourceAslWord*>(user);if(!w.ready()||!w.sequence||w.sequence<w.program->snapshot().last_sequence)return false;const auto address=hp1_native::gameplay::resource_shared_address(w.selector);auto& state=SceneResourceAslAccess::state(*w.program);for(auto& pair:state.shared_words)if(pair[0]==address){pair[1]=value;state.last_sequence=w.sequence;return true;}return false;}
};
}
