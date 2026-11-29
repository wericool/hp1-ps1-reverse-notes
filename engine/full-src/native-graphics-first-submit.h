#pragma once
#include "native-graphics-first-frame.h"
namespace hp1native {
struct NativeGraphicsSubmitProfile {bool ready=false;};
inline bool prepare_native_graphics_submit(const std::filesystem::path& gam,NativeGraphicsSubmitProfile& out,std::string& error){
    NativeGraphicsColdLayoutProfile crt;NativeGraphicsSdkPrefixProfile sdk;
    if(!prepare_native_graphics_cold_layout(gam,crt,error)||!prepare_native_graphics_sdk_prefix(gam,sdk,error))return false;
    std::ifstream f(gam,std::ios::binary);
    for(const auto& span:std::array<std::array<std::uint64_t,3>,8>{{
        {{0x141c4,68,11347137462274885250ull}},{{0x12c50,296,6979484975936513299ull}},{{0x55b84,464,11703489805653945493ull}},
        {{0x592a8,112,7300310076773904881ull}},{{0x58ddc,104,18148721802801199484ull}},{{0x11494,16,5191030889777949870ull}},
        {{0x775f8,4,12478008331234465636ull}},{{0x5af0c,316,50942560764296110ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t h=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Cold submission source truncated";return false;}h=(h^std::uint8_t(c))*1099511628211ull;}
        if(h!=span[2]){error="Cold submission source differs at "+std::to_string(span[0]);return false;}
    }
    out.ready=true;error.clear();return true;
}
struct NativeGraphicsSubmitPlan {
    std::array<std::uint32_t,1028> nodes{};
    std::array<std::uint32_t,12> words{};
    std::array<std::uint32_t,6> draw_before{},draw_after{};
    std::array<std::uint8_t,128> sdk_before{};
    std::array<unsigned,6> copy_rectangle{}; // sourceX,Y,destX,Y,width,height
    std::uint64_t device=0,prior_fence=0,layout_revision=0,ordering_revision=0;
    std::uint32_t list_head=0;
    bool ready=false;
};
struct NativeGraphicsSubmitReceipt {
    std::uint64_t device=0,fence=0;
    unsigned packets=0,words=0,state_words=0,copied_pixels=0,nops=0;
    bool gpu_completed=false,parameters_match=false,copy_matches=false,draw_sync_completed=false;
};
// This compiles the authentic first cold list to native typed state/copy work.
// It is NOT a general GP0 interpreter. Future scene packet admission requires
// its actual writers/owners and supported native primitive paths.
inline bool plan_native_graphics_submit(const NativeGraphicsSubmitProfile& profile,const NativeGraphicsLiveLayoutSnapshot& layout,const NativeGraphicsOrderingSnapshot& ordering,const NativeGraphicsSdkSnapshot& sdk,const std::array<std::uint32_t,6>& draw,NativeGraphicsSubmitPlan& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!profile.ready||!layout.initialized||layout.next_source_address!=0x11494||layout.colour_calls!=1||layout.scene_colour_commits||layout.display_index!=1||!layout.display_index_known||layout.revision==UINT64_MAX||
       !ordering.initialized||ordering.revision==UINT64_MAX||ordering.arena_bindings||!ordering.frame.index_known||ordering.frame.index!=1||!ordering.frame.current_table_known||ordering.frame.current_table!=0x801a0||!ordering.frame.sdk_link_known||
       !sdk.first_frame_prepared||sdk.first_ordering_submitted||!sdk.service_payloads_known||!sdk.known.all()||sdk.bytes[2]||sdk.bytes[8]!=1||sdk.bytes[9]||sdk.bytes[10]||sdk.bytes[11]||sdk.source_display_enabled||sdk.source_known_pixels!=262144||sdk.fence_sequence==UINT64_MAX||
       sdk.driver!=0x6fb68||sdk.queue_callback!=0x5a8c0||sdk.dma_callback!=0x5a824||!sdk.device_identity||sdk.device_identity!=layout.device_identity||sdk.device_identity!=ordering.device||draw[5]!=0xe6000000){return fail("Cold list requires current pre-scene frame/service/SDK owners");}
    std::array<std::uint8_t,128> queueState;if(!native_graphics_quiescent_queue_state(sdk,queueState,error))return false;
    // Source12C50:retail mode775F8=1 is neither2 nor11;55B84:CRT789E0=0.
    // Both real cold gates return without their dynamic scene/font writes.
    NativeGraphicsSubmitPlan next;next.device=sdk.device_identity;next.prior_fence=sdk.fence_sequence;next.layout_revision=layout.revision;next.ordering_revision=ordering.revision;
    next.draw_before=next.draw_after=draw;next.sdk_before=sdk.bytes;next.list_head=ordering.frame.current_table+4092;
    unsigned nodeCount=0,wordCount=0;std::bitset<1028> visited;auto address=next.list_head;
    const auto layoutWord=[&](std::uint32_t a,std::uint32_t& value){const auto offset=a-NativeGraphicsLayoutState::base;if(offset+4>layout.layout.bytes.size())return false;value=0;
        for(unsigned j=0;j<4;++j){if(!layout.layout.known.test(offset+j))return false;value|=std::uint32_t(layout.layout.bytes[offset+j])<<(8*j);}return true;};
    while(address!=0xffffff){
        if(address&3u||nodeCount==next.nodes.size())return fail("Cold list is unaligned,cyclic or longer than owned nodes");
        unsigned slot=0,count=0;std::uint32_t tag=0;std::array<std::uint32_t,4> payload{};
        if(address>=0x801a0&&address<0x811a0){slot=(address-0x801a0)/4;if(!ordering.frame.tables[1].known.test(slot))return fail("Cold OT link unknown");tag=ordering.frame.tables[1].words[slot];if(tag>>24)return fail("Cold OT unexpectedly contains command payload");}
        else if(address==0x78c04||address==0x78bc4){slot=address==0x78c04?1024:1025;count=2;
            if(!layoutWord(address,tag)||tag>>24!=count)return fail("Cold static state packet count/tag differs");
            for(unsigned j=0;j<count;++j)if(!layoutWord(address+4+4*j,payload[j]))return fail("Cold static state packet payload unknown");}
        else if(address==0x6fc70){slot=1026;tag=ordering.frame.sdk_link;count=4;payload=sdk.service_copy;if(tag>>24!=4)return fail("Cold service copy tag differs");}
        else if(address==0x6fc5c){slot=1027;tag=sdk.service_tail[0];count=4;for(unsigned j=0;j<4;++j)payload[j]=sdk.service_tail[j+1];if(tag!=0x04ffffff)return fail("Cold service tail tag differs");}
        else return fail("Cold list references foreign or unqualified packet owner");
        if(visited.test(slot))return fail("Cold list repeats an owned node");
        visited.set(slot);next.nodes[nodeCount++]=address;
        if(wordCount+count>next.words.size())return fail("Cold list contains excess command words");
        for(unsigned j=0;j<count;++j){next.words[wordCount++]=payload[j];}
        address=tag&0xffffffu;
    }
    if(nodeCount!=1028||wordCount!=12||!visited.all()||next.words[0]>>24!=0xe3||next.words[1]>>24!=0xe4||next.words[2]>>24!=0xe5||
       next.words[3]||next.words[4]!=0x80000000||next.words[5]||next.words[6]||next.words[7]!=0x00010002||next.words[8]||next.words[9]||next.words[10]||next.words[11])return fail("Cold typed state/copy/NOP command schema differs");
    for(unsigned i=0;i<3;++i)next.draw_after[i]=next.words[i];
    next.copy_rectangle={0,0,0,0,2,1};next.ready=true;out=next;error.clear();return true;
}
inline bool publish_native_graphics_submit(const NativeGraphicsSubmitPlan& plan,const NativeGraphicsSubmitReceipt& receipt,OwnedNativeGraphicsLayout& layout,OwnedNativeGraphicsOrdering& ordering,OwnedNativeGraphicsSdk& sdk,std::string& error){
    if(!plan.ready||receipt.device!=plan.device||receipt.fence!=plan.prior_fence+1||!receipt.gpu_completed||!receipt.parameters_match||!receipt.copy_matches||!receipt.draw_sync_completed||receipt.packets!=1028||receipt.words!=12||receipt.state_words!=6||receipt.copied_pixels!=2||receipt.nops!=5||
       layout.state_.next_source_address!=0x11494||layout.state_.revision!=plan.layout_revision||layout.state_.device_identity!=plan.device||ordering.state_.device!=plan.device||ordering.state_.revision!=plan.ordering_revision||ordering.state_.arena_bindings||
       sdk.state_.device_identity!=plan.device||sdk.state_.bytes!=plan.sdk_before||sdk.state_.fence_sequence!=plan.prior_fence||sdk.state_.first_ordering_submitted){error="Cold OT submission lacks matching GPU/state/copy/sync completion or current owners";return false;}
    // Notification word6FBB8 remains1 with null callback,independent of DMA.
    // Source queue/DMA drained by the actual native EVENT fence;58DDC(0)
    // therefore completes with0. No source DMA-register state is fabricated.
    layout.state_.next_source_address=0x114a4;++layout.state_.revision;++ordering.state_.revision;
    sdk.state_.first_ordering_submitted=true;sdk.state_.fence_sequence=receipt.fence;error.clear();return true;
}
}
