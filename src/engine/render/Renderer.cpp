#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Highlands.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/game/fora_haveno/Families.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/fora_haveno/Light.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#endif
#ifdef OUTLAND_TOWBOAT
#include "outland/game/towboat/Towboat.hpp"
#endif
#ifdef OUTLAND_RESCUE
#include "outland/game/rescue/Scene.hpp"
#endif
#ifdef OUTLAND_LONE_FARM
#include "outland/world/lone_farm/Farm.hpp"
#endif
#ifdef OUTLAND_CROPS
#include "outland/world/crops/Crops.hpp"
#endif
#ifdef OUTLAND_PAVEMENTS
#include "outland/world/pavements/Pavements.hpp"
#endif
#ifdef OUTLAND_DRIVEWAYS
#include "outland/world/driveways/Lamps.hpp"
#endif
#ifdef OUTLAND_WORKSHOP
#include "outland/game/workshop/Shop.hpp"
#endif
#ifdef OUTLAND_PARISH
#include "outland/game/parish/Parish.hpp"
#endif
#ifdef OUTLAND_COUNTERS
#include "outland/game/counters/Staff.hpp"
#endif
#ifdef OUTLAND_QUAY
#include "outland/world/quay/Approach.hpp"
#endif
#ifdef OUTLAND_ROKA
#include "outland/game/roka/Air.hpp"
#include "outland/game/roka/Night.hpp"
#include "outland/world/roka/Park.hpp"
#include "outland/world/roka/Works.hpp"
#endif
#ifdef OUTLAND_REPAIRS
#include "outland/game/repairs/Jukebox.hpp"
#endif
#ifdef OUTLAND_REPAIRS
#include "outland/world/repairs/Pier.hpp"
#endif
#ifdef OUTLAND_GRADE
#include "outland/world/grade/Street.hpp"
#endif
#ifdef OUTLAND_STREET_FURNITURE
#include "outland/world/street_furniture/Furniture.hpp"
#endif
#ifdef OUTLAND_SIDEWALKS
#include "outland/world/sidewalks/Paving.hpp"
#endif
#ifdef OUTLAND_STREETSCAPE
#include "outland/game/streetscape/Motion.hpp"
#include "outland/game/streetscape/Street.hpp"
#endif
#ifdef OUTLAND_CITYFIX
#include "outland/render/cityfix/Depth.hpp"
#endif
#ifdef OUTLAND_WAYFINDER
#include "outland/game/wayfinder/Hud.hpp"
#endif
#ifdef OUTLAND_STAIRS
#include "outland/game/stairs/Camera.hpp"
#endif
#include "outland/game/vehicles/Cabin.hpp"
#include "outland/input/NativeTouch.hpp"
#include "outland/platform/Runtime.hpp"
#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/engine/render/FrameBench.hpp"
#ifdef OUTLAND_KIT_BAKE
#include "outland/engine/render/KitBake.hpp"
#endif
#ifdef OUTLAND_COAST
#include "outland/world/kabo/Kabo.hpp"
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/engine/render/Renderer.hpp"
#include "outland/characters/GpuSkinning.hpp"
#include "outland/engine/audio/EnvironmentAudio.hpp"
#include "outland/game/combat/CombatRenderer.hpp"
#include "outland/game/combat/CombatFeedback.hpp"
#include "outland/engine/audio/GunAudio.hpp"
#include "outland/game/combat/Grenades.hpp"
#include "outland/game/combat/Sights.hpp"
#include "outland/game/build/BuildMode.hpp"
#include "outland/game/hud/Instruments.hpp"
#include "outland/game/ai/BotDrivers.hpp"
#include "outland/game/casino/PokerTable.hpp"
#include "outland/game/mafia/Mafio.hpp"
#include "outland/game/mafia/Territory.hpp"
#include "outland/game/mafia/Endgame.hpp"
#include "outland/game/mafia/GangLogos.hpp"
#include "outland/game/career/Career.hpp"
#include "outland/game/career/Backup.hpp"
#include "outland/game/career/RoutineCalls.hpp"
#include "outland/game/street/StreetEvents.hpp"
#include "outland/game/career/Armory.hpp"
#include "outland/game/law/HitAndRun.hpp"
#include "outland/game/law/JailTerms.hpp"
#include "outland/game/law/PrisonYard.hpp"
#include "outland/game/law/Contraband.hpp"
#include "outland/game/career/TrainingCamp.hpp"
#include "outland/game/career/CampRenderer.hpp"
#include "outland/game/life/WalkingMan.hpp"
#include "outland/game/life/Roadhouse.hpp"
#include "outland/game/ranch/Ranches.hpp"
#include "outland/game/freight/Freight.hpp"
#include "outland/game/towing/Towing.hpp"
#include "outland/game/freight/Trucking.hpp"
#include "outland/game/pizza/Picolando.hpp"
#include "outland/world/Policio.hpp"
#ifdef OUTLAND_POLICE_HQ
#include "outland/game/police-hq/Glow.hpp"
#endif
#include "outland/game/player/PlayerStats.hpp"
#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/ArrivalUI.hpp"
#include "outland/game/campaign/LongRoad.hpp"
#include "outland/world/SovagejoCounty.hpp"
#include "outland/game/campaign/Chapters.hpp"
#include "outland/game/campaign/Life.hpp"
#include "outland/game/royale/Medals.hpp"
#include "outland/game/royale/Progression.hpp"
#include "outland/game/royale/SupplyDrops.hpp"
#include "outland/game/TouchLayoutEditor.hpp"
#include <ctime>
#include <sstream>
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/game/mafia/MafioRenderer.hpp"
#include "outland/game/services/EmergencyServices.hpp"
#include "outland/game/ZoneWall.hpp"
#include "outland/game/inventory/LootSave.hpp"
#include "outland/game/inventory/LootSession.hpp"
#include "outland/game/inventory/LootUI.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/game/vehicles/VehicleRenderer.hpp"
#include "outland/game/vehicles/VehicleAudio.hpp"
#include "outland/game/radio/RadioAudio.hpp"
#include "outland/game/career/Crew.hpp"
#include "outland/game/career/Callouts.hpp"
#include "outland/assets/ModelCache.hpp"
#ifdef OUTLAND_HOMESTEAD
#include "outland/world/homestead/Homes.hpp"
#include "outland/world/homestead/Board.hpp"
#endif
#ifdef OUTLAND_SKYLINE
#include "outland/game/skyline/Glow.hpp"
#include "outland/game/skyline/Kristala.hpp"
#include "outland/world/skyline/Towers.hpp"
#endif
#include "outland/engine/render/WorldShading.hpp"
#include "outland/engine/render/FrameTimings.hpp"
#include "outland/engine/render/RenderScale.hpp"
#include "outland/engine/render/StaticWorld.hpp"

