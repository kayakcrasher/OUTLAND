#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Tracks.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/game/fora_haveno/Families.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/life/WalkingMan.hpp"
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/MountainRoad.hpp"
#include "outland/world/Picolando.hpp"
#include "outland/world/SovagejoCounty.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace outland::game::life {
namespace {
enum class Identity { Capital, Rural, Port, Residential, Industrial, Generic };
Identity identity(const std::string& id) {
    if(id=="capital_verda") return Identity::Capital;
    if(id=="village_espera") return Identity::Rural;
    if(id=="port_luma") return Identity::Port;
    if(id=="south_haven") return Identity::Residential;
    if(id=="west_roka") return Identity::Industrial;
    return Identity::Generic;
}
struct Random {
    std::uint64_t state;
    std::uint64_t next() {state^=state<<13;state^=state>>7;state^=state<<17;return state;}
    float unit() {return static_cast<float>(next()%100000)/100000.0F;}
    int range(int low,int high) {return low+static_cast<int>(next()%static_cast<std::uint64_t>(high-low+1));}
    bool chance(float p) {return unit()<p;}
};
// The Esperantists of Verda descend from the Slavic and English-speaking staff of a forgotten Cold
// War station (docs/verda-lore.md): Esperantised first names, Slavic and English family names, and
// a few island-made ones.
constexpr const char* male_names[]{"Ivan","Petro","Marko","Janko","Tomaso","Paŭlo","Luko","Stefano","Andreo","Mikaelo",
    "Jozefo","Karlo","Davido","Viktoro","Johano","Georgo","Edvardo","Vilhelmo","Arturo","Henriko","Bogdan","Oskaro","Rikardo","Teodoro"};
constexpr const char* female_names[]{"Ana","Maria","Klara","Elena","Sonja","Lidia","Ludmila","Marta","Eva","Helena","Kata",
    "Vera","Irena","Julia","Nadia","Olga","Margareta","Svetlana","Tereza","Zofia","Agata","Elizabeta","Dora","Ketlin"};
constexpr const char* family_names[]{"Novak","Horvat","Kovač","Walker","Petrov","Babić","Smith","Fletcher","Cooper","Varga",
    "Dobra","Stelo","Wright","Kardo","Lindo","Verdano","Ružić","Baker","Morgan","Harris","Kowalski","Ostrova","Lazar","Hughes"};
template<class T,std::size_t N> const T& pick(const T (&values)[N],Random& random) {return values[random.next()%N];}

float flat_distance(Vector3 a,Vector3 b) {const float x=a.x-b.x,z=a.z-b.z;return std::sqrt(x*x+z*z);}
bool contains(const std::string& text,const char* word) {return text.find(word)!=std::string::npos;}

int nearest(const Island& island,Vector3 from,PlaceKind kind,int prefer_settlement=-1) {
    int best=-1;float best_score=std::numeric_limits<float>::max();
    for(std::size_t i=0;i<island.places.size();++i) {
        const auto& place=island.places[i];
        if(place.kind!=kind) continue;
        // Slight preference for one's own town keeps people local when a choice is close.
        const float score=flat_distance(from,place.door)*(place.settlement==prefer_settlement ? .6F : 1.0F);
        if(score<best_score) {best_score=score;best=static_cast<int>(i);}
    }
    return best;
}

Occupation occupation_for(PlaceKind kind) {
    switch(kind) {
        case PlaceKind::Garage:return Occupation::Mechanic;case PlaceKind::Industrial:return Occupation::FactoryWorker;
        case PlaceKind::Dock:return Occupation::Dockworker;case PlaceKind::Shop:return Occupation::Shopkeeper;
        case PlaceKind::Pub:return Occupation::Publican;case PlaceKind::Church:return Occupation::Pastor;
        case PlaceKind::Police:return Occupation::PoliceOfficer;case PlaceKind::Clinic:return Occupation::Doctor;
        case PlaceKind::Office:return Occupation::Clerk;case PlaceKind::Farm:return Occupation::Farmer;
        default:return Occupation::Unemployed;
    }
}
int job_capacity(PlaceKind kind) {
    switch(kind) {
        case PlaceKind::Garage:return 3;case PlaceKind::Industrial:return 6;case PlaceKind::Dock:return 8;
        case PlaceKind::Shop:return 2;case PlaceKind::Pub:return 2;case PlaceKind::Church:return 1;
        case PlaceKind::Police:return 6;case PlaceKind::Clinic:return 3;case PlaceKind::Office:return 4;
        case PlaceKind::Farm:return 6;default:return 0;
    }
}
int priority(Occupation occupation) {
    switch(occupation) {
        case Occupation::Pastor:return 0;case Occupation::PoliceOfficer:return 1;case Occupation::Publican:return 2;
        case Occupation::Shopkeeper:return 3;case Occupation::Doctor:return 4;case Occupation::Mechanic:return 5;
        default:return 6;
    }
}
bool keyword_kind(const std::string& id,PlaceKind& kind) {
    struct Rule {const char* word;PlaceKind kind;};
    static constexpr Rule rules[]{{"church",PlaceKind::Church},{"chapel",PlaceKind::Church},{"pub",PlaceKind::Pub},
        {"police",PlaceKind::Police},{"clinic",PlaceKind::Clinic},{"hall",PlaceKind::Office},{"dock",PlaceKind::Dock},
        {"garage",PlaceKind::Garage},{"shop",PlaceKind::Shop},{"factory",PlaceKind::Industrial},{"home",PlaceKind::Home}};
    for(const auto& rule:rules) if(contains(id,rule.word)) {kind=rule.kind;return true;}
    return false;
}

PlaceKind kind_of(world::BuildingPurpose purpose) {
    switch(purpose) {
        case world::BuildingPurpose::Shop:return PlaceKind::Shop;
        case world::BuildingPurpose::Pub:return PlaceKind::Pub;
        case world::BuildingPurpose::Church:return PlaceKind::Church;
        case world::BuildingPurpose::Police:return PlaceKind::Police;
        case world::BuildingPurpose::Clinic:return PlaceKind::Clinic;
        case world::BuildingPurpose::Office:return PlaceKind::Office;
        case world::BuildingPurpose::Garage:return PlaceKind::Garage;
        case world::BuildingPurpose::Industrial:return PlaceKind::Industrial;
        case world::BuildingPurpose::Dock:return PlaceKind::Dock;
        case world::BuildingPurpose::Farm:return PlaceKind::Farm;
        default:return PlaceKind::Home;
    }
}
std::size_t nearest_town(const std::vector<world::Settlement>& settlements,Vector3 position) {
    // Up Sovaĝa Monto's road (its pullouts, Supra Sovaĝejo): Sovaĝejo's, however far from its middle.
    // ...and its country round about, Fajrejo too (world::county).
    if(world::terrain::TerrainHeight::coastal_layout() && (world::mountain::near(position.x,position.z,40) || world::county::near(position.x,position.z,25)))
        for(std::size_t t=0;t<settlements.size();++t) if(settlements[t].id=="ferarbaro_sovagejo") return t;
#ifdef OUTLAND_FORA_HAVENO
    // The far harbour's own, though its road is the highlands' (world::fora_haveno).
    if(world::terrain::TerrainHeight::coastal_layout() && world::fora_haveno::near(position.x,position.z,8))
        for(std::size_t t=0;t<settlements.size();++t) if(settlements[t].id==world::fora_haveno::id) return t;
#endif
#ifdef OUTLAND_HIGHLANDS
    // ...and the highlands past them (world::highlands).
    if(world::terrain::TerrainHeight::coastal_layout() && world::highlands::near(position.x,position.z,25))
        for(std::size_t t=0;t<settlements.size();++t) if(settlements[t].id=="ferarbaro_sovagejo") return t;
#endif
    std::size_t home_town=0;float best=std::numeric_limits<float>::max();
    for(std::size_t t=0;t<settlements.size();++t) {
        const float d=flat_distance(position,settlements[t].center);
        if(settlements[t].id.starts_with("ranch_") && d>160) continue; // a ranch has only its own buildings
        if(d<best) {best=d;home_town=t;}
    }
    return home_town;
}

void build_places(Island& island,const world::VerdaRegion& region) {
    const auto& settlements=region.settlements();
    for(std::size_t s=0;s<settlements.size();++s) {
        const auto& town=settlements[s];
        island.settlement_names.push_back(town.name.empty() ? town.id : town.name);
        island.settlement_ids.push_back(town.id);
        island.settlement_centers.push_back(town.center);
        const auto who=identity(town.id);
        const std::size_t first=island.places.size();
        std::vector<bool> named;
        for(const auto& building:town.buildings) {
            if(!std::isfinite(building.position.x) || !std::isfinite(building.position.z)) continue;
            if(building.id.starts_with("player_")) continue; // empty until newcomers arrive (add_household)
            Place place;place.id=building.id;place.building_id=building.id;place.settlement=static_cast<int>(s);
            place.interior=building.position;place.building_yaw=building.rotation_y;place.building_size=building.size;
            place.door=door_position(building.position,building.size,building.rotation_y,1.6F);
            place.indoor=building.enterable;
            // Authored in the Creator: the purpose wins; VACANT keeps the building out of island life.
            if(building.purpose==world::BuildingPurpose::Vacant) continue;
            bool explicit_kind=building.purpose!=world::BuildingPurpose::Auto;
            if(explicit_kind) place.kind=kind_of(building.purpose);
            else explicit_kind=keyword_kind(building.id,place.kind);
            if(!explicit_kind) switch(building.style) {
                case world::BuildingStyle::Garage:place.kind=PlaceKind::Garage;break;
                case world::BuildingStyle::Warehouse:place.kind=who==Identity::Port ? PlaceKind::Dock : PlaceKind::Industrial;break;
                case world::BuildingStyle::Shop:place.kind=PlaceKind::Shop;break;
                default:place.kind=PlaceKind::Home;break;
            }
            if(!place.indoor && place.kind==PlaceKind::Home) continue;
            named.push_back(explicit_kind);
            island.places.push_back(std::move(place));
        }
        // Model-backed buildings (the downtown kit, and any building-sized model given a purpose in
        // the Creator) belong to the town they stand in, whichever settlement list stores them.
        for(const auto& owner:settlements) for(const auto& asset:owner.assets) {
            const bool main_street=asset.model_path.find("/city/main_street/")!=std::string::npos;
            const bool tower=asset.model_path.find("/city/towers/")!=std::string::npos;
            const bool authored=asset.purpose!=world::BuildingPurpose::Auto && asset.vehicle.definition.empty();
            if((!main_street && !tower && !authored) || asset.purpose==world::BuildingPurpose::Vacant) continue;
            if(nearest_town(settlements,asset.position)!=s) continue;
            Place place;place.id=asset.id;place.building_id=asset.id;place.settlement=static_cast<int>(s);
            place.interior=asset.position;place.building_yaw=asset.rotation_y;place.building_size=asset.size;
            // Main Street doors are in the bay at local x = 1.5 (every width has one there).
            place.door=door_position(asset.position,asset.size,asset.rotation_y,1.6F,main_street ? 1.5F : 0.0F);
            place.kind=authored ? kind_of(asset.purpose) : tower ? PlaceKind::Office : PlaceKind::Home;
            place.sealed=tower;
            named.push_back(tower || authored);
            island.places.push_back(std::move(place));
        }
        // Purpose markers: just inside a front door, facing out. Inside a known building they retag
        // it; anywhere else (a building assembled from Creator parts) they make one.
        std::vector<bool> vacant(island.places.size()-first,false);
        for(const auto& owner:settlements) for(const auto& marker:owner.gameplay_markers) {
            if(marker.type!=world::GameplayMarkerType::BuildingPurpose || !marker.enabled ||
               marker.purpose==world::BuildingPurpose::Auto || nearest_town(settlements,marker.position)!=s) continue;
            bool retagged=false;
            for(std::size_t i=first;i<island.places.size();++i) {
                if(!inside_footprint(island.places[i],marker.position,0)) continue;
                if(marker.purpose==world::BuildingPurpose::Vacant) vacant[i-first]=true;
                else island.places[i].kind=kind_of(marker.purpose);
                named[i-first]=true;retagged=true;break;
            }
            if(retagged || marker.purpose==world::BuildingPurpose::Vacant) continue;
            Place place;place.id=marker.id;place.building_id=marker.id;place.settlement=static_cast<int>(s);
            // A marker just inside a model building (an Armilejo gun shop, say) notes that building's
            // id, so what kind of shop it is can be told from the model (game::economy). The
            // smallest model round it is the building (not the quay or the pavement it stands on).
            float smallest=std::numeric_limits<float>::max();
            for(const auto& model:owner.assets) {
                if((model.model_path.find("/city/")==std::string::npos && model.model_path.find("assets/arcade/")==std::string::npos) ||
                   !model.vehicle.definition.empty()) continue;   // (and Market Street's shops, assets/arcade/)
                const float a=model.rotation_y*DEG2RAD,dx=marker.position.x-model.position.x,dz=marker.position.z-model.position.z;
                const float lx=dx*std::cos(a)-dz*std::sin(a),lz=dx*std::sin(a)+dz*std::cos(a);
                if(std::abs(lx)<=model.size.x/2 && std::abs(lz)<=model.size.z/2 && model.size.x*model.size.z<smallest) {
                    place.model_id=model.id;smallest=model.size.x*model.size.z;
                }
            }
            place.interior=marker.position;place.building_yaw=marker.rotation_y;place.building_size={3,3,3};
            place.door=door_position(marker.position,{0,0,0},marker.rotation_y,2.0F);
            place.kind=kind_of(marker.purpose);
#ifdef OUTLAND_FORA_HAVENO
            if(marker.id==world::fora_haveno::lighthouse_post) place.kind=PlaceKind::Lighthouse;
#endif
            // Picolando: the marker is just inside the door, but the place is the whole front room
            // (11.5 x 4 m between the door and the counter) - eaters sit about it, not on the mat.
            for(const auto& model:owner.assets) {
                if(model.id!=place.model_id || !model.model_path.ends_with("civic/pizzeria.glb")) continue;
                const float a=marker.rotation_y*DEG2RAD,in=world::picolando::dining_z-world::picolando::door.y;
                place.interior={marker.position.x+std::sin(a)*in,marker.position.y,marker.position.z+std::cos(a)*in};
                place.building_size=world::picolando::dining_size;
                break;
            }
            // The marker in Registaro de Verda's hall: the whole hall (24 x 22 m behind the portico)
            // is the workplace, and the island's parliament keeps a full house.
            for(const auto& seat:owner.assets) {
                if(!seat.model_path.ends_with("civic/parliament.glb") || flat_distance(seat.position,marker.position)>20) continue;
                const float a=seat.rotation_y*DEG2RAD;
                place.interior={seat.position.x+std::sin(a)*4.7F,marker.position.y,seat.position.z+std::cos(a)*4.7F};
                place.building_yaw=seat.rotation_y;place.building_size={23,12,21};
                place.door=door_position(place.interior,place.building_size,place.building_yaw,1.8F);
                place.civic_hall=true;
                break;
            }
            // Verda Transporto's office (in the depot's solid shell): the dispatchers go in at the door.
            for(const auto& depot:owner.assets)
                if(depot.model_path.ends_with("civic/truck_depot.glb") && flat_distance(depot.position,marker.position)<25) place.sealed=true;
            named.push_back(true);vacant.push_back(false);
            island.places.push_back(std::move(place));
        }
        for(std::size_t i=island.places.size();i-->first;) if(vacant[i-first]) {
            island.places.erase(island.places.begin()+static_cast<std::ptrdiff_t>(i));
            named.erase(named.begin()+static_cast<std::ptrdiff_t>(i-first));
        }
        // Order this town's buildings from the centre outward for civic designation.
        std::vector<std::size_t> order;
        for(std::size_t i=first;i<island.places.size();++i) order.push_back(i);
        std::stable_sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b){
            return flat_distance(island.places[a].interior,town.center)<flat_distance(island.places[b].interior,town.center);});
        const auto has=[&](PlaceKind kind){
            for(std::size_t i=first;i<island.places.size();++i) if(island.places[i].kind==kind) return true;
            return false;
        };
        const auto homes=[&]{int n=0;for(std::size_t i=first;i<island.places.size();++i) n+=island.places[i].kind==PlaceKind::Home;return n;};
        // A second shop becomes the local pub before a house is converted.
        if(!has(PlaceKind::Pub)) {
            int shops=0;
            for(const auto i:order) if(island.places[i].kind==PlaceKind::Shop && !named[i-first] && ++shops==2) {island.places[i].kind=PlaceKind::Pub;break;}
        }
        // Working towns house their dockers and factory hands above the surplus shopfronts.
        std::vector<bool> tenement(island.places.size()-first,false);
        if(who==Identity::Port || who==Identity::Industrial) {
            int shops=0;
            for(const auto i:order) if(island.places[i].kind==PlaceKind::Shop && !named[i-first] && ++shops>1)
                {island.places[i].kind=PlaceKind::Home;tenement[i-first]=true;}
        }
        std::vector<PlaceKind> civic{PlaceKind::Church,PlaceKind::Pub};
        if(who==Identity::Capital) civic.insert(civic.end(),{PlaceKind::Police,PlaceKind::Clinic,PlaceKind::Office,PlaceKind::Shop});
        for(const auto kind:civic) {
            if(has(kind) || homes()<=2) continue;
            for(const auto i:order) if(island.places[i].kind==PlaceKind::Home && !named[i-first]) {island.places[i].kind=kind;break;}
        }
        for(std::size_t i=first;i<island.places.size();++i) {
            auto& place=island.places[i];
            const bool two_story=place.building_size.y>5.5F;
            if(place.kind==PlaceKind::Home) place.home_capacity=tenement[i-first] || place.building_id.starts_with("creator_city_main_street") ? 6 : two_story ? 8 : 4;
            if(place.building_id.starts_with("gang_house_")) place.home_capacity=0;   // a county gang's hideout (game::mafia): nobody else lives there
            if(place.sealed) {place.job_capacity=place.building_size.x<=3.01F ? 6 : 24;continue;}
            if(place.kind==PlaceKind::Shop || place.kind==PlaceKind::Pub) {place.mixed_home=true;place.home_capacity=3;}
            place.job_capacity=place.civic_hall ? 20 : job_capacity(place.kind);
            place.id=town.id+":"+place_name(place.kind)+":"+place.building_id;
        }
        const auto outdoor=[&](PlaceKind kind,Vector3 offset,const char* name){
            Place place;place.kind=kind;place.settlement=static_cast<int>(s);place.indoor=false;
            place.interior=place.door=Vector3Add(town.center,offset);place.job_capacity=job_capacity(kind);
            place.id=town.id+":"+name;island.places.push_back(std::move(place));
        };
        // Verda City's square is the little park on the courthouse block (the city centre itself is
        // the boulevard's crossing); elsewhere it is the town centre.
        outdoor(PlaceKind::Square,who==Identity::Capital ? Vector3{-45,0,42} : Vector3{4,0,4},"square");
        if(who==Identity::Rural) {
            // Fields sit between the village and the island interior, away from the north shore.
            const float length=std::max(1.0F,std::sqrt(town.center.x*town.center.x+town.center.z*town.center.z));
            outdoor(PlaceKind::Farm,{-town.center.x/length*70+30,0,-town.center.z/length*70},"fields");
        }
    }
}

