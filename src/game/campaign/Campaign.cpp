#include "outland/game/campaign/Campaign.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iterator>
#include <sstream>

namespace outland::game::campaign {
namespace {
const char* stage_name(Stage s) {
    switch (s) {
        case Stage::Arrival: return "arrival";
        case Stage::Waking: return "waking";
        case Stage::Free: return "free";
    }
    return "arrival";
}
}

std::string serialise(const CampaignState& s) {
    std::ostringstream out;
    out.precision(9);
    out << "stage=" << stage_name(s.stage) << "\n";
    if (s.has_position) out << "position=" << s.position.x << "," << s.position.y << "," << s.position.z << "," << s.yaw << "\n";
    out << "played=" << static_cast<long long>(s.played) << "\n";
    out << "saved=" << static_cast<long long>(s.saved_at) << "\n";
    if (!s.place.empty()) out << "place=" << s.place << "\n";
    if (!s.ron_truck.empty()) out << "ron_truck=" << s.ron_truck << "\n";
    out << "heard=" << s.heard_trucker << s.heard_cop << s.heard_gang << "\n";
    out << "ron=" << s.picked_up << s.ultimatum << s.kicked_out << "," << static_cast<long long>(s.ultimatum_left) << "\n";
    if (s.dario_picked_up) out << "dario=1\n";
    if (!s.name.empty()) out << "name=" << s.name << "\n";
    if (!s.loan_car.empty()) out << "loan_car=" << s.loan_car << "\n";
    if (s.loan_left)
        out << "loan_at=" << s.loan_at.x << "," << s.loan_at.y << "," << s.loan_at.z << "," << s.loan_yaw << "," << s.loan_health << "," << s.loan_engine << ","
            << s.loan_fuel << "\n";
    if (!s.look.empty()) out << "look=" << s.look << "\n";
    out << "room=" << s.room << s.met_ron << s.lodging << "\n";
    if (!s.calls.empty()) {
        out << "calls=";
        for (std::size_t i = 0; i < s.calls.size(); ++i) out << (i ? "," : "") << s.calls[i];
        out << "\n";
    }
    out << "races=" << s.races << "," << s.race_wins << "\n";
    if (s.street > 0) out << "street=" << s.street << "\n";
    if (s.road > 0) out << "road=" << s.road << "," << s.road_boxes << "\n";
    if (!s.goals.empty()) {
        out << "goals=";
        for (std::size_t i = 0; i < s.goals.size(); ++i) out << (i ? "," : "") << s.goals[i];
        out << "\n";
    }
    return out.str();
}

bool parse(const std::string& text, CampaignState& s) {
    s = {};
    std::istringstream in(text);
    std::string line;
    bool staged = false, roomed = false;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        if (key == "stage") {
            // ("port", "truck", "ride" and "home" are the old opening's: those begin the new one.)
            staged = !value.empty();
            for (const auto st : {Stage::Waking, Stage::Free}) if (value == stage_name(st)) s.stage = st;
        } else if (key == "position") {
            float x = 0, y = 0, z = 0, yaw = 0;
            if (std::sscanf(value.c_str(), "%f,%f,%f,%f", &x, &y, &z, &yaw) == 4 && std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && std::isfinite(yaw)) {
                s.has_position = true;
                s.position = {x, y, z};
                s.yaw = yaw;
            }
        } else if (key == "room" && value.size() >= 3) {
            s.room = value[0] == '1'; s.met_ron = value[1] == '1'; s.lodging = value[2] == '1'; roomed = true;
        } else if (key == "name") {
            if (value.size() <= 48) s.name = value;
        } else if (key == "loan_car") {
            s.loan_car = value;
        } else if (key == "loan_at") {
            float v[7]{};
            if (std::sscanf(value.c_str(), "%f,%f,%f,%f,%f,%f,%f", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) == 7 &&
                std::all_of(std::begin(v), std::end(v), [](float f) { return std::isfinite(f); })) {
                s.loan_left = true;
                s.loan_at = {v[0], v[1], v[2]};
                s.loan_yaw = v[3];
                s.loan_health = std::clamp(v[4], 0.0F, 100.0F);
                s.loan_engine = std::clamp(v[5], 0.0F, 100.0F);
                s.loan_fuel = std::clamp(v[6], 0.0F, 1.0F);
            }
        } else if (key == "look") {
            if (value.rfind("look_", 0) == 0 && value.size() < 64) s.look = value;
        } else if (key == "played") s.played = std::max(0.0, std::atof(value.c_str()));
        else if (key == "saved") s.saved_at = std::max<long long>(0, std::atoll(value.c_str()));
        else if (key == "place") s.place = value;
        else if (key == "ron_truck") s.ron_truck = value;
        else if (key == "calls" || key == "goals") {
            auto& list = key == "calls" ? s.calls : s.goals;
            std::size_t from = 0;
            while (from <= value.size()) {
                const auto comma = value.find(',', from);
                const auto topic = value.substr(from, comma == std::string::npos ? std::string::npos : comma - from);
                if (!topic.empty() && topic.size() < 64 && list.size() < 256) list.push_back(topic);
                if (comma == std::string::npos) break;
                from = comma + 1;
            }
        } else if (key == "street") {
            s.street = std::clamp(std::atoi(value.c_str()), 0, 100000);
        } else if (key == "road") {
            int step = 0, boxes = 0;
            if (std::sscanf(value.c_str(), "%d,%d", &step, &boxes) == 2) { s.road = std::clamp(step, 0, 5); s.road_boxes = std::clamp(boxes, 1, 6); }
        } else if (key == "races") {
            int r = 0, w = 0;
            if (std::sscanf(value.c_str(), "%d,%d", &r, &w) == 2 && r >= 0 && w >= 0 && w <= r) { s.races = r; s.race_wins = w; }
        }
        else if (key == "heard" && value.size() >= 3) {
            s.heard_trucker = value[0] == '1'; s.heard_cop = value[1] == '1'; s.heard_gang = value[2] == '1';
        } else if (key == "dario") {
            s.dario_picked_up = value == "1";
        } else if (key == "ron" && value.size() >= 3) {
            s.picked_up = value[0] == '1'; s.ultimatum = value[1] == '1'; s.kicked_out = value[2] == '1';
            if (const auto comma = value.find(','); comma != std::string::npos)
                s.ultimatum_left = static_cast<float>(std::clamp(std::atof(value.c_str() + comma + 1), 0.0, 3600.0));
        }
    }
    // A slot from before the room was a choice: past the first day, they had it.
    if (!roomed) s.room = s.met_ron = s.stage == Stage::Free;
    return staged;
}

