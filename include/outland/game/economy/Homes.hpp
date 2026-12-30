#pragma once
#include "outland/game/economy/Economy.hpp"
#include "outland/game/life/LifeTypes.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

// Homes for sale in Explore, besides the Stela Turo penthouse: fourteen empty houses and flats
// round the island, each with a VENDATA board out front. Walk in and buy one (E / USE); it is
// furnished the moment it is yours (game::interiors::furnish_home). At home: sleep in your bed
// till morning (healed). (When you die you wake at the nearest clinic or the hospital.)
//
// The listings: detached houses in Okcidenta Verda, Verda City's west suburb, and Main Street
// flats in the other towns (two in each that has the rows to spare, the ones furthest from the
// centre); and last Domo ĉe la Maro in Suda Haveno, with its garage. Nobody lives in them (their building is vacant until it is yours). Fixed by the map,
// the same every session; ownership is kept with the Explore wallet (EconomyState::properties).
namespace outland::game::economy {

struct Listing {
    std::string id;         // the property id kept in the wallet: "home_" + building
    std::string building;   // the world building (or Main Street asset) it is
    std::string name;       // on the board and the map
    int settlement{0};
    Vector3 centre{};       // ground-floor centre of the building (y: its base)
    float yaw{0};
    Vector3 size{};
    bool house{false};      // a detached house (else a Main Street flat)
    bool furnished{false};  // its model comes furnished (Domo ĉe la Maro): nothing more goes in
    std::int64_t price{0};
    Vector3 board{};        // the VENDATA board: on the pavement in front of the door
    // Its one-car spot (docs/storage.md): the drive in front of the house's garage, or the kerb out
    // front. One car of the owner's own left here is kept at home: it doesn't count toward the 12 out.
    Vector3 parking{};
};

inline constexpr float home_parking_radius = 5;
// Whether a car left at `at` stands in `home`'s one-car spot.
[[nodiscard]] inline bool parked_at(const Listing& home, Vector3 at) {
    const float dx = at.x - home.parking.x, dz = at.z - home.parking.z;
    return dx * dx + dz * dz < home_parking_radius * home_parking_radius;
}

inline constexpr int home_listings = 15;
// Domo ĉe la Maro: the house on Suda Haveno's south edge street, looking out over the harbour, with
// Garaĝo ĉe la Maro beside it (world::home_garage::garages[1]); the last listing, dearer than the rest.
// Verda City's old suburb house (tools/extract_house.py) in the harbour's colours: sea-blue boards,
// dark trim, a slate roof. It comes furnished: two storeys, the bedrooms upstairs.
inline constexpr const char* sea_house_model = "assets/verda/residential/houses/house_suda.glb";
inline constexpr const char* sea_house_id = "home_domo_ce_la_maro";
inline constexpr Vector3 sea_house_at{332, 0, 1947};
inline constexpr const char* sea_house_name = "Domo ĉe la Maro";
inline constexpr std::int64_t sea_house_price = 45000;

// The listings in a region, in a fixed order (houses first). Ground heights are left to the
// caller for houses (their base is 0 in the map).
std::vector<Listing> plan_homes(const world::VerdaRegion& region);
// Make every listed building vacant (nobody lives there) for this session; returns what each
// was before, for restore_purposes.
struct Vacated { std::string id; world::BuildingPurpose purpose; bool asset; };
std::vector<Vacated> vacate(world::VerdaRegion& region, const std::vector<Listing>& homes);
void restore_purposes(world::VerdaRegion& region, const std::vector<Vacated>& vacated);

[[nodiscard]] bool owns(const EconomyState& wallet, const Listing& home);
// Pays and takes the keys (all or nothing); returns what to tell the player.
std::string buy(EconomyState& wallet, const Listing& home);
// Feet inside the listing's ground floor (Domo ĉe la Maro: upstairs too, where its bedrooms are).
[[nodiscard]] bool inside(const Listing& home, Vector3 feet, float margin = .3F);
// Beside one of the beds that Domo ĉe la Maro's own model has (the other homes' beds are furniture).
[[nodiscard]] bool near_built_in_bed(const Listing& home, Vector3 feet, float reach = 2.0F);
// The place island life would have made of it (for the furniture).
life::Place place_of(const Listing& home);

} // namespace outland::game::economy
