#ifdef OUTLAND_CITYFIX
#include "outland/render/cityfix/Depth.hpp"
#endif
#include "outland/engine/render/WorldShading.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <rlgl.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#if !defined(__ANDROID__) && !defined(__EMSCRIPTEN__) && !defined(_WIN32)
#include <dlfcn.h>
#endif
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
extern "C" __declspec(dllimport) void* __stdcall wglGetProcAddress(const char* name);
extern "C" __declspec(dllimport) void __stdcall glTexImage2D(unsigned target, int level, int internal, int width, int height, int border, unsigned format, unsigned type, const void* pixels);
#endif

namespace outland::engine::render {
namespace {

// The light is worked out per vertex (cheap on a phone; the models are low-poly) and the haze
// from the depth (the clip-space w is the distance along the view).
constexpr const char* kLitVertex = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec3 vertexNormal;
IN vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matNormal;
uniform vec3 sunDir;
uniform vec3 sunColor;
uniform vec3 skyLight;
uniform vec3 groundLight;
uniform vec3 fogRange;   // start, 1/(end - start), most
OUT vec2 fragTexCoord;
OUT vec4 fragColor;
OUT vec3 fragLight;
OUT float fragFog;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    vec3 n = normalize((matNormal * vec4(vertexNormal, 0.0)).xyz);
    float up = n.y * 0.5 + 0.5;
    fragLight = mix(groundLight, skyLight, up) + sunColor * max(dot(n, sunDir), 0.0);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    fragFog = clamp((gl_Position.w - fogRange.x) * fogRange.y, 0.0, 1.0) * fogRange.z;
}
)";

constexpr const char* kFlatVertex = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec4 vertexColor;
uniform mat4 mvp;
uniform vec3 fogRange;
OUT vec2 fragTexCoord;
OUT vec4 fragColor;
OUT vec3 fragLight;
OUT float fragFog;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragLight = vec3(1.0);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    fragFog = clamp((gl_Position.w - fogRange.x) * fogRange.y, 0.0, 1.0) * fogRange.z;
}
)";

// The road surfaces: as kFlatVertex, pulled a hair toward the eye in depth only. A fixed shift in
// normalised depth is a distance that grows with the square of the range - as the depth
// buffer's step does - so it is nothing up close and enough far off.
constexpr const char* kSurfaceVertex = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec4 vertexColor;
uniform mat4 mvp;
uniform vec3 fogRange;
uniform float depthBias;
uniform float wetness;
OUT vec2 fragTexCoord;
OUT vec4 fragColor;
OUT vec3 fragLight;
OUT float fragFog;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragLight = vec3(1.0 - 0.34 * wetness);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    fragFog = clamp((gl_Position.w - fogRange.x) * fogRange.y, 0.0, 1.0) * fogRange.z;
    gl_Position.z -= depthBias * gl_Position.w;
}
)";

constexpr const char* kFragment = R"(
IN vec2 fragTexCoord;
IN vec4 fragColor;
IN vec3 fragLight;
IN float fragFog;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 fogColor;
void main() {
    vec4 texel = TEXTURE(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 lit = min(texel.rgb * fragLight, vec3(1.0));
    FRAG_COLOR = vec4(mix(lit, fogColor, fragFog), texel.a);
}
)";

