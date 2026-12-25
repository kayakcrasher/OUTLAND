#include "outland/characters/GpuSkinning.hpp"
#include "GpuSkinningState.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <string>
#include <vector>

// The GL side of GPU skinning: the skinned shader and each mesh's bone buffers. install() hands
// these to GpuSkinning.cpp once the window is open.
namespace outland::characters::gpu_skinning {
namespace {
using detail::Entry;
using detail::entries;

// raylib binds these attribute names to these locations in every shader it links (rlgl.h), with or
// without SUPPORT_GPU_SKINNING; a mesh's VAO never uses them in a build without it.
constexpr unsigned int kIdsLocation = 7, kWeightsLocation = 8;

// raylib's default shader (characters are drawn with it: unlit), with the skinning in front.
// SKIN: the bone matrices reach the shader transposed on GLES (rlSetUniformMatrices cannot ask
// WebGL to transpose), so there the vector multiplies from the left.
constexpr const char* kVertexBody = R"(
IN vec3 vertexPosition;
IN vec2 vertexTexCoord;
IN vec4 vertexColor;
IN vec4 vertexBoneIndices;
IN vec4 vertexBoneWeights;
uniform mat4 mvp;
uniform mat4 boneMatrices[MAX_BONES];
OUT vec2 fragTexCoord;
OUT vec4 fragColor;
void main()
{
    vec4 p = vec4(vertexPosition, 1.0);
    vec4 skinned =
        vertexBoneWeights.x*SKIN(boneMatrices[int(vertexBoneIndices.x)], p) +
        vertexBoneWeights.y*SKIN(boneMatrices[int(vertexBoneIndices.y)], p) +
        vertexBoneWeights.z*SKIN(boneMatrices[int(vertexBoneIndices.z)], p) +
        vertexBoneWeights.w*SKIN(boneMatrices[int(vertexBoneIndices.w)], p);
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp*vec4(skinned.xyz, 1.0);
}
)";
constexpr const char* kFragmentBody = R"(
IN vec2 fragTexCoord;
IN vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
void main()
{
    vec4 texelColor = TEXTURE(texture0, fragTexCoord);
    FRAG_COLOR = texelColor*colDiffuse*fragColor;
}
)";

struct State {
    bool tried{false};
    Shader shader{};
    int bones{0};                 // the shader's array size; the last slot is always identity
    unsigned int ids{kIdsLocation}, weights{kWeightsLocation};
};
State& state() { static State s; return s; }

std::string source(const char* body, bool vertex, int bones) {
    const int version = rlGetVersion();
    const bool gles = version == RL_OPENGL_ES_20 || version == RL_OPENGL_ES_30;
    std::string head;
    if (version == RL_OPENGL_33 || version == RL_OPENGL_43) {
        head = "#version 330\n#define TEXTURE texture\n";
        head += vertex ? "#define IN in\n#define OUT out\n" : "#define IN in\nout vec4 finalColor;\n#define FRAG_COLOR finalColor\n";
    } else if (version == RL_OPENGL_ES_30) {
        head = vertex ? "#version 300 es\nprecision highp float;\n#define TEXTURE texture\n#define IN in\n#define OUT out\n"
                      : "#version 300 es\nprecision mediump float;\n#define TEXTURE texture\n#define IN in\nout vec4 finalColor;\n#define FRAG_COLOR finalColor\n";
    } else {
        head = version == RL_OPENGL_21 ? "#version 120\n" : vertex ? "#version 100\nprecision highp float;\n" : "#version 100\nprecision mediump float;\n";
        head += "#define TEXTURE texture2D\n";
        head += vertex ? "#define IN attribute\n#define OUT varying\n" : "#define IN varying\n#define FRAG_COLOR gl_FragColor\n";
    }
    if (vertex) {
        head += "#define MAX_BONES " + std::to_string(bones) + "\n";
        head += gles ? "#define SKIN(m, p) ((p)*(m))\n" : "#define SKIN(m, p) ((m)*(p))\n";
    }
    return head + body;
}

bool usable(const Shader& shader) { return shader.id != 0 && shader.id != rlGetShaderIdDefault(); }

// Compile once: 128 bones where the driver has the uniforms for them, else 64.
bool ready() {
    auto& s = state();
    if (s.tried) return s.bones > 0;
    s.tried = true;
    if (rlGetVersion() == RL_OPENGL_SOFTWARE || rlGetVersion() == RL_OPENGL_11) return false;
    for (const int bones : {128, 64}) {
        const auto vs = source(kVertexBody, true, bones), fs = source(kFragmentBody, false, bones);
        Shader shader = LoadShaderFromMemory(vs.c_str(), fs.c_str());
        if (!usable(shader)) continue;
        const int ids = GetShaderLocationAttrib(shader, "vertexBoneIndices");
        const int weights = GetShaderLocationAttrib(shader, "vertexBoneWeights");
        // The spare last slot: meshes with no bone data of their own are drawn through it.
        const int spare = GetShaderLocation(shader, ("boneMatrices[" + std::to_string(bones - 1) + "]").c_str());
        if (ids < 0 || weights < 0 || spare < 0 || shader.locs[SHADER_LOC_MATRIX_BONETRANSFORMS] < 0) { UnloadShader(shader); continue; }
        SetShaderValueMatrix(shader, spare, MatrixIdentity());
        s.shader = shader; s.bones = bones;
        s.ids = static_cast<unsigned int>(ids); s.weights = static_cast<unsigned int>(weights);
        TraceLog(LOG_INFO, "OUTLAND GPU skinning: on (up to %d bones a rig)", bones - 1);
        return true;
    }
    TraceLog(LOG_WARNING, "OUTLAND GPU skinning: the shader did not compile; characters stay on CPU skinning");
    return false;
}

