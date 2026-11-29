#include "audio_transfer_continuation.h"
#include <new>
namespace hp1native {
struct AudioTransferContinuationAccess {
    static bool ready(const AudioTransferContinuationProfile& p){return p.ready_;}
    static auto& state(OwnedAudioStreamQueue& q){return q.state_;}
};
namespace {bool fail(std::string& e,const char* why){e=why;return false;}}
bool prepare_audio_transfer_continuation(const std::filesystem::path& gam,AudioTransferContinuationProfile& out,std::string& e){
    FrontEndHeapProfile qualified;if(!prepare_front_end_heap(gam,qualified,e))return false;
    AudioTransferContinuationProfile p;p.ready_=true;out=p;return true;
}
bool resume_audio_transfer_caller(const AudioTransferContinuationProfile& p,
    const AudioTransferContinuationCall& c,const OwnedAudioSampleTransfer& transfer,
    const OwnedAudioSampleBackend& backend,OwnedAudioStreamQueue& queue,std::string& e){
    e.clear();const auto& t=transfer.snapshot();const auto& b=backend.snapshot();const auto& q=queue.snapshot();
    if(!AudioTransferContinuationAccess::ready(p)||!c.current_transfer_and_queue_observed||!c.exclusive_queue_observed||
       !q.known||!q.pending_transfer||q.next_source_address!=0x5FDA8||!t.known||!t.returned||t.execution_stopped||
       !t.address_return_known||!t.size_return_known||!t.bytes_copied||t.next_source_address!=q.pending_resume_address||
       !b.known||b.execution_stopped||(!b.event_pending&&!b.event_consumed)||c.queue_generation!=q.generation||
       c.transfer_generation!=t.generation||c.backend_generation!=b.generation||
       t.queue_generation!=q.generation||t.queue_sequence!=q.pending_call_sequence||
       t.queue_engine!=q.engine.coordinate||t.queue_node!=q.pending_node||
       b.queue_generation!=q.generation||b.queue_sequence!=q.pending_call_sequence||
       b.queue_engine!=q.engine.coordinate||b.queue_ring!=q.ring.coordinate||b.queue_node!=q.pending_node||
       !t.event_identity||t.event_identity!=b.event_identity||t.sample_target!=b.sample_target||t.copied_bytes!=b.copied_bytes||
       !c.sequence||c.sequence<=q.last_sequence||c.sequence<=t.sequence||c.sequence<=b.last_sequence)
        return fail(e,"Audio caller actual returned helpers/current event/queue identity unavailable");
    if(q.engine.bytes.size()!=0x160||q.engine.known.size()!=0x160)
        return fail(e,"Audio caller current engine extent unavailable");
    std::uint32_t count=0;
    if(q.pending_resume_address==0x46ED4)
        for(unsigned j=0;j<4;++j){if(!q.engine.known[0x30+j])return fail(e,"Audio caller current critical counter unknown");count|=std::uint32_t(q.engine.bytes[0x30+j])<<(8*j);}
    try{auto n=q;const auto returned=q.pending_resume_address==0x46ED4?count-1u:q.pending_resume_address==0x46FCC?0u:t.size_return;
        if(q.pending_resume_address==0x46ED4){
            for(unsigned j=0;j<4;++j){n.engine.bytes[0x30+j]=std::uint8_t(returned>>(8*j));n.engine.known[0x30+j]=1;}
        }else{
            for(unsigned j=0;j<4;++j){n.engine.bytes[0x38+j]=std::uint8_t(q.pending_node>>(8*j));n.engine.known[0x38+j]=1;}
        }
        n.pending_transfer=false;n.returned=true;n.return_value_known=true;n.return_value=returned;
        n.next_source_address=0;n.last_sequence=c.sequence;
        // Native pending-call metadata expires; source ring fields/head and
        // actual backend event are retained for their separate callback.
        n.pending_call_sequence=0;n.pending_resume_address=0;n.pending_node=n.pending_spu_coordinate=n.pending_source_coordinate=n.pending_length=0;
        AudioTransferContinuationAccess::state(queue)=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio caller continuation capture allocation refused");}
}
}
