#pragma once
#include <raylib.h>
#include <array>
#include <string_view>

namespace outland::game::freight { class Freight; struct Haul; }

namespace outland::game::luma {
inline constexpr std::string_view crane_id = "assets/verda/city/civic/harbour_crane.glb";
inline constexpr std::string_view apron_id = "assets/verda/city/civic/quay_apron.glb";
inline constexpr char crane_model[] = "assets/luma-port/gantry.glb";
inline constexpr char apron_model[] = "assets/luma-port/quay.glb";
struct Lift {
    float x, bottom, gap;  // metres from frame centre and apron, spreader above the box
    bool locked;
};
struct Part {
    const char* path;
    Vector3 at;
    Vector3 scale{1,1,1};
};
std::array<Part,4> parts(Lift lift, Vector3 base, float yaw=0);
Lift sample(float progress, bool ship);

struct Service {
    bool active{};
    float progress{};      // 0 = sorting rack, 1 = truck-side shelf
};
Service service(const freight::Haul& job, const freight::Freight& traffic);

class Terminal {
public:
    void update(double seconds, bool alongside, Service order);
    Lift north() const { return sample(travel_, ship_); }
    Lift south() const { return sample(transfer_, false); }
private:
    double last_{-1};
    float travel_{}, transfer_{}, wait_{}, hold_{};
    bool ship_{}, returning_{}, ordered_{};
};
}
