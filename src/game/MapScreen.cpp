#include "outland/input/NativeTouch.hpp"
#include "outland/game/MapScreen.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/PointerEvents.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>
#include <cmath>
#include <filesystem>
#include <fstream>
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)

namespace outland::game {
namespace {
constexpr int map_pixels = 320;
const Color panel{14, 20, 16, 235}, ink{236, 240, 226, 255}, dim{168, 178, 160, 255}, accent{185, 202, 139, 255};
float scale_of(int width, int height) { return std::clamp(std::min(width / 1280.0F, height / 720.0F), .5F, 1.6F); }
void text(const Font* font, const char* value, Vector2 at, float size, Color color) {
    if (font && font->texture.id) DrawTextEx(*font, value, at, size, 1, color);
    else DrawText(value, static_cast<int>(at.x), static_cast<int>(at.y), static_cast<int>(size), color);
}
float measure(const Font* font, const char* value, float size) {
    return font && font->texture.id ? MeasureTextEx(*font, value, size, 1).x : static_cast<float>(MeasureText(value, static_cast<int>(size)));
}
void centred(const Font* font, const char* value, Vector2 at, float size, Color color) {
    text(font, value, {at.x - measure(font, value, size) / 2, at.y - size / 2}, size, color);
}
// Map labels are laid out last, most important first: each tries a few spots round its anchor and
// takes the first that is clear of the labels and icons already down (else it is left off).
struct Label { std::string text; Vector2 anchor; float size, gap; Color colour; bool boxed, shadow, may_hide; };
bool overlaps(const Rectangle& r, const std::vector<Rectangle>& taken) {
    for (const auto& t : taken) if (CheckCollisionRecs(r, t)) return true;
    return false;
}
void button(Rectangle r, const char* label, bool active, const Font* font, float s) {
    DrawRectangleRounded(r, .25F, 6, active ? accent : Color{46, 58, 48, 255});
    centred(font, label, {r.x + r.width / 2, r.y + r.height / 2}, 17 * s, active ? Color{20, 28, 20, 255} : ink);
}
}

// ---------------------------------------------------------------- layout
Rectangle MapScreen::map_button(int width, int) {
    return {static_cast<float>(width - 174 - 104), 44, 96, 34};
}
Rectangle MapScreen::map_area(int width, int height) {
    const float s = scale_of(width, height), margin = 16 * s;
    const float side = std::min(height - 2 * margin, width - 330 * s - 3 * margin);
    return {margin, (height - side) / 2, side, side};
}
Rectangle MapScreen::settings_button(int index, int width, int height) {
    // 0 sensitivity -, 1 sensitivity +, 2 volume -, 3 volume +, 4 mute, 5 auto, 6 fast, 7 sharp
    const float s = scale_of(width, height);
    const auto area = map_area(width, height);
    const float x = area.x + area.width + 16 * s, w = width - x - 16 * s;
    const float row[]{172, 172, 247, 247, 292, 377, 377, 377};
    const float y = area.y + row[index] * s, h = 38 * s;
    if (index <= 3) return {index % 2 == 0 ? x : x + w - 56 * s, y, 56 * s, h};
    if (index == 4) return {x, y, w, h};
    const float third = (w - 16 * s) / 3;
    return {x + (index - 5) * (third + 8 * s), y, third, h};
}
Rectangle MapScreen::close_button(int width, int height) {
    const float s = scale_of(width, height);
    return {width - 16 * s - 150 * s, height - 16 * s - 50 * s, 150 * s, 50 * s};
}
Vector2 MapScreen::to_map(Rectangle area, float x, float z) {
    return {area.x + (x + extent) / (2 * extent) * area.width, area.y + (z + extent) / (2 * extent) * area.height};
}

const char* MapScreen::grid(float x, float z) {
    return TextFormat("%.1f m %s  %.1f m %s", std::abs(x), x < 0 ? "W" : "E", std::abs(z), z < 0 ? "N" : "S");
}
Vector2 MapScreen::to_world(Rectangle area, Vector2 p) {
    return {(p.x - area.x) / area.width * 2 * extent - extent, (p.y - area.y) / area.height * 2 * extent - extent};
}
void MapScreen::tap_map(Rectangle area, Vector2 point, float grab) {
    if (!CheckCollisionPointRec(point, area)) return;
    if (pin_ && Vector2Distance(to_map(area, pin_->x, pin_->z), point) <= grab) { pin_.reset(); return; }
    const auto at = to_world(area, point);
    pin_ = Vector3{at.x, world::terrain::TerrainHeight::sample(at.x, at.y), at.y};
}

// ---------------------------------------------------------------- input
std::vector<Vector2> MapScreen::clicks(bool focused) {
    std::vector<Vector2> out;
    std::unordered_set<int> current;
    const auto buffered = input::PointerEvents::presses();
    if (focused && !warm_) for (const auto& p : buffered) out.push_back(p);
    const int count = std::max(0, outland::input::touch_count());
    for (int i = 0; i < count; ++i) {
        const int id = outland::input::touch_id(i);
        if (id < 0 || !current.insert(id).second) continue;
        if (focused && !warm_ && buffered.empty() && !previous_.contains(id)) out.push_back(outland::input::touch_position(i));
    }
    if (focused && !warm_ && buffered.empty() && count == 0 && previous_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        out.push_back(GetMousePosition());
    previous_ = std::move(current);
    warm_ = false;
    return out;
}
bool MapScreen::tapped_map_button(int width, int height, bool focused) {
    bool hit = false;
    for (const auto& p : clicks(focused)) hit |= CheckCollisionPointRec(p, map_button(width, height));
    return hit;
}
MapScreen::Change MapScreen::update(GameSettings& settings, int width, int height, bool focused) {
    if (!open_) return Change::None;
    const bool fresh = warm_;
    Change change = Change::None;
    const auto set = [&](auto& field, auto value) { if (field != value) { field = value; change = Change::Settings; } };
    for (const auto& p : clicks(focused)) {
        if (CheckCollisionPointRec(p, close_button(width, height))) change = Change::Close;
        else if (CheckCollisionPointRec(p, map_area(width, height))) tap_map(map_area(width, height), p, 16 * scale_of(width, height));
        for (int i = 0; i < 8 && change != Change::Close; ++i) {
            if (!CheckCollisionPointRec(p, settings_button(i, width, height))) continue;
            switch (i) {
                case 0: case 1: {
                    // Whichever look the player uses: the mouse on a PC, swipes on a touch screen.
                    float& field = settings.mouse_look ? settings.mouse_sensitivity : settings.look_sensitivity;
                    const float lo = settings.mouse_look ? GameSettings::min_mouse : GameSettings::min_sensitivity;
                    const float hi = settings.mouse_look ? GameSettings::max_mouse : GameSettings::max_sensitivity;
                    set(field, std::clamp(std::round((field + (i == 0 ? -.1F : .1F)) * 10) / 10, lo, hi));
                    break;
                }
                case 2: set(settings.volume, std::max(0.0F, std::round((settings.volume - .1F) * 10) / 10)); break;
                case 3: set(settings.volume, std::min(1.0F, std::round((settings.volume + .1F) * 10) / 10)); break;
                case 4: set(settings.muted, !settings.muted); break;
                default: set(settings.graphics, static_cast<GameSettings::Graphics>(i - 5)); break;
            }
        }
    }
    if (focused && !fresh && (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE) || input::gamepad::back_pressed() || input::gamepad::pressed(GAMEPAD_BUTTON_MIDDLE_LEFT))) change = Change::Close;
    if (change == Change::Close) close();
    return change;
}

// ---------------------------------------------------------------- drawing
void MapScreen::bake(const world::VerdaRegion& region) {
    // Height and zone per pixel: sea, then land tinted by its zone and shaded by slope, with the
    // zone borders inked in.
    std::vector<float> height(map_pixels * map_pixels);
    std::vector<int> zone(map_pixels * map_pixels);
    const auto world = [](int i) { return -extent + (static_cast<float>(i) + .5F) / map_pixels * 2 * extent; };
    for (int j = 0; j < map_pixels; ++j) for (int i = 0; i < map_pixels; ++i) {
        height[j * map_pixels + i] = world::terrain::TerrainHeight::sample(world(i), world(j));
        zone[j * map_pixels + i] = static_cast<int>(world::zones::zone_at(world(i), world(j)));
    }
    Image image = GenImageColor(map_pixels, map_pixels, BLANK);
    std::array<Vector2, world::zones::zone_count> sum{};
    std::array<int, world::zones::zone_count> count{};
    const float cell = 2 * extent / map_pixels;
    for (int j = 0; j < map_pixels; ++j) for (int i = 0; i < map_pixels; ++i) {
        const int k = j * map_pixels + i;
        const float h = height[k];
        Color c;
        if (h <= world::layout::sea_level) {
            const float depth = std::clamp((world::layout::sea_level - h) / 40.0F, 0.0F, 1.0F);
            c = ColorLerp(Color{70, 150, 176, 255}, Color{24, 62, 96, 255}, depth);
        } else {
            const int z = zone[k];
            sum[z] = Vector2Add(sum[z], {world(i), world(j)});++count[z];
            const float east = height[j * map_pixels + std::min(i + 1, map_pixels - 1)] - h;
            const float south = height[std::min(j + 1, map_pixels - 1) * map_pixels + i] - h;
            const float light = std::clamp(1.0F + (-east - south) / cell * .9F, .62F, 1.25F);
            const float beach = std::clamp(1 - (h - world::layout::sea_level) / 4.0F, 0.0F, 1.0F);
            auto base = ColorLerp(world::zones::zones[static_cast<std::size_t>(z)].color, Color{214, 200, 150, 255}, beach * .8F);
            c = {static_cast<unsigned char>(std::clamp(base.r * light, 0.0F, 255.0F)),
                 static_cast<unsigned char>(std::clamp(base.g * light, 0.0F, 255.0F)),
                 static_cast<unsigned char>(std::clamp(base.b * light, 0.0F, 255.0F)), 255};
            const bool border = (i + 1 < map_pixels && zone[k + 1] != z && height[k + 1] > world::layout::sea_level) ||
                                (j + 1 < map_pixels && zone[k + map_pixels] != z && height[k + map_pixels] > world::layout::sea_level);
            if (border) c = Color{38, 30, 24, 255};
        }
        ImageDrawPixel(&image, i, j, c);
    }
    // Zone names go where there is room: deep inside the zone (far from its border and the sea),
    // and clear of the towns, whose names are drawn too.
    std::vector<int> inland(map_pixels * map_pixels, 0);
    std::vector<int> frontier;
    for (int k = 0; k < map_pixels * map_pixels; ++k) {
        const int i = k % map_pixels, j = k / map_pixels;
        const bool land = height[k] > world::layout::sea_level;
        bool edge = !land || i == 0 || j == 0 || i == map_pixels - 1 || j == map_pixels - 1;
        if (!edge) for (const int n : {k - 1, k + 1, k - map_pixels, k + map_pixels})
            if (zone[n] != zone[k] || height[n] <= world::layout::sea_level) edge = true;
        if (edge) frontier.push_back(k); else inland[k] = -1;
    }
    for (std::size_t f = 0; f < frontier.size(); ++f) {
        const int k = frontier[f], i = k % map_pixels, j = k / map_pixels;
        for (const auto [di, dj] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
            const int ni = i + di, nj = j + dj;
            if (ni < 0 || nj < 0 || ni >= map_pixels || nj >= map_pixels) continue;
            const int n = nj * map_pixels + ni;
            if (inland[n] == -1) {inland[n] = inland[k] + 1; frontier.push_back(n);}
        }
    }
    zone_labels_.assign(world::zones::zone_count, {});
    std::vector<float> best(world::zones::zone_count, -1);
    for (int k = 0; k < map_pixels * map_pixels; ++k) {
        if (height[k] <= world::layout::sea_level) continue;
        const float x = world(k % map_pixels), z = world(k / map_pixels);
        float clear = static_cast<float>(inland[k]) * cell;
        for (const auto& town : region.settlements())
            clear = std::min(clear, std::hypot((x - town.center.x) * .6F, z - town.center.z) - 120);
        const int zz = zone[k];
        // County names keep clear of the capital district, whose own name sits inside the city.
        if (zz != static_cast<int>(world::zones::ZoneId::Verdkerno) && std::hypot(x, z) < 850) continue;
        if (clear > best[zz]) {best[zz] = clear; zone_labels_[zz] = {x, z};}
    }
    // The capital district is small: its name goes inside it, under Verda's own dot.
    zone_labels_[static_cast<std::size_t>(world::zones::ZoneId::Verdkerno)] = {0, world::zones::capital_radius * .8F};
    best[static_cast<std::size_t>(world::zones::ZoneId::Verdkerno)] = 1;
    for (std::size_t z = 0; z < sum.size(); ++z)
        if (best[z] < 0 && count[z]) zone_labels_[z] = Vector2Scale(sum[z], 1.0F / static_cast<float>(count[z]));
    texture_ = LoadTextureFromImage(image);
    SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
    UnloadImage(image);
    baked_ = true;
}
void MapScreen::unload() {
    if (baked_) UnloadTexture(texture_);
    baked_ = false;
}
void MapScreen::draw(const world::VerdaRegion& region, const View& view, const GameSettings& settings, int width, int height) {
    if (!open_) return;
    if (!baked_) bake(region);
    const float s = scale_of(width, height);
    const Font* font = view.font;
    DrawRectangle(0, 0, width, height, Color{8, 12, 10, 236});
    const auto area = map_area(width, height);
    DrawTexturePro(texture_, {0, 0, static_cast<float>(texture_.width), static_cast<float>(texture_.height)}, area, {0, 0}, 0, WHITE);
    DrawRectangleLinesEx(area, 2, Color{90, 104, 86, 255});
    // Grid every kilometre.
    for (float g = -2000; g <= 2000; g += 1000) {
        const auto a = to_map(area, g, -extent), b = to_map(area, g, extent);
        DrawLineEx(a, b, 1, Color{255, 255, 255, 28});
        const auto c = to_map(area, -extent, g), d = to_map(area, extent, g);
        DrawLineEx(c, d, 1, Color{255, 255, 255, 28});
    }
    // Zone names over their land (placed with the other labels, last).
    struct ZoneName { std::string name, meaning; Vector2 at; };
    std::vector<ZoneName> zones;
    std::vector<Label> towns_named, leads;
    std::vector<Rectangle> icons;   // dots and glyphs: no label lies over one
    std::vector<Rectangle> streets; // towns' street grids: no zone name lies over one
    for (std::size_t z = 0; z < zone_labels_.size(); ++z) {
        const auto& info = world::zones::zones[z];
        auto at = to_map(area, zone_labels_[z].x, zone_labels_[z].y);
        const std::string name = "ZONO " + std::string(info.name);
        const float half = measure(font, name.c_str(), 22 * s) / 2 + 6 * s;
        at.x = std::clamp(at.x, area.x + half, area.x + area.width - half);
        zones.push_back({name, std::string(info.meaning), at});
    }
    // Roads, drawn the way a printed map draws them: a dark casing under a lighter fill, round at
    // every joint (the network is many short straight pieces - square ends left notches at each
    // bend), from the least road to the greatest, with every casing of a class down before its
    // fills so crossings merge instead of showing each road's outline across the other.
    {
        struct Style { float fill, casing; Color fill_color, casing_color; };
        const auto metres = [&](float m) { return m / (2 * extent) * area.width; };
        const auto style_of = [&](world::RoadType type, float width) -> Style {
            switch (type) {
            case world::RoadType::Highway:
                return {std::max(3.2F * s, metres(width) * 1.1F), 1.6F * s, Color{246, 178, 64, 255}, Color{112, 62, 18, 255}};
            case world::RoadType::Ramp:
            case world::RoadType::Roundabout:
                return {std::max(2.0F * s, metres(width) * 1.3F), 1.2F * s, Color{246, 178, 64, 255}, Color{112, 62, 18, 255}};
            case world::RoadType::Asphalt:
                return {std::max(2.0F * s, metres(width) * 1.3F), 1.2F * s, Color{246, 242, 230, 255}, Color{52, 50, 46, 235}};
            case world::RoadType::Gravel:
                return {std::max(1.6F * s, metres(width) * 1.1F), 1.0F * s, Color{222, 206, 168, 255}, Color{82, 70, 52, 220}};
            case world::RoadType::Dirt:
            default:
                return {std::max(1.3F * s, metres(width)), .8F * s, Color{196, 160, 112, 255}, Color{78, 60, 40, 200}};
            }
        };
        const auto rank = [](world::RoadType type) {
            switch (type) {
            case world::RoadType::Dirt: return 0;
            case world::RoadType::Gravel: return 1;
            case world::RoadType::Asphalt: return 2;
            default: return 3;   // the highways, their slip roads and roundabouts
            }
        };
        const auto stroke = [&](const world::Road& road, float width, Color color) {
            const Vector2 a = to_map(area, road.start.x, road.start.z), b = to_map(area, road.end.x, road.end.z);
            DrawLineEx(a, b, width, color);
            DrawCircleV(a, width * .5F, color);
            DrawCircleV(b, width * .5F, color);
        };
        for (int level = 0; level <= 3; ++level)
            for (const bool casing : {true, false})
                for (const auto& town : region.settlements())
                    for (const auto& road : town.roads) {
                        if (rank(road.type) != level) continue;
                        const auto style = style_of(road.type, road.width);
                        if (casing) stroke(road, style.fill + 2 * style.casing, style.casing_color);
                        else stroke(road, style.fill, style.fill_color);
                    }
    }
    // The way to go, over the roads it follows.
    for (const bool casing : {true, false})
        for (std::size_t i = 0; i + 1 < view.road.size(); ++i) {
            const Vector2 a = to_map(area, view.road[i].x, view.road[i].z), b = to_map(area, view.road[i + 1].x, view.road[i + 1].z);
            const float width = (casing ? 7.0F : 4.0F) * s;
            const Color color = casing ? Color{40, 28, 8, 255} : Color{255, 206, 84, 255};
            DrawLineEx(a, b, width, color);
            DrawCircleV(b, width * .5F, color);
        }
    // The gang map: each turf washed in its holder's colour, its name and what hold is left.
    const auto pixels = [&](float metres) { return metres / (2 * extent) * area.width; };
    if (view.gang_map) {
        for (const auto& t : view.territory) {
            const auto at = to_map(area, t.centre.x, t.centre.z);
            const float r = std::max(10 * s, pixels(t.radius));
            DrawCircleV(at, r, Fade(t.color, t.ranch ? .22F : .32F));
            DrawRing(at, r - (t.yours ? 3.0F : 1.5F) * s, r, 0, 360, 48, Fade(t.yours ? WHITE : t.color, .9F));
            const float bw = 46 * s;
            DrawRectangleV({at.x - bw / 2, at.y + r + 3 * s}, {bw, 5 * s}, Color{0, 0, 0, 170});
            DrawRectangleV({at.x - bw / 2, at.y + r + 3 * s}, {bw * std::clamp(t.hold / 100.0F, 0.0F, 1.0F), 5 * s}, t.color);
            centred(font, t.holder.c_str(), {at.x, at.y + r + 15 * s}, 12 * s, Fade(t.color, .95F));
        }
        for (const auto& [where, color] : view.tags) {
            const auto at = to_map(area, where.x, where.z);
            DrawRectangleV({at.x - 2 * s, at.y - 2 * s}, {4 * s, 4 * s}, color);
        }
    }
    // The outbreak: red everywhere but where the living are (soft at the edges of a clearing).
    if (view.danger) {
        constexpr int cells = 64;
        const float step = 2 * extent / cells, cw = area.width / cells, ch = area.height / cells;
        for (int i = 0; i < cells; ++i)
            for (int j = 0; j < cells; ++j) {
                const float x = -extent + (static_cast<float>(i) + .5F) * step, z = -extent + (static_cast<float>(j) + .5F) * step;
                float open = 1e9F;
                for (const auto& [c, r] : view.clear) open = std::min(open, std::hypot(x - c.x, z - c.z) - r);
                const float alpha = std::clamp((open + step) / (2 * step), 0.0F, 1.0F) * .46F;
                if (alpha <= .01F) continue;
                // Whole pixels, edge to edge: no seams between the cells.
                const int x0 = static_cast<int>(area.x + static_cast<float>(i) * cw), x1 = static_cast<int>(area.x + static_cast<float>(i + 1) * cw);
                const int y0 = static_cast<int>(area.y + static_cast<float>(j) * ch), y1 = static_cast<int>(area.y + static_cast<float>(j + 1) * ch);
                DrawRectangle(x0, y0, x1 - x0, y1 - y0, Fade(Color{170, 18, 18, 255}, alpha));
            }
        for (const auto& [c, r] : view.clear) DrawRing(to_map(area, c.x, c.z), pixels(r) - 1.5F * s, pixels(r), 0, 360, 48, Color{236, 226, 196, 90});
        if (view.ground_zero) {
            const auto at = to_map(area, view.ground_zero->x, view.ground_zero->z);
            centred(font, "GROUND ZERO", {at.x, at.y + 16 * s}, 16 * s, Color{255, 120, 110, 235});
        }
    }
    for (const auto& town : region.settlements()) {
        const auto at = to_map(area, town.center.x, town.center.z);
        DrawCircleV(at, 6 * s, Color{250, 248, 236, 255});
        DrawCircleLinesV(at, 6 * s, Color{30, 30, 30, 255});
        icons.push_back({at.x - 7 * s, at.y - 7 * s, 14 * s, 14 * s});
        // Its streets (not the highways through it): zone names keep off a town.
        float x0 = 1e9F, y0 = 1e9F, x1 = -1e9F, y1 = -1e9F;
        for (const auto& road : town.roads) {
            if (road.type == world::RoadType::Highway) continue;
            for (const auto& p : {road.start, road.end}) {
                const auto q = to_map(area, p.x, p.z);
                x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y);
            }
        }
        if (x1 > x0 && x1 - x0 < area.width * .3F && y1 - y0 < area.height * .3F) streets.push_back({x0 - 2 * s, y0 - 2 * s, x1 - x0 + 4 * s, y1 - y0 + 4 * s});
        towns_named.push_back({town.name, at, 18 * s, 9 * s, ink, false, true, true});
    }
    // The bus line: stops (H) and the buses on their way.
    for (const auto& stop : view.stops) {
        const auto at = to_map(area, stop.x, stop.z);
        DrawRectangleRounded({at.x - 6 * s, at.y - 6 * s, 12 * s, 12 * s}, .3F, 4, Color{250, 205, 40, 255});
        centred(font, "H", {at.x, at.y}, 11 * s, Color{25, 25, 25, 255});
    }
    for (const auto& [where, heading] : view.buses) {
        const auto at = to_map(area, where.x, where.z);
        const Vector2 f{std::sin(heading * DEG2RAD), std::cos(heading * DEG2RAD)}, r{-f.y, f.x};
        const auto corner = [&](float a, float b) { return Vector2Add(at, Vector2Add(Vector2Scale(f, a * s), Vector2Scale(r, b * s))); };
        DrawTriangle(corner(9, -4), corner(-9, 4), corner(9, 4), Color{0, 140, 60, 255});
        DrawTriangle(corner(9, -4), corner(-9, -4), corner(-9, 4), Color{0, 140, 60, 255});
        DrawTriangle(corner(9, 4), corner(-9, 4), corner(9, -4), Color{0, 140, 60, 255});
        DrawTriangle(corner(-9, 4), corner(-9, -4), corner(9, -4), Color{0, 140, 60, 255});
        DrawCircleV(corner(9, 0), 2.2F * s, Color{255, 255, 255, 255});
    }
    // La Mafio: each crew's hideout, a diamond in its gang's colour.
    for (const auto& [where, color] : view.turf) {
        const auto at = to_map(area, where.x, where.z);
        const float r = 7 * s;
        DrawTriangle({at.x, at.y - r}, {at.x - r, at.y}, {at.x + r, at.y}, BLACK);
        DrawTriangle({at.x - r, at.y}, {at.x, at.y + r}, {at.x + r, at.y}, BLACK);
        DrawTriangle({at.x, at.y - r + 2}, {at.x - r + 2, at.y}, {at.x + r - 2, at.y}, color);
        DrawTriangle({at.x - r + 2, at.y}, {at.x, at.y + r - 2}, {at.x + r - 2, at.y}, color);
    }
    // Each gang's main base: a star in its colour, ringed, with the gang's name.
    for (const auto& base : view.bases) {
        const auto at = to_map(area, base.at.x, base.at.z);
        DrawCircleV(at, 13 * s, Fade(BLACK, .55F));
        DrawRing(at, 11 * s, 13 * s, 0, 360, 24, base.color);
        DrawPoly(at, 5, 9 * s, -90, BLACK);
        DrawPoly(at, 5, 7 * s, -90, base.color);
        const std::string label = base.plain ? base.name : base.name + " - BAZO";
        const float w = measure(font, label.c_str(), 13 * s);
        DrawRectangleRounded({at.x + 15 * s, at.y - 9 * s, w + 8 * s, 17 * s}, .3F, 4, Fade(BLACK, .6F));
        text(font, label.c_str(), {at.x + 19 * s, at.y - 7 * s}, 13 * s, base.color);
    }
    // Broken up by the Policio: a blue cross where the hideout was.
    for (const auto& where : view.cleared) {
        const auto at = to_map(area, where.x, where.z);
        const float r = 6 * s;
        DrawLineEx({at.x - r, at.y - r}, {at.x + r, at.y + r}, 3 * s, Color{90, 150, 255, 255});
        DrawLineEx({at.x - r, at.y + r}, {at.x + r, at.y - r}, 3 * s, Color{90, 150, 255, 255});
    }
    std::pair<const char*, Vector2> home_label{nullptr, {}};
    // Stela Turo: a gold house (a star while it is for sale) and its name.
    if (view.home) {
        const auto at = to_map(area, view.home->x, view.home->z);
        const float r = 8 * s;
        const Color gold{230, 186, 70, 255};
        DrawRectangleV({at.x - r * .75F, at.y - r * .2F}, {r * 1.5F, r}, view.home_owned ? gold : Color{40, 40, 40, 230});
        DrawTriangle({at.x, at.y - r}, {at.x - r, at.y - r * .2F}, {at.x + r, at.y - r * .2F}, gold);
        DrawRectangleLinesEx({at.x - r * .75F, at.y - r * .2F, r * 1.5F, r}, 1.5F, gold);
        const char* label = view.home_owned ? "HOME - STELA TURO" : "STELA TURO (FOR SALE)";
        home_label = {label, {at.x, at.y + r * 1.1F}};   // drawn last, over the icons
    }
    // Battle Royale: the safe circle.
    const auto to_pixels = [&](float metres) { return metres / (2 * extent) * area.width; };
    if (view.circle_radius > 0) {
        const auto centre = to_map(area, view.circle_center.x, view.circle_center.y);
        DrawRing(centre, to_pixels(view.circle_radius) - 1.5F, to_pixels(view.circle_radius) + 1.5F, 0, 360, 96, Color{120, 190, 255, 230});
    }
    // ...and the next one, white, with a line from you to it when you are outside it.
    if (view.next_radius > 0) {
        const auto centre = to_map(area, view.next_center.x, view.next_center.y);
        DrawRing(centre, to_pixels(view.next_radius) - 1.2F, to_pixels(view.next_radius) + 1.2F, 0, 360, 96, Color{255, 255, 255, 235});
        const float out = std::hypot(view.player.x - view.next_center.x, view.player.z - view.next_center.y) - view.next_radius;
        if (out > 0) {
            const auto you = to_map(area, view.player.x, view.player.z);
            const auto dir = Vector2Normalize(Vector2Subtract(centre, you));
            const auto edge = Vector2Add(you, Vector2Scale(dir, std::max(0.0F, to_pixels(out))));
            for (float k = 0; k < 1; k += .08F)
                DrawLineEx(Vector2Lerp(you, edge, k), Vector2Lerp(you, edge, std::min(1.0F, k + .045F)), 2.2F * s, Color{255, 255, 255, 200});
        }
    }
    // The helicopters' routes: a dashed line across the island for each, the helicopter on it;
    // the player's own brightest.
    if (view.flight) {
        for (const auto& flight : view.flights) {
            const auto a = to_map(area, flight.start.x, flight.start.z), b = to_map(area, flight.end.x, flight.end.z);
            const Color line = flight.yours ? Color{255, 215, 80, 240} : Color{250, 250, 245, 200};
            for (float k = 0; k < 1; k += .03F)
                DrawLineEx(Vector2Lerp(a, b, k), Vector2Lerp(a, b, std::min(1.0F, k + .018F)), (flight.yours ? 3.0F : 2.2F) * s, line);
            const auto along = Vector2Normalize(Vector2Subtract(b, a)), side = Vector2{-along.y, along.x};
            const auto at = to_map(area, flight.helicopter.x, flight.helicopter.z);
            const float r = flight.yours ? 1.25F : 1.0F;
            const auto tip = Vector2Add(at, Vector2Scale(along, 9 * s * r));
            const auto l = Vector2Add(Vector2Subtract(at, Vector2Scale(along, 6 * s * r)), Vector2Scale(side, 6 * s * r));
            const auto rr = Vector2Subtract(Vector2Subtract(at, Vector2Scale(along, 6 * s * r)), Vector2Scale(side, 6 * s * r));
            const Color body = flight.yours ? Color{255, 230, 120, 255} : Color{235, 235, 225, 230};
            DrawTriangle(tip, l, rr, body);
            DrawTriangle(tip, rr, l, body);
        }
    }
    // The compass's marks: the places, then the way to go (named), then your waypoint.
    for (int pass = 0; pass < 2; ++pass)
        for (const auto& mark : view.marks) {
            if (mark.lead != (pass == 1) || mark.glyph == hud::Glyph::Waypoint) continue;
            const auto at = to_map(area, mark.at.x, mark.at.z);
            if (!CheckCollisionPointRec(at, area)) continue;
            hud::draw_glyph(mark.glyph, at, (mark.lead ? 8.0F : 6.0F) * s, mark.colour);
            const float r = (mark.lead ? 8.0F : 5.0F) * s;
            icons.push_back({at.x - r, at.y - r, 2 * r, 2 * r});
            if (mark.lead && !mark.label.empty()) leads.push_back({mark.label, at, 14 * s, 12 * s, mark.colour, true, false, false});
        }
    {
        // The labels: the way to go first (never left off), then the places, then the zones.
        std::vector<Rectangle> taken = icons;
        const auto place = [&](const Label& l) {
            const float w = measure(font, l.text.c_str(), l.size) + (l.boxed ? 6 * s : 2 * s), h = l.size + (l.boxed ? 4 * s : 0);
            const Vector2 a = l.anchor;
            const Vector2 spots[]{
                {a.x + l.gap, a.y - h / 2}, {a.x - l.gap - w, a.y - h / 2},        // right, left
                {a.x - w / 2, a.y - l.gap - h}, {a.x - w / 2, a.y + l.gap},        // above, below
                {a.x + l.gap, a.y - h * 1.5F - 2 * s}, {a.x + l.gap, a.y + h * .5F + 2 * s},   // right, a row up / down
                {a.x - l.gap - w, a.y - h * 1.5F - 2 * s}, {a.x - l.gap - w, a.y + h * .5F + 2 * s},
                {a.x + l.gap, a.y - h * 2.5F - 4 * s}, {a.x + l.gap, a.y + h * 1.5F + 4 * s},
            };
            for (const auto& p : spots) {
                const Rectangle r{p.x, p.y, w, h};
                if (r.x < area.x + 2 || r.x + r.width > area.x + area.width - 2 || r.y < area.y + 2 || r.y + r.height > area.y + area.height - 2) continue;
                // (Its own dot is not in the way.)
                std::vector<Rectangle> others;
                for (const auto& t : taken) if (!CheckCollisionPointRec(a, t)) others.push_back(t);
                if (!overlaps(r, others)) { taken.push_back(r); return std::optional<Vector2>(p); }
            }
            if (l.may_hide) return std::optional<Vector2>{};
            taken.push_back({spots[0].x, spots[0].y, w, h});
            return std::optional<Vector2>(spots[0]);
        };
        std::vector<std::pair<const Label*, Vector2>> down;
        for (const auto& l : leads) if (const auto p = place(l)) down.push_back({&l, *p});
        for (const auto& l : towns_named) if (const auto p = place(l)) down.push_back({&l, *p});
        // Zones: the name and its meaning, centred where their land is widest, nudged up or down
        // clear of everything else, and left off if there is no room.
        taken.insert(taken.end(), streets.begin(), streets.end());
        for (const auto& z : zones) {
            const float w = std::max(measure(font, z.name.c_str(), 22 * s), measure(font, z.meaning.c_str(), 14 * s)), h = 40 * s;
            for (const float dy : {0.0F, -24.0F, 24.0F, -48.0F, 48.0F, -72.0F, 72.0F}) {
                const Rectangle r{z.at.x - w / 2, z.at.y - 41 * s + dy * s, w, h};
                if (overlaps(r, taken)) continue;
                taken.push_back(r);
                centred(font, z.name.c_str(), {z.at.x, z.at.y - 30 * s + dy * s}, 22 * s, Color{255, 255, 255, 150});
                centred(font, z.meaning.c_str(), {z.at.x, z.at.y - 10 * s + dy * s}, 14 * s, Color{255, 255, 255, 120});
                break;
            }
        }
        for (const auto& [l, p] : down) {
            if (l->boxed) {
                DrawRectangleRounded({p.x, p.y, measure(font, l->text.c_str(), l->size) + 6 * s, l->size + 4 * s}, .3F, 4, Fade(BLACK, .6F));
                text(font, l->text.c_str(), {p.x + 3 * s, p.y + 2 * s}, l->size, l->colour);
            } else {
                if (l->shadow) text(font, l->text.c_str(), {p.x + 1, p.y + 1}, l->size, Color{0, 0, 0, 170});
                text(font, l->text.c_str(), p, l->size, l->colour);
            }
        }
    }
    // Stela Turo's name under its house, on a dark tab, over the town's icons (beside it, it ran
    // over Verda City's own name).
    if (home_label.first) {
        const auto [label, at] = home_label;
        const float w = measure(font, label, 12 * s);
        DrawRectangleRounded({at.x - w / 2 - 4 * s, at.y, w + 8 * s, 16 * s}, .3F, 4, Fade(BLACK, .7F));
        centred(font, label, {at.x, at.y + 8 * s}, 12 * s, Color{230, 186, 70, 255});
    }
    if (pin_) {
        const auto at = to_map(area, pin_->x, pin_->z);
        const auto from = to_map(area, view.player.x, view.player.z);
        const float length = Vector2Distance(from, at);
        // A dashed line from you to it.
        for (float d = 0; d + 6 * s < length; d += 12 * s)
            DrawLineEx(Vector2Lerp(from, at, d / length), Vector2Lerp(from, at, (d + 6 * s) / length), 2 * s, Color{255, 110, 210, 200});
        hud::draw_glyph(hud::Glyph::Waypoint, at, 10 * s, Color{255, 110, 210, 255});
        const float metres = std::hypot(pin_->x - view.player.x, pin_->z - view.player.z);
        const char* label = metres >= 1000 ? TextFormat("WAYPOINT  %.1f km", metres / 1000) : TextFormat("WAYPOINT  %.0f m", metres);
        DrawRectangleRounded({at.x + 10 * s, at.y - 22 * s, measure(font, label, 14 * s) + 8 * s, 18 * s}, .3F, 4, Fade(BLACK, .6F));
        text(font, label, {at.x + 14 * s, at.y - 20 * s}, 14 * s, Color{255, 150, 225, 255});
    }
    {
        const char* hint = pin_ ? "TAP THE PIN TO CLEAR THE WAYPOINT" : "TAP THE MAP TO SET A WAYPOINT";
        const float hw = measure(font, hint, 14 * s);
        const Vector2 at{area.x + area.width - hw - 14 * s, area.y + area.height - 26 * s};
        DrawRectangleRounded({at.x - 6 * s, at.y - 3 * s, hw + 12 * s, 21 * s}, .3F, 4, Fade(BLACK, .55F));
        text(font, hint, at, 14 * s, Color{255, 170, 230, 255});
    }
    // You: an arrow pointing the way you face, ringed so it reads on any ground.
    const auto you = to_map(area, view.player.x, view.player.z);
    const Vector2 forward{std::sin(view.yaw), std::cos(view.yaw)}, side{-forward.y, forward.x};
    const float pulse = 10 * s + 3 * s * std::sin(static_cast<float>(GetTime()) * 4);
    DrawCircleLinesV(you, pulse + 6 * s, Color{255, 230, 90, 200});
    const auto tip = Vector2Add(you, Vector2Scale(forward, 14 * s));
    const auto left = Vector2Add(Vector2Subtract(you, Vector2Scale(forward, 8 * s)), Vector2Scale(side, 9 * s));
    const auto right = Vector2Subtract(Vector2Subtract(you, Vector2Scale(forward, 8 * s)), Vector2Scale(side, 9 * s));
    DrawTriangle(tip, right, left, Color{255, 220, 60, 255});
    DrawTriangle(tip, left, right, Color{255, 220, 60, 255});
    DrawTriangleLines(tip, left, right, Color{40, 30, 0, 255});
    // Yin and yang: the law (pale) and the crew (its colour), the ring showing each one's share.
    if (view.law >= 0) {
        const float R = 26 * s;
        const Vector2 c{area.x + 16 * s + R + 6 * s, area.y + area.height - 64 * s - R};
        const Color pale{236, 240, 246, 255}, dark{18, 22, 20, 255};
        DrawRectangleRounded({c.x - R - 12 * s, c.y - R - 12 * s, 2 * R + 190 * s, 2 * R + 24 * s}, .2F, 6, Fade(BLACK, .55F));
        DrawRing(c, R + 3 * s, R + 7 * s, 0, 360, 48, Color{70, 74, 72, 255});
        if (view.law > 0) DrawRing(c, R + 3 * s, R + 7 * s, -90, -90 + 360 * view.law, 48, Color{120, 180, 255, 255});
        if (view.crime > 0) DrawRing(c, R + 3 * s, R + 7 * s, -90 - 360 * view.crime, -90, 48, view.crime_color);
        DrawCircleSector(c, R, 90, 270, 32, pale);    // the left half
        DrawCircleSector(c, R, -90, 90, 32, dark);    // the right half
        DrawCircleV({c.x, c.y - R / 2}, R / 2, pale);
        DrawCircleV({c.x, c.y + R / 2}, R / 2, dark);
        DrawCircleV({c.x, c.y - R / 2}, R / 6, dark);
        DrawCircleV({c.x, c.y + R / 2}, R / 6, pale);
        DrawCircleLinesV(c, R, Color{90, 94, 92, 255});
        const float tx = c.x + R + 16 * s;
        text(font, TextFormat("LEĜO  %d%%", static_cast<int>(std::lround(view.law * 100))), {tx, c.y - R + 2 * s}, 15 * s, Color{150, 200, 255, 255});
        text(font, TextFormat("KRIMO  %d%%", static_cast<int>(std::lround(view.crime * 100))), {tx, c.y - 8 * s}, 15 * s, view.crime_color);
        const char* mood = view.law > view.crime + .05F ? "Verda grows safer" : view.crime > view.law + .05F ? "Your crew runs Verda" : "In the balance";
        text(font, mood, {tx, c.y + R - 16 * s}, 13 * s, dim);
    }
    // North arrow and a 500 m scale bar.
    const Vector2 north{area.x + area.width - 30 * s, area.y + 34 * s};
    DrawTriangle({north.x, north.y - 16 * s}, {north.x - 8 * s, north.y + 4 * s}, {north.x + 8 * s, north.y + 4 * s}, ink);
    centred(font, "N", {north.x, north.y + 16 * s}, 16 * s, ink);
    const float bar = 500 / (2 * extent) * area.width;
    const Vector2 bar_at{area.x + 16 * s, area.y + area.height - 22 * s};
    DrawRectangleV(bar_at, {bar, 4 * s}, ink);
    text(font, "500 m", {bar_at.x, bar_at.y - 20 * s}, 15 * s, ink);

