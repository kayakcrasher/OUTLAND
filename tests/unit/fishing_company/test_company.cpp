// The fishing company's rules (docs/fishing-company.md): signing on, the share, the trip, the save.
#include "outland/game/fishing_company/Company.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
using namespace outland::game;
using namespace outland::game::fishing_company;
using fishing::Catch;
using fishing::Species;
namespace {
int failed = 0;
void check(bool ok, const std::string& what) { if (!ok) {++failed; std::printf("FAIL: %s\n", what.c_str());} }
const Choice* find(const std::vector<Choice>& list, Do what) {
    const auto it = std::find_if(list.begin(), list.end(), [&](const Choice& c) {return c.what == what;});
    return it == list.end() ? nullptr : &*it;
}
int hundred(const Catch&) { return 100; }
// Every line the menu can show fits in it (a longer one runs off its edge).
void menu_fits(const Company& work) {
    for (int k = 0; k < 256; ++k) {
        Situation now{(k & 1) != 0, (k & 2) != 0, k & 4 ? 80 : 0, k & 4 ? 12345 : 0, (k & 8) != 0, static_cast<BoatPlace>(k >> 4 & 3)};
        for (const int yard : {0, 1})
            for (const auto& c : work.choices(yard, now)) check(c.title.size() <= 26 && c.detail.size() <= 43 && c.price.size() <= 9, "too long for the menu: " + c.title + " | " + c.detail);
    }
}
}

int main() {
    // The share, as the maintainer set it.
    check(share(false, false) == 30 && share(true, false) == 45 && share(true, true) == 70, "30, 45 and 70 percent");

    Company work;
    Situation now;
    bool rod = false;
    // Not hired: nothing to put ashore, nothing to leave, and a policeman is turned away.
    check(!work.hired() && find(work.choices(0, now), Do::SignOn)->may && !find(work.choices(0, now), Do::Unload) && !find(work.choices(0, now), Do::Leave), "the first talk");
    check(work.choices(-1, now).empty() && work.choices(9, now).empty() && !work.sign_on(9, now, rod).empty(), "no such yard");
    now.on_duty = true;
    check(!find(work.choices(0, now), Do::SignOn)->may && !work.sign_on(0, now, rod).empty() && !work.hired(), "not in uniform");
    now.on_duty = false;
    check(work.land({{{{Species::Moruo, 3}}, false}}, false, hundred).pay == 0, "nobody pays a stranger");
    check(!work.leave(now).empty(), "nothing to leave");
    menu_fits(work);
    // Signed on: a rod, once.
    check(work.sign_on(0, now, rod).empty() && rod && work.hired() && work.yard()->id == "suda", "signed on at Suda Haveno");
    check(work.welcome(false, rod).find("30 percent") != std::string::npos && work.welcome(true, false).find("70") != std::string::npos, "told the share");
    check(!work.sign_on(0, now, rod).empty(), "not twice");
    menu_fits(work);
    check(!find(work.choices(0, now), Do::Unload)->may && !find(work.choices(0, now), Do::Fetch), "an empty hold, the boat at the yard");

    // Putting it ashore.
    const Load mine{{{Species::Tinuso, 120}, {Species::Moruo, 6}}, false}, own{{{Species::Moruo, 6}}, true};
    auto got = work.land({mine}, false, hundred);
    check(got.fish == 2 && got.crates == 7 && got.sold == 200 && got.pay == 60 && got.percent == 30 && got.trip, "crew: 30% of 200");
    got = work.land({mine}, true, hundred);
    check(got.pay == 90 && got.percent == 45, "an owner in the company's boat: 45%");
    got = work.land({own}, true, hundred);
    check(got.pay == 70 && got.percent == 70 && !got.trip, "in their own: 70%; one cod is not a trip");
    got = work.land({mine, own}, true, hundred);
    check(got.pay == 160 && got.sold == 300 && got.fish == 3, "both boats, each at its own share");
    check(work.state().trips == 3 && work.state().earned == 60 + 90 + 70 + 160 && work.state().crates == 7 + 7 + 1 + 8, "on the record");
    check(work.land({{{}, false}}, false, hundred).pay == 0 && work.state().trips == 3, "an empty hold pays nothing");
    check(Company::reckon({own}, true, [](const Catch&) {return 45;}).pay == 32, "to the nearest krona");
    check(Company::receipt(got).find("160 kr") != std::string::npos, "told what it came to");

    // The boat away, wrecked, and a catch still in her.
    now.boat = BoatPlace::Away;now.catch_out = true;
    check(find(work.choices(0, now), Do::Fetch) && find(work.choices(0, now), Do::Fetch)->detail.find("lost") != std::string::npos, "fetched, and the catch lost");
    check(!find(work.choices(0, now), Do::Leave)->may && !work.leave(now).empty() && !work.sign_on(1, now, rod).empty() && !find(work.choices(1, now), Do::SignOn)->may, "no leaving with the company's fish");
    now = {};
    // The other yard; no second rod. The boat in the world stays known, her old place does not.
    work.boat().vehicle = "boat_7";work.boat().kept = true;
    check(work.sign_on(1, now, rod).empty() && !rod && work.yard()->id == "luma" && work.boat().vehicle == "boat_7" && !work.boat().kept, "over to Porto Luma");
    for (int i = 0; i < 9; ++i) check(!work.talk(i % 2, now).empty(), "a word");

    // The save.
    auto& boat = work.boat();
    boat = {true, {2300.5F, -38, -360.25F}, 91, 80, 70, .5F, {{Species::Tinuso, 120.5F}, {Species::Sardino, .05F}}, "boat_7"};
    const auto text = work.serialise();
    Company back;
    check(back.parse(text) && back.serialise() == text, "saved and read back the same");
    const auto& b = back.state().boat;
    check(back.yard() && back.yard()->id == "luma" && back.state().trips == 3 && b.kept && b.at.x == 2300.5F && b.fuel == .5F && b.vehicle.empty(), "the loan");
    check(b.hold.size() == 2 && b.hold[0].species == Species::Tinuso && b.hold[0].kg == 120.5F, "and what is in her hold");
    Company none;
    check(none.parse(Company{}.serialise()) && !none.hired(), "a player who never signed on");
    // A spoilt save changes nothing.
    const std::string head = "FISHING_COMPANY 1\nyard=suda\n";
    for (const std::string& bad : {std::string(), std::string("hello"), std::string("FISHING_COMPANY 1\nyard=mars\n"), head + "trips=-4\n", head + "boat=1 2 nan 0 1 1 1\n",
                                   head + "boat=1 2\n", head + "hold=1 fish_tinuso 9000\n", head + "hold=1 shoe 1\n", head + "hold=900 fish_moruo 3\n", head + "hold=2 fish_moruo 3\n"})
        check(!back.parse(bad) && back.serialise() == text, "refused: " + bad);
    std::string full = head + "hold=14";
    for (int i = 0; i < 14; ++i) full += " fish_tinuso 100";   // 84 crates: more than she holds
    check(!back.parse(full), "no more than a full hold");

    // Leaving: the record stays, the boat does not.
    check(work.leave(now).empty() && !work.hired() && work.state().trips == 3 && work.boat().vehicle.empty() && work.sign_on(0, now, rod).empty() && !rod, "left, and back again without a second rod");
    if (failed) {std::printf("%d failed\n", failed); return 1;}
    std::puts("fishing company tests passed");
}
