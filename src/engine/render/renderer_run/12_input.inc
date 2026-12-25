// Renderer::run(), part 12_input: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // INPUT
        // ====================================================

        vehicles.begin_frame();
        bool creator_active = false;
        std::function<bool(Vector2)> reserved = [&](Vector2 point) {
#ifdef OUTLAND_WAYFINDER
            if(game_mode==game::GameMode::Explore && !lan_match && vehicles.driver() && !vehicles.boat(vehicles.driver()->id) &&
               CheckCollisionPointRec(point,game::wayfinder::dashboard(screen_width,screen_height))) return true;
#endif
            return CheckCollisionPointRec(point, audio_button);
        };
#ifdef OUTLAND_DEV_TOOLS
        bool dev_modal=false;
        if(game_mode==game::GameMode::DevLab) {
            const bool tools_were_open=dev_lab.tools_open();
            dev_lab.update(screen_width,screen_height,!dev_lab.building());
            dev_modal=tools_were_open || dev_lab.tools_open();
            if(dev_modal)input_system.cancel_controls();
            if(dev_lab.take_build_toggle()) {
                Vector3 exit{};
                if(!vehicles.driver() || vehicles.exit(verda_region,exit,true)) {
                    if(exit.x!=0||exit.y!=0||exit.z!=0)player.position=Vector3Add(exit,{0,1,0});
                    dev_lab.toggle_build();creator_touch_ui.set_inventory_open(false);
                    dev_modal=true;input_system.cancel_controls();vehicle_renderer.reset_camera();
                }
            }
            if(dev_lab.take_vehicle_spawn() && vehicles.spawn(verda_region,{player.position.x,player.position.y-1,player.position.z},player.yaw*RAD2DEG)){vehicle_dirty=true;creator_session.runtime_changed();}
            if(dev_lab.take_return()&&has_previous_location){vehicles.leave_session();std::swap(player.position,previous_location);player.vertical_velocity=0;player.grounded=true;vehicle_renderer.reset_camera();}
        }
        creator_active = game_mode == game::GameMode::DevLab && dev_lab.building();
        // Leaving the builder: whatever was placed or removed changes where bodies can walk.
        if(nav_was_building && !creator_active) nav_grid.clear();
        nav_was_building=creator_active;
        creator_controller.set_enabled(creator_active);
        creator_touch_ui.set_desktop(!touch_ui);
        creator_touch_ui.update(creator_controller, screen_width, screen_height, dev_modal || !IsWindowFocused(),
            [&](Vector2 p){return CheckCollisionPointRec(p,audio_button) || dev_lab.owns_point(p,screen_width,screen_height) || input_system.navigation_owns_point(p,screen_width,screen_height);});
        if (creator_active) {
            reserved = [&](Vector2 point) {
                return CheckCollisionPointRec(point, audio_button) || dev_lab.owns_point(point,screen_width,screen_height) ||
                    creator_touch_ui.owns_point(point, screen_width, screen_height);
            };
        }
#endif
#ifdef OUTLAND_DEV_TOOLS
        if(game_mode==game::GameMode::DevLab && !creator_active)reserved=[&](Vector2 point){return CheckCollisionPointRec(point,audio_button)||dev_lab.owns_point(point,screen_width,screen_height);};
#endif
        // The map is modal like the bag; MAP / M opens it during play.
        if(!stela_modal && !map_screen.is_open() && !pause_menu.is_open() && game_mode!=game::GameMode::DevLab && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open && !mode_session.terminal() &&
           (map_screen.tapped_map_button(screen_width,screen_height,IsWindowFocused()) || (IsWindowFocused() && (settings.bindings.pressed(input::Action::Map,mouse_captured) || input::gamepad::pressed(GAMEPAD_BUTTON_MIDDLE_LEFT))))) {
            map_screen.open();input_system.cancel_controls();
        }
        if(map_screen.is_open() && mode_session.terminal()) map_screen.close();
        // The equipment panel is modal: BAG closes it and GUN changes equipment.
        if(pause_menu.is_open() || stela_modal) {
            input_system.update(screen_width,screen_height,true,true,[](Vector2){return true;});
            input_system.player()={};
        } else if(map_screen.is_open()) {
            input_system.update(screen_width,screen_height,true,true,[](Vector2){return true;});
            input_system.player()={};
            settings.volume=environment_audio.volume();settings.muted=environment_audio.muted();
            const auto change=map_screen.update(settings,screen_width,screen_height,IsWindowFocused());
            if(change!=game::MapScreen::Change::None) {apply_settings();store_settings();}
            if(change==game::MapScreen::Change::Close) input_system.cancel_controls();
        } else if(shop_open || store_open || poker_open || mode_session.terminal()) {
            input_system.update(screen_width,screen_height,true,true,[](Vector2){return true;});
            input_system.player()={};
        } else if (inventory_open) {
            // The bag owns every touch. Keyboard I/Tab still pass through, then
            // gameplay movement/fire is cleared below.
            input_system.update(screen_width,screen_height,true,!IsWindowFocused(),[](Vector2){return true;});
            const bool switch_weapon = input_system.player().next_weapon;
            if (input_system.player().inventory) {
                inventory_open = false;
                input_system.cancel_controls();
            }
            input_system.player() = {};
            input_system.player().next_weapon = switch_weapon;
        } else {
            const bool town_building=game::rules_for(game_mode).civilian_life;
            if(town_building) reserved=[&,base=reserved](Vector2 point){return base(point) || build_mode.owns_point(point,screen_width,screen_height);};
            input_system.set_driving(vehicles.driver()!=nullptr); // steer left, pedals right, pan above
            {
                // At the wheel only a roof gun fires (the FIRE button shows for it).
                const auto* wheel=vehicles.driver();
                const auto* wheel_asset=wheel ? vehicles.asset(verda_region,wheel->id) : nullptr;
                const bool armed_at_wheel=wheel_asset && wheel_asset->vehicle.gun && !wheel_asset->vehicle.destroyed;
                input_system.set_drive_by(armed_at_wheel);touch_hud.set_drive_by(armed_at_wheel);
                // At the wheel of a police car (any patrol car, or the Interceptor): LIGHTS.
                const auto* car=vehicles.driver();
                const auto* asset=car ? vehicles.asset(verda_region,car->id) : nullptr;
                // (And an ambulance: its lights and two-tone are on the same button.)
                const bool police_car=asset && (asset->vehicle.definition=="police" || asset->vehicle.definition=="interceptor" || asset->vehicle.definition=="ambulance");
                input_system.set_police_car(police_car);touch_hud.set_police_car(police_car,police_car && lights_car==car->id);
                const bool tagger=!car && player_gang()>=0;
                input_system.set_tagger(tagger);touch_hud.set_tagger(tagger);
                const bool officer=!car && career.serving() && game_mode==game::GameMode::Explore;
                input_system.set_officer(officer);touch_hud.set_officer(officer);
                const bool aboard=wheel && vehicles.boat(wheel->id);
                input_system.set_boat_fishing(aboard && boat_fish);
                touch_hud.set_boat(aboard,boat_fish);
                const bool rod_on_foot=rod_in_hands && !car;
                input_system.set_rod(rod_on_foot);touch_hud.set_rod(rod_on_foot);
                const bool usable=use_available || (shore_cast && !rod_in_hands) || boat_fish;   // (the rod in hand is put away with GUN, not USE)
                input_system.set_usable(usable);touch_hud.set_usable(usable);
                const bool can_throw=grenades.count()>0, can_heal=loot_session.can_heal(player_health);
                input_system.set_kit(can_throw,can_heal);touch_hud.set_kit(can_throw,can_heal);
                touch_hud.set_more(input_system.more_open());
            }
            input_system.set_look_stick(creator_active);
            input_system.update(screen_width, screen_height, !creator_active && !build_mode.active(),
#ifdef OUTLAND_DEV_TOOLS
                !IsWindowFocused() || dev_modal || (creator_active && creator_touch_ui.inventory_open()),
#else
                !IsWindowFocused(),
#endif
                reserved);
            if (input_system.player().inventory && game_mode != game::GameMode::DevLab) {
                inventory_open = true;
                loot_ui.opened();
                input_system.cancel_controls();
            }
        }
#ifdef OUTLAND_DEV_TOOLS
        if(game_mode==game::GameMode::DevLab && dev_lab.tools_open())input_system.cancel_controls();
#endif
        if((!player_health.alive() || mode_session.terminal()) && !creator_active) input_system.player()={};
#ifdef OUTLAND_RESCUE
        if(film_cover>0) {
            film_cover-=std::min(GetFrameTime(),.1F);   // (the frame after a load can take seconds)
            if(film_cover>1) input_system.player()={};
        }
#endif
        {
            // Mouse look: the pointer is captured while playing and freed for every menu and panel.
            bool dev_ui=false;
#ifdef OUTLAND_DEV_TOOLS
            // On a PC the builder keeps the mouse (crosshair building) until the assets open.
            dev_ui=game_mode==game::GameMode::DevLab && (dev_lab.tools_open() || (creator_active && (touch_ui || creator_touch_ui.inventory_open())));
#endif
            const bool want=!stela_modal && !touch_ui && IsWindowFocused() && !pause_menu.is_open() && !map_screen.is_open() && !inventory_open &&
                !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !mode_session.terminal() && !dev_ui;
            input::PointerEvents::capture_mouse(want);
            mouse_wanted=want;
            build_mode.set_mouse_aim(mouse_captured);
        }
        // The drop: the stick steers the jump and JUMP (or USE) leaves the helicopter, then opens
        // the parachute; everything else waits for the ground (looking round still works).
        game::aircraft::DiveInput dive_input;
        bool drop_action=false,drop_switch=false;
        if(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed) {
            auto& held=input_system.player();
            dive_input.forward=-held.move_y;dive_input.strafe=held.move_x;
            drop_action=held.jump || held.interact;
            drop_switch=held.reload;
            const float dx=held.look_dx,dy=held.look_dy,lx=held.look_x,ly=held.look_y;
            held={};
            held.look_dx=dx;held.look_dy=dy;held.look_x=lx;held.look_y=ly;
        }
        if(player_health.downed()) {
            // Down: crawl and look round, nothing else.
            auto& held=input_system.player();
            held.fire=held.aim=held.jump=held.sprint=held.reload=held.grenade=held.heal=held.tag=held.sight=false;
            held.next_weapon=held.fire_mode=held.interact=held.backup=held.inventory=held.toggle_view=false;
            held.crouch=true;
        }
        if(squad_play() && player_health.alive() && !player_health.downed() && !vehicles.driver() && !mode_session.terminal()) {
            // USE beside a downed teammate: kneel and pick them up (USE again stops).
            auto& held=input_system.player();
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const auto near=game::lan::SquadRevive::downed_near(feet,lan_play.remotes(),teammate);
            if(held.interact && (near!=game::lan::SquadRevive::nobody || squad_revive.helping()!=game::lan::SquadRevive::nobody)) {
                held.interact=false;
                if(squad_revive.helping()!=game::lan::SquadRevive::nobody) squad_revive.stop_helping();
                else squad_revive.help(near);
            }
        }
