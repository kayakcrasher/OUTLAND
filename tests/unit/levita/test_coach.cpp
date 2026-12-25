#include "outland/game/levita/Coach.hpp"
#include "outland/game/transit/Levita.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;
using namespace game::levita_coach;
namespace ride = game::transit::levita;
namespace {
bool close(float x,float y) { return std::abs(x-y)<.002F; }
void models() {
    for (const auto& path : {full_path,doors_path,far_path}) {
        world::physics::CollisionMesh mesh;
        std::string error;
        assert(world::physics::load_collision_mesh(path,mesh,error));
        assert(mesh.mesh_knocked_out.size()==1 && !mesh.knocked_out);
        std::printf("%s: %zu triangles\n",path.c_str(),mesh.triangles.size());
        if (path==doors_path) {
            assert(close(mesh.max.y,2.24F) && close(mesh.max.z,door_center+leaf_width*.5F));
            assert(mesh.triangles.size()==8);
            continue;
        }
        assert(close(mesh.max.z,north::car_length*.5F) && close(mesh.min.z,-north::car_length*.5F));
        assert(close(mesh.max.y,3.8F) && close(mesh.min.y,0));
        assert(mesh.max.x<=1.425F && mesh.min.x>=-1.425F);
        if (path==far_path) {assert(mesh.triangles.size()<200);continue;}
        assert(mesh.triangles.size()<1400);
        for (float x : {-.75F,0.F,.75F}) for (float z=-6.1F;z<=6.1F;z+=.1F) {
            float y;
            assert(mesh.floor_below(x,z,1.1F,y) && close(y,1));
            for (float h : {1.85F,2.3F,2.7F}) assert(!mesh.sphere_blocked({x,h,z},.29F));
        }
        for (int side : {-1,1}) for (int door : {-1,1}) {
            for (float h : {1.85F,2.3F,2.7F})
                assert(!mesh.sphere_blocked({side*1.4F,h,door*door_center},.32F));
        }
    }
}
}
int main() {
    models();
    assert(close(leaf_z(1,0)-leaf_z(-1,0),leaf_width));
    assert(close(leaf_z(1,1)-leaf_z(-1,1),3*leaf_width));
    assert(close(plate_tip(0),sill_x) && plate_tip(1)>platform_x);
    assert(plate_tip(.6F)==plate_tip(1) && plate_tip(1)<platform_x+.05F);
    int calls=0;
    for (int k=0;k<north::train_count;++k) {
        const auto round=north::round_time();
        for (double time=0;time<round;time+=.125) {
            const auto t=north::train(k,time);
            if (!t.standing) {assert(opening(k,time)==0);continue;}
            if (north::train(k,time-.125).standing) continue;
            ++calls;
            assert(opening(k,time)<.07F && opening(k,time+.5)>.5F);
            assert(opening(k,time+7)==1);
            assert(opening(k,time+north::dwell-.25)<.25F);
            assert(opening(k,time+north::dwell)==0);
            for (int which=0;which<2;++which) {
                const auto car=north::car(t,which);
                const float yaw=cab_yaw(car.yaw,which);
                const int side=platform_side(t.track,which);
                for (int d : {-1,1}) {
                    const auto p=local(car.at,yaw,side*2.6F,north::l_platform-car.at.y,d*door_center);
                    const auto tip=local(car.at,yaw,side*plate_tip(1),platform_y,d*door_center);
                    const auto edge=ride::platform_at(tip,0);
                    assert(edge.track==t.track && edge.station==ride::standing_at(k,time));
                    const auto stop=ride::platform_at(p,0);
                    assert(stop.track==t.track && stop.station==ride::standing_at(k,time));
                    ride::Ride rider;
                    assert(rider.board(p,time+7,0) && rider.train()==k);
                    const auto expected=local(car.at,yaw,0,1,d*door_center);
                    const auto feet=rider.where(time+7,0).feet;
                    assert(close(feet.x,expected.x) && close(feet.y,expected.y) && close(feet.z,expected.z));
                }
            }
        }
    }
    assert(calls==int(north::stations.size())*north::train_count);
    std::printf("Checked %d stops and %d door alignments\n",calls,4*calls);
}
