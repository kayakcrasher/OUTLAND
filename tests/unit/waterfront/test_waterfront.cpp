#include "outland/game/autos/Autos.hpp"
#include "outland/game/waterfront/Harbour.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <cmath>
#include "outland/game/waterfront/Fishery.hpp"
#include "outland/game/inventory/LootSave.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <sstream>

using namespace outland::game;

int main() {
    using namespace fishing;
    const auto model=waterfront::display_model("assets/verda/city/suda/trawler_green.glb");
    assert(model=="assets/waterfront/trawler_green.glb");
    assert(waterfront::display_model("assets/verda/elsewhere.glb")=="assets/verda/elsewhere.glb");
    for(int i=0;i<100;++i) {
        const auto at=waterfront::mooring(model,{100,0,2140},i*.1F);
        assert(std::abs(at.y+1.5F-outland::world::layout::sea_level)<.081F);
        const auto forward=waterfront::stroke(2,i*.1F),reverse=waterfront::stroke(-2,i*.1F);
        assert(forward.reach==-reverse.reach && forward.dip==reverse.dip);
    }
    std::vector<autos::OwnedCar> fleet{{"boat_trawler","first"},{"boat_trawler","second"}};
    const auto key=waterfront::key(fleet,"second");
    fleet[1].vehicle.clear();
    assert(waterfront::current(fleet,key).empty());
    fleet[1].vehicle="relaunched";
    assert(waterfront::current(fleet,key)=="relaunched");
    assert(waterfront::key(fleet,"relaunched")==key);
    Catch tuna{Species::Tinuso,125.25F};
    assert(waterfront::price(tuna,100)>waterfront::price({Species::Tinuso,20},100));
    assert(waterfront::price({Species::Tinuso,300},100)==150);

    inventory::LootSnapshot s,loaded;
    inventory::ItemRegistry registry;
    const auto path=(std::filesystem::temp_directory_path()/("waterfront-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".loot")).string();
    std::string error;
    assert(inventory::LootSave::save(registry,s,path,error));
    assert(inventory::LootSave::load(registry,loaded,path,error));
    assert(loaded.economy.fishery.holds.empty());
    fleet[1].stored="suda";
    s.economy.cars={autos::serialise(fleet[0]),autos::serialise(fleet[1])};
    auto& data=s.economy.fishery;
    data.journal.record(tuna);
    data.holds[key].push_back(tuna);
    data.holds["rental"].push_back(tuna);
    assert(inventory::LootSave::save(registry,s,path,error));
    data.holds[key].assign(14,tuna);
    assert(!inventory::LootSave::save(registry,s,path,error));
    assert(inventory::LootSave::load(registry,loaded,path,error));
    auto& restored=loaded.economy.fishery;
    assert(restored.journal.serialise()==data.journal.serialise());
    assert(restored.holds.size()==1 && restored.holds.at(key).size()==1);
    assert(restored.holds.at(key)[0].kg==tuna.kg);
    for (auto bad:{"1 1 1 999 5","1 1 1 0 -1","1 9 1 0 1","1 1 80 0"}) {
        std::istringstream input("\"0 0 0\" "+std::string(bad));
        assert(!waterfront::read(input,restored,s.economy.cars));
        assert(restored.holds.at(key).size()==1);
    }
    restored.holds.at(key).clear();
    assert(inventory::LootSave::save(registry,loaded,path,error));
    assert(inventory::LootSave::load(registry,s,path,error));
    assert(s.economy.fishery.holds.empty());
    std::filesystem::remove(path);
}
