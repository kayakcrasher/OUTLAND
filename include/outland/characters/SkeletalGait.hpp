#pragma once
#ifdef OUTLAND_STAIRS
#include "outland/game/stairs/Steps.hpp"
#endif
#include "outland/characters/AnimationController.hpp"
#include <cmath>
#include <vector>
namespace outland::characters {
// How a body carries itself on top of its gait: what it holds, where it aims, how low it is.
// Rod: a fishing rod in both hands (game::fishing). `aim_pitch` is then the rod's angle above
// the horizontal in front (past pi/2 it points back over the shoulder, wound up to cast);
// `reel` turns the reel's handle (radians) with the left hand while `reeling`.
enum class BodyHold : unsigned char { None, Pistol, Shouldered, Rod
#ifdef OUTLAND_STREETSCAPE
    , Parcel
#endif
};
enum class BodyStyle : unsigned char { Person, Zombie };
// Ball games (game::sports): a fielder's crouch, the catcher's squat, the batting stance and the
// swing, the pitch, a throw, a catch high or low, a cheer. BodyPose::play_phase runs 0..1 through
// the moving ones. A right-hander's, every one. Then the prison yard (game::law::PrisonYard):
// Guard (fists up), Punch (a right through play_phase 0..1), Press (a bar overhead, one rep per
// play_phase 0..1) and PullUp (hanging from a bar, one rep per play_phase; the caller lifts the
// body by pullup_rise()).
enum class BodyPlay : unsigned char { None, Ready, Squat, Stance, Swing, Pitch, Throw, Catch, Scoop, Cheer, Guard, Punch, Press, PullUp, Tread, Swim
#ifdef OUTLAND_STREETSCAPE
    , EnterCar, OpenDoor, Climb
#endif
#ifdef OUTLAND_NETS
    , Haul   // a net or a rope, hand over hand
#endif
};
// How far up the bar a pull-up has the body (0 hanging .. 1 chin over), for a rep's play_phase.
inline float pullup_rise(float phase) { return .5F - .5F * std::cos(phase * 6.2831853F); }
struct BodyPose {
    BodyHold hold{BodyHold::None};
    BodyStyle style{BodyStyle::Person};
    float aim_pitch{0};   // radians, up positive
    float crouch{0};      // 0 standing .. 1 crouched
    float stock{.30F};    // metres from the shoulder pocket to the gun's grip (shouldered)
    float support{.20F};  // metres from the grip forward to the support hand
    bool seated{false};   // sitting (a driver): thighs forward, knees bent, hands out to a wheel;
                          // the hips keep their standing height, so draw it that far below the seat
    bool lap{false};      // seated with the hands in the lap (a passenger, a pew, the stands), not on a wheel
    bool ride{false};     // seated astride a motorcycle: knees down to the footpegs, leaning to the bars
    // Skydiving (the Battle Royale drop). `skydive` 0..1: spread-eagle freefall, arms out, knees
    // bent back. `hang` 0..1: under a canopy, hands up on the toggles, legs dangling. The whole
    // body tilts forward `body_pitch` radians about the hips and rolls `body_roll` (banking).
    float skydive{0}, hang{0}, body_pitch{0}, body_roll{0};
    // Arrests: `hands_up` 0..1 raises both hands beside the head (a suspect giving up); `cuffed`
    // 0..1 puts the hands together behind the back.
    float hands_up{0}, cuffed{0};
    // Knocked down (squad play) 0..1: on the knees, slumped forward, hands down on the ground;
    // crawling, the knees shuffle.
    float downed{0};
    // Clothes: a texture drawn in place of the body's own (0 keeps its own) - same UV layout.
    unsigned int outfit{0};
    BodyPlay play{BodyPlay::None};
    float play_phase{0};
#ifdef OUTLAND_WATERFRONT
    bool rowing{false};
    float reach{0}, dip{0};
#endif
    float reel{0};          // the reel handle's turn (BodyHold::Rod)
    bool reeling{false};    // the left hand on the reel handle instead of the rod's butt
#ifdef OUTLAND_STAIRS
    game::stairs::Feet steps{};
#endif
};
// Authored procedural fallback, not a claim that source GLBs contain walk clips.
// Deforms each body's own bind skeleton; unknown rigs keep their bind pose.
class SkeletalGait {
public:
    // `cycle`: gait cycles elapsed (one cycle = a step with each foot). `ground_speed` in m/s sets
    // stride, knee lift, arm swing and lean (<0: the action's nominal speed). `time`: seconds in
    // the current action (breathing, attacks, falling). `metres`: metres per skeleton unit.
    bool sample(const Model& model,AnimationAction action,double cycle,float ground_speed,float facing_degrees,
                const BodyPose& body={},float time=0,float metres=0);
    const std::vector<Transform>& pose() const {return pose_;}
    // `skin`: world transform of the glTF mesh node, which raylib bakes into vertices but not bones.
    bool apply(Model& model,AnimationAction action,double cycle,float ground_speed,float facing_degrees,const Matrix* skin=nullptr,
               const BodyPose& body={},float time=0,float metres=0);
    void to_skin_space(const Model& model,const Matrix& skin);
    // After a sample with a held weapon: the gun's grip (its model origin, on the bore), its
    // pointing direction and its up, in skeleton space.
    bool holding() const { return holding_; }
    Vector3 grip() const { return grip_; }
    Vector3 aim() const { return aim_; }
    Vector3 gun_up() const { return gun_up_; }
    // After a sample: the crown of the head (where a hat sits), its up and where the face points,
    // in skeleton space.
    bool crown_valid() const { return crown_valid_; }
    Vector3 crown() const { return crown_; }
    Vector3 crown_up() const { return crown_up_; }
    Vector3 crown_forward() const { return crown_forward_; }
    // Skeleton space -> the body's own frame in metres: x to its right, y up from the ground,
    // z where it faces, origin on the ground under the hips.
    Vector3 body_point(Vector3 p) const;
    Vector3 body_direction(Vector3 d) const;
private:
    Vector3 right_{1,0,0}, up_{0,1,0}, forward_{0,0,1}, origin_{};
    float metres_{1};
    std::vector<Transform> pose_;
    bool holding_{false};
    Vector3 grip_{}, aim_{}, gun_up_{};
    bool crown_valid_{false};
    Vector3 crown_{}, crown_up_{0,1,0}, crown_forward_{0,0,1};
};
}
