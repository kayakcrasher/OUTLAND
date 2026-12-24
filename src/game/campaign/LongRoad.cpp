#include "outland/game/campaign/LongRoad.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::campaign {
namespace {
constexpr const char* skipper = Story::skipper;
constexpr const char* keeper = LongRoad::keeper;
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
}

void LongRoad::restore(int step, int boxes) {
    *this = LongRoad{};
    step_ = static_cast<Step>(std::clamp(step, 0, static_cast<int>(Step::Done)));
    boxes_ = std::clamp(boxes, 1, full);
}

void LongRoad::accept() {
    if (step_ != Step::Open) return;
    boxes_ = full;
    health_ = -1;
    hurt_ = driven_ = 0;
    rung_ = 0;
    saw_map_ = false;
    set(Step::Pickup);
}

void LongRoad::hand_over() {
    if (step_ == Step::There) set(Step::Paid);
}

bool LongRoad::by_shop(Vector3 feet, Vector3 shop) const { return step_ == Step::There && flat(feet, shop) < hail; }

void LongRoad::set_road(std::vector<Vector3> points) {
    road_ = std::move(points);
    along_.clear();
    at_ = 0;
    progress_ = off_ = 0;
    for (std::size_t i = 0; i < road_.size(); ++i) along_.push_back(i ? along_.back() + flat(road_[i], road_[i - 1]) : 0.0F);
}

std::span<const Vector3> LongRoad::ahead() const {
    return has_road() ? std::span<const Vector3>(road_).subspan(at_) : std::span<const Vector3>{};
}

float LongRoad::left() const { return has_road() ? std::max(0.0F, along_.back() - progress_) : 0.0F; }

LongRoad::News LongRoad::update(const Frame& f) {
    News news;
    if (on()) {
        saw_map_ |= f.map_open;
        // Where on the road the pickup is: the nearest stretch, looking a little back and well on.
        if (has_road()) {
            float best = 1e9F;
            const std::size_t from = at_ > 4 ? at_ - 4 : 0, to = std::min(road_.size() - 1, at_ + 40);
            for (std::size_t i = from; i < to; ++i) {
                const Vector3 a = road_[i], b = road_[i + 1];
                const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
                const float t = l2 > 1e-6F ? std::clamp(((f.pickup.x - a.x) * dx + (f.pickup.z - a.z) * dz) / l2, 0.0F, 1.0F) : 0;
                const float d = std::hypot(f.pickup.x - a.x - dx * t, f.pickup.z - a.z - dz * t);
                if (d < best) { best = d; at_ = i; progress_ = along_[i] + (along_[i + 1] - along_[i]) * t; }
            }
            off_ = best;
        }
        // Hard knocks: each loses a box, but for the last.
        if (health_ >= 0 && f.health < health_) hurt_ += health_ - f.health;
        health_ = f.health;
        while (hurt_ >= knock) {
            hurt_ -= knock;
            if (boxes_ > 1) { --boxes_; news.box_lost = true; }
        }
        if (!f.sound) {
            again_ = news.lost = true;
            set(Step::Open);
        }
    }
    if (step_ == Step::Pickup && f.driving) set(Step::Driving);
    if (step_ == Step::Driving) {
        if (f.driving) driven_ += std::abs(f.speed) * std::min(f.dt, .1F);
        if (f.driving && has_road()) {
            // The skipper rings twice: once they are well out of town, and at the top. By how far is left,
            // since the road is found again after a detour or a reload; and each only about there.
            const float far = left();
            if (rung_ == 0 && far < first_call && far > first_call - 250) {
                rung_ = 1;
                news.phone = "Skipper (phone): \"So you found the phone. Dirt under you and nobody about? Then you're going the right way.\"";
            } else if (rung_ < 2 && far < top_call && far > top_call - 250 && f.pickup.y > high) {
                rung_ = 2;
                news.phone = "Skipper (phone): \"You'll be near the top about now. Pull over if you like, the ice will hold. All of that down there is Verda, {name}.\"";
            }
        }
        if (!f.driving && flat(f.pickup, f.shop) < arrive && flat(f.feet, f.shop) < arrive) set(Step::There);
    }
    news.moved_on = moved_;
    moved_ = false;
    return news;
}

