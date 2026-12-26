#pragma once
#include "outland/game/autos/Autos.hpp"
#include "outland/world/MotorTrade.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::marnafto {
inline constexpr char model[] = "assets/marnafto/stacio.glb";

// Numbered exactly as on the four dispensers. Positions are vehicle centres.
inline int pump(Vector3 local) {
    if (std::abs(local.y)>4 || local.z < -9.5F || local.z > 1.5F) return 0;
    for (int i=0;i<2;++i) {
        const float offset=std::abs(local.x-world::motor::gas_islands[i]);
        if (offset>=.8F && offset<3.4F) return 2*i+(local.z < -4 ? 1 : 2);
    }
    return 0;
}

struct Sale {
    float fuel;
    std::int64_t paid;
    float litres;
};

// The full-tank choice keeps the existing cash-limited fill. Presets are
// exact purchases, unavailable if the tank or the wallet cannot take one.
inline Sale quote(float fuel, std::int64_t money, int row) {
    if (money<=0 || row<0 || row>2 || fuel>=1) return {fuel,0,0};
    const int amount=row*10;
    const int cost=amount*autos::litre_price;
    if (amount>(1-fuel)*autos::tank_litres+.0001F || money<cost) return {fuel,0,0};
    auto budget=row==0 ? money : static_cast<std::int64_t>(cost);
    const auto before=budget;
    const float level=autos::fill(fuel,budget);
    return {level,before-budget,(level-fuel)*autos::tank_litres};
}
}
