#include "outland/game/PlayUI.hpp"
#include "outland/game/inventory/LootSave.hpp"
#include "outland/game/shopping/Reserve.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
using namespace outland::game;

namespace {
bool down=false;
Vector2 point{};
int key=0;
}
extern "C" {
int __wrap_GetTouchPointCount() {return down ? 1 : 0;}
int __wrap_GetTouchPointId(int) {return 7;}
Vector2 __wrap_GetTouchPosition(int) {return point;}
bool __wrap_IsMouseButtonPressed(int) {return false;}
bool __wrap_IsKeyPressed(int k) {return key==k;}
}
int main() {
    inventory::ItemRegistry items;
    economy::Economy market;
    std::string error,root=OUTLAND_SOURCE_DIR;
    assert(items.load(root+"/assets/verda/survival/gameplay/items.tsv",root+"/assets/verda/survival/gameplay/loot_tables.tsv",error));
    assert(market.load(items,root+"/assets/verda/economy/offers.tsv",error));
    // (A gun shop: ammunition is Armilejo's, not the general store's.)
    life::Place place{"test_shop","test_shop",life::PlaceKind::Shop};
    place.model_id="gun_shop";
    market.build({place});
    const auto& shop=market.shops().front();
    assert(shop.kind=="guns");
    inventory::Inventory bag;
    assert(bag.capacity(items)==30);
    assert(bag.add(items,"water",999)==180);
    assert(bag.add(items,"bandage",1)==0);
    for(const char* id:{"rifle_ammo","smg_ammo","shotgun_shells","sniper_ammo","taser_cartridges","rockets","magnum_ammo","crossbow_bolts"})
        assert(bag.add(items,id,1)==1);
    assert(shopping::used(bag,items)==30);

    for(auto [w,h]:{std::pair{300,600},std::pair{590,720},std::pair{1050,590},std::pair{1280,400}}) {
        std::vector<Rectangle> boxes;
        for(int i=0;i<6;++i) boxes.push_back(PlayUI::shop_row(i,w,h));
        for(int i=0;i<18;++i) if(i!=3) boxes.push_back(PlayUI::shop_button(i,w,h));
        for(const auto& a:boxes) {
            assert(a.x>=0 && a.y>=0 && a.x+a.width<=w && a.y+a.height<=h);
            for(const auto& b:boxes) if(&a!=&b) assert(!CheckCollisionRecs(a,b));
        }
    }
    PlayUI ui;
    ui.opened();
    const auto read=[&](){return ui.shop_input(market,shop,1050,590,true,&items);};
    const auto tap=[&](int i){
        down=false;read();
        const auto r=PlayUI::shop_button(i,1050,590);
        point={r.x+r.width/2,r.y+r.height/2};down=true;
        return read();
    };
    assert(tap(12).changed);
    assert(tap(8).quantity==10);
    assert(tap(16).quantity==9 && tap(17).quantity==10);
    auto buy=tap(1);
    assert(buy.buy && buy.quantity==10 && !read().buy);
    const auto& offer=market.offers()[buy.offer];
    assert(offer.item=="pistol_ammo");
    economy::EconomyState wallet;
    const auto money=wallet.money;
    assert(market.trade(wallet,bag,items,shop,offer,buy.quantity,false).starts_with("Bought "));
    assert(wallet.money==money-10*offer.buy && bag.count(offer.item)==10 && shopping::used(bag,items)==30);
    assert(!market.trade(wallet,bag,items,shop,offer,11,true).starts_with("Sold "));
    assert(bag.count(offer.item)==10 && wallet.money==money-10*offer.buy);
    assert(market.trade(wallet,bag,items,shop,offer,10,true).starts_with("Sold "));
    assert(wallet.money==money-10*offer.buy+10*offer.sell);
    assert(tap(13).quantity==1);
    down=false;key=KEY_TAB;assert(read().changed);key=0;

    assert(bag.add(items,"pistol_ammo",9999)==56*60);
    assert(bag.add(items,"water",1)==0);
    inventory::LootSnapshot state,loaded;
    state.inventory=bag.state();
    const auto path=(std::filesystem::temp_directory_path()/("outland-shop-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".loot")).string();
    assert(inventory::LootSave::save(items,state,path,error));
    assert(inventory::LootSave::load(items,loaded,path,error));
    assert(loaded.inventory.stacks==state.inventory.stacks);
    std::filesystem::remove(path);
    state.inventory.stacks.push_back({"rifle_ammo",1});
    assert(!bag.restore(items,state.inventory));
    assert(bag.remove("water",6)==6 && bag.add(items,"backpack",1)==1);
    assert(bag.equip_container(items,"backpack"));
    const auto backpack=bag.state().stacks.size()-1;
    assert(bag.can_remove(items,backpack,1));
    assert(bag.add(items,"water",999)==72);
    assert(bag.capacity(items)==42 && shopping::used(bag,items)==42 && bag.add(items,"water",1)==0);
    assert(!bag.can_remove(items,backpack,1));
    state.inventory=bag.state();
    assert(inventory::LootSave::save(items,state,path,error));
    assert(inventory::LootSave::load(items,loaded,path,error));
    inventory::Inventory restored;
    assert(restored.restore(items,loaded.inventory) && restored.capacity(items)==42);
    assert(restored.state().stacks==bag.state().stacks && shopping::used(restored,items)==42);
    std::filesystem::remove(path);
}
