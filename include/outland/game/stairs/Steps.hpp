#pragma once
#include <raylib.h>
namespace outland::world {class VerdaRegion;}
namespace outland::game::stairs {
struct Feet {
    float reach{}, left{}, right{};
    bool active{};
    bool operator==(const Feet&) const = default;
};
struct Motion {
    float eye{}, phase{}, remaining{}, pace{}, close{};
    Vector3 last{};
    bool valid{};
    void update(Vector3 before,Vector3 now,float dt,bool walking);
    Feet sample(Vector3 body,float yaw,const world::VerdaRegion& region) const;
};
Vector3 walk(Vector3 start,Vector3 goal,const world::VerdaRegion& region,bool on_flight);
}
