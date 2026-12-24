// Renderer::run(), part 32_player_body: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ----------------------------------------------------
        // PLAYER BODY
        // ----------------------------------------------------

        const bool skydiving=dropping && skydiver.airborne();
        if(skydiving) {
            // Belly-down in freefall, hanging under the canopy once it opens (blending as it fills).
            const float open=skydiver.canopy();
            characters::BodyPose body;
            body.skydive=skydiver.stage()==game::aircraft::DiveStage::Freefall ? 1.0F : std::max(0.0F,1-open*2);
            body.hang=skydiver.stage()==game::aircraft::DiveStage::Canopy ? std::min(1.0F,open*1.5F) : 0.0F;
            body.body_pitch=skydiver.body_pitch()+(body.hang>0 ? skydiver.swing()*.6F : 0.0F);
            body.body_roll=skydiver.bank();
            const Vector3 character_feet{player.position.x,player.position.y-1.0F,player.position.z};
            // In what the locker has on (Battle Royale) or the wardrobe's look.
            const auto* look=game::wardrobe::wearing(loot_session.economy(),wardrobe_catalogue);
            const auto* royale_hat=game_mode==game::GameMode::BattleRoyale ? game::royale::cosmetic(br_progress.loadout.hat) : nullptr;
            if(game_mode==game::GameMode::BattleRoyale)
                if(const auto* outfit=game::royale::cosmetic(br_progress.loadout.outfit))
                    if(const auto* l=wardrobe_catalogue.look(outfit->ref)) look=l;
            character_renderer.set_player(look ? look->character : std::string());
            body.outfit=look ? outfit_texture(look->outfit) : 0U;
            const auto held=character_renderer.draw_player(character_feet,skydiver.heading(),body);
            if(royale_hat) {
                if(royale_hat->ref=="helmet") draw_helmet(held);
                else if(royale_hat->ref=="chief") draw_chief_cap(held);
                else if(royale_hat->ref.starts_with("model:")) draw_cowboy_hat(held,royale_hat->ref.c_str()+6);
            }
            if(skydiver.stage()==game::aircraft::DiveStage::Canopy)
            {
                // The player's own: the locker's colour (Battle Royale), else the island's green.
                Model* chute=game_mode==game::GameMode::BattleRoyale && !br_progress.loadout.chute.empty() ? player_chute_model(br_progress.loadout.chute) : nullptr;
                if(!chute) chute=get_world_asset_model("assets/verda/aircraft/parachute.glb",character_registry);
                game::aircraft::draw_parachute(chute,Vector3Add(player.position,{0,.55F,0}),skydiver.heading(),open,skydiver.swing(),skydiver.bank());
            }
        }
#ifdef OUTLAND_TOWBOAT
        const bool on_towboat=towboat.aboard();
#else
        constexpr bool on_towboat=false;
