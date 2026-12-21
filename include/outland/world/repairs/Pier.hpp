#pragma once
#include "outland/world/VerdaRegion.hpp"
#include "outland/game/life/LifeTypes.hpp"

namespace outland::world::repairs {
struct Pier {
    Vector3 center{};
    bool present{};
    void add_shop(std::vector<game::life::Place>& places) const;
    float surface(Vector3 p,float from) const;
};
Pier install(VerdaRegion& region);
}
