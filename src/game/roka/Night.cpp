#include "outland/game/roka/Night.hpp"
#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/roka/Park.hpp"
#include "outland/world/roka/Works.hpp"
#ifdef OUTLAND_FLATS
#include "outland/world/flats/Flats.hpp"
#endif
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace outland::game::roka {
namespace {
constexpr Vector3 warm{1.0F, .74F, .44F}, bulb{1.0F, .84F, .62F}, sodium{1.0F, .62F, .26F}, cool{.74F, .86F, 1.0F},
    ember{1.0F, .42F, .12F}, tube{.86F, .97F, .92F};

// A lamp on, in or by a model, in the model's own coordinates (front -Z, base at y = 0).
struct Fitting {
    std::string_view model;   // how the model's path ends
    Vector3 at, aim;          // where, and the point a spot is turned on (the same point: a bare bulb)
    float range, half_angle, strength;
    Vector3 colour;
    Hours hours;
    bool indoors;
};
#define POINT(x, y, z) {x, y, z}, {x, y, z}
constexpr Fitting fittings[]{
    // The melting shop: lamps on its piers and gables, its hearths, high bays inside.
    {"/steelworks.glb", POINT(-5, 5.4F, -13.2F), 12, 0, 1.5F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(5, 5.4F, -13.2F), 12, 0, 1.5F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(-15.7F, 5.4F, -13.2F), 12, 0, 1.4F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(15.7F, 5.4F, -13.2F), 12, 0, 1.4F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(-22.8F, 7.2F, 0), 13, 0, 1.4F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(22.8F, 7.2F, 0), 13, 0, 1.4F, sodium, Hours::Night, false},
    {"/steelworks.glb", POINT(16.7F, 4.4F, 13.0F), 10, 0, 1.2F, sodium, Hours::Night, false},
    {"/steelworks.glb", {-10.3F, 11.2F, -13.2F}, {-12, 0, -27}, 36, 52, 3.2F, bulb, Hours::Night, false},   // floods over the yard
    {"/steelworks.glb", {10.3F, 11.2F, -13.2F}, {12, 0, -27}, 36, 52, 3.2F, bulb, Hours::Night, false},
    {"/steelworks.glb", POINT(-12, 2.2F, 4.4F), 18, 0, 1.7F, ember, Hours::Fire, true},
    {"/steelworks.glb", POINT(0, 2.2F, 4.4F), 18, 0, 1.7F, ember, Hours::Fire, true},
    {"/steelworks.glb", POINT(6, 9.4F, -4), 26, 0, 1.3F, bulb, Hours::Night, true},
    // The furnace: two floods up its front, lamps on the stair and the platform, the tap hole.
    {"/blast_furnace.glb", {-7, .7F, -12.4F}, {0, 15, -2}, 42, 34, 3.4F, cool, Hours::Night, false},
    {"/blast_furnace.glb", {10.6F, .7F, -12.4F}, {3, 15, -2}, 42, 34, 3.4F, cool, Hours::Night, false},
    {"/blast_furnace.glb", POINT(1, 1.4F, -5.8F), 10, 0, 2.0F, ember, Hours::Fire, false},
    {"/blast_furnace.glb", POINT(9.8F, 7.8F, 2.2F), 9, 0, 1.2F, bulb, Hours::Night, false},
    {"/blast_furnace.glb", POINT(9.8F, 17.8F, 2.2F), 9, 0, 1.2F, bulb, Hours::Night, false},
    {"/blast_furnace.glb", POINT(1, 28.4F, -4.6F), 13, 0, 1.5F, bulb, Hours::Night, false},
    // The chimneys, lit from their feet.
    {"/smokestack.glb", {3.4F, .6F, -4.6F}, {0, 24, 0}, 56, 24, 9, warm, Hours::Night, false},
    {"/smokestack.glb", {-3.4F, .6F, 3.6F}, {0, 24, 0}, 56, 24, 9, warm, Hours::Night, false},
    // The machine works.
    {"/machine_works.glb", POINT(-8, 5.5F, -13.1F), 12, 0, 1.5F, warm, Hours::Night, false},
    {"/machine_works.glb", POINT(8, 5.5F, -13.1F), 12, 0, 1.5F, warm, Hours::Night, false},
    {"/machine_works.glb", POINT(-23.6F, 5.5F, -13.1F), 11, 0, 1.3F, warm, Hours::Night, false},
    {"/machine_works.glb", POINT(23.6F, 5.5F, -13.1F), 11, 0, 1.3F, warm, Hours::Night, false},
    {"/machine_works.glb", {-12, 7.2F, -13.0F}, {-13, 0, -24}, 32, 54, 2.8F, bulb, Hours::Night, false},
    {"/machine_works.glb", {12, 7.2F, -13.0F}, {13, 0, -24}, 32, 54, 2.8F, bulb, Hours::Night, false},
    {"/machine_works.glb", POINT(-16, 5.2F, .5F), 15, 0, 1.0F, tube, Hours::Shop, true},
    {"/machine_works.glb", POINT(-3, 5.2F, .5F), 15, 0, 1.0F, tube, Hours::Shop, true},
    {"/machine_works.glb", POINT(9, 5.2F, .5F), 15, 0, 1.0F, tube, Hours::Shop, true},
    {"/machine_works.glb", POINT(19, 2.7F, 7), 7, 0, 1.0F, bulb, Hours::Night, true},
    // The warehouse: bulkhead lamps under the canopy, high bays over the aisles.
    {"/warehouse.glb", POINT(-12.6F, 4.5F, -11.4F), 11, 0, 1.4F, warm, Hours::Night, false},
    {"/warehouse.glb", POINT(0, 4.5F, -11.4F), 11, 0, 1.4F, warm, Hours::Night, false},
    {"/warehouse.glb", POINT(12.6F, 4.5F, -11.4F), 11, 0, 1.4F, warm, Hours::Night, false},
    {"/warehouse.glb", POINT(-23.4F, 8.6F, 0), 10, 0, .8F, bulb, Hours::Night, false},   // on the painted name
    {"/warehouse.glb", POINT(23.4F, 8.6F, 0), 10, 0, .8F, bulb, Hours::Night, false},
    {"/warehouse.glb", POINT(-12.6F, 7.2F, 1), 14, 0, 1.2F, tube, Hours::Night, true},
    {"/warehouse.glb", POINT(0, 7.2F, 1), 14, 0, 1.2F, tube, Hours::Night, true},
    {"/warehouse.glb", POINT(12.6F, 7.2F, 1), 14, 0, 1.2F, tube, Hours::Night, true},
    {"/water_tower.glb", {5.6F, .5F, -5.6F}, {0, 20, 0}, 34, 20, 4.0F, bulb, Hours::Night, false},
    {"/water_tower.glb", {-5.6F, .5F, 5.6F}, {0, 20, 0}, 34, 20, 4.0F, bulb, Hours::Night, false},
    {"/works_gate.glb", POINT(-7.6F, 5.4F, -2.0F), 9, 0, 1.4F, warm, Hours::Night, false},
    {"/works_gate.glb", POINT(7.6F, 5.4F, -2.0F), 9, 0, 1.4F, warm, Hours::Night, false},
    {"/works_gate.glb", POINT(-7.6F, 5.4F, 2.0F), 9, 0, 1.4F, warm, Hours::Night, false},
    {"/works_gate.glb", POINT(7.6F, 5.4F, 2.0F), 9, 0, 1.4F, warm, Hours::Night, false},
    {"/stock_crane.glb", {0, 10.4F, 0}, {0, 0, 0}, 20, 55, 1.8F, sodium, Hours::Night, false},
    {"/workers_monument.glb", {-4.4F, .7F, -4.4F}, {0, 6.4F, 0}, 16, 28, 2.6F, bulb, Hours::Night, false},
    {"/workers_monument.glb", {4.4F, .7F, 4.4F}, {0, 6.4F, 0}, 16, 28, 2.6F, bulb, Hours::Night, false},
    {"/workers_monument.glb", {4.4F, .7F, -4.4F}, {0, 6.4F, 0}, 16, 28, 1.6F, warm, Hours::Night, false},
    // The ballpark's floods, two to a mast: over the infield from behind the plate, over the outfield
    // from the corners. (The kit's model: 6 m back of the park's own frame, and 30 cm down.)
    {"/ballpark_4.glb", {-50, 18, -44}, {8, 0, -14}, 160, 31, 16, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {50, 18, -44}, {-8, 0, -14}, 160, 31, 16, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {-50, 18, -44}, {-14, 0, 26}, 160, 31, 16, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {50, 18, -44}, {14, 0, 26}, 160, 31, 16, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {-62, 18, 42}, {0, 0, 34}, 160, 34, 13, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {62, 18, 42}, {0, 0, 34}, 160, 34, 13, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {-62, 18, 42}, {4, 0, -20}, 160, 30, 17, cool, Hours::Shop, false},
    {"/ballpark_4.glb", {62, 18, 42}, {-4, 0, -20}, 160, 30, 17, cool, Hours::Shop, false},
    // Its front: up the towers, over the way in, along the wing. The terraces, the boiler house.
    {"/park_front.glb", {-6.15F, .5F, -5}, {-6.15F, 8, -1.5F}, 22, 34, 3.0F, bulb, Hours::Night, false},
    {"/park_front.glb", {6.15F, .5F, -5}, {6.15F, 8, -1.5F}, 22, 34, 3.0F, bulb, Hours::Night, false},
    {"/park_front.glb", POINT(0, 5.5F, -.9F), 10, 0, 1.3F, warm, Hours::Night, false},
    {"/park_front.glb", POINT(-12.7F, 6.0F, -.7F), 10, 0, 1.2F, warm, Hours::Night, false},
    {"/park_front.glb", POINT(12.7F, 6.0F, -.7F), 10, 0, 1.2F, warm, Hours::Night, false},
    {"/park_front.glb", POINT(-22.1F, 6.0F, -.7F), 10, 0, 1.2F, warm, Hours::Night, false},
    {"/park_front.glb", POINT(22.1F, 6.0F, -.7F), 10, 0, 1.2F, warm, Hours::Night, false},
    {"/park_terrace.glb", POINT(-11.5F, 5.7F, .6F), 11, 0, 1.0F, bulb, Hours::Shop, true},
    {"/park_terrace.glb", POINT(0, 5.7F, .6F), 11, 0, 1.0F, bulb, Hours::Shop, true},
    {"/park_terrace.glb", POINT(11.5F, 5.7F, .6F), 11, 0, 1.0F, bulb, Hours::Shop, true},
    {"/park_boiler.glb", {-13.2F, .6F, -4.2F}, {-14.6F, 15, 0}, 34, 22, 4.5F, warm, Hours::Night, false},
    {"/park_boiler.glb", {13.2F, .6F, -4.2F}, {14.6F, 15, 0}, 34, 22, 4.5F, warm, Hours::Night, false},
    {"/park_boiler.glb", POINT(-6.6F, 3.9F, -1.9F), 9, 0, 1.1F, warm, Hours::Night, false},
    {"/park_boiler.glb", POINT(6.6F, 3.9F, -1.9F), 9, 0, 1.1F, warm, Hours::Night, false},
    {"/park_boiler.glb", {-4.6F, 12.8F, -4}, {-3, 13.2F, -.7F}, 14, 55, 1.6F, bulb, Hours::Shop, false},
    {"/park_boiler.glb", {4.6F, 12.8F, -4}, {3, 13.2F, -.7F}, 14, 55, 1.6F, bulb, Hours::Shop, false},
    {"/park_batter.glb", {-1.9F, .5F, -2.6F}, {0, 3.4F, 0}, 10, 32, 1.9F, bulb, Hours::Night, false},
    {"/park_batter.glb", {1.9F, .5F, -2.6F}, {0, 3.4F, 0}, 10, 32, 1.4F, warm, Hours::Night, false},
    {"/park_ladle.glb", {-1.2F, .5F, -2.7F}, {0, 1.8F, 0}, 8, 38, 1.6F, bulb, Hours::Night, false},
    // The town's own: the flats' front doors, the hall and the church from below, lit rooms.
    {"flat_square_", POINT(-9.3F, 3.6F, 0), 9, 0, 1.3F, warm, Hours::Night, false},
    {"/town_hall.glb", {-7.5F, .5F, -11.5F}, {-6, 6, -7}, 20, 42, 2.2F, bulb, Hours::Night, false},
    {"/town_hall.glb", {7.5F, .5F, -11.5F}, {6, 6, -7}, 20, 42, 2.2F, bulb, Hours::Night, false},
    {"/town_hall.glb", POINT(0, 3.4F, 0), 11, 0, 1.1F, bulb, Hours::Shop, true},
    {"/church_baptist.glb", {-3.6F, .5F, -13.5F}, {-1, 8, -9}, 24, 34, 2.0F, warm, Hours::Night, false},
    {"/church_baptist.glb", {3.6F, .5F, -13.5F}, {1, 8, -9}, 24, 34, 2.0F, warm, Hours::Night, false},
    {"/police_station.glb", POINT(-5, 2.7F, 0), 10, 0, 1.1F, tube, Hours::Night, true},
    {"/police_station.glb", POINT(1, 2.7F, 0), 9, 0, 1.1F, tube, Hours::Night, true},
    {"/police_station.glb", POINT(-3, 6.0F, 0), 10, 0, 1.0F, tube, Hours::Night, true},
    {"/clinic.glb", POINT(0, 2.8F, -1), 11, 0, 1.1F, tube, Hours::Night, true},
    {"/clinic.glb", POINT(0, 2.6F, -8.2F), 9, 0, 1.1F, tube, Hours::Night, false},
    {"/supermarket.glb", POINT(-10, 4.4F, 0), 15, 0, 1.2F, tube, Hours::Shop, true},
    {"/supermarket.glb", POINT(2, 4.4F, 0), 15, 0, 1.2F, tube, Hours::Shop, true},
};
#undef POINT

std::uint32_t mix(std::uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); }
float share(std::uint32_t x) { return static_cast<float>(mix(x) & 0xFFFFFF) / static_cast<float>(0x1000000); }

Vector3 out_of(const Lit& b, Vector3 p) {
    const float a = b.yaw * DEG2RAD, c = std::cos(a), s = std::sin(a);
    return {b.at.x + p.x * c + p.z * s, b.at.y + p.y, b.at.z - p.x * s + p.z * c};
}
Vector3 turn_in(const Lit& b, Vector3 d) {
    const float a = b.yaw * DEG2RAD, c = std::cos(a), s = std::sin(a);
    return {d.x * c - d.z * s, d.y, d.x * s + d.z * c};
}
Vector3 into(const Lit& b, Vector3 p) { return turn_in(b, Vector3Subtract(p, b.at)); }

// The light on the nearest of the building's own box to a lamp: what it can do there at best. None
// if that is a side the eye is not on - so a lamp only ever comes or goes out of sight.
float reach(const Lit& b, const Lamp& lamp, Vector3 eye) {
    const Vector3 p = into(b, lamp.at);
    if (b.ground) {
        if (lamp.cone > 0 && lamp.aim.y > 0) return 0;   // turned up, away from it
    } else if (lamp.indoors < 0) {
        const Vector3 e = into(b, eye);
        const float hx = b.size.x * .5F - 2.5F, hz = b.size.z * .5F - 2.5F;   // (the walls stand in from the model's eaves and steps)
        const bool by_x = std::abs(p.x) > hx, by_z = std::abs(p.z) > hz;
        const bool sees_x = p.x > 0 ? e.x > hx : e.x < -hx, sees_z = p.z > 0 ? e.z > hz : e.z < -hz;
        if ((by_x || by_z) && !(by_x && sees_x) && !(by_z && sees_z)) return 0;
        if (lamp.cone > 0) {   // a flood on its wall, turned out over the yard
            const Vector3 way = turn_in(b, lamp.aim);
            if (way.x * -p.x + way.y * (b.size.y * .5F - p.y) + way.z * -p.z <= 0) return 0;
        }
    }
    const float dx = std::max(0.0F, std::abs(p.x) - b.size.x * .5F), dz = std::max(0.0F, std::abs(p.z) - b.size.z * .5F);
    const float dy = std::max({0.0F, -p.y, p.y - b.size.y}), d = std::sqrt(dx * dx + dy * dy + dz * dz);
    const float near = std::max(0.0F, 1 - d / lamp.range);
    return near * near * (lamp.colour.x + lamp.colour.y + lamp.colour.z);
}

constexpr const char* vertex = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec3 vertexNormal;
uniform mat4 mvp;
uniform vec3 modelOffset;
OUT vec2 fragTexCoord;
OUT vec3 fragAt;
OUT vec3 fragNormal;
OUT float fragHaze;
void main() {
    fragTexCoord = vertexTexCoord;
    fragAt = vertexPosition + modelOffset;
    fragNormal = vertexNormal;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    // The world's haze (WorldShading.cpp) takes the same share of this light.
    fragHaze = 1.0 - clamp((gl_Position.w - 90.0) / 610.0, 0.0, 1.0) * 0.72;
    // Over its own first drawing: a hair nearer in depth, nothing up close and enough far off.
    gl_Position.z -= 2.0e-6 * gl_Position.w;
}
)";
constexpr const char* fragment = R"(
IN vec2 fragTexCoord;
IN vec3 fragAt;
IN vec3 fragNormal;
IN float fragHaze;
uniform sampler2D texture0;
uniform vec4 lampAt[8];       // where, and how far it reaches
uniform vec4 lampColour[8];   // its light, and the cosine of a spot's half angle (0: a bare bulb)
uniform vec3 lampAim[8];
uniform vec4 windows;         // the share of homes lit, how bright, the building's own number; 0: no such windows
float chance(vec3 k) { return fract(sin(dot(k, vec3(12.9898, 78.233, 37.719))) * 4375.5453); }
void main() {
    vec3 n = normalize(fragNormal);
    vec3 texel = TEXTURE(texture0, fragTexCoord).rgb;
    vec3 light = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        vec3 to = lampAt[i].xyz - fragAt;
        float d = length(to);
        float near = max(0.0, 1.0 - d / lampAt[i].w);
        to /= max(d, 0.05);
        // (Rough brick and concrete turn light a little past the edge.)
        float facing = max(0.0, dot(n, to) * 0.92 + 0.08);
        float cone = lampColour[i].w <= 0.0 ? 1.0 : smoothstep(lampColour[i].w, mix(lampColour[i].w, 1.0, 0.55), dot(-to, lampAim[i]));
        // (A flood's beam holds together far further than a bulb's light.)
        float spread = lampColour[i].w <= 0.0 ? 0.6 + 0.09 * d * d * near : 1.0 + 0.004 * d * d;
        light += lampColour[i].rgb * (near * near * facing * cone * 1.6 / spread);
    }
    vec3 shown = texel * light;
    // The flats' windows: the panes of the two frames in their texture, a window to every 3 m bay
    // and 4 m floor. A pane is what is blue in it.
    bool framed = (fragTexCoord.x > 0.391 && fragTexCoord.x < 0.450) || (fragTexCoord.x > 0.1255 && fragTexCoord.x < 0.183);
    if (windows.y > 0.0 && framed && fragTexCoord.y > 0.126 && fragTexCoord.y < 0.243 &&
        texel.b > texel.r * 1.18) {
        float side = abs(n.x) > 0.5 ? n.x : n.z * 2.0;
        float along = abs(n.x) > 0.5 ? fragAt.z : fragAt.x;
        vec3 home = vec3(floor((along + 7.5) / 3.0), floor(fragAt.y / 4.0), side + windows.z * 17.0);
        float who = chance(home);
        if (who < windows.x) {
            float kind = chance(home + vec3(3.0, 7.0, 1.0));
            vec3 glow = kind < 0.12 ? vec3(0.42, 0.58, 0.95) : mix(vec3(1.0, 0.52, 0.02), vec3(1.0, 0.78, 0.26), kind);
            // Brightest under the ceiling lamp, dimmer toward the sill; some have the curtains drawn.
            float high = clamp((0.243 - fragTexCoord.y) / 0.117, 0.0, 1.0);
            float drawn = chance(home + vec3(9.0, 2.0, 5.0)) < 0.4 ? 0.5 : 0.95;
            shown += glow * windows.y * drawn * (0.55 + 0.45 * high);
        }
    }
    FRAG_COLOR = vec4(min(shown, vec3(1.0)) * fragHaze, 1.0);
}
)";
std::string source(const char* body, bool is_vertex) {
    const int version = rlGetVersion();
    std::string head;
    if (version == RL_OPENGL_33 || version == RL_OPENGL_43)
        head = is_vertex ? "#version 330\n#define IN in\n#define OUT out\n" : "#version 330\n#define TEXTURE texture\n#define IN in\nout vec4 finalColor;\n#define FRAG_COLOR finalColor\n";
    else
        head = is_vertex ? "#version 100\nprecision highp float;\n#define IN attribute\n#define OUT varying\n"
                         : "#version 100\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
                           "#define TEXTURE texture2D\n#define IN varying\n#define FRAG_COLOR gl_FragColor\n";
    return head + body;
}
}

