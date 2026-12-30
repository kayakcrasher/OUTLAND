#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/life/Verdans.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/Building.hpp"
#include "outland/game/sound/SoundBus.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/NorthQuarter.hpp"
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace outland::game::life {
namespace {
float flat_distance(Vector3 a,Vector3 b) {const float x=a.x-b.x,z=a.z-b.z;return std::sqrt(x*x+z*z);}
std::uint64_t mix(std::uint64_t value) {
    value+=0x9e3779b97f4a7c15ULL;value=(value^(value>>30))*0xbf58476d1ce4e5b9ULL;
    value=(value^(value>>27))*0x94d049bb133111ebULL;return value^(value>>31);
}
// Someone out of doors at a building (a smoke, a chat, yard work, waiting for it to open): their
// own spot in front of it - spread along the façade, a few metres out, never on the doorstep -
// so the doorway stays clear instead of everyone milling on one point.
Vector3 yard_spot(const Place& place,int resident,int place_index) {
    Vector3 out{place.door.x-place.interior.x,0,place.door.z-place.interior.z};
    float length=std::sqrt(out.x*out.x+out.z*out.z);
    if(length<.1F) {const float a=place.building_yaw*DEG2RAD;out={-std::sin(a),0,-std::cos(a)};length=1;}
    out={out.x/length,0,out.z/length};
    const Vector3 side{-out.z,0,out.x};
    const auto h=mix(static_cast<std::uint64_t>(resident)*0x2545F4914F6CDD1DULL+static_cast<std::uint64_t>(place_index)*7919ULL);
    const float half=std::clamp(place.building_size.x*.45F,3.0F,14.0F);
    float lateral=(static_cast<float>(h%1000)/1000*2-1)*half;
    if(std::abs(lateral)<1.8F) lateral=lateral<0 ? -1.8F-std::abs(lateral) : 1.8F+lateral; // off the door's line
    const float ahead=2.0F+2.2F*static_cast<float>((h>>12)%1000)/1000;   // on the pavement, not the road
    return {place.door.x+out.x*ahead+side.x*lateral,place.door.y,place.door.z+out.z*ahead+side.z*lateral};
}
// Someone indoors: their own spot in the room (a table, a corner, the end of the bar), not the
// one point at its middle - walking in, each stops at theirs rather than in a knot inside the door.
Vector3 inside_spot(const Place& place,int resident,int place_index) {
    const auto h=mix(static_cast<std::uint64_t>(resident)*0x9E3779B97F4A7C15ULL+static_cast<std::uint64_t>(place_index)*104729ULL);
    const float lx=(static_cast<float>(h%1000)/1000*2-1)*place.building_size.x*.28F;
    const float lz=(static_cast<float>((h>>12)%1000)/1000*2-1)*place.building_size.z*.18F;
    const float a=place.building_yaw*DEG2RAD;
    return {place.interior.x+lx*std::cos(a)+lz*std::sin(a),place.interior.y,place.interior.z-lx*std::sin(a)+lz*std::cos(a)};
}
// Island minutes for a trip: walk locally, drive (or catch a lift) between towns.
double travel_minutes(float distance) {
    if(distance<2) return 0;
    return distance<=500 ? distance/1.4/60 : 4+distance/11.0/60;
}
float outdoor_share(Activity activity,PlaceKind kind) {
    switch(activity) {
        case Activity::Sleep:case Activity::Shelter:return 0;
        case Activity::Home:return .12F;
        case Activity::Lunch:return .3F;
        case Activity::Socialize:return .35F;
        case Activity::Worship:return .05F;
        case Activity::Shopping:return .25F;
        case Activity::Visit:return .2F;
        case Activity::FactionMeet:return .5F;
        case Activity::Ballgame:return 0;   // in the stands
        case Activity::Cruise:return .6F;   // out by the car
        case Activity::Party:return .3F;
        case Activity::BarHop:return .35F;
        case Activity::Work:
            switch(kind) {
                case PlaceKind::Garage:return .55F;case PlaceKind::Industrial:return .25F;
                case PlaceKind::Police:return .2F;case PlaceKind::Pub:return .2F;case PlaceKind::Shop:return .15F;
                case PlaceKind::Church:return .1F;case PlaceKind::Office:return .1F;
                case PlaceKind::Lighthouse:return .7F;default:return .05F;
            }
        default:return 1;
    }
}
}

void LifeConfig::sanitize() {
    const auto bound=[](float value,float low,float high,float fallback){return std::isfinite(value) ? std::clamp(value,low,high) : fallback;};
    time_scale=bound(time_scale,0,3600,30);
    materialize_radius=bound(materialize_radius,5,1000,110);
    dematerialize_radius=std::max(bound(dematerialize_radius,5,1500,150),materialize_radius+5);
    indoor_radius=bound(indoor_radius,1,materialize_radius,18);
    max_physical=std::clamp(max_physical,0,256);
    hearing_radius=bound(hearing_radius,0,3000,260);
    shelter_minutes=bound(shelter_minutes,0,1440,150);
    replan_period=bound(replan_period,.02F,60,.5F);
    drive_distance=bound(drive_distance,0,100000,200);
    car_reach=bound(car_reach,0,100000,220);
    car_speed=bound(car_speed,.5F,100,11);
    car_radius=bound(car_radius,0,2000,160);
    car_release=std::max(bound(car_release,0,3000,230),car_radius+10);
    max_driven=std::clamp(max_driven,0,64);
}

void LifeSimulation::index_nightlife() {
    cruise_spots_.clear();town_pubs_.assign(island_.settlement_centers.size(),{});party_pub_=-1;
    town_walks_.assign(island_.settlement_centers.size(),{});
    for(std::size_t i=0;i<island_.places.size();++i) {
        const auto& place=island_.places[i];
        const bool public_place=place.kind==PlaceKind::Square || place.kind==PlaceKind::Shop || place.kind==PlaceKind::Pub ||
                                place.kind==PlaceKind::Church || place.kind==PlaceKind::Clinic;
        if(public_place && place.settlement>=0 && place.settlement<static_cast<int>(town_walks_.size()))
            town_walks_[static_cast<std::size_t>(place.settlement)].push_back(static_cast<int>(i));
    }
    std::vector<int> population(island_.settlement_centers.size(),0);
    for(const auto& r:island_.residents) if(r.settlement>=0 && r.settlement<static_cast<int>(population.size())) ++population[static_cast<std::size_t>(r.settlement)];
    int biggest=-1;
    for(std::size_t i=0;i<island_.places.size();++i) {
        const auto& place=island_.places[i];
        if(place.kind==PlaceKind::Square || place.kind==PlaceKind::Shop || place.kind==PlaceKind::Pub || place.kind==PlaceKind::Garage)
            cruise_spots_.push_back(static_cast<int>(i));
        if(place.kind!=PlaceKind::Pub || place.settlement<0 || place.settlement>=static_cast<int>(town_pubs_.size())) continue;
        town_pubs_[static_cast<std::size_t>(place.settlement)].push_back(static_cast<int>(i));
        if(party_pub_<0 || population[static_cast<std::size_t>(place.settlement)]>biggest) {party_pub_=static_cast<int>(i);biggest=population[static_cast<std::size_t>(place.settlement)];}
    }
}

void LifeSimulation::build(const world::VerdaRegion& region,const characters::CharacterRegistry* registry,PopulationOptions options) {
    island_=build_island(region,registry,options);
    levita_=region.coastal_layout();
    // The ballparks: a sealed venue each - fans go in at the gate (and are drawn in the stands).
    ballparks_.fill(-1);
    for(const auto& site:world::ballpark::find(region)) {
        if(site.team<0 || island_.settlement_centers.empty()) continue;
        Place park;
        park.id="ballpark_"+std::to_string(site.team);
        park.kind=PlaceKind::Ballpark;
        Vector3 gate=site.to_world({world::ballpark::gate.x,0,world::ballpark::gate.z-4});
        gate.y=world::terrain::TerrainHeight::sample(gate.x,gate.z);
        park.door=gate;
        park.interior=site.to_world({0,0,world::ballpark::gate.z+3});
        park.building_yaw=site.yaw;
        park.indoor=true;park.sealed=true;
        // It belongs to its club's town (not whatever ranch is nearest).
        Vector3 town=site.origin;
        for(const auto& place:world::layout::sites) if(std::string_view(place.id)==world::ballpark::parks[static_cast<std::size_t>(site.team)].site) town=place.center;
        float best=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<island_.settlement_centers.size();++i) {
            const float d=flat_distance(island_.settlement_centers[i],town);
            if(d<best) {best=d;park.settlement=static_cast<int>(i);}
        }
        ballparks_[static_cast<std::size_t>(site.team)]=static_cast<int>(island_.places.size());
        island_.places.push_back(std::move(park));
    }
    registry_=registry;
    roads_.build(region);
    index_nightlife();
    cars_.assign(island_.cars.size(),{});
    cursor_=0;replan_budget_=bridge_clock_=0;
}