#include "outland/input/InputSystem.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/PointerEvents.hpp"
#include <unordered_set>
#include "outland/input/TouchHUD.hpp"
#include "outland/game/GameMode.hpp"
#include "outland/game/HomeScreen.hpp"
#include "outland/game/ModeRules.hpp"
#include "outland/game/ModeSession.hpp"
#include "outland/game/PlayUI.hpp"
#include "outland/game/MapScreen.hpp"
#include "outland/game/PauseMenu.hpp"
#include "outland/game/feel/Haptics.hpp"
#include "outland/game/fishing/Fishing.hpp"
#ifdef OUTLAND_WATERFRONT
#include "outland/game/waterfront/Harbour.hpp"
#endif
#include "outland/game/transit/BusLine.hpp"
#include "outland/game/transit/Levita.hpp"
#include "outland/world/Zones.hpp"
#include <optional>
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/life/Verdans.hpp"
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/game/aircraft/HelicopterDrop.hpp"
#include "outland/game/aircraft/DropRenderer.hpp"
#include "outland/game/economy/Penthouse.hpp"
#ifdef OUTLAND_STELA
#include "outland/game/stela/Lift.hpp"
#endif
#include "outland/game/economy/SkyMansion.hpp"
#include "outland/game/economy/SkyPenthouse.hpp"
#ifdef OUTLAND_BANKA
#include "outland/game/banka/Bank.hpp"
#endif
#include "outland/world/SkyTower.hpp"
#include "outland/game/economy/Stash.hpp"
#include "outland/world/ParkingGarage.hpp"
#include "outland/world/Marina.hpp"
#include "outland/world/BoatRamps.hpp"
#include "outland/world/HomeGarage.hpp"
#include "outland/world/Aquarium.hpp"
#include "outland/game/aquarium/Aquarium.hpp"
#include "outland/world/NorthQuarter.hpp"
#ifdef OUTLAND_LUMA_PORT
#include "outland/game/luma-port/Glow.hpp"
#include "outland/game/luma-port/Terminal.hpp"
#endif
#include "outland/world/Harbour.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/game/sports/BallGame.hpp"
#include "outland/game/sports/League.hpp"
#include "outland/game/economy/Homes.hpp"
#include "outland/game/sound/SoundBus.hpp"
#include "outland/world/navigation/NavGrid.hpp"
#include "outland/world/sky/DayNight.hpp"
#include "outland/game/law/Justice.hpp"
#include "outland/dev/DevLab.hpp"
#include "outland/creator/CreatorMapIO.hpp"

#ifdef OUTLAND_DEV_TOOLS
#include "outland/creator/CreatorController.hpp"
#include "outland/creator/CreatorTouchUI.hpp"
#include "outland/creator/CreatorSession.hpp"
#endif
#include "outland/characters/CharacterRenderer.hpp"
#include "outland/game/combat/Health.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainWorld.hpp"
#include "outland/world/terrain/TerrainEdits.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/foliage/FoliageSystem.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/physics/MeshCollision.hpp"

#include "outland/game/culture/SignRenderer.hpp"
#include "outland/engine/render/SignalRender.hpp"
#include "outland/game/culture/Faith.hpp"
#include "outland/game/culture/Gossip.hpp"
#include "outland/game/racing/StreetRace.hpp"
#include "outland/game/campaign/Phone.hpp"
#include "outland/world/Highways.hpp"
#include "outland/game/services/HighwayPatrol.hpp"
#include "outland/game/interiors/Furnishing.hpp"
#include "outland/game/wardrobe/StoreUI.hpp"
#include "outland/game/autos/Autos.hpp"
#include "outland/game/autos/AutoMenu.hpp"
#ifdef OUTLAND_TRANSPORTO
#include "outland/game/transporto/Depot.hpp"
#include "outland/game/transporto/Glow.hpp"
#endif
#include "outland/world/MotorTrade.hpp"
#include "outland/world/Supermarkets.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/LanScreen.hpp"
#include "outland/game/lan/LanPlay.hpp"
#include "outland/game/lan/SquadRevive.hpp"
#include "outland/net/LanSession.hpp"
#include <random>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cctype>
#include <limits>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <array>
#include <filesystem>
#include <unordered_map>
#include "outland/input/Prompts.hpp"
#include "outland/world/StatePrison.hpp"
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)

