#pragma once
#include "outland/game/autos/AutoMenu.hpp"
#include "outland/game/autos/Autos.hpp"
#include "outland/world/WorldAsset.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::workshop {
using autos::MenuRow;
using Car=world::VehiclePlacementState;
inline constexpr char model[]="assets/workshop/mechanic_shop.glb";
inline bool replaces(const std::string& path){return path=="assets/verda/city/civic/mechanic_shop.glb";}
struct Package {
    const char* name;
    const char* purpose;
    int petrol,diesel,tyres,suspension,brakes,exhaust,spoiler;
};
inline constexpr Package packages[]{
    {"Verda Street","Quick starts and city braking",1,6,1,0,1,1,0},
    {"Roka Trail","Lift kit and all-terrain grip",9,11,2,3,1,0,0},
    {"Espera Sprint","Low stance and corner grip",10,7,0,1,2,1,1},
    {"Porto Circuit","Race power, wing and brakes",5,8,0,2,2,2,2},
    {"Factory reset","Return six performance parts to stock",0,0,1,0,0,0,0}
};
struct Order {
    autos::Mods mods;
    int price=0;
    std::vector<MenuRow> changes;
};
inline std::string kr(int amount){return amount?std::to_string(amount)+" kr":"Free";}
inline Order quote(autos::Mods m,bool rig,int index){
    Order q{m,0,{}};
    if(index<0 || index>=static_cast<int>(std::size(packages)) || !autos::valid(m)) return q;
    const auto& p=packages[index];
    auto set=[&](int& slot,int target,const auto& table){
        if(slot==target) return;
        auto& part=table[target];
        q.changes.push_back({part.name,std::string("Replaces ")+table[slot].name,kr(part.price),false});
        q.price+=part.price;
        slot=target;
    };
    set(q.mods.engine,rig?p.diesel:p.petrol,autos::engines);
    set(q.mods.tires,p.tyres,autos::tires);
    set(q.mods.suspension,p.suspension,autos::suspensions);
    set(q.mods.brakes,p.brakes,autos::brake_kits);
    set(q.mods.exhaust,p.exhaust,autos::exhausts);
    set(q.mods.spoiler,p.spoiler,autos::spoilers);
    return q;
}
inline std::string comparison(const autos::Mods& before,const autos::Mods& after){
    auto a=autos::tuning(before),b=autos::tuning(after);
    auto change=[](float x,float y){
        int n=static_cast<int>(std::round(100*(y/x-1)));
        return std::string(n>0?"+":"")+std::to_string(n)+"%";
    };
    return "Power "+change(a.power,b.power)+"   Grip "+change(a.grip,b.grip)+"   Brakes "+change(a.brakes,b.brakes);
}
inline std::vector<MenuRow> builds(const autos::Mods& m,bool rig){
    std::vector<MenuRow> rows;
    for(int i=0;i<static_cast<int>(std::size(packages));++i){
        auto q=quote(m,rig,i);
        bool on=q.changes.empty();
        rows.push_back({packages[i].name,packages[i].purpose,on?"Fitted":kr(q.price),!on,on});
    }
    return rows;
}
inline std::string condition(float v){return std::to_string(static_cast<int>(std::round(v)))+"%";}
inline float tyres(const Car& c){return *std::min_element(c.tires.begin(),c.tires.end());}
inline int cost(const Car& c,int choice){
    if(choice==0) return autos::repair_cost(c);
    float loss=0;
    if(choice==1) loss=100-c.health;
    if(choice==2) loss=100-c.engine;
    if(choice==3) for(float t:c.tires) loss+=(100-t)*.25F;
    return static_cast<int>(std::ceil(std::max(0.F,loss)*6));
}
inline void repair(Car& c,int choice){
    if(choice==0) autos::repair(c);
    if(choice==1) c.health=100;
    if(choice==2) c.engine=100;
    if(choice==3) c.tires={100,100,100,100};
}
inline std::vector<MenuRow> service(const Car& c){
    std::vector<MenuRow> rows;
    auto add=[&](const char* name,std::string detail){
        int fee=cost(c,static_cast<int>(rows.size()));
        rows.push_back({name,detail,fee?kr(fee):"OK",fee>0});
    };
    add("Full repair","Body, engine and all tyres");
    add("Bodywork","Condition "+condition(c.health));
    add("Engine repair","Condition "+condition(c.engine));
    add("Tyre service","Weakest tyre "+condition(tyres(c)));
    return rows;
}
inline constexpr int performance[]{2,3,4,5,7,8};
inline constexpr int styling[]{0,1,6,9,10,11,12};
}
