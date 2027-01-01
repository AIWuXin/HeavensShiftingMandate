#pragma once
#include <algorithm>
#include <cmath>
namespace mandate {
inline double smooth(double start,double end,double t){
    const double v=std::clamp((t-start)/(end-start),0.,1.);
    return v*v*(3-2*v);
}
inline double phase(double t,double a,double b,double c,double d){
    return smooth(a,b,t)*(1-smooth(c,d,t));
}
inline double mix(double a,double b,double k){return a+(b-a)*k;}
inline double fract(double x){return x-std::floor(x);}
inline double noise(int i){return fract(std::sin(i*18.1781+1.147)*9373.1723);}

// A montage of the fourth age. More screen time is given to the last century.
// The fade back to the first shot only rewinds the title sequence.
struct Tide {
    static constexpr int length=72,charge=41;
    double t;
    double settlement,magic,dusk,blood,night,battle,loss,refuge,returning;
    explicit Tide(double elapsed):
        t(std::fmod(elapsed,length)),
        settlement(phase(t,1,27,46,60)),
        magic(phase(t,22,34,50,62)),
        dusk(phase(t,10,32,58,71)),
        blood(phase(t,36,41.5,61,69)),
        night(phase(t,36,42,62,71)),
        battle(phase(t,41.4,43.4,54.6,57.5)),
        loss(phase(t,44,58,63,71)),
        refuge(phase(t,54,56,59,63)),
        returning(phase(t,61,65,65.5,71)){}
};
}