std::string LongRoad::objective(bool at_the_wheel) const {
    switch (step_) {
    case Step::Pickup: return "The fish is in the back of the pickup. Get in and drive";
    case Step::Driving:
        if (has_road() && left() < 60) return at_the_wheel ? "Pull up at Vilaĝa Vendejo and get out" : "Bring the pickup up to Vilaĝa Vendejo";
        if (!at_the_wheel) return "Back to the pickup, before the ice melts";
        if (!has_road()) return "Take the fish to Fajrejo";
        {
            const int tenths = static_cast<int>(std::lround(left() / 100));
            return "Take the fish to Fajrejo  ·  " + std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " km by road";
        }
    case Step::There: return "Tell the shopkeeper the fish is here";
    default: return {};
    }
}

std::string LongRoad::lesson(bool touch) const {
    if (step_ == Step::Pickup) return touch ? "The gold mark at the top points to it. MAP shows the whole island" : "The gold mark at the top points to it. M shows the whole island";
    if (step_ != Step::Driving) return {};
    if (driven_ > 60 && driven_ < 420) return "The gold line on the little map is your road";
    if (driven_ >= 420 && driven_ < 1000 && !saw_map_) return touch ? "Tap MAP to see the whole island, with your road on it" : "Press M to see the whole island, with your road on it";
    if (driven_ >= 1000 && driven_ < 1400) return "It's dirt all the way: brake before the bend, not in it. A hard knock loses a box";
    return {};
}

const std::vector<Line>& LongRoad::asking() const {
    static const std::vector<Line> first{
        {skipper, "You look like somebody who'd sooner be doing something. I might have something."},
        {skipper, "There's six boxes of fish on ice for Vilaĝa Vendejo, the shop in Fajrejo. First village on the far side of the highlands. "
                  "I'd go myself, but I don't leave the boat."},
        {skipper, "It's one dirt road, the better part of four kilometres. The boxes are in the back of the pickup already. Drive it like there's fish in it."},
        {skipper, "There's a phone in the glovebox. The shop pays when it gets there, and what it pays is yours. Will you go?"},
    };
    static const std::vector<Line> second{
        {skipper, "So the fish went back to the fish. You're in one piece, {name}, and that's the part I'd have minded."},
        {skipper, "There's another six boxes, and the pickup's been seen to. Same road, same shop. Will you try it again?"},
    };
    return again_ ? second : first;
}

std::vector<Line> LongRoad::handing_over() const {
    static constexpr const char* counted[]{"No", "One", "Two", "Three", "Four", "Five", "Six"};
    const std::string got = boxes_ == full ? "Six boxes, and the ice still hard. That's better than I usually get. Here, that's yours." :
                            boxes_ == 1 ? "One box. ...It'll be a small supper, but it's supper. Here's for the one that made it." :
                                          std::string(counted[boxes_]) + " boxes out of six. That road takes its share. Here's for the ones that made it.";
    return {
        {keeper, "Fish! Then you've come from Fora Haveno. You're the one out of the sea! We'd heard by breakfast. Everybody knows everybody here."},
        {keeper, got},
        {keeper, "That was the highlands. The rest is easier. Sovaĝejo's just down the hill, and the road goes on from there to Roka. "
                 "There's always work in Roka for somebody who can drive. The big roads go everywhere else."},
        {keeper, "Nobody will ask what you did before the sea, {name}. They'll ask what you do next. Go slowly through the village!"},
    };
}

const std::vector<Line>& LongRoad::thanks() {
    static const std::vector<Line> lines{
        {skipper, "Fajrejo rang. The fish came, and somebody polite was driving. I said that sounded like you, {name}."},
        {skipper, "Keep the pickup as long as you need it. It likes being out. And there's always a light on here."},
    };
    return lines;
}

} // namespace outland::game::campaign
