// Map edits (docs/map-edits.md): the builder's changes, as text, replay onto the shipped world.
#include "outland/creator/MapEdits.hpp"
#include "outland/world/Settlement.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
using namespace outland;
namespace me = creator::map_edits;
using Land = world::terrain::TerrainEdits::Cells;
namespace {
void check(bool condition, const std::string& message) {
    if (!condition) {std::cerr << "FAIL: " << message << '\n'; std::exit(1);}
}
std::string text(const std::vector<me::Edit>& edits) {std::ostringstream out; me::write(out, edits); return out.str();}
}
int main() {
    const std::string map = std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map";
    world::VerdaRegion base(true), edited(true);
    Land base_land, edited_land;
    check(me::load_base(base, base_land, map), "the shipped world loads");
    check(me::load_base(edited, edited_land, map), "and again");
    check(me::diff(base, base_land, edited, edited_land).empty(), "the world unchanged: no edits");

    // A parked car the game spawned is not an edit.
    auto& towns = edited.editable_settlements();
    check(towns.size() > 2 && towns[0].assets.size() > 10 && towns[1].assets.size() > 10, "towns with things in them");
    {
        world::WorldAsset car; car.id = "runtime_car"; car.vehicle.definition = "sedan"; car.model_path = "x.glb";
        towns[0].assets.push_back(car);
        check(me::diff(base, base_land, edited, edited_land).empty(), "a spawned car is not an edit");
        towns[0].assets.pop_back();
    }

    // Delete one thing, move another, place a new one, draw a road, take a road away, raise the land.
    const auto gone = towns[0].assets[3];
    towns[0].assets.erase(towns[0].assets.begin() + 3);
    towns[1].assets[5].position.x += 4.0F;
    towns[1].assets[5].rotation_y += 90.0F;
    world::WorldAsset placed = towns[1].assets[7];
    placed.id = "creator_42";
    placed.position.z -= 12.0F;
    placed.purpose = world::BuildingPurpose::Shop;
    towns[1].assets.push_back(placed);
    world::Road road; road.start = {10, 1, 20}; road.end = {40, 1.5F, 20}; road.width = 6; road.type = world::RoadType::Gravel;
    towns[2].roads.push_back(road);
    const bool had_road = !towns[1].roads.empty();
    if (had_road) towns[1].roads.erase(towns[1].roads.begin());
    edited_land[world::terrain::TerrainEdits::key(5, -7)] = {1.5F, world::terrain::Ground::Sand};

    const auto edits = me::diff(base, base_land, edited, edited_land);
    const std::string written = text(edits);
    std::cout << written;
    // remove (deleted) + remove/add (moved) + add (placed) + road + unroad + land
    check(edits.size() == (had_road ? 7U : 6U), "seven edits, got " + std::to_string(edits.size()));
    check(written.find("creator_42") != std::string::npos && written.find("land 5 -7 1.5 4") != std::string::npos, "readable lines");

    // The text reads back and replays onto a fresh copy of the shipped world: the same world.
    std::vector<me::Edit> read;
    std::string error;
    std::istringstream in("# a comment\n\n" + written);
    check(me::read(in, read, error), "reads back: " + error);
    check(read.size() == edits.size() && text(read) == written, "reads back the same");
    world::VerdaRegion replay(true);
    Land replay_land;
    check(me::load_base(replay, replay_land, map), "fresh world");
    world::terrain::TerrainEdits::replace(replay_land);
    const auto report = me::apply(replay, read);
    check(report.missed.empty(), "every edit found its thing");
    check(report.removed == 2 && report.added == 2 && report.land == 1, "two removed, two added, one land point");
    check(me::diff(replay, world::terrain::TerrainEdits::cells(), edited, edited_land).empty(), "replayed world matches the edited one");
    for (const auto& town : replay.settlements())
        for (const auto& asset : town.assets) check(asset.id != gone.id || asset.position.x != gone.position.x, "deleted thing is gone");

    // Ids shift when the generator changes: a remove still finds its thing by model and place.
    {
        world::VerdaRegion shifted(true);
        Land land;
        check(me::load_base(shifted, land, map), "fresh world");
        for (auto& asset : shifted.editable_settlements()[0].assets) asset.id = "renamed_" + asset.id;
        std::vector<me::Edit> one{read.front()};
        check(me::apply(shifted, one).removed == 1, "remove matches by model and place, not id");
        std::vector<me::Edit> stale{read.front()};
        stale[0].asset.position.x += 50;
        check(me::apply(shifted, stale).missed.size() == 1, "a remove with nothing there is reported, not guessed");
    }

    // Two of one thing back to back in one place (double street lights): the remove takes the
    // one with its turn and id, not whichever comes first.
    {
        world::VerdaRegion twins(true);
        Land land;
        check(me::load_base(twins, land, map), "fresh world");
        auto& assets = twins.editable_settlements()[0].assets;
        world::WorldAsset a = assets[0], b = assets[0];
        a.id = "twin_a"; a.rotation_y = 90; a.position = {9000, 0, 9000};
        b.id = "twin_b"; b.rotation_y = 270; b.position = a.position;
        assets.push_back(b); assets.push_back(a);
        me::Edit remove{me::Edit::Kind::Remove, twins.settlements()[0].id, a};
        std::istringstream line(text({remove}));
        std::vector<me::Edit> parsed;
        check(me::read(line, parsed, error) && parsed.size() == 1 && parsed[0].asset.id == "twin_a", "the remove line carries turn and id");
        check(me::apply(twins, parsed).removed == 1, "one removed");
        check(std::any_of(assets.begin(), assets.end(), [](const auto& x) {return x.id == "twin_b";})
              && std::none_of(assets.begin(), assets.end(), [](const auto& x) {return x.id == "twin_a";}), "the right twin went");
        // A line written by hand without turn or id still works.
        std::istringstream bare("remove \"" + twins.settlements()[0].id + "\" \"" + b.model_path + "\" 9000 0 9000\n");
        parsed.clear();
        check(me::read(bare, parsed, error) && me::apply(twins, parsed).removed == 1, "a bare remove works: " + error);
    }

    // Bad lines are refused with their line number.
    std::istringstream bad("add \"verda\" \"x\" 0 \"m.glb\" 1 2 3\nfly away\n");
    std::vector<me::Edit> none;
    check(!me::read(bad, none, error) && error.starts_with("line 1"), "a short add is refused: " + error);
    std::istringstream wrong("land 1 2 0 0\nfly away\n");
    check(!me::read(wrong, none, error) && error.starts_with("line 2"), "an unknown word is refused: " + error);
    std::cout << "map edits ok\n";
}