std::vector<int> LifeSimulation::move_in(const world::Building& home,int members,std::uint64_t seed,const Vector3* arrive_from) {
    std::vector<int> ids;
    if(island_.settlement_centers.empty()) return ids;
    int town=0;float best=std::numeric_limits<float>::max();
    for(std::size_t i=0;i<island_.settlement_centers.size();++i) {
        const float d=flat_distance(island_.settlement_centers[i],home.position);
        if(d<best) {best=d;town=static_cast<int>(i);}
    }
    const int first=add_household(island_,home,town,members,registry_,seed);
    for(int id=first;id<static_cast<int>(island_.residents.size());++id) {
        auto& r=island_.residents[static_cast<std::size_t>(id)];
        r.activity=Activity::Home;
        if(arrive_from) {
            // Off the bus with their bags: the walk home, then their new life's schedule.
            const Vector3 jitter{static_cast<float>((id%3)-1)*.8F,0,static_cast<float>((id/3)%2)*.8F};
            r.from=Vector3Add(*arrive_from,jitter);r.depart=clock_.minutes;
            r.arrive=clock_.minutes+travel_minutes(flat_distance(r.from,island_.places[static_cast<std::size_t>(r.home)].door));
        } else r.depart=r.arrive=clock_.minutes;
        ids.push_back(id);
    }
    return ids;
}

void LifeSimulation::clear(characters::NpcSystem& npcs) {
    for(const auto& r:island_.residents) if(r.physical) npcs.despawn_resident(r.id);
    reset_cars(); // cars go home before island life lets go of them
    island_={};cars_.clear();cursor_=0;
}

void LifeSimulation::reset(characters::NpcSystem& npcs,WorldClock start) {
    clock_=start;cursor_=0;replan_budget_=0;heard_up_to_=0;bridge_clock_=std::numeric_limits<float>::max();
    for(auto& r:island_.residents) {
        if(r.physical) npcs.despawn_resident(r.id);
        r.alive=true;r.physical=false;r.health=100;r.fear=0;r.shelter_until=-1;r.patrol_step=0;r.responding=false;r.trip=Trip::Walk;
        r.activity=planned_activity(r,clock_.weekday(),clock_.minute_of_day());
        r.place=resolve(r,r.activity);
        r.depart=r.arrive=clock_.minutes;
        r.from=r.body=abstract_position(r);
    }
    reset_cars();
}

bool LifeSimulation::attend(int resident,int place,double from,double until) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size() || place<0 ||
       static_cast<std::size_t>(place)>=island_.places.size() || !(until>from)) return false;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(!r.alive || r.responding || in_hospital(r) || in_jail(r)) return false;
    r.game_place=place;r.game_from=from;r.game_until=until;
    return true;
}