#endif
        if ((player.third_person || boat_fish || on_towboat) && (!driving || boat_fish) && !riding_now && bus_ride<0 && !scoped && !ads_view && !(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed)) {

            Vector3 character_feet{player.position.x,player.position.y-1.0F,player.position.z};

            characters::BodyPose body;
            // The yard: a set at the weights, a punch, fists up in a fight.
            if(prison_until>=0 && !in_shu && booking.stage<0) {
                if(escape_route==0) body.crouch=1;   // at the grate
                else if(workout_station>=0) {
                    const bool bar=workout_station>=static_cast<int>(world::prison::benches.size());
                    body.play=bar ? characters::BodyPlay::PullUp : characters::BodyPlay::Press;
                    body.play_phase=std::fmod(workout_t/workout_rep_seconds,1.0F);
                    if(bar) character_feet.y+=.12F+.42F*characters::pullup_rise(body.play_phase);
                } else if(yard_punch>=0) {body.play=characters::BodyPlay::Punch;body.play_phase=yard_punch;}
                else if(prison_yard.player_fighting()) body.play=characters::BodyPlay::Guard;
            }
#ifdef OUTLAND_STREETSCAPE
            crouch_blend=street_motion.crouch;
#endif
#ifndef OUTLAND_STREETSCAPE
            crouch_blend+=((controls.crouch ? 1.0F : 0.0F)-crouch_blend)*(1.0F-std::exp(-dt*10.0F));
#endif
            body.crouch=crouch_blend;
            body.downed=player_health.downed() ? 1.0F : 0.0F;
            if(swimming && !player_health.downed()) {
                body.crouch=0;
                body.play=movement_strength>.05F ? characters::BodyPlay::Swim : characters::BodyPlay::Tread;
                body.play_phase=swim_cycle;
                character_feet.y+=.045F*std::sin(2*PI*swim_cycle);
            } else if(fishing.active() && !player_health.downed()) {
                body.hold=characters::BodyHold::Rod;
                body.aim_pitch=fishing.rod_angle();
                body.reeling=fishing.stage()==game::fishing::Stage::Fight && fish_fire_was;
                body.reel=fishing.crank();
            } else if(weapons.available() && !creator_active && !player_health.downed() && !swimming) {
                const auto gun=game::combat::gun_layout(weapons.selected());
                body.hold=held_weapon.hold==game::combat::WeaponHold::Pistol ? characters::BodyHold::Pistol : characters::BodyHold::Shouldered;
                body.stock=gun.stock;body.support=gun.support;
                // Sprinting carries the gun low; otherwise the chest follows the sights.
                body.aim_pitch=weapon_input.sprint ? -.55F : shot_pitch;
            }
            // In the clothes you bought (or are trying on at Vestaĵejo Verda).
            const auto& looks=wardrobe_catalogue.looks();
            const auto* look=store_open && store_ui.look()<static_cast<int>(looks.size()) ? &looks[static_cast<std::size_t>(store_ui.look())] :
                game::wardrobe::wearing(loot_session.economy(),wardrobe_catalogue);
            // Battle Royale: what the locker has on.
            const auto* royale_hat=game_mode==game::GameMode::BattleRoyale ? game::royale::cosmetic(br_progress.loadout.hat) : nullptr;
            if(game_mode==game::GameMode::BattleRoyale)
                if(const auto* outfit=game::royale::cosmetic(br_progress.loadout.outfit))
                    if(const auto* l=wardrobe_catalogue.look(outfit->ref)) look=l;
            // On the force: the Policio's uniform, whatever is in the wardrobe.
            const bool uniform=!store_open && game_mode==game::GameMode::Explore && career.on_duty() && character_registry.find(police_uniform);
            character_renderer.set_player(uniform ? uniform_body(look) : look ? look->character : std::string());
            body.outfit=uniform ? 0U : look ? outfit_texture(look->outfit) : 0U;
            if(stand_seat.on) body.seated=true;   // in the stands
#ifdef OUTLAND_STREETSCAPE
            bool box=false;
            if(body.play==characters::BodyPlay::None && !body.seated && !swimming && !fishing.active() &&
               !creator_active && player_health.alive() && !player_health.downed() && !controls.aim && !controls.fire) {
                if(street_motion.climb>0 && Vector3DistanceSqr(character_feet,street_motion.to)<9) {
                    character_feet=street_motion.climb_position(character_feet);
                    body.hold=characters::BodyHold::None;
                    body.play=characters::BodyPlay::Climb;
                    body.play_phase=1-street_motion.climb/street_motion.duration;
                } else if(street_motion.reach>0) {
                    body.hold=characters::BodyHold::None;
                    body.play=characters::BodyPlay::OpenDoor;
                    body.play_phase=1-street_motion.reach/.46F;
                } else {
                    box=pizza.hired() && pizza.order().stage==game::pizza::Stage::Deliver;
                    bool carrying=box || (career.job().kind==game::career::JobKind::Smuggle && career.job().taken);
#ifdef OUTLAND_CASEBOOK
                    carrying=carrying || (career.job().kind==game::career::JobKind::Payroll && career.job().done==2 &&
                        (career.on_duty() ? career.state().police_file : career.state().gang_file).completed==1);
#endif
                    if(carrying && weapons.reload_remaining()<=0) {
                        body.hold=characters::BodyHold::Parcel;
                        body.aim_pitch=0;
                    }
                }
            }
#endif
#ifdef OUTLAND_STAIRS
            if(!stand_seat.on && !fishing.active() && body.play==characters::BodyPlay::None && !body.seated && body.crouch<.1F)
                body.steps=stair_motion.sample(player.position,player.yaw,verda_region);
#endif
            const auto held=character_renderer.draw_player(character_feet, stand_seat.on ? stand_seat.yaw*DEG2RAD : fishing.active() ? fish_yaw : player.yaw, body);
            const auto* hat=store_open ? (store_ui.hat()>=0 ? &wardrobe_catalogue.hats()[static_cast<std::size_t>(store_ui.hat())] : nullptr) :
                uniform ? nullptr : game::wardrobe::wearing_hat(loot_session.economy(),wardrobe_catalogue);
            if(hat && !scoped && !royale_hat) draw_cowboy_hat(held,hat->model.c_str());
            if(royale_hat && !scoped) {
                if(royale_hat->ref=="helmet") draw_helmet(held);
                else if(royale_hat->ref=="chief") draw_chief_cap(held);
                else if(royale_hat->ref.starts_with("model:")) draw_cowboy_hat(held,royale_hat->ref.c_str()+6);
            }
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_HAT=1: the player wears a Vakero hat (to check how hats sit).
            if(static const bool hat=[]{const char* v=std::getenv("OUTLAND_DEV_HAT");return v && *v=='1';}();hat && !scoped) draw_cowboy_hat(held);
#endif
#ifdef OUTLAND_STREETSCAPE
            if(held.held && body.hold==characters::BodyHold::Parcel)
                game::streetscape::parcel(held.grip,held.aim,box);
            else
#endif
            if(held.held && !scoped && fishing.active()) draw_fishing_gear(held.grip,held.aim,held.up);
            else if(held.held && !scoped) {
                const auto aim=weapon_input.sprint ? held.aim : Vector3Normalize(Vector3Subtract(aim_point,held.grip));
                game::combat::CombatRenderer::draw_gun(held.grip,aim,held.up,weapons.selected(),gun_reload,weapons.muzzle_flash(),false,gun_work,sight);
            }
        }

        build_mode.draw_world(static_cast<float>(GetTime()));
        if(mafio.active()) game::mafia::draw_turf(mafio,camera.position,static_cast<float>(GetTime()));
        // The current job's waypoint: a column of light to steer by, and a ring on the ground.
        if(career.job().kind!=game::career::JobKind::None &&
           std::hypot(career.job().target.x-player.position.x,career.job().target.z-player.position.z)>14) {   // not when you are there
            const Vector3 at=career.job().target;
            const float ground=world::terrain::TerrainHeight::sample(at.x,at.z);
            const Color beam=career.on_duty() ? Color{90,150,255,255} : Color{255,196,70,255};
            const float pulse=.75F+.25F*std::sin(static_cast<float>(GetTime())*3);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCylinder({at.x,ground,at.z},1.1F,1.1F,90,10,Fade(beam,.22F*pulse));
            DrawCylinder({at.x,ground,at.z},.35F,.35F,90,8,Fade(beam,.5F*pulse));
            EndBlendMode();
            DrawCircle3D({at.x,ground+.15F,at.z},game::career::Career::arrive_radius*.5F,{1,0,0},90,Fade(beam,.8F));
        }
        // The load in hand: a green column of light.
        if(trucking.hired() && trucking.job().stage!=game::freight::HaulStage::None &&
           std::hypot(trucking.target().x-player.position.x,trucking.target().z-player.position.z)>game::freight::Trucking::stop_radius) {
            const Vector3 at=trucking.target();
            const float ground=world::terrain::TerrainHeight::sample(at.x,at.z);
            const Color beam{90,220,140,255};
            const float pulse=.75F+.25F*std::sin(static_cast<float>(GetTime())*3);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCylinder({at.x,ground,at.z},1.1F,1.1F,90,10,Fade(beam,.22F*pulse));
            DrawCylinder({at.x,ground,at.z},.35F,.35F,90,8,Fade(beam,.5F*pulse));
            EndBlendMode();
            DrawCircle3D({at.x,ground+.15F,at.z},game::freight::Trucking::stop_radius*.6F,{1,0,0},90,Fade(beam,.8F));
        }
        // Picolando: an orange beam over the pizzeria to pull up at, or the customer's door.
        if(pizza.hired() && pizza.order().stage!=game::pizza::Stage::None &&
           std::hypot(pizza.target().x-player.position.x,pizza.target().z-player.position.z)>game::pizza::Delivery::door_reach) {
            const Vector3 at=pizza.target();
            const float ground=world::terrain::TerrainHeight::sample(at.x,at.z);
            const Color beam{255,150,40,255};
            const float pulse=.75F+.25F*std::sin(static_cast<float>(GetTime())*3);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCylinder({at.x,ground,at.z},.9F,.9F,70,10,Fade(beam,.24F*pulse));
            DrawCylinder({at.x,ground,at.z},.3F,.3F,70,8,Fade(beam,.55F*pulse));
            EndBlendMode();
            DrawCircle3D({at.x,ground+.15F,at.z},pizza.order().stage==game::pizza::Stage::Pickup ? game::pizza::Delivery::pickup_reach*.5F : 2.5F,{1,0,0},90,Fade(beam,.8F));
        }
        // The street race: the grid's flare, then the next flare along the ring, burning red.
        if(street_race.ready() && street_race.stage()!=game::racing::Stage::Closed && street_race.stage()!=game::racing::Stage::Open &&
           street_race.stage()!=game::racing::Stage::Done) {
            const float pulse=.7F+.3F*std::sin(static_cast<float>(GetTime())*7);
            const auto flare=[&](Vector3 at,float height) {
                const float ground=world::terrain::TerrainHeight::sample(at.x,at.z);
                BeginBlendMode(BLEND_ADDITIVE);
                DrawCylinder({at.x,ground,at.z},1.4F,1.4F,height,10,Fade(Color{255,70,40,255},.25F*pulse));
                DrawCylinder({at.x,ground,at.z},.4F,.4F,height,8,Fade(Color{255,120,60,255},.55F*pulse));
                DrawSphere({at.x,ground+.4F,at.z},.5F,Fade(Color{255,60,30,255},.9F*pulse));
                EndBlendMode();
            };
            flare(street_race.target(),60);
            if(street_race.stage()==game::racing::Stage::Racing) flare(street_race.finish(),120);
        }
        // Pasko night: a candle in every hand outside the church.
        if(crowd_candles)
            for(const auto& at:crowd_spots) {
                if(Vector3DistanceSqr(at,camera.position)>80*80) continue;
                const float flicker=.8F+.2F*std::sin(static_cast<float>(GetTime())*13+at.x);
                DrawCylinder({at.x+.25F,at.y+1.0F,at.z},.025F,.025F,.22F,6,Color{236,226,196,255});
                BeginBlendMode(BLEND_ADDITIVE);
                DrawSphere({at.x+.25F,at.y+1.27F,at.z},.05F*flicker,Color{255,200,90,255});
                DrawSphere({at.x+.25F,at.y+1.27F,at.z},.3F*flicker,Fade(Color{255,160,60,255},.3F));
                EndBlendMode();
            }
        // The waypoint set on the map: a pink column of light.
        if(const auto& pin=map_screen.pin();pin && std::hypot(pin->x-player.position.x,pin->z-player.position.z)>18) {
            const float ground=world::terrain::TerrainHeight::sample(pin->x,pin->z);
            const float pulse=.75F+.25F*std::sin(static_cast<float>(GetTime())*2.4F);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCylinder({pin->x,ground,pin->z},1.0F,1.0F,120,10,Fade(Color{255,110,210,255},.2F*pulse));
            DrawCylinder({pin->x,ground,pin->z},.3F,.3F,120,8,Fade(Color{255,110,210,255},.5F*pulse));
            EndBlendMode();
        }
        game::career::draw_camp(police_camp,camera.position,static_cast<float>(GetTime()),
            [](float x,float z){return world::terrain::TerrainHeight::sample(x,z);});
        for(const auto& tag:territory.tags()) gang_logos.draw(tag,camera.position);
        // The gangs' houses wear their tag (whoever holds the town now), sprayed on the front wall
        // beside the door: found once by a ray from the street at the wall.
        house_tags.resize(mafio.crews().size());
        for(std::size_t i=0;i<mafio.crews().size();++i) {
            const auto& crew=mafio.crews()[i];
            if(!crew.house || crew.disbanded || Vector3Distance(crew.tag,camera.position)>140) continue;
            auto& spot=house_tags[i];
            if(!spot.found) {
                spot.found=true;spot.at=crew.tag;spot.normal=crew.tag_normal;
                const Vector3 from=Vector3Add(crew.tag,Vector3Scale(crew.tag_normal,2.5F));
                const auto hit=combat_world.trace_segment(from,Vector3Subtract(crew.tag,Vector3Scale(crew.tag_normal,2.5F)),false,false,false);
                if(hit.hit() && Vector3Length(hit.normal)>.5F) {spot.at=hit.position;spot.normal=Vector3Normalize(hit.normal);}
            }
            gang_logos.draw({spot.at,spot.normal,crew.gang,-1},camera.position);
        }
        if(green_hand_mural.placed && mafio.casino() && mafio.casino()->gang==0)   // painted over if the city falls
            gang_logos.draw_mural(green_hand_mural.centre,green_hand_mural.normal,green_hand_mural.width,camera.position);
        for(const auto& car:vehicles.vehicles())
            if(Vector3Distance(car.position,camera.position)<120)
                if(const auto* a=vehicles.asset(verda_region,car.id)) {
                    if(a->vehicle.definition==game::mafia::green_hand_car)
                        game::mafia::draw_green_hand_livery(car.position,car.yaw,sign_renderer.verda_mano_texture(),camera.position);
                    else if(a->vehicle.definition=="highway_patrol") patrol_art.draw_livery(car.position,car.yaw,camera.position);
                }
        for(int i=0;i<patrol_open && i<static_cast<int>(patrol_posts.size());++i)
            patrol_art.draw_outpost(patrol_posts[static_cast<std::size_t>(i)],camera.position);
        if(services.active()) game::services::draw_light_bars(services,vehicles,camera.position,static_cast<float>(GetTime()));
        if(const int lit=lights_car.empty() ? -1 : vehicles.find(lights_car);lit>=0) {
            const auto& car=vehicles.vehicles()[static_cast<std::size_t>(lit)];
            const auto* asset=vehicles.asset(verda_region,car.id);
            const bool interceptor=asset && asset->vehicle.definition=="interceptor";
            if(asset && asset->vehicle.definition=="ambulance") game::services::draw_ambulance_lights(car.position,car.yaw,lit,camera.position,static_cast<float>(GetTime()));
            else game::services::draw_light_bar(car.position,car.yaw,interceptor ? 1.36F : 1.6F,interceptor ? 0.0F : -.1F,interceptor ? .45F : .42F,
                                           lit,camera.position,static_cast<float>(GetTime()));
        }
        // The drop: the helicopters on their routes, and the bots on their way down.
        if(game_mode==game::GameMode::BattleRoyale && dropping) {
            if(drop_flying)
                game::aircraft::draw_helicopters(drop_fleet,drop_clock,get_world_asset_model("assets/verda/aircraft/drop_helicopter.glb",character_registry),camera.position);
            const Model* chute=get_world_asset_model("assets/verda/aircraft/parachute.glb",character_registry);
            for(std::size_t i=0;i<bot_jumps.size() && i<bot_landed.size();++i) {
                if(bot_landed[i]) continue;
                const auto air=game::aircraft::bot_in_air(bot_jumps[i],drop_clock);
                if(Vector3Distance(air.position,camera.position)>900) continue;
                const unsigned char shade=static_cast<unsigned char>(60+(bot_jumps[i].bot*37)%120);
                game::aircraft::draw_bot_in_air(air,chute,Color{shade,static_cast<unsigned char>(70+(bot_jumps[i].bot*53)%90),static_cast<unsigned char>(50+(bot_jumps[i].bot*29)%80),255});
            }
        }
        // The circle's edge stands in the world as a wall of blue light (violet as the end nears),
        // and the next circle as a white ring on the ground.
        if(game_mode==game::GameMode::BattleRoyale && !mode_session.terminal()) {
            const auto zone=mode_session.zone();
            const float menace=static_cast<float>(zone.phase)/std::max<std::size_t>(1,mode_session.circle.phases.size());
            game::draw_zone_wall(zone.center,zone.radius,camera.position,static_cast<float>(GetTime()),menace,zone.shrinking);
            if(zone.next_radius<zone.radius-1) game::draw_next_circle(zone.next_center,zone.next_radius,camera.position,static_cast<float>(GetTime()));
        }
        if(perf.enabled()) perf.mark(FrameStage::Characters,GetTime());
