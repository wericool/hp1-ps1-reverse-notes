#include "native-load-menu-entry.h"
#include "native-story-menu-entry.h"
#include "native-mode2-return-entry.h"
#include "native-paletted-image.h"
#include "renderer_d3d11.h"
#include "native-title-loading-prelude.h"
#include "native-sdk-pad-window.h"
#include "native-host-frame-profile.h"
#include "native-presentation-clock.h"
#include "tpsx_image.h"
#include "native-graphics-sdk-prefix.h"
#include "native-graphics-live-layout.h"
#include "native-graphics-first-draw.h"
#include "native-graphics-display-publish.h"
#include "native-graphics-display-shader.h"
#include "native-graphics-ordering-owner.h"
#include "native-graphics-startup-tail.h"
#include "native-graphics-packet-frame.h"
#include "native-graphics-game-frame.h"
#include "native-loading-prefix.h"
#include "native-loading-scene-lease.h"
#include "native-loading-process.h"
#include "native-loading-caller.h"
#include "native-scene-load-prelude.h"
#include "native-loading-callback.h"
#include "native-loading-backdrop.h"
#include "native-source-image.h"
#include "native-scene-reuse.h"
#include "native-loading-packets.h"
#include "native-finu-image.h"
#include "native-packet-draw-plan.h"
#include "native-packet-draw-shader.h"
#include "native-packet-draw-result.h"
#include "native_cold_scene.h"
#include "dpsx_load_prefix.h"
#include "finu_load_prefix.h"
#include "native-graphics-scene-colour-bridge.h"

#include <d3d11.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <dxgi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <utility>
#include <atomic>
#include <chrono>
#include <thread>
#include <optional>

namespace hp1native {
namespace {

#ifdef HP1_RENDERER_RESIZE_FIXTURE
thread_local bool fail_next_depth_allocation=false;
#endif

template<class T> class ComPtr {
public:
    ComPtr() = default;
    ~ComPtr() { reset(); }
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ComPtr(ComPtr&& other) noexcept : value_(other.value_) { other.value_ = nullptr; }
    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) { reset(); value_ = other.value_; other.value_ = nullptr; }
        return *this;
    }
    T* get() const noexcept { return value_; }
    T* operator->() const noexcept { return value_; }
    explicit operator bool() const noexcept { return value_ != nullptr; }
    T** put() noexcept { reset(); return &value_; }
    void reset() noexcept { if (value_) { value_->Release(); value_ = nullptr; } }
private:
    T* value_ = nullptr;
};

std::string hresult_error(const char* operation, HRESULT result, ID3D11Device* device = nullptr) {
    char text[160];
    if (device && (result == DXGI_ERROR_DEVICE_REMOVED || result == DXGI_ERROR_DEVICE_RESET)) {
        std::snprintf(text, sizeof(text), "%s failed: HRESULT 0x%08lX; device reason 0x%08lX",
                      operation, static_cast<unsigned long>(result),
                      static_cast<unsigned long>(device->GetDeviceRemovedReason()));
    } else {
        std::snprintf(text, sizeof(text), "%s failed: HRESULT 0x%08lX",
                      operation, static_cast<unsigned long>(result));
    }
    return text;
}

std::string utf8(const wchar_t* text) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    result.pop_back();
    return result;
}

constexpr char kShader[] = R"HLSL(
cbuffer Frame : register(b0) {
    column_major float4x4 mvp;
    float4 tint;
};
Texture2D image : register(t0);
SamplerState image_sampler : register(s0);
struct VertexInput { float3 position : POSITION; float2 uv : TEXCOORD0; };
struct PixelInput { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
PixelInput vertex_main(VertexInput input) {
    PixelInput output;
    output.position = mul(mvp, float4(input.position, 1.0));
    output.uv = input.uv;
    return output;
}
float4 scene_main(PixelInput input) : SV_TARGET {
    float4 sampled = image.Sample(image_sampler, input.uv);
    clip(sampled.a - 0.1);
    return sampled * tint;
}
// r607 0x152 lights (native-map-light.h): per-vertex PS1 colour byte sum from a neutral 128 base, texel * colour / 128.
cbuffer MapLights : register(b1) {
    float4 light_position[4];   // world xyz, radius (source units)
    float4 light_shift[4];      // distance shift t0, intensity shift t1
    float4 light_channels[4];   // rgb channel mask
    float4 light_count;
    float4 fog_row;             // view-space depth row (source units): SZ = dot(row, (position, 1))
    float4 fog;                 // near, shift s7, third (s7 & 1), far; far == 0 disables
};
struct LitPixelInput { float4 position : SV_POSITION; float2 uv : TEXCOORD0; float3 shade : TEXCOORD1; };
struct MapVertexInput { float3 position : POSITION; float2 uv : TEXCOORD0; float4 colour : COLOR0; };
LitPixelInput effect_colour_vertex(MapVertexInput input) {
    LitPixelInput output;
    output.position = mul(mvp, float4(input.position, 1.0));
    output.uv = input.uv;
    output.shade = input.colour.rgb;
    return output;
}
float4 effect_colour_pixel(LitPixelInput input) : SV_TARGET {
    return float4(input.shade, 1.0);
}
LitPixelInput map_vertex_main(MapVertexInput input) {
    LitPixelInput output;
    output.position = mul(mvp, float4(input.position, 1.0));
    output.uv = input.uv;
    float3 colour = round(input.colour.rgb * 255.0);
    for (int i = 0; i < 4; ++i) {
        if (i >= (int)light_count.x) break;
        float3 d = input.position * 1024.0 - light_position[i].xyz * 1024.0;
        float d2 = dot(d, d);
        float r = light_position[i].w;
        if (d2 >= r * r) continue;
        float s = floor(sqrt(d2));
        float index = fmod(floor(s / exp2(light_shift[i].x)) + 1024.0, 4096.0);
        float wave = round(4096.0 * sin(index * 6.283185307179586 / 4096.0));
        float delta = floor(wave / exp2(light_shift[i].y));
        colour = min(colour + delta * light_channels[i].rgb, 255.0);
    }
    if (fog.w > 0.0) {
        // 56390: SZ below near keeps the colour, at / beyond far it is black, between: DPCS toward FC = 0 with
        // IR0 = ((SZ - near) << 3) >> s7 (+ >> 2, >> 4, >> 8 refinement for an odd s7).
        float sz = clamp(floor(dot(fog_row, float4(input.position, 1.0))), 0.0, 65535.0);
        if (sz >= fog.w) colour = float3(0.0, 0.0, 0.0);
        else if (sz >= fog.x) {
            float t = floor((sz - fog.x) * 8.0 / exp2(fog.y));
            if (fog.z > 0.5) { t += floor(t / 4.0); t += floor(t / 16.0); t += floor(t / 256.0); }
            colour = max(floor(colour * (4096.0 - t) / 4096.0), 0.0);
        }
    }
    output.shade = colour / 128.0;
    return output;
}
float4 map_main(LitPixelInput input) : SV_TARGET {
    float4 sampled = image.Sample(image_sampler, input.uv);
    clip(sampled.a - 0.1);
    return float4(saturate(sampled.rgb * input.shade), sampled.a);
}
float4 text_main(PixelInput input) : SV_TARGET {
    return image.Sample(image_sampler, input.uv) * tint;
}
float4 effect_opaque(PixelInput input) : SV_TARGET {
    float4 sampled = image.Sample(image_sampler, input.uv);
    clip(sampled.a - (tint.a > 0.5 ? 0.75 : 0.1));
    return float4(saturate(sampled.rgb * tint.rgb), 1.0);
}
float4 effect_semi(PixelInput input) : SV_TARGET {
    float4 sampled = image.Sample(image_sampler, input.uv);
    clip(sampled.a - 0.25);
    clip(0.75 - sampled.a);
    return float4(saturate(sampled.rgb * tint.rgb), 1.0);
}
)HLSL";

struct FrameConstants { float mvp[16]; float tint[4]; };
struct MapLightConstants { float position[4][4]; float shift[4][4]; float channels[4][4]; float count[4]; float fog_row[4]; float fog[4]; };
static_assert(sizeof(MapLightConstants) % 16 == 0, "D3D constant buffers are 16-byte aligned");
static_assert(sizeof(FrameConstants) % 16 == 0, "D3D constant buffers are 16-byte aligned");
static_assert(sizeof(Vertex) == 20, "Vertex input layout stride");

bool compile_shader(const char* entry, const char* profile, ComPtr<ID3DBlob>& output,
                    std::string& error) {
    ComPtr<ID3DBlob> messages;
    const HRESULT result = D3DCompile(kShader, sizeof(kShader) - 1, "hp1_native_d3d11",
        nullptr, nullptr, entry, profile,
        D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3,
        0, output.put(), messages.put());
    if (FAILED(result)) {
        error = hresult_error(entry, result);
        if (messages) {
            error += ": ";
            error.append(static_cast<const char*>(messages->GetBufferPointer()),
                         messages->GetBufferSize());
        }
        return false;
    }
    return true;
}

} // namespace

struct OwnedNativePacketDraw::State {
    NativePacketDrawSnapshot snapshot;ComPtr<ID3D11Device> device;
    ComPtr<ID3D11Texture2D> colour,known;
    std::unique_ptr<const NativeGraphicsPacketFrame> frame;
    std::array<std::uint32_t,6> draw_after{};
    std::uint64_t pending_prefix=0;
};
struct OwnedNativeLoadingPrefix::State {
    std::shared_ptr<const OwnedNativeLoadingPackets> packets;
    NativeLoadingPrefixSnapshot snapshot;NativeGraphicsGameFramePlan plan;
    ComPtr<ID3D11Device> device;ComPtr<ID3D11Texture2D> output;
    ComPtr<ID3D11RenderTargetView> target;ComPtr<ID3D11Buffer> parameters;
};
const NativeLoadingPrefixSnapshot& OwnedNativeLoadingPrefix::snapshot()const noexcept{static const NativeLoadingPrefixSnapshot empty;return state_?state_->snapshot:empty;}
const NativeGraphicsGameFramePlan* OwnedNativeLoadingPrefix::plan()const noexcept{return state_?&state_->plan:nullptr;}
const NativePacketDrawSnapshot& OwnedNativePacketDraw::snapshot()const noexcept{static const NativePacketDrawSnapshot empty;return state_?state_->snapshot:empty;}

struct OwnedNativeFontPalette::State {
    NativeFontPaletteSnapshot snapshot;
    std::array<std::uint16_t,16> source{};
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11Texture2D> words;
    ComPtr<ID3D11ShaderResourceView> view;
};
const NativeFontPaletteSnapshot& OwnedNativeFontPalette::snapshot()const noexcept {
    static const NativeFontPaletteSnapshot empty;return state_?state_->snapshot:empty;
}
struct OwnedNativeFontBitmap::State {
    NativeFontBitmapSnapshot snapshot;
    std::vector<std::uint16_t> source;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11Texture2D> words;
    ComPtr<ID3D11ShaderResourceView> view;
};
const NativeFontBitmapSnapshot& OwnedNativeFontBitmap::snapshot()const noexcept {
    static const NativeFontBitmapSnapshot empty;return state_?state_->snapshot:empty;
}
struct OwnedNativeTpsxGpuImage::State {
    NativeTpsxGpuSnapshot snapshot;
    TpsxImage source;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11Texture2D> words,known;
    ComPtr<ID3D11ShaderResourceView> words_view,known_view,descriptor_view;
    ComPtr<ID3D11Buffer> descriptors;
};
static_assert(sizeof(std::array<std::uint8_t,12>)==12,"TPSX stored descriptor stride must be12 bytes");
const NativeTpsxGpuSnapshot& OwnedNativeTpsxGpuImage::snapshot()const noexcept {
    static const NativeTpsxGpuSnapshot empty;
    return state_?state_->snapshot:empty;
}
namespace {
std::atomic<std::uint64_t> next_tpsx_identity{1};
std::uint64_t reserve_tpsx_identity()noexcept {
    auto current=next_tpsx_identity.load();
    while(current){
        const auto next=current==std::numeric_limits<std::uint64_t>::max()?0:current+1;
        if(next_tpsx_identity.compare_exchange_weak(current,next))return current;
    }
    return 0;
}
std::uint64_t tpsx_fingerprint(const TpsxImage& image)noexcept {
    std::uint64_t hash=14695981039346656037ULL;
    auto byte=[&](std::uint8_t value){hash=(hash^value)*1099511628211ULL;};
    for(auto value:{image.flags,image.rows,image.stored_descriptor_count})
        for(unsigned i=0;i<4;++i)byte(std::uint8_t(value>>(8*i)));
    for(const auto& descriptor:image.descriptors)for(auto value:descriptor)byte(value);
    for(std::size_t i=0;i<image.page.size();++i){byte(image.page[i]);byte(image.page_known.empty()?1:image.page_known[i]);}
    return hash;
}
}

namespace {
//Host completion only. Native SDK counters remain separate and every wait
//still checks the actual D3D11_QUERY_EVENT plus device health.
struct NativeGpuCompletion {
    ComPtr<ID3D11DeviceContext4> modern;ComPtr<ID3D11Fence> fence;
    HANDLE event=nullptr;std::uint64_t value=0;bool checked=false;
    NativeGpuCompletion()=default;NativeGpuCompletion(const NativeGpuCompletion&)=delete;NativeGpuCompletion& operator=(const NativeGpuCompletion&)=delete;
    ~NativeGpuCompletion(){if(event)CloseHandle(event);}
    bool prepare(ID3D11Device* device,ID3D11DeviceContext* context,std::string& error){
        if(!checked){
            ComPtr<ID3D11Device5> device5;ComPtr<ID3D11DeviceContext4> candidateContext;
            if(!std::getenv("HP1_GPU_QUERY_POLL_ONLY")&&SUCCEEDED(device->QueryInterface(__uuidof(ID3D11Device5),reinterpret_cast<void**>(device5.put())))&&SUCCEEDED(context->QueryInterface(__uuidof(ID3D11DeviceContext4),reinterpret_cast<void**>(candidateContext.put())))){
                ComPtr<ID3D11Fence> candidateFence;const auto hr=device5->CreateFence(0,D3D11_FENCE_FLAG_NONE,__uuidof(ID3D11Fence),reinterpret_cast<void**>(candidateFence.put()));if(FAILED(hr)){error=hresult_error("Create native GPU completion fence",hr,device);return false;}
                const auto candidateEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!candidateEvent){error=hresult_error("Create native GPU completion event",HRESULT_FROM_WIN32(GetLastError()),device);return false;}
                modern=std::move(candidateContext);fence=std::move(candidateFence);event=candidateEvent;
            }
            checked=true;std::printf("PC_NATIVE_GPU_COMPLETION event_fence=%u actual_query_checked=1 source_clock_input=0\n",fence?1u:0u);
        }
        return true;
    }
    bool complete(ID3D11Device* device,ID3D11DeviceContext* context,ID3D11Query* query,std::string& error){
        if(!prepare(device,context,error))return false;
        context->End(query);
        if(fence){
            if(value==UINT64_MAX){error="Native GPU completion sequence exhausted";return false;}
            const auto next=++value;auto hr=modern->Signal(fence.get(),next);if(FAILED(hr)){error=hresult_error("Signal native GPU completion",hr,device);return false;}
            hr=fence->SetEventOnCompletion(next,event);if(FAILED(hr)){error=hresult_error("Arm native GPU completion event",hr,device);return false;}
            context->Flush();const auto waited=WaitForSingleObject(event,5000);if(waited!=WAIT_OBJECT_0){error=waited==WAIT_TIMEOUT?"Native GPU completion event timed out":hresult_error("Wait native GPU completion event",HRESULT_FROM_WIN32(GetLastError()),device);return false;}
            const auto status=device->GetDeviceRemovedReason();if(FAILED(status)){error=hresult_error("Native GPU completion device",status,device);return false;}
            if(fence->GetCompletedValue()<next){error="Native GPU event preceded its fence value";return false;}
        }else context->Flush();
        const auto began=std::chrono::steady_clock::now(),deadline=began+std::chrono::seconds(5);
        for(;;){const auto done=context->GetData(query,nullptr,0,D3D11_ASYNC_GETDATA_DONOTFLUSH);if(done==S_OK){const auto status=device->GetDeviceRemovedReason();if(FAILED(status)){error=hresult_error("Native GPU query device",status,device);return false;}return true;}if(FAILED(done)){error=hresult_error("Complete native GPU query",done,device);return false;}const auto now=std::chrono::steady_clock::now();if(now>=deadline){error="Native GPU query completion timed out";return false;}
            if(now-began<std::chrono::milliseconds(2))std::this_thread::yield();else std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
};
//Immutable packet programs/state belong to this device,not to a scene/frame.
struct NativePacketPipeline {
    ComPtr<ID3D11VertexShader> vertex;ComPtr<ID3D11PixelShader> pixel;
    ComPtr<ID3D11InputLayout> layout;ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11DepthStencilState> depth;
};
struct NativeScanoutResources {
    ComPtr<ID3D11Texture2D> output;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11ShaderResourceView> source;
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> pixel;
    ComPtr<ID3D11Buffer> parameters;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11DepthStencilState> depth;
    ComPtr<ID3D11ShaderResourceView> completed_view;
    ComPtr<ID3D11VertexShader> window_vertex;
    ComPtr<ID3D11PixelShader> window_pixel;
};
bool wait_native_output_blank(IDXGISwapChain* swap,ID3D11Device* device,std::uint64_t& elapsed_ns,std::string& error){
    ComPtr<IDXGIOutput> output;auto hr=swap->GetContainingOutput(output.put());
    if(FAILED(hr)){
        ComPtr<IDXGIDevice> dxgi;hr=device->QueryInterface(__uuidof(IDXGIDevice),reinterpret_cast<void**>(dxgi.put()));
        ComPtr<IDXGIAdapter> adapter;if(SUCCEEDED(hr))hr=dxgi->GetAdapter(adapter.put());if(SUCCEEDED(hr))hr=adapter->EnumOutputs(0,output.put());
    }
    if(FAILED(hr)||!output){error="Initial native VBlank requires an available DXGI output";return false;}
    struct Completion {std::atomic<bool> done{false};HRESULT result=E_FAIL;std::uint64_t elapsed=0;HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);~Completion(){if(event)CloseHandle(event);}};
    try{
        auto complete=std::make_shared<Completion>();
        if(!complete->event){error=hresult_error("Create native VBlank completion event",HRESULT_FROM_WIN32(GetLastError()),device);return false;}
        std::thread worker([output=std::move(output),complete]()mutable{
            const auto before=std::chrono::steady_clock::now();complete->result=output->WaitForVBlank();
            complete->elapsed=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-before).count());
            complete->done.store(true,std::memory_order_release);SetEvent(complete->event);
        });
        const auto waited=WaitForSingleObject(complete->event,2000);
        if(waited!=WAIT_OBJECT_0||!complete->done.load(std::memory_order_acquire)){worker.detach();error=waited==WAIT_TIMEOUT?"Native DXGI VBlank wait timed out":hresult_error("Wait native VBlank completion",HRESULT_FROM_WIN32(GetLastError()),device);return false;}
        worker.join();if(FAILED(complete->result)){error=hresult_error("Initial native DXGI VBlank",complete->result,device);return false;}
        elapsed_ns=complete->elapsed;error.clear();return true;
    }catch(const std::exception& e){error=std::string("Native VBlank worker: ")+e.what();return false;}
}
bool create_scanout_parameters(ID3D11Device* device,const std::array<std::uint32_t,16>& words,ComPtr<ID3D11Buffer>& out,std::string& error){
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=64;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=words.data();
    const auto hr=device->CreateBuffer(&desc,&initial,out.put());if(FAILED(hr)){error=hresult_error("Create source scanout parameters",hr,device);return false;}return true;
}
bool create_native_scanout(ID3D11Device* device,ID3D11Texture2D* source,const std::array<std::uint32_t,16>& words,NativeScanoutResources& out,std::string& error){
    NativeScanoutResources next;
    const auto compile=[&](const char* entry,const char* target,ComPtr<ID3DBlob>& code){
        ComPtr<ID3DBlob> messages;const auto hr=D3DCompile(native_graphics_display_shader,sizeof(native_graphics_display_shader)-1,nullptr,nullptr,nullptr,entry,target,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,code.put(),messages.put());
        if(FAILED(hr)){error=hresult_error(entry,hr,device);if(messages)error.append(static_cast<const char*>(messages->GetBufferPointer()),messages->GetBufferSize());return false;}return true;};
    ComPtr<ID3DBlob> vertex,pixel;if(!compile("scanout_vertex","vs_4_0",vertex)||!compile("scanout_pixel","ps_4_0",pixel))return false;
    auto hr=device->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,next.vertex.put());if(FAILED(hr)){error=hresult_error("Create source scanout vertex shader",hr,device);return false;}
    hr=device->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,next.pixel.put());if(FAILED(hr)){error=hresult_error("Create source scanout pixel shader",hr,device);return false;}
    if(!create_scanout_parameters(device,words,next.parameters,error))return false;
    D3D11_TEXTURE2D_DESC desc{};desc.Width=words[2];desc.Height=words[3];desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    hr=device->CreateTexture2D(&desc,nullptr,next.output.put());if(FAILED(hr)){error=hresult_error("Create source scanout output",hr,device);return false;}
    hr=device->CreateRenderTargetView(next.output.get(),nullptr,next.target.put());if(FAILED(hr)){error=hresult_error("Create source scanout output view",hr,device);return false;}
    hr=device->CreateShaderResourceView(source,nullptr,next.source.put());if(FAILED(hr)){error=hresult_error("Create source scanout source view",hr,device);return false;}
    D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
    hr=device->CreateRasterizerState(&raster,next.raster.put());if(FAILED(hr)){error=hresult_error("Create source scanout rasterizer",hr,device);return false;}
    D3D11_BLEND_DESC blend{};auto& b=blend.RenderTarget[0];b.SrcBlend=D3D11_BLEND_ONE;b.DestBlend=D3D11_BLEND_ZERO;b.BlendOp=D3D11_BLEND_OP_ADD;b.SrcBlendAlpha=D3D11_BLEND_ONE;b.DestBlendAlpha=D3D11_BLEND_ZERO;b.BlendOpAlpha=D3D11_BLEND_OP_ADD;b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    hr=device->CreateBlendState(&blend,next.blend.put());if(FAILED(hr)){error=hresult_error("Create source scanout blend",hr,device);return false;}
    D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;depth.DepthFunc=D3D11_COMPARISON_ALWAYS;depth.StencilReadMask=255;depth.StencilWriteMask=255;
    depth.FrontFace.StencilFailOp=depth.FrontFace.StencilDepthFailOp=depth.FrontFace.StencilPassOp=D3D11_STENCIL_OP_KEEP;depth.FrontFace.StencilFunc=D3D11_COMPARISON_ALWAYS;depth.BackFace=depth.FrontFace;
    hr=device->CreateDepthStencilState(&depth,next.depth.put());if(FAILED(hr)){error=hresult_error("Create source scanout depth",hr,device);return false;}
    out=std::move(next);error.clear();return true;
}
void draw_native_scanout(ID3D11DeviceContext* context,const NativeScanoutResources& scanout,unsigned width,unsigned height,ID3D11RenderTargetView* target=nullptr,ID3D11Buffer* parameters=nullptr){
    context->ClearState();auto* output=target?target:scanout.target.get();auto* buffer=parameters?parameters:scanout.parameters.get();auto* source=scanout.source.get();
    context->OMSetRenderTargets(1,&output,nullptr);context->OMSetBlendState(scanout.blend.get(),nullptr,0xffffffffu);context->OMSetDepthStencilState(scanout.depth.get(),0);
    D3D11_VIEWPORT viewport{};viewport.Width=float(width);viewport.Height=float(height);viewport.MaxDepth=1;context->RSSetViewports(1,&viewport);context->RSSetState(scanout.raster.get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);context->IASetInputLayout(nullptr);
    context->VSSetShader(scanout.vertex.get(),nullptr,0);context->PSSetShader(scanout.pixel.get(),nullptr,0);context->PSSetConstantBuffers(0,1,&buffer);context->PSSetShaderResources(0,1,&source);
    context->Draw(3,0);context->ClearState();
}
//Separate staging allocation/collection lets an ordered prefix enqueue every
//copy before one completion wait. CPU validation still consumes actual maps.
bool prepare_native_rgba_staging(ID3D11Device* device,ID3D11Texture2D* texture,unsigned width,unsigned height,ComPtr<ID3D11Texture2D>& out,std::string& error){
    if(!texture||!width||!height){error="Native RGBA staging needs owned texture/extent";return false;}
    D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);if(desc.Width!=width||desc.Height!=height||desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM){error="Native RGBA staging extent/format differs";return false;}
    desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
    const auto hr=device->CreateTexture2D(&desc,nullptr,out.put());if(FAILED(hr)){error=hresult_error("Create native RGBA staging",hr,device);return false;}return true;
}
bool collect_native_rgba_staging(ID3D11Device* device,ID3D11DeviceContext* context,ID3D11Texture2D* staging,unsigned width,unsigned height,std::vector<std::uint8_t>& out,std::string& error){
    try{std::vector<std::uint8_t> next(std::size_t(width)*height*4);D3D11_MAPPED_SUBRESOURCE mapped{};const auto hr=context->Map(staging,0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Map completed native RGBA staging",hr,device);return false;}
        for(unsigned y=0;y<height;++y)std::memcpy(next.data()+std::size_t(y)*width*4,static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch,width*4);
        context->Unmap(staging,0);out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Native RGBA collection allocation refused";return false;}
}
bool readback_native_rgba(ID3D11Device* device,ID3D11DeviceContext* context,ID3D11Texture2D* texture,unsigned width,unsigned height,std::vector<std::uint8_t>& out,std::string& error){
    if(!texture||!width||!height){error="Native RGBA readback requires owned texture/extent";return false;}
    D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);if(desc.Width!=width||desc.Height!=height||desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM){error="Native RGBA readback extent/format differs";return false;}
    try{
        std::vector<std::uint8_t> next(std::size_t(width)*height*4);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
        ComPtr<ID3D11Texture2D> staging;auto hr=device->CreateTexture2D(&desc,nullptr,staging.put());if(FAILED(hr)){error=hresult_error("Create native RGBA readback",hr,device);return false;}
        context->CopyResource(staging.get(),texture);D3D11_MAPPED_SUBRESOURCE mapped{};hr=context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
        if(FAILED(hr)){error=hresult_error("Map native RGBA readback",hr,device);return false;}
        for(unsigned y=0;y<height;++y)std::memcpy(next.data()+std::size_t(y)*width*4,static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch,width*4);
        context->Unmap(staging.get(),0);out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Native RGBA readback allocation refused";return false;}
}
}
struct RendererD3D11::State {
    OwnedNativeGraphicsOrdering source_ordering;
    std::uint64_t source_host_vblank_waits=0,source_host_vblank_last_ns=0;
    bool source_first_frame_failed=false;
    bool source_first_submission_failed=false;
    bool source_graphics_tail_failed=false;
    bool source_game_frame_failed=false;
    struct PendingGameFrame {NativeGraphicsGamePendingSnapshot state;NativeGraphicsFrameScene scene;NativeGraphicsGameFrameSnapshot receipt;std::uint64_t layout_revision=0;};
    std::optional<PendingGameFrame> source_pending_frame;std::uint64_t source_prefix_count=0;
    NativeGraphicsGameFrameProfile source_game_profile;
    NativeGraphicsGameFrameSnapshot source_game_frame;
    NativeSourceImageSnapshot source_image;std::uint64_t source_image_uploads=0;
    ComPtr<ID3D11Buffer> source_draw_parameters;
    NativeScanoutResources source_scanout;NativePacketPipeline source_packet_pipeline;NativeGpuCompletion source_completion;
    NativeGraphicsDisplaySnapshot source_display;
    OwnedNativeGraphicsSdk source_sdk;
    NativeSdkPadWindow source_pad;
    NativePresentationClockProfile presentation_profile;OwnedNativePresentationClock presentation_clock;
    OwnedNativeLoadingProcess loading_process;NativeLoadingCallbackProfile loading_callback_profile;NativeLoadingDisplaySnapshot loading_display;
    NativeLoadingBackdropSnapshot loading_backdrop;
    NativeLoadingCallerSnapshot loading_caller;
    // The completed scanout texture belongs to the renderer, not to FINU's
    // retired temporary packets. Keep its exact identity until the next GPU
    // publication; this does not authorize another loading callback.
    struct LoadingScanoutHandoff {
        bool ready=false;
        std::uint64_t device=0,caller=0,archive=0,sdk_fence=0,display_fence=0;
        ID3D11Texture2D* output=nullptr;
    } loading_scanout_handoff;
    NativeLoadingSceneLease loading_scene_lease;NativeLoadingSceneTrace loading_scene_trace;std::uint64_t loading_scene_serial=0;
    std::shared_ptr<NativePresentationTimeSource> presentation_time;
    OwnedNativeGraphicsLayout source_layout;
    NativeGraphicsColourProfile source_colour_profile;
    std::array<std::uint8_t,3> source_clear_rgb_77808{};
    bool source_clear_rgb_known=false;
    std::array<std::uint32_t,6> source_draw_state{};
    std::bitset<1024*512> source_pixel_known;
    std::bitset<1024*512> source_pixel_stp;
#ifdef HP1_FRAMEBUFFER_FEEDBACK_FIXTURE
    std::vector<std::pair<std::uint32_t,std::vector<std::uint16_t>>> feedback_backgrounds;
#endif
    bool source_draw_failed=false;
    ComPtr<ID3D11Texture2D> source_surface;
    ComPtr<ID3D11RenderTargetView> source_surface_target;
    HWND window = nullptr;
    std::uint32_t width = 0, height = 0;
    bool warp = false, frame_open = false, suspended = false;
    float display_x = 0, display_y = 0;
    D3D_FEATURE_LEVEL feature = D3D_FEATURE_LEVEL_10_0;
    std::string adapter;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain> swap_chain;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11Texture2D> depth;
    ComPtr<ID3D11DepthStencilView> depth_view;
    ComPtr<ID3D11VertexShader> vertex_shader;
    ComPtr<ID3D11PixelShader> scene_shader, text_shader, effect_opaque_shader, effect_semi_shader;
    ComPtr<ID3D11InputLayout> layout, map_layout;
    ComPtr<ID3D11VertexShader> effect_colour_vertex_shader;
    ComPtr<ID3D11PixelShader> effect_colour_pixel_shader;
    ComPtr<ID3D11Buffer> effect_colours;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11Buffer> map_light_constants;
    ComPtr<ID3D11VertexShader> map_vertex_shader;
    ComPtr<ID3D11PixelShader> map_shader;
    ComPtr<ID3D11DepthStencilState> scene_depth, text_depth, effect_depth;
    std::array<ComPtr<ID3D11BlendState>,4> effect_blend;
    ComPtr<ID3D11SamplerState> effect_sampler;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11BlendState> blend_add, blend_subtract; // r607 item 90: PS1 semi-transparency modes 1 (B + F) / 2 (B - F)
    ComPtr<ID3D11SamplerState> sampler;
    struct UploadedMesh {
        ComPtr<ID3D11Buffer> vertices, indices, colours;
        ComPtr<ID3D11Texture2D> image;
        ComPtr<ID3D11ShaderResourceView> view;
        UINT index_count = 0, vertex_count = 0;
        std::uint32_t generation = 0;
        bool effect = false;
    };
    std::vector<UploadedMesh> meshes;
    UploadedMesh* find_mesh(MeshId id) noexcept {
        const auto index=id&4095u;
        if(index>=meshes.size())return nullptr;
        auto& mesh=meshes[index];
        return mesh.generation==(id>>12)&&mesh.vertices&&mesh.indices&&mesh.image&&mesh.view?&mesh:nullptr;
    }
    MeshId default_mesh = std::numeric_limits<MeshId>::max();
    ComPtr<ID3D11Buffer> text_vertices;
    ComPtr<ID3D11Buffer> effect_vertices;UINT effect_vertex_capacity=0;
    ComPtr<ID3D11Texture2D> text_image;
    ComPtr<ID3D11ShaderResourceView> text_image_view;
    std::uint32_t text_width = 0, text_height = 0;
    ComPtr<ID3D11Texture2D> readback;

    ~State() { if (context) { context->ClearState(); context->Flush(); } }

    bool make_color_target(std::string& error) {
        ComPtr<ID3D11Texture2D> back_buffer;
        HRESULT result = swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                               reinterpret_cast<void**>(back_buffer.put()));
        if (FAILED(result)) { error = hresult_error("GetBuffer", result, device.get()); return false; }
        result = device->CreateRenderTargetView(back_buffer.get(), nullptr, target.put());
        if (FAILED(result)) { error = hresult_error("CreateRenderTargetView", result, device.get()); return false; }
        return true;
    }

    bool make_depth_target(std::uint32_t w, std::uint32_t h,
                           ComPtr<ID3D11Texture2D>& texture,
                           ComPtr<ID3D11DepthStencilView>& view, std::string& error) {
        D3D11_TEXTURE2D_DESC descriptor{};
        descriptor.Width = w; descriptor.Height = h;
        descriptor.MipLevels = 1; descriptor.ArraySize = 1;
        descriptor.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        descriptor.SampleDesc.Count = 1;
        descriptor.Usage = D3D11_USAGE_DEFAULT;
        descriptor.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        HRESULT result;
#ifdef HP1_RENDERER_RESIZE_FIXTURE
        if (std::exchange(fail_next_depth_allocation,false)) result=E_OUTOFMEMORY;
        else
#endif
            result = device->CreateTexture2D(&descriptor, nullptr, texture.put());
        if (FAILED(result)) { error = hresult_error("Create depth texture", result, device.get()); return false; }
        result = device->CreateDepthStencilView(texture.get(), nullptr, view.put());
        if (FAILED(result)) { error = hresult_error("CreateDepthStencilView", result, device.get()); return false; }
        return true;
    }

    bool make_pipeline(std::string& error) {
        ComPtr<ID3DBlob> vertex_code, scene_code, text_code;
        if (!compile_shader("vertex_main", "vs_4_0", vertex_code, error) ||
            !compile_shader("scene_main", "ps_4_0", scene_code, error) ||
            !compile_shader("text_main", "ps_4_0", text_code, error)) return false;
        HRESULT result = device->CreateVertexShader(vertex_code->GetBufferPointer(),
            vertex_code->GetBufferSize(), nullptr, vertex_shader.put());
        if (FAILED(result)) { error = hresult_error("CreateVertexShader", result); return false; }
        result = device->CreatePixelShader(scene_code->GetBufferPointer(),
            scene_code->GetBufferSize(), nullptr, scene_shader.put());
        if (FAILED(result)) { error = hresult_error("Create scene shader", result); return false; }
        result = device->CreatePixelShader(text_code->GetBufferPointer(),
            text_code->GetBufferSize(), nullptr, text_shader.put());
        if (FAILED(result)) { error = hresult_error("Create text shader", result); return false; }
        ComPtr<ID3DBlob> opaque_code,semi_code;
        if(!compile_shader("effect_opaque","ps_4_0",opaque_code,error)||!compile_shader("effect_semi","ps_4_0",semi_code,error))return false;
        result=device->CreatePixelShader(opaque_code->GetBufferPointer(),opaque_code->GetBufferSize(),nullptr,effect_opaque_shader.put());
        if(FAILED(result)){error=hresult_error("Create opaque effect shader",result);return false;}
        result=device->CreatePixelShader(semi_code->GetBufferPointer(),semi_code->GetBufferSize(),nullptr,effect_semi_shader.put());
        if(FAILED(result)){error=hresult_error("Create semi effect shader",result);return false;}
        ComPtr<ID3DBlob> colour_vertex_code,colour_pixel_code;
        if(!compile_shader("effect_colour_vertex","vs_4_0",colour_vertex_code,error)||!compile_shader("effect_colour_pixel","ps_4_0",colour_pixel_code,error))return false;
        result=device->CreateVertexShader(colour_vertex_code->GetBufferPointer(),colour_vertex_code->GetBufferSize(),nullptr,effect_colour_vertex_shader.put());
        if(FAILED(result)){error=hresult_error("Create Gouraud effect vertex shader",result);return false;}
        result=device->CreatePixelShader(colour_pixel_code->GetBufferPointer(),colour_pixel_code->GetBufferSize(),nullptr,effect_colour_pixel_shader.put());
        if(FAILED(result)){error=hresult_error("Create Gouraud effect pixel shader",result);return false;}
        const D3D11_INPUT_ELEMENT_DESC elements[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
             D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12,
             D3D11_INPUT_PER_VERTEX_DATA, 0}
        };
        result = device->CreateInputLayout(elements, 2, vertex_code->GetBufferPointer(),
            vertex_code->GetBufferSize(), layout.put());
        if (FAILED(result)) { error = hresult_error("CreateInputLayout", result); return false; }
        D3D11_BUFFER_DESC buffer{};
        buffer.ByteWidth = sizeof(FrameConstants); buffer.Usage = D3D11_USAGE_DEFAULT;
        buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        result = device->CreateBuffer(&buffer, nullptr, constants.put());
        if (FAILED(result)) { error = hresult_error("Create frame buffer", result); return false; }
        {
            ComPtr<ID3DBlob> map_vertex_code, map_code;
            if (!compile_shader("map_vertex_main", "vs_4_0", map_vertex_code, error) ||
                !compile_shader("map_main", "ps_4_0", map_code, error)) return false;
            result = device->CreateVertexShader(map_vertex_code->GetBufferPointer(),
                map_vertex_code->GetBufferSize(), nullptr, map_vertex_shader.put());
            if (FAILED(result)) { error = hresult_error("Create map vertex shader", result); return false; }
            result = device->CreatePixelShader(map_code->GetBufferPointer(),
                map_code->GetBufferSize(), nullptr, map_shader.put());
            if (FAILED(result)) { error = hresult_error("Create map shader", result); return false; }
            const D3D11_INPUT_ELEMENT_DESC map_elements[] = {
                {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 1, 0, D3D11_INPUT_PER_VERTEX_DATA, 0}
            };
            result = device->CreateInputLayout(map_elements, 3, map_vertex_code->GetBufferPointer(),
                map_vertex_code->GetBufferSize(), map_layout.put());
            if (FAILED(result)) { error = hresult_error("Create map input layout", result); return false; }
            D3D11_BUFFER_DESC lights{};
            lights.ByteWidth = sizeof(MapLightConstants); lights.Usage = D3D11_USAGE_DEFAULT;
            lights.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            result = device->CreateBuffer(&lights, nullptr, map_light_constants.put());
            if (FAILED(result)) { error = hresult_error("Create map light buffer", result); return false; }
        }
        buffer = {};
        buffer.ByteWidth = 6 * sizeof(Vertex); buffer.Usage = D3D11_USAGE_DYNAMIC;
        buffer.BindFlags = D3D11_BIND_VERTEX_BUFFER; buffer.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        result = device->CreateBuffer(&buffer, nullptr, text_vertices.put());
        if (FAILED(result)) { error = hresult_error("Create text vertices", result); return false; }
        buffer.ByteWidth=6*sizeof(std::uint32_t);
        result=device->CreateBuffer(&buffer,nullptr,effect_colours.put());
        if(FAILED(result)){error=hresult_error("Create Gouraud colours",result);return false;}


        D3D11_DEPTH_STENCIL_DESC depth_state{};
        depth_state.DepthEnable = TRUE;
        depth_state.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        depth_state.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        result = device->CreateDepthStencilState(&depth_state, scene_depth.put());
        if (FAILED(result)) { error = hresult_error("Create scene depth state", result); return false; }
        depth_state.DepthEnable = FALSE;
        depth_state.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        result = device->CreateDepthStencilState(&depth_state, text_depth.put());
        if (FAILED(result)) { error = hresult_error("Create text depth state", result); return false; }
        depth_state.DepthEnable=TRUE;
        result=device->CreateDepthStencilState(&depth_state,effect_depth.put());
        if(FAILED(result)){error=hresult_error("Create read-only effect depth state",result);return false;}

        D3D11_RASTERIZER_DESC raster_state{};
        raster_state.FillMode = D3D11_FILL_SOLID; raster_state.CullMode = D3D11_CULL_NONE;
        raster_state.DepthClipEnable = TRUE;
        result = device->CreateRasterizerState(&raster_state, raster.put());
        if (FAILED(result)) { error = hresult_error("CreateRasterizerState", result); return false; }
        D3D11_BLEND_DESC blend_state{};
        auto& attachment = blend_state.RenderTarget[0];
        attachment.BlendEnable = TRUE;
        attachment.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        attachment.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        attachment.BlendOp = D3D11_BLEND_OP_ADD;
        attachment.SrcBlendAlpha = D3D11_BLEND_ONE;
        attachment.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        attachment.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        attachment.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        result = device->CreateBlendState(&blend_state, blend.put());
        if (FAILED(result)) { error = hresult_error("CreateBlendState", result); return false; }
        attachment.SrcBlend = D3D11_BLEND_SRC_ALPHA; attachment.DestBlend = D3D11_BLEND_ONE;
        attachment.SrcBlendAlpha = D3D11_BLEND_ZERO; attachment.DestBlendAlpha = D3D11_BLEND_ONE;
        attachment.BlendOp = D3D11_BLEND_OP_ADD;
        result = device->CreateBlendState(&blend_state, blend_add.put());
        if (FAILED(result)) { error = hresult_error("CreateBlendState add", result); return false; }
        attachment.BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
        result = device->CreateBlendState(&blend_state, blend_subtract.put());
        if (FAILED(result)) { error = hresult_error("CreateBlendState subtract", result); return false; }
        for(unsigned mode=0;mode<4;++mode){
            attachment.SrcBlend=(mode==0||mode==3)?D3D11_BLEND_BLEND_FACTOR:D3D11_BLEND_ONE;
            attachment.DestBlend=mode==0?D3D11_BLEND_BLEND_FACTOR:D3D11_BLEND_ONE;
            attachment.BlendOp=mode==2?D3D11_BLEND_OP_REV_SUBTRACT:D3D11_BLEND_OP_ADD;
            result=device->CreateBlendState(&blend_state,effect_blend[mode].put());
            if(FAILED(result)){error=hresult_error("Create PS1 effect blend state",result);return false;}
        }
        D3D11_SAMPLER_DESC sample_state{};
        sample_state.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sample_state.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sample_state.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sample_state.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sample_state.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sample_state.MaxLOD = D3D11_FLOAT32_MAX;
        result = device->CreateSamplerState(&sample_state, sampler.put());
        if (FAILED(result)) { error = hresult_error("CreateSamplerState", result); return false; }
        sample_state.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;
        result=device->CreateSamplerState(&sample_state,effect_sampler.put());
        if(FAILED(result)){error=hresult_error("Create point effect sampler",result);return false;}
        return true;
    }

    void bind_frame() {
        ID3D11RenderTargetView* view = target.get();
        context->OMSetRenderTargets(1, &view, depth_view.get());
        D3D11_VIEWPORT viewport{};
        viewport.TopLeftX = display_x; viewport.TopLeftY = display_y;
        viewport.Width = static_cast<float>(width); viewport.Height = static_cast<float>(height);
        viewport.MinDepth = 0.0f; viewport.MaxDepth = 1.0f;
        context->RSSetViewports(1, &viewport);
        context->RSSetState(raster.get());
        context->IASetInputLayout(layout.get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vertex_shader.get(), nullptr, 0);
        ID3D11Buffer* frame_buffer = constants.get();
        context->VSSetConstantBuffers(0, 1, &frame_buffer);
        context->PSSetConstantBuffers(0, 1, &frame_buffer);
        ID3D11SamplerState* image_sampler = sampler.get();
        context->PSSetSamplers(0, 1, &image_sampler);
        context->OMSetBlendState(blend.get(), nullptr, 0xffffffffu);
    }
};

RendererD3D11::RendererD3D11():RendererD3D11(nullptr){}
RendererD3D11::RendererD3D11(std::shared_ptr<NativePresentationTimeSource> time) : state_(std::make_unique<State>()) {state_->presentation_time=time?std::move(time):std::make_shared<NativeSteadyPresentationTime>();}
RendererD3D11::~RendererD3D11() = default;

bool RendererD3D11::init(HWND window, std::string& error) {
    error.clear();
    if (!window || !IsWindow(window)) { error = "Renderer requires an existing HWND"; return false; }
    RECT client{};
    if (!GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) {
        error = "Renderer requires a nonempty window client area"; return false;
    }
    auto next = std::make_unique<State>();
    next->presentation_time=state_->presentation_time;
    next->window = window;
    next->width = static_cast<std::uint32_t>(client.right);
    next->height = static_cast<std::uint32_t>(client.bottom);
    DXGI_SWAP_CHAIN_DESC descriptor{};
    descriptor.BufferDesc.Width = next->width; descriptor.BufferDesc.Height = next->height;
    descriptor.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    descriptor.SampleDesc.Count = 1;
    descriptor.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    descriptor.BufferCount = 2; descriptor.OutputWindow = window;
    descriptor.Windowed = TRUE; descriptor.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    const D3D_FEATURE_LEVEL requested[] = {
        D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    auto create_device = [&](D3D_DRIVER_TYPE driver) {
        return D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, requested, 3, D3D11_SDK_VERSION,
            &descriptor, next->swap_chain.put(), next->device.put(),
            &next->feature, next->context.put());
    };
    HRESULT result = create_device(D3D_DRIVER_TYPE_HARDWARE);
    if (FAILED(result)) { next->warp = true; result = create_device(D3D_DRIVER_TYPE_WARP); }
    if (FAILED(result)) { error = hresult_error("Create D3D11 hardware/WARP device", result); return false; }
    ComPtr<IDXGIDevice> dxgi_device;
    ComPtr<IDXGIAdapter> adapter;
    if (SUCCEEDED(next->device->QueryInterface(__uuidof(IDXGIDevice),
                     reinterpret_cast<void**>(dxgi_device.put()))) &&
        SUCCEEDED(dxgi_device->GetAdapter(adapter.put()))) {
        DXGI_ADAPTER_DESC information{};
        if (SUCCEEDED(adapter->GetDesc(&information))) next->adapter = utf8(information.Description);
        ComPtr<IDXGIFactory> factory;
        if (SUCCEEDED(adapter->GetParent(__uuidof(IDXGIFactory),
                  reinterpret_cast<void**>(factory.put())))) {
            factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        }
    }
    if (next->adapter.empty()) next->adapter = next->warp ? "D3D11 WARP" : "D3D11 hardware";
    if (!next->make_color_target(error) ||
        !next->make_depth_target(next->width,next->height,next->depth,next->depth_view,error) ||
        !next->make_pipeline(error)) return false;
    state_ = std::move(next);
    return true;
}

bool RendererD3D11::resize(std::uint32_t width, std::uint32_t height, std::string& error) {
    error.clear();
    auto& s = *state_;
    if (!s.device) { error = "Renderer is not initialized"; return false; }
    if (!width || !height) { s.suspended = true; s.frame_open = false; return true; }
    const std::uint32_t limit = s.feature >= D3D_FEATURE_LEVEL_11_0 ? 16384u : 8192u;
    if (width > limit || height > limit) { error = "Window size exceeds D3D feature-level limit"; return false; }
    if (s.width == width && s.height == height) {
        if (!s.target && !s.make_color_target(error)) return false;
        s.suspended = false;
        return true;
    }

    // A depth allocation failure must leave the current swap chain intact.
    ComPtr<ID3D11Texture2D> next_depth;
    ComPtr<ID3D11DepthStencilView> next_depth_view;
    if (!s.make_depth_target(width,height,next_depth,next_depth_view,error)) return false;

    s.frame_open = false;
    s.context->OMSetRenderTargets(0, nullptr, nullptr);
    s.target.reset();
    const HRESULT result = s.swap_chain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(result)) {
        error = hresult_error("ResizeBuffers", result, s.device.get());
        std::string restore_error;
        if (!s.make_color_target(restore_error)) error += "; restoring the previous target: " + restore_error;
        return false;
    }
    s.width = width;
    s.height = height;
    s.depth = std::move(next_depth);
    s.depth_view = std::move(next_depth_view);
    s.readback.reset();
    if (!s.make_color_target(error)) return false;
    s.suspended = false;
    return true;
}

bool RendererD3D11::device_healthy() const noexcept {
    return state_->device && state_->device->GetDeviceRemovedReason() == S_OK;
}

NativeSdkPadWindow* RendererD3D11::source_pad_transport()noexcept{
    return state_&&state_->source_pad.snapshot().initialized?&state_->source_pad:nullptr;
}
bool RendererD3D11::boot_source_pad_transport(const std::filesystem::path& gam,std::string& error){
    if(!state_||!state_->source_sdk.snapshot().prefix_ready||!device_healthy()){
        error="Pad transport requires the actual initialized native device";return false;
    }
    if(state_->source_pad.snapshot().initialized){
        if(state_->source_pad.snapshot().device!=state_->source_sdk.snapshot().device_identity){error="Pad transport belongs to another native device";return false;}
        error.clear();return true;
    }
    return state_->source_pad.start(gam,state_->source_sdk.snapshot().device_identity,error);
}
bool RendererD3D11::boot_source_graphics_sdk(const std::filesystem::path& gam,std::string& error){
    auto& s=*state_;error.clear();
    if(!s.device||!s.context||!s.target||s.frame_open||!s.meshes.empty()||s.source_sdk.snapshot().prefix_ready||s.source_surface){error="Graphics SDK cold boot requires this fresh renderer before its first scene/frame";return false;}
    NativeGraphicsSdkPrefixProfile profile;if(!prepare_native_graphics_sdk_prefix(gam,profile,error))return false;
    NativePresentationClockProfile timeProfile;if(!prepare_native_presentation_clock(gam,timeProfile,error))return false;
    NativeLoadingProcessProfile loadingProfile;if(!prepare_native_loading_process(gam,loadingProfile,error))return false;
    NativeLoadingCallbackProfile callbackProfile;if(!prepare_native_loading_callback(gam,callbackProfile,error))return false;
    std::uint64_t registrationNs=0;if(!s.presentation_time->read_nanoseconds(registrationNs,error))return false;
    // A real native RGBA target proves the source family's required capacity.
    // No initial pixels are supplied or declared known. Original ClearImage
    // belongs to the still-pending startup continuation,not ResetGraph3.
    D3D11_TEXTURE2D_DESC desc{};desc.Width=profile.width();desc.Height=profile.height();desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> surface;auto hr=s.device->CreateTexture2D(&desc,nullptr,surface.put());
    if(FAILED(hr)){error=hresult_error("Create source graphics surface",hr,s.device.get());return false;}
    ComPtr<ID3D11RenderTargetView> target;hr=s.device->CreateRenderTargetView(surface.get(),nullptr,target.put());
    if(FAILED(hr)){error=hresult_error("Create source graphics target",hr,s.device.get());return false;}
    ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;
    hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create graphics SDK reset fence",hr,s.device.get());return false;}
    // Native replacement for fresh GPU queue/reset/callback/cache platform
    // seams:retire device work and discard bindings. The next begin_frame
    // rebinds the PC compositor. No PS1 IRQ/DMA register acknowledgement.
    s.context->ClearState();s.context->End(fence.get());s.context->Flush();
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    for(;;){hr=s.context->GetData(fence.get(),nullptr,0,0);if(hr==S_OK)break;
        if(FAILED(hr)){error=hresult_error("Complete graphics SDK reset",hr,s.device.get());return false;}
        if(std::chrono::steady_clock::now()>=deadline){error="Graphics SDK reset GPU fence timed out";return false;}
        std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(s.device->GetDeviceRemovedReason()!=S_OK){error="Graphics SDK reset lost its native device";return false;}
    D3D11_TEXTURE2D_DESC actual{};surface->GetDesc(&actual);
    const auto identity=reserve_tpsx_identity();if(!identity){error="Graphics SDK device identity exhausted";return false;}
    NativeGraphicsSdkDeviceReceipt receipt;receipt.device_identity=identity;receipt.fence_sequence=1;receipt.surface_width=actual.Width;receipt.surface_height=actual.Height;receipt.fresh_device=receipt.queue_empty=receipt.gpu_completed=true;
    OwnedNativePresentationClock timeOwner;if(!initialize_native_presentation_clock(timeProfile,identity,registrationNs,timeOwner,error))return false;
    if(!initialize_native_graphics_sdk_prefix(profile,receipt,s.source_sdk,error))return false;
    NativeLoadingProcessSnapshot loading;loading.initialized=loading.gate_known=loading.toggle_known=loading.progress_known=true;
    loading.device=identity;loading.clock_epoch=registrationNs;loading.revision=1;loading.toggle_78a60=loadingProfile.initial_toggle_;
    loading.native_loading_callbacks_enabled=std::getenv("HP1_SOURCE_LOADING_GPU")&&std::string(std::getenv("HP1_SOURCE_LOADING_GPU"))=="1";s.loading_callback_profile=callbackProfile;
    loading.ordering_inputs_known=true;loading.ordering_inputs_revision=1; // actual same CRT zeroes7C78C/7915C/7C7E0
    loading.toggle_writer=0x78a60;loading.gate_writer=loading.progress_writer=0x5b2e0;s.loading_process.state_=loading;
    s.loading_backdrop.initialized=true;s.loading_backdrop.device=identity;s.loading_backdrop.revision=1; // same CRT79444/79450 zero
    s.presentation_profile=timeProfile;s.presentation_clock=std::move(timeOwner);s.source_surface=std::move(surface);s.source_surface_target=std::move(target);return true;
}
const NativePresentationClockSnapshot* RendererD3D11::source_presentation_clock()const noexcept{return state_&&state_->presentation_clock.snapshot().initialized&&device_healthy()?&state_->presentation_clock.snapshot():nullptr;}
bool RendererD3D11::sample_source_presentation_clock(NativePresentationClockSnapshot& out,std::string& error){
    if(!state_||!device_healthy()||!state_->presentation_clock.snapshot().initialized){error="Native presentation clock unavailable";return false;}
    auto& s=*state_;std::uint64_t now=0;if(!s.presentation_time->read_nanoseconds(now,error)||!sample_native_presentation_clock(s.presentation_profile,s.source_sdk.snapshot().device_identity,now,s.presentation_clock,error))return false;
    NativeLoadingProcessSnapshot loading;
    const auto& process=s.loading_process.snapshot();
    if(process.native_loading_callbacks_enabled&&process.gate_known&&process.gate_79190){
        // Delivery is deferred until the completed native producer renews its
        // actual resource borrow. The sole clock prefix has already run.
        if(process.clock_callbacks>s.presentation_clock.snapshot().callbacks){error="Loading IRQ clock moved backwards";return false;}
        loading=process;
    }else if(!plan_native_loading_process_clock(process,s.presentation_clock.snapshot(),loading,error))return false;
    s.loading_process.state_=loading;out=s.presentation_clock.snapshot();error.clear();return true;
}
NativeLoadingProcessSnapshot RendererD3D11::source_loading_process()const{
    auto result=state_?state_->loading_process.snapshot():NativeLoadingProcessSnapshot{};
    if(state_&&result.native_loading_callbacks_enabled){const auto count=state_->presentation_clock.snapshot().callbacks;result.pending_IRQ_opportunities=count>=result.clock_callbacks?count-result.clock_callbacks:0;result.IRQ_history_completed&=result.pending_IRQ_opportunities==0;}
    return result;
}
NativeLoadingDisplaySnapshot RendererD3D11::source_loading_display()const{
    auto result=state_?state_->loading_display:NativeLoadingDisplaySnapshot{};
    result.current=state_&&device_healthy()&&result.published&&result.device==state_->source_sdk.snapshot().device_identity&&result.fence==state_->source_sdk.snapshot().fence_sequence&&state_->source_ordering.snapshot().loading_binding&&state_->loading_scene_lease.current();return result;
}
NativeLoadingBackdropSnapshot RendererD3D11::source_loading_backdrop()const{return state_?state_->loading_backdrop:NativeLoadingBackdropSnapshot{};}
NativeLoadingCallerSnapshot RendererD3D11::source_loading_caller()const{return state_?state_->loading_caller:NativeLoadingCallerSnapshot{};}
bool RendererD3D11::prepare_source_mode3_loading_caller(const std::filesystem::path& gam,NativeFrontEnd& front,std::string& error){
    if(front.next_mode!=3){error="Mode3 caller prefix needs actual front-end exit";return false;}
    NativeSceneEntryOrderProfile source;ModeProgressionProfile progression;NativeSceneReuseProfile reuse;NativeMode3LoadingPrelude prelude;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_mode_progression(gam,progression,error)||
       !prepare_native_scene_reuse(gam,reuse,error)||!plan_native_mode3_loading_prelude(source,progression,reuse,front.progress,
        front.mode_state,front.globals.known_78adc,front.globals.mode_78adc,prelude,error))return false;
    NativeLoadingCallerSnapshot next;if(!prepare_source_mode3_loading_caller_impl(gam,prelude,next,error))return false;
    front.mode_state=prelude.progression.state;front.loading_caller=next;error.clear();return true;
}
bool RendererD3D11::prepare_source_mode3_loading_caller_impl(const std::filesystem::path& gam,const NativeMode3LoadingPrelude& prelude,NativeLoadingCallerSnapshot& out,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_process.snapshot().native_loading_callbacks_enabled||!prelude.known||
       !prelude.progression.returned||(state_->loading_caller.prefix_prepared&&!state_->loading_caller.completed)||
       state_->loading_caller.serial==UINT64_MAX||!state_->loading_backdrop.title_initialized){error="Mode3 caller prefix needs fresh actual title/process/prelude owner";return false;}
    const auto& process=state_->loading_process.snapshot();
    if(!process.gate_known||process.gate_79190||process.pending_IRQ_opportunities||!process.IRQ_history_completed){error="Caller prefix requires prior loading history complete";return false;}
    NativeLoadingCallerSnapshot next;next.prefix_prepared=true;next.serial=state_->loading_caller.serial+1;next.device=process.device;
    next.archive_before=process.archives;next.backdrop_before=state_->loading_backdrop.revision;next.prelude=prelude;next.last_pc=0x265ec;
    NativeSceneEntryOrderProfile source;NativeSceneReuseProfile reuse;
    NativeSceneCallerStep control;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_native_scene_reuse(gam,reuse,error)||
       !prepare_native_mode3_caller_control(source,reuse,prelude,next.serial,control,error))return false;
    try{next.control=std::make_shared<const NativeSceneCallerStep>(std::move(control));}
    catch(const std::exception& e){error=e.what();return false;}
    next.control_prefix_connected=true;next.last_pc=next.control->call->pc;
    state_->loading_caller=next;out=next;
    std::printf("SOURCE_LOADING_CALLER_PRELUDE serial=%llu raw77848=%u raw7784A=%u source16D58_before_backdrop=1\n",
        static_cast<unsigned long long>(next.serial),prelude.raw_77848,prelude.raw_7784a);error.clear();return true;
}
bool RendererD3D11::prepare_source_title_loading_caller(const std::filesystem::path& gam,const NativeTitleLoadingPrelude& prelude,
    const NativeSceneLoadPreludeReceipt& receipt,const NativeSceneReuseState& loaded,std::uint64_t owner,std::uint64_t request,
    NativeLoadingCallerSnapshot& out,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||state_->source_pending_frame||!owner||!request||!receipt.known||
       !receipt.sequence||receipt.next_source_pc!=0x26608||prelude.scene.raw_77848!=receipt.raw_77848||prelude.scene.raw_7784a!=receipt.raw_7784a||
       !state_->loading_process.snapshot().native_loading_callbacks_enabled||!state_->loading_backdrop.title_initialized||
       (state_->loading_caller.prefix_prepared&&!state_->loading_caller.completed)||state_->loading_caller.serial==UINT64_MAX||
       state_->source_ordering.snapshot().loading_binding||state_->source_ordering.snapshot().scene_owner!=owner){
        error="Title loading prefix needs actual privately owned16D58/UI/process boundary";return false;
    }
    NativePresentationClockSnapshot clock;if(!sample_source_presentation_clock(clock,error))return false;
    const auto& process=state_->loading_process.snapshot();
    if(!process.gate_known||process.gate_79190||process.pending_IRQ_opportunities||!process.IRQ_history_completed){error="Title loading prefix requires completed prior loading history";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneReuseProfile reuse;NativeSceneCallerStep control;NativeLoadingProcessSnapshot cleared;
    const auto serial=state_->loading_caller.serial+1;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_native_scene_reuse(gam,reuse,error)||
       !prepare_native_title_loading_control(source,reuse,prelude,loaded,serial,control,error)||
       !plan_native_loading_caller_clear(source,process,control.writes[0].pc,cleared,error))return false;
    NativeLoadingCallerSnapshot next;next.prefix_prepared=next.prefix_returned=next.retained_world=next.control_prefix_connected=true;
    next.serial=serial;next.device=process.device;next.archive_before=process.archives;
    next.retained_owner=owner;next.request_sequence=request;next.prelude_sequence=receipt.sequence;next.prelude=prelude.scene;
    next.title_policy_known=prelude.picture_policy_known;next.title_policy_7944c=prelude.picture_policy_7944c;
    next.backdrop_before=next.backdrop_after=state_->loading_backdrop.revision;next.word_77618=0;next.last_pc=0x26634;
    try{next.control=std::make_shared<const NativeSceneCallerStep>(std::move(control));}
    catch(const std::exception& ex){error=ex.what();return false;}
    state_->loading_process.state_=cleared;state_->loading_caller=next;out=next;
    std::printf("SOURCE_TITLE_LOADING_CALLER serial=%llu mode=2 policy7944C=%u first26084=0 loading26120=0 second26084_fresh=1 pc=26608 gate=0 pc2=26610 word77618=0 awaiting=17754 raw77848=%u raw7784A=%u no_mode3_halfword_stores=1\n",
        static_cast<unsigned long long>(serial),prelude.picture_policy_7944c,prelude.scene.raw_77848,prelude.scene.raw_7784a);
    error.clear();return true;
}
bool RendererD3D11::prepare_source_world_loading_caller(const std::filesystem::path& gam,const NativeMode3LoadingPrelude& prelude,const NativeSceneLoadPreludeReceipt& receipt,
    std::uint64_t owner,std::uint64_t request,NativeLoadingCallerSnapshot& out,std::string& error){
    if(!owner||!request||!receipt.known||!receipt.sequence||receipt.next_source_pc!=0x265ec||
       prelude.raw_77848!=receipt.raw_77848||prelude.raw_7784a!=receipt.raw_7784a){error="World loading prefix lacks actual16D58/request/halfword provenance";return false;}
    NativeLoadingCallerSnapshot next;if(!prepare_source_mode3_loading_caller_impl(gam,prelude,next,error))return false;
    next.retained_world=true;next.retained_owner=owner;next.request_sequence=request;next.prelude_sequence=receipt.sequence;
    state_->loading_caller=next;out=next;error.clear();return true;
}
bool RendererD3D11::finish_source_loading_caller_prefix(const std::filesystem::path& gam,NativeLoadingCallerSnapshot& receipt,std::string& error){
    if(!state_||!device_healthy()){error="Loading prefix renderer unavailable";return false;}
    auto caller=state_->loading_caller;const auto& backdrop=state_->loading_backdrop;
    if(!caller.prefix_prepared||caller.prefix_returned||caller.completed||caller.serial!=receipt.serial||caller.device!=receipt.device||
       !caller.control_prefix_connected||!receipt.control_prefix_connected||!caller.control||!receipt.control||caller.control->cursor.invocation!=caller.serial||
       receipt.control->cursor.invocation!=caller.serial||receipt.control->cursor.serial!=caller.control->cursor.serial||
       !backdrop.published||backdrop.revision!=caller.backdrop_before+1||state_->loading_process.snapshot().archives!=caller.archive_before){
        error="Loading26608 requires actual first26084/26120 return before new archive";return false;}
    NativePresentationClockSnapshot clock;if(!sample_source_presentation_clock(clock,error))return false;
    NativeSceneEntryOrderProfile source;NativeLoadingProcessSnapshot after;NativeSceneReuseProfile reuse;NativeSceneCallerStep control;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_native_scene_reuse(gam,reuse,error)||
       !resume_native_mode3_caller_picture(source,reuse,caller.prelude,*caller.control,control,error)||
       !plan_native_loading_caller_clear(source,state_->loading_process.snapshot(),control.writes[0].pc,after,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(control));}
    catch(const std::exception& e){error=e.what();return false;}
    caller.word_77618=0;caller.last_pc=0x26634;caller.backdrop_after=backdrop.revision;caller.prefix_returned=true;
    state_->loading_process.state_=after;state_->loading_caller=caller;receipt=caller;
    std::printf("SOURCE_LOADING_CALLER_PREFIX serial=%llu pc=26608 gate=0 pc2=26610 word77618=0 second26084_fresh=1 control_invocation=%llu control_child=%llu awaiting=17754 no_repeated16D58=1\n",static_cast<unsigned long long>(caller.serial),static_cast<unsigned long long>(caller.control->cursor.invocation),static_cast<unsigned long long>(caller.control->cursor.serial));error.clear();return true;
}
bool RendererD3D11::accept_source_title_loader_return(const std::filesystem::path& gam,OwnedFrontEndHeap& heap,
    const SceneFinishSnapshot& finished,const OwnedDpsxLoadPrefix& scene,const OwnedTpsxLoadPrefix& texture,
    const OwnedFinuLoadPrefix& font,std::uint32_t sceneOwner,const std::array<std::uint32_t,4>& target,
    std::uint64_t sequence,std::string& error){
    if(!state_||!device_healthy()||!sceneOwner||state_->source_pending_frame){error="Title loader return needs current completed resources";return false;}
    auto caller=state_->loading_caller;const auto loading=source_loading_process();
    if(!caller.prefix_returned||caller.completed||!caller.retained_world||!caller.control_prefix_connected||
       caller.control_loader_connected||caller.postloader_heap_return_ready||!caller.control||
       caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||
       caller.prelude.target!=target||caller.archive_before==UINT64_MAX||loading.archives!=caller.archive_before+1||
       !loading.gate_known||loading.gate_79190||loading.pending_IRQ_opportunities||!loading.IRQ_history_completed||
       state_->loading_scene_lease.current()||!finished.known||!finished.returned||finished.mode!=2||
       finished.source_return!=0x19410||finished.next_source_address||!scene.snapshot().known||!scene.snapshot().map.present||
       finished.return_value!=scene.snapshot().base+scene.snapshot().map.header||texture.snapshot().input_mode!=2||
       !font.snapshot().handler_returned||!tpsx_image_matches(texture.snapshot().gpu_image,texture.snapshot().image)||
       sequence<=finished.sequence||sequence<=heap.snapshot().last_sequence){
        error="Title loader return requires actual mode2/policy0 WAD and inactive loading history";return false;
    }
    for(const auto& w:font.snapshot().writes)if(w.pc==0x17e3c||w.pc==0x17e44||w.pc==0x17e48){error="Policy0 title must not fabricate FINU loading-enable writes";return false;}
    NativeSceneEntryOrderProfile source;FrontEndHeapProfile heapSource;NativeSceneCallerStep control;
    auto staged=heap;FrontEndHeapCall call;call.observed=true;call.source_address=0x10804;
    call.generation=heap.snapshot().generation;call.sequence=sequence;FrontEndHeapResult result;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_front_end_heap(gam,heapSource,error)||
       !resume_native_mode3_caller_loader(source,caller.prelude,*caller.control,finished.return_value,control,error)||
       !execute_front_end_heap(heapSource,call,staged,result,error))return false;
    if(result.value!=heap.snapshot().frontier||staged.snapshot().frontier!=heap.snapshot().frontier){error="Title10804 changed the actual frontier";return false;}
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(control));}
    catch(const std::exception& ex){error=ex.what();return false;}
    caller.control_loader_connected=true;caller.loaded_map=finished.return_value;caller.title_scene_owner=sceneOwner;
    caller.postloader_heap_return_ready=true;caller.postloader_heap_return=result.value;caller.postloader_heap_sequence=sequence;caller.last_pc=0x26660;
    heap=std::move(staged);state_->loading_caller=caller;
    std::printf("SOURCE_TITLE_LOADER_RETURN serial=%llu scene=%u mode=2 policy7944C=0 map=%u heap_return=%u heap_sequence=%llu actual10804=1 loading_IRQ_borrow=0 awaiting=10804_entry_reset\n",
        static_cast<unsigned long long>(caller.serial),sceneOwner,caller.loaded_map,caller.postloader_heap_return,static_cast<unsigned long long>(sequence));
    error.clear();return true;
}
bool RendererD3D11::accept_source_loading_scene_return(const std::filesystem::path& gam,OwnedFrontEndHeap& heap,
    const SceneFinishSnapshot& finished,const std::array<std::uint32_t,4>& target,std::uint64_t sequence,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_scene_lease.current()){
        error="Caller17754 return requires current loading resources";return false;}
    auto caller=state_->loading_caller;const auto lease=state_->loading_scene_lease;
    const auto resources=lease.state_.lock();const auto loading=lease.snapshot();
    if(!resources||resources->heap!=&heap||!resources->scene||!caller.prefix_returned||caller.completed||
       caller.control_loader_connected||caller.postloader_heap_return_ready||!caller.control_prefix_connected||!caller.control||
       caller.control->cursor.invocation!=caller.serial||caller.prelude.target!=target||
       caller.archive_before==UINT64_MAX||loading.process_archive!=caller.archive_before+1||
       state_->loading_process.snapshot().archives!=loading.process_archive||loading.device!=caller.device||
       !loading.loader_returned||loading.post_entry_phase||loading.revision==UINT64_MAX||
       !finished.returned||finished.mode!=3||finished.source_return!=0x19410||finished.next_source_address||
       finished.return_value!=(resources->scene->snapshot().map.present?resources->scene->snapshot().base+resources->scene->snapshot().map.header:0)||
       sequence<=finished.sequence||sequence<=heap.snapshot().last_sequence){
        error="Caller17754 return has foreign/repeated loader,heap,target or archive";return false;}
    NativeSceneEntryOrderProfile source;FrontEndHeapProfile heapProfile;NativeSceneCallerStep control;
    auto staged=heap;FrontEndHeapCall call;call.observed=true;call.source_address=0x10804;
    call.generation=heap.snapshot().generation;call.sequence=sequence;FrontEndHeapResult returned;
    if(!prepare_native_scene_entry_order(gam,source,error)||!prepare_front_end_heap(gam,heapProfile,error)||
       !resume_native_mode3_caller_loader(source,caller.prelude,*caller.control,finished.return_value,control,error)||
       !execute_front_end_heap(heapProfile,call,staged,returned,error))return false;
    if(returned.value!=heap.snapshot().frontier||staged.snapshot().frontier!=heap.snapshot().frontier){
        error="Postloader10804 changed the actual heap frontier";return false;}
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(control));}
    catch(const std::exception& e){error=e.what();return false;}
    caller.control_loader_connected=true;caller.loaded_map=finished.return_value;
    caller.postloader_heap_return_ready=true;caller.postloader_heap_return=returned.value;
    caller.postloader_heap_sequence=sequence;caller.last_pc=0x26668;
    // Getter changes only its heap operation epoch. Renew this SAME capability;
    // do not replay the loader observation or create a callback opportunity.
    auto next=loading;++next.revision;next.heap_sequence=sequence;next.current=false;
    NativeLoadingSceneLease renewed=lease;renewed.revision_=next.revision;
    heap=std::move(staged);resources->snapshot=next;state_->loading_scene_lease=renewed;
    state_->loading_scene_trace.last=next;state_->loading_caller=caller;
    std::printf("SOURCE_LOADING_CALLER_LOADER serial=%llu map=%u heap_return=%u heap_sequence=%llu control_child=%llu awaiting=10804 heap_return_ready=1 boot_boundary_reused=0 bootstrap_acknowledged=0\n",
        static_cast<unsigned long long>(caller.serial),caller.loaded_map,caller.postloader_heap_return,
        static_cast<unsigned long long>(sequence),static_cast<unsigned long long>(caller.control->cursor.serial));
    error.clear();return true;
}
bool RendererD3D11::accept_source_title_heap_return(const std::filesystem::path& gam,const NativeLoadingCallerSnapshot& receipt,
    const OwnedFrontEndHeap& heap,std::uint32_t scene,std::uint64_t process,std::string& error){
    if(!state_||!device_healthy()||!process||!scene||state_->loading_scene_lease.current()){
        error="Title heap return needs actual inactive loading owner";return false;
    }
    auto caller=state_->loading_caller;const auto loading=source_loading_process();
    if(caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||caller.title_scene_owner!=scene||
       caller.completed||!caller.control_loader_connected||!caller.postloader_heap_return_ready||caller.control_heap_connected||
       !caller.control||receipt.control!=caller.control||receipt.serial!=caller.serial||caller.archive_before==UINT64_MAX||
       loading.archives!=caller.archive_before+1||!loading.gate_known||loading.gate_79190||loading.pending_IRQ_opportunities||!loading.IRQ_history_completed||
       heap.snapshot().last_sequence!=caller.postloader_heap_sequence||heap.snapshot().frontier!=caller.postloader_heap_return){
        error="Title10804 return is stale,foreign,already consumed or loading-active";return false;
    }
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep next;
    if(!prepare_native_scene_entry_order(gam,source,error)||
       !resume_native_mode3_caller_heap(source,*caller.control,caller.loaded_map,caller.postloader_heap_return,next,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(next));}
    catch(const std::exception& ex){error=ex.what();return false;}
    caller.postloader_heap_return_ready=false;caller.control_heap_connected=true;caller.saved_scene_heap_7760c=caller.postloader_heap_return;
    caller.screen_effects_process=process;caller.last_pc=0x26680;state_->loading_caller=caller;
    std::printf("SOURCE_TITLE_HEAP_RETURN serial=%llu scene=%u process=%llu saved_heap=%u actual10804_adopted=1 cooldown=0 getter_replayed=0 loading_IRQ_borrow=0\n",
        static_cast<unsigned long long>(caller.serial),scene,static_cast<unsigned long long>(process),caller.saved_scene_heap_7760c);
    error.clear();return true;
}
bool RendererD3D11::accept_source_title_entry_return(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    unsigned phase,std::string& error){
    if(!state_||!device_healthy()||(phase!=1&&phase!=2)||state_->loading_scene_lease.current()){
        error="Title child return needs actual inactive loading context";return false;
    }
    auto caller=state_->loading_caller;const auto loading=source_loading_process();const auto* finish=world.finished();const auto* scene=world.scene();
    if(!finish||!finish->returned||finish->mode!=2||!scene||!scene->map.present||world.scene_reference_owner()!=caller.title_scene_owner||
       caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||!caller.control_heap_connected||
       caller.completed||!caller.control||!caller.control->call||caller.archive_before==UINT64_MAX||loading.archives!=caller.archive_before+1||
       !loading.gate_known||loading.gate_79190||loading.pending_IRQ_opportunities||!loading.IRQ_history_completed||
       (phase==1?caller.bootstrap_return_sequence!=0:(!caller.bootstrap_return_sequence||caller.setup_return_sequence))){
        error="Title child return has foreign,stale,active or unordered resources";return false;
    }
    NativeSceneCallerInputs in;in.map=scene->base+scene->map.header;
    for(const auto& w:scene->writes)if(w.coordinate==0x78ae8&&w.width==4)in.terrain=w.value;
    const auto call=*caller.control->call;std::uint64_t producer=0;
    if(phase==1){
        const auto* returned=world.actor_bootstrap_return();const auto* pass=world.static_actor_pass();
        if(!returned||!returned->returned||returned->source_return!=0x36ebc||returned->sequence<=caller.postloader_heap_sequence||
           !pass||!pass->known||pass->pending||pass->next_source_address!=0x36cb8||call.operation!=NativeSceneCallerOperation::Bootstrap||
           call.pc!=0x26688||call.arguments[0]!=*in.map){error="Title actor return lacks actual36EBC/current36CDC child";return false;}
        producer=returned->sequence;
    }else{
        const auto* setup=world.source_visibility();const auto* camera=world.source_camera_reset();
        if(!setup||!setup->source_setup_returned||setup->setup_return_pc!=0x1bcb4||setup->sequence<=caller.bootstrap_return_sequence||
           !camera||!camera->returned||camera->scene!=caller.title_scene_owner||camera->process!=caller.screen_effects_process||
           camera->source_return!=0x240cc||camera->sequence<=setup->sequence||camera->result.return_value!=0x1000||
           call.operation!=NativeSceneCallerOperation::SetupMap||call.pc!=0x266a0||call.arguments[0]!=*in.map||
           !in.terrain||call.arguments[1]!=*in.terrain){error="Title setup/camera return lacks actual1B5A0/2408C child order";return false;}
        producer=setup->sequence;
    }
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep next;
    if(!prepare_native_scene_entry_order(gam,source,error)||!advance_native_scene_entry_caller(source,caller.control->cursor,in,
        NativeSceneCallerReturn{call.operation,call.serial,call.pc,{},call.invocation},next,error))return false;
    if(phase==2){
        const auto* camera=world.source_camera_reset();
        if(!next.call||next.call->operation!=NativeSceneCallerOperation::ResetRotation||next.call->pc!=0x266b0){error="Title setup did not select actual2408C";return false;}
        const auto c=*next.call;NativeSceneCallerStep rotated;
        if(!advance_native_scene_entry_caller(source,next.cursor,in,NativeSceneCallerReturn{c.operation,c.serial,c.pc,camera->result.return_value,c.invocation},rotated,error))return false;
        next=std::move(rotated);caller.control_camera_connected=true;caller.camera_return_sequence=camera->sequence;
    }
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(next));}
    catch(const std::exception& ex){error=ex.what();return false;}
    if(phase==1)caller.bootstrap_return_sequence=producer;else caller.setup_return_sequence=producer;
    caller.last_pc=phase==1?0x26690:0x266b8;state_->loading_caller=caller;
    std::printf("SOURCE_TITLE_ENTRY_RETURN serial=%llu scene=%u phase=%u producer=%llu camera=%llu awaiting=%X loading_IRQ_borrow=0 child_replayed=0\n",
        static_cast<unsigned long long>(caller.serial),caller.title_scene_owner,phase,static_cast<unsigned long long>(producer),
        static_cast<unsigned long long>(caller.camera_return_sequence),caller.control->call?caller.control->call->target:0);
    error.clear();return true;
}
bool RendererD3D11::finish_source_title_loading_caller(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    std::uint32_t flags,std::string& error){
    if(!state_||!device_healthy()||state_->loading_scene_lease.current()||source_game_frame_pending()){
        error="Title264F4 return needs inactive loading and no pending frame";return false;}
    auto caller=state_->loading_caller;const auto loading=source_loading_process();const auto* entry=world.source_entry_order();
    const auto* finish=world.finished();const auto* camera=world.source_camera_reset();
    if(!finish||!finish->returned||finish->mode!=2||!entry||!camera||!camera->returned||caller.completed||
       !caller.prefix_returned||!caller.control_camera_connected||!caller.control||
       caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||
       world.scene_reference_owner()!=caller.title_scene_owner||entry->scene!=caller.title_scene_owner||
       entry->process!=caller.screen_effects_process||entry->save_sequence<=caller.camera_return_sequence||
       camera->sequence!=caller.camera_return_sequence||caller.archive_before==UINT64_MAX||loading.archives!=caller.archive_before+1||
       !loading.gate_known||loading.gate_79190||!loading.IRQ_history_completed||loading.pending_IRQ_opportunities||
       !entry->tail_prepared||entry->allocations_after_tail||entry->original_caller_complete){
        error="Title264F4 return lacks actual mode2 scene/camera/entry provenance";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep completed;NativeLoadingProcessSnapshot after;
    if(!prepare_native_scene_entry_order(gam,source,error)||
       !resume_native_mode3_caller_tail(source,*caller.control,*entry,flags,completed,error)||
       !plan_native_loading_caller_clear(source,loading,completed.writes.back().pc,after,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(completed));}
    catch(const std::exception& ex){error=ex.what();return false;}
    caller.completed=true;caller.control_tail_connected=true;caller.last_pc=0x26724;
    state_->loading_process.state_=after;state_->loading_caller=caller;
    std::printf("SOURCE_TITLE_CALLER_RETURN serial=%llu scene=%u process=%llu save=%llu input=%llu HUD=%llu light=%llu fade=%llu pc=26720 gate=0 actual_tail_returns=5 child_replayed=0 loading_IRQ_borrow=0 Main_callback_ack=0\n",
        static_cast<unsigned long long>(caller.serial),caller.title_scene_owner,static_cast<unsigned long long>(entry->process),
        static_cast<unsigned long long>(entry->save_sequence),static_cast<unsigned long long>(entry->input_sequence),
        static_cast<unsigned long long>(entry->hud_sequence),static_cast<unsigned long long>(entry->light_sequence),static_cast<unsigned long long>(entry->fade_sequence));
    error.clear();return true;
}
bool RendererD3D11::accept_source_loading_heap_return(const std::filesystem::path& gam,const NativeLoadingCallerSnapshot& receipt,
    const OwnedFrontEndHeap& heap,std::uint64_t process,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_scene_lease.current()){
        error="Caller10804 result requires current loading heap";return false;}
    auto caller=state_->loading_caller;const auto resources=state_->loading_scene_lease.state_.lock();
    if(!resources||resources->heap!=&heap||resources->snapshot.post_entry_phase||!process||caller.completed||
       !caller.control_loader_connected||!caller.postloader_heap_return_ready||caller.control_heap_connected||
       receipt.control!=caller.control||receipt.serial!=caller.serial||!caller.control||
       heap.snapshot().last_sequence!=caller.postloader_heap_sequence||heap.snapshot().frontier!=caller.postloader_heap_return){
        error="Caller10804 result is stale,foreign,consumed or after bootstrap";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep next;
    if(!prepare_native_scene_entry_order(gam,source,error)||
       !resume_native_mode3_caller_heap(source,*caller.control,caller.loaded_map,caller.postloader_heap_return,next,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(next));}
    catch(const std::exception& ex){error=ex.what();return false;}
    caller.postloader_heap_return_ready=false;caller.control_heap_connected=true;
    caller.saved_scene_heap_7760c=caller.postloader_heap_return;caller.screen_effects_process=process;caller.last_pc=0x26680;
    state_->loading_caller=caller;
    std::printf("SOURCE_LOADING_CALLER_HEAP serial=%llu saved_heap=%u process=%llu child=%llu cooldown=0 before_bootstrap=1 getter_replayed=0\n",
        static_cast<unsigned long long>(caller.serial),caller.saved_scene_heap_7760c,static_cast<unsigned long long>(process),static_cast<unsigned long long>(caller.control->cursor.serial));
    error.clear();return true;
}
bool RendererD3D11::accept_source_loading_entry_return(const std::filesystem::path& gam,const NativeLoadingCallerSnapshot& receipt,
    const NativeLoadingSceneLease& lease,unsigned phase,std::uint64_t producer,std::string& error){
    if(!state_||!device_healthy()||!lease.current()||(phase!=1&&phase!=2)){
        error="Caller entry return requires actual bootstrap/setup loading capability";return false;}
    auto caller=state_->loading_caller;const auto resources=lease.state_.lock();const auto loading=lease.snapshot();
    if(!resources||!resources->scene||!caller.control_heap_connected||caller.completed||!caller.control||!caller.control->call||
       receipt.control!=caller.control||receipt.serial!=caller.serial||loading.device!=caller.device||
       caller.archive_before==UINT64_MAX||loading.process_archive!=caller.archive_before+1||
       loading.post_entry_phase!=phase||loading.entry_producer_sequence!=producer||!producer||
       (phase==1?caller.bootstrap_return_sequence!=0:(!caller.bootstrap_return_sequence||caller.setup_return_sequence))){
        error="Caller bootstrap/setup return has foreign,repeated or unordered producer";return false;}
    const auto& scene=resources->scene->snapshot();
    if(!scene.map.present){error="Caller bootstrap/setup requires actual mapped scene";return false;}
    NativeSceneCallerInputs in;in.map=scene.base+scene.map.header;
    for(const auto& w:scene.writes)if(w.coordinate==0x78ae8&&w.width==4)in.terrain=w.value;
    const auto& call=*caller.control->call;
    const auto expected=phase==1?NativeSceneCallerOperation::Bootstrap:NativeSceneCallerOperation::SetupMap;
    if(call.operation!=expected||call.arguments[0]!=*in.map||
       (phase==2&&(!in.terrain||call.arguments[1]!=*in.terrain))){error="Actual entry child/map/terrain differs from suspended caller";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep next;
    if(!prepare_native_scene_entry_order(gam,source,error)||!advance_native_scene_entry_caller(source,caller.control->cursor,in,
       NativeSceneCallerReturn{call.operation,call.serial,call.pc,{},call.invocation},next,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(next));}
    catch(const std::exception& ex){error=ex.what();return false;}
    if(phase==1)caller.bootstrap_return_sequence=producer;else caller.setup_return_sequence=producer;
    caller.last_pc=phase==1?0x26690:0x266a8;state_->loading_caller=caller;
    std::printf("SOURCE_LOADING_CALLER_ENTRY serial=%llu phase=%u producer=%llu child=%llu awaiting=%X child_replayed=0\n",
        static_cast<unsigned long long>(caller.serial),phase,static_cast<unsigned long long>(producer),
        static_cast<unsigned long long>(caller.control->cursor.serial),caller.control->call?caller.control->call->target:0);
    error.clear();return true;
}
bool RendererD3D11::accept_source_loading_camera_return(const std::filesystem::path& gam,const NativeLoadingCallerSnapshot& receipt,
    const NativeSceneCameraResetReceipt& camera,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_scene_lease.current()){
        error="Caller2408C return requires current setup loading capability";return false;}
    auto caller=state_->loading_caller;const auto loading=state_->loading_scene_lease.snapshot();
    if(!caller.control_heap_connected||!caller.setup_return_sequence||caller.control_camera_connected||caller.completed||
       !caller.control||!caller.control->call||receipt.control!=caller.control||receipt.serial!=caller.serial||
       loading.post_entry_phase!=2||loading.entry_producer_sequence!=caller.setup_return_sequence||
       loading.device!=caller.device||caller.archive_before==UINT64_MAX||loading.process_archive!=caller.archive_before+1||
       !camera.returned||camera.source_return!=0x240cc||!camera.scene||camera.process!=caller.screen_effects_process||
       camera.sequence<=caller.setup_return_sequence||camera.result.return_value!=0x1000){
        error="Caller2408C return is foreign,repeated,partial or before actual setup";return false;}
    const auto& call=*caller.control->call;
    if(call.operation!=NativeSceneCallerOperation::ResetRotation||call.pc!=0x266b0){error="Camera return has no suspended2408C child";return false;}
    NativeSceneEntryOrderProfile source;NativeSceneCallerStep next;NativeSceneCallerInputs in;
    if(!prepare_native_scene_entry_order(gam,source,error)||!advance_native_scene_entry_caller(source,caller.control->cursor,in,
       NativeSceneCallerReturn{call.operation,call.serial,call.pc,camera.result.return_value,call.invocation},next,error))return false;
    try{caller.control=std::make_shared<const NativeSceneCallerStep>(std::move(next));}
    catch(const std::exception& ex){error=ex.what();return false;}
    caller.control_camera_connected=true;caller.camera_return_sequence=camera.sequence;caller.last_pc=0x266b8;
    state_->loading_caller=caller;
    std::printf("SOURCE_LOADING_CALLER_CAMERA serial=%llu process=%llu sequence=%llu child=%llu awaiting=34224 full2408C=1 child_replayed=0\n",
        static_cast<unsigned long long>(caller.serial),static_cast<unsigned long long>(camera.process),
        static_cast<unsigned long long>(camera.sequence),static_cast<unsigned long long>(caller.control->cursor.serial));
    error.clear();return true;
}
bool RendererD3D11::finish_source_loading_caller(const std::filesystem::path& gam,const NativeLoadingCallerSnapshot& receipt,
    const NativeLoadingSceneLease& lease,const NativeSceneEntryOrderReceipt& entry,std::uint32_t flags,std::string& error){
    if(!state_||!device_healthy()||!lease.current()){error="Loading26720 requires same live owner before temporary retirement";return false;}
    const auto caller=state_->loading_caller;const auto loading=lease.snapshot();
    if(!caller.prefix_returned||caller.completed||receipt.serial!=caller.serial||receipt.device!=caller.device||
       !caller.control_camera_connected||!caller.control||receipt.control!=caller.control||
       entry.process!=caller.screen_effects_process||entry.save_sequence<=caller.camera_return_sequence||
       caller.archive_before==UINT64_MAX||state_->loading_process.snapshot().archives!=caller.archive_before+1||
       loading.process_archive!=caller.archive_before+1||loading.post_entry_phase!=3||!loading.loader_returned||
       !entry.tail_prepared||entry.allocations_after_tail||entry.fade_sequence!=loading.entry_producer_sequence||
       !(entry.save_sequence<entry.input_sequence&&entry.input_sequence<entry.hud_sequence&&entry.hud_sequence<entry.light_sequence&&entry.light_sequence<entry.fade_sequence)){
        error="Loading26720 lacks actual same-prefix/archive/save/input/HUD/light/fade provenance";return false;}
    NativeSceneEntryOrderProfile source;NativeLoadingProcessSnapshot after;NativeSceneCallerStep completed;
    if(!prepare_native_scene_entry_order(gam,source,error)||
       !resume_native_mode3_caller_tail(source,*caller.control,entry,flags,completed,error))return false;
    auto done=caller;
    try{done.control=std::make_shared<const NativeSceneCallerStep>(std::move(completed));}
    catch(const std::exception& ex){error=ex.what();return false;}
    // All actual children already returned. Drain the finite observed batch,
    // then publish the26720 store emitted by this completed controller.
    if(!service_source_loading_callbacks(gam,error)||
       !plan_native_loading_caller_clear(source,state_->loading_process.snapshot(),done.control->writes.back().pc,after,error))return false;
    done.completed=true;done.control_tail_connected=true;done.last_pc=0x26724;
    const auto& sdk=state_->source_sdk.snapshot();const auto& display=state_->source_display;
    if(!state_->source_draw_failed&&!state_->source_pending_frame&&state_->source_scanout.output&&
       display.initialized&&display.device==after.device&&display.width==512&&display.height==256&&
       display.output_known_pixels==512*256&&display.fence<=sdk.fence_sequence){
        state_->loading_scanout_handoff={true,after.device,done.serial,after.archives,sdk.fence_sequence,display.fence,state_->source_scanout.output.get()};
    }else{error="Loading caller return lacks a completed owned scanout texture";return false;}
    state_->loading_process.state_=after;state_->loading_caller=done;retire_source_loading_scene();
    std::printf("SOURCE_LOADING_CALLER_RETURN serial=%llu pc=26720 gate=0 callbacks=%llu pending=0 ordinary_allocations_not_started=1 control_completed=1 child=%llu actual_tail_returns=5 child_replayed=0\n",
        static_cast<unsigned long long>(done.serial),static_cast<unsigned long long>(after.completed_loading_callbacks),
        static_cast<unsigned long long>(done.control->cursor.serial));error.clear();return true;
}
bool RendererD3D11::observe_source_loading_title_boot(const std::filesystem::path& gam,const NativeFrontEnd& front,std::string& error){
    NativeLoadingBackdropProfile profile;if(!prepare_native_loading_backdrop(gam,profile,error))return false;
    // native_front_end_open combines26398 with26458:the latter has already
    // consumed79458=1 and produced the initial80-tick title delay.
    if(!state_||!device_healthy()||!front.title||front.title_state.enters!=1||front.title_state.delay_1e5c!=0x50||front.next_mode||!state_->loading_backdrop.initialized||state_->loading_backdrop.revision==UINT64_MAX||state_->loading_backdrop.title_entries==UINT64_MAX){error="Loading picture init needs actual mode1/26458 title entry";return false;}
    // Gameplay GPU consumes the real 264F4 loading return before its first
    // 101B0 budget. Select its loading callback path here, while the initial
    // title still owns the inactive CRT gate and no archive has been opened.
    auto& loading=state_->loading_process.state_;
    if(!loading.native_loading_callbacks_enabled&&
       (!loading.initialized||loading.archives||loading.producer_writes||!loading.gate_known||
        loading.gate_79190||!loading.IRQ_history_completed)){
        error="Gameplay GPU needs loading callbacks before the first archive";return false;
    }
    auto next=state_->loading_backdrop;next.cycle_79444=next.override_79450=1;next.title_initialized=true;++next.revision;++next.title_entries;
    state_->loading_backdrop=std::move(next);loading.native_loading_callbacks_enabled=true;error.clear();return true;
}
bool RendererD3D11::plan_source_loading_backdrop(const std::filesystem::path& gam,const NativeFrontEnd& front,const SceneFinishSnapshot& previous,NativeLoadingBackdropPlan& out,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_backdrop.title_initialized||front.next_mode!=3||!front.globals.known_78adc||front.globals.mode_78adc==5||!state_->loading_process.snapshot().gate_known||state_->loading_process.snapshot().gate_79190){error="Loading backdrop needs qualified mode3 caller/title state and disabled IRQ";return false;}
    for(unsigned at:{1u,2u,3u,4u,5u})if(!front.progress.primary_known[at]){error="Loading backdrop actual target save key unavailable";return false;}
    const std::array<std::uint32_t,4> target{front.progress.primary[1],front.progress.primary[2],unsigned(front.progress.primary[4])|(unsigned(front.progress.primary[5])<<8),front.progress.primary[3]};
    return plan_source_loading_backdrop(gam,target,previous,out,error);
}
bool RendererD3D11::plan_source_loading_backdrop(const std::filesystem::path& gam,const std::array<std::uint32_t,4>& target,const SceneFinishSnapshot& previous,NativeLoadingBackdropPlan& out,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_backdrop.title_initialized||!state_->loading_process.snapshot().gate_known||state_->loading_process.snapshot().gate_79190){error="Loading backdrop needs actual title/process state and disabled IRQ";return false;}
    NativeLoadingBackdropProfile profile;if(!prepare_native_loading_backdrop(gam,profile,error))return false;
    NativeSceneReuseState keys;if(!capture_native_scene_reuse_keys(previous,keys,error))return false;
    NativeLoadingBackdropInput input;for(unsigned i=0;i<3;++i){input.loaded[i]=keys.loaded_keys[i];input.loaded_known[i]=keys.keys_known[i]==1;}
    input.target={target[0],target[1],target[2]};input.target_known.fill(true);
    input.cycle_79444=state_->loading_backdrop.cycle_79444;input.override_79450=state_->loading_backdrop.override_79450;input.cycle_known=input.override_known=true;
    NativeLoadingBackdropPlan plan;if(!plan_native_loading_backdrop(profile,input,plan,error))return false;plan.owner_device=state_->loading_backdrop.device;plan.owner_revision=state_->loading_backdrop.revision;out=std::move(plan);return true;
}
bool RendererD3D11::publish_source_loading_backdrop(const NativeLoadingBackdropPlan& plan,const std::vector<std::uint8_t>& bytes,std::string& error){
    if(!complete_source_draw_sync(error))return false;
    auto& s=*state_;
    if(!plan.known||plan.owner_device!=s.loading_backdrop.device||plan.owner_revision!=s.loading_backdrop.revision||bytes.size()!=0x3c000||s.loading_backdrop.revision==UINT64_MAX||s.loading_backdrop.loads==UINT64_MAX||s.source_sdk.snapshot().fence_sequence>UINT64_MAX-2||s.source_host_vblank_waits>UINT64_MAX-2){error="Loading IMG publication lacks current source selection/exact11700 payload";return false;}
    try{
        const auto& layout=s.source_layout.snapshot();if(!layout.initialized||!layout.layout.known.all()||!layout.display_index_known||layout.display_index>1){error="Loading IMG current draw-environment origins unknown";return false;}
        const auto half=[&](unsigned at){const auto o=at-NativeGraphicsLayoutState::base;return unsigned(layout.layout.bytes[o])|(unsigned(layout.layout.bytes[o+1])<<8);};
        const unsigned first=0x78c10+92*layout.display_index,second=0x78c10+92*(layout.display_index^1u);
        const unsigned x=half(first),y0=half(first+2),y1=half(second+2); //117DC replaces Y only;X stays first environment's
        if(x+512>1024||y0+240>512||y1+240>512){error="Loading IMG original512x240 rectangles exceed native VRAM";return false;}
        std::vector<std::uint8_t> rgba(512*240*4),previous,expected;
        for(unsigned i=0;i<512*240;++i){const auto w=unsigned(bytes[2*i])|(unsigned(bytes[2*i+1])<<8);for(unsigned c=0;c<3;++c){const auto q=(w>>(5*c))&31;rgba[4*i+c]=std::uint8_t((q*527+23)>>6);}rgba[4*i+3]=255;}
        if(!readback_source_surface(previous,error))return false;
        expected=previous;auto known=s.source_pixel_known,stp=s.source_pixel_stp;
        for(unsigned y:{y0,y1})for(unsigned row=0;row<240;++row)for(unsigned col=0;col<512;++col){const auto src=row*512+col,dst=(y+row)*1024+x+col;std::memcpy(expected.data()+4*dst,rgba.data()+4*src,4);known.set(dst);stp[dst]=(bytes[2*src+1]&128)!=0;}
        auto receipt=s.loading_backdrop;receipt.filename=plan.filename;receipt.cycle_79444=plan.after_cycle;receipt.override_79450=plan.after_override;++receipt.revision;++receipt.loads;receipt.published=true;receipt.uploaded_pixels=2*512*240;
        D3D11_TEXTURE2D_DESC td{};td.Width=512;td.Height=240;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;D3D11_SUBRESOURCE_DATA data{};data.pSysMem=rgba.data();data.SysMemPitch=512*4;ComPtr<ID3D11Texture2D> image;auto hr=s.device->CreateTexture2D(&td,&data,image.put());
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());if(FAILED(hr)){error=hresult_error("Prepare source loading IMG",hr,s.device.get());return false;}
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error))return false;
        std::uint64_t waited=0,lastWait=0;
        if(!wait_native_output_blank(s.swap_chain.get(),s.device.get(),lastWait,error)||!complete_source_draw_sync(error))return false;
        waited+=lastWait;
        s.source_draw_failed=true;s.context->ClearState();s.context->CopySubresourceRegion(s.source_surface.get(),0,x,y0,0,image.get(),0,nullptr);
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        if(!wait_native_output_blank(s.swap_chain.get(),s.device.get(),lastWait,error))return false;
        waited+=lastWait;
        s.context->ClearState();s.context->CopySubresourceRegion(s.source_surface.get(),0,x,y1,0,image.get(),0,nullptr);
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        std::vector<std::uint8_t> actual;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=expected){if(error.empty())error="Both11700 IMG loads differ or changed untouched pixels";return false;}
        auto sdk=s.source_sdk.snapshot();sdk.fence_sequence+=2;sdk.source_known_pixels=unsigned(known.count());receipt.fence=sdk.fence_sequence;
        s.source_sdk.state_=std::move(sdk);s.source_pixel_known=known;s.source_pixel_stp=stp;s.loading_backdrop=std::move(receipt);s.source_host_vblank_waits+=2;s.source_host_vblank_last_ns=waited;s.source_draw_failed=false;
        std::printf("SOURCE_LOADING_BACKDROP filename=%s cycle=%u override=%u pixels=%u rect_x=%u y0=%u y1=%u source11700_bytes=245760 outside_unchanged=1\n",plan.filename.c_str(),plan.after_cycle,plan.after_override,2*512*240,x,y0,y1);error.clear();return true;
    }catch(const std::exception& e){error=std::string("Loading IMG publication: ")+e.what();return false;}
}
bool RendererD3D11::load_source_image_11c44(const NativeSourceImageProfile& profile,const std::filesystem::path& archive,
    const NativeSourceImageCall& call,OwnedFrontEndHeap& heap,NativeSourceImageSnapshot& out,std::string& error){
    //11C44 is a LoadImage into the SAME source VRAM, not a PC picture overlay.
    // Host archive IO replaces10AF8/10CDC/10CAC;107D4/1082C remain native.
    if(!state_||!device_healthy()){error="Source image11C44 requires healthy native device";return false;}
    auto& s=*state_;
    if(!call.observed||!call.sequence||call.sequence<=out.sequence||!s.source_surface||
       !s.source_sdk.snapshot().full_startup_completed||s.source_sdk.snapshot().fence_sequence==UINT64_MAX){error="Source image11C44 requires completed source startup and fresh call";return false;}
    const std::filesystem::path filename=call.filename;
    if(filename.empty()||filename.filename()!=filename||filename.extension()!=L".IMG"){error="Source image11C44 requires bounded IMG basename";return false;}
    const unsigned width=call.width&65535,height=call.height&65535;
    if(!width||!height||(call.x&65535)+width>1024||(call.y&65535)+height>512){error="Source image11C44 rectangle exceeds native VRAM";return false;}
    try{
        std::ifstream file(archive/filename,std::ios::binary);if(!file){error="Source image11C44 IMG unavailable";return false;}
        std::vector<std::uint8_t> bytes(std::size_t(width)*height*2);file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        if(file.gcount()!=std::streamsize(bytes.size())){error="Source image11C44 exact read unavailable";return false;}
        if(s.source_image_uploads==UINT64_MAX){error="Source image upload count exhausted";return false;}
        NativeSourceImagePlan plan;if(!plan_native_source_image_11c44(profile,call,bytes,heap,plan,error))return false;
        auto receipt=plan.snapshot();receipt.device=s.source_sdk.snapshot().device_identity;
        const auto x=receipt.rectangle[0],y=receipt.rectangle[1];
        std::vector<std::uint8_t> rgba(std::size_t(width)*height*4),previous;
        for(unsigned i=0;i<plan.words_.size();++i){const auto word=plan.words_[i];for(unsigned c=0;c<3;++c)rgba[4*i+c]=std::uint8_t((((word>>(5*c))&31)*527+23)>>6);rgba[4*i+3]=255;}
        if(!readback_source_surface(previous,error))return false;
        auto expected=previous;auto known=s.source_pixel_known,stp=s.source_pixel_stp;
        for(unsigned row=0;row<height;++row)for(unsigned col=0;col<width;++col){const auto src=row*width+col,dst=(y+row)*1024+x+col;std::memcpy(expected.data()+4*dst,rgba.data()+4*src,4);known.set(dst);stp[dst]=(plan.words_[src]&0x8000)!=0;}
        D3D11_TEXTURE2D_DESC td{};td.Width=width;td.Height=height;td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=rgba.data();data.SysMemPitch=width*4;ComPtr<ID3D11Texture2D> image;
        auto hr=s.device->CreateTexture2D(&td,&data,image.put());ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;
        if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());
        if(FAILED(hr)){error=hresult_error("Prepare source11C44 LoadImage",hr,s.device.get());return false;}
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error)||!complete_source_draw_sync(error))return false; //11CF4
        s.source_draw_failed=true;s.context->ClearState();s.context->CopySubresourceRegion(s.source_surface.get(),0,x,y,0,image.get(),0,nullptr); //11D00
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false; //11D08 actual completion
        std::vector<std::uint8_t> actual;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=expected){if(error.empty())error="Source11C44 LoadImage changed unexpected pixels";return false;}
        file.close();if(file.fail()){error="Source11C44 host file close failed after GPU publication";return false;} //11D10
        auto sdk=s.source_sdk.snapshot();++sdk.fence_sequence;sdk.source_known_pixels=unsigned(known.count());receipt.fence=sdk.fence_sequence;
        receipt.returned=receipt.gpu_published=receipt.scratch_rewound=true;
        heap=plan.after_heap_;s.source_pixel_known=known;s.source_pixel_stp=stp;s.source_sdk.state_=std::move(sdk);out=receipt;s.source_image=receipt;++s.source_image_uploads;s.source_draw_failed=false; //11D18
        std::printf("SOURCE_IMAGE11C44 filename=%s bytes=%u nonzero=%u rect=%u,%u,%u,%u scratch=%u fence=%llu source_syncs=2 VBlank_waits=0 heap_rewound=1 outside_unchanged=1\n",call.filename.c_str(),receipt.read_bytes,receipt.nonzero_pixels,unsigned(x),unsigned(y),width,height,receipt.scratch,static_cast<unsigned long long>(receipt.fence));error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Source image11C44: ")+ex.what();return false;}
}
bool RendererD3D11::prepare_source_retained_background_caller(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    unsigned mode,NativeLoadingCallerSnapshot& out,std::string& error){
    const auto commit=[&](const auto* entry){
        if(!state_||!device_healthy()||!entry||!entry->common_returned||entry->failed||entry->background_gate_returned||
           !entry->background_progression_returned||entry->scene!=world.scene_reference_owner()||
           entry->background.input.current_mode!=mode||
           !entry->background_control.call||entry->background_control.call->operation!=NativeSceneCallerOperation::ProbeReuse||entry->background_control.call->pc!=0x26614||
           state_->source_pending_frame||state_->frame_open||state_->loading_scene_lease.current()||!state_->loading_caller.completed||
           state_->loading_caller.serial==UINT64_MAX||state_->source_ordering.snapshot().loading_binding||state_->source_ordering.snapshot().scene_owner!=entry->scene){
            error="Retained background gate needs actual same-world26734/16D58/26608 caller";return false;
        }
        const auto& writes=entry->background_control.writes;
        if(writes.size()!=2||writes[0].pc!=0x26608||writes[0].address!=0x79190||writes[0].width!=4||writes[0].value||
           writes[1].pc!=0x26610||writes[1].address!=0x77618||writes[1].width!=4||writes[1].value){error="Retained background gate stores differ";return false;}
        NativeSceneEntryOrderProfile source;NativeLoadingProcessSnapshot cleared;
        if(!prepare_native_scene_entry_order(gam,source,error)||!complete_source_draw_sync(error)||
           !plan_native_loading_caller_clear(source,state_->loading_process.snapshot(),0x26608,cleared,error))return false;
        NativeLoadingCallerSnapshot next;next.prefix_prepared=next.prefix_returned=next.retained_world=next.control_prefix_connected=true;
        next.serial=state_->loading_caller.serial+1;next.device=cleared.device;next.archive_before=cleared.archives;next.retained_owner=entry->scene;
        next.request_sequence=entry->return_sequence;next.prelude_sequence=entry->background_sequence;next.prelude=entry->background;
        next.screen_effects_process=entry->process;next.word_77618=0;next.last_pc=0x26614;
        next.backdrop_before=next.backdrop_after=state_->loading_backdrop.revision;
        try{next.control=std::make_shared<const NativeSceneCallerStep>(entry->background_control);}
        catch(const std::exception& ex){error=ex.what();return false;}
        state_->loading_process.state_=cleared;state_->loading_caller=next;out=next;
        std::printf("SOURCE_RETAINED_BACKGROUND_GATE serial=%llu process=%llu scene=%u mode=%u source26608=1 source26610=1 gate=0 word77618=0 archive_opened=0 awaiting=26084\n",
            static_cast<unsigned long long>(next.serial),static_cast<unsigned long long>(entry->process),entry->scene,mode);
        error.clear();return true;
    };
    if(mode==13){
        const auto* r=world.source_story_menu_entry();
        if(r&&r->prefix_returned&&!r->background_returned)return commit(r);
    }else if(mode==6){
        const auto* r=world.source_load_menu_entry();
        if(r&&r->entry.call&&r->entry.call->operation==NativeLoadMenuEntryOperation::Background&&r->entry.call->pc==0x268a4)return commit(r);
    }
    error="No active retained26734 caller";return false;
}
bool RendererD3D11::finish_source_retained_background_caller(const NativeColdSceneContext& world,unsigned mode,NativeLoadingCallerSnapshot& out,std::string& error){
    const auto commit=[&](const auto* entry){
        if(!state_||!device_healthy()||!entry||entry->failed||!entry->background_gate_returned||!entry->background_reuse_returned||!entry->background_fade_returned||
           !entry->background_control.cursor.completed||entry->background_control.call||entry->background_caller.serial!=state_->loading_caller.serial||
           state_->loading_caller.prelude.input.current_mode!=mode||entry->scene!=world.scene_reference_owner()||state_->loading_caller.retained_owner!=entry->scene||state_->loading_caller.completed||
           !state_->loading_process.snapshot().gate_known||state_->loading_process.snapshot().gate_79190||state_->source_pending_frame||state_->frame_open){
            error="Retained background return needs actual26624 fade and completed264F4 on the same caller";return false;
        }
        auto next=state_->loading_caller;
        try{next.control=std::make_shared<const NativeSceneCallerStep>(entry->background_control);}
        catch(const std::exception& ex){error=ex.what();return false;}
        next.completed=true;next.last_pc=0x2662c;state_->loading_caller=next;out=next;
        error.clear();return true;
    };
    if(mode==6)return commit(world.source_load_menu_entry());
    if(mode==13)return commit(world.source_story_menu_entry());
    error="Invalid retained26734 caller";return false;
}
bool RendererD3D11::wait_source_load_menu_vblank(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    const NativeLoadMenuEntryCall& call,std::uint64_t sequence,NativeTitleVblankReceipt& out,std::string& error){
    const auto* entry=world.source_load_menu_entry();
    if(!state_||!device_healthy()||!entry||!entry->background_returned||!entry->menu_returned||!entry->pictures_returned||entry->failed||
       !entry->entry.call||&call!=&*entry->entry.call||call.operation!=NativeLoadMenuEntryOperation::VSync||
       (call.pc!=0x268bc&&call.pc!=0x268cc)||call.target!=0x5b5f8||call.argument_count!=1||call.arguments[0]||
       out.returned||!sequence||!state_->swap_chain||state_->source_pending_frame||state_->frame_open||state_->loading_scene_lease.current()||
       entry->scene!=world.scene_reference_owner()||!state_->loading_caller.completed||state_->loading_caller.serial!=entry->background_caller.serial||
       state_->loading_caller.prelude.input.current_mode!=6||state_->loading_caller.retained_owner!=entry->scene||state_->source_host_vblank_waits==UINT64_MAX){
        error="Load menu wait needs actual26864 VSync0 on same returned retained background/menu/pictures";return false;
    }
    return wait_source_retained_menu_vblank(gam,entry->process,entry->scene,call.invocation,call.pc,sequence,out,error);
}
bool RendererD3D11::wait_source_story_menu_vblank(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    std::uint64_t sequence,NativeTitleVblankReceipt& out,std::string& error){
    const auto* r=world.source_story_menu_entry();
    if(!state_||!device_healthy()||!r||!r->pictures_returned||!r->background_returned||r->failed||
       out.returned||!sequence||!state_->swap_chain||state_->source_pending_frame||state_->frame_open||state_->loading_scene_lease.current()||
       r->scene!=world.scene_reference_owner()||!state_->loading_caller.completed||state_->loading_caller.serial!=r->background_caller.serial||
       state_->loading_caller.prelude.input.current_mode!=13||state_->loading_caller.retained_owner!=r->scene||state_->source_host_vblank_waits==UINT64_MAX){
        error="26994 needs actual returned story background and25D18";return false;}
    return wait_source_retained_menu_vblank(gam,r->process,r->scene,r->return_sequence,0x26994,sequence,out,error);
}
bool RendererD3D11::wait_source_retained_menu_vblank(const std::filesystem::path& gam,std::uint64_t process,std::uint32_t scene,
    std::uint64_t invocation,std::uint32_t pc,std::uint64_t sequence,NativeTitleVblankReceipt& out,std::string& error){
    const auto* clock=source_presentation_clock();NativeGraphicsFirstFrameProfile source;
    if(!clock||!clock->initialized||!prepare_native_graphics_first_frame(gam,source,error)||!complete_source_draw_sync(error))return false;
    NativeTitleVblankReceipt receipt;receipt.process=process;receipt.scene=scene;receipt.invocation=invocation;
    receipt.sequence=sequence;receipt.device=state_->source_sdk.snapshot().device_identity;receipt.source_call=pc;receipt.caller_return=pc+8;
    receipt.engine_counter_before=clock->counter_78afc;receipt.host_events_before=state_->source_host_vblank_waits;receipt.fence=state_->source_sdk.snapshot().fence_sequence;
    if(!wait_native_output_blank(state_->swap_chain.get(),state_->device.get(),receipt.host_wait_ns,error)||!device_healthy())return false;
    ++state_->source_host_vblank_waits;state_->source_host_vblank_last_ns=receipt.host_wait_ns;
    receipt.host_events_after=state_->source_host_vblank_waits;receipt.engine_counter_after=source_presentation_clock()->counter_78afc;
    receipt.returned=receipt.host_output_observed=true;out=receipt;
    std::printf("SOURCE_LOAD_MENU_VBLANK process=%llu scene=%llu call=%X return=%X sequence=%llu host_before=%llu host_after=%llu counter_before=%u counter_after=%u Windows_output_adapter=1 source_return_known=0 game_frame_added=0\n",
        static_cast<unsigned long long>(receipt.process),static_cast<unsigned long long>(receipt.scene),pc,receipt.caller_return,static_cast<unsigned long long>(sequence),
        static_cast<unsigned long long>(receipt.host_events_before),static_cast<unsigned long long>(receipt.host_events_after),receipt.engine_counter_before,receipt.engine_counter_after);
    error.clear();return true;
}
bool RendererD3D11::wait_source_title_vblank(const std::filesystem::path& gam,const NativeColdSceneContext& world,
    std::uint64_t process,std::uint64_t sequence,const NativeTitleEntryCall& call,NativeTitleVblankReceipt& out,std::string& error){
    if(!state_||!device_healthy()||!process||!sequence||out.returned||!state_->swap_chain||
       state_->source_pending_frame||state_->frame_open||state_->loading_scene_lease.current()||
       call.operation!=NativeTitleEntryOperation::VSync||call.pc!=0x264d0||call.target!=0x5b5f8||call.argument_count!=1||call.arguments[0]){
        error="Title264D0 wait requires exact unused-return nativeVSync0 and idle owners";return false;}
    const auto& caller=state_->loading_caller;const auto* finished=world.finished();const auto* order=world.source_entry_order();
    const auto* clock=source_presentation_clock();
    if(!caller.completed||caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||
       call.invocation!=caller.request_sequence||world.scene_reference_owner()!=caller.title_scene_owner||caller.screen_effects_process!=process||
       !finished||!finished->returned||finished->mode!=2||!order||!order->original_caller_complete||order->process!=process||
       !clock||!clock->initialized||state_->source_host_vblank_waits==UINT64_MAX){
        error="Title VBlank lost actual current scene/process/callback provenance";return false;}
    NativeGraphicsFirstFrameProfile source;if(!prepare_native_graphics_first_frame(gam,source,error)||!complete_source_draw_sync(error))return false;
    NativeTitleVblankReceipt receipt;receipt.process=process;receipt.scene=caller.title_scene_owner;receipt.invocation=call.invocation;
    receipt.sequence=sequence;receipt.device=state_->source_sdk.snapshot().device_identity;receipt.source_call=call.pc;receipt.caller_return=0x264d8;
    receipt.engine_counter_before=clock->counter_78afc;receipt.host_events_before=state_->source_host_vblank_waits;receipt.fence=state_->source_sdk.snapshot().fence_sequence;
    // Actual native platform operation,shared with1150C. No Present, source
    // game frame, SDK70A94/HSYNC value or53EC0 callback is fabricated here.
    if(!wait_native_output_blank(state_->swap_chain.get(),state_->device.get(),receipt.host_wait_ns,error)||!device_healthy())return false;
    ++state_->source_host_vblank_waits;state_->source_host_vblank_last_ns=receipt.host_wait_ns;
    receipt.host_events_after=state_->source_host_vblank_waits;receipt.engine_counter_after=source_presentation_clock()->counter_78afc;
    receipt.returned=receipt.host_output_observed=true;out=receipt;
    std::printf("SOURCE_TITLE_VBLANK process=%llu scene=%llu sequence=%llu call=264D0 target=5B5F8 return=264D8 host_wait_ns=%llu host_before=%llu host_after=%llu counter_before=%u counter_after=%u Windows_output_adapter=1 return_value_known=0 whole_SDK_clock_proven=0 game_frame_added=0\n",
        static_cast<unsigned long long>(process),static_cast<unsigned long long>(receipt.scene),static_cast<unsigned long long>(sequence),
        static_cast<unsigned long long>(receipt.host_wait_ns),static_cast<unsigned long long>(receipt.host_events_before),static_cast<unsigned long long>(receipt.host_events_after),receipt.engine_counter_before,receipt.engine_counter_after);
    error.clear();return true;
}
bool RendererD3D11::upload_source_menu_palette(const NativeColdSceneContext& world,const NativeMenuPaletteUpload& upload,
    TpsxImage& image,OwnedNativeTpsxGpuImage& gpu,NativeMenuPaletteUploadReceipt& out,std::string& error){
    const auto* menu=world.source_menu_palette_frame();const auto* cpu=world.source_cpu_frame();
    if(!state_||!device_healthy()||state_->frame_open||state_->source_draw_failed||state_->source_game_frame_failed||!state_->source_pending_frame||
       !menu||!menu->prepared||menu->failed||menu->returned||menu->completed>=menu->caller.count||&upload!=&menu->uploads[menu->completed]||
       !cpu||menu->ordinal!=cpu->ordinal||menu->scene!=cpu->scene_owner||!world.source_texture_gpu()||gpu.snapshot().identity!=world.source_texture_gpu()->snapshot().identity||
       !tpsx_image_matches(gpu,image)||out.returned){error="12AB4 upload needs actual pending same menu/atlas owner";return false;}
    auto& s=*state_;auto& pending=*s.source_pending_frame;
    if(!pending.state.menu_required||pending.state.menu_returned||pending.state.cpu_ordinal!=menu->ordinal||pending.state.scene_owner!=menu->scene||
       pending.state.fence!=s.source_sdk.snapshot().fence_sequence||s.source_sdk.snapshot().fence_sequence==UINT64_MAX||upload.skipped||!upload.returned){error="12AB4 pending prefix/leaf return differs";return false;}
    try{
        std::array<std::uint8_t,128> queue;if(!native_graphics_quiescent_queue_state(s.source_sdk.snapshot(),queue,error))return false;
        NativePalettedImageUpload transfer;transfer.call_pc=0x12c30;transfer.source=upload.direct?upload.palette:0;transfer.rectangle=upload.rectangle;transfer.words.assign(upload.words.begin(),upload.words.end());
        std::vector<NativePalettedImageUpload> transfers;transfers.push_back(std::move(transfer));TpsxImage atlas;OwnedNativeTpsxGpuImage resident;
        if(!compose_native_paletted_uploads(image,transfers,atlas,error)||!upload_tpsx_image(atlas,resident,error))return false;
        std::vector<std::uint8_t> actualBytes,actualKnown;auto expectedKnown=atlas.page_known;if(expectedKnown.empty())expectedKnown.assign(atlas.page.size(),1);
        if(!readback_tpsx_image(resident,actualBytes,actualKnown,error)||actualBytes!=atlas.page||actualKnown!=expectedKnown){if(error.empty())error="12AB4 atlas bytes/knownness differ";return false;}
        std::vector<std::uint8_t> expected;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,expected,error))return false;
        const auto& r=upload.rectangle;std::array<std::uint8_t,1024> rgba{};
        for(unsigned j=0;j<256;++j){const auto word=upload.words[j];for(unsigned c=0;c<3;++c)rgba[4*j+c]=std::uint8_t(((((word>>(5*c))&31)*527)+23)>>6);rgba[4*j+3]=255;}
        D3D11_TEXTURE2D_DESC td{};td.Width=r[2];td.Height=r[3];td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=rgba.data();initial.SysMemPitch=1024;ComPtr<ID3D11Texture2D> texture;ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;
        auto hr=s.device->CreateTexture2D(&td,&initial,texture.put());if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());
        if(FAILED(hr)){error=hresult_error("12AB4 native LoadImage preparation",hr,s.device.get());return false;}
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error))return false;
        auto known=s.source_pixel_known,stp=s.source_pixel_stp;
        for(unsigned x=0;x<256;++x){const auto dst=r[1]*1024+r[0]+x;std::memcpy(expected.data()+4*dst,rgba.data()+4*x,4);known.set(dst);stp[dst]=(upload.words[x]&0x8000)!=0;}
        s.source_draw_failed=true;s.context->ClearState();s.context->CopySubresourceRegion(s.source_surface.get(),0,r[0],r[1],0,texture.get(),0,nullptr);
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        std::vector<std::uint8_t> actual;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=expected){if(error.empty())error="12AB4 physical VRAM or untouched pixels differ";return false;}
        auto sdk=s.source_sdk.snapshot();++sdk.fence_sequence;sdk.source_known_pixels=unsigned(known.count());
        NativeMenuPaletteUploadReceipt receipt;receipt.returned=true;receipt.device=sdk.device_identity;receipt.fence=sdk.fence_sequence;receipt.words=256;
        image=std::move(atlas);gpu=std::move(resident);s.source_sdk.state_=std::move(sdk);s.source_pixel_known=known;s.source_pixel_stp=stp;
        pending.state.fence=receipt.fence;s.source_draw_failed=false;out=receipt;
        std::printf("SOURCE_MENU12AB4 ordinal=%llu slot=%u strength=%u direct=%u x=%u y=%u words=256 fence=%llu VRAM_readback=1 atlas_readback=1 untouched_pixels=1 VBlank_waits=0\n",
            static_cast<unsigned long long>(menu->ordinal),upload.slot,upload.strength,unsigned(upload.direct),unsigned(r[0]),unsigned(r[1]),static_cast<unsigned long long>(receipt.fence));
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Menu12AB4 native image: ")+ex.what();return false;}
}
bool RendererD3D11::acknowledge_source_menu_palette(const NativeColdSceneContext& world,std::string& error){
    const auto* menu=world.source_menu_palette_frame();
    if(!state_||!device_healthy()||!state_->source_pending_frame||!menu||!menu->prepared||menu->failed||!menu->returned||menu->completed!=menu->caller.count){error="12C50 return needs its actual current menu children";return false;}
    auto& pending=state_->source_pending_frame->state;
    if(!pending.menu_required||pending.cpu_ordinal!=menu->ordinal||pending.scene_owner!=menu->scene){error="12C50 return belongs to another prefix";return false;}
    if(pending.menu_returned){error.clear();return true;}
    if(pending.fence!=state_->source_sdk.snapshot().fence_sequence){error="12C50 last fence differs from current prefix";return false;}
    if(menu->completed){const auto& last=menu->receipts[menu->completed-1];if(!last.returned||last.device!=state_->source_sdk.snapshot().device_identity||last.fence!=pending.fence){error="12C50 lacks actual last LoadImage return";return false;}}
    pending.menu_returned=true;error.clear();return true;
}
bool RendererD3D11::load_source_image_1183c(const NativePalettedImageProfile& profile,const std::filesystem::path& archive,
    const NativeTitlePictureCall& call,std::uint64_t sequence,OwnedFrontEndHeap& heap,NativeTitleProcessState& title,
    TpsxImage& image,OwnedNativeTpsxGpuImage& gpu,NativePalettedImageSnapshot& out,std::string& error){
    if(!state_||!device_healthy()||!title.known||!title.logo_prepared||sequence<=title.sequence||
       !state_->source_surface||!state_->source_sdk.snapshot().full_startup_completed||state_->loading_scene_lease.current()||
       state_->source_pending_frame||state_->source_image_uploads==UINT64_MAX){error="Title1183C needs current private idle image/process owners";return false;}
    auto& s=*state_;const auto& caller=s.loading_caller;const auto loading=source_loading_process();
    if(!caller.completed||!caller.control_tail_connected||caller.prelude.input.current_mode!=2||!caller.title_policy_known||caller.title_policy_7944c||
       caller.title_scene_owner!=title.logo_scene||caller.screen_effects_process!=title.process||!loading.gate_known||loading.gate_79190||
       loading.pending_IRQ_opportunities||!loading.IRQ_history_completed||!tpsx_image_matches(gpu,image)){
        error="Title1183C lost actual mode2 scene/atlas/loading provenance";return false;}
    const std::filesystem::path filename=call.filename;
    if(filename.empty()||filename.filename()!=filename||filename.extension()!=L".IMG"){error="Title1183C basename invalid";return false;}
    try{
        const auto& a=call.arguments;const auto width=std::int16_t(a[2]),height=std::int16_t(a[3]);
        if(width<=0||height<=0||(a[1]!=16&&a[1]!=256)){error="Title1183C read extent invalid";return false;}
        const auto count=2ull*a[1]+std::uint64_t(width)*height/(a[1]==256?1:2);
        if(count>16*1024*1024){error="Title1183C read exceeds native asset bound";return false;}
        std::ifstream file(archive/filename,std::ios::binary);if(!file){error="Title1183C IMG unavailable: "+call.filename;return false;}
        std::vector<std::uint8_t> bytes(std::size_t(count),0);file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(count));
        if(file.gcount()!=std::streamsize(count)){error="Title1183C exact read unavailable";return false;}
        NativePalettedImagePlan plan;if(!plan_native_paletted_image(profile,call,sequence,bytes,heap,title,plan,error))return false;
        if(s.source_sdk.snapshot().fence_sequence>UINT64_MAX-plan.uploads.size()){error="1183C fence exhausted";return false;}
        TpsxImage atlas;OwnedNativeTpsxGpuImage resident;
        if(!compose_native_paletted_image(image,plan,atlas,error)||!upload_tpsx_image(atlas,resident,error))return false;
        std::vector<std::uint8_t> actualBytes,actualKnown;auto expectedKnown=atlas.page_known;if(expectedKnown.empty())expectedKnown.assign(atlas.page.size(),1);
        if(!readback_tpsx_image(resident,actualBytes,actualKnown,error)||actualBytes!=atlas.page||actualKnown!=expectedKnown){if(error.empty())error="1183C actual atlas bytes/knownness differ";return false;}
        std::vector<std::uint8_t> expected;if(!readback_source_surface(expected,error))return false;
        auto known=s.source_pixel_known,stp=s.source_pixel_stp;
        for(const auto& upload:plan.uploads){const auto& r=upload.rectangle;
            std::vector<std::uint8_t> rgba(upload.words.size()*4);
            for(unsigned j=0;j<upload.words.size();++j){const auto word=upload.words[j];for(unsigned c=0;c<3;++c)rgba[4*j+c]=std::uint8_t(((((word>>(5*c))&31)*527)+23)>>6);rgba[4*j+3]=255;}
            D3D11_TEXTURE2D_DESC td{};td.Width=r[2];td.Height=r[3];td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
            D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=rgba.data();initial.SysMemPitch=r[2]*4;ComPtr<ID3D11Texture2D> transfer;ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;
            auto hr=s.device->CreateTexture2D(&td,&initial,transfer.put());if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());
            if(FAILED(hr)){error=hresult_error("1183C native LoadImage preparation",hr,s.device.get());return false;}
            if(!complete_source_draw_sync(error)||!s.source_completion.prepare(s.device.get(),s.context.get(),error))return false;
            s.source_draw_failed=true;s.context->ClearState();s.context->CopySubresourceRegion(s.source_surface.get(),0,r[0],r[1],0,transfer.get(),0,nullptr);
            if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
            s.source_draw_failed=false;if(!complete_source_draw_sync(error))return false;
            for(unsigned y=0;y<r[3];++y)for(unsigned x=0;x<r[2];++x){const auto src=y*r[2]+x,dst=(r[1]+y)*1024+r[0]+x;std::memcpy(expected.data()+4*dst,rgba.data()+4*src,4);known.set(dst);stp[dst]=(upload.words[src]&0x8000)!=0;}
        }
        std::vector<std::uint8_t> actual;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=expected){s.source_draw_failed=true;if(error.empty())error="1183C physical VRAM or untouched pixels differ";return false;}
        file.close();if(file.fail()){error="1183C file close failed after GPU return";return false;}
        auto sdk=s.source_sdk.snapshot();sdk.fence_sequence+=plan.uploads.size();sdk.source_known_pixels=unsigned(known.count());
        auto receipt=plan.receipt;receipt.device=sdk.device_identity;receipt.fence=sdk.fence_sequence;receipt.returned=receipt.gpu_published=receipt.atlas_published=true;
        plan.title_after.sequence=sequence+1;heap=std::move(plan.heap_after);title=std::move(plan.title_after);image=std::move(atlas);gpu=std::move(resident);
        s.source_sdk.state_=std::move(sdk);s.source_pixel_known=known;s.source_pixel_stp=stp;++s.source_image_uploads;out=receipt;
        std::printf("SOURCE_IMAGE1183C filename=%s pc=%X mode=%u palette=%u scratch=%u allocate=%u pixel_bytes=%u uploads=%u rewind=%u heap_after=%u return=%u palette_global=%X sequence=%llu fence=%llu VRAM_readback=1 atlas_readback=1 untouched_pixels=1 VBlank_waits=0\n",
            call.filename.c_str(),call.pc,receipt.processing,receipt.palette_entries,receipt.scratch,receipt.allocation_bytes,receipt.pixel_read_bytes,receipt.uploads,
            receipt.rewind_argument,receipt.heap_after,receipt.return_value,receipt.palette_global,static_cast<unsigned long long>(receipt.sequence),static_cast<unsigned long long>(receipt.fence));
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("1183C native image: ")+ex.what();return false;}
}
bool RendererD3D11::consume_source_loading_producer(NativeLoadingProducer producer,const std::vector<NativeLoadingProcessWrite>& writes,std::string& error){
    if(!state_||!state_->source_sdk.snapshot().prefix_ready){error.clear();return true;}
    if(writes.empty()){error="Actual loading producer lacks its shared-word writes";return false;}
    if(producer==NativeLoadingProducer::ArchiveEntry&&state_->loading_process.snapshot().native_loading_callbacks_enabled&&state_->loading_process.snapshot().gate_known&&state_->loading_process.snapshot().gate_79190){error="Next archive requires actual source caller loading-disable before entry";return false;}
    NativePresentationClockSnapshot clock;if(!sample_source_presentation_clock(clock,error))return false;
    NativeLoadingProcessSnapshot next;if(!plan_native_loading_process_producer(state_->loading_process.snapshot(),producer,writes,next,error))return false;
    if(producer==NativeLoadingProducer::ArchiveEntry){
        if(!next.ordering_inputs_known||next.ordering_inputs_revision==UINT64_MAX){error="Loading entry ordering inputs unavailable/exhausted";return false;}
        next.flags_7915c=0;++next.ordering_inputs_revision; // actual whole entry178F8;old gate/cutoff survive
    }
    state_->loading_process.state_=next;
    std::printf("SOURCE_LOADING_PROCESS archive=%llu writes=%llu last_pc=%X gate_known=%u gate=%u toggle_known=%u progress=%u IRQ_gaps=%llu IRQ_history_completed=%u\n",static_cast<unsigned long long>(next.archives),static_cast<unsigned long long>(next.producer_writes),writes.back().pc,next.gate_known?1u:0u,next.gate_79190,next.toggle_known?1u:0u,next.progress_7918c,static_cast<unsigned long long>(next.unresolved_IRQ_opportunities),next.IRQ_history_completed?1u:0u);
    error.clear();return true;
}
bool RendererD3D11::consume_source_loading_ordering_scene(const OwnedDpsxLoadPrefix& scene,bool marker,std::string& error){
    if(!state_||!state_->source_sdk.snapshot().prefix_ready){error.clear();return true;}
    auto next=state_->loading_process.snapshot();const auto& source=scene.snapshot();
    if(!device_healthy()||!next.initialized||!next.ordering_inputs_known||!next.archives||!source.known||next.ordering_inputs_revision==UINT64_MAX||next.revision==UINT64_MAX){error="Loading ordering inputs need current process/DPSX";return false;}
    if(marker){
        const auto& m=scene.scene_marker().snapshot();
        if(!m.known||!m.marker||next.marker_archive==next.archives||m.shared_words[0][0]!=0x7c78c||m.shared_words[5][0]!=0x7c7e0){error="Loading ordering needs genuine first current scene-marker writes";return false;}
        next.scene_gate_7c78c=m.shared_words[0][1];next.cutoff_7c7e0=m.shared_words[5][1];next.marker_archive=next.archives;
    }else{
        bool found=false;for(const auto& w:source.writes)if(w.pc==0x18428&&w.coordinate==0x7915c&&w.width==4&&w.value==source.flags)found=true;
        if(!found){error="Loading flags lack actual18428 DPSX writer";return false;}next.flags_7915c=source.flags;
    }
    ++next.ordering_inputs_revision;++next.revision;state_->loading_process.state_=next;error.clear();return true;
}

const NativeGraphicsSdkSnapshot* RendererD3D11::source_graphics_sdk()const noexcept{
    return state_&&state_->source_sdk.snapshot().prefix_ready&&device_healthy()?&state_->source_sdk.snapshot():nullptr;
}

bool RendererD3D11::boot_source_graphics_layout(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()){error="Cold source layout requires a healthy renderer before its first scene/frame";return false;}
    NativeGraphicsColdLayoutProfile profile;if(!prepare_native_graphics_cold_layout(gam,profile,error))return false;
    if(!initialize_native_graphics_live_layout(profile,state_->source_sdk.snapshot(),state_->source_layout,error))return false;
    state_->source_colour_profile=profile.colour();
    //106A8->111CC(77808) just read these actual permanent data bytes. Keep
    // their process owner when later scene colour calls change the draw bank.
    const auto& bytes=state_->source_layout.snapshot().layout.bytes;
    state_->source_clear_rgb_77808={bytes[0xa1],bytes[0xa2],bytes[0xa3]};
    state_->source_clear_rgb_known=true;return true;
}
bool RendererD3D11::reset_source_background_colour_111cc(NativeGraphicsColourPlan& out,std::string& error){
    if(!state_||!device_healthy()||!state_->source_layout.snapshot().initialized||!state_->source_clear_rgb_known||
       state_->frame_open||state_->source_pending_frame||!require_source_loading_disabled_for_scene_entry(error)){
        if(error.empty())error="111CC requires current quiescent shared graphics and owned77808 bytes";
        return false;
    }
    NativeGraphicsColourInput input;const auto& bank=state_->source_layout.snapshot();
    input.before=bank.layout;input.pointer=bank.colour_pointer;input.pointer_known=bank.colour_pointer_known;
    input.argument=0x77808;input.argument_known=true;input.source=state_->source_clear_rgb_77808;input.source_known.set();
    NativeGraphicsColourPlan plan;
    if(!plan_native_graphics_colour(state_->source_colour_profile,input,plan,error))return false;
    auto staged=state_->source_layout;
    if(!commit_native_graphics_colour_journal(state_->source_colour_profile,plan.writes,staged,error))return false;
    out=std::move(plan);state_->source_layout=std::move(staged);error.clear();return true;
}
const NativeGraphicsLiveLayoutSnapshot* RendererD3D11::source_graphics_layout()const noexcept{
    return state_&&state_->source_layout.snapshot().initialized?&state_->source_layout.snapshot():nullptr;
}
bool RendererD3D11::require_source_loading_disabled_for_scene_entry(std::string& error)const{
    if(state_){const auto& loading=state_->loading_process.snapshot();
        if(loading.native_loading_callbacks_enabled&&(!loading.gate_known||loading.gate_79190||!loading.IRQ_history_completed||loading.pending_IRQ_opportunities)){
            error="Ordinary scene activation requires actual source caller loading-disable";return false;
        }
    }
    error.clear();return true;
}
bool RendererD3D11::prepare_source_scene_colour(const OwnedDpsxLoadPrefix& scene,NativeGraphicsSceneColourPublication& publication,std::string& error){
    if(!require_source_loading_disabled_for_scene_entry(error))return false;
    if(publication.renderer_||!device_healthy()||!source_graphics_layout()||!scene.snapshot().known||!scene.snapshot().color_completed||!scene.snapshot().scene_helper_returned||scene.snapshot().next_source_address!=0x17a1c){error="Shared graphics colour requires completed current owned scene loader and fresh publication";return false;}
    try{
        std::vector<NativeDrawEnvPacketWrite> writes;writes.reserve(scene.snapshot().writes.size());
        for(const auto& w:scene.snapshot().writes)writes.push_back({w.pc,w.coordinate,w.value,w.width});
        auto staged=state_->source_layout;
        if(!commit_native_graphics_colour_journal(state_->source_colour_profile,writes,staged,error))return false;
        publication.after_=staged;publication.calls_=state_->source_layout.snapshot().colour_calls;
        publication.commits_=state_->source_layout.snapshot().scene_colour_commits;
        publication.device_=state_->source_layout.snapshot().device_identity;publication.revision_=state_->source_layout.snapshot().revision;
        publication.packet_sources_required_=state_->source_ordering.snapshot().initialized;publication.ordering_revision_=state_->source_ordering.snapshot().revision;
        publication.renderer_=this;return true;
    }catch(const std::bad_alloc&){error="Shared graphics scene journal allocation refused";return false;}
}
bool RendererD3D11::publish_source_scene_colour(NativeGraphicsSceneColourPublication& publication)noexcept{
    static_assert(std::is_nothrow_copy_assignable_v<OwnedNativeGraphicsLayout>);
    if(publication.renderer_!=this||!state_||state_->source_layout.snapshot().revision!=publication.revision_||state_->source_layout.snapshot().colour_calls!=publication.calls_||
       state_->source_layout.snapshot().scene_colour_commits!=publication.commits_||state_->source_layout.snapshot().device_identity!=publication.device_)return false;
    if(publication.packet_sources_required_&&(!publication.packet_sources_ready_||!publication.scene_owner_||!publication.heap_generation_||!publication.allocation_sequence_||state_->source_ordering.state_.revision!=publication.ordering_revision_||state_->source_ordering.state_.revision==UINT64_MAX||state_->source_ordering.state_.arena_bindings==UINT64_MAX))return false;
    state_->source_layout=publication.after_;publication.renderer_=nullptr;
    if(publication.packet_sources_required_){auto& order=state_->source_ordering.state_;order.scene_owner=publication.scene_owner_;order.heap_generation=publication.heap_generation_;order.allocation_sequence=publication.allocation_sequence_;order.frame.packet_bases=publication.packet_bases_;order.frame.packet_bases_known.set();order.loading_binding=false;order.loading_archive=0;++order.revision;++order.arena_bindings;
        std::printf("PC_NATIVE_GRAPHICS_PACKET_BASES device=%llu bindings=%llu base0=%u base1=%u OT_index=%u cursors_preserved=1 payloads_reallocated=0\n",static_cast<unsigned long long>(order.device),static_cast<unsigned long long>(order.arena_bindings),order.frame.packet_bases[0],order.frame.packet_bases[1],order.frame.index);}
    if(publication.accept_)publication.accept_(publication.consumer_);
    publication.accept_=nullptr;publication.consumer_=nullptr;
    const auto& shared=state_->source_layout.snapshot();const auto& b=shared.layout.bytes;
        std::printf("PC_NATIVE_GRAPHICS_SCENE_COLOUR device=%llu commits=%llu calls=%llu pointer=%X flags=%u,%u rgb0=%u,%u,%u rgb1=%u,%u,%u\n",
            static_cast<unsigned long long>(shared.device_identity),static_cast<unsigned long long>(shared.scene_colour_commits),static_cast<unsigned long long>(shared.colour_calls),shared.colour_pointer,
            unsigned(b[0xa0]),unsigned(b[0xfc]),unsigned(b[0xa1]),unsigned(b[0xa2]),unsigned(b[0xa3]),unsigned(b[0xfd]),unsigned(b[0xfe]),unsigned(b[0xff]));
    return true;
}
bool prepare_source_scene_colour_if_initialized(RendererD3D11& renderer,const OwnedDpsxLoadPrefix& scene,NativeGraphicsSceneColourPublication& publication,std::string& error){
    if(!renderer.source_graphics_layout()){error.clear();return true;}
    return renderer.prepare_source_scene_colour(scene,publication,error);
}
bool publish_prepared_source_scene_colour(NativeGraphicsSceneColourPublication& publication)noexcept{
    return !publication.renderer_||publication.renderer_->publish_source_scene_colour(publication);
}

bool RendererD3D11::readback_source_surface(std::vector<std::uint8_t>& rgba,std::string& error){
    if(!state_||!device_healthy()||!state_->source_surface){error="Native source surface readback requires owned healthy device";return false;}
    auto& s=*state_;D3D11_TEXTURE2D_DESC desc{};s.source_surface->GetDesc(&desc);
    if(desc.Width!=1024||desc.Height!=512||desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM){error="Native source surface readback format differs";return false;}
    try{
        std::vector<std::uint8_t> next(std::size_t(desc.Width)*desc.Height*4);
        desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
        ComPtr<ID3D11Texture2D> staging;auto hr=s.device->CreateTexture2D(&desc,nullptr,staging.put());
        if(FAILED(hr)){error=hresult_error("Create source readback",hr,s.device.get());return false;}
        s.context->CopyResource(staging.get(),s.source_surface.get());D3D11_MAPPED_SUBRESOURCE mapped{};
        hr=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
        if(FAILED(hr)){error=hresult_error("Map source readback",hr,s.device.get());return false;}
        for(unsigned y=0;y<desc.Height;++y)std::memcpy(next.data()+std::size_t(y)*desc.Width*4,static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch,desc.Width*4);
        s.context->Unmap(staging.get(),0);rgba=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Source readback allocation refused";return false;}
}

bool RendererD3D11::boot_source_draw_environment(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()||state_->source_draw_failed||!state_->source_surface_target){error="First DRAWENV requires fresh healthy source renderer before scene/frame";return false;}
    auto& s=*state_;NativeGraphicsFirstDrawProfile profile;NativeGraphicsFirstDrawPlan plan;
    if(!prepare_native_graphics_first_draw(gam,profile,error)||!plan_native_graphics_first_draw(profile,s.source_layout.snapshot(),s.source_sdk.snapshot(),plan,error))return false;
    // Clear a private512x256 render target,then copy that exact rectangle
    // into the source surface. Both operations use base D3D11;the whole-view
    // clear cannot touch source pixels outside the original fill rectangle.
    D3D11_TEXTURE2D_DESC desc{};desc.Width=512;desc.Height=256;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;auto hr=s.device->CreateTexture2D(&desc,nullptr,staging.put());
    if(FAILED(hr)){error=hresult_error("First DRAWENV validation texture",hr,s.device.get());return false;}
    desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> fill;hr=s.device->CreateTexture2D(&desc,nullptr,fill.put());
    if(FAILED(hr)){error=hresult_error("First DRAWENV private fill target",hr,s.device.get());return false;}
    ComPtr<ID3D11RenderTargetView> fillTarget;hr=s.device->CreateRenderTargetView(fill.get(),nullptr,fillTarget.put());
    if(FAILED(hr)){error=hresult_error("First DRAWENV private fill view",hr,s.device.get());return false;}
    D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;
    hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("First DRAWENV fence",hr,s.device.get());return false;}
    const float black[]{0,0,0,1};
    s.source_draw_failed=true; // After submission any error is terminal,not a retry of unknown pixels.
    // Persistent native draw parameters consume E3/E4/E5/E1/E2/E6 in order.
    // Fill02 ignores these parameters;future typed drawing must use this owner.
    s.source_draw_state=plan.draw_state;
    s.context->ClearRenderTargetView(fillTarget.get(),black);
    s.context->CopySubresourceRegion(s.source_surface.get(),0,0,0,0,fill.get(),0,nullptr);
    const D3D11_BOX box{0,0,0,512,256,1};s.context->CopySubresourceRegion(staging.get(),0,0,0,0,s.source_surface.get(),0,&box);
    s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    for(;;){hr=s.context->GetData(fence.get(),nullptr,0,0);if(hr==S_OK)break;
        if(FAILED(hr)){error=hresult_error("First DRAWENV GPU completion",hr,s.device.get());return false;}
        if(std::chrono::steady_clock::now()>=deadline){error="First DRAWENV GPU fence timed out";return false;}
        std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!device_healthy()){error="First DRAWENV lost its native device";return false;}
    D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
    if(FAILED(hr)){error=hresult_error("First DRAWENV GPU readback",hr,s.device.get());return false;}
    bool matches=true;
    for(unsigned y=0;y<256;++y){const auto* row=static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch;
        for(unsigned x=0;x<512;++x){const auto* pixel=row+4*x;if(pixel[0]||pixel[1]||pixel[2]||pixel[3]!=255)matches=false;}}
    s.context->Unmap(staging.get(),0);if(!matches){error="First DRAWENV native pixel readback differs";return false;}
    NativeGraphicsDrawReceipt receipt;receipt.device=plan.device;receipt.fence=plan.prior_fence+1;receipt.rectangle=plan.rectangle;
    receipt.draw_state_words=unsigned(s.source_draw_state.size());receipt.pixels_checked=512*256;receipt.gpu_completed=receipt.readback_matches=true;
    if(!publish_native_graphics_first_draw(plan,receipt,s.source_layout,s.source_sdk,error))return false;
    for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){s.source_pixel_known.set(std::size_t(y)*1024+x);s.source_pixel_stp.reset(std::size_t(y)*1024+x);}
    s.source_draw_failed=false;error.clear();return true;
}

const NativeGraphicsDisplaySnapshot* RendererD3D11::source_graphics_display()const noexcept{
    return state_&&state_->source_display.initialized?&state_->source_display:nullptr;
}
bool RendererD3D11::readback_source_display(std::vector<std::uint8_t>& rgba,std::string& error){
    if(!state_||!device_healthy()||state_->source_game_frame_failed||!state_->source_display.initialized){error="Source display readback requires current native output";return false;}
    return readback_native_rgba(state_->device.get(),state_->context.get(),state_->source_scanout.output.get(),state_->source_display.width,state_->source_display.height,rgba,error);
}
bool RendererD3D11::boot_source_display_environment(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()||!state_->source_surface||state_->source_display.initialized){error="First display requires fresh post-DRAWENV device before scene/frame";return false;}
    auto& s=*state_;NativeGraphicsDisplayPublishProfile profile;NativeGraphicsDisplayPublishPlan plan;
    if(!prepare_native_graphics_display_publish(gam,profile,error)||!plan_native_graphics_display_publish(profile,s.source_layout.snapshot(),s.source_sdk.snapshot(),plan,error))return false;
    NativeScanoutResources scanout;if(!create_native_scanout(s.device.get(),s.source_surface.get(),plan.parameters,scanout,error))return false;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=64;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Buffer> staging;auto hr=s.device->CreateBuffer(&desc,nullptr,staging.put());if(FAILED(hr)){error=hresult_error("Create scanout parameter readback",hr,s.device.get());return false;}
    D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;
    hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create scanout fence",hr,s.device.get());return false;}
    // This first source output is disabled. The SAME scanout shader used for
    // origin sampling renders opaque black without depending on unknown source
    // pixels. Crop/mode/timing parameters are real GPU constant-buffer data.
    draw_native_scanout(s.context.get(),scanout,plan.parameters[2],plan.parameters[3]);
    s.context->CopyResource(staging.get(),scanout.parameters.get());s.context->End(fence.get());s.context->Flush();
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    for(;;){hr=s.context->GetData(fence.get(),nullptr,0,0);if(hr==S_OK)break;
        if(FAILED(hr)){error=hresult_error("Complete source display resources",hr,s.device.get());return false;}
        if(std::chrono::steady_clock::now()>=deadline){error="Source display GPU fence timed out";return false;}
        std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!device_healthy()){error="Source display device lost";return false;}
    D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
    if(FAILED(hr)){error=hresult_error("Read source display GPU parameters",hr,s.device.get());return false;}
    const bool matches=std::memcmp(mapped.pData,plan.parameters.data(),64)==0;s.context->Unmap(staging.get(),0);
    if(!matches){error="Source display GPU parameter readback differs";return false;}
    std::vector<std::uint8_t> pixels;if(!readback_native_rgba(s.device.get(),s.context.get(),scanout.output.get(),512,256,pixels,error))return false;
    for(std::size_t at=0;at<pixels.size();at+=4)if(pixels[at]||pixels[at+1]||pixels[at+2]||pixels[at+3]!=255){error="Masked source display output differs from opaque black";return false;}
    NativeGraphicsDisplayReceipt receipt;receipt.device=plan.device;receipt.fence=plan.prior_fence+1;receipt.controls_consumed=unsigned(plan.source.controls.size());receipt.parameter_words_checked=16;receipt.masked_pixels_checked=unsigned(pixels.size()/4);
    receipt.gpu_completed=receipt.parameters_match=receipt.masked_output_black=true;
    if(!publish_native_graphics_display(plan,receipt,s.source_layout,s.source_sdk,error))return false;
    static_assert(std::is_nothrow_move_assignable_v<NativeScanoutResources>);
    s.source_scanout=std::move(scanout);s.source_display.parameters=plan.parameters;s.source_display.controls=plan.controls;
    s.source_display.device=plan.device;s.source_display.fence=receipt.fence;s.source_display.width=512;s.source_display.height=256;s.source_display.output_known_pixels=131072;s.source_display.initialized=true;
    error.clear();return true;
}
const NativeGraphicsOrderingSnapshot* RendererD3D11::source_graphics_ordering()const noexcept{
    return state_&&state_->source_ordering.snapshot().initialized?&state_->source_ordering.snapshot():nullptr;
}
bool RendererD3D11::boot_source_ordering(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()){error="Cold ordering requires healthy renderer before first scene/frame";return false;}
    NativeGraphicsOrderingBootProfile profile;if(!prepare_native_graphics_ordering_boot(gam,profile,error))return false;
    return initialize_native_graphics_ordering(profile,state_->source_sdk.snapshot(),state_->source_layout,state_->source_ordering,error);
}
bool RendererD3D11::boot_source_first_frame(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()||state_->source_first_frame_failed||!state_->source_display.initialized){error="Initial source frame requires current healthy cold renderer";return false;}
    auto& s=*state_;NativeGraphicsFirstFrameProfile profile;NativeGraphicsFirstFramePlan plan;
    if(!prepare_native_graphics_first_frame(gam,profile,error)||!plan_native_graphics_first_frame(profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_draw_state,plan,error))return false;
    // All resource allocation and planning precede actual wait/submission.
    ComPtr<ID3D11Buffer> parameters;if(!create_scanout_parameters(s.device.get(),plan.display_parameters,parameters,error))return false;
    D3D11_BUFFER_DESC buffer{};buffer.ByteWidth=64;buffer.Usage=D3D11_USAGE_STAGING;buffer.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Buffer> parameterReadback;auto hr=s.device->CreateBuffer(&buffer,nullptr,parameterReadback.put());if(FAILED(hr)){error=hresult_error("Create frame parameter readback",hr,s.device.get());return false;}
    D3D11_TEXTURE2D_DESC desc{};desc.Width=512;desc.Height=256;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> fill;hr=s.device->CreateTexture2D(&desc,nullptr,fill.put());if(FAILED(hr)){error=hresult_error("Create frame clear target",hr,s.device.get());return false;}
    ComPtr<ID3D11RenderTargetView> fillTarget;hr=s.device->CreateRenderTargetView(fill.get(),nullptr,fillTarget.put());if(FAILED(hr)){error=hresult_error("Create frame clear view",hr,s.device.get());return false;}
    desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> clearReadback;hr=s.device->CreateTexture2D(&desc,nullptr,clearReadback.put());if(FAILED(hr)){error=hresult_error("Create frame clear readback",hr,s.device.get());return false;}
    ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create source frame fence",hr,s.device.get());return false;}
    const auto drain=[&](){s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){const auto result=s.context->GetData(fence.get(),nullptr,0,0);if(result==S_OK){if(device_healthy())return true;error="Source frame device became unhealthy";return false;}if(FAILED(result)){error=hresult_error("Complete source frame GPU work",result,s.device.get());return false;}if(std::chrono::steady_clock::now()>=deadline){error="Source frame GPU fence timeout";return false;}std::this_thread::sleep_for(std::chrono::milliseconds(1));}};
    std::uint64_t wait_ns=0;if(!wait_native_output_blank(s.swap_chain.get(),s.device.get(),wait_ns,error))return false;
    // Source5B5F8(0) return is unused in1150C. This is an observed host output
    // event,not an invented source70A94/HSYNC clock or a PAL-rate claim.
    s.source_first_frame_failed=true;
    draw_native_scanout(s.context.get(),s.source_scanout,512,256,nullptr,parameters.get());s.context->CopyResource(parameterReadback.get(),parameters.get());
    if(!drain())return false;
    D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(parameterReadback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read frame display parameters",hr,s.device.get());return false;}
    const bool matches=std::memcmp(mapped.pData,plan.display_parameters.data(),64)==0;s.context->Unmap(parameterReadback.get(),0);if(!matches){error="Warm display GPU parameters differ";return false;}
    std::vector<std::uint8_t> output;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_scanout.output.get(),512,256,output,error))return false;
    for(std::size_t at=0;at<output.size();at+=4)if(output[at]||output[at+1]||output[at+2]||output[at+3]!=255){error="Warm masked display pixels differ";return false;}
    // Source display/cache is now acknowledged in the staged transaction,
    // BEFORE the following clear request. Preserve source request ordering.
    const float black[]{0,0,0,1};s.context->ClearRenderTargetView(fillTarget.get(),black);s.context->CopySubresourceRegion(s.source_surface.get(),0,0,256,0,fill.get(),0,nullptr);
    const D3D11_BOX bottom{0,256,0,512,512,1};s.context->CopySubresourceRegion(clearReadback.get(),0,0,0,0,s.source_surface.get(),0,&bottom);
    if(!drain())return false;
    hr=s.context->Map(clearReadback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read source bottom-buffer clear",hr,s.device.get());return false;}
    bool clear=true;for(unsigned y=0;y<256;++y){const auto* row=static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch;for(unsigned x=0;x<512;++x){const auto* p=row+4*x;if(p[0]||p[1]||p[2]||p[3]!=255)clear=false;}}
    s.context->Unmap(clearReadback.get(),0);if(!clear){error="Source bottom-buffer clear differs";return false;}
    NativeGraphicsFrameReceipt receipt;receipt.device=plan.device;receipt.display_fence=plan.prior_fence+1;receipt.clear_fence=plan.prior_fence+2;receipt.display_parameter_words=16;receipt.display_black_pixels=receipt.cleared_pixels=131072;receipt.host_vblank_observed=receipt.display_completed=receipt.clear_completed=true;
    if(!publish_native_graphics_first_frame(plan,receipt,s.source_layout,s.source_ordering,s.source_sdk,error))return false;
    s.source_scanout.parameters=std::move(parameters);s.source_display.parameters=plan.display_parameters;s.source_display.controls=plan.controls;s.source_display.fence=receipt.clear_fence;
    for(unsigned y=256;y<512;++y)for(unsigned x=0;x<512;++x){s.source_pixel_known.set(std::size_t(y)*1024+x);s.source_pixel_stp.reset(std::size_t(y)*1024+x);}
    ++s.source_host_vblank_waits;s.source_host_vblank_last_ns=wait_ns;s.source_first_frame_failed=false;
    std::printf("PC_NATIVE_GRAPHICS_FIRST_FRAME device=%llu fence=%llu display_index=1 OT_index=1 origin=0,0 host_VBlank_waits=%llu host_wait_ns=%llu PAL_clock_claimed=0 source_pixels=262144 clear_rect=0,256,512,256 scanout_resources_reused=1 next=11494 OT_submitted=0 full_startup_completed=0\n",static_cast<unsigned long long>(plan.device),static_cast<unsigned long long>(receipt.clear_fence),static_cast<unsigned long long>(s.source_host_vblank_waits),static_cast<unsigned long long>(wait_ns));
    error.clear();return true;
}


const std::array<std::uint32_t,6>* RendererD3D11::source_graphics_draw_state()const noexcept{
    return state_&&state_->source_sdk.snapshot().first_draw_published?&state_->source_draw_state:nullptr;
}
bool RendererD3D11::boot_source_first_submission(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()||state_->source_first_submission_failed){error="Cold source OT submission requires healthy current pre-scene renderer";return false;}
    auto& s=*state_;NativeGraphicsSubmitProfile profile;NativeGraphicsSubmitPlan plan;
    if(!prepare_native_graphics_submit(gam,profile,error)||!plan_native_graphics_submit(profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_draw_state,plan,error))return false;
    const auto& r=plan.copy_rectangle;
    for(unsigned y=0;y<r[5];++y)for(unsigned x=0;x<r[4];++x)if(!s.source_pixel_known.test(std::size_t(r[1]+y)*1024+r[0]+x)){error="Cold native service copy consumed unknown source pixels";return false;}
    std::array<std::uint32_t,8> words{};std::copy(plan.draw_after.begin(),plan.draw_after.end(),words.begin());
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=words.data();
    ComPtr<ID3D11Buffer> parameters;auto hr=s.device->CreateBuffer(&bd,&initial,parameters.put());if(FAILED(hr)){error=hresult_error("Create native source draw parameters",hr,s.device.get());return false;}
    bd.Usage=D3D11_USAGE_STAGING;bd.BindFlags=0;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ComPtr<ID3D11Buffer> parameterReadback;
    hr=s.device->CreateBuffer(&bd,nullptr,parameterReadback.put());if(FAILED(hr)){error=hresult_error("Create source draw parameter readback",hr,s.device.get());return false;}
    D3D11_TEXTURE2D_DESC td{};td.Width=r[4];td.Height=r[5];td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
    ComPtr<ID3D11Texture2D> scratch,before,after;
    hr=s.device->CreateTexture2D(&td,nullptr,scratch.put());if(FAILED(hr)){error=hresult_error("Create source service copy scratch",hr,s.device.get());return false;}
    td.Usage=D3D11_USAGE_STAGING;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    hr=s.device->CreateTexture2D(&td,nullptr,before.put());if(SUCCEEDED(hr))hr=s.device->CreateTexture2D(&td,nullptr,after.put());if(FAILED(hr)){error=hresult_error("Create service copy pixel readback",hr,s.device.get());return false;}
    ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create source OT completion fence",hr,s.device.get());return false;}
    s.source_first_submission_failed=true;s.context->ClearState();
    s.context->CopyResource(parameterReadback.get(),parameters.get());
    const D3D11_BOX sourceBox{r[0],r[1],0,r[0]+r[4],r[1]+r[5],1};
    s.context->CopySubresourceRegion(before.get(),0,0,0,0,s.source_surface.get(),0,&sourceBox);
    // Actual native copy commands,even for the original self-copy. A separate
    // scratch avoids forbidden overlapping D3D11 texture copies.
    s.context->CopySubresourceRegion(scratch.get(),0,0,0,0,s.source_surface.get(),0,&sourceBox);
    s.context->CopySubresourceRegion(s.source_surface.get(),0,r[2],r[3],0,scratch.get(),0,nullptr);
    const D3D11_BOX destBox{r[2],r[3],0,r[2]+r[4],r[3]+r[5],1};
    s.context->CopySubresourceRegion(after.get(),0,0,0,0,s.source_surface.get(),0,&destBox);
    s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    for(;;){const auto done=s.context->GetData(fence.get(),nullptr,0,0);if(done==S_OK)break;if(FAILED(done)){error=hresult_error("Complete native OT submission",done,s.device.get());return false;}if(std::chrono::steady_clock::now()>=deadline){error="Native OT completion fence timeout";return false;}std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!device_healthy()){error="Native OT completion lost device";return false;}
    D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(parameterReadback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read source draw parameters",hr,s.device.get());return false;}
    const bool parameterMatch=std::memcmp(mapped.pData,words.data(),32)==0;s.context->Unmap(parameterReadback.get(),0);if(!parameterMatch){error="Source native draw parameter readback differs";return false;}
    std::array<std::uint8_t,8> original{};hr=s.context->Map(before.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read service copy source pixels",hr,s.device.get());return false;}
    std::memcpy(original.data(),mapped.pData,8);s.context->Unmap(before.get(),0);
    hr=s.context->Map(after.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read service copy destination pixels",hr,s.device.get());return false;}
    const bool copyMatch=std::memcmp(original.data(),mapped.pData,8)==0;s.context->Unmap(after.get(),0);if(!copyMatch){error="Native service copy pixels differ";return false;}
    NativeGraphicsSubmitReceipt receipt;receipt.device=plan.device;receipt.fence=plan.prior_fence+1;receipt.packets=1028;receipt.words=12;receipt.state_words=6;receipt.copied_pixels=2;receipt.nops=5;receipt.gpu_completed=receipt.parameters_match=receipt.copy_matches=receipt.draw_sync_completed=true;
    if(!publish_native_graphics_submit(plan,receipt,s.source_layout,s.source_ordering,s.source_sdk,error))return false;
    s.source_draw_state=plan.draw_after;s.source_draw_parameters=std::move(parameters);s.source_first_submission_failed=false;
    std::printf("PC_NATIVE_GRAPHICS_FIRST_SUBMIT device=%llu fence=%llu OT_nodes=1028 command_words=12 native_state_words=6 native_copy_rect=0,0,0,0,2,1 NOPs=5 DrawSync=0 notification_word=1 source_pixels=262144 next=114A4 full_startup_completed=0\n",static_cast<unsigned long long>(plan.device),static_cast<unsigned long long>(receipt.fence));
    error.clear();return true;
}


bool prepare_source_packet_frame_from_scene(RendererD3D11& renderer,const std::filesystem::path& gam,const NativeGraphicsFrameScene& scene,const OwnedNativePacketStorage& storage,const OwnedNativeTpsxGpuImage& image,const std::vector<std::array<std::uint8_t,12>>& descriptors,NativeGraphicsPacketFrame& out,std::string& error,const NativeOrderingFramePlan* begun){return renderer.prepare_source_packet_frame(gam,scene,storage,image,descriptors,out,error,begun);}
bool RendererD3D11::prepare_source_packet_frame(const std::filesystem::path& gam,const NativeGraphicsFrameScene& scene,const OwnedNativePacketStorage& storage,const OwnedNativeTpsxGpuImage& image,const std::vector<std::array<std::uint8_t,12>>& descriptors,NativeGraphicsPacketFrame& out,std::string& error,const NativeOrderingFramePlan* begun){
    if(!state_||!device_healthy()||out.prepared()||!scene.known){error="Packet frame requires healthy current scene and unused destination";return false;}
    const auto& sdk=state_->source_sdk.snapshot();const auto& layout=state_->source_layout.snapshot();const auto& order=state_->source_ordering.snapshot();const auto& actual=storage.snapshot();
    if(order.loading_binding||!sdk.full_startup_completed||!sdk.source_display_enabled||!order.initialized||!order.arena_bindings||order.scene_owner!=scene.owner||order.heap_generation!=scene.heap_generation||order.allocation_sequence!=scene.allocation_sequence||order.frame.packet_bases!=scene.bases||!actual.allocated||!actual.revision||actual.heap_generation!=scene.heap_generation||actual.allocation_sequence!=scene.allocation_sequence||actual.buffers[0].base!=scene.bases[0]||actual.buffers[1].base!=scene.bases[1]){error="Packet frame scene differs from accepted process allocation binding";return false;}
    NativeOrderingFrameProfile profile;if(!prepare_native_ordering_frame(gam,profile,error))return false;
    try{NativeGraphicsPacketFrame next;NativeOrderingFrameInput input;input.before=order.frame;input.scene_gate=scene.scene_gate;input.render_flags=scene.flags;input.depth_cutoff=scene.cutoff;input.sdk_debug_level=sdk.bytes[2];input.scene_gate_known=input.render_flags_known=input.depth_cutoff_known=input.sdk_debug_known=true;
        if(begun){if(!begun->native_clear_complete||begun->after.index!=order.frame.index||begun->after.current_table!=order.frame.current_table){error="Source CPU begun ordering phase differs";return false;}next.begin_=*begun;}else if(!plan_native_ordering_frame(profile,input,next.begin_,error))return false;
        next.storage_=storage;next.image_=image;next.descriptors_=descriptors;next.layout_=layout;next.sdk_=sdk;next.display_=state_->source_display;next.draw_=state_->source_draw_state;next.gam_=gam;next.scene_=scene;next.ordering_revision_=order.revision;next.layout_revision_=layout.revision;next.device_=sdk.device_identity;next.fence_=sdk.fence_sequence;next.storage_revision_=actual.revision;next.renderer_=this;
        out=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Packet frame staging allocation refused before process mutation";return false;}
}
bool RendererD3D11::begin_source_cpu_ordering(const std::filesystem::path& gam,const NativeGraphicsFrameScene& scene,const OwnedNativePacketStorage& storage,const OwnedNativeTpsxGpuImage& image,const std::vector<std::array<std::uint8_t,12>>& descriptors,NativeOrderingFramePlan& out,std::string& error){
    if(state_->source_ordering.state_.revision==UINT64_MAX){error="Source CPU ordering revision exhausted";return false;}
    NativeGraphicsPacketFrame frame;if(!prepare_source_packet_frame(gam,scene,storage,image,descriptors,frame,error,nullptr))return false;
    auto plan=frame.begin_;state_->source_ordering.state_.frame=plan.after;++state_->source_ordering.state_.revision;out=std::move(plan);return true;
}
bool RendererD3D11::publish_source_cpu_ordering(NativeGraphicsPacketFrame& frame,const NativeColdSceneContext& world,std::string& error){
    if(state_&&state_->source_pending_frame){error="Next source CPU frame blocked by pending native GPU/font phase";return false;}
    if(!validate_source_packet_frame(frame,world,error))return false;
    auto& ordering=state_->source_ordering.state_;if(ordering.revision==UINT64_MAX){error="CPU ordering publication exhausted";return false;}
    ordering.frame=frame.begin_.after;++ordering.revision;frame.ordering_revision_=ordering.revision;return true;
}
bool RendererD3D11::publish_source_font_ordering(const NativeGraphicsFrameScene& scene,const NativeOrderingFrameState& after,std::uint64_t beforeRevision,std::string& error){
 if(!state_||!device_healthy()){error="Font ordering renderer unavailable";return false;}auto& order=state_->source_ordering.state_;
 if(order.revision!=beforeRevision||order.revision==UINT64_MAX||order.scene_owner!=scene.owner||order.heap_generation!=scene.heap_generation||order.allocation_sequence!=scene.allocation_sequence||order.frame.index!=after.index||order.frame.current_table!=after.current_table||order.frame.packet_bases!=after.packet_bases){error="Font ordering phase/scene owner changed";return false;}order.frame=after;++order.revision;return true;
}
bool RendererD3D11::validate_source_packet_frame(const NativeGraphicsPacketFrame& frame,const NativeColdSceneContext& world,std::string& error)const{
    if(state_&&state_->source_game_frame_failed){error="Source frame backend requires restart after incomplete GPU publication";return false;}
    NativeGraphicsFrameScene current;if(!state_||!device_healthy()||frame.renderer_!=this||!world.snapshot_source_frame_scene(current,error)){if(error.empty())error="Packet frame current device/scene unavailable";return false;}
    const auto& order=state_->source_ordering.snapshot();const auto& sdk=state_->source_sdk.snapshot();const auto* storage=world.source_packet_storage();
    if(frame.window_sequence_&&(!world.source_window_text_frame()||world.source_window_text_frame()->sequence!=frame.window_sequence_)){error="Prepared window packet phase is stale";return false;}
    if(!storage||frame.device_!=sdk.device_identity||frame.fence_!=sdk.fence_sequence||frame.ordering_revision_!=order.revision||frame.layout_revision_!=state_->source_layout.snapshot().revision||frame.storage_revision_!=storage->revision||frame.scene_.owner!=current.owner||frame.scene_.heap_generation!=current.heap_generation||frame.scene_.allocation_sequence!=current.allocation_sequence||frame.scene_.bases!=current.bases||order.scene_owner!=current.owner||frame.scene_.scene_gate!=current.scene_gate||frame.scene_.flags!=current.flags||frame.scene_.cutoff!=current.cutoff){error="Prepared packet frame is stale after scene/process/storage publication";return false;}
    if(frame.ui_completed_){const auto* ui=world.source_game_over_frame();const auto* cpu=world.source_cpu_frame();const auto* font=world.source_font_frame();
        if(!ui||ui->failed||!ui->effects_returned||!ui->cpu_published||ui->return_value||!cpu||!cpu->ui_prefix||!cpu->published||!font||
           ui->ordinal!=frame.cpu_ordinal_||ui->sequence!=frame.cpu_publication_sequence_||cpu->ordinal!=ui->ordinal||cpu->publication_sequence!=ui->sequence||
           font->cpu_ordinal!=ui->ordinal||font->sequence!=frame.font_sequence_||world.actor_pools()||frame.completed_pool_revision_||
           !ui->image.gpu_published||ui->image.device!=sdk.device_identity||ui->image.fence!=state_->source_image.fence||ui->image.sequence!=state_->source_image.sequence||
           ui->image.rectangle!=std::array<std::uint16_t,4>{512,256,512,256}){error="Completed UI packets lack actual same-frame control/font/image/lifetime";return false;}
    }
    if(frame.completed_pool_revision_){const auto* cpu=world.source_cpu_frame();const auto* font=world.source_font_frame();const auto* phase=world.actor_frame_prefix();
        if(!cpu||!font||!cpu->published||cpu->ordinal!=frame.cpu_ordinal_||cpu->publication_sequence!=frame.cpu_publication_sequence_||cpu->geometry_pool_revision!=frame.geometry_pool_revision_||cpu->geometry_particle_revision!=frame.geometry_particle_revision_||font->sequence!=frame.font_sequence_||font->cpu_ordinal!=cpu->ordinal||!world.actor_pools()||world.actor_pools()->last_sequence!=frame.completed_pool_revision_||!phase||phase->active||phase->next_source_pc!=0x27748){error="Completed packet snapshot is stale after its actual CPU/font/actor phase";return false;}}
    if(frame.model_pool_revision_&&(!world.actor_pools()||world.actor_pools()->last_sequence!=frame.model_pool_revision_)){error="Prepared normal-model frame is stale after actor pool publication";return false;}
    if(frame.counter_pool_revision_&&(!world.particle_boot()||world.particle_boot()->last_sequence!=frame.counter_pool_revision_)){error="Prepared counter frame is stale after particle/counter pool publication";return false;}
    if(frame.reflection_generation_||frame.reflection_sequence_){const auto* finish=world.finished();
        if(!finish||!finish->known||!finish->returned||!finish->native_palette_uploads||!finish->reflection_source_loaded||frame.reflection_generation_!=finish->generation||frame.reflection_sequence_!=finish->sequence||frame.reflection_fingerprint_!=finish->reflection_source_fingerprint||frame.reflection_bitmap_.snapshot().identity!=finish->palettes.snapshot().identity||frame.reflection_palette_.snapshot().identity!=finish->special_palette.snapshot().identity||!frame.reflection_resources_ready()||!frame.reflection_bitmap_.state_||!frame.reflection_palette_.state_||frame.reflection_bitmap_.state_->device.get()!=state_->device.get()||frame.reflection_palette_.state_->device.get()!=state_->device.get()){error="Packet reflection capability is stale/foreign to current scene-finish source owner";return false;}}
    if(frame.resource_initialization_sequence_){const auto* resource=world.source_resource_initialization();if(!resource||resource->sequence!=frame.resource_initialization_sequence_||(!world.source_texture_gpu()||world.source_texture_gpu()->snapshot().identity!=frame.image_.snapshot().identity)){error="Prepared resource frame is stale after initialization/texture publication";return false;}}
    error.clear();return true;
}

bool RendererD3D11::render_source_packet_candidate(const NativeGraphicsPacketFrame& frame,const NativeColdSceneContext& world,OwnedNativePacketDraw& out,std::string& error){
    return render_source_packet_candidate_impl(frame,&world,out,error);
}
bool RendererD3D11::render_source_packet_candidate_impl(const NativeGraphicsPacketFrame& frame,const NativeColdSceneContext* world,OwnedNativePacketDraw& out,std::string& error){
    if(state_&&state_->source_pending_frame&&state_->source_pending_frame->state.menu_required&&!state_->source_pending_frame->state.menu_returned){error="Packet draw needs actual current12C50 menu return";return false;}
    const bool loading=bool(frame.loading_packets_);
    if(world&&world->finished()&&world->finished()->mode==8&&!frame.ui_completed_){error="Mode8 packet draw requires completed279D0/2516C/font UI role";return false;}
    const auto validate=[&]{return loading?(!world&&frame.loading_font_&&validate_source_loading_packets(*frame.loading_packets_,error)):(world&&validate_source_packet_frame(frame,*world,error));};
    if(!validate())return false;
    if(const auto* cpu=world?world->source_cpu_frame():nullptr;cpu&&cpu->hud_glyphs&&(!(frame.completed_pool_revision_||frame.ui_completed_)||!frame.font_sequence_)){error="HUD packet candidate needs completed same-frame55B84 font upload/provenance";return false;}
    if(frame.pending_window_packets_){error="Packet candidate needs remaining source window prompt/choice packets";return false;}
    if(state_->frame_open||state_->feature<D3D_FEATURE_LEVEL_11_0||frame.near_pending_||frame.pending_texture_resources_){error="Packet candidate requires idle FL11 device and completed near/resource producer paths";return false;}
    const auto* pending=source_game_frame_pending();
    if(frame.ui_completed_&&!pending){error="UI draw requires its actual1150C prefix before55B84";return false;}
    if(!loading&&!pending&&state_->source_game_frame.split_phase&&state_->source_game_frame.cpu_ordinal==frame.cpu_ordinal_&&(frame.completed_pool_revision_||frame.ui_completed_)){error="Source GPU already completed this presentation;read its framebuffer instead of rebuilding1150C";return false;}
    if(pending&&(pending->cpu_ordinal!=frame.cpu_ordinal_||pending->scene_owner!=frame.scene_.owner||!(frame.completed_pool_revision_||frame.ui_completed_)||frame.font_sequence_<=pending->font_before)){error="Pending native frame requires its subsequent same-frame55B84 font publication";return false;}
    NativePacketDrawPlan plan;if(!plan_native_packet_draws(frame.gam_,frame.begin_.after,frame.storage_.snapshot(),frame.layout_,frame.sdk_,frame.draw_,plan,error,pending!=nullptr||loading))return false;
    const auto image=frame.image_.state_;const auto reflectionBitmap=frame.reflection_bitmap_.state_;const auto reflectionPalette=frame.reflection_palette_.state_;
    const auto reflects=[](const NativePacketDrawOp& op){return op.textured&&(op.state[3]&0x19fu)==0x1fu&&op.clut==0x503c;};
    const auto fontCommand=[&](const NativePacketDrawOp& op){return std::find(frame.glyph_commands_.begin(),frame.glyph_commands_.end(),op.source_address)!=frame.glyph_commands_.end();};
    const auto fontPalette=[&](const NativePacketDrawOp& op){
        if(!fontCommand(op))return false;
        const auto* font=loading?frame.loading_font_.get():world->source_font();if(!frame.font_sequence_||!font||!font->glyph_resources_bound||!op.textured)return false;
        const auto& palette=font->cache_palette.snapshot();const unsigned x=unsigned(palette.source_x)+16,y=unsigned(palette.source_y)-65;
        const unsigned page=((y&256u)>>4)|((x&1023u)>>6)|((y&512u)<<2);
        if((op.state[3]&0x19fu)!=(page&0x19fu))return false;
        const auto matches=[&](unsigned px,unsigned py){return op.clut==std::uint16_t((py<<6)|((px>>4)&63u));};
        if(matches(palette.source_x,palette.source_y))return true;
        for(const auto& icon:font->icons)if(matches(icon.palette_x,icon.palette_y))return true;
        return false;
    };
    const auto feedback=[&](const NativePacketDrawOp& op){return op.source_address&&std::find(frame.feedback_commands_.begin(),frame.feedback_commands_.end(),op.source_address)!=frame.feedback_commands_.end();};
    const auto bookPalette=[&](const NativePacketDrawOp& op){return std::find(frame.book_commands_.begin(),frame.book_commands_.end(),op.source_address)!=frame.book_commands_.end();};
    if(!frame.book_commands_.empty()){
        const auto* cpu=world?world->source_cpu_frame():nullptr;
        if(!cpu||!cpu->book_checked||cpu->book_skipped||cpu->book_quads!=frame.book_commands_.size()){error="Book texture route lacks actual155F8 packet provenance";return false;}
        for(const auto& op:plan.operations)if(bookPalette(op)&&(!op.textured||op.semi||op.raw||op.vertex_count!=6||((op.state[3]>>7)&3)!=1||
           (op.clut!=0x3ff0&&op.clut!=0x7ff0&&op.clut!=0x7fe0))){error="Book packet texture differs from recovered155F8";return false;}
    }
    const auto* ui=frame.ui_completed_&&world?world->source_game_over_frame():nullptr;
    const auto picture=[&](const NativePacketDrawOp& op){return ui&&std::find(ui->picture_commands.begin(),ui->picture_commands.end(),op.source_address)!=ui->picture_commands.end();};
    unsigned pictureCount=0;
    for(const auto& op:plan.operations)if(picture(op)){
        const unsigned x=(op.state[3]&15u)*64,y=((op.state[3]>>4)&1u)*256;
        if(!op.textured||op.semi||op.raw||op.vertex_count!=6||op.clut||((op.state[3]>>7)&3)!=2||x<512||x+64>1024||y!=256){error="Game Over picture differs from exact16-bit11D4C strips";return false;}
        ++pictureCount;
    }
    if(ui&&(pictureCount!=8||pictureCount!=ui->picture_strips)){error="Game Over picture source packet provenance incomplete";return false;}
    // Every admitted UI primitive writes only the left framebuffers. The
    // loaded IMG on the right remains a disjoint original VRAM source.
    if(ui)for(const auto& op:plan.operations){
        if(op.kind==NativePacketDrawOp::Fill){
            const auto& r=op.rectangle;
            if(op.source_address<NativeGraphicsLayoutState::base||op.source_address>=NativeGraphicsLayoutState::base+0x170||
               r[0]+r[2]>512||r[1]+r[3]>512){error="UI draw-env clear escaped its actual left framebuffer";return false;}
            continue;
        }
        if(op.kind==NativePacketDrawOp::Copy){
            // Actual592A8 SDK service packet6FC70 carries the immutable
            // two-pixel self-copy at0,0. It precedes every DMA list and
            // cannot touch the disjoint11C44 image at512,256.
            if(op.source_address!=0x6fc74||op.rectangle!=std::array<unsigned,6>{0,0,0,0,2,1}){
                error="UI copy differs from actual SDK service6FC74; source="+std::to_string(op.source_address);return false;
            }
            continue;
        }
        if(op.kind!=NativePacketDrawOp::Primitive){error="UI frame contains uncomposed image writer";return false;}
        if((op.state[1]&1023u)>=512||((op.state[1]>>10)&1023u)>=512){error="UI draw environment would escape actual left framebuffers";return false;}
    }
    unsigned feedbackCount=0;
    for(const auto& op:plan.operations)if(feedback(op)){
        const auto target=256u*(frame.feedback_index_^1u);
        if(!pending||frame.feedback_index_>1||state_->source_layout.snapshot().display_index!=unsigned(frame.feedback_index_^1u)||
           !op.textured||!op.semi||op.raw||op.vertex_count!=6||op.clut||((op.state[3]>>7)&3)!=2||
           (op.state[3]&15)!=((op.source_address==frame.feedback_commands_[0])?0u:4u)||((op.state[3]>>4)&1)!=frame.feedback_index_||
           ((op.state[0]>>10)&1023)<target||((op.state[1]>>10)&1023)>target+255){
            error="300E4 requires original paired FT4 provenance and disjoint previous-buffer/current-draw regions";return false;
        }
        for(unsigned v=0;v<op.vertex_count;++v)if(op.vertex_at(v).y<float(target)||op.vertex_at(v).y>float(target+255)){
            error="300E4 framebuffer source would overlap current drawing";return false;
        }
        ++feedbackCount;
    }
    if(frame.feedback_commands_[0]&&(feedbackCount!=2||!frame.feedback_commands_[1])){error="300E4 original pair incomplete";return false;}
    if(feedbackCount){
        const float sourceTop=float(frame.feedback_index_*256);
        // Both source RGB and STP refer to the same completed buffer. Refuse
        // any draw-list writer that could alter that region before sampling.
        for(const auto& op:plan.operations){float left=0,top=0,right=0,bottom=0;
            if(op.kind==NativePacketDrawOp::Primitive){
                if(!op.vertex_count)continue;
                left=top=1e9f;right=bottom=-1e9f;for(unsigned v=0;v<op.vertex_count;++v){const auto& p=op.vertex_at(v);left=std::min(left,p.x);top=std::min(top,p.y);right=std::max(right,p.x);bottom=std::max(bottom,p.y);}
                left=std::max(left,float(op.state[0]&1023));top=std::max(top,float((op.state[0]>>10)&1023));
                right=std::min(right,float((op.state[1]&1023)+1));bottom=std::min(bottom,float(((op.state[1]>>10)&1023)+1));
            }else{const auto& r=op.rectangle;const bool copy=op.kind==NativePacketDrawOp::Copy;
                if(copy&&r[0]==r[2]&&r[1]==r[3])continue;
                left=float(copy?r[2]:r[0]);top=float(copy?r[3]:r[1]);right=left+float(copy?r[4]:r[2]);bottom=top+float(copy?r[5]:r[3]);
            }
            if(std::max(left,0.f)<std::min(right,512.f)&&std::max(top,sourceTop)<std::min(bottom,sourceTop+256.f)){
                error="300E4 completed source buffer has another possible draw-list writer";return false;
            }
        }
    }
    bool needsScene=false,needsReflection=false;for(const auto& op:plan.operations)if(op.textured){if(fontCommand(op)&&!fontPalette(op)){error="Original glyph packet lacks its current actual font palette capability";return false;}if(feedback(op)||picture(op))continue;if(reflects(op))needsReflection=true;else needsScene=true;}
    if(needsScene&&(!image||image->device.get()!=state_->device.get())){error="Packet textures require same scene/device TPSX capability";return false;}
    if(needsReflection&&(!frame.reflection_resources_ready()||!reflectionBitmap||!reflectionPalette)){error="Packet reflection requires actual current2309C source bitmap/palette capability";return false;}
    auto& s=*state_;
    try{auto result=std::make_shared<OwnedNativePacketDraw::State>();
        result->frame.reset(new NativeGraphicsPacketFrame(frame));result->draw_after=plan.draw_after;result->pending_prefix=pending?pending->id:0;
        s.device->AddRef();*result->device.put()=s.device.get();
        D3D11_TEXTURE2D_DESC td{};td.Width=1024;td.Height=512;td.ArraySize=1;td.MipLevels=1;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        ComPtr<ID3D11Texture2D> background,backgroundKnown;ComPtr<ID3D11RenderTargetView> colourView,knownView;ComPtr<ID3D11ShaderResourceView> backgroundView,backgroundKnownView;
        auto hr=s.device->CreateTexture2D(&td,nullptr,result->colour.put());if(SUCCEEDED(hr)){hr=s.device->CreateTexture2D(&td,nullptr,background.put());}if(SUCCEEDED(hr)){hr=s.device->CreateRenderTargetView(result->colour.get(),nullptr,colourView.put());}if(SUCCEEDED(hr)){hr=s.device->CreateShaderResourceView(background.get(),nullptr,backgroundView.put());}
        std::vector<std::uint8_t> knownBytes(1024*512);for(unsigned j=0;j<knownBytes.size();++j)knownBytes[j]=s.source_pixel_known.test(j)?std::uint8_t(1|(s.source_pixel_stp.test(j)?2:0)):0;D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=knownBytes.data();initial.SysMemPitch=1024;td.Format=DXGI_FORMAT_R8_UINT;
        if(SUCCEEDED(hr)){hr=s.device->CreateTexture2D(&td,&initial,result->known.put());}if(SUCCEEDED(hr)){hr=s.device->CreateTexture2D(&td,nullptr,backgroundKnown.put());}if(SUCCEEDED(hr)){hr=s.device->CreateRenderTargetView(result->known.get(),nullptr,knownView.put());}if(SUCCEEDED(hr)){hr=s.device->CreateShaderResourceView(backgroundKnown.get(),nullptr,backgroundKnownView.put());}
        if(FAILED(hr)){error=hresult_error("Create private native packet targets",hr,s.device.get());return false;}
        if(!s.source_packet_pipeline.pixel){
            NativePacketPipeline pipeline;
        const auto compile=[&](const char* entry,const char* target,ComPtr<ID3DBlob>& code){ComPtr<ID3DBlob> messages;const auto status=D3DCompile(native_packet_draw_shader,sizeof(native_packet_draw_shader)-1,nullptr,nullptr,nullptr,entry,target,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,code.put(),messages.put());if(FAILED(status)){error=hresult_error("Compile native packet shader",status,s.device.get());if(messages)error.append(static_cast<const char*>(messages->GetBufferPointer()),messages->GetBufferSize());return false;}return true;};
        ComPtr<ID3DBlob> vsCode,psCode;if(!compile("vertex_main","vs_5_0",vsCode)||!compile("pixel_main","ps_5_0",psCode))return false;
        hr=s.device->CreateVertexShader(vsCode->GetBufferPointer(),vsCode->GetBufferSize(),nullptr,pipeline.vertex.put());if(SUCCEEDED(hr)){hr=s.device->CreatePixelShader(psCode->GetBufferPointer(),psCode->GetBufferSize(),nullptr,pipeline.pixel.put());}
        const D3D11_INPUT_ELEMENT_DESC elements[]{{"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0}};
        if(SUCCEEDED(hr)){hr=s.device->CreateInputLayout(elements,3,vsCode->GetBufferPointer(),vsCode->GetBufferSize(),pipeline.layout.put());}
        D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.ScissorEnable=TRUE;raster.DepthClipEnable=TRUE;if(SUCCEEDED(hr)){hr=s.device->CreateRasterizerState(&raster,pipeline.raster.put());}
        D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthEnable=FALSE;if(SUCCEEDED(hr)){hr=s.device->CreateDepthStencilState(&depth,pipeline.depth.put());}
            if(FAILED(hr)){error=hresult_error("Create native packet pipeline",hr,s.device.get());return false;}
            s.source_packet_pipeline=std::move(pipeline);
            std::printf("PC_NATIVE_PACKET_PIPELINE device=%llu builds=1 per_device_cache=1\n",static_cast<unsigned long long>(s.source_sdk.snapshot().device_identity));
        }
        auto& vs=s.source_packet_pipeline.vertex;auto& ps=s.source_packet_pipeline.pixel;auto& layout=s.source_packet_pipeline.layout;
        auto& rasterState=s.source_packet_pipeline.raster;auto& depthState=s.source_packet_pipeline.depth;
        std::vector<NativePacketVertex> vertices;for(const auto& op:plan.operations)for(unsigned v=0;v<op.vertex_count;++v)vertices.push_back(op.vertex_at(v));if(vertices.empty())vertices.push_back({});
        D3D11_BUFFER_DESC bd{};bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.ByteWidth=UINT(vertices.size()*sizeof(NativePacketVertex));initial={};initial.pSysMem=vertices.data();ComPtr<ID3D11Buffer> vertexBuffer,parameters,faultBuffer,faultReadback;
        if(SUCCEEDED(hr)){hr=s.device->CreateBuffer(&bd,&initial,vertexBuffer.put());}bd.ByteWidth=32;bd.Usage=D3D11_USAGE_DEFAULT;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;if(SUCCEEDED(hr)){hr=s.device->CreateBuffer(&bd,nullptr,parameters.put());}
        bd.ByteWidth=8;bd.BindFlags=D3D11_BIND_UNORDERED_ACCESS;bd.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;const std::array<std::uint32_t,2> zero{};initial.pSysMem=zero.data();if(SUCCEEDED(hr)){hr=s.device->CreateBuffer(&bd,&initial,faultBuffer.put());}
        D3D11_UNORDERED_ACCESS_VIEW_DESC uv{};uv.Format=DXGI_FORMAT_R32_TYPELESS;uv.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;uv.Buffer.NumElements=2;uv.Buffer.Flags=D3D11_BUFFER_UAV_FLAG_RAW;ComPtr<ID3D11UnorderedAccessView> faults;if(SUCCEEDED(hr)){hr=s.device->CreateUnorderedAccessView(faultBuffer.get(),&uv,faults.put());}
        bd.Usage=D3D11_USAGE_STAGING;bd.BindFlags=0;bd.MiscFlags=0;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;if(SUCCEEDED(hr)){hr=s.device->CreateBuffer(&bd,nullptr,faultReadback.put());}
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;if(SUCCEEDED(hr)){hr=s.device->CreateQuery(&query,fence.put());}if(FAILED(hr)){error=hresult_error("Create native packet pipeline",hr,s.device.get());return false;}
        s.context->ClearState();s.context->CopyResource(result->colour.get(),s.source_surface.get());unsigned startVertex=0;
#ifdef HP1_FRAMEBUFFER_FEEDBACK_FIXTURE
        s.feedback_backgrounds.clear();
#endif
        for(const auto& op:plan.operations){s.context->ClearState();
#ifdef HP1_BOOK_GPU_NEGATIVE_FIXTURE
            // Research-only missing-cover fault. Never compiled into Main.
            if(bookPalette(op)&&op.clut==0x3ff0){startVertex+=op.vertex_count;continue;}
#endif
            if(op.kind==NativePacketDrawOp::Fill){const auto& r=op.rectangle;if(!r[2]||!r[3])continue;if(r[0]+r[2]>1024||r[1]+r[3]>512){error="Native frame clear outside surface";return false;}
                D3D11_TEXTURE2D_DESC fill=td;fill.Width=r[2];fill.Height=r[3];ComPtr<ID3D11Texture2D> filledColour,filledKnown;ComPtr<ID3D11RenderTargetView> cv,kv;fill.Format=DXGI_FORMAT_R8G8B8A8_UNORM;hr=s.device->CreateTexture2D(&fill,nullptr,filledColour.put());if(SUCCEEDED(hr)){hr=s.device->CreateRenderTargetView(filledColour.get(),nullptr,cv.put());}fill.Format=DXGI_FORMAT_R8_UINT;if(SUCCEEDED(hr)){hr=s.device->CreateTexture2D(&fill,nullptr,filledKnown.put());}if(SUCCEEDED(hr)){hr=s.device->CreateRenderTargetView(filledKnown.get(),nullptr,kv.put());}if(FAILED(hr)){error=hresult_error("Native frame clear target",hr,s.device.get());return false;}
                float colour[4]{0,0,0,1};for(unsigned c=0;c<3;++c){const unsigned q=op.colour[c]>>3;colour[c]=float((q*527+23)>>6)/255.f;}const float one[4]{1,1,1,1};s.context->ClearRenderTargetView(cv.get(),colour);s.context->ClearRenderTargetView(kv.get(),one);s.context->CopySubresourceRegion(result->colour.get(),0,r[0],r[1],0,filledColour.get(),0,nullptr);s.context->CopySubresourceRegion(result->known.get(),0,r[0],r[1],0,filledKnown.get(),0,nullptr);continue;
            }
            if(op.kind==NativePacketDrawOp::Copy){const auto& r=op.rectangle;D3D11_TEXTURE2D_DESC copy=td;copy.Width=r[4];copy.Height=r[5];copy.BindFlags=0;const D3D11_BOX box{r[0],r[1],0,r[0]+r[4],r[1]+r[5],1};
                for(unsigned k=0;k<2;++k){copy.Format=k?DXGI_FORMAT_R8_UINT:DXGI_FORMAT_R8G8B8A8_UNORM;ComPtr<ID3D11Texture2D> temp;hr=s.device->CreateTexture2D(&copy,nullptr,temp.put());if(FAILED(hr)){error=hresult_error("Native ordered image copy",hr,s.device.get());return false;}auto* target=k?result->known.get():result->colour.get();s.context->CopySubresourceRegion(temp.get(),0,0,0,0,target,0,&box);s.context->CopySubresourceRegion(target,0,r[2],r[3],0,temp.get(),0,nullptr);}continue;
            }
            const auto& a=op.state;D3D11_RECT scissor{LONG(std::min(a[0]&1023u,1024u)),LONG(std::min((a[0]>>10)&1023u,512u)),LONG(std::min((a[1]&1023u)+1,1024u)),LONG(std::min(((a[1]>>10)&1023u)+1,512u))};
            if(scissor.right<=scissor.left||scissor.bottom<=scissor.top||!op.vertex_count){startVertex+=op.vertex_count;continue;}
            if(op.semi||picture(op)){if(op.semi)s.context->CopyResource(background.get(),result->colour.get());s.context->CopyResource(backgroundKnown.get(),result->known.get());}
#ifdef HP1_FRAMEBUFFER_FEEDBACK_FIXTURE
            if(feedback(op)){
                std::vector<std::uint8_t> pixels;if(!readback_native_rgba(s.device.get(),s.context.get(),background.get(),1024,512,pixels,error))return false;
                std::vector<std::uint16_t> words(1024*512);for(unsigned j=0;j<words.size();++j)words[j]=std::uint16_t((pixels[4*j]>>3)|((pixels[4*j+1]>>3)<<5)|((pixels[4*j+2]>>3)<<10));
                s.feedback_backgrounds.emplace_back(op.source_address,std::move(words));
            }
#endif
            const std::array<std::uint32_t,8> data{a[3]&0xffffu,a[4]&0xfffffu,(op.textured?1u:0)|(op.raw?2u:0)|(op.semi?4u:0)|(op.dither?8u:0)|(reflects(op)?16u:0)|((fontPalette(op)||bookPalette(op))?32u:0)|(bookPalette(op)?128u:0)|(feedback(op)?64u:0)|(picture(op)?256u:0),op.clut,1024,512,image?image->snapshot.height:0,0};s.context->UpdateSubresource(parameters.get(),0,nullptr,data.data(),0,0);
            ID3D11RenderTargetView* targets[2]{colourView.get(),knownView.get()};auto* uav=faults.get();s.context->OMSetRenderTargetsAndUnorderedAccessViews(2,targets,nullptr,2,1,&uav,nullptr);s.context->OMSetDepthStencilState(depthState.get(),0);s.context->OMSetBlendState(nullptr,nullptr,0xffffffffu);
            const D3D11_VIEWPORT viewport{0,0,1024,512,0,1};s.context->RSSetViewports(1,&viewport);s.context->RSSetScissorRects(1,&scissor);s.context->RSSetState(rasterState.get());s.context->IASetInputLayout(layout.get());s.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);const UINT stride=sizeof(NativePacketVertex),offset=0;auto* vb=vertexBuffer.get();s.context->IASetVertexBuffers(0,1,&vb,&stride,&offset);s.context->VSSetShader(vs.get(),nullptr,0);s.context->PSSetShader(ps.get(),nullptr,0);auto* cb=parameters.get();s.context->PSSetConstantBuffers(0,1,&cb);
            ID3D11ShaderResourceView* views[7]{op.textured&&!reflects(op)&&!feedback(op)&&!picture(op)?image->words_view.get():nullptr,op.textured&&!reflects(op)&&!feedback(op)&&!picture(op)?image->known_view.get():nullptr,op.semi?backgroundView.get():nullptr,(op.semi||picture(op))?backgroundKnownView.get():nullptr,reflects(op)?reflectionBitmap->view.get():nullptr,reflects(op)?reflectionPalette->view.get():nullptr,(feedback(op)||picture(op))?s.source_scanout.source.get():nullptr};s.context->PSSetShaderResources(0,7,views);s.context->Draw(op.vertex_count,startVertex);startVertex+=op.vertex_count;
        }
        s.context->ClearState();s.context->CopyResource(faultReadback.get(),faultBuffer.get());if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(faultReadback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read native packet sampler faults",hr,s.device.get());return false;}const auto fault=*static_cast<const std::uint32_t*>(mapped.pData);const bool bookDeferred=static_cast<const std::uint32_t*>(mapped.pData)[1]!=0;s.context->Unmap(faultReadback.get(),0);if(fault){
            if(image&&!frame.book_commands_.empty()){
                for(const unsigned clut:{0x3ff0u,0x7ff0u,0x7fe0u}){
                    const unsigned x=(clut&63u)*16,y=clut>>6;unsigned count=0;
                    for(unsigned c=0;c<256;++c){const auto at=(y+512*((x+c-512)/256))*512+2*((x+c-512)%256);
                        if(at+2<=image->source.page.size()&&(image->source.page_known.empty()||(image->source.page_known[at]&&image->source.page_known[at+1])))++count;}
                    std::printf("SOURCE_BOOK_GPU_FAULT clut=%X known_words=%u/256 book_commands=%zu\n",clut,count,frame.book_commands_.size());
                }
            }
            error="Native packet shader refused unknown/out-of-asset sample: "+std::to_string(fault);return false;
        }
        if(!validate())return false;
        result->snapshot.loading_candidate=loading;result->snapshot.device=frame.device_;result->snapshot.scene_owner=frame.scene_.owner;result->snapshot.nodes=plan.nodes;result->snapshot.commands=plan.commands;result->snapshot.primitives=plan.primitives;result->snapshot.triangles=plan.triangles;result->snapshot.textured=plan.textured;result->snapshot.semi=plan.semi;result->snapshot.draw_index=plan.frame.display_index;result->snapshot.gpu_completed=true;
        OwnedNativePacketDraw checked;checked.state_=result;std::vector<std::uint8_t> checkedPixels,checkedKnown;
        std::vector<std::uint8_t> checkedStp;
        if(!readback_source_packet_candidate(checked,checkedPixels,checkedKnown,error,&checkedStp))return false;
        if(bookDeferred){
            std::vector<std::array<unsigned,4>> clips;
            for(const auto& op:plan.operations)if(bookPalette(op)){
                const std::array<unsigned,4> clip{op.state[0]&1023u,std::min(512u,(op.state[0]>>10)&1023u),std::min(1024u,(op.state[1]&1023u)+1),std::min(512u,((op.state[1]>>10)&1023u)+1)};
                if(std::find(clips.begin(),clips.end(),clip)==clips.end())clips.push_back(clip);
            }
            for(const auto& clip:clips)for(unsigned y=clip[1];y<clip[3];++y)for(unsigned x=clip[0];x<clip[2];++x)if(!checkedKnown[1024*y+x]){
                error="Book GPU has visible unresolved source texels at "+std::to_string(x)+","+std::to_string(y);return false;
            }
            std::printf("SOURCE_BOOK_GPU_OVERDRAW cpu=%llu hidden_unknown=1 all_book_clip_pixels_known=1\n",static_cast<unsigned long long>(frame.cpu_ordinal_));
        }
        result->snapshot.framebuffer_feedback=feedbackCount;for(auto value:checkedStp)result->snapshot.framebuffer_bit15_pixels+=value;
        for(auto value:checkedKnown){if(value>1){error="Native packet pixel-known value invalid";return false;}result->snapshot.known_pixels+=value;}
        out.state_=std::move(result);error.clear();return true;
    }catch(const std::bad_alloc&){error="Native packet draw allocation refused before output publication";return false;}
}
bool RendererD3D11::readback_source_packet_candidate(const OwnedNativePacketDraw& image,std::vector<std::uint8_t>& rgba,std::vector<std::uint8_t>& known,std::string& error,std::vector<std::uint8_t>* framebuffer_bit15){
    if(!state_||!device_healthy()||!image.state_||image.state_->device.get()!=state_->device.get()||!image.snapshot().gpu_completed){error="Packet readback requires actual same-device draw capability";return false;}
    std::vector<std::uint8_t> pixels;if(!readback_native_rgba(state_->device.get(),state_->context.get(),image.state_->colour.get(),1024,512,pixels,error))return false;
    D3D11_TEXTURE2D_DESC desc{};image.state_->known->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ComPtr<ID3D11Texture2D> staging;auto hr=state_->device->CreateTexture2D(&desc,nullptr,staging.put());if(FAILED(hr)){error=hresult_error("Create packet knownness readback",hr,state_->device.get());return false;}
    state_->context->CopyResource(staging.get(),image.state_->known.get());D3D11_MAPPED_SUBRESOURCE mapped{};hr=state_->context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Map packet knownness",hr,state_->device.get());return false;}
    std::vector<std::uint8_t> mask(1024*512);for(unsigned y=0;y<512;++y)std::memcpy(mask.data()+1024*y,static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch,1024);state_->context->Unmap(staging.get(),0);
    std::vector<std::uint8_t> bits;if(framebuffer_bit15)bits.resize(mask.size());
    for(unsigned j=0;j<mask.size();++j){if(mask[j]!=0&&mask[j]!=1&&mask[j]!=3){error="Framebuffer ownership/STP encoding invalid";return false;}if(framebuffer_bit15)bits[j]=(mask[j]>>1)&1;mask[j]&=1;}
    rgba=std::move(pixels);known=std::move(mask);if(framebuffer_bit15)*framebuffer_bit15=std::move(bits);error.clear();return true;
}

std::uint64_t RendererD3D11::source_image_uploads()const noexcept{return state_?state_->source_image_uploads:0;}
const NativeGraphicsGameFrameSnapshot* RendererD3D11::source_game_frame()const noexcept{
    return state_&&state_->source_game_frame.frames?&state_->source_game_frame:nullptr;
}
const NativeGraphicsGamePendingSnapshot* RendererD3D11::source_game_frame_pending()const noexcept{
    return state_&&state_->source_pending_frame?&state_->source_pending_frame->state:nullptr;
}
bool RendererD3D11::complete_source_draw_sync(std::string& error)const{
    if(!state_||!device_healthy()||state_->frame_open||state_->source_pending_frame||state_->source_game_frame_failed||
       state_->source_draw_failed||state_->source_first_frame_failed||state_->source_first_submission_failed||state_->source_graphics_tail_failed){
        error="Source DrawSync requires completed healthy native GPU owners";return false;
    }
    std::array<std::uint8_t,128> queue;
    if(!state_->source_sdk.snapshot().full_startup_completed||!native_graphics_quiescent_queue_state(state_->source_sdk.snapshot(),queue,error))return false;
    // Every producer on this device publishes only after its real EVENT fence.
    // No queued source work exists under the normal/null-callback contract.
    error.clear();return true;
}
bool RendererD3D11::observe_source_loading_scene(const NativeLoadingSceneLease& lease,std::string& error){
    if(!state_||!device_healthy()||!lease.current()){error="Loading scene lease is expired/foreign-thread";return false;}
    const auto snapshot=lease.snapshot();const auto borrowed=lease.state_.lock();auto& s=*state_;
    if(snapshot.device!=s.source_sdk.snapshot().device_identity||!borrowed||!borrowed->texture->snapshot().gpu_image.state_||
       borrowed->texture->snapshot().gpu_image.state_->device.get()!=s.device.get()||!snapshot.FINU_enable_write_observed||
       snapshot.temporary_packet_bases!=std::array<std::uint32_t,2>{0x1ed800,0x1eb000}){error="Loading scene resources belong to another device/FINU producer";return false;}
    auto trace=s.loading_scene_trace;if(trace.observations==UINT64_MAX||trace.FINU_returns==UINT64_MAX||trace.DPSX_progress_observations==UINT64_MAX||trace.loader_returns==UINT64_MAX){error="Loading producer trace exhausted";return false;}
    if((!snapshot.archive_serial&&(snapshot.revision!=1||s.loading_scene_serial==UINT64_MAX))||(snapshot.archive_serial&&snapshot.archive_serial!=s.loading_scene_serial)){error="Loading scene lease is from another archive epoch";return false;}
    if(snapshot.post_entry_boundaries){
        if(!snapshot.loader_returned||snapshot.post_entry_boundaries!=trace.last.post_entry_boundaries+1||
           snapshot.post_entry_phase!=snapshot.post_entry_boundaries||snapshot.archive_serial!=trace.last.archive_serial||
           trace.post_loader_observations==UINT64_MAX){error="Loading post-entry observation skipped/repeated a real boundary";return false;}
        ++trace.post_loader_observations;
    }
    ++trace.observations;if(snapshot.revision==1)++trace.FINU_returns;
    if(snapshot.last_dpsx_progress_known&&snapshot.last_dpsx_progress_pc!=trace.last.last_dpsx_progress_pc)++trace.DPSX_progress_observations;
    if(snapshot.loader_returned&&(!trace.last.loader_returned||snapshot.archive_serial!=trace.last.archive_serial))++trace.loader_returns;
    trace.last=snapshot;
    if(!snapshot.archive_serial){
        auto& order=s.source_ordering.state_;
        if(!order.initialized||order.device!=snapshot.device||order.revision==UINT64_MAX||order.arena_bindings==UINT64_MAX){error="FINU temporary binding needs current process OT";return false;}
        retire_source_loading_scene();borrowed->snapshot.archive_serial=++s.loading_scene_serial;trace.last.archive_serial=s.loading_scene_serial;
        order.frame.packet_bases=snapshot.temporary_packet_bases;order.frame.packet_bases_known.set();order.loading_binding=true;order.loading_archive=snapshot.process_archive;++order.revision;++order.arena_bindings;
    }
    s.loading_scene_trace=trace;s.loading_scene_lease=lease;
    std::printf("SOURCE_LOADING_SCENE archive=%llu revision=%llu mode=%u FINU_enable=1 DPSX_writer_known=%u last_DPSX_progress=%u pc=%X loader_returned=%u IRQ_history_completed=%u\n",static_cast<unsigned long long>(trace.last.archive_serial),static_cast<unsigned long long>(snapshot.revision),snapshot.mode,snapshot.last_dpsx_progress_known?1u:0u,snapshot.last_dpsx_progress,snapshot.last_dpsx_progress_pc,snapshot.loader_returned?1u:0u,(source_loading_process().native_loading_callbacks_enabled&&source_loading_process().IRQ_history_completed)?1u:0u);
    error.clear();return true;
}
NativeLoadingSceneLease RendererD3D11::source_loading_scene_lease()const{return state_?state_->loading_scene_lease:NativeLoadingSceneLease{};}
void RendererD3D11::retire_source_loading_scene()noexcept{if(state_){if(auto prior=state_->loading_scene_lease.state_.lock())prior->active=false;}}
NativeLoadingSceneTrace RendererD3D11::source_loading_scene_trace()const{auto trace=state_?state_->loading_scene_trace:NativeLoadingSceneTrace{};trace.last.current=state_&&state_->loading_scene_lease.current();return trace;}
bool RendererD3D11::prepare_source_loading_packets(const std::filesystem::path& gam,const NativeLoadingSceneLease& lease,OwnedNativeLoadingPackets& out,std::string& error){
    return prepare_source_loading_packets_impl(gam,lease,out,error,true);
}
bool RendererD3D11::service_source_loading_callbacks(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||!state_->loading_process.snapshot().native_loading_callbacks_enabled){error="Native loading callback service was not enabled at cold boot";return false;}
    NativePresentationClockSnapshot clock;if(!sample_source_presentation_clock(clock,error))return false;
    // Finite batch from this genuine monotonic observation. Rendering time is
    // sampled at the NEXT native producer boundary,not a recursive IRQ loop.
    while(state_->loading_process.snapshot().clock_callbacks<clock.callbacks){
        const auto before=state_->loading_process.snapshot();
        if(!before.gate_known||!before.toggle_known||!before.IRQ_history_completed||before.revision==UINT64_MAX||before.completed_loading_callbacks==UINT64_MAX){error="Loading callback needs uninterrupted known native process history";return false;}
        if(!before.gate_79190){error="Inactive loading IRQ batch must be consumed by the sole clock observer";return false;}
        const auto lease=state_->loading_scene_lease;
        if(!lease.current()||lease.snapshot().process_archive!=before.archives){error="Active loading IRQ has no current actual FINU resource scope";return false;}
        NativeLoadingCallbackInput input;input.toggle_78a60=before.toggle_78a60;input.loading_after_140f0=before.gate_79190;input.string82_pointer=lease.snapshot().string82_pointer;input.toggle_known=input.loading_after_140f0_known=input.string82_known=true;
        NativeLoadingCallbackPlan body;if(!plan_native_loading_callback(state_->loading_callback_profile,input,body,error))return false;
        NativeLoadingIrqSuffixPlan suffix;if(!plan_native_loading_irq_suffix(state_->loading_callback_profile,before.gate_79190,true,before.gate_79190,true,suffix,error))return false;
        auto after=before;after.toggle_78a60=body.after_toggle;after.toggle_writer=body.writes.front().pc;after.gate_79190=suffix.after_loading;
        if(!suffix.writes.empty())after.gate_writer=suffix.writes.back().pc;
        ++after.clock_callbacks;++after.completed_loading_callbacks;++after.revision;
        if(body.draw_requested){
            if(after.completed_GPU_callbacks==UINT64_MAX||(body.text_requested&&after.completed_text_callbacks==UINT64_MAX)){error="Loading GPU callback count exhausted";return false;}
            ++after.completed_GPU_callbacks;after.completed_text_callbacks+=body.text_requested;
            OwnedNativeLoadingPackets packets;if(!prepare_source_loading_packets_impl(gam,lease,packets,error,body.text_requested))return false;
            auto ordering=state_->source_ordering.snapshot();ordering.frame=packets.state_->ordering.after;
            NativeGraphicsGameFrameProfile profile;NativeGraphicsGameFramePlan plan;
            if(!prepare_native_graphics_game_frame(gam,profile,error)||!plan_native_graphics_loading_frame(profile,state_->source_layout.snapshot(),ordering,state_->source_sdk.snapshot(),state_->source_display,state_->source_draw_state,lease.snapshot().mode,true,plan,error))return false;
            OwnedNativeLoadingPrefix prefix;if(!prepare_source_loading_prefix_impl(std::move(plan),&packets,prefix,error))return false;
            OwnedNativePacketDraw draw;if(!render_source_loading_packets(gam,packets,draw,error)||!publish_source_loading_callback(prefix,draw,after,error))return false;
            bool displayed=false;if(!begin_frame(error)||!draw_source_display(error)||!present(false,error,&displayed))return false;
            if(displayed&&state_->loading_display.window_presents!=UINT64_MAX)++state_->loading_display.window_presents;
        }else state_->loading_process.state_=after;
        const auto current=source_loading_process();
        std::printf("SOURCE_LOADING_IRQ callback=%llu GPU=%u text=%u gate=%u toggle=%u clock_callbacks=%llu pending=%llu counter_not_duplicated=1\n",static_cast<unsigned long long>(current.completed_loading_callbacks),body.draw_requested?1u:0u,body.text_requested?1u:0u,current.gate_79190,current.toggle_78a60,static_cast<unsigned long long>(current.clock_callbacks),static_cast<unsigned long long>(current.pending_IRQ_opportunities));
    }
    if(auto scope=state_->loading_scene_lease.state_.lock()){
        scope->snapshot.IRQ_history_completed=source_loading_process().IRQ_history_completed;state_->loading_scene_trace.last=scope->snapshot;
    }
    error.clear();return true;
}
bool RendererD3D11::publish_source_loading_callback(const OwnedNativeLoadingPrefix& prefix,const OwnedNativePacketDraw& image,const NativeLoadingProcessSnapshot& after,std::string& error){
    if(!complete_source_draw_sync(error)||!validate_source_loading_prefix(prefix,error)||!prefix.state_->packets||!image.state_||!image.state_->frame||!image.snapshot().loading_candidate||!image.snapshot().gpu_completed){if(error.empty())error="Loading publication requires completed closed prefix/draw capabilities";return false;}
    const auto& frame=*image.state_->frame;auto& s=*state_;const auto before=s.loading_process.snapshot();
    if(!frame.loading_packets_||!frame.loading_font_||frame.loading_packets_->state_!=prefix.state_->packets->state_||!validate_source_loading_packets(*frame.loading_packets_,error)||
       frame.begin_.after.index!=prefix.snapshot().ordering_index||frame.layout_.layout.bytes!=prefix.state_->plan.after.bytes||frame.sdk_.bytes!=prefix.state_->plan.sdk_after||
       after.clock_callbacks!=before.clock_callbacks+1||after.clock_callbacks>s.presentation_clock.snapshot().callbacks||after.completed_loading_callbacks!=before.completed_loading_callbacks+1||after.completed_GPU_callbacks!=before.completed_GPU_callbacks+1||after.device!=before.device||!before.native_loading_callbacks_enabled){if(error.empty())error="Loading publication differs from current source callback/owners";return false;}
    const auto scope=frame.loading_packets_->state_->lease.state_.lock();
    if(!scope||!scope->prepare||!scope->accept||!scope->consumer||scope->snapshot.revision==UINT64_MAX){error="Loading resource publication has no live native owner";return false;}
    try{
        NativeLoadingSceneLease::ResourcePublication resources;
        if(!scope->prepare(scope->consumer,*frame.loading_font_,frame.image_.state_->source,frame.image_,frame.storage_.snapshot(),resources,error))return false;
        std::vector<std::uint8_t> candidate,mask,bits,scanout;
        if(!readback_source_packet_candidate(image,candidate,mask,error,&bits)||!readback_source_loading_prefix(prefix,scanout,error))return false;
        std::bitset<1024*512> known,stp;for(unsigned i=0;i<mask.size();++i){known[i]=mask[i]!=0;stp[i]=bits[i]!=0;}
        auto bank=s.source_layout.snapshot();auto ordering=s.source_ordering.snapshot();auto sdk=s.source_sdk.snapshot();auto display=s.source_display;
        if(bank.revision==UINT64_MAX||ordering.revision==UINT64_MAX||sdk.fence_sequence>UINT64_MAX-2||bank.applied_source_stores>UINT_MAX-prefix.state_->plan.stores){error="Loading graphics publication exhausted";return false;}
        bank.layout=prefix.state_->plan.after;bank.display_index=prefix.snapshot().display_index;++bank.revision;bank.applied_source_stores+=prefix.state_->plan.stores;
        ordering.frame=frame.begin_.after;++ordering.revision;sdk.bytes=prefix.state_->plan.sdk_after;sdk.clear_scratch=prefix.state_->plan.scratch;sdk.clear_scratch_known=prefix.state_->plan.scratch_known;sdk.fence_sequence+=2;sdk.source_known_pixels=unsigned(known.count());
        display.parameters=prefix.state_->plan.display_parameters;display.controls=prefix.state_->plan.controls;display.fence=sdk.fence_sequence-1;display.output_known_pixels=512*256;
        ComPtr<ID3D11Buffer> parameters,drawParameters;if(!create_scanout_parameters(s.device.get(),display.parameters,parameters,error))return false;
        std::array<std::uint32_t,8> drawWords{};std::copy(image.state_->draw_after.begin(),image.state_->draw_after.end(),drawWords.begin());
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;D3D11_SUBRESOURCE_DATA data{};data.pSysMem=drawWords.data();auto hr=s.device->CreateBuffer(&bd,&data,drawParameters.put());
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());if(FAILED(hr)){error=hresult_error("Prepare loading publication",hr,s.device.get());return false;}
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error)||!validate_source_loading_packets(*frame.loading_packets_,error))return false;
        s.source_draw_failed=true;s.context->ClearState();s.context->CopyResource(s.source_scanout.output.get(),prefix.state_->output.get());s.context->CopyResource(s.source_surface.get(),image.state_->colour.get());
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        std::vector<std::uint8_t> actual,displayed;
        if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||!readback_native_rgba(s.device.get(),s.context.get(),s.source_scanout.output.get(),512,256,displayed,error)||actual!=candidate||displayed!=scanout){if(error.empty())error="Loading published GPU images differ from completed candidates";return false;}
        // All allocation and GPU checks precede the single no-throw CPU commit.
        scope->accept(scope->consumer,std::move(resources));++scope->snapshot.revision;
        NativeLoadingSceneLease renewed;renewed.state_=scope;renewed.revision_=scope->snapshot.revision;
        s.loading_scene_lease=renewed;s.source_layout.state_=std::move(bank);s.source_ordering.state_=std::move(ordering);s.source_sdk.state_=std::move(sdk);s.source_display=display;s.source_draw_state=image.state_->draw_after;s.source_scanout.parameters=std::move(parameters);s.source_draw_parameters=std::move(drawParameters);s.source_pixel_known=known;s.source_pixel_stp=stp;s.loading_process.state_=after;s.source_draw_failed=false;
        s.loading_display.published=true;s.loading_display.device=after.device;s.loading_display.fence=s.source_sdk.snapshot().fence_sequence;s.loading_display.GPU_callbacks=after.completed_GPU_callbacks;
        error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading publication: ")+ex.what();return false;}
}
bool RendererD3D11::prepare_source_loading_packets_impl(const std::filesystem::path& gam,const NativeLoadingSceneLease& lease,OwnedNativeLoadingPackets& out,std::string& error,bool textRequested){
    if(!state_||!device_healthy()||out.state_||!lease.current()||state_->frame_open||state_->source_pending_frame){error="Loading packet preparation requires fresh output,current resources and idle renderer";return false;}
    const auto borrowed=lease.state_.lock();const auto snapshot=lease.snapshot();const auto& process=state_->loading_process.snapshot();const auto& order=state_->source_ordering.snapshot();
    if(!borrowed||snapshot.device!=state_->source_sdk.snapshot().device_identity||snapshot.process_archive!=process.archives||!process.initialized||!process.ordering_inputs_known||!process.progress_known||!order.initialized||order.device!=snapshot.device||!order.frame.index_known||snapshot.temporary_bytes_each!=4096){error="Loading packet preparation lacks same process/FINU/OT inputs";return false;}
    NativeOrderingFrameProfile orderingProfile;NativeLoadingTextProfile loadingProfile;NativeFinuGlyphProfile glyph;
    if(!prepare_native_ordering_frame(gam,orderingProfile,error)||!prepare_native_loading_text(gam,loadingProfile,error)||!prepare_native_finu_glyph(gam,glyph,error))return false;
    try{
        auto candidate=std::make_shared<OwnedNativeLoadingPackets::State>();candidate->lease=lease;candidate->storage=borrowed->temporary_packets;
        NativeOrderingFrameInput input;input.before=order.frame;input.before.packet_bases=snapshot.temporary_packet_bases;input.before.packet_bases_known.set();
        input.scene_gate=process.scene_gate_7c78c;input.render_flags=process.flags_7915c;input.depth_cutoff=process.cutoff_7c7e0;input.scene_gate_known=input.render_flags_known=input.depth_cutoff_known=input.sdk_debug_known=true;input.sdk_debug_level=state_->source_sdk.snapshot().bytes[2];
        if(!plan_native_ordering_frame(orderingProfile,input,candidate->ordering,error))return false;
        auto& after=candidate->ordering.after;auto& buffer=candidate->storage.buffers[after.index];
        if(buffer.base!=after.packet_bases[after.index]||buffer.bytes.size()!=4096||buffer.known.size()!=4096){error="Loading temporary backing differs from actual FINU buffers";return false;}
        const auto& font=borrowed->font->snapshot();NativeFinuGlyphInput text;text.font=&font;text.font_x=unsigned(font.cache_palette.snapshot().source_x)+16u;text.font_y=unsigned(font.cache_palette.snapshot().source_y)-65u;text.coordinates_known=text.frame_known=true;
        text.index=after.index;text.table_coordinate=after.current_table;text.head=after.tables[after.index].words[0];text.cursor=after.packet_cursors[after.index];text.buffer_base=buffer.base;text.buffer_bytes=unsigned(buffer.bytes.size());
        auto label=borrowed->language->snapshot().strings.entries[82].glyphs;
        if(label.empty()||label.back()!=0)label.push_back(0);
        if(textRequested){if(!plan_native_loading_text(loadingProfile,glyph,text,process.progress_7918c,true,label,candidate->text,error))return false;}
        else{candidate->text.font=font;candidate->text.cursor=text.cursor;candidate->text.head=text.head;candidate->text.known=true;}
        const auto& plan=candidate->text;
        for(const auto& w:plan.writes)if(w.coordinate>=buffer.base&&std::uint64_t(w.coordinate)+w.width<=std::uint64_t(buffer.base)+buffer.bytes.size()){
            for(unsigned i=0;i<w.width;++i){const auto at=w.coordinate-buffer.base+i;buffer.bytes[at]=std::uint8_t(w.value>>(8*i));buffer.known[at]=1;}
        }
        after.packet_cursors[after.index]=plan.cursor;after.tables[after.index].words[0]=plan.head;after.tables[after.index].known.set(0);
        if(candidate->storage.revision==UINT64_MAX||candidate->storage.emitted_packets>UINT64_MAX-2ull*plan.emitted){error="Loading temporary packet metadata exhausted";return false;}
        candidate->storage.emitted_packets+=2ull*plan.emitted;++candidate->storage.revision;
        auto& receipt=candidate->snapshot;receipt.prepared=true;receipt.device=snapshot.device;receipt.archive=process.archives;receipt.lease_revision=snapshot.revision;receipt.ordering_revision=order.revision;receipt.inputs_revision=process.ordering_inputs_revision;
        receipt.index=after.index;receipt.base=buffer.base;receipt.capacity=unsigned(buffer.bytes.size());receipt.cursor=plan.cursor;receipt.progress=process.progress_7918c;receipt.progress_writer=process.progress_writer;receipt.scene_gate=input.scene_gate;receipt.flags=input.render_flags;receipt.cutoff=input.depth_cutoff;
        receipt.glyphs=plan.glyphs;receipt.emitted=plan.emitted;receipt.cache_misses=plan.misses;receipt.cutoff_bucket=candidate->ordering.cutoff_bucket;receipt.cutoff_applied=candidate->ordering.cutoff_applied;
        candidate->SDK_fence=state_->source_sdk.snapshot().fence_sequence;candidate->layout_revision=state_->source_layout.snapshot().revision;candidate->process_revision=process.revision;
        OwnedNativeLoadingPackets checked;checked.state_=candidate;if(!validate_source_loading_packets(checked,error))return false;out=std::move(checked);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Loading packet preparation: ")+ex.what();return false;}
}
bool RendererD3D11::validate_source_loading_packets(const OwnedNativeLoadingPackets& packets,std::string& error)const{
    if(!state_||!device_healthy()||!packets.state_||!packets.snapshot().prepared||!packets.state_->lease.current()||state_->frame_open||state_->source_pending_frame){error="Loading packets have no current idle resource lifetime";return false;}
    const auto& p=*packets.state_;const auto& live=state_->loading_process.snapshot();
    if(p.snapshot.device!=state_->source_sdk.snapshot().device_identity||p.snapshot.archive!=live.archives||p.snapshot.ordering_revision!=state_->source_ordering.snapshot().revision||p.snapshot.inputs_revision!=live.ordering_inputs_revision||p.process_revision!=live.revision||p.SDK_fence!=state_->source_sdk.snapshot().fence_sequence||p.layout_revision!=state_->source_layout.snapshot().revision){error="Loading packets became stale after process/OT/layout/SDK change";return false;}
    error.clear();return true;
}
bool RendererD3D11::render_source_loading_packets(const std::filesystem::path& gam,const OwnedNativeLoadingPackets& packets,OwnedNativePacketDraw& out,std::string& error){
    if(out.state_||!complete_source_draw_sync(error)||!validate_source_loading_packets(packets,error))return false;
    const auto resources=packets.state_->lease.state_.lock();if(!resources){error="Loading draw lost FINU resources";return false;}
    const auto& live=*state_;const auto& scene=packets.state_->lease.snapshot();
    if(scene.mode!=3||!live.source_ordering.snapshot().loading_binding||live.source_ordering.snapshot().loading_archive!=scene.process_archive){error="Loading draw needs actual current mode3 FINU process binding";return false;}
    NativeGraphicsGameFrameProfile profile;NativeFinuGlyphProfile glyph;
    if(!prepare_native_graphics_game_frame(gam,profile,error)||!prepare_native_finu_glyph(gam,glyph,error))return false;
    try{
        auto ordering=live.source_ordering.snapshot();ordering.frame=packets.state_->ordering.after;
        NativeGraphicsGameFramePlan prefix;if(!plan_native_graphics_loading_frame(profile,live.source_layout.snapshot(),ordering,live.source_sdk.snapshot(),live.source_display,live.source_draw_state,scene.mode,true,prefix,error))return false;
        NativeFinuFlushPlan flush;if(!plan_native_finu_flush(glyph,packets.state_->text.font,flush,error))return false;
        TpsxImage image;if(!compose_native_finu_image(glyph,packets.state_->text.font,resources->texture->snapshot().image,!resources->font->snapshot().glyph_resources_bound,flush.upload,image,error))return false;
        NativeGraphicsPacketFrame frame;if(!upload_tpsx_image(image,frame.image_,error))return false;
        auto font=std::make_shared<FinuLoadPrefixSnapshot>(std::move(flush.font));font->glyph_resources_bound=true;
        if(flush.upload&&font->glyph_uploads==UINT64_MAX){error="Loading font upload count exhausted";return false;}font->glyph_uploads+=flush.upload;
        frame.loading_packets_=std::make_shared<const OwnedNativeLoadingPackets>(packets);frame.loading_font_=std::move(font);
        frame.begin_=packets.state_->ordering;frame.begin_.after=prefix.source.ordering;frame.stage_loading_storage(packets.state_->storage);
        frame.layout_=live.source_layout.snapshot();frame.layout_.layout=prefix.after;frame.layout_.display_index=prefix.source.display_index;
        frame.sdk_=live.source_sdk.snapshot();frame.sdk_.bytes=prefix.sdk_after;frame.sdk_.clear_scratch=prefix.scratch;frame.sdk_.clear_scratch_known=prefix.scratch_known;
        frame.display_=live.source_display;frame.draw_=live.source_draw_state;frame.gam_=gam;frame.renderer_=this;frame.device_=scene.device;
        frame.font_sequence_=resources->font->snapshot().last_sequence;frame.glyph_commands_=packets.state_->text.glyph_commands;
        frame.ordering_revision_=live.source_ordering.snapshot().revision;frame.layout_revision_=live.source_layout.snapshot().revision;frame.fence_=live.source_sdk.snapshot().fence_sequence;
        // Shared renderer executes the actual typed OT commands on PRIVATE
        // targets. CPU11630 and55B84 upload are prepared,not published as an
        // IRQ/display completion. No ordinary wait/clear or actor receipt.
        return render_source_packet_candidate_impl(frame,nullptr,out,error);
    }catch(const std::exception& ex){error=std::string("Loading GPU candidate: ")+ex.what();return false;}
}
bool RendererD3D11::validate_source_loading_prefix(const OwnedNativeLoadingPrefix& prefix,std::string& error)const{
    if(!complete_source_draw_sync(error))return false;
    if(!state_||!device_healthy()||state_->frame_open||state_->source_pending_frame||!prefix.state_||!prefix.snapshot().gpu_completed||prefix.snapshot().published||
       prefix.state_->device.get()!=state_->device.get()||!prefix.state_->plan.ready||!prefix.state_->plan.alternate||prefix.state_->plan.clear){
        error="Loading prefix requires its completed private same-device11630 candidate";return false;}
    const auto& s=*state_;const auto& p=prefix.snapshot();
    if(prefix.state_->packets&&!validate_source_loading_packets(*prefix.state_->packets,error))return false;
    if(p.device!=s.source_sdk.snapshot().device_identity||p.fence!=s.source_sdk.snapshot().fence_sequence||p.layout_revision!=s.source_layout.snapshot().revision||
       p.ordering_revision!=s.source_ordering.snapshot().revision||p.ordinary_frames!=s.source_game_frame.frames||
       p.display_index!=(s.source_layout.snapshot().display_index^1u)||p.ordering_index!=(prefix.state_->packets?prefix.state_->packets->ordering()->after.index:s.source_ordering.snapshot().frame.index)){
        error="Loading prefix became stale after source display/SDK/OT/frame publication";return false;}
    error.clear();return true;
}
bool RendererD3D11::readback_source_loading_prefix(const OwnedNativeLoadingPrefix& prefix,std::vector<std::uint8_t>& out,std::string& error)const{
    if(!validate_source_loading_prefix(prefix,error))return false;
    return readback_native_rgba(state_->device.get(),state_->context.get(),prefix.state_->output.get(),512,256,out,error);
}
bool RendererD3D11::prepare_source_loading_prefix(const std::filesystem::path& gam,std::uint32_t mode,bool modeKnown,OwnedNativeLoadingPrefix& out,std::string& error){
    if(!complete_source_draw_sync(error))return false;
    auto& s=*state_;NativeGraphicsGameFramePlan plan;
    if(!s.source_game_profile.ready&&!prepare_native_graphics_game_frame(gam,s.source_game_profile,error))return false;
    if(!plan_native_graphics_loading_frame(s.source_game_profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_display,s.source_draw_state,mode,modeKnown,plan,error))return false;
    return prepare_source_loading_prefix_impl(std::move(plan),nullptr,out,error);
}
bool RendererD3D11::prepare_source_loading_prefix_impl(NativeGraphicsGameFramePlan&& plan,const OwnedNativeLoadingPackets* packets,OwnedNativeLoadingPrefix& out,std::string& error){
    auto& s=*state_;
    if(out.state_||(packets&&!validate_source_loading_packets(*packets,error)))return false;
    const auto& region=plan.display_parameters;
    for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x)if(!s.source_pixel_known.test((region[1]+y)*1024+region[0]+x)){error="Loading prefix scanout consumed unknown previous pixels";return false;}
    try{
        auto candidate=std::make_shared<OwnedNativeLoadingPrefix::State>();candidate->plan=std::move(plan);
        if(packets)candidate->packets=std::make_shared<const OwnedNativeLoadingPackets>(*packets);
        s.device->AddRef();*candidate->device.put()=s.device.get();
        D3D11_TEXTURE2D_DESC td{};td.Width=512;td.Height=256;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        auto hr=s.device->CreateTexture2D(&td,nullptr,candidate->output.put());if(SUCCEEDED(hr))hr=s.device->CreateRenderTargetView(candidate->output.get(),nullptr,candidate->target.put());
        if(FAILED(hr)){error=hresult_error("Create private loading scanout",hr,s.device.get());return false;}
        if(!create_scanout_parameters(s.device.get(),candidate->plan.display_parameters,candidate->parameters,error))return false;
        ComPtr<ID3D11Texture2D> before,after,output;
        if(!prepare_native_rgba_staging(s.device.get(),s.source_surface.get(),1024,512,before,error)||
           !prepare_native_rgba_staging(s.device.get(),s.source_surface.get(),1024,512,after,error)||
           !prepare_native_rgba_staging(s.device.get(),candidate->output.get(),512,256,output,error))return false;
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=64;bd.Usage=D3D11_USAGE_STAGING;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ComPtr<ID3D11Buffer> parameters;
        hr=s.device->CreateBuffer(&bd,nullptr,parameters.put());D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;
        if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());
        if(FAILED(hr)){error=hresult_error("Create private loading completion",hr,s.device.get());return false;}
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error))return false;
        s.context->ClearState();s.context->CopyResource(before.get(),s.source_surface.get());
        // Reuse the existing device shader pipeline;11630 does not wait for
        // host VBlank and does not issue FillRect or touch the live scanout.
        draw_native_scanout(s.context.get(),s.source_scanout,512,256,candidate->target.get(),candidate->parameters.get());
        s.context->CopyResource(parameters.get(),candidate->parameters.get());s.context->CopyResource(output.get(),candidate->output.get());s.context->CopyResource(after.get(),s.source_surface.get());
        if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(parameters.get(),0,D3D11_MAP_READ,0,&mapped);
        if(FAILED(hr)){error=hresult_error("Read private loading parameters",hr,s.device.get());return false;}
        const bool match=std::memcmp(mapped.pData,candidate->plan.display_parameters.data(),64)==0;s.context->Unmap(parameters.get(),0);
        if(!match){error="Loading prefix GPU parameters differ";return false;}
        std::vector<std::uint8_t> previous,retained,scanned;
        if(!collect_native_rgba_staging(s.device.get(),s.context.get(),before.get(),1024,512,previous,error)||
           !collect_native_rgba_staging(s.device.get(),s.context.get(),after.get(),1024,512,retained,error)||
           !collect_native_rgba_staging(s.device.get(),s.context.get(),output.get(),512,256,scanned,error))return false;
        if(previous!=retained){error="Private loading prefix modified live source pixels";return false;}
        const auto& display=candidate->plan.display_parameters;
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){const auto a=4*(y*512+x),b=4*((display[1]+y)*1024+display[0]+x);
            for(unsigned c=0;c<3;++c)if(scanned[a+c]!=previous[b+c]){error="Private loading prefix scanout differs from selected source buffer";return false;}
            if(scanned[a+3]!=255){error="Private loading prefix scanout alpha differs";return false;}}
        auto& receipt=candidate->snapshot;receipt.gpu_completed=true;receipt.device=s.source_sdk.snapshot().device_identity;receipt.fence=s.source_sdk.snapshot().fence_sequence;
        receipt.layout_revision=s.source_layout.snapshot().revision;receipt.ordering_revision=s.source_ordering.snapshot().revision;receipt.ordinary_frames=s.source_game_frame.frames;
        receipt.display_index=candidate->plan.source.display_index;receipt.ordering_index=candidate->plan.source.ordering.index;receipt.known_pixels=512*256;
        out.state_=std::move(candidate);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("Private loading prefix: ")+ex.what();return false;}
}
bool RendererD3D11::begin_source_game_frame(const std::filesystem::path& gam,const NativeColdSceneContext& world,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||state_->source_game_frame_failed){error="Native frame prefix requires healthy idle output";return false;}
    auto& s=*state_;const auto* cpu=world.source_cpu_frame();const auto* phase=world.actor_frame_prefix();const auto* font=world.source_font();NativeGraphicsFrameScene scene;
    const auto* ui=world.source_game_over_frame();const bool uiReady=cpu&&cpu->ui_prefix&&ui&&ui->cpu_published&&ui->effects_returned&&!ui->failed&&!ui->return_value&&ui->ordinal==cpu->ordinal;
    if(!cpu||!cpu->published||(!uiReady&&(!phase||phase->active||phase->next_source_pc!=0x27748))||!font||!world.snapshot_source_frame_scene(scene,error)){
        if(error.empty())error="Native frame prefix requires actual completed CPU/actor phase before font flush";
        return false;
    }
    if(s.source_pending_frame){const auto& p=*s.source_pending_frame;
        if(p.state.cpu_ordinal!=cpu->ordinal||p.scene.owner!=scene.owner||p.scene.bases!=scene.bases||p.scene.allocation_sequence!=scene.allocation_sequence||p.state.fence!=s.source_sdk.snapshot().fence_sequence){error="Pending native prefix belongs to another presentation";return false;}
        error.clear();return true;
    }
    if(const auto* flushed=world.source_font_frame();flushed&&flushed->cpu_ordinal==cpu->ordinal){error="Native prefix must precede this presentation's55B84 font phase";return false;}
    const auto* window=world.source_window_text_frame();
    if(cpu->near_pending||cpu->pending_texture_resources||(!uiReady&&(!window||window->sequence<cpu->publication_sequence||window->pending_ui))){error="Native prefix requires qualified near/resource/window producers before display";return false;}
    if(s.source_game_frame.frames&&s.source_game_frame.cpu_ordinal==cpu->ordinal){error="Native frame already completed this CPU presentation";return false;}
    if(!complete_source_draw_sync(error))return false;
    if(s.source_ordering.snapshot().revision!=cpu->ordering_revision||s.source_ordering.snapshot().frame.index!=cpu->index||s.source_ordering.snapshot().scene_owner!=scene.owner){error="Native prefix CPU ordering phase differs";return false;}
    const auto* mode=world.finished();
    const auto currentMode=cpu->story_menu_prefix?13u:cpu->load_menu_prefix?6u:(mode?mode->mode:0u);
    NativeGraphicsGameFramePlan plan;
    if(!s.source_game_profile.ready&&!prepare_native_graphics_game_frame(gam,s.source_game_profile,error))return false;
    if(!plan_native_graphics_game_frame(s.source_game_profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_display,s.source_draw_state,currentMode,mode&&mode->returned,plan,error,world.source_menu_palette_frame()))return false;
    if(s.source_prefix_count==UINT64_MAX||s.source_game_frame.frames==UINT64_MAX||s.source_host_vblank_waits==UINT64_MAX||s.source_layout.snapshot().applied_source_stores>UINT_MAX-plan.stores){error="Native prefix metadata exhausted";return false;}
    try{
        State::PendingGameFrame pending;pending.scene=scene;pending.state.id=s.source_prefix_count+1;pending.state.cpu_ordinal=cpu->ordinal;pending.state.font_before=font->last_sequence;pending.state.scene_owner=scene.owner;pending.state.index=cpu->index;
        auto bank=s.source_layout.snapshot();auto order=s.source_ordering.snapshot();auto sdk=s.source_sdk.snapshot();auto display=s.source_display;auto known=s.source_pixel_known;auto stp=s.source_pixel_stp;auto draw=s.source_draw_state;
        bank.layout=plan.after;bank.display_index=plan.source.display_index;++bank.revision;bank.applied_source_stores+=plan.stores;
        order.frame=plan.source.ordering;++order.revision;sdk.bytes=plan.sdk_after;sdk.clear_scratch=plan.scratch;sdk.clear_scratch_known=plan.scratch_known;
        pending.state.menu_required=currentMode==2||currentMode==6||currentMode==13;pending.state.menu_returned=!pending.state.menu_required;
        const auto priorFence=sdk.fence_sequence;sdk.fence_sequence+=2;pending.state.fence=sdk.fence_sequence;pending.layout_revision=bank.revision;
        display.parameters=plan.display_parameters;display.controls=plan.controls;display.fence=priorFence+1;display.output_known_pixels=512*256;
        pending.receipt.frames=s.source_game_frame.frames+1;pending.receipt.cpu_ordinal=cpu->ordinal;pending.receipt.device=sdk.device_identity;pending.receipt.display_index=plan.source.display_index;pending.receipt.ordering_index=cpu->index;
        pending.receipt.display_pixels=512*256;pending.receipt.split_phase=true;pending.receipt.prefix_id=pending.state.id;pending.receipt.font_before=font->last_sequence;
        std::vector<std::uint8_t> previous;const auto& region=plan.display_parameters;
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x)if(!known.test((region[1]+y)*1024+region[0]+x)){error="Native prefix scanout consumed unknown previous pixels";return false;}
        ComPtr<ID3D11Buffer> parameters,readback;if(!create_scanout_parameters(s.device.get(),plan.display_parameters,parameters,error))return false;
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=64;bd.Usage=D3D11_USAGE_STAGING;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;auto hr=s.device->CreateBuffer(&bd,nullptr,readback.put());
        D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());
        ComPtr<ID3D11Texture2D> fill;ComPtr<ID3D11RenderTargetView> fillView;unsigned cx=0,cy=0,cw=0,ch=0;float colour[4]{0,0,0,1};
        if(plan.clear){cx=plan.scratch[4]&65535u;cy=plan.scratch[4]>>16;cw=plan.scratch[5]&65535u;ch=plan.scratch[5]>>16;
            D3D11_TEXTURE2D_DESC td{};td.Width=cw;td.Height=ch;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET;
            if(SUCCEEDED(hr))hr=s.device->CreateTexture2D(&td,nullptr,fill.put());
            if(SUCCEEDED(hr))hr=s.device->CreateRenderTargetView(fill.get(),nullptr,fillView.put());
            for(unsigned c=0;c<3;++c){const auto v=((plan.scratch[3]>>(8*c))&255u)>>3;colour[c]=float((v*527+23)>>6)/255.f;}
            for(unsigned y=cy;y<cy+ch;++y)for(unsigned x=cx;x<cx+cw;++x){known.set(y*1024+x);stp.reset(y*1024+x);}
            draw[3]=plan.scratch[2];draw[5]=plan.scratch[1];
        }
        std::array<std::uint32_t,8> drawWords{};std::copy(draw.begin(),draw.end(),drawWords.begin());
        D3D11_BUFFER_DESC drawDesc{};drawDesc.ByteWidth=32;drawDesc.Usage=D3D11_USAGE_IMMUTABLE;drawDesc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;D3D11_SUBRESOURCE_DATA drawInitial{};drawInitial.pSysMem=drawWords.data();
        ComPtr<ID3D11Buffer> drawParameters,drawReadback;
        if(SUCCEEDED(hr))hr=s.device->CreateBuffer(&drawDesc,&drawInitial,drawParameters.put());
        drawDesc.Usage=D3D11_USAGE_STAGING;drawDesc.BindFlags=0;drawDesc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        if(SUCCEEDED(hr))hr=s.device->CreateBuffer(&drawDesc,nullptr,drawReadback.put());
        if(FAILED(hr)){error=hresult_error("Prepare native wait/display/clear prefix",hr,s.device.get());return false;}
        ComPtr<ID3D11Texture2D> previousReadback,scanoutReadback,clearReadback;
        if(!prepare_native_rgba_staging(s.device.get(),s.source_surface.get(),1024,512,previousReadback,error)||
           !prepare_native_rgba_staging(s.device.get(),s.source_scanout.output.get(),512,256,scanoutReadback,error)||
           !prepare_native_rgba_staging(s.device.get(),s.source_surface.get(),1024,512,clearReadback,error))return false;
        if(!s.source_completion.prepare(s.device.get(),s.context.get(),error))return false;
        const auto drain=[&](){return s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error);};
        {NativeHostSectionProfile hostSection("prefix_vblank",cpu->ordinal);if(!wait_native_output_blank(s.swap_chain.get(),s.device.get(),pending.receipt.host_wait_ns,error))return false;}
        {NativeHostSectionProfile hostSection("prefix_submit",cpu->ordinal);
        s.source_game_frame_failed=true;s.context->ClearState();
        s.context->CopyResource(previousReadback.get(),s.source_surface.get());
        draw_native_scanout(s.context.get(),s.source_scanout,512,256,nullptr,parameters.get());
        s.context->CopyResource(readback.get(),parameters.get());s.context->CopyResource(scanoutReadback.get(),s.source_scanout.output.get());
        s.context->ClearState();if(plan.clear){s.context->ClearRenderTargetView(fillView.get(),colour);s.context->CopySubresourceRegion(s.source_surface.get(),0,cx,cy,0,fill.get(),0,nullptr);}
        s.context->CopyResource(drawReadback.get(),drawParameters.get());s.context->CopyResource(clearReadback.get(),s.source_surface.get());
        if(!drain())return false;
        }
        {NativeHostSectionProfile hostSection("prefix_previous",cpu->ordinal);if(!collect_native_rgba_staging(s.device.get(),s.context.get(),previousReadback.get(),1024,512,previous,error))return false;}
        D3D11_MAPPED_SUBRESOURCE mapped{};
        {NativeHostSectionProfile hostSection("prefix_scanout",cpu->ordinal);
        hr=s.context->Map(readback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read native prefix parameters",hr,s.device.get());return false;}const bool match=std::memcmp(mapped.pData,region.data(),64)==0;s.context->Unmap(readback.get(),0);if(!match){error="Native prefix GPU parameters differ";return false;}
        std::vector<std::uint8_t> scanned;if(!collect_native_rgba_staging(s.device.get(),s.context.get(),scanoutReadback.get(),512,256,scanned,error))return false;
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){const auto a=4*(y*512+x),b=4*((region[1]+y)*1024+region[0]+x);if(scanned[a]!=previous[b]||scanned[a+1]!=previous[b+1]||scanned[a+2]!=previous[b+2]||scanned[a+3]!=255){error="Native prefix scanout differs from previous buffer";return false;}}
        }
        {NativeHostSectionProfile hostSection("prefix_clear",cpu->ordinal);
        hr=s.context->Map(drawReadback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read native prefix draw state",hr,s.device.get());return false;}const bool drawMatch=std::memcmp(mapped.pData,drawWords.data(),32)==0;s.context->Unmap(drawReadback.get(),0);if(!drawMatch){error="Native prefix GPU draw state differs";return false;}
        std::vector<std::uint8_t> cleared;if(!collect_native_rgba_staging(s.device.get(),s.context.get(),clearReadback.get(),1024,512,cleared,error))return false;
        for(unsigned y=0;y<512;++y)for(unsigned x=0;x<1024;++x){const auto at=4*(y*1024+x);if(plan.clear&&x>=cx&&x<cx+cw&&y>=cy&&y<cy+ch){for(unsigned c=0;c<3;++c)if(cleared[at+c]!=std::uint8_t(colour[c]*255.f+0.5f)){error="Native prefix clear differs";return false;}if(cleared[at+3]!=255){error="Native prefix clear alpha differs";return false;}}else for(unsigned c=0;c<4;++c)if(cleared[at+c]!=previous[at+c]){error="Native prefix changed pixels outside clear";return false;}}
        }
        sdk.source_known_pixels=unsigned(known.count());pending.receipt.display_completed=true;
        s.source_layout.state_=std::move(bank);s.source_ordering.state_=std::move(order);s.source_sdk.state_=std::move(sdk);s.source_display=display;s.source_pixel_known=known;s.source_pixel_stp=stp;s.source_draw_state=draw;s.source_scanout.parameters=std::move(parameters);
        s.source_draw_parameters=std::move(drawParameters);++s.source_prefix_count;++s.source_host_vblank_waits;s.source_host_vblank_last_ns=pending.receipt.host_wait_ns;s.source_pending_frame=std::move(pending);s.source_game_frame_failed=false;error.clear();return true;
    }catch(const std::exception& e){error=std::string("Native GPU prefix: ")+e.what();return false;}
}
bool RendererD3D11::finish_source_game_frame(const OwnedNativePacketDraw& image,const NativeColdSceneContext& world,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||state_->source_game_frame_failed||!state_->source_pending_frame||!image.state_||!image.state_->frame||!image.snapshot().gpu_completed||image.state_->device.get()!=state_->device.get()){
        error="Native GPU finish requires its pending same-device completed candidate";return false;
    }
    auto& s=*state_;const auto pending=*s.source_pending_frame;const auto& frame=*image.state_->frame;
    if(image.state_->pending_prefix!=pending.state.id||frame.cpu_ordinal_!=pending.state.cpu_ordinal||frame.font_sequence_<=pending.state.font_before||frame.scene_.allocation_sequence!=pending.scene.allocation_sequence||s.source_layout.snapshot().revision!=pending.layout_revision||s.source_sdk.snapshot().fence_sequence!=pending.state.fence||!validate_source_packet_frame(frame,world,error)){
        if(error.empty())error="Native GPU finish prefix/font/scene owner differs";
        return false;
    }
    try{std::vector<std::uint8_t> candidate,mask,bits;if(!readback_source_packet_candidate(image,candidate,mask,error,&bits))return false;std::bitset<1024*512> known,stp;
        for(unsigned j=0;j<mask.size();++j){if(mask[j]>1){error="Native final pixel-known value invalid";return false;}known[j]=mask[j]!=0;stp[j]=bits[j]!=0;}
        auto sdk=s.source_sdk.snapshot();if(sdk.fence_sequence==UINT64_MAX){error="Native final fence exhausted";return false;}++sdk.fence_sequence;sdk.source_known_pixels=unsigned(known.count());
        auto receipt=pending.receipt;receipt.fence=sdk.fence_sequence;receipt.font_sequence=frame.font_sequence_;receipt.ordering_revision=s.source_ordering.snapshot().revision;receipt.layout_revision=s.source_layout.snapshot().revision;receipt.framebuffer_known_pixels=sdk.source_known_pixels;
        receipt.framebuffer_feedback=image.snapshot().framebuffer_feedback;receipt.framebuffer_bit15_pixels=image.snapshot().framebuffer_bit15_pixels;
        std::array<std::uint32_t,8> words{};std::copy(image.state_->draw_after.begin(),image.state_->draw_after.end(),words.begin());
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=words.data();ComPtr<ID3D11Buffer> parameters;auto hr=s.device->CreateBuffer(&bd,&initial,parameters.put());
        D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;if(SUCCEEDED(hr))hr=s.device->CreateQuery(&q,fence.put());if(FAILED(hr)){error=hresult_error("Prepare final native draw publication",hr,s.device.get());return false;}
        s.source_game_frame_failed=true;s.context->ClearState();s.context->CopyResource(s.source_surface.get(),image.state_->colour.get());if(!s.source_completion.complete(s.device.get(),s.context.get(),fence.get(),error))return false;
        std::vector<std::uint8_t> actual;if(!device_healthy()||!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=candidate){if(error.empty())error="Final native framebuffer differs from candidate";return false;}
        receipt.draw_after=image.state_->draw_after;receipt.framebuffer_committed=true;s.source_sdk.state_=std::move(sdk);s.source_pixel_known=known;s.source_pixel_stp=stp;s.source_draw_state=image.state_->draw_after;s.source_draw_parameters=std::move(parameters);s.source_game_frame=receipt;s.source_pending_frame.reset();s.source_game_frame_failed=false;error.clear();return true;
    }catch(const std::exception& e){error=std::string("Native GPU finish: ")+e.what();return false;}
}
bool RendererD3D11::publish_source_packet_candidate(const OwnedNativePacketDraw& image,const NativeColdSceneContext& world,std::string& error){
    if(state_&&state_->source_pending_frame){error="Pending native frame must finish its font/draw phase without a second1150C";return false;}
    if(!state_||!device_healthy()||state_->frame_open||state_->source_game_frame_failed||!image.state_||!image.state_->frame||
       !image.snapshot().gpu_completed||image.state_->device.get()!=state_->device.get()){
        error="Native framebuffer publication needs current same-device immutable GPU candidate";return false;
    }
    auto& s=*state_;const auto& frame=*image.state_->frame;
    if(!frame.completed_pool_revision_||!frame.font_sequence_||!validate_source_packet_frame(frame,world,error)){
        if(error.empty())error="Native framebuffer publication needs completed same-frame CPU/font/actor phase";
        return false;
    }
    const auto* finish=world.finished();NativeGraphicsGameFramePlan prefix;
    if(!s.source_game_profile.ready&&!prepare_native_graphics_game_frame(frame.gam_,s.source_game_profile,error))return false;
    if(!plan_native_graphics_game_frame(s.source_game_profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_display,s.source_draw_state,
        finish?finish->mode:0,finish&&finish->returned,prefix,error))return false;
    if(image.snapshot().draw_index!=prefix.source.display_index||s.source_game_frame.frames==UINT64_MAX||s.source_host_vblank_waits==UINT64_MAX||
       s.source_layout.snapshot().applied_source_stores>UINT_MAX-prefix.stores){error="Native framebuffer publication display/epoch differs";return false;}
    try{
        // Allocate and validate the complete private transaction before the
        // first externally observable wait/display operation.
        std::vector<std::uint8_t> candidate,mask,bits,previous;
        if(!readback_source_packet_candidate(image,candidate,mask,error,&bits)||!readback_source_surface(previous,error))return false;
        std::bitset<1024*512> known,stp;for(unsigned j=0;j<mask.size();++j){if(mask[j]>1){error="Framebuffer byte-known value invalid";return false;}known[j]=mask[j]!=0;stp[j]=bits[j]!=0;}
        const auto& region=prefix.display_parameters;
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x)if(!s.source_pixel_known.test((region[1]+y)*1024+region[0]+x)){
            error="Native scanout consumed an unknown previous-buffer pixel";return false;
        }
        auto bank=s.source_layout.snapshot();auto order=s.source_ordering.snapshot();auto sdk=s.source_sdk.snapshot();auto display=s.source_display;
        bank.layout=prefix.after;bank.display_index=prefix.source.display_index;++bank.revision;bank.applied_source_stores+=prefix.stores;
        order.frame=prefix.source.ordering;++order.revision;sdk.bytes=prefix.sdk_after;sdk.clear_scratch=prefix.scratch;sdk.clear_scratch_known=prefix.scratch_known;
        const auto priorFence=sdk.fence_sequence;sdk.fence_sequence+=2;sdk.source_known_pixels=unsigned(known.count());
        display.parameters=prefix.display_parameters;display.controls=prefix.controls;display.fence=priorFence+1;display.output_known_pixels=512*256;
        NativeGraphicsGameFrameSnapshot receipt;receipt.frames=s.source_game_frame.frames+1;receipt.cpu_ordinal=frame.cpu_ordinal_;receipt.device=sdk.device_identity;
        receipt.fence=sdk.fence_sequence;receipt.display_index=prefix.source.display_index;receipt.ordering_index=order.frame.index;
        receipt.display_pixels=512*256;receipt.framebuffer_known_pixels=sdk.source_known_pixels;
        ComPtr<ID3D11Buffer> parameters,drawParameters,parameterReadback,drawReadback;
        if(!create_scanout_parameters(s.device.get(),prefix.display_parameters,parameters,error))return false;
        std::array<std::uint32_t,8> drawWords{};std::copy(image.state_->draw_after.begin(),image.state_->draw_after.end(),drawWords.begin());
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=drawWords.data();auto hr=s.device->CreateBuffer(&bd,&initial,drawParameters.put());
        bd.Usage=D3D11_USAGE_STAGING;bd.BindFlags=0;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        if(SUCCEEDED(hr))hr=s.device->CreateBuffer(&bd,nullptr,drawReadback.put());
        bd.ByteWidth=64;
        if(SUCCEEDED(hr))hr=s.device->CreateBuffer(&bd,nullptr,parameterReadback.put());
        D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;ComPtr<ID3D11Query> fence;
        if(SUCCEEDED(hr))hr=s.device->CreateQuery(&query,fence.put());
        if(FAILED(hr)){error=hresult_error("Prepare native game-frame GPU publication",hr,s.device.get());return false;}
        const auto drain=[&](){s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
            for(;;){const auto done=s.context->GetData(fence.get(),nullptr,0,0);if(done==S_OK){if(device_healthy())return true;error="Game-frame device became unhealthy";return false;}
                if(FAILED(done)){error=hresult_error("Complete native game-frame GPU work",done,s.device.get());return false;}
                if(std::chrono::steady_clock::now()>=deadline){error="Native game-frame completion timed out";return false;}std::this_thread::sleep_for(std::chrono::milliseconds(1));}};
        if(!validate_source_packet_frame(frame,world,error))return false;
        // Source5B5F8's return is unused. This observes the actual host output
        // blank; it makes no claim about the retail PAL/IRQ/70A94 clock.
        if(!wait_native_output_blank(s.swap_chain.get(),s.device.get(),receipt.host_wait_ns,error))return false;
        s.source_game_frame_failed=true;s.context->ClearState();
        draw_native_scanout(s.context.get(),s.source_scanout,512,256,nullptr,parameters.get());
        s.context->CopyResource(parameterReadback.get(),parameters.get());if(!drain())return false;
        D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(parameterReadback.get(),0,D3D11_MAP_READ,0,&mapped);
        if(FAILED(hr)){error=hresult_error("Read game scanout parameters",hr,s.device.get());return false;}
        const bool parameterMatch=std::memcmp(mapped.pData,prefix.display_parameters.data(),64)==0;s.context->Unmap(parameterReadback.get(),0);
        if(!parameterMatch){error="Native game scanout parameters differ";return false;}
        std::vector<std::uint8_t> scanned;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_scanout.output.get(),512,256,scanned,error))return false;
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){const auto to=4*(y*512+x),from=4*((region[1]+y)*1024+region[0]+x);
            if(scanned[to]!=previous[from]||scanned[to+1]!=previous[from+1]||scanned[to+2]!=previous[from+2]||scanned[to+3]!=255){error="Native scanout differs from actual PREVIOUS framebuffer";return false;}}
        receipt.display_completed=true;
        // Candidate already contains the ordered native clear/draw commands.
        // Publishing it AFTER previous-buffer scanout preserves double-buffer
        // visibility while all fallible packet compilation stayed private.
        s.context->ClearState();s.context->CopyResource(s.source_surface.get(),image.state_->colour.get());s.context->CopyResource(drawReadback.get(),drawParameters.get());
        if(!drain())return false;
        hr=s.context->Map(drawReadback.get(),0,D3D11_MAP_READ,0,&mapped);
        if(FAILED(hr)){error=hresult_error("Read game draw state",hr,s.device.get());return false;}
        const bool drawMatch=std::memcmp(mapped.pData,drawWords.data(),32)==0;s.context->Unmap(drawReadback.get(),0);
        if(!drawMatch){error="Native published draw state differs";return false;}
        std::vector<std::uint8_t> actual;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_surface.get(),1024,512,actual,error)||actual!=candidate){if(error.empty())error="Native framebuffer copy differs from completed draw";return false;}
        receipt.draw_after=image.state_->draw_after;receipt.framebuffer_committed=true;
        // No allocations remain. Commit the source CPU banks with the two
        // real completed GPU boundaries and the actual pixel-known mask.
        s.source_layout.state_=std::move(bank);s.source_ordering.state_=std::move(order);s.source_sdk.state_=std::move(sdk);
        receipt.framebuffer_feedback=image.snapshot().framebuffer_feedback;receipt.framebuffer_bit15_pixels=image.snapshot().framebuffer_bit15_pixels;s.source_display=display;s.source_pixel_known=known;s.source_pixel_stp=stp;s.source_draw_state=image.state_->draw_after;
        s.source_scanout.parameters=std::move(parameters);s.source_draw_parameters=std::move(drawParameters);
        ++s.source_host_vblank_waits;s.source_host_vblank_last_ns=receipt.host_wait_ns;s.source_game_frame=receipt;s.source_game_frame_failed=false;
        error.clear();return true;
    }catch(const std::exception& e){error=std::string("Native framebuffer publication: ")+e.what();return false;}
}

bool RendererD3D11::boot_source_graphics_tail(const std::filesystem::path& gam,std::string& error){
    if(!state_||!device_healthy()||state_->frame_open||!state_->meshes.empty()||state_->source_graphics_tail_failed){error="Graphics final startup requires current healthy cold renderer";return false;}
    auto& s=*state_;NativeGraphicsTailProfile profile;NativeGraphicsTailPlan plan;
    if(!prepare_native_graphics_tail(gam,profile,error)||!plan_native_graphics_tail(profile,s.source_layout.snapshot(),s.source_ordering.snapshot(),s.source_sdk.snapshot(),s.source_display,s.source_draw_state,plan,error))return false;
    auto known=s.source_pixel_known;for(unsigned y=0;y<511;++y)for(unsigned x=0;x<1023;++x)known.set(std::size_t(y)*1024+x);
    if(known.count()!=523265){error="Graphics final clear pixel ownership differs from source rectangle union";return false;}
    for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x)if(!known.test(std::size_t(y)*1024+x)){error="Enabled native scanout would consume unknown source pixels";return false;}
    std::array<std::uint32_t,8> drawWords{};std::copy(plan.draw_after.begin(),plan.draw_after.end(),drawWords.begin());
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=32;bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=drawWords.data();
    ComPtr<ID3D11Buffer> drawParameters,displayParameters,drawReadback,displayReadback;
    auto hr=s.device->CreateBuffer(&bd,&initial,drawParameters.put());if(FAILED(hr)){error=hresult_error("Create final source draw parameters",hr,s.device.get());return false;}
    if(!create_scanout_parameters(s.device.get(),plan.display_after,displayParameters,error))return false;
    bd.Usage=D3D11_USAGE_STAGING;bd.BindFlags=0;bd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    hr=s.device->CreateBuffer(&bd,nullptr,drawReadback.put());bd.ByteWidth=64;if(SUCCEEDED(hr))hr=s.device->CreateBuffer(&bd,nullptr,displayReadback.put());if(FAILED(hr)){error=hresult_error("Create final graphics parameter readback",hr,s.device.get());return false;}
    D3D11_TEXTURE2D_DESC td{};td.Width=1023;td.Height=511;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> fill,readback;ComPtr<ID3D11RenderTargetView> fillView;
    hr=s.device->CreateTexture2D(&td,nullptr,fill.put());if(SUCCEEDED(hr))hr=s.device->CreateRenderTargetView(fill.get(),nullptr,fillView.put());if(FAILED(hr)){error=hresult_error("Create exact source TILE60 clear target",hr,s.device.get());return false;}
    td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;hr=s.device->CreateTexture2D(&td,nullptr,readback.put());if(FAILED(hr)){error=hresult_error("Create exact source clear readback",hr,s.device.get());return false;}
    ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_EVENT;hr=s.device->CreateQuery(&q,fence.put());if(FAILED(hr)){error=hresult_error("Create final startup GPU fence",hr,s.device.get());return false;}
    const auto drain=[&](){s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){const auto done=s.context->GetData(fence.get(),nullptr,0,0);if(done==S_OK){if(device_healthy())return true;error="Final startup lost GPU device";return false;}if(FAILED(done)){error=hresult_error("Complete final startup GPU work",done,s.device.get());return false;}if(std::chrono::steady_clock::now()>=deadline){error="Final startup GPU completion timed out";return false;}std::this_thread::sleep_for(std::chrono::milliseconds(1));}};
    const auto parametersMatch=[&](ID3D11Buffer* resource,const void* expected,unsigned bytes){D3D11_MAPPED_SUBRESOURCE mapped{};const auto result=s.context->Map(resource,0,D3D11_MAP_READ,0,&mapped);if(FAILED(result)){error=hresult_error("Read final startup GPU parameters",result,s.device.get());return false;}
        const bool match=std::memcmp(mapped.pData,expected,bytes)==0;s.context->Unmap(resource,0);if(!match)error="Final startup GPU parameters differ";return match;};
    //114BC DrawSync0 precedes clear. The source pending-notification word1
    // is independent of this actual native GPU completion and stays1.
    if(!drain())return false;
    s.source_graphics_tail_failed=true;s.context->ClearState();const float black[]{0,0,0,1};
    s.context->ClearRenderTargetView(fillView.get(),black);s.context->CopySubresourceRegion(s.source_surface.get(),0,0,0,0,fill.get(),0,nullptr);
    const D3D11_BOX rectangle{0,0,0,1023,511,1};s.context->CopySubresourceRegion(readback.get(),0,0,0,0,s.source_surface.get(),0,&rectangle);
    s.context->CopyResource(drawReadback.get(),drawParameters.get());if(!drain()||!parametersMatch(drawReadback.get(),drawWords.data(),32))return false;
    D3D11_MAPPED_SUBRESOURCE mapped{};hr=s.context->Map(readback.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Read exact startup clear pixels",hr,s.device.get());return false;}
    bool clear=true;for(unsigned y=0;y<511;++y){const auto* row=static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(y)*mapped.RowPitch;for(unsigned x=0;x<1023;++x){const auto* pixel=row+4*x;if(pixel[0]||pixel[1]||pixel[2]||pixel[3]!=255)clear=false;}}
    s.context->Unmap(readback.get(),0);if(!clear){error="Source TILE60 clear pixels differ";return false;}
    //114D8 DrawSync0 acknowledges completed clear BEFORE114E0 SetDispMask1.
    if(!drain())return false;
    draw_native_scanout(s.context.get(),s.source_scanout,512,256,nullptr,displayParameters.get());s.context->CopyResource(displayReadback.get(),displayParameters.get());
    if(!drain()||!parametersMatch(displayReadback.get(),plan.display_after.data(),64))return false;
    std::vector<std::uint8_t> output;if(!readback_native_rgba(s.device.get(),s.context.get(),s.source_scanout.output.get(),512,256,output,error))return false;
    for(std::size_t i=0;i<output.size();i+=4)if(output[i]||output[i+1]||output[i+2]||output[i+3]!=255){error="Enabled source startup scanout differs from actual black crop";return false;}
    if(s.source_draw_state!=plan.draw_before||s.source_display.parameters!=plan.display_before){error="Current source draw/display owner changed during final startup";return false;}
    NativeGraphicsTailReceipt receipt;receipt.device=plan.device;receipt.clear_fence=plan.prior_fence+1;receipt.enable_fence=plan.prior_fence+2;receipt.clear_pixels=1023*511;receipt.draw_parameter_words=6;receipt.display_parameter_words=16;receipt.display_pixels=512*256;receipt.known_source_pixels=unsigned(known.count());receipt.initial_sync=receipt.clear_completed=receipt.final_sync=receipt.enabled_completed=true;
    if(!publish_native_graphics_tail(plan,receipt,s.source_ordering,s.source_layout,s.source_sdk,error))return false;
    s.source_draw_parameters=std::move(drawParameters);s.source_draw_state=plan.draw_after;s.source_scanout.parameters=std::move(displayParameters);s.source_display.parameters=plan.display_after;s.source_display.fence=receipt.enable_fence;s.source_pixel_known=known;s.source_graphics_tail_failed=false;
    std::printf("PC_NATIVE_GRAPHICS_STARTUP_COMPLETE device=%llu fence=%llu requested_clear=1024,512 source_clear=1023,511 source_known_pixels=523265 source_unknown_pixels=1023 restore_state_words=3 scratch_known_words=13 display_enabled=1 display_cache_preserved=20 notification_word=1 return=106B0 full_surface_initialized=0 full_startup_completed=1 full_game_complete=0\n",static_cast<unsigned long long>(plan.device),static_cast<unsigned long long>(receipt.enable_fence));
    error.clear();return true;
}

bool RendererD3D11::set_mesh(const Mesh& mesh, std::string& error) {
    MeshId id;
    if (!upload_mesh(mesh, id, error)) return false;
    state_->default_mesh = id;
    return true;
}

bool RendererD3D11::upload_font_bitmap(const std::vector<std::uint16_t>& source,std::uint32_t width,std::uint32_t height,std::uint16_t x,std::uint16_t y,OwnedNativeFontBitmap& out,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!s.context||!width||!height||width>1024u||height>512u||unsigned(x)+width>1024u||unsigned(y)+height>512u||source.size()!=std::size_t(width)*height||s.device->GetDeviceRemovedReason()!=S_OK){
        error="Native font bitmap device/source-layout extent unavailable";return false;
    }
    try {
        auto resource=std::make_shared<OwnedNativeFontBitmap::State>();resource->source=source;
        D3D11_TEXTURE2D_DESC desc{};desc.Width=width;desc.Height=height;desc.MipLevels=1;desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R16_UINT;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=source.data();data.SysMemPitch=width*2u;
        HRESULT hr=s.device->CreateTexture2D(&desc,&data,resource->words.put());
        if(FAILED(hr)){error=hresult_error("Create native font bitmap",hr,s.device.get());return false;}
        hr=s.device->CreateShaderResourceView(resource->words.get(),nullptr,resource->view.put());
        if(FAILED(hr)){error=hresult_error("Create native font bitmap view",hr,s.device.get());return false;}
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;
        hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create font bitmap fence",hr,s.device.get());return false;}
        s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){hr=s.context->GetData(fence.get(),nullptr,0,0);if(hr==S_OK)break;
            if(FAILED(hr)){error=hresult_error("Complete font bitmap upload",hr,s.device.get());return false;}
            if(std::chrono::steady_clock::now()>=deadline){error="Font bitmap GPU fence timed out";return false;}
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if(s.device->GetDeviceRemovedReason()!=S_OK){error="Font bitmap device became unavailable";return false;}
        const auto id=reserve_tpsx_identity();if(!id){error="Native font GPU identity exhausted";return false;}
        s.device.get()->AddRef();*resource->device.put()=s.device.get();
        resource->snapshot={true,id,x,y,width,height};OwnedNativeFontBitmap next;next.state_=std::move(resource);out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Native font bitmap host allocation refused";return false;}
}
bool RendererD3D11::readback_font_bitmap(const OwnedNativeFontBitmap& palette,std::vector<std::uint16_t>& out,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!s.context||!palette.state_||palette.state_->device.get()!=s.device.get()||s.device->GetDeviceRemovedReason()!=S_OK){
        error="Font bitmap readback requires current native device capability";return false;
    }
    D3D11_TEXTURE2D_DESC desc{};palette.state_->words->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;HRESULT hr=s.device->CreateTexture2D(&desc,nullptr,staging.put());
    if(FAILED(hr)){error=hresult_error("Create font bitmap readback",hr,s.device.get());return false;}
    std::vector<std::uint16_t> next;try{next.resize(std::size_t(desc.Width)*desc.Height);}catch(const std::bad_alloc&){error="Font bitmap readback allocation refused";return false;}
    s.context->CopyResource(staging.get(),palette.state_->words.get());D3D11_MAPPED_SUBRESOURCE mapped{};
    hr=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Map actual font bitmap GPU data",hr,s.device.get());return false;}
    const bool valid=mapped.pData&&mapped.RowPitch>=desc.Width*2u;
    if(valid)for(unsigned row=0;row<desc.Height;++row)std::memcpy(next.data()+std::size_t(row)*desc.Width,static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(row)*mapped.RowPitch,desc.Width*2u);
    s.context->Unmap(staging.get(),0);
    if(!valid||s.device->GetDeviceRemovedReason()!=S_OK){error="Font bitmap GPU mapping/device invalid";return false;}out=std::move(next);return true;
}

bool RendererD3D11::upload_font_palette(const std::array<std::uint16_t,16>& source,std::uint16_t x,std::uint16_t y,OwnedNativeFontPalette& out,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!s.context||unsigned(x)+16u>1024u||y>=512u||s.device->GetDeviceRemovedReason()!=S_OK){
        error="Native font palette device/source-layout extent unavailable";return false;
    }
    try {
        auto resource=std::make_shared<OwnedNativeFontPalette::State>();resource->source=source;
        D3D11_TEXTURE2D_DESC desc{};desc.Width=16;desc.Height=1;desc.MipLevels=1;desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R16_UINT;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=source.data();data.SysMemPitch=32;
        HRESULT hr=s.device->CreateTexture2D(&desc,&data,resource->words.put());
        if(FAILED(hr)){error=hresult_error("Create native font palette",hr,s.device.get());return false;}
        hr=s.device->CreateShaderResourceView(resource->words.get(),nullptr,resource->view.put());
        if(FAILED(hr)){error=hresult_error("Create native font palette view",hr,s.device.get());return false;}
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;
        hr=s.device->CreateQuery(&query,fence.put());if(FAILED(hr)){error=hresult_error("Create font palette fence",hr,s.device.get());return false;}
        s.context->End(fence.get());s.context->Flush();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){hr=s.context->GetData(fence.get(),nullptr,0,0);if(hr==S_OK)break;
            if(FAILED(hr)){error=hresult_error("Complete font palette upload",hr,s.device.get());return false;}
            if(std::chrono::steady_clock::now()>=deadline){error="Font palette GPU fence timed out";return false;}
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if(s.device->GetDeviceRemovedReason()!=S_OK){error="Font palette device became unavailable";return false;}
        const auto id=reserve_tpsx_identity();if(!id){error="Native font GPU identity exhausted";return false;}
        s.device.get()->AddRef();*resource->device.put()=s.device.get();
        resource->snapshot={true,id,x,y,16,1};OwnedNativeFontPalette next;next.state_=std::move(resource);out=std::move(next);return true;
    }catch(const std::bad_alloc&){error="Native font palette host allocation refused";return false;}
}
bool RendererD3D11::font_palette_matches(const OwnedNativeFontPalette& palette,const std::array<std::uint16_t,16>& source,std::uint16_t x,std::uint16_t y)const noexcept {
    return state_->device&&palette.state_&&palette.state_->device.get()==state_->device.get()&&
        state_->device->GetDeviceRemovedReason()==S_OK&&palette.snapshot().resident&&palette.snapshot().identity&&
        palette.snapshot().source_x==x&&palette.snapshot().source_y==y&&palette.snapshot().width==16&&palette.snapshot().height==1&&palette.state_->source==source;
}
bool RendererD3D11::readback_font_palette(const OwnedNativeFontPalette& palette,std::array<std::uint16_t,16>& out,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!s.context||!palette.state_||palette.state_->device.get()!=s.device.get()||s.device->GetDeviceRemovedReason()!=S_OK){
        error="Font palette readback requires current native device capability";return false;
    }
    D3D11_TEXTURE2D_DESC desc{};palette.state_->words->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;HRESULT hr=s.device->CreateTexture2D(&desc,nullptr,staging.put());
    if(FAILED(hr)){error=hresult_error("Create font palette readback",hr,s.device.get());return false;}
    s.context->CopyResource(staging.get(),palette.state_->words.get());D3D11_MAPPED_SUBRESOURCE mapped{};
    hr=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);if(FAILED(hr)){error=hresult_error("Map actual font palette GPU data",hr,s.device.get());return false;}
    std::array<std::uint16_t,16> next{};const bool valid=mapped.pData&&mapped.RowPitch>=32;
    if(valid){std::memcpy(next.data(),mapped.pData,32);}
    s.context->Unmap(staging.get(),0);
    if(!valid||s.device->GetDeviceRemovedReason()!=S_OK){error="Font palette GPU mapping/device invalid";return false;}out=next;return true;
}

bool RendererD3D11::upload_tpsx_image(const TpsxImage& image,OwnedNativeTpsxGpuImage& out,std::string& error) {
    error.clear();auto& s=*state_;
    if(!s.device||s.frame_open){error="TPSX upload requires an initialized renderer outside a frame";return false;}
    if(!valid_tpsx_image_extent(image)||image.descriptors.size()<16||image.descriptors.size()>16384||
       image.stored_descriptor_count!=image.descriptors.size()-16){error="TPSX GPU image/descriptor extent invalid";return false;}
    if(!image.page_known.empty())for(auto value:image.page_known)if(value>1){error="TPSX GPU byte-known mask invalid";return false;}
    try {
        auto resource=std::make_shared<OwnedNativeTpsxGpuImage::State>();
        resource->source=image;
        std::vector<std::uint8_t> known(image.page.size()/2);
        std::uint32_t known_bytes=0;
        for(std::size_t i=0;i<known.size();++i){
            const auto low=image.page_known.empty()?1:image.page_known[i*2];
            const auto high=image.page_known.empty()?1:image.page_known[i*2+1];
            known[i]=std::uint8_t(low|(high<<1));known_bytes+=low+high;
        }
        D3D11_TEXTURE2D_DESC descriptor{};
        descriptor.Width=256;descriptor.Height=image.rows*256;descriptor.MipLevels=1;descriptor.ArraySize=1;
        descriptor.Format=DXGI_FORMAT_R16_UINT;descriptor.SampleDesc.Count=1;
        descriptor.Usage=D3D11_USAGE_IMMUTABLE;descriptor.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=image.page.data();initial.SysMemPitch=512;
        HRESULT status=s.device->CreateTexture2D(&descriptor,&initial,resource->words.put());
        if(FAILED(status)){error=hresult_error("Upload TPSX words",status,s.device.get());return false;}
        status=s.device->CreateShaderResourceView(resource->words.get(),nullptr,resource->words_view.put());
        if(FAILED(status)){error=hresult_error("Create TPSX word view",status,s.device.get());return false;}
        descriptor.Format=DXGI_FORMAT_R8_UINT;initial.pSysMem=known.data();initial.SysMemPitch=256;
        status=s.device->CreateTexture2D(&descriptor,&initial,resource->known.put());
        if(FAILED(status)){error=hresult_error("Upload TPSX known bits",status,s.device.get());return false;}
        status=s.device->CreateShaderResourceView(resource->known.get(),nullptr,resource->known_view.put());
        if(FAILED(status)){error=hresult_error("Create TPSX known view",status,s.device.get());return false;}
        if(image.stored_descriptor_count){
            D3D11_BUFFER_DESC buffer{};buffer.ByteWidth=image.stored_descriptor_count*12;
            buffer.Usage=D3D11_USAGE_IMMUTABLE;buffer.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            buffer.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;buffer.StructureByteStride=12;
            initial={};initial.pSysMem=image.descriptors.data();
            status=s.device->CreateBuffer(&buffer,&initial,resource->descriptors.put());
            if(FAILED(status)){error=hresult_error("Upload TPSX descriptors",status,s.device.get());return false;}
            status=s.device->CreateShaderResourceView(resource->descriptors.get(),nullptr,resource->descriptor_view.put());
            if(FAILED(status)){error=hresult_error("Create TPSX descriptor view",status,s.device.get());return false;}
        }
        ComPtr<ID3D11Query> fence;D3D11_QUERY_DESC query{};query.Query=D3D11_QUERY_EVENT;
        status=s.device->CreateQuery(&query,fence.put());
        if(FAILED(status)){error=hresult_error("Create TPSX upload fence",status,s.device.get());return false;}
        s.context->End(fence.get());s.context->Flush();
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){
            status=s.context->GetData(fence.get(),nullptr,0,0);
            if(status==S_OK)break;
            if(FAILED(status)){error=hresult_error("Complete TPSX GPU upload",status,s.device.get());return false;}
            if(std::chrono::steady_clock::now()>=deadline){error="TPSX actual GPU upload fence timed out";return false;}
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        s.device.get()->AddRef();*resource->device.put()=s.device.get();
        resource->snapshot.resident=true;resource->snapshot.identity=reserve_tpsx_identity();
        if(!resource->snapshot.identity){error="TPSX native GPU identity exhausted";return false;}
        resource->snapshot.fingerprint=tpsx_fingerprint(image);resource->snapshot.rows=image.rows;
        resource->snapshot.width_words=256;resource->snapshot.height=image.rows*256;
        resource->snapshot.stored_descriptors=image.stored_descriptor_count;
        resource->snapshot.page_bytes=static_cast<std::uint32_t>(image.page.size());resource->snapshot.known_bytes=known_bytes;
        OwnedNativeTpsxGpuImage published;published.state_=std::move(resource);
        static_assert(noexcept(out=std::move(published)),"GPU capability publication must not throw");
        out=std::move(published);return true;
    } catch(const std::bad_alloc&){error="TPSX native GPU preparation allocation refused";return false;}
}

bool RendererD3D11::tpsx_image_matches(const OwnedNativeTpsxGpuImage& resident,const TpsxImage& image)const noexcept {
    if(!state_->device||!resident.state_||resident.state_->device.get()!=state_->device.get()||
       !resident.snapshot().resident||!valid_tpsx_image_extent(image))return false;
    if(resident.snapshot().fingerprint!=tpsx_fingerprint(image)||state_->device->GetDeviceRemovedReason()!=S_OK)return false;
    const auto& source=resident.state_->source;
    return source.flags==image.flags&&source.rows==image.rows&&source.stored_descriptor_count==image.stored_descriptor_count&&
        source.descriptors==image.descriptors&&source.page==image.page&&source.page_known==image.page_known&&
        source.decoded_word_count==image.decoded_word_count;
}

bool RendererD3D11::readback_tpsx_image(const OwnedNativeTpsxGpuImage& resident,
    std::vector<std::uint8_t>& bytes,std::vector<std::uint8_t>& known,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!resident.state_||resident.state_->device.get()!=s.device.get()){
        error="TPSX readback requires this renderer's actual GPU capability";return false;
    }
    try {
        const auto height=resident.snapshot().height;
        std::vector<std::uint8_t> next_bytes(std::size_t(height)*512),next_known(next_bytes.size());
        for(unsigned plane=0;plane<2;++plane){
            auto* source=plane?resident.state_->known.get():resident.state_->words.get();
            D3D11_TEXTURE2D_DESC descriptor{};source->GetDesc(&descriptor);
            descriptor.Usage=D3D11_USAGE_STAGING;descriptor.BindFlags=0;descriptor.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            ComPtr<ID3D11Texture2D> staging;
            HRESULT status=s.device->CreateTexture2D(&descriptor,nullptr,staging.put());
            if(FAILED(status)){error=hresult_error("Create TPSX GPU readback",status,s.device.get());return false;}
            s.context->CopyResource(staging.get(),source);D3D11_MAPPED_SUBRESOURCE mapped{};
            status=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
            if(FAILED(status)){error=hresult_error("Map actual TPSX GPU data",status,s.device.get());return false;}
            for(std::uint32_t row=0;row<height;++row){
                const auto* data=static_cast<const std::uint8_t*>(mapped.pData)+std::size_t(row)*mapped.RowPitch;
                if(!plane)std::memcpy(next_bytes.data()+std::size_t(row)*512,data,512);
                else for(unsigned column=0;column<256;++column){
                    const auto offset=std::size_t(row)*512+column*2;
                    next_known[offset]=data[column]&1;next_known[offset+1]=(data[column]>>1)&1;
                }
            }
            s.context->Unmap(staging.get(),0);
        }
        bytes.swap(next_bytes);known.swap(next_known);return true;
    } catch(const std::bad_alloc&){error="TPSX native GPU readback allocation refused";return false;}
}

bool RendererD3D11::readback_tpsx_descriptors(const OwnedNativeTpsxGpuImage& resident,
    std::vector<std::array<std::uint8_t,12>>& out,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.device||!resident.state_||resident.state_->device.get()!=s.device.get()){
        error="TPSX descriptor readback requires this renderer's actual GPU capability";return false;
    }
    try {
        std::vector<std::array<std::uint8_t,12>> next(resident.snapshot().stored_descriptors);
        if(!next.empty()){
            D3D11_BUFFER_DESC descriptor{};resident.state_->descriptors->GetDesc(&descriptor);
            descriptor.Usage=D3D11_USAGE_STAGING;descriptor.BindFlags=0;descriptor.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            descriptor.MiscFlags=0;descriptor.StructureByteStride=0;
            ComPtr<ID3D11Buffer> staging;
            HRESULT status=s.device->CreateBuffer(&descriptor,nullptr,staging.put());
            if(FAILED(status)){error=hresult_error("Create TPSX descriptor readback",status,s.device.get());return false;}
            s.context->CopyResource(staging.get(),resident.state_->descriptors.get());
            D3D11_MAPPED_SUBRESOURCE mapped{};
            status=s.context->Map(staging.get(),0,D3D11_MAP_READ,0,&mapped);
            if(FAILED(status)){error=hresult_error("Map TPSX actual descriptor data",status,s.device.get());return false;}
            std::memcpy(next.data(),mapped.pData,next.size()*12);s.context->Unmap(staging.get(),0);
        }
        out.swap(next);return true;
    } catch(const std::bad_alloc&){error="TPSX descriptor readback allocation refused";return false;}
}

bool RendererD3D11::upload_mesh(const Mesh& mesh, MeshId& id, std::string& error) {
    error.clear();
    auto& s = *state_;
    if (!s.device) { error = "Renderer is not initialized"; return false; }
    std::size_t slot=0;
    while(slot<s.meshes.size()&&(s.meshes[slot].vertices||s.meshes[slot].generation>=0xfffffu))++slot;
    if(slot>=4096){error="Uploaded mesh limit exceeded";return false;}
    if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0 ||
        mesh.vertices.size() > std::numeric_limits<UINT>::max() / sizeof(Vertex) ||
        mesh.indices.size() > std::numeric_limits<UINT>::max() / sizeof(std::uint32_t)) {
        error = "Mesh needs bounded vertices and triangle indices"; return false;
    }
    for (const auto& vertex : mesh.vertices) {
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) || !std::isfinite(vertex.z) ||
            !std::isfinite(vertex.u) || !std::isfinite(vertex.v)) {
            error = "Mesh contains nonfinite positions or texture coordinates"; return false;
        }
    }
    for (const auto index : mesh.indices) {
        if (index >= mesh.vertices.size()) { error = "Mesh index is outside vertex storage"; return false; }
    }
    std::uint32_t texture_width = mesh.texture_width, texture_height = mesh.texture_height;
    const std::uint8_t white[4] = {255, 255, 255, 255};
    const std::uint8_t* pixels = mesh.rgba.data();
    if (mesh.rgba.empty() && !texture_width && !texture_height) {
        texture_width = texture_height = 1; pixels = white;
    } else {
        const std::uint32_t limit = s.feature >= D3D_FEATURE_LEVEL_11_0 ? 16384u : 8192u;
        if (!texture_width || !texture_height || texture_width > limit || texture_height > limit ||
            mesh.rgba.size() != static_cast<std::size_t>(texture_width) * texture_height * 4) {
            error = "Mesh texture must contain exactly width*height straight RGBA pixels"; return false;
        }
    }
    ComPtr<ID3D11Buffer> vertices, indices;
    ComPtr<ID3D11Texture2D> image;
    ComPtr<ID3D11ShaderResourceView> image_view;
    D3D11_BUFFER_DESC descriptor{};
    descriptor.ByteWidth = static_cast<UINT>(mesh.vertices.size() * sizeof(Vertex));
    descriptor.Usage = D3D11_USAGE_DEFAULT; descriptor.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{}; initial.pSysMem = mesh.vertices.data();
    HRESULT result = s.device->CreateBuffer(&descriptor, &initial, vertices.put());
    if (FAILED(result)) { error = hresult_error("Upload mesh vertices", result, s.device.get()); return false; }
    descriptor.ByteWidth = static_cast<UINT>(mesh.indices.size() * sizeof(std::uint32_t));
    descriptor.BindFlags = D3D11_BIND_INDEX_BUFFER; initial.pSysMem = mesh.indices.data();
    result = s.device->CreateBuffer(&descriptor, &initial, indices.put());
    if (FAILED(result)) { error = hresult_error("Upload mesh indices", result, s.device.get()); return false; }
    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = texture_width; texture.Height = texture_height;
    texture.MipLevels = 1; texture.ArraySize = 1; texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texture.SampleDesc.Count = 1; texture.Usage = D3D11_USAGE_IMMUTABLE;
    texture.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    initial = {}; initial.pSysMem = pixels; initial.SysMemPitch = texture_width * 4;
    result = s.device->CreateTexture2D(&texture, &initial, image.put());
    if (FAILED(result)) { error = hresult_error("Upload mesh texture", result, s.device.get()); return false; }
    result = s.device->CreateShaderResourceView(image.get(), nullptr, image_view.put());
    if (FAILED(result)) { error = hresult_error("Create mesh texture view", result, s.device.get()); return false; }
    State::UploadedMesh uploaded;
    uploaded.vertices = std::move(vertices); uploaded.indices = std::move(indices);
    uploaded.image = std::move(image); uploaded.view = std::move(image_view);
    uploaded.index_count = static_cast<UINT>(mesh.indices.size());
    uploaded.vertex_count = static_cast<UINT>(mesh.vertices.size());
    if(slot<s.meshes.size()){uploaded.generation=s.meshes[slot].generation;s.meshes[slot]=std::move(uploaded);}
    else s.meshes.push_back(std::move(uploaded));
    id=static_cast<MeshId>(slot)|(s.meshes[slot].generation<<12);
    return true;
}

bool RendererD3D11::release_mesh(MeshId id) noexcept {
    if(!state_)return false;
    auto& s=*state_;auto* mesh=s.find_mesh(id);if(!mesh)return false;
    const auto next=mesh->generation+1;
    *mesh=State::UploadedMesh{};mesh->generation=next;
    if(s.default_mesh==id)s.default_mesh=std::numeric_limits<MeshId>::max();
    return true;
}
std::array<std::size_t,2> RendererD3D11::mesh_residency()const noexcept {
    if(!state_)return {};
    std::size_t live=0;for(const auto& mesh:state_->meshes)if(mesh.vertices)++live;
    return {live,state_->meshes.size()};
}

bool RendererD3D11::update_vertices(MeshId id, const std::vector<Vertex>& vertices, std::string& error) {
    error.clear();
    auto& s = *state_;
    auto* mesh=s.find_mesh(id);
    if (!mesh || vertices.size() != mesh->vertex_count) {
        error = "Vertex update must match a valid uploaded mesh"; return false;
    }
    for (const auto& v : vertices) {
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.u) || !std::isfinite(v.v)) {
            error = "Vertex update contains nonfinite data"; return false;
        }
    }
    s.context->UpdateSubresource(mesh->vertices.get(), 0, nullptr, vertices.data(), 0, 0);
    return true;
}

bool RendererD3D11::replace_mesh_texture(MeshId id, std::uint32_t width, std::uint32_t height,
                                        const std::vector<std::uint8_t>& rgba, std::string& error) {
    error.clear();
    auto& s = *state_;
    auto* mesh=s.find_mesh(id);
    if (!s.device || !mesh) { error = "Texture replacement requires an owned mesh"; return false; }
    const std::uint32_t limit = s.feature >= D3D_FEATURE_LEVEL_11_0 ? 16384u : 8192u;
    if (!width || !height || width > limit || height > limit ||
        rgba.size() != static_cast<std::size_t>(width) * height * 4) {
        error = "Replacement texture must contain bounded width*height RGBA pixels"; return false;
    }
    ComPtr<ID3D11Texture2D> image;
    ComPtr<ID3D11ShaderResourceView> view;
    D3D11_TEXTURE2D_DESC descriptor{};
    descriptor.Width = width; descriptor.Height = height;
    descriptor.MipLevels = 1; descriptor.ArraySize = 1; descriptor.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    descriptor.SampleDesc.Count = 1; descriptor.Usage = D3D11_USAGE_IMMUTABLE;
    descriptor.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initial{}; initial.pSysMem = rgba.data(); initial.SysMemPitch = width * 4;
    HRESULT result = s.device->CreateTexture2D(&descriptor, &initial, image.put());
    if (FAILED(result)) { error = hresult_error("Replace mesh texture", result, s.device.get()); return false; }
    result = s.device->CreateShaderResourceView(image.get(), nullptr, view.put());
    if (FAILED(result)) { error = hresult_error("Replace mesh texture view", result, s.device.get()); return false; }
    mesh->image = std::move(image); mesh->view = std::move(view);
    return true;
}

bool RendererD3D11::replace_mesh_material(MeshId id, const std::vector<Vertex>& vertices,
                                         std::uint32_t width, std::uint32_t height,
                                         const std::vector<std::uint8_t>& rgba, std::string& error) {
    error.clear(); auto& s = *state_;
    auto* owned=s.find_mesh(id);
    if (!s.device || !owned || vertices.size() != owned->vertex_count) {
        error = "Material replacement requires owned matching mesh geometry"; return false;
    }
    for (const auto& v : vertices) {
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.u) || !std::isfinite(v.v)) {
            error = "Material replacement contains nonfinite geometry/UV"; return false;
        }
    }
    const std::uint32_t limit = s.feature >= D3D_FEATURE_LEVEL_11_0 ? 16384u : 8192u;
    if (!width || !height || width > limit || height > limit ||
        rgba.size() != static_cast<std::size_t>(width) * height * 4) {
        error = "Material replacement requires bounded RGBA pixels"; return false;
    }
    ComPtr<ID3D11Buffer> buffer;
    ComPtr<ID3D11Texture2D> image;
    ComPtr<ID3D11ShaderResourceView> view;
    D3D11_BUFFER_DESC geometry{};
    geometry.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(Vertex));
    geometry.Usage = D3D11_USAGE_DEFAULT; geometry.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{}; initial.pSysMem = vertices.data();
    HRESULT result = s.device->CreateBuffer(&geometry, &initial, buffer.put());
    if (FAILED(result)) { error = hresult_error("Stage material vertices", result, s.device.get()); return false; }
    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = width; texture.Height = height; texture.MipLevels = 1; texture.ArraySize = 1;
    texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM; texture.SampleDesc.Count = 1;
    texture.Usage = D3D11_USAGE_IMMUTABLE; texture.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    initial = {}; initial.pSysMem = rgba.data(); initial.SysMemPitch = width * 4;
    result = s.device->CreateTexture2D(&texture, &initial, image.put());
    if (FAILED(result)) { error = hresult_error("Stage material texture", result, s.device.get()); return false; }
    result = s.device->CreateShaderResourceView(image.get(), nullptr, view.put());
    if (FAILED(result)) { error = hresult_error("Stage material view", result, s.device.get()); return false; }
    auto& mesh = *owned;
    mesh.vertices = std::move(buffer); mesh.image = std::move(image); mesh.view = std::move(view);
    return true;
}

bool RendererD3D11::upload_effect_image(std::uint32_t width,std::uint32_t height,
    const std::vector<std::uint8_t>& rgba,const std::vector<std::uint8_t>& stp,MeshId& id,std::string& error){
    error.clear();const auto count=std::uint64_t(width)*height;
    if(!width||!height||width>16384||height>16384||count!=stp.size()||count*4!=rgba.size()){
        error="Effect image requires bounded RGBA and one STP bit per texel";return false;}
    for(std::size_t i=0;i<stp.size();++i)if(stp[i]>1||(rgba[4*i+3]!=0&&rgba[4*i+3]!=255)){
        error="Effect image requires binary alpha and raw STP bits";return false;}
    Mesh mesh;mesh.texture_width=width;mesh.texture_height=height;mesh.rgba=rgba;
    for(std::size_t i=0;i<stp.size();++i)if(mesh.rgba[4*i+3])mesh.rgba[4*i+3]=stp[i]?128:255;
    mesh.vertices={{0,0,0,0,0},{1,0,0,1,0},{0,1,0,0,1},{1,1,0,1,1}};
    mesh.indices={0,1,2,2,1,3};MeshId next=0;
    if(!upload_mesh(mesh,next,error))return false;
    state_->find_mesh(next)->effect=true;id=next;return true;
}

bool RendererD3D11::draw_effect_quad(MeshId id,const std::array<Vertex,4>& corners,
    const std::array<std::uint8_t,3>& colour,bool semi,unsigned mode,bool depth_test,std::string& error){
    return draw_effect_quads(id,{corners},colour,semi,mode,depth_test,error);
}

bool RendererD3D11::draw_effect_quads(MeshId id,const std::vector<std::array<Vertex,4>>& quads,
    const std::array<std::uint8_t,3>& colour,bool semi,unsigned mode,bool depth_test,std::string& error){
    error.clear();auto& s=*state_;auto* image=s.find_mesh(id);
    if(!s.frame_open||!image||!image->effect||mode>3||quads.empty()||quads.size()>4096){error="Effect quad requires an open frame, effect image and mode 0..3";return false;}
    for(const auto& corners:quads)for(const auto& v:corners)if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.u)||!std::isfinite(v.v)||v.z<0||v.z>1){
        error="Effect quad coordinates must be finite with depth 0..1";return false;}
    const UINT vertexCount=UINT(quads.size()*6);
    if(vertexCount>s.effect_vertex_capacity){
        D3D11_BUFFER_DESC description{};description.ByteWidth=vertexCount*sizeof(Vertex);
        description.Usage=D3D11_USAGE_DYNAMIC;description.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        description.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        ComPtr<ID3D11Buffer> next;const auto created=s.device->CreateBuffer(&description,nullptr,next.put());
        if(FAILED(created)){error=hresult_error("Create effect vertices",created,s.device.get());return false;}
        s.effect_vertices=std::move(next);s.effect_vertex_capacity=vertexCount;
    }
    constexpr unsigned order[6]={0,1,2,2,1,3};std::vector<Vertex> vertices;vertices.reserve(vertexCount);
    for(const auto& corners:quads)for(unsigned i=0;i<6;++i){auto v=corners[order[i]];
        v.x=v.x/float(s.width)*2-1;v.y=1-v.y/float(s.height)*2;vertices.push_back(v);}
    D3D11_MAPPED_SUBRESOURCE mapped{};
    const auto result=s.context->Map(s.effect_vertices.get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped);
    if(FAILED(result)){error=hresult_error("Map effect quad",result,s.device.get());return false;}
    std::memcpy(mapped.pData,vertices.data(),vertices.size()*sizeof(Vertex));s.context->Unmap(s.effect_vertices.get(),0);
    FrameConstants frame{};frame.mvp[0]=frame.mvp[5]=frame.mvp[10]=frame.mvp[15]=1;
    for(unsigned c=0;c<3;++c)frame.tint[c]=float(colour[c])/128.f;
    frame.tint[3]=semi?1.f:0.f;s.context->UpdateSubresource(s.constants.get(),0,nullptr,&frame,0,0);
    s.context->IASetInputLayout(s.layout.get());s.context->VSSetShader(s.vertex_shader.get(),nullptr,0);
    ID3D11Buffer* buffer=s.effect_vertices.get();const UINT stride=sizeof(Vertex),offset=0;
    s.context->IASetVertexBuffers(0,1,&buffer,&stride,&offset);s.context->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
    auto* view=image->view.get();s.context->PSSetShaderResources(0,1,&view);
    auto* sampler=s.effect_sampler.get();s.context->PSSetSamplers(0,1,&sampler);
    s.context->OMSetDepthStencilState(depth_test?s.effect_depth.get():s.text_depth.get(),0);
    // Opaque and STP samples are disjoint. Non-STP samples always replace B.
    s.context->OMSetBlendState(nullptr,nullptr,0xffffffffu);
    s.context->PSSetShader(s.effect_opaque_shader.get(),nullptr,0);s.context->Draw(vertexCount,0);
    if(semi){const float factor=mode==3?.25f:.5f;const float factors[4]={factor,factor,factor,factor};
        s.context->OMSetBlendState(s.effect_blend[mode].get(),factors,0xffffffffu);
        s.context->PSSetShader(s.effect_semi_shader.get(),nullptr,0);s.context->Draw(vertexCount,0);}
    s.context->OMSetBlendState(s.blend.get(),nullptr,0xffffffffu);
    sampler=s.sampler.get();s.context->PSSetSamplers(0,1,&sampler);
    return true;
}

bool RendererD3D11::draw_effect_gouraud_quad(const std::array<Vertex,4>& corners,
    const std::array<std::array<std::uint8_t,3>,4>& colour,bool semi,unsigned mode,bool depth_test,std::string& error){
    error.clear();auto& s=*state_;
    if(!s.frame_open||mode>3){error="Gouraud effect requires an open frame and blend mode0..3";return false;}
    for(const auto& v:corners)if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||v.z<0||v.z>1){error="Gouraud coordinates must be finite with depth0..1";return false;}
    constexpr unsigned order[6]={0,1,2,2,1,3};std::array<Vertex,6> vertices;std::array<std::uint32_t,6> colours;
    for(unsigned i=0;i<6;++i){const auto at=order[i];auto v=corners[at];
        v.x=v.x/float(s.width)*2-1;v.y=1-v.y/float(s.height)*2;v.u=v.v=0;vertices[i]=v;
        colours[i]=std::uint32_t(colour[at][0])|(std::uint32_t(colour[at][1])<<8)|(std::uint32_t(colour[at][2])<<16)|0xff000000u;
    }
    D3D11_MAPPED_SUBRESOURCE mapped{};auto result=s.context->Map(s.text_vertices.get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped);
    if(FAILED(result)){error=hresult_error("Map Gouraud vertices",result,s.device.get());return false;}
    std::memcpy(mapped.pData,vertices.data(),sizeof(vertices));s.context->Unmap(s.text_vertices.get(),0);
    result=s.context->Map(s.effect_colours.get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped);
    if(FAILED(result)){error=hresult_error("Map Gouraud colours",result,s.device.get());return false;}
    std::memcpy(mapped.pData,colours.data(),sizeof(colours));s.context->Unmap(s.effect_colours.get(),0);
    FrameConstants frame{};frame.mvp[0]=frame.mvp[5]=frame.mvp[10]=frame.mvp[15]=1;
    s.context->UpdateSubresource(s.constants.get(),0,nullptr,&frame,0,0);
    s.context->IASetInputLayout(s.map_layout.get());s.context->VSSetShader(s.effect_colour_vertex_shader.get(),nullptr,0);
    ID3D11Buffer* buffers[2]={s.text_vertices.get(),s.effect_colours.get()};const UINT strides[2]={sizeof(Vertex),sizeof(std::uint32_t)},offsets[2]={0,0};
    s.context->IASetVertexBuffers(0,2,buffers,strides,offsets);s.context->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
    s.context->OMSetDepthStencilState(depth_test?s.effect_depth.get():s.text_depth.get(),0);
    if(semi){const float factor=mode==3?.25f:.5f;const float factors[4]={factor,factor,factor,factor};
        s.context->OMSetBlendState(s.effect_blend[mode].get(),factors,0xffffffffu);}
    else s.context->OMSetBlendState(nullptr,nullptr,0xffffffffu);
    s.context->PSSetShader(s.effect_colour_pixel_shader.get(),nullptr,0);s.context->Draw(6,0);
    s.context->OMSetBlendState(s.blend.get(),nullptr,0xffffffffu);
    s.context->IASetInputLayout(s.layout.get());s.context->VSSetShader(s.vertex_shader.get(),nullptr,0);
    return true;
}

bool RendererD3D11::draw_source_display(std::string& error) {
    error.clear();auto& s=*state_;
    const bool ordinary=s.source_game_frame.frames&&s.source_game_frame.display_completed&&s.source_game_frame.framebuffer_committed&&s.source_game_frame.fence==s.source_sdk.snapshot().fence_sequence;
    const bool loading=source_loading_display().current;
    const auto& handoff=s.loading_scanout_handoff;
    const bool retained=handoff.ready&&s.loading_caller.completed&&handoff.caller==s.loading_caller.serial&&
        handoff.archive==s.loading_process.snapshot().archives&&handoff.device==s.source_sdk.snapshot().device_identity&&
        handoff.sdk_fence==s.source_sdk.snapshot().fence_sequence&&handoff.display_fence==s.source_display.fence&&
        handoff.output==s.source_scanout.output.get();
    if(!s.frame_open||!device_healthy()||s.source_draw_failed||s.source_pending_frame||
       !s.source_scanout.output||(!ordinary&&!loading&&!retained)){
        error="Native window requires an open PC frame and completed, healthy source scanout";return false;
    }
    auto& scan=s.source_scanout;
    if(!scan.completed_view){
        ComPtr<ID3D11ShaderResourceView> view;ComPtr<ID3D11VertexShader> vertex;ComPtr<ID3D11PixelShader> pixel;
        ComPtr<ID3DBlob> vs,ps;
        const auto compile=[&](const char* entry,const char* target,ComPtr<ID3DBlob>& code){
            ComPtr<ID3DBlob> messages;
            const auto hr=D3DCompile(native_graphics_window_shader,sizeof(native_graphics_window_shader)-1,nullptr,nullptr,nullptr,entry,target,
                D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,code.put(),messages.put());
            if(FAILED(hr)){error=hresult_error(entry,hr,s.device.get());if(messages)error.append(static_cast<const char*>(messages->GetBufferPointer()),messages->GetBufferSize());return false;}return true;
        };
        if(!compile("window_vertex","vs_4_0",vs)||!compile("window_pixel","ps_4_0",ps))return false;
        auto hr=s.device->CreateShaderResourceView(scan.output.get(),nullptr,view.put());
        if(FAILED(hr)){error=hresult_error("Create completed scanout view",hr,s.device.get());return false;}
        hr=s.device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,vertex.put());
        if(FAILED(hr)){error=hresult_error("Create window scanout vertex shader",hr,s.device.get());return false;}
        hr=s.device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,pixel.put());
        if(FAILED(hr)){error=hresult_error("Create window scanout pixel shader",hr,s.device.get());return false;}
        scan.completed_view=std::move(view);scan.window_vertex=std::move(vertex);scan.window_pixel=std::move(pixel);
    }
    // Raw PAL scanout is512x256; display aspect is4:3. This is PC scaling,
    // independent of the source logical projection512x410.
    const unsigned width=std::min(s.width,unsigned(std::uint64_t(s.height)*4/3));
    const unsigned height=std::min(s.height,unsigned(std::uint64_t(s.width)*3/4));
    if(!width||!height){error="Native window viewport is empty";return false;}
    const float rectangle[]{float((s.width-width)/2)+s.display_x,float((s.height-height)/2)+s.display_y,float(width),float(height)};
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=16;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=rectangle;ComPtr<ID3D11Buffer> parameters;
    const auto hr=s.device->CreateBuffer(&desc,&initial,parameters.put());
    if(FAILED(hr)){error=hresult_error("Create window scanout viewport",hr,s.device.get());return false;}
    s.context->ClearState();auto* target=s.target.get();auto* image=scan.completed_view.get();auto* buffer=parameters.get();
    s.context->OMSetRenderTargets(1,&target,nullptr);s.context->OMSetBlendState(scan.blend.get(),nullptr,0xffffffffu);
    s.context->OMSetDepthStencilState(scan.depth.get(),0);s.context->RSSetState(scan.raster.get());
    D3D11_VIEWPORT viewport{};viewport.TopLeftX=rectangle[0];viewport.TopLeftY=rectangle[1];viewport.Width=rectangle[2];viewport.Height=rectangle[3];viewport.MaxDepth=1;
    s.context->RSSetViewports(1,&viewport);s.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    s.context->VSSetShader(scan.window_vertex.get(),nullptr,0);s.context->PSSetShader(scan.window_pixel.get(),nullptr,0);
    s.context->PSSetConstantBuffers(0,1,&buffer);s.context->PSSetShaderResources(0,1,&image);s.context->Draw(3,0);
    // Restore normal PC drawing for settings, diagnostics and later frames.
    s.context->ClearState();s.bind_frame();return true;
}

#ifdef HP1_FRAMEBUFFER_FEEDBACK_FIXTURE
bool native_feedback_research_background(RendererD3D11& renderer,std::uint32_t command,std::vector<std::uint16_t>& words,std::string& error){
    for(const auto& entry:renderer.state_->feedback_backgrounds)if(entry.first==command){words=entry.second;error.clear();return true;}
    error="Research feedback draw has no matching observed GPU background";return false;
}
#endif
bool RendererD3D11::readback_source_framebuffer(std::vector<std::uint16_t>& words,std::vector<std::uint8_t>& known,std::string& error){
    if(!state_||state_->source_pending_frame||state_->source_draw_failed||state_->source_game_frame_failed){error="Framebuffer words need completed healthy source GPU state";return false;}
    std::vector<std::uint8_t> rgba;if(!readback_source_surface(rgba,error))return false;
    std::vector<std::uint16_t> result(1024*512);std::vector<std::uint8_t> mask(result.size());
    for(unsigned j=0;j<result.size();++j){mask[j]=std::uint8_t(state_->source_pixel_known.test(j));if(mask[j])result[j]=std::uint16_t((rgba[4*j]>>3)|((rgba[4*j+1]>>3)<<5)|((rgba[4*j+2]>>3)<<10)|(state_->source_pixel_stp.test(j)?32768:0));}
    words=std::move(result);known=std::move(mask);error.clear();return true;
}

bool RendererD3D11::begin_frame(std::string& error, const float clear_rgba[4]) {
    error.clear();
    auto& s = *state_;
    if (!s.device || !s.target || !s.depth_view) { error = "Renderer has no valid frame surface"; return false; }
    if (s.suspended) { error = "Window is minimized"; return false; }
    const float default_clear[4] = {0.025f, 0.035f, 0.055f, 1.0f};
    const float* clear = clear_rgba ? clear_rgba : default_clear;
    for (unsigned i = 0; i < 4; ++i) {
        if (!std::isfinite(clear[i])) { error = "Clear colour must be finite"; return false; }
    }
    s.bind_frame();
    s.context->ClearRenderTargetView(s.target.get(), clear);
    s.context->ClearDepthStencilView(s.depth_view.get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    s.frame_open = true;
    return true;
}

bool RendererD3D11::draw_frame(const float mvp[16], std::string& error) {
    return draw_mesh(state_->default_mesh, mvp, error);
}

bool RendererD3D11::draw_mesh(MeshId id, const float mvp[16], std::string& error) {
    error.clear();
    auto& s = *state_;
    if (!s.frame_open) { error = "Draw requires begin_frame"; return false; }
    auto* owned=s.find_mesh(id);
    if (!mvp || !owned || owned->effect) {
        error = "Draw requires a matrix and an uploaded mesh"; return false;
    }
    auto& mesh = *owned;
    FrameConstants frame{};
    for (unsigned i = 0; i < 16; ++i) {
        if (!std::isfinite(mvp[i])) { error = "Draw matrix must be finite"; return false; }
        frame.mvp[i] = mvp[i];
    }
    frame.tint[0] = frame.tint[1] = frame.tint[2] = frame.tint[3] = 1.0f;
    s.context->UpdateSubresource(s.constants.get(), 0, nullptr, &frame, 0, 0);
    s.context->OMSetDepthStencilState(s.scene_depth.get(), 0);
    s.context->PSSetShader(s.scene_shader.get(), nullptr, 0);
    ID3D11ShaderResourceView* image = mesh.view.get();
    s.context->PSSetShaderResources(0, 1, &image);
    ID3D11Buffer* vertices = mesh.vertices.get();
    const UINT stride = sizeof(Vertex), offset = 0;
    s.context->IASetVertexBuffers(0, 1, &vertices, &stride, &offset);
    s.context->IASetIndexBuffer(mesh.indices.get(), DXGI_FORMAT_R32_UINT, 0);
    s.context->DrawIndexed(mesh.index_count, 0, 0);
    return true;
}

bool RendererD3D11::set_mesh_colours(MeshId id, const std::vector<std::uint32_t>& rgba, std::string& error) {
    error.clear();
    auto& s = *state_;
    auto* mesh = s.find_mesh(id);
    if (!s.device || !mesh || rgba.size() != mesh->vertex_count || rgba.empty()) { error = "Mesh colours must match an uploaded mesh"; return false; }
    if (!mesh->colours) {
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = static_cast<UINT>(rgba.size() * 4); desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA data{}; data.pSysMem = rgba.data();
        const HRESULT result = s.device->CreateBuffer(&desc, &data, mesh->colours.put());
        if (FAILED(result)) { error = hresult_error("Create mesh colour buffer", result); return false; }
        return true;
    }
    s.context->UpdateSubresource(mesh->colours.get(), 0, nullptr, rgba.data(), 0, 0);
    return true;
}

bool RendererD3D11::draw_mesh_lit(MeshId id, const float mvp[16], const MapLight* lights, unsigned count, std::string& error, const MapFog* fog) {
    error.clear();
    auto& s = *state_;
    if (count > 4 || (count && !lights)) { error = "Lit draw takes at most four lights"; return false; }
    if (!s.frame_open) { error = "Draw requires begin_frame"; return false; }
    {
        auto* coloured = s.find_mesh(id);
        if (!count && !fog && (!coloured || !coloured->colours)) return draw_mesh(id, mvp, error);
        if (coloured && !coloured->colours) {
            std::vector<std::uint32_t> neutral(coloured->vertex_count, 0xff808080u);
            if (!set_mesh_colours(id, neutral, error)) return false;
        }
    }
    MapLightConstants constants{};
    for (unsigned i = 0; i < count; ++i) {
        const auto& l = lights[i];
        const float values[] = {l.position[0], l.position[1], l.position[2], l.radius, l.shift_distance, l.shift_intensity,
                                l.channels[0], l.channels[1], l.channels[2]};
        for (float v : values) if (!std::isfinite(v)) { error = "Map light values must be finite"; return false; }
        for (unsigned k = 0; k < 3; ++k) { constants.position[i][k] = l.position[k]; constants.channels[i][k] = l.channels[k]; }
        constants.position[i][3] = l.radius; constants.shift[i][0] = l.shift_distance; constants.shift[i][1] = l.shift_intensity;
    }
    constants.count[0] = float(count);
    if (fog) {
        const float values[] = {fog->row[0], fog->row[1], fog->row[2], fog->row[3], fog->near_z, fog->shift, fog->third, fog->far_z};
        for (float v : values) if (!std::isfinite(v)) { error = "Map fog values must be finite"; return false; }
        for (unsigned k = 0; k < 4; ++k) constants.fog_row[k] = fog->row[k];
        constants.fog[0] = fog->near_z; constants.fog[1] = fog->shift; constants.fog[2] = fog->third; constants.fog[3] = fog->far_z;
    }
    s.context->UpdateSubresource(s.map_light_constants.get(), 0, nullptr, &constants, 0, 0);
    ID3D11Buffer* light_buffer = s.map_light_constants.get();
    s.context->VSSetConstantBuffers(1, 1, &light_buffer);
    auto* owned = s.find_mesh(id);
    if (!mvp || !owned) { error = "Draw requires a matrix and an uploaded mesh"; return false; }
    FrameConstants frame{};
    for (unsigned i = 0; i < 16; ++i) {
        if (!std::isfinite(mvp[i])) { error = "Draw matrix must be finite"; return false; }
        frame.mvp[i] = mvp[i];
    }
    frame.tint[0] = frame.tint[1] = frame.tint[2] = frame.tint[3] = 1.0f;
    s.context->UpdateSubresource(s.constants.get(), 0, nullptr, &frame, 0, 0);
    s.context->OMSetDepthStencilState(s.scene_depth.get(), 0);
    // The lit pair replaces both stages for this draw only.
    s.context->VSSetShader(s.map_vertex_shader.get(), nullptr, 0);
    s.context->PSSetShader(s.map_shader.get(), nullptr, 0);
    ID3D11ShaderResourceView* image = owned->view.get();
    s.context->PSSetShaderResources(0, 1, &image);
    ID3D11Buffer* streams[2] = {owned->vertices.get(), owned->colours.get()};
    const UINT strides[2] = {sizeof(Vertex), 4}, offsets[2] = {0, 0};
    s.context->IASetInputLayout(s.map_layout.get());
    s.context->IASetVertexBuffers(0, 2, streams, strides, offsets);
    s.context->IASetIndexBuffer(owned->indices.get(), DXGI_FORMAT_R32_UINT, 0);
    s.context->DrawIndexed(owned->index_count, 0, 0);
    ID3D11Buffer* none = nullptr; const UINT zero = 0;
    s.context->IASetVertexBuffers(1, 1, &none, &zero, &zero);
    s.context->IASetInputLayout(s.layout.get());
    s.context->VSSetShader(s.vertex_shader.get(), nullptr, 0);
    return true;
}

bool RendererD3D11::store_source_load_slot_offset(const std::array<std::uint32_t,2>& offsets,std::string& error){
    if(!source_graphics_layout()){error="33D00 needs live display offset words";return false;}
    auto& owner=state_->source_layout.state_;
    if(owner.revision==UINT64_MAX){error="33D00 display offset epoch exhausted";return false;}
    // 33D00 and 33D08 update GP words. The four DISPENV writes belong to 1120C.
    owner.display_offset=offsets;++owner.revision;error.clear();return true;
}
bool RendererD3D11::apply_source_display_offset(std::string& error,const std::array<std::uint32_t,2>* loaded){
    if(!source_graphics_layout()){error="1120C needs live graphics layout";return false;}
    auto& owner=state_->source_layout.state_;
    if(owner.revision==UINT64_MAX||owner.applied_source_stores>UINT_MAX-4){error="1120C layout sequence exhausted";return false;}
    const auto offsets=loaded?*loaded:owner.display_offset;
    NativeGraphicsDisplayOffsetPlan plan;
    if(!plan_native_graphics_display_offset(state_->source_colour_profile,owner.layout,std::uint16_t(offsets[0]),
        std::uint16_t(offsets[1]),true,plan,error))return false;
    owner.layout=std::move(plan.after);owner.display_offset=offsets;owner.applied_source_stores+=4;++owner.revision;
    error.clear();return true;
}
void RendererD3D11::set_display_offset(float x, float y) noexcept {
    state_->display_x = std::isfinite(x) ? x : 0.0f; state_->display_y = std::isfinite(y) ? y : 0.0f;
}
bool RendererD3D11::set_text_blend(unsigned mode, std::string& error) {
    auto& s = *state_;
    if (!s.frame_open || mode > 2) { error = "Text blend requires an open frame and mode 0..2"; return false; }
    ID3D11BlendState* state = mode == 1 ? s.blend_add.get() : mode == 2 ? s.blend_subtract.get() : s.blend.get();
    s.context->OMSetBlendState(state, nullptr, 0xffffffffu);
    error.clear(); return true;
}
bool RendererD3D11::draw_text_rgba(const std::uint8_t* rgba,
        std::uint32_t width, std::uint32_t height, std::uint32_t stride_bytes,
        float x, float y, float screen_width, float screen_height,
        float opacity, std::string& error) {
    error.clear();
    auto& s = *state_;
    if (!s.frame_open) { error = "Text requires begin_frame"; return false; }
    const std::uint32_t limit = s.feature >= D3D_FEATURE_LEVEL_11_0 ? 16384u : 8192u;
    if (!rgba || !width || !height || width > limit || height > limit || stride_bytes < width * 4 ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(screen_width) ||
        !std::isfinite(screen_height) || !std::isfinite(opacity) ||
        screen_width <= 0 || screen_height <= 0 || opacity < 0 || opacity > 1) {
        error = "Text requires bounded RGBA, a finite rectangle and opacity 0..1"; return false;
    }
    if (opacity == 0) return true;
    if (s.text_width != width || s.text_height != height || !s.text_image) {
        D3D11_TEXTURE2D_DESC descriptor{};
        descriptor.Width = width; descriptor.Height = height;
        descriptor.MipLevels = 1; descriptor.ArraySize = 1;
        descriptor.Format = DXGI_FORMAT_R8G8B8A8_UNORM; descriptor.SampleDesc.Count = 1;
        descriptor.Usage = D3D11_USAGE_DYNAMIC;
        descriptor.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        descriptor.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        ComPtr<ID3D11Texture2D> image;
        ComPtr<ID3D11ShaderResourceView> image_view;
        HRESULT result = s.device->CreateTexture2D(&descriptor, nullptr, image.put());
        if (FAILED(result)) { error = hresult_error("Create text image", result, s.device.get()); return false; }
        result = s.device->CreateShaderResourceView(image.get(), nullptr, image_view.put());
        if (FAILED(result)) { error = hresult_error("Create text image view", result, s.device.get()); return false; }
        s.text_image = std::move(image); s.text_image_view = std::move(image_view);
        s.text_width = width; s.text_height = height;
    }
    ID3D11ShaderResourceView* no_image = nullptr;
    s.context->PSSetShaderResources(0, 1, &no_image);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    HRESULT result = s.context->Map(s.text_image.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(result)) { error = hresult_error("Map text image", result, s.device.get()); return false; }
    for (std::uint32_t row = 0; row < height; ++row) {
        std::memcpy(static_cast<std::uint8_t*>(mapped.pData) + static_cast<std::size_t>(row) * mapped.RowPitch,
                    rgba + static_cast<std::size_t>(row) * stride_bytes, static_cast<std::size_t>(width) * 4);
    }
    s.context->Unmap(s.text_image.get(), 0);
    const float left = x / static_cast<float>(s.width) * 2.0f - 1.0f;
    const float right = (x + screen_width) / static_cast<float>(s.width) * 2.0f - 1.0f;
    const float top = 1.0f - y / static_cast<float>(s.height) * 2.0f;
    const float bottom = 1.0f - (y + screen_height) / static_cast<float>(s.height) * 2.0f;
    const Vertex vertices[6] = {
        {left, top, 0, 0, 0}, {right, top, 0, 1, 0}, {left, bottom, 0, 0, 1},
        {left, bottom, 0, 0, 1}, {right, top, 0, 1, 0}, {right, bottom, 0, 1, 1}
    };
    result = s.context->Map(s.text_vertices.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(result)) { error = hresult_error("Map text vertices", result, s.device.get()); return false; }
    std::memcpy(mapped.pData, vertices, sizeof(vertices));
    s.context->Unmap(s.text_vertices.get(), 0);
    FrameConstants frame{};
    frame.mvp[0] = frame.mvp[5] = frame.mvp[10] = frame.mvp[15] = 1.0f;
    frame.tint[0] = frame.tint[1] = frame.tint[2] = 1.0f; frame.tint[3] = opacity;
    s.context->UpdateSubresource(s.constants.get(), 0, nullptr, &frame, 0, 0);
    s.context->OMSetDepthStencilState(s.text_depth.get(), 0);
    s.context->PSSetShader(s.text_shader.get(), nullptr, 0);
    ID3D11ShaderResourceView* image = s.text_image_view.get();
    s.context->PSSetShaderResources(0, 1, &image);
    ID3D11Buffer* text_buffer = s.text_vertices.get();
    const UINT vertex_stride = sizeof(Vertex), offset = 0;
    s.context->IASetVertexBuffers(0, 1, &text_buffer, &vertex_stride, &offset);
    s.context->IASetIndexBuffer(nullptr, DXGI_FORMAT_R32_UINT, 0);
    s.context->Draw(6, 0);
    return true;
}

bool RendererD3D11::readback_rgba(std::vector<std::uint8_t>& pixels,
        std::uint32_t& width, std::uint32_t& height, std::string& error) {
    error.clear();
    auto& s = *state_;
    if (!s.frame_open || !s.swap_chain) { error = "Readback requires an open frame before Present"; return false; }
    ComPtr<ID3D11Texture2D> back_buffer;
    HRESULT result = s.swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                             reinterpret_cast<void**>(back_buffer.put()));
    if (FAILED(result)) { error = hresult_error("Get capture buffer", result, s.device.get()); return false; }
    D3D11_TEXTURE2D_DESC descriptor{};
    back_buffer->GetDesc(&descriptor);
    const bool bgra = descriptor.Format == DXGI_FORMAT_B8G8R8A8_UNORM;
    if (descriptor.Format != DXGI_FORMAT_R8G8B8A8_UNORM && !bgra) {
        error = "Readback surface is not an 8-bit RGBA/BGRA image"; return false;
    }
    if (!s.readback) {
        descriptor.Usage = D3D11_USAGE_STAGING; descriptor.BindFlags = 0;
        descriptor.CPUAccessFlags = D3D11_CPU_ACCESS_READ; descriptor.MiscFlags = 0;
        result = s.device->CreateTexture2D(&descriptor, nullptr, s.readback.put());
        if (FAILED(result)) { error = hresult_error("Create readback surface", result, s.device.get()); return false; }
    }
    s.context->CopyResource(s.readback.get(), back_buffer.get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    result = s.context->Map(s.readback.get(), 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(result)) { error = hresult_error("Map readback surface", result, s.device.get()); return false; }
    try {
        pixels.resize(static_cast<std::size_t>(s.width) * s.height * 4);
    } catch (...) {
        s.context->Unmap(s.readback.get(), 0);
        error = "Unable to allocate readback RGBA image"; return false;
    }
    for (std::uint32_t row = 0; row < s.height; ++row) {
        const auto* source = static_cast<const std::uint8_t*>(mapped.pData) + static_cast<std::size_t>(row) * mapped.RowPitch;
        auto* destination = pixels.data() + static_cast<std::size_t>(row) * s.width * 4;
        std::memcpy(destination, source, static_cast<std::size_t>(s.width) * 4);
        if (bgra) for (std::uint32_t column = 0; column < s.width; ++column) std::swap(destination[column * 4], destination[column * 4 + 2]);
    }
    s.context->Unmap(s.readback.get(), 0);
    width = s.width; height = s.height;
    return true;
}

bool RendererD3D11::present(bool vsync, std::string& error, bool* displayed) {
    error.clear();
    if (displayed) *displayed = false;
    auto& s = *state_;
    if (!s.frame_open || !s.swap_chain) { error = "Present requires begin_frame"; return false; }
    const HRESULT result = s.swap_chain->Present(vsync ? 1 : 0, 0);
    s.frame_open = false;
    if (FAILED(result)) { error = hresult_error("Present", result, s.device.get()); return false; }
    if (displayed) *displayed = result == S_OK;
    return true;
}

bool RendererD3D11::using_warp() const noexcept { return state_->warp; }
const std::string& RendererD3D11::adapter_name() const noexcept { return state_->adapter; }
std::uint32_t RendererD3D11::width() const noexcept { return state_->width; }
std::uint32_t RendererD3D11::height() const noexcept { return state_->height; }

#ifdef HP1_RENDERER_RESIZE_FIXTURE
struct RendererResizeFixture {
    static IUnknown* hold_back_buffer(RendererD3D11& renderer) {
        IUnknown* buffer=nullptr;
        const auto result=renderer.state_->swap_chain->GetBuffer(0,__uuidof(ID3D11Texture2D),
                                                               reinterpret_cast<void**>(&buffer));
        return SUCCEEDED(result)?buffer:nullptr;
    }
};
void fail_resize_fixture_depth_once() { fail_next_depth_allocation=true; }
IUnknown* hold_resize_fixture_buffer(RendererD3D11& renderer) {
    return RendererResizeFixture::hold_back_buffer(renderer);
}
#endif

#ifdef HP1_RENDERER_SOURCE_DRAW_FIXTURE
struct RendererSourceDrawFixture {
    static bool seed(RendererD3D11& renderer,std::string& error){
        if(!renderer.state_||!renderer.device_healthy()||!renderer.state_->source_surface_target||
           renderer.state_->source_sdk.snapshot().first_draw_published||renderer.state_->source_pixel_known.any()){
            error="Source draw fixture requires untouched private target";return false;}
        const float sentinel[]{1,0,1,1};renderer.state_->context->ClearRenderTargetView(renderer.state_->source_surface_target.get(),sentinel);return true;
    }
    static std::size_t known(const RendererD3D11& renderer){return renderer.state_->source_pixel_known.count();}
    static bool known_pixel(const RendererD3D11& renderer,unsigned x,unsigned y){return renderer.state_->source_pixel_known.test(std::size_t(y)*1024+x);}
    static std::array<std::uint32_t,6> draw_state(const RendererD3D11& renderer){return renderer.state_->source_draw_state;}
};
bool seed_source_draw_fixture(RendererD3D11& renderer,std::string& error){return RendererSourceDrawFixture::seed(renderer,error);}
std::size_t known_source_draw_fixture(const RendererD3D11& renderer){return RendererSourceDrawFixture::known(renderer);}
bool known_source_pixel_fixture(const RendererD3D11& renderer,unsigned x,unsigned y){return RendererSourceDrawFixture::known_pixel(renderer,x,y);}
std::array<std::uint32_t,6> source_draw_state_fixture(const RendererD3D11& renderer){return RendererSourceDrawFixture::draw_state(renderer);}
#endif

#ifdef HP1_RENDERER_SOURCE_DISPLAY_FIXTURE
struct RendererSourceDisplayFixture {
    static const std::bitset<1024*512>& known(const RendererD3D11& renderer){return renderer.state_->source_pixel_known;}
    static bool enabledSample(RendererD3D11& renderer,std::vector<std::uint8_t>& pixels,std::string& error){
        auto& s=*renderer.state_;if(!s.source_sdk.snapshot().full_startup_completed||!s.source_sdk.snapshot().source_display_enabled||s.source_display.parameters[6]!=1){error="Enabled display fixture requires actual completed source startup";return false;}
        std::vector<std::uint8_t> pattern(512*256*4),black(512*256*4);
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){const auto at=(std::size_t(y)*512+x)*4;pattern[at]=std::uint8_t(x%251);pattern[at+1]=std::uint8_t(y%251);pattern[at+2]=std::uint8_t((x+2*y)%251);pattern[at+3]=black[at+3]=255;}
        const D3D11_BOX box{0,0,0,512,256,1};s.context->UpdateSubresource(s.source_surface.get(),0,&box,pattern.data(),512*4,0);
        draw_native_scanout(s.context.get(),s.source_scanout,512,256);
        const bool sampled=readback_native_rgba(s.device.get(),s.context.get(),s.source_scanout.output.get(),512,256,pixels,error);
        // Restore the exact accepted black crop even if the diagnostic read
        // fails. Only private test GPU pixels change;logical flags never do.
        s.context->UpdateSubresource(s.source_surface.get(),0,&box,black.data(),512*4,0);draw_native_scanout(s.context.get(),s.source_scanout,512,256);
        return sampled;
    }
    static std::array<std::uintptr_t,5> resources(RendererD3D11& renderer){auto& s=*renderer.state_;
        return {reinterpret_cast<std::uintptr_t>(s.source_scanout.vertex.get()),reinterpret_cast<std::uintptr_t>(s.source_scanout.pixel.get()),reinterpret_cast<std::uintptr_t>(s.source_scanout.output.get()),reinterpret_cast<std::uintptr_t>(s.source_scanout.parameters.get()),s.source_pixel_known.count()};}
    static bool seed(RendererD3D11& renderer,std::string& error){
        if(!renderer.state_||!renderer.device_healthy()||renderer.state_->source_sdk.snapshot().first_draw_published||renderer.state_->source_pixel_known.any()){
            error="Display fixture requires private untouched source target";return false;}
        std::vector<std::uint8_t> pixels(1024*512*4);
        for(unsigned y=0;y<512;++y)for(unsigned x=0;x<1024;++x){const auto at=(std::size_t(y)*1024+x)*4;pixels[at]=std::uint8_t(x%251);pixels[at+1]=std::uint8_t(y%251);pixels[at+2]=std::uint8_t((x+2*y)%251);pixels[at+3]=255;}
        renderer.state_->context->UpdateSubresource(renderer.state_->source_surface.get(),0,nullptr,pixels.data(),1024*4,0);return true;
    }
    static bool sample(RendererD3D11& renderer,std::vector<std::uint8_t>& pixels,std::string& error){
        auto& s=*renderer.state_;if(!renderer.device_healthy()||!s.source_display.initialized){error="Display fixture needs actual current scanout resources";return false;}
        // Diagnostic pass to a private inspection target. It does NOT enable
        // the source display or change current output/SDK/source knownness.
        auto words=s.source_display.parameters;words[6]=1;ComPtr<ID3D11Buffer> parameters;
        if(!create_scanout_parameters(s.device.get(),words,parameters,error))return false;
        D3D11_TEXTURE2D_DESC desc{};s.source_scanout.output->GetDesc(&desc);ComPtr<ID3D11Texture2D> inspect;auto hr=s.device->CreateTexture2D(&desc,nullptr,inspect.put());
        if(FAILED(hr)){error=hresult_error("Create scanout inspection target",hr,s.device.get());return false;}
        ComPtr<ID3D11RenderTargetView> target;hr=s.device->CreateRenderTargetView(inspect.get(),nullptr,target.put());if(FAILED(hr)){error=hresult_error("Create scanout inspection view",hr,s.device.get());return false;}
        draw_native_scanout(s.context.get(),s.source_scanout,512,256,target.get(),parameters.get());
        return readback_native_rgba(s.device.get(),s.context.get(),inspect.get(),512,256,pixels,error);
    }
};
std::array<std::uintptr_t,5> resources_source_display_fixture(RendererD3D11& renderer){return RendererSourceDisplayFixture::resources(renderer);}
const std::bitset<1024*512>& known_source_display_fixture(const RendererD3D11& renderer){return RendererSourceDisplayFixture::known(renderer);}
bool enabled_source_display_fixture(RendererD3D11& renderer,std::vector<std::uint8_t>& pixels,std::string& error){return RendererSourceDisplayFixture::enabledSample(renderer,pixels,error);}
bool seed_source_display_fixture(RendererD3D11& renderer,std::string& error){return RendererSourceDisplayFixture::seed(renderer,error);}
bool sample_source_display_fixture(RendererD3D11& renderer,std::vector<std::uint8_t>& pixels,std::string& error){return RendererSourceDisplayFixture::sample(renderer,pixels,error);}
#endif

} // namespace hp1native
