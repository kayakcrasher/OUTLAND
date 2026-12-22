#include "outland/game/skyline/Glow.hpp"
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
constexpr float sheet = 512;
constexpr float bay_top = 100, floor_height = 48;
struct Area { float x0, y0, x1, y1; bool holds(float x, float y) const { return x > x0 && x < x1 && y > y0 && y < y1; } };
constexpr Area bays{0, 98, 512, 294}, street{0, 298, 256, 447}, badge{258, 299, 381, 422}, letters{0, 450, 256, 511}, lamp{128, 48, 192, 96};
// The windows painted as lit (stack, floor from the top, window): these are the last to go dark, so
// that the ones lit by day are lit by night.
constexpr std::array<std::array<int, 3>, 6> painted{{{0, 2, 2}, {1, 0, 3}, {1, 1, 0}, {2, 0, 3}, {2, 1, 3}, {2, 2, 2}}};

std::uint32_t mixed(std::uint32_t h) {
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
    return h;
}
struct Panel {
    std::array<Vector3, 4> at;
    std::array<Vector2, 4> uv;   // in the sheet's pixels
    Vector3 out;
    // The point of the panel that shows this point of the sheet. (Corners run 0-1 across and 1-2 up.)
    Vector3 shows(float x, float y) const {
        const float s = (x - uv[0].x) / (uv[1].x - uv[0].x), t = (y - uv[0].y) / (uv[3].y - uv[0].y);
        return Vector3Add(at[0], Vector3Add(Vector3Scale(Vector3Subtract(at[1], at[0]), s), Vector3Scale(Vector3Subtract(at[3], at[0]), t)));
    }
};
struct Window { std::array<Vector3, 4> at; Color top, bottom; std::uint32_t order; };

Color scaled(Color c, float k) { return {static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), 255}; }
void corner(Shine& out, Vector3 p, Vector2 uv, Color c) {
    out.at.insert(out.at.end(), {p.x, p.y, p.z});
    out.uv.insert(out.uv.end(), {uv.x / sheet, uv.y / sheet});
    out.colour.insert(out.colour.end(), {c.r, c.g, c.b, 255});
}
void quad(Shine& out, const std::array<Vector3, 4>& at, const std::array<Vector2, 4>& uv, Color bottom, Color top) {
    for (const std::size_t k : {0U, 1U, 2U, 0U, 2U, 3U}) corner(out, at[k], uv[k], k < 2 ? bottom : top);
}
// Plain light: the middle of the lamp's swatch.
constexpr std::array<Vector2, 4> plain{{{160, 72}, {160, 72}, {160, 72}, {160, 72}}};
// The part of a panel that shows an area of the sheet, a little in front of it.
std::array<Vector3, 4> part(const Panel& p, Area a) {
    // (Some stacks are mirrored: keep the corners' turn, or the light would face inwards.)
    if (p.uv[1].x < p.uv[0].x) std::swap(a.x0, a.x1);
    std::array<Vector3, 4> at{p.shows(a.x0, a.y1), p.shows(a.x1, a.y1), p.shows(a.x1, a.y0), p.shows(a.x0, a.y0)};
    for (auto& v : at) v = Vector3Add(v, Vector3Scale(p.out, .02F));
    return at;
}
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    std::vector<Window> windows;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        Vector2 middle{};
        for (std::size_t c = 0; c < 4; ++c) {
            const std::size_t v = k * 4 + c;
            p.at[c] = {corners[v * 3], corners[v * 3 + 1], corners[v * 3 + 2]};
            p.uv[c] = {uvs[v * 2] * sheet, uvs[v * 2 + 1] * sheet};
            middle = {middle.x + p.uv[c].x / 4, middle.y + p.uv[c].y / 4};
        }
        p.out = {normals[k * 12], normals[k * 12 + 1], normals[k * 12 + 2]};
        if (std::abs(p.out.y) > .5F || std::abs(p.uv[1].x - p.uv[0].x) < 1 || std::abs(p.uv[3].y - p.uv[0].y) < 1) continue;
        if (bays.holds(middle.x, middle.y)) {
            const int stack = static_cast<int>(middle.x / 128);
            const int floors = static_cast<int>(std::lround((p.uv[0].y - bay_top) / floor_height));
            for (int f = 0; f < floors; ++f) for (int i = 0; i < 4; ++i) {
                const float x = stack * 128.0F + 6 + 29 * i, y = bay_top + floor_height * f;
                Window w;
                w.at = part(p, {x + 1, y + 11, x + 26, y + 42});
                const auto seed = mixed(static_cast<std::uint32_t>(k * 97 + f * 13 + i + 1));
                const auto hue = mixed(seed + 5) % 100;
                const Color c = hue < 62 ? Color{255, 190, 104, 255} : hue < 88 ? Color{255, 220, 160, 255} : Color{188, 212, 226, 255};
                const float bright = .62F + .38F * static_cast<float>(mixed(seed + 9) % 100) / 100;
                w.top = scaled(c, bright);
                w.bottom = scaled(c, bright * .6F);
                w.order = seed | 0x80000000U;
                for (const auto& lit : painted) if (lit[0] == stack && lit[1] == f && lit[2] == i) w.order &= 0x7fffffffU;
                windows.push_back(w);
            }
        } else if (street.holds(middle.x, middle.y)) {
            // The lobby through its glass, dim enough to keep the frames and handles in sight.
            const bool doors = middle.x > 128;
            const float x = doors ? 128 : 0;
            const Color warm{255, 200, 124, 255};
            quad(out, part(p, {x + 7, 345, x + 121, doors ? 429.0F : 417.0F}), plain, scaled(warm, .42F), scaled(warm, .3F));
        } else if (badge.holds(middle.x, middle.y) || letters.holds(middle.x, middle.y) || lamp.holds(middle.x, middle.y)) {
            // As they are painted.
            auto at = p.at;
            for (auto& v : at) v = Vector3Add(v, Vector3Scale(p.out, .02F));
            const Color c = badge.holds(middle.x, middle.y) ? Color{190, 190, 178, 255} : WHITE;
            quad(out, at, p.uv, c, c);
        }
    }
    out.always = static_cast<int>(out.at.size() / 3);
    std::sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.order < b.order; });
    for (const auto& w : windows) quad(out, w.at, plain, w.bottom, w.top);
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
    if (mesh_.vertexCount) UnloadMesh(mesh_);
    if (material_.maps) MemFree(material_.maps);   // (its texture is the model's, its shader raylib's)
}

