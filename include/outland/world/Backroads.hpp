#pragma once
#include <raylib.h>
#include <string>
#include <vector>

// Altverdo's backroads: the rough dirt tracks of the western hills, between Espera, the north coast
// and Sovaĝa Monto's road (world/MountainRoad.hpp).
//
// The coast road leaves Espera's west edge street and runs out along the bluffs above the north
// beach to the north-west point. Off it: a woodland track up through the trees to the mountain road,
// a track up the ridge to a scenic overlook, a track down to a fishing spot on the beach, and spurs
// to secluded properties - a house on the point, a cabin on the west coast, a house in the dunes and
// a hunting cabin in the woods.
//
// Each track's profile follows the land, evened out, never steeper than max_grade; the land is cut
// and filled to it (level across the bed) and to a level pad under each home and spot. Like Sovaĝejo's
// county (world/SovagejoCounty.hpp), the shaping fades out toward the mountain road's own bed.
namespace outland::world::backroads {

inline constexpr float track_width = 5;
inline constexpr float bed_half = 3.4F;
inline constexpr float max_grade = .12F;
inline constexpr float step = 2;

struct Track {
    std::string name;
    int parent{-1};                 // the track it branches from (-1: from Espera's street)
    bool woods{false};              // a woodland track: trees close along it
    std::vector<Vector3> points;    // every `step` metres; y: the bed's height
    std::vector<float> s;           // metres along
    [[nodiscard]] float length() const { return s.empty() ? 0 : s.back(); }
    [[nodiscard]] Vector3 at(float metres) const;
    [[nodiscard]] Vector3 heading(float metres) const;   // unit, level
};
const std::vector<Track>& tracks();

// (RoadBungalow, RoadTrailer: a lot beside Borda vojo, level with the road where it passes.)
enum class Spot : unsigned char { CliffHouse, Fishing, Overlook, CoastCabin, DuneHouse, WoodsCabin, RoadBungalow, RoadTrailer };
struct Site {
    Spot kind{Spot::CliffHouse};
    std::string name;               // the family's (on the mailbox), or the spot's sign
    Vector3 centre{};               // y: the pad's level
    Vector3 front{};                // unit: the way it faces
    float flat{12}, blend{14};
    [[nodiscard]] Vector3 at(float right, float forward) const;   // from the centre, on the pad
};
const std::vector<Site>& sites();

// The land at (x, z) cut and filled to the tracks and pads, given its height there before.
float graded(float x, float z, float height);

// Within `margin` of a track or a pad.
bool near(float x, float z, float margin);

} // namespace outland::world::backroads
