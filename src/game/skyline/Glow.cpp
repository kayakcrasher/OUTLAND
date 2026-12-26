#include "outland/game/skyline/Glow.hpp"
#include "outland/game/skyline/Kristala.hpp"
#include "outland/game/skyline/Panels.hpp"
#ifdef OUTLAND_BANKA
#include "outland/game/banka/Bank.hpp"
#include "outland/game/banka/Glow.hpp"
#endif
#ifdef OUTLAND_FLATS
#include "outland/game/flats/Glow.hpp"
#include "outland/world/flats/Flats.hpp"
#endif
#ifdef OUTLAND_POLICE_HQ
#include "outland/game/police-hq/Glow.hpp"
#endif
#ifdef OUTLAND_TRANSPORTO
#include "outland/game/transporto/Depot.hpp"
#include "outland/game/transporto/Glow.hpp"
#endif
#ifdef OUTLAND_LUMA_PORT
#include "outland/game/luma-port/Glow.hpp"
#include "outland/game/luma-port/Terminal.hpp"
#endif
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/skyline/Towers.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace outland::game::skyline {
namespace {
// The sheet, in its own pixels (tools/skyline_tower.py, texture()).
constexpr float bay_top = 100, floor_height = 48;
constexpr Area bays{0, 98, 512, 294}, street{0, 298, 256, 447}, badge{258, 299, 381, 422}, letters{0, 450, 256, 511}, lamp{128, 48, 192, 96};
// The windows painted as lit (stack, floor from the top, window): these are the last to go dark, so
// that the ones lit by day are lit by night.
constexpr std::array<std::array<int, 3>, 6> painted{{{0, 2, 2}, {1, 0, 3}, {1, 1, 0}, {2, 0, 3}, {2, 1, 3}, {2, 2, 2}}};

struct Window { Panel panel; std::array<Vector3, 4> at; Color top, bottom; std::uint32_t order; };

// Plain light: the middle of the lamp's swatch.
constexpr std::array<Vector2, 4> plain{{{160, 72}, {160, 72}, {160, 72}, {160, 72}}};
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    std::vector<Window> windows;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        if (!panel(corners, uvs, normals, k, p)) continue;
        const Vector2 middle = p.middle;
        if (bays.holds(middle.x, middle.y)) {
            const int stack = static_cast<int>(middle.x / 128);
            const int floors = static_cast<int>(std::lround((p.uv[0].y - bay_top) / floor_height));
            for (int f = 0; f < floors; ++f) for (int i = 0; i < 4; ++i) {
                const float x = stack * 128.0F + 6 + 29 * i, y = bay_top + floor_height * f;
                Window w{};
                w.panel = p;
                w.at = part(p, {x + 1, y + 11, x + 26, y + 42});
                const auto seed = mixed(static_cast<std::uint32_t>(k * 97 + f * 13 + i + 1));
                w.top = lamplight(seed);
                w.bottom = scaled(w.top, .6F);
                w.order = seed | 0x80000000U;
                for (const auto& lit : painted) if (lit[0] == stack && lit[1] == f && lit[2] == i) w.order &= 0x7fffffffU;
                windows.push_back(w);
            }
        } else if (street.holds(middle.x, middle.y)) {
            // The lobby through its glass, dim enough to keep the frames and handles in sight.
            const bool doors = middle.x > 128;
            const float x = doors ? 128 : 0;
            const Color warm{255, 200, 124, 255};
            quad(out, p, part(p, {x + 7, 345, x + 121, doors ? 429.0F : 417.0F}), plain, scaled(warm, .42F), scaled(warm, .3F));
        } else if (badge.holds(middle.x, middle.y) || letters.holds(middle.x, middle.y) || lamp.holds(middle.x, middle.y)) {
            // As they are painted.
            const Color c = badge.holds(middle.x, middle.y) ? Color{190, 190, 178, 255} : WHITE;
            quad(out, p, p.at, p.uv, c, c);
        }
    }
    out.always = static_cast<int>(out.at.size() / 3);
    std::sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.order < b.order; });
    for (const auto& w : windows) quad(out, w.panel, w.at, plain, w.bottom, w.top);
    out.windows = static_cast<int>(windows.size());
    return out;
}

