#include "native-load-menu-entry.h"
#include "native-front-end.h"
#include "scene-entry-caller-original-oracle.h"
using namespace hp1native;
static unsigned checks=0;
static void ck(bool v,const char* e){++checks;if(!v)throw std::runtime_error(e);}
int main(int argc,char** argv){try{
 ck(argc==2,"original GAM required");NativeSceneEntryOrderProfile source;std::string error;
 ck(prepare_native_scene_entry_order(argv[1],source,error),error.c_str());SceneEntryCallerOriginal cpu(argv[1]);std::mt19937 rng(0x26864);
 unsigned calls=0,stores=0;
 for(unsigned trial=0;trial<256;++trial){
  cpu.reset({});cpu.r[28]=0x775f8;cpu.r[29]=0x1fd000;cpu.extra_spans={{0x26864,0x268e4}};
  cpu.leaf_stubs=cpu.child_targets={0x25f04,0x4c6ac,0x26734,0x267bc,0x25d18,0x5b5f8,0x2a2c8};
  for(unsigned a:{0x77b7c,0x78490,0x7848c,0x78494,0x78adc})cpu.write(a,rng());
  auto memory=cpu.ram;
  struct Call{unsigned pc,target;std::array<unsigned,4> args;};std::vector<Call> originals;
  cpu.child_observer=[&](auto& c){originals.push_back({c.r[31]-8,c.pc,{c.r[4],c.r[5],c.r[6],c.r[7]}});};
  cpu.write_events.clear();cpu.write_pcs.clear();cpu.call(0x26864);
  NativeLoadMenuEntryCursor cursor;cursor.invocation=trial+1;std::optional<NativeLoadMenuEntryCall> returned;std::vector<NativeTitleEntryStore> writes;unsigned at=0;
  for(unsigned n=0;n<10&&!cursor.completed;++n){
   NativeLoadMenuEntryStep step;ck(advance_native_load_menu_entry(source,cursor,returned,step,error),error.c_str());
   for(const auto& w:step.writes){writes.push_back(w);for(unsigned b=0;b<w.width;++b)memory.at(w.address+b)=std::uint8_t(w.value>>(8*b));}
   cursor=step.cursor;returned=step.call;
   if(step.call){const auto& c=*step.call;ck(at<originals.size(),"no invented26864 call");const auto& expected=originals[at++];
    ck(c.pc==expected.pc&&c.target==expected.target,"all26864 child order and sourcePC exact");
    for(unsigned a=0;a<c.argument_count;++a)ck(c.arguments[a]==expected.args[a],"actual VSync/Fade arguments exact");++calls;
   }
  }
  ck(cursor.completed&&!cursor.awaiting_return&&at==8&&originals.size()==8,"whole26864 returns after all8 children");
  ck(cpu.r[29]==0x1fd000,"original stack restored");
  ck(std::equal(memory.begin(),memory.begin()+0x1fcfe8,cpu.ram.begin())&&std::equal(memory.begin()+0x1fd000,memory.end(),cpu.ram.begin()+0x1fd000),"all nonstack RAM exact");
  std::vector<std::tuple<unsigned,unsigned,unsigned,unsigned>> actual;
  for(unsigned i=0;i<cpu.write_events.size();++i){const auto [address,width,value]=cpu.write_events[i];if(address<0x1fcfe8||address>=0x1fd000)actual.emplace_back(cpu.write_pcs[i],address,value,width);}
  ck(writes.size()==actual.size()&&writes.size()==5,"all5 inline stores exact");
  for(unsigned i=0;i<writes.size();++i){const auto& w=writes[i];ck(std::make_tuple(w.pc,w.address,w.value,w.width)==actual[i],"source store order/address/width/value");++stores;}
  NativeLoadMenuEntryCursor start;start.invocation=trial+1;NativeLoadMenuEntryStep first;
  ck(advance_native_load_menu_entry(source,start,{},first,error),"start call");
  auto foreign=*first.call;foreign.invocation++;NativeLoadMenuEntryStep stable;stable.cursor.serial=9999;
  ck(!advance_native_load_menu_entry(source,first.cursor,foreign,stable,error)&&stable.cursor.serial==9999,"wrong invocation atomic refusal");
  foreign=*first.call;foreign.serial++;ck(!advance_native_load_menu_entry(source,first.cursor,foreign,stable,error)&&stable.cursor.serial==9999,"wrong serial atomic refusal");
  foreign=*first.call;foreign.target++;ck(!advance_native_load_menu_entry(source,first.cursor,foreign,stable,error)&&stable.cursor.serial==9999,"wrong callee atomic refusal");
  ck(!advance_native_load_menu_entry(source,cursor,{},stable,error)&&stable.cursor.serial==9999,"no replay after return");
  // Whole25F04 in actual mode6,not a bounded default-key child here.
  cpu.reset({});cpu.extra_spans={{0x25f04,0x25f70}};cpu.child_observer={};cpu.child_targets.clear();cpu.leaf_stubs.clear();cpu.write(0x775f8,6);
  SelectedProgressImage image;image.generation=1;
  for(unsigned j=0;j<image.primary.size();++j){image.primary[j]=std::uint8_t(rng());image.primary_known[j]=(rng()&1)!=0;cpu.write(0x82420+j,image.primary[j],1);}
  const auto before=image;cpu.call(0x25f04);front_end_detail::mode6_keys(image);
  for(unsigned j=0;j<image.primary.size();++j){ck(image.primary[j]==cpu.read(0x82420+j,1),"whole25F04 mode6 primary exact");ck(image.primary_known[j]==(j>=1&&j<=5?true:before.primary_known[j]),"25F04 knownness and untouched bytes");}
 }
 std::cout<<"LOAD_MENU_ENTRY_ORIGINAL cases=256 checks="<<checks<<" failures=0 calls="<<calls<<" stores="<<stores<<" original_steps="<<original_instructions<<" whole26864_control=1 other_children_bounded=1 whole25F04_mode6=1 all_nonstack_RAM=1\n";return 0;
}catch(const std::exception& e){std::cerr<<"LOAD_MENU_ENTRY_ORIGINAL_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
