// Renderer::run(), part 10_home_screen: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // HOME SCREEN
        // ====================================================

        if (
            game_mode ==
            game::GameMode::Home
        ) {
            // ESC on the home screen quits a PC game; a browser tab or a phone app is closed by its own controls.
            if (can_quit_game && !lan_screen_open && !home_settings && !arrival.is_open() && !home_screen.slots_open() && IsKeyPressed(KEY_ESCAPE)) break;
            input::PointerEvents::capture_mouse(false);mouse_wanted=mouse_was_captured=false;
            if(pause_menu.is_open() && !home_settings) pause_menu.close();
            input_system.update(screen_width, screen_height, true, true);
#ifdef OUTLAND_DEV_TOOLS
            creator_controller.set_enabled(false);
            creator_touch_ui.update(creator_controller, screen_width, screen_height, true);
#endif
            environment_audio.update(player.position, player.grounded, false, verda_region);
            game::GameMode selected=game::GameMode::Home;
            lan.poll(GetTime());
            std::optional<net::Start> lan_start;
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_LAN=host[:explore] or join: through the LAN screen unattended (two games on one
            // machine); the host starts once OUTLAND_DEV_LAN_PLAYERS (2) are in the lobby.
            if(const char* dev_lan=std::getenv("OUTLAND_DEV_LAN"); dev_lan && *dev_lan && !lan_dev_done) {
                const std::string want=dev_lan;
                if(!lan_screen_open) {lan_screen_open=true;lan.browse();}
                if(want.rfind("host",0)==0) {
                    const auto mode=want.find("explore")!=std::string::npos ? game::GameMode::Explore : game::GameMode::BattleRoyale;
                    const char* count=std::getenv("OUTLAND_DEV_LAN_PLAYERS");
                    if(!lan.active()) lan.host(lan_name,static_cast<std::uint8_t>(mode),static_cast<std::uint8_t>(home_screen.bot_level()),GetTime());
                    else if(static_cast<int>(lan.roster().players.size())>=(count ? std::max(1,std::atoi(count)) : 2)) {lan.start_match(424242);lan_dev_done=true;}
                } else if(!lan.active() && !lan.hosts().empty()) {lan.join(lan.hosts().front(),lan_name,GetTime());lan_dev_done=true;}
            }
#endif
            if(lan_screen_open) {
                // LAN PLAY: host or join, then the lobby until the host starts.
                using Kind=game::LanScreen::Kind;
                const auto action=lan_screen.update(screen_width,screen_height,lan);
                const auto lobby=lan.roster();
                switch(action.kind) {
                case Kind::Back: lan.stop();lan_screen_open=false;break;
                case Kind::Leave: lan.stop();lan.browse();break;
                case Kind::Host:
                    lan.host(lan_name,static_cast<std::uint8_t>(game::GameMode::BattleRoyale),static_cast<std::uint8_t>(home_screen.bot_level()),GetTime());
                    break;
                case Kind::Join:
                    if(action.index>=0 && action.index<static_cast<int>(lan.hosts().size()))
                        lan.join(lan.hosts()[static_cast<std::size_t>(action.index)],lan_name,GetTime());
                    break;
                case Kind::CycleMode: {
                    const auto mode=static_cast<game::GameMode>(lobby.mode);
                    const auto next=mode==game::GameMode::BattleRoyale ? game::GameMode::Explore : game::GameMode::BattleRoyale;
                    lan.set_lobby(static_cast<std::uint8_t>(next),lobby.level,lobby.sides);
                    break;
                }
                case Kind::CycleLevel: lan.set_lobby(lobby.mode,static_cast<std::uint8_t>((lobby.level+1)%3),lobby.sides);break;
                case Kind::CycleSides: lan.set_lobby(lobby.mode,lobby.level,static_cast<std::uint8_t>((lobby.sides+1)%net::sides_count));break;
                case Kind::Start: lan.start_match((static_cast<std::uint64_t>(std::random_device{}())<<20)+static_cast<std::uint64_t>(GetTime()*1000.0)+1);break;
                default: break;
                }
                lan_start=lan.take_start();
                if(lan_start) lan_screen_open=false;
            } else if(home_settings) {
                // SETTINGS from the home screen: the same page as in play; BACK or ESC returns.
                const auto result=pause_menu.update(settings,screen_width,screen_height,IsWindowFocused(),GetFrameTime(),can_quit_game);
                if(result==game::PauseMenu::Result::SettingsChanged) {apply_settings();store_settings();}
                if(result==game::PauseMenu::Result::EditTouchLayout) pause_menu.set_status("Touch layout: edit it during play (MENU > SETTINGS)");
                if(!pause_menu.is_open()) home_settings=false;
#ifdef OUTLAND_RESCUE
            } else if(arrival.is_open() && opening_film.clock.running()) {
                if(IsKeyPressed(KEY_ESCAPE) || input::gamepad::back_pressed()) {
                    opening_film.release();
                    arrival.close();
                } else opening_film.update(opening_film.input());
#endif
            } else if(arrival.is_open()) {
                // A new game: who is coming home?
                using Answer=game::campaign::ArrivalUI::Result;
                const auto answer=arrival.update(screen_width,screen_height,IsWindowFocused());
                if(answer!=Answer::None) arrival.close();
                if(answer==Answer::Go) {newcomer=arrival.newcomer();selected=game::GameMode::Explore;home_screen.close_slots();}
#ifdef OUTLAND_RESCUE
                if(answer==Answer::Back) opening_film.release();
#endif
            } else {
                const bool in_locker=!lan_screen_open && !home_screen.slots_open() && queued_mode==game::GameMode::Home && locker_input(screen_width,screen_height);
                selected=queued_mode!=game::GameMode::Home ? queued_mode : in_locker ? game::GameMode::Home : home_screen.update(screen_width,screen_height);
                if(home_screen.take_lan()) {lan_screen_open=true;lan.browse();}
                if(home_screen.take_new()>0) {
                    wardrobe_catalogue.build(character_registry);
                    arrival.open(game::life::given_names(),game::life::surnames(),wardrobe_catalogue.arrivals(),std::random_device{}());
#ifdef OUTLAND_RESCUE
                    opening_film.start(verda_region,floor_at(opening.skipper),floor_at(opening.ashore));
#endif
                }
                if(home_screen.take_settings()) {pause_menu.open_settings();home_settings=true;}
                // The campaign's save slots: what each holds, and erasing one (all its files).
                if(const int erase=home_screen.take_erase();erase>0) {
                    if(!game::inventory::LootSave::erase_slot(map_path,erase)) TraceLog(LOG_WARNING,"Save slot %d: not everything could be erased",erase);
                    // (Nothing of it still in memory may be written back.)
                    if(slot_played==erase) {slot_played=0;vehicle_dirty=false;vehicle_state_path.clear();}
                    platform::flush_saves();
                    slots_refresh=0;
                }
                if(home_screen.slots_open() && (slots_refresh-=GetFrameTime())<=0) {
                    slots_refresh=.5F;
                    std::array<game::campaign::SlotInfo,game::HomeScreen::slot_count> slots;
                    for(int i=0;i<game::HomeScreen::slot_count;++i) {
                        const std::string loot=game::inventory::LootSave::slot_path(map_path,i+1);
                        std::string text;
                        if(FileExists((loot+".campaign").c_str())) if(char* t=LoadFileText((loot+".campaign").c_str())) {text=t;UnloadFileText(t);}
                        slots[static_cast<std::size_t>(i)]=game::campaign::describe(i+1,text,FileExists(loot.c_str()) || FileExists((loot+".career").c_str()));
                    }
                    home_screen.set_slots(slots);
                }
            }
            queued_mode=game::GameMode::Home;
            if(lan_start) {
                lan_match=true;lan_seed=lan_start->seed;lan_sides=static_cast<net::Sides>(lan_start->sides);spectate_slot=-1;squad_revive.reset();was_downed=false;
                home_screen.set_bot_level(static_cast<game::ai::BotLevel>(std::min<int>(lan_start->level,2)));
                selected=static_cast<game::GameMode>(lan_start->mode);
                if(selected!=game::GameMode::Explore) selected=game::GameMode::BattleRoyale;
            } else if(selected!=game::GameMode::Home && !lan_restart) {
                // An ordinary match: done with LAN.
                if(lan_match || lan.active()) lan.stop();
                lan_match=false;
            }
            if(selected!=game::GameMode::Home) lan_restart=false;
            BeginDrawing();
            if(lan_screen_open) lan_screen.draw(screen_width,screen_height,lan,lan_name);
#ifdef OUTLAND_RESCUE
            else if(arrival.is_open() && opening_film.clock.running()) {
                const auto& lines=game::campaign::Story::waking_lines();
                opening_film.draw(screen_width,screen_height,sign_renderer.font(),character_renderer,
                                  lines[opening_film.clock.step==game::rescue::Step::Name ? 1 : 0].text);
            }
#endif
            else if(arrival.is_open()) {
                arrival.draw(screen_width,screen_height,sign_renderer.font());
                // The figure, turning on the spot in the look picked: drawn straight into its frame (a
                // viewport, in device pixels), as not every driver has an off-screen buffer to give.
                const auto frame=game::campaign::ArrivalUI::figure_box(screen_width,screen_height);
                const float device=static_cast<float>(GetRenderWidth())/static_cast<float>(std::max(1,screen_width));
                Camera3D view{};
                view.target={0,.94F,0};view.position={0,1.25F,4.1F};view.up={0,1,0};view.fovy=30;view.projection=CAMERA_PERSPECTIVE;
                BeginMode3D(view);
                rlViewport(static_cast<int>(frame.x*device),static_cast<int>((static_cast<float>(screen_height)-frame.y-frame.height)*device),
                           static_cast<int>(frame.width*device),static_cast<int>(frame.height*device));
                rlSetMatrixProjection(MatrixPerspective(view.fovy*DEG2RAD,frame.width/frame.height,.1,50));
                DrawCylinder({0,-.06F,0},.52F,.55F,.05F,40,Color{44,54,46,255});
                const auto* look=wardrobe_catalogue.look(arrival.newcomer().look);
                character_renderer.set_player(look ? look->character : std::string());
                character_renderer.draw_player({0,0,0},.35F*std::sin(static_cast<float>(GetTime())*.7F));
                EndMode3D();
                rlViewport(0,0,GetRenderWidth(),GetRenderHeight());
            }
            else if(newcomer && selected==game::GameMode::Explore) {
                // WAKE UP: dark while the world loads, not the menu again.
                ClearBackground(BLACK);
                const float size=std::clamp(static_cast<float>(screen_height)/36,14.0F,30.0F);
                DrawTextEx(sign_renderer.font(),"LOADING...",{static_cast<float>(screen_width)-size*7,static_cast<float>(screen_height)-size*2},size,1,Color{150,156,146,255});
            }
            else {
                home_screen.draw(screen_width,screen_height);
                if(!home_screen.slots_open() && !home_settings && royale_loaded) draw_royale_home(screen_width,screen_height);
                if(locker_open) draw_locker(screen_width,screen_height);
            }
            if(home_settings || !pause_menu.is_open()) pause_menu.draw(settings,screen_width,screen_height,&sign_renderer.font(),can_quit_game);   // (and its status line)
            EndDrawing();

            if (
                selected !=
                game::GameMode::Home
            ) {
                game_mode =
                    selected;
                // The campaign plays in the save slot chosen on the home screen.
                if(game_mode==game::GameMode::Explore && !lan_match) game::inventory::LootSave::set_campaign_slot(home_screen.slot());

                bool explicit_spawn=false;
                // A LAN match: one seed for everyone (the same towns, loot, bots, helicopters and zone).
                const auto session_seed=lan_match ? lan_seed : static_cast<std::uint64_t>(GetTime()*1000.0)+1;
                player.position=Vector3Add(game::session_spawn(verda_region,game_mode,session_seed),{0,1,0});
                player.yaw=player.pitch=0;

                player.vertical_velocity =
                    0.0F;

                player.grounded =
                    true;

#ifdef OUTLAND_DEV_TOOLS
                // Dev builds: OUTLAND_DEV_SPAWN="x,z,yaw_degrees[,height]" starts every mode at that spot
                // (screenshots, checking a far corner of the island without a long walk).
                if(const char* spawn=std::getenv("OUTLAND_DEV_SPAWN")) {
                    // An optional fourth value: look for the floor below that height (an upper storey).
                    float x=0,z=0,yaw_degrees=0,height=-1e9F;
                    if(std::sscanf(spawn,"%f,%f,%f,%f",&x,&z,&yaw_degrees,&height)>=3 && std::isfinite(x) && std::isfinite(z) && std::isfinite(yaw_degrees)) {
                        const float ground=world::terrain::TerrainHeight::sample(x,z);
                        const float probe=std::isfinite(height) && height>ground ? height : ground+.5F;
                        player.position={x,world::physics::WorldCollision::ground_height({x,probe,z},probe,verda_region)+1.0F,z};
                        player.yaw=yaw_degrees*DEG2RAD;explicit_spawn=true;
                    }
                }
#endif
                weapons.reset(game_mode == game::GameMode::DevLab);
                if(game_mode!=game::GameMode::DevLab)loot_session.start(game_mode,map_path,weapons);
                map_screen.close();shown_zone=-1;
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_ARMOURY=1: every gun, loaded, for trying them out.
                if(const char* armoury=std::getenv("OUTLAND_DEV_ARMOURY"); armoury && *armoury=='1' && game_mode!=game::GameMode::DevLab) {
                    // A backpack first: every gun does not fit in the bare bag.
                    if(loot_session.inventory().count("backpack")==0) loot_session.edit_inventory().add(item_registry,"backpack",1);
                    loot_session.edit_inventory().equip_container(item_registry,"backpack");
                    for(const auto sight:game::combat::attachments) // one of each optic first, while the bag has room
                        if(loot_session.inventory().count(std::string(game::combat::sight_info(sight).item))==0)
                            loot_session.edit_inventory().add(item_registry,std::string(game::combat::sight_info(sight).item),1);
                    for(std::size_t i=0;i<game::combat::weapon_count;++i) {
                        const auto id=static_cast<game::combat::WeaponId>(i);
                        for(const auto& item:item_registry.items())
                            if(item.weapon==id && item.category==game::inventory::ItemCategory::Weapon && !loot_session.inventory().owns_weapon(item_registry,id)
                               && loot_session.edit_inventory().add(item_registry,item.id,1)==1)
                                weapons.set_loaded(id,game::combat::definition(id).magazine);
                    }
                    loot_session.changed();
                }
#endif
                combat_world.reset_targets();
                combat_world.set_training_range(game_mode == game::GameMode::DevLab);
                vehicles.set_training_structure(game_mode == game::GameMode::DevLab);
                if(bus_line.running()) bus_line.stop(verda_region,vehicles);
                if(freight.running()) freight.stop(verda_region,vehicles);
                if(pizza_fleet.running()) pizza_fleet.stop(verda_region,vehicles);
                ranches.clear(vehicles);
                // The cars this game starts with, and nothing under way from another one.
                save_vehicles();
                if(builder_had_fleet) {original_fleet=vehicles.checkpoint(verda_region);builder_had_fleet=false;}
                if(game_mode==game::GameMode::Explore) {
                    using game::inventory::LootSave;
                    const int slot=LootSave::campaign_slot();
                    const bool new_game=LootSave::slot_empty(map_path,slot);
                    load_vehicles(LootSave::vehicles_path(map_path,slot),new_game ? std::string{} : shared_vehicle_path);
                    if(new_game || slot!=slot_played) {
                        prison_until=-1;contraband={};deal_pick=0;shakedown_wait=game::law::shakedown_max;
                        escape_route=-1;escape_t=0;escape_fade=-1;workout_station=-1;workout_t=0;yard_punch=-1;yard_punch_wait=0;
                        hit_and_run.clear();struck_at.clear();npc_hit_news=-1e9;next_hijack=-1;
                        end_gate_pickup();ron_pending.clear();ron_pending_home=false;
                        bus_ride=-1;train_ride={};riding_now=swimming=false;
#ifdef OUTLAND_TOWBOAT
                        towboat.moor();towboat_boat.clear();towboat_called=towboat_mine=false;
#endif
                        boat_fish=rod_in_hands=false;fishing.stop();
                        valet_call=-1;valet_call_in=0;diesel_owed=0;diesel_paid=0;
                        strike_rig.clear();shotgun_cars.clear();home_kept_note.clear();quiet_news.clear();
                        aquarium_greeted=-1e9;aquarium_near=false;park_cheer_home={};park_cheer_away={};roka_scored=-1000;
                    }
                    slot_played=slot;
                } else if(game_mode==game::GameMode::DevLab) {load_vehicles(shared_vehicle_path,{});builder_had_fleet=true;}
                garage_here=world::garage::find(verda_region,garage_site);
                tower_here=world::tower::find(verda_region,tower_site);lift_ride=-1;was_in_suite=false;
                vehicles.reconcile(verda_region);
                if(game_mode==game::GameMode::BattleRoyale) {
                    match_fleet=vehicles.checkpoint(verda_region);match_fleet_active=true;fleet_was_dirty=vehicle_dirty;
                    vehicles.reset_match_fleet(verda_region);
                }
                npcs.reset_session();
                lan_play.clear();lan_state_wait=lan_snapshot_wait=0;lan_last_attacker=-1;lan_death_sent=lan_host_lost=false;
                squad_revive.reset();was_downed=false;player_health.set_downable(false);
                loot_session.drop_prefix=lan_match ? "drop_s"+std::to_string(lan.slot())+"_" : std::string{};
                build_mode.set_active(false);bus_dwell_seen.clear();
                if(game::rules_for(game_mode).civilian_life) {
                    builds_path=game::build::PlayerBuilds::path_beside(game::inventory::LootSave::profile_path(map_path,game_mode));
                    std::string builds_error;
                    if(!player_builds.load(builds_path,builds_error)) {TraceLog(LOG_WARNING,"Player builds: %s",builds_error.c_str());player_builds.clear();}
                } else player_builds.clear();
                player_builds.apply(verda_region); // other modes take the player's town away again
                // The homes for sale stand empty (Explore); other modes get the buildings back as they were.
                game::economy::restore_purposes(verda_region,vacated_homes);
                vacated_homes.clear();homes_for_sale.clear();home_here=was_in_home=nullptr;
                motor_sites.clear();motor_menu.close();motor_screen=MotorScreen::None;motor_site=motor_served=-1;motor_car.clear();
                vehicles.set_showroom_open(!game::rules_for(game_mode).civilian_life);   // (Battle Royale: the lot's cars are anyone's)
                owned_cars.clear();owned_ready=false;towing.clear();
                if(game::rules_for(game_mode).civilian_life) {
                    homes_for_sale=game::economy::plan_homes(verda_region);
                    motor_sites=world::motor::sites(verda_region);
#ifdef OUTLAND_PARISH
                    candles.clear();
#endif
                    churches=game::culture::find_churches(verda_region);church_seen=-1;
                    gossip=game::culture::Gossip{};gossip_heard.clear();crowd_church=-1;crowd_size=0;feast_said_day=-1;

                    // The street racers meet by the Marnafto station on the ring road.
                    street_race=game::racing::StreetRace{};race_cars_out=race_bots_out=false;
                    {
                        std::vector<Vector3> ring;
                        for(const auto& line:world::highways::lines()) if(line.loop) ring=line.points;
                        const world::motor::Site* meet=nullptr;
                        float off=200;
                        for(const auto& site:motor_sites)
                            if(site.kind==world::motor::Kind::Gas)
                                if(const float d=std::abs(std::hypot(site.origin.x,site.origin.z)-1500);d<off) {off=d;meet=&site;}
                        if(meet && street_race.setup(ring,meet->origin)) TraceLog(LOG_INFO,"OUTLAND street race meet at %.0f %.0f, %.0f m to the finish",meet->origin.x,meet->origin.z,street_race.length());
                    }
                    for(const auto& c:churches) TraceLog(LOG_INFO,"OUTLAND church: %s %s at %.0f %.0f%s",game::culture::denomination_name(c.denomination),c.settlement.c_str(),c.centre.x,c.centre.z,c.green_hand ? " (La Verda Mano)" : "");
                    vacated_homes=game::economy::vacate(verda_region,homes_for_sale);
                    TraceLog(LOG_INFO,"OUTLAND homes for sale: %d",static_cast<int>(homes_for_sale.size()));
                    for(const auto& home:homes_for_sale)
                        TraceLog(LOG_DEBUG,"OUTLAND for sale: %s (%s) %lld kr at %.0f %.0f",home.name.c_str(),home.building.c_str(),static_cast<long long>(home.price),home.board.x,home.board.z);
                }
                world::physics::MeshCollisionLibrary::preload(verda_region);
                // Explore lives on Verda: rebuild residents from the current (possibly Creator-edited) towns.
                if(game::rules_for(game_mode).civilian_life) {
                    island_life.build(verda_region,&character_registry);
                    TraceLog(LOG_INFO,"OUTLAND Verdans: %d of %d at home",island_life.seat_cast(verdans),static_cast<int>(verdans.size()));
                    // Families who came by bus to the player's homes in earlier sessions.
                    for(const auto& piece:player_builds.placed()) if(piece.home() && piece.residents>0)
                        island_life.move_in(player_builds.building(piece),piece.residents,static_cast<std::uint64_t>(piece.serial)*7919U);
                    island_life.bind_vehicles(&vehicles,&verda_region); // residents drive the island's cars
                    island_life.reset(npcs,game::life::WorldClock::at(0,9,30));
                    // Linio 1: the island buses, each with a driver.
                    if(bus_line.build(verda_region,vehicles,&character_registry,++bus_seed)) bus_line.start(verda_region,vehicles);
#ifdef OUTLAND_REPAIRS
                    if (strando_pier.present) {
                        auto places=island_life.places();
                        strando_pier.add_shop(places);
                        economy.build(places);
                    } else
#endif
                    economy.build(island_life.places());
#ifdef OUTLAND_COUNTERS
                    staff=game::counters::assign(economy,island_life.places(),verda_region);
                    for(std::size_t i=0;i<staff.size();++i)
                        if(economy.shops()[i].id!="strando_tackle") staff[i].feet=floor_at(staff[i].feet);
#endif

                    furnish_island();
                    // Start outside a populated public shop, using authored purpose/door data.
                    if(!explicit_spawn && !economy.shops().empty()) {
                        const auto start_feet=Vector3Subtract(player.position,{0,1,0});
                        const auto shop=std::min_element(economy.shops().begin(),economy.shops().end(),[&](const auto& a,const auto& b){
                            return Vector3DistanceSqr(start_feet,a.door)<Vector3DistanceSqr(start_feet,b.door);
                        });
                        const auto door=shop->door;
                        if(!world::physics::WorldCollision::body_blocked(door,door.y,verda_region,.4F))
                            player.position=Vector3Add(door,{0,1,0});
                    }
                } else {island_life.clear(npcs);island_life.bind_vehicles(nullptr,nullptr);}
                npc_reconcile_timer=.5F;
                if(poker_open) {
                    loot_session.economy().money=std::max<std::int64_t>(0,loot_session.economy().money+poker.cash_out()-poker_buy_in);
                    poker_open=false;poker_buy_in=0;
                }
                walking_man.clear();backup.clear();cb_backup.clear();kamionistoj.clear();society={};player_crew.clear();prison_yard.clear();jail_terms.clear();
                trucking=game::freight::Trucking{};trucking_path.clear();depot_boss={};haul_world={};gun_clerks.clear();
                pizza=game::pizza::Delivery{};pizza_path.clear();pizza_world={};
                career=game::career::Career{};career_path.clear();mafio.set_player_gang(-1);services.assign_player_car({});
                police_camp=game::career::TrainingCamp{};chief={};lights_car.clear();
                territory.clear();territory_path.clear();smuggling_docks.clear();
                endgame.clear();endgame_path.clear();endgame_saved.clear();
                mafio.clear(br_bots,bot_drivers,vehicles);
                callouts.reset();routine.clear();tased_until.clear();till_robbed.clear();booking={};inside_lines.clear();inside_line=0;in_shu=false;sleep_fade=-1;prison_tour={};
                services.clear(vehicles,npcs);
                bot_drivers.clear(br_bots,vehicles);bots_looted.clear();
                br_bots.clear();sound_bus.clear();nav_grid.clear(); // the map may have been edited
                lit_asset_count=static_cast<std::size_t>(-1);
                justice.reset(nullptr,nullptr);crimes.clear();police_tracers.clear();
                rebuild_signs();static_world.invalidate();
#ifdef OUTLAND_LUMA_PORT
                terminal={};
#endif
                match_time=0;shop_open=false;current_shop=nullptr;
#ifdef OUTLAND_STREETSCAPE
                street_motion={};boarding_id.clear();entered_at=-10;
#endif
                last_player_feet={player.position.x,player.position.y-1.0F,player.position.z};
                zone_seen_phase=-1;circle_banner_time=0;
                dropping=drop_flying=drop_drivers_pending=false;bot_jumps.clear();bot_landed.clear();drop_clock=0;skydiver.board();
                bool helicopter_drop=game_mode==game::GameMode::BattleRoyale;
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_NO_DROP=1: start Battle Royale on the ground, as before the helicopters.
                if(const char* no_drop=std::getenv("OUTLAND_DEV_NO_DROP"); (no_drop && *no_drop=='1') || explicit_spawn) helicopter_drop=false;
#endif
                if(helicopter_drop) {
                    // Everyone rides one of the helicopters, each on its own route across the island,
                    // and jumps. The bots land within gliding reach of a line; each is "mounted"
                    // (hidden, inert) until it touches down.
                    drop_fleet=game::aircraft::make_fleet(session_seed);drop_seed=session_seed;
                    drop_ride=static_cast<int>(session_seed%drop_fleet.size());
                    const auto& fleet=drop_fleet;
                    br_bots.start(verda_region,home_screen.bot_level(),royale_bots,session_seed,{1e6F,0,1e6F},[&fleet](Vector3 feet) {
                        return std::any_of(fleet.begin(),fleet.end(),[&](const auto& path) {
                            const float along=path.along(feet);
                            return std::abs(path.offset(feet))<game::aircraft::drop_reach*.85F && along>path.land_from && along<path.land_to;
                        });
                    });
                    std::vector<std::pair<int,Vector3>> landings;
                    for(const auto& bot:br_bots.bots()) landings.emplace_back(bot.id(),bot.position());
                    bot_jumps=game::aircraft::plan_bot_jumps(drop_fleet,landings,session_seed);
                    bot_landed.assign(bot_jumps.size(),0);
                    for(const auto& jump:bot_jumps) br_bots.set_mounted(jump.bot,true);
                    br_bots.sync_bodies(npcs,&character_registry);
                    dropping=drop_flying=drop_drivers_pending=true;
                    const auto& ride=drop_fleet[static_cast<std::size_t>(drop_ride)];
                    player.position=game::aircraft::helicopter_door(ride,0);
                    player.yaw=std::atan2(ride.direction.x,ride.direction.z);player.pitch=-.3F;
                    player.grounded=false;player.vertical_velocity=0;player.third_person=true;
                    last_player_feet={player.position.x,player.position.y-1.0F,player.position.z};
                } else if(game::rules_for(game_mode).combat_bots) {
                    br_bots.start(verda_region,home_screen.bot_level(),royale_bots,session_seed,last_player_feet);
                    // Some of them find a car near where they land and drive in toward the zone.
                    bot_drivers.start(br_bots,vehicles,verda_region,session_seed,mode_session.circle.start_radius,14);
                    br_bots.sync_bodies(npcs,&character_registry);
                }
                if(game::rules_for(game_mode).civilian_life && !island_life.empty()) {
                    // La Mafio: every town's crew moves into its building.
                    // The other gangs take an empty plain house (not one that is lived in or for sale).
                    std::vector<int> lived_in(island_life.places().size(),0);
                    for(const auto& r:island_life.residents())
                        for(const int place:{r.home,r.visit_home})
                            if(place>=0 && place<static_cast<int>(lived_in.size())) ++lived_in[static_cast<std::size_t>(place)];
                    std::vector<std::string> not_for_gangs;
                    for(const auto& home:homes_for_sale) not_for_gangs.push_back(home.building);
                    mafio.start(island_life.places(),verda_region,br_bots,session_seed,lived_in,not_for_gangs);
                    house_tags.clear();fresh_tags.clear();tags_found.fill(0);
#ifdef OUTLAND_DEV_TOOLS
                    for(const auto& crew:mafio.crews()) TraceLog(LOG_INFO,"OUTLAND crew %s at %s: door %.1f %.1f yaw %.0f",
                        std::string(game::mafia::gangs[static_cast<std::size_t>(crew.gang)].name).c_str(),crew.town.c_str(),crew.door.x,crew.door.z,crew.yaw);
#endif
                    // Where crimes happen for the Policio's calls: shops and pubs (robberies) and houses (drive-bys).
                    call_scenes.clear();callouts.reset();pharmacy_scenes.clear();
                    {
                        int homes=0;
                        for(const auto& place:island_life.places()) {
                            // A town's clinic: its pharmacy (a routine call's robbery).
                            if(place.kind==game::life::PlaceKind::Clinic && place.settlement>=0 && static_cast<std::size_t>(place.settlement)<verda_region.settlements().size()) {
                                const auto& town=verda_region.settlements()[static_cast<std::size_t>(place.settlement)];
                                Vector3 out=Vector3Subtract(place.door,place.interior);out.y=0;
                                if(!town.id.starts_with("ranch_") && Vector3Length(out)>.1F) {
                                    game::career::CallScene scene;
                                    scene.door=place.door;scene.out=Vector3Normalize(out);scene.shop=true;
                                    scene.town=town.name.empty() ? town.id : town.name;
                                    scene.place="the pharmacy at "+scene.town+"'s clinic";
                                    pharmacy_scenes.push_back(std::move(scene));
                                }
                            }
                            const bool shop=place.kind==game::life::PlaceKind::Shop || place.kind==game::life::PlaceKind::Pub;
                            const bool house=place.kind==game::life::PlaceKind::Home && !place.mixed_home && place.indoor;
                            if((!shop && !house) || (house && homes++%3!=0)) continue;
                            if(place.settlement<0 || static_cast<std::size_t>(place.settlement)>=verda_region.settlements().size()) continue;
                            const auto& town=verda_region.settlements()[static_cast<std::size_t>(place.settlement)];
                            if(town.id.starts_with("ranch_")) continue;
#ifdef OUTLAND_FORA_HAVENO
                            if(town.id==world::fora_haveno::id) continue;   // (the gangs keep away)
#endif
                            Vector3 out=Vector3Subtract(place.door,place.interior);out.y=0;
                            if(Vector3Length(out)<.1F) continue;
                            game::career::CallScene scene;
                            scene.door=place.door;scene.out=Vector3Normalize(out);scene.shop=shop;
                            scene.town=town.name.empty() ? town.id : town.name;
                            scene.place=place.kind==game::life::PlaceKind::Pub ? "the pub" : "the shop";
                            for(const auto& s:economy.shops()) if(Vector3Distance(s.door,place.door)<6) scene.place="the "+s.name;
                            call_scenes.push_back(std::move(scene));
                        }
                    }
                    if(const auto* casino=mafio.casino();casino &&
                       walking_man.start(island_life.places(),verda_region,casino->door,casino->table,br_bots,vehicles,session_seed,island_life.clock())) {
                        // His own face, not a gang member's.
                        const Vector3 at=walking_man.position(br_bots);
                        npcs.spawn_bot(walking_man.bot(),game::life::WalkingMan::character,at,0);
                    }
                    // Every gang wears its own colours (on the body the outfits fit).
                    if(character_registry.find(outfit_body))
                        for(const auto& crew:mafio.crews())
                            for(const int id:crew.members) if(const auto* bot=br_bots.find(id))
                                npcs.spawn_bot(id,outfit_body,bot->position(),bot->yaw());
                    // Each gang's GUN MAN, by its main base's door: guns for the gang's own people.
                    gun_men.clear();
                    if(character_registry.find(outfit_body))
                        for(const auto& crew:mafio.crews()) {
                            if(!crew.base || crew.disbanded) continue;
                            if(std::any_of(gun_men.begin(),gun_men.end(),[&](const GunMan& g){return g.gang==crew.gang;})) continue;
                            Vector3 out=Vector3Subtract(crew.door,crew.interior);out.y=0;
                            out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,1};
                            const Vector3 side{-out.z,0,out.x};
                            for(const float along:{-3.2F,3.2F,-4.6F,4.6F}) {
                                Vector3 at=Vector3Add(Vector3Add(crew.door,Vector3Scale(out,1.6F)),Vector3Scale(side,along));
                                const float top=at.y+2;
                                at.y=world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region);
                                if(!std::isfinite(at.y) || world::physics::WorldCollision::body_blocked(at,at.y,verda_region,.4F)) continue;
                                gun_men.push_back({at,std::atan2(out.x,out.z)*RAD2DEG,crew.gang});
                                npcs.spawn_bot(gun_man_bot+crew.gang,outfit_body,at,gun_men.back().yaw);
                                break;
                            }
                        }
                    // The Vakeroj on their ranches (each in their own clothes and hat), then the big rigs.
                    ranches.start(verda_region,br_bots,vehicles,&character_registry,session_seed,island_life.clock());
                    for(const auto& v:ranches.vakeros())
                        if(const auto* bot=br_bots.find(v.bot);bot && !v.character.empty()) npcs.spawn_bot(v.bot,v.character,bot->position(),bot->yaw());
                    // (And the islanders' boat haulers, between the boat ramps: docs/trailers.md.)
                    const bool rigs=freight.build(verda_region,vehicles,bus_line,&ranches,&character_registry,session_seed);
                    const int haulers=game::rules_for(game_mode).civilian_life ? freight.add_haulers(verda_region,vehicles,&character_registry,session_seed) : 0;
                    if(rigs || haulers>0) freight.start(verda_region,vehicles);
                    TraceLog(LOG_INFO,"OUTLAND boat haulers: %d",haulers);
                    TraceLog(LOG_INFO,"OUTLAND ranches: %d ranches, %d Vakeroj, %d cattle rigs/supply rigs %d, %d trailer reversals",
                             static_cast<int>(ranches.ranches().size()),static_cast<int>(ranches.vakeros().size()),
                             static_cast<int>(freight.rigs().size()),freight.running() ? 1 : 0,freight.reversals());
                    // An officer's backup: two officers in uniform, off duty until the radio calls them.
                    {
                        Vector3 park{};
                        for(const auto& town:verda_region.settlements()) if(town.id=="capital_verda") park=town.center;
                        backup.start(br_bots,park,session_seed);
                        for(std::size_t k=0;k<backup.ids().size();++k)
                            npcs.spawn_bot(backup.ids()[k],k==0 ? "character_18_police" : "character_21_police",park,0);
                        // The squad car from an earlier session, if one was left about.
                        for(const auto& v:vehicles.vehicles())
                            if(v.id.starts_with("creator_vehicle_"))
                                if(const auto* asset=vehicles.asset(verda_region,v.id);asset && asset->vehicle.definition=="police") {backup.set_car(v.id);break;}
                        if(!backup.car().empty()) bot_drivers.reserve(backup.car());
                        // The partner a desk can give an officer.
                        player_crew.start(br_bots,park,session_seed);
                        // The brotherhood's two on the CB: truckers in their everyday clothes.
                        cb_backup=game::career::Backup{};cb_backup.set_truckers();
                        cb_backup.start(br_bots,park,session_seed+31);
                        for(std::size_t k=0;k<cb_backup.ids().size();++k) {
                            std::string body="character_05";
                            for(std::uint64_t n=0;n<40;++n)
                                if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+311+k*53+n);
                                   d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                            npcs.spawn_bot(cb_backup.ids()[k],body,park,0);
                        }
                        npcs.spawn_bot(player_crew.partner_bot(),"character_21_police",park,0);
                        // A routine call's suspect: an ordinary man in his own clothes.
                        routine.start(br_bots,park,session_seed+57);
                        {
                            std::string body="character_05";
                            for(std::uint64_t n=0;n<40;++n)
                                if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+577+n*31);
                                   d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                            npcs.spawn_bot(routine.bot(),body,park,0);
                        }
                        // Street events: three ordinary men (a mugger, a thief, a driver, gunmen, guards).
                        street.start(br_bots,park,session_seed+91);
                        for(int k=0;k<game::street::StreetEvents::crew;++k) {
                            std::string body="character_05";
                            for(std::uint64_t n=0;n<40;++n)
                                if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+911+static_cast<std::uint64_t>(k)*71+n*29);
                                   d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                            npcs.spawn_bot(br_bots.bots()[br_bots.bots().size()-static_cast<std::size_t>(game::street::StreetEvents::crew-k)].id(),body,park,0);
                        }