float offices_lit(float hour) {
    struct Point { float hour, share; };
    static constexpr std::array<Point, 9> day{{{0, .14F}, {2, .08F}, {5, .08F}, {7, .4F}, {9, .6F}, {18, .6F}, {20, .46F}, {22, .25F}, {24, .14F}}};
    hour = std::fmod(std::fmod(hour, 24.0F) + 24, 24.0F);
    for (std::size_t k = 1; k < day.size(); ++k)
        if (hour <= day[k].hour) return Lerp(day[k - 1].share, day[k].share, (hour - day[k - 1].hour) / (day[k].hour - day[k - 1].hour));
    return day.back().share;
}

TowerGlow::~TowerGlow() {
    if (!IsWindowReady()) return;
    for (auto& look : looks_) {
        if (look.mesh.vertexCount) UnloadMesh(look.mesh);
        if (look.material.maps) MemFree(look.material.maps);   // (its texture is the model's, its shader raylib's)
    }
}

int TowerGlow::look(const char* model, Find find) {
    for (std::size_t k = 0; k < looks_.size(); ++k) if (looks_[k].model == model) return static_cast<int>(k);
    looks_.push_back({model, find});
    return static_cast<int>(looks_.size()) - 1;
}

void TowerGlow::rebuild(const world::VerdaRegion& region) {
    towers_.clear();
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (world::skyline::model(a.model_path)) towers_.push_back({a.position, a.rotation_y, a.size, look("assets/skyline/glass_blue_tower.glb", shine)});
        if (a.model_path == world::tower::model) towers_.push_back({a.position, a.rotation_y, a.size, look(world::tower::model, kristala::shine)});
#ifdef OUTLAND_FLATS
        if (const auto* block = world::flats::model(a.model_path)) towers_.push_back({a.position, a.rotation_y, a.size, look(block->c_str(), flats::shine)});
#endif
#ifdef OUTLAND_POLICE_HQ
        if (a.model_path == police_hq::building) towers_.push_back({a.position, a.rotation_y, a.size, look(police_hq::building, police_hq::shine)});
#endif
#ifdef OUTLAND_TRANSPORTO
        if (a.model_path == world::motor::depot_model) towers_.push_back({a.position, a.rotation_y, a.size, look(transporto::building, transporto::shine)});
#endif
#ifdef OUTLAND_LUMA_PORT
        if (a.model_path == luma::crane_id) towers_.push_back({a.position, a.rotation_y, a.size, look(luma::crane_model, luma::shine)});
#endif
#ifdef OUTLAND_BANKA
        if (a.model_path == banka::bank) towers_.push_back({a.position, a.rotation_y, a.size, look(banka::street, banka::bank_shine)});
        if (a.model_path == banka::office)
            if (const char* front = banka::office_model(a.id)) towers_.push_back({a.position, a.rotation_y, a.size, look(front, banka::office_shine)});
#endif
    }
}