SlotInfo describe(int slot, const std::string& campaign_text, bool any_save) {
    SlotInfo info;
    info.title = "SLOT " + std::to_string(slot);
    CampaignState state;
    const bool known = !campaign_text.empty() && parse(campaign_text, state);
    info.used = known || any_save;
    if (!info.used) { info.detail = "New game - come home to Verda"; return info; }
    if (!state.name.empty()) info.title += "  ·  " + state.name;
    else if (!state.place.empty()) info.title += "  ·  " + state.place;
    std::string detail;
    if (known) {
        const int minutes = static_cast<int>(state.played / 60);
        const char* played = " min played";
        detail = state.stage != Stage::Free ? "Just ashore  ·  " : !state.name.empty() && !state.place.empty() ? state.place + "  ·  " : "";
        detail += minutes >= 60 ? std::to_string(minutes / 60) + " h " + (minutes % 60 < 10 ? "0" : "") + std::to_string(minutes % 60) + played
                                : std::to_string(minutes) + played;
        if (state.saved_at > 0) {
            const std::time_t t = static_cast<std::time_t>(state.saved_at);
            char stamp[32]{};
            if (const std::tm* local = std::localtime(&t)) std::strftime(stamp, sizeof stamp, "%d %b %H:%M", local);
            if (stamp[0]) detail += std::string("  ·  saved ") + stamp;
        }
    } else detail = "Saved game";
    info.detail = detail;
    return info;
}