// The present pass: FXAA (after Timothy Lottes' FXAA, the compact console form) on the scene
// texture, plus a light unsharp mask scaled by how far the scene was stretched.
constexpr const char* kPresentVertex = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec4 vertexColor;
uniform mat4 mvp;
OUT vec2 fragTexCoord;
OUT vec4 fragColor;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";
constexpr const char* kPresentFragment = R"(
IN vec2 fragTexCoord;
IN vec4 fragColor;
uniform sampler2D texture0;
uniform vec2 texel;       // 1 / the scene texture's size
uniform float sharpen;    // 0 .. ~0.3
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
void main() {
    vec2 uv = fragTexCoord;
    vec3 rgbNW = TEXTURE(texture0, uv + vec2(-1.0, -1.0) * texel).rgb;
    vec3 rgbNE = TEXTURE(texture0, uv + vec2( 1.0, -1.0) * texel).rgb;
    vec3 rgbSW = TEXTURE(texture0, uv + vec2(-1.0,  1.0) * texel).rgb;
    vec3 rgbSE = TEXTURE(texture0, uv + vec2( 1.0,  1.0) * texel).rgb;
    vec4 centre = TEXTURE(texture0, uv);
    vec3 rgbM = centre.rgb;
    float lumaNW = luma(rgbNW), lumaNE = luma(rgbNE), lumaSW = luma(rgbSW), lumaSE = luma(rgbSE), lumaM = luma(rgbM);
    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
    vec3 colour = rgbM;
    if (lumaMax - lumaMin > max(0.0312, lumaMax * 0.125)) {
        vec2 dir = vec2(-((lumaNW + lumaNE) - (lumaSW + lumaSE)), (lumaNW + lumaSW) - (lumaNE + lumaSE));
        float reduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * (0.25 * 0.125), 1.0 / 128.0);
        float scale = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);
        dir = clamp(dir * scale, vec2(-8.0), vec2(8.0)) * texel;
        vec3 a = 0.5 * (TEXTURE(texture0, uv + dir * (1.0 / 3.0 - 0.5)).rgb + TEXTURE(texture0, uv + dir * (2.0 / 3.0 - 0.5)).rgb);
        vec3 b = a * 0.5 + 0.25 * (TEXTURE(texture0, uv + dir * -0.5).rgb + TEXTURE(texture0, uv + dir * 0.5).rgb);
        float lumaB = luma(b);
        colour = (lumaB < lumaMin || lumaB > lumaMax) ? a : b;
    }
    // Unsharp: the centre against the average of the four diagonal taps.
    vec3 blur = (rgbNW + rgbNE + rgbSW + rgbSE) * 0.25;
    colour = clamp(colour + (colour - blur) * sharpen, 0.0, 1.0);
    FRAG_COLOR = vec4(colour, 1.0) * fragColor;
}
)";

struct State {
    bool ready{false};
#ifdef OUTLAND_CITYFIX
    int bias_location{-1};
    float last_bias{};
#endif
    Shader lit{}, flat{}, surface{}, present{};
    int present_texel{-1}, present_sharpen{-1};
    int lit_sun{-1}, lit_sun_color{-1}, lit_sky{-1}, lit_ground{-1}, lit_fog{-1}, lit_fog_color{-1};
    int flat_fog{-1}, flat_fog_color{-1}, surface_fog{-1}, surface_fog_color{-1}, surface_wet{-1};
};
State& state() {
    static State s;
    return s;
}

std::string source(const char* body, bool vertex) {
    const int version = rlGetVersion();
    const bool desktop = version == RL_OPENGL_33 || version == RL_OPENGL_43;
    std::string head;
    if (desktop) {
        head = "#version 330\n#define TEXTURE texture\n";
        head += vertex ? "#define IN in\n#define OUT out\n" : "#define IN in\nout vec4 finalColor;\n#define FRAG_COLOR finalColor\n";
    } else {
        // (Vertex positions in high precision: the island is kilometres across.)
        head = vertex ? "#version 100\nprecision highp float;\n#define TEXTURE texture2D\n" : "#version 100\nprecision mediump float;\n#define TEXTURE texture2D\n";
        head += vertex ? "#define IN attribute\n#define OUT varying\n" : "#define IN varying\n#define FRAG_COLOR gl_FragColor\n";
    }
    return head + body;
}

bool usable(const Shader& shader) { return shader.id != 0 && shader.id != rlGetShaderIdDefault(); }

// Anisotropic filtering: desktop GL has it; a browser's WebGL 2 usually does (asked once).
bool anisotropy() {
    if (rlGetVersion() == RL_OPENGL_33 || rlGetVersion() == RL_OPENGL_43) return true;
#ifdef __EMSCRIPTEN__
    static const bool web = EM_ASM_INT({
        return (typeof GLctx !== 'undefined' && GLctx && GLctx.getExtension('EXT_texture_filter_anisotropic')) ? 1 : 0;
    }) != 0;
    return web;
#else
    return false;
#endif
}

void texture_quality(Texture2D& texture) {
    // A texture's own count says whether it has its mipmaps. (Not a list of ids: GL gives an unloaded
    // texture's id to the next one loaded, and models back from the cache were taken for done.)
    if (texture.id == 0 || texture.id == rlGetTextureIdDefault() || texture.mipmaps > 1) return;
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, texture.mipmaps > 1 ? TEXTURE_FILTER_TRILINEAR : TEXTURE_FILTER_BILINEAR);
    // Anisotropic filtering keeps roads and walls sharp at a glancing angle (desktop GL has it;
    // phones and browsers may not).
    if (texture.mipmaps > 1 && anisotropy()) SetTextureFilter(texture, TEXTURE_FILTER_ANISOTROPIC_4X);
}

} // namespace