#ifdef OUTLAND_ROKA
        if(roka_works) roka_lights.draw_fittings(camera.position);
#endif
        render::shading_end();
#ifdef OUTLAND_FORA_HAVENO
        if(world::terrain::TerrainHeight::coastal_layout()) world::fora_haveno::draw_outline(camera.position,sky,draw_reach);
#endif
#ifdef OUTLAND_ROKA
        if(roka_works) game::roka::draw_air(camera.position,sky,static_cast<float>(GetTime()),draw_reach);
        if(roka_works) game::roka::draw_steam(roka_park,camera.position,sky,static_cast<float>(match_time-roka_scored),false);
#endif
        EndMode3D();

        // Night: darken everything drawn so far, then add what shines (lamps, fires, headlights,
        // sun, moon, stars) on top, still depth-tested against the world.
        if(sky.ambient.r<255 || sky.ambient.g<255 || sky.ambient.b<255) {
            BeginBlendMode(BLEND_MULTIPLIED);
            DrawRectangle(0,0,scene_width,scene_height,sky.ambient);
            EndBlendMode();
        }
        BeginMode3D(camera);
#ifdef OUTLAND_ROKA
        if(roka_works) roka_lights.draw(camera.position,view,sky,static_cast<float>(GetTime()),settings.graphics==game::GameSettings::Graphics::Fast,roka_model);
        for(std::size_t k=0;k<roka_lit_count;++k) {
            const auto& who=roka_lit[k];
            character_renderer.draw(who.id,who.feet,who.yaw,1,who.anim,who.pose);
        }
        roka_lit_count=0;
        if(roka_works) game::roka::draw_steam(roka_park,camera.position,sky,static_cast<float>(match_time-roka_scored),true);
