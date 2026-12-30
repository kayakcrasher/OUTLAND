#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include "outland/game/life/LifePopulation.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/roads/Signals.hpp"
#include <string_view>

namespace outland::game::sound { class SoundBus; }
namespace outland::characters { class NpcSystem; }
namespace outland::game::vehicles { class VehicleSystem; }

namespace outland::game::life {
struct Verdan;
struct LifeConfig {
    float time_scale{30};           // island seconds per real second (48 real minutes per day)
    float materialize_radius{110};  // outdoor residents become bodies inside this
    float dematerialize_radius{150};
    float indoor_radius{18};        // residents indoors only matter when the player is at the building
    int max_physical{24};           // phone budget for simultaneous resident bodies
    float hearing_radius{260};      // gunfire sends residents in this radius home
    float shelter_minutes{150};
    float replan_period{.5F};       // real seconds for every resident to be re-planned once
    // Cars (when bound to the world's vehicles): trips longer than drive_distance are driven if
    // the resident's car is within car_reach. Near the player the real vehicle is driven.
    float drive_distance{110};
    float car_reach{320};
    float car_speed{11};            // m/s of island time off-screen
    float car_radius{220};          // driven for real inside this
    float car_release{290};         // and handed back to the abstract tier beyond this
    int max_driven{14};
    void sanitize();
};
// LAN (docs/lan-npcs.md, step 3): the other players on the island, by their LAN slot.
struct LanPlayer { int slot{-1}; Vector3 at{}; };
// One resident's body as the game that owns it has it: sent a few times a second, applied by the others.
struct BodyState {
    std::int32_t resident{-1};
    std::int32_t owner{-1};      // the sender's slot
    Vector3 position{};
    float yaw{0}, health{100};
    bool fleeing{false};
};
struct CarState {
    Vector3 position{};             // parked, or where it is on its route
    float yaw{0};
    bool lost{false};               // taken by the player or wrecked: out of island life
    bool driving{false};            // on a trip, its driver at the wheel
    bool physical{false};           // the real vehicle is under autopilot
    world::roads::Route route;
    float progress{0};              // metres along route
    int destination{-1};            // place
    Vector3 park{};                 // where this trip ends
    float park_yaw{0};
    float stuck{0}, reverse{0}, waiting{0};
    float passing{0};               // seconds left going round something standing in the lane
    float yielding{0};              // seconds spent giving way to crossing traffic
    int attempts{0};
    float lot_out{0}, lot_in{0};    // metres at the start and the end of the route that are in a car park
    Vector3 drift{};                // in a car park: how far off its way it still is
    float crawl{0};                 // and its speed there
};
struct LifeStats { int population{0}, alive{0}, physical{0}, travelling{0}, indoors{0}, sheltering{0}; };

// Two tiers. Abstract: every resident is a schedule plus a straight-line trip between places,
// O(1) to evaluate, no pathfinding. Physical: the nearest residents become NpcSystem actors
// that walk to their schedule anchor. Fear/combat in NpcBehavior overrides the schedule;
// once it settles, the schedule resumes (via Shelter first if the resident was frightened).
class LifeSimulation {
public:
    void build(const world::VerdaRegion& region,const characters::CharacterRegistry* registry,PopulationOptions options={});
    void configure(LifeConfig config) {config.sanitize();config_=config;}
    // Newcomers move into a player-built home: a family of `members` steps off at `arrive_from`
    // (a bus stop) and walks home, or is already in (`arrive_from` = nullptr: a saved household).
    // Returns the new residents' ids.
    std::vector<int> move_in(const world::Building& home,int members,std::uint64_t seed,const Vector3* arrive_from=nullptr);
    const LifeConfig& config() const {return config_;}
    // New play session: everyone alive at home-plan positions, no bodies, clock at `start`.
    void reset(characters::NpcSystem& npcs,WorldClock start=WorldClock::at(0,7,30));
    void clear(characters::NpcSystem& npcs);
    void update(float real_dt,Vector3 player,characters::NpcSystem& npcs,bool paused=false);
    // LAN: who else is on the island and where (their slots; not this game's own player), and this game's slot.
    // Bodies are then chosen near any player, so every game brings the same residents to life, and each body has
    // one owner: the game whose player is nearest it (the lower slot on a tie). Empty: playing alone, as before.
    void set_players(int local_slot,std::vector<LanPlayer> others) {local_slot_=local_slot;others_=std::move(others);}
    // The slot of the player nearest `at` (this game's player stands at `local`).
    [[nodiscard]] int owner(Vector3 at,Vector3 local) const;
    // The bodies this game owns, to send: their residents, where they stand and face, health, and whether they flee.
    // Also any body nobody has sent for a second: where the two games' copies had drifted so far apart that each
    // thinks the other's player is nearer, this brings them together again.
    [[nodiscard]] std::vector<BodyState> owned_bodies(const characters::NpcSystem& npcs,Vector3 local) const;
    // Another game's bodies: each one this game doesn't own is brought to life here if it isn't yet, and pulled to
    // where its owner has it (NpcSystem::steer_resident); a death or a fright is taken over. Where two games both
    // claim a body (their copies had drifted apart before they met), the lower slot keeps it and the other gives way.
    void apply_bodies(const std::vector<BodyState>& bodies,Vector3 local,characters::NpcSystem& npcs);
    // `carry`: how far this shot is heard (SoundEvent::radius). Any gun's report sends everyone
    // within hearing_radius home; a near-silent shot (under 60 m, the crossbow) only those within it.
    void report_gunfire(Vector3 position,float carry=1e9F);
    // Reads new events from the island sound bus: every gunshot anyone fires frightens residents.
    void hear(const sound::SoundBus& sounds);