// ---------------------------------------------------------------------------------- the story
std::string address(std::string text, const std::string& name) {
    const std::string mark = "{name}";
    std::string with = name.empty() ? "friend" : name;
    for (auto at = text.find(mark); at != std::string::npos; at = text.find(mark, at + with.size())) {
        // ("friend" is a capital at the start of a sentence: the line's, or after a stop.)
        if (name.empty()) {
            const auto before = at > 0 ? text.find_last_not_of(" \"", at - 1) : std::string::npos;
            with[0] = before == std::string::npos || text[before] == '.' || text[before] == '!' || text[before] == '?' ? 'F' : 'f';
        }
        text.replace(at, mark.size(), with);
    }
    return text;
}

const std::vector<Line>& Story::waking_lines() {
    static const std::vector<Line> lines{
        {skipper, "Easy. Easy, now. You're ashore. This is Fora Haveno. We put a line on what was left of your ship and found you holding on to it."},
        {skipper, "No papers. Nothing in your pockets but salt water. You don't remember, do you? ...No. Well. What shall we call you?"},
        {skipper, "{name}. You said that like you were choosing it. Good. A name's a name."},
        {skipper, "There's one thing the sea left you. You've been talking Esperanto since we pulled you in. You're Verdan, "
                  "and you were on your way home. You nearly made it, too."},
        {skipper, "There's a house up the hill standing empty. It's yours for as long as you want it. "
                  "And take my pickup, it's out front. That's a loan, mind."},
        {skipper, "One dirt road goes out over the highlands, and the rest of Verda's at the end of it. Towns, work, trouble. "
                  "Nobody out there knows who you were. You can be who you like."},
        {skipper, "Get some sleep, or go and find out. I'll mark the house on your map, and USE does the rest. Or ask me, if you'd sooner have something to do. Bonvenon hejmen, {name}. Welcome home."},
    };
    return lines;
}

const std::vector<Line>& Story::lodging_lines() {
    static const std::vector<Line> lines{
        {skipper, "There you are, {name}. You went off without a word. No harm done - I'd want some air too."},
        {skipper, "That house up the hill's still empty, and the pickup's still out front. Yours to use, if you want them."},
    };
    return lines;
}

const std::vector<Line>& Story::skipper_lines() {
    static const std::vector<Line> lines{
        {skipper, "Anything come back to you yet? ...No hurry. The sea keeps things a while."},
        {skipper, "If you're ever in trouble out there, call the towboat. We don't charge for people."},
        {skipper, "How's my pickup? Still got four wheels? Then we're friends."},
        {skipper, "If you get as far as Verda City, there's a man called Ron in Okcidenta Verda. He'll feed anybody who knocks."},
        {skipper, "People go off to the towns to make their money, and then they come back. Most of them. The light's always on."},
        {skipper, "No gang's ever had a foothold here. We'd like to keep it that way. What you do down the road is your own affair."},
    };
    return lines;
}

const std::vector<Line>& Story::offer_lines() {
    static const std::vector<Line> lines{
        {ron, "Saluton! Come in, come in, there's soup. Ron. ...{name}? You're the one they fished out up at Fora Haveno! "
              "And you still remember Esperanto? Ahaha! Of all the things to keep."},
        {ron, "I'll tell you straight, before somebody else does. My brother Dario is the head of the Green Hand. La Verda Mano. "
              "He runs the whole thing now, from that bar downtown."},
        {ron, "I'm not proud of it. Our father worked the docks forty years and never took what wasn't his. The Green Hand "
              "say 'gangsters only, never the people'. Maybe. I've still been to too many funerals."},
        {ron, "That's my trouble, not yours. You'll meet all sorts here: truckers, Policio, farmers, gangs. "
              "Who you stand with is your own business. Just think about it, eh?"},
        {ron, "I've a spare room, if you want a bed in the city. No rent. I only ask one thing: no gang business under my roof."},
        {ron, "It's yours if you want it. And if you don't, there's still soup."},
    };
    return lines;
}