NightPlan plan_night(const world::VerdaRegion& region) {
    NightPlan plan;
    namespace works = world::roka;
    if (!works::installed(region)) return plan;
    const bool stadium = works::park_installed(region);
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (a.model_path.empty() || !a.vehicle.definition.empty()) continue;
            const bool park = stadium && (a.id.starts_with("roka_park_") || a.model_path.ends_with("/ballpark_4.glb"));
            if (!park && (std::abs(a.position.x - works::centre_x) > 260 || std::abs(a.position.z - works::centre_z) > 260)) continue;
            Lit b;
            b.ground = a.model_path.find("/city/ground/") != std::string::npos || a.model_path.ends_with("/works_apron.glb");
            const bool ours = park || a.id.starts_with("roka_works_");
            const bool big = a.size.y > 5.5F && std::max(a.size.x, a.size.z) > 8 && a.model_path.find("ballpark") == std::string::npos;
            if (!b.ground && !ours && !big) continue;
            b.model = a.model_path;
            b.at = a.position;
            b.yaw = a.rotation_y;
            b.size = a.size;
            b.flats = a.model_path.find("flat_square_") != std::string::npos;
#ifdef OUTLAND_FLATS
            if (world::flats::model(a.model_path)) b.flats = false;   // (ours light their own windows: game::flats)
#endif
            b.seed = share(static_cast<std::uint32_t>(static_cast<int>(a.position.x * 3) * 7919 + static_cast<int>(a.position.z * 3)));
            const int index = static_cast<int>(plan.buildings.size());
            const auto add = [&](const Fitting& f, float seed) {
                Lamp l;
                l.at = out_of(b, f.at);
                const Vector3 way = Vector3Subtract(out_of(b, f.aim), l.at);
                if (Vector3LengthSqr(way) > .01F) {l.aim = Vector3Normalize(way); l.cone = std::cos(f.half_angle * DEG2RAD);}
                l.range = f.range;
                l.colour = Vector3Scale(f.colour, f.strength * (l.cone > 0 ? .8F : ours ? 1.9F : 1.0F));   // (industrial lamps)
                l.hours = f.hours;
                l.indoors = f.indoors ? index : -1;
                l.seed = seed;
                plan.lamps.push_back(l);
            };
            for (const auto& f : fittings)
                if (f.model.starts_with("/") ? a.model_path.ends_with(f.model) : a.model_path.find(f.model) != std::string::npos) add(f, b.seed);
            // The main street: a shop below, a flat or an office on every floor above (3.6 m each),
            // lit front and back.
            if (a.model_path.find("/main_street/") != std::string::npos) {
                const int floors = std::max(1, static_cast<int>(std::lround((a.size.y - .9F) / 3.6F)));
                for (int s = 0; s < floors; ++s)
                    for (const float z : {-5.2F, 4.4F}) {
                        const Vector3 at{-1.2F, s * 3.6F + 2.8F, z};
                        add({"", at, at, s ? 10.0F : 12.0F, 0, 1.15F, s ? bulb : tube, s ? Hours::Home : Hours::Shop, true},
                            share(static_cast<std::uint32_t>(index * 31 + s * 7 + (z > 0))));
                    }
            }
            plan.buildings.push_back(std::move(b));
        }
    for (const auto& s : world::sky::collect_lights(region)) {
        if (s.kind != world::sky::LightKind::StreetLamp || std::abs(s.ground.x - works::centre_x) > 280 || std::abs(s.ground.z - works::centre_z) > 280) continue;
        Lamp l;
        l.at = s.bulb;
        l.range = 17;
        l.colour = Vector3Scale({1.0F, .78F, .48F}, 1.25F);
        l.street = true;
        plan.lamps.push_back(l);
    }
    return plan;
}

