#include "outland/game/economy/Penthouse.hpp"
#include "outland/game/economy/Economy.hpp"
#include "outland/game/inventory/LootSession.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include <algorithm>
#include <cassert>
#ifdef OUTLAND_DEV_TOOLS
#include "outland/creator/CreatorController.hpp"
#endif
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
using namespace outland;
using namespace outland::game;
int main() {
    namespace fs=std::filesystem;const fs::path root=OUTLAND_SOURCE_DIR;
    const auto dir=fs::temp_directory_path()/("outland-economy-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir/"maps");
    inventory::ItemRegistry items;economy::Economy economy;std::string error;
    assert(items.load((root/"assets/verda/survival/gameplay/items.tsv").string(),(root/"assets/verda/survival/gameplay/loot_tables.tsv").string(),error));
    assert(economy.load(items,(root/"assets/verda/economy/offers.tsv").string(),error));
    world::VerdaRegion region;assert(creator::CreatorMapIO::load(region,(root/"maps/verda_world.map").string()));
    const auto island=life::build_island(region,nullptr);assert(!island.residents.empty());
    economy.build(island.places);assert(!economy.shops().empty());
    {   // The five Armilejo gun shops on the island are "guns" shops named Armilejo (their door markers
        // take the gun shop building's id), not general stores.
        int guns=0;
        for(const auto& shop:economy.shops()) if(shop.kind=="guns") {assert(shop.name=="Armilejo");++guns;}
        assert(guns==5);
        // The three Freŝa supermarkets are "grocery" shops, with groceries on their shelves (and so is
        // Panejo, Kajstrato's bakery).
        int groceries=0;
        for(const auto& shop:economy.shops()) if(shop.name=="Freŝa") {assert(shop.kind=="grocery");++groceries;}
        assert(groceries==3);
        // Kajstrato (BUG-018): a mix, not a row of one shop. The chandlery and a general store, the two
        // pubs, and Market Street's Panejo (food), Librejo and Riparejo (hardware), each sold at once.
        std::map<std::string,std::string> kajstrato;
        for(const auto& shop:economy.shops()) if(shop.door.x>100 && shop.door.x<262 && shop.door.z>2095 && shop.door.z<2110) kajstrato[shop.name]=shop.kind;
        assert(kajstrato.size()==6);
        assert(kajstrato["Chandlery"]=="fishing" && kajstrato["General store"]=="general" && kajstrato["Pub"]=="pub");
        assert(kajstrato["Panejo"]=="grocery" && kajstrato["Librejo"]=="general" && kajstrato["Riparejo"]=="hardware");
        // A Meblejo (the furniture store) in the towns with more than one general store, and a general
        // store left in each of them.
        int meblejoj=0;
        for(const auto& shop:economy.shops()) if(shop.name=="Meblejo") {assert(shop.kind=="furniture");++meblejoj;}
        assert(meblejoj>=2);   // (Verda City's and Espera's, in 2026-12)
        // Suda Haveno's harbour: one chandlery on Kajstrato (rods, bait, cool boxes), the
        // Fiŝmerkato on the quay buying the catch.
        int chandleries=0,markets=0;
        for(const auto& shop:economy.shops()) {
            if(shop.kind=="fishing") {assert(shop.name=="Chandlery" && shop.door.z>2000);++chandleries;}
            if(shop.kind=="fishmarket") {assert(shop.name=="Fiŝmerkato");++markets;}
        }
        assert(chandleries==1 && markets==1);
        for(const auto& [kind,item]:std::vector<std::pair<const char*,const char*>>{{"fishing","fishing_rod"},{"fishing","bait"},{"fishmarket","fish_moruo"}})
            assert(std::any_of(economy.offers().begin(),economy.offers().end(),[&](const auto& o){return o.kind==kind && o.item==item;}));
        for(const char* item:{"milk","ready_meal","canned_food","water"})
            assert(std::any_of(economy.offers().begin(),economy.offers().end(),[&](const auto& o){return o.kind=="grocery" && o.item==item;}));
    }
    const economy::Shop* general=nullptr;
    for(const auto& shop:economy.shops()) if(shop.kind=="general") {general=&shop;break;}
    assert(general);assert(economy.nearest(general->door));
    assert(!economy.nearest(general->door,[](Vector3){return false;}));
    assert(!economy.nearest({10000,0,10000}));
    auto offer=[&](const std::string& id)->const economy::Offer& {
        for(const auto& o:economy.offers()) if(o.id==id) return o;
        assert(false);return economy.offers().front();
    };
    // Every item is sold in some shop: the general store keeps to everyday things, the rest is sold
    // where it belongs (guns, ammunition, grenades, armour and sights at Armilejo, furniture at the
    // Meblejo, medicines at the clinic).
    for(const auto& item:items.items()) {
        bool sold=false;
        for(const auto& o:economy.offers()) if(o.item==item.id) sold=true;
        assert(sold);
    }
    for(const auto& o:economy.offers()) {
        if(o.kind!="general") continue;
        const auto* item=items.find(o.item);
        assert(item && item->category!=inventory::ItemCategory::Weapon && item->category!=inventory::ItemCategory::Ammo);
        for(const char* not_here:{"frag_grenade","vest_light","vest_heavy","red_dot_sight","scope_2x","scope_4x","antibiotics","antiseptic","wood_chair","wood_table"})
            assert(o.item!=not_here);
        assert(!o.item.starts_with("interior_"));
    }
    const economy::Shop* armilejo=nullptr;const economy::Shop* meblejo=nullptr;
    for(const auto& shop:economy.shops()) {if(shop.kind=="guns" && !armilejo) armilejo=&shop;if(shop.kind=="furniture" && !meblejo) meblejo=&shop;}
    assert(armilejo && meblejo);
    const auto& water=offer("general_water");
    assert(inventory::pickup_unit_scale({{0,0,0},{2,0,3}})==1.0F/3); // flat carpet
    assert(inventory::pickup_unit_scale({{0,0,0},{1,2,1}})==.5F); // standing furniture
    assert(inventory::pickup_unit_scale({{0,0,0},{.48F,.05F,.74F}})==1/.74F); // a vest lying flat keeps its size
    assert(inventory::pickup_unit_scale({{0,0,0},{0,0,0}})==0);
    assert(inventory::pickup_unit_scale({{0,0,0},{1,std::numeric_limits<float>::quiet_NaN(),1}})==0);
    inventory::Inventory bag;economy::EconomyState state;
    assert(economy.trade(state,bag,items,*general,water,6,false).starts_with("Bought"));
    assert(state.money==202 && bag.count("water")==6 && economy.stock(state,*general,water)==24);
    assert(economy.trade(state,bag,items,*general,water,2,true).starts_with("Sold"));
    assert(state.money==208 && bag.count("water")==4 && economy.stock(state,*general,water)==26);
    const auto before=state;const auto stacks=bag.state().stacks;
    assert(!economy.trade(state,bag,items,*general,water,999,false).starts_with("Bought"));
    assert(!economy.trade(state,bag,items,*general,water,5,true).starts_with("Sold"));
    assert(!economy.trade(state,bag,items,*general,water,-1,false).starts_with("Bought"));
    {   // Frag grenades are sold over Armilejo's counter and land in the bag.
        auto wallet=state;inventory::Inventory nades;
        const auto& grenade=offer("guns_frag_grenade");
        assert(grenade.item=="frag_grenade" && grenade.buy>grenade.sell*2-1);
        assert(economy.trade(wallet,nades,items,*armilejo,grenade,2,false).starts_with("Bought"));
        assert(nades.count("frag_grenade")==2 && wallet.money==state.money-grenade.buy*2);
    }
    {   // Armilejo, the gun shops, sell every gun in the game, ammunition for each, grenades and vests.
        for(const auto& item:items.items()) {
            if(item.category!=inventory::ItemCategory::Weapon) continue;
            const bool sold=std::any_of(economy.offers().begin(),economy.offers().end(),[&](const auto& o){return o.kind=="guns" && o.item==item.id;});
            assert(sold);
            if(const auto* ammo=items.ammo_for(item))
                assert(std::any_of(economy.offers().begin(),economy.offers().end(),[&](const auto& o){return o.kind=="guns" && o.item==ammo->id;}));
        }
        for(const char* extra:{"frag_grenade","vest_light","vest_heavy","armo_plush","armo_shirt"})
            assert(std::any_of(economy.offers().begin(),economy.offers().end(),[&](const auto& o){return o.kind=="guns" && o.item==extra;}));
    }
    {   // Red dots and scopes (the guns' attachments) are sold at Armilejo; a 4x costs more than a red dot.
        // Not over a general store's counter.
        auto wallet=state;inventory::Inventory optics;
        const auto& dot=offer("guns_red_dot_sight");const auto& four=offer("guns_scope_4x");
        assert(offer("guns_scope_2x").item=="scope_2x" && four.buy>dot.buy);
        assert(economy.trade(wallet,optics,items,*general,dot,1,false)=="Invalid trade");
        assert(economy.trade(wallet,optics,items,*armilejo,dot,1,false).starts_with("Bought"));
        assert(optics.count("red_dot_sight")==1 && wallet.money==state.money-dot.buy);
    }
    auto forged=water;forged.buy=1;assert(economy.trade(state,bag,items,*general,forged,1,false)=="Invalid trade");
    assert(state.money==before.money && bag.state().stacks==stacks && economy.stock(state,*general,water)==26);
    inventory::Inventory full;assert(full.add(items,"battery",999)>0);
    assert(economy.trade(state,full,items,*general,water,1,false)=="Bag full or weapon already owned");
    assert(state.money==before.money);
    state.money=10000;assert(economy.trade(state,bag,items,*general,water,26,false).starts_with("Bought"));
    assert(economy.stock(state,*general,water)==0);
    const auto empty_cash=state.money;
    assert(!economy.trade(state,bag,items,*general,water,1,false).starts_with("Bought"));assert(state.money==empty_cash);
    state.restock_remaining=.1F;assert(!economy.update(state,.2F,true));assert(economy.stock(state,*general,water)==0);
    assert(!economy.update(state,std::numeric_limits<float>::quiet_NaN(),false));
    assert(economy.update(state,.2F,false) && economy.stock(state,*general,water)==water.stock);
    bag.clear();state={};
    assert(economy.trade(state,bag,items,*meblejo,offer("furniture_wood_chair"),1,false).starts_with("Bought"));
    assert(bag.count("wood_chair")==1 && fs::exists(root/items.find("wood_chair")->model));
    assert(economy.trade(state,bag,items,*general,offer("general_backpack"),1,false).starts_with("Bought"));
    assert(bag.equip_container(items,"backpack"));bag.add(items,"battery",999);
    assert(!economy.trade(state,bag,items,*general,offer("general_backpack"),1,true).starts_with("Sold"));
    // Wallet + stock + bag + dropped furniture round-trip in one atomic profile.
    combat::WeaponSystem weapons;inventory::LootSession session(items);
    const auto map=(dir/"maps/creator.map").string();session.start(GameMode::Explore,map,weapons);
    assert(session.economy().money==250);
    assert(session.trade(economy,*general,water,1,false,weapons).starts_with("Bought"));
    assert(session.trade(economy,*meblejo,offer("furniture_wood_table"),1,false,weapons).starts_with("Bought"));
    std::size_t table=0;while(session.inventory().state().stacks[table].item!="wood_table") ++table;
    assert(session.drop(table,true,{0,0,8},weapons).starts_with("Dropped"));
    assert(session.save(weapons));const auto saved=session.snapshot(weapons);
    inventory::LootSession restored(items);combat::WeaponSystem restored_weapons;
    restored.start(GameMode::Explore,map,restored_weapons);
    assert(restored.economy().money==saved.economy.money && restored.inventory().state().stacks==saved.inventory.stacks);
    assert(restored.world().state().pickups.size()==1 && restored.world().state().pickups.front().item=="wood_table");
    assert(economy.stock(restored.economy(),*general,water)==water.stock-1);
    // Loaded magazines cannot be sold away or converted into free money.
    const auto cash=restored.economy().money;
    assert(!restored.trade(economy,*armilejo,offer("guns_pistol"),1,true,restored_weapons).starts_with("Sold"));
    assert(restored.economy().money==cash && restored.inventory().count("pistol")==1);
    restored_weapons.set_loaded(combat::WeaponId::Pistol,0);
    assert(restored.trade(economy,*armilejo,offer("guns_pistol"),1,true,restored_weapons).starts_with("Sold"));
    assert(!restored_weapons.available());
    restored.economy().money=1000;
    assert(restored.trade(economy,*armilejo,offer("guns_hunting_rifle"),1,false,restored_weapons).starts_with("Bought"));
    assert(restored_weapons.selected()==combat::WeaponId::Rifle && restored_weapons.ammo().loaded==0);
    // Legacy V1 profile is accepted and upgraded exactly once, including starter grant.
    const auto legacy=(dir/"legacy.loot").string();
    std::ofstream(legacy)<<"OUTLAND_LOOT 1 3\nBAG \"\" 0 0 0\nWEAPONS 1 0 0\nNEXT 1\nEND\n";
    inventory::LootSnapshot snapshot;snapshot.mode=GameMode::Explore;
    assert(inventory::LootSave::load(items,snapshot,legacy,error) && snapshot.economy.money==250);
    snapshot.economy.money=0;assert(inventory::LootSave::save(items,snapshot,legacy,error));
    assert(inventory::LootSave::load(items,snapshot,legacy,error) && snapshot.economy.money==0);
    auto invalid=snapshot;invalid.economy.money=-1;assert(!inventory::LootSave::save(items,invalid,legacy,error));
    {
        // The Stela Turo penthouse: too dear at first, bought once, kept in the profile.
        economy::EconomyState wallet;wallet.money=economy::Penthouse::price-1;
        assert(economy::Penthouse::buy(wallet).find("costs")!=std::string::npos && !economy::Penthouse::owned(wallet) && wallet.money==economy::Penthouse::price-1);
        wallet.money=economy::Penthouse::price+10;
        assert(economy::Penthouse::buy(wallet).starts_with("Bought") && economy::Penthouse::owned(wallet) && wallet.money==10);
        assert(economy::Penthouse::buy(wallet).find("already")!=std::string::npos && wallet.money==10);
        auto home=snapshot;home.economy.money=10;home.economy.properties={economy::Penthouse::property_id};
        assert(inventory::LootSave::save(items,home,legacy,error));
        inventory::LootSnapshot back;back.mode=home.mode;
        assert(inventory::LootSave::load(items,back,legacy,error) && economy::Penthouse::owned(back.economy) && back.economy.money==10);
        auto twice=home;twice.economy.properties.push_back(economy::Penthouse::property_id);
        assert(!inventory::LootSave::save(items,twice,legacy,error));
        home.economy.properties.clear();home.economy.money=0;assert(inventory::LootSave::save(items,home,legacy,error));
    }
    {
        // Clothes from Vestaĵejo Verda are kept: what you own, what you have on, your hat.
        auto dressed=snapshot;
        dressed.economy.wardrobe={"look_character_07","hat_cowboy"};dressed.economy.wearing="look_character_07";dressed.economy.hat="hat_cowboy";
        assert(inventory::LootSave::save(items,dressed,legacy,error));
        inventory::LootSnapshot back;back.mode=dressed.mode;
        assert(inventory::LootSave::load(items,back,legacy,error) && back.economy.wardrobe==dressed.economy.wardrobe &&
               back.economy.wearing=="look_character_07" && back.economy.hat=="hat_cowboy");
        auto stray=dressed;stray.economy.wearing="look_character_09";   // on, but never bought
        assert(!inventory::LootSave::save(items,stray,legacy,error));
        auto twice=dressed;twice.economy.wardrobe.push_back("hat_cowboy");
        assert(!inventory::LootSave::save(items,twice,legacy,error));
        assert(inventory::LootSave::save(items,snapshot,legacy,error));
    }
    invalid=snapshot;invalid.economy.stock={{"s","o",1},{"s","o",1}};assert(!inventory::LootSave::save(items,invalid,legacy,error));
    assert(inventory::LootSave::load(items,snapshot,legacy,error) && snapshot.economy.money==0);
    std::ofstream(dir/"bad.tsv")<<"bad\n";const auto count=economy.offers().size();
    assert(!economy.load(items,(dir/"bad.tsv").string(),error) && economy.offers().size()==count);
#ifdef OUTLAND_DEV_TOOLS
    creator::CreatorController creator;
    assert(creator.registry().find("economy_wood_chair"));
    world::WorldAsset furniture;
    furniture.id="economy_furniture_test";furniture.model_path=items.find("wood_chair")->model;
    furniture.position={12,0,14};furniture.size={.45F,.95F,.45F};
    assert(region.place_world_asset(furniture));
    assert(creator::CreatorMapIO::save(region,(dir/"furniture.map").string()));
    world::VerdaRegion placed;assert(creator::CreatorMapIO::load(placed,(dir/"furniture.map").string()));
    bool found=false;
    for(const auto& town:placed.settlements()) for(const auto& a:town.assets) if(a.id==furniture.id) {found=true;assert(a.model_path==furniture.model_path);}
    assert(found);
#endif
    fs::remove_all(dir);
    std::cout<<"Economy: authored stores, supplies/furniture, exact prices, buy/sell, stock, capacity, restock, atomic profile and V1 migration passed\n";
}
