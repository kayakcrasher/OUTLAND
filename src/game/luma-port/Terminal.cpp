#include "outland/game/luma-port/Terminal.hpp"
#include "outland/game/freight/Freight.hpp"
#include "outland/game/freight/Trucking.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::luma {
namespace {
float ease(float value) {
    const float t = std::clamp(value, 0.F, 1.F);
    return t*t*(3-2*t);
}
float approach(float value, float target, float step) {
    return value + std::clamp(target-value, -step, step);
}
}

// One 20-foot box. The north rail lines up with the portmost stack of
// the first hatch of Stella Maris. Complete hoisting before traversing.
Lift sample(float progress, bool ship) {
    const float x = std::lerp(-11.F, ship ? 1.325F : -22.F, ease((progress-.30F)/.40F));
    const float top = ship ? 15.25F : 11.5F;
    const float up = ease((progress-.08F)/.22F);
    const float down = ease((progress-.70F)/.22F);
    const float y = std::lerp(std::lerp(6.F,top,up),ship ? 7.78F : 6.F,down);
    const float gap = 1.6F*(1-ease(progress/.08F)+ease((progress-.92F)/.08F));
    return {x,y,gap,gap < .001F};
}

std::array<Part,4> parts(Lift lift, Vector3 base, float yaw) {
    const float a = yaw*DEG2RAD;
    const float x = base.x + lift.x*std::cos(a) + 1.6F*std::sin(a);
    const float z = base.z + 1.6F*std::cos(a) - lift.x*std::sin(a);
    const float bottom = base.y + lift.bottom;
    const float lock = bottom + 2.59F + lift.gap;
    const float head = base.y + 28.F;
    return {{{"assets/luma-port/trolley.glb",{x,head,z}},
             {"assets/luma-port/cables.glb",{x,lock+.65F,z},{1,head-lock-.65F,1}},
             {"assets/luma-port/spreader.glb",{x,lock,z}},
             {"assets/luma-port/box.glb",{x,bottom,z}}}};
}

Service service(const freight::Haul& job, const freight::Freight& traffic) {
    using namespace freight;
    const auto quay = [](Vector3 p) {
        constexpr auto stop = world::layout::cargo_loading;
        return std::hypot(p.x-stop.x,p.z-stop.z) <= Trucking::stop_radius;
    };
    // Pre-stage exports at the road side before the rig arrives. Use the
    // dispatcher's own clock, including resets when the driver pulls away.
    const float work = std::clamp(job.work/Trucking::work_seconds,0.F,1.F);
    if (job.stage==HaulStage::Pickup && (job.kind==HaulKind::Import || job.kind==HaulKind::Supermarket)
        && quay(job.from)) return {true,work};
    if (job.stage==HaulStage::Deliver && job.kind==HaulKind::Export && quay(job.to))
        return {true,1-work};
    for (const auto& rig : traffic.rigs()) {
        if (!rig.running || rig.dwell<=0 || rig.next_stop<0 || rig.next_stop>=int(rig.stops.size())) continue;
        if (rig.stops[rig.next_stop].ranch != stop_cargo_quay) continue;
        const float elapsed = Freight::town_dwell - rig.dwell;
        return {true,std::clamp(elapsed/Trucking::work_seconds,0.F,1.F)};
    }
    return {};
}

void Terminal::update(double seconds, bool alongside, Service order) {
    if (last_<0 || seconds<last_) {
        *this = {};
        last_ = seconds;
        ship_ = alongside;
        transfer_ = order.progress;
        ordered_ = order.active;
    }
    const float dt = static_cast<float>(std::min(.25,seconds-last_));
    last_ = seconds;
    if (dt<=0) return;
    // Recall on departure, then select the new route only while at the
    // central rack. A departing ship cannot strand a load over water.
    if (ship_ && !alongside) { returning_=true; wait_=0; }
    if (wait_>0) wait_-=dt;
    else {
        if (travel_==0) { ship_=alongside; returning_=false; }
        travel_=approach(travel_,returning_ ? 0.F : 1.F,dt/13.F);
        if (travel_==1) { returning_=true; wait_=2; }
        if (travel_==0) wait_=2;
    }
    if (ordered_ && !order.active) hold_=4;
    ordered_=order.active;
    if (order.active) {
        hold_=0;
        transfer_=approach(transfer_,order.progress,dt/5.F);
    } else if (hold_>0) {
        hold_-=dt;
        if (transfer_<.08F || transfer_>.92F)
            transfer_=approach(transfer_,transfer_>.92F ? 1.F : 0.F,dt/5.F);
    } else transfer_=approach(transfer_,0.F,dt/9.F);
}
}