float homes_lit(float hour) {
    // Up before the early shift, out all day, home by evening, and a few who never sleep.
    static constexpr std::array<Vector2, 9> day{{{0, .22F}, {1.5F, .07F}, {4.5F, .07F}, {6, .5F}, {8, .3F}, {16, .2F}, {19, .68F}, {21.5F, .72F}, {24, .22F}}};
    hour = std::fmod(std::fmod(hour, 24.0F) + 24, 24.0F);
    for (std::size_t k = 1; k < day.size(); ++k)
        if (hour <= day[k].x) return day[k - 1].y + (day[k].y - day[k - 1].y) * (hour - day[k - 1].x) / (day[k].x - day[k - 1].x);
    return day.back().y;
}

float burning(const Lamp& lamp, const world::sky::SkyState& sky, float time) {
    switch (lamp.hours) {
        case Hours::Night: return sky.lamps;
        case Hours::Shop:   // open till ten, one light left on after
            return sky.lamps * (sky.hour > 5.5F && sky.hour < 22 ? 1.0F : .22F);
        case Hours::Home: return lamp.seed < homes_lit(sky.hour) ? sky.lamps : 0;
        case Hours::Fire: {
            const float flicker = .88F + .08F * std::sin(time * 6.1F + lamp.at.x) + .06F * std::sin(time * 13.7F + lamp.at.x * 2);
            return flicker * (.3F + .7F * (1 - sky.daylight));
        }
    }
    return 0;
}

