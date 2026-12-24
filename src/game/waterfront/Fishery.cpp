#include "outland/game/waterfront/Fishery.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace outland::game::waterfront {
using namespace fishing;
int price(const Catch& fish, int base) {
    const auto& spec=info(fish.species);
    const float quality=std::clamp((fish.kg-spec.min_kg)/(spec.max_kg-spec.min_kg),0.F,1.F);
    return static_cast<int>(std::lround(base*(.75F+.75F*quality)));
}

namespace {
int capacity(const std::vector<std::string>& cars, std::size_t index) {
    if (index>=cars.size()) return 0;
    const auto& line=cars[index];
    if (line.starts_with("boat_trawler ")) return hold_room(12.5F);
    if (line.starts_with("boat_dinghy ")) return hold_room(4.8F);
    if (line.starts_with("boat_rowing ")) return hold_room(4.F);
    return 0;
}
bool valid(const Catch& fish) {
    if (static_cast<std::size_t>(fish.species)>=species_count) return false;
    const auto& s=info(fish.species);
    return fish.kg>=s.min_kg && fish.kg<=s.max_kg;
}
}

bool write(std::ostream& out, const Fishery& state, const std::vector<std::string>& cars) {
    std::ostringstream rows;
    rows << std::setprecision(9);
    int count=0;
    for (const auto& [key,hold]:state.holds) {
        if (!key.starts_with('#') || hold.empty()) continue;
        std::size_t i=0;
        while (i<cars.size() && "#"+std::to_string(i)!=key) ++i;
        int room=capacity(cars,i);
        rows << i << ' ' << hold.size();
        for (const auto& fish:hold) {
            if (!valid(fish) || (room-=hold_space(fish.species))<0) return false;
            rows << ' ' << static_cast<int>(fish.species) << ' ' << fish.kg;
        }
        rows << '\n';
        ++count;
    }
    if (count || std::any_of(state.journal.count.begin(),state.journal.count.end(),[](int n){return n>0;}))
        out << "FISHERY " << std::quoted(state.journal.serialise()) << ' ' << count << '\n' << rows.str();
    return out.good();
}

bool read(std::istream& in, Fishery& state, const std::vector<std::string>& cars) {
    Fishery parsed;
    std::string text;
    std::size_t count;
    if (!(in>>std::quoted(text)>>count) || text.size()>1024 || !parsed.journal.parse(text) || count>cars.size()) return false;
    for (std::size_t n=0;n<count;++n) {
        std::size_t i,size;
        if (!(in>>i>>size) || !size || size>80) return false;
        int room=capacity(cars,i);
        auto& hold=parsed.holds["#"+std::to_string(i)];
        if (!room || !hold.empty()) return false;
        for (std::size_t k=0;k<size;++k) {
            int species;
            Catch fish;
            if (!(in>>species>>fish.kg) || species<0 || species>=static_cast<int>(species_count)) return false;
            fish.species=static_cast<Species>(species);
            if (!valid(fish) || (room-=hold_space(fish.species))<0) return false;
            hold.push_back(fish);
        }
    }
    state=std::move(parsed);
    return true;
}
}
