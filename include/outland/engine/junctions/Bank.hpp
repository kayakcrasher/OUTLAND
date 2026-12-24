#pragma once
#include "outland/world/Highways.hpp"
#include <array>
#include <vector>

namespace outland::engine::junctions {
struct Section {
    std::array<Vector3,13> surface{};
    float base{};
};
using Bank=std::vector<Section>;
Bank profile(const world::highways::Interchange& junction,float side,float lateral);
void retaining(const world::highways::Interchange& junction,float side,float lateral,float ground,float ceiling);
}
