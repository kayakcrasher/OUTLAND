// Fiŝkaptado: shore fishing's rules - what bites where and when, the cast, the strike, the fight
// (a careful angler lands most fish, one who never lets go snaps lines on big cod, one who never
// reels loses them), bait, and the catch journal.
#include "outland/game/fishing/Fishing.hpp"
#include <cstdlib>
#include <iostream>
#include <numeric>

using namespace outland::game::fishing;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
constexpr float dt = 1.0F / 60;
// Runs frames until `until` (or a time limit); returns the last non-None event.
template <class Press>
Event run(Session& s, std::mt19937& rng, Water water, int hour, bool bait, float seconds, Press press, Event until = Event::None) {
    Event last = Event::None;
    for (float t = 0; t < seconds; t += dt) {
        const Input in = press(s);
        const Event e = s.update(dt, in, water, hour, bait, rng);
        if (e != Event::None) last = e;
        if (until != Event::None && e == until) break;
        if (e == Event::Snapped || e == Event::Escaped || e == Event::Landed) break;
    }
    return last;
}
// Cast at full power and wait for the bite.
bool cast_and_wait(Session& s, std::mt19937& rng, Water water, int hour, bool bait) {
    s.start();
    float held = 0;
    bool cast = false, splashed = false;
    for (float t = 0; t < 40; t += dt) {
        Input in;
        if (s.stage() == Stage::Ready && !cast) in.fire_pressed = in.fire_down = true;
        if (s.stage() == Stage::Winding) { held += dt; in.fire_down = held < 1.4F; }
        const Event e = s.update(dt, in, water, hour, bait, rng);
        if (e == Event::Cast) cast = true;
        if (e == Event::Splash) splashed = true;
        if (e == Event::Bite) return cast && splashed;
    }
    return false;
}
// A careful angler: reels while the line is below 0.75, lets go above 0.85.
Input careful(const Session& s) {
    static bool reeling = true;
    if (s.tension() < .6F) reeling = true;
    if (s.tension() > .82F) reeling = false;
    return {reeling, false};
}
}  // namespace