    // Right panel: where you are, then settings.
    const float x = area.x + area.width + 16 * s, w = width - x - 16 * s;
    DrawRectangleRounded({x - 8 * s, area.y, w + 16 * s, area.height}, .03F, 6, panel);
    const auto& here = world::zones::zone(world::zones::zone_at(view.player));
    text(font, "MAPO DE VERDA", {x, area.y + 12 * s}, 24 * s, accent);
    const std::string zone_line = "ZONO " + std::string(here.name);
    text(font, zone_line.c_str(), {x, area.y + 46 * s}, 22 * s, ink);
    text(font, std::string(here.meaning).c_str(), {x, area.y + 72 * s}, 15 * s, dim);
    text(font, TextFormat("YOU  %s", grid(view.player.x, view.player.z)), {x, area.y + 94 * s}, 14 * s, ink);
    text(font, "AGORDOJ  SETTINGS", {x, area.y + 122 * s}, 17 * s, accent);
    const auto row_label = [&](int index, const char* label, const char* value) {
        const auto r = settings_button(index, width, height);
        text(font, label, {x, r.y - 22 * s}, 15 * s, dim);
        centred(font, value, {x + w / 2, r.y + r.height / 2}, 20 * s, ink);
    };
    button(settings_button(0, width, height), "-", false, font, s);
    button(settings_button(1, width, height), "+", false, font, s);
    row_label(0, settings.mouse_look ? "Mouse sensitivity" : "Touch look sensitivity",
              TextFormat("%.1f", settings.mouse_look ? settings.mouse_sensitivity : settings.look_sensitivity));
    button(settings_button(2, width, height), "-", false, font, s);
    button(settings_button(3, width, height), "+", false, font, s);
    row_label(2, "Volume", TextFormat("%d%%", static_cast<int>(std::round(settings.volume * 100))));
    button(settings_button(4, width, height), settings.muted ? "SOUND OFF" : "SOUND ON", !settings.muted, font, s);
    text(font, "Graphics", {x, settings_button(5, width, height).y - 22 * s}, 15 * s, dim);
    const char* modes[]{"AUTO", "FAST", "SHARP"};
    for (int i = 0; i < 3; ++i) button(settings_button(5 + i, width, height), modes[i], static_cast<int>(settings.graphics) == i, font, s);
    text(font, "AUTO adapts resolution to keep play smooth.", {x, settings_button(5, width, height).y + 46 * s}, 13 * s, dim);
    // Legend.
    float y = settings_button(5, width, height).y + 76 * s;
    for (const auto& zone : world::zones::zones) {
        if (view.gang_map) break;   // a gangster's map has the standings there instead
        DrawRectangleRec({x, y, 14 * s, 14 * s}, zone.color);
        text(font, TextFormat("%s - %s", std::string(zone.name).c_str(), std::string(zone.meaning).c_str()), {x + 22 * s, y - 1 * s}, 14 * s, ink);
        y += 20 * s;
    }
    if (!view.stops.empty()) {
        DrawRectangleRounded({x, y, 14 * s, 14 * s}, .3F, 4, Color{250, 205, 40, 255});
        centred(font, "H", {x + 7 * s, y + 7 * s}, 10 * s, Color{25, 25, 25, 255});
        text(font, "Bus stop  ·  green: a bus on Linio 1", {x + 22 * s, y - 1 * s}, 14 * s, ink);
    }
    if (!view.turf.empty()) {
        y += 20 * s;
        DrawTriangle({x + 7 * s, y}, {x, y + 7 * s}, {x + 14 * s, y + 7 * s}, Color{46, 204, 96, 255});
        DrawTriangle({x, y + 7 * s}, {x + 7 * s, y + 14 * s}, {x + 14 * s, y + 7 * s}, Color{46, 204, 96, 255});
        text(font, "Krimuloj crew (gang colour)  ·  ringed star: the gang's main base", {x + 22 * s, y - 1 * s}, 14 * s, ink);
    }
    // The gang map: the standings, biggest first, and how far your gang has to go.
    if (view.gang_map && !view.standings.empty()) {
        y += 22 * s;
        text(font, "WHO RUNS VERDA", {x, y}, 15 * s, Color{240, 214, 150, 255});
        y += 19 * s;
        for (const auto& [line, color] : view.standings) {
            DrawRectangleRec({x, y + 2 * s, 9 * s, 9 * s}, color);
            text(font, line.c_str(), {x + 16 * s, y - 1 * s}, 12 * s, ink);
            y += 14 * s;
        }
        if (!view.gang_goal.empty()) { y += 6 * s; text(font, view.gang_goal.c_str(), {x, y}, 14 * s, Color{255, 226, 140, 255}); }
    }
    // On the map: the exact place under the mouse, and the waypoint's.
    {
        std::string line;
        const Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, area)) {
            const auto w = to_world(area, mouse);
            line = TextFormat("CURSOR  %s", grid(w.x, w.y));
        }
        if (pin_) line += TextFormat("%sPIN  %s", line.empty() ? "" : "     ", grid(pin_->x, pin_->z));
        if (!line.empty()) {
            const float size = 15 * s;
            // (Along the top: the bottom has the scale bar and the waypoint hint.)
            DrawRectangle(static_cast<int>(area.x), static_cast<int>(area.y), static_cast<int>(area.width), static_cast<int>(size + 10 * s), Color{0, 0, 0, 150});
            text(font, line.c_str(), {area.x + 8 * s, area.y + 5 * s}, size, ink);
        }
    }
    button(close_button(width, height), "CLOSE  (M)", true, font, s);
}

}
