#include "outland/game/vehicles/Cabin.hpp"
#ifdef OUTLAND_CAB_INTERIOR
#include "outland/game/vehicles/Interior.hpp"
#endif
#include "outland/game/vehicles/VehicleRenderer.hpp"
#ifdef OUTLAND_FISH_YARDS
#include "outland/world/fish_yards/FishYards.hpp"
#endif
#include "outland/world/VerdaLayout.hpp"
#include "outland/game/autos/Autos.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <functional>
#include <string>
#include <unordered_map>
#include <cmath>
#include <raymath.h>
#include <rlgl.h>
#ifdef OUTLAND_WATERFRONT
#include "outland/game/waterfront/Harbour.hpp"
#endif
namespace outland::game::vehicles {
namespace {
// A repaint: the body's own paint is the commonest vertex colour (the generators build bodies
// in one paint and a darker shade of it); every vertex of that hue takes the new colour at its
// own brightness. Glass, chrome, tyres and lamps keep theirs. A textured body is tinted instead.
// The body's paint is the colour covering the most surface (by area, not by vertex count: a
// detailed trim - window frames, a grille - has many small faces and would otherwise win).
std::uint32_t body_colour(const Mesh& mesh, float& area) {
    std::unordered_map<std::uint32_t, float> areas;
    const auto key = [&](int i) { const unsigned char* c = mesh.colors + i * 4;
        return static_cast<std::uint32_t>(c[0]) << 16 | static_cast<std::uint32_t>(c[1]) << 8 | static_cast<std::uint32_t>(c[2]); };
    const auto paintable = [&](int i) { const unsigned char* c = mesh.colors + i * 4;
        return c[0] + c[1] + c[2] >= 90 && c[3] >= 250; };   // skip near-black trim and glass
    const int triangles = mesh.indices ? mesh.triangleCount : mesh.vertexCount / 3;
    for (int t = 0; t < triangles; ++t) {
        int v[3];
        for (int k = 0; k < 3; ++k) v[k] = mesh.indices ? mesh.indices[t * 3 + k] : t * 3 + k;
        if (v[0] >= mesh.vertexCount || v[1] >= mesh.vertexCount || v[2] >= mesh.vertexCount) continue;
        const auto at = [&](int i) { return Vector3{mesh.vertices[i * 3], mesh.vertices[i * 3 + 1], mesh.vertices[i * 3 + 2]}; };
        const float a = Vector3Length(Vector3CrossProduct(Vector3Subtract(at(v[1]), at(v[0])), Vector3Subtract(at(v[2]), at(v[0])))) * .5F;
        for (int k = 0; k < 3; ++k) if (paintable(v[k])) areas[key(v[k])] += a / 3;
    }
    std::uint32_t top = 0;
    area = 0;
    for (const auto& [colour, covered] : areas) if (covered > area) { area = covered; top = colour; }
    return top;
}
bool repaint(Model& model, Color paint) {
    bool coloured = false;
    for (int m = 0; m < model.meshCount; ++m) {
        auto& mesh = model.meshes[m];
        if (!mesh.colors || !mesh.vertices || mesh.vertexCount <= 0) continue;
        coloured = true;
        float best = 0;
        const std::uint32_t top = body_colour(mesh, best);
        if (best <= 0) continue;
        const float pr = static_cast<float>(top >> 16 & 255), pg = static_cast<float>(top >> 8 & 255), pb = static_cast<float>(top & 255);
        const float plen = std::sqrt(pr * pr + pg * pg + pb * pb);
        for (int i = 0; i < mesh.vertexCount; ++i) {
            unsigned char* c = mesh.colors + i * 4;
            const float r = c[0], g = c[1], b = c[2], len = std::sqrt(r * r + g * g + b * b);
            if (len < 1 || c[3] < 250) continue;
            const float along = (r * pr + g * pg + b * pb) / (len * plen), shade = len / plen;
            if (along < .995F || shade < .45F || shade > 1.25F) continue;
            c[0] = static_cast<unsigned char>(std::clamp(paint.r * shade, 0.0F, 255.0F));
            c[1] = static_cast<unsigned char>(std::clamp(paint.g * shade, 0.0F, 255.0F));
            c[2] = static_cast<unsigned char>(std::clamp(paint.b * shade, 0.0F, 255.0F));
        }
        if (mesh.vboId && mesh.vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR])
            UpdateMeshBuffer(mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR, mesh.colors, mesh.vertexCount * 4, 0);
    }
    if (!coloured)
        // A textured body: the same, on the texture's pixels (the paint is its commonest colour).
        for (int k = 0; k < model.materialCount; ++k) {
            auto& map = model.materials[k].maps[MATERIAL_MAP_DIFFUSE];
            if (map.texture.id == 0 || map.texture.id == rlGetTextureIdDefault()) { map.color = paint; continue; }
            Image image = LoadImageFromTexture(map.texture);
            if (!image.data) { map.color = paint; continue; }
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            auto* px = static_cast<unsigned char*>(image.data);
            const int count = image.width * image.height;
            std::unordered_map<std::uint32_t, int> counts;
            for (int i = 0; i < count; ++i) {
                const unsigned char* c = px + i * 4;
                if (c[0] + c[1] + c[2] < 90) continue;
                ++counts[static_cast<std::uint32_t>(c[0] >> 3) << 10 | static_cast<std::uint32_t>(c[1] >> 3) << 5 | static_cast<std::uint32_t>(c[2] >> 3)];
            }
            std::uint32_t top = 0;
            int best = 0;
            for (const auto& [key, n] : counts) if (n > best) { best = n; top = key; }
            if (best > 0) {
                const float pr = static_cast<float>((top >> 10 & 31) * 8 + 4), pg = static_cast<float>((top >> 5 & 31) * 8 + 4), pb = static_cast<float>((top & 31) * 8 + 4);
                const float plen = std::sqrt(pr * pr + pg * pg + pb * pb);
                for (int i = 0; i < count; ++i) {
                    unsigned char* c = px + i * 4;
                    const float r = c[0], g = c[1], b = c[2], len = std::sqrt(r * r + g * g + b * b);
                    if (len < 1) continue;
                    const float along = (r * pr + g * pg + b * pb) / (len * plen), shade = len / plen;
                    if (along < .985F || shade < .4F || shade > 1.3F) continue;
                    c[0] = static_cast<unsigned char>(std::clamp(paint.r * shade, 0.0F, 255.0F));
                    c[1] = static_cast<unsigned char>(std::clamp(paint.g * shade, 0.0F, 255.0F));
                    c[2] = static_cast<unsigned char>(std::clamp(paint.b * shade, 0.0F, 255.0F));
                }
                const Texture2D fresh = LoadTextureFromImage(image);
                if (fresh.id != 0) { UnloadTexture(map.texture); map.texture = fresh; }
            }
            UnloadImage(image);
        }
    return true;
}
// A front bumper on the car's nose (local metres, before scale): a steel push bar, or a chrome
// bull bar up over the lamps.
void draw_bumper(int kind, const VehicleDefinition& d) {
    if (kind <= 0) return;
    const float z = d.front_z + .18F, w = d.width * .82F;
    const Color steel{34, 34, 36, 255}, chrome{196, 198, 202, 255};
    const Color c = kind == 1 ? steel : chrome;
    const float low = d.height * .2F, high = kind == 1 ? d.height * .38F : d.height * .55F;
    DrawCube({0, low, z}, w, .1F, .1F, c);
    DrawCube({0, high, z}, w * (kind == 1 ? .7F : .9F), .09F, .09F, c);
    for (const float x : {-w * .32F, w * .32F}) DrawCube({x, (low + high) * .5F, z}, .08F, high - low, .08F, c);
    if (kind == 2) {
        for (const float x : {-w * .5F, w * .5F}) DrawCube({x, (low + high) * .5F, z - .05F}, .07F, high - low, .07F, c);
        DrawCube({0, low - .06F, z + .05F}, w * .5F, .12F, .12F, c);
    }
}
// A spoiler on the boot (local metres, before scale): a ducktail lip, or a race wing on uprights.
void draw_spoiler(int kind, const VehicleDefinition& d, Color c) {
    if (kind <= 0) return;
    const float z = -d.length * .5F + .32F, deck = d.height * .66F, w = d.width * .86F;
    if (kind == 1) {
        DrawCube({0, deck + .05F, z}, w, .07F, .3F, c);
        DrawCube({0, deck + .12F, z - .12F}, w, .08F, .08F, c);
        return;
    }
    const Color dark{28, 28, 32, 255};
    for (const float x : {-w * .36F, w * .36F}) DrawCube({x, deck + .17F, z}, .06F, .34F, .14F, dark);
    DrawCube({0, deck + .36F, z - .04F}, w * 1.04F, .05F, .36F, c);
    for (const float x : {-w * .53F, w * .53F}) DrawCube({x, deck + .3F, z - .04F}, .03F, .16F, .4F, c);
}
// Underglow: a pool of light on the road under the car and a bright strip under each sill.
void draw_glow(Color c, const VehicleDefinition& d) {
    if (c.a == 0) return;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCube({0, .03F, 0}, d.width * 1.25F, .01F, d.length * 1.05F, Color{c.r, c.g, c.b, 70});
    DrawCube({0, .035F, 0}, d.width * .9F, .01F, d.length * .8F, Color{c.r, c.g, c.b, 60});
    for (const float x : {-d.width * .42F, d.width * .42F}) DrawCube({x, .16F, 0}, .05F, .03F, d.length * .7F, c);
    EndBlendMode();
}
// A livery (game::autos::liveries) on a body whose shape `p` gives, in its model space.
// `number`: the race number (1-99) for the doors.
void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
    // Two triangles each way round (a decal is seen from whichever side the camera is on; the
    // batch draws later, so culling can't be switched off around it), with the face's normal.
    const Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
    rlCheckRenderBatchLimit(12);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(col.r, col.g, col.b, col.a);
    rlNormal3f(n.x, n.y, n.z);
    rlVertex3f(a.x, a.y, a.z); rlVertex3f(b.x, b.y, b.z); rlVertex3f(c.x, c.y, c.z);
    rlVertex3f(a.x, a.y, a.z); rlVertex3f(c.x, c.y, c.z); rlVertex3f(d.x, d.y, d.z);
    rlNormal3f(-n.x, -n.y, -n.z);
    rlVertex3f(a.x, a.y, a.z); rlVertex3f(c.x, c.y, c.z); rlVertex3f(b.x, b.y, b.z);
    rlVertex3f(a.x, a.y, a.z); rlVertex3f(d.x, d.y, d.z); rlVertex3f(c.x, c.y, c.z);
    rlEnd();
}
void draw_livery(int kind, const VehicleRenderer::Profile& p, Color ink, int number) {
    using Profile = VehicleRenderer::Profile;
    if (kind <= 0 || p.width <= 0) return;
    const Color other = ink.r > 128 ? Color{24, 24, 28, 255} : Color{240, 240, 236, 255};
    const float e = .012F, cx = p.cx;
    // Along the top, down one column: a band `half` wide either side of it.
    const auto strip = [&](std::size_t c, float half, Color col) {
        const float x = cx + Profile::columns[c] * p.width;
        for (int k = 0; k + 1 < Profile::slices; ++k) {
            const float t0 = p.top[c][static_cast<std::size_t>(k)], t1 = p.top[c][static_cast<std::size_t>(k + 1)];
            if (!std::isfinite(t0) || !std::isfinite(t1) || std::abs(t0 - t1) > .16F) continue;
            const float z0 = p.z[static_cast<std::size_t>(k)], z1 = p.z[static_cast<std::size_t>(k + 1)];
            quad({x - half, t0 + e, z0}, {x + half, t0 + e, z0}, {x + half, t1 + e, z1}, {x - half, t1 + e, z1}, col);
        }
    };
    // Down each side at the waist: rows (from `low` to `high` above it), cell colours by `paint`.
    const auto band = [&](float low, float high, const auto& paint) {
        for (const float s : {1.0F, -1.0F})
            for (int k = 0; k + 1 < Profile::slices; ++k) {
                const float x0 = p.side[static_cast<std::size_t>(k)], x1 = p.side[static_cast<std::size_t>(k + 1)];
                if (!std::isfinite(x0) || !std::isfinite(x1) || std::abs(x0 - x1) > .12F) continue;
                const float z0 = p.z[static_cast<std::size_t>(k)], z1 = p.z[static_cast<std::size_t>(k + 1)];
                const float a = cx + s * (x0 + e), b = cx + s * (x1 + e), y0 = p.waist + low, y1 = p.waist + high;
                quad({a, y0, z0}, {b, y0, z1}, {b, y1, z1}, {a, y1, z0}, paint(k));
            }
    };
    switch (kind) {
    case 1:   // racing stripes
        strip(1, p.width * .035F, ink);
        strip(3, p.width * .035F, ink);
        break;
    case 2:   // side stripe
        band(-.06F, .06F, [&](int) { return ink; });
        break;
    case 3: { // Verda stripes: green, white, green
        const Color green{18, 118, 58, 255}, white{240, 240, 236, 255};
        strip(0, p.width * .04F, green);
        strip(2, p.width * .05F, white);
        strip(4, p.width * .04F, green);
        break;
    }
    case 4:   // checker band: two rows of squares
        band(-.1F, 0, [&](int k) { return k % 2 ? ink : other; });
        band(0, .1F, [&](int k) { return k % 2 ? other : ink; });
        break;
    case 5: { // race number: a roundel on each door, the number on it in seven-segment strokes
        const int mid = Profile::slices / 2;
        const float side = p.side[static_cast<std::size_t>(mid)];
        if (!std::isfinite(side)) break;
        const float zc = p.z[static_cast<std::size_t>(mid)], yc = p.waist + .06F, r = std::clamp(p.height * .2F, .14F, .34F);
        static constexpr std::array<unsigned char, 10> segments{0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
        for (const float s : {1.0F, -1.0F}) {
            const float x = cx + s * (side + e);
            for (int i = 0; i < 20; ++i) {
                const float a0 = static_cast<float>(i) / 20 * 2 * PI, a1 = static_cast<float>(i + 1) / 20 * 2 * PI;
                rlCheckRenderBatchLimit(6);
                rlBegin(RL_TRIANGLES);
                rlColor4ub(other.r, other.g, other.b, 255);
                rlNormal3f(s, 0, 0);
                rlVertex3f(x, yc, zc);
                rlVertex3f(x, yc + std::sin(a0) * r, zc + std::cos(a0) * r);
                rlVertex3f(x, yc + std::sin(a1) * r, zc + std::cos(a1) * r);
                rlVertex3f(x, yc, zc);
                rlVertex3f(x, yc + std::sin(a1) * r, zc + std::cos(a1) * r);
                rlVertex3f(x, yc + std::sin(a0) * r, zc + std::cos(a0) * r);
                rlEnd();
            }
            // The digits, read the right way round from this side (its right is +z on the +x side:
            // the body faces +z, so seen from its right the nose is on the viewer's right).
            const float xd = cx + s * (side + e * 2), h = r * .56F, w = h * .55F, t = h * .14F;
            const auto stroke = [&](float u0, float v0, float u1, float v1) {   // (u right, v up, digit cell space)
                const float za = zc + s * u0, zb = zc + s * u1;
                quad({xd, yc + v0, za}, {xd, yc + v0, zb}, {xd, yc + v1, zb}, {xd, yc + v1, za}, ink);
            };
            const int digits[2]{number / 10, number % 10};
            const int count = number >= 10 ? 2 : 1;
            for (int d = 0; d < count; ++d) {
                const int digit = digits[count == 2 ? d : 1];
                const float u = (static_cast<float>(d) - (static_cast<float>(count) - 1) * .5F) * w * 1.45F;
                const unsigned char m = segments[static_cast<std::size_t>(digit)];
                const float l = u - w * .5F, rr = u + w * .5F, top = h * .5F, bottom = -h * .5F;
                if (m & 0x01) stroke(l, top - t, rr, top);
                if (m & 0x02) stroke(rr - t, 0, rr, top);
                if (m & 0x04) stroke(rr - t, bottom, rr, 0);
                if (m & 0x08) stroke(l, bottom, rr, bottom + t);
                if (m & 0x10) stroke(l, bottom, l + t, 0);
                if (m & 0x20) stroke(l, 0, l + t, top);
                if (m & 0x40) stroke(l, -t * .5F, rr, t * .5F);
            }
        }
        break;
    }
    default: break;
    }
}
}

