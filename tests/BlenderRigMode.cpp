#include "../CppProject/BlenderRigMode.hpp"
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    using CppProject::decodeBlenderRigMode;
    for (int parent=0; parent<16; ++parent)
        for (int stretch=0; stretch<=1000; stretch+=100)
            for (int lock=0; lock<=1000; lock+=100)
                for (int solver=0; solver<4; ++solver)
                    for (int blend : {0,375,1000}) {
                        int code=solver*1001+(solver==3 ? blend : 0);
                        std::int64_t packed=100000000000LL+std::int64_t(parent)*5010005000LL+
                            std::int64_t(stretch)*5005000LL+std::int64_t(lock)*5000LL+code;
                        auto decoded=decodeBlenderRigMode(packed);
                        if (decoded.parent!=parent || decoded.solver!=solver ||
                            std::abs(decoded.stretch-stretch/1000.f)>.0001f ||
                            std::abs(decoded.lock-lock/1000.f)>.0001f ||
                            (solver==3 && std::abs(decoded.blend-blend/1000.f)>.0001f)) return 1;
                    }

    auto legacy=decodeBlenderRigMode(5000+2*5005000+750*5000+3375);
    if (legacy.parent!=2 || legacy.solver!=3 || std::abs(legacy.lock-.75f)>.0001f ||
        std::abs(legacy.blend-.375f)>.0001f) return 2;
    std::puts("PASS packed rig timeline mode, blend, lock, stretch, and parent decoding");
    return 0;
}
