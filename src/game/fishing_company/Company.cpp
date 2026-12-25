#include "outland/game/fishing_company/Company.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace outland::game::fishing_company {
namespace {
std::string kr(int amount) { return std::to_string(amount) + " kr"; }
std::string says(const std::string& line) { return std::string(boss) + ": \"" + line + "\""; }
bool finite(const Boat& b) {
    return std::isfinite(b.at.x) && std::isfinite(b.at.y) && std::isfinite(b.at.z) && std::isfinite(b.yaw) && std::isfinite(b.health) &&
           std::isfinite(b.engine) && std::isfinite(b.fuel);
}
constexpr float hull = 12.5F;   // the trawler's length: what her hold takes goes by it
}

std::vector<Choice> Company::choices(int at, const Situation& now) const {
    std::vector<Choice> list;
    if (at < 0 || at >= static_cast<int>(yards.size())) return list;
    if (!hired()) {
        list.push_back({Do::SignOn, "Sign on",
                        now.on_duty ? "hand in your badge first" :
                        now.owner ? "in our boat or your own, for a share" : "a boat on loan, a share of the catch",
                        now.owner ? std::to_string(shares.owner) + "-" + std::to_string(shares.own_boat) + "%" : std::to_string(shares.crew) + "%", !now.on_duty});
        list.push_back({Do::Talk, "Talk", "what the work is", "", true});
        return list;
    }
    if (at != state_.yard) {   // the other yard of the two
        list.push_back({Do::SignOn, "Work from here instead",
                        now.catch_out ? "put your catch ashore first" : "your boat will be moored here", "",
                        !now.catch_out && now.boat != BoatPlace::Aboard});
        list.push_back({Do::Talk, "Talk", "", "", true});
        return list;
    }
    if (now.fish > 0) list.push_back({Do::Unload, "Put the catch ashore", std::to_string(now.fish) + " fish - this is your share", kr(now.pay), true});
    else list.push_back({Do::Unload, "Put the catch ashore", now.catch_out ? "bring the boat in to the yard first" : "nothing in the hold yet", "", false});
    if (now.boat == BoatPlace::Away || now.boat == BoatPlace::Wrecked)
        list.push_back({Do::Fetch, now.boat == BoatPlace::Wrecked ? "I lost the boat" : "Fetch the boat back",
                        std::string(now.boat == BoatPlace::Wrecked ? "they bring her in" : "they bring her round") +
                            (now.catch_out ? ", the catch is lost" : ""), "Free", true});
    list.push_back({Do::Talk, "Talk", "", "", true});
    list.push_back({Do::Leave, "Leave the company", now.catch_out ? "put your catch ashore first" : "the boat stays here", "", !now.catch_out});
    return list;
}

std::string Company::sign_on(int at, const Situation& now, bool& rod) {
    rod = false;
    if (at < 0 || at >= static_cast<int>(yards.size())) return "There is no yard here";
    if (now.on_duty) return "Not in that uniform - hand in your badge first";
    if (state_.yard == at) return "You work here already";
    if (now.catch_out) return "Put your catch ashore first";
    if (hired() && now.boat == BoatPlace::Aboard) return "Moor the boat first";
    rod = !state_.rod;
    state_.rod = true;
    state_.yard = at;
    // (The boat in the world, if there is one, is the caller's to bring round.)
    auto vehicle = std::move(state_.boat.vehicle);
    state_.boat = Boat{};
    state_.boat.vehicle = std::move(vehicle);
    said_ = 0;
    return {};
}

std::string Company::leave(const Situation& now) {
    if (!hired()) return "You do not work here";
    if (now.catch_out) return "Put your catch ashore first";
    state_.yard = -1;
    state_.boat = Boat{};
    return {};
}

Landing Company::reckon(const std::vector<Load>& loads, bool owner, const std::function<int(const fishing::Catch&)>& price) {
    Landing out;
    for (const auto& load : loads) {
        if (load.fish.empty()) continue;
        int sold = 0;
        for (const auto& fish : load.fish) {
            sold += std::max(0, price(fish));
            out.crates += fishing::hold_space(fish.species);
        }
        const int percent = share(owner || load.own_boat, load.own_boat);
        out.fish += static_cast<int>(load.fish.size());
        out.sold += sold;
        out.pay += static_cast<int>((static_cast<long long>(sold) * percent + 50) / 100);
        out.percent = std::max(out.percent, percent);
    }
    out.trip = out.crates >= trip_crates;
    return out;
}

Landing Company::land(const std::vector<Load>& loads, bool owner, const std::function<int(const fishing::Catch&)>& price) {
    if (!hired()) return {};
    const auto out = reckon(loads, owner, price);
    state_.trips += out.trip;
    state_.crates += out.crates;
    state_.earned += out.pay;
    return out;
}