#endif
#ifdef OUTLAND_SKYLINE
        tower_glow.draw(camera.position,view,sky,draw_reach,[&](const std::string& path){return get_world_asset_model(path,character_registry);});
        sign_renderer.draw_lit(camera.position,sky.lamps);
#endif
#ifdef OUTLAND_BANKA
        if(game_mode==game::GameMode::Explore) city_bank.light_sign(camera.position,sky.lamps);
#endif
        world::sky::draw_sky_objects(sky,camera.position);
        world::sky::draw_lights(scene_lights,sky,camera.position,static_cast<float>(GetTime()));
#ifdef OUTLAND_FORA_HAVENO
        if(world::terrain::TerrainHeight::coastal_layout()) world::fora_haveno::draw_light(camera.position,sky,static_cast<float>(GetTime()));
#endif
#ifdef OUTLAND_ROKA
        if(roka_works) game::roka::draw_glow(camera.position,sky,static_cast<float>(GetTime()));
        if(roka_works) game::roka::draw_park_glow(roka_park,camera.position,sky,static_cast<float>(match_time-roka_scored));
#endif
        if(const auto* car=vehicles.driver()) world::sky::draw_headlights(car->position,car->yaw,sky);
#ifdef OUTLAND_TOWBOAT
        if(towboat.out()) world::sky::draw_headlights(towboat.position(),towboat.yaw(),sky);
