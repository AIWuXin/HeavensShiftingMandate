#include "audio.hpp"
#include "menu.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <numbers>
#include <cmath>
#include <cstring>

namespace mandate {
namespace {
constexpr int rate=24000;
constexpr double tau=2*std::numbers::pi;
double tail(double t,double attack,double decay){
    return t<0?0:(1-std::exp(-t/attack))*std::exp(-t/decay);
}
// Non-harmonic resonances of a single struck bronze disc.
double bronze(double t,double size){
    if(t<0)return 0;
    const double x=tau*t*size;
    return .63*std::sin(x)*tail(t,.015,1.22)+
        .41*std::sin(x*2.71)*tail(t,.007,.83)+
        .21*std::sin(x*5.32)*tail(t,.004,.51)+
        .16*std::sin(x*8.93)*tail(t,.002,.33);
}
}
std::vector<uint8_t> wave(Cue cue,int volume){
    const double seconds=cue==Cue::Film?duration:cue==Cue::Tick?.14:.42;
    const int count=int(seconds*rate);
    std::vector<uint8_t> data(44+count*2);
    const uint32_t header[]={0x46464952u,36u+count*2u,0x45564157u,0x20746d66u,16u,
        0x00010001u,rate,rate*2,0x00100002u,0x61746164u,count*2u};
    std::memcpy(data.data(),header,44);
    double air=0,bass=0;uint32_t seed=4217942;
    for(int i=0;i<count;i++){
        const double t=double(i)/rate;
        seed=1664525u*seed+1013904223u;
        const double noise=seed/2147483648.-1;
        air+=.1*(noise-air);bass+=.013*(noise-bass);
        double y=0;
        if(cue==Cue::Film){
            const auto wind=[](double u){return std::exp(-u*u);};
            y=(air-bass)*.18*wind((t-1.1)*2.5)+bass*.38*wind((t-1)*1.1);
            y+=.32*bronze(t-1.2,335)+.18*std::sin(tau*68*t)*tail(t-1.2,.02,.37);
            const auto d=t-4.48;
            y+=.94*bass*wind(d*.81)+.17*(air-bass)*wind(d*1.8);
            y+=.36*bronze(d,87)+.21*std::sin(tau*(53*d+4*(1-std::exp(-std::max(0.,d)*7))))*tail(d,.021,.81);
            y+=.63*bass*wind(t-7.33)+.21*(air-bass)*wind((t-7.32)*2.1);
        }else{
            const bool ok=cue==Cue::Accept;
            y=(ok?.53:.28)*std::sin(t*tau*(ok?364:701))*tail(t,.001,ok?.061:.023)
                +.4*noise*tail(t,.00015,.008)+.14*std::sin(t*tau*1254)*tail(t,.001,.016);
        }
        const double gain=std::min(1.,(seconds-t)*16)*.084*volume;
        const auto v=static_cast<int16_t>(std::clamp(y*gain,-.99,.99)*32767);
        std::memcpy(data.data()+44+2*i,&v,2);
    }
    return data;
}
void Audio::play(Cue cue,int volume){
    stop();
    if(volume>0){
        bytes=wave(cue,volume);
        PlaySoundW(reinterpret_cast<LPCWSTR>(bytes.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
    }
}
void Audio::stop(){
    if(bytes.empty())return;
    PlaySoundW(nullptr,nullptr,0);bytes.clear();
}
}