bool attach_model(Model& model) {
    if (!model.meshes || model.meshCount <= 0) return false;
    auto [found, added] = entries().try_emplace(model.meshes);
    if (!added) return found->second.ok;
    Entry& entry = found->second;   // (stays "not attached" if anything below says no)
    if (!ready()) return false;
    const auto& s = state();
    // The rig must fit below the spare slot, every mesh must have a VAO to hold the buffers, and
    // every material must still be on raylib's default shader (one with its own stays as it is).
    if (model.skeleton.boneCount <= 0 || model.skeleton.boneCount > s.bones - 1 || !model.boneMatrices) return false;
    bool skinned = false;
    for (int m = 0; m < model.meshCount; ++m) {
        const Mesh& mesh = model.meshes[m];
        if (mesh.vaoId == 0 || !mesh.vboId || !mesh.vertices || mesh.vertexCount <= 0) return false;
        skinned |= mesh.boneIndices && mesh.boneWeights;
    }
    if (!skinned) return false;
    for (int i = 0; i < model.materialCount; ++i)
        if (model.materials[i].shader.id != rlGetShaderIdDefault()) return false;
    for (int m = 0; m < model.meshCount; ++m) {
        Mesh& mesh = model.meshes[m];
        const auto count = static_cast<std::size_t>(mesh.vertexCount);
        std::vector<unsigned char> spare_ids;
        std::vector<float> spare_weights;
        const unsigned char* ids = mesh.boneIndices;
        const float* weights = mesh.boneWeights;
        if (!ids || !weights) {
            // No bone data: raylib leaves such a mesh unskinned; here it rides the identity slot.
            spare_ids.assign(count * 4, static_cast<unsigned char>(s.bones - 1));
            spare_weights.assign(count * 4, 0.0F);
            for (std::size_t v = 0; v < count; ++v) spare_weights[v * 4] = 1.0F;
            ids = spare_ids.data(); weights = spare_weights.data();
        }
        if (!rlEnableVertexArray(mesh.vaoId)) {   // (no VAOs on this driver: the CPU keeps it)
            for (const auto id : entry.buffers) rlUnloadVertexBuffer(id);
            entry.buffers.clear();
            return false;
        }
        const unsigned int id_buffer = rlLoadVertexBuffer(ids, static_cast<int>(count * 4), false);
        rlSetVertexAttribute(s.ids, 4, RL_UNSIGNED_BYTE, false, 0, 0);
        rlEnableVertexAttribute(s.ids);
        const unsigned int weight_buffer = rlLoadVertexBuffer(weights, static_cast<int>(count * 4 * sizeof(float)), false);
        rlSetVertexAttribute(s.weights, 4, RL_FLOAT, false, 0, 0);
        rlEnableVertexAttribute(s.weights);
        rlDisableVertexArray();
        entry.buffers.push_back(id_buffer);
        entry.buffers.push_back(weight_buffer);
    }
    // The bind pose back in the position and normal buffers: CPU skinning may have left a pose there.
    for (int m = 0; m < model.meshCount; ++m) {
        const Mesh& mesh = model.meshes[m];
        const int bytes = mesh.vertexCount * 3 * static_cast<int>(sizeof(float));
        rlUpdateVertexBuffer(mesh.vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION], mesh.vertices, bytes, 0);
        if (mesh.normals && mesh.vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL])
            rlUpdateVertexBuffer(mesh.vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL], mesh.normals, bytes, 0);
    }
    for (int i = 0; i < model.materialCount; ++i) model.materials[i].shader = s.shader;
    entry.ok = true;
    return true;
}

void release_model(Model& model, Entry& entry) {
    for (const auto id : entry.buffers) rlUnloadVertexBuffer(id);
    entry.buffers.clear();
    if (entry.ok)
        for (int i = 0; i < model.materialCount; ++i)
            if (model.materials[i].shader.id == state().shader.id) model.materials[i].shader = Shader{rlGetShaderIdDefault(), rlGetShaderLocsDefault()};
}

int bones() { return state().bones; }
} // namespace

void install() {
    auto& b = detail::backend();
    b.attach = attach_model;
    b.release = release_model;
    b.max_bones = bones;
}

void shutdown() {
    detail::backend() = {};
    entries().clear();
    auto& s = state();
    if (usable(s.shader)) UnloadShader(s.shader);
    s = State{};
}

}