#ifdef OUTLAND_DEV_TOOLS
                        // OUTLAND_DEV_STREET=<kind> (mugging, thief, stranded, ambush, van): that event, a few seconds in.
                        if(const char* want=std::getenv("OUTLAND_DEV_STREET")) {
                            const std::string w=want;
                            const auto kind=w=="thief" ? game::street::EventKind::CarThief : w=="stranded" ? game::street::EventKind::Stranded :
                                            w=="ambush" ? game::street::EventKind::Ambush : w=="van" ? game::street::EventKind::CashVan : game::street::EventKind::Mugging;
                            street.want(kind);street.bring_forward(5);
                        }
#endif
                    }
                    // How it ends: the parliament's guard on Registaro de Verda's steps, and a garrison
                    // for each county seat's square (both out of the game until their part comes).
                    endgame.clear();
                    if(game::rules_for(game_mode).civilian_life) {
                        const auto open_ground=[&](Vector3 c) -> std::optional<Vector3> {
                            for(float r=0;r<=48;r+=6)
                                for(int k=0;k<(r==0 ? 1 : 12);++k) {
                                    const float a=static_cast<float>(k)*PI/6;
                                    const float x=c.x+std::cos(a)*r,z=c.z+std::sin(a)*r;
                                    const float top=std::max(world::terrain::TerrainHeight::sample(x,z),c.y)+3;
                                    const float y=world::physics::WorldCollision::ground_height({x,top,z},top,verda_region);
                                    if(!std::isfinite(y) || y<world::layout::sea_level+1) continue;
                                    if(!world::physics::WorldCollision::body_blocked({x,y,z},y,verda_region,.9F)) return Vector3{x,y,z};
                                }
                            return std::nullopt;
                        };
                        const game::life::Place* hall=nullptr;
                        for(const auto& place:island_life.places()) if(place.civic_hall) {hall=&place;break;}
                        std::vector<Vector3> posts;std::vector<std::string> towns;
                        for(const auto& zone:world::zones::zones)
                            for(const auto& town:verda_region.settlements()) if(town.id==zone.seat)
                                if(const auto at=open_ground({town.center.x,world::terrain::TerrainHeight::sample(town.center.x,town.center.z),town.center.z})) {
                                    posts.push_back(*at);towns.push_back(town.name.empty() ? town.id : town.name);
                                }
                        if(hall && !posts.empty()) {
                            Vector3 out=Vector3Subtract(hall->door,hall->interior);out.y=0;
                            out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,1};
                            const auto steps=open_ground(Vector3Add(hall->door,Vector3Scale(out,7)));
                            endgame.start(br_bots,steps.value_or(hall->door),hall->interior,std::atan2(out.x,out.z)*RAD2DEG,posts,towns,session_seed);
                            // The guard in the Policio's uniform, the troops in theirs (on the body the outfits fit).
                            for(const auto& bot:br_bots.bots()) {
                                if(endgame.guard(bot.id())) npcs.spawn_bot(bot.id(),bot.id()%2 ? "character_18_police" : "character_21_police",bot.position(),0);
                                else if(endgame.soldier(bot.id()) && character_registry.find(outfit_body)) npcs.spawn_bot(bot.id(),outfit_body,bot.position(),0);
                            }
                            TraceLog(LOG_INFO,"OUTLAND endgame: the parliament's guard at %.0f %.0f, %d garrisons",hall->door.x,hall->door.z,static_cast<int>(posts.size()));
                            for(std::size_t g=0;g<posts.size();++g) TraceLog(LOG_INFO,"OUTLAND endgame garrison %s at %.0f %.1f %.0f",towns[g].c_str(),posts[g].x,posts[g].y,posts[g].z);
                        }
                    }
                    // The state prison's guards and inmates.
                    {
                        const Vector3 c=world::layout::prison_center;
                        prison_yard.start({c.x,world::terrain::TerrainHeight::sample(c.x,c.z),c.z},world::layout::prison_yaw,session_seed,prison_body,
                                          island_life.empty() ? 12.0F : island_life.clock().hour());
                        for(const auto& p:prison_yard.people()) prison_spawn(p);
                        jail_terms.clear();jail_terms.seed(session_seed^0x9e3779b97f4a7c15ULL);
                    }
                    br_bots.sync_bodies(npcs,&character_registry);
                    walking_man.dress(npcs);
                    services.start(vehicles,verda_region,&character_registry);
                    // The Ŝosea Patrolo's plan: five places on the ring road, the first by Verda City.
                    patrol_posts.clear();patrol_open=0;ranch_alarm.fill(false);
                    for(auto& town:verda_region.runtime_settlements())
                        std::erase_if(town.assets,[](const world::WorldAsset& a){return a.id.starts_with("patrol_outpost_");});
                    if(game::rules_for(game_mode).civilian_life) {
                        Vector3 capital{};
                        for(const auto& town:verda_region.settlements()) if(town.id=="capital_verda") capital=town.center;
                        // Open ground: nothing built or placed within reach (the ranches' fences included).
                        const auto free=[&](Vector3 at) {
#ifdef OUTLAND_GRADE
                            if (!world::grade::clear_ballpark(at)) return false;
#endif
                            // Well clear of the farms (fields, pens and the yard in front of the gate) and the stockyard.
                            for(const auto& ranch:world::ranches::ranches) {
                                const world::ranches::Frame frame(ranch.gate,ranch.up_track);
                                const auto& f=world::ranches::footprint;
                                if(frame.inside(at,{f.u0-40,f.u1+40,f.v0-45,f.v1+40})) return false;
                            }
                            {
                                const world::ranches::Frame frame(world::ranches::stockyard_gate,world::ranches::stockyard_up);
                                const auto& f=world::ranches::stockyard_footprint;
                                if(frame.inside(at,{f.u0-40,f.u1+40,f.v0-45,f.v1+40})) return false;
                            }
                            for(const auto& town:verda_region.settlements()) {
                                for(const auto& asset:town.assets)
                                    if(std::hypot(asset.position.x-at.x,asset.position.z-at.z)<std::max(asset.size.x,asset.size.z)*.5F+7) return false;
                                for(const auto& building:town.buildings)
                                    if(std::hypot(building.position.x-at.x,building.position.z-at.z)<std::max(building.size.x,building.size.z)*.5F+7) return false;
                            }
                            return true;
                        };
                        patrol_posts=game::services::plan_outposts(capital,free);
                        for(auto& post:patrol_posts) {
                            post.at.y=world::terrain::TerrainHeight::sample(post.at.x,post.at.z);
                            post.parking.y=world::terrain::TerrainHeight::sample(post.parking.x,post.parking.z);
                        }
                        services.set_beat(game::services::patrol_loop(250));
                        patrol_art.prepare(sign_renderer.font());
                    }
