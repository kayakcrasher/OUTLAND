#pragma once
#include "outland/world/NorthQuarter.hpp"
#include <raylib.h>
#include <string>

// Riding La Levita (world::north): the player boards a train standing at a station from the
// platform beside its track, rides it round the loop pinned to a place in the car, and gets off
// onto the platform at any station it stands at. The trains keep to their timetable on any clock
// (world::north::train); `street` is the street's height under the line (the deck and the
// platforms stand on it).
namespace outland::game::transit::levita {

inline constexpr int fare = 3;   // kronoj, at the platform

// A station's platform: which station, and which track's side (0: right of the way the line runs,
// where the trains on track 0 call; 1: left).
struct Platform { int station{-1}; int track{0}; };
// The platform `feet` stand on (station -1: on none).
Platform platform_at(Vector3 feet, float street);
// The station index (world::north::stations) at `s` round the loop (-1: none there).
int station_at(float s);
// The train standing at `station` on `track` (-1: none there now).
int train_standing(int station, int track, double seconds);
// When a train last stood at `station` on `track`, on a fixed grid of `step` seconds (the latest grid
// time at or before `seconds` with a train there; the earliest searched, `seconds` - `limit`, if none).
// It only changes when a train calls, so a platform's waiting crowd keyed on it stays put between
// trains instead of reshuffling as the clock runs.
double last_called(int station, int track, double seconds, double step = 2, double limit = 240);
// Seconds until a train next stands at `station` on `track` (0 if one stands there now).
float next_train_in(int station, int track, double seconds);
// The station train `k` stands at (-1: running), and the next it calls at.
int standing_at(int train, double seconds);
int next_stop(int train, double seconds);
// The way train `k` goes round: true for the way the line runs (track 0).
inline bool forward(int train) { return train < 2; }
// The terminal-free loop has no ends; trains are named for the way they go.
inline const char* heading(int train) { return forward(train) ? "clockwise" : "anticlockwise"; }

// A place in a train: its middle `offset` m along the line (+: the way the line runs), the feet on
// the car's floor, facing the way the train goes.
struct Place { Vector3 feet; float yaw; };
Place place(int train, float offset, double seconds, float street);
// The point on the platform beside `offset` m along a standing train (clear of the benches and
// the canopy posts), where a rider steps off.
Vector3 platform_point(int train, float offset, double seconds, float street);

// The player's ride.
class Ride {
public:
    bool riding() const { return train_ >= 0; }
    int train() const { return train_; }
    float offset() const { return offset_; }
    // Boards the train standing beside the platform the feet are on: the place in it nearest
    // them. False if there is none.
    bool board(Vector3 feet, double seconds, float street);
    // Off onto the platform at the station the train stands at (false while it runs).
    bool alight(double seconds, float street, Vector3& feet);
    void leave() { train_ = -1; }
    Place where(double seconds, float street) const { return place(train_, offset_, seconds, street); }
    // The line on the screen while riding: where the train stands or calls next, and how to get off.
    std::string status(double seconds) const;
private:
    int train_{-1};
    float offset_{0};
};

}  // namespace outland::game::transit::levita
