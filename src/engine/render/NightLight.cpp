#include "outland/engine/render/NightLight.hpp"
#include "outland/engine/render/WorldShading.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace outland::engine::render {
namespace {
constexpr float lit_to = 185;   // metres: how far off the ground is lit (the grid reaches at least this far)

constexpr const char* kPassVertex = R"(
in vec3 vertexPosition;
uniform mat4 mvp;
void main() { gl_Position = mvp * vec4(vertexPosition, 1.0); }
)";

// The picture's factor: the night's own light, plus what reaches this spot. (world::night::lamp_light is the same sum.)
constexpr const char* kPassFragment = R"(
out vec4 result;
uniform sampler2D depthMap;
uniform sampler2D lampGrid;
uniform vec4 lens;       // near, far, 1/width, 1/height
uniform vec3 eye;
uniform vec3 right;      // to the picture's edge, a metre ahead
uniform vec3 up;
uniform vec3 ahead;
uniform vec3 ambient;
uniform vec4 grid;       // north-west corner x, z; cell; how bright the lamps are
uniform int beams;
uniform vec4 beamAt[12]; // where, and how far it reaches
uniform vec4 beamTo[12]; // which way, and how strong
uniform int fires;
uniform vec4 fireAt[4];  // where, and how strong
void main() {
    float d = texelFetch(depthMap, ivec2(gl_FragCoord.xy), 0).r;
    float z = 2.0 * lens.x * lens.y / (lens.y + lens.x - (d * 2.0 - 1.0) * (lens.y - lens.x));
    vec2 s = gl_FragCoord.xy * lens.zw * 2.0 - 1.0;
    vec3 rel = (ahead + right * s.x + up * s.y) * z;
    vec3 n = cross(dFdx(rel), dFdy(rel));
    float size = length(n);
    n = size > 0.0 ? n / size : vec3(0.0, 1.0, 0.0);
    if (dot(n, rel) > 0.0) n = -n;
    // (Far off the depth is too coarse to tell which way a wall faces.)
    float sure = 1.0 - smoothstep(35.0, 80.0, z);
    vec3 light = ambient;
    if (d < 1.0) {
        vec3 p = eye + rel;
        float seen = grid.w * clamp((LIT_TO - z) / 30.0, 0.0, 1.0);
        ivec2 cell = ivec2(floor((p.xz - grid.xy) / grid.z));
        if (seen > 0.0 && cell.x >= 0 && cell.y >= 0 && cell.x < 256 && cell.y < 256) {
            for (int k = 0; k < 3; ++k) {
                vec4 b = floor(texelFetch(lampGrid, ivec2(cell.x, cell.y + 256 * k), 0) * 255.0 + 0.5);
                float tall = b.z * 256.0 + b.w;
                if (tall < 0.5) break;
                vec3 v = vec3(grid.x + (float(cell.x) + 0.5) * grid.z + (b.x - 128.0) / 8.0, tall / 32.0 - 100.0,
                              grid.y + (float(cell.y) + 0.5) * grid.z + (b.y - 128.0) / 8.0) - p;
                float r = max(length(v), 0.01);
                float a = clamp(1.0 - r * r / 289.0, 0.0, 1.0);
                float down = clamp((v.y / r - 0.02) / 0.5, 0.0, 1.0);
                light += vec3(1.28, 0.93, 0.56) * (seen * a * a * down * down * (3.0 - 2.0 * down) * (0.45 + 0.55 * mix(0.75, max(dot(n, v / r), 0.0), sure)));
            }
        }
        for (int k = 0; k < beams; ++k) {
            vec3 v = p - beamAt[k].xyz;
            float t = dot(v, beamTo[k].xyz);
            float r = length(v);
            if (t <= 0.0 || r >= beamAt[k].w) continue;
            vec3 off = v - beamTo[k].xyz * t;
            off.y *= 1.9;                                    // (a headlight throws wide, not high)
            float c = t / sqrt(t * t + dot(off, off));
            float a = 1.0 - r / beamAt[k].w;
            light += vec3(1.15, 1.08, 0.92) * (beamTo[k].w * a * a * pow(smoothstep(0.80, 0.995, c), 1.4) * smoothstep(0.5, 7.0, t) * (0.45 + 0.55 * mix(0.6, max(dot(n, -v / r), 0.0), sure)));
        }
        for (int k = 0; k < fires; ++k) {
            vec3 v = fireAt[k].xyz - p;
            float r = max(length(v), 0.01);
            float a = clamp(1.0 - r / 11.0, 0.0, 1.0);
            light += vec3(1.3, 0.62, 0.22) * (fireAt[k].w * a * a * (0.4 + 0.6 * max(dot(n, v / r), 0.0)));
        }
    }
    result = vec4(min(light, vec3(1.0)), 1.0);
}
)";