#ifdef OUTLAND_DEV_TOOLS
                    for(const auto& u:services.units()) if(u.kind==game::services::UnitKind::Police)
                        TraceLog(LOG_INFO,"OUTLAND police car %s at %.1f %.1f",u.vehicle.c_str(),u.home.x,u.home.z);
#endif
                    // The player's career: gang or badge, from the last session.
                    career=game::career::Career{};
                    career_path=game::inventory::LootSave::profile_path(map_path,game_mode)+".career";
                    if(FileExists(career_path.c_str())) if(char* text=LoadFileText(career_path.c_str())) {
                        if(!career.parse(text)) TraceLog(LOG_WARNING,"Career: unreadable %s",career_path.c_str());
                        UnloadFileText(text);
                    }
                    career_saved=career.serialise();career_dead=false;join_offer={};
                    if(career.state().gang>=static_cast<int>(game::mafia::gangs.size())) career=game::career::Career{};
#ifdef OUTLAND_DEV_TOOLS
                    // OUTLAND_DEV_CAREER=gang:N[:respect], police or trucker: start this session in a gang, on the force or in the brotherhood.
                    if(const char* dev=std::getenv("OUTLAND_DEV_CAREER"); dev && *dev) {
                        std::string why;const std::string want=dev;
                        career=game::career::Career{};
                        if(want=="trucker") career.join_truckers(why);
                        else if(want.rfind("gang:",0)==0) {
                            const int gang=std::clamp(std::atoi(want.c_str()+5),0,static_cast<int>(game::mafia::gangs.size())-1);
                            career.join_gang(gang,std::string(game::mafia::gangs[static_cast<std::size_t>(gang)].name),why);
                            loot_session.edit_inventory().add(item_registry,"spray_paint",4);
                            if(const auto colon=want.find(':',5);colon!=std::string::npos) {
                                auto st=career.state();st.respect=std::clamp(static_cast<float>(std::atof(want.c_str()+colon+1)),0.0F,100.0F);career.restore(st);
                            }
                        } else if(want=="police") {
                            const Vector3 here{player.position.x,player.position.y-1,player.position.z};
                            const game::services::Unit* best=nullptr;
                            for(const auto& u:services.units()) if(u.kind==game::services::UnitKind::Police &&
                                (!best || Vector3Distance(u.home,here)<Vector3Distance(best->home,here))) best=&u;
                            if(best) career.join_police(best->vehicle,why);
                        } else if(want.rfind("police:",0)==0) {
                            // police:training / police:graduated / police:serving / police:taskforce - further along the questline.
                            for(const auto& u:services.units()) if(u.kind==game::services::UnitKind::Police) {career.join_police(u.vehicle,why);break;}
                            bool car=false;
                            career.chief_talk(car);
                            if(want!="police:training") career.passed_training();
                            if(want=="police:serving" || want=="police:taskforce") {career.chief_talk(car);career.issue_car("creator_vehicle_reissue");} // the Interceptor at HQ, below
                            if(want=="police:taskforce") {auto st=career.state();st.routine_done=game::career::Career::task_force_calls;st.task_force=true;career.restore(st);}
                        }
                    }
