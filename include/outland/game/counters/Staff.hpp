#pragma once
#include "outland/game/economy/Economy.hpp"
#include "outland/game/interiors/Furnishing.hpp"
#include "outland/world/VerdaRegion.hpp"

namespace outland::game::counters {
struct Station {
    Vector3 feet{};
    float yaw{};
    bool existing{};
    bool mapped{};
    // A counter to stand behind, where the building has none of its own (assets/verda/furniture/),
    // and how far in front of the attendant its middle is.
    const char* desk{nullptr};
    float ahead{0};
};
using Staff=std::vector<Station>;
Staff assign(const economy::Economy&,const std::vector<life::Place>&,const world::VerdaRegion&);
// The counters the stations bring with them, on the attendants' floor.
std::vector<interiors::Piece> desks(const Staff&);
// Each place's till, by its place in the list: where its cashier stands, or the middle of the room if nobody does.
std::vector<Vector3> tills(const economy::Economy&,const Staff&,const std::vector<life::Place>&);
const economy::Shop* serve(const economy::Economy&,const Staff&,Vector3,
                           const std::function<bool(Vector3)>& visible);
}