std::vector<Block> day_plan(const Resident& r,Weekday day,int jitter) {
    using A=Activity;
    const bool weekday=day_type(day)==DayType::Weekday, saturday=day==Weekday::Saturday, sunday=day==Weekday::Sunday;
    const auto evening=r.pub_regular ? A::Socialize : A::Home;
    std::vector<Block> plan;
    const auto rest_saturday=[&]{plan={{0,A::Sleep},{510,A::Home},{600,A::Shopping},{690,A::Home},{840,A::Visit},{1050,A::Home},{1170,evening},{1410,A::Sleep}};};
    const auto rest_sunday=[&]{plan={{0,A::Sleep},{480,A::Home},{570,r.churchgoer ? A::Worship : A::Home},{690,A::Visit},{900,A::Stroll},{1020,A::Home},{1320,A::Sleep}};};
    switch(r.occupation) {
#ifdef OUTLAND_FORA_HAVENO
        case Occupation::LighthouseKeeper:plan=fora_haveno::watch(r,day);break;
        case Occupation::TowboatHand:
#endif
        case Occupation::Dockworker:
            if(weekday) plan={{0,A::Sleep},{270,A::Home},{330,A::Work},{660,A::Lunch},{705,A::Work},{870,evening},{1020,A::Home},{1260,A::Sleep}};
            else if(saturday) plan={{0,A::Sleep},{300,A::Home},{360,A::Work},{720,evening},{900,A::Home},{1080,A::Visit},{1260,A::Home},{1380,A::Sleep}};
            else rest_sunday();
            break;
        case Occupation::Shopkeeper:
            if(!sunday) plan={{0,A::Sleep},{420,A::Home},{510,A::Work},{780,A::Lunch},{840,A::Work},{1140,A::Home},{1380,A::Sleep}};
            else rest_sunday();
            break;
        case Occupation::Publican:
            if(day==Weekday::Monday) plan={{0,A::Sleep},{570,A::Home},{660,A::Shopping},{780,A::Home},{900,A::Visit},{1140,A::Home},{1320,A::Sleep}};
            else plan={{0,A::Work},{60,A::Sleep},{570,A::Home},{660,A::Work},{900,A::Home},{1020,A::Work}};
            break;
        case Occupation::Pastor:
            if(sunday) plan={{0,A::Sleep},{390,A::Home},{450,A::Work},{780,A::Visit},{960,A::Stroll},{1080,A::Home},{1320,A::Sleep}};
            else if(saturday) plan={{0,A::Sleep},{420,A::Home},{600,A::Work},{780,A::Home},{900,A::Visit},{1080,A::Home},{1320,A::Sleep}};
            else plan={{0,A::Sleep},{390,A::Home},{450,A::Work},{720,A::Lunch},{840,A::Visit},{1020,A::Work},{1140,A::Home},{1320,A::Sleep}};
            break;
        case Occupation::PoliceOfficer: {
            const int d=static_cast<int>(day);
            if(d==r.id%7 || d==(r.id+3)%7) {if(sunday) rest_sunday(); else rest_saturday();break;}
            if(r.shift==0) plan={{0,A::Sleep},{300,A::Home},{360,A::Patrol},{600,A::Work},{660,A::Patrol},{840,A::Home},{1080,evening},{1260,A::Home},{1320,A::Sleep}};
            else if(r.shift==1) plan={{0,A::Sleep},{480,A::Home},{660,A::Shopping},{750,A::Home},{840,A::Patrol},{1080,A::Work},{1140,A::Patrol},{1320,A::Home},{1410,A::Sleep}};
            else plan={{0,A::Patrol},{360,A::Home},{420,A::Sleep},{900,A::Home},{1080,A::Visit},{1260,A::Home},{1320,A::Patrol}};
            break;
        }
        case Occupation::Doctor:
            if(weekday || (saturday && r.id%2==0)) plan={{0,A::Sleep},{405,A::Home},{480,A::Work},{750,A::Lunch},{795,A::Work},{saturday ? 840 : 1080,A::Home},{1350,A::Sleep}};
            else if(saturday) rest_saturday(); else rest_sunday();
            break;
        case Occupation::Farmer:
            if(weekday) plan={{0,A::Sleep},{285,A::Home},{330,A::Work},{720,A::Home},{810,A::Work},{1140,A::Home},{1290,A::Sleep}};
            else if(saturday) plan={{0,A::Sleep},{285,A::Home},{330,A::Work},{660,A::Home},{900,A::Visit},{1080,evening},{1290,A::Sleep}};
            else rest_sunday();
            break;
        case Occupation::Retired:
            if(sunday) {rest_sunday();break;}
            plan={{0,A::Sleep},{390,A::Home},{570,A::Stroll},{660,A::Shopping},{720,A::Home},{900,r.pub_regular ? A::Socialize : A::Visit},{1080,A::Home},{1290,A::Sleep}};
            break;
        case Occupation::Unemployed:
            if(sunday) {rest_sunday();break;}
            plan={{0,A::Sleep},{570,A::Home},{690,A::Stroll},{780,A::Home},{960,evening},{1200,A::Home},{1380,A::Sleep}};
            break;
        default: // mechanic, factory worker, clerk
            if(weekday) plan={{0,A::Sleep},{390,A::Home},{450,A::Work},{720,A::Lunch},{780,A::Work},{1020,evening},{1140,A::Home},{1350,A::Sleep}};
            else if(saturday) rest_saturday(); else rest_sunday();
            break;
    }
    // Friday night out for pub regulars who otherwise go home after work.
    if(day==Weekday::Friday && r.pub_regular && r.occupation!=Occupation::Publican && r.occupation!=Occupation::PoliceOfficer)
        for(auto& block:plan) if(block.minute>=1080 && block.activity==A::Home) {block.activity=A::Socialize;break;}
    // Krimulo members keep an ordinary day job; Friday and Saturday nights belong to the group.
    if(r.faction==Faction::Krimulo && (day==Weekday::Friday || day==Weekday::Saturday)) {
        std::erase_if(plan,[](const Block& b){return b.minute>=1320;});plan.push_back({1320,A::FactionMeet});
    }
    if(r.faction==Faction::Krimulo && (day==Weekday::Saturday || day==Weekday::Sunday)) {
        for(auto& block:plan) if(block.minute==0) block.activity=A::FactionMeet;
        if(std::none_of(plan.begin(),plan.end(),[](const Block& b){return b.minute==150;})) plan.push_back({150,A::Sleep});
        std::erase_if(plan,[](const Block& b){return b.minute>0 && b.minute<150;});
    }
    // Commuters work in another town: out of the door earlier, home later.
    if(r.commuter && std::any_of(plan.begin(),plan.end(),[](const Block& b){return b.activity==A::Work;})) {
        std::size_t first=plan.size(),last=0;
        for(std::size_t k=0;k<plan.size();++k) if(plan[k].activity==A::Work) {first=std::min(first,k);last=k;}
        if(plan[first].minute>0) plan[first].minute=std::max(plan[first].minute-45,first>0 ? plan[first-1].minute+15 : 1);
        if(last+1<plan.size()) plan[last+1].minute=std::min(plan[last+1].minute+40,last+2<plan.size() ? plan[last+2].minute-15 : 1439);
    }
    // Lifestyles. Ordinary folk keep modest hours; the rest have nights of their own.
    const auto evening_out=[&](int from,Activity activity,bool to_bed) {
        std::erase_if(plan,[&](const Block& b){return b.minute>=from;});
        plan.push_back({from,activity});
        if(to_bed) plan.push_back({1410,A::Sleep});
    };
    // The night before carried on past midnight: out until `until`, then to bed.
    const auto after_midnight=[&](Activity activity,int until) {
        std::erase_if(plan,[&](const Block& b){return b.minute>0 && b.minute<=until;});
        if(!plan.empty() && plan.front().minute==0) plan.front().activity=activity; else plan.insert(plan.begin(),{0,activity});
        plan.push_back({until,A::Sleep});
    };
    const bool weekend_night=day==Weekday::Friday || saturday;
    const auto yesterday=static_cast<Weekday>((static_cast<int>(day)+6)%7);
    const bool after_weekend_night=yesterday==Weekday::Friday || yesterday==Weekday::Saturday;
    switch(r.lifestyle) {
        case Lifestyle::NightShift:
            // Nights through the working week: in at 21:30, home at dawn, asleep through the morning.
            if(weekday) plan={{0,A::Work},{375,A::Home},{435,A::Sleep},{870,A::Home},{960,A::Shopping},{1050,A::Home},{1290,A::Work}};
            else if(day==Weekday::Saturday) after_midnight(A::Work,375);
            break;
        case Lifestyle::Cruiser:
            // Out on the roads every evening; late on Friday and Saturday nights.
            evening_out(weekend_night ? 1230 : 1200,A::Cruise,!weekend_night);
            if(after_weekend_night) after_midnight(A::Cruise,90);
            break;
        case Lifestyle::PartyGoer:
            if(weekend_night) evening_out(1260,A::Party,false);
            if(after_weekend_night) after_midnight(A::Party,180);
            break;
        case Lifestyle::BarHopper:
            // Round the pubs every night but Sunday, home a little after midnight.
            if(!sunday) evening_out(1170,A::BarHop,false);
            if(yesterday!=Weekday::Sunday) after_midnight(A::BarHop,30);
            break;
        default:break;
    }
    std::sort(plan.begin(),plan.end(),[](const Block& a,const Block& b){return a.minute<b.minute;});
    // Personal timing so a town does not move in lockstep; midnight blocks stay anchored.
    int last=0;
    for(auto& block:plan) {
        if(block.minute>0) block.minute=std::clamp(block.minute+jitter,last+5,1439);
        last=block.minute;
    }
    return plan;
}