#endif
                    mafio.set_player_gang(career.state().side==game::career::Side::Gang ? career.state().gang : -1);
                    // The Chief, at Verda City HQ: in his office on the top floor, behind his desk, looking
                    // at the door (world::policio).
                    chief={};chief_line.clear();chief_line_time=0;lights_car.clear();
                    for(const auto& town:verda_region.settlements())
                        for(const auto& asset:town.assets) {
                            if(asset.model_path!=world::policio::hq_model || chief.placed) continue;
                            namespace po=world::policio;
                            const Vector3 at=po::hq_point(po::chief_desk.x,po::level(2),po::chief_desk.y);
                            const float top=at.y+1.2F;
                            const Vector3 feet{at.x,world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region),at.z};
                            chief={std::isfinite(feet.y) ? feet : at,po::hq_yaw,true};
                        }
                    if(career.state().chief_dead) chief.placed=false;   // hit in an earlier session: the office is empty
                    chief.health=100;
                    if(chief.placed) TraceLog(LOG_INFO,"OUTLAND police chief at %.1f %.1f facing %.0f",chief.at.x,chief.at.z,chief.yaw);
                    if(chief.placed) {
                        const std::string character=character_registry.find(chief_character) ? chief_character : "bot";
                        npcs.spawn_bot(chief_bot,character,chief.at,chief.yaw);
                    }
                    career.seed(session_seed);   // which jobs come up: different every session
                    // Verda Transporto: the boss at the depot door, the places loads go, the player's trucking.
                    trucking=game::freight::Trucking{};trucking.seed(session_seed);haul_world={};depot_boss={};
                    trucking_path=career_path+".trucking";
                    if(FileExists(trucking_path.c_str())) if(char* text=LoadFileText(trucking_path.c_str())) {trucking.parse(text);UnloadFileText(text);}
                    trucking_saved=trucking.serialise();
                    // Picolando: the pizzerias, every household with someone at home (named for its family),
                    // the player's deliveries from the last session, and the chain's three drivers.
                    pizza=game::pizza::Delivery{};pizza.seed(session_seed);
                    pizza_path=career_path+".pizza";
                    if(FileExists(pizza_path.c_str())) if(char* text=LoadFileText(pizza_path.c_str())) {pizza.parse(text);UnloadFileText(text);}
                    pizza_saved=pizza.serialise();
                    {
                        const auto& isl=island_life.island();
                        std::vector<std::string> family(isl.places.size());
                        for(const auto& r:isl.residents)
                            if(r.home>=0 && static_cast<std::size_t>(r.home)<family.size() && family[static_cast<std::size_t>(r.home)].empty()) family[static_cast<std::size_t>(r.home)]=r.family_name;
                        std::vector<game::pizza::Customer> homes;
                        for(std::size_t i=0;i<isl.places.size();++i) {
                            const auto& place=isl.places[i];
                            if((place.kind!=game::life::PlaceKind::Home && !place.mixed_home) || family[i].empty() || place.building_id.starts_with("gang_house_")) continue;
                            homes.push_back({"the "+family[i]+" household",place.door,-1});
                        }
                        pizza_world=game::pizza::make_world(world::picolando::find(verda_region),std::move(homes));
                        // Behind each pizzeria's counter, across it from where you talk: the clerk, always there.
                        {
                            const auto shops=world::picolando::find(verda_region);
                            for(std::size_t k=0;k<shops.size() && k<8;++k) {
                                const int id=pizza_clerk_bot+static_cast<int>(k);
                                const Vector3 at=floor_at(shops[k].at(-1.0F,0,1.15F));
                                const float yaw=facing(at,shops[k].at(-1.0F,0,-1.2F));
                                if(npcs.find_bot(id)>=0) {npcs.set_bot(id,at,yaw,100,characters::NpcState::Idle);continue;}
                                npcs.spawn_bot(id,"character_07",at,yaw);   // the body the red polo is cut for
                            }
                        }
                        if(pizza_fleet.running()) pizza_fleet.stop(verda_region,vehicles);
                        if(pizza_fleet.build(verda_region,vehicles,pizza_world,&character_registry,session_seed)) pizza_fleet.start(verda_region,vehicles);
                        TraceLog(LOG_INFO,"OUTLAND Picolando: %d pizzerias, %d households, %d drivers",static_cast<int>(pizza_world.shops.size()),
                                 static_cast<int>(pizza_world.customers.size()),static_cast<int>(pizza_fleet.drivers().size()));
                    }
                    stats=game::player::PlayerStats{};stats_path=career_path+".stats";stats_money=-1;stats_placed=false;
                    if(FileExists(stats_path.c_str())) if(char* text=LoadFileText(stats_path.c_str())) {stats.parse(text);UnloadFileText(text);}
                    stats_saved=stats.serialise();
                    acquaintances=game::life::Acquaintances{};acquaintances_path=career_path+".verdans";
                    if(FileExists(acquaintances_path.c_str())) if(char* text=LoadFileText(acquaintances_path.c_str())) {acquaintances.parse(text);UnloadFileText(text);}
                    acquaintances_saved=acquaintances.serialise();
                    // La Verda Basballigo: the parks, and the league where it stood (or a new one today).
                    parks=world::ballpark::find(verda_region);
                    league=game::sports::League{};
                    league_path=career_path+".league";
                    {
                        bool loaded=false;
                        if(FileExists(league_path.c_str())) if(char* text=LoadFileText(league_path.c_str())) {loaded=league.parse(text);UnloadFileText(text);}
                        if(!loaded) league.start(island_life.clock().day(),session_seed);
                    }
                    for(const int id:rioters) npcs.despawn_resident(id);
                    rioters.clear();riot_park=-1;stand_seat={};park_fight_until={};game_fans.clear();
