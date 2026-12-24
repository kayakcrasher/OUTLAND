#include "outland/game/luma-port/Terminal.hpp"
#include "outland/game/freight/Freight.hpp"
#include "outland/game/freight/Trucking.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace outland;
using namespace game::luma;
using namespace game::freight;
using world::physics::MeshCollisionLibrary;

static void check(bool ok,const char* reason) {
    if (!ok) {
        std::cerr << reason << '\n';
        std::exit(1);
    }
}
static bool near(float a,float b) { return std::abs(a-b)<.002F; }

static void clearance() {
    const auto* frame=MeshCollisionLibrary::get(std::string(crane_id));
    check(frame && frame==MeshCollisionLibrary::get(crane_model),"static portal mapping");
    // The quay too: it is drawn as the new apron, so it is solid as that (BUG-030).
    const auto* quay=MeshCollisionLibrary::get(std::string(apron_id));
    check(quay && quay==MeshCollisionLibrary::get(apron_model),"the quay apron collides as the quay that is drawn");
    check(frame->triangles.size()<=1900 && frame->source_max.x==29 && frame->source_min.x==-29 &&
          frame->source_max.z==7.5F && frame->source_min.z==-7.5F,"portal budget and alignment");
    for (auto p : parts(sample(0,false),{}))
        check(MeshCollisionLibrary::get(p.path)!=nullptr,"missing hoist part");
    check(MeshCollisionLibrary::get(apron_model)!=nullptr,"missing apron");
    for (bool ship : {false,true}) {
        for (int i=0;i<=200;++i) {
            auto lift=sample(i/200.F,ship);
            auto p=parts(lift,{});
            check(lift.bottom>=6 && p[1].scale.y>0,"clear of traffic");
            check(near(p[1].at.y+p[1].scale.y,p[0].at.y),"upper cable ends");
            check(near(p[1].at.y,p[2].at.y+.65F),"lower cable ends");
            if (i>16 && i<184) check(lift.locked,"moving with open locks");
            for (float dx : {-.88F,.88F}) for (float dz : {-2.38F,2.38F}) {
                float t=1;
                Vector3 n{};
                check(!frame->segment({lift.x+dx,lift.bottom+.02F,1.6F+dz},
                                      {lift.x+dx,27.99F,1.6F+dz},t,n),"hoist crosses brace");
            }
        }
    }
    const auto ship=MeshCollisionLibrary::get("assets/verda/city/civic/cargo_ship.glb");
    float y=0;
    const auto box=parts(sample(1,true),{2240.5F,-28,-492})[3].at;
    check(ship && ship->floor_below(box.x-2247.185F,box.z+469.99F,17.F,y)
          && near(y-37,box.y),"box lands on first hatch stack");
}

static void timetable() {
    Terminal port;
    for (int i=0;i<=280;++i) port.update(i*.05,true,{});
    auto p=port.north();
    check(near(p.x,1.325F) && near(p.bottom,7.78F) && !p.locked,"release on ship");
    port.update(14,true,{});
    check(near(p.x,port.north().x),"paused clock");
    float maxHeight=0;
    for (int i=281;i<=1280;++i) {
        port.update(i*.05,false,{});
        const auto q=port.north();
        check(std::hypot(q.x-p.x,q.bottom-p.bottom)<.25F,"departure jump");
        if (i>=580) {
            check(q.x<=-11,"working over empty water");
            maxHeight=std::max(maxHeight,q.bottom);
        }
        p=q;
    }
    check(maxHeight>11,"yard stopped during the week");
    port.update(0,true,{});
    check(near(port.north().bottom,6),"reset");
}

static void trucking() {
    Freight fleet;
    HaulWorld region;
    region.cargo_quay=world::layout::cargo_loading;
    region.terminal=true;
    region.towns.push_back({"Verda",{-91,0,-50}});
    Trucking driver;
    for (unsigned i=1;i<512;++i) {
        driver=Trucking{};
        driver.seed(i*0x9e3779b97f4a7c15ULL);
        driver.talk(false,1,region);
        driver.talk(false,2,region);
        if (driver.job().kind==HaulKind::Import) break;
    }
    check(driver.job().kind==HaulKind::Import,"dispatch import");
    Terminal port;
    TruckFrame f;
    f.dt=.05F;
    f.player=region.cargo_quay;
    f.driving="vehicle_marker_capital_verda_vehicle_spawn_semi_depot_2";
    auto tick=[&](int count,float speed) {
        f.speed=speed;
        for (int i=0;i<count;++i) {
            f.now+=f.dt;
            driver.update(f);
            port.update(f.now,false,service(driver.job(),fleet));
        }
    };
    tick(60,0);
    check(near(port.south().x,-16.5F),"truck halfway");
    tick(90,4);
    check(near(port.south().x,-11) && near(driver.job().work,0),"driver pulled out");
    tick(130,0);
    check(near(port.south().x,-22) && driver.job().stage==HaulStage::Deliver,"load completed");
    Haul job;
    job.stage=HaulStage::Deliver;
    job.kind=HaulKind::Export;
    job.to=region.cargo_quay;
    job.work=Trucking::work_seconds*.25F;
    check(near(service(job,fleet).progress,.75F),"export reversed");
    job.kind=HaulKind::Cattle;
    check(!service(job,fleet).active,"cattle use their own chute");
    job.kind=HaulKind::Supermarket;
    job.stage=HaulStage::Pickup;
    check(!service(job,fleet).active,"depot pickup");
    job.from=region.cargo_quay;
    check(service(job,fleet).active,"imported groceries");
}

int main() {
    clearance();
    timetable();
    trucking();
}
