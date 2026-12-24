#pragma once
#include <raylib.h>
#include <cmath>
#include <string>
#include <string_view>
namespace outland::world { class VerdaRegion; }

namespace outland::game::banka {
inline constexpr char bank[] = "assets/verda/city/towers/glass_dark_tower.glb";
inline constexpr char office[] = "assets/verda/city/towers/concrete_office.glb";
inline constexpr char full[] = "assets/banka/banko.glb";
inline constexpr char street[] = "assets/banka/street.glb";
inline constexpr char distant[] = "assets/banka/silhouette.glb";
inline constexpr float floors[]{-4.8F,.2F,66.2F,71.2F};
inline constexpr float depth=5;
const char* office_model(std::string_view id);
const char* model(float horizontal_squared);
// Takes the city's own trees from before the portico, where they hid the bank's name. How many.
int clear_front(world::VerdaRegion& region);
// Over the vault, where the ground is dug out (as world::policio::in_cellar): of the bank last located.
struct Site { bool found{}; Vector3 at{}; };
inline Site site;
inline bool in_vault(float x,float z) {return site.found && std::abs(x-site.at.x)<11.9F && std::abs(z-site.at.z)<11.9F;}
inline float vault_floor() {return site.at.y+floors[0];}

enum class Role { Visitor, Police, Gang };
struct Action { std::string message; int reward{}; };

class Bank {
public:
    void locate(const world::VerdaRegion& region);
    bool found() const {return found_;}
    Vector3 world_point(Vector3 local) const;
    float exit_yaw() const {return angle_+PI;}
    std::string prompt(Vector3 feet,Role role) const;
    Action use(Vector3 feet,Role role);
    bool riding() const {return target_>=0;}
    bool tick(float dt,Vector3& arrival);
    void interrupt();
    void draw(int w,int h) const;
    // How much of the rooms' own light there is at the eye: 0 outside, less in the hall (its doors are
    // open to the street) than in the vault and the directors' office.
    float lit(Vector3 eye) const;
    void light_sign(Vector3 eye,float lamps) const;
private:
    enum class Place { None, Door, Counter, File, Box, Drop };
    struct Contact {Place place; int destination=-1;};
    Contact contact(Vector3 feet) const;
    bool found_{},transferred_{},paid_{};
    Vector3 center_{};
    float angle_{},elapsed_{};
    int target_=-1,stage_=0;
    Role side_=Role::Visitor;
};
}