namespace outland::engine {

namespace {

// Every line of HUD text the renderer draws or measures names the interact button where it says
// "USE" ("[E] to talk", "[Y] to talk"; touch keeps the on-screen USE button's name): raylib's text
// functions are routed through input::prompts for this file only (the label is set each frame
// from the input device). Measuring goes through the same filter, so boxes fit the drawn text.
void keyed_draw_text(const char* text,int x,int y,int size,Color colour) {DrawText(input::prompts::with_keys(text),x,y,size,colour);}
void keyed_draw_text_ex(Font font,const char* text,Vector2 at,float size,float spacing,Color colour) {
    DrawTextEx(font,input::prompts::with_keys(text),at,size,spacing,colour);
}
int keyed_measure_text(const char* text,int size) {return MeasureText(input::prompts::with_keys(text),size);}
Vector2 keyed_measure_text_ex(Font font,const char* text,float size,float spacing) {return MeasureTextEx(font,input::prompts::with_keys(text),size,spacing);}
#undef DrawText
#undef DrawTextEx
#undef MeasureText
#undef MeasureTextEx
#define DrawText keyed_draw_text
#define DrawTextEx keyed_draw_text_ex
#define MeasureText keyed_measure_text
#define MeasureTextEx keyed_measure_text_ex

// Where the player stands on stepping off a bus: on the kerb, toward the nearest stop's shelter.
Vector3 bus_exit_point(const game::transit::BusLine& line,int index,const world::VerdaRegion& region) {
    const auto& bus=line.buses()[static_cast<std::size_t>(index)];
    Vector3 kerb=bus.position;
    float nearest=1e9F;
    for(const auto& stop:line.stops())
        if(const float d=Vector3Distance(stop.kerb,bus.position);d<nearest) {nearest=d;kerb=stop.shelter;}
    Vector3 out=Vector3Subtract(kerb,bus.position);out.y=0;
    out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{1,0,0};
    Vector3 at=Vector3Add(bus.position,Vector3Scale(out,3.0F));
    at.y=world::physics::WorldCollision::ground_height({at.x,bus.position.y+2,at.z},bus.position.y+2,region);
    if(!std::isfinite(at.y)) at.y=world::terrain::TerrainHeight::sample(at.x,at.z);
    return at;
}

assets::ModelCache& world_asset_model_cache() {
    static assets::ModelCache cache;
    return cache;
}

// Window glass and painted fake-interior panels are knocked out of building models, so what
// players see matches MeshCollision: every window is an opening for movement, sight and bullets.
void knock_out_windows(const std::string& path, Model& model) {
    const auto* shape = world::physics::MeshCollisionLibrary::get(path);
    if (!shape || shape->knocked_out == 0) return;
    if (static_cast<int>(shape->mesh_knocked_out.size()) != model.meshCount) {
        TraceLog(LOG_WARNING, "OUTLAND window knock-out skipped (mesh order differs): %s", path.c_str());
        return;
    }
    // Partly knocked-out meshes: collapse those triangles to a point and re-upload the indices.
    for (int i = 0; i < model.meshCount; ++i) {
        const auto& gone = shape->mesh_knocked_triangles[static_cast<std::size_t>(i)];
        Mesh& mesh = model.meshes[i];
        if (gone.empty() || shape->mesh_knocked_out[static_cast<std::size_t>(i)]) continue;
        if (mesh.indices) {
            for (const auto t : gone) if (static_cast<int>(t) < mesh.triangleCount) mesh.indices[t * 3 + 1] = mesh.indices[t * 3 + 2] = mesh.indices[t * 3];
            rlUpdateVertexBufferElements(mesh.vboId[RL_DEFAULT_SHADER_ATTRIB_LOCATION_INDICES], mesh.indices, mesh.triangleCount * 3 * static_cast<int>(sizeof(unsigned short)), 0);
        } else if (mesh.vertices) {
            for (const auto t : gone) if (static_cast<int>(t) < mesh.triangleCount)
                for (int corner = 1; corner < 3; ++corner) for (int axis = 0; axis < 3; ++axis)
                    mesh.vertices[(t * 3 + corner) * 3 + axis] = mesh.vertices[t * 9 + axis];
            UpdateMeshBuffer(mesh, 0, mesh.vertices, mesh.vertexCount * 3 * static_cast<int>(sizeof(float)), 0);
        }
    }
    int kept = 0;
    for (int i = 0; i < model.meshCount; ++i) {
        if (shape->mesh_knocked_out[static_cast<std::size_t>(i)]) { UnloadMesh(model.meshes[i]); continue; }
        model.meshes[kept] = model.meshes[i];
        model.meshMaterial[kept] = model.meshMaterial[i];
        ++kept;
    }
    model.meshCount = kept;
}

// The Building Parts kit's walls, floors and roofs are single planes with no thickness, faced one
// way: drawn with back-face culling they vanish from the other side, so modular shops and houses
// look unbuilt from the street. Give each such mesh a back side (the same triangles, wound the
// other way, normals flipped).
void double_sided(Model& model) {
    for (int i = 0; i < model.meshCount; ++i) {
        Mesh& old = model.meshes[i];
        if (!old.vertices || old.vertexCount <= 0 || old.vertexCount * 2 > 65535) continue;
        const int vertices = old.vertexCount, triangles = old.triangleCount;
        Mesh mesh{};
        mesh.vertexCount = vertices * 2;
        mesh.triangleCount = triangles * 2;
        const auto copy = [&](const float* from, int components, bool flip) -> float* {
            if (!from) return nullptr;
            auto* out = static_cast<float*>(RL_MALLOC(sizeof(float) * static_cast<std::size_t>(components * vertices * 2)));
            for (int v = 0; v < vertices * components; ++v) { out[v] = from[v]; out[v + vertices * components] = flip ? -from[v] : from[v]; }
            return out;
        };
        mesh.vertices = copy(old.vertices, 3, false);
        mesh.normals = copy(old.normals, 3, true);
        mesh.texcoords = copy(old.texcoords, 2, false);
        mesh.texcoords2 = copy(old.texcoords2, 2, false);
        if (old.colors) {
            mesh.colors = static_cast<unsigned char*>(RL_MALLOC(static_cast<std::size_t>(4 * vertices * 2)));
            std::memcpy(mesh.colors, old.colors, static_cast<std::size_t>(4 * vertices));
            std::memcpy(mesh.colors + 4 * vertices, old.colors, static_cast<std::size_t>(4 * vertices));
        }
        mesh.indices = static_cast<unsigned short*>(RL_MALLOC(sizeof(unsigned short) * static_cast<std::size_t>(triangles * 6)));
        for (int t = 0; t < triangles; ++t)
            for (int corner = 0; corner < 3; ++corner) {
                const int index = old.indices ? old.indices[t * 3 + corner] : t * 3 + corner;
                mesh.indices[t * 3 + corner] = static_cast<unsigned short>(index);
                mesh.indices[(triangles + t) * 3 + (2 - corner)] = static_cast<unsigned short>(index + vertices);
            }
        UploadMesh(&mesh, false);
        UnloadMesh(old);
        model.meshes[i] = mesh;
    }
}

struct WorldDrawStats { int models{0}, meshes{0}; double region{0}, assets{0}, cars{0}, signs{0}, bots{0}, npcs{0}, vehicles{0}; };
WorldDrawStats& world_draw_stats() { static WorldDrawStats stats; return stats; }
Model* get_world_asset_model(const std::string& path, const characters::CharacterRegistry& registry);

#ifdef OUTLAND_DEV_TOOLS
// 3D previews for the Creator asset browser. Cards ask for a preview; missing ones are queued and
// rendered a couple per frame before drawing starts, so paging never stalls a phone.
class AssetThumbnails {
public:
    ~AssetThumbnails() { for (auto& [id, entry] : entries_) if (entry.texture.id) UnloadRenderTexture(entry.texture); }
    const Texture2D* get(const creator::CreatorAssetDefinition& asset) {
        if (asset.model_path.empty()) return nullptr;
        auto found = entries_.find(asset.id);
        if (found == entries_.end()) {
            if (std::find_if(queue_.begin(), queue_.end(), [&](const auto& q) { return q.first == asset.id; }) == queue_.end())
                queue_.emplace_back(asset.id, asset.model_path);
            return nullptr;
        }
        found->second.used = ++clock_;
        return found->second.texture.id ? &found->second.texture.texture : nullptr;
    }
    void render_pending(const characters::CharacterRegistry& registry, int budget = 2) {
        while (budget-- > 0 && !queue_.empty()) {
            const auto [id, path] = queue_.front();
            queue_.erase(queue_.begin());
            Entry entry{{}, ++clock_};
            if (Model* model = get_world_asset_model(path, registry)) {
                const auto bounds = assets::transformed_model_bounds(*model);
                const Vector3 size = Vector3Subtract(bounds.max, bounds.min);
                const float radius = std::max(.2F, Vector3Length(size) * .5F);
                const Vector3 centre = Vector3Scale(Vector3Add(bounds.min, bounds.max), .5F);
                Camera3D camera{};
                camera.fovy = 30; camera.projection = CAMERA_PERSPECTIVE; camera.up = {0, 1, 0};
                camera.target = centre;
                camera.position = Vector3Add(centre, Vector3Scale(Vector3Normalize({.85F, .6F, -1.1F}), radius / std::sin(15 * DEG2RAD) * 1.05F));
                entry.texture = LoadRenderTexture(160, 120);
                BeginTextureMode(entry.texture);
                ClearBackground({58, 64, 62, 255});
                BeginMode3D(camera);
                DrawModel(*model, {0, 0, 0}, 1, WHITE);
                EndMode3D();
                EndTextureMode();
            }
            else if(world_asset_model_cache().deferred()) {
                queue_.emplace_back(id,path);break; // retry, never cache a deferred preview as missing
            }
            if (entries_.size() >= 96) {
                auto oldest = std::min_element(entries_.begin(), entries_.end(), [](const auto& a, const auto& b) { return a.second.used < b.second.used; });
                if (oldest->second.texture.id) UnloadRenderTexture(oldest->second.texture);
                entries_.erase(oldest);
            }
            entries_.emplace(id, entry);
        }
    }
private:
    struct Entry { RenderTexture2D texture; std::uint64_t used; };
    std::unordered_map<std::string, Entry> entries_;
    std::vector<std::pair<std::string, std::string>> queue_;
    std::uint64_t clock_{0};
};
#endif

// The model the game draws for a world asset's model path: the replacements several features make
// (one place for the renderer and for OUTLAND_COLLISION_AUDIT, which checks it against collision).
std::string drawn_model_path(const std::string& path) {
#ifdef OUTLAND_STELA
    if (path==game::economy::Penthouse::model) return drawn_model_path(game::stela::detail);
#endif
#ifdef OUTLAND_WORKSHOP
    if(game::workshop::replaces(path)) return drawn_model_path(game::workshop::model);
#endif
#ifdef OUTLAND_HOMESTEAD
    if (const auto* home = world::homestead::model(path)) return drawn_model_path(*home);
#endif
#ifdef OUTLAND_SKYLINE
    if (const auto* tower = world::skyline::model(path)) return drawn_model_path(*tower);
#endif
#ifdef OUTLAND_LUMA_PORT
    if (path==game::luma::crane_id) return drawn_model_path(game::luma::crane_model);
    if (path==game::luma::apron_id) return drawn_model_path(game::luma::apron_model);
#endif
#ifdef OUTLAND_TRANSPORTO
    // Verda Transporto's hall, wherever the old depot stands (game::transporto::display, which also
    // swaps two parking slabs by position: flat, as solid as the slab they replace) (BUG-031).
    if (path==world::motor::depot_model) return drawn_model_path(game::transporto::building);
#endif
    return path;
}

Model* get_world_asset_model(const std::string& requested, const characters::CharacterRegistry& registry) {
    const std::string path = drawn_model_path(requested);
    const auto* character = registry.find_model(path);
    return world_asset_model_cache().load(path, [character, &path](Model& model) {
        if (character) return character->pool == characters::CharacterPool::Arms ||
            characters::CharacterRenderer::prepare(*character, model);
        knock_out_windows(path, model);
        if (path.find("/Building Parts/") != std::string::npos) double_sided(model);
        render::shade_model(model);
        return model.meshCount > 0;
    });
}

// The island's model-backed pieces, bucketed by 64 m cell (built once per change of the world, not
// walked whole every frame): a frame only looks at the cells round the camera, and each piece's
// facing is resolved once per model path.
struct WorldDrawCache {
    struct Item { Vector3 position; float centre_y, radius, reach_sq, yaw; int model; };
    struct Path { std::string path; float facing{0}; };   // (models are not held: the cache evicts and loads a few a frame)
    static constexpr float cell = 64;
    std::unordered_map<std::uint64_t, std::vector<Item>> cells;
    // Pieces 40 m or more across and 5 m tall (a bridge's spans, a quay's wall, a mole) are seen from much further off than
    // the rest: kept apart and drawn out to far_reach times the usual distance.
    static constexpr float far_footprint = 40, far_reach = 2.5F;
    std::vector<Item> far;
    std::vector<Path> paths;
    std::size_t signature{static_cast<std::size_t>(-1)};
    double built{-1e9};
    static std::uint64_t key(int x, int z) { return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32) | static_cast<std::uint32_t>(z); }
};
WorldDrawCache& world_draw_cache() { static WorldDrawCache cache; return cache; }

void draw_model_backed_world_assets(
    const world::VerdaRegion& region,
    const Vector3& camera_position,
    const characters::CharacterRegistry& registry,
    const ViewFrustum& view,
    float reach = 1.0F, [[maybe_unused]] bool skyline = false
) {
    // `reach` stretches the distance for buildings (high above the island in the drop).
    const float max_distance = 320.0F * std::clamp(reach, 1.0F, 3.0F);
    const float max_distance_sq = max_distance * max_distance;
    auto& cache = world_draw_cache();
    // Rebuilt when pieces come or go, and every few seconds anyway (an edit that moves one).
    std::size_t signature = 0;
    for (const auto& settlement : region.settlements()) signature = signature * 31 + settlement.assets.size();
#ifdef OUTLAND_KIT_BAKE
    // The modular kit buildings, merged a 64 m square at a time (docs/kit-bake.md). Never destroyed:
    // its meshes must not be unloaded after the window has closed.
    static auto* kit = new kit_bake::KitBake();
#ifdef OUTLAND_DEV_TOOLS
    // OUTLAND_DEV_KIT_BAKE=0: draw the pieces one by one, as before (to compare).
    static const bool baking = [] { const char* v = std::getenv("OUTLAND_DEV_KIT_BAKE"); return !(v && *v == '0'); }();
#else
    constexpr bool baking = true;
#endif
#endif
    if (signature != cache.signature || GetTime() - cache.built > 3) {
        cache.signature = signature;
        cache.built = GetTime();
        cache.cells.clear();
        cache.far.clear();
#ifdef OUTLAND_KIT_BAKE
        if (baking) kit->update(region, [](const std::string& path, Model& model) {
            knock_out_windows(path, model);   // (as get_world_asset_model readies its own)
            if (path.find("/Building Parts/") != std::string::npos) double_sided(model);
            render::shade_model(model);
            return model.meshCount > 0;
        });
#endif
        std::unordered_map<std::string, int> index;
        for (auto& path : cache.paths) index.emplace(path.path, static_cast<int>(&path - cache.paths.data()));
        for (const world::Settlement& settlement : region.settlements())
            for (const world::WorldAsset& asset : settlement.assets) {
                if (!asset.vehicle.definition.empty() || asset.model_path.empty()) continue;
#ifdef OUTLAND_KIT_BAKE
                if (kit->covers(asset)) continue;   // (drawn baked, below)
#endif
                // (The ship and her gangways come and go: drawn on her timetable - world::harbour.)
                if (asset.model_path.ends_with("civic/cargo_ship.glb") || asset.model_path.ends_with("civic/ship_brow.glb") ||
                    asset.model_path.ends_with("civic/cattle_gangway.glb")) continue;
                // (Garaĝo Okcidenta's roller door: drawn as far down as it is - Renderer, world::home_garage.)
                if (world::home_garage::by_door(asset.model_path)) continue;
#ifdef OUTLAND_TOWBOAT
                if (asset.model_path.ends_with("fora-haveno/city/towboat.glb")) continue;   // (at her berth or out: game::towboat)
#endif
#ifdef OUTLAND_WATERFRONT
                auto display=game::waterfront::display_model(asset.model_path);
#else
                auto display=asset.model_path;
#endif
#ifdef OUTLAND_BANKA
                if(asset.model_path==game::banka::office)
                    if(const char* skin=game::banka::office_model(asset.id)) display=skin;
#endif
#ifdef OUTLAND_TRANSPORTO
                if (const auto* skin=game::transporto::display(asset.model_path,asset.position)) display=skin;
#endif
                auto [found, added] = index.emplace(display, static_cast<int>(cache.paths.size()));
                if (added) {
                    const auto* character = registry.find_model(asset.model_path);
                    cache.paths.push_back({display, character ? character->facing_degrees : 0.0F});
                }
                // Small props fade out early (a phone cannot afford a draw call per distant bollard);
                // building pieces keep long range so a modular building never comes apart at a distance.
                const float extent = std::max({asset.size.x, asset.size.y, asset.size.z});
                const float own = asset.type == world::AssetType::Wall || extent > 8.0F ? 1e9F : 55.0F + extent * 12.0F;
                WorldDrawCache::Item item{asset.position, asset.position.y + asset.size.y * .5F, std::max(2.0F, Vector3Length(asset.size)),
                                          own * own, asset.rotation_y, found->second};
                // (Standing up off the ground: street markings and pavement blocks fade with the rest.)
                if (std::max(asset.size.x, asset.size.z) >= WorldDrawCache::far_footprint && asset.size.y >= 5) {cache.far.push_back(item); continue;}
                const int cx = static_cast<int>(std::floor(asset.position.x / WorldDrawCache::cell));
                const int cz = static_cast<int>(std::floor(asset.position.z / WorldDrawCache::cell));
                cache.cells[WorldDrawCache::key(cx, cz)].push_back(item);
            }
    }
    const int x0 = static_cast<int>(std::floor((camera_position.x - max_distance) / WorldDrawCache::cell));
    const int x1 = static_cast<int>(std::floor((camera_position.x + max_distance) / WorldDrawCache::cell));
    const int z0 = static_cast<int>(std::floor((camera_position.z - max_distance) / WorldDrawCache::cell));
    const int z1 = static_cast<int>(std::floor((camera_position.z + max_distance) / WorldDrawCache::cell));
    const float min_reach_sq = 55.0F * 55.0F;
    const auto draw_item = [&](const WorldDrawCache::Item& item, float reach_sq) {
                const float dx = item.position.x - camera_position.x, dy = item.position.y - camera_position.y, dz = item.position.z - camera_position.z;
                const float distance_sq = dx * dx + dy * dy + dz * dz;
                if (distance_sq > reach_sq || distance_sq > std::max(min_reach_sq, item.reach_sq)) return;
                if (!view.sphere({item.position.x, item.centre_y, item.position.z}, item.radius)) return;
                const auto& path = cache.paths[static_cast<std::size_t>(item.model)];
#ifdef OUTLAND_BANKA
                if(path.path==game::banka::bank) {
                    const auto* key=game::banka::model(dx*dx+dz*dz);
                    if(auto* bank_model=get_world_asset_model(key,registry)) {
                        auto origin=item.position;
                        if(key==game::banka::full) origin.y-=game::banka::depth;
                        DrawModelEx(*bank_model,origin,{0,1,0},item.yaw,{1,1,1},WHITE);
                        ++world_draw_stats().models;
                        world_draw_stats().meshes+=bank_model->meshCount;
                        return;
                    }
                }
#endif
                Model* model = nullptr;
#ifdef OUTLAND_STELA
                if (path.path==game::economy::Penthouse::model && game::stela::use_distant(skyline,dx*dx+dz*dz))
                    model = get_world_asset_model(game::stela::distant,registry);
#endif
                if (!model) model = get_world_asset_model(path.path, registry);
                if (model == nullptr) return;
                ++world_draw_stats().models; world_draw_stats().meshes += model->meshCount;
#ifdef OUTLAND_WATERFRONT
                const auto at=game::waterfront::mooring(path.path,item.position,static_cast<float>(GetTime()));
#else
                const auto at=item.position;
#endif
                DrawModelEx(*model, at, {0.0F, 1.0F, 0.0F}, item.yaw + path.facing, {1.0F, 1.0F, 1.0F}, WHITE);
#ifdef OUTLAND_STREETSCAPE
                if(distance_sq<125*125) game::streetscape::decorate(path.path,at,item.yaw,2*(item.centre_y-item.position.y),camera_position);
#endif
    };
#ifdef OUTLAND_KIT_BAKE
    {
        const int meshes = kit->draw(camera_position, view, max_distance);
        world_draw_stats().models += meshes; world_draw_stats().meshes += meshes;
    }
#endif
    for (int cx = x0; cx <= x1; ++cx)
        for (int cz = z0; cz <= z1; ++cz) {
            const auto found = cache.cells.find(WorldDrawCache::key(cx, cz));
            if (found == cache.cells.end()) continue;
            for (const auto& item : found->second) draw_item(item, max_distance_sq);
        }
    const float far_sq = max_distance_sq * WorldDrawCache::far_reach * WorldDrawCache::far_reach;
    for (const auto& item : cache.far) draw_item(item, far_sq);
}

#ifdef OUTLAND_DEV_TOOLS
void draw_creator_model_preview(
    const creator::CreatorController& controller,
    const characters::CharacterRegistry& registry
) {
    const creator::CreatorPreview& preview =
        controller.preview();

    if (!preview.valid) {
        return;
    }

    const creator::CreatorAssetDefinition* asset =
        controller.selected_asset();

    if (asset == nullptr) {
        return;
    }

    if (asset->model_path.empty()) {
        return;
    }

    Model* model =
        get_world_asset_model(asset->model_path, registry);

    if (model == nullptr) {
        return;
    }

    const Color ghost_color =
        Fade(preview.blocked?RED:GREEN, 0.58F);

    DrawModelEx(
        *model,
        preview.position,
        {0.0F, 1.0F, 0.0F},
        preview.rotation_y + (registry.find_model(asset->model_path) ? registry.find_model(asset->model_path)->facing_degrees : 0.0F),
        {
            asset->default_scale,
            asset->default_scale,
            asset->default_scale
        },
        ghost_color
    );

    const float width =
        asset->footprint.width *
        asset->default_scale;

    const float depth =
        asset->footprint.depth *
        asset->default_scale;

    const float height =
        asset->footprint.height *
        asset->default_scale;

    DrawCubeWires(
        {
            preview.position.x,
            preview.position.y +
                height * 0.5F,
            preview.position.z
        },
        width,
        height,
        depth,
        GREEN
    );
}
#endif


constexpr float PI_F =
    3.14159265358979323846F;

struct PlayerState {
    Vector3 position{
        0.0F,
        1.0F,
        8.0F
    };

