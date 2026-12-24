// Renderer::run(), part 24_guns: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // First-person gun: at the hip, or with the sight line on the eye when aiming. Its muzzle
        // is also where every shot leaves from, in either view.
        const auto layout=game::combat::gun_layout(weapons.selected(),sight);
        const Vector3 view_up=Vector3Normalize(Vector3CrossProduct(Vector3CrossProduct(look_direction,{0,1,0}),look_direction));
        const bool sighted=ads;
        const float pistol_reach=weapons.weapon().hold==game::combat::WeaponHold::Pistol ? .14F : 0.0F;
        fp_aim_blend+=((sighted ? 1.0F : 0.0F)-fp_aim_blend)*(1.0F-std::exp(-dt*14.0F));
        Vector3 gun_grip=Vector3Add(head_position,Vector3Add(
            Vector3Scale(look_direction,Lerp(.30F+pistol_reach,.24F+pistol_reach*1.6F,fp_aim_blend)),
            Vector3Add(Vector3Scale(gun_right,Lerp(-.12F,0.0F,fp_aim_blend)),
                       Vector3Scale(view_up,Lerp(-.16F,-layout.sight,fp_aim_blend)))));
        Vector3 gun_muzzle=game::combat::CombatRenderer::muzzle(gun_grip,look_direction,weapons.selected());
        const auto muzzle_obstruction=combat_world.trace_segment(head_position,gun_muzzle);
        if (muzzle_obstruction.hit()) gun_muzzle=Vector3Lerp(head_position,gun_muzzle,
            std::max(0.0F,muzzle_obstruction.fraction-.05F));
        Vector3 gun_direction=Vector3Normalize(Vector3Subtract(aim_point,gun_muzzle));
        // The driver keeps both hands on the wheel: no shooting from the driver's seat (the crew in
        // the back does it - game::career::Crew - and a rig's roof gun is worked from the cab).
        const bool drive_by=false;
        // Riding with the crew, the player shoots out of the passenger window: any gun.
        const int ride_index=riding_now ? vehicles.find(player_crew.ride_car()) : -1;
        const bool ride_by=ride_index>=0 && weapons.available() && !creator_active;
        if(drive_by || ride_by) {
            const auto* car=drive_by ? vehicles.driver() : &vehicles.vehicles()[static_cast<std::size_t>(ride_index)];
            const Vector3 seat{car->position.x,car->position.y+1.35F,car->position.z};
            const Vector3 sight_from=Vector3Add(camera.position,Vector3Scale(camera_direction,Vector3Distance(camera.position,seat)+3.0F));
            const auto past_car=combat_world.trace_segment(sight_from,Vector3Add(camera.position,Vector3Scale(camera_direction,500.0F)),true,true,true);
            const Vector3 target=past_car.hit() ? past_car.position : Vector3Add(camera.position,Vector3Scale(camera_direction,500.0F));
            Vector3 out=Vector3Subtract(target,seat);out.y=0;
            out=Vector3Length(out)>.01F ? Vector3Normalize(out) : Vector3{0,0,1};
            gun_muzzle=Vector3Add(seat,Vector3Scale(out,2.8F));
            gun_direction=Vector3Normalize(Vector3Subtract(target,gun_muzzle));
        }
        // TAG / T: spray your gang's tag on the wall in front of you (a can of spray paint).
        if(controls.tag && !driving && !creator_active && !inventory_open && player_gang()>=0 && player_health.alive()) {
            const int gang=player_gang();
            // Level, where the player faces, at a few heights (a can reaches about arm's length plus a step).
            Vector3 level{look_direction.x,0,look_direction.z};
            level=Vector3Length(level)>.01F ? Vector3Normalize(level) : Vector3{std::sin(player.yaw),0,std::cos(player.yaw)};
            game::combat::BulletHit wall;
            for(const float h:{.55F,.15F,.95F}) {
                const Vector3 from{player.position.x,player.position.y+h,player.position.z};
                wall=combat_world.trace_segment(from,Vector3Add(from,Vector3Scale(level,4.5F)),false,false,false);
                if((wall.kind==game::combat::HitKind::Building || wall.kind==game::combat::HitKind::Structure) && std::abs(wall.normal.y)<.45F) break;
            }
            if(loot_session.inventory().count("spray_paint")<=0) interaction_message="No spray paint - general stores sell it, or find some";
            else if((wall.kind!=game::combat::HitKind::Building && wall.kind!=game::combat::HitKind::Structure) || std::abs(wall.normal.y)>.45F)
                interaction_message="Face a wall to tag it";
            else {
                const Vector3 face=Vector3DotProduct(wall.normal,Vector3Subtract(player.position,wall.position))<0 ? Vector3Negate(wall.normal) : wall.normal;
                const int turf=territory.tag(wall.position,face,gang);
                loot_session.edit_inventory().remove("spray_paint",1);loot_session.changed();
                sound_bus.emit(game::sound::SoundKind::Footstep,wall.position,12,0,match_time);
                if(turf<0) interaction_message="Tagged - but nobody out here cares";
                else {
                    const auto& t=territory.turfs()[static_cast<std::size_t>(turf)];
                    if(t.ranch>=0) interaction_message="Tagged the "+territory.families()[static_cast<std::size_t>(t.ranch)].name+" family's land";
                    else if(t.owner==gang) interaction_message=t.name+" is ours - the tag shores up our hold";
                    else {
                        interaction_message=TextFormat("Tagged %s's wall in %s - hold %d. Their patrols will find it",gang_name(t.owner).c_str(),t.name.c_str(),static_cast<int>(t.hold));
                        // Nobody saw you do it - yet: the town's street patrols will find it (below).
                        fresh_tags.push_back({wall.position,t.owner,gang,turf});
                    }
                    career.tagged(turf);
                }
            }
            interaction_remaining=3;
        }
        if (!controls.fire) trigger_ready=true;
        game::combat::WeaponInput weapon_input;
        weapon_input.fire=controls.fire && trigger_ready && !fishing.active() && !swimming && (!driving || drive_by) && bus_ride<0 && !train_ride.riding() &&
#ifdef OUTLAND_TOWBOAT
            !towboat.aboard() &&
#endif
            !creator_active && !inventory_open;
        weapon_input.aim=controls.aim;
        weapon_input.reload=controls.reload;
        weapon_input.next_weapon=controls.next_weapon;
        // The rod is a slot in the cycle: the guns, then the rod (with one in the bag), then empty hands.
        const bool rod_was_in_hands=rod_in_hands;
        if(weapon_input.next_weapon && rod_in_hands) {
            rod_in_hands=false;weapon_input.next_weapon=false;   // (the rod away: empty hands, the next press draws a gun)
            if(boat_fish) boat_fish=false;
            fishing.stop();weapons.holster();
            interaction_message="Rod away";interaction_remaining=1.2F;
        }
        weapon_input.sprint=controls.sprint && !controls.aim && movement_amount>.1F;
        weapon_input.grounded=player.grounded;
        weapon_input.crouched=controls.crouch;
#ifdef OUTLAND_STREETSCAPE
        weapon_input.braced=street_motion.support>=1.F;
