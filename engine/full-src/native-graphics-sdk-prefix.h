#pragma once
#include <array>
#include <bitset>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
namespace hp1native {
struct NativeGraphicsTailPlan;
struct NativeGraphicsTailReceipt;
struct NativeGraphicsSubmitPlan;
struct NativeGraphicsSubmitReceipt;
struct NativeGraphicsFirstDrawPlan;
struct NativeGraphicsDrawReceipt;
struct NativeGraphicsDisplayPublishPlan;
struct NativeGraphicsDisplayReceipt;
struct NativeGraphicsOrderingBootProfile;
class OwnedNativeGraphicsOrdering;
struct NativeGraphicsFirstFramePlan;
struct NativeGraphicsFrameReceipt;
class OwnedNativeGraphicsLayout;
class NativeGraphicsSdkPrefixProfile {
    bool ready_=false;std::uint16_t width_=0,height_=0;
    std::uint32_t driver_=0,queue_=0,control_=0,dma_=0;
    std::array<std::uint32_t,5> service_tail_{};std::array<std::uint32_t,4> service_copy_{};
    friend bool prepare_native_graphics_sdk_prefix(const std::filesystem::path&,NativeGraphicsSdkPrefixProfile&,std::string&);
public:
    bool ready()const noexcept{return ready_;}
    const auto& service_tail()const noexcept{return service_tail_;}const auto& service_copy()const noexcept{return service_copy_;}
    unsigned width()const noexcept{return width_;}unsigned height()const noexcept{return height_;}
    std::uint32_t driver()const noexcept{return driver_;}std::uint32_t queue()const noexcept{return queue_;}
    std::uint32_t control()const noexcept{return control_;}std::uint32_t dma()const noexcept{return dma_;}
};
inline bool prepare_native_graphics_sdk_prefix(const std::filesystem::path& gam,NativeGraphicsSdkPrefixProfile& out,std::string& error){
    std::ifstream f(gam,std::ios::binary);NativeGraphicsSdkPrefixProfile next;std::array<std::uint8_t,72> driver{};std::array<std::uint8_t,24> limits{};
    for(const auto& span:std::array<std::array<std::uint64_t,3>,7>{{
        {{0x10604,176,10209619015831131396ull}},{{0x58b74,616,8561520362820765831ull}},
        {{0x5d1e8,36,8059313828707309916ull}},{{0x5add0,316,15292902649974600058ull}},
        {{0x5a8c0,1296,2116835780296724800ull}},{{0x6fc30,24,12461168352875761061ull}},{{0x6fb68,72,3411662933597366492ull}}}}){
        f.seekg(std::streamoff(span[0]-0xf800));std::uint64_t hash=14695981039346656037ull;
        for(unsigned i=0;i<span[1];++i){const auto c=f.get();if(c<0){error="Graphics SDK prefix source truncated";return false;}const auto b=std::uint8_t(c);hash=(hash^b)*1099511628211ull;if(span[0]==0x6fc30)limits[i]=b;if(span[0]==0x6fb68)driver[i]=b;}
        if(hash!=span[2]){error="Graphics SDK prefix source differs";return false;}
    }
    const auto word=[&](unsigned at){return std::uint32_t(driver[at])|std::uint32_t(driver[at+1])<<8|std::uint32_t(driver[at+2])<<16|std::uint32_t(driver[at+3])<<24;};
    next.driver_=word(0x40);next.queue_=word(8);next.control_=word(16);next.dma_=word(24);
    if(next.driver_!=0x6fb68||next.queue_!=0x5a8c0||next.control_!=0x5a7c8||next.dma_!=0x5a824){error="Graphics SDK cold callback manifest differs";return false;}
    next.width_=std::uint16_t(limits[0])|std::uint16_t(limits[1])<<8;next.height_=std::uint16_t(limits[12])|std::uint16_t(limits[13])<<8;
    f.seekg(0x6fc5c-0xf800);std::array<std::uint8_t,40> service{};std::uint64_t h=14695981039346656037ull;
    for(auto& b:service){const auto c=f.get();if(c<0){error="SDK service data truncated";return false;}b=std::uint8_t(c);h=(h^b)*1099511628211ull;}
    if(h!=6676232195722692091ull){error="SDK service data differs";return false;}
    const auto value=[&](unsigned at){return std::uint32_t(service[at])|std::uint32_t(service[at+1])<<8|std::uint32_t(service[at+2])<<16|std::uint32_t(service[at+3])<<24;};
    for(unsigned i=0;i<5;++i)next.service_tail_[i]=value(4*i);
    for(unsigned i=0;i<4;++i)next.service_copy_[i]=value(24+4*i);
    next.ready_=true;out=next;error.clear();return true;
}
struct NativeGraphicsSdkDeviceReceipt {
    std::uint64_t device_identity=0,fence_sequence=0;
    unsigned surface_width=0,surface_height=0;
    bool fresh_device=false,queue_empty=false,gpu_completed=false;
};
struct NativeGraphicsSdkSnapshot {
    // One process/device SDK bank. No scene or packet-arena owner here.
    static constexpr std::uint32_t base=0x6fbb0;
    std::array<std::uint8_t,128> bytes{};std::bitset<128> known;
    std::uint32_t driver=0,queue_callback=0,control_callback=0,dma_callback=0,video_mode=0;
    std::uint64_t device_identity=0,fence_sequence=0;
    std::uint32_t next_source_address=0;
    bool prefix_ready=false,source_display_enabled=false,pixels_initialized=false,full_startup_completed=false;
    bool first_draw_published=false;
    bool first_display_published=false;
    bool first_frame_prepared=false;
    std::array<std::uint32_t,5> service_tail{};std::array<std::uint32_t,4> service_copy{};bool service_payloads_known=false;
    bool first_ordering_submitted=false;
    std::array<std::uint32_t,14> clear_scratch{};std::bitset<14> clear_scratch_known;
    std::uint32_t source_known_pixels=0;
};
// Source5A950 sets the notification word,independently of DMA busy status.
// With null DrawSync callback,5AD8C does NOT clear it even after completion.
// Native execution here is synchronous/quiescent;queued/reentrant callbacks
// need separate lifetime recovery before this admission can expand.
inline bool native_graphics_quiescent_queue_state(const NativeGraphicsSdkSnapshot& sdk,std::array<std::uint8_t,128>& out,std::string& error){
    if(!sdk.prefix_ready||!sdk.known.all()||sdk.bytes[1]!=1||sdk.bytes[8]>1||sdk.bytes[9]||sdk.bytes[10]||sdk.bytes[11]||sdk.bytes[12]||sdk.bytes[13]||sdk.bytes[14]||sdk.bytes[15]){
        error="Native cold queue requires actual notification/null-callback/quiescent contract";return false;}
    out=sdk.bytes;out[8]=1;error.clear();return true;
}
class OwnedNativeGraphicsSdk {
    friend class RendererD3D11;
    NativeGraphicsSdkSnapshot state_;
    friend bool publish_native_graphics_tail(const NativeGraphicsTailPlan&,const NativeGraphicsTailReceipt&,const OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_submit(const NativeGraphicsSubmitPlan&,const NativeGraphicsSubmitReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool initialize_native_graphics_sdk_prefix(const NativeGraphicsSdkPrefixProfile&,const NativeGraphicsSdkDeviceReceipt&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_first_draw(const NativeGraphicsFirstDrawPlan&,const NativeGraphicsDrawReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_display(const NativeGraphicsDisplayPublishPlan&,const NativeGraphicsDisplayReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsSdk&,std::string&);
    friend bool publish_native_graphics_first_frame(const NativeGraphicsFirstFramePlan&,const NativeGraphicsFrameReceipt&,OwnedNativeGraphicsLayout&,OwnedNativeGraphicsOrdering&,OwnedNativeGraphicsSdk&,std::string&);
public:const NativeGraphicsSdkSnapshot& snapshot()const noexcept{return state_;}
};
// First10604->106A8->11230 call's actual first four operations,ResetGraph(3),
// SetDispMask(0),SetVideoMode(1),SetGraphDebug(0),up to11288. ResetGPU3's
// source5AEE8..5AEFC returns0 unconditionally;this is NOT a guessed GPU type.
// Device/queue/interrupt/BIOS seams use a real fresh native device + completed
// GPU fence. No PS1 hardware registers or BIOS/runtime interpreter exist.
inline bool initialize_native_graphics_sdk_prefix(const NativeGraphicsSdkPrefixProfile& profile,const NativeGraphicsSdkDeviceReceipt& device,OwnedNativeGraphicsSdk& out,std::string& error){
    if(!profile.ready()||out.state_.prefix_ready||!device.device_identity||!device.fence_sequence||
       !device.fresh_device||!device.queue_empty||!device.gpu_completed||device.surface_width!=profile.width()||device.surface_height!=profile.height()){
        error="Graphics SDK cold prefix requires a fresh completed native device/queue/capacity receipt";return false;
    }
    NativeGraphicsSdkSnapshot next;next.known.set(); // Source58BEC memset128,0.
    next.bytes[0]=0;next.bytes[1]=1; // Source58C20/58C2C;mode3 return0.
    const auto width=profile.width(),height=profile.height();next.bytes[4]=std::uint8_t(width);next.bytes[5]=std::uint8_t(width>>8);next.bytes[6]=std::uint8_t(height);next.bytes[7]=std::uint8_t(height>>8);
    // Source58C60 DRAWENV92 and58C70 DISPENV20;SetDispMask0 invalidates
    // the latter again. Distinct from source service packets6FC5C/6FC70.
    for(unsigned i=16;i<128;++i)next.bytes[i]=255;
    next.bytes[2]=0;next.video_mode=1;
    next.driver=profile.driver();next.queue_callback=profile.queue();next.control_callback=profile.control();next.dma_callback=profile.dma();
    next.device_identity=device.device_identity;next.fence_sequence=device.fence_sequence;
    next.service_tail=profile.service_tail();next.service_copy=profile.service_copy();next.service_payloads_known=true;
    next.next_source_address=0x11288;next.prefix_ready=true;
    out.state_=next;error.clear();return true;
}
}
