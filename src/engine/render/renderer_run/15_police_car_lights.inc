// Renderer::run(), part 15_police_car_lights: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // LIGHTS / L in a police car: the light bar and siren on or off (they stay on if you get out).
        if(controls.lights && driving) {
            const auto* car=vehicles.driver();
            if(const auto* asset=vehicles.asset(verda_region,car->id);
               asset && (asset->vehicle.definition=="police" || asset->vehicle.definition=="interceptor" || asset->vehicle.definition=="ambulance")) {
                lights_car=lights_car==car->id ? std::string() : car->id;
                interaction_message=lights_car.empty() ? "Emergency lights off" :
                    asset->vehicle.definition=="ambulance" ? "Lights and two-tone ON - traffic, make way" : "Emergency lights ON - traffic, make way";
                interaction_remaining=2;
            }
        }
        if(!lights_car.empty() && vehicles.find(lights_car)<0) lights_car.clear();
        // HITCH / J at the wheel of a big rig, stopped: drop the trailer, or back under it and hitch it.
        {
            const auto* car=vehicles.driver();
            const auto* asset=car ? vehicles.asset(verda_region,car->id) : nullptr;
            bool hitch=controls.hitch;
            static std::vector<int> hitch_touches;
            // (The same button for a trailer of the player's own: read by the motor trade's next frame.)
            if(asset && (asset->vehicle.definition=="semi" || !tow_action.empty()) && touch_ui) {
                std::vector<int> now;
                const Vector2 spot{screen_width*.42F-150,screen_height-92.0F};
                for(int i=0;i<outland::input::touch_count();++i) {
                    now.push_back(outland::input::touch_id(i));
                    if(std::find(hitch_touches.begin(),hitch_touches.end(),outland::input::touch_id(i))==hitch_touches.end() &&
                       Vector2Distance(outland::input::touch_position(i),spot)<46) {
                        if(asset->vehicle.definition=="semi") hitch=true; else tow_pressed=true;
                    }
                }
                hitch_touches=now;
            }
            if(hitch && asset && asset->vehicle.definition=="semi") {
                interaction_message=std::abs(car->speed)>1 ? std::string("Stop the rig first") : freight.drop_or_hitch(verda_region,vehicles,car->id);
                interaction_remaining=3;
            }
        }
        // RADIO / O at the wheel: the next station, then off.
        if(controls.radio && driving) {car_radio.press();store_settings();}
        // BACKUP / Z for a trucker: the CB - two brothers from the nearest truck stop.
        if(controls.backup && career.trucker() && game_mode==game::GameMode::Explore && player_health.alive() && !kamionistoj.empty()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const Kamionisto* stop=&kamionistoj.front();
            for(const auto& k:kamionistoj) if(Vector3Distance(k.at,feet)<Vector3Distance(stop->at,feet)) stop=&k;
            const world::roads::RoadGraph graph(verda_region);
            const Vector3 kerb=graph.nearest(stop->at).point;
            const std::string before=cb_backup.car();
            interaction_message=cb_backup.call(feet,match_time,kerb,stop->yaw,br_bots,bot_drivers,vehicles,verda_region);
            if(cb_backup.car()!=before && !cb_backup.car().empty()) {bot_drivers.reserve(cb_backup.car());vehicle_dirty=true;}
            br_bots.sync_bodies(npcs,&character_registry);
            interaction_remaining=4;
        }
        // BACKUP / Z: an officer radios the nearest station for two more.
        if(controls.backup && career.serving() && game_mode==game::GameMode::Explore && player_health.alive() && services.active()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const game::services::Unit* station=nullptr;
            for(const auto& u:services.units())
                if(u.kind==game::services::UnitKind::Police && (!station || Vector3Distance(u.home,feet)<Vector3Distance(station->home,feet))) station=&u;
            if(station) {
                const std::string before=backup.car();
                interaction_message=backup.call(feet,match_time,station->home,station->home_yaw,br_bots,bot_drivers,vehicles,verda_region);
                if(backup.car()!=before && !backup.car().empty()) {bot_drivers.reserve(backup.car());vehicle_dirty=true;}
                br_bots.sync_bodies(npcs,&character_registry);
                interaction_remaining=4;
            }
        }
        // Handbrake on JUMP (Space), boost on SPRINT (Shift), parking brake on CROUCH, horn on H.
        // Throttle: W/S (move_y) or the touch pedals - BRAKE slows, then reverses.
        const float pedal_throttle=std::clamp(-controls.move_y+controls.gas-controls.brake_pedal,-1.0F,1.0F);
        game::vehicles::VehicleInput driving_input{pedal_throttle,-controls.move_x,controls.brake,controls.crouch,IsKeyDown(KEY_H),controls.sprint};
        // Hold station during a cast. Deliberate stick or pedal input returns to the helm.
        const bool take_helm=std::abs(controls.move_x)>.3F || std::abs(controls.move_y)>.3F ||
                             controls.gas>.3F || controls.brake_pedal>.3F;
        if(boat_fish && !take_helm) driving_input={0,0,true};
        // In a LAN match the world goes on for everyone, whatever menu this player has open.
        const bool vehicle_paused=lan_match ? creator_active : creator_active||inventory_open||shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()||poker_open||mode_session.terminal()||!IsWindowFocused()
#ifdef OUTLAND_DEV_TOOLS
            || (game_mode==game::GameMode::DevLab && dev_lab.tools_open())
#endif
            ;
        const double cars_t0=GetTime();
        vehicle_dirty|=vehicles.update(dt,driving_input,verda_region,{player.position.x,player.position.y-1,player.position.z},vehicle_paused);
