// The Verdans: the roster loads, every one wears a real PSX body (and their own clothes), all
// of them find a home on the published map, they talk in character and remember the player.
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/life/Verdans.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <set>

using namespace outland;
using namespace outland::game::life;
namespace fs = std::filesystem;

int main() {
    const fs::path root = OUTLAND_SOURCE_DIR;
    std::vector<Verdan> cast;
    std::string error;
    assert(load_verdans((root / "assets/verda/characters/verdans.tsv").string(), cast, error));
    assert(cast.size() >= 12);

    // Bodies from the PSX pack, each with its own clothes on disk; nobody twice.
    characters::CharacterRegistry registry;
    assert(registry.load((root / "assets/verda/characters/character_manifest.tsv").string(), error));
    std::set<std::string> names;
    for (const auto& v : cast) {
        const auto* body = registry.find(v.body);
        assert(body && (body->source == "elbolilloduro_characters_psx" || body->source == "verdan_bodies") && body->category == "civilian");
        assert(!v.outfit.empty() && fs::exists(root / "assets/verda/characters/outfits" / (v.outfit + ".png")));
        assert(names.insert(v.full_name()).second);
        assert(v.lines.size() >= 3 && v.occupation != Occupation::PoliceOfficer);
    }

    // A bad roster is refused, not half-read.
    std::vector<Verdan> bad;
    assert(!parse_verdans("id\tfirst\n", bad, error));
    assert(!parse_verdans("id\tfirst\tfamily\tbody\ttint\ttown\toccupation\ttemper\tgift\tintro\tlines\n"
                          "x\tX\tY\tcharacter_01\t-\tcapital_verda\tjuggler\twarm\t0\tHi\tA|B\n", bad, error));

    // Seated on the published map: every one of them, each in their own town, on a different
    // resident; the same map seats them the same way twice.
    world::VerdaRegion region;
    assert(creator::CreatorMapIO::load(region, (root / "maps/verda_world.map").string()));
    LifeSimulation life;
    life.build(region, &registry);
    assert(life.seat_cast(cast) == static_cast<int>(cast.size()));
    const auto& island = life.island();
    std::vector<int> seats(cast.size(), -1);
    for (const auto& r : island.residents) {
        if (r.verdan < 0) continue;
        const auto& v = cast[static_cast<std::size_t>(r.verdan)];
        assert(seats[static_cast<std::size_t>(r.verdan)] < 0);
        seats[static_cast<std::size_t>(r.verdan)] = r.id;
        assert(island.settlement_ids[static_cast<std::size_t>(r.settlement)] == v.town);
        assert(r.full_name() == v.full_name() && r.character_id == v.body && r.home >= 0);
        assert(r.female == (v.body.find("female") != std::string::npos));
        assert(r.faction != Faction::Police && r.faction != Faction::Krimulo);
    }
    assert(std::none_of(seats.begin(), seats.end(), [](int s) { return s < 0; }));
    {
        LifeSimulation again;
        again.build(region, &registry);
        assert(again.seat_cast(cast) == static_cast<int>(cast.size()));
        for (const auto& r : again.island().residents)
            if (r.verdan >= 0) assert(seats[static_cast<std::size_t>(r.verdan)] == r.id);
    }
    // Most land a resident in their own line of work.
    int matched = 0;
    for (const auto& r : island.residents) if (r.verdan >= 0 && r.occupation == cast[static_cast<std::size_t>(r.verdan)].occupation) ++matched;
    assert(matched * 2 >= static_cast<int>(cast.size()));

    // In character: the introduction first, then their own lines in turn; frightened, no chat.
    const auto& marta = cast.front();
    TalkContext talk;
    assert(verdan_says(marta, talk) == marta.full_name() + ": \"" + marta.intro + "\"");
    talk.met = 1;
    const auto second = verdan_says(marta, talk);
    assert(second.find(marta.lines[0]) != std::string::npos);
    talk.met = 2;
    assert(verdan_says(marta, talk).find(marta.lines[1]) != std::string::npos);
    talk.frightened = true;
    assert(verdan_says(marta, talk).find(marta.lines[1]) == std::string::npos);

    // They remember: a friend on the fourth talk (once), and it's kept with the profile.
    Acquaintances known;
    bool befriended = false;
    for (int k = 0; k < friend_talks + 3; ++k) {
        const bool now = known.talked(marta.id);
        assert(now == (k + 1 == friend_talks));
        befriended |= now;
    }
    assert(befriended && known.friend_of(marta.id) && known.friends() == 1 && known.met("nobody") == 0);
    known.talked(cast[1].id);
    Acquaintances loaded;
    loaded.parse(known.serialise());
    assert(loaded.met(marta.id) == friend_talks + 3 && loaded.met(cast[1].id) == 1 && loaded.friends() == 1);

    // A crossbow's twang (heard 14 m) frightens nobody 40 m off; a pistol's report does.
    {
        const Resident* someone = nullptr;
        for (const auto& r : life.island().residents) if (r.alive && r.fear == 0) { someone = &r; break; }
        assert(someone);
        const int id = someone->id;
        const Vector3 at = life.position(*someone);
        const Vector3 shot{at.x + 40, at.y, at.z};
        life.report_gunfire(shot, 14);
        assert(life.island().residents[static_cast<std::size_t>(id)].fear == 0);
        life.report_gunfire(shot, 180);
        assert(life.island().residents[static_cast<std::size_t>(id)].fear > 0);
    }

    std::cout << "verdans: " << cast.size() << " seated, " << matched << " in their own trade\n";
    return 0;
}