#ifdef OUTLAND_DEV_TOOLS
                    // OUTLAND_DEV_LEAGUE=game|gates|final|riot[:park]: a game at that park about to start (or its gates about to open; or
                    // the final, at that park), or the riot on.
                    if(const char* dev=std::getenv("OUTLAND_DEV_LEAGUE");dev && *dev) {
                        std::string what=dev;
                        int park=-1;
                        if(const auto colon=what.find(':');colon!=std::string::npos) {park=std::atoi(what.c_str()+colon+1);what.resize(colon);}
                        const int today=island_life.clock().day();
                        std::uint64_t seed=session_seed;
                        league.start(today,seed);
                        // The final is at the leader's park: try seasons till it falls at that one.
                        if(what!="game" && what!="gates" && park>=0)
                            for(int i=0;i<500 && league.fixtures().back().home!=park;++i) league.start(today,seed+=2);   // (the seed is made odd)
                        int fixture=what=="game" || what=="gates" ? 0 : static_cast<int>(league.fixtures().size())-1;
                        if((what=="game" || what=="gates") && park>=0) for(int i=0;i<static_cast<int>(league.fixtures().size());++i) if(league.fixtures()[static_cast<std::size_t>(i)].home==park) {fixture=i;break;}
                        league.start(today-league.fixtures()[static_cast<std::size_t>(fixture)].day,seed);
                        const double pitch=league.first_pitch_at(fixture);
                        const double at=what=="riot" ? pitch+league.linescore(fixture).length+2 : what=="gates" ? pitch-game::sports::League::pregame-20 : pitch-(what=="game" ? 8 : 3);
                        island_life.set_clock(game::life::WorldClock{at});
                        const auto& f=league.fixtures()[static_cast<std::size_t>(fixture)];
                        TraceLog(LOG_INFO,"OUTLAND league dev: %s at park %d (%s v %s)",what.c_str(),f.home,game::sports::teams[static_cast<std::size_t>(f.home)].nick,game::sports::teams[static_cast<std::size_t>(f.away)].nick);
                    }