void shading_initialize() {
    auto& s = state();
    if (s.ready) return;
    if (const char* off = std::getenv("OUTLAND_SHADING"); off && *off == '0') return;
    const auto fragment = source(kFragment, false);
    s.lit = LoadShaderFromMemory(source(kLitVertex, true).c_str(), fragment.c_str());
    s.flat = LoadShaderFromMemory(source(kFlatVertex, true).c_str(), fragment.c_str());
    s.surface = LoadShaderFromMemory(source(kSurfaceVertex, true).c_str(), fragment.c_str());
    if (!usable(s.lit) || !usable(s.flat) || !usable(s.surface)) {
        TraceLog(LOG_WARNING, "OUTLAND shading: shaders did not compile; drawing unlit");
        if (usable(s.lit)) UnloadShader(s.lit);
        if (usable(s.flat)) UnloadShader(s.flat);
        if (usable(s.surface)) UnloadShader(s.surface);
        s.lit = s.flat = s.surface = Shader{};
        return;
    }
    s.lit_sun = GetShaderLocation(s.lit, "sunDir");
    s.lit_sun_color = GetShaderLocation(s.lit, "sunColor");
    s.lit_sky = GetShaderLocation(s.lit, "skyLight");
    s.lit_ground = GetShaderLocation(s.lit, "groundLight");
    s.lit_fog = GetShaderLocation(s.lit, "fogRange");
    s.lit_fog_color = GetShaderLocation(s.lit, "fogColor");
    s.flat_fog = GetShaderLocation(s.flat, "fogRange");
    s.flat_fog_color = GetShaderLocation(s.flat, "fogColor");
    s.surface_fog = GetShaderLocation(s.surface, "fogRange");
    s.surface_fog_color = GetShaderLocation(s.surface, "fogColor");
    s.surface_wet = GetShaderLocation(s.surface, "wetness");
    // (With the near plane at 5 cm: 4 cm at 50 m, 15 cm at 100 m, 60 cm at 200 m.)
#ifdef OUTLAND_CITYFIX
    s.bias_location = GetShaderLocation(s.surface, "depthBias");
#else
    const float bias = 1.5e-6F;
    SetShaderValue(s.surface, GetShaderLocation(s.surface, "depthBias"), &bias, SHADER_UNIFORM_FLOAT);
#endif
    s.ready = true;
    shading_frame(world::sky::sky_at(12));
    // The present pass (optional: without it the scene is drawn as before).
    s.present = LoadShaderFromMemory(source(kPresentVertex, true).c_str(), source(kPresentFragment, false).c_str());
    if (usable(s.present)) {
        s.present_texel = GetShaderLocation(s.present, "texel");
        s.present_sharpen = GetShaderLocation(s.present, "sharpen");
    } else {
        TraceLog(LOG_WARNING, "OUTLAND shading: the present (FXAA) shader did not compile");
        s.present = Shader{};
    }
}