    const WorldClock& clock() const {return clock_;}
    void set_clock(WorldClock clock) {clock_=clock;}
    const std::vector<Resident>& residents() const {return island_.residents;}
    const std::vector<Place>& places() const {return island_.places;}
    const Island& island() const {return island_;}
    // Gives the Verdans (game::life::Verdans) their homes among the residents; call after build().
    int seat_cast(const std::vector<Verdan>& cast);
    bool empty() const {return island_.residents.empty();}

    Vector3 position(const Resident& resident) const;   // body if physical, else abstract
    bool indoors(const Resident& resident) const;
    bool travelling(const Resident& resident) const {return clock_.minutes<resident.arrive || resident.trip!=Trip::Walk;}
    std::string describe(const Resident& resident) const; // "Ivan Kovac, mechanic - working at the garage in Roka"
    const Resident* nearest(Vector3 position,float max_distance,bool physical_only=true) const;
    // The one the player means: within reach and nearest along `forward` (the way they look);
    // someone at your shoulder loses to the one in front of you.
    const Resident* facing(Vector3 position,Vector3 forward,float max_distance) const;
    // Police response: send a resident (an officer) to a location at car speed while off-screen,
    // running once a body; release returns them to their schedule.
    static constexpr float response_speed=14; // m/s while abstract (patrol car)
    void dispatch(int resident,Vector3 where);
    // A wounded resident taken to hospital (their body already gone): treated for `minutes`
    // of island time, then out of `door`. False if they are not alive.
    bool hospitalise(int resident,Vector3 door,double minutes);
    bool in_hospital(const Resident& resident) const {return resident.hospital_until>clock_.minutes;}
    void release(int resident);
    // Put away (their body already gone): off the island until let out at `gate` - by `until`
    // (island minutes), or sooner with set_free(). False if they are not alive.
    bool imprison(int resident,Vector3 gate,double until);
    void set_free(int resident);
    bool in_jail(const Resident& resident) const {return resident.jail_until>clock_.minutes;}
    // The ballparks (one per club, world::ballpark::parks order): places; -1 not on the map.
    int ballpark(int team) const {return team>=0 && team<5 ? ballparks_[static_cast<std::size_t>(team)] : -1;}
    // Off to a ball game at `place` (a ballpark): leaving at `from`, home again after `until`
    // (island minutes). False for someone who can't go (dead, in hospital or jail, on a call).
    bool attend(int resident,int place,double from,double until);
    // In the stands now (arrived, not a body in the world).
    bool in_the_stands(const Resident& resident) const;
    LifeStats stats() const;
    // La Levita (Verda City's elevated loop, on the coastal map): residents ride it on long trips
    // across the city that a car doesn't take. Who is on a platform now, and who is aboard
    // (station: where they wait, or where they get off; track 0 the way the line runs).
    struct TrainRider {int resident{-1};int station{-1};int track{0};bool aboard{false};};
    std::vector<TrainRider> train_riders() const;
    bool levita() const {return levita_;}
    // The foot of a station's stair to the platform of `track`, on the street.
    static Vector3 station_stair(int station,int track);

