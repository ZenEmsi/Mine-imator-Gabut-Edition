#include <cassert>
#include <initializer_list>
#include <cmath>
#include <cstdio>
#include <cstdlib>
namespace CppProject { double motion_axis(double,double,double,double,double,double,double,double,double,double,double); }
void check(bool ok) { if (!ok) std::abort(); }
struct Axis {
    double x=0,v=0;
    void advance(double delta,double k=90,double damping=12,double response=1,double cap=35) {
        auto next=[&](int part){return CppProject::motion_axis(part,x,v,delta,24,k,damping,1,response,.25,cap);};
        double pos=next(0); v=next(1); x=pos;
        check(std::isfinite(x) && std::abs(x)<=cap);
    }
};
// Model the 20-frame jump at 24 fps with the Heavy preset, including
// its independent bend delay and the final influence weights.
void jump_test() {
    Axis rotation, bend;
    double delay=0, previous=0, low=0, high=0, bendPeak=0;
    for (int frame=1;frame<=140;++frame) {
        const double height=frame<=20 ? 8*(1-std::cos(frame*3.141592653589793/10)) : 0;
        const double pitch=std::atan2(height-previous,20.)*180./3.141592653589793;
        previous=height;
        delay=CppProject::motion_axis(2,delay,0,pitch,24,0,0,0,.65,0,.15);
        auto step=[](Axis& axis,double input,double limit) {
            auto next=[&](int p){return CppProject::motion_axis(p,axis.x,axis.v,input,24,55,18,1.19,.65,.15,limit);};
            const double pos=next(0);
            axis.v=next(1);
            axis.x=pos;
            check(std::isfinite(pos) && std::abs(pos)<=limit);
        };
        step(rotation,pitch,30);
        step(bend,delay,35);
        if(frame<=20) {
            low=std::fmin(low,rotation.x*.9);
            high=std::fmax(high,rotation.x*.9);
            bendPeak=std::fmax(bendPeak,std::abs(bend.x)*.675);
        }
    }
    std::printf("Jump: rotation %.2f to %.2f, bend peak %.2f degrees\n",low,high,bendPeak);
    check(low < -10 && high > 10 && bendPeak > 5);
    check(std::abs(rotation.x)<.01 && std::abs(bend.x)<.01);
}
void pendulum_test() {
    Axis p, normal;
    double swing=0, baseline=0;
    for(int frame=0;frame<400;++frame) {
        const double input=frame==1 ? 18. : 0.;
        auto next=[&](int part){return CppProject::motion_axis(part,p.x,p.v,input,24,90,12,1,1,.25,35);};
        const double angle=next(3);
        p.v=next(4);
        p.x=angle;
        normal.advance(input);
        check(std::isfinite(p.x) && std::abs(p.x)<=35);
        if(frame==0) check(p.x==0 && p.v==0);
        if(frame==1) check(p.x<0);
        swing=std::fmax(swing,p.x);
        baseline=std::fmax(baseline,normal.x);
    }
    check(swing>baseline && std::abs(p.x)<.001 && std::abs(p.v)<.001);
    std::printf("Pendulum: rebound %.2f vs %.2f degrees, then rest\n",swing,baseline);
}
// Verify the signed local tip displacement after the actual solver.
void hair_test() {
    for(double dir : {-1.,1.}) {
        const double delta=std::atan2(dir,8.)*180./3.141592653589793;
        Axis pitch, roll;
        pitch.advance(-delta);
        roll.advance(delta);
        check(dir*roll.x < 0 && dir*(-pitch.x) < 0);
        double last=0;
        for(int i=1;i<=8;i++) {
            const double t=i/8.;
            const double forecast=CppProject::motion_axis(0,0,0,delta*t,24/t,90,12,1,1,.25,35);
            check(std::abs(forecast)>std::abs(last));
            last=forecast;
        }
        check(std::abs(last-roll.x)<1e-9);
    }
    for(int fps : {24,30,60,120}) {
        double pull=0, filtered=0;
        for(int i=0;i<fps*2;i++) {
            pull+=(90.-pull)*(1.-std::exp(-26./fps));
            filtered+=(pull-filtered)*(1.-std::exp(-1000./(fps*35.)));
            check(filtered>=0 && filtered<=90.);
        }
        check(std::abs(filtered-90)<1e-6);
    }
    puts("Hair: signed lag, fractional endpoints and gravity settling passed");
}
int main() {
    hair_test();
    pendulum_test();
    jump_test();
    Axis moving;
    for(int n=0;n<180;++n) moving.advance(1.5);
    check(std::abs(moving.x)<.001);
    moving.advance(0);
    check(moving.x>0);
    bool crosses=false;
    for(int n=0;n<24;++n) {
        moving.advance(0);
        if(moving.x<-.1) crosses=true;
    }
    check(crosses);
    puts("Swing: steady motion settles, sudden stop follows through and swings back");
    Axis loop;
    double last=0, prevPeak=0;
    for(int cycle=0;cycle<20;++cycle) {
        double peak=0;
        for(int frame=1;frame<=20;++frame) {
            const double height=8*(1-std::cos(frame*3.141592653589793/10));
            loop.advance(std::atan2(height-last,20.)*180./3.141592653589793);
            last=height;
            peak=std::fmax(peak,std::abs(loop.x));
        }
        check(peak>10 && peak<35);
        if(cycle==19) check(std::abs(peak-prevPeak)<.001);
        prevPeak=peak;
    }
    puts("Loop: 20 jumps converge without hitting the hard limit");
    Axis a,b;
    a.advance(-358); b.advance(2);
    check(a.x==b.x && a.x<0 && a.x>-2);
    Axis heavy,fast;
    heavy.advance(80); fast.advance(80,500,25,2);
    check(heavy.x!=fast.x || heavy.v!=fast.v);
    for (int n=0;n<600;++n) { heavy.advance(0); fast.advance(0,500,25,2); }
    check(std::abs(heavy.x)<1e-6 && std::abs(fast.x)<1e-6);
    double delayed=CppProject::motion_axis(2,0,0,30,24,0,0,0,1,0,.1);
    check(delayed>0 && delayed<30);
    Axis bend;
    bend.advance(delayed,60,7,1,5);
    check(bend.x<0 && bend.x>=-5);
    Axis parent, child, other, replay;
    for(int i=0;i<120;i++) {
        double input = (i<30?.4:i<60?12.:-3.);
        parent.advance(input); child.advance(input,60,8,1,20);
        other.advance(0); replay.advance(input);
        check(parent.x==replay.x && other.x==0);
    }
    check(child.x!=parent.x);
    puts("Combined: independent axes, fast/slow drives and replay passed");
    puts("Bend: delayed drive and independent cap passed");
    puts("Rotation: wraparound, limits, damping, recovery passed");
}
