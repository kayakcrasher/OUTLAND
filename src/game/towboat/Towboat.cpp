#include "outland/game/towboat/Towboat.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::towboat {
namespace {
// A line across her lane: deep enough, and nothing in it.
bool clear(const boats::Probe& water, float x, float z, Vector2 way, float room) {
    for (const float across : {0.0F, -half_beam, half_beam, -half_beam - room * .5F, half_beam + room * .5F, -half_beam - room, half_beam + room}) {
        const auto w = water(x - way.y * across, z + way.x * across);
        if (w.solid || w.depth < draught) return false;
    }
    return true;
}
float turned(float from, float to, float most) { return from + std::clamp(std::remainder(to - from, 360.0F), -most, most); }
}

bool Towboat::call(Vector3 who, const boats::Probe& water) {
    if ((out() && stage_ != Stage::Leaving) || !std::isfinite(who.x) || !std::isfinite(who.z)) return false;
    // As near as she can lie with the longest clear run of deep water behind her.
    constexpr float longest = 300, enough = 180, least = 40, stride = 3;   // (closer together than a rowing boat is long)
    float best = 0, best_standoff = 0;
    Vector2 best_way{};
    // (With room to turn beside her if there is any, else through the gap there is.)
    for (const float room : {6.0F, 1.0F}) for (const float standoff : {11.0F, 16.0F, 24.0F, 36.0F, 52.0F, 75.0F}) {
        if (best >= enough || (room < 2 && best > 0)) break;
        for (int k = 0; k < 24 && best < enough; ++k) {
            const float a = static_cast<float>(k) * PI / 12;
            const Vector2 way{std::sin(a), std::cos(a)};
            // (From where her bow will lie to where her stern sets out.)
            float reach = standoff - half_length;
            while (reach <= standoff + longest + half_length && clear(water, who.x + way.x * reach, who.z + way.y * reach, way, room)) reach += stride;
            const float run = std::min(reach - stride - half_length - standoff, longest);
            // (A long run from a little further off beats a short one close by; the first that is long enough does.)
            if (run > least && run > best) {best = run; best_standoff = standoff; best_way = way;}
        }
    }
    if (best <= 0) return false;
    *this = {};
    stage_ = Stage::Coming;
    out_ = best_way;
    lane_ = {who.x, who.z};
    standoff_ = best_standoff;
    at_ = {who.x + out_.x * (standoff_ + best), who.y, who.z + out_.y * (standoff_ + best)};
    yaw_ = std::atan2(-out_.x, -out_.y) * RAD2DEG;
    speed_ = speed * .7F;
    return true;
}

void Towboat::steer(float toward, float wanted, float dt) {
    yaw_ = std::remainder(turned(yaw_, toward, 26 * dt), 360.0F);
    const float most = (wanted < speed_ ? 3.0F : 1.8F) * dt;
    speed_ += std::clamp(wanted - speed_, -most, most);
    at_.x += std::sin(yaw_ * DEG2RAD) * speed_ * dt;
    at_.z += std::cos(yaw_ * DEG2RAD) * speed_ * dt;
}

bool Towboat::update(float dt, Vector3 who, float sea, float time) {
    if (!out() || !std::isfinite(dt) || dt <= 0) return false;
    dt = std::min(dt, .1F);
    bool came = false;
    if (stage_ == Stage::Coming) {
        // (Someone who swims off is followed only so far: the lane was sounded for where they called from.)
        if (const float off = std::hypot(who.x - lane_.x, who.z - lane_.y); off > 25) {
            who.x = lane_.x + (who.x - lane_.x) * 25 / off;
            who.z = lane_.y + (who.z - lane_.y) * 25 / off;
        }
        const float dx = who.x - at_.x, dz = who.z - at_.z, left = std::hypot(dx, dz) - standoff_;
        steer(std::hypot(dx, dz) > 1 ? std::atan2(dx, dz) * RAD2DEG : yaw_, std::min(speed, std::sqrt(std::max(0.0F, 3 * left)) + .4F), dt);
        if (left < .6F) {stage_ = Stage::Alongside; came = true;}
    } else if (stage_ == Stage::Alongside) {
        waited_ += dt;
        steer(yaw_, 0, dt);
    } else {
        // Astern first, clear of whoever she came for; then round, and out the way she came in.
        under_way_ += dt;
        if (under_way_ < 4.5F) steer(yaw_, -3.5F, dt);
        else {
            // (Almost on the spot, then along the middle of the lane.)
            const float dx = at_.x - lane_.x, dz = at_.z - lane_.y, ahead = dx * out_.x + dz * out_.y + 25;
            const float toward = std::atan2(out_.x * ahead - dx, out_.y * ahead - dz) * RAD2DEG;
            steer(toward, std::abs(std::remainder(toward - yaw_, 360.0F)) > 40 ? 1.0F : stage_ == Stage::Leaving ? speed : 8.0F, dt);
        }
        if (tow_half_ > 0) {
            // The boat follows at the end of the line, and comes round to it.
            constexpr float line = 9;
            const Vector3 stern = point({0, 0, -half_length});
            const float dx = stern.x - tow_.x, dz = stern.z - tow_.z, d = std::hypot(dx, dz);
            if (under_way_ > 4.5F && d > line + tow_half_) {
                const float pull = std::min(d - line - tow_half_, 12 * dt);
                tow_.x += dx / d * pull;
                tow_.z += dz / d * pull;
                tow_yaw_ = std::remainder(turned(tow_yaw_, std::atan2(dx, dz) * RAD2DEG, 40 * dt), 360.0F);
            }
        }
    }
    if (stage_ == Stage::Leaving && under_way_ > 32) {moor(); return false;}
    const auto swell = [&](Vector3 local) { const Vector3 p = point(local); return boats::swell(p.x, p.z, time); };
    at_.y = sea + boats::swell(at_.x, at_.z, time) * .7F;
    pitch_ = std::atan2(swell({0, 0, half_length}) - swell({0, 0, -half_length}), 2 * half_length) * RAD2DEG * .8F + std::abs(speed_) * .1F;
    roll_ = std::atan2(swell({half_beam, 0, 0}) - swell({-half_beam, 0, 0}), 2 * half_beam) * RAD2DEG * .5F;
    const Vector3 stern{at_.x - std::sin(yaw_ * DEG2RAD) * half_length, sea, at_.z - std::cos(yaw_ * DEG2RAD) * half_length};
    if (speed_ > 1.5F && (wake_.empty() || Vector3Distance(wake_.back().at, stern) > 1.5F)) wake_.push_back({stern, yaw_, time, std::min(1.0F, speed_ / 9)});
    std::erase_if(wake_, [&](const Foam& f) { return time - f.born > 6 || time < f.born; });
    return came;
}

