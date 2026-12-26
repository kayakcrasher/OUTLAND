// OUTLAND's own blocks of flats in place of the downloaded ones (BUG-055, docs/flats.md): every one on
// the map is swapped, each fits the lot of the block it stands in for, its hall can be walked from the
// street and from the court, its residents' marker is on the hall's floor, nothing on it lies close
// enough to its wall to flicker, and after dark its windows shine on the outside of its walls.
#include "GlbPanels.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/flats/Glow.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/flats/Flats.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

using namespace outland;
using namespace outland::world;

namespace {
void check_model(const std::string& path, Vector3 size, float hall) {
    const auto* mesh = physics::MeshCollisionLibrary::get(path);
    assert(mesh);
    // Never bigger than the old block, and square on its lot.
    assert(mesh->max.x - mesh->min.x <= size.x + .01F && mesh->max.z - mesh->min.z <= size.z + .01F && mesh->max.y <= size.y + .01F);
    assert(std::abs(mesh->max.x + mesh->min.x) < .05F && std::abs(mesh->max.z + mesh->min.z) < .05F && std::abs(mesh->min.y) < .01F);
    // In at the front door (-X), through the hall and out behind (+X), and out to the court (+Z): a
    // player's width either side of the middle, at knee and head height, with floor all the way.
    const auto meets = [&](Vector3 from, Vector3 to) { float f = 1; Vector3 wall{}; return mesh->segment(from, to, f, wall); };
    for (const float side : {-.45F, 0.0F, .45F}) for (const float up : {.4F, 1.0F, 1.9F}) {
        assert(!meets({mesh->min.x - 1, up, hall + side}, {mesh->max.x + 1, up, hall + side}));
        assert(!meets({side, up, hall}, {side, up, mesh->max.z + 1}));
    }
    for (float x = mesh->min.x + 1; x < mesh->max.x - 1; x += .5F) {
        float floor = 0;
        assert(mesh->floor_below(x, hall, 1.5F, floor) && floor > .05F && floor < .3F);
    }
    // Solid everywhere else at street level.
    for (const float z : {-6.0F, -3.0F, 3.2F, 6.4F})
        assert(meets({mesh->min.x - 1, 1.2F, hall + z * .8F}, {0, 1.2F, hall + z * .8F}));

    // One mesh, one material, small enough for a phone.
    const auto glb = test::glb_panels(path);
    const std::size_t panels = glb.at.size() / 12;
    assert(panels > 1000 && panels < 3000);

    const auto s = game::flats::shine(glb.at, glb.uv, glb.normal);
    const auto corners = s.at.size() / 3;
    std::printf("%s: %zu triangles, %d windows\n", path.c_str(), panels * 2, s.windows);
    assert(s.windows >= 50 && s.always > 0 && corners == static_cast<std::size_t>(s.always + s.windows * s.each));
    assert(s.lit == game::flats::homes_lit && s.uv.size() == corners * 2 && s.colour.size() == corners * 4);
    std::map<int, int> sides;
    for (std::size_t t = static_cast<std::size_t>(s.always); t < corners; t += 3) {
        const auto p = [&](std::size_t k) { return Vector3{s.at[(t + k) * 3], s.at[(t + k) * 3 + 1], s.at[(t + k) * 3 + 2]}; };
        const Vector3 a = p(0), b = p(1), c = p(2);
        const Vector3 u{b.x - a.x, b.y - a.y, b.z - a.z}, v{c.x - a.x, c.y - a.y, c.z - a.z};
        Vector3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const float l = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        assert(l > .0001F);
        n = {n.x / l, n.y / l, n.z / l};
        const Vector3 m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3};
        // Its glass is right behind it, and it faces away from the glass.
        assert(meets({m.x + n.x * .005F, m.y, m.z + n.z * .005F}, {m.x - n.x * .1F, m.y, m.z - n.z * .1F}));
        ++sides[n.x < -.5F ? 0 : n.x > .5F ? 1 : n.z < 0 ? 2 : 3];
    }
    assert(sides.size() == 4);
}

