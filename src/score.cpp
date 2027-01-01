#include "audio.hpp"
#include "menu.hpp"
#include <windows.h>
#include <xaudio2.h>
#include <cstring>
#include <span>
#include <array>
#include <stdexcept>

namespace mandate {
namespace {
constexpr unsigned rate=44100, channels=2, stride=rate*channels;
constexpr unsigned count=Tide::length*stride;
std::span<const int16_t> track(int id,unsigned samples){
    const auto module=GetModuleHandleW(nullptr);
    const auto handle=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!handle||SizeofResource(module,handle)!=samples*sizeof(int16_t))
        throw std::runtime_error("Invalid title soundtrack resource");
    auto ptr=static_cast<const int16_t*>(LockResource(LoadResource(module,handle)));
    if(!ptr)throw std::runtime_error("Missing title soundtrack resource");
    return {ptr,samples};
}
struct Stems {
    const std::span<const int16_t> score=track(104,count);
    const std::span<const int16_t> charge=track(105,stride*31/2);
    const std::span<const int16_t> orbit=track(111,stride*16);
    const std::span<const int16_t> silk=track(110,stride*17/10);
};
float volume(int control){return control*.1f;}
float speed(double rewind){return float(std::clamp(1.45/rewind,1.,1.9));}
std::array<float,4> levels(const Preferences& p,double age,double rewind){
    const auto music=volume(p.music),fx=volume(p.volume);
    return {music*float(1-smooth(.03,1.94,age)),
            fx*float(1-smooth(0.,.40,age)),
            music*.88f*float(smooth(.08,2.08,age)),
            fx*float((.55+.45*rewind/1.5)*(1.-smooth(rewind,rewind+.34,age)))};
}
std::vector<uint8_t> stereo(unsigned samples){
    const uint32_t hdr[]={0x46464952u,36u+samples*2u,0x45564157u,0x20746d66u,16u,
        0x00020001u,rate,stride*2,0x00100004u,0x61746164u,samples*2u};
    std::vector<uint8_t> dst(sizeof(hdr)+size_t(samples)*2);
    std::memcpy(dst.data(),hdr,sizeof(hdr));return dst;
}
}

struct CyclePlayer::Mixer {
    IXAudio2* device=nullptr;
    IXAudio2MasteringVoice* output=nullptr;
    IXAudio2SourceVoice* sources[4]{};
    std::vector<int16_t> effects;
    bool ready=false,playing=false;
    std::array<float,4> gains{-1,-1,-1,-1};
    bool inside=false;
    Mixer(){
        // A silent machine can still run the cinematic on the animation clock.
        if(FAILED(XAudio2Create(&device)) || FAILED(device->CreateMasteringVoice(&output)))return;
        const Stems parts;
        effects.resize(count);
        std::copy(parts.charge.begin(),parts.charge.end(),effects.begin()+stride*Tide::charge);
        const WAVEFORMATEX format{WAVE_FORMAT_PCM,channels,rate,stride*2,channels*2,16,0};
        const std::span<const int16_t> tracks[]{parts.score,effects,parts.orbit};
        for(int i=0;i<4;i++){
            if(FAILED(device->CreateSourceVoice(&sources[i],&format)))return;
            if(i==3)break;
            XAUDIO2_BUFFER b{};
            b.AudioBytes=UINT32(tracks[i].size_bytes());
            b.pAudioData=reinterpret_cast<const BYTE*>(tracks[i].data());
            b.LoopCount=XAUDIO2_LOOP_INFINITE;
            if(FAILED(sources[i]->SubmitSourceBuffer(&b)))return;
        }
        ready=true;
    }
    void balance(const UI& ui){
        const auto& j=ui.trip;
        const bool enter=ui.inSky() && !j.returning;
        auto next=levels(ui.prefs,ui.inSky()?j.age:0.,j.rewind);
        if(!enter)next[3]=0;
        for(int i=0;i<4;i++)if(next[i]!=gains[i])sources[i]->SetVolume(gains[i]=next[i]);
        if(enter && !inside && ui.screen==Screen::Transit){
            const Stems stems;
            auto* v=sources[3];
            v->Stop();v->FlushSourceBuffers();
            XAUDIO2_BUFFER b{};
            b.AudioBytes=UINT32(stems.silk.size_bytes());
            b.pAudioData=reinterpret_cast<const BYTE*>(stems.silk.data());
            v->SetFrequencyRatio(speed(j.rewind));
            v->SubmitSourceBuffer(&b);
            if(playing)v->Start();
        }
        inside=enter;
    }
    void run(bool enable){
        if(playing==enable)return;
        for(auto* voice:sources){
            if(enable)voice->Start(0,1);
            else voice->Stop(0,1);
        }
        device->CommitChanges(1);
        playing=enable;
    }
    ~Mixer(){
        for(auto* s:sources)if(s)s->DestroyVoice();
        if(output)output->DestroyVoice();
        if(device)device->Release();
    }
};
CyclePlayer::CyclePlayer()=default;
CyclePlayer::~CyclePlayer()=default;
void CyclePlayer::update(UI& ui,bool minimized,double step){
    if(ui.screen==Screen::Intro){mixer_.reset();return;}
    if(minimized){if(mixer_ && mixer_->ready)mixer_->run(false);return;}
    if(!mixer_)mixer_=std::make_unique<Mixer>();
    auto& m=*mixer_;
    if(!m.ready)return;
    m.balance(ui);
    m.run(true);
    XAUDIO2_VOICE_STATE state{};
    m.sources[0]->GetState(&state);
    ui.syncMusic(double(state.SamplesPlayed)/rate,step);
}

// Exact default menu mix for the movie exporter, without relying on a sound device.
std::vector<uint8_t> preview_audio(){
    const Stems stems;
    const Preferences defaults;
    auto dst=stereo(count);
    for(unsigned i=0;i<count;i++){
        const unsigned j=i-Tide::charge*stride;
        auto sample=volume(defaults.music)*stems.score[i];
        if(j<stems.charge.size())sample+=volume(defaults.volume)*stems.charge[j];
        const int16_t value=int16_t(std::clamp(sample,-32768.f,32767.f));
        std::memcpy(dst.data()+44+i*2,&value,2);
    }
    return dst;
}

// The capture begins one second before the click. The three looping stems
// follow the same clock as the runtime. The fabric cue starts at the click.
std::vector<uint8_t> journey_audio(double at,unsigned seconds){
    const Stems stems;
    Journey j;j.begin(at);
    const auto first=uint64_t(std::llround((at-1.+Tide::length*2)*rate));
    auto dst=stereo(seconds*stride);
    for(unsigned i=0;i<seconds*rate;i++){
        const double age=i/double(rate)-1;
        const auto gains=levels({},age,j.rewind);
        const auto position=std::max(0.,age)*rate*speed(j.rewind);
        for(unsigned c=0;c<channels;c++){
            const auto k=(first+i)% (count/channels)*channels+c;
            const auto war=k-stride*Tide::charge;
            const auto orbit=((first+i)%(stems.orbit.size()/channels))*channels+c;
            float v=stems.score[k]*gains[0]+stems.orbit[orbit]*gains[2];
            if(war<stems.charge.size())v+=stems.charge[war]*gains[1];
            const auto f=size_t(position)*channels+c;
            if(age>=0 && f+channels<stems.silk.size())
                v+=float(mix(stems.silk[f],stems.silk[f+channels],fract(position)))*gains[3];
            const auto sample=int16_t(std::clamp(v,-32768.f,32767.f));
            std::memcpy(dst.data()+44+(i*channels+c)*2,&sample,2);
        }
    }
    return dst;
}
}
