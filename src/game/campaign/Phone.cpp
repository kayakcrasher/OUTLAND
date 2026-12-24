#ifdef OUTLAND_CASEBOOK
#include "outland/game/casebook/Calls.hpp"
#endif
#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/Phone.hpp"
#include "outland/game/culture/Faith.hpp"
#include <algorithm>

namespace outland::game::campaign {

namespace {
constexpr const char* ron = Story::ron;
constexpr const char* dario = Story::brother_name;
} // namespace

bool Phone::said(const std::string& topic) const { return std::find(done_.begin(), done_.end(), topic) != done_.end(); }

std::optional<Call> Phone::choose(const PhoneContext& c) const {
    // (Ron only rings somebody he has met.)
    const auto fresh = [&](const std::string& topic) { return !said(topic) && (c.met_ron || topic.rfind("ron_", 0) != 0); };
    // In order: what's most pressing first.
    if (!c.rumour.empty() && fresh("ron_rumour"))
        return Call{ron, "ron_rumour", {
            "{name}... people are talking. " + c.rumour,
            "Tell me that wasn't you. ...No. Don't tell me. Just be careful out there."}, std::nullopt, ""};
    if (c.cop && c.met_ron && fresh("dario_badge"))
        return Call{dario, "dario_badge", {
            "This is Dario. Ron's brother. He tells me you wear their badge now. He's proud.",
            "I've nothing against you. But don't come to my chapel in that uniform, and don't come to my bar at all."}, std::nullopt, ""};
    if (c.feast_tomorrow >= 0 && c.feast_tomorrow < static_cast<int>(culture::feasts.size())) {
        const auto& feast = culture::feasts[static_cast<std::size_t>(c.feast_tomorrow)];
        const std::string topic = std::string("ron_feast_") + feast.name;
        if (fresh(topic))
            return Call{ron, topic, {
                std::string("Tomorrow's ") + feast.name + "! " + feast.what + ".",
                "The whole island stops for it - even the gangs keep the peace. Come to the church with me, if you like."},
                c.orthodox_church, "the Orthodox church"};
    }
    if (c.sunday && c.hour >= 6 && c.hour < 10 && c.green_hand && fresh("dario_chapel"))
        return Call{dario, "dario_chapel", {
            "{name}. Chapel at half nine, on the west boulevard. The boys should see your face.",
            "Wear something decent. And leave the gun in the car - it's Sunday."}, c.chapel, "the Baptist chapel"};
    if ((c.saturday && c.hour >= 17) || (c.sunday && c.hour < 9))
        if (fresh("ron_sunday"))
            return Call{ron, "ron_sunday", {
                std::string(c.sunday ? "It's Sunday, {name}! " : "Tomorrow's Sunday. ") + "Come to church with me - the Orthodox one in the east suburbs. I go for the singing.",
                "Dario takes his boys to the Baptist chapel on the boulevard. Same saints, different hymnbook. Don't tell him I said that."},
                c.orthodox_church, "the Orthodox church"};
    if (c.race_wins > 0 && !c.cop && !c.green_hand && fresh("dario_race"))
        return Call{dario, "dario_race", {
            "This is Dario, from the bar by Parliament. I hear you took Fulmo's pot on the ring road. Everybody here heard it too.",
            "Somebody who drives like that, I can use. Come and see me, or don't. It's your road."}, c.hideout, "La Verda Mano's bar"};
    if (c.owns_car && c.races == 0 && c.hour >= 18 && fresh("ron_race"))
        return Call{ron, "ron_race", {
            "I shouldn't be telling you this. The young ones race on the ring road at night, out by the Marnafto station.",
            "Fulmo runs it - a thousand kronoj to get in, winner takes the pot. If you're going to drive like a fool anyway, get paid for it. And not a word to anybody that I said so."},
            c.race_meet, "the race meet"};
    if (c.green_hand && fresh("dario_family"))
        return Call{dario, "dario_family", {
            "Welcome to the Hand. The boys like you.",
            "Sunday, chapel, half nine. They'll want to shake your hand on the steps."}, c.chapel, "the Baptist chapel"};
    // How the work is going: Ron hears everything sooner or later.
    if (c.pizza_grade >= 2 && fresh("ron_pizza"))
        return Call{ron, "ron_pizza", {
            "Rapidulo, they tell me! The ladies at church all order from Picolando now, hoping it's you at the door.",
            "Bring me a Margerita one of these nights. I'll pay! ...Mostly."}, std::nullopt, ""};
    if (c.truck_grade >= 2 && !c.trucker && fresh("ron_haul"))
        return Call{ron, "ron_haul", {
            "Tomaso Rado at the depot says you never bring a load in late. Rado! He never says anything nice about anybody.",
            "Honest work, honest miles. That's the Verdan way, {name}."}, std::nullopt, ""};
    if (c.trucker && fresh("ron_brotherhood"))
        return Call{ron, "ron_brotherhood", {
            "The brotherhood, eh? Good. Work is dignity - and loyalty goes both ways.",
            "If the company forgets that, you remind them. Politely. The first time."}, std::nullopt, ""};
    if (c.task_force && fresh("ron_task_force"))
        return Call{ron, "ron_task_force", {
            "The Gang Task Force. I heard. I'm proud of you - and I'm worried sick.",
            "Wear the vest. And {name}... one of the men you're after is still my brother, whatever he's done. Remember that."}, std::nullopt, ""};
    if (c.homes >= 2 && fresh("ron_landlord"))
        return Call{ron, "ron_landlord", {
            "Two homes! When I was your age I had a bicycle with one pedal.",
            "Be a fair landlord. Fix things when they break, and don't put the rent up at Christmas."}, std::nullopt, ""};
    if (c.played > 1800 && fresh("ron_soup"))
        return Call{ron, "ron_soup", {
            "Did you eat today? You sound thin. You can sound thin, I know these things.",
            "Come by the house. There's soup, and the radio's on."}, c.ron_home, "Ron's house"};
    return std::nullopt;
}

void Phone::update(float dt, const PhoneContext& c) {
    if (!(dt > 0)) return;
    name_ = c.name;
    if (call_) {
        if (ring_ > 0) { ring_ -= dt; return; }
        on_line_ += dt;
        const auto& lines = call_->lines;
        const float hold = line_seconds + static_cast<float>(lines[static_cast<std::size_t>(line_)].size()) / 40.0F;
        if (on_line_ >= hold) next();
        return;
    }
    if (c.busy) return;
#ifdef OUTLAND_CASEBOOK
    if (auto story = career::payroll::follow_up(*this, c)) {
        call_ = std::move(story);
        ring_ = ring_seconds;
        line_ = 0;
        on_line_ = 0;
        rang_ = true;
        wait_ = std::max(wait_, 30.0F);
        return;
    }
#endif
    wait_ -= dt;
    if (wait_ > 0) return;
    if (auto chosen = choose(c)) {
        call_ = std::move(chosen);
        ring_ = ring_seconds;
        line_ = 0;
        on_line_ = 0;
        rang_ = true;
        seed_ = seed_ * 1664525U + 1013904223U;
        wait_ = gap + static_cast<float>(seed_ >> 24) * .7F;
    } else {
        wait_ = 30;   // nothing to say yet: look again in a while
    }
}

bool Phone::next() {
    if (!call_) return false;
    if (ring_ > 0) { ring_ = 0; on_line_ = 0; return true; }   // answered
    ++line_;
    on_line_ = 0;
    if (line_ >= static_cast<int>(call_->lines.size())) hang_up();
    return true;
}

void Phone::hang_up() {
    if (!call_) return;
    if (!said(call_->topic)) done_.push_back(call_->topic);
    ended_ = std::move(call_);
    call_.reset();
}

std::string Phone::line() const {
    if (!call_ || ring_ > 0 || line_ >= static_cast<int>(call_->lines.size())) return "";
    return call_->caller + " (phone): \"" + address(call_->lines[static_cast<std::size_t>(line_)], name_) + "\"";
}

} // namespace outland::game::campaign