bool LifeSimulation::in_the_stands(const Resident& r) const {
    return r.alive && !r.physical && r.activity==Activity::Ballgame && r.place>=0 && r.place==r.game_place &&
           r.trip==Trip::Walk && clock_.minutes>=r.arrive;
}

int LifeSimulation::resolve(const Resident& r,Activity activity) const {
    const auto square=[&](int settlement) {
        for(std::size_t i=0;i<island_.places.size();++i)
            if(island_.places[i].kind==PlaceKind::Square && island_.places[i].settlement==settlement) return static_cast<int>(i);
        return r.home;
    };
    const auto either=[&](int place){return place>=0 ? place : r.home;};
    switch(activity) {
        case Activity::Work:return either(r.work);
        case Activity::Lunch:return either(r.lunch);
        case Activity::Socialize:return either(r.pub);
        case Activity::Worship:return either(r.church);
        case Activity::Shopping:return either(r.shop);
        case Activity::Visit:if(r.visit_home>=0) return r.visit_home;[[fallthrough]];
        case Activity::Ballgame:return r.game_place>=0 ? r.game_place : r.home;
        case Activity::Stroll: {
            // A walk round the town: the square, the shops, the pubs, the church - somewhere new
            // every twenty-five minutes or so (everybody on their own round, not all to the square).
            const auto town=static_cast<std::size_t>(r.settlement);
            if(town>=town_walks_.size() || town_walks_[town].empty()) return square(r.settlement);
            const auto& walk=town_walks_[town];
            const auto period=static_cast<std::uint64_t>(std::max(0.0,(clock_.minutes+static_cast<double>(r.id%25))/25));
            return walk[static_cast<std::size_t>(mix(period*0x9e3779b97f4a7c15ULL+static_cast<std::uint64_t>(r.id)*31)%walk.size())];
        }
        case Activity::FactionMeet:return either(r.hangout);
        case Activity::Cruise: {
            // Somewhere new every forty minutes or so, anywhere on the island.
            if(cruise_spots_.empty()) return square(r.settlement);
            const auto period=static_cast<std::uint64_t>(std::max(0.0,clock_.minutes/40));
            return cruise_spots_[static_cast<std::size_t>(mix(period*0x9e3779b97f4a7c15ULL+static_cast<std::uint64_t>(r.id))%cruise_spots_.size())];
        }
        case Activity::Party:
            // A house party at friends' (one in three), else the big town's pub.
            if(r.id%3==0 && r.visit_home>=0) return r.visit_home;
            return party_pub_>=0 ? party_pub_ : either(r.pub);
        case Activity::BarHop: {
            // Round the town's pubs, about an hour in each.
            const auto town=static_cast<std::size_t>(r.settlement);
            if(town>=town_pubs_.size() || town_pubs_[town].empty()) return either(r.pub);
            const auto& pubs=town_pubs_[town];
            const auto period=static_cast<std::uint64_t>(std::max(0.0,(clock_.minutes+static_cast<double>(r.id%60))/55));
            return pubs[static_cast<std::size_t>((period+static_cast<std::uint64_t>(r.id))%pubs.size())];
        }
        case Activity::Patrol: {
            // Officers walk a beat through every public place in their assigned town.
            std::vector<int> beat;
            for(std::size_t i=0;i<island_.places.size();++i) {
                const auto& place=island_.places[i];
                if(place.settlement==r.patrol_settlement && place.kind!=PlaceKind::Home) beat.push_back(static_cast<int>(i));
            }
            if(beat.empty()) return either(r.work);
            const auto period=static_cast<std::uint64_t>(std::max(0.0,clock_.minutes/40));
            return beat[(period+static_cast<std::uint64_t>(r.id))%beat.size()];
        }
        default:return r.home;
    }
}

bool LifeSimulation::outdoors_now(const Resident& r) const {
    if(r.place<0) return true;
    const auto& place=island_.places[static_cast<std::size_t>(r.place)];
    if(!place.indoor || r.activity==Activity::Patrol) return true;
    // People step outside for a smoke, a chat or yard work in twenty-minute spells.
    const auto period=static_cast<std::uint64_t>(std::max(0.0,clock_.minutes/20));
    const float roll=static_cast<float>(mix(period*2654435761ULL+static_cast<std::uint64_t>(r.id))%1000)/1000.0F;
    return roll<outdoor_share(r.activity,place.kind);
}

