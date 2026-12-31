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
    const double drag = .62 * damping / (1. + overshoot);
    const double drive = std::remainder(change,360.) * inertia / steps;
    // Damping acts on velocity relative to the moving attachment.
    // Keep absolute angular velocity between frames, including reversals.
    const double anchorSpeed = drive / h;
    velocity -= anchorSpeed;
    for (int i=0; i<steps; ++i) {
        // Progressively stiffen near the stop without snapping small swings.
        const double nearStop = std::max(0., std::abs(offset) / limit - .5) * 2.;
        const double spring = stiffness * (1. + 4. * nearStop * nearStop);
        velocity = (velocity - h * spring * offset) /
                   (1. + h * drag + h * h * spring);
        offset += h * velocity;
        if (std::abs(offset) > limit) {
            offset = std::copysign(limit,offset);
            if (offset * velocity > 0) velocity = 0;
        }
    }
    return component == 0 ? offset : velocity + anchorSpeed;
}
}