#endif
        render::draw_signals(island_life.signals(),island_life.signal_clock(),camera.position,true);
        if(services.active()) game::services::draw_light_bars(services,vehicles,camera.position,static_cast<float>(GetTime()));
        if(const int lit=lights_car.empty() ? -1 : vehicles.find(lights_car);lit>=0) {
            const auto& car=vehicles.vehicles()[static_cast<std::size_t>(lit)];
            const auto* asset=vehicles.asset(verda_region,car.id);
            const bool interceptor=asset && asset->vehicle.definition=="interceptor";
            if(asset && asset->vehicle.definition=="ambulance") game::services::draw_ambulance_lights(car.position,car.yaw,lit,camera.position,static_cast<float>(GetTime()));
            else game::services::draw_light_bar(car.position,car.yaw,interceptor ? 1.36F : 1.6F,interceptor ? 0.0F : -.1F,interceptor ? .45F : .42F,
                                           lit,camera.position,static_cast<float>(GetTime()));
        }
        if(bus_line.running()) for(const auto& bus:bus_line.buses())
            if(bus.running && Vector3DistanceSqr(bus.position,camera.position)<350*350) world::sky::draw_headlights(bus.position,bus.yaw,sky);
        EndMode3D();
        talk_lift=0;
#ifdef OUTLAND_CITYFIX
        // Both world passes share depth. Restore the usual lens for menu portraits.
        rlSetClipPlanes(RL_CULL_DISTANCE_NEAR,RL_CULL_DISTANCE_FAR);