Vector3 LifeSimulation::abstract_position(const Resident& r) const {
    if(in_hospital(r)) return r.hospital_at;
    if(in_jail(r)) return r.jail_at;
    if(r.responding) {
        // Driving to the scene: straight line at car speed in real seconds.
        const double real_seconds=(clock_.minutes-r.depart)*60.0/std::max(.01F,config_.time_scale);
        const float distance=flat_distance(r.from,r.response_target);
        const float t=distance<.1F ? 1.0F : std::clamp(static_cast<float>(real_seconds)*response_speed/distance,0.0F,1.0F);
        return Vector3Lerp(r.from,r.response_target,t);
    }
    if(r.trip==Trip::Driving && r.car>=0) return cars_[static_cast<std::size_t>(r.car)].position;
    if(r.trip==Trip::ToCar && r.car>=0) {
        const float t=r.arrive>r.depart ? static_cast<float>((clock_.minutes-r.depart)/(r.arrive-r.depart)) : 1.0F;
        return Vector3Lerp(r.from,car_door(r.car),std::clamp(t,0.0F,1.0F));
    }
    if(r.trip==Trip::Train && r.train_from>=0 && r.train_to>=0) {
        namespace north=world::north;
        const int track=r.train_forward ? 0 : 1;
        const Vector3 stair=station_stair(r.train_from,track);
        if(clock_.minutes<r.arrive) {
            const float t=r.arrive>r.depart ? static_cast<float>((clock_.minutes-r.depart)/(r.arrive-r.depart)) : 1.0F;
            return Vector3Lerp(r.from,stair,std::clamp(t,0.0F,1.0F));
        }
        const float street=stair.y;
        if(clock_.minutes<r.board_at) {
            // Along the platform, each at their own spot.
            const float s=north::station_s(static_cast<std::size_t>(r.train_from))+static_cast<float>(mix(static_cast<std::uint64_t>(r.id))%30)-15;
            const Vector2 p=north::beside(s,(track==0 ? -1.0F : 1.0F)*6.0F);
            return {p.x,street+north::l_platform,p.y};
        }
        if(clock_.minutes<r.alight_at) {
            const float a=north::station_s(static_cast<std::size_t>(r.train_from)),b=north::station_s(static_cast<std::size_t>(r.train_to));
            const float run=r.train_forward ? north::wrap(b-a) : -north::wrap(a-b);
            const float t=static_cast<float>((clock_.minutes-r.board_at)/std::max(1e-3,r.alight_at-r.board_at));
            const Vector2 p=north::beside(a+run*t,north::l_tracks[static_cast<std::size_t>(track)]);
            return {p.x,street+north::l_deck+north::l_rail+1.0F,p.y};
        }
        return station_stair(r.train_to,track);
    }
    if(r.place<0) return r.from;
    const auto& place=island_.places[static_cast<std::size_t>(r.place)];
    if(clock_.minutes<r.arrive && r.arrive>r.depart) {
        const float t=static_cast<float>((clock_.minutes-r.depart)/(r.arrive-r.depart));
        return Vector3Lerp(r.from,place.door,std::clamp(t,0.0F,1.0F));
    }
    if(place.indoor && !outdoors_now(r)) return place.interior;
    if(place.indoor) return yard_spot(place,r.id,r.place);
    const float angle=static_cast<float>(mix(static_cast<std::uint64_t>(r.id))%6283)/1000.0F;
    return {place.door.x+std::sin(angle)*5.0F,place.door.y,place.door.z+std::cos(angle)*5.0F};
}

Vector3 LifeSimulation::position(const Resident& r) const {return r.physical ? r.body : abstract_position(r);}

bool LifeSimulation::sealed_for(const Resident& r,const Place& place) const {
    // At the service: the congregation goes in at the door and sits in the pews (the renderer
    // draws them there, game::culture::Gathering) - not bodies wandering between the pews.
    return place.sealed || (place.kind==PlaceKind::Church && r.activity==Activity::Worship);
}

bool LifeSimulation::indoors(const Resident& r) const {
    if(r.place<0 || r.responding || r.trip!=Trip::Walk) return false;
    const auto& place=island_.places[static_cast<std::size_t>(r.place)];
    if(r.physical) return inside_footprint(place,r.body,0);
    return !travelling(r) && place.indoor && !outdoors_now(r);
}

void LifeSimulation::replan(Resident& r) {
    if(!r.alive || r.responding || in_hospital(r) || in_jail(r)) return;
    if(r.jail_until>=0) { // time served: out of the prison gate
        r.jail_until=-1;r.fear=0;r.shelter_until=-1;
        r.place=-1;r.from=r.jail_at;r.depart=r.arrive=clock_.minutes;r.trip=Trip::Walk;
    }
    if(r.hospital_until>=0) { // discharged: out of the hospital door, healed
        r.hospital_until=-1;r.health=100;r.fear=0;r.shelter_until=-1;
        r.place=-1;r.from=r.hospital_at;r.depart=r.arrive=clock_.minutes;r.trip=Trip::Walk;
    }
    if(r.shelter_until>=0 && r.shelter_until<=clock_.minutes) {r.shelter_until=-1;r.fear=0;}
    if(r.game_place>=0 && clock_.minutes>=r.game_until) {r.game_place=-1;r.game_from=r.game_until=-1;}   // the game's over
    const bool at_game=r.game_place>=0 && clock_.minutes>=r.game_from;
    const Activity activity=r.shelter_until>clock_.minutes ? Activity::Shelter : at_game ? Activity::Ballgame :
        planned_activity(r,clock_.weekday(),clock_.minute_of_day());
    const int place=resolve(r,activity);
    if(activity==r.activity && place==r.place) return;
    const Vector3 current=position(r);
    r.activity=activity;r.place=place;
    // Already at the wheel: drive on to wherever the day goes next.
    if(r.trip==Trip::Driving) {route_car(r);return;}
    // On La Levita's platform or aboard: ride on, and walk to wherever the day goes from the station.
    if(r.trip==Trip::Train && clock_.minutes>=r.arrive) return;
    r.from=current;r.depart=clock_.minutes;
    if(wants_car(r,current)) {
        r.trip=Trip::ToCar;
        r.arrive=clock_.minutes+flat_distance(current,car_door(r.car))/1.4/60;
        return;
    }
    if(plan_train(r,current,island_.places[static_cast<std::size_t>(place)].door)) return;
    r.trip=Trip::Walk;
    r.arrive=clock_.minutes+travel_minutes(flat_distance(current,island_.places[static_cast<std::size_t>(place)].door));
}

Vector3 LifeSimulation::trip_target(const Resident& r) const {
    if(r.trip==Trip::Train) return station_stair(r.train_from,r.train_forward ? 0 : 1);
    if(r.trip!=Trip::Walk && r.car>=0) return car_door(r.car);
    return r.place>=0 ? island_.places[static_cast<std::size_t>(r.place)].door : r.from;
}

