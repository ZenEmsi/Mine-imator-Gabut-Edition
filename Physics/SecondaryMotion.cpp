#include <algorithm>
#include <cmath>

// One call advances one timeline interval. All state belongs to the timeline,
// so replay, independent bones and baking never share integrator history.
namespace CppProject {
double motion_axis(double component, double offset, double velocity, double change,
                   double fps, double stiffness, double damping, double inertia,
                   double response, double overshoot, double limit) {
    // Bend drive is a one-pole low-pass of the animated angular delta.
    if (component == 2) {
        double alpha = -std::expm1(-response / (std::max(1.,fps) * std::max(.0001,limit)));
        return offset + alpha * (change-offset);
    }
    if (limit <= 0 || fps <= 0) return 0;
    const double dt = std::clamp(response, .05, 4.) / std::max(1.,fps);
    const int steps = std::max(1, int(std::ceil(dt * 240.)));
    const double h = dt / steps;
    const double drag = damping / (1. + overshoot);
    const double drive = std::remainder(change,360.) * inertia / steps;
    for (int i=0; i<steps; ++i) {
        offset -= drive;
        velocity = (velocity - h * stiffness * offset) /
                   (1. + h * drag + h * h * stiffness);
        offset += h * velocity;
        if (std::abs(offset) > limit) {
            offset = std::copysign(limit,offset);
            if (offset * velocity > 0) velocity = 0;
        }
    }
    return component == 0 ? offset : velocity;
}
}