#endif
        if(!direct_scene) {
            EndTextureMode();
            BeginDrawing();
            ClearBackground(BLACK);
            // FXAA (and a touch of sharpening when the scene is drawn below the screen's
            // resolution) on the way to the screen; FAST graphics skips it.
            const bool smooth=render::present_begin(scene_target.texture,screen_width,screen_height,settings.graphics!=game::GameSettings::Graphics::Fast);
            DrawTexturePro(scene_target.texture,{0,0,static_cast<float>(scene_width),-static_cast<float>(scene_height)},
                {0,0,static_cast<float>(screen_width),static_cast<float>(screen_height)},{0,0},0,WHITE);
            if(smooth) render::present_end();
        }
        if(justice.wanted()>0 || justice.message_time()>0) {
            // Wanted stars and what the police just did.
            if(justice.wanted()>0) {
                const char* label="WANTED";
                const int x=screen_width/2-(MeasureText(label,20)+4*26)/2;
                DrawText(label,x,64,20,Color{255,90,80,255});
                for(int star=0;star<4;++star) {
                    const Vector2 c{static_cast<float>(x+MeasureText(label,20)+16+star*26),74};
                    DrawPoly(c,5,10,-90,star<justice.wanted() ? Color{255,215,80,255} : Color{90,90,90,200});
                }
            }
            if(justice.message_time()>0) {
                const auto& text=justice.message();
                DrawText(text.c_str(),screen_width/2-MeasureText(text.c_str(),18)/2,92,18,RAYWHITE);
            }
        }
        if(game_mode==game::GameMode::DevLab) {
            const int minutes=static_cast<int>(sky.hour*60)%1440;
            const char* clock=TextFormat("%02d:%02d  F6/F7",minutes/60,minutes%60);
            DrawText(clock,screen_width/2-MeasureText(clock,18)/2,40,18,RAYWHITE);
        }

