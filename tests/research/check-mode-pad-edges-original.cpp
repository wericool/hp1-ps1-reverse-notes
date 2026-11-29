#include "scene-entry-caller-original-oracle.h"
#include "full-src/native-mode-pad-edges.h"
static unsigned checks=0;
static void ck(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    ck(argc==2,"English GAM required");std::string error;NativeModePadEdgesProfile profile;
    ck(prepare_native_mode_pad_edges(argv[1],profile,error),error.c_str());SceneEntryCallerOriginal cpu(argv[1]);std::mt19937 random(0x13a20);
    for(unsigned n=0;n<2048;++n){
        NativePrimaryInputState input;input.initialized=true;input.owner=9;input.lifetime=3;input.auxiliary_reset_known=true;
        for(auto& w:input.auxiliary_reset_words)w=random();
        NativePadWords pad;pad.held=random();pad.direction=random();pad.axis_x=signed_word(random());pad.axis_y=signed_word(random());pad.angle=signed_word(random());pad.kind=random();pad.magnitude=random();
        if(n<32){pad.direction=n;pad.axis_x=n?std::int32_t(n-16):0;pad.axis_y=n?-std::int32_t(n):0;}
        cpu.reset({});cpu.extra_spans={{0x13a20,0x13a64}};cpu.r[28]=0x775f8;
        cpu.write(0x78d90,pad.direction);cpu.write(0x78df4,std::uint32_t(pad.axis_x));cpu.write(0x78df0,std::uint32_t(pad.axis_y));
        cpu.write(0x78e2c,input.auxiliary_reset_words[0]);cpu.write(0x78e38,input.auxiliary_reset_words[1]);cpu.write(0x78e34,input.auxiliary_reset_words[2]);
        cpu.write_events.clear();cpu.write_pcs.clear();cpu.call(0x13a20);
        NativeModePadEdgesReceipt out;ck(plan_native_mode_pad_edges(profile,input,pad,out,error),error.c_str());
        ck(cpu.write_events.size()==5&&out.returned,"exact five writes");
        for(unsigned j=0;j<5;++j){const auto [address,width,value]=cpu.write_events[j];const auto& w=out.writes[j];
            ck(address==w.address&&width==4&&value==w.value&&cpu.write_pcs[j]==w.pc,"whole original write address/value/order/PC");}
        ck(out.auxiliary_after[0]==cpu.read(0x78e2c)&&out.auxiliary_after[1]==cpu.read(0x78e38)&&out.auxiliary_after[2]==cpu.read(0x78e34),"actual auxiliary edge words");
        ck(std::uint32_t(out.after.axis_x)==cpu.read(0x78df4)&&std::uint32_t(out.after.axis_y)==cpu.read(0x78df0),"bitwise complement including zero/high bit");
        ck(out.after.held==pad.held&&out.after.angle==pad.angle&&out.after.direction==pad.direction&&out.after.kind==pad.kind&&out.after.magnitude==pad.magnitude,"unwritten poll words unchanged");
        auto unknown=input;unknown.auxiliary_reset_known=false;const auto saved=out;
        ck(!plan_native_mode_pad_edges(profile,unknown,pad,out,error)&&out.writes[0].value==saved.writes[0].value&&out.after.axis_x==saved.after.axis_x,"unknown input refuses before publication");
    }
    std::cout<<"MODE_PAD_EDGES_ORIGINAL cases=2048 checks="<<checks<<" failures=0 original_steps="<<original_instructions<<" whole13A20=1 source_fields_forced=0 whole27028=0\n";return 0;
}catch(const std::exception& e){std::cerr<<"MODE_PAD_EDGES_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
