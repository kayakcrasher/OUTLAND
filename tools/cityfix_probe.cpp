// Desktop diagnostic. Run from repository root with an OpenGL display.
// The narrow lens magnifies the facade while retaining real projection depth.
#include "outland/engine/render/WorldShading.hpp"
#include "outland/render/cityfix/Depth.hpp"
#include <rlgl.h>
#include <cmath>
#include <cstdio>
#include <cstring>

int main(int argc, char** argv) {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(720, 480, "Verda facade depth check");
    if (!IsWindowReady()) return 1;
    auto target = LoadRenderTexture(720, 480);
    if (outland::engine::render::deepen_depth(target) < 24) return 2;
    auto model = LoadModel(argc > 1 ? argv[1] : "assets/verda/city/north/walkup_brown_mural_verda.glb");
    if (!IsModelValid(model)) return 3;
    const auto bounds = GetModelBoundingBox(model);
    const float x = (bounds.max.x + bounds.min.x) / 2;
    const float y = (bounds.max.y + bounds.min.y) / 2;
    for (const double clip : {.05, outland::cityfix::near_plane(0, 0, true, false, .05),
                              outland::cityfix::near_plane(0, 0, false, false, .05)}) {
        rlSetClipPlanes(clip, 4000);
        int total = 0;
        Image previous{};
        for (int frame = 0; frame < 22; ++frame) {
            const float distance = 178 + frame * .018F;
            Camera3D camera{{x,y,bounds.min.z-distance},{x,y,0},{0,1,0},
                            static_cast<float>(std::atan(8.0/distance)*2*RAD2DEG), CAMERA_PERSPECTIVE};
            BeginTextureMode(target);
            ClearBackground(SKYBLUE);
            BeginMode3D(camera);
            DrawModel(model, {0,0,0}, 1, WHITE);
            EndMode3D();
            EndTextureMode();
            Image image = LoadImageFromTexture(target.texture);
            if (!image.data || image.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) return 4;
            if (!frame) {
                ImageFlipVertical(&image);
                ExportImage(image, TextFormat("facade-%d.png", static_cast<int>(std::round(clip*100))));
                ImageFlipVertical(&image);
            } else {
                const auto* a = static_cast<unsigned char*>(previous.data);
                const auto* b = static_cast<unsigned char*>(image.data);
                for (int i = 0; i < image.width*image.height*4; i += 4)
                    if (std::memcmp(a+i, b+i, 4)) ++total;
                UnloadImage(previous);
            }
            previous = image;
        }
        UnloadImage(previous);
        std::printf("%.2f m near plane, %d changed pixels over 21 transitions\n", clip, total);
    }
    UnloadModel(model);
    UnloadRenderTexture(target);
    CloseWindow();
}