    // Cars: bind the world's vehicles (Explore) before reset(); nullptr unbinds. Without them,
    // long trips are timed as before (a lift or the bus) and cars stay parked.
    void bind_vehicles(vehicles::VehicleSystem* vehicles,world::VerdaRegion* region);
    const std::vector<CarState>& cars() const {return cars_;}
    const world::roads::RoadGraph& roads() const {return roads_;}
    int car_of(std::string_view vehicle) const;           // Island::cars index, or -1
    bool car_moving(std::string_view vehicle) const;      // a resident is driving it
    // The traffic signals island traffic obeys, and their clock (seconds of play).
    const std::vector<world::roads::Signal>& signals() const {return signals_;}
    double signal_clock() const {return signal_clock_;}
    struct Taken {int owner{-1};bool occupied{false};Vector3 where{};};
    // The player took this vehicle. It leaves island life; a driver inside is pulled out.
    Taken take_car(std::string_view vehicle);
private:
    vehicles::VehicleSystem* vehicles_{nullptr};
    world::VerdaRegion* region_{nullptr};
    std::vector<world::roads::Signal> signals_;
    std::array<world::ballpark::Site,5> car_parks_{};   // the ballparks with a car park laid (team -1: none)
    double signal_clock_{0};
    world::roads::RoadGraph roads_;
    std::vector<CarState> cars_;
    float traffic_clock_{0};
    bool wants_car(const Resident& resident,Vector3 from) const;
    bool levita_{false};
    bool plan_train(Resident& resident,Vector3 from,Vector3 to);
    void schedule_train(Resident& resident,double at_station) const;
    void update_trains();
    Vector3 car_door(int car) const;
    Vector3 trip_target(const Resident& resident) const;
    void parking(int car,int place,Vector3& spot,float& yaw) const;
    void start_drive(Resident& resident);
    void route_car(Resident& resident);
    void park_car(int car,bool where_it_stands);
    void leave_car(Resident& resident,bool frightened);
    void drive(int car,float real_dt,Vector3 player,characters::NpcSystem& npcs,int& driven);
    // Through a car park, seen: along its lanes and into the bay at a crawl, square.
    void creep(int car,float real_dt,Vector3 player,characters::NpcSystem& npcs,int& driven);
    void update_traffic(float real_dt,Vector3 player,characters::NpcSystem& npcs);
    void reset_cars();
private:
    std::uint64_t heard_up_to_{0};
    struct Anchor {Vector3 point;float radius;};
    void replan(Resident& resident);
    int resolve(const Resident& resident,Activity activity) const;
    bool outdoors_now(const Resident& resident) const;
    Vector3 abstract_position(const Resident& resident) const;
    Anchor physical_anchor(const Resident& resident,Vector3 body) const;
    void sync_bodies(Vector3 player,characters::NpcSystem& npcs);
    int local_slot_{-1};
    std::vector<LanPlayer> others_;
    std::vector<double> heard_;   // per resident: when another game last sent its body (signal_clock_)
    // Distance to the nearest player (this game's at `local`, or another's).
    [[nodiscard]] float to_players(Vector3 at,Vector3 local) const;
    void materialise(Resident& r,Vector3 start,characters::NpcSystem& npcs);
    Island island_;
    std::array<int,5> ballparks_{{-1,-1,-1,-1,-1}};
    // Nightlife: where cruisers stop (squares, shops, pubs and garages all over the island), each
    // town's pubs (bar hoppers go round them), and the pub in the biggest town (the party).
    std::vector<int> cruise_spots_;
    std::vector<std::vector<int>> town_pubs_;
    std::vector<std::vector<int>> town_walks_;   // a town's public places, for a stroll round them
    int party_pub_{-1};
    [[nodiscard]] bool sealed_for(const Resident& r,const Place& place) const;
    void index_nightlife();
    const characters::CharacterRegistry* registry_{nullptr};
    LifeConfig config_{};
    WorldClock clock_{};
    std::size_t cursor_{0};
    float replan_budget_{0}, bridge_clock_{0};
};
}