// Far lights: each a point of its true size, or a pixel and a half and so much dimmer.
constexpr const char* kFarVertex = R"(
in vec3 vertexPosition;
in vec2 vertexTexCoord;    // which corner
in vec2 vertexTexCoord2;   // metres across; seen from
in vec3 vertexNormal;      // x: shown while more windows than this are lit
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec4 view;         // pixels a metre at one metre, 2/width, 2/height, share of windows lit
uniform float lamps;
out vec2 corner;
out vec3 glow;
out float haze;            // 1: a town's glow on the air, not a lamp
void main() {
    haze = step(100.0, vertexTexCoord2.x);
    corner = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    float w = gl_Position.w;
    float shown = step(vertexNormal.x, view.w) * smoothstep(vertexTexCoord2.y, vertexTexCoord2.y * 1.4, w) * (1.0 - smoothstep(2400.0, 3700.0, w));
    float pixels = vertexTexCoord2.x * view.x / max(w, 1.0);
    float across = max(pixels, 2.6);
    glow = vertexColor.rgb * (lamps * shown * clamp(pixels / across, 0.30, 1.0) * exp(-w / 3200.0));
    if (shown <= 0.0 || w <= 1.0) gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
    else gl_Position.xy += vertexTexCoord * vec2(1.0, 1.0 - 0.62 * haze) * across * 0.5 * view.yz * w;
}
)";
constexpr const char* kFarFragment = R"(
in vec2 corner;
in vec3 glow;
in float haze;
out vec4 result;
void main() {
    float a = max(0.0, 1.0 - dot(corner, corner));
    a *= mix(1.0, a * a, haze);
    result = vec4(glow * a, 1.0);
}
)";

std::string source(const char* body) {
    const int version = rlGetVersion();
    const bool desktop = version == RL_OPENGL_33 || version == RL_OPENGL_43;
    std::string head = desktop ? "#version 330\n" : "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n";
    head += "#define LIT_TO " + std::to_string(static_cast<int>(lit_to)) + ".0\n";
    return head + body;
}
bool good(const Shader& shader) { return shader.id != 0 && shader.id != rlGetShaderIdDefault(); }
}

NightLight::~NightLight() {
    if (!IsWindowReady()) return;
    if (good(shader_)) UnloadShader(shader_);
    if (grid_texture_.id) UnloadTexture(grid_texture_);
    if (far_mesh_.vertexCount) UnloadMesh(far_mesh_);
    if (far_material_.maps) UnloadMaterial(far_material_);   // (its shader with it)
    else if (good(far_shader_)) UnloadShader(far_shader_);
}

bool NightLight::load_shaders() {
    if (tried_) return shader_.id != 0;
    tried_ = true;
    if (const char* off = std::getenv("OUTLAND_NIGHT_LIGHT"); off && *off == '0') return false;
    const int version = rlGetVersion();
    if (version != RL_OPENGL_33 && version != RL_OPENGL_43 && version != RL_OPENGL_ES_30) return false;
    shader_ = LoadShaderFromMemory(source(kPassVertex).c_str(), source(kPassFragment).c_str());
    far_shader_ = LoadShaderFromMemory(source(kFarVertex).c_str(), source(kFarFragment).c_str());
    if (!good(shader_) || !good(far_shader_)) {
        TraceLog(LOG_WARNING, "NIGHT: the light shaders did not compile - pools of light instead");
        if (good(shader_)) UnloadShader(shader_);
        if (good(far_shader_)) UnloadShader(far_shader_);
        shader_ = far_shader_ = Shader{};
        return false;
    }
    constexpr std::array names{"depthMap", "lampGrid", "lens", "eye", "right", "up", "ahead", "ambient", "grid", "beams", "beamAt", "beamTo", "fires", "fireAt"};
    for (std::size_t i = 0; i < names.size(); ++i) at_[i] = GetShaderLocation(shader_, names[i]);
    far_at_ = {GetShaderLocation(far_shader_, "view"), GetShaderLocation(far_shader_, "lamps"), -1};
    return true;
}