#ifdef OUTLAND_BANKA
        const auto bank_role=career.on_duty() ? game::banka::Role::Police :
            player_gang()>=0 ? game::banka::Role::Gang : game::banka::Role::Visitor;
        const bool bank_available=game_mode==game::GameMode::Explore && !lan_match && city_bank.found() &&
            player_health.alive() && !player_health.downed() && !mode_session.terminal();
        if(!bank_available) city_bank.interrupt();
        if(city_bank.riding()) {
            input_system.cancel_controls();
            Vector3 arrival{};
            if(!pause_menu.is_open() && !map_screen.is_open() && city_bank.tick(dt,arrival)) {
                player.position={arrival.x,arrival.y+1,arrival.z};
                player.vertical_velocity=0;
                player.yaw=city_bank.exit_yaw();
            }
        }
#endif
        const input::PlayerInput& controls = input_system.player();
        // On the phone: USE answers it, then each line (the last hangs up).
        if(controls.interact && phone.on_call() && !inventory_open && !map_screen.is_open() && !pause_menu.is_open()) {
            phone.next();input_system.player().interact=false;
        }
#ifdef OUTLAND_STELA
        if(stela_modal) {
            stela_lift.input(screen_width,screen_height);
            if(int floor=stela_lift.advance(dt);floor>=0) {
                auto call=game::stela::landing(floor);
                const auto at=penthouse.to_world(call);
                call.z-=1;
                const auto ahead=penthouse.to_world(call);
                player.position={at.x,at.y+1,at.z};
                player.vertical_velocity=0;
                player.yaw=std::atan2(ahead.x-at.x,ahead.z-at.z);
            }
            if(!stela_lift.active()) input_system.cancel_controls();
        } else if(controls.interact && stela_available && !build_mode.active() &&
                  stela_lift.open(penthouse,{player.position.x,player.position.y-1,player.position.z})) {
            input_system.cancel_controls(); // Consume USE before loot and property transactions.
        }
#endif
        {
            // BUILD (K): lay roads, homes and bus stops in Explore, on foot.
            const bool can_build=!stela_modal && game::rules_for(game_mode).civilian_life && !vehicles.driver() && !map_screen.is_open() &&
                !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !mode_session.terminal() && player_health.alive();
            build_mode.tick(dt);
            bool toggled_now=false;
            if(can_build && build_mode.toggled(screen_width,screen_height,IsWindowFocused())) {
                build_mode.set_active(!build_mode.active());input_system.cancel_controls();toggled_now=true;
            }
            if(!can_build && build_mode.active()) build_mode.set_active(false);
            if(build_mode.active() && !toggled_now) {
                const auto change=build_mode.update(verda_region,player_builds,camera.position,Vector3Subtract(camera.target,camera.position),
                    {player.position.x,player.position.y-1,player.position.z},screen_width,screen_height,IsWindowFocused());
                if(change.changed) {
                    player_builds.apply(verda_region);
                    world::physics::MeshCollisionLibrary::preload(verda_region);
                    nav_grid.clear();rebuild_signs();static_world.invalidate();
                    if(change.transit && bus_line.running()) {
                        // New stops and streets join Linio 1: the line is laid out again.
                        bus_line.stop(verda_region,vehicles);
                        if(bus_line.build(verda_region,vehicles,&character_registry,++bus_seed)) bus_line.start(verda_region,vehicles);
                        bus_dwell_seen.clear();
                    }
                    std::string builds_error;
                    if(!player_builds.save(builds_path,builds_error)) TraceLog(LOG_WARNING,"Player builds: %s",builds_error.c_str());
                }
            }
        }
#ifdef OUTLAND_BANKA
        if(bank_available && controls.interact && !vehicles.driver() && !build_mode.active() && !inventory_open &&
           !shop_open && !store_open && !map_screen.is_open() && !pause_menu.is_open()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            if(!city_bank.prompt(feet,bank_role).empty()) {
                const auto result=city_bank.use(feet,bank_role);
                input_system.cancel_controls();
                if(!result.message.empty()) {
                    interaction_message=result.message;
                    if(result.reward) {
                        auto& money=loot_session.economy().money;
                        const auto amount=std::min<std::int64_t>(result.reward,1000000000-money);
                        money+=amount;
                        interaction_message+=" +"+std::to_string(amount)+" kr";
                        loot_session.changed();
                    }
                    interaction_remaining=5;
                }
            }
        }
#endif
        vehicle_reconcile_timer+=dt;
        if(vehicle_reconcile_timer>=.5F){vehicle_dirty|=vehicles.reconcile(verda_region);vehicle_reconcile_timer=0;}
        const Vector3 shop_feet{player.position.x,player.position.y-1,player.position.z};
#ifdef OUTLAND_COUNTERS
        const auto* nearby_shop=game_mode==game::GameMode::Explore && !vehicles.driver() ?
            game::counters::serve(economy,staff,shop_feet,[&](Vector3 head){
                return !combat_world.trace_segment(Vector3Add(player.position,{0,.5F,0}),head,false,false).hit();
            }) : nullptr;
#else
        const auto reachable_shop=[&](Vector3 door){return !combat_world.trace_segment(
            {player.position.x,player.position.y+.5F,player.position.z},Vector3Add(door,{0,.8F,0}),false,false).hit();};
        const auto* nearby_shop=game_mode==game::GameMode::Explore && !vehicles.driver() ? economy.nearest(shop_feet,reachable_shop) : nullptr;
        // Served at the door (within a step or two of it, not from the pavement), or inside at the
        // counter; a car within reach takes USE unless you are right at the door or inside.
        if(nearby_shop) {
            const float to_door=std::hypot(nearby_shop->door.x-shop_feet.x,nearby_shop->door.z-shop_feet.z);
            const float to_counter=std::hypot(nearby_shop->inside.x-shop_feet.x,nearby_shop->inside.z-shop_feet.z);
            const bool in_shop=to_counter<3.4F && std::abs(nearby_shop->inside.y-shop_feet.y)<1.6F;
            if(!in_shop && (to_door>2.5F || (to_door>1.2F && vehicles.nearest(verda_region,shop_feet)>=0))) nearby_shop=nullptr;
        }
#endif
        // Vestaĵejo Verda: try on what a mannequin wears, or browse everything at the counter or
        // the fitting rooms (the store sells clothes, not the supplies counter's goods).
        int store_mannequin=-1;
        bool at_store_counter=false;
        store_prompt.clear();
        // STORE ROBBERY: at the job's counter with a gun out, USE takes the till.
        if(career.job().kind==game::career::JobKind::RobStore && !career.job().taken && !vehicles.driver() && player_health.alive() && weapons.available()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const Vector3 till=career.job().target;
            if(std::hypot(feet.x-till.x,feet.z-till.z)<game::career::Career::till_reach && std::abs(feet.y-till.y)<3) {
                store_prompt=touch_ui ? "USE - Empty the till" : "E - Empty the till";
                use_available=true;
                if(input_system.player().interact && career.robbed()) {
                    input_system.player().interact=false;
                    career.crime(true);
                    interaction_message="\"Take it, take it!\" - the till's emptied. Now get it home";interaction_remaining=4;
                }
            }
        } else if(player_gang()>=0 && game_mode==game::GameMode::Explore && !vehicles.driver() && player_health.alive() && weapons.available() && !island_life.empty()) {
            // A gang member's own work: any shop's till, gun out (each till once in ten minutes).
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const auto& places=island_life.places();
            for(std::size_t i=0;i<places.size();++i) {
                const auto& place=places[i];
                if(place.kind!=game::life::PlaceKind::Shop || !place.indoor) continue;
                if(std::hypot(feet.x-place.interior.x,feet.z-place.interior.z)>=game::career::Career::till_reach || std::abs(feet.y-place.interior.y)>=3) continue;
                if(const auto last=till_robbed.find(static_cast<int>(i));last!=till_robbed.end() && match_time-last->second<600) {
                    store_prompt="The till's empty - they were robbed not long ago";
                    break;
                }
                store_prompt=touch_ui ? "USE - Rob the till (your own work)" : "E - Rob the till (your own work)";
                use_available=true;
                if(input_system.player().interact) {
                    input_system.player().interact=false;
                    till_robbed[static_cast<int>(i)]=match_time;
                    career.freelance_robbery(static_cast<float>(GetRandomValue(0,1000))/1000.0F);
                    interaction_message="\"Take it, take it!\" - you put in work on your own account. The alarm's going - get out";interaction_remaining=4;
                }
                break;
            }
        }
        if(clothing_store && game_mode==game::GameMode::Explore && !vehicles.driver() && player_health.alive() && !store_open) {
            if(nearby_shop && nearby_shop->id==clothing_store->place_id) nearby_shop=nullptr;
            const auto close_to=[&](Vector3 at,float reach){
                return std::hypot(at.x-shop_feet.x,at.z-shop_feet.z)<reach && std::abs(at.y-shop_feet.y)<1.6F;};
            float best=1.5F;
            const auto& looks=wardrobe_catalogue.looks();
            for(std::size_t i=0;i<clothing_store->mannequins.size() && i+1<looks.size();++i) {
                const auto& m=clothing_store->mannequins[i];
                const float d=std::hypot(m.at.x-shop_feet.x,m.at.z-shop_feet.z);
                if(d<best && std::abs(m.at.y-shop_feet.y)<1.6F) {best=d;store_mannequin=static_cast<int>(i);}
            }
            at_store_counter=store_mannequin<0 && (close_to(clothing_store->counter,2.2F) || close_to(clothing_store->fitting,2.2F));
            const auto& state=loot_session.economy();
            if(store_mannequin>=0) {
                const auto& look=looks[static_cast<std::size_t>(store_mannequin)+1];
                store_prompt=std::string("E - Try on: ")+look.name+"  ("+(game::wardrobe::owns(state,wardrobe_catalogue,look.id) ? std::string("yours") :
                    look.green_hand && mafio.player_gang()!=0 ? std::string("La Verda Mano only") : std::to_string(look.price)+" kr")+")";
            } else if(at_store_counter) store_prompt="E - Vestaĵejo Verda: every look and hat";
        }
        // The Green Hand's poker table in Verda City: sit down with up to 300 kr.
        const auto* table_crew=game_mode==game::GameMode::Explore ? mafio.casino() : nullptr;
        const bool at_table=table_crew && !vehicles.driver() && !poker_open && player_health.alive() &&
            Vector3Distance(shop_feet,table_crew->table)<2.8F && !mafio.provoked(table_crew->gang,match_time);
        // An officer's arrest: a Krimulo within arm's reach (USE) is cuffed and taken away.
        const auto arrestable=[&](Vector3 feet) -> int {
            if(!career.on_duty() || !mafio.active() || vehicles.driver() || game_mode!=game::GameMode::Explore) return -1;
            int best=-1;float nearest=2.6F;
            for(const auto& m:mafio.members()) {
                const auto* bot=br_bots.find(m.bot);
                if(!bot || !bot->alive() || br_bots.mounted(m.bot) || std::abs(bot->position().y-feet.y)>1.6F) continue;
                const bool tased=tased_until.contains(m.bot);
                if((m.held && !tased) || callouts.escorting(m.bot) || mafio.heist_of(m.bot)) continue;   // the call's suspects give up first
                const float d=std::hypot(bot->position().x-feet.x,bot->position().z-feet.z);
                if(d<nearest) {nearest=d;best=m.bot;}
            }
            return best;
        };
