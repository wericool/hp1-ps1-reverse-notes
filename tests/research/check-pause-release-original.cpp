#include "scene-entry-caller-original-oracle.h"
#include "full-src/native-pause-release.h"
#include "full-src/native-sdk-pad-window.h"
static unsigned checks=0;
static void ck(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
int main(int argc,char** argv){try{
    ck(argc==2,"English GAM required");std::string error;ck(qualify_native_pause_release(argv[1],error),error.c_str());
    SceneEntryCallerOriginal cpu(argv[1]);
    for(unsigned n=0;n<48;++n){
        // No held Cross, one released inner poll, long holds, unrelated buttons.
        const unsigned held_polls=n%12;const std::uint32_t extra=(n/12)*0x10;
        std::vector<std::uint32_t> inputs;for(unsigned j=0;j<held_polls;++j)inputs.push_back(0x4000|extra);inputs.push_back(extra);
        std::vector<std::pair<std::uint32_t,std::uint32_t>> original,native;
        cpu.reset({});cpu.extra_spans={{0x27508,0x27550}};cpu.leaf_stubs={0x131cc,0x5b3e8,0x5b5f8};cpu.child_targets=cpu.leaf_stubs;
        unsigned index=0;cpu.child_observer=[&](auto& c){original.emplace_back(c.pc,c.r[4]);if(c.pc==0x131cc){ck(index<inputs.size(),"bounded original poll sequence");c.write(0x78e10,inputs[index++]);}};
        cpu.call(0x27508,0x27550);ck(index==inputs.size(),"original polls through release");
        NativeSdkPadWindow transport;ck(transport.start(argv[1],17,error),error.c_str());NativeRawPad raw;raw.type=4;ck(transport.observe(raw,error),error.c_str());
        NativePauseReleaseReceipt r;r.active=true;r.scene=1;r.ordinal=n+1;
        NativePresentationClockSnapshot tick;tick.initialized=true;tick.device=17;tick.sampled_ns=1000000000;
        bool open_refused=false,close_refused=false;index=0;
        auto poll=[&](std::uint32_t pc,std::uint32_t& held,std::string&){ck(pc==(index?0x27518u:0x27508u),"native callsite order");native.emplace_back(0x131cc,0);held=inputs.at(index++);return true;};
        auto open=[&](std::uint64_t iteration,std::string& why){const auto before=transport.snapshot();
            const bool fresh=before.modal_iteration!=iteration||!before.modal.opened;
            ck(transport.open_modal(r.scene,r.ordinal,iteration,raw,why),why.c_str());
            if(fresh)native.emplace_back(0x5b3e8,3);
            ck(!transport.open(r.scene,r.ordinal,transport.snapshot().receive_generation,raw,why),"outer window cannot overlap pause");why.clear();
            if(!open_refused&&n&1){open_refused=true;why="finite post-open refusal";return false;}return true;};
        auto sample=[&](NativePresentationClockSnapshot& out,std::string&){if(!r.wait_started)native.emplace_back(0x5b5f8,0);out=tick;return true;};
        auto close=[&](std::uint64_t iteration,std::string& why){const bool fresh=!transport.snapshot().modal.closed;
            ck(transport.close_modal(r.scene,r.ordinal,iteration,why),why.c_str());if(fresh)native.emplace_back(0x5b3e8,0);
            if(!close_refused&&n&2){close_refused=true;why="finite post-close refusal";return false;}return true;};
        for(unsigned retry=0;!r.returned&&retry<100;++retry){
            const bool ok=advance_native_pause_release(r,poll,open,sample,close,error);
            ck(ok||error=="finite post-open refusal"||error=="finite post-close refusal","only explicit retained callback refusals");error.clear();
            if(ok&&!r.returned){ck(r.stage==NativePauseReleaseStage::Wait&&r.wait_started,"yield is inside original VSync");
                // Unchanged platform observation cannot complete the wait.
                const auto polls=r.polls,windows=transport.snapshot().completed_modal_windows;
                ck(advance_native_pause_release(r,poll,open,sample,close,error),error.c_str());
                ck(!r.returned&&r.polls==polls&&transport.snapshot().completed_modal_windows==windows,"same counter never advances modal state");}
            ++tick.callbacks;++tick.counter_78afc;tick.sampled_ns+=20000000;
        }
        ck(r.returned&&r.polls==inputs.size()&&r.held==inputs.back(),"native latest decoded held equals original");
        ck(native==original,"exact original131CC/3/VSync0/0 event order and arguments");
        ck(r.iterations==held_polls&&r.waits==held_polls&&transport.snapshot().completed_modal_windows==held_polls,"released inner iteration still waits/closes");
        ck(transport.snapshot().completed_windows==0,"modal loops do not retire Main presentations");
        ck(transport.open(1,n+1,transport.snapshot().receive_generation,raw,error)&&transport.close(1,n+1,error),"outer Main tail follows same mode after modal return");
    }
    std::cout<<"PAUSE_RELEASE_ORIGINAL cases=48 checks="<<checks<<" failures=0 original_steps="<<original_instructions<<" child_seams=131CC,SDK,VSync source_fields_forced=0 whole27028=0\n";return 0;
}catch(const std::exception& e){std::cerr<<"PAUSE_RELEASE_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