LifeSimulation::Anchor LifeSimulation::physical_anchor(const Resident& r,Vector3 body) const {
    if(r.responding) return {r.response_target,1.5F};
    // Out to the car: one fixed goal, and navigation finds the way out of the house and round it.
    // (Switching between "the door" and "the car" as a body slides in and out of a doorway would
    // restart the walk every time.)
    if(r.trip==Trip::ToCar && r.car>=0) return {car_door(r.car),1.0F};
    if(r.trip==Trip::Train) return {station_stair(r.train_from,r.train_forward ? 0 : 1),1.2F};
    const auto& target=island_.places[static_cast<std::size_t>(r.place)];
    const bool want_inside=target.indoor && !sealed_for(r,target) && !outdoors_now(r);
    const float inside_radius=std::clamp(std::min(target.building_size.x,target.building_size.z)*.1F,.5F,1.2F);
    const Vector3 inside=inside_spot(target,r.id,r.place);
    // Leave any other building through its doorway before heading off; walls have no shortcuts.
    for(const auto& place:island_.places) {
        if(!inside_footprint(place,body,.1F)) continue;
        if(&place==&target && want_inside) return {inside,inside_radius};
        return {place.door,.6F};
    }
    if(want_inside) {
        if(flat_distance(body,target.door)<2.2F) return {inside,inside_radius};
        return {target.door,.8F};
    }
    if(r.activity==Activity::Patrol) return {target.door,4};
    // Out in the open (a square or a park): each to their own spot across it - a bench, a corner
    // of the lawn - not everybody milling round one point.
    if(!target.indoor) {
        const float reach=std::clamp(std::min(target.building_size.x,target.building_size.z)*.4F,10.0F,22.0F);
        const auto h=mix(static_cast<std::uint64_t>(r.id)*0x2545F4914F6CDD1DULL+static_cast<std::uint64_t>(r.place));
        const float a=static_cast<float>(h%6283)/1000.0F,d=reach*(.3F+.7F*static_cast<float>((h>>16)%1000)/1000.0F);
        Vector3 spot{target.door.x+std::cos(a)*d,target.door.y,target.door.z+std::sin(a)*d};
        return {spot,1.5F};
    }
    // Going in to a sealed building (an office tower, the service): through the door, where the
    // body leaves the world. Anyone else out front waits in their own spot in the yard.
    if(sealed_for(r,target) && !outdoors_now(r)) return {target.door,1.0F};
    return {yard_spot(target,r.id,r.place),1.2F};
}

void LifeSimulation::sync_bodies(Vector3 player,characters::NpcSystem& npcs) {
    using characters::NpcState;
    int bodies=0;
    for(auto& r:island_.residents) {
        if(!r.physical) continue;
        const int index=npcs.find_resident(r.id);
        if(index<0) {r.physical=false;r.from=r.body;r.depart=r.arrive=clock_.minutes;continue;}
        const auto& actor=npcs.actors()[static_cast<std::size_t>(index)];
        r.body=actor.position;r.health=actor.health;
        if(actor.state==NpcState::Dead || actor.health<=0) r.alive=false;
        else if(actor.state==NpcState::Flee) {
            r.fear=1;r.shelter_until=std::max(r.shelter_until,clock_.minutes+config_.shelter_minutes);
        }
        replan(r);
        // At the car: in, and the body leaves the world with it.
        if(r.alive && r.trip==Trip::ToCar && r.car>=0 && flat_distance(r.body,car_door(r.car))<2.2F) {
            npcs.despawn_resident(r.id);r.physical=false;
            start_drive(r);
            continue;
        }
        // At the station's stair: up to the platform, and the body leaves the world (the renderer
        // draws who waits and rides).
        if(r.alive && r.trip==Trip::Train && flat_distance(r.body,trip_target(r))<2.5F) {
            npcs.despawn_resident(r.id);r.physical=false;
            if(r.arrive>clock_.minutes || r.board_at<clock_.minutes) schedule_train(r,clock_.minutes);
            r.arrive=std::min(r.arrive,clock_.minutes);
            continue;
        }
        const float distance=to_players(r.body,player);
        const auto& place=island_.places[static_cast<std::size_t>(r.place)];
        // Into a sealed building (office tower): the body goes in at the door and leaves the world.
        const bool entered_sealed=r.alive && !r.responding && sealed_for(r,place) && !outdoors_now(r) && flat_distance(r.body,place.door)<3;
        const bool keep=!entered_sealed && distance<=config_.dematerialize_radius &&
            (!r.alive || !indoors(r) || distance<=config_.indoor_radius+12);
        if(keep) {++bodies;continue;}
        // Back to the abstract tier from exactly where the body stood.
        npcs.despawn_resident(r.id);r.physical=false;
        if(!r.alive) continue;
        r.from=r.body;r.depart=clock_.minutes;
        const float left=flat_distance(r.body,trip_target(r));
        r.arrive=clock_.minutes+(r.trip==Trip::ToCar ? left/1.4/60 : travel_minutes(left));
    }
    std::vector<std::pair<float,int>> candidates;
    for(const auto& r:island_.residents) {
        if(r.physical || !r.alive || r.trip==Trip::Driving || in_hospital(r) || in_jail(r)) continue;
        if(r.trip==Trip::Train && clock_.minutes>=r.arrive) continue;   // up on the platform, or aboard
        const float distance=to_players(abstract_position(r),player);
        if(indoors(r) && sealed_for(r,island_.places[static_cast<std::size_t>(r.place)])) continue;
        if(distance<=(indoors(r) ? config_.indoor_radius : config_.materialize_radius)) candidates.emplace_back(distance,r.id);
    }
    std::sort(candidates.begin(),candidates.end());
    for(const auto& [distance,id]:candidates) {
        if(bodies>=config_.max_physical) break;
        auto& r=island_.residents[static_cast<std::size_t>(id)];
        auto start=abstract_position(r);
        start.y=world::terrain::TerrainHeight::sample(start.x,start.z);
#ifdef OUTLAND_FORA_HAVENO
        // On the far harbour's quay or mole the ground is their top, not the sea bed; on a short cut
        // over the water between them (off-screen, trips are straight lines) nobody is seen yet.
        if(region_ && region_->coastal_layout() && start.y<=world::layout::sea_level+.3F && world::fora_haveno::close(start.x,start.z)) {
            start.y=world::fora_haveno::low+world::fora_haveno::quay_top;
            if(world::physics::WorldCollision::ground_height(start,start.y,*region_,.5F)<start.y-.5F) continue;
        }
#endif
        // On a raised ground floor or porch (a bungalow's is a metre up) the body stands on it,
        // not on the slab beneath, where it would be shut in under the floor.
        if(region_) {
            const float floor=world::physics::WorldCollision::ground_height(start,start.y,*region_,1.5F);
            if(std::isfinite(floor) && floor>start.y) start.y=floor;
        }
        materialise(r,start,npcs);++bodies;
    }
    for(const auto& r:island_.residents) {
        if(!r.physical || !r.alive) continue;
        const auto anchor=physical_anchor(r,r.body);
        npcs.direct_resident(r.id,anchor.point,anchor.radius,r.fear>0 || r.responding);
    }
}