void TowerGlow::draw(Vector3 camera, const engine::ViewFrustum& view, const world::sky::SkyState& sky, float reach, const Models& models) {
    if (sky.lamps < .01F || towers_.empty()) return;
    const float range = 320 * std::clamp(reach, 1.0F, 3.0F);
    bool begun = false;
    for (const auto& tower : towers_) {
        const float away = Vector3Distance(tower.at, camera);
        if (away > range || !view.sphere({tower.at.x, tower.at.y + tower.size.y * .5F, tower.at.z}, Vector3Length(tower.size) * .5F + 1)) continue;
        auto& own = looks_[static_cast<std::size_t>(tower.look)];
        Model* model = models(own.model);
        if (!model || model->meshCount < 1) continue;   // (not loaded yet: no windows without their wall)
        if (!own.tried) {
            own.tried = true;
            const Mesh& m = model->meshes[0];
            if (!m.vertices || !m.texcoords || !m.normals) continue;
            const auto n = static_cast<std::size_t>(m.vertexCount);
            const Shine s = own.find({m.vertices, n * 3}, {m.texcoords, n * 2}, {m.normals, n * 3});
            if (s.at.empty()) continue;
            const auto kept = [](const auto& v) {
                const auto bytes = v.size() * sizeof(v[0]);
                void* p = MemAlloc(static_cast<unsigned int>(bytes));
                std::memcpy(p, v.data(), bytes);
                return p;
            };
            own.mesh.vertexCount = static_cast<int>(s.at.size() / 3);
            own.mesh.triangleCount = own.mesh.vertexCount / 3;
            own.mesh.vertices = static_cast<float*>(kept(s.at));
            own.mesh.texcoords = static_cast<float*>(kept(s.uv));
            own.mesh.colors = static_cast<unsigned char*>(kept(s.colour));
            UploadMesh(&own.mesh, false);
            own.material = LoadMaterialDefault();
            own.always = s.always;
            own.windows = s.windows;
            own.each = s.each;
            own.nearer = s.nearer;
            own.plain = s.plain;
            own.lit = s.lit;
        }
        if (!own.mesh.vertexCount) continue;
        if (!begun) {
            begun = true;
            rlDrawRenderBatchActive();
            rlDisableDepthMask();
            BeginBlendMode(BLEND_ADDITIVE);
        }
        // (Inside a building with rooms the whole picture is lit instead, people and all: their lit().)
        float shining = sky.lamps;
        if (own.model == world::tower::model)
            shining *= 1 - kristala::lit({{world::tower::site.x, tower.at.y, world::tower::site.z}, tower.yaw}, camera) / .8F;
#ifdef OUTLAND_POLICE_HQ
        if (own.model == police_hq::building) shining *= 1 - police_hq::lit(camera) / .8F;
#endif
#ifdef OUTLAND_TRANSPORTO
        if (own.model == transporto::building) {
            world::motor::Site depot{world::motor::Kind::Depot, {}, tower.at, tower.yaw};
            depot.origin = depot.to_world({0, 0, 4.5F});   // (its bounds' centre is 4.5 m in front of its own origin)
            shining *= 1 - transporto::lit(depot, camera) / .8F;
        }
#endif
        const auto level = static_cast<unsigned char>(255 * shining * std::clamp((range - away) / 30, 0.0F, 1.0F) * (1 - .3F * std::min(1.0F, away / 320)));
        if (!own.plain) own.material.maps[MATERIAL_MAP_DIFFUSE].texture = model->materials[model->meshMaterial[0]].maps[MATERIAL_MAP_DIFFUSE].texture;
        own.material.maps[MATERIAL_MAP_DIFFUSE].color = {level, level, level, 255};
        Matrix placed = MatrixMultiply(model->transform, MatrixRotateY(tower.yaw * DEG2RAD));
        // Far off the depth buffer can't tell the light from its wall: bring every point of it a little
        // nearer the eye. (Each its own way: inside a building the ceiling's comes down, the floor's up.)
        const float k = 1 - own.nearer;
        placed = MatrixMultiply(placed, MatrixTranslate(tower.at.x - camera.x, tower.at.y - camera.y, tower.at.z - camera.z));
        placed = MatrixMultiply(MatrixMultiply(placed, MatrixScale(k, k, k)), MatrixTranslate(camera.x, camera.y, camera.z));
        // Only as many of the windows as are lit at this hour.
        Mesh lit = own.mesh;
        lit.vertexCount = own.always + own.each * static_cast<int>(static_cast<float>(own.windows) * own.lit(sky.hour));
        lit.triangleCount = lit.vertexCount / 3;
        DrawMesh(lit, own.material, placed);
    }
    if (!begun) return;
    EndBlendMode();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
}
