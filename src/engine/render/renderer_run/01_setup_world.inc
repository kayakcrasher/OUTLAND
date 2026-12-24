// Renderer::run(), part 01_setup_world: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
    // The ballparks' tree lines (planted on every island; a map saved with them keeps its own).
    if(const int planted=verda_region.plant_ballpark_trees();planted>0) {
        world::physics::WorldCollision::invalidate_index();
        TraceLog(LOG_INFO,"OUTLAND ballparks: %d trees planted round the outfields",planted);
    }
    // The land is drawn a little lower under the roads, so it never shows through them.
    world::terrain::TerrainChunk::pave(verda_region);
#ifdef OUTLAND_DEV_TOOLS
    creator::CreatorSession creator_session(map_path);
    {
        // A source checkout (the game run from it or from its build folder): F6 publishes into it.
        namespace fs=std::filesystem;
        std::error_code error;
        for(fs::path at:{fs::current_path(error),fs::path(GetApplicationDirectory())}) {
            for(int up=0;up<4 && !at.empty();++up,at=at.parent_path()) {
                if(fs::exists(at/"CMakeLists.txt",error) && fs::exists(at/"maps/verda_world.map",error) && fs::exists(at/"src/creator",error)) {
                    creator_session.set_publish_path((at/"maps/verda_world.map").string());
                    TraceLog(LOG_INFO,"Builder: F6 publishes to %s",creator_session.publish_path().c_str());
                    break;
                }
                if(at==at.parent_path()) break;
            }
            if(!creator_session.publish_path().empty()) break;
        }
        // F6 also writes the map edits (docs/map-edits.md): in a checkout, added to the project's
        // maps/verda_edits.txt; otherwise every edit since the shipped world, in verda_edits.txt
        // next to the game (OUTLAND-Dev on Windows), to send in.
        if(!creator_session.publish_path().empty()) {
            const fs::path published(creator_session.publish_path());
            creator_session.set_edits(published.string(),(published.parent_path()/"verda_edits.txt").string(),true);
        } else {
            for(const fs::path shipped:{fs::path("maps/verda_world.map"),fs::path(GetApplicationDirectory())/"maps/verda_world.map"})
                if(fs::is_regular_file(shipped,error)) {
                    creator_session.set_edits(shipped.string(),(fs::path(GetApplicationDirectory())/"verda_edits.txt").string(),false);
                    break;
                }
        }
        if(!creator_session.edits_path().empty()) TraceLog(LOG_INFO,"Builder: F6 writes map edits to %s",creator_session.edits_path().c_str());
    }
#endif
    const std::string character_manifest = "assets/verda/characters/character_manifest.tsv";
    const std::string character_root = FileExists((std::string(GetApplicationDirectory()) + character_manifest).c_str())
        ? GetApplicationDirectory() : ".";
    characters::CharacterRegistry character_registry;
    std::string character_error;
    if (!character_registry.load(character_root + "/" + character_manifest, character_error)) {
        TraceLog(LOG_ERROR, "%s", character_error.c_str());
        return;
    }
    characters::CharacterRenderer character_renderer(character_registry, character_root);
#ifdef OUTLAND_RESCUE
    game::rescue::Scene opening_film;
    float film_cover=0;   // seconds of black after the film, while the town loads round the player