float LifeSimulation::to_players(Vector3 at,Vector3 local) const {
    float d=flat_distance(at,local);
    for(const auto& other:others_) d=std::min(d,flat_distance(at,other.at));
    return d;
}

int LifeSimulation::owner(Vector3 at,Vector3 local) const {
    int slot=local_slot_;
    float best=flat_distance(at,local);
    for(const auto& other:others_) {
        const float d=flat_distance(at,other.at);
        if(d<best || (d==best && other.slot<slot)) {best=d;slot=other.slot;}
    }
    return slot;
}

void LifeSimulation::materialise(Resident& r,Vector3 start,characters::NpcSystem& npcs) {
    const auto anchor=physical_anchor(r,start);
    characters::ResidentSpawn spawn;
    spawn.resident=r.id;spawn.character_id=r.character_id;spawn.position=start;spawn.anchor=anchor.point;
    spawn.anchor_radius=anchor.radius;spawn.health=r.health;
    spawn.pool=r.occupation==Occupation::PoliceOfficer || r.occupation==Occupation::Doctor ?
        characters::CharacterPool::Emergency : characters::CharacterPool::Civilian;
    spawn.police=r.occupation==Occupation::PoliceOfficer;
    spawn.yaw_degrees=std::atan2(anchor.point.x-start.x,anchor.point.z-start.z)*RAD2DEG;
    npcs.spawn_resident(spawn);
    r.physical=true;r.body=start;
}

std::vector<BodyState> LifeSimulation::owned_bodies(const characters::NpcSystem& npcs,Vector3 local) const {
    std::vector<BodyState> out;
    for(const auto& r:island_.residents) {
        if(!r.physical) continue;
        const int index=npcs.find_resident(r.id);
        if(index<0) continue;
        const auto& actor=npcs.actors()[static_cast<std::size_t>(index)];
        const bool unclaimed=static_cast<std::size_t>(r.id)>=heard_.size() || signal_clock_-heard_[static_cast<std::size_t>(r.id)]>1;
        if(owner(actor.position,local)!=local_slot_ && !unclaimed) continue;
        out.push_back({r.id,local_slot_,actor.position,actor.yaw_degrees,actor.health,actor.state==characters::NpcState::Flee});
    }
    return out;
}

void LifeSimulation::apply_bodies(const std::vector<BodyState>& bodies,Vector3 local,characters::NpcSystem& npcs) {
    for(const auto& b:bodies) {
        if(b.resident<0 || static_cast<std::size_t>(b.resident)>=island_.residents.size()) continue;
        if(!std::isfinite(b.position.x) || !std::isfinite(b.position.z) || b.owner==local_slot_) continue;
        // Mine by where my copy stands? Then theirs only if they are the lower slot (both games settle the same way).
        if(const int here=npcs.find_resident(b.resident); here>=0 && owner(npcs.actors()[static_cast<std::size_t>(here)].position,local)==local_slot_ && !(b.owner<local_slot_)) continue;
        auto& r=island_.residents[static_cast<std::size_t>(b.resident)];
        if(!r.alive) continue;
        if(heard_.size()<island_.residents.size()) heard_.resize(island_.residents.size(),-1e9);
        heard_[static_cast<std::size_t>(b.resident)]=signal_clock_;
        if(!r.physical) {
            if(r.trip==Trip::Driving) continue;   // (at the wheel here: the car comes with the cars)
            materialise(r,b.position,npcs);
        }
        npcs.steer_resident(r.id,b.position,b.yaw,b.health,b.fleeing);
        r.body=b.position;
        if(b.health<=0) r.alive=false;
        else if(b.fleeing) {r.fear=1;r.shelter_until=std::max(r.shelter_until,clock_.minutes+config_.shelter_minutes);}
    }
}

void LifeSimulation::dispatch(int resident,Vector3 where) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size() || !std::isfinite(where.x) || !std::isfinite(where.z)) return;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(!r.alive) return;
    // An officer at the wheel pulls over and goes the rest of the way as before.
    if(r.trip==Trip::Driving && r.car>=0) {park_car(r.car,true);leave_car(r,false);}
    r.trip=Trip::Walk;
    r.from=position(r);r.depart=clock_.minutes;
    r.responding=true;r.response_target=where;r.fear=0;r.shelter_until=-1;
}

void LifeSimulation::release(int resident) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size()) return;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(!r.responding) return;
    const auto here=position(r);
    r.responding=false;r.from=here;r.depart=clock_.minutes;r.activity=Activity::Sleep;r.place=-1;
    replan(r);
}

