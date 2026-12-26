#include "outland/world/night/Lights.hpp"
#include "outland/world/VerdaRegion.hpp"
#ifdef OUTLAND_COUNTRY_COTTAGE
#include "outland/world/country_cottage/Cottage.hpp"
#endif
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <string_view>

namespace outland::world::night {
namespace {
std::uint32_t hash(std::uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
float unit(std::uint32_t x) { return static_cast<float>(hash(x) & 0xFFFFFF) / static_cast<float>(0x1000000); }
constexpr float below = 100, height_steps = 32;   // heights from 100 m under, in 32nds of a metre
// Where people live, work or shop, so a window shows a light: every house, shop, garage and warehouse, and the
// older kits' blocks by name, but not the buildings with no rooms to light (a ballpark's stands, a barn, a grain bin,
// a hangar, a lighthouse's lamp is its own) or the sheds and garages that stand dark at night.
bool lived_in(const WorldAsset& asset) {
    const auto& path = asset.model_path;
    const auto has = [&](std::string_view part) { return path.find(part) != std::string::npos; };
    if (has("/city/main_street/") || has("/city/towers/") || has("/houses/") || has("/city/verdan/") || has("walkup") || has("three_flat") ||
        has("harbour_row") || has("garden-houses/") || has("Buildings Prebuild/flat_"))   // (the blocks of flats: world::flats)
        return true;
    if (asset.type != AssetType::House && asset.type != AssetType::Shop && asset.type != AssetType::Garage && asset.type != AssetType::Warehouse) return false;
    for (const std::string_view dark : {"ballpark_", "grain_bin", "/barn", "windmill", "car_lot", "lighthouse", "Hangar", "parking_garage", "boat_shed",
                                        "home_garage", "police_garage", "mechanic_shed", "workshop_shed", "stable"})
        if (has(dark)) return false;
    return true;
}
// Its size as drawn: the country cabins all stand as the cottage now (world::country_cottage), a size bigger than the
// log cabins they were placed as.
Vector3 drawn_size(const WorldAsset& asset) {
#ifdef OUTLAND_COUNTRY_COTTAGE
    if (country_cottage::replaces(asset.model_path)) return {10.23F, 7.92F, 11.68F};
#endif
    return asset.size;
}
}  // namespace

bool LampGrid::stale(Vector3 camera) const {
    return !built || std::max(std::abs(camera.x - (x0 + half)), std::abs(camera.z - (z0 + half))) > 56;
}

void LampGrid::build(const std::vector<sky::LightSource>& lights, Vector3 camera) {
    // (Corners on whole cells of the world, so a rebuild moves no light.)
    x0 = std::floor((camera.x - half) / 8) * 8; z0 = std::floor((camera.z - half) / 8) * 8;
    built = true;
    constexpr std::size_t squares = static_cast<std::size_t>(cells) * cells;
    bytes.assign(squares * layers * 4, 0);
    static std::vector<std::array<float, layers>> nearest;
    nearest.assign(squares, {1e9F, 1e9F, 1e9F});
    for (const auto& light : lights) {
        if (!sky::on_a_post(light)) continue;
        // (To the eighth of a metre a byte can name, the same from every cell.)
        const float x = std::round(light.bulb.x * 8) / 8, z = std::round(light.bulb.z * 8) / 8;
        const int cx0 = std::max(0, static_cast<int>(std::floor((x - reach - x0) / cell))), cx1 = std::min(cells - 1, static_cast<int>(std::floor((x + reach - x0) / cell)));
        const int cz0 = std::max(0, static_cast<int>(std::floor((z - reach - z0) / cell))), cz1 = std::min(cells - 1, static_cast<int>(std::floor((z + reach - z0) / cell)));
        const int tall = std::clamp(static_cast<int>(std::lround((light.bulb.y + below) * height_steps)), 1, 65535);
        for (int cz = cz0; cz <= cz1; ++cz) for (int cx = cx0; cx <= cx1; ++cx) {
            const int dx = static_cast<int>(std::lround((x - (x0 + (static_cast<float>(cx) + .5F) * cell)) * 8)), dz = static_cast<int>(std::lround((z - (z0 + (static_cast<float>(cz) + .5F) * cell)) * 8));
            if (std::abs(dx) > 127 || std::abs(dz) > 127) continue;
            const std::size_t index = static_cast<std::size_t>(cz) * cells + static_cast<std::size_t>(cx);
            auto& distances = nearest[index];
            const float d = static_cast<float>(dx * dx + dz * dz);
            int at = 0;
            while (at < layers && distances[static_cast<std::size_t>(at)] <= d) ++at;
            if (at == layers) continue;
            for (int k = layers - 1; k > at; --k) {
                distances[static_cast<std::size_t>(k)] = distances[static_cast<std::size_t>(k - 1)];
                std::copy_n(&bytes[(squares * static_cast<std::size_t>(k - 1) + index) * 4], 4, &bytes[(squares * static_cast<std::size_t>(k) + index) * 4]);
            }
            distances[static_cast<std::size_t>(at)] = d;
            auto* out = &bytes[(squares * static_cast<std::size_t>(at) + index) * 4];
            out[0] = static_cast<std::uint8_t>(dx + 128); out[1] = static_cast<std::uint8_t>(dz + 128);
            out[2] = static_cast<std::uint8_t>(tall >> 8); out[3] = static_cast<std::uint8_t>(tall & 255);
        }
    }
}

bool LampGrid::lamp(int cx, int cz, int layer, Vector3& at) const {
    if (!built || cx < 0 || cz < 0 || cx >= cells || cz >= cells || layer < 0 || layer >= layers) return false;
    const auto* b = &bytes[(static_cast<std::size_t>(cells) * cells * static_cast<std::size_t>(layer) + static_cast<std::size_t>(cz) * cells + static_cast<std::size_t>(cx)) * 4];
    const int tall = b[2] * 256 + b[3];
    if (tall == 0) return false;
    at = {x0 + (static_cast<float>(cx) + .5F) * cell + static_cast<float>(b[0] - 128) / 8, static_cast<float>(tall) / height_steps - below, z0 + (static_cast<float>(cz) + .5F) * cell + static_cast<float>(b[1] - 128) / 8};
    return true;
}

float lamp_light(Vector3 lamp, Vector3 p, Vector3 normal) {
    const Vector3 v = Vector3Subtract(lamp, p);
    const float r = std::max(.01F, Vector3Length(v));
    float a = std::clamp(1 - r * r / 289, 0.0F, 1.0F);
    a *= a;
    const float down = std::clamp((v.y / r - .02F) / .5F, 0.0F, 1.0F);
    return a * down * down * (3 - 2 * down) * (.45F + .55F * std::max(0.0F, Vector3DotProduct(normal, Vector3Scale(v, 1 / r))));
}

std::vector<FarLight> far_lights(const VerdaRegion& region, const std::vector<sky::LightSource>& lights) {
    std::vector<FarLight> out;
    struct Town { Vector3 sum{}; int lamps{0}; };
    std::map<std::pair<int, int>, Town> towns;
    for (const auto& light : lights) {
        if (light.kind != sky::LightKind::StreetLamp) continue;
        out.push_back({light.bulb, {255, 206, 138, 255}, .55F, 170, -1});
        auto& town = towns[{static_cast<int>(std::floor(light.bulb.x / 400)), static_cast<int>(std::floor(light.bulb.z / 400))}];
        town.sum = Vector3Add(town.sum, light.bulb); ++town.lamps;
    }
    // The glow of the streets on the air over them.
    for (const auto& [cell, town] : towns) {
        if (town.lamps < 12) continue;
        const auto k = static_cast<float>(std::min(60, town.lamps)) / 60;
        const Vector3 middle = Vector3Scale(town.sum, 1.0F / static_cast<float>(town.lamps));
        out.push_back({{middle.x, middle.y + 45, middle.z}, {static_cast<unsigned char>(34 * k), static_cast<unsigned char>(25 * k), static_cast<unsigned char>(15 * k), 255}, 560, 700, -1});
    }
    // Windows: a few to a storey on each face, by the building's size.
    constexpr std::size_t most = 14000;
    std::uint32_t seed = 1;
    for (const auto& settlement : region.settlements()) for (const auto& asset : settlement.assets) {
        ++seed;
        const bool building = lived_in(asset);
        if (!building || asset.size.y < 3 || asset.size.x < 4 || asset.size.z < 4 || out.size() > most) continue;
        const float angle = asset.rotation_y * DEG2RAD;
        const Vector3 size = drawn_size(asset);
        const int storeys = std::clamp(static_cast<int>(size.y / 3.4F), 1, 40);
        for (int face = 0; face < 4; ++face) {
            const float wide = (face % 2 ? size.z : size.x) - 2, deep = (face % 2 ? size.x : size.z) * .5F + .25F;
            const int count = std::max(1, static_cast<int>(wide * static_cast<float>(storeys) / 55));
            for (int k = 0; k < count; ++k) {
                const std::uint32_t id = seed * 977U + static_cast<std::uint32_t>(face * 131 + k * 7);
                const float across = (unit(id) - .5F) * wide, up = (static_cast<float>(hash(id + 1) % static_cast<std::uint32_t>(storeys)) + .5F) * size.y / static_cast<float>(storeys) * .92F;
                const float lx = face == 0 ? across : face == 1 ? deep : face == 2 ? across : -deep, lz = face == 0 ? deep : face == 1 ? across : face == 2 ? -deep : across;
                const bool cool = unit(id + 3) > .82F;
                out.push_back({{asset.position.x + lx * std::cos(angle) + lz * std::sin(angle), asset.position.y + up, asset.position.z - lx * std::sin(angle) + lz * std::cos(angle)},
                    cool ? Color{150, 178, 205, 255} : Color{205, 150, 84, 255}, .8F, 230, unit(id + 2)});
            }
        }
    }
    return out;
}

float windows_lit(float hour) {
    if (!std::isfinite(hour)) return 0;
    hour = std::fmod(std::fmod(hour, 24.0F) + 24, 24.0F);
    constexpr std::array<std::array<float, 2>, 9> keys{{{0, .3F}, {2, .1F}, {5, .08F}, {6.5F, .35F}, {8, 0}, {17, 0}, {19.5F, .8F}, {22, .75F}, {24, .3F}}};
    std::size_t k = 0;
    while (k + 2 < keys.size() && hour >= keys[k + 1][0]) ++k;
    return Lerp(keys[k][1], keys[k + 1][1], std::clamp((hour - keys[k][0]) / (keys[k + 1][0] - keys[k][0]), 0.0F, 1.0F));
}

CarLamps car_lamps(const CarShape& shape, Vector3 position, float yaw_degrees, float pitch_degrees, bool braking) {
    const float yaw = yaw_degrees * DEG2RAD, pitch = pitch_degrees * DEG2RAD;
    CarLamps out;
    out.braking = braking;
    // (Pitch as VehicleRuntime has it: + is nose up.)
    out.forward = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
    const Vector3 side{std::cos(yaw), 0, -std::sin(yaw)};
    const float y = std::clamp(shape.height * .46F, .55F, 1.0F), out_to = shape.single ? 0 : shape.width * .36F, end = shape.length * .5F;
    for (int k = 0; k < 2; ++k) {
        const Vector3 across = Vector3Add(position, Vector3Add(Vector3Scale(side, k ? out_to : -out_to), {0, y, 0}));
        out.head[static_cast<std::size_t>(k)] = Vector3Add(across, Vector3Scale(out.forward, end));
        out.tail[static_cast<std::size_t>(k)] = Vector3Add(across, Vector3Scale(out.forward, -end));
    }
    return out;
}
}