    float vertical_velocity{0.0F};

    float yaw{PI_F};
    float pitch{-0.01F};

    bool grounded{true};
    bool third_person{true};
};

}

// ============================================================
// INITIALIZATION
// ============================================================

bool Renderer::initialize(
    int width,
    int height
) {
    width_ = width;
    height_ = height;

    // No multisampling by default: on phones it multiplies the pixel work of every frame, and the
    // world is drawn into a scaled render target anyway (OUTLAND_MSAA=1 brings it back).
    const char* msaa = std::getenv("OUTLAND_MSAA");
    SetConfigFlags(
        (msaa && *msaa == '1' ? FLAG_MSAA_4X_HINT : 0) |
        FLAG_WINDOW_RESIZABLE
    );

    InitWindow(
        width_,
        height_,
        "OUTLAND - Training Arena"
    );

    if (!IsWindowReady()) {
        initialized_ = false;
        return false;
    }

    render::shading_initialize();
    characters::gpu_skinning::install();

    // Renderer handles Escape as return-to-home; raylib must not close first.
    SetExitKey(KEY_NULL);
#ifdef __EMSCRIPTEN__
    SetTargetFPS(0); // requestAnimationFrame owns pacing; no browser busy-wait.
#else
    SetTargetFPS(60);
#endif

    initialized_ = true;

    return true;
}