#endif
        weapon_input.fire_mode=controls.fire_mode;
        weapon_input.movement=movement_amount;
        npc_reconcile_timer+=dt;
        if(creator_active || npc_reconcile_timer>=.5F) {
            npcs.reconcile(verda_region,character_registry);
            npc_reconcile_timer=0;
        }
        // The player's rounds pass through what the player is riding in (a drive-by from the window).
        vehicles.set_trace_ignore(vehicles.driver() ? vehicles.driver()->id : std::string());
        weapons.update((shop_open || poker_open || mode_session.terminal()) ? 0.0F : dt,weapon_input,{gun_muzzle,gun_direction},combat_world);
        // Cycled past the last gun (to empty hands) with a rod in the bag: the rod comes out first.
        if(weapon_input.next_weapon && !rod_was_in_hands && !weapons.available() && game::rules_for(game_mode).civilian_life &&
           loot_session.inventory().count("fishing_rod")>0 && player_health.alive() && !swimming && !creator_active &&
           (!vehicles.driver() || vehicles.boat(vehicles.driver()->id))) {
            rod_in_hands=true;
            interaction_message=vehicles.driver() ? "Fishing rod - stop her clear of the land to fish" :
                touch_ui ? "Fishing rod - hold CAST to wind up, let go to throw" : "Fishing rod - hold FIRE to wind up, let go to cast";
            interaction_remaining=3;
        }
        vehicles.set_trace_ignore({});
        // Battle-royale recoil: each shot lifts the aim itself (the player pulls it back down);
        // once the trigger is released, part of the climb settles back on its own.
        // The view takes 65% of the kick (the rest shows in the crosshair), so a spray stays on target.
        if(weapons.events().shots>0) {
            const float pitch_kick=weapons.events().pitch_kick*.65F, yaw_kick=weapons.events().yaw_kick*.65F;
            player.pitch=std::clamp(player.pitch+pitch_kick,-1.2F,1.0F);
            player.yaw+=yaw_kick;
            recoil_debt+=pitch_kick;recoil_quiet=0;recoil_settle=0;
            recoil_pitch=std::min(.035F,recoil_pitch+weapons.events().pitch_kick*.6F);
            recoil_yaw+=weapons.events().yaw_kick*.5F;
        } else {
            recoil_quiet+=dt;
            if(recoil_quiet>.1F && recoil_debt>0) {recoil_settle+=recoil_debt*weapons.weapon().recoil_recovery;recoil_debt=0;}
            if(recoil_settle>0) {
                const float step=recoil_settle*(1-std::exp(-dt*9.0F));
                player.pitch=std::clamp(player.pitch-step,-1.2F,1.0F);recoil_settle-=step;
                if(recoil_settle<.0003F) recoil_settle=0;
            }
        }
        for(const auto& note:weapons.events().hits) combat_feedback.hit(note.position,note.damage,note.headshot);
        // The roof gun: fired from the cab, it shoots from the mount over the cab wherever the camera looks.
        {
            if(!roof_gun_ready) {roof_gun.reset(true);roof_gun.select(game::combat::WeaponId::Rifle);roof_gun_ready=true;}
            const auto* car=vehicles.driver();
            // Its rounds (and the aim's trace) pass through the rig it is mounted on.
            vehicles.set_trace_ignore(car ? car->id : std::string());
            const auto* asset=car ? vehicles.asset(verda_region,car->id) : nullptr;
            roof_gun_on=asset && asset->vehicle.gun && !asset->vehicle.destroyed && !creator_active && !inventory_open && player_health.alive();
            if(roof_gun_on) {
                const auto* def=vehicles.definition(*asset);
                const Vector3 mount{car->position.x,car->position.y+(def ? def->height : 3.0F)+.45F,car->position.z};
                const Vector3 from=Vector3Add(camera.position,Vector3Scale(camera_direction,Vector3Distance(camera.position,mount)+4.0F));
                const Vector3 far=Vector3Add(camera.position,Vector3Scale(camera_direction,600.0F));
                const auto past=combat_world.trace_segment(from,far,true,true,true);
                const Vector3 target=past.hit() ? past.position : far;
                const Vector3 dir=Vector3Normalize(Vector3Subtract(target,mount));
                game::combat::WeaponInput fire;
                fire.fire=controls.fire && bus_ride<0;fire.aim=true;fire.grounded=true;
                roof_gun.update(vehicle_paused ? 0.0F : dt,fire,{Vector3Add(mount,Vector3Scale(dir,1.1F)),dir},combat_world);
                for(int shot=0;shot<roof_gun.events().shots;++shot) {
                    gun_audio.player_shot(game::combat::WeaponId::Rifle);
                    sound_bus.emit(game::sound::SoundKind::Gunshot,mount,game::ai::BattleRoyaleBots::gunshot_radius_rifle,0,match_time);
                }
                for(const auto& note:roof_gun.events().hits) combat_feedback.hit(note.position,note.damage,note.headshot);
            } else if(roof_gun_ready) roof_gun.update(dt,{},{},combat_world);   // its rounds still in the air fly on
            vehicles.set_trace_ignore({});
        }
        // The rocket launcher: each shot sends a rocket off (flown and burst by the grenade system).
        for(const auto& launch:weapons.events().launches) {
            grenades.launch_rocket(launch.origin,launch.velocity);
            if(lan_match && lan.in_match()) lan.send(net::Msg::Grenade,net::Grenade{launch.origin,launch.velocity,1});
        }
        // Grenades: G or NADE throws one where the camera looks; blasts hurt everyone in reach
        // whom no wall shields - the player too - and wreck cars.
        // Outside the Dev Lab grenades are bag items (loot, shops, the starter kit): throw what you carry.
        const bool bag_grenades=game_mode!=game::GameMode::DevLab;
        if(bag_grenades) grenades.set_count(loot_session.inventory().count("frag_grenade"));
        // Quick heal (H / HEAL): the medical item that best covers the damage; boost heals slowly.
        if(controls.heal && !creator_active && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && player_health.alive() && !mode_session.terminal() &&
           game_mode!=game::GameMode::DevLab) {
            if(const auto said=loot_session.quick_heal(weapons,player_health); !said.empty()) {interaction_message=said;interaction_remaining=2.5F;}
        }
        if(!mode_session.terminal() && !vehicle_paused) loot_session.tick(dt,player_health);
        if(auto picked=loot_session.take_auto_message(); !picked.empty()) {interaction_message=picked;interaction_remaining=1.6F;}
        if(controls.grenade && !driving && !creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && player_health.alive() && !mode_session.terminal()) {
            const Vector3 carried=dt>0 ? Vector3Scale(Vector3Subtract(player.position,position_before_move),1.0F/dt) : Vector3{};
            if(grenades.throw_grenade(head_position,look_direction,carried)) {
                gun_audio.grenade_pin();
                if(lan_match && lan.in_match() && !grenades.live().empty())
                    lan.send(net::Msg::Grenade,net::Grenade{grenades.live().back().position,grenades.live().back().velocity});
                if(bag_grenades) {
                    loot_session.edit_inventory().remove("frag_grenade",1);
                    loot_session.changed();
                }
            }
        }
        grenades.update(vehicle_paused || mode_session.terminal() ? 0.0F : dt,{[&](Vector3 a,Vector3 b,Vector3& point,Vector3& normal) {
            const auto hit=combat_world.trace_segment(a,b,false,false,true);
            if(!hit.hit()) return false;
            point=hit.position;normal=hit.normal;return true;
        },[&](Vector3 a,Vector3 b,Vector3& point,Vector3& normal) {
            // A rocket also goes off on people (and the targets in the Dev Lab).
            const auto hit=combat_world.trace_segment(a,b,true,true,true);
            if(!hit.hit()) return false;
            point=hit.position;normal=hit.normal;return true;
        }});
        for(std::size_t blast_index=0;blast_index<grenades.exploded().size();++blast_index) {
            const Vector3 blast=grenades.exploded()[blast_index];
            // Another player's grenade hurts the player here; its hits on everyone else are theirs to send.
            const bool thrown_elsewhere=blast_index<grenades.exploded_remote().size() && grenades.exploded_remote()[blast_index];
            const bool rocket=blast_index<grenades.exploded_rocket().size() && grenades.exploded_rocket()[blast_index];
            const float reach=game::combat::Grenades::blast_radius_of(rocket);
            sound_bus.emit(game::sound::SoundKind::Gunshot,blast,400,0,match_time);
            gun_audio.explosion(blast,camera.position,Vector3Subtract(camera.target,camera.position));
            const Vector3 core=Vector3Add(blast,{0,.35F,0});
            const auto open=[&](Vector3 to){return !combat_world.trace_segment(core,to,false,false,false).hit();};
            const Vector3 chest{player.position.x,player.position.y-.2F,player.position.z};
            const float near=Vector3Distance(core,chest);
            haptics.explosion(near);
            combat_feedback.blast(std::clamp(1-near/45,0.0F,1.0F)*.6F);
            const bool friendly=blast_index<grenades.exploded_friendly().size() && grenades.exploded_friendly()[blast_index];
            if(!driving && !friendly && near<reach && open(chest)) {
                hurt_player(game::combat::Grenades::damage_at(near,rocket));
                hurt_from=blast;hurt_directional=true;
            }
            for(std::size_t i=0;i<npcs.actors().size() && !thrown_elsewhere;++i) {
                const auto& a=npcs.actors()[i];
                if(a.state==characters::NpcState::Dead || a.health<=0) continue;
                const Vector3 target{a.position.x,a.position.y+1.1F,a.position.z};
                const float d=Vector3Distance(core,target);
                if(d>=reach || !open(target)) continue;
                const float amount=game::combat::Grenades::damage_at(d,rocket);
                combat_feedback.hit(target,amount,false);
                damage_actor(static_cast<int>(i),amount,blast);
            }
            for(std::size_t i=0;i<vehicles.vehicles().size();++i) {
                const auto* car=vehicles.asset(verda_region,vehicles.vehicles()[i].id);
                if(!car || car->vehicle.destroyed) continue;
                const float d=std::max(0.0F,Vector3Distance(core,Vector3Add(car->position,{0,.8F,0}))-1.5F);
                if(d>=reach) continue;
                game::combat::BulletHit hit;hit.kind=game::combat::HitKind::Vehicle;hit.target=static_cast<int>(i);hit.zone=static_cast<int>(game::vehicles::VehicleZone::Body);
                vehicles.damage(verda_region,hit,game::combat::Grenades::damage_at(d,rocket)*(rocket ? 2.0F : .8F)); // a rocket wrecks a car
                vehicle_dirty=true;
            }
        }
        if(!pending_kills.empty()) {gun_audio.kill_confirm();haptics.hit_given(true);}
        for(const Vector3 where:pending_kills) {
            combat_feedback.kill(where);stats.kill();
            // Battle Royale: the medals this kill earned, called out.
            if(game_mode==game::GameMode::BattleRoyale && !mode_session.terminal()) {
                const float far=std::hypot(where.x-player.position.x,where.z-player.position.z);
                const bool first=br_bots_started-br_bots.alive_bots()<=1 && br_tally.kills()==0;
                const auto medals=br_tally.kill(mode_session.elapsed(),far,player_health.current(),first);
                for(const auto& m:medals) medal_calls.push_back({m.name,m.xp,2.6F});
                // The day's challenges: the kill, the gun it took, how far, and its medals.
                using CK=game::royale::ChallengeKind;
                using W=game::combat::WeaponId;
                const auto gun=weapons.selected();
                challenge(CK::Kills,1);
                if(gun==W::Shotgun || gun==W::DoubleBarrel || gun==W::AutoShotgun) challenge(CK::ShotgunKills,1);
                if(gun==W::Pistol || gun==W::Revolver || gun==W::MachinePistol || gun==W::HandCannon) challenge(CK::PistolKills,1);
                if(gun==W::Rifle || gun==W::Sniper || gun==W::MarksmanRifle || gun==W::LeverRifle || gun==W::Lmg || gun==W::BurstCarbine || gun==W::BattleRifle || gun==W::Crossbow) challenge(CK::RifleKills,1);
                if(far>=100) challenge(CK::LongShots,1);
                if(!medals.empty()) challenge(CK::Medals,static_cast<int>(medals.size()));
                for(const auto& m:medals) if(m.name=="DOUBLE KILL" || m.name=="TRIPLE KILL" || m.name=="UNSTOPPABLE") challenge(CK::MultiKills,1);
            }
        }
        pending_kills.clear();
        environment_audio.play_combat(weapons.selected(),weapons.events());
        gun_audio.set_volume(environment_audio.volume(),environment_audio.muted());
        for(int shot=0;shot<weapons.events().shots;++shot) {gun_audio.player_shot(weapons.selected());haptics.shot(weapons.selected());}
        // Drawing another gun cuts a reload short; each gun reloads with its own sound.
        if(weapons.selected()!=equipped_weapon) {equipped_weapon=weapons.selected();gun_audio.cancel_reload();gun_audio.equip();reload_sounding=false;}
        if(weapons.events().reload_started) {gun_audio.reload(weapons.selected());reload_sounding=true;}
        else if(reload_sounding && weapons.reload_remaining()<=0) {
            if(!weapons.events().reload_finished) gun_audio.cancel_reload();
            reload_sounding=false;
        }
        if(!weapons.events().hits.empty() && weapons.events().target_hits==0) {
            bool headshot=false;
            for(const auto& note:weapons.events().hits) headshot|=note.headshot;
            gun_audio.hitmarker(headshot);
        }
        // Session clock for sounds and the match; it stops while the game is paused.
        if(!vehicle_paused) match_time+=dt;
        sound_bus.advance(match_time);
        {
            const Vector3 feet{player.position.x,player.position.y-1.0F,player.position.z};
            if(player_health.alive() && weapons.events().shots>0)
                sound_bus.emit(game::sound::SoundKind::Gunshot,feet,
                    weapons.weapon().hearing,0,match_time);
            const float moved=dt>0 ? std::hypot(feet.x-last_player_feet.x,feet.z-last_player_feet.z)/dt : 0.0F;
            if(player_health.alive() && !driving && player.grounded && moved>7.0F)
                sound_bus.emit(game::sound::SoundKind::Footstep,feet,game::sound::radius::sprint,0,match_time);
            if(const auto* car=vehicles.driver()) {
                if(std::abs(car->speed)>2.0F)
                    sound_bus.emit(game::sound::SoundKind::Engine,car->position,game::sound::radius::engine*std::clamp(std::abs(car->speed)/15.0F,.5F,2.0F),0,match_time);
                if(IsKeyDown(KEY_H)) sound_bus.emit(game::sound::SoundKind::Horn,car->position,game::sound::radius::horn,0,match_time);
            }
        }
        characters::NpcContext npc_context;
        npc_context.sounds=&sound_bus;
        npc_context.player_position={player.position.x,player.position.y-1.0F,player.position.z};
        npc_context.player_alive=player_health.alive();
        npc_context.threatening=weapons.events().shots>0;
        npc_context.paused=vehicle_paused;
        npc_context.visible=[&](Vector3 start,Vector3 end) {return !combat_world.trace_segment(start,end,false,false).hit();};
        const double npcs_t0=GetTime();
        npcs.update(dt,npc_context,verda_region);
        world_draw_stats().npcs=world_draw_stats().npcs*.9+(GetTime()-npcs_t0)*1000*.1;
        if(!island_life.empty()) {
            island_life.hear(sound_bus);
            island_life.update(dt,npc_context.player_position,npcs,vehicle_paused);
        }
        if(freight.running()) freight.update(vehicle_paused ? 0.0F : dt,verda_region,vehicles,Vector3Subtract(player.position,{0,1,0}),&npcs,&ranches);
        freight.follow_trailers(verda_region,vehicles);
        towing.follow(verda_region,vehicles);
        if(pizza_fleet.running()) pizza_fleet.update(vehicle_paused ? 0.0F : dt,verda_region,vehicles,Vector3Subtract(player.position,{0,1,0}),&npcs,pizza_world);
        if(bus_line.running()) {
            bus_line.update(vehicle_paused ? 0.0F : dt,verda_region,vehicles,Vector3Subtract(player.position,{0,1,0}),&npcs);
            for(std::size_t i=0;i<bus_drivers.size() && i<bus_line.buses().size();++i) bus_drivers[i].advance(characters::AnimationAction::Idle,dt,0);
            // A bus pulling in at one of the player's stops brings a family for an empty home nearby.
            const auto& buses=bus_line.buses();
            bus_dwell_seen.resize(buses.size(),0.0F);
            for(std::size_t i=0;i<buses.size();++i) {
                const bool arrived=buses[i].dwell>0 && bus_dwell_seen[i]<=0;
                bus_dwell_seen[i]=buses[i].dwell;
                if(!arrived || island_life.empty()) continue;
                const game::transit::BusStop* stop=nullptr;float nearest_stop=30;
                for(const auto& candidate:bus_line.stops())
                    if(const float d=Vector3Distance(candidate.kerb,buses[i].position);d<nearest_stop) {nearest_stop=d;stop=&candidate;}
                if(!stop || !stop->asset.starts_with("player_stop")) continue;
                const int home_index=player_builds.vacant_home_near(stop->shelter,600);
                if(home_index<0) continue;
                auto* home=player_builds.find(player_builds.placed()[static_cast<std::size_t>(home_index)].id());
                const int beds=game::build::piece_info(home->piece).beds;
                const int members=std::clamp(2+static_cast<int>((home->serial*37+static_cast<int>(bus_seed))%3)+(beds>4 ? 2 : 0),1,beds);
                const auto ids=island_life.move_in(player_builds.building(*home),members,static_cast<std::uint64_t>(home->serial)*7919U,&stop->shelter);
                if(ids.empty()) continue;
                home->residents=static_cast<int>(ids.size());
                build_mode.notify(TextFormat("The %s family (%d) got off the bus and moved in",
                    island_life.residents()[static_cast<std::size_t>(ids.front())].family_name.c_str(),home->residents),6);
                std::string builds_error;
                if(!player_builds.save(builds_path,builds_error)) TraceLog(LOG_WARNING,"Player builds: %s",builds_error.c_str());
            }
        }
        hurt_player(npcs.events().player_damage);
        if(npcs.events().player_damage>0) {hurt_from=npcs.events().player_damage_from;hurt_directional=true;}
        // Police gunfire is heard like any other and leaves tracers.
        for(auto& tracer:police_tracers) tracer.life-=dt;
        std::erase_if(police_tracers,[](const auto& tracer){return tracer.life<=0;});
        for(const auto& shot:npcs.events().shots) {
            sound_bus.emit(game::sound::SoundKind::Gunshot,shot.from,game::sound::radius::pistol,-2,match_time);
            police_tracers.push_back({shot.from,shot.to,.09F});
        }
        // Cars and people. A moving car that reaches someone on foot knocks them down and hurts them
        // (more the faster it goes, much more from a big rig). The player who does it stops and waits
        // for the ambulance - or it's a hit and run (game::law::HitAndRun). An officer running with
        // the lights on is exempt: people get out of the way of a police car with its lights on, and
        // one who doesn't is at fault. Somebody else's car that hits someone is news.
        if(game::rules_for(game_mode).civilian_life && !vehicle_paused && game_mode==game::GameMode::Explore) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const auto* mine=vehicles.driver();
            const bool lights_on=mine && career.on_duty() && lights_car==mine->id;
            for(const auto& v:vehicles.vehicles()) {
                if(std::abs(v.speed)<3.5F || std::hypot(v.position.x-feet.x,v.position.z-feet.z)>160) continue;
                const auto* asset=vehicles.asset(verda_region,v.id);
                const auto* def=asset ? vehicles.definition(*asset) : nullptr;
                if(!def || asset->vehicle.destroyed) continue;
                const bool player_car=mine && mine->id==v.id;
                const float a=v.yaw*DEG2RAD;
                const Vector3 fwd{std::sin(a),0,std::cos(a)},right{std::cos(a),0,-std::sin(a)};
                const float half_l=def->length*.5F+.35F,half_w=def->width*.5F+.35F;
                const float heavy=def->length>9 ? 2.2F : 1.0F;   // a rig or a bus hits much harder
                // A police car running with its lights: the people ahead get out of the way.
                if(player_car && lights_on && std::abs(v.speed)>7)
                    for(const auto& actor:npcs.actors()) {
                        if(actor.resident<0 || actor.state==characters::NpcState::Dead || !actor.active) continue;
                        const Vector3 d{actor.position.x-v.position.x,0,actor.position.z-v.position.z};
                        const float along=d.x*fwd.x+d.z*fwd.z,side=d.x*right.x+d.z*right.z;
                        if(along<0 || along>std::abs(v.speed)*1.8F+half_l || std::abs(side)>half_w+2.5F) continue;
                        const float away=side>=0 ? 1.0F : -1.0F;
                        const Vector3 aside=Vector3Add(actor.position,Vector3Scale(right,away*(half_w+3.0F-std::abs(side))));
                        npcs.direct_resident(actor.resident,aside,1.0F,true);
                    }
                for(std::size_t i=0;i<npcs.actors().size();++i) {
                    const auto& actor=npcs.actors()[i];
                    if(!actor.active || actor.hidden || actor.state==characters::NpcState::Dead) continue;
                    if(actor.bot>=0 && (actor.bot>=910000 || br_bots.hidden(actor.bot) || br_bots.mounted(actor.bot))) continue;   // the island's named people stand clear; riders are in cars
                    const Vector3 d{actor.position.x-v.position.x,0,actor.position.z-v.position.z};
                    const float along=d.x*fwd.x+d.z*fwd.z,side=d.x*right.x+d.z*right.z;
                    if(std::abs(along)>half_l || std::abs(side)>half_w || std::abs(actor.position.y-v.position.y)>2.2F) continue;
                    const int key=actor.bot>=0 ? actor.bot : 2000000+static_cast<int>(i);
                    if(const auto hit=struck_at.find(key);hit!=struck_at.end() && match_time-hit->second<2.5) continue;
                    struck_at[key]=match_time;
                    const float amount=std::clamp((std::abs(v.speed)-2.5F)*7.0F*heavy,8.0F,220.0F);
                    if(actor.bot>=0) {
                        if(!player_car) continue;   // the gangs and the troops step out of each other's cars' way
                        if(mafio.active()) mafio.provoke(actor.bot,match_time);
                        if(br_bots.damage_bot(actor.bot,amount,v.position,match_time)) {
                            pending_kills.push_back(actor.position);
                            career.killed(faction_of(actor.bot),true);
                        }
                        continue;
                    }
                    npcs.damage(i,amount,v.position);
                    if(player_car) {
                        if(lights_on) {interaction_message="They didn't get out of the way of the lights - not your fault";interaction_remaining=3;}
                        else if(hit_and_run.struck(actor.position,false)) {
                            interaction_message="You hit someone! Stop and wait for the ambulance and the police - or it's a hit and run";interaction_remaining=5;
                        }
                    } else if(!services.siren(v.id) && !services.unit(v.id) && !vehicles.kinematic(v.id) && !services.pursued(v.id)) {
                        // Somebody else's car drove on: a hit and run, and the police go after it
                        // (a police car or an ambulance on a call is exempt; so is the bus on its line).
                        const bool chased=services.pursue(v.id,actor.position,vehicles);
                        if(match_time-npc_hit_news>25 || chased) {
                            npc_hit_news=match_time;
                            tell(chased ? "HIT AND RUN: a car hit someone and drove on - the police are after it" : "HIT AND RUN: a car hit someone and drove on",
                                 6,career.on_duty());
                        }
                    }
                }
            }
            // A hit pending: stopped (or on foot) near the scene for the ambulance, or gone.
            const bool stopped=!mine || std::abs(mine->speed)<1;
            switch(hit_and_run.update(feet,stopped,dt)) {
                case game::law::HitAndRun::Outcome::Stayed:
                    interaction_message="The ambulance has them, and the police took your statement. You stayed - no charges";interaction_remaining=5;
                    break;
                case game::law::HitAndRun::Outcome::Ran: {
                    // Somebody saw the car.
                    if(!island_life.empty()) {
                        const auto* a=mine ? vehicles.asset(verda_region,mine->id) : nullptr;
                        const auto* d=a ? vehicles.definition(*a) : nullptr;
                        const int paint=a && a->vehicle.painted ? a->vehicle.mods[0] : -1;
                        const std::string car=d ? game::culture::Gossip::car(paint>=0 && paint<static_cast<int>(game::autos::paints.size()) ? game::autos::paints[static_cast<std::size_t>(paint)].name : "",d->name) : "a car";
                        std::string town="the road";float best=1e30F;
                        for(const auto& s:verda_region.settlements()) {
                            if(s.id.starts_with("ranch_")) continue;
                            if(const float dd=std::hypot(s.center.x-feet.x,s.center.z-feet.z);dd<best) {best=dd;town=s.name;}
                        }
                        gossip.hear("somebody in "+car+" ran a man down in "+town+" and never stopped",island_life.clock().minutes,"",true);
                    }
                    game::law::JusticeFrame tip;tip.now=match_time;tip.player=feet;
                    justice.tip_off(1,hit_and_run.scene(),tip,island_life,"HIT AND RUN - a pedestrian down and the driver gone. Busted, it's prison");
                    career.crime(false);
                    break;
                }
                default: break;
            }
            if(hit_and_run.wanted() && justice.wanted()==0) hit_and_run.lost_them();
            // A loaded rig on the road draws the gangs: now and then a carload comes to hijack it.
            const auto* rig_asset=mine ? vehicles.asset(verda_region,mine->id) : nullptr;
            const bool loaded=rig_asset && rig_asset->vehicle.definition=="semi" && freight.hitched(mine->id) && mafio.active() && !career.on_duty() &&
                (trucking.job().stage==game::freight::HaulStage::Deliver || (career.job().kind==game::career::JobKind::Contraband && career.job().taken));
            if(!loaded) next_hijack=-1;
            else {
                static const bool dev_hijack=[]{const char* v=std::getenv("OUTLAND_DEV_HIJACK");return v && *v=='1';}();
                if(next_hijack<0) next_hijack=match_time+(dev_hijack ? 15.0 : 240.0+static_cast<double>(GetRandomValue(0,240)));
                if(match_time>=next_hijack) {
                    next_hijack=-1;
                    if(dev_hijack || GetRandomValue(0,99)<55)
                        if(const int gang=mafio.send_hijackers(mine->position,player_gang(),br_bots,bot_drivers,vehicles,verda_region,match_time);gang>=0) {
                            show("HIJACKERS: "+gang_name(gang)+" want your load - a car is coming",8);
                        }
                }
            }
        }
        if(game::rules_for(game_mode).civilian_life && !island_life.empty()) {
            game::law::JusticeFrame frame;
            frame.dt=vehicle_paused ? 0.0F : dt;frame.now=match_time;
            frame.player={player.position.x,player.position.y-1.0F,player.position.z};
            frame.player_alive=player_health.alive();frame.player_fired=weapons.events().shots>0;
            frame.player_armed=weapons.available();frame.player_driving=vehicles.driver()!=nullptr;
            frame.daylight=last_daylight;
            frame.line_of_sight=[&](Vector3 a,Vector3 b){return !combat_world.trace_segment(a,b,false,false,true).hit();};
            // The Krimuloj paid the police off: shooting on their turf, or in a fight with a gang, is
            // nobody's business.
            bool gang_business=mafio.active() && mafio.turf_at(frame.player,60)>=0;
            for(int g=0;g<static_cast<int>(game::mafia::gangs.size());++g) gang_business|=mafio.provoked(g,match_time);
            gang_business|=endgame.fighting();
            gang_business|=street.fighting();   // a mugger, a car thief, gunmen: self-defence   // a siege or a war on the occupiers: nobody calls the police over it
            if(frame.player_fired && !gang_business && !career.on_duty()) justice.crime(game::law::CrimeKind::ShotsFired,frame.player,-1,frame,island_life);
            if(street_robbery) {street_robbery=false;justice.crime(game::law::CrimeKind::Robbery,frame.player,-1,frame,island_life);}
            // Your crew runs this town: the more of Verda it runs, the more often nobody saw a thing.
            if(const int mine=player_gang();mine>=0 && !crimes.empty())
                if(const int here=territory.turf_at(frame.player);here>=0) {
                    const auto& t=territory.turfs()[static_cast<std::size_t>(here)];
                    const float share=territory.balance(mine).crime;
                    if(t.ranch<0 && !t.cleared && t.owner==mine && static_cast<float>(GetRandomValue(0,999))<share*1000) {
                        crimes.clear();
                        interaction_message="Your crew's town - nobody saw a thing";interaction_remaining=3;
                    }
                }
            for(const auto& c:crimes) {
                // An officer who hurts the public (or another officer) is off the force - but a
                // bystander caught in a gunfight with a gang is crossfire, not a crime (game::career::Career::stray_round).
                const bool harm=c.kind==game::law::CrimeKind::Assault || c.kind==game::law::CrimeKind::Murder;
                if(harm && career.on_duty() && gang_business) {career.stray_round(c.kind==game::law::CrimeKind::Murder);continue;}
                career.crime(harm || c.kind==game::law::CrimeKind::AttackOnPolice);
                // Officers and paramedics from the services saw what happened to them.
                if(game::services::EmergencyServices::crew_member(c.victim)) justice.witnessed(c.kind,frame.player,frame,island_life);
                else justice.crime(c.kind,frame.player,c.victim,frame,island_life);
            }
            frame.patrol_officers=services.officers_on_foot(npcs);
            if(!vehicle_paused) justice.update(frame,island_life,npcs);
            // Caught (one star, an officer at arm's length): off to the state prison.
            bool busted=justice.arrested();
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_JAIL=1: arrested a few seconds in (to look at the prison).
            if(static bool jailed_once=false;!jailed_once && match_time>4 && std::getenv("OUTLAND_DEV_JAIL") && *std::getenv("OUTLAND_DEV_JAIL")) {jailed_once=true;busted=true;}
#endif
            if(busted && game_mode==game::GameMode::Explore && !career_path.empty() && prison_until<0 && booking.stage<0 && player_health.alive()) {
                // Busted: cuffed, into the back of a police car, and off to the state prison (a fade),
                // then the booking photo. The sentence starts once the photo is taken.
                const bool first_stay=career.state().inmate==0;
                booking={0,0,career.jailed()+hit_and_run.busted()};   // a hit and run is mandatory time
                if(first_stay) career.cigarettes()+=4;   // what was in your pockets
                contraband.released();shakedown_wait=game::law::shakedown_max;deal_pick=0;
                stats.busted();
                if(backup.active()) backup.dismiss(br_bots,match_time);
                Vector3 exit{};
                if(vehicles.driver()) vehicles.exit(verda_region,exit,true);
                weapons.holster();
                in_shu=false;inside_lines.clear();inside_line=0;
                interaction_message="BUSTED - cuffed and in the back of a Policio car";interaction_remaining=3;
            }
            if(booking.stage>=0 && booking.stage<4) {
                booking.t+=dt;
                if(booking.stage==0 && booking.t>=1.4F) {
                    // Black: the ride to Ŝtata Malliberejo. Into the cell.
                    const Vector3 cell=prison_cell(false);
                    player.position={cell.x,cell.y+1,cell.z};player.vertical_velocity=0;
                    player.yaw=(world::layout::prison_yaw+90)*DEG2RAD;
                    booking.stage=1;booking.t=0;
                } else if(booking.stage==1 && booking.t>=2.8F) {booking.stage=2;booking.t=0;}
                else if(booking.stage==2 && booking.t>=1.2F && (controls.interact || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER))) {
                    // The photo is taken: the sentence starts, and a guard has a word for the new inmate.
                    input_system.player().interact=false;
                    prison_until=match_time+booking.sentence;
                    booking.stage=-1;
                    inside_lines.clear();inside_line=0;
                    using game::campaign::Line;
                    if(!career.state().inside_told) {
                        inside_lines.push_back(Line{"Guard","Welcome to Ŝtata Malliberejo. That's your cell. Your bunk's on the right."});
                        inside_lines.push_back(Line{"Guard","Two ways to do your time. Lie down on the bunk (USE) and sleep it off - you wake up at the gate."});
                        inside_lines.push_back(Line{"Guard","Or walk the block and the yard till your number's up. The gate's watched. Behave."});
                        inside_lines.push_back(Line{"Guard","Start trouble and you go to the SHU - solitary. Nothing in there but a bunk and the walls."});
                        career.inside_told();
                    }
                    if(career.state().side==game::career::Side::Gang) {
                        if(prison_yard.mark_snitch()>=0) {
                            const std::string gang(game::mafia::gangs[static_cast<std::size_t>(std::max(0,career.state().gang))].name);
                            inside_lines.push_back(Line{"A cellmate","Word from "+gang+": there's a snitch in the yard - he talked to the Policio. He's marked."});
                            inside_lines.push_back(Line{"A cellmate","You've got a shank in your sock. Put in work for the gang (USE on him) - or keep your head down. Your call."});
                        }
                    }
                }
                if(booking.stage>=0) {player.vertical_velocity=0;input_system.cancel_controls();}
            }
            // The guard's word, and the gang's: USE for the next line.
            if(inside_line<inside_lines.size() && booking.stage<0 && controls.interact) {
                ++inside_line;input_system.player().interact=false;
            }
            if(prison_until>=0) {
                const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
                if(!player_health.alive()) prison_until=-1;
                else if(match_time>=prison_until) {
                    // Out the gate, free.
                    const Vector3 out=prison_at(world::prison::release.x,world::prison::release.y);
                    player.position={out.x,out.y+1,out.z};player.vertical_velocity=0;
                    prison_until=-1;
                    career.released();
                    contraband.released();   // nothing but cigarettes leaves with you
                    interaction_message=career.message();interaction_remaining=5;
                    // Someone at the gate: your gang (Dario for La Verda Mano), or else Ron -
                    // every time.
                    const bool in_gang=career.state().side==game::career::Side::Gang && career.state().gang>=0;
                    const bool campaign_free=!campaign_path.empty() && story.stage()==game::campaign::Stage::Free;
                    if(in_gang) {
                        const int g=career.state().gang;
                        const bool dario=g==0 && !campaign_path.empty();
                        start_gate_pickup(g,dario,out);
                        interaction_message=dario ? std::string("Dario is waiting at the gate") :
                            std::string(game::mafia::gangs[static_cast<std::size_t>(std::clamp(g,0,4))].name)+"'s car is waiting at the gate";
                        interaction_remaining=4;
                        // Ron hears who collected the player: the ultimatum (if he hasn't put it already).
                        if(campaign_free && campaign.room && !campaign.ultimatum && !campaign.kicked_out) {
                            campaign.ultimatum=true;campaign.ultimatum_left=game::campaign::Story::ultimatum_seconds;
                            const auto& lines=game::campaign::Story::ultimatum_lines();
                            if(!ron_pending_home) ron_pending.assign(lines.begin(),lines.end());
                            chief_line="Ron (phone): \"They told me who came to the gate for you. Come home. We need to talk.\"";chief_line_time=8;
                        }
                    } else if(campaign_free && campaign.met_ron) {   // (nobody comes for somebody he never met)
                        const bool again=campaign.picked_up;
                        campaign.picked_up=true;
                        const Vector3 ron=floor_at(prison_at(2.2F,-53));
                        place_ron(ron,facing(ron,out));
                        park_ron_truck(floor_at(prison_at(-4,-57)),world::layout::prison_yaw+90);
                        const auto& pickup=game::campaign::Story::pickup_lines(again);
                        ron_pending.assign(pickup.begin(),pickup.end());ron_pending_home=true;
                        interaction_message="Ron is waiting at the gate";interaction_remaining=4;
                    }
                } else if(booking.stage!=4 && (!inside_prison(feet) || vehicles.driver() || (in_shu && Vector3Distance(feet,prison_cell(true))>3.4F))) {
                    Vector3 exit{};
                    if(vehicles.driver()) vehicles.exit(verda_region,exit,true);
                    const Vector3 cell=prison_cell(in_shu);
                    player.position={cell.x,cell.y+1,cell.z};player.vertical_velocity=0;
                    interaction_message="Back inside, inmate - you go when your time is done";interaction_remaining=3;
                } else if(inside_line>=inside_lines.size() && sleep_fade<0 && controls.interact) {
                    // The bunk: sleep off the sentence. The snitch: a shank, and the SHU.
                    const int snitch=prison_yard.snitch();
                    const auto* mark=snitch>=0 ? prison_yard.find(snitch) : nullptr;
                    if(escape_route>=0 && escape_fade<0) {   // give it up
                        escape_route=-1;input_system.player().interact=false;
                        interaction_message="You leave it - for now";interaction_remaining=3;
                    } else if(escape_route>=0) {
                        input_system.player().interact=false;
                    } else if(!in_shu && at_drain(feet)) {
                        input_system.player().interact=false;
                        if(contraband.file>0) {escape_route=0;escape_t=0;workout_station=-1;}
                        else {interaction_message="The drain's grate is bolted down. A file would take care of the bolts";interaction_remaining=4;}
                    } else if(!in_shu && at_hamper(feet)) {
                        input_system.player().interact=false;
                        if(game::law::escape::truck_in(prison_hour())) {escape_route=1;escape_t=0;workout_station=-1;}
                        else {interaction_message="The laundry truck only calls in the day (8:00-17:00)";interaction_remaining=4;}
                    } else if(workout_station>=0) {   // stop the set early
                        workout_station=-1;input_system.player().interact=false;
                        interaction_message="You rack the weight. Finish a set to build strength";interaction_remaining=3;
                    } else if(Vector3Distance(feet,prison_bunk(in_shu))<2.2F) {
                        sleep_fade=0;input_system.player().interact=false;
                    } else if(!in_shu && near_dealer(feet)) {
                        const auto& deal=game::law::deals[deal_pick%game::law::deals.size()];
                        auto& wallet=loot_session.economy();
                        input_system.player().interact=false;
                        if(contraband.buy(deal,career.cigarettes(),wallet.money)) {
                            if(deal.kroner>0) loot_session.changed();
                            if(deal.goods==game::law::Goods::Painkillers) player_health.heal(game::law::painkillers_heal);
                            interaction_message=std::string("\"Pleasure.\" You got ")+deal.name+
                                (deal.goods==game::law::Goods::Shank || deal.goods==game::law::Goods::File ? ". Contraband: stash it before a shakedown" : "");
                        } else interaction_message=deal.kroner>0 ? "\"Your books are empty, friend.\" Not enough kronoj" : "\"Come back with cigarettes.\"";
                        interaction_remaining=4;
                    } else if(!in_shu && at_shelf(feet) && (contraband.carrying() || contraband.stashed())) {
                        input_system.player().interact=false;
                        if(contraband.carrying()) {contraband.stash();interaction_message="Stashed on the shelf, behind the soap";}
                        else {contraband.take();interaction_message="You take it off the shelf";}
                        interaction_remaining=3;
                    } else if(const int station=in_shu || prison_yard.player_fighting() ? -1 : prison_station(feet);station>=0) {
                        workout_station=station;workout_t=0;input_system.player().interact=false;
                    } else if(mark && career.state().side==game::career::Side::Gang && !in_shu &&
                              Vector3Distance(feet,prison_yard.world(*mark))<2.6F) {
                        input_system.player().interact=false;
                        npcs.set_bot(snitch,prison_yard.world(*mark),prison_yard.world_yaw(*mark),0,characters::NpcState::Dead);
                        prison_yard.remove(snitch);
                        gun_audio.kill_confirm();
                        career.shanked_snitch();
                        interaction_message=career.message();interaction_remaining=6;
                        // The guards drag the player off to the SHU (a fade), a little more time on top.
                        in_shu=true;prison_until+=30;
                        booking={0,0,0};booking.stage=4;
                    }
                }
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_JAIL=x,z: once the talk is done, at that spot in the prison's frame, and a
                // yard fight soon after (to look at the yard's life).
                if(const char* dev=std::getenv("OUTLAND_DEV_JAIL");dev && std::strchr(dev,',') && inside_line>=inside_lines.size() && !in_shu)
                    if(static bool placed=false;!placed) {
                        float x=0,z=0;
                        if(std::sscanf(dev,"%f,%f",&x,&z)==2) {
                            const Vector3 at=prison_at(x,z);
                            player.position={at.x,at.y+1,at.z};player.vertical_velocity=0;
                            player.yaw=world::layout::prison_yaw*DEG2RAD;
                            prison_yard.fight_in(4);
                        }
                        placed=true;
                    }
                // OUTLAND_DEV_SHANK=1: once the talk is done, beside the snitch (to look at the shanking and the SHU).
                if(const char* dev=std::getenv("OUTLAND_DEV_SHANK");dev && *dev && inside_line>=inside_lines.size() && !in_shu)
                    if(static bool moved=false;!moved) if(const auto* mark=prison_yard.snitch()>=0 ? prison_yard.find(prison_yard.snitch()) : nullptr) {
                        const Vector3 w=prison_yard.world(*mark);
                        player.position={w.x+1.2F,w.y+1.2F,w.z};player.vertical_velocity=0;player.yaw=-PI/2;moved=true;
                    }
#endif
                if(sleep_fade>=0) {
                    sleep_fade+=dt;
                    input_system.cancel_controls();
                    if(sleep_fade>=2.2F) {prison_until=match_time;sleep_fade=-1;}   // woken at the gate
                }
                weapons.holster();   // no guns inside
                // An escape under way: on the spot (crouched at the grate, or under the sheets in the cart).
                if(escape_route>=0 && escape_fade<0) {
                    namespace esc=game::law::escape;
                    const Vector2 at=escape_route==0 ? world::prison::drain : world::prison::laundry_hamper;
                    const Vector3 spot=prison_at(at.x,at.y);
                    player.position.x=spot.x;player.position.z=spot.z;
                    escape_t+=dt;
                    bool caught=false;const char* why="";
                    if(escape_route==0 && prison_yard.guard_near(feet,esc::watch_radius)) {caught=true;why="A guard saw you at the drain's grate. The file's gone - the SHU (+60 s)";}
                    if(escape_route==1 && escape_t>=esc::cart_seconds) {
                        if(static_cast<float>(GetRandomValue(0,1000))/1000.0F<esc::gate_check) {caught=true;why="At the gate a guard prods the laundry with a stick. Found - the SHU (+60 s)";}
                        else escape_fade=0;
                    }
                    if(escape_route==0 && escape_t>=esc::drain_seconds) escape_fade=0;
                    if(prison_yard.player_fighting() || prison_yard.shakedown_coming()) {
                        if(escape_route==0 && prison_yard.shakedown_coming()) {caught=true;why="The guard catches you at the grate. The file's gone - the SHU (+60 s)";}
                        else if(!caught) escape_route=-1;
                    }
                    if(caught) {
                        escape_route=-1;contraband.file=0;
                        in_shu=true;prison_until+=esc::caught_seconds;
                        booking={0,0,0};booking.stage=4;
                        interaction_message=why;interaction_remaining=5;
                    }
                }
                if(escape_fade>=0) {   // gone: a fade, then outside
                    escape_fade+=dt;
                    input_system.cancel_controls();
                    if(escape_fade>=2.2F) {
                        const Vector2 out=escape_route==0 ? world::prison::culvert_exit : world::prison::truck_drop;
                        const Vector3 at=prison_at(out.x,out.y);
                        player.position={at.x,at.y+1,at.z};player.vertical_velocity=0;
                        prison_until=-1;escape_route=-1;escape_fade=-1;
                        career.escaped();
                        contraband.released();
                        game::law::JusticeFrame tip;tip.now=match_time;tip.player=at;
                        justice.tip_off(std::max(game::law::escape::wanted_stars,justice.wanted()),at,tip,island_life,
                                        "ESCAPED from Ŝtata Malliberejo - every patrol is looking for you");
                        interaction_message=career.message();interaction_remaining=6;
                    }
                }
                // A set at the weights: on the spot, facing the bar, rep after rep.
                if(workout_station>=0) {
                    const std::size_t k=static_cast<std::size_t>(workout_station);
                    const Vector2 at=k<world::prison::benches.size() ? world::prison::benches[k] : world::prison::pullup_bars[k-world::prison::benches.size()];
                    const Vector3 spot=prison_at(at.x,at.y);
                    player.position.x=spot.x;player.position.z=spot.z;
                    player.yaw=(world::layout::prison_yaw+90)*DEG2RAD;
                    workout_t+=dt;
                    if(workout_t>=workout_rep_seconds*workout_reps) {
                        workout_station=-1;
                        career.work_out(island_life.empty() ? 0 : island_life.clock().day());
                        interaction_message=career.message();interaction_remaining=4;
                    }
                    if(prison_yard.player_fighting() || booking.stage==4) workout_station=-1;
                }
                // Fists: FIRE throws a punch (a right), damage by strength.
                {
                    const bool fire=controls.fire && !inventory_open;
                    yard_punch_wait-=dt;
                    if(yard_punch>=0) {yard_punch+=dt/.38F;if(yard_punch>=1) yard_punch=-1;}
                    if(fire && !fire_was_inside && yard_punch<0 && yard_punch_wait<=0 && !in_shu && booking.stage<0 && sleep_fade<0 && workout_station<0) {
                        yard_punch=0;yard_punch_wait=.55F;
                        const float strength=career.state().strength;
                        const float shank=contraband.shank>0 ? game::law::shank_damage : 1.0F;
                        const auto hit=prison_yard.player_punch(feet,player.yaw*RAD2DEG,12*(1+strength/100)*shank);
                        if(hit.bot>=0) {
                            haptics.hit_taken(4);
                            if(hit.knocked_out) {career.yard_win();interaction_message=career.message();interaction_remaining=4;}
                        }
                    }
                    fire_was_inside=fire;
                }
                // Fists on you (strength takes some of it); at the end of your rope, he's done with you.
                if(const float hurt=prison_yard.take_player_damage();hurt>0) {
                    hurt_player(hurt*(1-career.state().strength/250));
                    if(player_health.current()<game::player_max_health*.25F) {
                        prison_yard.player_beaten();
                        interaction_message="You're beaten. You'll live - stay down";interaction_remaining=4;
                    }
                }
                // The dealer stops for you; R shows his next deal.
                if(!in_shu && booking.stage<0)
                    if(const auto* d=near_dealer(feet)) {
                        prison_yard.pause(d->bot,2);
                        if(controls.reload) {deal_pick=(deal_pick+1)%game::law::deals.size();input_system.player().reload=false;}
                    }
                // Shakedowns: now and then a guard comes over to search you (your cell, too, sometimes).
                if(!in_shu && booking.stage<0 && sleep_fade<0 && inside_line>=inside_lines.size()) {
                    shakedown_wait-=dt;
                    if(shakedown_wait<=0) {
                        shakedown_wait=game::law::shakedown_min+static_cast<float>(GetRandomValue(0,1000))/1000.0F*(game::law::shakedown_max-game::law::shakedown_min);
                        if(prison_yard.shakedown_player()) {interaction_message="A guard's coming over: \"Shakedown, inmate.\"";interaction_remaining=4;}
                    }
                }
                if(prison_yard.take_player_searched()) {
                    using Found=game::law::Contraband::Found;
                    const Found found=contraband.shakedown(static_cast<float>(GetRandomValue(0,1000))/1000.0F<game::law::cell_toss_chance);
                    if(found==Found::Nothing) {interaction_message="\"Hands on the wall.\" ... \"Clean. Move along.\"";interaction_remaining=4;}
                    else if(!in_shu) {
                        workout_station=-1;
                        in_shu=true;prison_until+=30;
                        booking={0,0,0};booking.stage=4;
                        interaction_message=found==Found::OnYou ? "Shakedown: they found it on you. Confiscated - the SHU (+30 s)" :
                                                                   "They tossed your cell and found the stash. Confiscated - the SHU (+30 s)";
                        interaction_remaining=5;
                    }
                }
                // A guard broke it up: the SHU for fighting.
                if(prison_yard.take_player_caught() && !in_shu) {
                    workout_station=-1;
                    in_shu=true;prison_until+=30;
                    booking={0,0,0};booking.stage=4;
                    interaction_message="Fighting in the yard: the guards drag you to the SHU (+30 s)";interaction_remaining=5;
                }
                // The snitch stops to see what the new man wants.
                if(const int snitch=prison_yard.snitch();snitch>=0 && career.state().side==game::career::Side::Gang)
                    if(const auto* mark=prison_yard.find(snitch);mark && Vector3Distance(feet,prison_yard.world(*mark))<6) prison_yard.pause(snitch,2);
            }
            if(prison_until<0) {in_shu=false;sleep_fade=-1;escape_route=-1;escape_fade=-1;workout_station=-1;}
            // Your gang at the gate: hear them out (USE), then the drive to the gang's base.
            if(gate_pickup.active) {
                const Vector3 me{player.position.x,player.position.y-1,player.position.z};
                const float d=Vector3Distance(me,gate_pickup.at);
                if(gate_pickup.fade>=0) {
                    gate_pickup.fade+=dt;
                    input_system.cancel_controls();
                    if(gate_pickup.fade>=2.4F) {
                        if(gate_pickup.has_dest) {
                            player.position=Vector3Add(gate_pickup.dest,{0,1,0});player.vertical_velocity=0;
                            // The car at the kerb out front: in the street, along it, at the first gap.
                            if(gate_pickup.car_home && vehicles.find(gate_pickup.car)>=0) {
                                vehicles.place(verda_region,gate_pickup.car,gate_pickup.car_home_at,gate_pickup.car_home_yaw);vehicle_dirty=true;
                            } else if(!gate_pickup.car.empty() && vehicles.find(gate_pickup.car)>=0) {
                                const Vector3 out=gate_pickup.outward,along{out.z,0,-out.x};
                                const Vector3 kerb=Vector3Add(gate_pickup.dest,Vector3Scale(out,4.5F));
                                Vector3 spot=kerb;
                                for(const float k:{0.0F,6.0F,-6.0F,12.0F,-12.0F,18.0F}) {
                                    const Vector3 at=Vector3Add(kerb,Vector3Scale(along,k));
                                    bool clear=true;
                                    for(const auto& v:vehicles.vehicles()) if(v.id!=gate_pickup.car && Vector3Distance(v.position,at)<4.5F) clear=false;
                                    if(clear) {spot=at;break;}
                                }
                                vehicles.place(verda_region,gate_pickup.car,floor_at(spot),facing(spot,Vector3Add(spot,along)));vehicle_dirty=true;
                            }
                            interaction_message=(gate_pickup.dario ? std::string("Dario") : std::string("The crew"))+" drops you at "+gate_pickup.place;
                            interaction_remaining=5;
                        }
                        end_gate_pickup();
                    }
                } else if(d>120 || prison_until>=0) end_gate_pickup();   // you went your own way
                else if(d<4.5F && controls.interact && !vehicles.driver() && !inventory_open) {
                    input_system.player().interact=false;
                    if(++gate_pickup.line>=gate_pickup.lines.size()) {gate_pickup.line=gate_pickup.lines.size()-1;gate_pickup.fade=0;}
                }
            }
            // Dragged to the SHU: a short fade, then the solitary cell.
            if(booking.stage==4) {
                booking.t+=dt;
                input_system.cancel_controls();
                if(booking.t>=1.3F) {
                    const Vector3 cell=prison_cell(true);
                    player.position={cell.x,cell.y+1,cell.z};player.vertical_velocity=0;
                    player.yaw=world::layout::prison_yaw*DEG2RAD;
                    booking.stage=-1;
                    inside_lines.assign({game::campaign::Line{"Guard","The SHU. Nobody comes, nobody goes. Lie down on that bunk (USE) and sleep out your time."}});
                    inside_line=0;
                }
            }
            if(services.active() && !vehicle_paused) {
                game::services::ServicesFrame call;
                call.dt=dt;call.now=match_time;call.player=frame.player;
                call.player_velocity=dt>0 ? Vector3Scale(Vector3Subtract(frame.player,last_player_feet),1.0F/dt) : Vector3{};
                call.player_alive=player_health.alive();call.player_driving=driving;
                call.wanted=justice.wanted();call.last_known=justice.last_known();
                call.sight=frame.line_of_sight;
                services.update(call,vehicles,verda_region,npcs,&island_life);
                if(!services.events().message.empty()) {interaction_message=services.events().message;interaction_remaining=3;}
                // A hit-and-run driver pulled over and taken in: the car goes to the pound.
                // The driver goes to Ŝtata Malliberejo for a week.
                for(const auto& car:services.events().arrested) {
                    const auto taken=island_life.take_car(car);
                    vehicles.hold(car,true);
                    const int resident=taken.occupied ? taken.owner : -1;
                    std::string who="the driver";
                    if(resident>=0) {
                        npcs.despawn_resident(resident);
                        island_life.imprison(resident,prison_intake,island_life.clock().minutes+game::law::JailTerms::week);
                        who=island_life.residents()[static_cast<std::size_t>(resident)].full_name();
                    }
                    const int inmate=prison_yard.admit(false,prison_body);
                    if(inmate>=0) for(const auto& p:prison_yard.people()) if(p.bot==inmate) prison_spawn(p);
                    jail_terms.book(inmate,resident,island_life.clock().minutes);
                    tell("HIT AND RUN: the police caught "+who+" - a week in Ŝtata Malliberejo",7,career.on_duty());
                }
                // Taking a patrol car, a cruiser or an ambulance off duty is a crime: two stars at least.
                if(services.events().message.starts_with("You took") && !career.on_duty())
                    justice.tip_off(std::max(2,justice.wanted()),frame.player,frame,island_life,"Stealing from the emergency services - every patrol is after you");
                if(services.events().backup)   // a Ŝosea Patrolo cruiser found you: the Policio sends more
                    justice.tip_off(std::min(5,justice.wanted()+1),frame.player,frame,island_life,"The Ŝosea Patrolo radioed the Policio for backup");
            }
        }
        crimes.clear();