#ifdef OUTLAND_REPAIRS
        if(controls.interact && game_mode==game::GameMode::Explore && !creator_active && !vehicles.driver() &&
           !map_screen.is_open() && !pause_menu.is_open() && !inventory_open && !shop_open && !store_open &&
           !motor_menu.is_open() && !gear_menu.is_open() && !poker_open && !at_table && player_health.alive() &&
           jukeboxes.listen(shop_feet,true)>0) {
            input_system.player().interact=false;
            interaction_message=game::radio::stations[jukeboxes.receiver.station()].name;
            interaction_remaining=2;
        }
#endif
        if(controls.interact && !creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && player_health.alive()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            if(!career.on_duty() && !vehicles.driver() && street.can_help(feet,br_bots)) {
                // A stranded driver: on the wheel (stay close till it's done).
                street.help(match_time);
                interaction_message="Jacking it up...";interaction_remaining=2;
                input_system.player().interact=false;
            } else if(career.on_duty() && !vehicles.driver() && routine.to_ticket(feet,br_bots)>=0) {
                // A traffic stop: the ticket written, and he drives on.
                routine.ticket(career,br_bots,bot_drivers,vehicles,verda_region);
                interaction_message="TICKET WRITTEN - he's on his way, slower now";
                interaction_remaining=4;gun_audio.kill_confirm();
                input_system.player().interact=false;
            } else if(career.on_duty() && !vehicles.driver() && routine.to_cuff(feet,br_bots)>=0) {
                // A routine call's suspect with his hands up: cuffed, he walks with the officer to the car.
                routine.cuff(br_bots);
                interaction_message="CUFFED - he walks with you. Get in your police car with him close by";
                interaction_remaining=4;gun_audio.kill_confirm();
                input_system.player().interact=false;
            } else if(const int hands_up=career.on_duty() && !vehicles.driver() ? callouts.to_cuff(feet,mafio,br_bots) : -1;hands_up>=0) {
                // A suspect with his hands up: cuffed, he walks with the officer to the car.
                callouts.cuff(hands_up,mafio.gang_of(hands_up),mafio,br_bots);
                interaction_message="CUFFED - he walks with you. Get in your police car with him close by";
                interaction_remaining=4;gun_audio.kill_confirm();
                input_system.player().interact=false;
            } else if(const int bot=arrestable(feet);bot>=0) {
                const int gang=mafio.gang_of(bot),crew=mafio.crew_of(bot);
                const std::string name(game::mafia::gangs[static_cast<std::size_t>(std::max(0,gang))].name);
                // He comes quietly when he's hurt, or when none of his crew is there to see it.
                const auto* him=br_bots.find(bot);
                bool watched=false;
                for(const int other:crew>=0 ? mafio.crews()[static_cast<std::size_t>(crew)].members : std::vector<int>{}) {
                    const auto* o=br_bots.find(other);
                    watched|=other!=bot && o && o->alive() && !br_bots.hidden(other) && Vector3Distance(o->position(),him->position())<15;
                }
                if(watched && him->health()>60 && !tased_until.contains(bot)) {
                    interaction_message="He won't come quietly - his crew is watching. Get him alone, or wound him first";
                } else if(career.custody()+static_cast<int>(callouts.escorts().size())>=game::career::Career::custody_max) {
                    interaction_message="The car is full - take them to the state prison first";
                } else {
                    // Cuffed: he walks with the officer, and gets in the back of the police car.
                    // (Cuffed in front of his crew: they don't like it, but they only shoot if the officer does.)
                    callouts.cuff(bot,gang,mafio,br_bots);
                    territory.killed(gang,feet,player_gang());
                    if(crew>=0 && mafio.crews()[static_cast<std::size_t>(crew)].casino && career.serving() &&
                       std::any_of(mafio.crews().begin(),mafio.crews().end(),[](const game::mafia::Crew& c){return !c.disbanded && !c.casino;}))
                        career.warned_off_capital(match_time);
                    interaction_message="CUFFED: one of "+name+" - walk him to your police car";
                    gun_audio.kill_confirm();
                }
                interaction_remaining=3;
                input_system.player().interact=false;
            }
        }
        // The truckers' brotherhood: the Kamionisto within reach (-1: none), and what he says.
        const auto trucker_near=[&](Vector3 feet) -> int {
            if(vehicles.driver() || game_mode!=game::GameMode::Explore || career_path.empty()) return -1;
            for(std::size_t i=0;i<kamionistoj.size();++i)
                if(std::hypot(kamionistoj[i].at.x-feet.x,kamionistoj[i].at.z-feet.z)<2.6F && std::abs(kamionistoj[i].at.y-feet.y)<1.6F) return static_cast<int>(i);
            return -1;
        };
        const auto gun_man_near=[&](Vector3 feet) -> int {
            if(vehicles.driver() || game_mode!=game::GameMode::Explore || career_path.empty()) return -1;
            for(const auto& g:gun_men)
                if(std::hypot(g.at.x-feet.x,g.at.z-feet.z)<2.4F && std::abs(g.at.y-feet.y)<1.6F) return g.gang;
            return -1;
        };
        const auto society_near=[&](Vector3 feet){
            return society.open && !vehicles.driver() && std::hypot(society.at.x-feet.x,society.at.z-feet.z)<3.4F && std::abs(society.at.y-feet.y)<1.6F;
        };
        const auto trucker_talk=[&](int k) -> std::string {
            const int line=trucker_talks++;
            if(kamionistoj[static_cast<std::size_t>(k)].rep) {
                // Ivo's word (joining, the work and leaving are in his menu).
                const std::string ivo=std::string(brotherhood_man)+": ";
                if(career.on_duty()) return ivo+"\"No badges at La Ringo, officer. The brotherhood looks after its own.\"";
                if(career.trucker()) {
                    static constexpr const char* lines[]{
                        "\"The company pays what it can get away with. Together, we make it pay what a load is worth.\"",
                        "\"Every town on the island has a brother in it. Call on the CB and they come.\"",
                        "\"The Ŝosea Patrolo grows by the month. Fine - we know every back road on Verda.\"",
                        "\"No brother gets sent anywhere he didn't ask to go. Want work? You know where I am.\"",
                        "\"Verdan pride, brother. Now hit this next job and set us and the boys up for a month.\""};
                    return ivo+lines[line%5];
                }
                return ivo+"\"Verda's trucking is a tough grind - that's why truckers stick together. Esperantistoj, working class, every town on the island, "
                           "one rate for all of us and a higher one every year.\"";
            }
            const std::string who="Kamionisto ("+kamionistoj[static_cast<std::size_t>(k)].town+"): ";
            if(career.trucker()) {
                static constexpr const char* lines[]{
                    "\"Brother! Keep the rubber side down.\"",
                    "\"The company squeezes us, we squeeze back. A strike at the gate and the rate goes up.\"",
                    "\"The patrol's thick on the ring - run the crates on the back roads.\"",
                    "\"Trouble? Get on the CB and we come running.\"",
                    "\"Verdan pride, brother! Hit the next job and set us and the boys up for a month.\""};
                return who+lines[line%5];
            }
            static constexpr const char* lines[]{
                "\"Verda's trucking is a tough grind. That's why we stick together.\"",
                "\"Every town, every road - Esperantistoj, working people. Ivo Kovač signs up new brothers at La Ringo - our place on the ring road, the west side.\"",
                "\"One rate for all of us, and we hold out for a higher one. That's the brotherhood.\""};
            return who+lines[line%3];
        };
        // Joining: a gang by talking to its boss (the man by the door of the hideout); the
        // Policio at a station's front door - where a recruit signs up and an officer hands in the
        // badge. USE twice. (A cop never joins a gang: the badge goes back first.)
        const auto boss_near=[&](Vector3 feet) -> int {
            if(!mafio.active() || vehicles.driver() || game_mode!=game::GameMode::Explore || career_path.empty()) return -1;
            for(std::size_t c=0;c<mafio.crews().size();++c) {
                const auto& crew=mafio.crews()[c];
                if(crew.disbanded || crew.members.empty() || br_bots.hidden(crew.members.front())) continue;
                const auto* boss=br_bots.find(crew.members.front());
                // (Mid-conversation he can be a step or two further off.)
                const float reach=match_time<join_offer.until && join_offer.crew==static_cast<int>(c) ? 4.5F : 2.6F;
                if(boss && boss->alive() && std::hypot(boss->position().x-feet.x,boss->position().z-feet.z)<reach &&
                   std::abs(boss->position().y-feet.y)<1.6F) return static_cast<int>(c);
            }
            return -1;
        };
        // A foot soldier of the player's own gang within reach: he can join the player's crew.
        const auto recruit_near=[&](Vector3 feet) -> int {
            if(!mafio.active() || vehicles.driver() || game_mode!=game::GameMode::Explore || career_path.empty() ||
               career.state().side!=game::career::Side::Gang) return -1;
            int best=-1;float nearest=3.0F;
            for(const auto& m:mafio.members()) {
                if(player_crew.member(m.bot) || !mafio.recruitable(m.bot,br_bots)) continue;
                const auto* bot=br_bots.find(m.bot);
                const float d=std::hypot(bot->position().x-feet.x,bot->position().z-feet.z);
                if(d<nearest && std::abs(bot->position().y-feet.y)<2.2F) {nearest=d;best=m.bot;}
            }
            return best;
        };
        const auto station_desk=[&](Vector3 feet) -> const game::services::Unit* {
            if(!services.active() || vehicles.driver() || game_mode!=game::GameMode::Explore || career_path.empty()) return nullptr;
            for(const auto& place:island_life.places())
                // In the doorway, or anywhere inside up to the counter: not out on the kerb by the
                // patrol car (USE there takes the car - nobody joins the force by stealing one).
                if(place.kind==game::life::PlaceKind::Police && std::abs(place.door.y-feet.y)<2.0F &&
                   (std::hypot(place.door.x-feet.x,place.door.z-feet.z)<4.5F || std::hypot(place.interior.x-feet.x,place.interior.z-feet.z)<5.0F))
                    return services.station_near(place.door,60);   // (Verda City's cars are in HQ's garage round the corner)
            return nullptr;
        };
        if(controls.interact && !creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && !vehicles.driver() &&
           game_mode==game::GameMode::Explore && !career_path.empty() && player_health.alive()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const int crew=boss_near(feet);
            const auto* station=crew<0 ? station_desk(feet) : nullptr;
            const bool confirming=match_time<join_offer.until && ((crew>=0 && join_offer.crew==crew) || (station && join_offer.patrol_car==station->vehicle));
            const int recruit=crew<0 && !station ? recruit_near(feet) : -1;
            if(recruit>=0) {
                if(player_crew.recruit(recruit)) {
                    mafio.lend(recruit,true,br_bots,feet);
                    interaction_message=TextFormat("He's with you - your crew: %d of %d",static_cast<int>(player_crew.members().size()),game::career::Crew::max_gang);
                } else interaction_message=TextFormat("Your crew is full (%d)",game::career::Crew::max_gang);
                interaction_remaining=3;input_system.player().interact=false;
            } else if(station && career.on_duty() && !confirming) {
                // The desk: a partner, the armory, the badge.
                gear_open_desk=true;
                input_system.player().interact=false;
            } else if(crew>=0 && career.on_duty()) {
                interaction_message="The boss won't talk to a cop - hand in your badge at a station first";
                interaction_remaining=3;input_system.player().interact=false;
            } else if(crew>=0 && career.in_gang(mafio.crews()[static_cast<std::size_t>(crew)].gang)) {
                // Your own boss: a word, or (behind a "yes") walking away.
                talk_with=TalkWith::OwnBoss;talk_crew=crew;talk_open=true;
                input_system.player().interact=false;
            } else if(crew>=0 && !mafio.provoked(mafio.crews()[static_cast<std::size_t>(crew)].gang,match_time)) {
                talk_with=TalkWith::GangBoss;talk_crew=crew;talk_open=true;
                input_system.player().interact=false;
            } else if(station) {
                talk_with=TalkWith::Station;talk_car=station->vehicle;talk_open=true;
                input_system.player().interact=false;
            }
        }
        if(controls.interact && at_table && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !mode_session.terminal()) {
            const auto money=loot_session.economy().money;
            if(money<20) {interaction_message="The Green Hand's table: 20 kr to sit down";interaction_remaining=3;}
            else {
                poker_buy_in=static_cast<int>(std::min<std::int64_t>(money,300));
                poker.sit(poker_buy_in,{"VITO","BRUNO","LA KALVA"},static_cast<std::uint64_t>(GetTime()*1000.0)+1);
                poker_open=true;poker_table.opened();input_system.cancel_controls();
            }
        }
        if(poker_open) {
            const auto choice=poker_table.input(poker,screen_width,screen_height,IsWindowFocused());
            if(choice==game::casino::PokerInput::Fold) poker.act(game::casino::Action::Fold);
            if(choice==game::casino::PokerInput::Call) poker.act(game::casino::Action::Call);
            if(choice==game::casino::PokerInput::Raise) poker.act(game::casino::Action::Raise);
            if(choice==game::casino::PokerInput::Deal) poker.deal();
            poker.update(dt);
            // Leaving (or trouble at the table) cashes the chips back into the wallet.
            if(choice==game::casino::PokerInput::Leave || !player_health.alive() || (table_crew && mafio.provoked(table_crew->gang,match_time))) {
                const int chips=poker.cash_out();
                loot_session.economy().money=std::max<std::int64_t>(0,loot_session.economy().money+chips-poker_buy_in);loot_session.changed();
                interaction_message=chips>=poker_buy_in ? TextFormat("You leave the table %d kr up",chips-poker_buy_in) :
                    TextFormat("You leave the table %d kr down",poker_buy_in-chips);
                interaction_remaining=3;poker_buy_in=0;
                poker_open=false;input_system.cancel_controls();
            }
        }
        if(controls.interact && (store_mannequin>=0 || at_store_counter) && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && !mode_session.terminal()) {
            const auto& state=loot_session.economy();
            int look=store_mannequin>=0 ? store_mannequin+1 : 0;
            if(store_mannequin<0) if(const auto* on=game::wardrobe::wearing(state,wardrobe_catalogue))
                for(std::size_t i=0;i<wardrobe_catalogue.looks().size();++i) if(wardrobe_catalogue.looks()[i].id==on->id) look=static_cast<int>(i);
            int hat=-1;
            for(std::size_t i=0;i<wardrobe_catalogue.hats().size();++i) if(wardrobe_catalogue.hats()[i].id==state.hat) hat=static_cast<int>(i);
            store_ui.set_font(sign_renderer.font());
            store_ui.open(look,hat);
            store_open=true;store_status.clear();player.third_person=true;
            input_system.cancel_controls();
        }
        else if(controls.interact && nearby_shop && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && !mode_session.terminal()) {
            current_shop=nearby_shop;shop_open=true;
#ifdef OUTLAND_SHOPPING
            shop_status.clear();
#else
            shop_status="Select supplies, equipment or furniture. BUY / SELL transfers one item.";
#endif
            play_ui.opened();input_system.cancel_controls();
        }
        // The Chief (talk), and the range's booths (start the next drill).
        if(controls.interact && !creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table && !vehicles.driver() &&
           game_mode==game::GameMode::Explore && !career_path.empty() && player_health.alive()) {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            if(!campaign_path.empty() && story.talking() && (story.stage()!=game::campaign::Stage::Free || story.saying())) {
                story.talk();input_system.player().interact=false;   // the next line
            } else if(!campaign_path.empty() && skipper.placed && Vector3Distance(feet,skipper.at)<ron_talk_range) {
                // Once the player has the house: the skipper's favour, and a word when it is done.
                const bool settled=opening.house && campaign.lodging && story.stage()==game::campaign::Stage::Free && !story.talking();
                if(settled && long_road.step()==game::campaign::LongRoad::Step::Open) story.tell(long_road.asking(),game::campaign::Who::Skipper,true);
                else if(settled && long_road.step()==game::campaign::LongRoad::Step::Paid) story.tell(game::campaign::LongRoad::thanks(),game::campaign::Who::Skipper);
                else story.talk(game::campaign::Who::Skipper);
                input_system.player().interact=false;
            } else if(!campaign_path.empty() && keeper.placed && long_road.by_shop(feet,keeper.at)) {
                story.tell(long_road.handing_over(),game::campaign::Who::Shopkeeper);input_system.player().interact=false;
            } else if(!campaign_path.empty() && uncle_ron.placed && Vector3Distance(feet,uncle_ron.at)<ron_talk_range && !story.intro()) {
                // He has something to say about the road the player took; otherwise a word.
                campaign.met_ron=true;
                if(!ron_pending.empty() && story.say(ron_pending,ron_pending_home)) {ron_pending.clear();ron_pending_home=false;}
                else story.talk();
                input_system.player().interact=false;
            } else if(chief.placed && Vector3Distance(feet,chief.at)<world::policio::chief_talk) {
                bool issue=false;
                chief_line=career.chief_talk(issue);chief_line_time=10;
                if(issue) {
                    // The Interceptor, out on the HQ garage's apron.
                    std::vector<std::string> before;for(const auto& v:vehicles.vehicles()) before.push_back(v.id);
                    if(vehicles.spawn(verda_region,world::policio::interceptor_at(),world::policio::interceptor_yaw,"interceptor"))
                        for(const auto& v:vehicles.vehicles()) if(std::find(before.begin(),before.end(),v.id)==before.end()) {
                            career.issue_car(v.id);services.assign_player_car(v.id);vehicle_dirty=true;break;
                        }
                    gun_audio.kill_confirm();
                }
                input_system.player().interact=false;
            } else if(const int counter=pizza.at_counter(feet,pizza_world);counter>=0) {
                chief_line=pizza.talk(counter,career.on_duty(),match_time,pizza_world);chief_line_time=9;
                input_system.player().interact=false;
            } else if(depot_boss.placed && Vector3Distance(feet,depot_boss.at)<2.6F) {
                chief_line=trucking.talk(career.on_duty(),match_time,haul_world);chief_line_time=9;
                input_system.player().interact=false;
            } else if(const int k=trucker_near(feet);k>=0) {
                if(kamionistoj[static_cast<std::size_t>(k)].rep && !career.on_duty()) {
                    talk_with=career.trucker() ? TalkWith::Ivo : TalkWith::IvoJoin;talk_open=true;
                } else {chief_line=trucker_talk(k);chief_line_time=9;}
                input_system.player().interact=false;
            } else if(const int g=gun_man_near(feet);g>=0) {
                if(career.in_gang(g)) {gear_gang=g;gear_open_gun_man=true;}
                else {chief_line="Gun man ("+gang_name(g)+"): \"I sell to family. You're not family.\"";chief_line_time=6;}
                input_system.player().interact=false;
            } else if(society_near(feet)) {
                static constexpr const char* lines[]{
                    "La Verda Mano Kultura Societo: \"No more guns. We keep the language, the songs and the flag - Verda is one people, and we'll show it the right way now.\"",
                    "La Verda Mano Kultura Societo: \"Esperanto classes on Thursdays, the old songs after. Bring your neighbours.\"",
                    "La Verda Mano Kultura Societo: \"We said only the Green Hand could unite the people. Turns out it takes a pen, not a pistol.\""};
                chief_line=lines[society_talks++%3];chief_line_time=9;
                input_system.player().interact=false;
            } else if(police_camp.placed() && police_camp.at_line(feet) &&
                      police_camp.phase()!=game::career::CampPhase::Countdown && police_camp.phase()!=game::career::CampPhase::Running) {
                if(!career.on_duty()) {interaction_message="The range is for Policio recruits - sign up at any police station";interaction_remaining=4;}
                else if(career.police_stage()==game::career::PoliceStage::Report) {interaction_message=std::string("Report to ")+game::career::chief_name+" at Verda City HQ first";interaction_remaining=4;}
                else police_camp.start(police_camp.next_drill());
                input_system.player().interact=false;
            }
        }
