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
    gabut_jolt(0);
    puts("Jolt replay, ground contact and distance constraint passed");
}