VehicleRenderer::Profile VehicleRenderer::profile(const Model& body) {
    Profile p;
    const auto b = assets::transformed_model_bounds(body);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    p.width = b.max.x - b.min.x;
    p.height = b.max.y - b.min.y;
    p.waist = b.min.y + p.height * .4F;
    const float cx = (b.min.x + b.max.x) * .5F;
    const auto cast = [&](Vector3 from, Vector3 dir, bool up) {
        RayCollision best{};
        best.distance = 1e9F;
        for (int m = 0; m < body.meshCount; ++m) {
            const auto hit = GetRayCollisionMesh({from, dir}, body.meshes[m], body.transform);
            if (hit.hit && hit.distance < best.distance) best = hit;
        }
        if (best.distance >= 1e9F) return nan;
        const float facing = up ? std::abs(best.normal.y) : std::abs(best.normal.x);
        return facing > (up ? .72F : .6F) ? (up ? best.point.y : best.point.x - cx) : nan;
    };
    for (int k = 0; k < Profile::slices; ++k) {
        const float z = b.min.z + (static_cast<float>(k) + .5F) / Profile::slices * (b.max.z - b.min.z);
        p.z[static_cast<std::size_t>(k)] = z;
        for (std::size_t c = 0; c < Profile::columns.size(); ++c)
            p.top[c][static_cast<std::size_t>(k)] = cast({cx + Profile::columns[c] * p.width, b.max.y + 1, z}, {0, -1, 0}, true);
        p.side[static_cast<std::size_t>(k)] = cast({b.max.x + 1, p.waist, z}, {-1, 0, 0}, false);
    }
    // The factory paint (as a repaint finds it).
    float best = 0;
    for (int m = 0; m < body.meshCount; ++m) {
        const auto& mesh = body.meshes[m];
        if (!mesh.colors || !mesh.vertices) continue;
        float area = 0;
        const auto key = body_colour(mesh, area);
        if (area > best) { best = area; p.factory = {static_cast<unsigned char>(key >> 16), static_cast<unsigned char>(key >> 8), static_cast<unsigned char>(key), 255}; }
    }
    if (best == 0 && body.materialCount > 0) p.factory = body.materials[0].maps[MATERIAL_MAP_DIFFUSE].color;
    p.cx = cx;   // (the livery is drawn about the body's own centre line)
    return p;
}

