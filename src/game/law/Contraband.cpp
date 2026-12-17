#include "outland/game/law/Contraband.hpp"

namespace outland::game::law {

bool Contraband::buy(const Deal& deal, int& cigarettes, std::int64_t& kroner) {
    if (deal.cigarettes > 0 && cigarettes < deal.cigarettes) return false;
    if (deal.kroner > 0 && kroner < deal.kroner) return false;
    cigarettes -= deal.cigarettes;
    kroner -= deal.kroner;
    switch (deal.goods) {
    case Goods::Cigarettes: cigarettes += deal.count; break;
    case Goods::Shank: shank += deal.count; break;
    case Goods::File: file += deal.count; break;
    case Goods::Painkillers: break;
    }
    return true;
}

Contraband::Found Contraband::shakedown(bool toss) {
    if (carrying()) {
        shank = file = 0;
        if (toss) stash_shank = stash_file = 0;
        return Found::OnYou;
    }
    if (toss && stashed()) {
        stash_shank = stash_file = 0;
        return Found::InCell;
    }
    return Found::Nothing;
}

} // namespace outland::game::law
