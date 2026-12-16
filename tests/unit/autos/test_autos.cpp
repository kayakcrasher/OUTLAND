// The motor trade's rules (game::autos): what a mechanic's parts do to a car, the paint, repairs,
// Marnafto's pumps, the car lot's stock and the bought cars' save lines.
#include "outland/game/autos/Autos.hpp"
#include "outland/world/WorldAsset.hpp"
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace outland;
namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
}

int main() {
    namespace autos = game::autos;
    // A factory car: nothing changed.
    world::VehiclePlacementState car;
    const auto factory = autos::mods_of(car);
    check(factory == autos::Mods{} && autos::valid(factory), "a factory car has factory parts");
    const auto stock = autos::tuning(factory);
    check(stock.power == 1 && stock.top == 1 && stock.wheel == 1 && stock.armour == 1 && stock.slope == 0, "factory parts change nothing");

    // The V8, monster tyres, a bull bar and a coat of red.
    autos::Mods big{1, 2, 3, 2};
    check(autos::valid(big), "a full build is valid");
    autos::apply(big, car);
    check(car.power > 1.5F && car.top > 1.1F, "the big block: more power, more top speed");
    check(car.wheel > 1.5F && car.slope > 10, "monster tyres: big wheels that climb");
    check(car.armour < .5F, "a bull bar takes the crashes");
    check(car.painted && car.paint.r == autos::paints[1].color.r && car.paint.g == autos::paints[1].color.g, "painted racing red");
    check(autos::mods_of(car) == big, "the car remembers what was fitted");
    autos::apply(autos::Mods{}, car);
    check(!car.painted && car.power == 1 && car.wheel == 1, "back to factory");
    check(!autos::valid(autos::Mods{static_cast<int>(autos::paints.size()), 0, 1, 0}) && !autos::valid(autos::Mods{-1, static_cast<int>(autos::engines.size()), 1, 0}) && !autos::valid(autos::Mods{-1, 0, 4, 0}),
          "no such parts");
    autos::Mods back;
    check(autos::parse(autos::serialise(big), back) && back == big, "mods survive a save");
    check(!autos::parse("1 2", back) && !autos::parse("1 9 1 0", back), "bad mods are refused");
    // The depot's work on a rig: plating and a roof gun, saved with the rest (older saves have neither).
    check(autos::parse("1 2 3 2", back) && back.plating == 0 && back.gun == 0, "an older save: no plating, no gun");
    autos::Mods armed{-1, 1, 1, 0, 2, 1};
    check(autos::valid(armed) && autos::parse(autos::serialise(armed), back) && back == armed, "plating and the roof gun survive a save");
    check(autos::tuning(armed).plating == .25F && autos::tuning(armed).gun && autos::tuning({-1, 0, 1, 0, 1, 0}).plating == .5F, "plating stops rounds");
    check(!autos::valid(autos::Mods{-1, 0, 1, 0, 3, 0}) && !autos::valid(autos::Mods{-1, 0, 1, 0, 0, 2}), "no such plating or gun");
    world::VehiclePlacementState plated;
    autos::apply(armed, plated);
    check(plated.gun && plated.plating == .25F && autos::mods_of(plated) == armed, "the rig remembers its fit-out");
    // More engines: petrol for the cars, diesels for the rigs, cheapest first, each pulling harder
    // than the one before; the saved indices of the first three stay put.
    check(std::string(autos::engines[2].name) == "V8 big block" && autos::engines[2].power == 1.65F, "the V8 keeps its place in old saves");
    for (const bool rig : {false, true}) {
        const auto choices = autos::engine_choices(rig);
        check(choices.size() >= 4 && choices.front() == 0, std::string(rig ? "diesels" : "petrol engines") + " on offer, the factory one first");
        for (std::size_t i = 1; i < choices.size(); ++i) {
            const auto& e = autos::engines[static_cast<std::size_t>(choices[i])], &prev = autos::engines[static_cast<std::size_t>(choices[i - 1])];
            check(e.diesel == rig && e.price > prev.price && e.power > prev.power, std::string("each dearer engine pulls harder: ") + e.name);
        }
    }
    check(autos::tuning({-1, 8, 1, 0}).power > 2 && autos::tuning({-1, 8, 1, 0}).slope >= 6, "the road-train diesel pulls up steeper ground");
    // Long-range tanks for a rig, saved (older lines have the factory tanks).
    autos::Mods tanked{-1, 7, 1, 0, 1, 0, 2};
    check(autos::valid(tanked) && autos::tuning(tanked).range > 2 && autos::parse(autos::serialise(tanked), back) && back == tanked, "road-train tanks, saved");
    check(autos::parse("-1 1 1 0 2 1", back) && back.tank == 0, "an older save: factory tanks");
    check(!autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 3}), "no such tanks");
    // Smaller tyres sit low and grip; bigger ones lift the car.
    check(autos::tuning({-1, 0, 0, 0}).wheel < 1 && autos::tuning({-1, 0, 0, 0}).grip > 1, "low-profile tyres");

    // Repairs: nothing to fix costs nothing; a wreck costs plenty, and comes back new.
    world::VehiclePlacementState wreck;
    check(autos::repair_cost(wreck) == 0, "nothing to fix");
    wreck.health = 20; wreck.engine = 40; wreck.tires = {0, 100, 100, 50}; wreck.destroyed = true;
    check(autos::repair_cost(wreck) > 500, "a wreck costs: " + std::to_string(autos::repair_cost(wreck)));
    autos::repair(wreck);
    check(wreck.health == 100 && wreck.engine == 100 && wreck.tires[0] == 100 && !wreck.destroyed, "good as new");

    // Marnafto: a full tank costs nothing; an empty one 60 litres at 2 kr; short of cash, what it buys.
    check(autos::fill_cost(1) == 0 && autos::fill_cost(0) == static_cast<int>(autos::tank_litres) * autos::litre_price, "the price of a tank");
    std::int64_t money = 1000;
    float fuel = autos::fill(.25F, money);
    check(std::abs(fuel - 1) < 1e-4F && money == 1000 - 90, "filled up: 45 litres, 90 kr (" + std::to_string(money) + ")");
    money = 30;
    fuel = autos::fill(0, money);
    check(money == 0 && std::abs(fuel - .25F) < 1e-3F, "30 kr buys a quarter of a tank");

    // The car lot sells real cars, cheapest first, the GT dearest.
    for (std::size_t i = 1; i < autos::dealer.size(); ++i) check(autos::dealer[i].price > autos::dealer[i - 1].price, "the lot's prices rise");

    // A bought car's save line.
    autos::OwnedCar mine{"truck", "creator_vehicle_7", {3, 1, 2, 1}, {12.5F, 3, -40.25F}, 87, .5F};
    autos::OwnedCar loaded;
    check(autos::parse(autos::serialise(mine), loaded) && loaded.definition == "truck" && loaded.mods == mine.mods &&
          std::abs(loaded.at.z + 40.25F) < 1e-3F && std::abs(loaded.yaw - 87) < 1e-3F && std::abs(loaded.fuel - .5F) < 1e-4F && loaded.vehicle.empty(),
          "a bought car survives a save (its id is the session's)");
    check(autos::parse("semi 0 0 1 0 1 2 3 4 1", loaded) && loaded.definition == "semi" && loaded.mods.plating == 0, "an older car line still loads");
    autos::OwnedCar rig{"semi", "", {-1, 0, 1, 0, 1, 1}, {1, 2, 3}, 0, 1};
    check(autos::parse(autos::serialise(rig), loaded) && loaded.mods == rig.mods, "an armed rig's save line");
    autos::OwnedCar long_haul{"semi", "", {-1, 8, 2, 0, 2, 1, 1}, {1, 2, 3}, 0, 1};
    check(autos::parse(autos::serialise(long_haul), loaded) && loaded.mods == long_haul.mods, "a long-haul rig's save line");
    // The workshop's bolt-ons: straight pipes, a race wing, limo tint, gold rims, pink underglow.
    autos::Mods street{2, 1, 0, 0, 0, 0, 0, 2, 2, 2, 3, 3};
    check(autos::valid(street) && autos::parse(autos::serialise(street), back) && back == street, "the bolt-ons survive a save");
    check(autos::parse("1 2 3 2 0 0 1", back) && back.tank == 1 && back.exhaust == 0 && back.glow == 0, "an older save: no bolt-ons");
    check(!autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 3}) && !autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 5}), "no such bolt-ons");
    const auto loud = autos::tuning(street), plain = autos::tuning({2, 1, 0, 0});
    check(loud.power > plain.power && loud.grip > plain.grip && loud.top < plain.top, "pipes add power, the wing grip (and drag)");
    world::VehiclePlacementState dressed;
    autos::apply(street, dressed);
    check(autos::mods_of(dressed) == street && dressed.mods[11] == 3, "the car remembers its bolt-ons");
    autos::OwnedCar show{"muscle", "", street, {4, 0, 5}, 90, .75F};
    check(autos::parse(autos::serialise(show), loaded) && loaded.mods == street, "a dressed-up car's save line");
    // In storage (the valet's garage, a marina): one more word, and older lines load as out in the world.
    autos::OwnedCar kept = show;
    kept.stored = "garage";
    check(autos::parse(autos::serialise(kept), loaded) && loaded.stored == "garage" && loaded.mods == street, "a stored car's save line");
    check(autos::parse(autos::serialise(show), loaded) && loaded.stored.empty(), "a car on the street is not stored");
    check(!autos::parse(autos::serialise(show) + " @Gar age", loaded) && !autos::parse(autos::serialise(show) + " @", loaded), "a bad place is refused");
    {
        std::vector<autos::OwnedCar> fleet{show, kept, kept};
        check(autos::out_in_world(fleet) == 1 && autos::in_storage(fleet) == 2, "out and in storage are counted apart");
    }
    check(!autos::parse("tr uck 0 0 1 0 1 2 3 4 1", loaded) && !autos::parse("truck 0 0 1 0 1 2 3 4 2", loaded), "bad car lines are refused");

    // The paint shop and the new workshop rows: a livery, the suspension, brakes, a horn.
    autos::Mods custom = street;
    custom.paint = 17; custom.livery = 5; custom.suspension = 2; custom.brakes = 2; custom.horn = 3;
    check(autos::valid(custom) && autos::parse(autos::serialise(custom), back) && back == custom, "livery, suspension, brakes and horn survive a save");
    check(autos::parse(autos::serialise(street), back) && back == street && back.livery == 0 && back.horn == 0, "an older save: no livery, factory horn");
    {
        // A twelve-number save line (before the liveries) still loads, with the factory four.
        std::string twelve = autos::serialise(street);
        twelve = twelve.substr(0, twelve.rfind(' '));   // (drop the horn,
        twelve = twelve.substr(0, twelve.rfind(' '));   //  the brakes,
        twelve = twelve.substr(0, twelve.rfind(' '));   //  the suspension
        twelve = twelve.substr(0, twelve.rfind(' '));   //  and the livery)
        check(autos::parse(twelve, back) && back == street, "a bolt-on save from before the liveries");
        check(!autos::parse(twelve + " 1", back) && !autos::parse(twelve + " 1 2", back), "a half-written livery block is refused");
    }
    check(!autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6}) && !autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4}) &&
          !autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3}) && !autos::valid(autos::Mods{-1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5}) &&
          !autos::valid(autos::Mods{static_cast<int>(autos::paints.size())}), "no such livery, suspension, brakes, horn or paint");
    {
        autos::Mods low{}, high{}, race{};
        low.suspension = 2; high.suspension = 3; race.brakes = 2;
        const auto factory = autos::tuning({}), slammed = autos::tuning(low), lifted = autos::tuning(high), stopping = autos::tuning(race);
        check(slammed.ride < 0 && slammed.grip > factory.grip && slammed.slope < factory.slope, "slammed: lower, grips, hates the hills");
        check(lifted.ride > 0 && lifted.grip < factory.grip && lifted.slope > factory.slope, "lifted: higher, climbs, grips less");
        check(stopping.brakes > 1.4F && factory.brakes == 1, "race brakes bite harder");
        world::VehiclePlacementState fitted;
        autos::apply(custom, fitted);
        check(autos::mods_of(fitted) == custom && fitted.mods[15] == 3 && fitted.ride < 0 && fitted.brakes > 1.4F && fitted.painted, "the car remembers its livery, springs, brakes and horn");
        // The workshop's figures: better parts score higher, and all stay out of ten.
        const auto base = autos::stats(8, 40, 32, 15, 120, {});
        autos::Mods quick{}; quick.engine = 5; quick.brakes = 2; quick.suspension = 2; quick.bumper = 2;
        const auto tuned = autos::stats(8, 40, 32, 15, 120, quick);
        check(tuned.acceleration > base.acceleration && tuned.speed > base.speed && tuned.handling > base.handling &&
              tuned.braking > base.braking && tuned.toughness > base.toughness, "fitted parts raise the figures");
        for (const float f : {base.acceleration, base.speed, base.handling, base.braking, base.toughness, tuned.acceleration, tuned.speed, tuned.handling, tuned.braking, tuned.toughness})
            check(f >= 0 && f <= 10, "figures are out of ten");
        const auto dark = autos::livery_ink({20, 20, 30, 255}), light = autos::livery_ink({240, 230, 200, 255});
        check(dark.r > 200 && light.r < 60, "a livery is white on a dark car, black on a light one");
    }
    autos::OwnedCar special{"sedan", "", custom, {4, 0, 5}, 90, .5F};
    check(autos::parse(autos::serialise(special), loaded) && loaded.mods == custom, "a customised car's save line");
    {
        autos::OwnedCar old{"muscle", "", street, {4, 0, 5}, 90, .75F};
        std::string line = autos::serialise(old);   // definition, 16 mods, x y z yaw fuel: drop the four new ones
        std::vector<std::string> words;
        for (std::size_t at = 0; at < line.size();) {
            const auto next = line.find(' ', at);
            words.push_back(line.substr(at, next == std::string::npos ? std::string::npos : next - at));
            at = next == std::string::npos ? line.size() : next + 1;
        }
        std::string eighteen;
        for (std::size_t i = 0; i < words.size(); ++i)
            if (i < 13 || i >= 17) eighteen += (eighteen.empty() ? "" : " ") + words[i];
        check(words.size() == 22 && autos::parse(eighteen, loaded) && loaded.mods == street, "a car line from before the liveries still loads");
    }

    if (failures == 0) std::cout << "autos ok\n";
    return failures == 0 ? 0 : 1;
}