#ifdef OUTLAND_AIRTIME
        // Jumped into the sea: out of the car and swimming; the car is back where it took off.
        if(vehicles.events().sank) {
            const Vector3 at=vehicles.events().sank_at;
            player.position={at.x,world::layout::sea_level-game::vehicles::VehicleSystem::swim_depth+1,at.z};
            player.vertical_velocity=0;player.grounded=true;vehicle_renderer.reset_camera();
            gun_audio.land(8);haptics.land(8);vehicle_dirty=true;
            interaction_message="Splash! Swim ashore - your car was pulled out where it took off";interaction_remaining=6;
        }
#endif
        if(vehicles.events().crash>0) {gun_audio.crash(vehicles.events().crash);haptics.crash(vehicles.events().crash);}
        // Stuck (off a bridge, in a ditch, wedged on a bank, a rig that can't climb out): after a
        // few seconds of the pedal down and no way on, RELOAD / R puts it back on the nearest road,
        // in its lane, facing the way it was going, the trailer hitched up behind it again.
        if(const auto* car=vehicles.driver();car && !vehicle_paused) {
            // (A boat is slow to get going, astern above all: she's stuck only on the bottom, or
            // pinned dead still against something for twice as long.)
            if(const auto* boat_state=vehicles.boat(car->id)) {
                const bool pedal=std::abs(pedal_throttle)>.3F;
                if(pedal && boat_state->grinding>.2F && std::abs(car->speed)<.4F) vehicle_stuck+=dt;
                else if(pedal && std::abs(car->speed)<.15F) vehicle_stuck+=dt*.5F;
                else vehicle_stuck=0;
            } else if(std::abs(pedal_throttle)>.3F && std::abs(car->speed)<.8F) vehicle_stuck+=dt;
            else if(std::abs(car->speed)>2.5F) vehicle_stuck=0;
            const auto* stuck_asset=vehicles.asset(verda_region,car->id);
            const auto* stuck_type=stuck_asset ? vehicles.definition(*stuck_asset) : nullptr;
            if(vehicle_stuck>stuck_seconds && controls.reload && game_mode==game::GameMode::Explore && stuck_type && stuck_type->boat()) {
                // Aground for good (or wedged against a quay): towed off into open water nearby,
                // pointing the way she was.
                const std::string id=car->id;
                bool moved=false;
                for(float r=8;r<=120 && !moved;r+=8)
                    for(int k=0;k<16 && !moved;++k) {
                        const float a=k*PI/8;
                        const Vector3 p{car->position.x+std::sin(a)*r,world::layout::sea_level,car->position.z+std::cos(a)*r};
                        if(vehicles.fits(verda_region,p,car->yaw,stuck_type->id)) moved=vehicles.place(verda_region,id,p,car->yaw);
                    }
                interaction_message=moved ? "Towed off into deeper water" : "Nowhere to tow her - try again in a moment";
                interaction_remaining=3;
                if(moved) {vehicle_stuck=0;vehicle_dirty=true;vehicle_renderer.reset_camera();}
            } else if(vehicle_stuck>stuck_seconds && controls.reload && game_mode==game::GameMode::Explore) {
                const world::roads::RoadGraph graph(verda_region);
                const auto spot=graph.nearest(car->position);
                bool moved=false;
                if(spot.edge>=0) {
                    const float heading=std::atan2(spot.direction.x,spot.direction.z)*RAD2DEG;
                    const float way=std::abs(std::remainder(car->yaw-heading,360.0F))<=90 ? 1.0F : -1.0F;
                    const Vector3 along=Vector3Scale(spot.direction,way);
                    const Vector3 right{-along.z,0,along.x};
                    const float yaw=std::atan2(along.x,along.z)*RAD2DEG,lane=spot.width*.25F;
                    const std::string id=car->id;
                    for(const int k:{0,1,-1,2,-2,3,-3,4,-4,6,-6}) {
                        Vector3 p=Vector3Add(spot.point,Vector3Add(Vector3Scale(right,lane),Vector3Scale(along,9.0F*static_cast<float>(k))));
                        p.y=vehicles.ground(p,p.y+60);
                        if(!vehicles.fits(verda_region,p,yaw,id)) continue;
                        if(vehicles.place(verda_region,id,p,yaw)) {freight.realign(id);moved=true;break;}
                    }
                }
                interaction_message=moved ? "Back on the road" : "No room on the road here - try again in a moment";
                interaction_remaining=3;
                if(moved) {vehicle_stuck=0;vehicle_dirty=true;vehicle_renderer.reset_camera();}
            }
        } else vehicle_stuck=0;
        world_draw_stats().vehicles=world_draw_stats().vehicles*.9+(GetTime()-cars_t0)*1000*.1;
        if(driving){
            vehicle_orbit-=controls.look_x*80*dt+controls.look_dx*RAD2DEG;
            vehicle_pitch=std::clamp(vehicle_pitch-controls.look_y*dt-controls.look_dy,-1.0F,1.0F);
            // Let go of the look and the camera swings back behind the car.
            if(controls.look_x!=0 || controls.look_y!=0 || controls.look_dx!=0 || controls.look_dy!=0) vehicle_look_idle=0; else vehicle_look_idle+=dt;
            if(vehicle_look_idle>1.2F) {
                const float back=1.0F-std::exp(-dt*2.5F);
                vehicle_orbit-=std::remainder(vehicle_orbit,360.0F)*back;vehicle_pitch-=vehicle_pitch*back;
            }
        }

        interaction_remaining = std::max(0.0F, interaction_remaining - dt);
        const Vector3 loot_feet{player.position.x,player.position.y-1,player.position.z};
        const auto reachable_pickup=[&](Vector3 point){return !combat_world.trace_segment(
            {player.position.x,player.position.y+.5F,player.position.z},Vector3Add(point,{0,.1F,0}),false,false).hit();};
        if(!creator_active && game_mode != game::GameMode::DevLab) {
            loot_session.update(mode_session.terminal() ? 0.0F : dt,verda_region,loot_feet,weapons);
            if(game_mode==game::GameMode::Explore) {
                if(economy.update(loot_session.economy(),dt,vehicle_paused)) loot_session.changed();
                if(store_open) {
                    const auto action=store_ui.input(wardrobe_catalogue,screen_width,screen_height,IsWindowFocused());
                    auto& state=loot_session.economy();
                    const bool member=mafio.player_gang()==0;
                    if(action.buy_look) {
                        store_status=game::wardrobe::buy(state,wardrobe_catalogue,wardrobe_catalogue.looks()[static_cast<std::size_t>(store_ui.look())].id,member);
                        loot_session.changed();
                    }
                    if(action.buy_hat && store_ui.hat()>=0) {
                        store_status=game::wardrobe::buy(state,wardrobe_catalogue,wardrobe_catalogue.hats()[static_cast<std::size_t>(store_ui.hat())].id,member);
                        loot_session.changed();
                    }
                    if(action.no_hat && !state.hat.empty()) {game::wardrobe::take_off_hat(state);store_status="Hat off";loot_session.changed();}
                    if(action.close) {store_open=false;input_system.cancel_controls();}
                }
                if(shop_open && current_shop) {
#ifdef OUTLAND_SHOPPING
                    const auto action=play_ui.shop_input(economy,*current_shop,screen_width,screen_height,IsWindowFocused(),&item_registry);
                    if(action.changed) shop_status.clear();
                    const int quantity=action.quantity;
#else
                    const auto action=play_ui.shop_input(economy,*current_shop,screen_width,screen_height,IsWindowFocused());
                    constexpr int quantity=1;
#endif
                    if(action.close) {shop_open=false;input_system.cancel_controls();}
                    else if(action.buy || action.sell) {
                        const auto& offer=economy.offers()[action.offer];
                        shop_status=loot_session.trade(economy,*current_shop,offer,quantity,action.sell,weapons);
                        // The Armo shirt goes straight on, and into the wardrobe, not the bag.
                        if(!action.sell && offer.item==game::wardrobe::armo_shirt_item && shop_status.starts_with("Bought ")
                           && loot_session.edit_inventory().remove(std::string(game::wardrobe::armo_shirt_item),1)>0) {
                            const auto worn=game::wardrobe::give(loot_session.economy(),wardrobe_catalogue,game::wardrobe::armo_shirt_look);
                            if(!worn.empty()) shop_status+=" - "+worn;
                            loot_session.changed();
                        }
                    }
                }
            }
            if(controls.next_weapon)loot_session.changed();
            // The penthouse: buy it (anywhere on its floor), or sleep in its bed once it is yours.
            bool home_used=false;
            if(game::rules_for(game_mode).civilian_life && penthouse.inside(loot_feet) && !at_stela(loot_feet) && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open) {
                const bool owned=game::economy::Penthouse::owned(loot_session.economy());
                if(!was_in_penthouse) {interaction_message=owned ? "Home: the Stela Turo penthouse" : "Stela Turo penthouse - for sale";interaction_remaining=3;}
                if(controls.interact && loot_session.world().nearest(loot_feet,2.8F,reachable_pickup)<0) {
                    if(!owned) {
                        interaction_message=game::economy::Penthouse::buy(loot_session.economy());loot_session.changed();
                        if(game::economy::Penthouse::owned(loot_session.economy())) {gun_audio.kill_confirm();haptics.hit_given(true);}
                        interaction_remaining=4;home_used=true;
                    } else if(penthouse.near_bed(loot_feet)) {
                        // A night's sleep: morning, mended.
                        const auto clock=island_life.clock();
                        const int days=clock.minute_of_day()>=7*60 ? clock.day()+1 : clock.day();
                        island_life.set_clock(game::life::WorldClock::at(days,7,0));
                        player_health.reset();health_seen=player_health.current();
                        interaction_message="Slept until morning - "+island_life.clock().label();interaction_remaining=4;home_used=true;
                    }
                }
            }
            was_in_penthouse=penthouse.inside(loot_feet);
            // The mansion on the parking garage's roof: buy it inside, sleep in the master bedroom.
            const bool in_mansion=garage_here && game::rules_for(game_mode).civilian_life && !vehicles.driver() && garage_site.in_mansion(loot_feet);
            if(in_mansion && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open) {
                const bool owned=game::economy::SkyMansion::owned(loot_session.economy());
                if(!was_in_mansion) {interaction_message=owned ? "Home: the mansion on Parkumejo Centra" : "The mansion on Parkumejo Centra - for sale, with its own parking bay";interaction_remaining=3;}
                const auto bed=garage_site.to_world(world::garage::bed);
                const bool by_bed=std::hypot(loot_feet.x-bed.x,loot_feet.z-bed.z)<2.4F && std::abs(loot_feet.y-bed.y)<1.5F;
                if(controls.interact && !home_used && loot_session.world().nearest(loot_feet,2.8F,reachable_pickup)<0) {
                    if(!owned) {
                        interaction_message=game::economy::SkyMansion::buy(loot_session.economy());loot_session.changed();
                        if(game::economy::SkyMansion::owned(loot_session.economy())) {gun_audio.kill_confirm();haptics.hit_given(true);}
                        interaction_remaining=5;home_used=true;
                    } else if(by_bed) {
                        const auto clock=island_life.clock();
                        const int days=clock.minute_of_day()>=7*60 ? clock.day()+1 : clock.day();
                        island_life.set_clock(game::life::WorldClock::at(days,7,0));
                        player_health.reset();health_seen=player_health.current();
                        interaction_message="Slept until morning - "+island_life.clock().label();interaction_remaining=4;home_used=true;
                    }
                }
            }
            was_in_mansion=in_mansion;
            // Kristala Turo: the elevator (USE at its doors, up in the lobby or down from the
            // penthouse); the penthouse - buy it anywhere up there, sleep in its bed once it's yours.
            if(tower_here && !vehicles.driver() && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open) {
                bool up=false;
                if(lift_ride<0 && controls.interact && !home_used && tower_site.at_elevator(loot_feet,up)) {
                    lift_ride=0;lift_up=up;home_used=true;
                    interaction_message=up ? "Going up..." : "Going down...";interaction_remaining=1.5F;
                }
                const bool in_suite=game::rules_for(game_mode).civilian_life && lift_ride<0 && tower_site.in_penthouse(loot_feet);
                if(in_suite) {
                    const bool owned=game::economy::SkyPenthouse::owned(loot_session.economy());
                    if(!was_in_suite) {interaction_message=owned ? "Home: the Kristala Turo penthouse" : "The Kristala Turo penthouse - for sale";interaction_remaining=3;}
                    const auto bed=tower_site.to_world(world::tower::bed);
                    const bool by_bed=std::hypot(loot_feet.x-bed.x,loot_feet.z-bed.z)<2.4F && std::abs(loot_feet.y-bed.y)<1.5F;
                    if(controls.interact && !home_used && loot_session.world().nearest(loot_feet,2.8F,reachable_pickup)<0) {
                        if(!owned) {
                            interaction_message=game::economy::SkyPenthouse::buy(loot_session.economy());loot_session.changed();
                            if(game::economy::SkyPenthouse::owned(loot_session.economy())) {gun_audio.kill_confirm();haptics.hit_given(true);}
                            interaction_remaining=5;home_used=true;
                        } else if(by_bed) {
                            const auto clock=island_life.clock();
                            const int days=clock.minute_of_day()>=7*60 ? clock.day()+1 : clock.day();
                            island_life.set_clock(game::life::WorldClock::at(days,7,0));
                            player_health.reset();health_seen=player_health.current();
                            interaction_message="Slept until morning - "+island_life.clock().label();interaction_remaining=4;home_used=true;
                        }
                    }
                }
                was_in_suite=in_suite;
            }
            // The ride: the doors close, the screen dims, and half a second in the player stands at
            // the other end (held there till the doors open), facing out of the car.
            if(lift_ride>=0) {
                lift_ride+=dt;
                if(lift_ride>=.5F && lift_ride<lift_time-.5F) {
                    const Vector3 call=lift_up ? world::tower::penthouse_call : world::tower::lobby_call;
                    const Vector3 at=tower_site.to_world(call),ahead=tower_site.to_world({call.x,call.y,call.z-1});
                    player.position={at.x,at.y+1,at.z};player.vertical_velocity=0;
                    player.yaw=std::atan2(ahead.x-at.x,ahead.z-at.z);
                }
                if(lift_ride>=lift_time) lift_ride=-1;
            }
            // The hidden stash: USE by the holdall.
            if(stash && game::rules_for(game_mode).civilian_life && !vehicles.driver() && !game::economy::Stash::taken(loot_session.economy()) &&
               std::hypot(loot_feet.x-stash->at.x,loot_feet.z-stash->at.z)<1.8F && std::abs(loot_feet.y-stash->at.y)<1.5F &&
               controls.interact && !home_used && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open) {
                interaction_message=game::economy::Stash::take(loot_session.economy());interaction_remaining=6;home_used=true;
                loot_session.changed();gun_audio.kill_confirm();haptics.hit_given(true);
                furnish_island();   // the holdall goes with the player
            }
            // Fulmo at the race meet: the stakes, then the bet.
            if(street_race.ready() && game::rules_for(game_mode).civilian_life && !vehicles.driver() && controls.interact && !home_used &&
               !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open &&
               std::hypot(loot_feet.x-street_race.organiser().x,loot_feet.z-street_race.organiser().z)<game::racing::StreetRace::talk_range) {
                bool paid=false;
                const auto said=street_race.talk(loot_session.economy().money,paid);
                if(paid) {loot_session.economy().money-=game::racing::StreetRace::bet;loot_session.changed();}
                if(!said.empty()) {chief_line=said;chief_line_time=7;}
                home_used=true;input_system.player().interact=false;
            }
            // A word with a resident: what's going round, or the weather.
            if(game::rules_for(game_mode).civilian_life && !vehicles.driver() && controls.interact && !home_used && !island_life.empty() &&
               !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open &&
               vehicles.nearest(verda_region,loot_feet)<0 && loot_session.world().nearest(loot_feet,2.8F,reachable_pickup)<0)
                if(const auto* resident=island_life.facing(loot_feet,Vector3Subtract(camera.target,camera.position),2.6F)) {
                  if(const auto* verdan=verdan_of(*resident)) {
                    // One of the Verdans: their own words, and they remember you.
                    game::life::TalkContext talk;
                    talk.met=acquaintances.met(verdan->id);talk.night=island_life.clock().night();
                    talk.frightened=resident->fear>30;talk.activity=resident->activity;
                    if(!campaign_path.empty() && story.stage()==game::campaign::Stage::Free)
                        talk.remark=game::campaign::remark(chapter_progress(),static_cast<std::uint32_t>(std::hash<std::string>{}(verdan->id)+island_life.clock().day()));
                    chief_line=game::life::verdan_says(*verdan,talk);chief_line_time=9;
                    if(!talk.frightened && acquaintances.talked(verdan->id)) {
                        interaction_message=verdan->first_name+" calls you a friend now";
                        if(verdan->gift>0) {
                            loot_session.economy().money+=verdan->gift;loot_session.changed();
                            interaction_message+=TextFormat(" - and presses %d kr into your hand",verdan->gift);
                        }
                        interaction_remaining=5;gun_audio.kill_confirm();
                    }
                    home_used=true;input_system.player().interact=false;
                  } else {
                    const auto clock=island_life.clock();
                    const int day=clock.day();
                    int in=0;
                    const int feast=game::culture::next_feast(day,in);
                    std::string small;
                    switch((resident->id+day)%4) {
                        case 0: small=std::string(game::culture::feasts[static_cast<std::size_t>(feast)].name)+(in==1 ? " tomorrow" : " in "+std::to_string(in)+" days")+". My mother's baking already.";break;
                        case 1: small=clock.night() ? "Late to be out. Mind the ring road - the young ones race there." : "Fine day. Too fine. Something's bound to happen.";break;
                        case 2: {
                            const auto table=league.standings(clock.minutes);
                            small=table.empty() ? "Nothing much. Same as ever." : std::string(game::sports::teams[static_cast<std::size_t>(table.front().team)].name)+" are top of the Basballigo. Don't get me started.";
                            break;
                        }
                        default: small="Quiet, thank God. Long may it last.";break;
                    }
                    // Half the time, in free play: what they know you for (the life you're building).
                    if(!campaign_path.empty() && story.stage()==game::campaign::Stage::Free && (resident->id+day)%2==0)
                        if(auto known=game::campaign::remark(chapter_progress(),static_cast<std::uint32_t>(resident->id*7+day));!known.empty()) small=std::move(known);
                    const std::string town=resident->settlement>=0 && resident->settlement<static_cast<int>(verda_region.settlements().size()) ?
                        verda_region.settlements()[static_cast<std::size_t>(resident->settlement)].id : std::string();
                    chief_line=resident->first_name+" "+resident->family_name+": \""+gossip.tell(clock.minutes,town,static_cast<std::uint32_t>(resident->id*31+day),small)+"\"";
                    chief_line_time=7;
                    home_used=true;input_system.player().interact=false;
                  }
                }
            // The ballparks' stands: USE to sit down and watch; USE (or walk off) to get up.
            if(game::rules_for(game_mode).civilian_life && !vehicles.driver()) {
                if(stand_seat.on) {
                    if(controls.interact || std::abs(controls.move_x)>.3F || std::abs(controls.move_y)>.3F || controls.jump) {
                        stand_seat.on=false;home_used=true;input_system.player().interact=false;
                        player.position={stand_seat.at.x,stand_seat.at.y+1.0F,stand_seat.at.z};player.vertical_velocity=0;
                    }
                } else if(controls.interact && !home_used) {
                    Vector3 seat{};float yaw=0;
                    if(stand_seat_near(loot_feet,seat,yaw)) {
                        stand_seat={true,seat,yaw};home_used=true;input_system.player().interact=false;
                        interaction_message="You take a seat in the stands. USE to get up";interaction_remaining=3;
                    }
                }
            } else stand_seat.on=false;
            // Fishing from a boat: she lies where she stopped, the angler at her rail on the side the
            // cast goes (turn the view to fish the other side). Throttle or steering puts the rod
            // away and she's under way; JUMP goes over the side.
            if(boat_fish) {
                const auto* car=vehicles.driver();
                const auto* a=car ? vehicles.asset(verda_region,car->id) : nullptr;
                const auto* d=a ? vehicles.definition(*a) : nullptr;
                namespace F=game::fishing;
                if(!d || !d->boat() || !fishing.active() || !player_health.alive() || loot_session.inventory().count("fishing_rod")<=0) {
                    boat_fish=false;fishing.stop();
                } else if(take_helm) {
                    boat_fish=false;fishing.stop();rod_in_hands=false;
                    interaction_message="Rod away - under way";interaction_remaining=2;
                } else if(controls.jump) {
                    boat_fish=false;fishing.stop();rod_in_hands=false;
                    Vector3 out{};
                    if(vehicles.exit(verda_region,out,true)) {
                        player.position=Vector3Add(out,{0,1,0});player.vertical_velocity=0;vehicle_renderer.reset_camera();
                        interaction_message="Over the side";interaction_remaining=2;
                    }
                } else {
                    if(fishing.stage()==F::Stage::Ready || fishing.stage()==F::Stage::Winding) {
                        const Vector3 look=Vector3Subtract(camera.target,camera.position);
                        if(std::hypot(look.x,look.z)>.01F) fish_yaw=std::atan2(look.x,look.z);
                    }
                    const float turn=a->rotation_y*DEG2RAD;
                    const Vector3 right{std::cos(turn),0,-std::sin(turn)},fore{std::sin(turn),0,std::cos(turn)};
                    const float side=std::sin(fish_yaw)*right.x+std::cos(fish_yaw)*right.z>=0 ? 1.0F : -1.0F;
                    // Where to stand: the trawler's afterdeck by the bulwark, the dinghy forward of
                    // the helm seat, the rowing boat between the thwarts.
                    float lx=side*.3F,lz=.3F,drop=.5F;
                    if(d->length>8) {lx=side*1.4F;lz=-3.4F;drop=.8F;}
                    else if(d->id=="boat_dinghy") {lx=side*.35F;lz=-.4F;drop=.55F;}
                    const Vector3 seat=vehicles.seat(verda_region);
                    boat_fish_at={a->position.x+right.x*lx+fore.x*lz,seat.y-drop+1.0F,a->position.z+right.z*lx+fore.z*lz};
                    player.position=boat_fish_at;
                    player.vertical_velocity=0;
                }
            }
            // Touch USE normally appears only near an interactable. Sample the shore
            // periodically for the button, then check the exact heading on the tap.
            if(touch_ui && !vehicles.driver() && !swimming && !fishing.active() &&
               game::rules_for(game_mode).civilian_life && loot_session.inventory().count("fishing_rod")>0) {
                if(GetTime()>=shore_check) {
                    shore_check=GetTime()+.2;
                    const auto p=player.position;
                    shore_cast=false;
                    if(!fish_water_at(p.x,p.z,p.y-1))
                        for(float d=4;d<=30 && !shore_cast;d+=2)
                            shore_cast=fish_water_at(p.x+std::sin(player.yaw)*d,p.z+std::cos(player.yaw)*d,p.y-1);
                }
            } else shore_cast=false;
            // The rod in hands (rod_in_hands): selected in the weapon cycle (GUN / Q), or taken out with
            // USE facing the water from its edge. On foot it fishes wherever you face; walking off or
            // jumping with the line out reels in (the rod stays in hand). Cycling on puts it away.
            const bool rod=loot_session.inventory().count("fishing_rod")>0;
            if(rod_in_hands && (!rod || !player_health.alive() || swimming || !game::rules_for(game_mode).civilian_life ||
                                (vehicles.driver() && !vehicles.boat(vehicles.driver()->id)))) {
                rod_in_hands=false;
                if(!boat_fish) fishing.stop();
            }
            // On your own boat, with the rod in hand: it goes over the side once she's stopped clear of
            // the land (as USE does there).
            if(rod_in_hands && vehicles.driver() && !boat_fish) {
                Vector3 shore{};
                const auto* boat=vehicles.asset(verda_region,vehicles.driver()->id);
                if(boat && std::abs(vehicles.driver()->speed)<1.5F && !vehicles.landing(verda_region,shore)) {
                    boat_fish=true;fishing.start();
                    fish_yaw=boat->rotation_y*DEG2RAD+PI/2;
                    interaction_message=touch_ui ? "Rod out over the side - hold ROD to cast. HELM puts it away" : "Rod out over the side - hold FIRE to cast. USE puts it away";
                    interaction_remaining=4;
                }
            }
            if(game::rules_for(game_mode).civilian_life && !vehicles.driver() && !stand_seat.on && !inventory_open && player_health.alive() && !swimming &&
               !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open) {
                namespace F=game::fishing;
                const Vector3 ahead{std::sin(player.yaw),0,std::cos(player.yaw)};
                if(rod_in_hands) {
                    if(!fishing.active()) {fishing.start();fish_yaw=player.yaw;}
                    // Walking off or jumping with the line out reels it in; the rod stays in hand.
                    const bool line_out=fishing.stage()!=F::Stage::Ready && fishing.stage()!=F::Stage::Winding;
                    if(line_out && (std::abs(controls.move_x)>.3F || std::abs(controls.move_y)>.3F || controls.jump)) {
                        fishing.start();fish_yaw=player.yaw;
                        interaction_message="Reeled in";interaction_remaining=1.2F;
                    }
                } else if(controls.interact && !home_used && rod &&
                          vehicles.nearest(verda_region,{player.position.x,player.position.y-1,player.position.z})<0) {   // (a boat alongside: USE boards her)
                    const float feet_y=player.position.y-1.0F;
                    bool water=false;
                    for(float d=4;d<=30 && !water;d+=2) water=fish_water_at(player.position.x+ahead.x*d,player.position.z+ahead.z*d,feet_y);
                    // Only at the edge: no long walk to the sea behind the reach of a cast.
                    if(water && !fish_water_at(player.position.x,player.position.z,feet_y)) {
                        rod_in_hands=true;weapons.holster();
                        fishing.start();fish_yaw=player.yaw;
                        home_used=true;input_system.player().interact=false;
                        interaction_message=touch_ui ? "Rod out - hold CAST to wind up, let go to throw. GUN puts it away" : "Rod out - hold FIRE to wind up, let go to cast. Q puts it away";
                        interaction_remaining=4;
                    }
                }
            } else if(fishing.active() && !boat_fish) fishing.stop();
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_BOAT=boat_dinghy: once the game is up, that boat in the first free slip at
            // Suda Haveno's marina, the player at her helm (to check the boats on the water).
            if(static const char* dev_boat=std::getenv("OUTLAND_DEV_BOAT");dev_boat && GetTime()>90 && (!vehicles.driver() || std::getenv("OUTLAND_DEV_BOAT_AT"))) {
                const std::string type=dev_boat;dev_boat=nullptr;
                // (Out of whatever the player was driving first: OUTLAND_DEV_DRIVE and a boat together.)
                if(Vector3 out{};vehicles.driver()) vehicles.exit(verda_region,out,true);
                const auto& yard=world::marina::marinas[0];
                const auto* def=vehicles.registry().find(type);
                // OUTLAND_DEV_BOAT_AT="x,z,yaw": out at sea there instead (to try fishing from her).
                if(const char* at=std::getenv("OUTLAND_DEV_BOAT_AT"); at && def) {
                    float x=0,z=0,yaw=0;
                    if(std::sscanf(at,"%f,%f,%f",&x,&z,&yaw)==3) {
                        const Vector3 p{x,world::layout::sea_level,z};
                        if(vehicles.spawn(verda_region,p,yaw,type)) {
                            const auto id=vehicles.last_spawned();
                            vehicles.place(verda_region,id,p,yaw);
                            const int index=vehicles.find(id);
                            TraceLog(LOG_INFO,"OUTLAND_DEV_BOAT_AT: %s entered %d",type.c_str(),index>=0 && vehicles.enter(verda_region,index,p) ? 1 : 0);
                            // (OUTLAND_DEV_OWN=1: and she's the player's own - to winch her onto a trailer.)
                            if(const char* own=std::getenv("OUTLAND_DEV_OWN"); own && *own=='1') {
                                game::autos::OwnedCar c;
                                c.definition=type;c.vehicle=id;c.at=p;c.yaw=yaw;
                                if(auto* a=vehicles.asset(verda_region,id)) a->vehicle.marker="owned_"+id;
                                owned_cars.push_back(c);
                            }
                        }
                    }
                    def=nullptr;
                }
#ifdef OUTLAND_TOWBOAT
                // OUTLAND_DEV_WRECK=1: and she's a wreck; =2: only out of fuel (to try the towboat).
                if(const char* wreck=std::getenv("OUTLAND_DEV_WRECK");wreck && vehicles.driver())
                    if(auto* a=vehicles.asset(verda_region,vehicles.driver()->id)) {
                        if(*wreck=='2') a->vehicle.fuel=0; else {a->vehicle.health=a->vehicle.engine=0;a->vehicle.destroyed=true;}
                    }
#endif
                for(int slip=0;def && slip<yard.slips();++slip) {
                    const Vector3 berth=yard.berth(slip,def->length);
                    const float yaw=yard.berth_yaw(slip);
                    if(!vehicles.fits(verda_region,berth,yaw,type)) continue;
                    if(!vehicles.spawn(verda_region,berth,yaw,type)) continue;
                    const auto id=vehicles.last_spawned();
                    vehicles.place(verda_region,id,berth,yaw);
                    const int index=vehicles.find(id);
                    // (The helm is taken from her side: wherever the player was left standing.)
                    const Vector3 feet{berth.x,berth.y,berth.z};
                    TraceLog(LOG_INFO,"OUTLAND_DEV_BOAT: %s at %.0f,%.0f entered %d",type.c_str(),berth.x,berth.z,index>=0 && vehicles.enter(verda_region,index,feet) ? 1 : 0);
                    break;
                }
            }
            // OUTLAND_DEV_HOLD=1: a tuna and a cod in the boat's fish hold (to try selling the catch).
            if(static bool dev_hold=[]{const char* v=std::getenv("OUTLAND_DEV_HOLD");return v && *v=='1';}();dev_hold) {
                dev_hold=false;
                // (In the hold of the first boat of yours lying in a Suda slip, or the first boat at all.)
                std::string boat;
                for(const auto& c:owned_cars) if(const auto* a=c.stored.empty() ? vehicles.asset(verda_region,c.vehicle) : nullptr;
                                                 a && world::marina::marinas[0].slip_at(a->position)>=0) {boat=c.vehicle;break;}
                if(!boat.empty()) fish_holds[hold_key(boat)]={{game::fishing::Species::Tinuso,120},{game::fishing::Species::Moruo,6}};
                TraceLog(LOG_INFO,"OUTLAND_DEV_HOLD: %s",boat.c_str());
            }
            // OUTLAND_DEV_FISH=1: a rod and bait in the bag, and the rod out once standing still
            // (to check the pose and the HUD).
            if(static bool dev_fish=[]{const char* v=std::getenv("OUTLAND_DEV_FISH");return v && *v=='1';}();dev_fish && GetTime()>90) {
                dev_fish=false;
                const int rods=loot_session.edit_inventory().add(item_registry,"fishing_rod",1);
                const int baits=loot_session.edit_inventory().add(item_registry,"bait",10);
                TraceLog(LOG_INFO,"OUTLAND_DEV_FISH: rod %d, bait %d",rods,baits);
                loot_session.changed();
                if(!vehicles.driver()) {rod_in_hands=true;weapons.holster();fishing.start();fish_yaw=player.yaw;}
            }
#endif
            if(fishing.active()) {
                namespace F=game::fishing;
                const bool fire=controls.fire && !creator_active && !inventory_open;
                const F::Input in{fire,fire && !fish_fire_was};
                fish_fire_was=fire;
                const int hour=static_cast<int>(island_life.empty() ? 12.0F : island_life.clock().hour());
                if(!boat_fish && (fishing.stage()==F::Stage::Ready || fishing.stage()==F::Stage::Winding)) fish_yaw=player.yaw;
                const auto event=fishing.update(dt,in,fish_water,hour,loot_session.inventory().count("bait")>0,fish_rng);
                if(event==F::Event::Bite || event==F::Event::Hooked || event==F::Event::Landed || event==F::Event::Snapped || event==F::Event::Escaped || event==F::Event::Missed)
                    TraceLog(LOG_INFO,"OUTLAND fishing: event %d (%s %.1f kg)",static_cast<int>(event),F::info(fishing.last_catch().species).name,fishing.last_catch().kg);
                const Vector3 ahead{std::sin(fish_yaw),0,std::cos(fish_yaw)};
                switch(event) {
                    case F::Event::Splash: {
                        const float x=player.position.x+ahead.x*fishing.cast_distance(),z=player.position.z+ahead.z*fishing.cast_distance();
                        if(!fish_water_at(x,z,player.position.y-1.0F)) {fishing.fail("It landed on dry ground - face the water");interaction_message=fishing.note();interaction_remaining=2.5F;}
                        else {
                            if(fishing.baited()) {loot_session.edit_inventory().remove("bait",1);loot_session.changed();}
                            fish_water=boat_fish ? fish_sea_kind(x,z,player.position.y-1.0F) : fish_water_kind(x,z,player.position.y-1.0F);
                            TraceLog(LOG_INFO,"OUTLAND fishing: the float in the %s at %.0f %.0f",F::water_name(fish_water),x,z);
                        }
                        break;
                    }
                    case F::Event::Bite: haptics.hit_taken(3);break;
                    case F::Event::Hooked:
                        haptics.hit_taken(8);
                        interaction_message=F::info(fishing.last_catch().species).heavy>=.4F ?
                            "Something BIG! Let go when it surges, reel when it rests - it tires" : "Hooked! Hold FIRE to reel - ease off when the line's tight";
                        interaction_remaining=4;break;
                    case F::Event::Missed: case F::Event::Snapped: case F::Event::Escaped:
                        if(event==F::Event::Snapped) haptics.hit_taken(14);
                        interaction_message=F::event_text(event);interaction_remaining=3;break;
                    case F::Event::Landed: {
                        const auto& fish=fishing.last_catch();
                        const auto& kind=F::info(fish.species);
                        const bool best=fish_journal.record(fish);
                        // From a boat: into her hold if it has room, else the bag.
                        bool kept=false,held=false;
                        if(const auto* boat=boat_fish ? vehicles.driver() : nullptr;
                           boat && hold_used(hold_key(boat->id))+game::fishing::hold_space(fish.species)<=hold_room_of(boat->id)) {
                            fish_holds[hold_key(boat->id)].push_back({fish.species,fish.kg});held=true;
                        } else if(kind.heavy<.4F || !boat_fish) kept=loot_session.edit_inventory().add(item_registry,kind.item,1)>0;
#ifdef OUTLAND_WATERFRONT
                        loot_session.changed(); // Even released catches update the journal.
#else
                        if(kept) loot_session.changed();
#endif
                        haptics.hit_given(false);
                        // (Under a kilo in grams: a sardine is 30-150 g, which read "0.0 kg".)
                        const std::string weight=fish.kg<1 ? TextFormat("%d g",static_cast<int>(std::lround(fish.kg*1000))) : TextFormat("%.1f kg",fish.kg);
                        interaction_message=TextFormat("%s (%s) - %s%s%s",kind.name,kind.english,weight.c_str(),
                            fish.trophy ? "  TROPHY!" : best ? "  your biggest yet" : "",
                            held ? "  - in the hold" : kept ? "" : boat_fish ? "  - no room in the hold or the bag, it went back" : "  - no room in the bag, it went back");
                        interaction_remaining=4;
                        break;
                    }
                    default: break;
                }
            } else fish_fire_was=controls.fire;
            // Its parking bay: the owner's; anyone else is told it's private.
            if(garage_here && game::rules_for(game_mode).civilian_life) {
                const auto* car=vehicles.driver();
                const bool in_bay=car && std::abs(car->speed)<.8F && garage_site.in_bay(car->position);
                if(in_bay && !was_in_bay) {
                    interaction_message=game::economy::SkyMansion::owned(loot_session.economy()) ? "Your own bay, at your own front door. It stays here till you're back"
                                                                                                  : "PRIVATA - the mansion's owner parks here";
                    interaction_remaining=4;
                }
                was_in_bay=in_bay;
            }
            // The homes for sale: buy the one you stand in; at home, sleep in your bed.
            home_here=nullptr;
            if(game::rules_for(game_mode).civilian_life && !vehicles.driver())
                for(const auto& home:homes_for_sale) if(game::economy::inside(home,loot_feet)) {home_here=&home;break;}
            // Ron's house, before he has handed it over, is just his.
            if(home_here && home_here->price<=0 && !game::economy::owns(loot_session.economy(),*home_here)) home_here=nullptr;
            if(home_here && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open && !home_used) {
                const bool owned=game::economy::owns(loot_session.economy(),*home_here);
                if(home_here!=was_in_home) {interaction_message=owned ? "Home: "+home_here->name : home_here->name+" - for sale";interaction_remaining=3;}
                if(controls.interact && loot_session.world().nearest(loot_feet,2.8F,reachable_pickup)<0) {
                    if(!owned) {
                        interaction_message=game::economy::buy(loot_session.economy(),*home_here);loot_session.changed();
                        if(game::economy::owns(loot_session.economy(),*home_here)) {
                            gun_audio.kill_confirm();haptics.hit_given(true);
                            furnish_island();rebuild_signs();   // the furniture moves in; the board comes down
                        }
                        interaction_remaining=4;home_used=true;
                    } else {
                        bool by_bed=false;
                        for(const auto& piece:game::interiors::furnish_home(game::economy::place_of(*home_here),home_here->centre.y))
                            if(piece.model.ends_with("bed_double.glb") && std::hypot(piece.at.x-loot_feet.x,piece.at.z-loot_feet.z)<2.4F) by_bed=true;
                        if(by_bed) {
                            const auto clock=island_life.clock();
                            const int days=clock.minute_of_day()>=7*60 ? clock.day()+1 : clock.day();
                            island_life.set_clock(game::life::WorldClock::at(days,7,0));
                            player_health.reset();health_seen=player_health.current();
                            interaction_message="Slept until morning - "+island_life.clock().label();interaction_remaining=4;home_used=true;
                        }
                    }
                }
            }
            was_in_home=home_here;
            if(controls.interact && !home_used && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && !vehicles.driver() && vehicles.nearest(verda_region,loot_feet)<0 &&
               prison_until<0 && booking.stage<0 && !(gate_pickup.active && Vector3Distance(loot_feet,gate_pickup.at)<4.5F)){
                interaction_message=loot_session.interact(loot_feet,weapons,reachable_pickup);interaction_remaining=2.5F;
                if(interaction_message.starts_with("Picked up")) gun_audio.pickup();
            }
            if(inventory_open){
                const auto action=loot_ui.update(loot_session.inventory(),screen_width,screen_height,IsWindowFocused());
                if(action.close){inventory_open=false;input_system.cancel_controls();}
                else if(player_health.alive() && action.use){interaction_message=loot_session.use(action.selected,weapons,player_health);interaction_remaining=3;}
                else if(player_health.alive() && (action.drop_one || action.drop_stack)){
                    const Vector3 destination{loot_feet.x+std::sin(player.yaw)*1.2F,loot_feet.y,loot_feet.z-std::cos(player.yaw)*1.2F};
                    interaction_message=loot_session.drop(action.selected,action.drop_stack,destination,weapons,reachable_pickup);interaction_remaining=3;
                }
            }
        }

