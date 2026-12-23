#pragma once
#include "outland/game/inventory/Inventory.hpp"
#include "outland/game/life/LifeTypes.hpp"
#ifdef OUTLAND_WATERFRONT
#include "outland/game/waterfront/Fishery.hpp"
#endif
#include <cstdint>
#include <functional>
namespace outland::game::economy {
struct Stock { std::string shop, offer; int quantity{0}; };
struct EconomyState {
    std::int64_t money{250}; // whole Verdan kronoj, never floating point currency
    float restock_remaining{600};
    std::vector<Stock> stock;
    std::vector<std::string> properties; // homes the player owns (economy::Penthouse::property_id)
    std::vector<std::string> wardrobe;   // looks and hats bought at Vestaĵejo Verda (game::wardrobe ids)
    std::string wearing, hat;            // what the player has on; empty: their own clothes, no hat
    std::vector<std::string> cars;       // cars the player bought (game::autos::OwnedCar, serialised)
#ifdef OUTLAND_WATERFRONT
    waterfront::Fishery fishery;
#endif
    std::string aquarium;                // Akvario de Suda Haveno's lost fish: found, carried, home (game::aquarium::Hunt, serialised)
};
bool valid_state(const EconomyState&);
struct Offer { std::string id, kind, item; int buy{0}, sell{0}, stock{0}; };
// door: where you're served from the pavement; inside: the counter's floor (an indoor shop's
// interior, else the door again), where you're served once you've walked in.
struct Shop { std::string id, name, kind; Vector3 door{}; Vector3 inside{}; };
// Whether a shop is its harbour's chandlery (rods, bait, cool boxes): the westernmost shop of the
// harbour's terraces. Its sign says so too (game::culture).
bool chandlery(const life::Place& shop, const std::vector<life::Place>& places);
class Economy {
public:
    bool load(const inventory::ItemRegistry&, const std::string& path, std::string& error);
    void build(const std::vector<life::Place>&);
    const std::vector<Shop>& shops() const { return shops_; }
    const std::vector<Offer>& offers() const { return offers_; }
    const Shop* nearest(Vector3 feet, const std::function<bool(Vector3)>& reachable={}) const;
    int stock(const EconomyState&, const Shop&, const Offer&) const;
    // All-or-nothing transfers: capacity, cash and stock are checked before changing either state.
    std::string trade(EconomyState&, inventory::Inventory&, const inventory::ItemRegistry&,
                      const Shop&, const Offer&, int quantity, bool selling) const;
    bool update(EconomyState&, float dt, bool paused) const;
private:
    std::vector<Offer> offers_; std::vector<Shop> shops_;
};
}