#endif
                    league.update(island_life.clock().minutes);
                    league_saved=league.serialise();
                    {
                        bool depot=false;
                        for(const auto& town:verda_region.settlements()) for(const auto& asset:town.assets) {
                            depot|=asset.model_path.ends_with("civic/truck_depot.glb");
                            haul_world.terminal|=asset.model_path.ends_with("civic/cargo_ship.glb");
                        }
                        if(depot) {
                            const world::roads::RoadGraph graph(verda_region);
                            const auto gate=graph.nearest(world::layout::freight_depot_gate);
                            haul_world.depot=gate.point;
                            // The picket line for a strike: two brothers either side of the gate, on
                            // the verge facing the road (out of a rig's way), hidden till a strike.
                            picket_placed=false;
                            if(game::rules_for(game_mode).civilian_life && gate.edge>=0) {
                                const Vector3 side{gate.direction.z,0,-gate.direction.x};
                                const float off=gate.width*.5F+2.2F;
                                for(int k=0;k<picket_size;++k) {
                                    const float s_=k<2 ? -1.0F : 1.0F,along=(k%2==0 ? -1.6F : 1.6F);
                                    Vector3 at=Vector3Add(Vector3Add(gate.point,Vector3Scale(side,s_*off)),Vector3Scale(gate.direction,along));
                                    const float top=world::terrain::TerrainHeight::sample(at.x,at.z)+2;
                                    at.y=world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region);
                                    picket_spots[static_cast<std::size_t>(k)]=at;
                                    std::string body="character_05";
                                    for(std::uint64_t n=0;n<40;++n)
                                        if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+1801+static_cast<std::uint64_t>(k)*41+n);
                                           d && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                                    // Facing the road (the side of the gate it stands on).
                                    const float yaw=std::atan2(-side.x*s_,-side.z*s_)*RAD2DEG;
                                    npcs.spawn_bot(picket_bot+k,body,at,yaw);
                                    npcs.set_bot_hidden(picket_bot+k,true);
                                    picket_yaws[static_cast<std::size_t>(k)]=yaw;
                                }
                                picket_placed=true;picket_out=false;
                            }
                            haul_world.cargo_quay=graph.nearest(world::layout::cargo_loading).point;
                            if(ranches.cattle_quay().found)
                                haul_world.cattle_quay=graph.nearest(ranches.cattle_quay().frame.at(world::ranches::cattle_quay_chute.x,-3)).point;
                            else haul_world.terminal=false;
                            for(const auto& town:verda_region.settlements()) {
                                if(town.id.starts_with("ranch_") || town.id.starts_with("hamlet_") || town.id.find("bovbazaro")!=std::string::npos) continue;
                                // Verda City's drop: Main Street west of the boulevard (its centre is the highway);
                                // the big towns': Verda Transporto's freight yard off the highway (dev::freight_yards).
                                Vector3 at=town.id=="capital_verda" ? Vector3{-87,0,-42} : town.center;
                                for(const auto& t:verda_region.settlements()) for(const auto& m:t.gameplay_markers)
                                    if(m.id=="freight_yard_"+town.id) at=m.position;
                                haul_world.towns.push_back({town.name,graph.nearest(at).point,-1});
                            }
                            // Freŝa's supermarkets: the drop is in the driveway, backed onto the loading dock.
                            fresa_stores=world::supermarkets::find(verda_region);
                            for(const auto& store:fresa_stores)
                                haul_world.supermarkets.push_back({store.name,store.unload_point(),-1,store.index});
                            for(std::size_t i=0;i<ranches.ranches().size();++i) {
                                const auto& r=ranches.ranches()[i];
                                haul_world.ranches.push_back({std::string(r.spec->name),graph.nearest(world::ranches::load_frame(r.frame).at(world::ranches::chute.x,-3)).point,static_cast<int>(i)});
                            }
                            trucking.set_world(haul_world);   // dispatch sends loads over the radio; a saved load resumes
                            const Vector3 b=world::layout::freight_boss;
                            depot_boss={{b.x,world::terrain::TerrainHeight::sample(b.x,b.z)+.1F,b.z},180,true};
                            std::string body="character_05";   // a man in everyday clothes, whoever the registry offers
                            for(std::uint64_t k=0;k<40;++k)
                                if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+77+k);
                                   d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                            npcs.spawn_bot(depot_boss_bot,body,depot_boss.at,depot_boss.yaw);
                            // Armilejo's clerks, behind each gun shop's counter, facing the door.
                            gun_clerks.clear();
                            for(const auto& town:verda_region.settlements()) for(const auto& asset:town.assets) {
                                if(!asset.model_path.ends_with("civic/gun_shop.glb")) continue;
                                const float a=asset.rotation_y*DEG2RAD;
                                const auto place=[&](float lx,float lz) {
                                    return Vector3{asset.position.x+lx*std::cos(a)+lz*std::sin(a),0,asset.position.z-lx*std::sin(a)+lz*std::cos(a)};
                                };
                                GunClerk clerk;
                                clerk.at=place(-.6F,1.7F);clerk.door=place(0,-5.6F);
                                clerk.at.y=world::physics::WorldCollision::ground_height({clerk.at.x,asset.position.y+1.5F,clerk.at.z},asset.position.y+.5F,verda_region);
                                if(!std::isfinite(clerk.at.y)) clerk.at.y=asset.position.y+.2F;
                                clerk.yaw=asset.rotation_y+180;
                                clerk.shop=asset.position;clerk.shop_turn=a;
                                clerk.bot=gun_clerk_bot+static_cast<int>(gun_clerks.size());
                                if(character_registry.find("character_16")) npcs.spawn_bot(clerk.bot,"character_16",clerk.at,clerk.yaw);
                                gun_clerks.push_back(clerk);
                            }
                            // The harbourmasters, in their kiosks (a local in everyday clothes, each marina its own).
                            harbourmasters.clear();
                            if(verda_region.coastal_layout())
                                for(std::size_t m=0;m<world::marina::marinas.size();++m) {
                                    const auto& site=world::marina::marinas[m];
                                    std::string who="character_05";
                                    for(std::uint64_t k=0;k<40;++k)
                                        if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+900+m*41+k);
                                           d && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {who=d->id;break;}
                                    Harbourmaster h;h.bot=harbourmaster_bot+static_cast<int>(m);
                                    npcs.spawn_bot(h.bot,who,site.keeper(),site.keeper_yaw());
                                    harbourmasters.push_back(h);
                                }
                            // The Horvats at Akvario de Suda Haveno: Ana at the desk, Stefan by the big window,
                            // Nela by the harbour tank (three different locals).
                            aquarium_family={};
                            if(verda_region.coastal_layout()) {
                                std::vector<std::string> taken;
                                for(std::size_t k=0;k<world::aquarium::posts.size();++k) {
                                    std::string who="character_05";
                                    for(std::uint64_t n=0;n<80;++n)
                                        if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+1300+k*53+n);
                                           d && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos &&
                                           std::find(taken.begin(),taken.end(),d->id)==taken.end()) {who=d->id;break;}
                                    taken.push_back(who);
                                    const auto& post=world::aquarium::posts[k];
                                    aquarium_family[k]=aquarium_family_bot+static_cast<int>(k);
                                    npcs.spawn_bot(aquarium_family[k],who,Vector3Add(world::aquarium::to_world(post.at),{0,.06F,0}),world::aquarium::world_yaw(post.heading));
                                }
                            }
                            TraceLog(LOG_INFO,"OUTLAND Verda Transporto boss %s at %.1f %.1f",body.c_str(),depot_boss.at.x,depot_boss.at.z);
                        }
                    }
                    // La Frateco de Kamionistoj: at home at La Ringo on the ring road (Ivo Kovač at the bar's
                    // door, brothers about it and among the rigs), a brother at the depot's diesel lane, and a
                    // trucker outside a pub in every town (the brotherhood is everywhere a load goes).
                    kamionistoj.clear();society={};
                    if(game::rules_for(game_mode).civilian_life) {
                        const auto stand=[&](Vector3 c) -> std::optional<Vector3> {
                            for(float r=0;r<=14;r+=1.5F)
                                for(int k=0;k<(r==0 ? 1 : 10);++k) {
                                    const float a=static_cast<float>(k)*PI/5;
                                    const float x=c.x+std::cos(a)*r,z=c.z+std::sin(a)*r;
                                    const float top=std::max(world::terrain::TerrainHeight::sample(x,z),c.y)+2;
                                    const float y=world::physics::WorldCollision::ground_height({x,top,z},top,verda_region);
                                    if(std::isfinite(y) && !world::physics::WorldCollision::body_blocked({x,y,z},y,verda_region,.6F)) return Vector3{x,y,z};
                                }
                            return std::nullopt;
                        };
                        // Home: La Ringo Okcidento on the ring road. Ivo outside the bar's door, brothers about
                        // the door and down among the rigs in the truck park.
                        const auto& home=world::highways::brotherhood_home();
                        const auto ground=[&](Vector3 p){p.y=world::terrain::TerrainHeight::sample(p.x,p.z);return p;};
                        const Vector3 door=home.front_door(0),step=home.front_door(1);
                        const float facing=std::atan2(step.x-door.x,step.z-door.z)*RAD2DEG;
                        if(const auto at=stand(ground(home.front_door(2.4F,-2.2F))))
                            kamionistoj.push_back({*at,facing,"La Ringo",true});
                        for(const auto& [out,side]:std::initializer_list<std::pair<float,float>>{{3.2F,3.6F},{5.0F,4.8F}})
                            if(const auto at=stand(ground(home.front_door(out,side)))) kamionistoj.push_back({*at,facing+150,"La Ringo"});
                        // (In front of empty bays, out in the aisle, looking over the rigs.)
                        for(const int bay:{2,9,16}) {
                            const Vector3 b=home.bay(bay);
                            const float a=home.bay_yaw()*DEG2RAD;
                            if(const auto at=stand(ground({b.x+std::sin(a)*5.5F,0,b.z+std::cos(a)*5.5F})))
                                kamionistoj.push_back({*at,home.bay_yaw()+180,"La Ringo"});
                        }
                        // A brother still at the company's diesel lane in Verda Transporto's yard.
                        const Vector3 lane=world::layout::depot_diesel;
                        if(const auto at=stand({lane.x,world::terrain::TerrainHeight::sample(lane.x,lane.z),lane.z+9}))
                            kamionistoj.push_back({*at,0,"Verda Transporto's yard"});
                        std::vector<int> towns_done;
                        // A pub where the town has one, else its shop.
                        std::vector<const game::life::Place*> spots;
                        for(const auto kind:{game::life::PlaceKind::Pub,game::life::PlaceKind::Shop})
                            for(const auto& place:island_life.places()) if(place.kind==kind) spots.push_back(&place);
                        for(const auto* spot:spots) {
                            const auto& place=*spot;
                            if(place.settlement<0 || static_cast<std::size_t>(place.settlement)>=verda_region.settlements().size()) continue;
                            if(std::find(towns_done.begin(),towns_done.end(),place.settlement)!=towns_done.end()) continue;
                            const auto& town=verda_region.settlements()[static_cast<std::size_t>(place.settlement)];
                            if(town.id.starts_with("ranch_")) continue;
                            Vector3 out=Vector3Subtract(place.door,place.interior);out.y=0;
                            out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,1};
                            const Vector3 side{-out.z,0,out.x};
                            if(const auto at=stand(Vector3Add(Vector3Add(place.door,Vector3Scale(out,2.2F)),Vector3Scale(side,2.0F)))) {
                                kamionistoj.push_back({*at,std::atan2(out.x,out.z)*RAD2DEG,town.name.empty() ? town.id : town.name});
                                towns_done.push_back(place.settlement);
                            }
                        }
                        for(std::size_t i=0;i<kamionistoj.size();++i) {
                            std::string body="character_05";
                            for(std::uint64_t n=0;n<40;++n)
                                if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,session_seed+1201+i*37+n);
                                   d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
                            npcs.spawn_bot(kamionisto_bot+static_cast<int>(i),body,kamionistoj[i].at,kamionistoj[i].yaw);
                        }
                        TraceLog(LOG_INFO,"OUTLAND truckers' brotherhood: %d Kamionistoj (Ivo Kovach at %.0f %.0f)",static_cast<int>(kamionistoj.size()),
                                 kamionistoj.empty() ? 0.0F : kamionistoj.front().at.x,kamionistoj.empty() ? 0.0F : kamionistoj.front().at.z);
                    }
                    // The training: the range in the basement of Verda City's headquarters (world::policio).
                    // The firing line in the booths, downrange along the lanes to the backstop.
                    police_camp=game::career::TrainingCamp{};
                    {
                        namespace po=world::policio;
                        const Vector3 stand=po::hq_point(po::range_stand.x,po::level(-1),po::range_stand.y);
                        const Vector3 down=Vector3Subtract(po::hq_point(1,0,0),po::hq_point(0,0,0));
                        const float yaw=std::atan2(down.x,down.z)*RAD2DEG,floor=stand.y;
                        bool hq_here=false;
                        for(const auto& town:verda_region.settlements())
                            for(const auto& asset:town.assets) if(asset.model_path==po::hq_model) {hq_here=true;break;}
                        if(hq_here) {
                            police_camp.place(stand,yaw,[floor](float,float){return floor;});
                            TraceLog(LOG_INFO,"OUTLAND police range in HQ's basement at %.1f %.1f %.1f facing %.0f",stand.x,stand.y,stand.z,yaw);
                        }
                        if(career.on_duty() && career.police_stage()>=game::career::PoliceStage::Graduated) police_camp.restore(true);
                    }
                    // Who runs Verda: each crew's town (its county's gang to begin with) and each ranch.
                    territory.clear();island_ruled=false;gang_news.clear();gang_news_time=0;smuggling_docks.clear();
                    gang_logos.prepare();
                    for(std::size_t c=0;c<mafio.crews().size();++c) {
                        const auto& crew=mafio.crews()[c];
                        if(crew.settlement<0 || static_cast<std::size_t>(crew.settlement)>=verda_region.settlements().size()) continue;
                        const auto& town=verda_region.settlements()[static_cast<std::size_t>(crew.settlement)];
                        if(territory.turf_at(town.center)>=0) continue;   // one turf a town
                        territory.add_town(town.id,town.name,town.center,town.id=="capital_verda" ? 320.0F : 190.0F,crew.gang,static_cast<int>(c));
                    }
                    for(std::size_t r=0;r<ranches.ranches().size() && r<static_cast<std::size_t>(game::mafia::family_count);++r) {
                        const auto& ranch=ranches.ranches()[r];
                        if(!ranch.spec) continue;
                        territory.add_ranch(std::string(ranch.spec->id),std::string(ranch.spec->name),ranch.frame.at(0,110),150,static_cast<int>(r),
                            std::string(ranch.spec->family),game::mafia::gang_of_zone(ranch.spec->county),session_seed);
                    }
                    // Contraband comes ashore at the smugglers' jetties, and at Porto Luma's fishers'
                    // jetty after dark: the load waits at the foot of each, where the track or the
                    // quay meets it (the jetty's land end is its model's -Z).
                    for(const auto& town:verda_region.settlements())
                        for(const auto& a:town.assets) {
#ifdef OUTLAND_FORA_HAVENO
                            if(town.id==world::fora_haveno::id) continue;   // (no gang's cargo there)
#endif
                            if(!a.model_path.ends_with("smugglers_jetty.glb") && !a.model_path.ends_with("fishers_jetty.glb")) continue;
                            const float r=a.rotation_y*DEG2RAD;
#ifdef OUTLAND_REPAIRS
                            const float inland=a.model_path=="assets/repairs/fishers_jetty.glb" ? 18.7F : 25.F;
                            const Vector3 foot{a.position.x-std::sin(r)*inland,0,a.position.z-std::cos(r)*inland};
#else
                            const Vector3 foot{a.position.x-std::sin(r)*25,0,a.position.z-std::cos(r)*25};
#endif
                            smuggling_docks.push_back({town.name+" jetty",{foot.x,world::terrain::TerrainHeight::sample(foot.x,foot.z),foot.z}});
                        }
                    diesel_lanes.clear();
                    for(const auto& town:verda_region.settlements())
                        for(const auto& a:town.assets) if(a.model_path.ends_with("diesel_island.glb")) diesel_lanes.push_back(a.position);
                    if(smuggling_docks.empty())
                        for(const auto& place:island_life.places())
                            if(place.kind==game::life::PlaceKind::Dock && static_cast<std::size_t>(place.settlement)<verda_region.settlements().size())
                                smuggling_docks.push_back({verda_region.settlements()[static_cast<std::size_t>(place.settlement)].name+" docks",place.door});
                    territory_path=game::inventory::LootSave::profile_path(map_path,game_mode)+".territory";
                    {   // (the profile folder may not exist yet on a fresh island: a failed write retried every frame stalls a browser)
                        std::error_code made;
                        std::filesystem::create_directories(std::filesystem::path(territory_path).parent_path(),made);
                    }
                    bool territory_loaded=false;
                    if(FileExists(territory_path.c_str())) if(char* text=LoadFileText(territory_path.c_str())) {
                        territory_loaded=territory.parse(text);
                        if(!territory_loaded) TraceLog(LOG_WARNING,"Territory: unreadable %s",territory_path.c_str());
                        UnloadFileText(text);
                    }
                    // Crews wear the colours of whoever holds their town now; the ones the Policio
                    // broke up are gone.
                    retired_bots.clear();
                    for(const auto& t:territory.turfs()) if(t.crew>=0 && t.ranch<0) {
                        mafio.set_crew_gang(t.crew,t.owner);
                        if(t.cleared) {
                            mafio.disband(t.crew);
                            for(const int id:mafio.crews()[static_cast<std::size_t>(t.crew)].members) {br_bots.retire(id);retired_bots.push_back(id);}
                        }
                    }
                    if(!territory_loaded) {
                        // Every hideout starts with its gang's tag beside the door.
                        for(const auto& crew:mafio.crews()) {
                            Vector3 out=Vector3Subtract(crew.door,crew.interior);out.y=0;
                            if(Vector3Length(out)<.1F) continue;
                            out=Vector3Normalize(out);
                            const Vector3 side{-out.z,0,out.x};
                            for(const float along:{1.9F,-1.9F,3.2F}) {
                                const Vector3 from=Vector3Add(Vector3Add(crew.door,Vector3Scale(out,1.2F)),Vector3Add(Vector3Scale(side,along),{0,1.7F,0}));
                                const auto wall=combat_world.trace_segment(from,Vector3Subtract(from,Vector3Scale(out,4.5F)),false,false,false);
                                if((wall.kind==game::combat::HitKind::Building || wall.kind==game::combat::HitKind::Structure) && std::abs(wall.normal.y)<.4F) {
                                    // The paint faces the street, whichever way the wall's face was wound.
                                    const Vector3 face=Vector3DotProduct(wall.normal,Vector3Subtract(from,wall.position))<0 ? Vector3Negate(wall.normal) : wall.normal;
                                    territory.tag(wall.position,face,crew.gang);break;
                                }
                            }
                        }
                    }
                    // The Green Hand's mural goes up once the city's walls can be traced (retried
                    // every couple of seconds until then).
                    green_hand_mural={};mural_attempts=0;mural_wait=0;banner_key.clear();sign_renderer.set_banners({});
                    gang_logos.prepare_mural(sign_renderer.verda_mano_texture(),sign_renderer.font());
                    TraceLog(LOG_INFO,"OUTLAND territory: %d turfs, %d tags, %d docks%s",static_cast<int>(territory.turfs().size()),
                             static_cast<int>(territory.tags().size()),static_cast<int>(smuggling_docks.size()),territory_loaded ? " (saved)" : "");
                    territory_saved=territory_loaded ? territory.serialise() : std::string();   // a fresh island is saved at once
                    // Where the endgame stood: the siege, the landing, the towns already freed.
                    endgame_path=game::inventory::LootSave::profile_path(map_path,game_mode)+".endgame";
                    endgame_saved.clear();
                    if(endgame.ready() && FileExists(endgame_path.c_str())) if(char* text=LoadFileText(endgame_path.c_str())) {
                        if(endgame.parse(text,br_bots)) endgame_saved=endgame.serialise();
                        else TraceLog(LOG_WARNING,"Endgame: unreadable %s",endgame_path.c_str());
                        UnloadFileText(text);
                    }
                    // The Verda Mano GT waits outside the Verda City hideout (one on the island), in the
                    // street at the kerb, lined up with it - not on the sidewalk by the door.
                    if(const auto* home=mafio.casino()) {
                        Vector3 out=Vector3Subtract(home->door,home->interior);out.y=0;
                        if(Vector3Length(out)>.1F) {
                            out=Vector3Normalize(out);
                            const Vector3 along{out.z,0,-out.x};
                            const Vector3 kerb=Vector3Add(home->door,Vector3Scale(out,7.0F));
                            std::string gt;Vector3 gt_at{};
                            for(const auto& v:vehicles.vehicles())
                                if(const auto* a=vehicles.asset(verda_region,v.id);a && a->vehicle.definition==game::mafia::green_hand_car) {gt=v.id;gt_at=v.position;}
                            // Older saves parked it on the sidewalk right at the door: move it out to the street.
                            const Vector3 rel=Vector3Subtract(gt_at,home->door);
                            const bool misparked=!gt.empty() && Vector3Length(rel)<25 && Vector3DotProduct(rel,out)<5.0F;
                            if(gt.empty() || misparked) {
                                bool done=false;
                                for(const float k:{0.0F,6.0F,-6.0F,12.0F,-12.0F,18.0F,-18.0F}) {
                                    const Vector3 at=floor_at(Vector3Add(kerb,Vector3Scale(along,k)));
                                    bool clear=true;
                                    for(const auto& v:vehicles.vehicles()) if(v.id!=gt && Vector3Distance(v.position,at)<4.5F) clear=false;
                                    if(!clear) continue;
                                    const float yaw=facing(at,Vector3Add(at,along));
                                    if(misparked) done=vehicles.place(verda_region,gt,at,yaw);
                                    else done=vehicles.spawn(verda_region,at,yaw,game::mafia::green_hand_car);
                                    if(done) {vehicle_dirty=true;TraceLog(LOG_INFO,"OUTLAND Verda Mano GT at the kerb outside %s (%.1f %.1f)",home->town.c_str(),at.x,at.z);break;}
                                }
                                if(!done) TraceLog(LOG_WARNING,"OUTLAND Verda Mano GT: no room outside %s",home->town.c_str());
                            }
                        }
                    }
                    island_ruled=player_gang()>=0 && territory.rules_island(player_gang());
                    // A serving officer whose Interceptor went missing gets another at HQ's garage.
                    if(career.serving() && chief.placed && career.state().patrol_car.rfind("creator_vehicle_",0)==0 && vehicles.find(career.state().patrol_car)<0) {
                        std::vector<std::string> before;for(const auto& v:vehicles.vehicles()) before.push_back(v.id);
                        if(vehicles.spawn(verda_region,world::policio::interceptor_at(),world::policio::interceptor_yaw,"interceptor"))
                            for(const auto& v:vehicles.vehicles()) if(std::find(before.begin(),before.end(),v.id)==before.end()) {
                                career.issue_car(v.id);vehicle_dirty=true;
                                TraceLog(LOG_INFO,"OUTLAND Interceptor %s at %.1f %.1f",v.id.c_str(),v.position.x,v.position.z);break;
                            }
                    }
                    services.assign_player_car(career.on_duty() ? career.state().patrol_car : std::string());
                    // Back from the dead: out of the hospital's front door.
                    penthouse.locate(verda_region);was_in_penthouse=false;