const characters::CharacterDefinition* choose_model(const characters::CharacterRegistry& registry,Occupation occupation,Random& random) {
    const char* category=occupation==Occupation::PoliceOfficer ? "emergency_police" : occupation==Occupation::Doctor ? "emergency_doctor" : "civilian";
    std::vector<const characters::CharacterDefinition*> matches;
    for(const auto& asset:registry.assets()) if(asset.role=="npc" && asset.category==category) matches.push_back(&asset);
    if(matches.empty()) for(const auto& asset:registry.assets()) if(asset.role=="npc" && asset.pool==characters::CharacterPool::Civilian) matches.push_back(&asset);
    if(matches.empty()) return nullptr;
    // A body the pack shipped without its skin draws plain white (a ghost on the platforms, in the
    // pubs; BUG-017): never a resident. Its pick passes to the next one in the list, with no extra
    // draw, so every other resident keeps the same body and name.
    const std::size_t pick=random.next()%matches.size();
    for(std::size_t k=0;k<matches.size();++k) {
        const auto* model=matches[(pick+k)%matches.size()];
        if(!model->skinless) return model;
    }
    return nullptr;
}
}

Vector3 door_position(Vector3 center,Vector3 size,float yaw_degrees,float outside,float local_x) {
    // Inverse of WorldCollision's local frame; the doorway is in the -Z (front) wall at local_x.
    const float angle=yaw_degrees*DEG2RAD, local_z=-(size.z*.5F+outside);
    return {center.x+local_x*std::cos(angle)+local_z*std::sin(angle),center.y,center.z-local_x*std::sin(angle)+local_z*std::cos(angle)};
}
bool inside_footprint(const Place& place,Vector3 position,float margin) {
    if(!place.indoor || place.building_id.empty()) return false;
    const float angle=place.building_yaw*DEG2RAD, dx=position.x-place.interior.x, dz=position.z-place.interior.z;
    const float local_x=dx*std::cos(angle)-dz*std::sin(angle), local_z=dx*std::sin(angle)+dz*std::cos(angle);
    return std::abs(local_x)<place.building_size.x*.5F-margin && std::abs(local_z)<place.building_size.z*.5F-margin;
}
Activity planned_activity(const Resident& resident,Weekday day,int minute) {
    const auto& plan=resident.days[static_cast<std::size_t>(day)];
    Activity activity=Activity::Home;
    for(const auto& block:plan) {if(block.minute>minute) break;activity=block.activity;}
    return activity;
}