std::string Company::welcome(bool owner, bool rod) const {
    if (!hired()) return {};
    std::string line = state_.yard == 0 ? "She is at the end of the quay, bow to the sea." : "She lies along the jetty, bow to the sea.";
    line += rod ? " There is a rod for you." : "";
#ifdef OUTLAND_NETS
    line += " There is a net aboard: stop her where the birds are and shoot it.";
#endif
    line += " Fill her hold, lie her up here again and come and tell me. We sell it; ";
    line += owner ? std::to_string(shares.owner) + " percent is yours - " + std::to_string(shares.own_boat) + " if you use your own boat." :
                    std::to_string(shares.crew) + " percent is yours.";
    return says(line);
}

std::string Company::receipt(const Landing& landing) {
    if (landing.fish <= 0) return says("There is nothing in that hold.");
    return says(std::to_string(landing.fish) + (landing.fish == 1 ? " fish, sold for " : " fish, sold for ") + kr(landing.sold) + ". Your share: " + kr(landing.pay) + ".");
}

std::string Company::talk(int at, const Situation& now) {
    if (!hired())
        return says(said_++ % 2 == 0 ? "We have boats and no hands. You go out, you fill a hold, you bring it here. We sell it and you get your share." :
                                       "The further out, the bigger the fish. Past four hundred metres there is tuna.");
    if (at != state_.yard) return says("You sail for " + std::string(yard()->town) + ". Your catch goes ashore there.");
    if (now.boat == BoatPlace::Wrecked) return says("I heard about the boat. Boats can be mended. Say the word and we will bring her in.");
    if (now.fish > 0) return says("Is that all in your hold? Then let us get it ashore.");
    switch (said_++ % 4) {
        case 0: return says(state_.trips == 0 ? "Stop her out there, get the rod out and fill the hold. Then come back here." :
                                               std::to_string(state_.trips) + (state_.trips == 1 ? " trip" : " trips") + " for us so far.");
        case 1: return says("Past four hundred metres from land there is tuna. One takes six crates, and she holds eighty.");
        case 2: return says("Her tank is on us. We fill it when she is lying here.");
        default: return says(now.owner ? "Bring it in with your own boat and you keep seventy percent. We fill her tank and patch her up, too." :
                                         "Get a boat of your own one day. We pay an owner more.");
    }
}

std::string Company::serialise() const {
    std::ostringstream out;
    out << std::setprecision(9) << "FISHING_COMPANY 1\n";
    if (hired()) out << "yard=" << yard()->id << '\n';
    out << "rod=" << state_.rod << "\ntrips=" << state_.trips << "\ncrates=" << state_.crates << "\nearned=" << state_.earned << '\n';
    const auto& b = state_.boat;
    if (hired() && b.kept && finite(b)) {
        out << "boat=" << b.at.x << ' ' << b.at.y << ' ' << b.at.z << ' ' << b.yaw << ' ' << b.health << ' ' << b.engine << ' ' << b.fuel << '\n';
        if (!b.hold.empty()) {
            out << "hold=" << b.hold.size();
            for (const auto& fish : b.hold) out << ' ' << fishing::info(fish.species).item << ' ' << fish.kg;
            out << '\n';
        }
    }
    return out.str();
}

bool Company::parse(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line != "FISHING_COMPANY 1") return false;
    State read;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const auto key = line.substr(0, eq);
        std::istringstream value(line.substr(eq + 1));
        if (key == "yard") {
            std::string id;
            value >> id;
            if ((read.yard = yard_of(id)) < 0) return false;
        } else if (key == "rod") {
            if (!(value >> read.rod)) return false;
        } else if (key == "trips") {
            if (!(value >> read.trips) || read.trips < 0) return false;
        } else if (key == "crates") {
            if (!(value >> read.crates) || read.crates < 0) return false;
        } else if (key == "earned") {
            if (!(value >> read.earned) || read.earned < 0) return false;
        } else if (key == "boat") {
            auto& b = read.boat;
            if (!(value >> b.at.x >> b.at.y >> b.at.z >> b.yaw >> b.health >> b.engine >> b.fuel) || !finite(b)) return false;
            b.fuel = std::clamp(b.fuel, 0.0F, 1.0F);
            b.kept = true;
        } else if (key == "hold") {
            std::size_t count = 0;
            int room = fishing::hold_room(hull);
            if (!(value >> count) || count > static_cast<std::size_t>(room)) return false;
            for (std::size_t i = 0; i < count; ++i) {
                std::string item;
                fishing::Catch fish;
                if (!(value >> item >> fish.kg) || !fishing::species_of_item(item, fish.species)) return false;
                const auto& kind = fishing::info(fish.species);
                if (!std::isfinite(fish.kg) || fish.kg < kind.min_kg * .99F || fish.kg > kind.max_kg * 1.01F || (room -= fishing::hold_space(fish.species)) < 0) return false;
                read.boat.hold.push_back(fish);
            }
        }
    }
    state_ = std::move(read);
    return true;
}

} // namespace outland::game::fishing_company