#ifdef OUTLAND_BANKA
                    city_bank.locate(verda_region);
#endif
#ifdef OUTLAND_STELA
                    stela_lift.close();
#endif
                    // Dead in Explore: an ambulance took them to the nearest clinic or the hospital,
                    // and they come round there, patched up, by its front door.
                    if(respawn_at_hospital)
                        if(const auto* site=services.nearest_medical(death_at)) {
                            const auto door=site->door;
                            player.position={door.x,world::physics::WorldCollision::ground_height({door.x,door.y+1.2F,door.z},door.y+1.2F,verda_region)+1,door.z};
                            interaction_message="You wake up at "+site->name+(site->hospital ? "" : " - the ambulance brought you in");interaction_remaining=5;
                        }
                }
                // The campaign: where this slot is in the story. A fresh slot starts on the quay at
                // Fora Haveno, just out of the sea, with the towboat's skipper; a slot already
                // under way carries on where it was saved (or at a clinic's door, after dying).
                story=game::campaign::Story{};campaign={};uncle_ron={};skipper={};keeper={};long_road={};road_wait=0;road_graph.reset();ron_home=lodging_home=-1;autosave_wait=autosave_every;autosave_note=0;
                campaign_path.clear();   // (the clothes they came in: set once the slot is read, below)
                const auto new_life=std::exchange(newcomer,std::nullopt);
                wardrobe_catalogue.build(character_registry);
                if(game_mode==game::GameMode::Explore && !lan_match) {
                    const std::string loot=game::inventory::LootSave::profile_path(map_path,game_mode);
                    campaign_path=loot+".campaign";
                    bool known=false;
                    if(FileExists(campaign_path.c_str())) if(char* text=LoadFileText(campaign_path.c_str())) {known=game::campaign::parse(text,campaign);UnloadFileText(text);}
                    if(std::exchange(fleet_reloaded,false)) {campaign.loan_car.clear();campaign.ron_truck.clear();}   // (another car may have the number by now)
                    if(!known) {campaign={};if(FileExists(loot.c_str()) || FileExists(career_path.c_str())) {campaign.stage=game::campaign::Stage::Free;campaign.room=campaign.met_ron=true;}}   // a save from before the story
#ifdef OUTLAND_DEV_TOOLS
                    // (skip: with the room at Ron's taken.)
                    // OUTLAND_DEV_STORY=wreck|skip: start on the quay, or in free play.
                    if(const char* want=std::getenv("OUTLAND_DEV_STORY")) {
                        const std::string w=want;
                        campaign.stage=w=="wreck" ? game::campaign::Stage::Arrival : game::campaign::Stage::Free;
                        if(campaign.stage==game::campaign::Stage::Free) campaign.room=campaign.met_ron=true;
                    }
#endif
                    if(!known && new_life) {campaign.name=new_life->name;campaign.look=new_life->look;}
                    wardrobe_catalogue.build(character_registry,campaign.look);
                    story.start(campaign.stage);
                    story.set_player(game::campaign::given_name(campaign.name));
                    story.set_guest(campaign.room,campaign.lodging);
#ifdef OUTLAND_RESCUE
                    if(!known && new_life) {
                        game::rescue::resume(opening_film.clock,story);
                        film_cover=story.line() ? 4.5F : 0;
                    } else film_cover=0;
                    opening_film.release();
#endif
                    // Just out of the sea, or back from the menu: the gun stays in the bag until it is drawn.
                    weapons.holster();
                    phone=game::campaign::Phone{};phone.set_done(campaign.calls);
                    {
                        std::vector<std::string> chapter_goals;
                        for(const auto& id:campaign.goals) if(!game::campaign::Life::is_life_id(id)) chapter_goals.push_back(id);
                        chapters=game::campaign::Chapters{};chapters.restore(chapter_goals);
                        life_ledger=game::campaign::Life{};life_ledger.restore(campaign.goals);
                    }
                    street.set_done(campaign.street);
                    if(opening.house) long_road.restore(campaign.road,campaign.road_boxes);
#ifdef OUTLAND_DEV_TOOLS
                    // OUTLAND_DEV_CHAPTERS=N: chapters before N closed; N+ : and N's goals met (it closes at once).
                    if(const char* want=std::getenv("OUTLAND_DEV_CHAPTERS");want && *want) {
                        const int upto=std::clamp(std::atoi(want),1,game::campaign::Chapters::count);
                        const bool close=std::string(want).find('+')!=std::string::npos;
                        std::vector<std::string> done;
                        game::campaign::Progress road;road.road=game::campaign::Road::Trucker;
                        for(int k=1;k<=upto;++k) {
                            if(k==upto && !close) break;
                            for(const auto& g:chapters.chapter(k,road).goals) done.push_back(g.id);
                            if(k<upto) done.push_back("ch"+std::to_string(k));
                        }
                        chapters.restore(done);
                    }
#endif
                    chapter_wait=2;chapter_banner=0;goal_toast_time=0;chapter_show=story.stage()==game::campaign::Stage::Free ? 6.0F : 0.0F;chapter_full=false;
#ifdef OUTLAND_DEV_TOOLS
                    if(const char* soon=std::getenv("OUTLAND_DEV_PHONE"); soon && *soon=='1') phone.ring_in(5);   // dev: a call within seconds
#endif
                    // Ron's house: the first house in Okcidenta Verda on the list (not for sale - it's his).
                    for(std::size_t i=0;i<homes_for_sale.size();++i) if(homes_for_sale[i].house) {ron_home=static_cast<int>(i);break;}
                    if(ron_home>=0) {auto& home=homes_for_sale[static_cast<std::size_t>(ron_home)];home.name="Ron's house";home.price=0;}
#ifdef OUTLAND_FORA_HAVENO
                    // The skipper's empty house (nobody's listing either).
                    homes_for_sale.push_back(game::fora_haveno::lodging());
                    lodging_home=static_cast<int>(homes_for_sale.size())-1;
#endif
                    furnish_island();
                    // The Green Hand's flat for a recruit: the nearest Main Street building to the Green Hand's bar
                    // that is nobody's shop, pub or listing.
                    dario_flat=-1;
                    if(const auto* bar=mafio.casino();bar && bar->gang==0) {
                        const world::WorldAsset* best=nullptr;float nearest=150;
                        for(const auto& town:verda_region.settlements()) for(const auto& asset:town.assets) {
                            if(asset.model_path.find("/city/main_street/")==std::string::npos || asset.purpose!=world::BuildingPurpose::Auto || asset.id==bar->building) continue;
                            const float d=std::hypot(asset.position.x-bar->door.x,asset.position.z-bar->door.z);
                            if(d<12 || d>=nearest) continue;
                            bool listed=false;
                            for(const auto& home:homes_for_sale) listed|=home.building==asset.id;
                            bool used=false;
                            for(const auto& place:island_life.places())
                                used|=place.building_id==asset.id && place.kind!=game::life::PlaceKind::Home;
                            if(!listed && !used) {best=&asset;nearest=d;}
                        }
                        if(best) {
                            game::economy::Listing flat;
                            flat.building=best->id;flat.id="home_"+best->id;flat.name="Green Hand flat";
                            flat.centre=best->position;flat.yaw=best->rotation_y;flat.size=best->size;flat.house=false;flat.price=0;
                            flat.board=flat.centre;
                            homes_for_sale.push_back(flat);
                            dario_flat=static_cast<int>(homes_for_sale.size())-1;
                            const auto freed=game::economy::vacate(verda_region,{flat});
                            vacated_homes.insert(vacated_homes.end(),freed.begin(),freed.end());
                            // A member already: the keys are theirs.
                            if(career.in_gang(0)) own_dario_flat();
                            else if(game::economy::owns(loot_session.economy(),flat)) furnish_island();
                        }
                    }
                    place_story(explicit_spawn,respawn_at_hospital);
                    if(!known && new_life) save_campaign(false);   // who they are, from the first step
                }
                respawn_at_hospital=false;
                mode_session.start(game_mode,static_cast<int>(br_bots.bots().size()),home_screen.bot_level());
                if(lan_match) mode_session.add_participants(std::max(0,static_cast<int>(lan.roster().players.size())-1));
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_ZONE=<metres>: start the Battle Royale circle smaller, to see its wall up close.
                if(const char* zone=std::getenv("OUTLAND_DEV_ZONE")) mode_session.circle.start_radius=std::max(30.0F,static_cast<float>(std::atof(zone)));
