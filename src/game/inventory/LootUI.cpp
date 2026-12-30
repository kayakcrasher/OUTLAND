#ifdef OUTLAND_SHOPPING
#include "outland/game/shopping/Reserve.hpp"
#endif
#include "outland/input/NativeTouch.hpp"
#include "outland/game/inventory/LootUI.hpp"
#include "outland/game/combat/CombatRenderer.hpp"
#include <raymath.h>
#include "outland/input/PointerEvents.hpp"
#include "outland/input/Gamepad.hpp"
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)
namespace outland::game::inventory {
namespace {
float scale(int height) {
    return std::max(.1F, static_cast<float>(height) / 720);
}
Rectangle scaled(Rectangle r, int height) {
    const float s = scale(height);
    return {r.x * s, r.y * s, r.width * s, r.height * s};
}
bool hit(Vector2 point, Rectangle r) {
    return point.x >= r.x && point.y >= r.y && point.x < r.x + r.width && point.y < r.y + r.height;
}
} // namespace
bool LootUI::wide(int width, int height) { return static_cast<float>(width) / scale(height) >= 1000; }
Rectangle LootUI::row_rect(std::size_t row, int width, int height) {
    const float logical_width = static_cast<float>(width) / scale(height);
    // Wide screens keep the right of the bag for the quests.
    const float rows = wide(width, height) ? logical_width * .58F - 30 : logical_width - 40;
    return scaled({20, 140 + static_cast<float>(row) * 55, rows, 49}, height);
}
Rectangle LootUI::action_rect(int action, int width, int height) {
    const float logical_width = static_cast<float>(width) / scale(height);
    const float third = (logical_width - 56) / 3;
    switch (action) {
    case 0:
        return scaled({logical_width - 116, 86, 96, 40}, height);
    case 1:
        return scaled({20, 540, third, 48}, height);
    case 2:
        return scaled({28 + third, 540, third, 48}, height);
    case 3:
        return scaled({36 + third * 2, 540, third, 48}, height);
    case 4:
        return scaled({20, 478, 100, 42}, height);
    case 6:   // QUESTS (narrow screens), beside CLOSE
        return scaled({logical_width - 236, 86, 110, 40}, height);
    default:
        return scaled({logical_width - 120, 478, 100, 42}, height);
    }
}
InventoryActions LootUI::update(const Inventory &bag, int width, int height, bool focused) {
    InventoryActions actions;
    const auto size = bag.state().stacks.size();
    if (size == 0) {
        selected_ = page_ = 0;
    } else {
        selected_ = std::min(selected_, size - 1);
        page_ = std::min(page_, (size - 1) / 6);
    }
    const auto activate = [&](Vector2 point) {
        for (std::size_t row = 0; row < 6; ++row)
            if (page_ * 6 + row < size && hit(point, row_rect(row, width, height)))
                selected_ = page_ * 6 + row;
        if (!wide(width, height) && hit(point, action_rect(6, width, height))) { quests_view_ = !quests_view_; return; }
        for (int button = 0; button < 6; ++button)
            if (hit(point, action_rect(button, width, height))) {
                if (button == 0)
                    actions.close = true;
                else if (button == 1)
                    actions.use = true;
                else if (button == 2)
                    actions.drop_one = true;
                else if (button == 3)
                    actions.drop_stack = true;
                else if (button == 4) {
                    if (page_ > 0)
                        --page_;
                    selected_ = page_ * 6;
                } else if (page_ < (size == 0 ? 0 : (size - 1) / 6)) {
                    ++page_;
                    selected_ = page_ * 6;
                }
            }
    };
    const auto buffered=input::PointerEvents::presses();
    if(focused && !warm_) for(const auto& point:buffered) activate(point);
    std::unordered_set<int> current;
    const int touches = std::max(0, outland::input::touch_count());
    for (int i = 0; i < touches; ++i) {
        const int id = outland::input::touch_id(i);
        if (id < 0 || !current.insert(id).second)
            continue;
        if (focused && !warm_ && buffered.empty() && !previous_.contains(id))
            activate(outland::input::touch_position(i));
    }
    if (focused && !warm_ && buffered.empty() && touches == 0 && !had_touch_ && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        activate(GetMousePosition());
    // The QUESTS panel: scrolled by the wheel, Page Up / Page Down, or a finger dragged on it.
    if (focused && (wide(width, height) || quests_view_)) {
        const float sc = scale(height), logical_width = static_cast<float>(width) / sc;
        const bool beside = wide(width, height);
        const float qx = beside ? logical_width * .58F + 10 : 20, qw = beside ? logical_width * .42F - 30 : logical_width - 40;
        const Rectangle panel{qx * sc, 140 * sc, qw * sc, (beside ? 330.0F : 390.0F) * sc};
        const Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, panel)) quest_scroll_ -= GetMouseWheelMove() * 40;
        if (IsKeyPressed(KEY_PAGE_DOWN)) quest_scroll_ += 200;
        if (IsKeyPressed(KEY_PAGE_UP)) quest_scroll_ -= 200;
        bool held = false;
        for (int i = 0; i < touches; ++i) {
            const int id = outland::input::touch_id(i);
            const Vector2 at = outland::input::touch_position(i);
            if (id == drag_id_) { quest_scroll_ -= (at.y - drag_y_) / sc; drag_y_ = at.y; held = true; }
            else if (drag_id_ < 0 && !previous_.contains(id) && CheckCollisionPointRec(at, panel)) { drag_id_ = id; drag_y_ = at.y; held = true; }
        }
        if (!held) drag_id_ = -1;
        quest_scroll_ = std::clamp(quest_scroll_, 0.0F, quest_overflow_);
    }
    if (focused && !warm_) {
        if (IsKeyPressed(KEY_DOWN) && size > 0) {
            selected_ = std::min(selected_ + 1, size - 1);
            page_ = selected_ / 6;
        }
        if (IsKeyPressed(KEY_UP) && selected_ > 0) {
            --selected_;
            page_ = selected_ / 6;
        }
        actions.use |= IsKeyPressed(KEY_ENTER);
        // A controller: the left stick chooses (D-pad down is the bag's own button), A uses, X drops one, B closes.
        if (const int step = input::gamepad::flick(input::gamepad::left_stick().y, stick_armed_); step && size > 0) {
            if (step > 0) selected_ = std::min(selected_ + 1, size - 1);
            else if (selected_ > 0) --selected_;
            page_ = selected_ / 6;
        }
        actions.use |= input::gamepad::menu_accept();
        actions.drop_one |= input::gamepad::pressed(GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
        if (IsKeyPressed(KEY_DELETE)) {
            if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
                actions.drop_stack = true;
            else
                actions.drop_one = true;
        }
    }
    previous_ = std::move(current);
    had_touch_ = touches > 0;
    warm_ = false;
    actions.selected = selected_;
    return actions;
}
void LootUI::draw_inventory(const ItemRegistry &registry, const LootSession &session,
                            const combat::WeaponSystem &weapons, int width, int height) const {
    const auto &bag = session.inventory();
    const float s = scale(height), logical_width = static_cast<float>(width) / s;
    rlPushMatrix();
    rlScalef(s, s, 1);
    DrawRectangle(0, 80, static_cast<int>(logical_width), 640, Fade(BLACK, .96F));
#ifdef OUTLAND_SHOPPING
    DrawText(TextFormat("BAG %d / %d", shopping::used(bag,registry),
#else
    DrawText(TextFormat("BAG %d / %d", static_cast<int>(bag.state().stacks.size()),
#endif
                        bag.capacity(registry)),
             20, 94, 23, RAYWHITE);
    DrawText(TextFormat("%s  %d loaded / %d loose",
                        weapons.available() ? weapons.weapon().name : "NO WEAPON",
                        weapons.ammo().loaded, weapons.ammo().reserve),
             20, 120, 15, GRAY);
    // QUESTS: beside the bag on a wide screen; on a narrow one, instead of it (the QUESTS button).
    const bool beside = wide(width, height);
    // Written in the Esperanto font when there is one.
    const auto measure = [&](const std::string& text, int size) {
        return font_ && font_->baseSize > 0 ? static_cast<int>(MeasureTextEx(*font_, text.c_str(), static_cast<float>(size), static_cast<float>(size) / 10).x)
                                            : MeasureText(text.c_str(), size);
    };
    const auto write = [&](const std::string& text, int x, int y, int size, Color colour) {
        if (font_ && font_->baseSize > 0) DrawTextEx(*font_, text.c_str(), {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(size), static_cast<float>(size) / 10, colour);
        else DrawText(text.c_str(), x, y, size, colour);
    };
    if (beside || quests_view_) {
        const float qx = beside ? logical_width * .58F + 10 : 20, qw = beside ? logical_width * .42F - 30 : logical_width - 40;
        const float qh = beside ? 330.0F : 390.0F;   // (beside: clear of PREV / NEXT at y 478)
        DrawRectangle(static_cast<int>(qx), 140, static_cast<int>(qw), static_cast<int>(qh), Fade(Color{24, 30, 24, 255}, .95F));
        write("QUESTS", static_cast<int>(qx) + 12, 148, 20, Color{185, 202, 139, 255});
        const float top = 174, bottom = 140 + qh - 8;
        float y = top + 2 - quest_scroll_;
        if (quests_.empty()) write("Nothing in hand. Talk to people: a boss, the Policio, Verda Transporto.", static_cast<int>(qx) + 12, static_cast<int>(y), 14, GRAY);
        // Clipped to the panel top and bottom: what doesn't fit is a scroll away. (Not at the sides:
        // every line is wrapped to the panel already, and on a phone the clip box came out narrower
        // than the panel, cutting the line ends and the stats' right column off.)
        BeginScissorMode(0, static_cast<int>(top * s), width, static_cast<int>((bottom - top) * s));
        for (const auto& quest : quests_) {
            DrawRectangle(static_cast<int>(qx) + 8, static_cast<int>(y), 4, 18, quest.colour);
            write(quest.title, static_cast<int>(qx) + 18, static_cast<int>(y), 17, quest.colour);
            y += 22;
            // The brief (and the status line), wrapped to the panel.
            const auto wrapped = [&](const std::string& text, int size, Color colour) {
                std::string line, word;
                const auto flush = [&] { if (!line.empty()) { write(line, static_cast<int>(qx) + 18, static_cast<int>(y), size, colour); y += static_cast<float>(size) + 3; line.clear(); } };
                // (A newline starts a fresh line; each line wraps on its own.)
                for (std::size_t i = 0; i <= text.size(); ++i) {
                    const char c = i < text.size() ? text[i] : ' ';
                    if (c != ' ' && c != '\n') { word += c; continue; }
                    if (!word.empty()) {
                        const std::string trial = line.empty() ? word : line + " " + word;
                        if (measure(trial, size) > qw - 36 && !line.empty()) { flush(); line = word; }
                        else line = trial;
                        word.clear();
                    }
                    if (c == '\n') flush();
                }
                flush();
            };
            wrapped(quest.detail, 15, RAYWHITE);
            // A record (the player's stats): label and value, in two columns where both fit side by
            // side, else one (a phone's narrow panel), so nothing runs off the edge.
            int widest = 0;
            for (const auto& [label, value] : quest.table) widest = std::max(widest, measure(label, 14) + measure(value, 15) + 24);
            const int columns = static_cast<float>(widest * 2 + 12) <= qw - 36 ? 2 : 1;
            for (std::size_t k = 0; k < quest.table.size(); ++k) {
                const int c = static_cast<int>(k % static_cast<std::size_t>(columns));
                const float col = (qw - 36) / static_cast<float>(columns) - (columns > 1 ? 12.0F : 0.0F);
                const float cx = qx + 18 + static_cast<float>(c) * (qw - 36) / static_cast<float>(columns);
                const auto& [label, value] = quest.table[k];
                write(label, static_cast<int>(cx), static_cast<int>(y), 14, GRAY);
                write(value, static_cast<int>(cx + col - static_cast<float>(measure(value, 15))), static_cast<int>(y), 15, RAYWHITE);
                if (c == columns - 1 || k + 1 == quest.table.size()) y += 18;
            }
            if (!quest.status.empty()) wrapped(quest.status, 14, GRAY);
            y += 12;
        }
        EndScissorMode();
        quest_overflow_ = std::max(0.0F, y + quest_scroll_ - bottom);
        if (quest_overflow_ > 0) {
            const char* more = quest_scroll_ < quest_overflow_ - 1 ? "more below - scroll" : "top - scroll up";
            write(more, static_cast<int>(qx + qw) - measure(more, 13) - 12, 152, 13, GRAY);
            // The scroll bar.
            const float track = bottom - top, thumb = std::max(24.0F, track * track / (track + quest_overflow_));
            DrawRectangle(static_cast<int>(qx + qw) - 5, static_cast<int>(top + (track - thumb) * quest_scroll_ / quest_overflow_), 3, static_cast<int>(thumb),
                          Fade(Color{185, 202, 139, 255}, .7F));
        }
    }
    if (!beside) {
        const auto q = action_rect(6, width, height);
        const float s2 = scale(height);
        const Rectangle r{q.x / s2, q.y / s2, q.width / s2, q.height / s2};
        DrawRectangleRec(r, quests_view_ ? Color{80, 100, 72, 255} : DARKGRAY);
        DrawText(quests_view_ ? "BAG" : TextFormat("QUESTS %d", static_cast<int>(quests_.size())), static_cast<int>(r.x) + 9, static_cast<int>(r.y) + 12, 16, RAYWHITE);
    }
    for (std::size_t row = 0; row < 6 && !(quests_view_ && !beside); ++row) {
        const auto index = page_ * 6 + row;
        const auto rect = row_rect(row, static_cast<int>(logical_width), 720);
        DrawRectangleRec(rect, Fade(index == selected_ ? DARKGREEN : DARKGRAY, .9F));
        if (index < bag.state().stacks.size()) {
            const auto &stack = bag.state().stacks[index];
            const auto *item = registry.find(stack.item);
            DrawText(TextFormat("%s  x%d", item ? item->name.c_str() : stack.item.c_str(),
                                stack.quantity),
                     30, 148 + static_cast<int>(row) * 55, 19, RAYWHITE);
#ifdef OUTLAND_SHOPPING
            if (item && item->category==ItemCategory::Ammo)
                DrawText("AMMO RESERVE   /   0 SLOTS",30,172+static_cast<int>(row)*55,13,SKYBLUE);
            else
#endif
            if (item)
                DrawText(category_name(item->category), 30, 172 + static_cast<int>(row) * 55, 13,
                         GRAY);
        }
    }
    const char *labels[]{"CLOSE", "USE / EQUIP", "DROP 1", "DROP STACK", "PREV", "NEXT"};
    for (int action = 0; action < 6; ++action) {
        const auto rect = action_rect(action, static_cast<int>(logical_width), 720);
        DrawRectangleRec(rect, DARKGRAY);
        DrawText(labels[action], static_cast<int>(rect.x) + 9, static_cast<int>(rect.y) + 14, 16,
                 RAYWHITE);
    }
    DrawText(TextFormat("Page %d / %d", static_cast<int>(page_) + 1,
                        std::max(1, static_cast<int>((bag.state().stacks.size() + 5) / 6))),
             140, 490, 18, GRAY);
    DrawText("I / CLOSE: close   arrows: select   Enter: use   Delete: drop", 20, 608, 14, GRAY);
    DrawText(session.status().c_str(), 20, 640, 15, GRAY);
    rlPopMatrix();
}
Color LootUI::rarity_color(Rarity rarity) {
    switch (rarity) {
        case Rarity::Epic: return {196, 92, 255, 255};
        case Rarity::Rare: return {70, 150, 255, 255};
        case Rarity::Uncommon: return {90, 220, 110, 255};
        default: return {235, 235, 225, 255};
    }
}

void LootUI::draw_world(const ItemRegistry &registry, const LootWorld &world, Vector3 player,
                        bool light) {
    const float time = static_cast<float>(GetTime());
    // Glow and beams first, without writing depth, so the models stand in them.
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    for (const auto &pickup : world.state().pickups) {
        const float d2 = Vector3DistanceSqr(player, pickup.position);
        const auto rarity = rarity_of(pickup.item);
        // The best finds show from further off: a beam of their colour over them.
        if (d2 > (rarity >= Rarity::Rare ? 140.0F * 140.0F : 60.0F * 60.0F) || rarity == Rarity::Common)
            continue;
        const Color c = rarity_color(rarity);
        const float pulse = .75F + .25F * std::sin(time * 3 + pickup.position.x);
        DrawCylinder({pickup.position.x, pickup.position.y + .01F, pickup.position.z}, .42F, .42F, .02F, 16,
                     Fade(c, .28F * pulse));
        DrawCircle3D({pickup.position.x, pickup.position.y + .03F, pickup.position.z}, .45F, {1, 0, 0}, 90, Fade(c, .9F));
        if (rarity >= Rarity::Rare) {
            const float tall = rarity == Rarity::Epic ? 5.0F : 2.6F;
            DrawCylinder(pickup.position, .05F, .02F, tall, 6, Fade(c, .55F * pulse));
            DrawCylinder(pickup.position, .16F, .02F, tall * .7F, 8, Fade(c, .16F * pulse));
        }
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    for (const auto &pickup : world.state().pickups) {
        if (Vector3DistanceSqr(player, pickup.position) > 60 * 60)
            continue;
        const auto *item = registry.find(pickup.item);
        if (!item)
            continue;
        const Color tint = light && Vector3DistanceSqr(player, pickup.position) < 8 * 8
                               ? Color{255, 244, 200, 255}
                               : WHITE;
        if (item->model.empty()) {
            // Lying on its side on the ground.
            combat::CombatRenderer::draw_gun(Vector3Add(pickup.position, {0, .025F, 0}), {1, 0, 0}, {0, 0, 1},
                                             *item->weapon, 0, 0, false);
            continue;
        }
        auto *model = models_.load(
            (std::filesystem::path(asset_root_) / item->model).string(), [](Model &value) {
                value.transform = MatrixIdentity();
                const auto bounds = assets::transformed_model_bounds(value);
                const float unit = pickup_unit_scale(bounds);
                if(unit==0) return false;
                value.transform = MatrixScale(unit,unit,unit);
                return true;
            });
        // Anything better than common turns slowly and bobs, catching the eye.
        const bool show = rarity_of(pickup.item) != Rarity::Common;
        const float spin = show ? std::fmod(time * 40 + pickup.position.x * 13, 360.0F) : 0;
        const Vector3 at = show ? Vector3Add(pickup.position, {0, .06F + .04F * std::sin(time * 2.2F + pickup.position.z), 0}) : pickup.position;
        if (model)
            DrawModelEx(*model, at, {0, 1, 0}, spin,
                        {item->size, item->size, item->size}, tint);
    }
    if (light)
        DrawCircle3D({player.x, player.y + .02F, player.z}, 3, {1, 0, 0}, 90, Fade(YELLOW, .35F));
}
} // namespace outland::game::inventory