int choose_lamps(const NightPlan& plan, int building, Vector3 eye, const world::sky::SkyState& sky, float time, std::span<int, lamps_each> chosen) {
    const auto& b = plan.buildings[static_cast<std::size_t>(building)];
    std::array<float, lamps_each> worth{};
    int n = 0;
    for (std::size_t i = 0; i < plan.lamps.size(); ++i) {
        const auto& lamp = plan.lamps[i];
        if (lamp.indoors >= 0 && lamp.indoors != building) continue;
        if (lamp.street && b.ground) continue;
        if (std::abs(lamp.at.x - b.at.x) > 90 || std::abs(lamp.at.z - b.at.z) > 90) continue;
        const float value = reach(b, lamp, eye) * burning(lamp, sky, time);
        if (value < .02F || (n == lamps_each && value <= worth[lamps_each - 1])) continue;
        int k = n < lamps_each ? n++ : lamps_each - 1;
        for (; k > 0 && worth[static_cast<std::size_t>(k - 1)] < value; --k) {
            worth[static_cast<std::size_t>(k)] = worth[static_cast<std::size_t>(k - 1)];
            chosen[static_cast<std::size_t>(k)] = chosen[static_cast<std::size_t>(k - 1)];
        }
        worth[static_cast<std::size_t>(k)] = value;
        chosen[static_cast<std::size_t>(k)] = static_cast<int>(i);
    }
    return n;
}