const std::vector<Line>& Story::idle_lines() {
    static const std::vector<Line> lines{
        {ron, "Need anything, {name}? There's soup on the stove."},
        {ron, "Verda Transporto pays fair. Tell Tomaso I sent you."},
        {ron, "That corner bar downtown? My brother's. I don't go in. You do as you like."},
        {ron, "Saluton! Did you see the ship come in this morning? Big one."},
        {ron, "They say the Policio are hiring. So's everybody. Take your time."},
        {ron, "Dario called. We talked about the weather. That's how we talk, now."},
        {ron, "You still remember Esperanto? 'Ĝis revido' - see you later! Ahaha!"},
    };
    return lines;
}

const std::vector<Line>& Story::idle_lines(Path path, bool kicked_out) {
    static const std::vector<Line> trucker{
        {ron, "There's my trucker! Verda Transporto - honest work, honest money. My father would have liked you."},
        {ron, "How's the road, {name}? Mind the ring road in the rain - those big rigs slide."},
        {ron, "Tomaso says you're a good driver. I told him: I can pick them. Ahaha!"},
        {ron, "Soup on the stove, and a cold one in the fridge. You've earned it."},
    };
    static const std::vector<Line> cop{
        {ron, "Officer! Ahaha! I still can't believe it. Straight out of the water and into the Policio!"},
        {ron, "I told the whole street. Mrs Kovač cried. I nearly did too."},
        {ron, "Be careful out there, eh? Come home safe. That's all I ask."},
        {ron, "A good cop at my table. Maybe Verda has a chance after all."},
    };
    static const std::vector<Line> gang{
        {ron, "...It's you. Hm."},
        {ron, "I hear things, {name}. People talk. I hope they're wrong about you."},
        {ron, "You've seen how it ends for people. I've seen it more than you."},
        {ron, "There's soup. I'm not hungry."},
    };
    static const std::vector<Line> out{
        {ron, "You made your choice, {name}. This isn't your home any more."},
        {ron, "When you're done with them - really done - the door is open. Not before."},
    };
    if (kicked_out) return out;
    switch (path) {
        case Path::Trucker: return trucker;
        case Path::Cop: return cop;
        case Path::Gang: return gang;
        default: return idle_lines();
    }
}

const std::vector<Line>& Story::reaction_lines(Path path) {
    static const std::vector<Line> trucker{
        {ron, "Verda Transporto? You took a job with Tomaso? Ahaha! Come here!"},
        {ron, "Honest work, {name}. Real work. Loads off the ships, cattle to the port - that's how this island eats."},
        {ron, "I'm happy for you. Truly. Now go and earn your keep!"},
    };
    static const std::vector<Line> cop{
        {ron, "The Policio?! YOU? A badge? Ahaha! Let me look at you - the uniform!"},
        {ron, "An officer of the Policio de Verda, sitting at my table. Wait till I tell the whole street!"},
        {ron, "Do you know what this means to me? After everything with Dario... it does me good, that's all."},
        {ron, "I'm proud of you, {name}. Be careful. And go and clean up this island."},
    };
    static const std::vector<Line> gang{
        {ron, "So it's true. You've gone in with a gang."},
        {ron, "It's your life, {name}. I said I wouldn't tell you how to live it, and I won't."},
        {ron, "I've buried friends because of men like them. I lost a brother to it, and he's still alive."},
        {ron, "My door's still open. For now. But I won't pretend it doesn't hurt."},
    };
    static const std::vector<Line> none{};
    switch (path) {
        case Path::Trucker: return trucker;
        case Path::Cop: return cop;
        case Path::Gang: return gang;
        default: return none;
    }
}

