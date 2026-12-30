#include "outland/characters/NpcSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/game/sound/SoundBus.hpp"
#include "outland/world/GameplayMarker.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
namespace outland::characters {
namespace {
constexpr float bot_draw_distance=320;
void animate(NpcInstance& actor,float dt) {
    float speed=-1;
    if(actor.animated && dt>0) speed=std::hypot(actor.position.x-actor.animated_position.x,actor.position.z-actor.animated_position.z)/dt;
    actor.animated_position=actor.position;actor.animated=true;
    actor.animation.advance(NpcBehavior::animation(actor.state),dt,speed);
}
}
NpcSystem::NpcSystem() {
    tuning_[static_cast<std::size_t>(CharacterPool::Emergency)].health=120;
    auto& hostile=tuning_[static_cast<std::size_t>(CharacterPool::Hostile)];
    hostile.movement_speed=2;hostile.detection_radius=25;hostile.attack_damage=15;
    auto& creature=tuning_[static_cast<std::size_t>(CharacterPool::Creature)];
    creature.movement_speed=2.8F;creature.detection_radius=30;creature.reaction_delay=.3F;
    creature.health=140;creature.attack_range=1.8F;creature.attack_damage=18;
}
const NpcTuning& NpcSystem::tuning(CharacterPool pool) const {return tuning_.at(static_cast<std::size_t>(pool));}
void NpcSystem::configure(CharacterPool pool,NpcTuning value) {
    value.sanitize();tuning_.at(static_cast<std::size_t>(pool))=value;
    for(auto& actor:actors_) if(actor.pool==pool) actor.health=std::min(actor.health,value.health);
}
void NpcSystem::reset_session() {
    events_={};player_threat_timer_=0;heard_up_to_=0;
    std::erase_if(actors_,[](const NpcInstance& actor){return actor.resident>=0 || actor.bot>=0;});
    for(auto& actor:actors_) {
        actor.position=actor.spawn_position;actor.yaw_degrees=actor.spawn_yaw;
        actor.health=tuning(actor.pool).health;actor.state=NpcState::Idle;
        actor.active=actor.visible=false;actor.state_time=actor.decision_clock=actor.reaction_clock=actor.threat_timer=actor.attack_clock=0;
        actor.random_state=character_seed(actor.spawn_key)|1;
        actor.animation={};actor.animated=false;actor.follower.reset();
    }
}
void NpcSystem::reconcile(const world::VerdaRegion& region,const CharacterRegistry& registry) {
    std::unordered_map<std::string,std::size_t> previous;
    for(std::size_t i=0;i<actors_.size();++i) previous.emplace(actors_[i].spawn_key,i);
    std::vector<NpcInstance> next;
    std::unordered_set<std::string> seen;
    for(auto& actor:actors_) if(actor.resident>=0 || actor.bot>=0) next.push_back(std::move(actor));
    for(const auto& settlement:region.settlements()) for(const auto& marker:settlement.gameplay_markers) {
        if(!marker.enabled || marker.type!=world::GameplayMarkerType::NpcSpawn) continue;
        if(!std::isfinite(marker.position.x) || !std::isfinite(marker.position.y) ||
            !std::isfinite(marker.position.z) || !std::isfinite(marker.rotation_y)) continue;
        const std::string key=std::to_string(settlement.id.size())+":"+settlement.id+marker.id;
        if(!seen.insert(key).second) continue;
        const auto pool=npc_pool_for_marker(marker.id);
        const auto* definition=registry.choose(pool,character_seed(key));
        if(!definition) continue;
        NpcInstance actor;
        const auto old=previous.find(key);
        if(old!=previous.end() && actors_[old->second].resident<0 && actors_[old->second].character_id==definition->id) actor=std::move(actors_[old->second]);
        else {
            actor.spawn_key=key;actor.character_id=definition->id;actor.pool=pool;
            actor.health=tuning(pool).health;actor.random_state=character_seed(key)|1;
            actor.position=marker.position;actor.yaw_degrees=marker.rotation_y;
        }
        if(Vector3DistanceSqr(actor.spawn_position,marker.position)>.000001F || actor.spawn_yaw!=marker.rotation_y) {
            actor.position=marker.position;actor.yaw_degrees=marker.rotation_y;actor.waypoint=marker.position;
            if(actor.state!=NpcState::Dead) {actor.state=NpcState::Idle;actor.state_time=0;}
        }
        actor.spawn_position=marker.position;actor.spawn_yaw=marker.rotation_y;
        next.push_back(std::move(actor));
    }
    actors_=std::move(next);
}
void NpcSystem::update(float dt,const NpcContext& input,const world::VerdaRegion& region) {
    events_={};
    if(!std::isfinite(dt) || dt<=0 || !std::isfinite(input.player_position.x) ||
        !std::isfinite(input.player_position.y) || !std::isfinite(input.player_position.z)) return;
    dt=std::min(dt,.25F);
    NpcContext context=input;
    if(context.threatening) player_threat_timer_=1.5F;
    else player_threat_timer_=std::max(0.0F,player_threat_timer_-dt);
    context.threatening=player_threat_timer_>0;
    if(context.sounds && !context.paused) hear(*context.sounds);
    clock_+=dt;
    NpcEnvironment environment;
    environment.find_path=path_finder_;environment.now=clock_;
    environment.move=[&](Vector3 current,Vector3 desired) {
        // Small collision substeps prevent fast creatures tunnelling through thin walls.
        const int steps=std::max(1,static_cast<int>(std::ceil(Vector3Distance(current,desired)/.2F)));
        const auto origin=current;
        for(int i=1;i<=steps;++i) {
            const auto target=Vector3Lerp(origin,desired,static_cast<float>(i)/steps);
            current=world::physics::WorldCollision::resolve_body_movement(current,target,current.y,region,.35F);
        }
        current.y=world::physics::WorldCollision::ground_height(current,current.y,region);
        // Nobody walks off a quay's edge, a mole or a roof: a step that would drop them more than
        // their own height is not taken (a lighthouse keeper shuffling at the end of the mole fell
        // to the harbour bed). Only while they stand on ground; one already falling still lands.
        if(current.y<origin.y-1.5F &&
           std::abs(world::physics::WorldCollision::ground_height(origin,origin.y,region)-origin.y)<.5F) return origin;
        return current;
    };
    for(auto& actor:actors_) {
        const auto& settings=tuning(actor.pool);
        const float distance_sq=Vector3DistanceSqr(actor.position,context.player_position);
        if(actor.bot>=0) {
            // Bots fight at rifle range, so their bodies stay visible well beyond civilians.
            actor.visible=distance_sq<=bot_draw_distance*bot_draw_distance;actor.active=true;
            if(!context.paused) animate(actor,dt);
            continue;
        }
        if(actor.mirrored) {
            actor.visible=actor.active=true;
            if(!context.paused) animate(actor,dt);
            continue;
        }
        actor.visible=distance_sq<=settings.despawn_distance*settings.despawn_distance;
        // Residents exist physically only while game::life keeps them near the player.
        if(actor.resident>=0) actor.active=true;
        else if(!actor.visible) actor.active=false;
        else if(!actor.active && distance_sq<=settings.activation_distance*settings.activation_distance) actor.active=true;
        if(context.paused || !actor.active) {actor.decision_clock=0;actor.animated=false;continue;}
        if(actor.state!=NpcState::Dead) {
            actor.decision_clock+=dt;
            constexpr float interval=.1F; // 10Hz decisions; no catch-up burst for sleeping actors.
            while(actor.decision_clock>=interval) {
                actor.decision_clock-=interval;
                const float damage=NpcBehavior::tick(actor,settings,interval,context,environment);
                if(damage>0) {events_.player_damage+=damage;++events_.attacks;events_.player_damage_from=actor.position;}
                if(actor.fired) {
                    actor.fired=false;
                    events_.shots.push_back({Vector3Add(actor.position,{0,1.45F,0}),actor.shot_at,damage>0,actor.resident});
                }
            }
        }
        animate(actor,dt);
    }
}
bool NpcSystem::damage(std::size_t index,float amount,Vector3 attacker) {
    if(index>=actors_.size() || !std::isfinite(amount) || amount<=0 ||
        !std::isfinite(attacker.x) || !std::isfinite(attacker.y) || !std::isfinite(attacker.z)) return false;
    auto& actor=actors_[index];
    if(actor.bot>=0) return false; // the bot's owner applies its damage
    if(actor.state==NpcState::Dead || actor.health<=0) return false;
    actor.health=std::max(0.0F,actor.health-amount);
    actor.threat_position=attacker;actor.threat_timer=tuning(actor.pool).memory_seconds;actor.state_time=0;
    actor.state=actor.health==0 ? NpcState::Dead :
        (actor.pool==CharacterPool::Hostile || actor.pool==CharacterPool::Creature ? NpcState::Chase :
         actor.police ? (actor.armed ? NpcState::Chase : NpcState::Idle) : NpcState::Flee);
    actor.animation.advance(NpcBehavior::animation(actor.state),0);
    return true;
}
NpcHit NpcSystem::trace_segment(Vector3 start,Vector3 end) const {
    NpcHit best;
    if(!std::isfinite(start.x) || !std::isfinite(start.y) || !std::isfinite(start.z) ||
        !std::isfinite(end.x) || !std::isfinite(end.y) || !std::isfinite(end.z)) return best;
    const auto delta=Vector3Subtract(end,start);
    for(std::size_t i=0;i<actors_.size();++i) {
        const auto& actor=actors_[i];
        if((!actor.visible && actor.bot<0) || actor.hidden || actor.health<=0 || actor.state==NpcState::Dead) continue;
        const auto p=actor.position;
        const float lo[3]{p.x-.35F,p.y,p.z-.35F}, hi[3]{p.x+.35F,p.y+1.85F,p.z+.35F};
        const float origin[3]{start.x,start.y,start.z}, direction[3]{delta.x,delta.y,delta.z};
        float enter=0,exit=1;Vector3 normal{0,1,0};bool hit=true;
        for(int axis=0;axis<3;++axis) {
            if(std::abs(direction[axis])<.000001F) {if(origin[axis]<lo[axis] || origin[axis]>hi[axis]) hit=false;continue;}
            float a=(lo[axis]-origin[axis])/direction[axis], b=(hi[axis]-origin[axis])/direction[axis];
            if(a>b) std::swap(a,b);
            if(a>enter) {enter=a;normal={0,0,0};if(axis==0) normal.x=direction[axis]>0 ? -1.0F:1.0F;
                if(axis==1) normal.y=direction[axis]>0 ? -1.0F:1.0F;
                if(axis==2) normal.z=direction[axis]>0 ? -1.0F:1.0F;}
            exit=std::min(exit,b);if(enter>exit) hit=false;
        }
        if(hit && enter>=0 && enter<=1 && (best.actor<0 || enter<best.fraction)) {
            const auto point=Vector3Add(start,Vector3Scale(delta,enter));
            best={static_cast<int>(i),enter,point,normal,point.y>p.y+1.45F,point.y<p.y+.85F};
        }
    }
    return best;
}
std::size_t NpcSystem::spawn_resident(const ResidentSpawn& spawn) {
    if(const int existing=find_resident(spawn.resident);existing>=0) return static_cast<std::size_t>(existing);
    NpcInstance actor;
    actor.spawn_key="resident:"+std::to_string(spawn.resident);actor.character_id=spawn.character_id;
    actor.pool=spawn.pool;actor.resident=spawn.resident;actor.directed=true;
    actor.position=spawn.position;actor.spawn_position=spawn.anchor;actor.waypoint=spawn.anchor;
    actor.yaw_degrees=actor.spawn_yaw=spawn.yaw_degrees;
    actor.health=std::isfinite(spawn.health) ? std::clamp(spawn.health,0.0F,tuning(spawn.pool).health) : tuning(spawn.pool).health;
    actor.anchor_radius=std::isfinite(spawn.anchor_radius) ? std::clamp(spawn.anchor_radius,.25F,60.0F) : 2;
    actor.random_state=character_seed(actor.spawn_key)|1;actor.police=spawn.police;
    actor.state=actor.health<=0 ? NpcState::Dead : NpcState::Idle;actor.state_time=1;
    actors_.push_back(std::move(actor));
    return actors_.size()-1;
}
bool NpcSystem::despawn_resident(int resident) {
    const int index=find_resident(resident);
    if(index<0) return false;
    actors_.erase(actors_.begin()+index);
    return true;
}
int NpcSystem::find_resident(int resident) const {
    if(resident<0) return -1;
    for(std::size_t i=0;i<actors_.size();++i) if(actors_[i].resident==resident) return static_cast<int>(i);
    return -1;
}
void NpcSystem::direct_resident(int resident,Vector3 anchor,float radius,bool hurry) {
    const int index=find_resident(resident);
    if(index<0 || !std::isfinite(anchor.x) || !std::isfinite(anchor.z) || !std::isfinite(radius)) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    actor.hurry=hurry;actor.anchor_radius=std::clamp(radius,.25F,60.0F);
    if(Vector3DistanceSqr(actor.spawn_position,anchor)<.25F) return;
    actor.spawn_position=anchor;
    // Only everyday states follow the schedule; fear and combat keep control until they settle.
    if(actor.state==NpcState::Idle || actor.state==NpcState::Wander) {actor.state=NpcState::Idle;actor.state_time=actor.idle_hold=1;}
}
std::size_t NpcSystem::spawn_bot(int bot,const std::string& character_id,Vector3 position,float yaw_degrees) {
    if(const int existing=find_bot(bot);existing>=0) return static_cast<std::size_t>(existing);
    NpcInstance actor;
    actor.spawn_key="bot:"+std::to_string(bot);actor.character_id=character_id;
    actor.pool=CharacterPool::Hostile;actor.bot=bot;
    actor.position=actor.spawn_position=actor.waypoint=position;
    actor.yaw_degrees=actor.spawn_yaw=yaw_degrees;actor.health=100;actor.active=true;
    actor.random_state=character_seed(actor.spawn_key)|1;
    actors_.push_back(std::move(actor));
    return actors_.size()-1;
}
int NpcSystem::find_bot(int bot) const {
    if(bot<0) return -1;
    for(std::size_t i=0;i<actors_.size();++i) if(actors_[i].bot==bot) return static_cast<int>(i);
    return -1;
}
void NpcSystem::set_bot(int bot,Vector3 position,float yaw_degrees,float health,NpcState state) {
    const int index=find_bot(bot);
    if(index<0 || !std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    actor.position=position;actor.yaw_degrees=std::isfinite(yaw_degrees) ? yaw_degrees : actor.yaw_degrees;
    actor.health=std::isfinite(health) ? std::max(0.0F,health) : actor.health;
    if(actor.state!=state) {actor.state=state;actor.state_time=0;}
}
void NpcSystem::set_bot_weapon(int bot,int weapon) {
    const int index=find_bot(bot);
    if(index>=0) actors_[static_cast<std::size_t>(index)].weapon=weapon;
}
void NpcSystem::set_bot_hidden(int bot,bool hidden) {
    const int index=find_bot(bot);
    if(index>=0) actors_[static_cast<std::size_t>(index)].hidden=hidden;
}
void NpcSystem::clear_bots() {
    std::erase_if(actors_,[](const NpcInstance& actor){return actor.bot>=0;});
}
void NpcSystem::hear(const game::sound::SoundBus& sounds) {
    using game::sound::SoundKind;
    for(const auto& event:sounds.events()) {
        if(event.serial<=heard_up_to_) continue;
        for(auto& actor:actors_) {
            if(actor.bot>=0 || actor.mirrored || !actor.active || actor.state==NpcState::Dead || actor.health<=0) continue;
            if(!game::sound::SoundBus::audible(event,actor.position)) continue;
            const auto& settings=tuning(actor.pool);
            const bool aggressive=actor.pool==CharacterPool::Hostile || actor.pool==CharacterPool::Creature;
            if(actor.police) continue; // officers hold their ground and report; game::law decides
            if(aggressive) {
                // Hunters go and look: any noise they can hear becomes somewhere to search.
                actor.threat_position=event.position;
                actor.threat_timer=std::max(actor.threat_timer,settings.memory_seconds*2);
                if(actor.state==NpcState::Idle || actor.state==NpcState::Wander || actor.state==NpcState::Alert) {actor.state=NpcState::Chase;actor.state_time=0;}
            } else if(event.kind==SoundKind::Gunshot && game::sound::SoundBus::loudness(event,actor.position)>.5F) {
                // Close gunfire sends everyone else running, whether or not they saw the shooter.
                actor.threat_position=event.position;
                actor.threat_timer=std::max(actor.threat_timer,settings.memory_seconds);
                if(actor.state!=NpcState::Flee) {actor.state=NpcState::Flee;actor.state_time=0;}
            }
        }
    }
    heard_up_to_=sounds.latest();
}
void NpcSystem::arm_resident(int resident,bool armed) {
    const int index=find_resident(resident);
    if(index<0) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    if(actor.armed==armed) return;
    actor.armed=armed;
    if(!armed && actor.state!=NpcState::Dead) {actor.threat_timer=0;actor.state=NpcState::Idle;actor.state_time=0;}
}
void NpcSystem::set_mirrored(int resident,bool mirrored) {
    const int index=find_resident(resident);
    if(index<0) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    if(actor.mirrored==mirrored) return;
    actor.mirrored=mirrored;
    // Taken over: on with their day from here, whatever they were running from.
    actor.follower.reset();actor.decision_clock=actor.reaction_clock=actor.threat_timer=0;
    if(!mirrored && actor.state!=NpcState::Dead && actor.state!=NpcState::Flee) {actor.state=NpcState::Idle;actor.state_time=1;}
}
void NpcSystem::set_resident(int resident,Vector3 position,float yaw_degrees,float health,NpcState state,bool armed) {
    const int index=find_resident(resident);
    if(index<0 || !std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    actor.position=position;actor.armed=armed;
    if(std::isfinite(yaw_degrees)) actor.yaw_degrees=yaw_degrees;
    if(std::isfinite(health)) actor.health=std::max(0.0F,health);
    if(actor.state!=state) {actor.state=state;actor.state_time=0;}
}
void NpcSystem::calm_resident(int resident) {
    const int index=find_resident(resident);
    if(index<0) return;
    auto& actor=actors_[static_cast<std::size_t>(index)];
    if(actor.state!=NpcState::Flee) return;
    actor.threat_timer=0;actor.state=NpcState::Idle;actor.state_time=actor.idle_hold=1;
}
bool NpcSystem::despawn_bot(int bot) {
    const int index=find_bot(bot);
    if(index<0) return false;
    actors_.erase(actors_.begin()+index);
    return true;
}
}