#ifdef OUTLAND_STREETSCAPE
        street_motion.tick(dt);
#endif
        // Front doors open by themselves as anyone walks up (the player, residents, bots) and swing
        // shut behind them; shut, a door stops the player (WorldCollision::resolve_player_body).
        {
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const float step=dt*4.0F;
            for(auto& town:verda_region.runtime_settlements()) for(auto& building:town.buildings) {
                if(!building.enterable) continue;
                const Vector3 door=world::physics::WorldCollision::door_point(building);
                const float player_distance=std::hypot(door.x-feet.x,door.z-feet.z);
                if(player_distance>60) {building.door=0;continue;}
                bool open=player_distance<2.6F && !vehicles.driver();
#ifdef OUTLAND_STREETSCAPE
                if(open && player_distance<2.45F && std::abs(feet.y-door.y)<1.75F)
                    street_motion.door(feet,player.yaw,door,building.door);
#endif
                for(const auto& actor:npcs.actors()) {
                    if(open) break;
                    if(actor.state!=characters::NpcState::Dead && std::hypot(actor.position.x-door.x,actor.position.z-door.z)<1.8F) open=true;
                }
                building.door=open ? std::min(1.0F,building.door+step) : std::max(0.0F,building.door-step*.6F);
            }
        }
        // The island's life in Explore: word getting around, Sundays and feasts, the street races,
        // and the family on the phone.
        if(game_mode==game::GameMode::Explore && game::rules_for(game_mode).civilian_life && !island_life.empty()) {
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_CLOCK=day,hour: the island's clock, once (day 6 is a Sunday; feasts every 4th day).
            static bool clock_set=false;
            if(const char* when=std::getenv("OUTLAND_DEV_CLOCK"); when && *when && !clock_set) {
                clock_set=true;
                int d=0,h=12;
                if(std::sscanf(when,"%d,%d",&d,&h)==2) island_life.set_clock(game::life::WorldClock::at(d,h,0));
            }
#endif
            const auto clock=island_life.clock();
            const int hour=static_cast<int>(clock.hour()),day=clock.day(),minute=clock.minute_of_day();
            const bool sunday=clock.weekday()==game::life::Weekday::Sunday,saturday=clock.weekday()==game::life::Weekday::Saturday;
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            const auto* mine=vehicles.driver();
            const Vector3 here=mine ? mine->position : feet;
            const bool held=creator_active||inventory_open||shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()||poker_open||pause_menu.is_open();
            // The nearest town to a point (its id): where a story happened.
            const auto town_of=[&](Vector3 p) {
                std::string id;float best=1e30F;
                for(const auto& s:verda_region.settlements()) {
                    if(s.id.starts_with("ranch_")) continue;
                    if(const float d=std::hypot(s.center.x-p.x,s.center.z-p.z);d<best) {best=d;id=s.id;}
                }
                return id;
            };
            // The bells and the phone's ring, made once (a struck bell's partials; a phone's two tones).
            if(!chimes_ready && IsAudioDeviceReady()) {
                chimes_ready=true;
                const auto make=[](int rate,float seconds,auto sample) {
                    const int frames=static_cast<int>(static_cast<float>(rate)*seconds);
                    auto* data=static_cast<short*>(MemAlloc(static_cast<unsigned>(frames)*sizeof(short)));
                    for(int i=0;i<frames;++i) data[i]=static_cast<short>(std::clamp(sample(static_cast<float>(i)/static_cast<float>(rate)),-1.0F,1.0F)*26000);
                    Wave w{static_cast<unsigned>(frames),static_cast<unsigned>(rate),16,1,data};
                    Sound s=LoadSoundFromWave(w);
                    UnloadWave(w);
                    return s;
                };
                bell_sound=make(22050,3.2F,[](float t) {
                    constexpr float f=220;
                    constexpr float partials[][3]{{.5F,.6F,.9F},{1,1,1.4F},{1.19F,.5F,1.8F},{1.5F,.45F,2.4F},{2,.35F,3},{2.74F,.2F,4.2F}};
                    float v=0;
                    for(const auto& p:partials) v+=p[1]*std::sin(2*PI*f*p[0]*t)*std::exp(-t*p[2]);
                    return v*.32F*std::min(1.0F,t*400);
                });
                ring_sound=make(22050,2.2F,[](float t) {
                    const float burst=std::fmod(t,1.1F)<.42F && std::fmod(t*25,1.0F)<.5F ? 1.0F : 0.0F;
                    return burst*.22F*(std::sin(2*PI*440*t)+std::sin(2*PI*480*t));
                });
            }
            // Word gets around: every headline is heard by the island.
            if(gang_news!=gossip_heard) {gossip_heard=gang_news;if(!gang_news.empty()) gossip.hear(gang_news,clock.minutes,town_of(here));}
            if(!quiet_news.empty()) {gossip.hear(quiet_news,clock.minutes,town_of(here));quiet_news.clear();}
            // A feast day: the morning's word, and the gangs keep the peace.
            if(day!=feast_said_day && minute>=7*60) {
                feast_said_day=day;
                if(const auto said=game::culture::feast_morning(day);!said.empty()) show(said,9,true,false);
            }
            if(game::culture::day_of_peace(day) && mafio.active()) mafio.set_next_war(std::max(mafio.next_war(),match_time+60));
            // The bells of the nearest church.
            int near_church=-1;float church_distance=1e9F;
            for(std::size_t i=0;i<churches.size();++i)
                if(const float d=std::hypot(churches[i].door.x-here.x,churches[i].door.z-here.z);d<church_distance) {church_distance=d;near_church=static_cast<int>(i);}
            if(near_church>=0 && church_distance<520 && game::culture::bells(sunday,day,minute) && bell_sound.stream.buffer && !environment_audio.muted()) {
                if((bell_clock-=dt)<=0) {
                    bell_clock=churches[static_cast<std::size_t>(near_church)].denomination==game::culture::Denomination::Orthodox ? 1.3F : 2.4F;
                    const float near=1-church_distance/520;
                    SetSoundVolume(bell_sound,near*near*environment_audio.volume());
                    SetSoundPitch(bell_sound,churches[static_cast<std::size_t>(near_church)].denomination==game::culture::Denomination::Orthodox ? .8F+.2F*static_cast<float>(GetRandomValue(0,3)) : 1.0F);
                    PlaySound(bell_sound);
                }
            } else bell_clock=0;
            // The faithful at the nearest church with a gathering (Sunday, a feast, Pasko night):
            // they gather at the door, go in for the sermon (drawn in the pews), come out to talk
            // on the porch and the steps, then walk off home.
            {
                using game::culture::Service;
                int want=-1;game::culture::Gathering gather;
                if(near_church>=0 && church_distance<170) {
                    gather=game::culture::gathering(churches[static_cast<std::size_t>(near_church)],sunday,day,minute);
                    if(gather.people>0) want=near_church;
                }
                const Service phase=want>=0 ? gather.phase : Service::None;
                const bool outside=phase==Service::Gathering || phase==Service::Porch;
#ifdef OUTLAND_PARISH
                const bool walking_off=false; // release the gathering before it walks into traffic
#else
                const bool walking_off=phase==Service::Leaving && crowd_church==want && crowd_size>0;
#endif
                if(!walking_off && (want!=crowd_church || phase!=crowd_phase || (outside && gather.people!=crowd_size))) {
                    for(int k=0;k<crowd_size;++k) npcs.despawn_bot(crowd_bot+k);
                    crowd_church=want;crowd_size=0;crowd_green=0;crowd_spots.clear();crowd_heading.clear();
                    if(want>=0 && outside) {
                        const auto& church=churches[static_cast<std::size_t>(want)];
                        Vector3 out=Vector3Subtract(church.door,church.centre);out.y=0;
                        out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,-1};
#ifndef OUTLAND_PARISH
                        const Vector3 side{-out.z,0,out.x};
#endif
                        const float face=std::atan2(-out.x,-out.z)*RAD2DEG;   // toward the church
                        for(int k=0;k<gather.people;++k) {
                            const auto r=static_cast<std::uint32_t>(want*131+k*977);
                            Vector3 at;float yaw=face+static_cast<float>(r%21)-10;
#ifdef OUTLAND_PARISH
                            at=game::parish::guest(church,k);
                            if(phase==Service::Porch) yaw=church.yaw+(k%2?-90:90);
#else
                            if(phase==Service::Gathering || gather.candles) {
                                // Waiting for the doors: in loose rows facing the church.
                                const int row=k/6,col=k%6;
                                const float across=(static_cast<float>(col)-2.5F)*1.5F+static_cast<float>(r%7)*.08F;
                                at=Vector3Add(church.door,Vector3Add(Vector3Scale(out,3.0F+static_cast<float>(row)*1.7F),Vector3Scale(side,across)));
                            } else {
                                // After the service: little knots of three or four on the porch, the
                                // steps and the path, talking, each facing the others.
                                const int group=k/4,in_group=k%4;
                                const float gx=(static_cast<float>(group%3)-1.0F)*4.2F,gz=1.2F+static_cast<float>(group/3)*3.6F;
                                const float a=static_cast<float>(in_group)*1.5708F+static_cast<float>(group)*.7F;
                                const Vector3 centre=Vector3Add(church.door,Vector3Add(Vector3Scale(out,gz),Vector3Scale(side,gx)));
                                at=Vector3Add(centre,Vector3Add(Vector3Scale(out,std::cos(a)*.75F),Vector3Scale(side,std::sin(a)*.75F)));
                                const Vector3 in=Vector3Subtract(centre,at);
                                yaw=std::atan2(in.x,in.z)*RAD2DEG;
                            }
#endif
                            const float top=at.y+3;
                            const Vector3 ground{at.x,world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region),at.z};
                            const bool green=k<gather.green_hand;
                            const auto* who=green ? nullptr : character_registry.choose(characters::CharacterPool::Civilian,r);
                            const std::string body=green || !who ? std::string(outfit_body) : who->id;
                            if(!character_registry.find(body)) continue;
                            npcs.spawn_bot(crowd_bot+k,body,ground,yaw);
                            crowd_spots.push_back(ground);
                            // Home: away from the church, fanned out.
                            crowd_heading.push_back(std::atan2(out.x,out.z)*RAD2DEG+static_cast<float>(static_cast<int>(r%120))-60);
                            crowd_size=k+1;
                        }
                        crowd_green=gather.green_hand;
                    }
                }
                crowd_phase=walking_off ? Service::Leaving : phase;
                // Walking off home: each their own way, at a stroll; gone out of the scene when done.
                if(walking_off)
                    for(int k=0;k<crowd_size && k<static_cast<int>(crowd_spots.size());++k) {
                        auto& at=crowd_spots[static_cast<std::size_t>(k)];
                        const float h=crowd_heading[static_cast<std::size_t>(k)]*DEG2RAD;
                        at.x+=std::sin(h)*1.3F*dt;at.z+=std::cos(h)*1.3F*dt;
                        const float top=at.y+2;
                        at.y=world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region);
                        npcs.set_bot(crowd_bot+k,at,crowd_heading[static_cast<std::size_t>(k)],100,characters::NpcState::Wander);
                    }
                // The sermon: the congregation is inside.
                sermon_church=phase==Service::Sermon ? want : -1;
                sermon_people=phase==Service::Sermon ? gather.inside : 0;
                sermon_green=phase==Service::Sermon ? gather.green_hand : 0;
                crowd_candles=gather.candles;
            }
            // The street races: the boys' cars come out at night by the meet, and go home by day.
            if(street_race.ready()) {
                const float to_meet=std::hypot(street_race.meet().x-here.x,street_race.meet().z-here.z);
                if(!race_cars_out && game::racing::StreetRace::night(hour) && to_meet<700) {
                    struct Entry {const char* kind;const char* name;float pace;game::autos::Mods mods;};
                    const Entry entries[]{{"muscle","Mira 'Ŝtormo' Kovač",40,{1,2,0,0,0,0,0,2,2,1,3,1}},
                                          {"sedan","Tomas 'Pneŭo' Varga",37.5F,{8,1,0,0,0,0,0,1,1,2,2,3}},
                                          {"hatchback","Niko 'Pulvo' Petrov",35,{5,1,0,0,0,0,0,2,1,1,1,2}}};
                    std::vector<game::racing::Racer> field;
                    for(std::size_t i=0;i<std::size(entries);++i) {
                        world::roads::Route verge=street_race.track();
                        verge.lane.assign(verge.lane.size(),world::highways::paved_half+3.2F);
                        float yaw=0;
                        const Vector3 spot=world::roads::route_point(verge,22.0F+9.0F*static_cast<float>(i),&yaw);
                        if(!vehicles.spawn(verda_region,spot,yaw,entries[i].kind)) continue;
                        game::racing::Racer r;
                        r.vehicle=vehicles.last_spawned();r.name=entries[i].name;r.pace=entries[i].pace;r.parked=spot;r.parked_yaw=yaw;
                        if(auto* a=vehicles.asset(verda_region,r.vehicle)) game::autos::apply(entries[i].mods,a->vehicle);
                        vehicles.place(verda_region,r.vehicle,spot,yaw);
                        bot_drivers.reserve(r.vehicle);
                        field.push_back(r);
                    }
                    street_race.set_racers(field);
                    race_cars_out=!field.empty();
                } else if(race_cars_out && !game::racing::StreetRace::night(hour) && street_race.stage()==game::racing::Stage::Closed && to_meet>400) {
                    for(const auto& r:street_race.racers()) vehicles.remove(verda_region,r.vehicle);
                    street_race.set_racers({});
                    race_cars_out=false;
                }
                // A racer's car taken by the player is out of the field.
                if(mine) {
                    auto& field=street_race.racers();
                    std::erase_if(field,[&](const game::racing::Racer& r){return r.vehicle==mine->id;});
                }
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_RACE=1: at the wheel near the meet at night, the bet is on (spawn on the grid to race at once).
                static const bool dev_race=[]{const char* v=std::getenv("OUTLAND_DEV_RACE");return v && *v=='1';}();
                static bool dev_raced=false;
                if(dev_race && !dev_raced && mine && race_cars_out && street_race.stage()==game::racing::Stage::Open) {
                    dev_raced=true;
                    bool paid=false;
                    street_race.talk(1000000,paid);street_race.talk(1000000,paid);
                    const Vector3 slot=street_race.grid(0);
                    TraceLog(LOG_INFO,"OUTLAND dev race: the bet is on; the grid is at %.1f %.1f yaw %.0f",slot.x,slot.z,street_race.start_yaw());
                }
#endif
                game::racing::Frame rf;
                rf.dt=held ? 0.0F : dt;rf.hour=hour;rf.driving=mine!=nullptr;rf.car=here;rf.speed=mine ? mine->speed : 0;
                rf.money=loot_session.economy().money;
                street_race.update(rf,vehicles,verda_region);
                const auto car_words=[&]{
                    const auto* a=mine ? vehicles.asset(verda_region,mine->id) : nullptr;
                    const auto* d=a ? vehicles.definition(*a) : nullptr;
                    if(!d) return std::string("a car");
                    const int paint=a->vehicle.painted ? a->vehicle.mods[0] : -1;
                    return game::culture::Gossip::car(paint>=0 && paint<static_cast<int>(game::autos::paints.size()) ? game::autos::paints[static_cast<std::size_t>(paint)].name : "",d->name);
                };
                switch(street_race.take_result()) {
                    case game::racing::Result::Won:
                        loot_session.economy().money+=street_race.pot();loot_session.changed();
                        ++campaign.races;++campaign.race_wins;stats.race_won();
                        show("STREET RACE: first past the last flare - Fulmo's pot is yours, "+std::to_string(street_race.pot())+" kr",8,false,false);
                        gossip.hear("somebody in "+car_words()+" beat Fulmo's boys on the ring road",clock.minutes,town_of(here),true);
                        gun_audio.kill_confirm();haptics.hit_given(true);
                        break;
                    case game::racing::Result::Lost:
                        ++campaign.races;
                        show("STREET RACE: "+street_race.winner()+" takes the pot",7,false,false);
                        gossip.hear(street_race.winner()+" won on the ring road again - left "+car_words()+" in the dust",clock.minutes,town_of(here),true);
                        break;
                    case game::racing::Result::Forfeit:
                        interaction_message="You left the race - the stake stays in the pot";interaction_remaining=4;
                        break;
                    default: break;
                }
                // Fulmo and the drivers by their cars while the meet is on.
                const bool meet_on=race_cars_out && to_meet<220 && (street_race.stage()==game::racing::Stage::Open || street_race.stage()==game::racing::Stage::Offered);
                if(meet_on && !race_bots_out) {
                    race_bots_out=true;
                    const auto stand=[&](int id,Vector3 at,float yaw,std::uint32_t seed) {
                        if(const auto* who=character_registry.choose(characters::CharacterPool::Civilian,seed)) {
                            const float top=at.y+3;
                            npcs.spawn_bot(id,who->id,{at.x,world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region),at.z},yaw);
                        }
                    };
                    stand(race_bot,street_race.organiser(),std::atan2(street_race.meet().x-street_race.organiser().x,street_race.meet().z-street_race.organiser().z)*RAD2DEG,4421);
                    for(std::size_t i=0;i<street_race.racers().size();++i) {
                        const auto& r=street_race.racers()[i];
                        stand(race_bot+1+static_cast<int>(i),Vector3Add(r.parked,{std::cos(r.parked_yaw*DEG2RAD)*2.2F,0,-std::sin(r.parked_yaw*DEG2RAD)*2.2F}),r.parked_yaw+90,5101+static_cast<std::uint32_t>(i)*17);
                    }
                } else if(!meet_on && race_bots_out) {
                    race_bots_out=false;
                    for(int k=0;k<4;++k) npcs.despawn_bot(race_bot+k);
                }
            }
            // Ron and Dario ring now and then (the campaign, in free play) - about the
            // island's goings-on, so only on AUTO messages, and only once the player has played a
            // while (or sooner once they've joined a gang, the Policio or the brotherhood).
            const bool phone_on=settings.news==game::GameSettings::News::Auto &&
                (stats.hours_played()>=game::GameSettings::news_after_hours || career.state().side!=game::career::Side::Civilian);
            if(!campaign_path.empty() && story.stage()==game::campaign::Stage::Free && phone_on) {
                game::campaign::PhoneContext pc;
                pc.name=game::campaign::given_name(campaign.name);pc.met_ron=campaign.met_ron;
                pc.played=campaign.played;pc.hour=hour;pc.saturday=saturday;pc.sunday=sunday;
                pc.cop=career.on_duty();
                pc.gang=career.state().side==game::career::Side::Gang;
                pc.green_hand=player_gang()==0;
#ifdef OUTLAND_CASEBOOK
                if((pc.gang || career.serving()) && career.message_time()<=0 && !career.state().chief_dead) {
                    const auto& file=pc.cop ? career.state().police_file : career.state().gang_file;
                    pc.payroll=file.completed;
                    pc.names_safe=file.protected_names;
                }
#endif
                pc.owns_car=!owned_cars.empty();
                pc.races=campaign.races;pc.race_wins=campaign.race_wins;
                pc.pizza_grade=pizza.grade();pc.truck_grade=game::freight::truck_grade(std::max(stats.loads(),trucking.trips()));
                pc.homes=static_cast<int>(home_prices().size());pc.trucker=career.trucker();pc.task_force=career.task_force();
                for(const auto& r:gossip.rumours())
                    if(r.about_you && clock.minutes-r.at<24*60) pc.rumour="People are saying "+r.text+".";
                pc.feast_tomorrow=game::culture::feast_on(day+1);
                const auto stage=street_race.stage();
                pc.busy=stage==game::racing::Stage::Lining || stage==game::racing::Stage::Countdown || stage==game::racing::Stage::Racing ||
                        story.talking() || inventory_open || shop_open || store_open || motor_menu.is_open() || gear_menu.is_open() || poker_open || map_screen.is_open() ||
                        (chief_line_time>0 && !phone.on_call()) || !player_health.alive();
                if(street_race.ready()) pc.race_meet=street_race.meet();
                for(const auto& c:churches) if(c.settlement=="capital_verda") {
                    if(c.denomination==game::culture::Denomination::Orthodox) pc.orthodox_church=c.door;
                    else pc.chapel=c.door;
                }
                if(uncle_ron.placed) pc.ron_home=uncle_ron.at;
                if(const auto* home=mafio.active() ? mafio.casino() : nullptr) pc.hideout=home->door;
                phone.update(held ? 0.0F : dt,pc);
                if(phone.take_ring() && ring_sound.stream.buffer && !environment_audio.muted()) {SetSoundVolume(ring_sound,.8F*environment_audio.volume());PlaySound(ring_sound);haptics.hit_taken(6);}
                if(phone.ringing()) {chief_line=phone.call()->caller+" is calling... (USE to answer)";chief_line_time=1.2F;}
                else if(const auto said=phone.line();!said.empty()) {chief_line=said;chief_line_time=1.2F;}
                if(auto ended=phone.take_ended()) {
                    campaign.calls=phone.done();
                    if(ended->target) {
                        map_screen.set_pin(*ended->target);
                        interaction_message="Waypoint: "+ended->target_name+" (on your map)";interaction_remaining=5;
                    }
                }
            }
        }
        // At a church's door, USE reads its notice: who worships there, its saint, the next feast.
        // (Only when asked - walking past no longer fills the screen with it.)
        church_seen=-1;
        if(game::rules_for(game_mode).civilian_life && !vehicles.driver() && !churches.empty() && player_health.alive()) {
#ifdef OUTLAND_PARISH
            candles.resize(churches.size());
            for(std::size_t i=0;i<churches.size();++i) {
                visit=game::parish::nearby(churches[i],player.position);
                if(visit!=game::parish::Visit::None) {church_seen=static_cast<int>(i);break;}
            }
#else
            float best=3.5F;
            for(std::size_t i=0;i<churches.size();++i) {
                const float d=std::hypot(player.position.x-churches[i].door.x,player.position.z-churches[i].door.z);
                if(d<best) {best=d;church_seen=static_cast<int>(i);}
            }
#endif
            if(church_seen>=0 && input_system.player().interact && !creator_active && !inventory_open && !map_screen.is_open()) {
                input_system.player().interact=false;
#ifdef OUTLAND_PARISH
                if(visit==game::parish::Visit::Candle) {
                    candles[church_seen]=true;
                    interaction_message="A candle for those at sea. May they come safely home.";
                } else if(visit==game::parish::Visit::Bible)
                    interaction_message="Matthew 5:9 - Blessed are the peacemakers: for they shall be called the children of God.";
                else
#endif
                interaction_message=game::culture::church_notice(churches[static_cast<std::size_t>(church_seen)],island_life.empty() ? 0 : island_life.clock().day());
                interaction_remaining=9;
            }
        }
        // A marina's kiosk (on foot, at its window on the head of the pontoon): the boats kept there,
        // and at Suda Haveno the boatyard's boats for sale (world::marina). The marina's index, or -1.
        const auto marina_desk=[&](Vector3 feet) {
            if(vehicles.driver() || !verda_region.coastal_layout() || !game::rules_for(game_mode).civilian_life) return -1;
            for(std::size_t i=0;i<world::marina::marinas.size();++i) {
                if(world::marina::marinas[i].at_desk(feet)) return static_cast<int>(i);
            }
            return -1;
        };
        // Parkumejo Centra's valet (on foot, at the booth's counter).
        const auto valet_desk=[&](Vector3 feet) {
            return !vehicles.driver() && garage_here && game::rules_for(game_mode).civilian_life && game_mode==game::GameMode::Explore &&
                   garage_site.at_valet(feet);
        };
        // Aŭtovendejo Verda (on foot): the salesman's desk (its site), or a car on show close by (its
        // place in the dealer's list, and its site).
        const auto car_lot_desk=[&](Vector3 feet) {
            if(vehicles.driver() || vehicles.showroom_open()) return -1;   // (in a free-for-all the cars are simply there to take)
            for(std::size_t i=0;i<motor_sites.size();++i)
                if(motor_sites[i].kind==world::motor::Kind::CarLot && Vector3Distance(motor_sites[i].to_world(world::motor::car_lot_desk),feet)<2.4F)
                    return static_cast<int>(i);
            return -1;
        };
        const auto car_on_show=[&](Vector3 feet,int& site)->int {
            site=-1;
            if(vehicles.driver() || vehicles.showroom_open()) return -1;
            for(std::size_t i=0;i<motor_sites.size();++i) {
                if(motor_sites[i].kind!=world::motor::Kind::CarLot || Vector3Distance(motor_sites[i].origin,feet)>40) continue;
                int best=-1;float nearest=3.2F;
                for(const auto& v:vehicles.vehicles()) {
                    const auto* a=vehicles.asset(verda_region,v.id);
                    if(!a || !game::vehicles::for_sale(a->vehicle.marker)) continue;
                    const auto at=a->vehicle.marker.rfind("_forsale_");
                    const int k=std::atoi(a->vehicle.marker.c_str()+at+9)-1;
                    if(k<0 || k>=static_cast<int>(game::autos::dealer.size())) continue;
                    const auto* def=vehicles.definition(*a);
                    const auto local=Vector3RotateByAxisAngle(Vector3Subtract(feet,a->position),{0,1,0},-a->rotation_y*DEG2RAD);
                    const float half_w=def ? def->width*.5F : 1,half_l=def ? def->length*.5F : 2.2F;
                    const float d=std::hypot(std::max(0.0F,std::abs(local.x)-half_w),std::max(0.0F,std::abs(local.z)-half_l));
                    if(d<nearest) {nearest=d;best=k;}
                }
                if(best>=0) {site=static_cast<int>(i);return best;}
            }
            return -1;
        };
        {
            // Anything in reach of USE: shows the touch USE button next frame.
            const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
            // (The car lot first: its clerk stands by the desk, and the sale is what you came for.)
            if(car_lot_desk(feet)>=0 && store_prompt.empty()) store_prompt=touch_ui ? "USE - Buy a car (Aŭtovendejo Verda)" : "E - Buy a car (Aŭtovendejo Verda)";
            if(const int m=marina_desk(feet);m>=0 && store_prompt.empty())
                store_prompt=std::string(touch_ui ? "USE - " : "E - ")+(world::marina::marinas[static_cast<std::size_t>(m)].boatyard ?
                    "Boatejo: your boats, and boats for sale (Boatfarejo)" : "Boatejo: your boats");
            if(valet_desk(feet) && store_prompt.empty()) store_prompt=touch_ui ? "USE - La Parkisto: your cars in storage" : "E - La Parkisto: your cars in storage";
            // La Levita: on a platform, the train standing at it (or when the next one comes).
            bool train_here=false;
            if(verda_region.coastal_layout() && !vehicles.driver() && !train_ride.riding() && bus_ride<0 && store_prompt.empty()) {
                namespace lv=game::transit::levita;
                if(const auto platform=lv::platform_at(feet,levita_street());platform.station>=0) {
                    if(const int k=lv::train_standing(platform.station,platform.track,GetTime());k>=0) {
                        const int next=lv::next_stop(k,GetTime());
                        train_here=true;
                        store_prompt=std::string(touch_ui ? "USE - " : "E - ")+"Board La Levita ("+lv::heading(k)+", next: "+
                            (next>=0 ? world::north::stations[static_cast<std::size_t>(next)].name : "?")+") - "+std::to_string(lv::fare)+" kr";
                    } else {
                        const float wait=lv::next_train_in(platform.station,platform.track,GetTime());
                        store_prompt=TextFormat("La Levita, %s - the next %s train in %d s",world::north::stations[static_cast<std::size_t>(platform.station)].name,
                                                platform.track==0 ? "clockwise" : "anticlockwise",static_cast<int>(std::ceil(wait)));
                    }
                }
            }
            // Linio 1: at a stop, the bus standing there (board for the fare) or when the next one
            // is due; aboard, where you're getting off.
            if(bus_line.running() && game::rules_for(game_mode).civilian_life && !vehicles.driver() && !train_ride.riding() && store_prompt.empty()) {
                namespace tr=game::transit;
                if(bus_ride>=0 && bus_ride<static_cast<int>(bus_line.buses().size())) {
                    const auto& bus=bus_line.buses()[static_cast<std::size_t>(bus_ride)];
                    const auto& stops=bus_line.stops();
                    if(bus.player_stop>=0) store_prompt="Linio 1 - getting off at "+stops[static_cast<std::size_t>(bus.player_stop)].town;
                    else if(bus.dwell>0) store_prompt=std::string(touch_ui ? "USE" : "E")+" - Get off here ("+stops[static_cast<std::size_t>(bus.next_stop)].town+")";
                    else store_prompt=std::string(touch_ui ? "USE" : "E")+" - Ring the bell (next stop: "+stops[static_cast<std::size_t>(bus.next_stop)].town+")";
                } else if(const int b=bus_line.bus_at_stop(feet,12);b>=0) {
                    store_prompt=std::string(touch_ui ? "USE - " : "E - ")+"Board Linio 1 ("+std::to_string(tr::bus_fare)+" kr)";
                } else if(const int stop=bus_line.nearest_stop(feet);stop>=0 && Vector3Distance(feet,bus_line.stops()[static_cast<std::size_t>(stop)].shelter)<6) {
                    const float wait=bus_line.next_bus_in(stop);
                    if(wait<3600) store_prompt=TextFormat("Linio 1, %s - the next bus in about %d min (%d kr)",bus_line.stops()[static_cast<std::size_t>(stop)].town.c_str(),
                                                          std::max(1,static_cast<int>(std::round(wait/60))),tr::bus_fare);
                }
            }
            // Kristala Turo's elevator.
            bool lift_here=false;
            if(tower_here && !vehicles.driver() && lift_ride<0) {
                bool up=false;
                if((lift_here=tower_site.at_elevator(feet,up)) && store_prompt.empty())
                    store_prompt=std::string(touch_ui ? "USE - " : "E - ")+(up ? "Elevator up to the penthouse (25)" : "Elevator down to the lobby");
            }
#ifdef OUTLAND_STELA
            if(at_stela(feet)) {
                lift_here=true;
                store_prompt=touch_ui ? "USE - Stela Turo elevator" : "E - Stela Turo elevator";
            }
#endif
            {
                int lot=-1;
                if(const int k=car_on_show(feet,lot);k>=0 && store_prompt.empty()) {
                    const auto& sale=game::autos::dealer[static_cast<std::size_t>(k)];
                    store_prompt=std::string(touch_ui ? "USE - Buy the " : "E - Buy the ")+sale.name+"  ("+std::to_string(sale.price)+" kr)";
                }
            }
            // Somebody the story is about, with a car parked beside them: USE is a word with them, and says so.
            const auto story_prompt=[&](Vector3 at) -> const char* {
                if(campaign_path.empty()) return nullptr;
                if(story.room_offered()) return story.speaking()==game::campaign::Who::Skipper ? "E - Take the house and the pickup" : "E - Take the room";
                if(story.asked()) return "E - Take the job";
                if(story.talking()) return "E - Continue";
                if(keeper.placed && long_road.by_shop(at,keeper.at)) return "E - Hand over the fish";
                if(skipper.placed && Vector3Distance(at,skipper.at)<ron_talk_range) return "E - Talk to the skipper";
                if(uncle_ron.placed && Vector3Distance(at,uncle_ron.at)<ron_talk_range) return "E - Talk to Ron";
                return nullptr;
            };
            if(store_prompt.empty() && player_health.alive() && !vehicles.driver() && game_mode==game::GameMode::Explore && !career_path.empty() && vehicles.nearest(verda_region,feet)>=0)
                if(const char* word=story_prompt(feet)) store_prompt=touch_ui ? std::string("USE - ")+(word+4) : std::string(word);
            int show_lot=-1;
            bool here=store_mannequin>=0 || at_store_counter || nearby_shop || at_table || car_lot_desk(feet)>=0 || car_on_show(feet,show_lot)>=0 || lift_here || train_here || train_ride.riding() ||
                vehicles.nearest(verda_region,feet)>=0 || loot_session.world().nearest(feet,2.8F)>=0 ||
                (game::rules_for(game_mode).civilian_life && penthouse.inside(feet)) || home_here;
#ifdef OUTLAND_BANKA
            if(bank_available && !vehicles.driver()) {
                auto hint=city_bank.prompt(feet,bank_role);
                if(!hint.empty()) {
                    here=true;
                    store_prompt=(touch_ui ? "USE - " : "E - ")+hint;
                }
            }
#endif
            const bool at_stash=stash && game::rules_for(game_mode).civilian_life && !vehicles.driver() && !game::economy::Stash::taken(loot_session.economy()) &&
                std::hypot(feet.x-stash->at.x,feet.z-stash->at.z)<1.8F && std::abs(feet.y-stash->at.y)<1.5F;
            if(at_stash) {here=true;if(store_prompt.empty()) store_prompt=touch_ui ? "USE - Take the holdall" : "E - Take the holdall";}
#ifdef OUTLAND_PARISH
            if(church_seen>=0 && !here) {
                here=true;
                if(store_prompt.empty()) store_prompt=std::string(touch_ui?"USE - ":"E - ")+game::parish::prompt(visit);
            }
#else
            if(church_seen>=0 && !here) {here=true;if(store_prompt.empty()) store_prompt=touch_ui ? "USE - Read the church notice" : "E - Read the church notice";}
#endif
            // Picolando's counter (before anyone standing about in the pizzeria).
            if(game_mode==game::GameMode::Explore && !career_path.empty() && !vehicles.driver() && !here && player_health.alive())
                if(const int counter=pizza.at_counter(feet,pizza_world);counter>=0) {
                    here=true;
                    if(store_prompt.empty())
                        store_prompt=!pizza.hired() ? "E - Ask "+pizza_world.shops[static_cast<std::size_t>(counter)].name+" for delivery work" :
                            pizza.order().stage==game::pizza::Stage::Pickup && pizza.order().shop==counter ? std::string("E - Take the order") : std::string("E - Talk to the clerk");
                    if(touch_ui && store_prompt.rfind("E - ",0)==0) store_prompt="USE - "+store_prompt.substr(4);
                }
            if(game::rules_for(game_mode).civilian_life && !vehicles.driver() && !here) {
                if(street_race.ready() && race_bots_out && std::hypot(feet.x-street_race.organiser().x,feet.z-street_race.organiser().z)<game::racing::StreetRace::talk_range) {
                    here=true;if(store_prompt.empty()) store_prompt=touch_ui ? "USE - Talk to Fulmo" : "E - Talk to Fulmo";
                } else if(const auto* near=island_life.empty() ? nullptr : island_life.facing(feet,Vector3Subtract(camera.target,camera.position),2.6F)) {
                    here=true;
                    if(store_prompt.empty()) {
                        store_prompt=touch_ui ? "USE - Talk" : "E - Talk";
                        if(const auto* verdan=verdan_of(*near))
                            store_prompt+=" to "+verdan->first_name+(acquaintances.friend_of(verdan->id) ? std::string(" (friend)") :
                                acquaintances.met(verdan->id)==0 ? std::string(" - you haven't met") : std::string());
                    }
                }
            }
            if(!here && game::rules_for(game_mode).civilian_life && !vehicles.driver()) {Vector3 s{};float y=0;here=stand_seat.on || stand_seat_near(feet,s,y);}
            if(!here && game_mode==game::GameMode::Explore && !career_path.empty()) {
                here=(!career.on_duty() && !vehicles.driver() && street.can_help(feet,br_bots)) || (chief.placed && Vector3Distance(feet,chief.at)<world::policio::chief_talk) || (police_camp.placed() && police_camp.at_line(feet)) || arrestable(feet)>=0 || (career.on_duty() && (callouts.to_cuff(feet,mafio,br_bots)>=0 || routine.to_cuff(feet,br_bots)>=0 || routine.to_ticket(feet,br_bots)>=0)) ||
                    (depot_boss.placed && Vector3Distance(feet,depot_boss.at)<2.6F) || pizza.at_counter(feet,pizza_world)>=0 || trucker_near(feet)>=0 || society_near(feet) || gun_man_near(feet)>=0 ||
                    (!campaign_path.empty() && (story.talking() || (keeper.placed && long_road.by_shop(feet,keeper.at)) || (skipper.placed && Vector3Distance(feet,skipper.at)<ron_talk_range) || (uncle_ron.placed && Vector3Distance(feet,uncle_ron.at)<ron_talk_range))) ||
                    boss_near(feet)>=0 || station_desk(feet)!=nullptr || recruit_near(feet)>=0 ||
                    booking.stage==2 || inside_line<inside_lines.size() ||
                    (gate_pickup.active && Vector3Distance(feet,gate_pickup.at)<4.5F) ||
                    (prison_until>=0 && (Vector3Distance(feet,prison_bunk(in_shu))<2.2F || prison_yard.snitch()>=0 || prison_station(feet)>=0 || workout_station>=0 || near_dealer(feet) || at_shelf(feet) || at_drain(feet) || at_hamper(feet) || escape_route>=0));
                // Who you'd be talking to.
                if(store_prompt.empty() && player_health.alive()) {
                    if(const char* word=story_prompt(feet)) store_prompt=word;
                    else if(!career.on_duty() && !vehicles.driver() && street.can_help(feet,br_bots)) store_prompt="E - Change his wheel";
                    else if(career.on_duty() && !vehicles.driver() && routine.to_ticket(feet,br_bots)>=0) store_prompt="E - Write the ticket";
                    else if(career.on_duty() && !vehicles.driver() && (callouts.to_cuff(feet,mafio,br_bots)>=0 || routine.to_cuff(feet,br_bots)>=0)) store_prompt="E - Cuff him (hands up)";
                    else if(arrestable(feet)>=0) store_prompt="E - Arrest him";
                    else if(const int counter=pizza.at_counter(feet,pizza_world);counter>=0)
                        store_prompt=!pizza.hired() ? "E - Ask "+pizza_world.shops[static_cast<std::size_t>(counter)].name+" for delivery work" :
                            pizza.order().stage==game::pizza::Stage::Pickup && pizza.order().shop==counter ? std::string("E - Take the order") : std::string("E - Talk to the clerk");
                    else if(depot_boss.placed && Vector3Distance(feet,depot_boss.at)<2.6F)
                        store_prompt=!trucking.hired() ? "E - Ask the boss of Verda Transporto for work" :
                            trucking.job().stage==game::freight::HaulStage::Report ? "E - Report in for your pay" : "E - Talk to the boss";
                    else if(const int k=trucker_near(feet);k>=0)
                        store_prompt=kamionistoj[static_cast<std::size_t>(k)].rep ? std::string("E - Talk to ")+brotherhood_man+" (the truckers' brotherhood)" : "E - Talk to the trucker";
                    else if(society_near(feet)) store_prompt="E - Talk to La Verda Mano Kultura Societo";
                    else if(const int g=gun_man_near(feet);g>=0) store_prompt=career.in_gang(g) ? "E - The gun man: guns for the family" : "E - Talk to the gun man";
                    else if(recruit_near(feet)>=0)
                        store_prompt=static_cast<int>(player_crew.members().size())<game::career::Crew::max_gang ?
                            TextFormat("E - Recruit him (crew %d of %d)",static_cast<int>(player_crew.members().size())+1,game::career::Crew::max_gang) : "Your crew is full";
                    else if(const int crew=boss_near(feet);crew>=0) {
                        const std::string name(game::mafia::gangs[static_cast<std::size_t>(mafio.crews()[static_cast<std::size_t>(crew)].gang)].name);
                        store_prompt=career.in_gang(mafio.crews()[static_cast<std::size_t>(crew)].gang) ? "E - Talk to your boss" : "E - Talk to the boss of "+name;
                    } else if(station_desk(feet)) store_prompt=!career.on_duty() ? "E - Sign up with the Policio de Verda" :
                        "E - The desk: partner, armory, badge";
                }
            }
            if(squad_play() && player_health.alive() && !player_health.downed() && !vehicles.driver()) {
                const auto near=game::lan::SquadRevive::downed_near(feet,lan_play.remotes(),teammate);
                if(squad_revive.helping()!=game::lan::SquadRevive::nobody) {here=true;store_prompt=touch_ui ? "USE - Stop" : "E - Stop";}
                else if(near!=game::lan::SquadRevive::nobody) {
                    here=true;
                    if(const auto* who=lan_play.find(near)) store_prompt=std::string(touch_ui ? "USE - Pick up " : "E - Pick up ")+who->name;
                }
            }
            use_available=here && !creator_active && player_health.alive() && !player_health.downed();
        }