void LifeSimulation::update(float real_dt,Vector3 player,characters::NpcSystem& npcs,bool paused) {
    if(island_.residents.empty() || paused || !std::isfinite(real_dt) || real_dt<=0 ||
        !std::isfinite(player.x) || !std::isfinite(player.z)) return;
    real_dt=std::min(real_dt,.25F);
    clock_.advance(real_dt,config_.time_scale);
    signal_clock_+=real_dt;
    // Round-robin re-planning: the whole island is revisited every replan_period seconds.
    const auto count=island_.residents.size();
    replan_budget_+=static_cast<float>(count)*real_dt/config_.replan_period;
    auto steps=std::min<std::size_t>(count,static_cast<std::size_t>(replan_budget_));
    replan_budget_-=static_cast<float>(steps);
    while(steps-->0) {replan(island_.residents[cursor_]);cursor_=(cursor_+1)%count;}
    update_traffic(real_dt,player,npcs);
    update_trains();
    bridge_clock_+=real_dt;
    if(bridge_clock_>=.25F) {bridge_clock_=0;sync_bodies(player,npcs);}
}

void LifeSimulation::hear(const sound::SoundBus& sounds) {
    for(const auto& event:sounds.events())
        if(event.serial>heard_up_to_ && event.kind==sound::SoundKind::Gunshot) report_gunfire(event.position,event.radius);
    heard_up_to_=sounds.latest();
}

bool LifeSimulation::imprison(int resident,Vector3 gate,double until) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size()) return false;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(!r.alive) return false;
    if(r.responding) release(resident);
    r.physical=false;r.trip=Trip::Walk;r.fear=0;r.shelter_until=-1;r.hospital_until=-1;
    r.jail_until=std::max(until,clock_.minutes+1);r.jail_at=gate;
    return true;
}

void LifeSimulation::set_free(int resident) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size()) return;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(r.jail_until>clock_.minutes) r.jail_until=clock_.minutes;
}

bool LifeSimulation::hospitalise(int resident,Vector3 door,double minutes) {
    if(resident<0 || static_cast<std::size_t>(resident)>=island_.residents.size()) return false;
    auto& r=island_.residents[static_cast<std::size_t>(resident)];
    if(!r.alive) return false;
    if(r.responding) release(resident);
    r.physical=false;r.trip=Trip::Walk;r.fear=0;r.shelter_until=-1;
    r.hospital_until=clock_.minutes+std::max(1.0,minutes);r.hospital_at=door;r.jail_until=-1;
    return true;
}

void LifeSimulation::report_gunfire(Vector3 position,float carry) {
    // Any real report clears the streets for hearing_radius; only a near-silent shot (the
    // crossbow) is limited to its own few metres.
    const float reach=carry<60 ? std::min(config_.hearing_radius,carry) : config_.hearing_radius;
    if(reach<=0 || !std::isfinite(position.x) || !std::isfinite(position.z)) return;
    for(auto& r:island_.residents) {
        if(!r.alive) continue;
        const float distance=flat_distance(this->position(r),position);
        if(distance>reach) continue;
        const float closeness=1-distance/reach;
        r.fear=std::max(r.fear,.3F+.7F*closeness);
        r.shelter_until=std::max(r.shelter_until,clock_.minutes+config_.shelter_minutes*(.5+.5*closeness));
        replan(r);
    }
}

// ---- La Levita
Vector3 LifeSimulation::station_stair(int station,int track) {
    namespace north=world::north;
    if(station<0 || static_cast<std::size_t>(station)>=north::stations.size()) return {};
    const float s=north::station_s(static_cast<std::size_t>(station));
    Vector2 h{};
    const Vector2 c=north::at(s,&h);
    // Station-local x across (+: right of the way the line runs, track 0's side), z along it: the
    // stair comes down beside its platform at the +z end (l_station.glb).
    const float x=(track==0 ? 1.0F : -1.0F)*7.6F,z=17.0F;
    const float wx=c.x+x*h.y+z*h.x,wz=c.y-x*h.x+z*h.y;
    return {wx,world::terrain::TerrainHeight::sample(wx,wz),wz};
}

bool LifeSimulation::plan_train(Resident& r,Vector3 from,Vector3 to) {
    namespace north=world::north;
    if(!levita_ || r.responding) return false;
    const float direct=flat_distance(from,to);
    if(direct<600) return false;
    // The stations nearest each end, a walk from both.
    const auto nearest=[&](Vector3 p,int& best) {
        float d=1e9F;best=-1;
        for(std::size_t i=0;i<north::stations.size();++i)
            for(const int track:{0,1})
                if(const float e=flat_distance(p,station_stair(static_cast<int>(i),track));e<d) {d=e;best=static_cast<int>(i);}
        return d;
    };
    int a=-1,b=-1;
    if(nearest(from,a)>420 || nearest(to,b)>420 || a==b) return false;
    const float sa=north::station_s(static_cast<std::size_t>(a)),sb=north::station_s(static_cast<std::size_t>(b));
    const float ahead=north::wrap(sb-sa);
    r.train_forward=ahead<=north::length()*.5F;
    r.train_from=a;r.train_to=b;
    const int track=r.train_forward ? 0 : 1;
    const float walk_in=flat_distance(from,station_stair(a,track)),walk_out=flat_distance(station_stair(b,track),to);
    // Worth it against the long way round on foot (or a lift).
    if(walk_in+walk_out>direct*.75F) return false;
    r.trip=Trip::Train;
    r.from=from;r.depart=clock_.minutes;
    r.arrive=clock_.minutes+travel_minutes(walk_in);
    schedule_train(r,r.arrive);
    return true;
}