bool NightLights::ready() {
    if (tried_) return shader_.id != 0;
    tried_ = true;
    shader_ = LoadShaderFromMemory(source(vertex, true).c_str(), source(fragment, false).c_str());
    if (shader_.id == 0 || shader_.id == rlGetShaderIdDefault()) {
        TraceLog(LOG_WARNING, "OUTLAND roka: the night light shader did not compile");
        shader_ = {};
        return false;
    }
    lamp_at_ = GetShaderLocation(shader_, "lampAt");
    lamp_colour_ = GetShaderLocation(shader_, "lampColour");
    lamp_aim_ = GetShaderLocation(shader_, "lampAim");
    offset_ = GetShaderLocation(shader_, "modelOffset");
    windows_ = GetShaderLocation(shader_, "windows");
    return true;
}

NightLights::~NightLights() {
    if (shader_.id && IsWindowReady()) UnloadShader(shader_);
}

void NightLights::draw_fittings(Vector3 camera) const {
    for (const auto& l : plan_.lamps) {
        if (l.street || l.indoors >= 0 || l.hours == Hours::Fire || Vector3DistanceSqr(l.at, camera) > 90 * 90) continue;
        const float w = l.range > 16 ? .5F : .26F;
        if (l.cone > 0) DrawCube({l.at.x, l.at.y - .22F, l.at.z}, w, w * .7F, w, Color{44, 48, 52, 255});
        else DrawCube({l.at.x, l.at.y + .16F, l.at.z}, .46F, .12F, .46F, Color{36, 62, 50, 255});
    }
}

