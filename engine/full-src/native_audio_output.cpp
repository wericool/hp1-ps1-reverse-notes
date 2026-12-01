#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <xaudio2.h>
#include <xapo.h>
#include <xaudio2fx.h>
#include "native_reverb_parameters.h"
#include "native_original_reverb_processor.h"
#include <cstring>
#include <cwchar>
#include "native_audio_output.h"
#include <atomic>
#include <cmath>
#include <limits>
#include <map>
#include <new>
#include <utility>
#include <chrono>
#include <condition_variable>
#include <mutex>

namespace hp1native {
namespace {
std::uint64_t allocate_owner() {
    static std::atomic<std::uint64_t> next{1};
    auto current=next.load(std::memory_order_relaxed);
    while(current!=std::numeric_limits<std::uint64_t>::max()) {
        if(next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))return current;
    }
    return 0;
}
std::string failure(const char* operation,HRESULT result) {
    return std::string(operation)+" failed (HRESULT "+std::to_string(static_cast<std::int32_t>(result))+")";
}
struct BufferRefill {virtual bool refill(void*)noexcept=0;virtual ~BufferRefill()=default;};
struct Callback final:IXAudio2VoiceCallback {
    enum class Terminal { Live, Finished, Failed, Cancelled };
    std::atomic<Terminal> terminal{Terminal::Live};
    std::atomic<bool> started{false},consumed{false},ended{false};
    std::atomic<std::int32_t> error{0};
    std::atomic<std::uint64_t> loops{0};
    BufferRefill* refill_owner=nullptr; // immutable until DestroyVoice joins callbacks
    std::atomic<bool> refill_enabled{true};

    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {
        ended.store(true,std::memory_order_release);
        auto expected=Terminal::Live;
        terminal.compare_exchange_strong(expected,Terminal::Finished,std::memory_order_acq_rel);
    }
    void STDMETHODCALLTYPE OnBufferStart(void*) override {started.store(true,std::memory_order_release);}
    void STDMETHODCALLTYPE OnBufferEnd(void* context) override {
        if(refill_owner){
            if(refill_enabled.load(std::memory_order_acquire)&&terminal.load(std::memory_order_acquire)==Terminal::Live&&
               !refill_owner->refill(context))OnVoiceError(context,E_FAIL);
            return; // An internal chunk is not the end of the original asset.
        }
        consumed.store(true,std::memory_order_release);
    }
    void STDMETHODCALLTYPE OnLoopEnd(void*) override {
        auto previous=loops.load(std::memory_order_relaxed);
        while(previous!=std::numeric_limits<std::uint64_t>::max()&&
              !loops.compare_exchange_weak(previous,previous+1,std::memory_order_release,std::memory_order_relaxed)){}
    }
    void STDMETHODCALLTYPE OnVoiceError(void*,HRESULT value) override {
        error.store(static_cast<std::int32_t>(value),std::memory_order_release);
        auto expected=Terminal::Live;
        terminal.compare_exchange_strong(expected,Terminal::Failed,std::memory_order_acq_rel);
    }
};
struct AdpcmRefill final:BufferRefill {
    static constexpr unsigned chunk_frames=28*72;
    struct Chunk {std::array<std::int16_t,chunk_frames> samples{};};
    std::array<Chunk,3> chunks;
    NativeAdpcmLoopDecoder decoder;
    IXAudio2SourceVoice* source=nullptr;
    Callback* callback=nullptr;
    std::atomic<std::uint64_t> generated{0},submitted{0},refills{0};
    std::atomic<std::int16_t> repeat_sample{0};
    std::atomic<bool> repeat_known{false};
    bool submit(Chunk& chunk)noexcept{
        if(submitted.load(std::memory_order_relaxed)==UINT64_MAX||!decoder.read(chunk.samples.data(),chunk.samples.size()))return false;
        generated.store(decoder.generated_frames(),std::memory_order_release);
        std::int16_t sample=0;if(decoder.first_repeat_sample(sample)){
            repeat_sample.store(sample,std::memory_order_relaxed);repeat_known.store(true,std::memory_order_release);
        }
        if(!callback->refill_enabled.load(std::memory_order_acquire))return true;
        XAUDIO2_BUFFER buffer{};buffer.AudioBytes=UINT32(chunk.samples.size()*sizeof(std::int16_t));
        buffer.pAudioData=reinterpret_cast<const BYTE*>(chunk.samples.data());buffer.pContext=&chunk;
        if(FAILED(source->SubmitSourceBuffer(&buffer)))return false;
        submitted.fetch_add(1,std::memory_order_release);return true;
    }
    bool refill(void* context)noexcept override{
        if(refills.load(std::memory_order_relaxed)==UINT64_MAX)return false;
        for(auto& chunk:chunks)if(context==&chunk){
            if(!submit(chunk))return false;
            refills.fetch_add(1,std::memory_order_release);return true;
        }
        return false;
    }
};
struct ProcessingObservation {
    bool original_filters=false;
    std::atomic<bool> original_write_enabled{true};
    std::atomic<std::uint64_t> original_ticks{0},original_writes{0};
    bool channel_gains_enabled=false;
    std::atomic<std::uint64_t> channel_gains{0x3F8000003F800000ULL};
    std::atomic<std::uint64_t> processed_channel_gains{0x3F8000003F800000ULL};
    bool envelope_enabled=false;
    std::atomic<bool> held_keyon_admitted{false};
    std::atomic<bool>* source_started=nullptr;
    std::atomic<bool>* source_ended=nullptr;
    std::atomic<bool> envelope_started{false},release_requested{false},source_paused{false},source_pitch_zero{false},source_pitch_zero_processed{false};
    std::atomic<std::uint64_t> source_pitch_zero_frames{0};
    std::atomic<unsigned> envelope_level{0},envelope_phase{0};
    std::atomic<std::uint64_t> envelope_ticks{0},envelope_frames{0};
    std::atomic<unsigned> sample_rate{0},channels{0},bits{0};
    std::atomic<std::uint64_t> locks{0},calls{0},valid_frames{0},silent_frames{0},disabled{0};
    std::atomic<std::uint64_t> nonzero_output_samples{0},significant_output_samples{0};
    std::atomic<bool> exhausted{false},error{false};
    std::atomic<std::uint32_t> input_peak{0},output_peak{0};
    void add(std::atomic<std::uint64_t>& value,std::uint64_t amount){
        auto old=value.load(std::memory_order_relaxed);
        for(;;){const auto limit=std::numeric_limits<std::uint64_t>::max();
            const auto next=amount>limit-old?limit:old+amount;
            if(value.compare_exchange_weak(old,next,std::memory_order_release,std::memory_order_relaxed)){
                if(next==limit)exhausted.store(true,std::memory_order_release);
                return;}
        }
    }
    void peak(std::atomic<std::uint32_t>& value,float sample){
        if(!std::isfinite(sample)){error.store(true,std::memory_order_release);return;}
        const float magnitude=std::fabs(sample);std::uint32_t bits_value=0;std::memcpy(&bits_value,&magnitude,4);
        auto old=value.load(std::memory_order_relaxed);
        while(old<bits_value&&!value.compare_exchange_weak(old,bits_value,std::memory_order_release,std::memory_order_relaxed)){}
    }
};
constexpr GUID processing_iid{0xa410b984,0x9839,0x4819,{0xa0,0xbe,0x28,0x56,0xae,0x6b,0x3a,0xdb}};
constexpr GUID unknown_iid{0,0,0,{0xc0,0,0,0,0,0,0,0x46}};
// MinGW xapo.h omits this Windows SDK HRESULT (FACILITY_XAPO=0x897).
constexpr HRESULT format_unsupported=MAKE_HRESULT(SEVERITY_ERROR,0x897,1);
constexpr GUID float_subtype{3,0,0x0010,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}};
class ProcessingObserver final:public IXAPO {
    std::atomic<ULONG> refs_{1};std::shared_ptr<ProcessingObservation> state_;
    NativeAudioEnvelope envelope_;bool saw_start_=false,saw_release_=false;
    float held_samples_[2]{};
    std::unique_ptr<NativeOriginalReverbProcessor> original_;
    unsigned channels_=0,rate_=0,in_max_=0,out_max_=0;bool locked_=false,initialized_=false;
    static bool format(const WAVEFORMATEX* f){
        if(!f||!f->nChannels||f->nChannels>2||f->wBitsPerSample!=32||f->nBlockAlign!=4*f->nChannels||
           f->nSamplesPerSec<1000||f->nSamplesPerSec>192000)return false;
        if(f->wFormatTag==WAVE_FORMAT_IEEE_FLOAT)return f->cbSize==0;
        if(f->wFormatTag!=WAVE_FORMAT_EXTENSIBLE||f->cbSize!=22)return false;
        const auto* e=reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(f);
        return e->Samples.wValidBitsPerSample==32&&IsEqualGUID(e->SubFormat,float_subtype);
    }
    static bool compatible(const WAVEFORMATEX* a,const WAVEFORMATEX* b){
        return format(a)&&format(b)&&a->nChannels==b->nChannels&&a->nSamplesPerSec==b->nSamplesPerSec;
    }
    static HRESULT support(const WAVEFORMATEX* known,const WAVEFORMATEX* requested,WAVEFORMATEX** closest){
        if(!format(known)||!requested||!requested->nChannels||!requested->nSamplesPerSec||!requested->wBitsPerSample)return E_INVALIDARG;
        if(compatible(known,requested))return S_OK;
        if(closest){
            const auto bytes=sizeof(WAVEFORMATEX)+known->cbSize;
            auto* copy=static_cast<WAVEFORMATEX*>(CoTaskMemAlloc(bytes));if(!copy)return E_OUTOFMEMORY;
            std::memcpy(copy,known,bytes);*closest=copy;
        }
        return format_unsupported;
    }
    ~ProcessingObserver()=default;
public:
    explicit ProcessingObserver(std::shared_ptr<ProcessingObservation> s,std::uint16_t a1=0,std::uint16_t a2=0):state_(std::move(s)),envelope_(a1,a2){}
    ProcessingObserver(std::shared_ptr<ProcessingObservation> s,std::unique_ptr<NativeOriginalReverbProcessor> original):state_(std::move(s)),original_(std::move(original)){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** out) override {
        if(!out)return E_POINTER;
        *out=nullptr;
        if(!IsEqualGUID(iid,unknown_iid)&&!IsEqualGUID(iid,processing_iid))return E_NOINTERFACE;
        *out=static_cast<IXAPO*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return refs_.fetch_add(1)+1;}
    ULONG STDMETHODCALLTYPE Release() override{const auto n=refs_.fetch_sub(1)-1;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE GetRegistrationProperties(XAPO_REGISTRATION_PROPERTIES** out) override {
        if(!out)return E_POINTER;
        auto* p=static_cast<XAPO_REGISTRATION_PROPERTIES*>(CoTaskMemAlloc(sizeof(XAPO_REGISTRATION_PROPERTIES)));
        if(!p)return E_OUTOFMEMORY;
        *p={};
        p->clsid={0x74debd8d,0xc028,0x4f87,{0xa2,0xc3,0x59,0x8b,0x1d,0xa7,0xa1,0x39}};
        std::wcscpy(p->FriendlyName,L"HP1Native float processing observer");std::wcscpy(p->CopyrightInfo,L"HP1Native");p->MajorVersion=1;
        p->Flags=XAPO_FLAG_CHANNELS_MUST_MATCH|XAPO_FLAG_FRAMERATE_MUST_MATCH|XAPO_FLAG_BITSPERSAMPLE_MUST_MATCH|XAPO_FLAG_BUFFERCOUNT_MUST_MATCH|XAPO_FLAG_INPLACE_SUPPORTED;
        p->MinInputBufferCount=p->MaxInputBufferCount=p->MinOutputBufferCount=p->MaxOutputBufferCount=1;*out=p;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE IsInputFormatSupported(const WAVEFORMATEX* out,const WAVEFORMATEX* in,WAVEFORMATEX** closest) override {
        if(original_&&(!format(out)||out->nChannels!=2||out->nSamplesPerSec!=44100))return E_INVALIDARG;
        return support(out,in,closest);
    }
    HRESULT STDMETHODCALLTYPE IsOutputFormatSupported(const WAVEFORMATEX* in,const WAVEFORMATEX* out,WAVEFORMATEX** closest) override {
        if(original_&&(!format(in)||in->nChannels!=2||in->nSamplesPerSec!=44100))return E_INVALIDARG;
        return support(in,out,closest);
    }
    HRESULT STDMETHODCALLTYPE Initialize(const void*,UINT32 length) override{if(initialized_||length)return E_INVALIDARG;initialized_=true;return S_OK;}
    void STDMETHODCALLTYPE Reset() override{
        if(original_){original_->reset_history();state_->original_ticks.store(0);state_->original_writes.store(0);}
    }
    HRESULT STDMETHODCALLTYPE LockForProcess(UINT32 ni,const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS* in,
        UINT32 no,const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS* out) override {
        if(!initialized_||locked_||ni!=1||no!=1||!in||!out||!compatible(in[0].pFormat,out[0].pFormat)||!in[0].MaxFrameCount||!out[0].MaxFrameCount)return E_INVALIDARG;
        if(original_&&(in[0].pFormat->nSamplesPerSec!=44100||in[0].pFormat->nChannels!=2))return format_unsupported;
        rate_=in[0].pFormat->nSamplesPerSec;channels_=in[0].pFormat->nChannels;in_max_=in[0].MaxFrameCount;out_max_=out[0].MaxFrameCount;locked_=true;
        state_->sample_rate.store(in[0].pFormat->nSamplesPerSec);state_->channels.store(channels_);state_->bits.store(32);state_->add(state_->locks,1);return S_OK;
    }
    void STDMETHODCALLTYPE UnlockForProcess() override{locked_=false;}
    void STDMETHODCALLTYPE Process(UINT32 ni,const XAPO_PROCESS_BUFFER_PARAMETERS* in,UINT32 no,XAPO_PROCESS_BUFFER_PARAMETERS* out,WINBOOL enabled) override {
        state_->add(state_->calls,1);if(!enabled)state_->add(state_->disabled,1);
        if(!locked_||ni!=1||no!=1||!in||!out){state_->error.store(true);return;}
        const auto frames=in[0].ValidFrameCount;
        if(frames>in_max_||frames>out_max_||(!out[0].pBuffer&&frames)||(!in[0].pBuffer&&frames&&in[0].BufferFlags==XAPO_BUFFER_VALID)){
            out[0].ValidFrameCount=0;out[0].BufferFlags=XAPO_BUFFER_SILENT;state_->error.store(true);return;
        }
        out[0].ValidFrameCount=frames;out[0].BufferFlags=in[0].BufferFlags;
        const auto count=std::size_t(frames)*channels_;
        const bool silent=in[0].BufferFlags==XAPO_BUFFER_SILENT;
        if(!silent&&in[0].BufferFlags!=XAPO_BUFFER_VALID){state_->error.store(true);out[0].BufferFlags=XAPO_BUFFER_SILENT;return;}
        if(silent)state_->add(state_->silent_frames,frames);else state_->add(state_->valid_frames,frames);
        const auto* input=static_cast<const float*>(in[0].pBuffer);auto* output=static_cast<float*>(out[0].pBuffer);
        if(original_){
            if(!enabled){
                if(silent){if(count)std::memset(output,0,count*sizeof(float));}
                else if(input!=output&&count)std::memcpy(output,input,count*sizeof(float));
                return;
            }
            original_->set_writes_enabled(state_->original_write_enabled.load(std::memory_order_acquire));
            float gains[2]{1,1};const auto packed=state_->channel_gains.load(std::memory_order_acquire);
            std::memcpy(gains,&packed,sizeof(packed));state_->processed_channel_gains.store(packed,std::memory_order_release);
            std::uint64_t nonzero=0,significant=0;
            for(unsigned frame=0;frame<frames;++frame){
                const float left=silent?0:input[frame*2],right=silent?0:input[frame*2+1];
                std::array<float,2> sample{};
                if(!original_->process(left,right,sample)){state_->error.store(true);sample={{0,0}};}
                for(unsigned ch=0;ch<2;++ch){
                    state_->peak(state_->input_peak,ch?right:left);
                    const float value=sample[ch]*(enabled?gains[ch]:1.0f);output[frame*2+ch]=value;
                    state_->peak(state_->output_peak,value);
                    if(value!=0&&std::isfinite(value)){++nonzero;if(std::fabs(value)>1e-7f)++significant;}
                }
            }
            state_->add(state_->nonzero_output_samples,nonzero);state_->add(state_->significant_output_samples,significant);
            state_->original_ticks.store(original_->ticks());state_->original_writes.store(original_->writes());
            out[0].BufferFlags=nonzero?XAPO_BUFFER_VALID:XAPO_BUFFER_SILENT;return;
        }
        if(!state_->envelope_enabled){
            float gains[2]{1,1};
            if(enabled&&state_->channel_gains_enabled){
                const auto packed=state_->channel_gains.load(std::memory_order_acquire);
                std::memcpy(gains,&packed,sizeof(packed));
                state_->processed_channel_gains.store(packed,std::memory_order_release);
            }
            if(silent){if(count)std::memset(output,0,count*sizeof(float));return;}
            if(input!=output&&count)std::memcpy(output,input,count*sizeof(float));
            std::uint64_t nonzero=0,significant=0;
            for(std::size_t j=0;j<count;++j){
                const float sample=input[j];state_->peak(state_->input_peak,sample);
                output[j]=sample*gains[j%channels_];state_->peak(state_->output_peak,output[j]);
                if(output[j]!=0&&std::isfinite(output[j])){++nonzero;if(std::fabs(output[j])>1e-7f)++significant;}
            }
            state_->add(state_->nonzero_output_samples,nonzero);state_->add(state_->significant_output_samples,significant);
            return;
        }
        if(!saw_start_ && ((state_->source_started && state_->source_started->load(std::memory_order_acquire)) ||
                            state_->held_keyon_admitted.load(std::memory_order_acquire))){
            saw_start_=true;envelope_.key_on();state_->envelope_started.store(true,std::memory_order_release);
        }
        if(saw_start_&&state_->release_requested.load(std::memory_order_acquire)&&!saw_release_){saw_release_=true;envelope_.key_off();}
        const bool zero=state_->source_pitch_zero.load(std::memory_order_acquire);
        state_->source_pitch_zero_processed.store(zero,std::memory_order_release);
        if(zero)state_->add(state_->source_pitch_zero_frames,frames);
        // OnStreamEnd can precede the final valid effect quantum. Render that
        // quantum before muting; only a subsequent silent pass is pre-muted.
        const bool ended=state_->source_ended&&state_->source_ended->load(std::memory_order_acquire);
        if(ended&&silent)envelope_.finish();
        if(zero&&enabled&&saw_start_)out[0].BufferFlags=XAPO_BUFFER_VALID;
        for(unsigned frame=0;frame<frames;++frame){
            const float gain=!enabled?1.0f:state_->source_paused.load(std::memory_order_acquire)?float(envelope_.level())/32768.0f:envelope_.sample(rate_);
            for(unsigned ch=0;ch<channels_;++ch){const auto j=std::size_t(frame)*channels_+ch;
                if(!silent)held_samples_[ch]=input[j];
                const float sample=zero&&state_->source_paused.load(std::memory_order_acquire)?0.0f:zero&&saw_start_?held_samples_[ch]:silent?0.0f:input[j];state_->peak(state_->input_peak,sample);
                output[j]=sample*gain;state_->peak(state_->output_peak,output[j]);}
        }
        std::uint64_t nonzero=0,significant=0;
        for(std::size_t j=0;j<count;++j)if(output[j]!=0&&std::isfinite(output[j])){++nonzero;if(std::fabs(output[j])>1e-7f)++significant;}
        state_->add(state_->nonzero_output_samples,nonzero);state_->add(state_->significant_output_samples,significant);
        if(ended)envelope_.finish();
        state_->envelope_level.store(envelope_.level());state_->envelope_phase.store(unsigned(envelope_.phase()));
        state_->envelope_ticks.store(envelope_.ticks());state_->envelope_frames.store(envelope_.frames());
    }
    UINT32 STDMETHODCALLTYPE CalcInputFrames(UINT32 frames) override{return frames;}
    UINT32 STDMETHODCALLTYPE CalcOutputFrames(UINT32 frames) override{return frames;}
};
struct Voice {
    Callback callback;
    NativePcmAudio pcm;
    XAUDIO2_BUFFER deferred_buffer{};
    std::unique_ptr<AdpcmRefill> adpcm;
    IXAudio2SourceVoice* source=nullptr;
    ProcessingObserver* observer=nullptr;
    std::shared_ptr<ProcessingObservation> processing;
    bool reverb_send_attached=false;
    bool paused=false,source_pitch_zero=false;
    bool playback_admitted=false;
    bool looping=false,loop_exit_requested=false,explicit_loop_region=false;
    std::uint32_t loop_begin=0,loop_length=0;
    std::uint64_t routing_sequence=0;
    float max_frequency_ratio=2;
    ~Voice() {callback.refill_enabled.store(false,std::memory_order_release);if(source)source->DestroyVoice();if(observer)observer->Release();}
};
}
struct NativeReverbBus {
    IXAudio2SubmixVoice* voice=nullptr;
    IXAudio2SubmixVoice* core_voice=nullptr;
    IUnknown* reverb=nullptr;
    ProcessingObserver* observer=nullptr;
    std::shared_ptr<ProcessingObservation> processing;
    bool depth_known=false,depth_enabled=false;
    std::array<std::uint16_t,2> raw_depth{};
    std::array<float,2> requested_depth{};
    ~NativeReverbBus(){if(voice)voice->DestroyVoice();if(core_voice)core_voice->DestroyVoice();if(observer)observer->Release();if(reverb)reverb->Release();}
};
struct NativeAudioOutput::Impl {
    struct EngineObservation final:IXAudio2EngineCallback {
        std::atomic<std::uint64_t> completed{0};std::atomic<HRESULT> error{S_OK};
        std::mutex mutex;std::condition_variable changed;
        void STDMETHODCALLTYPE OnProcessingPassStart() override {}
        void STDMETHODCALLTYPE OnProcessingPassEnd() override {
            auto before=completed.load(std::memory_order_relaxed);
            while(before!=std::numeric_limits<std::uint64_t>::max()&&!completed.compare_exchange_weak(before,before+1,std::memory_order_release,std::memory_order_relaxed)){}
            changed.notify_all();
        }
        void STDMETHODCALLTYPE OnCriticalError(HRESULT value) override {error.store(value,std::memory_order_release);changed.notify_all();}
    } observation;
    bool observation_registered=false;
    IXAudio2* engine=nullptr;
    IXAudio2MasteringVoice* mastering=nullptr;
    IXAudio2SubmixVoice* stereo_mix=nullptr;
    std::unique_ptr<NativeReverbBus> wet_bus;
    bool owns_com=false;
    const std::uint64_t owner=allocate_owner();
    unsigned voice_limit=24;
    std::uint64_t next_id=1;
    std::uint32_t next_operation_set=1;
    bool group_activation_failed=false;
    std::map<std::uint64_t,std::unique_ptr<Voice>> voices;
    std::vector<float> default_mix_matrix;
    ~Impl() {
        if(engine&&observation_registered)engine->UnregisterForCallbacks(&observation);
        voices.clear();
        wet_bus.reset();
        if(stereo_mix)stereo_mix->DestroyVoice();
        if(mastering)mastering->DestroyVoice();
        if(engine)engine->Release();
        if(owns_com)CoUninitialize();
    }
};
NativeAudioOutput::NativeAudioOutput():impl_(std::make_unique<Impl>()) {}
NativeAudioOutput::~NativeAudioOutput()=default;
bool NativeAudioOutput::initialize(std::string& error,unsigned voice_limit) {
    if(!voice_limit||voice_limit>128){error="Native audio voice budget outside1..128";return false;}
    if(!impl_->owner){error="Native audio owner space exhausted";return false;}
    if(impl_->engine){if(voice_limit!=impl_->voice_limit){error="Native audio initialized with a different voice budget";return false;}error.clear();return true;}
    const auto com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(com)&&com!=RPC_E_CHANGED_MODE){error=failure("Audio COM initialization",com);return false;}
    impl_->owns_com=SUCCEEDED(com);
    auto result=XAudio2Create(&impl_->engine,0,XAUDIO2_DEFAULT_PROCESSOR);
    if(SUCCEEDED(result)){result=impl_->engine->RegisterForCallbacks(&impl_->observation);impl_->observation_registered=SUCCEEDED(result);}
    if(SUCCEEDED(result))result=impl_->engine->CreateMasteringVoice(&impl_->mastering);
    if(SUCCEEDED(result)) {
        XAUDIO2_VOICE_DETAILS details{};impl_->mastering->GetVoiceDetails(&details);
        // Fixed stereo source routing; the native backend remaps the stereo
        // submix to the actual Windows speaker layout at the mastering voice.
        result=impl_->engine->CreateSubmixVoice(&impl_->stereo_mix,2,details.InputSampleRate);
    }
    if(FAILED(result)) {
        if(impl_->engine&&impl_->observation_registered){impl_->engine->UnregisterForCallbacks(&impl_->observation);impl_->observation_registered=false;}
        if(impl_->stereo_mix){impl_->stereo_mix->DestroyVoice();impl_->stereo_mix=nullptr;}
        if(impl_->mastering){impl_->mastering->DestroyVoice();impl_->mastering=nullptr;}
        if(impl_->engine){impl_->engine->Release();impl_->engine=nullptr;}
        if(impl_->owns_com){CoUninitialize();impl_->owns_com=false;}
        error=failure("Native audio output initialization",result);return false;
    }
    impl_->voice_limit=voice_limit;
    error.clear();return true;
}
bool NativeAudioOutput::voice_budget_full() const noexcept {
    return impl_->engine && impl_->voices.size() >= impl_->voice_limit;
}
bool NativeAudioOutput::submit(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error) {
    return submit_owned_pcm(std::move(pcm),volume,out,error,false);
}
bool NativeAudioOutput::submit_looping_pcm(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error) {
    return submit_owned_pcm(std::move(pcm),volume,out,error,true);
}
bool NativeAudioOutput::submit_loop_region_pcm(NativePcmAudio pcm,float volume,std::uint32_t begin,
    std::uint32_t length,NativeAudioVoiceId& out,std::string& error) {
    return submit_owned_pcm(std::move(pcm),volume,out,error,true,begin,length,true);
}
bool NativeAudioOutput::submit_zero_pitch_bank_pcm(NativePcmAudio pcm,float volume,std::uint32_t begin,
    std::uint32_t length,NativeAudioVoiceId& out,std::string& error) {
    if(pcm.channels!=1||(!length&&begin)){error="Initial zero-pitch bank needs mono PCM and a valid loop";return false;}
    return submit_owned_pcm(std::move(pcm),volume,out,error,length!=0,begin,length,length!=0,true);
}
bool NativeAudioOutput::submit_owned_pcm(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error,
    bool looping,std::uint32_t loop_begin,std::uint32_t loop_length,bool explicit_region,bool held_keyon) {
    if(impl_->group_activation_failed||!impl_->engine||voice_budget_full()||impl_->next_id==std::numeric_limits<std::uint64_t>::max()
       ||(pcm.channels!=1&&pcm.channels!=2)||pcm.sample_rate<XAUDIO2_MIN_SAMPLE_RATE||pcm.sample_rate>192000
       ||pcm.samples.empty()||pcm.samples.size()%pcm.channels!=0
       ||pcm.samples.size()>XAUDIO2_MAX_BUFFER_BYTES/sizeof(std::int16_t)
       ||!std::isfinite(volume)||volume<0||volume>1) {
        error="Invalid native PCM request or output capacity exhausted: voices="+std::to_string(impl_->voices.size())+
            "/"+std::to_string(impl_->voice_limit)+" engine="+std::to_string(impl_->engine!=nullptr)+" group_failed="+std::to_string(impl_->group_activation_failed)+
            " channels="+std::to_string(pcm.channels)+" rate="+std::to_string(pcm.sample_rate)+" samples="+std::to_string(pcm.samples.size())+
            " volume="+std::to_string(volume);return false;
    }
    const auto frames=pcm.samples.size()/pcm.channels;
    // Subtraction after checking begin avoids uint32 overflow. Reject zero
    // explicitly; XAudio2 interprets zero length as an entirely different loop.
    if(explicit_region&&(!loop_length||loop_begin>=frames||loop_length>frames-loop_begin)) {
        error="Invalid native PCM loop frame extent";return false;
    }
    try {
        auto voice=std::make_unique<Voice>();voice->pcm=std::move(pcm);voice->looping=looping;
        voice->explicit_loop_region=explicit_region;
        voice->loop_begin=loop_begin;
        voice->loop_length=looping?(explicit_region?loop_length:static_cast<std::uint32_t>(frames)):0;
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;
        format.nChannels=static_cast<WORD>(voice->pcm.channels);format.nSamplesPerSec=voice->pcm.sample_rate;
        format.wBitsPerSample=16;format.nBlockAlign=static_cast<WORD>(format.nChannels*2);
        format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
        XAUDIO2_SEND_DESCRIPTOR send{0,impl_->stereo_mix};XAUDIO2_VOICE_SENDS sends{1,&send};
        voice->max_frequency_ratio=std::max(2.0f,std::min(float(XAUDIO2_MAX_FREQ_RATIO),176400.0f/voice->pcm.sample_rate));
        auto result=impl_->engine->CreateSourceVoice(&voice->source,&format,0,voice->max_frequency_ratio,&voice->callback,&sends);
        if(SUCCEEDED(result))result=voice->source->SetVolume(volume);
        XAUDIO2_BUFFER buffer{};
        buffer.Flags=looping&&!explicit_region?0:XAUDIO2_END_OF_STREAM;
        buffer.LoopCount=looping?XAUDIO2_LOOP_INFINITE:0;
        if(explicit_region){buffer.LoopBegin=loop_begin;buffer.LoopLength=loop_length;}
        buffer.AudioBytes=static_cast<UINT32>(voice->pcm.samples.size()*sizeof(std::int16_t));
        buffer.pAudioData=reinterpret_cast<const BYTE*>(voice->pcm.samples.data());buffer.pContext=voice.get();
        // Starting an already queued voice and stopping it in the same XAudio
        // operation set can still consume PCM. Keep this descriptor on the
        // owning voice so its first positive pitch starts from the original frame.
        if(held_keyon){voice->deferred_buffer=buffer;voice->source_pitch_zero=true;}
        else if(SUCCEEDED(result))result=voice->source->SubmitSourceBuffer(&buffer);
        if(FAILED(result)){error=failure("Native audio submission",result);return false;}
        // Own callback/PCM before exposing the token; Submit never calls Start.
        const auto id=impl_->next_id;
        impl_->voices.emplace(id,std::move(voice));
        ++impl_->next_id;out={id,impl_->owner};error.clear();return true;
    } catch(const std::bad_alloc&) {error="Native audio ownership allocation failed";return false;}
}
bool NativeAudioOutput::submit_looping_adpcm(std::vector<std::uint8_t> encoded,unsigned rate,
    std::uint32_t begin,float volume,NativeAudioVoiceId& out,std::string& error){
    if(impl_->group_activation_failed||!impl_->engine||voice_budget_full()||impl_->next_id==UINT64_MAX||
       rate<XAUDIO2_MIN_SAMPLE_RATE||rate>192000||!std::isfinite(volume)||volume<0||volume>1){
        error="Stateful ADPCM submission needs an owned healthy graph/rate/gain and free voice";return false;
    }
    try{auto voice=std::make_unique<Voice>();voice->adpcm=std::make_unique<AdpcmRefill>();
        if(!voice->adpcm->decoder.initialize(std::move(encoded),begin,error))return false;
        const auto frames=voice->adpcm->decoder.total_frames();
        if(frames>UINT32_MAX){error="Stateful ADPCM original extent exceeds native frame metadata";return false;}
        voice->pcm.channels=1;voice->pcm.sample_rate=rate;voice->pcm.decoded_blocks_per_channel=frames/28;
        voice->looping=true;voice->loop_begin=begin;voice->loop_length=std::uint32_t(frames-begin);
        voice->callback.refill_owner=voice->adpcm.get();voice->adpcm->callback=&voice->callback;
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;format.nSamplesPerSec=rate;
        format.wBitsPerSample=16;format.nBlockAlign=2;format.nAvgBytesPerSec=rate*2;
        XAUDIO2_SEND_DESCRIPTOR send{0,impl_->stereo_mix};XAUDIO2_VOICE_SENDS sends{1,&send};
        voice->max_frequency_ratio=std::max(2.0f,std::min(float(XAUDIO2_MAX_FREQ_RATIO),176400.0f/rate));
        auto result=impl_->engine->CreateSourceVoice(&voice->source,&format,0,voice->max_frequency_ratio,&voice->callback,&sends);
        if(SUCCEEDED(result))result=voice->source->SetVolume(volume);
        if(FAILED(result)){error=failure("Stateful ADPCM native creation",result);return false;}
        voice->adpcm->source=voice->source;
        for(auto& chunk:voice->adpcm->chunks)if(!voice->adpcm->submit(chunk)){
            error="Stateful ADPCM initial owned buffer submission failed";return false;
        }
        const auto id=impl_->next_id;impl_->voices.emplace(id,std::move(voice));++impl_->next_id;
        out={id,impl_->owner};error.clear();return true;
    }catch(const std::bad_alloc&){error="Stateful ADPCM ownership allocation failed before publication";return false;}
}
bool NativeAudioOutput::exit_pcm_loop(NativeAudioVoiceId id,std::string& error) {
    if(id.owner!=impl_->owner){error="Native voice belongs to a different output owner";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()){error="Unknown native voice";return false;}
    auto& voice=*found->second;
    if(!voice.explicit_loop_region||!voice.looping||voice.loop_exit_requested||!voice.playback_admitted||
       voice.callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live||
       voice.callback.loops.load(std::memory_order_acquire)==0) {
        error="Native loop exit requires a live admitted voice with an observed loop event";return false;
    }
    const auto result=voice.source->ExitLoop(0);
    if(FAILED(result)){error=failure("Native loop exit",result);return false;}
    voice.loop_exit_requested=true;error.clear();return true;
}
bool NativeAudioOutput::attach_processing_observer(NativeAudioVoiceId id,std::string& error) {
    return attach_processing_effect(id,false,0,0,error);
}
bool NativeAudioOutput::attach_native_envelope(NativeAudioVoiceId id,std::uint16_t a1,std::uint16_t a2,std::string& error) {
    return attach_processing_effect(id,true,a1,a2,error);
}
bool NativeAudioOutput::release_source_native_envelope(NativeAudioVoiceId id,std::string& error) {
    NativeAudioSnapshot native;NativeAudioProcessingSnapshot effect;
    if(!snapshot(id,native)||!processing_observer_snapshot(id,effect)){
        error="Source keyoff lost its actual native voice/effect";return false;
    }
    if(native.state!=NativeAudioState::Finished)return release_native_envelope(id,error);
    if(!native.playback_admitted||native.looping||!native.buffer_consumed||!native.stream_ended||native.backend_error||
       !effect.attached||!effect.envelope_enabled||!effect.envelope_started||effect.processing_error||effect.counts_exhausted||effect.release_requested){
        error="Source post-EOF keyoff requires genuine completed buffer and healthy unreleased effect";return false;
    }
    // Original KEYOFF can follow source position reaching EOF. The host has
    // already consumed this buffer; request real DSP release without a restart
    // or invented envelope completion. Legacy release admission stays strict.
    impl_->voices.find(id.value)->second->processing->release_requested.store(true,std::memory_order_release);
    error.clear();return true;
}
bool NativeAudioOutput::release_native_envelope(NativeAudioVoiceId id,std::string& error) {
    if(id.owner!=impl_->owner){error="Envelope release requires owned voice";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||!found->second->processing||!found->second->processing->envelope_enabled||
       !found->second->playback_admitted||
       found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live||
       found->second->processing->release_requested.load(std::memory_order_acquire)) {
        error="Envelope release requires admitted live envelope without prior release";return false;
    }
    found->second->processing->release_requested.store(true,std::memory_order_release);error.clear();return true;
}
bool NativeAudioOutput::attach_processing_effect(NativeAudioVoiceId id,bool envelope,std::uint16_t a1,std::uint16_t a2,std::string& error) {
    if(id.owner!=impl_->owner){error="Processing observer requires owned voice";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->playback_admitted||found->second->observer||
       found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live){error="Observer requires live unstarted voice without effects";return false;}
    try {
        auto state=std::make_shared<ProcessingObservation>();state->envelope_enabled=envelope;
        state->source_paused.store(found->second->paused);
        state->source_pitch_zero.store(found->second->source_pitch_zero);
        state->source_started=&found->second->callback.started;state->source_ended=&found->second->callback.ended;
        auto* effect=new ProcessingObserver(state,a1,a2);
        const auto initialized=effect->Initialize(nullptr,0);
        if(FAILED(initialized)){effect->Release();error=failure("Native processing effect initialization",initialized);return false;}
        XAUDIO2_EFFECT_DESCRIPTOR descriptor{effect,TRUE,found->second->pcm.channels};XAUDIO2_EFFECT_CHAIN chain{1,&descriptor};
        const auto result=found->second->source->SetEffectChain(&chain);
        if(FAILED(result)){effect->Release();error=failure("Native processing effect attachment",result);return false;}
        found->second->observer=effect;found->second->processing=std::move(state);error.clear();return true;
    }catch(const std::bad_alloc&){error="Processing observer allocation refused";return false;}
}
bool NativeAudioOutput::processing_observer_snapshot(NativeAudioVoiceId id,NativeAudioProcessingSnapshot& out) const {
    if(id.owner!=impl_->owner)return false;
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||!found->second->processing)return false;
    const auto& p=*found->second->processing;NativeAudioProcessingSnapshot s;s.attached=true;
    s.lock_calls=p.locks.load(std::memory_order_acquire);s.format_observed=s.lock_calls!=0;
    s.sample_rate=p.sample_rate.load();s.channels=p.channels.load();s.bits_per_sample=p.bits.load();
    s.process_calls=p.calls.load(std::memory_order_acquire);s.valid_frames=p.valid_frames.load(std::memory_order_acquire);s.silent_frames=p.silent_frames.load(std::memory_order_acquire);
    s.nonzero_output_samples=p.nonzero_output_samples.load();s.significant_output_samples=p.significant_output_samples.load();
    s.envelope_enabled=p.envelope_enabled;s.envelope_started=p.envelope_started.load();s.release_requested=p.release_requested.load();
    s.envelope_level=p.envelope_level.load();s.envelope_phase=NativeEnvelopePhase(p.envelope_phase.load());
    s.envelope_ticks=p.envelope_ticks.load();s.envelope_frames=p.envelope_frames.load();
    s.source_pitch_zero_requested=p.source_pitch_zero.load();s.source_pitch_zero_processed=p.source_pitch_zero_processed.load();s.source_pitch_zero_frames=p.source_pitch_zero_frames.load();
    s.disabled_calls=p.disabled.load();s.counts_exhausted=p.exhausted.load();s.processing_error=p.error.load();
    auto raw=p.input_peak.load();std::memcpy(&s.input_peak,&raw,4);raw=p.output_peak.load();std::memcpy(&s.output_peak,&raw,4);out=s;return true;
}
bool NativeAudioOutput::configure_native_reverb(std::string& error) {
    error.clear();if(!impl_->engine||impl_->wet_bus){error="Reverb requires initialized output without a previous bus";return false;}
    XAUDIO2_VOICE_DETAILS dry{};impl_->stereo_mix->GetVoiceDetails(&dry);
    if(dry.InputSampleRate!=48000){error="Native diagnostic reverb requires current dry input rate48000";return false;}
    try {
        auto bus=std::make_unique<NativeReverbBus>();bus->processing=std::make_shared<ProcessingObservation>();bus->processing->channel_gains_enabled=true;
        bus->observer=new ProcessingObserver(bus->processing);
        auto result=bus->observer->Initialize(nullptr,0);
        if(SUCCEEDED(result))result=CreateAudioReverb(&bus->reverb);
        XAUDIO2_EFFECT_DESCRIPTOR descriptors[2]{{bus->reverb,TRUE,2},{bus->observer,TRUE,2}};
        XAUDIO2_EFFECT_CHAIN chain{2,descriptors};
        if(SUCCEEDED(result))result=impl_->engine->CreateSubmixVoice(&bus->voice,2,48000,0,0,nullptr,&chain);
        NativeReverbParameters parameters;
        if(SUCCEEDED(result))result=bus->voice->SetEffectParameters(0,&parameters,sizeof(parameters),0);
        if(FAILED(result)){error=failure("Native reverb bus creation/parameters",result);return false;}
        impl_->wet_bus=std::move(bus);return true;
    }catch(const std::bad_alloc&){error="Native reverb allocation refused";return false;}
}
bool NativeAudioOutput::configure_native_original_reverb(std::uint32_t workspace,const std::array<std::uint16_t,32>& words,std::string& error) {
    error.clear();if(!impl_->engine||impl_->wet_bus){error="Original reverb requires initialized output without a previous bus";return false;}
    try {
        auto processor=std::make_unique<NativeOriginalReverbProcessor>();
        if(!processor->configure(workspace,words)){error="Original filter configuration/workspace unsupported";return false;}
        auto bus=std::make_unique<NativeReverbBus>();bus->processing=std::make_shared<ProcessingObservation>();
        bus->processing->original_filters=true;bus->processing->channel_gains_enabled=true;
        bus->observer=new ProcessingObserver(bus->processing,std::move(processor));
        auto result=bus->observer->Initialize(nullptr,0);
        XAUDIO2_EFFECT_DESCRIPTOR descriptor{bus->observer,TRUE,2};XAUDIO2_EFFECT_CHAIN chain{1,&descriptor};
        if(SUCCEEDED(result))result=impl_->engine->CreateSubmixVoice(&bus->core_voice,2,44100,0,1,nullptr,&chain);
        XAUDIO2_VOICE_DETAILS dry{};impl_->stereo_mix->GetVoiceDetails(&dry);
        XAUDIO2_SEND_DESCRIPTOR send{0,bus->core_voice};XAUDIO2_VOICE_SENDS sends{1,&send};
        if(SUCCEEDED(result))result=impl_->engine->CreateSubmixVoice(&bus->voice,2,dry.InputSampleRate,0,0,&sends);
        if(FAILED(result)){error=failure("Original native reverb graph",result);return false;}
        impl_->wet_bus=std::move(bus);return true;
    }catch(const std::bad_alloc&){error="Original native reverb allocation refused";return false;}
}
bool NativeAudioOutput::release_native_reverb(std::string& error){
    if(!impl_->voices.empty()){error="Reverb graph release requires all source voices destroyed";return false;}
    impl_->wet_bus.reset();error.clear();return true;
}
bool NativeAudioOutput::observe_prepared_controls(std::uint64_t& completed_passes,std::string& error){
    if(!impl_->engine||!impl_->observation_registered){error="Native controls need registered live engine observation";return false;}
    auto& observation=impl_->observation;const auto before=observation.completed.load(std::memory_order_acquire);
    if(before>std::numeric_limits<std::uint64_t>::max()-2){error="Native engine observation identity exhausted";return false;}
    const auto target=before+2;std::unique_lock<std::mutex> lock(observation.mutex);
    const bool observed=observation.changed.wait_for(lock,std::chrono::milliseconds(500),[&](){return FAILED(observation.error.load(std::memory_order_acquire))||observation.completed.load(std::memory_order_acquire)>=target;});
    const auto backend_error=observation.error.load(std::memory_order_acquire);
    if(FAILED(backend_error)){error=failure("Native control observation",backend_error);return false;}
    if(!observed){error="Native control observation timed out without two completed engine passes";return false;}
    completed_passes=observation.completed.load(std::memory_order_acquire)-before;error.clear();return true;
}
bool NativeAudioOutput::poll_engine_observation(std::uint64_t& completed_passes,std::string& error)const{
    if(!impl_->engine||!impl_->observation_registered){error="Native observation needs registered live engine";return false;}
    const auto backend_error=impl_->observation.error.load(std::memory_order_acquire);
    if(FAILED(backend_error)){error=failure("Native engine observation",backend_error);return false;}
    completed_passes=impl_->observation.completed.load(std::memory_order_acquire);
    error.clear();return true;
}
bool NativeAudioOutput::set_native_original_reverb_writes(bool enabled,std::string& error) {
    error.clear();if(!impl_->wet_bus||!impl_->wet_bus->processing->original_filters){error="Original write gate requires the original filter bus";return false;}
    impl_->wet_bus->processing->original_write_enabled.store(enabled,std::memory_order_release);return true;
}
bool NativeAudioOutput::attach_native_reverb_send(NativeAudioVoiceId id,float gain,std::string& error) {
    error.clear();if(id.owner!=impl_->owner||!impl_->wet_bus||!std::isfinite(gain)||gain<0||gain>1){error="Native wet send requires owned voice, configured bus and finite gain0..1";return false;}
    const auto it=impl_->voices.find(id.value);
    if(it==impl_->voices.end()||it->second->playback_admitted||it->second->reverb_send_attached||it->second->callback.terminal.load()!=Callback::Terminal::Live){error="Native wet send requires live unstarted voice without prior send";return false;}
    auto& voice=*it->second;float dry[4]{},wet[4]{};const auto channels=voice.pcm.channels;
    voice.source->GetOutputMatrix(impl_->stereo_mix,channels,2,dry);
    for(unsigned j=0;j<channels*2;++j)wet[j]=dry[j]*gain;
    XAUDIO2_SEND_DESCRIPTOR sends[2]{{0,impl_->stereo_mix},{0,impl_->wet_bus->voice}};XAUDIO2_VOICE_SENDS list{2,sends};
    auto result=voice.source->SetOutputVoices(&list);
    if(SUCCEEDED(result))result=voice.source->SetOutputMatrix(impl_->stereo_mix,channels,2,dry,0);
    if(SUCCEEDED(result))result=voice.source->SetOutputMatrix(impl_->wet_bus->voice,channels,2,wet,0);
    if(FAILED(result)){
        XAUDIO2_SEND_DESCRIPTOR restore{0,impl_->stereo_mix};XAUDIO2_VOICE_SENDS original{1,&restore};
        const auto rollback=voice.source->SetOutputVoices(&original);
        const auto matrix=SUCCEEDED(rollback)?voice.source->SetOutputMatrix(impl_->stereo_mix,channels,2,dry,0):rollback;
        error=failure("Native wet send",result);if(FAILED(matrix))error+="; native routing rollback failed";return false;
    }
    voice.reverb_send_attached=true;return true;
}
bool NativeAudioOutput::set_source_reverb_send(NativeAudioVoiceId id,bool enabled,std::string& error){
    error.clear();
    if(id.owner!=impl_->owner||!impl_->engine||!impl_->wet_bus||impl_->group_activation_failed){error="Source wet mask requires owned healthy wet graph";return false;}
    const auto it=impl_->voices.find(id.value);
    if(it==impl_->voices.end()){error="Source wet mask voice is not owned";return false;}
    auto& voice=*it->second;const auto terminal=voice.callback.terminal.load(std::memory_order_acquire);
    if(terminal!=Callback::Terminal::Live&&terminal!=Callback::Terminal::Finished){error="Source wet mask failed/cancelled voice";return false;}
    if(voice.reverb_send_attached==enabled)return true;
    float dry[4]{};const auto channels=voice.pcm.channels;
    if(channels<1||channels>2){error="Source wet mask channel count unsupported";return false;}
    voice.source->GetOutputMatrix(impl_->stereo_mix,channels,2,dry);
    XAUDIO2_SEND_DESCRIPTOR sends[2]{{0,impl_->stereo_mix},{0,impl_->wet_bus->voice}};
    XAUDIO2_VOICE_SENDS list{enabled?2u:1u,sends};
    auto result=voice.source->SetOutputVoices(&list);
    if(SUCCEEDED(result))result=voice.source->SetOutputMatrix(impl_->stereo_mix,channels,2,dry,0);
    if(SUCCEEDED(result)&&enabled)result=voice.source->SetOutputMatrix(impl_->wet_bus->voice,channels,2,dry,0);
    if(FAILED(result)){impl_->group_activation_failed=true;error=failure("Source wet mask routing",result);return false;}
    voice.reverb_send_attached=enabled;return true;
}
bool NativeAudioOutput::set_native_reverb_depth(std::uint16_t left,std::uint16_t right,bool enabled,std::string& error) {
    error.clear();if(!impl_->wet_bus){error="Native reverb depth requires an owned configured bus";return false;}
    auto& bus=*impl_->wet_bus;
    const auto convert=[](std::uint16_t raw){const auto value=raw>=0x8000?std::int32_t(raw)-0x10000:std::int32_t(raw);return float(value)/32768.0f;};
    const std::array<float,2> gains{{enabled?convert(left):0,enabled?convert(right):0}};
    std::uint64_t packed=0;std::memcpy(&packed,gains.data(),sizeof(packed));
    // Both stereo gains form one atomic audio-thread command. No callback,
    // source start, room history reset or SDK/source receipt is fabricated.
    bus.processing->channel_gains.store(packed,std::memory_order_release);
    bus.raw_depth={{left,right}};bus.requested_depth=gains;bus.depth_enabled=enabled;bus.depth_known=true;return true;
}
bool NativeAudioOutput::native_reverb_snapshot(NativeReverbSnapshot& out) const {
    if(!impl_->wet_bus)return false;
    const auto& p=*impl_->wet_bus->processing;NativeReverbSnapshot next;next.configured=true;
    next.format_observed=p.locks.load()!=0;next.sample_rate=p.sample_rate.load();next.channels=p.channels.load();
    next.valid_frames=p.valid_frames.load();next.nonzero_output_samples=p.nonzero_output_samples.load();next.significant_output_samples=p.significant_output_samples.load();next.processing_error=p.error.load();
    next.original_filters=p.original_filters;next.original_writes_requested=p.original_filters&&p.original_write_enabled.load();
    next.original_ticks=p.original_ticks.load();next.original_writes=p.original_writes.load();
    const auto& bus=*impl_->wet_bus;next.depth_command_known=bus.depth_known;next.depth_enabled=bus.depth_enabled;
    next.raw_depth=bus.raw_depth;next.requested_depth=bus.requested_depth;
    const auto processed=p.processed_channel_gains.load(std::memory_order_acquire);std::memcpy(next.processed_depth.data(),&processed,sizeof(processed));
    const auto bits=p.output_peak.load();std::memcpy(&next.output_peak,&bits,4);out=next;return true;
}
NativeAudioDeviceSnapshot NativeAudioOutput::device_snapshot() const {
    NativeAudioDeviceSnapshot s;
    s.group_activation_failed=impl_->group_activation_failed;
    s.owner=impl_->owner;s.voices_ever_submitted=impl_->next_id-1;
    s.live_voices=impl_->voices.size();s.voice_limit=impl_->engine?impl_->voice_limit:0;
    if(!impl_->engine||!impl_->mastering||!impl_->stereo_mix)return s;
    XAUDIO2_VOICE_DETAILS details{};impl_->mastering->GetVoiceDetails(&details);
    impl_->mastering->GetVolume(&s.master_volume);
    s.output_channels=details.InputChannels;s.output_sample_rate=details.InputSampleRate;
    impl_->stereo_mix->GetVolume(&s.options_mix_volume);
    if(details.InputChannels&&details.InputChannels<=XAUDIO2_MAX_AUDIO_CHANNELS){
        float matrix[2*XAUDIO2_MAX_AUDIO_CHANNELS]{};impl_->stereo_mix->GetOutputMatrix(impl_->mastering,2,details.InputChannels,matrix);
        s.options_mix_mono=true;for(UINT32 c=0;c<details.InputChannels;++c)s.options_mix_mono=s.options_mix_mono&&matrix[c*2]==matrix[c*2+1];
    }
    s.initialized=true;return s;
}
bool NativeAudioOutput::start(NativeAudioVoiceId id,std::string& error) {
    if(impl_->group_activation_failed){error="Native activation unavailable after group backend failure";return false;}
    if(id.owner!=impl_->owner){error="Native voice belongs to a different output owner";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live) {
        error="Unknown or terminal native voice";return false;
    }
    auto& voice=*found->second;
    if(voice.playback_admitted){error="Native voice playback already admitted";return false;}
    if(voice.deferred_buffer.pAudioData)return start_group({id},error);
    if(!voice.paused) {
        const auto result=voice.source->Start(0);
        if(FAILED(result)){error=failure("Native audio start",result);return false;}
    }
    voice.playback_admitted=true;error.clear();return true;
}
bool NativeAudioOutput::start_group(const std::vector<NativeAudioVoiceId>& ids,std::string& error) {
    if(!impl_->engine||impl_->group_activation_failed||ids.empty()||ids.size()>impl_->voice_limit||
       impl_->next_operation_set==std::numeric_limits<std::uint32_t>::max()){
        error="Native group requires healthy output and voices within its budget/available operation identity";return false;
    }
    std::array<Voice*,128> selected{};
    for(std::size_t n=0;n<ids.size();++n){
        const auto id=ids[n];const auto found=impl_->voices.find(id.value);
        if(id.owner!=impl_->owner||!id.value||found==impl_->voices.end()){
            error="Native group contains unavailable or foreign voice";return false;
        }
        auto& v=*found->second;
        if(v.playback_admitted||v.paused||v.callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live){
            error="Native group requires live unpaused unadmitted voices";return false;
        }
        if(v.deferred_buffer.pAudioData&&(!v.processing||!v.processing->envelope_enabled)){
            error="Initial zero-pitch bank KEYON requires its native envelope";return false;
        }
        for(std::size_t j=0;j<n;++j)if(selected[j]==&v){error="Native group contains duplicate voice";return false;}
        selected[n]=&v;
    }
    const auto operation=impl_->next_operation_set++;
    HRESULT result=S_OK;
    for(std::size_t n=0;n<ids.size();++n){
        result=selected[n]->source->Start(0,operation);
        if(FAILED(result))break;
    }
    if(SUCCEEDED(result))result=impl_->engine->CommitChanges(operation);
    if(FAILED(result)){
        // DestroyVoice finishes callbacks before owned PCM is freed. Do not
        // StopEngine: that would commit pending operation sets. No operation
        // identity reuse or later admission is permitted after an uncertain
        // backend result; actual output before failure is not claimed rolled back.
        impl_->group_activation_failed=true;
        for(const auto id:ids)impl_->voices.erase(id.value);
        error=failure("Native grouped activation",result);return false;
    }
    for(std::size_t n=0;n<ids.size();++n){
        auto& voice=*selected[n];voice.playback_admitted=true;
        if(voice.deferred_buffer.pAudioData)voice.processing->held_keyon_admitted.store(true,std::memory_order_release);
    }
    error.clear();return true;
}
bool NativeAudioOutput::play(NativePcmAudio pcm,float volume,NativeAudioVoiceId& out,std::string& error) {
    NativeAudioVoiceId submitted;
    if(!submit(std::move(pcm),volume,submitted,error))return false;
    if(!start(submitted,error)){release(submitted);return false;}
    out=submitted;return true;
}
bool NativeAudioOutput::snapshot(NativeAudioVoiceId id,NativeAudioSnapshot& out) const {
    if(id.owner!=impl_->owner)return false;
    const auto found=impl_->voices.find(id.value);if(found==impl_->voices.end())return false;
    const auto& voice=*found->second;NativeAudioSnapshot value;
    value.looping=voice.looping;value.max_frequency_ratio=voice.max_frequency_ratio;value.source_pitch_zero=voice.source_pitch_zero;
    value.loop_frames=voice.loop_length;
    value.submitted_loop_begin_frames=voice.loop_begin;
    value.loop_exit_requested=voice.loop_exit_requested;
    value.loops_completed=voice.callback.loops.load(std::memory_order_acquire);
    value.loop_events_exhausted=value.loops_completed==std::numeric_limits<std::uint64_t>::max();
    value.buffer_started=voice.callback.started.load(std::memory_order_acquire);
    value.buffer_consumed=voice.callback.consumed.load(std::memory_order_acquire);
    value.stream_ended=voice.callback.ended.load(std::memory_order_acquire);
    value.backend_error=voice.callback.error.load(std::memory_order_acquire);
    const auto terminal=voice.callback.terminal.load(std::memory_order_acquire);
    value.paused=terminal==Callback::Terminal::Live&&voice.paused;
    value.playback_admitted=voice.playback_admitted;
    value.reverb_send_attached=voice.reverb_send_attached;
    if(voice.reverb_send_attached&&impl_->wet_bus&&impl_->wet_bus->voice){
        voice.source->GetOutputMatrix(impl_->wet_bus->voice,voice.pcm.channels,2,value.requested_reverb_matrix.data());
        value.reverb_matrix_observed=true;
    }
    XAUDIO2_VOICE_STATE state{};voice.source->GetState(&state);value.samples_played=state.SamplesPlayed;
    if(voice.adpcm){
        value.stateful_adpcm=true;value.adpcm_generated_frames=voice.adpcm->generated.load(std::memory_order_acquire);
        value.adpcm_submitted_buffers=voice.adpcm->submitted.load(std::memory_order_acquire);
        value.adpcm_refills=voice.adpcm->refills.load(std::memory_order_acquire);
        value.adpcm_first_repeat_known=voice.adpcm->repeat_known.load(std::memory_order_acquire);
        value.adpcm_first_repeat_sample=voice.adpcm->repeat_sample.load(std::memory_order_relaxed);
        const auto first=std::uint64_t(voice.loop_begin)+voice.loop_length;
        value.loops_completed=state.SamplesPlayed>=first?1+(state.SamplesPlayed-first)/voice.loop_length:0;
        value.loop_events_exhausted=value.loops_completed==UINT64_MAX;
    }

    voice.source->GetVolume(&value.requested_volume);
    voice.source->GetFrequencyRatio(&value.frequency_ratio);
    if(voice.pcm.channels==2&&impl_->stereo_mix) {
        voice.source->GetOutputMatrix(impl_->stereo_mix,2,2,value.requested_stereo_matrix.data());
        value.stereo_matrix_observed=true;value.routing_sequence=voice.routing_sequence;
    }else if(voice.pcm.channels==1&&impl_->stereo_mix) {
        voice.source->GetOutputMatrix(impl_->stereo_mix,1,2,value.requested_mono_matrix.data());
        value.mono_matrix_observed=true;value.routing_sequence=voice.routing_sequence;
    }
    value.state=terminal==Callback::Terminal::Cancelled?NativeAudioState::Cancelled:
        terminal==Callback::Terminal::Failed?NativeAudioState::Failed:
        terminal==Callback::Terminal::Finished?NativeAudioState::Finished:
        value.buffer_started?NativeAudioState::Started:NativeAudioState::Submitted;
    out=value;return true;
}
bool NativeAudioOutput::naturally_finished(NativeAudioVoiceId id) const noexcept {
    if (id.owner!=impl_->owner) return false;
    const auto voice=impl_->voices.find(id.value);
    if (voice==impl_->voices.end()) return false;
    const auto& callback=voice->second->callback;
    return callback.terminal.load(std::memory_order_acquire)==Callback::Terminal::Finished &&
           !callback.error.load(std::memory_order_acquire);
}

