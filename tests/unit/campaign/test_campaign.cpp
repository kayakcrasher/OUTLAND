// The campaign: the opening (ashore at Fora Haveno, the skipper's offer, Ron's), the save slot file
// and how a slot reads on the campaign screen.
#include "outland/game/campaign/Campaign.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
using namespace outland::game::campaign;
namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
}

int main() {
    // Ashore at Fora Haveno: coming round, then the skipper - and only the skipper.
    Story story;
    story.start(Stage::Arrival);
    story.set_player("Klara");
    check(story.intro() && !story.talking() && !story.objective().empty(), "ashore: somebody to talk to");
    check(story.fade() == 1 && std::string(story.caption()).size() > 10, "it begins in the dark");
    float last = 1;
    bool brightens = true;
    for (int i = 0; i < 80; ++i) { story.update(.1F); brightens &= story.fade() <= last; last = story.fade(); }
    check(brightens && story.fade() == 0, "and gets light");
    check(!story.talk(Who::Ron) && story.stage() == Stage::Arrival, "Ron is on the far side of the island");
    check(story.talk(Who::Skipper) && story.stage() == Stage::Waking && story.line_number() == 1, "the skipper starts talking");
    check(story.take_changed(), "the stage moved on (a save)");
    bool esperanto = false, name = false, verdan = false, loan = false, offered_early = false;
    const int count = story.lines();
    for (int i = 0; i < count; ++i) {
        const auto* line = story.line();
        check(line && std::string(line->speaker) == Story::skipper, "the skipper speaks");
        if (line) {
            esperanto |= line->text.find("Esperanto") != std::string::npos;
            verdan |= line->text.find("You're Verdan") != std::string::npos;
            name |= line->text.find("Klara") != std::string::npos;
            loan |= line->text.find("loan") != std::string::npos;
            check(line->text.find('{') == std::string::npos, "no mark left unfilled: " + line->text);
        }
        if (i + 1 < count) offered_early |= story.room_offered();
        else check(story.room_offered(), "the last word is the offer");
        story.talk(Who::Skipper);
    }
    check(esperanto && verdan && name && loan && !offered_early, "a returning Verdan, by the name they chose, and a pickup on loan");
    check(story.stage() == Stage::Free && !story.intro() && story.take_lodging() && !story.take_home_given(), "the house up the hill; the game begins");
    check(story.objective().empty(), "no goal set: free play");
    check(story.talk(Who::Skipper) && story.talking() && story.speaking() == Who::Skipper && !story.room_offered(), "a word from the skipper");
    check(story.talk(Who::Skipper) && !story.talking(), "and done");

    // Ron, whenever the player knocks: a stranger with soup, a brother, and a room of his own to offer.
    check(story.talk(Who::Ron) && story.talking() && story.speaking() == Who::Ron, "Ron says saluton");
    bool brother = false, gang = false;
    while (story.saying() && !story.room_offered()) {
        const auto text = story.line()->text;
        brother |= text.find("My brother Dario") != std::string::npos;
        gang |= text.find("Green Hand") != std::string::npos;
        story.talk(Who::Ron);
    }
    check(brother && gang && story.room_offered(), "his brother in the Green Hand, and a room");
    story.hush();
    check(!story.talking() && !story.take_home_given(), "walking off leaves the room untaken");
    story.talk(Who::Ron);
    check(story.saying(), "and it is still going");
    while (story.saying()) story.talk(Who::Ron);
    check(story.take_home_given() && !story.take_lodging(), "taken this time");
    story.talk(Who::Ron);
    check(story.talking() && !story.saying(), "after that, just a word");
    story.talk(Who::Ron);

    // Away without a word: nothing given, nothing owed, and the skipper's offer stands.
    {
        Story alone;
        alone.start(Stage::Arrival);
        check(alone.walk_away() && alone.stage() == Stage::Free && !alone.take_lodging() && alone.take_changed(), "off on their own");
        check(!alone.walk_away(), "once");
        check(alone.talk(Who::Skipper) && alone.saying(), "back at the quay: the offer again");
        while (alone.saying()) alone.talk(Who::Skipper);
        check(alone.take_lodging(), "and taken");
        // A gangster gets no room at Ron's.
        alone.set_mood(Path::Gang, false);
        check(alone.talk(Who::Ron) && !alone.saying(), "no room for a gangster under Ron's roof");
    }
    // Nobody is anybody's uncle, and nobody is spoken to as a man or a woman.
    {
        std::vector<Line> all;
        const auto take = [&](const std::vector<Line>& lines) { all.insert(all.end(), lines.begin(), lines.end()); };
        take(Story::waking_lines()); take(Story::lodging_lines()); take(Story::skipper_lines()); take(Story::offer_lines());
        for (const auto road : {Path::None, Path::Trucker, Path::Cop, Path::Gang}) { take(Story::reaction_lines(road)); take(Story::idle_lines(road, false)); }
        for (const bool again : {false, true}) { take(Story::pickup_lines(again)); take(Story::dario_pickup_lines(again)); }
        take(Story::ultimatum_lines()); take(Story::kicked_out_lines()); take(Story::welcome_back_lines());
        for (const auto& line : all) {
            check(line.text.size() > 10, "a real line");
            for (const char* word : {"ncle", "nevo", "Nevo", "ephew", "aunt", " kid", "my boy", "grandfather", "Your mother", "your mother"})
                check(line.text.find(word) == std::string::npos, std::string(word) + " in: " + line.text);
        }
    }

    // A talk cut short by quitting starts again from its beginning.
    Story again;
    again.start(Stage::Waking);
    check(again.stage() == Stage::Arrival && !again.talking(), "quit mid-talk on the quay: back to the quay");

    // The slot file.
    CampaignState state;
    state.stage = Stage::Free;
    state.has_position = true;
    state.position = {-244.5F, .2F, -71.25F};
    state.yaw = 135;
    state.played = 7500;
    state.saved_at = 1793000000;
    state.place = "Verda";
    state.ron_truck = "creator_vehicle_7";
    state.loan_car = "creator_vehicle_9";
    state.name = "Ĝenja Ružić";
    state.look = "look_character_female_07";
    state.lodging = true;
    state.loan_left = true;   // the pickup, left half way over the highlands
    state.loan_at = {-1730.25F, 38.5F, -470.5F};
    state.loan_yaw = -28;
    state.loan_health = 72;
    state.loan_engine = 90;
    state.loan_fuel = .875F;
    CampaignState back;
    check(parse(serialise(state), back), "the slot file reads back");
    check(back.stage == Stage::Free && back.has_position && std::abs(back.position.x + 244.5F) < .01F && std::abs(back.yaw - 135) < .01F &&
          back.played == 7500 && back.saved_at == 1793000000 && back.place == "Verda" && back.ron_truck == "creator_vehicle_7", "every field");
    check(back.name == state.name && back.look == state.look && back.loan_car == "creator_vehicle_9" && back.lodging && !back.room && !back.met_ron, "who they are, and what they were lent");
    check(back.loan_left && back.loan_at.x == -1730.25F && back.loan_at.y == 38.5F && back.loan_at.z == -470.5F && back.loan_yaw == -28 && back.loan_health == 72 &&
          back.loan_engine == 90 && back.loan_fuel == .875F, "the lent pickup is where it was left, as it was");
    check(parse("stage=free\nloan_at=1,2,nan,4,5,6,7\n", back) && !back.loan_left && parse("stage=free\nloan_at=1,2\n", back) && !back.loan_left, "half a place is no place");
    // A slot from before any of this: past the old opening it keeps Ron's house; in the middle of it, the new one.
    check(parse("stage=free\nplayed=60\n", back) && back.room && back.met_ron && !back.lodging && back.name.empty(), "an older game keeps its house");
    check(parse("stage=truck\nplayed=60\n", back) && back.stage == Stage::Arrival && !back.room, "an older opening starts over");
    check(!parse("rubbish", back), "rubbish is not a campaign");
    // On the campaign screen.
    const auto used = describe(2, serialise(state), true);
    check(used.used && used.title == "SLOT 2  ·  Ĝenja Ružić" && used.detail.find("Verda  ·  2 h 05 min played") != std::string::npos, "a used slot: " + used.detail);
    const auto fresh = describe(3, "", false);
    check(!fresh.used && fresh.detail.find("New game") != std::string::npos, "an empty slot: a new game");
    const auto old = describe(1, "", true);
    check(old.used && old.detail == "Saved game", "an older save without a campaign file");

    state.name.clear();
    check(describe(2, serialise(state), true).title == "SLOT 2  ·  Verda", "with no name, the place");

    // Ron and the player's road: pleased with a trucker, overjoyed by a cop, ashamed of a
    // gangster - his words in free play change with it.
    {
        Story ron;
        ron.start(Stage::Free);
        ron.set_guest(true, true);
        ron.set_mood(Path::Cop, false);
        ron.talk();
        check(ron.line() && std::string(ron.line()->text).find("Officer") != std::string::npos, "a cop: Ron is over the moon");
        ron.talk();
        ron.set_mood(Path::Gang, false);
        ron.talk();
        check(ron.line() && std::string(ron.line()->text).find("Ahaha") == std::string::npos, "a gangster: no laughing");
        ron.talk();
        check(!Story::reaction_lines(Path::Trucker).empty() && !Story::reaction_lines(Path::Cop).empty() && !Story::reaction_lines(Path::Gang).empty(),
              "he has his say on each road");
        check(Story::reaction_lines(Path::None).empty(), "and nothing on none");
        // The talk out of turn: the reaction, line by line.
        check(ron.say(Story::reaction_lines(Path::Cop)) && ron.talking(), "his say");
        int lines = 0;
        while (ron.talking() && lines < 20) { ++lines; ron.talk(); }
        check(lines == static_cast<int>(Story::reaction_lines(Path::Cop).size()), "every line, then done");
        // The prison gate (he comes every time), then the drive home (a fade, the player moved home).
        // A gang collects its own (Dario for La Verda Mano); Ron puts the ultimatum after.
        check(Story::pickup_lines(false).front().text != Story::pickup_lines(true).front().text, "first time, and again");
        const bool ultimatum = std::any_of(Story::ultimatum_lines().begin(), Story::ultimatum_lines().end(),
                                           [](const Line& l) { return l.text.find("leave my house") != std::string::npos; });
        check(ultimatum, "the ultimatum: leave the gang or leave my house");
        check(!Story::dario_pickup_lines(false).empty() && std::string(Story::dario_pickup_lines(true).front().speaker) == "Dario", "Dario at the gate");
        check(std::string(Story::crew_pickup_lines("Montaj Lupoj").front().speaker) == "Montaj Lupoj", "a crew's driver");
        check(ron.say(Story::pickup_lines(true), true), "at the gate");
        while (ron.talking()) ron.talk();
        check(ron.driving_home(), "then he drives the player home");
        bool moved = false;
        for (int k = 0; k < 40; ++k) { ron.update(.1F); moved |= ron.take_teleport(); }
        check(moved && !ron.driving_home() && ron.fade() == 0 && ron.stage() == Stage::Free, "home, and back to free play");
        ron.set_mood(Path::Gang, true);
        ron.talk();
        check(ron.line() && std::string(ron.line()->text).find("isn't your home") != std::string::npos, "shown the door: he says so");
        // All of it is saved with the slot.
        CampaignState state;
        state.stage = Stage::Free;
        state.heard_cop = state.heard_gang = true;
        state.picked_up = state.ultimatum = state.dario_picked_up = true;
        state.ultimatum_left = 640;
        CampaignState back;
        check(parse(serialise(state), back) && back.heard_cop && back.heard_gang && !back.heard_trucker && back.picked_up && back.ultimatum && back.dario_picked_up &&
              !back.kicked_out && std::abs(back.ultimatum_left - 640) < 1, "Ron's memory is saved");
    }

    // A line with the player's name in it; "friend" for none, a capital where a sentence starts (BUG-082).
    check(address("{name}. You said that. Good, {name}.", "Vera") == "Vera. You said that. Good, Vera.", "by name");
    check(address("{name}. You said that. {name}? Good, {name}.", "") == "Friend. You said that. Friend? Good, friend.", "with none");
    check(address("Ron (phone): \"Come home, {name}.\"", "") == "Ron (phone): \"Come home, friend.\"", "inside a line");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "campaign ok\n";
    return 0;
}