// Cars on the map go to the households parked beside them (two at most, each to its own driver).
void assign_cars(Island& island,const world::VerdaRegion& region) {
    std::vector<Car> parked;
    for(const auto& town:region.settlements()) {
        for(const auto& marker:town.gameplay_markers)
            if(marker.type==world::GameplayMarkerType::VehicleSpawn && marker.enabled && marker.id.find("_donor_")==std::string::npos && marker.id.find("_forsale_")==std::string::npos && marker.id.find("_garage_")==std::string::npos && marker.id.find("vehicle_spawn_bus_")==std::string::npos &&
               marker.id.find("vehicle_spawn_police_")==std::string::npos && marker.id.find("vehicle_spawn_ambulance_")==std::string::npos &&
               marker.id.find("vehicle_spawn_pizza_")==std::string::npos && marker.id.find("vehicle_spawn_semi_")==std::string::npos &&
               marker.id!=WalkingMan::car_marker) // donors never run, the car lot's are for sale; buses are the line's, patrol cars and ambulances the services', Picolando's cars the pizzerias', Paul Acosta's car his;
                                                  // the big rigs are Verda Transporto's, the brotherhood's and the freight runs' (a trucker sent to drive one isn't stealing it)
                parked.push_back({"vehicle_marker_"+town.id+"_"+marker.id,-1,-1,marker.position,marker.rotation_y});
        for(const auto& asset:town.assets)
            if(!asset.vehicle.definition.empty() && asset.vehicle.definition!="semi" && asset.vehicle.marker.empty() && asset.vehicle.enabled && !asset.vehicle.destroyed)
                parked.push_back({asset.id,-1,-1,asset.vehicle.home,asset.vehicle.home_yaw});
    }
    std::sort(parked.begin(),parked.end(),[](const Car& a,const Car& b){return a.vehicle<b.vehicle;});
    std::vector<int> has_car(island.places.size(),0); // up to two cars a household
    for(auto& car:parked) {
        int best=-1;float best_distance=car_claim_radius;
        for(std::size_t i=0;i<island.places.size();++i) {
            const auto& place=island.places[i];
            if(place.home_capacity<=0 || has_car[i]>=2) continue;
            const float d=flat_distance(place.door,car.spot);
            if(d<best_distance) {best_distance=d;best=static_cast<int>(i);}
        }
        if(best<0) continue;
        // The driver: whoever lives there with the longest way to work.
        int driver=-1;float furthest=-1;
        for(const auto& r:island.residents) {
            if(r.home!=best || r.car>=0) continue;
            const float commute=r.work>=0 ? flat_distance(island.places[static_cast<std::size_t>(r.work)].door,car.spot) : 0;
            if(commute>furthest) {furthest=commute;driver=r.id;}
        }
        if(driver<0) continue;
        ++has_car[static_cast<std::size_t>(best)];
        car.owner=driver;car.home=best;
        island.residents[static_cast<std::size_t>(driver)].car=static_cast<int>(island.cars.size());
        island.cars.push_back(car);
    }
}