RenderTexture2D NightLight::load_target(int width, int height) {
    target_ = 0;
    if (!load_shaders()) return {};
    RenderTexture2D target{};
    target.id = rlLoadFramebuffer();
    if (target.id == 0) return {};
    target.texture = {rlLoadTexture(nullptr, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    target.depth = {rlLoadTextureDepth(width, height, false), width, height, 1, 19};
    deepen_depth_texture(target.depth.id, width, height);
    rlFramebufferAttach(target.id, target.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    if (!rlFramebufferComplete(target.id)) {
        TraceLog(LOG_WARNING, "NIGHT: this driver won't read its depth buffer - pools of light instead");
        rlUnloadTexture(target.texture.id);
        rlUnloadFramebuffer(target.id);   // (and the depth with it)
        UnloadShader(shader_); shader_ = {};
        return {};
    }
    target_ = target.id;
    return target;
}

void NightLight::set_lights(const world::VerdaRegion& region, const std::vector<world::sky::LightSource>& lights) {
    grid_.built = false;
    if (!load_shaders()) return;
    if (far_mesh_.vertexCount) UnloadMesh(far_mesh_);
    far_mesh_ = {};
    auto points = world::night::far_lights(region, lights);
    if (points.size() > 16000) points.resize(16000);
    if (points.empty()) return;
    const auto count = points.size();
    far_mesh_.vertexCount = static_cast<int>(count * 4);
    far_mesh_.triangleCount = static_cast<int>(count * 2);
    const auto floats = [&](std::size_t each) { return static_cast<float*>(MemAlloc(static_cast<unsigned>(count * 4 * each * sizeof(float)))); };
    far_mesh_.vertices = floats(3); far_mesh_.texcoords = floats(2); far_mesh_.texcoords2 = floats(2); far_mesh_.normals = floats(3);
    far_mesh_.colors = static_cast<unsigned char*>(MemAlloc(static_cast<unsigned>(count * 16)));
    far_mesh_.indices = static_cast<unsigned short*>(MemAlloc(static_cast<unsigned>(count * 6 * sizeof(unsigned short))));
    constexpr float corners[4][2]{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    constexpr std::array<int, 6> order{0, 1, 2, 0, 2, 3};
    for (std::size_t i = 0; i < count; ++i) {
        const auto& p = points[i];
        for (std::size_t k = 0; k < 4; ++k) {
            const std::size_t v = i * 4 + k;
            far_mesh_.vertices[v * 3] = p.at.x; far_mesh_.vertices[v * 3 + 1] = p.at.y; far_mesh_.vertices[v * 3 + 2] = p.at.z;
            far_mesh_.normals[v * 3] = p.above;
            far_mesh_.texcoords[v * 2] = corners[k][0]; far_mesh_.texcoords[v * 2 + 1] = corners[k][1];
            far_mesh_.texcoords2[v * 2] = p.size; far_mesh_.texcoords2[v * 2 + 1] = p.from;
            far_mesh_.colors[v * 4] = p.colour.r; far_mesh_.colors[v * 4 + 1] = p.colour.g; far_mesh_.colors[v * 4 + 2] = p.colour.b; far_mesh_.colors[v * 4 + 3] = 255;
        }
        for (std::size_t k = 0; k < 6; ++k) far_mesh_.indices[i * 6 + k] = static_cast<unsigned short>(i * 4 + static_cast<std::size_t>(order[k]));
    }
    UploadMesh(&far_mesh_, false);
    if (!far_material_.maps) {far_material_ = LoadMaterialDefault(); far_material_.shader = far_shader_;}
    TraceLog(LOG_INFO, "NIGHT: %zu lights seen from afar", count);
}

void NightLight::add_car(const world::night::CarLamps& lamps, bool own) {
    if (own) own_ = static_cast<int>(cars_.size());
    cars_.push_back(lamps);
}

void NightLight::apply(const RenderTexture2D& target, const Camera3D& camera, double near, double far, const world::sky::SkyState& sky,
                       const std::vector<world::sky::LightSource>& lights, float time) {
    if (!usable(target)) return;
    if (sky.lamps > 0 && grid_.stale(camera.position)) {
        grid_.build(lights, camera.position);
        if (grid_texture_.id) UpdateTexture(grid_texture_, grid_.bytes.data());
        else {
            constexpr int w = world::night::LampGrid::cells, h = w * world::night::LampGrid::layers;
            grid_texture_ = {rlLoadTexture(grid_.bytes.data(), w, h, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            SetTextureFilter(grid_texture_, TEXTURE_FILTER_POINT);
        }
    }
    const auto w = static_cast<float>(target.texture.width), h = static_cast<float>(target.texture.height);
    const Vector3 ahead = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(ahead, camera.up)), up = Vector3CrossProduct(right, ahead);
    const float tall = std::tan(camera.fovy * .5F * DEG2RAD);
    const Vector3 to_right = Vector3Scale(right, tall * w / h), to_up = Vector3Scale(up, tall);
    const float lens[4]{static_cast<float>(near), static_cast<float>(far), 1 / w, 1 / h};
    const float ambient[3]{sky.ambient.r / 255.0F, sky.ambient.g / 255.0F, sky.ambient.b / 255.0F};
    const float grid[4]{grid_.x0, grid_.z0, world::night::LampGrid::cell, grid_texture_.id ? sky.lamps : 0};
    // The nearest cars' beams; the player's own first, one from each lamp.
    std::array<Vector4, most_beams> from{}, to{};
    int beams = 0;
    if (sky.lamps > .05F) {
        const auto beam = [&](Vector3 at, Vector3 forward, float reach, float strength) {
            if (beams == most_beams) return;
            const Vector3 way = Vector3Normalize({forward.x, forward.y - .055F, forward.z});   // (dipped)
            from[static_cast<std::size_t>(beams)] = {at.x, at.y, at.z, reach};
            to[static_cast<std::size_t>(beams)] = {way.x, way.y, way.z, strength * sky.lamps};
            ++beams;
        };
        if (own_ >= 0) for (const auto& lamp : cars_[static_cast<std::size_t>(own_)].head) beam(lamp, cars_[static_cast<std::size_t>(own_)].forward, 46, .85F);
        std::array<int, most_beams> nearest{};
        int found = 0;
        const auto off = [&](int i) { return Vector3DistanceSqr(cars_[static_cast<std::size_t>(i)].head[0], camera.position); };
        for (int i = 0; i < static_cast<int>(cars_.size()); ++i) {
            if (i == own_ || off(i) > 150 * 150) continue;
            int k = found < most_beams ? found++ : most_beams;
            while (k > 0 && off(nearest[static_cast<std::size_t>(k - 1)]) > off(i)) {if (k < most_beams) nearest[static_cast<std::size_t>(k)] = nearest[static_cast<std::size_t>(k - 1)]; --k;}
            if (k < most_beams) nearest[static_cast<std::size_t>(k)] = i;
        }
        for (int k = 0; k < found; ++k) {
            const auto& car = cars_[static_cast<std::size_t>(nearest[static_cast<std::size_t>(k)])];
            beam(Vector3Lerp(car.head[0], car.head[1], .5F), car.forward, 34, 1.1F);
        }
    }
    std::array<Vector4, most_fires> fire{};
    int fires = 0;
    for (std::size_t i = 0; i < lights.size() && fires < most_fires; ++i) {
        const auto& light = lights[i];
        if (light.kind != world::sky::LightKind::Fire || Vector3DistanceSqr(light.bulb, camera.position) > 120 * 120) continue;
        const float flicker = .82F + .18F * std::sin(time * 11 + static_cast<float>(i)) * std::sin(time * 7.3F);
        fire[static_cast<std::size_t>(fires++)] = {light.bulb.x, light.bulb.y, light.bulb.z, flicker * (1 - sky.daylight)};
    }
    rlDrawRenderBatchActive();
    // (A picture can't be drawn to while its own depth is read: let go of it for this one pass.)
    rlFramebufferAttach(target.id, 0, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    rlEnableFramebuffer(target.id);
    BeginBlendMode(BLEND_MULTIPLIED);
    BeginShaderMode(shader_);
    SetShaderValue(shader_, at_[2], lens, SHADER_UNIFORM_VEC4);
    SetShaderValue(shader_, at_[3], &camera.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, at_[4], &to_right, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, at_[5], &to_up, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, at_[6], &ahead, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, at_[7], ambient, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, at_[8], grid, SHADER_UNIFORM_VEC4);
    SetShaderValue(shader_, at_[9], &beams, SHADER_UNIFORM_INT);
    if (beams) {
        SetShaderValueV(shader_, at_[10], from.data(), SHADER_UNIFORM_VEC4, beams);
        SetShaderValueV(shader_, at_[11], to.data(), SHADER_UNIFORM_VEC4, beams);
    }
    SetShaderValue(shader_, at_[12], &fires, SHADER_UNIFORM_INT);
    if (fires) SetShaderValueV(shader_, at_[13], fire.data(), SHADER_UNIFORM_VEC4, fires);
    SetShaderValueTexture(shader_, at_[0], target.depth);
    if (grid_texture_.id) SetShaderValueTexture(shader_, at_[1], grid_texture_);
    DrawRectangle(0, 0, target.texture.width, target.texture.height, WHITE);
    EndShaderMode();
    EndBlendMode();
    rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    rlEnableFramebuffer(target.id);
}

void NightLight::draw_far(const Camera3D& camera, const world::sky::SkyState& sky, int height) {
    if (far_mesh_.vertexCount == 0 || sky.lamps < .01F) return;
    const float width = static_cast<float>(height) * static_cast<float>(GetRenderWidth()) / static_cast<float>(std::max(1, GetRenderHeight()));
    const float view[4]{static_cast<float>(height) * .5F / std::tan(camera.fovy * .5F * DEG2RAD), 2 / width, 2 / static_cast<float>(height), world::night::windows_lit(sky.hour)};
    const float lamps = sky.lamps * (1 - .4F * sky.rain);
    SetShaderValue(far_shader_, far_at_[0], view, SHADER_UNIFORM_VEC4);
    SetShaderValue(far_shader_, far_at_[1], &lamps, SHADER_UNIFORM_FLOAT);
    world::sky::glow_begin();
    DrawMesh(far_mesh_, far_material_, MatrixIdentity());
    world::sky::glow_end();
}

void NightLight::draw_cars(const Camera3D& camera, const world::sky::SkyState& sky) const {
    if (sky.lamps < .05F || cars_.empty()) return;
    const auto tint = [&](Color c, float k) {
        k = std::clamp(k * sky.lamps, 0.0F, 1.0F);
        return Color{static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), 255};
    };
    world::sky::glow_begin();
    for (const auto& car : cars_) {
        const float off = Vector3Distance(car.head[0], camera.position);
        if (off > 700) continue;
        const float least = off * .0016F;   // (a point still, far down the road)
        const Vector3 seen = Vector3Normalize(Vector3Subtract(camera.position, Vector3Lerp(car.head[0], car.tail[0], .5F)));
        const float front = Vector3DotProduct(seen, car.forward);
        for (std::size_t k = 0; k < 2; ++k) {
            if (front > .05F) {
                const float k0 = std::min(1.0F, front * 2);
                const Vector3 at = Vector3Add(car.head[k], Vector3Scale(car.forward, .06F));
                world::sky::glow(at, std::max(.17F, least), tint({255, 250, 232, 255}, k0), camera.position);
                world::sky::glow(at, std::max(.75F, least * 3), tint({255, 240, 205, 255}, .35F * k0 * front), camera.position);
            } else if (front < -.05F) {
                const float k0 = std::min(1.0F, -front * 2) * (car.braking ? 1.0F : .55F);
                const Vector3 at = Vector3Subtract(car.tail[k], Vector3Scale(car.forward, .06F));
                world::sky::glow(at, std::max(.14F, least), tint({255, 40, 24, 255}, k0), camera.position);
                world::sky::glow(at, std::max(car.braking ? .5F : .32F, least * 2), tint({255, 26, 14, 255}, .4F * k0), camera.position);
            }
        }
    }
    world::sky::glow_end();
}
}
