#pragma once

#include <algorithm>
#include <cstdint>

namespace CppProject
{
struct BlenderRigMode
{
    int solver=-1;
    int parent=-1;
    float blend=-1.f;
    float lock=-1.f;
    float stretch=-1.f;
};

inline BlenderRigMode decodeBlenderRigMode(std::int64_t encoded)
{
    BlenderRigMode result;
    if (encoded>=100000000000LL) {
        std::int64_t payload=encoded-100000000000LL;
        result.parent=int(payload/5010005000LL);
        std::int64_t remaining=payload%5010005000LL;
        result.stretch=float(remaining/5005000LL)/1000.f;
        remaining%=5005000LL;
        result.lock=float(remaining/5000LL)/1000.f;
        int modeCode=int(remaining%5000LL);
        result.solver=std::clamp(modeCode/1001,0,3);
        if (result.solver==3) result.blend=float(modeCode%1001)/1000.f;
    } else if (encoded>=5000) {
        std::int64_t payload=encoded-5000;
        result.parent=int(payload/5005000LL);
        std::int64_t lockAndMode=payload%5005000LL;
        result.lock=float(lockAndMode/5000LL)/1000.f;
        int mode=int(lockAndMode%5000LL);
        if (mode>=3000 && mode<=4000) {
            result.solver=3;
            result.blend=float(mode-3000)/1000.f;
        } else result.solver=mode;
    } else result.solver=encoded;
    return result;
}
}