void VehicleRenderer::draw_wakes(const VehicleSystem &system, const world::VerdaRegion &region, Vector3 camera) {
    // Each boat under way lays foam astern: a broadening, fading V of white on the water, and a
    // curl of white off her bow.
    constexpr float life = 5;
    const float now = system.sea_time();
    const float sea = world::layout::sea_level + .06F;
    for (const auto &v : system.vehicles()) {
        const auto *a = system.asset(region, v.id);
        const auto *d = a ? system.definition(*a) : nullptr;
        const auto *b = system.boat(v.id);
        if (!a || !d || !d->boat() || !b || Vector3DistanceSqr(a->position, camera) > 260 * 260) continue;
        const float scale = a->size.x / d->width;
        const float half = d->length * scale * .5F, beam = d->width * scale;
        auto &trail = wakes_[v.id];
        const Vector3 stern = VehicleSystem::world_point({0, 0, -half}, a->position, a->rotation_y);
        if (b->wake > .08F && (trail.empty() || Vector3DistanceSqr(trail.back().at, stern) > 1.2F * 1.2F))
            trail.push_back({stern, a->rotation_y, now, b->wake, beam});
        std::erase_if(trail, [&](const Foam &f) { const float age = std::fmod(now - f.born + 3600.0F, 3600.0F); return age > life; });
        // The V astern: each drop of foam a band across the track, wider and fainter as it ages.
        for (std::size_t i = 1; i < trail.size(); ++i) {
            const auto &f0 = trail[i - 1], &f1 = trail[i];
            const float age0 = std::fmod(now - f0.born + 3600.0F, 3600.0F), age1 = std::fmod(now - f1.born + 3600.0F, 3600.0F);
            const float w0 = f0.beam * .45F + age0 * .75F, w1 = f1.beam * .45F + age1 * .75F;
            const auto across = [](float yaw) { return Vector3{std::cos(yaw * DEG2RAD), 0, -std::sin(yaw * DEG2RAD)}; };
            const Vector3 s0 = across(f0.yaw), s1 = across(f1.yaw);
            const unsigned char k0 = static_cast<unsigned char>(95 * f0.strength * (1 - age0 / life)),
                                k1 = static_cast<unsigned char>(95 * f1.strength * (1 - age1 / life));
            for (const float side : {-1.0F, 1.0F}) {
                // Two arms: the outer edges of the V, each a strip of foam.
                const Vector3 a0{f0.at.x + s0.x * side * w0, sea, f0.at.z + s0.z * side * w0};
                const Vector3 b0{f0.at.x + s0.x * side * (w0 - .45F), sea, f0.at.z + s0.z * side * (w0 - .45F)};
                const Vector3 a1{f1.at.x + s1.x * side * w1, sea, f1.at.z + s1.z * side * w1};
                const Vector3 b1{f1.at.x + s1.x * side * (w1 - .45F), sea, f1.at.z + s1.z * side * (w1 - .45F)};
                const Color c0{240, 244, 246, k0}, c1{240, 244, 246, k1};
                (void)c1;
                DrawTriangle3D(a0, a1, b1, c0);
                DrawTriangle3D(a0, b1, a1, c0);
                DrawTriangle3D(a0, b1, b0, c0);
                DrawTriangle3D(a0, b0, b1, c0);
            }
            // The churned water down the middle, behind the screw or the oars.
            const Vector3 m0{f0.at.x, sea, f0.at.z}, m1{f1.at.x, sea, f1.at.z};
            const float c = .22F * f0.beam * (1 - age0 / life);
            const Vector3 l0 = Vector3Add(m0, Vector3Scale(s0, c)), r0 = Vector3Subtract(m0, Vector3Scale(s0, c));
            const Vector3 l1 = Vector3Add(m1, Vector3Scale(s1, c)), r1 = Vector3Subtract(m1, Vector3Scale(s1, c));
            const Color churn{226, 236, 240, static_cast<unsigned char>(k0 * .5F)};
            DrawTriangle3D(l0, l1, r1, churn); DrawTriangle3D(l0, r1, l1, churn);
            DrawTriangle3D(l0, r1, r0, churn); DrawTriangle3D(l0, r0, r1, churn);
        }
        // The bow wave: white curling back off either side of her stem.
        if (b->wake > .15F) {
            const Vector3 stem = VehicleSystem::world_point({0, 0, half * .92F}, a->position, a->rotation_y);
            const unsigned char k = static_cast<unsigned char>(200 * b->wake);
            for (const float side : {-1.0F, 1.0F}) {
                const Vector3 out = VehicleSystem::world_point({side * beam * (.55F + .35F * b->wake), 0, half * .35F}, a->position, a->rotation_y);
                const Vector3 in = VehicleSystem::world_point({side * beam * .45F, 0, half * .2F}, a->position, a->rotation_y);
                const Vector3 p0{stem.x, sea, stem.z}, p1{out.x, sea, out.z}, p2{in.x, sea, in.z};
                DrawTriangle3D(p0, p1, p2, Color{244, 248, 250, k});
                DrawTriangle3D(p0, p2, p1, Color{244, 248, 250, k});
            }
        }
    }
}

