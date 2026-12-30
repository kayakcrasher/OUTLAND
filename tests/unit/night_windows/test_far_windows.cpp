// From far off at night a town shows its lit windows (world::night::far_lights): every house, shop and block on the
// island gets some, the new ones too (the country cottage, the new flats, the trailers, the civic buildings), while
// the buildings with no rooms to light (ballparks, barns, grain bins, lighthouses, hangars, sheds) stay dark.
#include "support/InstalledWorld.hpp"
#include "outland/world/night/Lights.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
using namespace outland;
namespace {
int failures = 0, shown = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++shown <= 20) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
bool has(const std::string& path, const char* part) { return path.find(part) != std::string::npos; }
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load\n"); return 1; }
    const auto lights = world::night::far_lights(region, {});
    // Windows by the building they sit on: within its footprint (the cottage's, for the cabins) and its height.
    const auto windows = [&](const world::WorldAsset& a) {
        const float r = a.rotation_y * DEG2RAD;
        const bool cabin = has(a.model_path, "/city/country/farmhouse_") || has(a.model_path, "/city/country/log_cabin");
        const float hx = (cabin ? 10.23F : a.size.x) * .5F + .5F, hz = (cabin ? 11.68F : a.size.z) * .5F + .5F, top = cabin ? 7.92F : a.size.y;
        int n = 0;
        for (const auto& l : lights) {
            if (l.from != 230) continue;   // (windows; lamps and glows are seen from other distances)
            const float dx = l.at.x - a.position.x, dz = l.at.z - a.position.z;
            const float u = dx * std::cos(r) - dz * std::sin(r), v = dx * std::sin(r) + dz * std::cos(r);
            n += std::abs(u) < hx && std::abs(v) < hz && l.at.y >= a.position.y && l.at.y <= a.position.y + top;
        }
        return n;
    };
    struct Kind { const char* name; const char* part; bool lit; int seen{0}, with{0}; };
    Kind kinds[]{{"country cottages", "/city/country/farmhouse_", true}, {"country cottages (were log cabins)", "/city/country/log_cabin", true},
                 {"the skipper's cottage", "fora-cottage/", true}, {"new blocks of flats", "Buildings Prebuild/flat_", true},
                 {"trailer homes", "/residential/trailers/", true}, {"police stations", "/civic/police_station", true},
                 {"town halls", "/civic/town_hall", true}, {"general stores", "/country/general_store", true}, {"Verdan island houses", "/city/verdan/insula_domo_", true},
                 {"ballparks", "/civic/ballpark_", false}, {"barns", "/ranch/barn", false}, {"grain bins", "grain_bin", false},
                 {"lighthouses", "lighthouse", false}, {"sheds", "_shed", false}};
    for (const auto& t : region.settlements())
        for (const auto& a : t.assets)
            for (auto& k : kinds)
                if (has(a.model_path, k.part)) {
                    ++k.seen;
                    const int n = windows(a);
                    k.with += n > 0;
                    check(k.lit ? n > 0 : n == 0, std::string(k.name) + ": " + a.id + " has " + std::to_string(n) + " far windows");
                    break;
                }
    for (const auto& k : kinds) {
        std::printf("  %-36s %3d, %3d with far windows\n", k.name, k.seen, k.with);
        check(k.seen > 0, std::string(k.name) + ": found on the island");
    }
    std::printf("%zu far lights\n", lights.size());
    check(lights.size() < 14000, "under the cap");
    if (failures) { std::printf("%d failures\n", failures); return 1; }
    std::printf("[PASS] every lived-in building shows lit windows from far off; the rest stay dark\n");
    return 0;
}