void TowerGlow::rebuild(const world::VerdaRegion& region) {
    towers_.clear();
    for (const auto& town : region.settlements()) for (const auto& a : town.assets)
        if (world::skyline::model(a.model_path)) towers_.push_back({a.position, a.rotation_y, a.size});
}

void TowerGlow::draw(Vector3 camera, const engine::ViewFrustum& view, const world::sky::SkyState& sky, float reach, const Models& models) {
    if (sky.lamps < .01F || towers_.empty()) return;
    const float range = 320 * std::clamp(reach, 1.0F, 3.0F);
    static const std::string path = "assets/skyline/glass_blue_tower.glb";
    bool begun = false;
    for (const auto& tower : towers_) {
        const float away = Vector3Distance(tower.at, camera);
        if (away > range || !view.sphere({tower.at.x, tower.at.y + tower.size.y * .5F, tower.at.z}, Vector3Length(tower.size) * .5F + 1)) continue;
        Model* model = models(path);
        if (!model || model->meshCount < 1) return;   // (not loaded yet: no windows without their wall)
        if (!tried_) {
            tried_ = true;
            const Mesh& m = model->meshes[0];
            if (!m.vertices || !m.texcoords || !m.normals) return;
            const auto n = static_cast<std::size_t>(m.vertexCount);
            const Shine s = shine({m.vertices, n * 3}, {m.texcoords, n * 2}, {m.normals, n * 3});
            if (s.at.empty()) return;
            const auto kept = [](const auto& v) {
                const auto bytes = v.size() * sizeof(v[0]);
                void* p = MemAlloc(static_cast<unsigned int>(bytes));
                std::memcpy(p, v.data(), bytes);
                return p;
            };
            mesh_.vertexCount = static_cast<int>(s.at.size() / 3);
            mesh_.triangleCount = mesh_.vertexCount / 3;
            mesh_.vertices = static_cast<float*>(kept(s.at));
            mesh_.texcoords = static_cast<float*>(kept(s.uv));
            mesh_.colors = static_cast<unsigned char*>(kept(s.colour));
            UploadMesh(&mesh_, false);
            material_ = LoadMaterialDefault();
            always_ = s.always;
            windows_ = s.windows;
        }
        if (!mesh_.vertexCount) return;
        if (!begun) {
            begun = true;
            rlDrawRenderBatchActive();
            rlDisableDepthMask();
            BeginBlendMode(BLEND_ADDITIVE);
        }
        const auto level = static_cast<unsigned char>(255 * sky.lamps * std::clamp((range - away) / 30, 0.0F, 1.0F) * (1 - .3F * std::min(1.0F, away / 320)));
        material_.maps[MATERIAL_MAP_DIFFUSE].texture = model->materials[model->meshMaterial[0]].maps[MATERIAL_MAP_DIFFUSE].texture;
        material_.maps[MATERIAL_MAP_DIFFUSE].color = {level, level, level, 255};
        // Far off the depth buffer can't tell the light from its wall: bring it a little nearer the eye.
        const Vector3 nearer = Vector3Scale(Vector3Subtract(camera, tower.at), .0007F);
        Matrix placed = MatrixMultiply(model->transform, MatrixRotateY(tower.yaw * DEG2RAD));
        placed = MatrixMultiply(placed, MatrixTranslate(tower.at.x + nearer.x, tower.at.y + nearer.y, tower.at.z + nearer.z));
        // Only as many of the windows as are lit at this hour.
        Mesh lit = mesh_;
        lit.vertexCount = always_ + 6 * static_cast<int>(static_cast<float>(windows_) * offices_lit(sky.hour));
        lit.triangleCount = lit.vertexCount / 3;
        DrawMesh(lit, material_, placed);
    }
    if (!begun) return;
    EndBlendMode();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
}
