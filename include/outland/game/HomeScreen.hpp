#pragma once

#include "outland/game/GameMode.hpp"
#include "outland/game/ai/CombatBot.hpp"
#include "outland/game/campaign/Campaign.hpp"
#include <array>
#include <unordered_set>
#include <vector>

namespace outland::game {

class HomeScreen {
public:
    GameMode update(
        int screen_width,
        int screen_height
    );

    void draw(
        int screen_width,
        int screen_height
    ) const;

    // (Used with OUTLAND_TITLE.) The menu's fonts, kept by the caller: its text and its big title; and
    // whether the island is already drawn behind it.
    void set_fonts(const Font* text, const Font* title) { text_font_ = text; title_font_ = title; }
    void set_over_scene(bool over) { over_scene_ = over; }

    static Rectangle mode_button(int index,int width,int height);
    static Rectangle difficulty_button(int width,int height);
    static Rectangle lan_button(int width,int height);
    // LAN PLAY was pressed (the LAN screen opens); read once.
    bool take_lan() { const bool lan=lan_; lan_=false; return lan; }
    // SETTINGS (top right): the pause menu's settings page, before playing; read once.
    static Rectangle settings_button(int width,int height);
    bool take_settings() { const bool open=settings_; settings_=false; return open; }
    // A controller's highlight: which button A would press (-1: none, the pad not used yet).
    [[nodiscard]] int focus() const { return focus_; }

    // CAMPAIGN opens the three save slots: pick one to play (a used one carries on, an empty one
    // asks who is coming home first: take_new, game::campaign::ArrivalUI); ERASE (tapped twice) clears one; BACK closes them.
    static constexpr int slot_count = 3;
    static Rectangle slot_button(int index, int width, int height);
    static Rectangle erase_button(int index, int width, int height);
    static Rectangle back_button(int width, int height);
    [[nodiscard]] bool slots_open() const { return slots_open_; }
    void close_slots() { slots_open_ = false; focus_ = -1; }
    void set_slots(const std::array<campaign::SlotInfo, slot_count>& slots) { slots_ = slots; }
    // The slot chosen with CAMPAIGN (1-3), and a slot to erase (read once; 0 if none).
    [[nodiscard]] int slot() const { return slot_; }
    // An empty slot was picked: its number, once (0 if none).
    int take_new() { const int n = new_; new_ = 0; return n; }
    int take_erase() { const int e = erase_; erase_ = 0; return e; }
    // Dev builds: pick this slot straight away when CAMPAIGN is chosen (screenshots).
    void set_auto_slot(int slot) { auto_slot_ = slot; }
    void choose_slot(int slot) { slot_ = slot; }

    // Battle Royale opponent skill, cycled from the menu.
    [[nodiscard]] ai::BotLevel bot_level() const { return bot_level_; }
    void set_bot_level(ai::BotLevel level) { bot_level_ = level; }

private:
    const Font* text_font_{nullptr};
    const Font* title_font_{nullptr};
    bool over_scene_{false};
    std::unordered_set<int> previous_;
    ai::BotLevel bot_level_{ai::BotLevel::Medium};
    bool lan_{false}, settings_{false};
    int focus_{-1};
    // The buttons a controller steps through, top to bottom, on the page showing.
    std::vector<Rectangle> focusable(int width,int height) const;
    bool slots_open_{false};
    std::array<campaign::SlotInfo, slot_count> slots_{};
    int slot_{1}, new_{0}, erase_{0}, erase_armed_{0}, auto_slot_{0};
    double erase_until_{0};
    GameMode selected_{
        GameMode::Home
    };
};

} // namespace outland::game
