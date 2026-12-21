#pragma once
#include "outland/game/economy/Economy.hpp"
#include "outland/world/VerdaRegion.hpp"

namespace outland::game::counters {
struct Station {
    Vector3 feet{};
    float yaw{};
    bool existing{};
    bool mapped{};
};
using Staff=std::vector<Station>;
Staff assign(const economy::Economy&,const std::vector<life::Place>&,const world::VerdaRegion&);
const economy::Shop* serve(const economy::Economy&,const Staff&,Vector3,
                           const std::function<bool(Vector3)>& visible);
}
