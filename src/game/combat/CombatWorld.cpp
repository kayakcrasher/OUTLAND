#include "outland/game/combat/CombatWorld.hpp"
#include "outland/world/Policio.hpp"
#include "outland/world/assets/VerdaGeometry.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/StaticGeometry.hpp"
#ifdef OUTLAND_BANKA
#include "outland/game/banka/Bank.hpp"
#endif
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace outland::game::combat {
namespace {
Vector3 add(Vector3 a, Vector3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
Vector3 sub(Vector3 a, Vector3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
Vector3 mul(Vector3 a, float s) { return {a.x*s,a.y*s,a.z*s}; }
float dot(Vector3 a, Vector3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
Vector3 cross(Vector3 a, Vector3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
Vector3 normalized(Vector3 v) {
    const float length=std::sqrt(dot(v,v));
    return length>0.000001F ? mul(v,1.0F/length) : Vector3{0,1,0};
}

bool box(Vector3 start, Vector3 end, Vector3 minimum, Vector3 maximum, float& fraction, Vector3& normal) {
    const auto delta=sub(end,start);
    const float origin[3]{start.x,start.y,start.z}, direction[3]{delta.x,delta.y,delta.z};
    const float lo[3]{minimum.x,minimum.y,minimum.z}, hi[3]{maximum.x,maximum.y,maximum.z};
    float enter=0,exit=1;normal={0,1,0};
    for(int axis=0;axis<3;++axis) {
        if(std::abs(direction[axis])<0.000001F) {
            if(origin[axis]<lo[axis] || origin[axis]>hi[axis]) return false;
            continue;
        }
        float a=(lo[axis]-origin[axis])/direction[axis], b=(hi[axis]-origin[axis])/direction[axis];
        const float sign=direction[axis]>0 ? -1.0F : 1.0F;
        if(a>b) std::swap(a,b);
        if(a>enter) {
            enter=a;normal={0,0,0};
            if(axis==0)normal.x=sign;
            if(axis==1)normal.y=sign;
            if(axis==2)normal.z=sign;
        }
        exit=std::min(exit,b);
        if(enter>exit) return false;
    }
    fraction=enter;return true;
}

bool triangle(Vector3 start, Vector3 end, Vector3 a, Vector3 b, Vector3 c,
              float& fraction, Vector3& normal) {
    const auto direction=sub(end,start), e1=sub(b,a), e2=sub(c,a);
    const auto p=cross(direction,e2);
    const float det=dot(e1,p);
    if(std::abs(det)<0.000001F) return false;
    const auto s=sub(start,a);
    const float u=dot(s,p)/det;
    if(u<0 || u>1) return false;
    const auto q=cross(s,e1);
    const float v=dot(direction,q)/det;
    if(v<0 || u+v>1) return false;
    fraction=dot(e2,q)/det;
    if(fraction<0 || fraction>1) return false;
    normal=normalized(cross(e1,e2));
    if(dot(normal,direction)>0) normal=mul(normal,-1);
    return true;
}

Vector3 local(Vector3 point, Vector3 origin, float yaw) {
    const auto p=sub(point,origin);
    return {p.x*std::cos(yaw)-p.z*std::sin(yaw),p.y,p.x*std::sin(yaw)+p.z*std::cos(yaw)};
}
Vector3 world_normal(Vector3 n, float yaw) {
    return {n.x*std::cos(yaw)+n.z*std::sin(yaw),n.y,-n.x*std::sin(yaw)+n.z*std::cos(yaw)};
}

bool trunk(Vector3 start, Vector3 end, Vector3 base, float radius, float height,
           float& fraction, Vector3& normal) {
    const auto s=sub(start,base),d=sub(end,start);
    const float a=d.x*d.x+d.z*d.z, b=2*(s.x*d.x+s.z*d.z), c=s.x*s.x+s.z*s.z-radius*radius;
    float enter=0,exit=1;
    if(a<0.000001F) { if(c>0) return false; }
    else {
        const float det=b*b-4*a*c;
        if(det<0) return false;
        enter=std::max(enter,(-b-std::sqrt(det))/(2*a));
        exit=std::min(exit,(-b+std::sqrt(det))/(2*a));
    }
    if(std::abs(d.y)<0.000001F) { if(s.y<0 || s.y>height) return false; }
    else {
        float low=-s.y/d.y,high=(height-s.y)/d.y;
        if(low>high)std::swap(low,high);
        enter=std::max(enter,low);exit=std::min(exit,high);
    }
    if(enter>exit) return false;
    fraction=enter;
    const auto point=add(s,mul(d,enter));
    normal=point.y<.001F ? Vector3{0,-1,0}
          : point.y>height-.001F ? Vector3{0,1,0} : normalized({point.x,0,point.z});
    return true;
}
}


// The segment index: every building and static asset, each listed in the 16 m grid cells its
// broad-phase square (position +- reach, the same square trace_segment's XZ test uses) overlaps.
// A trace visits only the cells its line crosses, collects what is listed there, and tests those in
// the island's own order - so the answer is exactly the full scan's, without touching thousands of
// assets per line of sight. Assets the broad phase never skips (no footprint) and vehicles (they
// move) are checked on every trace. The grid rebuilds when the region's vectors change, on
// WorldCollision::invalidate_index(), or when update() finds static geometry moved in place.
struct CombatWorld::SegmentIndex {
    static constexpr float cell = 16;
    struct Entry { std::uint32_t settlement, item; bool building; };
    // An entry's broad-phase square as indexed (x0 > x1: none, tested on every trace).
    struct Square { float x0, z0, x1, z1; bool operator==(const Square&) const = default; };
    const world::VerdaRegion* region{nullptr};
    std::size_t signature{0};
    unsigned generation{0};
    std::uint64_t epoch{0}, checked_epoch{0};
    std::size_t cursor{0};                 // the rolling check's place
    bool stale{false};
    int x0{0}, z0{0}, nx{0}, nz{0};
    std::vector<Entry> entries;            // the island's order: per settlement, buildings then assets
    std::vector<Square> squares;           // per entry
    std::vector<std::uint32_t> offsets;    // per cell, into items (nx*nz+1)
    std::vector<std::uint32_t> items;      // entry numbers, ascending within a cell
    std::vector<std::uint32_t> always;     // entry numbers tested on every trace, ascending
    std::vector<std::uint32_t> stamp;      // per entry: the last query that collected it
    std::vector<std::uint32_t> found;      // scratch
    std::uint32_t query{0};

    static std::size_t signature_of(const world::VerdaRegion& region) {
        std::size_t h = region.settlements().size();
        for (const auto& town : region.settlements()) {
            h = h * 1000003 + town.buildings.size();
            h = h * 31 + reinterpret_cast<std::uintptr_t>(town.buildings.data());
            h = h * 1000003 + town.assets.size();
            h = h * 31 + reinterpret_cast<std::uintptr_t>(town.assets.data());
        }
        return h;
    }
    static Square around(Vector3 at, float reach) { return {at.x - reach, at.z - reach, at.x + reach, at.z + reach}; }
    static Square square_of(const world::Building& b) { return around(b.position, std::abs(b.size.x) + std::abs(b.size.z) + 2); }
    // Vehicles move and footprint-less assets are never skipped by the broad phase: no square.
    static Square square_of(const world::WorldAsset& a) {
        if (!a.vehicle.definition.empty() || !(a.size.x > 0 && a.size.z > 0)) return {1, 1, 0, 0};
        return around(a.position, std::abs(a.size.x) + std::abs(a.size.z) + 2);
    }
    Square live_square(std::size_t e) const {
        const auto& entry = entries[e];
        const auto& town = region->settlements()[entry.settlement];
        return entry.building ? square_of(town.buildings[entry.item]) : square_of(town.assets[entry.item]);
    }

    void rebuild(const world::VerdaRegion& from) {
        region = &from; signature = signature_of(from); stale = false; cursor = 0;
        generation = world::physics::static_geometry_generation();
        entries.clear(); squares.clear(); always.clear(); items.clear(); offsets.clear();
        float lo_x = std::numeric_limits<float>::max(), lo_z = lo_x, hi_x = -lo_x, hi_z = -lo_x;
        const auto& towns = from.settlements();
        const auto add = [&](std::size_t s, std::size_t i, bool building, Square q) {
            entries.push_back({static_cast<std::uint32_t>(s), static_cast<std::uint32_t>(i), building});
            squares.push_back(q);
            if (q.x0 > q.x1) {always.push_back(static_cast<std::uint32_t>(entries.size() - 1)); return;}
            lo_x = std::min(lo_x, q.x0); hi_x = std::max(hi_x, q.x1);
            lo_z = std::min(lo_z, q.z0); hi_z = std::max(hi_z, q.z1);
        };
        for (std::size_t s = 0; s < towns.size(); ++s) {
            for (std::size_t i = 0; i < towns[s].buildings.size(); ++i) add(s, i, true, square_of(towns[s].buildings[i]));
            for (std::size_t i = 0; i < towns[s].assets.size(); ++i) add(s, i, false, square_of(towns[s].assets[i]));
        }
        stamp.assign(entries.size(), 0); query = 0;
        if (lo_x > hi_x) {nx = nz = 0; offsets.assign(1, 0); return;}
        x0 = static_cast<int>(std::floor(lo_x / cell)); z0 = static_cast<int>(std::floor(lo_z / cell));
        nx = static_cast<int>(std::floor(hi_x / cell)) - x0 + 1; nz = static_cast<int>(std::floor(hi_z / cell)) - z0 + 1;
        const auto cells_of = [&](const Square& q, auto&& each) {
            if (q.x0 > q.x1) return;
            const int cx0 = static_cast<int>(std::floor(q.x0 / cell)) - x0, cx1 = static_cast<int>(std::floor(q.x1 / cell)) - x0;
            const int cz0 = static_cast<int>(std::floor(q.z0 / cell)) - z0, cz1 = static_cast<int>(std::floor(q.z1 / cell)) - z0;
            for (int x = cx0; x <= cx1; ++x) for (int z = cz0; z <= cz1; ++z) each(static_cast<std::size_t>(x) * static_cast<std::size_t>(nz) + static_cast<std::size_t>(z));
        };
        offsets.assign(static_cast<std::size_t>(nx) * static_cast<std::size_t>(nz) + 1, 0);
        for (const auto& q : squares) cells_of(q, [&](std::size_t c) { ++offsets[c + 1]; });
        for (std::size_t c = 1; c < offsets.size(); ++c) offsets[c] += offsets[c - 1];
        items.resize(offsets.back());
        std::vector<std::uint32_t> fill(offsets.begin(), offsets.end() - 1);
        for (std::uint32_t e = 0; e < squares.size(); ++e) cells_of(squares[e], [&](std::size_t c) { items[fill[c]++] = e; });
    }
    // Once per frame (update()), an eighth of the entries are compared with what was indexed, so
    // something moved in place without invalidate_index() is picked up within eight frames.
    void verify_slice() {
        if (!region || entries.empty()) return;
        const std::size_t n = std::max<std::size_t>(256, entries.size() / 8);
        for (std::size_t k = 0; k < n && !stale; ++k, ++cursor) {
            if (cursor >= entries.size()) cursor = 0;
            if (!(live_square(cursor) == squares[cursor])) stale = true;
        }
    }
    void ensure(const world::VerdaRegion& from) {
        if (region != &from || stale || signature != signature_of(from) || generation != world::physics::static_geometry_generation()) {
            rebuild(from); checked_epoch = epoch; return;
        }
        if (checked_epoch != epoch) {checked_epoch = epoch; verify_slice(); if (stale) rebuild(from);}
    }
    // Entry numbers whose square the XZ line start..end might cross, ascending (the island's order).
    const std::vector<std::uint32_t>& collect(Vector3 start, Vector3 end, bool everything=false) {
        found.clear();
        if (everything) {for (std::uint32_t e = 0; e < entries.size(); ++e) found.push_back(e); return found;}
        if (++query == 0) {std::fill(stamp.begin(), stamp.end(), 0); query = 1;}
        const auto take = [&](std::uint32_t e) { if (stamp[e] != query) {stamp[e] = query; found.push_back(e);} };
        for (const auto e : always) take(e);
        if (nx > 0) {
            // Conservative cover: every column the line spans, and within it the rows the line's
            // stretch over that column (padded) spans.
            constexpr float pad = .05F;
            const float ax = start.x, az = start.z, dx = end.x - start.x, dz = end.z - start.z;
            const int cx_lo = std::max(0, static_cast<int>(std::floor((std::min(ax, ax + dx) - pad) / cell)) - x0);
            const int cx_hi = std::min(nx - 1, static_cast<int>(std::floor((std::max(ax, ax + dx) + pad) / cell)) - x0);
            for (int cx = cx_lo; cx <= cx_hi; ++cx) {
                float t0 = 0, t1 = 1;
                if (std::abs(dx) > 1e-6F) {
                    const float left = static_cast<float>(cx + x0) * cell - pad, right = left + cell + 2 * pad;
                    float ta = (left - ax) / dx, tb = (right - ax) / dx;
                    if (ta > tb) std::swap(ta, tb);
                    t0 = std::max(0.0F, ta); t1 = std::min(1.0F, tb);
                    if (t0 > t1) continue;
                }
                const float za = az + dz * t0, zb = az + dz * t1;
                const int cz_lo = std::max(0, static_cast<int>(std::floor((std::min(za, zb) - pad) / cell)) - z0);
                const int cz_hi = std::min(nz - 1, static_cast<int>(std::floor((std::max(za, zb) + pad) / cell)) - z0);
                for (int cz = cz_lo; cz <= cz_hi; ++cz) {
                    const std::size_t c = static_cast<std::size_t>(cx) * static_cast<std::size_t>(nz) + static_cast<std::size_t>(cz);
                    for (std::uint32_t k = offsets[c]; k < offsets[c + 1]; ++k) take(items[k]);
                }
            }
        }
        std::sort(found.begin(), found.end());
        return found;
    }
};

CombatWorld::CombatWorld(const world::VerdaRegion& region) : index_(std::make_shared<SegmentIndex>()), region_(region) { reset_targets(); }

std::size_t CombatWorld::indexed_entries() const { index_->ensure(region_); return index_->entries.size(); }

void CombatWorld::reset_targets() {
    for(std::size_t i=0;i<targets_.size();++i) {
        const float x=(static_cast<float>(i)-4)*4;
        targets_[i]={{x,world::terrain::TerrainHeight::sample(x,-18)+1,-18},100,0};
    }
}

void CombatWorld::update(float dt, bool respawn) {
    ++index_->epoch;   // a new frame: the segment index checks once that nothing static moved
    if(!respawn) return;
    for(auto& target:targets_) {
        if(target.health<=0) {
            target.reset_timer-=std::max(0.0F,dt);
            if(target.reset_timer<=0) { target.health=100;target.reset_timer=0; }
        }
    }
}

void CombatWorld::damage_target(int index, float damage) {
    if(index<0 || index>=static_cast<int>(targets_.size()) || damage<=0) return;
    auto& target=targets_[static_cast<std::size_t>(index)];
    if(target.health<=0) return;
    target.health=std::max(0.0F,target.health-damage);
    if(target.health==0) target.reset_timer=4.0F;
}

void CombatWorld::damage_hit(const BulletHit& hit,float damage,Vector3 attacker) {
    if((hit.kind==HitKind::Vehicle || hit.kind==HitKind::VehicleWindow || hit.kind==HitKind::VehicleOccupant) && vehicle_damage_)vehicle_damage_(hit,damage);
    else if(hit.kind==HitKind::Target && hit.target>=drill_base) { if(drill_hit_) drill_hit_(hit.target-drill_base,hit.headshot); }
    else if(hit.kind==HitKind::Target) damage_target(hit.target,damage);
    else if(hit.kind==HitKind::Npc && actor_damage_) actor_damage_(hit.target,damage,attacker);
}

BulletHit CombatWorld::trace_segment(Vector3 start, Vector3 end,bool actors,bool targets,bool vehicles) const {
    BulletHit best;
    const auto delta=sub(end,start);
    const auto record=[&](HitKind kind,float t,Vector3 normal,int target=-1) {
        if(t>=0 && t<=best.fraction && (!best.hit() || t<best.fraction)) {
            best={kind,t,add(start,mul(delta,t)),normal,target,false};
        }
    };
    float t=0;Vector3 n{};
    const float ground=world::terrain::TerrainHeight::sample(0,0);
    if(training_range_ && box(start,end,{-2,ground,-2},{2,ground+3,2},t,n)) record(HitKind::Structure,t,n);
    const auto test_building=[&](const world::Building& building) {
            // Cheap conservative XZ broad phase before terrain samples and rotated wall tests.
            const float reach=std::abs(building.size.x)+std::abs(building.size.z)+2;
            if(std::max(start.x,end.x)<building.position.x-reach || std::min(start.x,end.x)>building.position.x+reach ||
               std::max(start.z,end.z)<building.position.z-reach || std::min(start.z,end.z)>building.position.z+reach) return;
            const float yaw=building.rotation_y*DEG2RAD;
            const Vector3 origin{building.position.x,
                world::terrain::TerrainHeight::sample(building.position.x,building.position.z),building.position.z};
            const auto a=local(start,origin,yaw),b=local(end,origin,yaw);
            const auto size=building.size;
            if(box(a,b,{-size.x*.5F-.125F,0,-size.z*.5F-.125F},
                       {size.x*.5F+.125F,.44F,size.z*.5F+.125F},t,n))
                record(HitKind::Building,t,world_normal(n,yaw));
            // The shell VerdanArchitecture draws: solid back/side walls, and a front wall with
            // a real doorway and two real window openings that bullets and sight pass through.
            const float hw=size.x*.5F,hd=size.z*.5F,wall=.12F,top=size.y+.44F;
            const auto wall_box=[&](Vector3 lo,Vector3 hi){if(box(a,b,lo,hi,t,n))record(HitKind::Building,t,world_normal(n,yaw));};
            wall_box({-hw,.44F,hd-wall},{hw,top,hd+wall});
            wall_box({-hw-wall,.44F,-hd},{-hw+wall,top,hd});
            wall_box({hw-wall,.44F,-hd},{hw+wall,top,hd});
            constexpr float window_half=.625F,door_half=.725F,door_top=.44F+2.35F;
            constexpr float sill=.44F+(1.75F-.44F)-1.35F*.5F,lintel=.44F+(1.75F-.44F)+1.35F*.5F;
            const float window_x=size.x*.29F;
            const auto front=[&](float x0,float x1,float y0,float y1){if(x1>x0 && y1>y0)wall_box({x0,y0,-hd-wall},{x1,y1,-hd+wall});};
            front(-hw,-window_x-window_half,.44F,top);
            front(-window_x+window_half,-door_half,.44F,top);
            front(door_half,window_x-window_half,.44F,top);
            front(window_x+window_half,hw,.44F,top);
            for(const float x:{-window_x,window_x}) {front(x-window_half,x+window_half,.44F,sill);front(x-window_half,x+window_half,lintel,top);}
            front(-door_half,door_half,door_top,top);
            wall_box({-hw,top-.12F,-hd},{hw,top,hd}); // ceiling
            // Match pitched roof geometry rather than allowing shots through roof slopes.
            if(box(a,b,{-size.x*.5F-.35F,size.y+.44F,-size.z*.5F-.35F},
                       {size.x*.5F+.35F,size.y+.44F+size.x*.22F,size.z*.5F+.35F},t,n)) {
                const auto roof=world::assets::roof_vertices({0,.44F,0},size);
                for(const auto& face:world::assets::roof_faces)
                    if(triangle(a,b,roof[face[0]],roof[face[1]],roof[face[2]],t,n))
                        record(HitKind::Building,t,world_normal(n,yaw));
            }
    };
    const auto test_asset=[&](const world::WorldAsset& asset) {
            if(!asset.vehicle.definition.empty())return;
            if(!asset.collision)return;
            const float reach=std::abs(asset.size.x)+std::abs(asset.size.z)+2;
            if(asset.size.x>0 && asset.size.z>0 &&
               (std::max(start.x,end.x)<asset.position.x-reach || std::min(start.x,end.x)>asset.position.x+reach ||
                std::max(start.z,end.z)<asset.position.z-reach || std::min(start.z,end.z)>asset.position.z+reach)) return;
            if(!asset.model_path.empty()){const float yaw=asset.rotation_y*DEG2RAD;const auto a=local(start,asset.position,yaw),b=local(end,asset.position,yaw);
                if(const auto* mesh=world::physics::MeshCollisionLibrary::get(asset.model_path)) {
                    float f=best.hit() ? best.fraction : 1.0F;Vector3 mesh_normal{};
                    if(mesh->segment(a,b,f,mesh_normal))record(HitKind::Structure,f,world_normal(mesh_normal,yaw));
                    return;
                }
                if(box(a,b,{-asset.size.x*.5F,0,-asset.size.z*.5F},{asset.size.x*.5F,asset.size.y,asset.size.z*.5F},t,n))record(HitKind::Structure,t,world_normal(n,yaw));
                return;
            }
            if(asset.type!=world::AssetType::Tree) return;
            const float scale=.85F+world::assets::variation(static_cast<int>(asset.position.x),
                static_cast<int>(asset.position.z),5)*.45F;
            Vector3 base=asset.position;base.y=world::terrain::TerrainHeight::sample(base.x,base.z);
            if(trunk(start,end,base,.35F*scale,3.5F*scale,t,n)) record(HitKind::Tree,t,n);
    };
    // Only what the line passes near, in the island's order (as the full scan visited it).
    index_->ensure(region_);
    const auto& towns=region_.settlements();
    for(const auto e:index_->collect(start,end,exhaustive_)) {
        const auto& entry=index_->entries[e];
        const auto& town=towns[entry.settlement];
        if(entry.building) test_building(town.buildings[entry.item]);
        else test_asset(town.assets[entry.item]);
    }
    if(targets && training_range_) for(std::size_t i=0;i<targets_.size();++i) {
        const auto& target=targets_[i];
        if(target.health<=0)continue;
        if(box(start,end,sub(target.center,{.5F,1,.25F}),add(target.center,{.5F,1,.25F}),t,n)) {
            record(HitKind::Target,t,n,static_cast<int>(i));
            if(best.target==static_cast<int>(i)) best.headshot=best.position.y>target.center.y+.5F;
        }
    }
    if(targets && drill_trace_) {
        auto drill=drill_trace_(start,end);
        if(drill.hit() && drill.fraction>=0 && drill.fraction<=1 && (!best.hit() || drill.fraction<best.fraction)) {
            drill.target+=drill_base;best=drill;
        }
    }
    if(actors && actor_trace_) {
        const auto actor=actor_trace_(start,end);
        if(actor.hit() && actor.fraction>=0 && actor.fraction<=1 && (!best.hit() || actor.fraction<best.fraction)) best=actor;
    }
    if(vehicles && vehicle_trace_) {
        const auto hit=vehicle_trace_(start,end,actors);
        if(hit.hit()&&hit.fraction>=0&&hit.fraction<=1&&(!best.hit()||hit.fraction<best.fraction))best=hit;
    }
    // Sample each swept segment, then bisect first ground contact.
    const float length=std::sqrt(dot(delta,delta));
    const int samples=std::max(1,static_cast<int>(std::ceil(length*best.fraction/.5F)));
    // (Under the Policio's headquarters the ground is the basement's floor: world::policio.)
    const auto clearance=[&](float f) {
        const auto p=add(start,mul(delta,f));
        if(world::policio::in_cellar(p.x,p.z)) return p.y-world::policio::cellar_floor();
#ifdef OUTLAND_BANKA
        if(banka::in_vault(p.x,p.z)) return p.y-banka::vault_floor();   // (the hall's own floor lies over it)
#endif
        return p.y-world::terrain::TerrainHeight::sample(p.x,p.z);
    };
    if(clearance(0)<=0)record(HitKind::Ground,0,{0,1,0});
    else for(int i=1;i<=samples;++i) {
        float high=best.fraction*static_cast<float>(i)/samples;
        if(clearance(high)>0)continue;
        float low=best.fraction*static_cast<float>(i-1)/samples;
        for(int iteration=0;iteration<9;++iteration) {
            const float mid=(low+high)*.5F;
            if(clearance(mid)>0)low=mid;else high=mid;
        }
        const auto p=add(start,mul(delta,high));
        const float hx=world::terrain::TerrainHeight::sample(p.x+.1F,p.z)-
                       world::terrain::TerrainHeight::sample(p.x-.1F,p.z);
        const float hz=world::terrain::TerrainHeight::sample(p.x,p.z+.1F)-
                       world::terrain::TerrainHeight::sample(p.x,p.z-.1F);
        record(HitKind::Ground,high,normalized({-hx,.2F,-hz}));
        break;
    }
    return best;
}

} // namespace outland::game::combat
