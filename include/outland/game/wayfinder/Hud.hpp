#pragma once
#include "outland/game/hud/Instruments.hpp"
#include <span>
namespace outland::world { class VerdaRegion; }
namespace outland::game::wayfinder {
using Marks=std::vector<hud::CompassMark>;
const hud::CompassMark* target(Vector3 from,const Marks& marks);
Rectangle dashboard(int width,int height);
Vector2 project(Vector3 from,Vector3 point,Rectangle area,float metres);
bool clip(Vector2& a,Vector2& b,Rectangle area);
void status(int width,float hp,float maximum,float boost,const char* clock);
void navigation(int width,float heading,Vector3 from,const Marks& marks);
void drive(Rectangle panel,const hud::Speedometer& gauge,Vector3 car,float yaw,
           const world::VerdaRegion& region,const Marks& marks,std::span<const Vector3> road={});   // `road`: the way to go, in gold
}
