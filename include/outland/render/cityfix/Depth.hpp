#pragma once
#include <algorithm>
#include <cmath>

namespace outland::cityfix {
// Verda is centred on the origin. Include the approach roads, then ease
// back to the normal lens before reaching the other settlements.
inline double near_plane(float x, float z, bool close_view, bool airborne, double normal) {
    if (airborne) return .6;
    const double edge = std::max(std::abs(x) - 750., std::abs(z) - 580.);
    const double weight = std::clamp(1. - edge / 150., 0., 1.);
    // Aimed rifles sit only 24 cm ahead of the eye.
    const double city = close_view ? .15 : .30;
    return normal + (city - normal) * weight;
}

// Perspective depth scales with the near plane. Keep the existing effective
// road offset in metres. The high-altitude pass has its own original bias.
inline float pavement_bias(double clip, double normal) {
    return 1.5e-6F * static_cast<float>(clip == .6 ? 1. : clip / normal);
}
}