Vector3 Towboat::point(Vector3 local) const {
    const float s = std::sin(yaw_ * DEG2RAD), c = std::cos(yaw_ * DEG2RAD);
    return {at_.x + local.x * c + local.z * s, at_.y + local.y + local.z * std::sin(pitch_ * DEG2RAD), at_.z - local.x * s + local.z * c};
}

float Towboat::gap(Vector3 from) const {
    const float s = std::sin(yaw_ * DEG2RAD), c = std::cos(yaw_ * DEG2RAD), dx = from.x - at_.x, dz = from.z - at_.z;
    return std::hypot(std::max(0.0F, std::abs(dx * c - dz * s) - half_beam), std::max(0.0F, std::abs(dx * s + dz * c) - half_length));
}

void Towboat::board(float boat_half_length, Vector3 boat, float boat_yaw) {
    if (stage_ != Stage::Alongside) return;
    stage_ = Stage::Towing;
    under_way_ = 0;
    tow_half_ = boat_half_length;
    tow_ = boat;
    tow_yaw_ = boat_yaw;
}

void Towboat::dismiss() {
    if (stage_ != Stage::Coming && stage_ != Stage::Alongside) return;
    stage_ = Stage::Leaving;
    under_way_ = tow_half_ = 0;
}

std::vector<Harbour> harbours(Vector3 from) {
    namespace fora = world::fora_haveno;
    std::vector<Harbour> all;
    all.push_back({"Fora Haveno", fora::at(-72.5F, 2.2F, fora::low + fora::quay_top), fora::yaw, nullptr});
    for (const auto& m : world::marina::marinas) all.push_back({std::string(m.name), m.desk(), m.yaw + 90, &m});
    std::sort(all.begin(), all.end(), [&](const Harbour& a, const Harbour& b) {
        return std::hypot(a.ashore.x - from.x, a.ashore.z - from.z) < std::hypot(b.ashore.x - from.x, b.ashore.z - from.z);
    });
    return all;
}

std::vector<Berth> Harbour::berths(float length) const {
    std::vector<Berth> out;
    if (marina) {
        if (length <= marina->longest) for (int i = 0; i < marina->slips(); ++i) out.push_back({marina->berth(i, length), marina->berth_yaw(i)});
    } else {
        // At the landing stage; else along the quay, between the fleet, or a little way off it.
        namespace fora = world::fora_haveno;
        const bool small = length < 6;
        for (const float x : {small ? -54.2F : -50.0F, -49.4F, -45.0F}) out.push_back({fora::at(x, small ? -4.4F : -5.4F, world::layout::sea_level), fora::yaw + 90});
        for (const float z : {-3.6F, -9.0F}) for (const float x : {8.0F, 22.0F, 54.0F, -2.0F}) out.push_back({fora::at(x, z, world::layout::sea_level), fora::yaw + 90});
    }
    // At anchor off it, when everything is taken (or she is too long).
    for (float r = 16; r <= 160; r += 12) for (int k = 0; k < 16; ++k) {
        const float a = static_cast<float>(k) * PI / 8;
        out.push_back({{ashore.x + std::sin(a) * r, world::layout::sea_level, ashore.z + std::cos(a) * r}, static_cast<float>(k) * 22.5F});
    }
    return out;
}

} // namespace outland::game::towboat
