#pragma once
#include <raylib.h>
#include <string>
#include <vector>

namespace outland::world { class VerdaRegion; }
namespace outland::creator { class CreatorAssetRegistry; }

namespace outland::dev {
// A town street has a street light at least this often (alternating sides): street_lighting().
inline constexpr float street_light_spacing = 28;
struct KitBuilding {
    Vector3 origin{};     // ground centre
    float yaw{0}, width{0}, depth{0};
    int storeys{1};
    float door_x{0};      // local X of the front doorway; the front wall is at local z = -depth/2
    Vector3 stairs_start{}; // local position in front of the first step
    Vector3 stairs_direction{1, 0, 0}; // local direction the flight climbs
    float stairs_length{6};  // walk this far from stairs_start to stand on the upper floor
    float ground_floor{.1F}, upper_floor{3.1F}; // floor-top heights above the building base
    Vector3 upstairs_walk{0, 0, -4}; // from the top of the stairs, a walk across the upper floor
};
struct WorldKitReport {
    int assets{0}, buildings{0}, skipped_lots{0}, purposes{0}, parks{0}, driveways{0}, homesteads{0}, bus_stops{0}, turnarounds{0}, houses{0}, trucks{0}, hamlets{0}, cities{0}, loot_spots{0};
    int police_stations{0}, police_cars{0}, ambulances{0}, clinics{0}, south_blocks{0};
    int north_blocks{0}, north_buildings{0}, l_stations{0}, l_bents{0};   // Norda Kvartalo and La Levita (world::north)
    bool sky_tower{false};   // Kristala Turo (world::tower)
    std::vector<Vector3> pizzerias;   // Picolando's (design origins)
    int pizzeria_fronts{0};           // Picolando fronts paved (sidewalk, walkway, lay-by)
    std::vector<Vector3> supermarkets;   // Freŝa's (design origins)
    int garden_buildings{0}, garden_homes{0};   // Ĝardenkvartalo (world kit garden_quarter())
    int east_blocks{0}, east_homes{0};   // the Chicago blocks east of La Levita (world kit east_blocks())
    int under_line{0};                // lamps and trees taken out from under La Levita's deck
    int crowded_trees{0};             // trees taken out of lamps, fences and posts (the last pass)
    int county_roads{0}, county_homes{0}, county_donors{0}, village_buildings{0}, village_homes{0};   // Sovaĝejo's country (world::county)
    int baptist_churches{0}, orthodox_churches{0};   // game::culture::Faith: the west's chapels, the east's churches
    int street_lights{0};   // added by street_lighting() along dark town streets
    int pavements{0};       // sidewalk pieces town_pavements() laid along built-up streets without one
    int retagged{0}; // purpose markers inside a model building (they retag it, not make a place)
    int cleared{0};  // older pieces removed where a town was rebuilt (Espera's and Suda Haveno's villages)
    bool hospital{false};
    bool parliament{false}, stadium_reserved{false}, stela_turo{false};
    Vector3 stela_turo_at{};
    std::vector<Vector3> ballparks;    // La Verda Basballigo's parks (origins), in team order
    bool parking_garage{false};       // Parkumejo Centra (world/ParkingGarage.hpp), its origin
    Vector3 parking_garage_at{};
    std::vector<Vector3> ranches;     // each Vakero ranch's yard
    bool stockyard{false};
    bool cargo_terminal{false}, freight_depot{false};
    std::vector<Vector3> radio_stations;   // Verda Popolko (Verda City), Radio Sovaĝejo, Espera Roko (doors), in that order
    int forecourts{0};                     // stores' paved lots (clinics, Armilejo, Picolando)
    std::vector<Vector3> gun_shops;        // Armilejo's shops (doors): one in each of the five main cities
    std::vector<Vector3> gang_houses;      // the county gangs' houses (centres): Espera, Porto Luma, Suda Haveno, Roka
    // The motor trade (world/MotorTrade.hpp): Marnafto's stations (2 in Verda City, 1 in each big
    // town, 1 on the ring road), the Meĥanikejo workshops, the car lot, the offshore rigs (origins).
    std::vector<Vector3> gas_stations, mechanics, oil_rigs;
    bool car_lot{false};
    std::vector<Vector3> freight_yards;    // Verda Transporto's drops off the highways (yard centres)
    Vector3 car_lot_at{};
    int town_halls{0};
    // Sovaĝa Monto's road (world/MountainRoad.hpp): the trailers at its pullouts and in Supra
    // Sovaĝejo, and the road's pieces laid.
    int pullout_trailers{0}, upper_trailers{0}, mountain_roads{0};
    // Espera Strando, the beach town (layout::strando_*), and Altverdo's backroads (world/Backroads.hpp).
    int strando_buildings{0}, strando_homes{0}, beach_props{0}, backroad_roads{0}, backroad_homes{0}, backroad_signs{0};
    int mountain_pines{0}, mountain_oaks{0}, rock_faces{0}, boulders{0};
    int island_pines{0}, island_oaks{0}, island_broadleaves{0};   // the rest of the island's woods
    std::vector<Vector3> castle_houses;   // Kastelaj Domoj in Verda (design origins)
    bool domaro_built{false}; Vector3 domaro{};   // Verda's housing project (its design origin)
    int verdan_homes{0}, verdan_blocks{0};       // Kvartalo Verdana: island houses and arcaded blocks
    bool suda_harbour{false};                     // Suda Haveno's harbour: quay, Kajstrato, the lighthouse
    int assets_marinas{0};                        // the marinas put down (world::marina; 3)
    int assets_garage{0};                         // Garaĝo Okcidenta and its door (world::home_garage; 2)
    int assets_ramps{0};                          // the boat ramps (world::boat_ramps; 4)
    std::vector<KitBuilding> enterable;
    std::vector<Vector3> skipped;     // centres of lots left empty because something was there
    std::vector<std::string> missing; // catalog models that could not be placed
};
// Downtown Verda (the capital) is wiped and rebuilt as a mid-sized American grid city: 80 m blocks,
// 12 m streets with crosswalks, sidewalks, a tower core round a courthouse square, enterable
// Main Street brick rows, parking lots, street trees, lights, signals and parked cars.
// West of downtown, Okcidenta Verda: suburban blocks of detached homes on a boulevard. Porto Luma
// is rebuilt as a grid city round Placo Luma with a waterfront district (see docs/cities.md).
// Dresses Verda's five towns with the Creator catalog: enterable modular buildings (doorways,
// open windows, floors, roofs, stairs to upper floors) and town-specific props. Every piece is an
// ordinary Creator world asset, so the result is edited, saved and exported like hand-built work.
// Lots that overlap existing buildings or assets are skipped. Deterministic.
// Kept free in Verda City for a future baseball stadium: 150 x 150 m of flat land east of Orienta.
inline constexpr Vector3 stadium_reserve{606, 0, 76};  // clear of the east-west highway's curve out of the city
inline constexpr float stadium_half = 75;
WorldKitReport build_verda_towns(world::VerdaRegion& region, const creator::CreatorAssetRegistry& catalog);
}