// No two upright or level faces that look the same way lie within 2 cm of each other and overlap.
int check_flicker(const std::string& path) {
    const auto glb = test::glb_panels(path);
    struct Face { float plane, a0, a1, b0, b1; };
    std::map<int, std::vector<Face>> ways;
    for (std::size_t k = 0; k < glb.at.size() / 12; ++k) {
        const float* n = &glb.normal[k * 12];
        const int axis = std::abs(n[0]) > .999F ? 0 : std::abs(n[1]) > .999F ? 1 : std::abs(n[2]) > .999F ? 2 : -1;
        if (axis < 0) continue;
        const int i = axis == 0 ? 2 : 0, j = axis == 1 ? 2 : 1;
        Face face{glb.at[k * 12 + static_cast<std::size_t>(axis)], 1e9F, -1e9F, 1e9F, -1e9F};
        for (std::size_t c = 0; c < 4; ++c) {
            const float a = glb.at[k * 12 + c * 3 + static_cast<std::size_t>(i)], b = glb.at[k * 12 + c * 3 + static_cast<std::size_t>(j)];
            face.a0 = std::min(face.a0, a); face.a1 = std::max(face.a1, a); face.b0 = std::min(face.b0, b); face.b1 = std::max(face.b1, b);
        }
        // (Mitred corners are not oblongs: they meet edge to edge.)
        bool oblong = true;
        for (std::size_t c = 0; c < 4; ++c) {
            const float a = glb.at[k * 12 + c * 3 + static_cast<std::size_t>(i)], b = glb.at[k * 12 + c * 3 + static_cast<std::size_t>(j)];
            oblong = oblong && std::min(std::abs(a - face.a0), std::abs(a - face.a1)) < .001F && std::min(std::abs(b - face.b0), std::abs(b - face.b1)) < .001F;
        }
        if (oblong) ways[axis * 2 + (n[axis] > 0)].push_back(face);
    }
    int close = 0;
    for (const auto& [way, faces] : ways)
        for (std::size_t p = 0; p < faces.size(); ++p) for (std::size_t q = p + 1; q < faces.size(); ++q) {
            const Face &a = faces[p], &b = faces[q];
            if (std::abs(a.plane - b.plane) > .02F) continue;
            if (std::min(a.a1, b.a1) - std::max(a.a0, b.a0) < .03F || std::min(a.b1, b.b1) - std::max(a.b0, b.b0) < .03F) continue;
            if (++close < 16) std::printf("  %s way %d plane %.3f / %.3f at %.2f..%.2f, %.2f..%.2f\n", path.c_str(), way, a.plane, b.plane,
                std::max(a.a0, b.a0), std::min(a.a1, b.a1), std::max(a.b0, b.b0), std::min(a.b1, b.b1));
        }
    if (close) std::printf("%d faces of %s would flicker\n", close, path.c_str());
    return close;
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    physics::MeshCollisionLibrary::add_root(".");
    assert(!flats::model("") && !flats::model("flat_square_brick.glb") && !flats::model("assets/verda/urban/Buildings Prebuild/Hangar1.glb"));
    int flicker = 0;
    for (const auto& [old, ours] : flats::all()) {
        const std::string path = "assets/verda/urban/Buildings Prebuild/" + std::string(old);
        assert(flats::model(path) && *flats::model(path) == ours && !flats::model(ours));
        assert(physics::MeshCollisionLibrary::get(path) == physics::MeshCollisionLibrary::get(ours));
        const bool corner = old.find("Lshape") != std::string_view::npos;
        check_model(ours, corner ? Vector3{21, 13, 27} : Vector3{17, 17, 17}, corner ? 4.5F : 0.0F);
        flicker += check_flicker(ours);
    }
    assert(flicker == 0);
    for (float h = 0; h < 24; h += .25F) {
        const float lit = game::flats::homes_lit(h);
        assert(lit > .05F && lit < .75F && std::abs(lit - game::flats::homes_lit(h + .25F)) < .08F);
    }
    assert(game::flats::homes_lit(20) > .6F && game::flats::homes_lit(3) < .1F);

    // On the island: every block swapped, and each one's residents' marker just inside the court door.
    VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    int blocks = 0, homes = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (a.model_path.find("Buildings Prebuild/flat_") == std::string::npos) continue;
        ++blocks;
        const auto* ours = flats::model(a.model_path);
        assert(ours);
        const auto* mesh = physics::MeshCollisionLibrary::get(*ours);
        for (const auto& owner : region.settlements()) for (const auto& m : owner.gameplay_markers) {
            const float r = a.rotation_y * DEG2RAD, dx = m.position.x - a.position.x, dz = m.position.z - a.position.z;
            const float x = dx * std::cos(r) - dz * std::sin(r), z = dx * std::sin(r) + dz * std::cos(r);
            if (m.type != GameplayMarkerType::BuildingPurpose || std::abs(x) > a.size.x / 2 || std::abs(z) > a.size.z / 2) continue;
            ++homes;
            float floor = 0;
            assert(std::abs(x) < .5F && z > 5 && mesh->floor_below(x, z, 1.5F, floor) && floor < .3F);
        }
    }
    std::printf("flats: %d blocks, %d homes\n", blocks, homes);
    assert(blocks == 22 && homes == blocks);
    std::printf("flats: ok\n");
}
