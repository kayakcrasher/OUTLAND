// Exercise the four new GLBs through the same triangle loader as the game.
#include "outland/world/physics/MeshCollision.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace outland::world::physics;

namespace {
void require(bool pass, const std::string& message) {
    if (!pass) throw std::runtime_error(message);
}
void check(const std::string& color) {
    CollisionMesh mesh;
    std::string error;
    const auto path = "assets/garden-houses/house_" + color + ".glb";
    if (!load_collision_mesh(path, mesh, error)) throw std::runtime_error(error);
    require(mesh.mesh_knocked_out.size() == 1 && mesh.knocked_out == 0, "unexpected primitive or removed face");
    require(mesh.triangles.size() < 2400 && mesh.triangles.size() > 0, "triangle budget");
    const auto close = [](float a, float b) { return std::abs(a-b) < .001F; };
    const auto lo = mesh.source_min, hi = mesh.source_max;
    require(close(lo.x,-7.21F) && close(hi.x,7.21F) && close(lo.z,-10.085F) && close(hi.z,10.085F)
            && close(lo.y,0) && close(hi.y,9.03F), "lot or pivot changed");

    auto visit = [&](float x, float z, float feet) {
        const auto at = std::to_string(x) + ", " + std::to_string(z);
        float floor = -1;
        require(mesh.floor_below(x,z,feet + .1F,floor) && close(floor,feet), "floor at " + at);
        // See WorldCollision.cpp mesh_body_blocked. Also check ceiling clearance.
        for (float h : {.85F,1.3F,1.7F})
            require(!mesh.sphere_blocked({x,feet+h,z},.32F), "obstruction at " + at);
        float t;
        Vector3 normal{};
        require(!mesh.segment({x,feet+.02F,z},{x,feet+2.F,z},t,normal), "headroom at " + at);
    };
    auto walk = [&](float x, float z, float X, float Z, float h) {
        const int steps = 1 + int(std::hypot(X-x,Z-z)/.07F);
        for (int i=0; i<=steps; ++i) {
            const float f = float(i)/steps;
            visit(x+(X-x)*f,z+(Z-z)*f,h);
        }
    };
    walk(-2.41F,-8.45F,-2.41F,-4.1F,.06F);   // Front porch and home marker
    walk(-2.41F,-4.1F,-5.15F,-4.1F,.06F);    // Garage
    walk(-2.41F,-4.1F,-2.85F,-2.03F,.06F);
    walk(-2.41F,-4.1F,.34F,-4.1F,.06F);
    walk(.34F,-4.1F,.34F,6.6F,.06F);         // Lounge to kitchen
    walk(.34F,-4.1F,.34F,-7.5F,.06F);        // Second porch opening
    for (int direction : {1,-1}) {
        for (int step=0; step<17; ++step) {
            const int i = direction == 1 ? step : 16-step;
            const float z = -2 + .28F*i;
            for (float x : {-3.02F,-2.85F,-2.68F})
                for (float offset : {.02F,.14F,.26F})
                    visit(x,z+offset,.06F+3.24F*(i+1)/17);
        }
    }
    walk(-2.85F,2.77F,-2.85F,3.5F,3.3F);
    walk(-5.15F,3.5F,-1.5F,3.5F,3.3F);       // Main bedroom and landing
    walk(-1.5F,3.5F,-1.5F,-2.91F,3.3F);
    walk(-1.5F,-2.91F,1.5F,-2.91F,3.3F);
    walk(1.F,-2.91F,1.F,-7.37F,3.3F);        // Balcony
    walk(-1.5F,.9F,3.5F,.9F,3.3F);
    walk(3.5F,.9F,3.5F,4.13F,3.3F);
    walk(3.5F,4.35F,3.5F,6.7F,3.32F);       // Bath
    require(mesh.sphere_blocked({-5.15F,1,-5.75F},.32F), "garage door missing");
    require(mesh.sphere_blocked({-2.26F,4,1},.32F), "stair guard missing");
    std::cout << color << ": " << mesh.triangles.size() << " triangles, all routes clear\n";
}
}
int main() {
    for (const char* color : {"white","blue","cream","sage"}) check(color);
}