bool NativeAudioOutput::pause(NativeAudioVoiceId id,bool paused,std::string& error) {
    if(!paused&&impl_->group_activation_failed){error="Native resume unavailable after group backend failure";return false;}
    if(id.owner!=impl_->owner){error="Native voice belongs to a different output owner";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()){error="Unknown native pause voice";return false;}
    const auto terminal=found->second->callback.terminal.load(std::memory_order_acquire);
    if(terminal!=Callback::Terminal::Live&&terminal!=Callback::Terminal::Finished) {
        error="Unknown or terminal native voice";return false;
    }
    auto& voice=*found->second;
    if(voice.paused==paused){error.clear();return true;}
    // A finished retained one-shot has no oscillator to stop/resume. Preserve
    // its real completion; platform state updates never Start it again.
    // Platform resume also retains an existing source pitch0 hold.
    const auto result=terminal==Callback::Terminal::Finished||voice.source_pitch_zero?S_OK:paused?voice.source->Stop(0):
        !voice.playback_admitted?S_OK:voice.source->Start(0);
    if(FAILED(result)){error=failure("Native audio pause/resume",result);return false;}
    voice.paused=paused;if(voice.processing)voice.processing->source_paused.store(paused,std::memory_order_release);error.clear();return true;
}
bool NativeAudioOutput::set_source_pitch_zero(NativeAudioVoiceId id,bool zero,std::string& error){
    if(id.owner!=impl_->owner||impl_->group_activation_failed){error="Source pitch0 requires healthy owned native voice";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||!found->second->playback_admitted||!found->second->processing||!found->second->processing->envelope_enabled||
       (!found->second->callback.started.load(std::memory_order_acquire)&&
        !found->second->processing->held_keyon_admitted.load(std::memory_order_acquire))){error="Source pitch0 requires admitted started envelope voice";return false;}
    const auto terminal=found->second->callback.terminal.load(std::memory_order_acquire);
    if(terminal==Callback::Terminal::Finished){
        NativeAudioSnapshot native;NativeAudioProcessingSnapshot effect;
        if(!snapshot(id,native)||!processing_observer_snapshot(id,effect)||native.looping||!native.buffer_consumed||!native.stream_ended||native.backend_error||
           !effect.attached||!effect.envelope_enabled||!effect.envelope_started||effect.processing_error||effect.counts_exhausted){error="Source post-EOF pitch0 needs genuine completed buffer and healthy envelope";return false;}
        XAUDIO2_VOICE_STATE actual{};found->second->source->GetState(&actual);
        if(actual.BuffersQueued){error="Source post-EOF pitch0 refuses queued source data";return false;}
        //47D78 can update pitch before the original service retires a bank
        //member whose host buffer already ended. Stop(PLAY_TAILS)/Start keep
        //that same empty voice and its actual DSP;no buffer is resubmitted and
        //the Finished callback/cursor are never reset or fabricated as Live.
    }else if(terminal!=Callback::Terminal::Live){error="Source pitch0 refuses failed or cancelled voice";return false;}
    auto& voice=*found->second;if(voice.source_pitch_zero==zero){error.clear();return true;}
    if(voice.paused){error="Source pitch0 mode change waits for platform resume";return false;}
    const bool first_buffer=!zero&&voice.deferred_buffer.pAudioData;
    const auto result=first_buffer?voice.source->SubmitSourceBuffer(&voice.deferred_buffer):
        zero?voice.source->Stop(XAUDIO2_PLAY_TAILS):voice.source->Start(0);
    if(FAILED(result)){error=failure("Native source pitch0 hold/resume",result);return false;}
    if(first_buffer)voice.deferred_buffer={};
    voice.source_pitch_zero=zero;voice.processing->source_pitch_zero.store(zero,std::memory_order_release);error.clear();return true;
}
bool NativeAudioOutput::set_volume(NativeAudioVoiceId id,float volume,std::string& error) {
    if(id.owner!=impl_->owner||!std::isfinite(volume)||volume<0||volume>1) {
        error="Native volume requires an owned voice and finite attenuation0..1";return false;
    }
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live) {
        error="Unknown or terminal native voice";return false;
    }
    const auto result=found->second->source->SetVolume(volume);
    if(FAILED(result)){error=failure("Native audio volume update",result);return false;}
    error.clear();return true;
}
bool NativeAudioOutput::set_sample_rate(NativeAudioVoiceId id,std::uint32_t rate,std::string& error) {
    if(id.owner!=impl_->owner||rate<XAUDIO2_MIN_SAMPLE_RATE||rate>192000) {
        error="Native rate requires an owned voice and supported sample rate";return false;
    }
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live) {
        error="Unknown or terminal native voice";return false;
    }
    auto& voice=*found->second;
    const auto ratio=static_cast<float>(rate)/static_cast<float>(voice.pcm.sample_rate);
    // Refuse rather than silently accepting the backend's clamped ratio.
    if(ratio<XAUDIO2_MIN_FREQ_RATIO||ratio>voice.max_frequency_ratio) {error="Native rate exceeds voice ratio range";return false;}
    const auto result=voice.source->SetFrequencyRatio(ratio);
    if(FAILED(result)){error=failure("Native audio rate update",result);return false;}
    error.clear();return true;
}
bool NativeAudioOutput::set_frequency_ratio(NativeAudioVoiceId id,float ratio,std::string& error) {
    if(id.owner!=impl_->owner||!std::isfinite(ratio)||ratio<XAUDIO2_MIN_FREQ_RATIO) {
        error="Native frequency ratio requires owned finite supported ratio";return false;
    }
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||(found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live&&found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Finished)||ratio>found->second->max_frequency_ratio) {
        error="Unknown or terminal native voice";return false;
    }
    const auto result=found->second->source->SetFrequencyRatio(ratio);
    if(FAILED(result)){error=failure("Native frequency ratio update",result);return false;}
    error.clear();return true;
}
bool NativeAudioOutput::set_stereo_routing(NativeAudioVoiceId id,float left,float right,
    std::uint64_t sequence,NativeStereoRoutingReceipt& out,std::string& error) {
    if(id.owner!=impl_->owner||!impl_->stereo_mix||!sequence||!std::isfinite(left)||!std::isfinite(right)
       ||left<-2||left>2||right<-2||right>2) {
        error="Stereo routing requires owned finite signed coefficients and sequence";return false;
    }
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->pcm.channels!=2||sequence<=found->second->routing_sequence
       ||found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live) {
        error="Stereo routing requires current live stereo PCM and later command sequence";return false;
    }
    XAUDIO2_VOICE_DETAILS source{},destination{};
    found->second->source->GetVoiceDetails(&source);impl_->stereo_mix->GetVoiceDetails(&destination);
    if(source.InputChannels!=2||destination.InputChannels!=2) {
        error="Stereo routing channel topology changed";return false;
    }
    NativeStereoRoutingReceipt value;value.voice=id;value.source_sequence=sequence;
    value.requested_matrix={{left,0,0,right}};
    const auto result=found->second->source->SetOutputMatrix(impl_->stereo_mix,2,2,value.requested_matrix.data());
    if(FAILED(result)){error=failure("Native signed stereo routing",result);return false;}
    value.accepted=true;found->second->routing_sequence=sequence;
    out=value;error.clear();return true;
}
bool NativeAudioOutput::set_source_mono_routing(NativeAudioVoiceId id,float left,float right,std::uint64_t sequence,NativeMonoRoutingReceipt& out,std::string& error){
    if(id.owner!=impl_->owner||!impl_->engine||!impl_->stereo_mix||impl_->group_activation_failed||!sequence||!std::isfinite(left)||!std::isfinite(right)||left<-2||left>2||right<-2||right>2||impl_->next_operation_set==UINT32_MAX){error="Source routing requires owned healthy graph/finite mono matrix/fresh operation";return false;}
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->pcm.channels!=1||sequence<=found->second->routing_sequence){error="Source routing mono owner/order differs";return false;}
    auto& voice=*found->second;const auto terminal=voice.callback.terminal.load(std::memory_order_acquire);
    if(terminal!=Callback::Terminal::Live&&terminal!=Callback::Terminal::Finished){error="Source routing failed/cancelled voice";return false;}
    if(voice.reverb_send_attached&&!impl_->wet_bus){error="Source routing lost current wet bus";return false;}
    const float matrix[2]{left,right};const auto operation=impl_->next_operation_set++;
    auto result=voice.source->SetOutputMatrix(impl_->stereo_mix,1,2,matrix,operation);
    if(SUCCEEDED(result)&&voice.reverb_send_attached)result=voice.source->SetOutputMatrix(impl_->wet_bus->voice,1,2,matrix,operation);
    if(SUCCEEDED(result))result=impl_->engine->CommitChanges(operation);
    if(FAILED(result)){impl_->group_activation_failed=true;error=failure("Source dry/wet routing commit",result);return false;}
    voice.routing_sequence=sequence;NativeMonoRoutingReceipt receipt;receipt.voice=id;receipt.source_sequence=sequence;receipt.requested_matrix={{left,right}};receipt.accepted=true;out=receipt;error.clear();return true;
}
bool NativeAudioOutput::set_mono_routing(NativeAudioVoiceId id,float left,float right,
    std::uint64_t sequence,NativeMonoRoutingReceipt& out,std::string& error) {
    if(id.owner!=impl_->owner||!impl_->stereo_mix||!sequence||!std::isfinite(left)||!std::isfinite(right)
       ||left<-2||left>2||right<-2||right>2) {
        error="Mono routing requires owned finite signed coefficients and sequence";return false;
    }
    const auto found=impl_->voices.find(id.value);
    if(found==impl_->voices.end()||found->second->pcm.channels!=1||sequence<=found->second->routing_sequence
       ||found->second->callback.terminal.load(std::memory_order_acquire)!=Callback::Terminal::Live) {
        error="Mono routing requires current live mono PCM and later command sequence";return false;
    }
    XAUDIO2_VOICE_DETAILS source{},destination{};
    found->second->source->GetVoiceDetails(&source);impl_->stereo_mix->GetVoiceDetails(&destination);
    if(source.InputChannels!=1||destination.InputChannels!=2) {
        error="Mono routing channel topology changed";return false;
    }
    NativeMonoRoutingReceipt value;value.voice=id;value.source_sequence=sequence;value.requested_matrix={{left,right}};
    const auto result=found->second->source->SetOutputMatrix(impl_->stereo_mix,1,2,value.requested_matrix.data());
    if(FAILED(result)){error=failure("Native signed mono routing",result);return false;}
    value.accepted=true;found->second->routing_sequence=sequence;
    out=value;error.clear();return true;
}
bool NativeAudioOutput::set_master_volume(float volume,std::string& error) {
    if(!impl_->mastering||!std::isfinite(volume)||volume<0||volume>1) {
        error="Native master volume requires initialized output and attenuation0..1";return false;
    }
    const auto result=impl_->mastering->SetVolume(volume);
    if(FAILED(result)){error=failure("Native audio master volume",result);return false;}
    error.clear();return true;
}
bool NativeAudioOutput::set_options_mix(float volume,bool mono,std::string& error) {
    if(!impl_->mastering||!impl_->stereo_mix||!std::isfinite(volume)||volume<0||volume>1) {
        error="Native options mix requires initialized output and attenuation0..1";return false;
    }
    try {
        XAUDIO2_VOICE_DETAILS details{};impl_->mastering->GetVoiceDetails(&details);
        const auto outputs=details.InputChannels;
        if(!outputs||outputs>XAUDIO2_MAX_AUDIO_CHANNELS){error="Native options mix mastering layout invalid";return false;}
        if(impl_->default_mix_matrix.size()!=std::size_t(outputs)*2) {
            impl_->default_mix_matrix.assign(std::size_t(outputs)*2,0.0f);
            impl_->stereo_mix->GetOutputMatrix(impl_->mastering,2,outputs,impl_->default_mix_matrix.data());
        }
        auto matrix=impl_->default_mix_matrix;
        if(mono)for(UINT32 c=0;c<outputs;++c){const auto both=(matrix[c*2]+matrix[c*2+1])*0.5f;matrix[c*2]=matrix[c*2+1]=both;}
        auto result=impl_->stereo_mix->SetOutputMatrix(impl_->mastering,2,outputs,matrix.data());
        if(SUCCEEDED(result))result=impl_->stereo_mix->SetVolume(volume);
        if(FAILED(result)){error=failure("Native options mix",result);return false;}
    }catch(const std::bad_alloc&){error="Native options mix allocation refused";return false;}
    error.clear();return true;
}
bool NativeAudioOutput::cancel(NativeAudioVoiceId id) {
    if(id.owner!=impl_->owner)return false;
    const auto found=impl_->voices.find(id.value);if(found==impl_->voices.end())return false;
    auto& voice=*found->second;
    const auto terminal=voice.callback.terminal.load(std::memory_order_acquire);
    if(terminal==Callback::Terminal::Cancelled)return true;
    if(terminal!=Callback::Terminal::Live)return false;
    voice.callback.refill_enabled.store(false,std::memory_order_release);
    auto result=voice.source->Stop(0);
    if(SUCCEEDED(result)&&voice.adpcm){
        std::uint64_t passes=0;std::string error;
        if(!observe_prepared_controls(passes,error))result=E_FAIL;
    }
    if(SUCCEEDED(result)) {
        voice.paused=true;
        result=voice.source->FlushSourceBuffers();
    }
    if(FAILED(result)) {
        voice.callback.error.store(static_cast<std::int32_t>(result),std::memory_order_release);
        auto expected=Callback::Terminal::Live;
        voice.callback.terminal.compare_exchange_strong(expected,Callback::Terminal::Failed,std::memory_order_acq_rel);
        return false;
    }
    auto expected=Callback::Terminal::Live;
    return voice.callback.terminal.compare_exchange_strong(expected,Callback::Terminal::Cancelled,std::memory_order_acq_rel);
}
bool NativeAudioOutput::release(NativeAudioVoiceId id) {
    return id.owner==impl_->owner&&impl_->voices.erase(id.value)!=0;
}
bool NativeAudioOutput::retire_graph(NativeAudioGraphRetirement& out,std::string& error){
    NativeAudioGraphRetirement next;next.owner=impl_->owner;next.submitted=impl_->next_id-1;
    if(impl_->engine){
        if(!set_master_volume(0,error)||!observe_prepared_controls(next.observed_passes,error))return false;
    }else if(!impl_->voices.empty()){error="Audio retirement has voices without a native engine";return false;}
    next.destroyed=impl_->voices.size();impl_->voices.clear();impl_->wet_bus.reset();
    next.known=true;out=next;error.clear();return true;
}
}