void VehicleRenderer::draw(const VehicleSystem &system, const world::VerdaRegion &region,
                           Vector3 camera) {
    draw_wakes(system, region, camera);
    for (const auto &v : system.vehicles()) {
        const auto *a = system.asset(region, v.id);
        const auto *d = a ? system.definition(*a) : nullptr;
        if (!a || !d || !a->vehicle.enabled || Vector3DistanceSqr(a->position, camera) > 300 * 300)
            continue;
        const int paint = a->vehicle.painted ? a->vehicle.mods[0] : -1;
        if (paint >= 0 && paint < static_cast<int>(painted_.size()) && !painted_[static_cast<std::size_t>(paint)])
            painted_[static_cast<std::size_t>(paint)] = std::make_unique<assets::ModelCache>(16);
#ifdef OUTLAND_WATERFRONT
        static const std::string skiff="assets/waterfront/active_skiff.glb";
        const bool rowing=d->rowed() && system.driver()==&v && std::abs(v.speed)>.1F && !a->vehicle.destroyed;
#ifdef OUTLAND_FISH_YARDS
        // La Fiŝkompanio's boats are in the company's colours.
        static const std::string company=world::fish_yards::trawler;
        const bool lent=a->vehicle.marker=="company_boat" && d->id=="boat_trawler";
        const auto& body_path=lent ? company : rowing ? skiff : d->body;
#else
        const auto& body_path=rowing ? skiff : d->body;
#endif
#else
        const auto& body_path=d->body;
#endif
        auto *body = paint >= 0 && paint < static_cast<int>(painted_.size())
            ? painted_[static_cast<std::size_t>(paint)]->load(body_path, [&](Model &model) {
                  return VehicleRegistry::normalize(model, d->length) && repaint(model, a->vehicle.paint);
              })
            : models_.load(body_path, [&](Model &model) { return VehicleRegistry::normalize(model, d->length); });
        if (!body)
            continue;
        const float scale = a->size.x / d->width;
        const bool donor = parts_donor(a->vehicle.marker);
        const Color tint = a->vehicle.destroyed ? Color{75, 65, 57, 255} : donor ? Color{176, 150, 128, 255} : WHITE;
        rlPushMatrix();
        rlTranslatef(a->position.x, a->position.y, a->position.z);
        rlRotatef(a->rotation_y, 0, 1, 0);
        rlRotatef(-v.pitch, 1, 0, 0);
        rlRotatef(v.roll + lean_degrees(*d, v.steering, v.speed), 0, 0, 1);
        // Bigger (or smaller) tyres lift (or drop) the body with them; the suspension sets it
        // lower or higher over the wheels.
        const float lift = (a->vehicle.wheel - 1) * d->wheel_radius * scale;
        const float ride = std::isfinite(a->vehicle.ride) ? a->vehicle.ride * scale : 0;
#ifdef OUTLAND_CAB_INTERIOR
        // The cab's interior, close enough to see into (not in a wreck, nor behind a limo's tint): drawn
        // before the body, whose window glass would otherwise hide it (as the drivers are, in Renderer).
        if (!a->vehicle.destroyed && a->vehicle.mods[9] < 2 && Vector3DistanceSqr(a->position, camera) < 35 * 35)
            if (const auto *cab = interior(*d)) DrawModelEx(*cab, {0, lift + ride, 0}, {0, 1, 0}, 0, {scale, scale, scale}, tint);
#endif
        DrawModelEx(*body, {0, d->body_offset * scale + lift + ride, 0}, {0, 1, 0}, 0, {scale, scale, scale},
                    tint);
#ifdef OUTLAND_WATERFRONT
        if(rowing) waterfront::oars(scale,waterfront::stroke(v.speed,static_cast<float>(GetTime())));
#endif
        if (const int livery = a->vehicle.mods[12]; livery > 0 && livery < static_cast<int>(autos::liveries.size()) && !a->vehicle.destroyed) {
            auto shape = profiles_.find(d->id);
            if (shape == profiles_.end())
                if (const auto *factory = models_.load(d->body, [&](Model &model) { return VehicleRegistry::normalize(model, d->length); }))
                    shape = profiles_.emplace(d->id, profile(*factory)).first;
            if (shape != profiles_.end()) {
                rlPushMatrix();
                rlTranslatef(0, d->body_offset * scale + lift + ride, 0);
                rlScalef(scale, scale, scale);
                const Color under = a->vehicle.painted ? a->vehicle.paint : shape->second.factory;
                draw_livery(livery, shape->second, autos::livery_ink(under), static_cast<int>(std::hash<std::string>{}(a->id) % 98) + 1);
                rlPopMatrix();
            }
        }
        if (a->vehicle.mods[3] > 0) {
            rlPushMatrix();
            rlTranslatef(0, lift + ride, 0);
            rlScalef(scale, scale, scale);
            draw_bumper(a->vehicle.mods[3], *d);
            rlPopMatrix();
        }
        if (a->vehicle.mods[8] > 0) {
            rlPushMatrix();
            rlTranslatef(0, lift + ride, 0);
            rlScalef(scale, scale, scale);
            draw_spoiler(a->vehicle.mods[8], *d, a->vehicle.painted ? a->vehicle.paint : Color{30, 30, 34, 255});
            rlPopMatrix();
        }
        if (const int glow = a->vehicle.mods[11]; glow > 0 && glow < static_cast<int>(autos::glows.size()) && !a->vehicle.destroyed) {
            rlPushMatrix();
            rlScalef(scale, scale, scale);
            draw_glow(autos::glows[static_cast<std::size_t>(glow)].color, *d);
            rlPopMatrix();
        }
        if (!d->wheel.empty()) {
            // Cached at a 1 m diameter (vehicles share wheel models) and sized per vehicle below.
            auto *wheel = models_.load(d->wheel, [&](Model &model) {
                const auto b = assets::transformed_model_bounds(model);
                const float diameter = b.max.y - b.min.y;
                if (diameter <= .0001F)
                    return false;
                model.transform = MatrixMultiply(model.transform, MatrixScale(1 / diameter, 1 / diameter, 1 / diameter));
                return true;
            });
            if (wheel) {
                Model centered = *wheel;
                centered.transform = MatrixMultiply(centered.transform, MatrixTranslate(0, -.5F, 0));
                const float wheel_scale = scale * d->wheel_radius * 2 * a->vehicle.wheel;
                const auto anchors = d->anchors();
                // Rims: the wheel tinted, with a hub disc of the rim's colour on its outer face.
                const int rim = std::clamp(a->vehicle.mods[10], 0, static_cast<int>(autos::rims.size()) - 1);
                const Color rim_color = autos::rims[static_cast<std::size_t>(rim)].color;
                for (std::size_t i = 0; i < 4; ++i) {
                    auto p = Vector3Scale(anchors[i], scale);
                    p.y += lift;
                    if (donor && a->vehicle.tires[i] <= 0) {
                        // Wheel gone: the axle rests on stacked cinder blocks.
                        const float h = d->wheel_radius * scale * 1.6F;
                        DrawCube({p.x, h * .5F, p.z}, .38F, h, .3F, Color{128, 126, 120, 255});
                        DrawCubeWires({p.x, h * .5F, p.z}, .38F, h, .3F, Color{90, 88, 84, 255});
                        continue;
                    }
                    rlPushMatrix();
                    rlTranslatef(p.x, p.y, p.z);
                    if (i < 2)
                        rlRotatef(v.steering, 0, 1, 0);
                    rlRotatef(v.wheel_angle, 1, 0, 0);
                    DrawModelEx(centered, {0, 0, 0}, {0, 1, 0}, 0, {wheel_scale, wheel_scale, wheel_scale},
                                a->vehicle.tires[i] > 0 ? tint : Color{65, 65, 65, 255});
                    if (rim > 0 && a->vehicle.tires[i] > 0) {
                        const float side = p.x >= 0 ? 1.0F : -1.0F, face = wheel_scale * .265F, r = wheel_scale * .3F;   // (the wheel is .52 wide a metre across)
                        DrawCylinderEx({side * face, 0, 0}, {side * (face + .02F), 0, 0}, r, r, 14, rim_color);
                        for (int spoke = 0; spoke < 5; ++spoke) {
                            const float a5 = static_cast<float>(spoke) * 72 * DEG2RAD;
                            DrawCube({side * (face + .025F), std::sin(a5) * r * .55F, std::cos(a5) * r * .55F}, .02F, r * .22F, r * .22F,
                                     Color{static_cast<unsigned char>(rim_color.r * .6F), static_cast<unsigned char>(rim_color.g * .6F),
                                           static_cast<unsigned char>(rim_color.b * .6F), 255});
                        }
                    }
                    rlPopMatrix();
                }
            }
        }
        rlPopMatrix();
    }
}
void VehicleRenderer::camera(Camera3D &camera, const VehicleSystem &system,
                             const world::VerdaRegion &region, float dt, float orbit, float pitch,
                             const combat::CombatWorld &collision, std::string_view follow) {
    const auto *v = system.driver();
    if (!v && !follow.empty())
        if (const int i = system.find(follow); i >= 0) v = &system.vehicles()[static_cast<std::size_t>(i)];
    const auto *a = v ? system.asset(region, v->id) : nullptr;
    const auto *d = a ? system.definition(*a) : nullptr;
    if (!v || !a || !d) {
        following_ = false;
        return;
    }
    const float scale = a->size.x / d->width, speed = std::abs(v->speed) / d->top_speed;
    if (cab_ && follow.empty() && system.driver()) {
        // From the driver's eyes: over the seat, a hand forward of it; the look controls turn the
        // head (orbit) and tip it (pitch). The body's own faces are back-facing from inside, so the
        // cab doesn't block the windscreen.
        const float yaw = (v->yaw + orbit) * DEG2RAD;
        const float look = std::clamp(-.06F + pitch * .45F, -.9F, .7F);
        Vector3 local=d->seat;
        local.z+=.35F;
        local.y+=.6F;
        if(!d->two_wheeled()) local.y=std::min(local.y,game::vehicles::cabin(*d).roof-.17F);
        local.y+=(a->vehicle.wheel-1)*d->wheel_radius;
        local=Vector3Transform(local,MatrixRotateZ(v->roll*DEG2RAD));
        local=Vector3Transform(local,MatrixRotateX(-v->pitch*DEG2RAD));
        const Vector3 eye=VehicleSystem::world_point(local,a->position,v->yaw,scale);
        camera.position = eye;
        camera.target = Vector3Add(eye, {std::sin(yaw) * std::cos(look) * 10, std::sin(look) * 10, std::cos(yaw) * std::cos(look) * 10});
        camera.up = {0, 1, 0};
        camera.fovy = fov_ + 4 + speed * 6;
        following_ = false;
        return;
    }
    // A big vehicle (a rig, a bus) is looked at from over its cab, a little ahead of its centre,
    // so the road in front stays in view; a trailer pushes the camera back and up over it.
    const float big = std::clamp((d->length - 6) / 4, 0.0F, 1.0F);
    const float heading = v->yaw * DEG2RAD;
    const auto target = Vector3Add(a->position, {std::sin(heading) * d->length * .3F * big * scale, (1.1F + big * 1.6F) * scale,
                                                 std::cos(heading) * d->length * .3F * big * scale});
    const float yaw = (v->yaw + orbit) * DEG2RAD;
    const float back = d->camera_distance + trailer_ * .8F + speed * 2, up = d->camera_height + trailer_ * .3F + pitch * 2;
    Vector3 desired{target.x - std::sin(yaw) * back * scale, target.y + up * scale, target.z - std::cos(yaw) * back * scale};
    const auto obstruction = collision.trace_segment(target, desired, false, false, false);
    if (obstruction.hit() && obstruction.kind != combat::HitKind::Vehicle &&
        obstruction.kind != combat::HitKind::VehicleWindow)
        desired = Vector3Lerp(target, desired, std::max(.15F, obstruction.fraction - .05F));
    const float t = 1 - std::exp(-dt * (7 + speed * 3));
    follow_position_ = following_ ? Vector3Lerp(follow_position_, desired, t) : desired;
    follow_target_ = following_ ? Vector3Lerp(follow_target_, target, t) : target;
    camera.position = follow_position_;
    camera.target = follow_target_;
    camera.up = {0, 1, 0};
    camera.fovy = fov_ + speed * 10;
    following_ = true;
}