std::vector<std::string> given_names() {
    std::vector<std::string> names(std::begin(male_names),std::end(male_names));
    names.insert(names.end(),std::begin(female_names),std::end(female_names));
    std::sort(names.begin(),names.end());
    return names;
}
std::vector<std::string> surnames() {
    std::vector<std::string> names(std::begin(family_names),std::end(family_names));
    std::sort(names.begin(),names.end());
    return names;
}

Island build_island(const world::VerdaRegion& region,const characters::CharacterRegistry* registry,PopulationOptions options) {
    Island island;
    build_places(island,region);
    Random random{options.seed|1};
    const float density=std::isfinite(options.density) ? std::clamp(options.density,.05F,20.0F) : 1;
    const auto& settlements=region.settlements();
    // Households: each town fills its homes up to its population (or capacity when unset).
    for(std::size_t s=0;s<settlements.size();++s) {
        std::vector<int> homes;int capacity=0;
        for(std::size_t i=0;i<island.places.size();++i)
            if(island.places[i].settlement==static_cast<int>(s) && island.places[i].home_capacity>0) {homes.push_back(static_cast<int>(i));capacity+=island.places[i].home_capacity;}
        if(homes.empty()) continue;
        const int stated=settlements[s].survivors;
        const int target=std::max(1,static_cast<int>(std::lround((stated>0 ? std::min(stated,capacity) : capacity)*density)));
        int remaining=target;
#ifdef OUTLAND_FORA_HAVENO
        // (Shared out evenly: rounded house by house, the last would be left with all the odd ones.
        // The town's two families are as many as they are, and the rest share what is left.)
        const bool even=settlements[s].id==world::fora_haveno::id;
        int room=0,others=target,given=0;
        std::string trade,keepers;   // their two names, never the same one
        if(even) for(const int h:homes) if(const int n=fora_haveno::household(island.places[static_cast<std::size_t>(h)].building_id)) {
            others=std::max(0,others-n);capacity-=island.places[static_cast<std::size_t>(h)].home_capacity;
        }
#endif
        for(std::size_t h=0;h<homes.size() && remaining>0;++h) {
            const auto& home=island.places[static_cast<std::size_t>(homes[h])];
            int share=h+1==homes.size() ? remaining :
                std::clamp(static_cast<int>(std::lround(static_cast<float>(target)*home.home_capacity/capacity)),1,remaining);
#ifdef OUTLAND_FORA_HAVENO
            if(even) {
                share=fora_haveno::household(home.building_id);
                if(!share) {
                    room+=home.home_capacity;
                    share=std::max(1,static_cast<int>(std::lround(static_cast<float>(others)*room/std::max(1,capacity)))-given);
                    given+=share;
                }
            }
#endif
            std::string family=pick(family_names,random);
#ifdef OUTLAND_FORA_HAVENO
            if(even && fora_haveno::trade(home.building_id)) {
                while(trade.empty() && family==keepers) family=pick(family_names,random);
                if(trade.empty()) trade=family;
                family=trade;
            }
            if(even && fora_haveno::keepers(home.building_id)) {
                while(family==trade) family=pick(family_names,random);
                keepers=family;
            }
#endif
            std::vector<int> members;
            for(int m=0;m<share;++m) {
                Resident resident;resident.id=static_cast<int>(island.residents.size());
                resident.family_name=family;resident.settlement=static_cast<int>(s);resident.home=homes[h];
                resident.female=m%2==1 ? !island.residents.back().female : random.chance(.5F);
                members.push_back(resident.id);island.residents.push_back(std::move(resident));
            }
            for(const int id:members) island.residents[static_cast<std::size_t>(id)].household=members;
            remaining-=share;
        }
    }
    // Retirees first, then essential jobs go to the nearest available working-age resident.
    for(auto& resident:island.residents) if(random.chance(.16F)) resident.occupation=Occupation::Retired;
    struct Slot {int place;Occupation occupation;};
    std::vector<Slot> slots;
    for(std::size_t i=0;i<island.places.size();++i)
        for(int n=0;n<static_cast<int>(std::lround(island.places[i].job_capacity*std::max(1.0F,density)));++n)
            slots.push_back({static_cast<int>(i),occupation_for(island.places[i].kind)});
    std::stable_sort(slots.begin(),slots.end(),[](const Slot& a,const Slot& b){return priority(a.occupation)<priority(b.occupation);});
    std::vector<bool> employed(island.residents.size(),false), taken(slots.size(),false);
    const auto home_door=[&](const Resident& r){return island.places[static_cast<std::size_t>(r.home)].door;};
    const auto hire=[&](std::size_t slot,int id){
        auto& worker=island.residents[static_cast<std::size_t>(id)];
        employed[static_cast<std::size_t>(id)]=taken[slot]=true;
        worker.occupation=slots[slot].occupation;worker.work=slots[slot].place;
    };
#ifdef OUTLAND_FORA_HAVENO
    // The far harbour's two families work together, and nobody else has a post with them.
    for(std::size_t i=0;i<slots.size();++i) if(fora_haveno::post(island.places[static_cast<std::size_t>(slots[i].place)].building_id)) taken[i]=true;
    for(const int id:fora_haveno::settle(island)) employed[static_cast<std::size_t>(id)]=true;
#endif
    // Essential posts (pastor, police, publican, shopkeeper, doctor) go to the nearest resident.
    for(std::size_t i=0;i<slots.size() && priority(slots[i].occupation)<=4;++i) {
        if(taken[i]) continue;
        int best=-1;float best_distance=std::numeric_limits<float>::max();
        for(const auto& resident:island.residents) {
            if(employed[static_cast<std::size_t>(resident.id)] || resident.occupation==Occupation::Retired) continue;
            const float d=flat_distance(home_door(resident),island.places[static_cast<std::size_t>(slots[i].place)].door);
            if(d<best_distance) {best_distance=d;best=resident.id;}
        }
        if(best>=0) hire(i,best);
    }
    // Every workplace opens: one worker each (the nearest free one) before the rest choose, so an
    // outlying office or quay is never left empty while the town centre soaks up every hand.
    {
        std::vector<bool> staffed(island.places.size(),false);
        for(std::size_t i=0;i<slots.size();++i) if(taken[i]) staffed[static_cast<std::size_t>(slots[i].place)]=true;
        for(std::size_t i=0;i<slots.size();++i) {
            const auto place=static_cast<std::size_t>(slots[i].place);
            if(staffed[place] || taken[i]) continue;
            int best=-1;float best_distance=std::numeric_limits<float>::max();
            for(const auto& resident:island.residents) {
                if(employed[static_cast<std::size_t>(resident.id)] || resident.occupation==Occupation::Retired) continue;
                const float d=flat_distance(home_door(resident),island.places[place].door);
                if(d<best_distance) {best_distance=d;best=resident.id;}
            }
            if(best>=0) {hire(i,best);staffed[place]=true;}
        }
    }
    // Everyone else of working age takes the nearest open job; a few are out of work, and about
    // one in seven works in another town (the nearest open job there) and commutes.
    for(auto& resident:island.residents) {
        if(employed[static_cast<std::size_t>(resident.id)] || resident.occupation==Occupation::Retired || random.chance(.07F)) continue;
        const bool commute=random.chance(.14F);
        int best=-1;float best_distance=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<slots.size();++i) {
            if(taken[i]) continue;
            const auto& place=island.places[static_cast<std::size_t>(slots[i].place)];
            if(commute && place.settlement==resident.settlement) continue;
#ifdef OUTLAND_FORA_HAVENO
            // (Nobody crosses the island to work at the end of a dirt road: the far harbour's own do.)
            if(place.settlement!=resident.settlement && place.settlement>=0 && settlements[static_cast<std::size_t>(place.settlement)].id==world::fora_haveno::id) continue;
#endif
            const float d=flat_distance(home_door(resident),place.door);
            if(commute && d<350) continue;   // another town is a drive away, not next door
            if(d<best_distance) {best_distance=d;best=static_cast<int>(i);}
        }
        if(best>=0) {hire(static_cast<std::size_t>(best),resident.id);resident.commuter=commute;}
    }
    int police=0;
    for(auto& r:island.residents) {
        const auto& home=island.places[static_cast<std::size_t>(r.home)];
        r.first_name=r.female ? pick(female_names,random) : pick(male_names,random);
        const Vector3 base=r.work>=0 && r.occupation==Occupation::Dockworker ? island.places[static_cast<std::size_t>(r.work)].door : home.door;
        r.pub=nearest(island,base,PlaceKind::Pub,r.settlement);
        r.church=nearest(island,home.door,PlaceKind::Church,r.settlement);
        r.shop=nearest(island,home.door,PlaceKind::Shop,r.settlement);
        r.lunch=r.home;
        if(r.work>=0) {
            const auto& work=island.places[static_cast<std::size_t>(r.work)];
            if(work.kind==PlaceKind::Pub || work.kind==PlaceKind::Shop) r.lunch=r.work;
            else for(const auto kind:{PlaceKind::Pub,PlaceKind::Shop}) {
                const int option=nearest(island,work.door,kind,work.settlement);
                if(option>=0 && flat_distance(island.places[static_cast<std::size_t>(option)].door,work.door)<400) {r.lunch=option;break;}
            }
        }
        r.churchgoer=r.occupation==Occupation::Pastor || random.chance(r.occupation==Occupation::Retired ? .8F : .45F);
        r.pub_regular=r.occupation!=Occupation::Pastor && random.chance(.35F);
        r.works_weekends=r.occupation==Occupation::Shopkeeper || r.occupation==Occupation::Publican ||
            r.occupation==Occupation::PoliceOfficer || r.occupation==Occupation::Farmer;
        if(r.occupation==Occupation::PoliceOfficer) {
            r.faction=Faction::Police;r.shift=police%3;
            r.patrol_settlement=static_cast<int>(police%std::max<std::size_t>(1,settlements.size()));++police;
        }
        // Nights of their own: night shifts at the works, the docks and the hospital; a few who
        // cruise the roads (if they have a car - see below), party at the weekend or go round the pubs.
        if(r.faction==Faction::None && r.occupation!=Occupation::Pastor && r.occupation!=Occupation::Retired && r.occupation!=Occupation::LighthouseKeeper) {
            const bool shifts=r.occupation==Occupation::FactoryWorker || r.occupation==Occupation::Dockworker || r.occupation==Occupation::Doctor;
            const float roll=random.unit();
            if(shifts && roll<.18F) r.lifestyle=Lifestyle::NightShift;
            else if(roll<.25F) r.lifestyle=Lifestyle::Cruiser;
            else if(roll<.36F) r.lifestyle=Lifestyle::PartyGoer;
            else if(r.pub_regular && roll<.48F) r.lifestyle=Lifestyle::BarHopper;
        }
        const auto town=identity(settlements[static_cast<std::size_t>(r.settlement)].id);
        const bool candidate=r.occupation==Occupation::Dockworker || r.occupation==Occupation::FactoryWorker ||
            r.occupation==Occupation::Mechanic || r.occupation==Occupation::Unemployed;
        if(candidate && (town==Identity::Industrial || town==Identity::Port) && random.chance(.22F)) r.faction=Faction::Krimulo;
    }
    // Krimulo gather at the outermost works in Roka (or any works/garage if Roka is missing).
    int hangout=-1;float far=-1;
    for(std::size_t i=0;i<island.places.size();++i) {
        const auto& place=island.places[i];
        if(place.kind!=PlaceKind::Industrial && place.kind!=PlaceKind::Garage) continue;
        const bool roka=identity(settlements[static_cast<std::size_t>(place.settlement)].id)==Identity::Industrial;
        const float score=(roka ? 10000.0F : 0.0F)+flat_distance(place.interior,island.settlement_centers[static_cast<std::size_t>(place.settlement)]);
        if(score>far) {far=score;hangout=static_cast<int>(i);}
    }
    // Relatives: half of households have family in another home, often in another town.
    std::vector<int> heads;
    for(const auto& r:island.residents) if(r.household.front()==r.id) heads.push_back(r.id);
    for(const int head:heads) {
        auto& self=island.residents[static_cast<std::size_t>(head)];
        if(heads.size()<2) break;
        int other=self.id;
        if(random.chance(.55F)) while(other==self.id) other=heads[random.next()%heads.size()];
        else {
            std::vector<int> local;
            for(const int h:heads) if(h!=self.id && island.residents[static_cast<std::size_t>(h)].settlement==self.settlement) local.push_back(h);
            if(!local.empty()) other=local[random.next()%local.size()];
        }
        if(other==self.id) continue;
        const auto their_home=island.residents[static_cast<std::size_t>(other)].home;
        const auto their_household=island.residents[static_cast<std::size_t>(other)].household;
        const auto our_household=self.household;
        const bool family=random.chance(.7F);
        for(const int id:our_household) {
            auto& member=island.residents[static_cast<std::size_t>(id)];
            member.visit_home=their_home;
            if(family) member.relatives.insert(member.relatives.end(),their_household.begin(),their_household.end());
        }
        if(family) for(const int id:their_household) {
            auto& member=island.residents[static_cast<std::size_t>(id)];
            member.relatives.insert(member.relatives.end(),our_household.begin(),our_household.end());
            if(member.visit_home<0) member.visit_home=self.home;
        }
    }
    for(auto& r:island.residents) {
        if(r.faction==Faction::Krimulo) {r.hangout=hangout;r.lifestyle=Lifestyle::Ordinary;}
        r.jitter=random.range(-25,25);
        for(int d=0;d<7;++d) r.days[static_cast<std::size_t>(d)]=day_plan(r,static_cast<Weekday>(d),r.jitter);
        if(registry) if(const auto* model=choose_model(*registry,r.occupation,random)) {
            r.character_id=model->id;r.female=model->name.find("Female")!=std::string::npos;
            r.first_name=r.female ? pick(female_names,random) : pick(male_names,random);
        }
        r.place=r.home;r.from=r.body=island.places[static_cast<std::size_t>(r.home)].interior;
    }
    assign_cars(island,region);
    // Cruising needs a car: those without one keep ordinary hours.
    for(auto& r:island.residents)
        if(r.lifestyle==Lifestyle::Cruiser && r.car<0) {
            r.lifestyle=Lifestyle::Ordinary;
            for(int d=0;d<7;++d) r.days[static_cast<std::size_t>(d)]=day_plan(r,static_cast<Weekday>(d),r.jitter);
        }
    return island;
}

