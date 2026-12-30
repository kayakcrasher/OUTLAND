#pragma once
#include <raylib.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Verdan civilian life: who lives where, works where and does what at each hour.
// This layer sits ABOVE characters::NpcBehavior (Idle/Wander/Alert/Chase/Attack/Flee/Dead).
// It never moves bodies itself; it only tells a physical NPC where it would like to be.
namespace outland::game::life {

enum class Weekday : std::uint8_t { Monday, Tuesday, Wednesday, Thursday, Friday, Saturday, Sunday };

// Island time in minutes since Monday 00:00 of week zero.
struct WorldClock {
    double minutes{7*60+30};
    static WorldClock at(int day,int hour,int minute=0);
    int day() const;
    Weekday weekday() const;
    int minute_of_day() const;
    float hour() const;
    bool night() const;
    void advance(float real_seconds,float time_scale);
    std::string label() const; // "SUN 09:14"
};

enum class PlaceKind : std::uint8_t {
    Home, Garage, Industrial, Dock, Shop, Pub, Church, Police, Clinic, Office, Farm, Square,
    Ballpark,   // a county's ballpark (world::ballpark): in at the gate, out of the world in the stands
    Lighthouse  // Fora Haveno's, kept by the family beside it (game::fora_haveno)
};
const char* place_name(PlaceKind kind);

struct Place {
    std::string id, building_id;
    PlaceKind kind{PlaceKind::Home};
    int settlement{0};
    Vector3 interior{}, door{}; // door is outside the doorway; equal for outdoor places
    float building_yaw{0};
    Vector3 building_size{};
    bool indoor{true};
    bool sealed{false};     // solid shell (office tower): people go in and out of the door, never walk inside
    bool civic_hall{false}; // the parliament's hall: a big open floor, a full house of staff
    bool mixed_home{false}; // shop/pub with a flat above: also a home
    int home_capacity{0}, job_capacity{0};
    std::string model_id;   // the model building a marker place sits inside, if any (tells an Armilejo from a corner shop)
};

enum class Occupation : std::uint8_t {
    Mechanic, Dockworker, FactoryWorker, Shopkeeper, Publican, Pastor, PoliceOfficer, Doctor,
    Clerk, Farmer, Retired, Unemployed,
    LighthouseKeeper, BoatMechanic, TowboatHand   // Fora Haveno's two families (game::fora_haveno)
};
const char* occupation_name(Occupation occupation);

enum class Faction : std::uint8_t { None, Police, Krimulo, GreenStar };
const char* faction_name(Faction faction);

enum class Activity : std::uint8_t {
    Sleep, Home, Work, Lunch, Socialize, Worship, Shopping, Visit, Stroll, Patrol, FactionMeet, Shelter,
    Ballgame,   // off to watch the town's team (LifeSimulation::attend)
    Cruise,     // driving round the island of an evening, stopping here and there
    Party,      // a Friday or Saturday night out (a friend's house or the big town's pub)
    BarHop      // round the town's pubs, one after another
};
const char* activity_name(Activity activity);

// How someone spends their nights. Most keep modest hours (in bed by half past eleven); a few
// work nights, cruise the roads, party at the weekend or go round the pubs.
enum class Lifestyle : std::uint8_t { Ordinary, NightShift, Cruiser, PartyGoer, BarHopper };
const char* lifestyle_name(Lifestyle lifestyle);

// One block of a day: from `minute` until the next block's minute.
struct Block { int minute; Activity activity; };
enum class DayType : std::uint8_t { Weekday, Saturday, Sunday };
DayType day_type(Weekday day);

// How the current trip is going: on foot (including the walk in from a parked car), walking out
// to the car, at the wheel, or by La Levita (walking to the station, on its platform, aboard).
enum class Trip : std::uint8_t { Walk, ToCar, Driving, Train };

// A household's car: one of the world's real vehicles (VehicleSystem), driven by one resident.
struct Car {
    std::string vehicle;        // world vehicle asset id
    int owner{-1};              // resident who drives it
    int home{-1};               // household's home place
    Vector3 spot{};             // where it is parked at home
    float yaw{0};
};

struct Resident {
    int id{0};
    std::string first_name, family_name, character_id;
    bool female{false};
    Occupation occupation{Occupation::Unemployed};
    Faction faction{Faction::None};
    int settlement{0}, home{-1}, work{-1}, pub{-1}, church{-1}, shop{-1}, lunch{-1}, hangout{-1};
    int patrol_settlement{-1}, shift{0};
    std::vector<int> relatives;        // other resident ids in related households
    std::vector<int> household;        // resident ids sharing this home (including self)
    int visit_home{-1};                // relatives' or a friend's home
    bool churchgoer{false}, pub_regular{false}, works_weekends{false};
    Lifestyle lifestyle{Lifestyle::Ordinary};
    bool commuter{false};              // works in another town (sets off earlier, home later)
    int jitter{0};                     // minutes their day runs early or late
    int car{-1};                       // Island::cars index this resident drives, or -1
    std::array<std::vector<Block>,7> days; // indexed by Weekday

    // Runtime state, session only.
    bool alive{true}, physical{false};
    bool mirrored{false};              // LAN: their body is another player's game's (LifeSimulation::mirror)
    float health{100}, fear{0};
    double shelter_until{-1};
    Activity activity{Activity::Sleep};
    int place{-1};
    Vector3 from{}, body{};          // abstract trip start; last physical position
    double depart{0}, arrive{0};     // island minutes
    int patrol_step{0};
    Trip trip{Trip::Walk};
    // By La Levita (Trip::Train): walking to `train_from`'s stair till `arrive`, on its platform
    // till `board_at`, aboard till `alight_at`, then on foot from `train_to`'s stair (stations:
    // world::north::stations; `train_forward`: the way the line runs, its track 0).
    int train_from{-1}, train_to{-1};
    bool train_forward{true};
    double board_at{0}, alight_at{0};
    // Police response (game::law::Justice): an officer sent to a location drops the schedule.
    bool responding{false};
    Vector3 response_target{};
    // In hospital (an ambulance brought them in): off the street until discharged, then they walk
    // out of the hospital door back into their day.
    double hospital_until{-1};
    Vector3 hospital_at{};
    // In prison (game::law::JailTerms): off the street until let out, then out of the prison gate.
    double jail_until{-1};
    Vector3 jail_at{};
    // Going to a ball game (LifeSimulation::attend): the ballpark from `game_from` till `game_until`.
    int game_place{-1};
    double game_from{-1}, game_until{-1};
    // One of the Verdans (game::life::Verdans): their index in the cast, or -1 for everyone else.
    int verdan{-1};
    std::string full_name() const { return first_name+" "+family_name; }
};

}