void LifeSimulation::schedule_train(Resident& r,double at_station) const {
    namespace north=world::north;
    // A train every few minutes each way (island time): wait one to four, then the run there,
    // calling at the stations between (cruise, acceleration and dwell as world::north's trains).
    const auto roll=mix(static_cast<std::uint64_t>(r.id)*977+static_cast<std::uint64_t>(std::max(0.0,at_station)));
    r.board_at=at_station+1+static_cast<double>(roll%300)/100.0;
    const float sa=north::station_s(static_cast<std::size_t>(r.train_from)),sb=north::station_s(static_cast<std::size_t>(r.train_to));
    const float run=r.train_forward ? north::wrap(sb-sa) : north::wrap(sa-sb);
    int calls=0;
    for(std::size_t i=0;i<north::stations.size();++i) {
        const float s=north::station_s(i);
        const float d=r.train_forward ? north::wrap(s-sa) : north::wrap(sa-s);
        if(d>1 && d<run-1) ++calls;
    }
    const double seconds=run/north::cruise+(calls+1)*north::cruise/north::accel+calls*north::dwell;
    r.alight_at=r.board_at+seconds/60;
}

void LifeSimulation::update_trains() {
    if(!levita_) return;
    for(auto& r:island_.residents) {
        if(r.trip!=Trip::Train || r.physical || !r.alive) continue;
        // Late to the platform (a body that walked there): the next train.
        if(clock_.minutes>=r.arrive && r.board_at<r.arrive) schedule_train(r,r.arrive);
        if(clock_.minutes<r.alight_at || clock_.minutes<r.arrive) continue;
        // Off at the far station: down the stair and on foot the rest of the way.
        const Vector3 stair=station_stair(r.train_to,r.train_forward ? 0 : 1);
        r.trip=Trip::Walk;r.from=stair;r.depart=clock_.minutes;
        const Vector3 door=r.place>=0 ? island_.places[static_cast<std::size_t>(r.place)].door : stair;
        r.arrive=clock_.minutes+travel_minutes(flat_distance(stair,door));
        r.train_from=r.train_to=-1;
    }
}

std::vector<LifeSimulation::TrainRider> LifeSimulation::train_riders() const {
    std::vector<TrainRider> riders;
    if(!levita_) return riders;
    for(const auto& r:island_.residents) {
        if(r.trip!=Trip::Train || r.physical || !r.alive || r.train_from<0 || clock_.minutes<r.arrive) continue;
        const bool aboard=clock_.minutes>=r.board_at;
        riders.push_back({r.id,aboard ? r.train_to : r.train_from,r.train_forward ? 0 : 1,aboard});
    }
    return riders;
}

std::string LifeSimulation::describe(const Resident& r) const {
    std::string text=r.full_name()+", "+occupation_name(r.occupation);
    if(!r.alive) return text+" - dead";
    if(r.place<0) return text;
    const auto& place=island_.places[static_cast<std::size_t>(r.place)];
    const std::string town=island_.settlement_names[static_cast<std::size_t>(place.settlement)];
    // A pizzeria is a pub to the island's life (people eat there), but it is Picolando by name.
    const bool pizzeria=place.building_id.find("pizzeria")!=std::string::npos || place.model_id.find("pizzeria")!=std::string::npos;
    const std::string where=(r.place==r.home ? std::string("home") : place.kind==PlaceKind::Home ? std::string("a home") :
        pizzeria ? std::string("Picolando") : std::string("the ")+place_name(place.kind))+" in "+town;
    if(r.trip==Trip::Driving) return text+" - driving to "+where;
    if(r.trip==Trip::ToCar) return text+" - going to the car, for "+where;
    if(r.trip==Trip::Train && r.train_from>=0 && r.train_to>=0) {
        const std::string to=world::north::stations[static_cast<std::size_t>(r.train_to)].name;
        if(clock_.minutes<r.arrive) return text+" - walking to La Levita ("+world::north::stations[static_cast<std::size_t>(r.train_from)].name+"), for "+where;
        if(clock_.minutes<r.board_at) return text+" - waiting for La Levita to "+to+", for "+where;
        return text+" - on La Levita to "+to+", for "+where;
    }
    const bool moving=r.physical ? flat_distance(r.body,place.door)>8 && !inside_footprint(place,r.body) : travelling(r);
    if(moving) return text+" - on the way to "+where;
    if(r.activity==Activity::Work) return text+" - working at "+where+(r.commuter ? " (commutes from "+island_.settlement_names[static_cast<std::size_t>(r.settlement)]+")" : std::string());
    return text+" - "+activity_name(r.activity)+" ("+where+")";
}

const Resident* LifeSimulation::facing(Vector3 point,Vector3 forward,float max_distance) const {
    const float fl=std::hypot(forward.x,forward.z);
    if(fl<1e-4F) return nearest(point,max_distance);
    const float fx=forward.x/fl, fz=forward.z/fl;
    const Resident* best=nullptr;float best_score=1e9F;
    for(const auto& r:island_.residents) {
        if(!r.physical) continue;
        const Vector3 at=position(r);
        const float dx=at.x-point.x, dz=at.z-point.z, distance=std::hypot(dx,dz);
        if(distance>max_distance) continue;
        const float along=distance>1e-3F ? (dx*fx+dz*fz)/distance : 1.0F;
        const float score=distance*(1.6F-along);
        if(score<best_score) {best_score=score;best=&r;}
    }
    return best;
}

const Resident* LifeSimulation::nearest(Vector3 point,float max_distance,bool physical_only) const {
    const Resident* best=nullptr;float best_distance=max_distance;
    for(const auto& r:island_.residents) {
        if(physical_only && !r.physical) continue;
        const float distance=flat_distance(position(r),point);
        if(distance<=best_distance) {best_distance=distance;best=&r;}
    }
    return best;
}

LifeStats LifeSimulation::stats() const {
    LifeStats s;s.population=static_cast<int>(island_.residents.size());
    for(const auto& r:island_.residents) {
        if(!r.alive) continue;
        ++s.alive;s.physical+=r.physical;s.sheltering+=r.activity==Activity::Shelter;
        if(indoors(r)) ++s.indoors; else if(!r.physical && travelling(r)) ++s.travelling;
    }
    return s;
}

int LifeSimulation::seat_cast(const std::vector<Verdan>& cast) {
    return seat_verdans(island_,cast);
}
}