const std::vector<Line>& Story::pickup_lines(bool again) {
    static const std::vector<Line> first{
        {ron, "Get in the truck. ...You look terrible."},
        {ron, "I don't know what you did and I don't want to know. I'm just glad you're out, {name}."},
        {ron, "Now get in. There's soup."},
    };
    static const std::vector<Line> more{
        {ron, "Again, {name}? ...Get in the truck."},
        {ron, "Every time, I tell myself I won't come. And every time, here I am."},
        {ron, "Home. There's soup. There's always soup."},
    };
    return again ? more : first;
}

const std::vector<Line>& Story::ultimatum_lines() {
    static const std::vector<Line> lines{
        {ron, "They told me where you were, {name}. And who came to the gate for you."},
        {ron, "I drove past those walls every week for twenty years thinking: never anyone from under my roof. And here we are."},
        {ron, "So this is how it is: you leave that gang, or you leave my house. I won't have it under my roof."},
        {ron, "You've got a little time to choose. Choose right."},
    };
    return lines;
}

const std::vector<Line>& Story::dario_pickup_lines(bool again) {
    static const std::vector<Line> first{
        {brother_name, "{name}. Get in. The Hand doesn't leave its own standing at the gate."},
        {brother_name, "My brother would have come with soup and a sermon. I came with a car."},
        {brother_name, "You kept your mouth shut in there. Good. That's worth more to me than whatever they caught you with."},
        {brother_name, "Back to the bar. We'll talk about what's next."},
    };
    static const std::vector<Line> more{
        {brother_name, "Again, {name}? Get in."},
        {brother_name, "Every time they lock you up, the Policio learns your face a little better. Be smarter."},
        {brother_name, "The bar. Come on."},
    };
    return again ? more : first;
}

std::vector<Line> Story::crew_pickup_lines(const char* crew) {
    return {
        {crew, "Out at last. Get in - the crew sent me."},
        {crew, "You didn't talk. Everybody knows you didn't talk. That's respect."},
        {crew, "We'll drop you at the house."},
    };
}

const std::vector<Line>& Story::kicked_out_lines() {
    static const std::vector<Line> lines{
        {ron, "I warned you. You're still with them."},
        {ron, "Get your things. This isn't your home any more. Let your crew find you a bed."},
        {ron, "If you ever leave them for good, come back. Until then... don't."},
    };
    return lines;
}

const std::vector<Line>& Story::welcome_back_lines() {
    static const std::vector<Line> lines{
        {ron, "You're out? Really out? ...Come here, {name}."},
        {ron, "Your room's as you left it. I couldn't bring myself to touch it."},
        {ron, "Welcome home. Again. Ahaha! Let's not do that a third time, eh?"},
    };
    return lines;
}

bool Story::say(const std::vector<Line>& lines, bool then_drive_home) {
    if (lines.empty() || line_ >= 0 || stage_ != Stage::Free) return false;
    lines_ = lines;
    special_ = 0;
    who_ = Who::Ron;
    offering_ = false;
    then_home_ = then_drive_home;
    telling_ = asks_ = false;
    return true;
}

bool Story::tell(const std::vector<Line>& lines, Who who, bool asks) {
    if (!say(lines)) return false;
    who_ = who;
    telling_ = true;
    asks_ = asks;
    return true;
}

void Story::drive_home() {
    homeward_ = true;
    ride_ = 0;
}

void Story::start(Stage stage) {
    // A talk cut off by a quit starts again at its beginning.
    stage_ = stage == Stage::Waking ? Stage::Arrival : stage;
    who_ = stage_ == Stage::Free ? Who::Ron : Who::Skipper;
    round_ = stage_ == Stage::Arrival ? 0 : waking;
    line_ = special_ = -1;
    ride_ = 0;
    lines_.clear();
    telling_ = asks_ = told_ = false;
    then_home_ = homeward_ = offering_ = false;
    teleport_ = home_given_ = lodging_given_ = changed_ = false;
}