VehicleRenderer::Interiors::~Interiors() {
    if (IsWindowReady()) for (auto &[id, model] : models) UnloadModel(model);
}

// One vehicle type's cab interior as one mesh: its boxes (unit cubes, each placed by its part's
// transform), lit by face, in vertex colours. An empty model for a type without one.
const Model *VehicleRenderer::interior(const VehicleDefinition &type) {
#ifdef OUTLAND_CAB_INTERIOR
    if (auto found = interiors_.models.find(type.id); found != interiors_.models.end())
        return found->second.meshCount > 0 ? &found->second : nullptr;
    Model model{};
    if (interior::fitted(type)) {
        const auto cab = cabin(type);
        const auto parts = interior::parts(type, cab, interior::measure(type, cab, interior::body_probe(type)));
        // A cube's six faces: the normal, then two axes across it.
        static constexpr float faces[6][9]{{1, 0, 0, 0, 1, 0, 0, 0, 1},  {-1, 0, 0, 0, 1, 0, 0, 0, -1}, {0, 1, 0, 0, 0, 1, 1, 0, 0},
                                           {0, -1, 0, 1, 0, 0, 0, 0, 1}, {0, 0, 1, 1, 0, 0, 0, 1, 0},   {0, 0, -1, 0, 1, 0, 1, 0, 0}};
        Mesh mesh{};
        mesh.vertexCount = static_cast<int>(parts.size()) * 36;
        mesh.triangleCount = static_cast<int>(parts.size()) * 12;
        mesh.vertices = static_cast<float *>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
        mesh.normals = static_cast<float *>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
        mesh.colors = static_cast<unsigned char *>(MemAlloc(mesh.vertexCount * 4));
        int k = 0;
        for (const auto &part : parts) {
            for (const auto &f : faces) {
                const Vector3 n{f[0], f[1], f[2]}, u{f[3], f[4], f[5]}, w{f[6], f[7], f[8]};
                // Faces turned to the sky are lighter, those beneath darker: a cab reads without lights.
                Vector3 world_n = Vector3Normalize(Vector3Subtract(Vector3Transform(n, part.transform), Vector3Transform({0, 0, 0}, part.transform)));
                const float light = .72F + .28F * world_n.y + .08F * std::abs(world_n.x);
                const auto shade = [&](unsigned char c) { return static_cast<unsigned char>(std::clamp(c * light, 0.0F, 255.0F)); };
                const Vector3 corner[4]{Vector3Scale(Vector3Add(n, Vector3Add(Vector3Negate(u), Vector3Negate(w))), .5F),
                                        Vector3Scale(Vector3Add(n, Vector3Add(u, Vector3Negate(w))), .5F),
                                        Vector3Scale(Vector3Add(n, Vector3Add(u, w)), .5F),
                                        Vector3Scale(Vector3Add(n, Vector3Add(Vector3Negate(u), w)), .5F)};
                for (const int i : {0, 1, 2, 0, 2, 3}) {
                    const Vector3 p = Vector3Transform(corner[i], part.transform);
                    mesh.vertices[k * 3] = p.x; mesh.vertices[k * 3 + 1] = p.y; mesh.vertices[k * 3 + 2] = p.z;
                    mesh.normals[k * 3] = world_n.x; mesh.normals[k * 3 + 1] = world_n.y; mesh.normals[k * 3 + 2] = world_n.z;
                    mesh.colors[k * 4] = shade(part.colour.r); mesh.colors[k * 4 + 1] = shade(part.colour.g);
                    mesh.colors[k * 4 + 2] = shade(part.colour.b); mesh.colors[k * 4 + 3] = 255;
                    ++k;
                }
            }
        }
        UploadMesh(&mesh, false);
        model = LoadModelFromMesh(mesh);
    }
    auto &stored = interiors_.models.emplace(type.id, model).first->second;
    return stored.meshCount > 0 ? &stored : nullptr;
#else
    (void)type;
    return nullptr;
#endif
}
} // namespace outland::game::vehicles
