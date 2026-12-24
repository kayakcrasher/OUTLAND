#pragma once
#include <algorithm>
#include <array>

namespace outland::game::rigsound {
// Audio only. Normalized road speeds at rated rpm, with a highway overdrive.
// Close steps keep the six pulling between changes.
inline float rpm(int gear, float speed, float rated) {
    constexpr std::array<float,10> speeds{.135F,.18F,.235F,.305F,.395F,.51F,.65F,.82F,1.F,1.23F};
    return rated*speed/speeds[static_cast<unsigned>(std::clamp(gear,1,10)-1)];
}
inline float fueling(float pedal, bool shifting) {
    return shifting ? pedal*.14F : pedal;
}
// Let the driver roll quietly. Compression release cuts out near idle.
inline float compression(float rpm, float idle, float brake) {
    return std::clamp((rpm-idle*1.35F)/(idle*.4F),0.F,1.F)*std::clamp(brake*1.5F,0.F,1.F);
}
// Give the firing pulses some midrange for small speakers. Retain the loop
// for the mechanical texture and let the existing brake voice take over.
inline float pulse(float exhaust,float body,float knock,float load,float brake) {
    return ((.31F*exhaust+.28F*body)*(.55F+.45F*load)+.19F*knock)*(1-brake);
}
}
