#include "source_audio_queue.h"
#include <cstring>
#include <limits>

namespace hp1native {
namespace {
std::int32_t signed_bits(std::uint32_t bits) {
    std::int32_t value;std::memcpy(&value,&bits,sizeof(value));return value;
}
bool same(SourceAudioCommandOwner a,SourceAudioCommandOwner b) {
    return a.owner==b.owner&&a.value==b.value&&a.generation==b.generation;
}
bool fail(std::string& error,const char* message) {error=message;return false;}
}
bool prepare_source_audio_queue(const std::filesystem::path& path,
    SourceAudioQueueProfile& out,std::string& error) {
    SourceAudioQueryProfile original;
    if(!prepare_source_audio_query(path,original,error))return false;
    SourceAudioQueueProfile value;value.ready_=true;out=value;error.clear();return true;
}
bool SourceAudioQueue::initialize(const SourceAudioQueueProfile& profile,
    std::uint64_t owner,std::uint64_t generation,std::string& error) {
    if(!profile.ready_||!owner||!generation||state_.initialized)
        return fail(error,"Source audio queue needs fresh storage/qualified executable/native owner");
    SourceAudioQueueSnapshot value;value.initialized=true;value.owner=owner;value.generation=generation;
    value.free_head=63;
    for(int i=0;i<64;++i) {
        auto& node=value.nodes[static_cast<unsigned>(i)];node.next=i-1;node.previous=i==63?-1:i+1;
        //477DC writes links only; arbitrary allocator bytes are not known zero.
    }
    state_=value;error.clear();return true;
}
bool SourceAudioQueue::valid(const SourceAudioQueueProfile& profile,std::string& error) const {
    if(!profile.ready_||!state_.initialized||!state_.owner||!state_.generation
       ||state_.count>64||state_.highwater<state_.count||state_.highwater>64)
        return fail(error,"Source audio queue owner/constructor state is unqualified");
    std::array<bool,64> seen{};unsigned busy_count=0,free_count=0;
    for(unsigned list=0;list<2;++list) {
        int previous=-1,current=list?state_.busy_head:state_.free_head;
        while(current!=-1) {
            if(current<0||current>=64||seen[static_cast<unsigned>(current)])
                return fail(error,"Source audio queue list topology differs");
            const auto& node=state_.nodes[static_cast<unsigned>(current)];
            if(node.previous!=previous||node.busy!=(list!=0)||(list&&(!node.delay_known||!node.command_known)))
                return fail(error,"Source audio queue reciprocal links/payload differ");
            seen[static_cast<unsigned>(current)]=true;
            if(list)++busy_count;else ++free_count;
            previous=current;current=node.next;
        }
    }
    if(busy_count!=state_.count||busy_count+free_count!=64)
        return fail(error,"Source audio queue nodes are not completely owned");
    return true;
}
void SourceAudioQueue::unlink(int index,bool busy) {
    auto& node=state_.nodes[static_cast<unsigned>(index)];
    if(node.next!=-1)state_.nodes[static_cast<unsigned>(node.next)].previous=node.previous;
    if(node.previous!=-1)state_.nodes[static_cast<unsigned>(node.previous)].next=node.next;
    else (busy?state_.busy_head:state_.free_head)=node.next;
}
void SourceAudioQueue::prepend_free(int index) {
    auto& node=state_.nodes[static_cast<unsigned>(index)];node.next=state_.free_head;node.previous=-1;node.busy=false;
    if(node.next!=-1)state_.nodes[static_cast<unsigned>(node.next)].previous=index;
    state_.free_head=index;
}
bool SourceAudioQueue::enqueue(const SourceAudioQueueProfile& profile,const SourceAudioCommand& command,
    std::uint32_t delay,SourceAudioQueueEnqueueResult& out,std::string& error) {
    if(!valid(profile,error))return false;
    if(command.target.owner!=state_.owner||!command.target.generation)
        return fail(error,"Source audio command requires current native target ownership");
    if(state_.free_head==-1) {out={false,-1};error.clear();return true;}
    if(state_.mutation==std::numeric_limits<std::uint64_t>::max())
        return fail(error,"Source audio queue mutation identity exhausted");
    const int index=state_.free_head;unlink(index,false);
    auto& node=state_.nodes[static_cast<unsigned>(index)];node.command=command;node.command_known=true;
    int previous=-1,current=state_.busy_head;
    while(current!=-1) {
        auto& next=state_.nodes[static_cast<unsigned>(current)];
        if(signed_bits(delay)<signed_bits(next.relative_delay)) {
            next.relative_delay-=delay;break;
        }
        delay-=next.relative_delay;previous=current;current=next.next;
    }
    node.relative_delay=delay;node.delay_known=true;node.busy=true;node.previous=previous;node.next=current;
    if(current!=-1)state_.nodes[static_cast<unsigned>(current)].previous=index;
    if(previous!=-1)state_.nodes[static_cast<unsigned>(previous)].next=index;else state_.busy_head=index;
    ++state_.count;if(state_.count>state_.highwater)state_.highwater=state_.count;
    ++state_.mutation;out={true,index};error.clear();return true;
}
bool SourceAudioQueue::pop(const SourceAudioQueueProfile& profile,SourceAudioQueuePopResult& out,std::string& error) {
    if(!valid(profile,error))return false;
    if(state_.busy_head==-1) {out.found=false;out.relative_delay=0;error.clear();return true;}
    if(state_.mutation==std::numeric_limits<std::uint64_t>::max())
        return fail(error,"Source audio queue mutation identity exhausted");
    const int index=state_.busy_head;const auto command=state_.nodes[static_cast<unsigned>(index)].command;
    const auto delay=state_.nodes[static_cast<unsigned>(index)].relative_delay;
    unlink(index,true);prepend_free(index);--state_.count;++state_.mutation;
    out.found=true;out.relative_delay=delay;out.command=command;error.clear();return true;
}
bool SourceAudioQueue::cancel_target(const SourceAudioQueueProfile& profile,SourceAudioCommandOwner target,
    std::uint32_t& cancelled,std::string& error) {
    if(!valid(profile,error))return false;
    if(target.owner!=state_.owner||!target.value||!target.generation)
        return fail(error,"Source audio cancel requires a nonnull owned logical voice");
    if(state_.mutation==std::numeric_limits<std::uint64_t>::max())
        return fail(error,"Source audio queue mutation identity exhausted");
    unsigned count=0;int current=state_.busy_head;
    while(current!=-1) {
        auto& node=state_.nodes[static_cast<unsigned>(current)];const int next=node.next;
        if(same(node.command.target,target)) {
            if(next!=-1)state_.nodes[static_cast<unsigned>(next)].relative_delay+=node.relative_delay;
            unlink(current,true);prepend_free(current);--state_.count;++count;
        }
        current=next;
    }
    if(count)++state_.mutation;
    cancelled=count;error.clear();return true;
}
}