#endif
                // Where each circle will close: random, inside the last, centred on land.
                if(game_mode==game::GameMode::BattleRoyale)
                    mode_session.plan_circles(session_seed,[](float x,float z){
                        return world::terrain::TerrainHeight::sample(x,z)>world::layout::sea_level+4;});
                // The supply drops (offline: a LAN match would have to agree on every crate), the
                // medals and the record.
                supply_drops.clear();drop_banner=0;br_tally={};br_report={};br_reported=false;medal_calls.clear();
                br_bots_started=br_bots.alive_bots();crate_roll=static_cast<int>(session_seed%4);
                if(game_mode==game::GameMode::BattleRoyale) {
                    if(!lan_match) supply_drops.start(session_seed^0xc4a7e5ULL,
                        [](float x,float z){return world::terrain::TerrainHeight::sample(x,z)>world::layout::sea_level+4;},
                        [&](float x,float z){const float top=world::terrain::TerrainHeight::sample(x,z)+60;
                                             return world::physics::WorldCollision::ground_height({x,top,z},top,verda_region);});
#ifdef OUTLAND_DEV_TOOLS
                    // OUTLAND_DEV_SUPPLY=1: a supply drop on its way at once, near where the player starts.
                    if(const char* want=std::getenv("OUTLAND_DEV_SUPPLY");want && *want=='1' && !lan_match) dev_supply_pending=true;
#endif
                    load_royale();
                    br_level_at_start=br_record.level();br_drive_metres=0;br_challenge_lines.clear();br_unlock_lines.clear();
                }
                player_health.reset();
                health_seen=player_health.current();hurt_directional=false;pending_kills.clear();
                combat_feedback.reset();
                grenades.reset(game_mode==game::GameMode::DevLab ? 99 : 0); // elsewhere the bag holds them
                sight_mounts.clear();sight_seen.fill(0);
                recoil_pitch = recoil_yaw = recoil_debt = recoil_settle = 0.0F;
                trigger_ready = false;
                inventory_open = false;
                interaction_remaining = 0;
                // On foot in a LAN match, everyone starts a few steps apart rather than inside each other.
                if(lan_match && lan.slot()>0 && !dropping) {
                    const float angle=static_cast<float>(lan.slot())*.785F;
                    const float x=player.position.x+std::cos(angle)*2.5F,z=player.position.z+std::sin(angle)*2.5F,top=player.position.y+.2F;
                    const Vector3 feet{x,world::physics::WorldCollision::ground_height({x,top,z},top,verda_region),z};
                    if(std::isfinite(feet.y) && std::abs(feet.y-(player.position.y-1))<1.5F &&
                       !world::physics::WorldCollision::body_blocked(feet,feet.y,verda_region,.4F)) player.position=Vector3Add(feet,{0,1,0});
                }
#ifdef OUTLAND_DEV_TOOLS
                if(game_mode==game::GameMode::DevLab) {
                    dev_lab.begin_builder();
                    creator_controller.state().flying=true;creator_controller.state().noclip=true;creator_controller.state().grid_step=1;
                    creator_touch_ui.show_all_assets();creator_touch_ui.set_inventory_open(touch_ui);   // a PC starts in the world (E opens the assets)
                    creator_controller.clear_selection();
                }
#endif
                input_system.update(screen_width, screen_height, true, true);
            }

            continue;
        }

