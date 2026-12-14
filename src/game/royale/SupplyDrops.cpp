#include "outland/game/royale/SupplyDrops.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace outland::game::royale {

void SupplyDrops::start(std::uint64_t seed, std::function<bool(float, float)> on_land, std::function<float(float, float)> ground) {
    drops_.clear();
    phase_seen_ = -1;
    seed_ = static_cast<std::uint32_t>(seed ^ (seed >> 32)) | 1U;
    on_land_ = std::move(on_land);
    ground_ = std::move(ground);
}

float SupplyDrops::random() {
    seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
    return static_cast<float>(seed_ & 0xFFFFFF) / static_cast<float>(0x1000000);
}

DropNews SupplyDrops::update(float dt, int phase, Vector2 next_center, float next_radius) {
    DropNews news;
    // A new circle marked: a crate for it (once a phase), well inside it, on land.
    if (phase != phase_seen_) {
        phase_seen_ = phase;
        if (phase >= first_phase && phase <= last_phase && next_radius > 1) {
            for (int attempt = 0; attempt < 40; ++attempt) {
                const float a = random() * 2 * std::numbers::pi_v<float>, r = std::sqrt(random()) * next_radius * .7F;
                const float x = next_center.x + std::cos(a) * r, z = next_center.y + std::sin(a) * r;
                if (on_land_ && !on_land_(x, z) && attempt < 39) continue;
                SupplyDrop drop;
                drop.ground = ground_ ? ground_(x, z) : 0;
                drop.at = {x, drop.ground + release_height, z};
                drops_.push_back(drop);
                news.announced = true;
                news.where = drop.at;
                break;
            }
        }
    }
    // Down on the chute.
    for (auto& drop : drops_) {
        drop.since += dt;
        if (drop.landed) continue;
        drop.at.y -= fall_speed * dt;
        if (drop.at.y <= drop.ground) {
            drop.at.y = drop.ground;
            drop.landed = true;
            news.landed = true;
            news.where = drop.at;
        }
    }
    return news;
}

bool SupplyDrops::loot(std::size_t index) {
    if (index >= drops_.size() || !drops_[index].landed || drops_[index].looted) return false;
    drops_[index].looted = true;
    return true;
}

int SupplyDrops::nearest(Vector3 feet, float radius) const {
    int best = -1;
    float closest = radius;
    for (std::size_t i = 0; i < drops_.size(); ++i) {
        const auto& d = drops_[i];
        if (!d.landed || d.looted) continue;
        const float distance = std::hypot(d.at.x - feet.x, d.at.z - feet.z);
        if (distance < closest && std::abs(d.at.y - feet.y) < 3) { closest = distance; best = static_cast<int>(i); }
    }
    return best;
}

const std::vector<CrateItem>& crate_loot(int roll) {
    // Every crate: a top gun with its ammunition, the best armour, healing and a grenade or two.
    static const std::vector<std::vector<CrateItem>> crates{
        {{"sniper", 1}, {"sniper_ammo", 20}, {"scope_4x", 1}, {"vest_heavy", 1}, {"antibiotics", 2}, {"frag_grenade", 2}},
        {{"lmg", 1}, {"rifle_ammo", 120}, {"scope_2x", 1}, {"vest_heavy", 1}, {"bandage", 5}, {"frag_grenade", 2}},
        {{"marksman_rifle", 1}, {"sniper_ammo", 40}, {"scope_4x", 1}, {"vest_heavy", 1}, {"antibiotics", 1}, {"bandage", 4}},
        {{"rocket_launcher", 1}, {"rockets", 3}, {"auto_shotgun", 1}, {"shotgun_shells", 24}, {"vest_heavy", 1}, {"antibiotics", 1}},
        {{"battle_rifle", 1}, {"sniper_ammo", 40}, {"scope_2x", 1}, {"vest_heavy", 1}, {"hand_cannon", 1}, {"magnum_ammo", 21}},
    };
    return crates[static_cast<std::size_t>(std::abs(roll)) % crates.size()];
}

} // namespace outland::game::royale
