#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include <cctype>
#include "outland/game/economy/Economy.hpp"
#include <map>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <set>
namespace outland::game::economy {
bool valid_state(const EconomyState& s) {
    if(s.money<0 || s.money>1000000000 || !std::isfinite(s.restock_remaining) || s.restock_remaining<0 || s.restock_remaining>600 || s.stock.size()>4096) return false;
    std::set<std::pair<std::string,std::string>> keys;
    for(const auto& v:s.stock) if(v.shop.empty() || v.offer.empty() || v.quantity<0 || v.quantity>99999 ||
        !inventory::valid_text(v.shop) || !inventory::valid_text(v.offer) || !keys.emplace(v.shop,v.offer).second) return false;
    std::set<std::string> owned;
    if(s.properties.size()>64) return false;
    if(s.aquarium.size()>256 || (!s.aquarium.empty() && !inventory::valid_text(s.aquarium))) return false;
    for(const auto& p:s.properties) if(p.empty() || !inventory::valid_text(p) || !owned.insert(p).second) return false;
    std::set<std::string> clothes;
    if(s.cars.size()>40) return false;   // (autos::max_owned out in the world + autos::max_stored kept in storage + towing::max_trailers, and room)
    for(const auto& c:s.cars) if(c.empty() || c.size()>200 || !inventory::valid_text(c)) return false;
    if(s.wardrobe.size()>256) return false;
    for(const auto& c:s.wardrobe) if(c.empty() || c.size()>100 || !inventory::valid_text(c) || !clothes.insert(c).second) return false;
    for(const auto* on:{&s.wearing,&s.hat}) if(!on->empty() && (on->size()>100 || !inventory::valid_text(*on) || !clothes.contains(*on))) return false;
    return true;
}
bool Economy::load(const inventory::ItemRegistry& items, const std::string& path, std::string& error) {
    std::ifstream in(path); std::string line; std::vector<Offer> parsed; std::set<std::string> ids;
    error.clear();
    if(!std::getline(in,line) || line!="id\tkind\titem\tbuy\tsell\tstock") {error="Invalid shop catalog header";return false;}
    while(std::getline(in,line)) {
        if(line.empty() || line[0]=='#') continue;
        std::istringstream row(line); Offer o; std::string extra;
        if(!std::getline(row,o.id,'\t') || !std::getline(row,o.kind,'\t') || !std::getline(row,o.item,'\t') ||
           !(row>>o.buy>>o.sell>>o.stock) || (row>>extra) || !items.find(o.item) || !ids.insert(o.id).second ||
           o.id.empty() || o.id.size()>100 || !inventory::valid_text(o.id) ||
           (o.kind!="general" && o.kind!="medical" && o.kind!="hardware" && o.kind!="furniture" && o.kind!="pub" && o.kind!="guns" && o.kind!="grocery" &&
            o.kind!="fishing" && o.kind!="fishmarket") ||
           o.buy<1 || o.buy>1000000 || o.sell<0 || o.sell>o.buy/2 || o.stock<1 || o.stock>99999 || parsed.size()>=1024) {
            error="Invalid shop offer: "+o.id;return false;
        }
        if(std::any_of(parsed.begin(),parsed.end(),[&](const Offer& v){return v.kind==o.kind && v.item==o.item;})) {error="Duplicate shop item";return false;}
        parsed.push_back(std::move(o));
    }
    if(in.bad() || parsed.empty()) {error="Empty shop catalog";return false;}
    offers_=std::move(parsed);return true;
}
// Kajstrato's first shop off the harbour ramp (the west end of Suda Haveno's quay) sells the tackle
// (docs/fishing.md). Each harbour has its own: the shop with no other of its terraces to the west.
bool chandlery(const life::Place& shop,const std::vector<life::Place>& places) {
    const auto terrace=[](const life::Place& p) {return p.kind==life::PlaceKind::Shop && p.model_id.find("harbour_row")!=std::string::npos;};
    return terrace(shop) && std::none_of(places.begin(),places.end(),[&](const life::Place& o) {
        return &o!=&shop && terrace(o) && std::hypot(o.door.x-shop.door.x,o.door.z-shop.door.z)<800 &&
               (o.door.x<shop.door.x || (o.door.x==shop.door.x && &o<&shop));});
}
void Economy::build(const std::vector<life::Place>& places) {
    shops_.clear();
    std::map<int,std::vector<std::size_t>> general_in;   // each town's general stores (for the Meblejo)
    for(const auto& place:places) {
        std::string kind;
        switch(place.kind) {
        case life::PlaceKind::Shop:
        {
            const auto is=[&](const char* word) {
                return place.building_id.find(word)!=std::string::npos || place.model_id.find(word)!=std::string::npos;
            };
            kind=is("gun_shop") ? "guns" : is("supermarket") ? "grocery" : is("furniture") ? "furniture" : is("hardware") ? "hardware" :
                 is("fish_market") ? "fishmarket" :
                 // Market Street (Codex's assets/arcade/): the bakery sells food, the repair shop hardware.
                 is("arcade_row_bakery") ? "grocery" : is("arcade_row_repair") ? "hardware" : "general";
        }
            break;
        case life::PlaceKind::Clinic: kind="medical";break;
        case life::PlaceKind::Garage: kind="hardware";break;
        case life::PlaceKind::Pub: kind="pub";break;
        default:continue;
        }
        if(shops_.size()>=256) break;
        std::string name=kind=="guns" ? std::string("Armilejo") : kind=="grocery" ? std::string("Freŝa") : kind=="pub" ? std::string(place.building_id.find("pizzeria")!=std::string::npos || place.model_id.find("pizzeria")!=std::string::npos ? "Picolando" : "Pub") : kind=="fishmarket" ? std::string("Fiŝmerkato") : kind+" store";
        name[0]=static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));   // "General store"
        // Market Street's shops by the sign over their windows (PANEJO, LIBROJ, RIPARO).
        if(place.model_id.find("arcade_row_bakery")!=std::string::npos) name="Panejo";
        else if(place.model_id.find("arcade_row_books")!=std::string::npos) name="Librejo";
        else if(place.model_id.find("arcade_row_repair")!=std::string::npos) name="Riparejo";
#ifdef OUTLAND_REPAIRS
        if(place.id=="strando_tackle") {kind="fishing";name="Fiŝkaptado";}
#endif
#ifdef OUTLAND_FORA_HAVENO
        if(place.building_id==world::fora_haveno::shed_post) name="Boat repair shop";
#endif
        shops_.push_back({place.id,name,kind,place.door,place.indoor ? place.interior : place.door});
        if(kind=="general" && chandlery(place,places)) {shops_.back().kind="fishing";shops_.back().name="Chandlery";}
        else if(kind=="general" && name=="General store" && place.model_id.find("harbour_row")==std::string::npos)
            general_in[place.settlement].push_back(shops_.size()-1);   // (not Librejo, nor a harbour terrace's)
    }
    // The Meblejo: in every town with more than one general store, the first of them (by its id,
    // so the same one in every game) sells the furniture. General stores keep to everyday things
    // (assets/verda/economy/offers.tsv); there was no furniture store on the island before.
    for(auto& [town,stores]:general_in) {
        if(stores.size()<2) continue;
        auto& meblejo=shops_[*std::min_element(stores.begin(),stores.end(),[&](std::size_t a,std::size_t b){return shops_[a].id<shops_[b].id;})];
        meblejo.kind="furniture";meblejo.name="Meblejo";
    }
}
const Shop* Economy::nearest(Vector3 feet, const std::function<bool(Vector3)>& reachable) const {
    const Shop* best=nullptr;float distance=3.5F*3.5F;
    // At the door, or inside at the counter.
    for(const auto& shop:shops_) for(const Vector3 at:{shop.door,shop.inside}) {
        const float d=(feet.x-at.x)*(feet.x-at.x)+(feet.y-at.y)*(feet.y-at.y)+(feet.z-at.z)*(feet.z-at.z);
        if(d<distance && (!reachable || reachable(at))) {distance=d;best=&shop;}
    }
    return best;
}
int Economy::stock(const EconomyState& state, const Shop& shop, const Offer& offer) const {
    const auto at=std::find_if(state.stock.begin(),state.stock.end(),[&](const Stock& s){return s.shop==shop.id && s.offer==offer.id;});
    return at==state.stock.end() ? offer.stock : at->quantity;
}
std::string Economy::trade(EconomyState& state, inventory::Inventory& bag, const inventory::ItemRegistry& items,
                          const Shop& shop, const Offer& offer, int qty, bool selling) const {
    if(!valid_state(state) || qty<1 || qty>999 || offer.kind!=shop.kind ||
        std::none_of(shops_.begin(),shops_.end(),[&](const Shop& s){return s.id==shop.id && s.kind==shop.kind;}) ||
        std::none_of(offers_.begin(),offers_.end(),[&](const Offer& o){return o.id==offer.id && o.item==offer.item && o.buy==offer.buy && o.sell==offer.sell && o.stock==offer.stock && o.kind==offer.kind;})) return "Invalid trade";
    inventory::Inventory next=bag;
    const auto price=static_cast<std::int64_t>(selling ? offer.sell : offer.buy)*qty;
    const int available=stock(state,shop,offer);
    if(selling) {
        if(offer.sell==0) return "This store does not buy that item";
        if(state.money>1000000000-price) return "Wallet limit reached";
        if(bag.count(offer.item)<qty) return "You do not carry enough";
        int remaining=qty;
        for(std::size_t i=0;i<bag.state().stacks.size() && remaining>0;++i) if(bag.state().stacks[i].item==offer.item) {
            const int take=std::min(remaining,bag.state().stacks[i].quantity);
            if(!bag.can_remove(items,i,take)) return "Unequip or empty your container first";
            remaining-=take;
        }
        next.remove(offer.item,qty);
        if(next.count(offer.item)==0 && items.find(offer.item)->action==inventory::ItemAction::Light) next.effects().light=false;
    } else {
        if(state.money<price) return "Not enough kronoj";
        if(available<qty) return "Out of stock - stores restock every 10 minutes";
        if(next.add(items,offer.item,qty)!=qty) return "Bag full or weapon already owned";
    }
    // Validate removal of equipped containers and all other inventory invariants too.
    inventory::Inventory checked;
    if(!checked.restore(items,next.state())) return "Cannot carry the resulting inventory";
    auto at=std::find_if(state.stock.begin(),state.stock.end(),[&](const Stock& s){return s.shop==shop.id && s.offer==offer.id;});
    if(at==state.stock.end()) {
        if(state.stock.size()>=4096) return "Store ledger full";
        state.stock.push_back({shop.id,offer.id,available});at=std::prev(state.stock.end());
    }
    at->quantity=selling ? std::min(offer.stock,available+qty) : available-qty;
    state.money+=selling ? price : -price;bag=std::move(checked);
    return std::string(selling ? "Sold " : "Bought ")+items.find(offer.item)->name+" x"+std::to_string(qty);
}
bool Economy::update(EconomyState& s, float dt, bool paused) const {
    if(paused || !std::isfinite(dt) || dt<=0) return false;
    s.restock_remaining=std::max(0.0F,s.restock_remaining-std::min(dt,.25F));
    if(s.restock_remaining>0) return false;
    s.stock.clear();s.restock_remaining=600;return true;
}
}
