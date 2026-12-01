#include "native-save-screen.h"
#include "scene-entry-caller-original-oracle.h"
using namespace hp1native;
static unsigned checks=0;static void ck(bool v,const char* e){++checks;if(!v)throw std::runtime_error(e);}
int main(int argc,char** argv){try{
 ck(argc==2,"original GAM required");SceneEntryCallerOriginal cpu(argv[1]);std::mt19937 rng(0x30c54);
 for(unsigned trial=0;trial<512;++trial){
  cpu.reset({});cpu.r[28]=0x775f8;cpu.r[29]=0x1fd000;cpu.extra_spans={{0x30c54,0x30cbc}};cpu.leaf_stubs={0x5f600};
  NativeSaveMenuState m;
  const auto bind=[&](unsigned address,auto& field,unsigned width=4){field=decltype(field+0)(rng());cpu.write(address,std::uint32_t(field),width);};
  bind(0x77938,m.choice_938);bind(0x7793c,m.choice_93c);bind(0x7795c,m.choice_95c);bind(0x77934,m.choice_934);bind(0x7c7f0,m.state);
  bind(0x7845c,m.gp_e64);bind(0x7846c,m.gp_e74);bind(0x78470,m.gp_e78);bind(0x78478,m.gp_e80);bind(0x78474,m.finished,1);bind(0x78488,m.gp_e90);
  bind(0x78460,m.gp_e68);bind(0x78475,m.flag_475,1);bind(0x7847c,m.gp_e84);bind(0x78484,m.gp_e8c);bind(0x7848c,m.gp_e94);bind(0x78490,m.gp_e98);bind(0x78494,m.gp_e9c);
  bind(0x7d324,m.slot);bind(0x7d358,m.slot_d358);
  auto memory=cpu.ram;cpu.leaf_stub_args.clear();cpu.call(0x30c54);initialize_native_save_menu_30c54(m);
  const auto put=[&](unsigned a,unsigned v,unsigned width=4){for(unsigned j=0;j<width;++j)memory.at(a+j)=std::uint8_t(v>>(8*j));};
  put(0x77938,m.choice_938);put(0x7793c,m.choice_93c);put(0x7795c,m.choice_95c);put(0x77934,m.choice_934);put(0x7c7f0,m.state);
  put(0x7845c,m.gp_e64);put(0x7846c,m.gp_e74);put(0x78470,m.gp_e78);put(0x78478,m.gp_e80);put(0x78474,m.finished,1);put(0x78488,m.gp_e90);
  put(0x78460,m.gp_e68);put(0x78475,m.flag_475,1);put(0x7847c,m.gp_e84);put(0x78484,m.gp_e8c);put(0x7848c,m.gp_e94);put(0x78490,m.gp_e98);put(0x78494,m.gp_e9c);put(0x7d324,std::uint32_t(m.slot));put(0x7d358,m.slot_d358);
  ck(std::equal(memory.begin(),memory.begin()+0x1fcfe8,cpu.ram.begin())&&std::equal(memory.begin()+0x1fd000,memory.end(),cpu.ram.begin()+0x1fd000),"whole30C54 all nonstack RAM/byte neighbours/unwritten fields exact");
  ck(cpu.r[29]==0x1fd000,"whole30C54 stack restored");ck(cpu.leaf_stub_args.size()==1,"one bounded card sync child");
  const auto& c=cpu.leaf_stub_args[0];ck(c[0]==0x5f600&&c[1]==0&&c[2]==0&&c[3]==0&&c[7]-8==0x30c64,"exact5F600 callsite and three zero args");
 }
 std::cout<<"LOAD_MENU_SCREEN_INIT_ORIGINAL cases=512 checks="<<checks<<" failures=0 original_steps="<<original_instructions<<" whole30C54=1 cardSDK_bounded=1 all_nonstack_RAM=1 unwritten_fields_preserved=1\n";return 0;
}catch(const std::exception& e){std::cerr<<"LOAD_MENU_SCREEN_INIT_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
