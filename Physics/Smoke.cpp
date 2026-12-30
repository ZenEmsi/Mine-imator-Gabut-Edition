#include <cassert>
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
int main() {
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