#endif
    game::inventory::ItemRegistry item_registry;
    std::string item_error;
    const std::string item_root=character_root+"/assets/verda/survival/gameplay/";
    if(!item_registry.load(item_root+"items.tsv",item_root+"loot_tables.tsv",item_error)){
        TraceLog(LOG_ERROR,"Item registry: %s",item_error.c_str());return;
    }
    game::inventory::LootSession loot_session(item_registry);
    // In a LAN match the others see what the player takes and drops.
    loot_session.taken=[&](const std::string& pickup,int remaining) {
        if(lan_match && lan.in_match()) lan.send(net::Msg::Taken,net::Taken{pickup,static_cast<std::uint16_t>(std::max(0,remaining))});
    };
    loot_session.dropped=[&](const game::inventory::WorldPickup& pickup) {
        if(lan_match && lan.in_match())
            lan.send(net::Msg::Dropped,net::Dropped{pickup.id,pickup.item,static_cast<std::uint16_t>(std::max(0,pickup.quantity)),
                                                     static_cast<std::uint16_t>(std::max(0,pickup.loaded_rounds)),pickup.position});
    };
    game::inventory::LootUI loot_ui(character_root);
    characters::NpcSystem npcs;
    game::ai::BattleRoyaleBots br_bots;
    game::ai::BotDrivers bot_drivers; // Battle Royale bots on the road
    std::vector<int> bots_looted;      // fallen bots whose gear already lies on the ground
    // The Battle Royale drop (game::aircraft): the helicopters' lines (one each, all different
    // directions), the one the player rides, the player's jump and the bots' jumps. `drop_clock`
    // runs from the start of the match; while `dropping` the player rides, falls or glides instead
    // of walking.
    std::vector<game::aircraft::FlightPath> drop_fleet{game::aircraft::FlightPath{}};
    int drop_ride=0;
    constexpr int royale_bots=99;          // 100 players with you
    constexpr float switch_window=30.0F;   // seconds to change helicopter after the start
    game::aircraft::Skydiver skydiver;
    std::vector<game::aircraft::BotJump> bot_jumps;
    std::vector<char> bot_landed;
    float drop_clock=0;
    std::uint64_t drop_seed=1;
    Vector3 drop_camera{};
    int zone_seen_phase=-1;bool zone_seen_shrinking=false;float circle_banner_time=0;std::string circle_banner;
    // Battle Royale's supply drops (offline matches), the medals called out as the player's kills
    // come, and the record across matches (game::royale).
    game::royale::SupplyDrops supply_drops;
    bool dev_supply_pending=false;   // OUTLAND_DEV_SUPPLY: one crate near the player, now
    float drop_banner=0;
    game::royale::MatchTally br_tally;
    game::royale::Record br_record;
    game::royale::MatchReport br_report;
    std::string br_record_path;
    bool br_reported=false;
    int br_bots_started=0,crate_roll=0;
    struct MedalCall {std::string name;int xp;float time;};
    std::vector<MedalCall> medal_calls;
    // Battle Royale progression: the day's challenges and the locker (game::royale::Progression).
    game::royale::Progression br_progress;
    std::string br_progress_path;
    int br_level_at_start=1;
    float br_drive_metres=0;
    std::vector<std::string> br_challenge_lines,br_unlock_lines;
    bool royale_loaded=false;          // the record and progress read for the home screen
    bool locker_open=false;
    // The player's own parachute (a copy of the model, its green panels in the locker's colour).
    Model player_chute{};
    bool player_chute_loaded=false;
    std::string player_chute_colour;
    std::vector<unsigned char> player_chute_colours;   // the model's own vertex colours
    bool drop_camera_ready=false;
    bool dropping=false, drop_flying=false, drop_drivers_pending=false;
    // Explore: La Mafio, a Krimulo crew in every town (bots in br_bots), and the Green Hand's
    // poker table in Verda City.
    game::mafia::Mafio mafio;
    // Explore: the player's life in a gang or on the police (respect, jobs, calls), saved beside
    // their loot profile. A join at a hideout or a station takes a second USE within a few seconds.
    game::career::Career career;
    game::career::Backup backup;     // an officer's radio call: two officers in a squad car
    game::career::Crew player_crew;  // the player's own: up to four gang recruits, or a partner on the force
    bool riding_now=false;           // in the passenger seat while the crew drives
    int bus_ride=-1;                 // the bus the player rides (game::transit::BusLine), -1 on foot
    game::transit::levita::Ride train_ride;   // aboard La Levita (world::north)
#ifdef OUTLAND_TOWBOAT
    // La trenŝipo (docs/towboat.md): on a rescue; the boat last under the player's hand, whether they
    // are well off the land, and whether her berth stands empty.
    game::towboat::Towboat towboat;
    std::string towboat_boat;
    bool towboat_offshore=false,towboat_away=false,towboat_called=false,towboat_mine=false;
    float towboat_look=0,towboat_fade=0;
#endif
    // The street under the line (read once the island is laid out).
    const auto levita_street=[]{static const float street=world::terrain::TerrainHeight::sample(0,0);return street;};
    characters::AnimationController bus_rider_pose;   // the people sitting on the buses
    // La Ringo's staff and diners, one bar and grill a rest area (game::life::Roadhouse): run only
    // while you are near, from the hour you get there.
    std::vector<game::life::Roadhouse> roadhouses;
    std::vector<bool> roadhouse_open;
    std::vector<std::vector<characters::AnimationController>> roadhouse_gaits;
    characters::AnimationController roadhouse_sit_pose;
    characters::AnimationController fresa_cashier_pose;   // Freŝa's cashier at the first till
    characters::AnimationController train_rider_pose; // and on La Levita's platforms and trains
    // Ŝtata Malliberejo, the state prison (world::layout::prison_*): a point in its frame (x across,
    // z from the gate (-) to the back), on the ground; and the time an inmate gets out (-1: free).
    const auto prison_at=[](float x,float z) {
        const Vector3 c=world::layout::prison_center;
        const float a=world::layout::prison_yaw*DEG2RAD;
        const Vector3 p{c.x+x*std::cos(a)+z*std::sin(a),0,c.z-x*std::sin(a)+z*std::cos(a)};
        return Vector3{p.x,world::terrain::TerrainHeight::sample(p.x,p.z)+.15F,p.z};
    };
    const auto inside_prison=[](Vector3 p) {
        return world::prison::inside(world::prison::to_local(world::layout::prison_center,world::layout::prison_yaw,p));
    };
    const Vector3 prison_intake=prison_at(world::prison::intake.x,world::prison::intake.y);   // outside the gate: where officers hand prisoners over
    double prison_until=-1;
    game::law::PrisonYard prison_yard;   // its guards and inmates
    game::law::JailTerms jail_terms;     // ...and how long the island's people booked in there stay (one game week)