// ============================================================
// GAME / RENDER LOOP
// ============================================================

void Renderer::run() {
    if (!initialized_) {
        return;
    }

    PlayerState player;
    FrameTimings perf;
    // OUTLAND_BENCH: straight into a mode, a slow camera turn, a percentile report, then quit.
    FrameBench bench=FrameBench::from_environment();
    float bench_yaw=0;bool bench_yaw_set=false;double bench_last_swap=0;
    if(bench.enabled()) {
        perf.enable();
        if(bench.uncapped()) SetTargetFPS(0);
        TraceLog(LOG_INFO,"BENCH: %s mode, uncapped %d",bench.royale() ? "royale":"explore",bench.uncapped() ? 1:0);
    }
    RenderScale render_scale;
    float last_submit_seconds=0;
    StaticWorld static_world;
    RenderTexture2D scene_target{};
    // Set when the driver refuses the offscreen scene buffer: the world is then drawn
    // straight to the screen (no resolution scaling or FXAA) instead of staying black.
    bool direct_scene=false;
    float npc_reconcile_timer=.5F;

    input::PointerEvents pointer_events;
    input::install_native_touch();   // a Windows touch screen: every finger, not one as a mouse
    TraceLog(LOG_INFO,pointer_events.installed() ? "Click capture enabled":"Click capture unavailable - using raylib input polling");
    input::InputSystem input_system;
    input::TouchHUD touch_hud;
    // Touch buttons on phones and touch screens; keyboard and mouse look everywhere else.
    const bool touch_screen=input::PointerEvents::touch_screen();
    bool touch_seen=false, mouse_was_captured=false, mouse_wanted=false;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    constexpr bool can_quit_game=true;
#else
    constexpr bool can_quit_game=false;
#endif
    bool inventory_open = false;
    std::string interaction_message;
    float interaction_remaining = 0.0F;

    game::HomeScreen home_screen;
    game::TouchLayoutEditor touch_editor;   // SETTINGS > Touch layout > EDIT
#ifdef OUTLAND_DEV_TOOLS
    // OUTLAND_DEV_SLOT=N: CAMPAIGN goes straight into save slot N (screenshots).
    if(const char* slot=std::getenv("OUTLAND_DEV_SLOT")) home_screen.set_auto_slot(std::atoi(slot));
#endif
    // LAN play (desktop and Android): the session, its lobby screen, and the other people in the match.
    net::LanSession lan;
    game::LanScreen lan_screen;
    game::lan::LanPlay lan_play;
    bool home_settings=false;   // the home screen's SETTINGS: the pause menu's settings page, before playing
    bool lan_screen_open=false,lan_match=false,lan_restart=false,lan_death_sent=false,lan_host_lost=false,lan_fired=false;
    std::uint64_t lan_seed=0;
    float lan_state_wait=0,lan_snapshot_wait=0;
    std::int32_t lan_last_attacker=-1;   // who hurt the player last: a slot, or -bot id
#ifdef OUTLAND_DEV_TOOLS
    bool lan_dev_done=false;
#endif
    const std::string lan_name=[&]{
        if(const char* name=std::getenv("OUTLAND_LAN_NAME"); name && *name) return std::string(name).substr(0,16);
        return "LUDANTO "+std::to_string(10+static_cast<int>(std::random_device{}()%90));
    }();
#ifdef OUTLAND_DEV_TOOLS
    dev::DevLab dev_lab;
#endif

    // The builder's terrain and road tools: where the crosshair meets the land, the road being drawn.
    [[maybe_unused]] bool builder_cursor_on=false,builder_stroke=false;[[maybe_unused]] Vector3 builder_cursor{},builder_road_from{};
    [[maybe_unused]] float builder_flatten_to=0;float terrain_flush=0;
#ifdef OUTLAND_DEV_TOOLS
    creator::CreatorController creator_controller;
    creator::CreatorTouchUI creator_touch_ui;
    std::string builder_note;float builder_note_time=0;   // the PC builder's own notes (picked, blocked)
    bool builder_inspect=false;   // I: the inspector panel (what the crosshair is on; nudge and turn it)
    AssetThumbnails asset_thumbnails;
    creator_touch_ui.set_thumbnails([&](const creator::CreatorAssetDefinition& asset) { return asset_thumbnails.get(asset); });
#endif

    game::GameMode game_mode =
        game::GameMode::Home;

    const auto environment_path=[](const char* name){const auto* value=std::getenv(name);return value ? std::string(value):std::string{};};
    // Where saves, settings and the player's map live: OUTLAND_SAVE_DIR (set by platform::initialize
    // on Android, the web and Windows), else ~/.local/share/outland.
    const std::string save_dir=environment_path("OUTLAND_SAVE_DIR");
    const std::string map_path=creator::CreatorMapIO::writable_path(GetApplicationDirectory(),environment_path("HOME"),save_dir);
    const std::string initial_map=creator::CreatorMapIO::startup_map(GetApplicationDirectory(),environment_path("HOME"),save_dir);
    world::VerdaRegion verda_region(!FileExists(initial_map.c_str()));
    if(FileExists(initial_map.c_str())) {
        const bool loaded=creator::CreatorMapIO::load(verda_region,initial_map);
#ifdef OUTLAND_HOMESTEAD
        if (loaded) world::homestead::clear_kitchen(verda_region);
#endif
#ifdef OUTLAND_SIDEWALKS
        if (loaded) world::sidewalks::install(verda_region);
#endif
#ifdef OUTLAND_GRADE
        if (loaded) world::grade::install(verda_region);
#endif
#ifdef OUTLAND_QUAY
        if (loaded) world::quay::install(verda_region);
#endif
#ifdef OUTLAND_DRIVEWAYS
        if (loaded) world::driveways::install(verda_region);
#endif
#ifdef OUTLAND_BANKA
        if (loaded) TraceLog(LOG_INFO,"Banko de Verda: %d trees cleared from its front",game::banka::clear_front(verda_region));
#endif
#ifdef OUTLAND_ROKA
        if (loaded) {world::roka::install(verda_region);world::roka::install_park(verda_region);}
#endif
#ifdef OUTLAND_HIGHLANDS
        if (loaded) {
            const auto laid=world::highlands::install(verda_region);
            TraceLog(LOG_INFO,"Highlands: %d road pieces, %d trees, %d rocks, %d homes, %d props, %d cars",laid.roads,laid.trees,laid.rocks,laid.homes,laid.props,laid.cars);
        }
#endif
#ifdef OUTLAND_FORA_HAVENO
        if (loaded) {
            const auto town=world::fora_haveno::install(verda_region);
            TraceLog(town.missing ? LOG_WARNING : LOG_INFO,"Fora Haveno: %d models, %d homes, %d shops, %d lamps, %d boats, %d missing",town.models,town.homes,town.shops,town.lamps,town.boats,town.missing);
        }
#endif
#ifdef OUTLAND_COAST
        if (loaded) {
            const auto village=world::kabo::install(verda_region);
            TraceLog(village.missing ? LOG_WARNING : LOG_INFO,"Lumkabo: %d models, %d homes, %d shops, %d lamps, %d boats, %d road pieces, %d trees cleared, %d missing",
                     village.models,village.homes,village.shops,village.lamps,village.boats,village.roads,village.cleared,village.missing);
            const auto islet=world::insulo::install(verda_region);
            TraceLog(islet.missing ? LOG_WARNING : LOG_INFO,"Marŝtono: %d models, %d homes, %d shops, %d lamps, %d boats, %d road pieces, %d trees cleared, %d missing",
                     islet.models,islet.homes,islet.shops,islet.lamps,islet.boats,islet.roads,islet.cleared,islet.missing);
        }
#endif
#ifdef OUTLAND_CROPS
        if (loaded) world::crops::install(verda_region);
#endif
#ifdef OUTLAND_LONE_FARM
        if (loaded) TraceLog(LOG_INFO,"Lone Farm: %d pieces",world::lone_farm::install(verda_region));
#endif
#ifdef OUTLAND_PAVEMENTS
        if (loaded) {
            const auto mended=world::pavements::install(verda_region);
            TraceLog(LOG_INFO,"Pavements mended: %d laid, %d lifted, %d fences set back, %d lamps turned, %d moved, %d stood",mended.laid,mended.lifted,mended.fences,mended.turned,mended.moved,mended.stood);
        }
#endif
        TraceLog(loaded ? LOG_INFO:LOG_ERROR,loaded ? "Saved Verda map loaded":"Map load failed - using training region");
        if(initial_map!=map_path && FileExists(map_path.c_str()))
            TraceLog(LOG_WARNING,"Your builder map (%s) is older than this build's world: loading the new world (your map is kept)",map_path.c_str());
#ifdef OUTLAND_STREET_FURNITURE
        // Last: the passes above find lamps and stops by their old models.
        if (loaded) {
            const auto swapped=world::street_furniture::install(verda_region);
            TraceLog(LOG_INFO,"Street furniture: %d lamps, %d shelters, %d stop signs",swapped.lamps,swapped.shelters,swapped.signs);
        }
#endif
    } else {
        const std::string defaults="maps/verda_loot_defaults.map";
        const std::string path=FileExists(defaults.c_str())?defaults:std::string(GetApplicationDirectory())+defaults;
        if(FileExists(path.c_str()) && !creator::CreatorMapIO::load(verda_region,path))
            TraceLog(LOG_ERROR,"Default loot markers could not be loaded");
    }
    #include "renderer_run/01_setup_world.inc"
    #include "renderer_run/02_setup_league.inc"
    #include "renderer_run/03_setup_explore.inc"
    #include "renderer_run/04_setup_vehicles.inc"
    #include "renderer_run/05_setup_late.inc"
    while (!WindowShouldClose()) {
        platform::begin_frame();
        if(platform::save_requested() && game_mode!=game::GameMode::Home && game_mode!=game::GameMode::DevLab) {
            if(!loot_session.save(weapons) && loot_session.can_persist())
                TraceLog(LOG_WARNING,"Platform checkpoint failed");
            save_vehicles();
            platform::flush_saves();
        }
        nav_searches_this_frame=0;
        world_asset_model_cache().begin_frame(1);
        character_renderer.begin_frame();
        perf.begin(GetTime());
        const double frame_start=GetTime();
        pointer_events.begin_frame();

        // The pause menu stops the world (a sliver of time keeps every rate finite).
        const float dt =
            pause_menu.is_open() && !lan_match ? 1e-5F :
            std::min(
                GetFrameTime(),
                0.05F
            );
        if(outland::input::touch_count()>0) touch_seen=true;
#if !defined(__ANDROID__) && !defined(__EMSCRIPTEN__)
        // A touch screen PC has a keyboard too: a finger brings the on-screen controls (AUTO), and
        // walking off on the keys puts them away again - whichever the player is using.
        else if(touch_seen && (IsKeyDown(KEY_W) || IsKeyDown(KEY_A) || IsKeyDown(KEY_S) || IsKeyDown(KEY_D) ||
                               IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT))) touch_seen=false;
#endif
        const bool touch_ui=settings.touch_controls==game::GameSettings::TouchControls::On ||
            (settings.touch_controls==game::GameSettings::TouchControls::Auto && (touch_screen || touch_seen));
        settings.mouse_look=!touch_ui;
        input_system.set_touch_controls(touch_ui);
        // What "USE" reads as in prompts this frame: the on-screen button on touch, the gamepad's
        // Y (Xbox layout; triangle on PlayStation) once a pad is in use, else the bound key.
        {
            const auto& use=settings.bindings[input::Action::Interact];
            const int code=use[0]!=0 ? use[0] : use[1];
            input::prompts::set_use_label(touch_ui ? std::string("USE") : input_system.pad_active() ? std::string("[Y]") :
                                          "["+input::Bindings::name(code)+"]");
        }
        const bool mouse_captured=!touch_ui && input::PointerEvents::mouse_captured();
        input_system.set_mouse_look(mouse_captured,input::PointerEvents::mouse_motion());

        const int screen_width =
            GetScreenWidth();

        const int screen_height =
            GetScreenHeight();

        const Rectangle audio_button{static_cast<float>(screen_width - 174), 44.0F, 162.0F, 34.0F};
        if (!map_screen.is_open() && !pause_menu.is_open() && IsKeyPressed(KEY_N)) {
            environment_audio.toggle_mute();store_settings();
        }
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
        // F11: fullscreen (borderless, on the monitor the window is on) and back, as in other PC games.
        if (IsKeyPressed(KEY_F11)) {
            settings.display=settings.display==game::GameSettings::Display::Fullscreen ? game::GameSettings::Display::Windowed
                                                                                       : game::GameSettings::Display::Fullscreen;
            apply_settings();store_settings();
        }
#endif
        if (IsKeyPressed(KEY_LEFT_BRACKET)) {environment_audio.set_volume(environment_audio.volume() - 0.1F);store_settings();}
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) {environment_audio.set_volume(environment_audio.volume() + 0.1F);store_settings();}

        #include "renderer_run/10_home_screen.inc"
        #include "renderer_run/11_pause_menu.inc"
        #include "renderer_run/12_input.inc"
        #include "renderer_run/13_policio_armory.inc"
        #include "renderer_run/14_motor_trade.inc"
        #include "renderer_run/15_police_car_lights.inc"
    #include "renderer_run/20_movement.inc"
        #include "renderer_run/23_camera.inc"
        #include "renderer_run/24_guns.inc"
        #include "renderer_run/25_lan_and_world.inc"
        #include "renderer_run/30_draw_setup.inc"
        #include "renderer_run/31_draw_world.inc"
        #include "renderer_run/32_player_body.inc"
        #include "renderer_run/33_hud.inc"
        #include "renderer_run/34_hud_mafio.inc"
        #include "renderer_run/35_menu.inc"
        #include "renderer_run/36_hud_compass.inc"
        last_submit_seconds=static_cast<float>(GetTime()-frame_start);
        const double bench_hud_ms=bench.enabled() ? std::max(0.0,GetTime()-perf.last_mark())*1000:0;
        EndDrawing();
        if(bench.enabled()) {
            const double now=GetTime();
            if(bench_last_swap>0) bench.frame(now-bench_last_swap,{perf.last(FrameStage::Simulation),perf.last(FrameStage::Terrain),
                perf.last(FrameStage::Foliage),perf.last(FrameStage::World),perf.last(FrameStage::Characters),bench_hud_ms});
            bench_last_swap=now;
            if(bench.finished()) {
                const std::string report=bench.report(TextFormat("%s %dx%d scale %.2f (%s)",bench.royale() ? "royale":"explore",
                    GetRenderWidth(),GetRenderHeight(),render_scale.scale(),platform::version_label()));
                std::fputs(report.c_str(),stdout);std::fflush(stdout);
                const std::string path=(save_dir.empty() ? std::string(".") : save_dir)+"/outland_bench.txt";
                if(SaveFileText(path.c_str(),report.c_str())) TraceLog(LOG_INFO,"BENCH: report written to %s",path.c_str());
                break;
            }
        }
    }
    if(scene_target.id!=0) UnloadRenderTexture(scene_target);
    static_world.invalidate();
#ifdef OUTLAND_DEV_TOOLS
    if(creator_session.dirty() && !creator_session.save(verda_region))TraceLog(LOG_ERROR,"Unsaved Creator edits: %s",creator_session.path().c_str());
#endif
    restore_match_fleet();
    save_vehicles();
    if(game_mode!=game::GameMode::Home && game_mode!=game::GameMode::DevLab && !loot_session.save(weapons))
        TraceLog(LOG_ERROR,"Inventory save failed: %s",loot_session.path().c_str());
}

// ============================================================
// SHUTDOWN
// ============================================================

void Renderer::shutdown() {
    if (!initialized_) {
        return;
    }

    world_asset_model_cache().clear();
    render::shading_shutdown();
    characters::gpu_skinning::shutdown();
    CloseWindow();

    initialized_ = false;
}

bool Renderer::initialized() const {
    return initialized_;
}

}