int add_household(Island& island,const world::Building& building,int settlement,int members,
                  const characters::CharacterRegistry* registry,std::uint64_t seed) {
    Random random{seed|1};
    Place home;
    home.kind=PlaceKind::Home;home.settlement=settlement;home.building_id=building.id;
    home.interior=building.position;home.building_yaw=building.rotation_y;home.building_size=building.size;
    home.door=door_position(building.position,building.size,building.rotation_y,1.6F);
    home.indoor=building.enterable;
    home.home_capacity=building.size.y>5.5F ? 8 : 4;
    const std::string town=settlement>=0 && settlement<static_cast<int>(island.settlement_names.size()) ? island.settlement_names[static_cast<std::size_t>(settlement)] : "town";
    home.id=town+":"+place_name(PlaceKind::Home)+":"+building.id;
    const int home_index=static_cast<int>(island.places.size());
    island.places.push_back(home);
    const std::string family=pick(family_names,random);
    const int first=static_cast<int>(island.residents.size());
    std::vector<int> household;
    for(int m=0;m<std::clamp(members,1,home.home_capacity);++m) household.push_back(first+m);
    for(const int id:household) {
        Resident r;r.id=id;r.family_name=family;r.settlement=settlement;r.home=home_index;r.household=household;
        r.female=id==first ? random.chance(.5F) : !island.residents.back().female;
        // Grown-ups look for work at the nearest workplace; the odd one has retired or has none yet.
        if(random.chance(.15F)) r.occupation=Occupation::Retired;
        else if(!random.chance(.1F)) {
            float best=1500;
            for(std::size_t i=0;i<island.places.size();++i) {
                const auto& place=island.places[i];
                if(place.job_capacity<=0 || place.kind==PlaceKind::Police || place.kind==PlaceKind::Church) continue;
                const float d=flat_distance(place.door,home.door);
                if(d<best) {best=d;r.work=static_cast<int>(i);}
            }
            if(r.work>=0) r.occupation=occupation_for(island.places[static_cast<std::size_t>(r.work)].kind);
        }
        r.pub=nearest(island,home.door,PlaceKind::Pub,settlement);
        r.church=nearest(island,home.door,PlaceKind::Church,settlement);
        r.shop=nearest(island,home.door,PlaceKind::Shop,settlement);
        r.lunch=r.work>=0 ? r.work : r.home;
        r.churchgoer=random.chance(r.occupation==Occupation::Retired ? .8F : .45F);
        r.pub_regular=random.chance(.35F);
        r.works_weekends=r.occupation==Occupation::Shopkeeper || r.occupation==Occupation::Publican || r.occupation==Occupation::Farmer;
        r.first_name=r.female ? pick(female_names,random) : pick(male_names,random);
        if(registry) if(const auto* model=choose_model(*registry,r.occupation,random)) {
            r.character_id=model->id;r.female=model->name.find("Female")!=std::string::npos;
            r.first_name=r.female ? pick(female_names,random) : pick(male_names,random);
        }
        r.jitter=random.range(-25,25);
        for(int d=0;d<7;++d) r.days[static_cast<std::size_t>(d)]=day_plan(r,static_cast<Weekday>(d),r.jitter);
        r.place=r.home;r.from=r.body=home.interior;
        island.residents.push_back(std::move(r));
    }
    return first;
}
}
