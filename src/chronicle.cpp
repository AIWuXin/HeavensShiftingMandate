#include "presentation.hpp"
#include <array>
#include <cmath>
#include <numbers>

namespace mandate {
using std::sin;
using std::cos;
namespace {
constexpr double tau=2*std::numbers::pi;
constexpr std::array GuardRun{art::GuardRun0,art::GuardRun1,art::GuardRun2,art::GuardRun3,art::GuardRun4,art::GuardRun5,art::GuardRun6,art::GuardRun7};
constexpr std::array GuardHit{art::GuardHit0,art::GuardHit1,art::GuardHit2,art::GuardHit3,art::GuardHit4,art::GuardHit5,art::GuardHit6,art::GuardHit7};
constexpr std::array FoeRun{art::FoeRun0,art::FoeRun1,art::FoeRun2,art::FoeRun3,art::FoeRun4,art::FoeRun5,art::FoeRun6,art::FoeRun7};
constexpr std::array FoeHit{art::FoeHit0,art::FoeHit1,art::FoeHit2,art::FoeHit3,art::FoeHit4,art::FoeHit5,art::FoeHit6,art::FoeHit7};
constexpr std::array Rider{art::Rider0,art::Rider1,art::Rider2,art::Rider3,art::Rider4,art::Rider5,art::Rider6,art::Rider7};
constexpr std::array Wolf{art::Wolf0,art::Wolf1,art::Wolf2,art::Wolf3,art::Wolf4,art::Wolf5,art::Wolf6,art::Wolf7};
constexpr std::array Banner{art::Banner0,art::Banner1,art::Banner2,art::Banner3,art::Banner4,art::Banner5,art::Banner6,art::Banner7};
constexpr std::array Torn{art::Torn0,art::Torn1,art::Torn2,art::Torn3,art::Torn4,art::Torn5,art::Torn6,art::Torn7};
constexpr std::array CaptainStride{art::CaptainStride0,art::CaptainStride1,art::CaptainStride2,art::CaptainStride3,art::CaptainStride4,art::CaptainStride5,art::CaptainStride6,art::CaptainStride7};
constexpr std::array ReaverStride{art::ReaverStride0,art::ReaverStride1,art::ReaverStride2,art::ReaverStride3,art::ReaverStride4,art::ReaverStride5,art::ReaverStride6,art::ReaverStride7};
constexpr std::array Captain{art::Captain0,art::Captain1,art::Captain2,art::Captain3,art::Captain4,art::Captain5,art::Captain6,art::Captain7};
constexpr std::array Reaver{art::Reaver0,art::Reaver1,art::Reaver2,art::Reaver3,art::Reaver4,art::Reaver5,art::Reaver6,art::Reaver7};
// The impact times are measured relative to the beginning of the charge stem.
constexpr std::array hits{5.82,6.20,6.81,7.27,8.19,8.98,9.78,10.62,11.13,11.91,13.32};
}
void Presentation::heavens(const Tide& age,double appear){
    const auto t=age.t;
    const double w=layout_.w/layout_.scale,h=layout_.h/layout_.scale;
    const double sky=std::max(w,h*16/9);
    const double a=smooth(.39,.98,appear);
    image(art::Veil,960,540+sin(t*.32)*23,sky*1.12,phase(t,12,27,36,42));
    image(art::Doom,960,540,sky,age.blood);
    const auto u=t*tau/Tide::length;
    const auto x=837-30*sin(u)+44*age.blood,y=207-64*sin(u)-39*age.blood;
    const auto diameter=107+26*age.dusk+132*age.blood;
    image(art::IceGlow,x,y,diameter*4.6,a*.8*(1-age.blood));
    image(art::RedGlow,x,y,diameter*4.7,age.blood);
    image(art::RedGlow,x,y,diameter*3.24,age.blood*.83);
    image(art::Moon,x,y,diameter,a);
    image(art::RedMoon,x,y,diameter,age.blood);
    for(int i=0;i<34;i++){
        const double r=diameter*(.54+.82*noise(912+i)),v=i*2.4+t*(.03+noise(i)*.061);
        image(art::Spark,x+r*cos(v),y+r*sin(v),2+noise(i+24)*3,age.blood*(.5+.43*sin(t+i)));
    }
    if(t>=36 && t<39){
        const double expand=smooth(36,39,t);
        image(art::RedGlow,x,y,2500*expand,(1-expand)*.88);
        put(art::GoldGlow,x,y,1920,36,.9*phase(t,36,36.27,36.46,37.5));
    }
}

void Presentation::lights(const Tide& age,double x,double y,double radius,double appear){
    const double t=age.t;
    int i=0;
    for(const auto& city:globe_.sites){
        i++;
        const double weight=appear*city.visibility;
        if(weight<.01)continue;
        const double cx=x+radius*city.x,cy=y+radius*city.y;
        const double stop=44.7+noise(127+i)*9.3+city.rank*1.09;
        const double on=weight*phase(t,4+8*noise(i),15+noise(i)*8,stop-.5,stop+1.6);
        const double capital=city.rank>0?1.:city.rank==0?.64:.32;
        const double pulse=.9+.1*sin(t*2+i*2.77);
        image(art::GoldGlow,cx,cy,140*capital,on*pulse);
        image(art::Star,cx,cy,28*capital,on*pulse*.93);
        if(city.rank>=0 && t>22){
            const double power=on*age.magic;
            const double height=82*capital;
            image(art::Beacon,cx,cy-.42*height,height/2.4,power*.72);
            image(art::Shield,cx,cy,capital*(43+6*pulse),power*(.33+age.night*.6));
            image(art::Aqua,cx,cy,capital*123,power*.86);
        }
        const auto burn=weight*phase(t,stop-.5,stop+.12,stop+1.2,stop+4.6);
        if(burn>.001){
            image(art::Fire,cx,cy,169*capital,burn);
            image(art::Blast,cx,cy,18+58*smooth(stop,stop+.81,t),burn*(1-smooth(stop,stop+.81,t)));
            for(int j=0;j<9;j++){
                const double v=fract(noise(i+j)+t*.73);
                image(art::Spark,cx+sin(i*j+t)*v*25,cy-v*32,3.8,burn*(1-v));
            }
        }
        if(age.refuge>0 && i%4==0 && city.rank<=0){
            image(art::Aqua,cx,cy,104,weight*age.refuge);
            image(art::Beacon,cx,cy-39,39,weight*age.refuge);
        }
    }
    // Small glints follow the projected equatorial plane of the ring.
    for(int j=0;j<18;j++){
        const double u=noise(j)*tau+t*.041,rx=radius*1.58*cos(u),ry=radius*.43*sin(u);
        if(ry<0&&rx*rx+ry*ry<radius*radius)continue;
        const double px=x+rx*.9573+ry*.289,py=y-rx*.289+ry*.9573;
        const double a=age.magic*phase(fract(noise(j+327)+t*.23),0,.16,.32,.8);
        image(age.blood>.5?art::Fire:art::Aqua,px,py,96,a);
        image(art::Star,px,py,13+13*noise(j+19),a);
    }
}
void Presentation::valley(const Tide& age,double appear){
    const double t=age.t,bottom=540+.5*layout_.h/layout_.scale;
    const double w=layout_.w/layout_.scale;
    const double blaze=phase(t,37,44,54,61);
    const double urban=phase(t,3,16,43,52);
    if(urban>.001){
        const auto city=[&](Rect art,double x,double rise,double width,double on){
            image(art,x,bottom-width*87/336+rise,width,on*appear);
        };
        const double villages=phase(t,4,12,23,33);
        city(art::City0,1134,41*(1-villages),582,villages);
        city(art::City0,803,12,363,phase(t,11,20,41,50));
        city(art::City0,1470,17,351,phase(t,15,23,40,50));
        city(art::City1,1140,22,622,phase(t,13,21,25,32));
        const double empire=phase(t,22,30,45,52);
        image(art::Aqua,1140,bottom-230,661,empire*.66);
        city(art::City2,1140,24*(1-empire),682,empire);
        if(empire>.01){
            const auto power=empire*(.84+.12*sin(t*2.7));
            image(art::Beacon,1140,bottom-378,89,power*.81);
            image(art::Star,1140,bottom-280,53,power);
            for(int i=0;i<34;i++){
                const double u=fract(noise(i)+t*.11);
                image(art::Spark,1140+sin(i*3.4+t*1.8+u*6)*(22+u*43),bottom-259-u*156,
                      3.5,power*(1-u));
            }
        }
    }
    if(blaze>0 || age.loss>0){
        put(art::Ash,960,bottom-267,w,556,blaze*.94);
        image(art::Ruins,1240,bottom-142,1350,phase(t,42,49,60,68));
        for(int i=0;i<56;i++){
            const double x=623+noise(i+121)*1350;
            const double y=bottom-96-noise(i+12)*121;
            const double u=fract(noise(i)+t*(.37+noise(i)*.35));
            image(art::Fire,x+u*u*76,y-u*138,90+154*noise(i+13),blaze*(1-u)*.87);
            image(art::Spark,x+u*u*76,y-u*180,3+4*noise(341+i),blaze*(1-u));
        }
    }
    if(age.battle>0)war(age,bottom);
    if(age.refuge>0){
        const auto a=age.refuge;
        image(art::Aqua,1140,bottom-135,657,a);
        image(art::Beacon,1140,bottom-320,200,a);
        image(art::Shield,1140,bottom-133,163*a,a);
        for(int i=0;i<120;i++){
            const double u=fract(noise(i)+t*.27);
            const double x=1140+sin(i*4.81)*(1-u)*(48+noise(i+12)*491);
            const double y=bottom-59+sin(i)*19-78*u-336*std::pow(u,8);
            image(art::Aqua,x,y,40,a);
            image(art::Spark,x,y,4.2,a);
        }
    }
    if(age.returning>0){
        image(art::GoldGlow,1170,bottom-192,1698,age.returning);
        put(art::GoldGlow,1050,bottom-192,2446,86,age.returning);
    }
}

void Presentation::war(const Tide& age,double bottom){
    const auto a=age.battle;
    const double t=age.t-Tide::charge;
    const double center=1234+23*sin(t*1.4);
    // Flaming arrows follow ballistic arcs above the advancing formations.
    for(int j=0;j<61;j++){
        const double k=noise(j+782);
        const double u=fract(noise(j)+t*(.49+.21*k));
        const double x=500+u*1120+k*350;
        const double y=bottom-115-k*65-4*u*(1-u)*(91+158*k);
        const auto visible=a*phase(u,0,.14,.8,1);
        image(u<.5?art::ShaftUp:art::Shaft,x,y,65+21*k,visible);
        image(art::Fire,x+23,y+(u<.5?-7:7),52,visible);
    }
    // Perspective rows, near ranks arrive later. Foot contacts drive the
    // stride, and at contact a separate sequence swings the weapons.
    for(int row=0;row<4;row++){
        const double size=57+row*18+row*row*2.7;
        const double y=bottom-125+row*31;
        const double push=smooth(.45+row*.31,5.3+row*.21,t);
        const double gap=(1-push)*(340+22*row);
        for(int side:{-1,1}){
            const bool evil=side>0;
            const double edge=center+side*gap;
            for(int j=24;j>=0;j--){
                const int id=j+317*row+11*side;
                const double step=size*(.36+.063*row);
                const double phaseJ=fract(noise(id+3)+t*1.45);
                const double x=edge+side*(j*step+.21*size+sin(t*5+id)*6+noise(id)*10);
                if(x<495||x>std::max(2090.,1080.+.5*layout_.w/layout_.scale))continue;
                const double h=size*(.88+.18*noise(id+131));
                const double ground=y+14*noise(id);
                const double alpha=a*smooth(496,766,x)*(.57+row*.107);
                const bool melee=push>.96 && j<3;
                const int f=int(phaseJ*8)%8;
                if((j+row*3)%9==3 && row<3){
                    const double flagH=h*1.62+61+noise(id+24)*41;
                    image((evil?Torn:Banner)[f],x-side*flagH*.17,ground-.5*flagH,flagH*56/94,alpha);
                }
                if((j==0||j%4==3) && row>=2){
                    const auto& mount=evil?Wolf:Rider;
                    const double height=h*1.26;
                    image(mount[f],x,ground-.43*height,height*112/90,alpha);
                }else{
                    const auto& soldiers=evil?(melee?FoeHit:FoeRun):(melee?GuardHit:GuardRun);
                    image(soldiers[f],x,ground-.44*h,h*80/64,alpha);
                }
            }
        }
    }
    double until=10,after=10;
    for(double hit:hits){
        if(hit>t)until=std::min(until,hit-t);
        else after=std::min(after,t-hit);
    }
    const double lunge=smooth(2.5,5.82,t);
    const double strength=phase(t,1.3,3.9,13.2,15.8)*a;
    const int pose=until<.26?std::min(5,int(5.99-until*21)):
                   after<.19?std::min(7,5+int(after*16)):int(.99+.98*sin(10*t));
    const auto scale=1.66+.13*smooth(3,10,t);
    const auto contact=bottom-155+sin(t*3)*4;
    const double dist=58*scale+(1-lunge)*521;
    image(art::Fire,center,contact,615,strength*.76);
    for(int side:{-1,1}){
        const bool sprint=t<5.50;
        const auto& frames=sprint?(side>0?ReaverStride:CaptainStride):(side>0?Reaver:Captain);
        const int f=sprint?int(fract(lunge*3.8+side*.12)*8):pose;
        const double cx=center+side*dist;
        const double cy=contact+13*scale+(1-lunge)*7*sin(t*13+side);
        image(frames[f],cx,cy,216*scale,strength);
    }
    for(int i=0;i<int(hits.size());i++){
        const auto elapsed=t-hits[i];
        if(elapsed<0 || elapsed>1)continue;
        const auto x=center+sin(i*4.6)*11,y=contact+2*noise(i+11);
        const auto flash=1-smooth(.01,.33,elapsed);
        image(art::Fire,x,y,460,flash*a);
        image(art::Blast,x,y,74+elapsed*525,a*flash);
        for(int j=0;j<35;j++){
            const double f=noise(i*31+j),p=elapsed*(147+161*f);
            image(art::Spark,x+cos(j*5.9)*p,y-p*(.37+1.2*noise(i+j))+elapsed*elapsed*495,
                2+5*f,a*(1-elapsed));
        }
    }
}

}
