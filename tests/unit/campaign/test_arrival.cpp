// The character screen: names off the list or typed, the looks, and what a new game is told.
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/game/campaign/ArrivalUI.hpp"
#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/wardrobe/Wardrobe.hpp"
#include <algorithm>
#include <iostream>
#include <set>
using namespace outland;
using namespace outland::game::campaign;
using Row = ArrivalUI::Row;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
void type(ArrivalUI& ui, const char* text) {
    int count = 0;
    int* letters = LoadCodepoints(text, &count);
    for (int i = 0; i < count; ++i) ui.type(letters[i]);
    UnloadCodepoints(letters);
}
}

int main() {
    characters::CharacterRegistry registry;
    std::string error;
    check(registry.load(OUTLAND_SOURCE_DIR "/assets/verda/characters/character_manifest.tsv", error), "the registry: " + error);
    game::wardrobe::Catalogue catalogue;
    catalogue.build(registry);
    const auto looks = catalogue.arrivals();
    check(looks.size() >= 30 && looks.front() == catalogue.own_clothes(), "looks to choose from: " + std::to_string(looks.size()));
    int women = 0;
    for (const auto& id : looks) {
        const auto* look = catalogue.look(id);
        check(look && !look->green_hand && !look->armilejo && look->outfit.empty(), "nobody comes ashore in a gang's colours: " + id);
        women += id.find("female") != std::string::npos;
    }
    check(women >= 10 && static_cast<int>(looks.size()) - women >= 10, "men's and women's");
    const auto given = game::life::given_names(), family = game::life::surnames();
    check(given.size() == 48 && family.size() == 24 && std::is_sorted(family.begin(), family.end()), "the names Verdans go by");

    ArrivalUI ui;
    ui.open(given, family, looks, 7);
    check(ui.is_open() && ui.newcomer().look == looks.front(), "opens in the first look");
    auto who = ui.newcomer();
    check(who.name.find(' ') != std::string::npos, "with somebody's name: " + who.name);
    // Every name and look comes round, both ways.
    std::set<std::string> seen, worn;
    for (std::size_t i = 0; i < given.size(); ++i) { ui.step(Row::Given, 1); seen.insert(given_name(ui.newcomer().name)); }
    for (std::size_t i = 0; i < looks.size(); ++i) { ui.step(Row::Look, -1); worn.insert(ui.newcomer().look); }
    check(seen.size() == given.size() && worn.size() == looks.size() && ui.newcomer().name == who.name && ui.newcomer().look == who.look, "all of them, and back to the start");
    // A name of the player's own, with Verdan letters; nothing that would break the save.
    type(ui, "Ĝenja  O'Ŝaĉ=\n{n}%s-9");
    check(ui.newcomer().name == "Ĝenja O'Ŝaĉns-", "typed: " + ui.newcomer().name);
    ui.erase(); ui.erase(); ui.erase(); ui.erase();
    check(ui.newcomer().name == "Ĝenja O'Ŝa", "a letter at a time: " + ui.newcomer().name);
    type(ui, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    check(ui.newcomer().name.size() <= 48, "no longer than the save keeps");
    for (int i = 0; i < 60; ++i) ui.erase();
    check(ui.newcomer().name == who.name, "nothing typed: the name on the list");
    type(ui, "Jo");
    ui.step(Row::Look, 1);
    check(ui.newcomer().name == "Jo", "a change of look keeps it");
    ui.step(Row::Family, 1);
    check(ui.newcomer().name != "Jo", "a step through the names takes one off the list");
    // Into the save and out again.
    CampaignState state, back;
    type(ui, "Ĵak Ĥoro");
    who = ui.newcomer();
    state.name = who.name; state.look = who.look;
    check(parse(serialise(state), back) && back.name == who.name && back.look == who.look, "saved with the slot");
    std::set<std::string> strangers;
    for (int i = 0; i < 30; ++i) { ui.surprise(); strangers.insert(ui.newcomer().name + ui.newcomer().look); }
    check(strangers.size() > 25, "surprises");

    // The look they came in is their own, free, first in the shop; the old one goes on sale.
    game::economy::EconomyState wallet;
    const std::string old = catalogue.own_clothes();
    catalogue.build(registry, "look_character_female_07");
    check(catalogue.own_clothes() == "look_character_female_07" && catalogue.looks().front().id == catalogue.own_clothes() && catalogue.looks().front().price == 0, "their own clothes");
    check(game::wardrobe::wearing(wallet, catalogue)->id == "look_character_female_07", "and they have them on");
    check(catalogue.look(old) && catalogue.look(old)->price > 0 && !game::wardrobe::owns(wallet, catalogue, old), "the old ones are the shop's");
    catalogue.build(registry, "look_nonsense");
    check(catalogue.own_clothes() == old, "an unknown look: the game's own");

    // The buttons: on the screen and clear of one another, at every size.
    for (const auto [w, h] : {std::pair{1280, 720}, {590, 720}, {2400, 1080}, {390, 844}, {1024, 768}}) {
        std::vector<Rectangle> all{ArrivalUI::figure_box(w, h)};
        for (int r = 0; r < ArrivalUI::row_count; ++r) for (const bool right : {false, true}) all.push_back(ArrivalUI::arrow(static_cast<Row>(r), right, w, h));
        for (const auto b : {ArrivalUI::Button::Back, ArrivalUI::Button::Surprise, ArrivalUI::Button::Go}) all.push_back(ArrivalUI::button(b, w, h));
        for (std::size_t i = 0; i < all.size(); ++i) {
            check(all[i].x >= 0 && all[i].y >= 0 && all[i].x + all[i].width <= w && all[i].y + all[i].height <= h, "on the screen");
            for (std::size_t k = 0; k < i; ++k) check(!CheckCollisionRecs(all[i], all[k]), "one button over another");
        }
    }
    // One tap too many on the way in is not a name.
    TypingGate gate;
    gate.shut(10);
    check(!gate.open(11, false) && !gate.open(12, true), "the key that opened it, tapped again or still held");
    gate.tapped('e', 12);
    check(!gate.open(13, false), "still tapping");
    gate.tapped('M', 13.2);
    check(gate.open(13.6, false) && gate.open(13.7, true), "let go: and then an E is an E");
    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "arrival ok\n";
    return 0;
}