int Story::lines() const {
    if (special_ >= 0) return static_cast<int>(lines_.size());
    return stage_ == Stage::Waking ? static_cast<int>(waking_lines().size()) : stage_ == Stage::Free ? 1 : 0;
}

const Line* Story::line() const {
    const Line* said = nullptr;
    if (special_ >= 0 && special_ < static_cast<int>(lines_.size())) said = &lines_[static_cast<std::size_t>(special_)];
    else if (line_ < 0 || stage_ == Stage::Arrival) return nullptr;
    else {
        const auto& words = stage_ == Stage::Waking ? waking_lines() : who_ == Who::Skipper ? skipper_lines() : idle_lines(path_, kicked_out_);
        said = &words[static_cast<std::size_t>(line_) % words.size()];
    }
    spoken_ = {said->speaker, address(said->text, name_)};
    return &spoken_;
}

bool Story::talk(Who who) {
    if (special_ >= 0) {
        if (++special_ >= static_cast<int>(lines_.size())) {
            special_ = -1;
            lines_.clear();
            if (telling_) { told_ = true; telling_ = asks_ = false; }
            if (then_home_) { then_home_ = false; drive_home(); }
            if (offering_) {
                offering_ = false;
                if (who_ == Who::Skipper) lodger_ = lodging_given_ = true;
                else guest_ = home_given_ = true;
            }
        }
        return true;
    }
    if (stage_ == Stage::Arrival) {
        if (who != Who::Skipper) return false;
        who_ = who;
        round_ = waking;
        set(Stage::Waking);
        line_ = 0;
        return true;
    }
    if (stage_ == Stage::Waking) {
        if (++line_ >= lines()) { line_ = -1; set(Stage::Free); lodger_ = lodging_given_ = true; }
        return true;
    }
    if (line_ >= 0) { line_ = -1; return true; }
    who_ = who;
    // The spare room, while it is going. (Ron's not to a gangster: he has said what he thinks of that.)
    const bool offer = who == Who::Skipper ? !lodger_ : !guest_ && !kicked_out_ && path_ != Path::Gang;
    if (offer) {
        say(who == Who::Skipper ? lodging_lines() : offer_lines());
        who_ = who;
        offering_ = true;
        return true;
    }
    const auto& words = who == Who::Skipper ? skipper_lines() : idle_lines(path_, kicked_out_);
    line_ = idle_++ % static_cast<int>(words.size());
    return true;
}

void Story::hush() {
    if (stage_ != Stage::Free) return;
    special_ = -1;
    lines_.clear();
    then_home_ = offering_ = telling_ = asks_ = false;
    line_ = -1;
}

bool Story::walk_away() {
    if (stage_ == Stage::Free) return false;
    line_ = -1;
    lodger_ = false;
    set(Stage::Free);
    return true;
}

void Story::update(float dt) {
    if (!(dt > 0)) return;
    if (round_ < waking) round_ += std::min(dt, .1F);   // (the frame after a load can take seconds)
    if (!homeward_) return;
    const float before = ride_;
    ride_ += std::min(dt, .25F);
    if (before < fade_in && ride_ >= fade_in) teleport_ = true;
    if (ride_ >= fade_in + hold + fade_out) homeward_ = false;
}

float Story::fade() const {
    if (round_ < waking) return std::min(1.0F, (waking - round_) / (waking - dark));
    if (!homeward_) return 0;
    if (ride_ < fade_in) return ride_ / fade_in;
    if (ride_ < fade_in + hold) return 1;
    return std::max(0.0F, 1 - (ride_ - fade_in - hold) / fade_out);
}

const char* Story::caption() const {
    return round_ < waking ? "Dark water. A light, turning. Then a horn, and somebody's hands..." :
           homeward_ ? "Ron drives you home. Neither of you says much..." : "";
}

std::string Story::objective() const {
    return stage_ == Stage::Arrival ? "Talk to the towboat's skipper, or go your own way" : "";
}

} // namespace outland::game::campaign