void NightLights::draw(Vector3 camera, const engine::ViewFrustum& view, const world::sky::SkyState& sky, float time, bool fast, const Models& models) {
    if (plan_.buildings.empty() || std::hypot(camera.x - world::roka::centre_x, camera.z - world::roka::centre_z) > 260 + window_range) return;
    if (!ready()) return;
    const float range = fast ? 80 : lit_range;
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    for (std::size_t i = 0; i < plan_.buildings.size(); ++i) {
        const auto& b = plan_.buildings[i];
        const float away = std::max(0.0F, std::hypot(b.at.x - camera.x, b.at.z - camera.z) - std::max(b.size.x, b.size.z) * .5F);
        const bool lamps = away < range, windows = b.flats && away < window_range && sky.lamps > .01F;
        if (!lamps && !windows) continue;
        if (!view.sphere({b.at.x, b.at.y + b.size.y * .5F, b.at.z}, Vector3Length(b.size) * .5F + 1)) continue;
        std::array<int, lamps_each> chosen{};
        const int n = lamps ? choose_lamps(plan_, static_cast<int>(i), camera, sky, time, chosen) : 0;
        if (n == 0 && !windows) continue;
        Model* model = models(b.model);
        if (!model) continue;
        // Everything in the model's own coordinates: small numbers, whatever the phone's precision.
        std::array<float, lamps_each * 4> at{}, colour{};
        std::array<float, lamps_each * 3> aim{};
        const float fade = lamps ? std::clamp((range - away) / 40, 0.0F, 1.0F) : 0;
        for (int k = 0; k < lamps_each; ++k) {
            const auto q = static_cast<std::size_t>(k);
            at[q * 4 + 3] = 1;
            if (k >= n) continue;
            const auto& l = plan_.lamps[static_cast<std::size_t>(chosen[q])];
            const Vector3 p = into(b, l.at), d = turn_in(b, l.aim);
            const float bright = burning(l, sky, time) * fade;
            at[q * 4] = p.x; at[q * 4 + 1] = p.y; at[q * 4 + 2] = p.z; at[q * 4 + 3] = l.range;
            colour[q * 4] = l.colour.x * bright; colour[q * 4 + 1] = l.colour.y * bright; colour[q * 4 + 2] = l.colour.z * bright; colour[q * 4 + 3] = l.cone;
            aim[q * 3] = d.x; aim[q * 3 + 1] = d.y; aim[q * 3 + 2] = d.z;
        }
        const float offset[3]{model->transform.m12, model->transform.m13, model->transform.m14};
        const float homes[4]{homes_lit(sky.hour), windows ? .76F * sky.lamps : 0, b.seed, 0};
        SetShaderValueV(shader_, lamp_at_, at.data(), SHADER_UNIFORM_VEC4, lamps_each);
        SetShaderValueV(shader_, lamp_colour_, colour.data(), SHADER_UNIFORM_VEC4, lamps_each);
        SetShaderValueV(shader_, lamp_aim_, aim.data(), SHADER_UNIFORM_VEC3, lamps_each);
        SetShaderValue(shader_, offset_, offset, SHADER_UNIFORM_VEC3);
        SetShaderValue(shader_, windows_, homes, SHADER_UNIFORM_VEC4);
        const Matrix placed = MatrixMultiply(model->transform, MatrixMultiply(MatrixRotateY(b.yaw * DEG2RAD), MatrixTranslate(b.at.x, b.at.y, b.at.z)));
        for (int m = 0; m < model->meshCount; ++m) {
            Material material = model->materials[model->meshMaterial[m]];   // (its maps are shared, not copied)
            material.shader = shader_;
            DrawMesh(model->meshes[m], material, placed);
        }
    }
    EndBlendMode();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
}
