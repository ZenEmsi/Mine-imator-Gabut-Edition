#include <cstdio>
#include <cmath>
namespace CppProject { double gabut_jolt(double,double=0,double=0,double=0,double=0,double=0,double=0,double=0,double=0); }
int main(){
    using CppProject::gabut_jolt;
    for(int pass=0;pass<2;pass++){
        gabut_jolt(0,9.81,1);
        gabut_jolt(1,200,200,8,1,.5,0,.1);
        gabut_jolt(3,0,0,-8,0);
        gabut_jolt(1,4,4,4,1,.5,0,.1);
        auto ball=gabut_jolt(3,0,0,48,1,1);
        auto pin=gabut_jolt(3,50,0,64,2,1,1);
        auto bob=gabut_jolt(3,50,0,32,1,1,1);
        if (!gabut_jolt(7,pin,bob)) return 1;
        if (std::abs(gabut_jolt(9,100,0,10,100,0,-10)-.5)>.001 || gabut_jolt(10,2)<.99) return 4;
        for(int i=0;i<90;i++) if(!gabut_jolt(4,1./30,4)) return 2;
        if(!(std::abs(gabut_jolt(5,ball,2)-4)<.6 && std::abs(gabut_jolt(5,bob,2)-32)<.6)) return 3;
    }
    // Five neighbouring hair tips, gravity, then an abrupt head movement.
    gabut_jolt(0,9.81,1);
    gabut_jolt(1,.25,.25,.25,1,.5,.15,.25);
    double hair[5];
    for(int i=0;i<5;i++) hair[i]=gabut_jolt(3,i*.1,0,24,1,1,1);
    for(int frame=0;frame<24;frame++){
        for(int i=0;i<5;i++){
            auto id=hair[i];
            gabut_jolt(8,id,i*.1-gabut_jolt(5,id,0),0,24-gabut_jolt(5,id,2),80,9);
        }
        if(!gabut_jolt(4,1./24,4)) return 5;
        for(int i=0;i<5;i++){
            if(!(std::abs(gabut_jolt(5,hair[i],0)-i*.1)<.001)) return 6;
            if(!gabut_jolt(11,hair[i],i*.1,0,32,8) || !(gabut_jolt(12,8)>.999)) return 7;
            gabut_jolt(11,hair[i],100,0,32,8);
            if(!(gabut_jolt(12,8)>.707 && gabut_jolt(12,8)<.71)) return 8;
        }
    }
    puts("Five overlapping hair probes and bounded spring swing passed");
    gabut_jolt(0);
    puts("Jolt replay, ground contact and distance constraint passed");
}