bool present_begin(Texture2D scene, int screen_width, int screen_height, bool on) {
    auto& s = state();
    if (!on || !s.ready || !usable(s.present) || scene.width <= 0 || scene.height <= 0) return false;
    const float texel[2]{1.0F / static_cast<float>(scene.width), 1.0F / static_cast<float>(scene.height)};
    // Stretched further, sharpened a little more (none at full resolution, up to 0.3 at half).
    const float stretch = std::max(1.0F, static_cast<float>(std::max(1, GetRenderWidth())) / static_cast<float>(scene.width));
    const float sharpen = std::clamp((stretch - 1.0F) * 0.6F, 0.0F, 0.3F);
    (void)screen_width; (void)screen_height;
    SetShaderValue(s.present, s.present_texel, texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(s.present, s.present_sharpen, &sharpen, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(s.present);
    return true;
}

void present_end() { EndShaderMode(); }

void shading_shutdown() {
    auto& s = state();
    if (!s.ready) return;
    UnloadShader(s.lit);
    UnloadShader(s.flat);
    UnloadShader(s.surface);
    if (usable(s.present)) UnloadShader(s.present);
    s = State{};
}

bool shading_enabled() { return state().ready; }

void shade_model(Model& model) {
    auto& s = state();
    if (!s.ready) return;
    bool normals = true;
    for (int i = 0; i < model.meshCount; ++i) normals &= model.meshes[i].normals != nullptr;
    for (int i = 0; i < model.materialCount; ++i) {
        auto& material = model.materials[i];
        if (material.shader.id == rlGetShaderIdDefault()) material.shader = normals ? s.lit : s.flat;
        if (material.maps) texture_quality(material.maps[MATERIAL_MAP_DIFFUSE].texture);
    }
}

void shade_flat(Material& material) {
    auto& s = state();
    if (s.ready && material.shader.id == rlGetShaderIdDefault()) material.shader = s.flat;
}

void shading_frame(const world::sky::SkyState& sky) {
    auto& s = state();
    if (!s.ready) return;
#ifdef OUTLAND_CITYFIX
    const float bias = cityfix::pavement_bias(rlGetCullDistanceNear(), RL_CULL_DISTANCE_NEAR);
    if (bias != s.last_bias) {
        SetShaderValue(s.surface, s.bias_location, &bias, SHADER_UNIFORM_FLOAT);
        s.last_bias = bias;
    }
#endif
    // The sun: warm and strong when it is high, fading as it sets; the sky light a little blue,
    // the ground's bounce a little green. At night the world is darkened afterwards (the ambient
    // multiply), so here the light just goes flat.
    const float day = std::clamp(sky.daylight, 0.0F, 1.0F);
    const float height = std::clamp(sky.sun.y * 3, 0.0F, 1.0F) * day * (1 - .92F * sky.cover);   // (cloud takes the sun)
    const float sun[3]{sky.sun.x, sky.sun.y, sky.sun.z};
    const float sun_color[3]{sky.sun_color.r / 255.0F * .44F * height, sky.sun_color.g / 255.0F * .41F * height,
                             sky.sun_color.b / 255.0F * .36F * height};
    const float flat = 1 - height;   // with no sun, everything gets the same light
    const float sky_light[3]{.71F + .27F * flat, .73F + .25F * flat, .79F + .19F * flat};
    const float ground_light[3]{.56F + .41F * flat, .58F + .39F * flat, .53F + .44F * flat};
    // The haze: from 90 m, thickest by 700 m, never hiding everything; nearer and thicker in rain.
    const float fog[3]{90 - 55 * sky.rain, 1.0F / (610 - 250 * sky.rain), .72F + .04F * sky.cover + .10F * sky.rain};
    const Color horizon = world::sky::before_multiply(sky.horizon, sky.ambient);
    const float fog_color[3]{horizon.r / 255.0F, horizon.g / 255.0F, horizon.b / 255.0F};
    SetShaderValue(s.lit, s.lit_sun, sun, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.lit, s.lit_sun_color, sun_color, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.lit, s.lit_sky, sky_light, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.lit, s.lit_ground, ground_light, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.lit, s.lit_fog, fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.lit, s.lit_fog_color, fog_color, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.flat, s.flat_fog, fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.flat, s.flat_fog_color, fog_color, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.surface, s.surface_fog, fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.surface, s.surface_fog_color, fog_color, SHADER_UNIFORM_VEC3);
    SetShaderValue(s.surface, s.surface_wet, &sky.wet, SHADER_UNIFORM_FLOAT);   // (wet asphalt is darker)
}

void shading_begin() {
    if (state().ready) BeginShaderMode(state().flat);
}

void shading_end() {
    if (state().ready) EndShaderMode();
}

void shading_surface_begin() {
    if (state().ready) BeginShaderMode(state().surface);
}

void shading_surface_end() {
    if (state().ready) BeginShaderMode(state().flat);   // (back to the world pass's own)
}

void shade_surface(Material& material) {
    auto& s = state();
    if (s.ready) material.shader = s.surface;
}

// (The few GL calls raylib doesn't wrap, looked up from the driver at run time: raylib's own loader
// isn't exported.)
#if !defined(__ANDROID__) && !defined(__EMSCRIPTEN__)
namespace {
#if defined(_WIN32) && !defined(_WIN64)
#define OUTLAND_GL_CALL __stdcall
#else
#define OUTLAND_GL_CALL
#endif
void* gl_function(const char* name) {
#if defined(_WIN32)
    // (Some drivers answer 1, 2, 3 or -1 for "no such function".)
    void* found = wglGetProcAddress(name);
    const auto value = reinterpret_cast<std::intptr_t>(found);
    return value >= -1 && value <= 3 ? nullptr : found;
#else
    // GL is already loaded (GLFW opened it, privately: RTLD_DEFAULT can't see it): its loader, or
    // the function itself.
    using Loader = void* (*)(const unsigned char*);
    for (const char* library : {"libGLX.so.0", "libGL.so.1", "libGL.so", "libEGL.so.1", "/System/Library/Frameworks/OpenGL.framework/OpenGL"})
        if (void* handle = dlopen(library, RTLD_NOW | RTLD_NOLOAD)) {
            void* found = nullptr;
            for (const char* entry : {"glXGetProcAddressARB", "glXGetProcAddress", "eglGetProcAddress"})
                if (!found)
                    if (auto* loader = reinterpret_cast<Loader>(dlsym(handle, entry))) found = loader(reinterpret_cast<const unsigned char*>(name));
            if (!found) found = dlsym(handle, name);
            dlclose(handle);
            if (found) return found;
        }
    return dlsym(RTLD_DEFAULT, name);
#endif
}
}
#endif

void deepen_depth_texture(unsigned id, int width, int height) {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    (void)id; (void)width; (void)height;
#else
    constexpr unsigned texture_2d = 0x0DE1, depth24 = 0x81A6, depth = 0x1902, unsigned_int = 0x1405;
#if defined(_WIN32)
    const auto image = &glTexImage2D;   // (OpenGL 1.1: exported by opengl32 itself, not by wglGetProcAddress)
#else
    using Image = void (*)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*);
    static const auto image = reinterpret_cast<Image>(gl_function("glTexImage2D"));
    if (!image) return;
#endif
    rlEnableTexture(id);
    image(texture_2d, 0, static_cast<int>(depth24), width, height, 0, depth, unsigned_int, nullptr);
    rlDisableTexture();
#endif
}

int deepen_depth(RenderTexture2D& target) {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    (void)target;
    return 0;
#else
    constexpr unsigned renderbuffer = 0x8D41, depth24 = 0x81A6, depth_size = 0x8D54;   // GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, GL_RENDERBUFFER_DEPTH_SIZE
    using Gen = void(OUTLAND_GL_CALL*)(int, unsigned*);
    using Delete = void(OUTLAND_GL_CALL*)(int, const unsigned*);
    using Bind = void(OUTLAND_GL_CALL*)(unsigned, unsigned);
    using Storage = void(OUTLAND_GL_CALL*)(unsigned, unsigned, int, int);
    using Parameter = void(OUTLAND_GL_CALL*)(unsigned, unsigned, int*);
    static const auto gen = reinterpret_cast<Gen>(gl_function("glGenRenderbuffers"));
    static const auto remove = reinterpret_cast<Delete>(gl_function("glDeleteRenderbuffers"));
    static const auto bind = reinterpret_cast<Bind>(gl_function("glBindRenderbuffer"));
    static const auto storage = reinterpret_cast<Storage>(gl_function("glRenderbufferStorage"));
    static const auto parameter = reinterpret_cast<Parameter>(gl_function("glGetRenderbufferParameteriv"));
    if (!gen || !remove || !bind || !storage || !parameter || target.id == 0) return 0;
    const auto bits = [&](unsigned id) {
        int value = 0;
        bind(renderbuffer, id);
        parameter(renderbuffer, depth_size, &value);
        bind(renderbuffer, 0);
        return value;
    };
    const unsigned old = target.depth.id;
    const int before = old ? bits(old) : 0;
    if (before >= 24) return before;
    unsigned deeper = 0;
    gen(1, &deeper);
    if (!deeper) return before;
    bind(renderbuffer, deeper);
    storage(renderbuffer, depth24, target.texture.width, target.texture.height);
    bind(renderbuffer, 0);
    rlFramebufferAttach(target.id, deeper, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    if (!rlFramebufferComplete(target.id)) {
        if (old) rlFramebufferAttach(target.id, old, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
        remove(1, &deeper);
        return before;
    }
    if (old) remove(1, &old);
    target.depth.id = deeper;
    return bits(deeper);
#endif
}

} // namespace outland::engine::render
