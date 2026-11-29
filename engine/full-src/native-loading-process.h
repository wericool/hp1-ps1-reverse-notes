#pragma once
#include "native-presentation-clock.h"
#include <vector>
namespace hp1native {
class RendererD3D11;
enum class NativeLoadingProducer {ArchiveEntry,TPSX,SPSX,FINU,DPSX,END};
struct NativeLoadingProcessWrite {std::uint32_t pc=0,address=0,value=0;unsigned width=4;};
struct NativeLoadingDisplaySnapshot {
    bool published=false,current=false;
    std::uint64_t device=0,fence=0,GPU_callbacks=0,window_presents=0;
};
struct NativeLoadingProcessSnapshot {
    // Sole process140F0 inputs. CRT initializes these;archive entry resets
    // flags only. The old scene gate/cutoff survive until the real marker.
    bool ordering_inputs_known=false;
    std::uint32_t scene_gate_7c78c=0,flags_7915c=0,cutoff_7c7e0=0;
    std::uint64_t ordering_inputs_revision=0,marker_archive=0;
    bool initialized=false,gate_known=false,toggle_known=false,progress_known=false;
    // A gap means the real clock reached an active/unknown loading suffix
    // which Main has not executed. Never report its old scalar as current.
    bool IRQ_history_completed=true;
    std::uint64_t device=0,clock_epoch=0,clock_callbacks=0,revision=0,archives=0,producer_writes=0;
    std::uint64_t unresolved_IRQ_opportunities=0,inactive_IRQ_opportunities=0;
    std::uint64_t pending_IRQ_opportunities=0,completed_loading_callbacks=0,completed_GPU_callbacks=0,completed_text_callbacks=0;
    bool native_loading_callbacks_enabled=false;
    std::uint32_t gate_79190=0,toggle_78a60=0,progress_7918c=0;
    std::uint32_t gate_writer=0,toggle_writer=0,progress_writer=0;
};
class NativeLoadingProcessProfile {
    bool ready_=false;std::uint32_t initial_toggle_=0;
    friend class RendererD3D11;
    friend bool prepare_native_loading_process(const std::filesystem::path&,NativeLoadingProcessProfile&,std::string&);
};
inline bool prepare_native_loading_process(const std::filesystem::path& gam,NativeLoadingProcessProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);if(!f){error="Loading process source unavailable";return false;}
    // CRT clears [78AD4,88744),including79190/7918C but NOT78A60.
    //78A60 is initialized DATA=1; source53E3C is its only runtime writer.
    const std::array<std::array<std::uint64_t,3>,2> spans{{
        {{0x5b2d0,36,3360497519753114328ull}},{{0x78a60,4,12478008331234465636ull}}}};
    NativeLoadingProcessProfile next;
    for(const auto& span:spans){f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;std::uint32_t word=0;
        for(unsigned n=0;n<span[1];++n){const auto c=f.get();if(c<0){error="Loading process source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;if(span[0]==0x78a60)word|=std::uint32_t(std::uint8_t(c))<<(8*n);}
        if(h!=span[2]){error="Loading process CRT/DATA source differs";return false;}if(span[0]==0x78a60)next.initial_toggle_=word;
    }
    next.ready_=true;out=next;error.clear();return true;
}
// Pure validation/planning kernels; they cannot mint a live process owner.
inline bool plan_native_loading_process_clock(const NativeLoadingProcessSnapshot& old,const NativePresentationClockSnapshot& clock,NativeLoadingProcessSnapshot& out,std::string& error){
    if(!old.initialized||!clock.initialized||old.device!=clock.device||old.clock_epoch!=clock.epoch_ns||clock.callbacks<old.clock_callbacks||old.revision==UINT64_MAX){error="Loading process clock is foreign/backwards/exhausted";return false;}
    auto next=old;const auto due=clock.callbacks-old.clock_callbacks;
    if(old.gate_known&&!old.gate_79190){
        if(due>UINT64_MAX-next.inactive_IRQ_opportunities){error="Loading inactive IRQ count exhausted";return false;}next.inactive_IRQ_opportunities+=due;
    }else if(due){
        if(due>UINT64_MAX-next.unresolved_IRQ_opportunities){error="Loading unresolved IRQ count exhausted";return false;}
        next.unresolved_IRQ_opportunities+=due;next.IRQ_history_completed=false;next.gate_known=false;next.toggle_known=false;
    }
    next.clock_callbacks=clock.callbacks;++next.revision;out=next;error.clear();return true;
}
inline bool plan_native_loading_process_producer(const NativeLoadingProcessSnapshot& old,NativeLoadingProducer producer,const std::vector<NativeLoadingProcessWrite>& writes,NativeLoadingProcessSnapshot& out,std::string& error){
    if(!old.initialized||old.revision==UINT64_MAX||writes.empty()){error="Loading producer requires current initialized process and writes";return false;}
    auto next=old;
    if(producer==NativeLoadingProducer::ArchiveEntry){
        if(writes.size()!=2||writes[0].pc!=0x178fc||writes[0].address!=0x79190||writes[0].value||writes[0].width!=4||writes[1].pc!=0x17900||writes[1].address!=0x7918c||writes[1].value||writes[1].width!=4||next.archives==UINT64_MAX){error="Loading archive needs actual ordered178FC/17900 reset";return false;}++next.archives;
    }else if(!next.archives){error="Loading producer precedes actual archive entry";return false;}
    for(const auto& w:writes){
        bool valid=false;
        if(producer==NativeLoadingProducer::ArchiveEntry)valid=true;
        else if(producer==NativeLoadingProducer::FINU)valid=w.pc==0x17e48&&w.address==0x79190&&w.value==1;
        else if(w.address==0x7918c){
            if(producer==NativeLoadingProducer::TPSX)valid=w.pc==0x180b4&&!w.value;
            if(producer==NativeLoadingProducer::SPSX)valid=w.pc==0x17f34&&!w.value;
            if(producer==NativeLoadingProducer::END)valid=w.pc==0x17b0c&&w.value==100;
            if(producer==NativeLoadingProducer::DPSX)for(const auto& pair:std::array<std::array<unsigned,2>,7>{{{{0x183dc,12}},{{0x18414,24}},{{0x184c0,36}},{{0x18684,60}},{{0x186cc,72}},{{0x18794,84}},{{0x18e68,100}}}})valid|=w.pc==pair[0]&&w.value==pair[1];
        }
        if(!valid||w.width!=4||next.producer_writes==UINT64_MAX){error="Loading process has unqualified shared-word writer";return false;}
        if(w.address==0x79190){next.gate_79190=w.value;next.gate_writer=w.pc;next.gate_known=true;}
        else{next.progress_7918c=w.value;next.progress_writer=w.pc;next.progress_known=true;}
        ++next.producer_writes;
    }
    ++next.revision;out=next;error.clear();return true;
}
class OwnedNativeLoadingProcess {
    NativeLoadingProcessSnapshot state_;
    friend class RendererD3D11;
public:
    OwnedNativeLoadingProcess()=default;
    OwnedNativeLoadingProcess(const OwnedNativeLoadingProcess&)=delete;
    OwnedNativeLoadingProcess& operator=(const OwnedNativeLoadingProcess&)=delete;
    OwnedNativeLoadingProcess(OwnedNativeLoadingProcess&&)noexcept=default;
    OwnedNativeLoadingProcess& operator=(OwnedNativeLoadingProcess&&)noexcept=default;
    const NativeLoadingProcessSnapshot& snapshot()const noexcept{return state_;}
};
}