int main() {
    // What bites where: every water's weights sum to 100; no eels by day, eels at night; cod
    // rule the rocks, mackerel and herring the harbour and the beach.
    for (const Water w : {Water::Harbour, Water::Rocks, Water::Beach, Water::Open, Water::Deep}) {
        for (const int hour : {3, 13, 22}) {
            const auto k = weights(w, hour);
            check(std::accumulate(k.begin(), k.end(), 0) == 100, "weights sum to 100");
            check((k[3] > 0) == night(hour), "eels only at night");
        }
    }
    check(weights(Water::Rocks, 12)[2] > weights(Water::Harbour, 12)[2], "cod on the rocks");
    check(weights(Water::Beach, 12)[1] > weights(Water::Beach, 12)[2], "herring off the beach");
    // The big ones only out at sea: nothing heavier than a monkfish from the shore, and the deep
    // sea's tuna, sharks and swordfish only far out. Every species bites somewhere.
    for (const Water w : {Water::Harbour, Water::Rocks, Water::Beach})
        for (const int hour : {3, 13})
            for (std::size_t i = 0; i < species_count; ++i)
                check(weights(w, hour)[i] == 0 || info(static_cast<Species>(i)).heavy < .2F, "no big game from the shore");
    for (const Species big : {Species::Blusarko, Species::Tinuso, Species::Glavfiso, Species::Sunfiso})
        check(weights(Water::Open, 13)[static_cast<std::size_t>(big)] <= 2 && weights(Water::Deep, 13)[static_cast<std::size_t>(big)] > 0,
              std::string(info(big).name) + " is the deep sea's");
    for (std::size_t i = 0; i < species_count; ++i) {
        bool somewhere = false;
        for (const Water w : {Water::Harbour, Water::Rocks, Water::Beach, Water::Open, Water::Deep})
            for (const int hour : {3, 13}) somewhere |= weights(w, hour)[i] > 0;
        check(somewhere, std::string(info(static_cast<Species>(i)).name) + " bites somewhere");
        check(info(static_cast<Species>(i)).id == static_cast<Species>(i), "the species table is in order");
    }
    check(line_capacity(Water::Deep) > line_capacity(Water::Open) && line_capacity(Water::Open) > line_capacity(Water::Beach), "more line at sea");
    // The holds: a trawler's holds many, a dinghy's a few big ones, a rowing boat's no tuna worth
    // speaking of - but every boat holds more than a fish or two.
    check(hold_room(12.5F) > hold_room(4.8F) && hold_room(4.8F) > hold_room(4.2F), "bigger boats, bigger holds");
    check(hold_room(12.5F) / hold_space(Species::Tinuso) >= 10, "a trawler holds ten tuna");
    check(hold_room(4.8F) / hold_space(Species::Tinuso) >= 3, "a dinghy holds three tuna");
    check(hold_room(4.2F) >= 8 * hold_space(Species::Skombro), "a rowing boat holds a few mackerel");
    for (std::size_t i = 0; i < species_count; ++i) check(hold_space(static_cast<Species>(i)) >= 1, "every fish takes room");
    Species sp;
    check(species_of_item("fish_tinuso", sp) && sp == Species::Tinuso, "tuna item");
    check(species_of_item("fish_moruo", sp) && sp == Species::Moruo && !species_of_item("water", sp), "fish items");

    std::mt19937 rng(7);
    // The cast: a full wind-up throws furthest; a tap still casts a little way.
    {
        Session s;
        check(cast_and_wait(s, rng, Water::Harbour, 12, true), "cast, splash, bite");
        check(s.strike_remaining() == 1, "strike countdown begins at the bite");
        s.update(dt, {}, Water::Harbour, 12, true, rng);
        check(s.strike_remaining() > 0 && s.strike_remaining() < 1, "countdown runs while the float dips");
        check(s.cast_distance() > 27 && s.cast_distance() <= Session::reach(1), "full power casts far");
        Session tap;
        tap.start();
        tap.update(dt, {true, true}, Water::Harbour, 12, false, rng);
        const float preview = tap.preview_distance();
        tap.update(dt, {false, false}, Water::Harbour, 12, false, rng);
        check(tap.stage() == Stage::Casting && tap.cast_distance() == preview && preview < 10, "a tap casts short");
    }
    // Too slow to strike: it steals the bait and the float goes back to waiting.
    {
        Session s;
        check(cast_and_wait(s, rng, Water::Harbour, 12, true) && s.baited(), "baited bite");
        const Event e = run(s, rng, Water::Harbour, 12, false, 2, [](const Session&) { return Input{}; }, Event::Missed);
        check(e == Event::Missed && s.stage() == Stage::Waiting && !s.baited(), "missed strike loses the bait");
    }
    // A careful angler lands most fish; the catch is a real fish of the right size.
    int landed = 0, trophies = 0, rounds = 200;
    Journal journal;
    for (int i = 0; i < rounds; ++i) {
        Session s;
        check(cast_and_wait(s, rng, Water::Harbour, 12, true), "round bites");
        check(s.update(dt, {true, true}, Water::Harbour, 12, true, rng) == Event::Hooked, "strike hooks");
        const Event e = run(s, rng, Water::Harbour, 12, true, 90, careful);
        if (e == Event::Landed) {
            ++landed;
            const auto& c = s.last_catch();
            const auto& inf = info(c.species);
            check(c.kg >= inf.min_kg && c.kg <= inf.max_kg, "catch weight in range");
            check(c.species != Species::Angilo, "no eel at noon");
            trophies += c.trophy;
            journal.record(c);
            check(s.stage() == Stage::Landed && s.rod_angle() > .6F, "holding it up");
        }
    }
    check(landed > rounds * 8 / 10, "a careful angler lands most fish (" + std::to_string(landed) + "/" + std::to_string(rounds) + ")");
    check(trophies < landed / 3, "trophies are rare");
    // Never letting go on the rocks: big cod snap the line.
    int snapped = 0;
    for (int i = 0; i < 60; ++i) {
        Session s;
        cast_and_wait(s, rng, Water::Rocks, 12, true);
        s.update(dt, {true, true}, Water::Rocks, 12, true, rng);
        if (run(s, rng, Water::Rocks, 12, true, 90, [](const Session&) { return Input{true, false}; }) == Event::Snapped) ++snapped;
    }
    check(snapped > 10, "cranking flat out snaps lines (" + std::to_string(snapped) + "/60)");
    // Never reeling: it throws the hook.
    {
        int escaped = 0;
        for (int i = 0; i < 30; ++i) {
            Session s;
            cast_and_wait(s, rng, Water::Beach, 12, false);
            s.update(dt, {true, true}, Water::Beach, 12, false, rng);
            if (run(s, rng, Water::Beach, 12, false, 90, [](const Session&) { return Input{}; }) == Event::Escaped) ++escaped;
        }
        check(escaped > 20, "a slack line loses fish (" + std::to_string(escaped) + "/30)");
    }
    // The deep sea: a careful angler lands most of the big ones too, but it takes a long fight.
    {
        int big = 0, big_landed = 0;
        float longest = 0;
        for (int i = 0; i < 300 && big < 40; ++i) {
            Session s;
            cast_and_wait(s, rng, Water::Deep, 13, true);
            if (info(s.last_catch().species).heavy < .7F) continue;
            ++big;
            check(s.update(dt, {true, true}, Water::Deep, 13, true, rng) == Event::Hooked, "strike hooks a big one");
            check(s.line_out() > 30, "a big one is hooked deep");
            float t = 0;
            Event e = Event::None;
            while (t < 400 && e != Event::Landed && e != Event::Snapped && e != Event::Escaped) {
                e = s.update(dt, careful(s), Water::Deep, 13, true, rng);
                t += dt;
            }
            if (e == Event::Landed) {
                ++big_landed;
                longest = std::max(longest, t);
                check(s.last_catch().kg >= 15, "a big one is big");
            }
        }
        check(big >= 20, "big game bites in the deep (" + std::to_string(big) + ")");
        check(big_landed > big * 6 / 10, "a careful angler lands most big ones (" + std::to_string(big_landed) + "/" + std::to_string(big) + ")");
        check(longest > 40, "a big one is a long fight (" + std::to_string(longest) + " s)");
    }
    // ...and so does somebody with ordinary reflexes: they see the bar 0.4 s late, and let go when it says
    // so (BUG-074: not one of them ever landed a tuna). Never letting go still breaks every line.
    for (const bool lets_go : {true, false}) {
        int big = 0, big_landed = 0;
        for (int i = 0; i < 600 && big < 60; ++i) {
            Session s;
            cast_and_wait(s, rng, Water::Deep, 13, true);
            if (info(s.last_catch().species).heavy < .7F) continue;
            ++big;
            s.update(dt, {true, true}, Water::Deep, 13, true, rng);
            std::vector<float> seen;
            bool reeling = true;
            Event e = Event::None;
            for (float t = 0; t < 400 && e != Event::Landed && e != Event::Snapped && e != Event::Escaped; t += dt) {
                seen.push_back(s.tension());
                const auto late = static_cast<std::size_t>(.4F / dt);
                const float bar = seen.size() > late ? seen[seen.size() - 1 - late] : 0;
                if (bar > .78F) reeling = false;
                if (bar < .5F) reeling = true;
                e = s.update(dt, {reeling || !lets_go, false}, Water::Deep, 13, true, rng);
            }
            big_landed += e == Event::Landed;
        }
        if (lets_go) check(big_landed > big * 7 / 10, "ordinary reflexes land most big ones (" + std::to_string(big_landed) + "/" + std::to_string(big) + ")");
        else check(big_landed == 0, "but not without letting go (" + std::to_string(big_landed) + "/" + std::to_string(big) + ")");
    }
    // An old save's journal (the first four fish) still reads.
    {
        Journal old;
        check(old.parse("2 1.5 0 0 3 13.5 0 0 1") && old.count[2] == 3 && old.trophies == 1 && old.count[11] == 0, "old journal reads");
        Journal tuna;
        tuna.count[11] = 1;
        tuna.best_kg[11] = 288.5F;
        Journal back;
        check(back.parse(tuna.serialise()) && back.best_kg[11] == 288.5F, "a big tuna's record round-trips");
        check(!back.parse("1 2 3 4"), "a broken journal is refused");
    }
    // Landed: after a moment the rod is ready again.
    {
        Session s;
        for (int tries = 0; tries < 20 && s.stage() != Stage::Landed; ++tries) {
            cast_and_wait(s, rng, Water::Harbour, 12, true);
            s.update(dt, {true, true}, Water::Harbour, 12, true, rng);
            run(s, rng, Water::Harbour, 12, true, 90, careful);
        }
        check(s.stage() == Stage::Landed, "landed one");
        run(s, rng, Water::Harbour, 12, true, 3, [](const Session&) { return Input{}; });
        check(s.stage() == Stage::Ready, "ready again");
        s.fail("It landed on the quay");
        check(s.stage() == Stage::Lost && s.note() == "It landed on the quay", "a cast can fail");
        s.stop();
        check(!s.active(), "rod away");
    }
    // The journal: counts, the biggest of each, round trip.
    {
        Journal j;
        check(j.record({Species::Moruo, 3.0F, false}) && !j.record({Species::Moruo, 2.0F, false}) && j.record({Species::Moruo, 13.5F, true}), "biggest yet");
        check(j.count[2] == 3 && j.best_kg[2] == 13.5F && j.trophies == 1, "journal counts");
        Journal back;
        check(back.parse(j.serialise()) && back.count == j.count && back.best_kg == j.best_kg && back.trophies == 1, "journal round trip");
        check(!back.parse("1 2 x"), "bad journal rejected");
    }
    std::cout << "fishing: " << landed << "/" << rounds << " landed, " << snapped << "/60 snapped\n";
    return 0;
}
