// Renderer::run(), part 04_setup_vehicles: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
    // Over the parking garage a car rides its decks and ramps: the highest floor of it within a
    // metre above the wheels (WorldCollision::ground_height); everywhere else, the terrain.
    garage_here=world::garage::find(verda_region,garage_site);
    tower_here=world::tower::find(verda_region,tower_site);
#ifdef OUTLAND_REPAIRS
    const auto strando_pier=world::repairs::install(verda_region);
#endif
    vehicles.bind_surface([&](Vector3 p,float from) {
#ifdef OUTLAND_REPAIRS
        if (const float deck=strando_pier.surface(p,from);std::isfinite(deck)) return deck;
#endif
        // A boat ramp's slipway (world::boat_ramps): its concrete, down into the sea.
        if(verda_region.coastal_layout())
            for(const auto& r:world::boat_ramps::ramps)
                if(r.on(p,.3F)) return std::max(r.surface(r.to_local(p).z),world::terrain::TerrainHeight::sample(p.x,p.z));
#ifdef OUTLAND_AIRTIME
        // (Up in the air it can come down on a roof.)
        if(!garage_here || !garage_site.over(p,1.5F)) return world::physics::WorldCollision::rooftop(p,from,verda_region);
#else
        if(!garage_here || !garage_site.over(p,1.5F)) return std::numeric_limits<float>::quiet_NaN();
#endif
        return world::physics::WorldCollision::ground_height({p.x,from,p.z},from,verda_region,1.0F);
    });
    // Off the roads and paved ground (the towns' and yards' level pads count as paved): rough.
    {
        auto offroad_graph=std::make_shared<std::unique_ptr<world::roads::RoadGraph>>();
        auto offroad_roads=std::make_shared<std::size_t>(0);
        vehicles.bind_offroad([&,offroad_graph,offroad_roads](Vector3 p) {
            if(game_mode!=game::GameMode::Explore) return 0.0F;
            std::size_t roads=0;
            for(const auto& town:verda_region.settlements()) roads+=town.roads.size();
            if(!*offroad_graph || roads!=*offroad_roads) {*offroad_graph=std::make_unique<world::roads::RoadGraph>(verda_region);*offroad_roads=roads;}
            const auto spot=(*offroad_graph)->nearest(p);
            const float verge=spot.edge>=0 ? spot.distance-spot.width*.5F : 1e9F;
            const float road=std::clamp((verge-1.5F)/6.0F,0.0F,1.0F);   // easing off the verge
            const float paved=std::clamp((world::terrain::TerrainHeight::pad_weight(p.x,p.z)-.5F)*2.0F,0.0F,1.0F);
            return road*(1-paved);
        });
    }
    vehicles.reconcile(verda_region);
    // Each save slot keeps its own cars (beside its profile); the builder has the island's.
    const std::string shared_vehicle_path=map_path+".vehicles";   // (every slot's, before they had their own)
    std::string vehicle_state_path;
    bool vehicle_save_protected=false,vehicle_dirty=false;
    // The island's cars before anyone played: every game starts from these.
    std::vector<world::WorldAsset> original_fleet=vehicles.checkpoint(verda_region);
    bool builder_had_fleet=false;
    bool fleet_reloaded=false;   // the spawned cars of the last game are gone, and their ids with them
    int slot_played=0;   // the slot last played in this run (0: none, or it was erased since)
    std::vector<world::WorldAsset> match_fleet;
    bool match_fleet_active=false, fleet_was_dirty=false;
    const auto restore_match_fleet=[&]{
        bot_drivers.clear(br_bots,vehicles);
        if(!match_fleet_active) return;
        vehicles.restore_checkpoint(verda_region,match_fleet);
        vehicle_dirty=fleet_was_dirty;match_fleet.clear();match_fleet_active=false;
    };
    float vehicle_save_timer=0,vehicle_reconcile_timer=0,vehicle_orbit=0,vehicle_pitch=0,vehicle_look_idle=0;
    float vehicle_stuck=0;constexpr float stuck_seconds=4;   // seconds at the wheel with the pedal down and going nowhere (R puts it back on the road)
    // (Not a Battle Royale match's cars: they are nobody's save.)
    const auto save_vehicles=[&] {
        if(!vehicle_dirty || vehicle_save_protected || match_fleet_active || vehicle_state_path.empty()) return;
        if(vehicles.save_state(verda_region,vehicle_state_path,vehicle_error)) vehicle_dirty=false;
        else TraceLog(LOG_ERROR,"Vehicle state save: %s",vehicle_error.c_str());
    };
    // The cars of the game about to start: the island's own, then as `path` left them (or `older`, a
    // save from when the slots shared one file).
    const auto load_vehicles=[&](const std::string& path,const std::string& older) {
        vehicles.restore_fleet(verda_region,original_fleet);fleet_reloaded=true;
        vehicle_state_path=path;vehicle_save_protected=false;
        const bool own=FileExists(path.c_str());
        const std::string& from=own ? path : older;
        vehicle_dirty=!own;   // (so the slot has its own file from now on)
        if(!from.empty() && FileExists(from.c_str()) && !vehicles.load_state(verda_region,from,vehicle_error)) {
            vehicle_save_protected=own;TraceLog(LOG_ERROR,"Vehicle state unreadable: %s",vehicle_error.c_str());
        }
    };
#ifdef OUTLAND_DEV_TOOLS
    bool has_previous_location=false;
    Vector3 previous_location{};
#endif
    {float x0,z0,x1,z1;(void)world::terrain::TerrainEdits::take_dirty(x0,z0,x1,z1);}   // the map's own land is built as it streams in
    world::terrain::TerrainWorld terrain_world;
    world::foliage::FoliageSystem foliage_system;
    // Beside the executable on desktop; on Android the executable is the system's app process,
    // so the runtime tree is the working directory (platform::initialize) - use what exists.
    const auto audio_directory=[](const char* local){
        const std::string packaged=std::string(GetApplicationDirectory())+local;
        return DirectoryExists(packaged.c_str()) ? packaged : std::string(local);
    };
    audio::EnvironmentAudio environment_audio(audio_directory("assets/audio/environment"));
    // Gunfire you hear: your own reports, everyone else's placed in the world, grenade blasts,
    // reloads, rounds going past, hits, pickups, the zone and your heart when you are hurt.
    audio::GunAudio gun_audio(audio_directory("assets/audio/weapons"),audio_directory("assets/audio/environment"));
    float hurt_sound_wait=0,zone_sound_wait=0,heart_sound_wait=0;
    bool reload_sounding=false;
    auto equipped_weapon=game::combat::WeaponId::Rifle;
    std::unordered_map<int,double> footstep_heard; // last step played per source
    std::uint64_t gunfire_heard=0; // sound-bus serial already turned into audio

    // The island map (M / MAP) and the player's settings it carries.
    game::MapScreen map_screen;
    game::PauseMenu pause_menu;
    // The island bus line and its drivers' animation clocks.
    game::transit::BusLine bus_line;
    std::uint64_t bus_seed=0;
    // Explore's BUILD mode: the player's roads, homes and bus stops, saved per profile; buses
    // calling at the player's stops bring newcomers to the empty homes.
    game::build::PlayerBuilds player_builds;
    game::build::BuildMode build_mode;
    std::string builds_path;
    std::vector<float> bus_dwell_seen;
    std::array<characters::AnimationController,8> bus_drivers{};
    // Phone vibration for shots, hits, kills, crashes, blasts and hard landings.
    game::feel::Haptics haptics;
    game::GameSettings settings;
    const std::string settings_path=game::GameSettings::path_for(map_path);
    settings.load(settings_path);
    // The car radio: three live stations; the clock starts at the time of day, so each session
    // tunes in part-way through a song.
    game::radio::CarRadio car_radio;
    car_radio.set_station(settings.radio_station);
    double radio_clock=static_cast<double>(std::time(nullptr)%86400);
    const auto apply_settings=[&]() {
        input_system.set_look({settings.look_sensitivity,settings.mouse_sensitivity,settings.invert_y,settings.aim_toggle,settings.pad_sensitivity,settings.space_fires});
        input_system.set_bindings(settings.bindings);
        input_system.set_button_size(settings.button_size);
        input_system.layout()=input::customised(settings.touch_layout);   // the player's own button layout
        haptics.set_enabled(settings.vibration);
        environment_audio.set_footsteps(settings.footsteps);
        environment_audio.set_volume(settings.volume);
        if(environment_audio.muted()!=settings.muted) environment_audio.toggle_mute();
        render_scale.set_mode(static_cast<int>(settings.graphics));
        vehicle_renderer.set_field_of_view(settings.field_of_view);
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
        // PC: the frame cap and the window (browsers and phones pace and size themselves).
        SetTargetFPS(settings.frame_rate);
        const bool fullscreen=settings.display==game::GameSettings::Display::Fullscreen;
        if(fullscreen!=IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
#endif
    };
    const auto store_settings=[&]() {
        settings.volume=environment_audio.volume();settings.muted=environment_audio.muted();
        settings.radio_station=car_radio.station();
        if(!settings.save(settings_path)) TraceLog(LOG_WARNING,"Settings could not be saved: %s",settings_path.c_str());
        platform::flush_saves();
    };
    apply_settings();
    // Entering a zone shows its name for a few seconds.
    int shown_zone=-1;
    int shown_turf=-2;float turf_banner=0;   // the turf line under the compass, a few seconds on arriving
    float zone_banner=0;

    game::combat::WeaponSystem weapons;
    // A rig's roof gun (the depot's fit-out): a machine gun of its own, fed from the rig.
    game::combat::WeaponSystem roof_gun;
    bool roof_gun_ready=false,roof_gun_on=false;
    // The Policio's desk and armory, and the gangs' gun men (game::career::Armory): one list on screen.
    enum class GearScreen{None,Desk,Armory,GunMan,Talk,Confirm};
    // Talking to a gang's boss, Ivo or a station's front desk opens a short menu: what you can do
    // there, and leaving (a gang, the brotherhood, the force) only ever behind a second "yes".
    enum class TalkWith{None,OwnBoss,GangBoss,Ivo,IvoJoin,Station};
    enum class Pending{None,LeaveGang,LeaveBrotherhood,HandInBadge};
    TalkWith talk_with=TalkWith::None;
    Pending pending=Pending::None;
    int talk_crew=-1;                 // the boss's crew
    std::string talk_car;             // the station's patrol car (joining the Policio)
    bool talk_open=false;             // asked for this frame
    GearScreen gear_screen=GearScreen::None;
    game::autos::AutoMenu gear_menu;
    int gear_gang=-1;                 // whose gun man
    bool gear_open_desk=false,gear_open_gun_man=false;   // asked for this frame
    struct GunMan { Vector3 at{}; float yaw{0}; int gang{-1}; };
    std::vector<GunMan> gun_men;
    constexpr int gun_man_bot=960000;
    std::unordered_set<std::string> shotgun_cars;   // police cars whose shotgun the officer already took
    std::vector<char> drive_by_alive;
    // Cars and pedestrians: who was struck lately (by key), the player's hit pending or run from,
    // and the last news of somebody else's hit and run.
    std::unordered_map<int,double> struck_at;
    game::law::HitAndRun hit_and_run;
    double npc_hit_news=-1e9;
    double next_hijack=-1;            // when a gang next tries for the player's loaded rig   // the Mafio's members standing last frame (a drive-by's crew kills count)
    game::combat::CombatWorld combat_world(verda_region);
    game::Health player_health{game::player_max_health};
    // LAN sides (net::Sides, picked in the lobby): who is on the player's side, how many of each
    // still stand, and - out of it with the side fighting on - whose shoulder the camera follows.
    net::Sides lan_sides=net::Sides::Free;
    const auto teammate=[&](std::uint8_t slot){return lan_match && lan_sides!=net::Sides::Free && net::same_side(lan_sides,lan.slot(),slot);};
    const auto teammates_alive=[&]{int n=0;for(const auto& r:lan_play.remotes()) n+=r.known && (r.state.flags&net::StateAlive) && teammate(r.slot);return n;};
    const auto side_alive=[&]{return teammates_alive()+(player_health.alive() ? 1 : 0);};
    const auto enemies_alive=[&]{int n=0;for(const auto& r:lan_play.remotes()) n+=r.known && (r.state.flags&net::StateAlive) && !teammate(r.slot);return n;};
    int spectate_slot=-1;
    // Squad revive: knocked down while a teammate stands; a teammate picks you up (game::lan::SquadRevive).
    game::lan::SquadRevive squad_revive;
    bool was_downed=false;
    const auto squad_play=[&]{return lan_match && lan_sides!=net::Sides::Free && game_mode==game::GameMode::BattleRoyale;};
    const auto down=[](const game::lan::Remote& r){return (r.state.status&net::StatusDowned)!=0;};
    const auto teammates_standing=[&]{int n=0;for(const auto& r:lan_play.remotes()) n+=r.known && (r.state.flags&net::StateAlive) && !down(r) && teammate(r.slot);return n;};
    // ---- The campaign's story: where Ron, his truck and the player stand, and saving it.
    const auto floor_at=[&](Vector3 at) {
        const float top=std::max(at.y,world::terrain::TerrainHeight::sample(at.x,at.z))+1.5F;
        const float floor=world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region);
        return Vector3{at.x,std::isfinite(floor) ? floor : world::terrain::TerrainHeight::sample(at.x,at.z),at.z};
    };
    const auto facing=[](Vector3 from,Vector3 to){return std::atan2(to.x-from.x,to.z-from.z)*RAD2DEG;};
    // At Ron's: him on the front path, the player on the lawn facing him, the truck on the drive.
    struct HouseSpots { Vector3 ron{},guest{},truck{};float ron_yaw{0},guest_yaw{0},truck_yaw{0}; };
    const auto ron_house=[&](HouseSpots& out) {
        if(ron_home<0 || ron_home>=static_cast<int>(homes_for_sale.size())) return false;
        const auto& home=homes_for_sale[static_cast<std::size_t>(ron_home)];
        const float a=home.yaw*DEG2RAD,front=-home.size.z*.5F;
        const auto local=[&](float x,float z){return Vector3{home.centre.x+x*std::cos(a)+z*std::sin(a),home.centre.y,home.centre.z-x*std::sin(a)+z*std::cos(a)};};
        out.ron=floor_at(local(0,front-2.2F));
        out.guest=floor_at(local(1.4F,front-5.2F));
        out.ron_yaw=facing(out.ron,out.guest);out.guest_yaw=facing(out.guest,out.ron);
        out.truck_yaw=home.yaw+180;
        for(const float side:{1.0F,-1.0F}) {
            out.truck=local(side*(home.size.x*.5F+2.6F),front+2.2F);
            bool clear=!world::physics::WorldCollision::body_blocked(floor_at(out.truck),floor_at(out.truck).y,verda_region,1.0F);
            for(const auto& v:vehicles.vehicles()) if(v.id!=campaign.ron_truck && Vector3Distance(v.position,out.truck)<4) clear=false;
            if(clear) break;
        }
        return true;
    };
    const auto place_ron=[&](Vector3 at,float yaw) {
        uncle_ron={at,yaw,true};
        if(npcs.find_bot(uncle_ron_bot)>=0) {npcs.set_bot(uncle_ron_bot,at,yaw,100,characters::NpcState::Idle);return;}
        // A working man in everyday clothes.
        std::string body="character_05";
        for(std::uint64_t k=0;k<40;++k)
            if(const auto* d=character_registry.choose(characters::CharacterPool::Civilian,9100+k*13);
               d && d->id.find("female")==std::string::npos && d->id.find("police")==std::string::npos && d->id.find("doctor")==std::string::npos) {body=d->id;break;}
        npcs.spawn_bot(uncle_ron_bot,body,at,yaw);
    };
    const auto park_pickup=[&](std::string& pickup,Vector3 at,float yaw) {
        if(!pickup.empty() && vehicles.find(pickup)>=0) {
            if(vehicles.driver() && vehicles.driver()->id==pickup) return;
            vehicles.place(verda_region,pickup,at,yaw);vehicle_dirty=true;return;
        }
        std::vector<std::string> before;for(const auto& v:vehicles.vehicles()) before.push_back(v.id);
        if(vehicles.spawn(verda_region,at,yaw,"truck"))
            for(const auto& v:vehicles.vehicles()) if(std::find(before.begin(),before.end(),v.id)==before.end()) {pickup=v.id;vehicle_dirty=true;break;}
        // (A new vehicle turns up a few metres beside the spot asked for, as from a spawn menu.)
        if(!pickup.empty() && vehicles.place(verda_region,pickup,at,yaw))
            if(auto* a=vehicles.asset(verda_region,pickup)) {a->vehicle.home=a->position;a->vehicle.home_yaw=yaw;}
    };
    const auto park_ron_truck=[&](Vector3 at,float yaw) {park_pickup(campaign.ron_truck,at,yaw);};
    // The skipper on the quay, turned to the sea until somebody comes near.
    const auto place_skipper=[&] {
        skipper={floor_at(opening.skipper),0,true};
        skipper.yaw=facing(skipper.at,opening.ashore);
        if(npcs.find_bot(skipper_bot)>=0) npcs.set_bot(skipper_bot,skipper.at,skipper.yaw,100,characters::NpcState::Idle);
        else npcs.spawn_bot(skipper_bot,"character_03",skipper.at,skipper.yaw);
    };
    // The empty house up the hill, and the pickup beside it: the player's to use once they say yes.
    const auto own_lodging=[&] {
        if(!campaign.lodging || lodging_home<0 || lodging_home>=static_cast<int>(homes_for_sale.size())) return;
        auto& owned=loot_session.economy().properties;
        const auto& id=homes_for_sale[static_cast<std::size_t>(lodging_home)].id;
        if(std::find(owned.begin(),owned.end(),id)!=owned.end()) return;
        owned.push_back(id);loot_session.changed();
        furnish_island();rebuild_signs();
    };
    // The shopkeeper, waiting in front of the shop, and the road there from the pickup.
    const auto place_keeper=[&] {
        const auto& village=world::county::village();
        keeper={floor_at(village.at(3,6.8F)),0,true};
        keeper.yaw=facing(keeper.at,village.at(-6,-2));
        if(npcs.find_bot(keeper_bot)>=0) {npcs.set_bot_hidden(keeper_bot,false);npcs.set_bot(keeper_bot,keeper.at,keeper.yaw,100,characters::NpcState::Idle);}
        else npcs.spawn_bot(keeper_bot,"character_05",keeper.at,keeper.yaw);
    };
    const auto find_long_road=[&] {
        const int v=vehicles.find(campaign.loan_car);
        if(v<0) return;
        if(!road_graph) road_graph=std::make_unique<world::roads::RoadGraph>(verda_region);
        auto points=road_graph->route(vehicles.vehicles()[static_cast<std::size_t>(v)].position,world::county::village().at(1,0)).points;
        for(auto& p:points) p.y=world::terrain::TerrainHeight::sample(p.x,p.z);
        long_road.set_road(std::move(points));
    };
    // The boxes are in the back: the pickup at the house, sound, wherever the last one ended up.
    const auto ready_pickup=[&] {
        const Vector3 bay=floor_at(opening.pickup);
        const int v=vehicles.find(campaign.loan_car);
        const auto* a=v>=0 ? vehicles.asset(verda_region,campaign.loan_car) : nullptr;
        const bool sound=a && a->vehicle.health>0 && a->vehicle.engine>0;
        // (At the house already: turned to the street, if it was left nose in.)
        const float off=a ? Vector3Distance(a->position,bay) : 0;
        if(!sound || off>300 || off<6) park_pickup(campaign.loan_car,bay,opening.pickup_yaw);
        if(auto* mine=vehicles.asset(verda_region,campaign.loan_car)) {
            if(!sound) game::autos::repair(mine->vehicle);
            mine->vehicle.fuel=std::max(mine->vehicle.fuel,.6F);
        }
        vehicle_dirty=true;
    };
    const auto own_ron_house=[&] {
        if(!campaign.room || campaign.kicked_out) return;   // not taken - or he showed the player the door
        if(ron_home<0 || ron_home>=static_cast<int>(homes_for_sale.size())) return;
        auto& owned=loot_session.economy().properties;
        const auto& id=homes_for_sale[static_cast<std::size_t>(ron_home)].id;
        if(std::find(owned.begin(),owned.end(),id)!=owned.end()) return;
        owned.push_back(id);loot_session.changed();
        furnish_island();rebuild_signs();   // the furniture moves in
    };
    const auto own_dario_flat=[&] {
        if(dario_flat<0 || dario_flat>=static_cast<int>(homes_for_sale.size())) return false;
        auto& owned=loot_session.economy().properties;
        const auto& id=homes_for_sale[static_cast<std::size_t>(dario_flat)].id;
        if(std::find(owned.begin(),owned.end(),id)!=owned.end()) return false;
        owned.push_back(id);loot_session.changed();
        furnish_island();rebuild_signs();
        return true;
    };
    const auto ron_home_now=[&](bool move_player) {
        HouseSpots spots;
        if(!ron_house(spots)) return;
        place_ron(spots.ron,spots.ron_yaw);
        park_ron_truck(spots.truck,spots.truck_yaw);
        if(move_player) {player.position=Vector3Add(spots.guest,{0,1,0});player.yaw=spots.guest_yaw*DEG2RAD;player.vertical_velocity=0;}
    };
    // Out of prison, your own come for you at the gate: Dario for La Verda Mano, a crew's
    // driver for any other gang (Ron, for everyone else, is the story's own above). They wait
    // by the car; USE hears them out, and then they drive you to the gang's base.
    struct GatePickup {
        bool active{false};
        int gang{-1};
        bool dario{false};
        std::vector<game::campaign::Line> lines;
        std::size_t line{0};
        float fade{-1};
        Vector3 at{};float yaw{0};
        bool has_dest{false};Vector3 dest{},outward{0,0,1};std::string place;
        std::string car;
        bool car_home{false};Vector3 car_home_at{};float car_home_yaw{0};   // the GT's own spot outside the bar
    } gate_pickup;
    constexpr int gate_pickup_bot=940101;
    const auto start_gate_pickup=[&](int gang,bool dario,Vector3 out) {
        auto& p=gate_pickup;
        p.active=true;p.gang=gang;p.dario=dario;p.line=0;p.fade=-1;p.has_dest=false;
        p.lines=dario ? game::campaign::Story::dario_pickup_lines(campaign.dario_picked_up) :
                        game::campaign::Story::crew_pickup_lines(game::mafia::gangs[static_cast<std::size_t>(std::clamp(gang,0,4))].name.data());
        if(dario) campaign.dario_picked_up=true;
        // Where they take you: the gang's base (its main seat), else any of its places.
        const game::mafia::Crew* home=nullptr;
        if(mafio.active())
            for(const auto& c:mafio.crews())
                if(c.gang==gang && !c.disbanded && (!home || (c.base && !home->base))) home=&c;
        if(home) {
            Vector3 outward=Vector3Subtract(home->door,home->interior);outward.y=0;
            outward=Vector3Length(outward)>.01F ? Vector3Normalize(outward) : Vector3{0,0,1};
            p.dest=floor_at(Vector3Add(home->door,Vector3Scale(outward,2.5F)));p.has_dest=true;p.outward=outward;
            p.place=(dario ? std::string("the bar") : std::string(game::mafia::gangs[static_cast<std::size_t>(std::clamp(gang,0,4))].name)+"'s place")+" in "+home->town;
        }
        p.at=floor_at(prison_at(2.2F,-53));
        p.yaw=facing(p.at,out);
        if(npcs.find_bot(gate_pickup_bot)>=0) {npcs.set_bot_hidden(gate_pickup_bot,false);npcs.set_bot(gate_pickup_bot,p.at,p.yaw,100,characters::NpcState::Idle);}
        else npcs.spawn_bot(gate_pickup_bot,character_registry.find(outfit_body) ? outfit_body : "character_05",p.at,p.yaw);
        const Vector3 car_at=floor_at(prison_at(-4,-57));
        const float car_yaw=world::layout::prison_yaw+90;
        // Dario comes in the Green Hand's GT - the one on the island, from outside the bar
        // (and back to its spot there after).
        p.car_home=false;
        if(dario) {
            p.car.clear();
            for(const auto& v:vehicles.vehicles())
                if(const auto* a=vehicles.asset(verda_region,v.id);a && a->vehicle.definition==game::mafia::green_hand_car &&
                   !(vehicles.driver() && vehicles.driver()->id==v.id)) {
                    p.car=v.id;p.car_home=true;p.car_home_at=v.position;p.car_home_yaw=v.yaw;break;
                }
        }
        if(!p.car.empty() && vehicles.find(p.car)>=0) {vehicles.place(verda_region,p.car,car_at,car_yaw);vehicle_dirty=true;}
        else {
            std::vector<std::string> before;for(const auto& v:vehicles.vehicles()) before.push_back(v.id);
            if(vehicles.spawn(verda_region,car_at,car_yaw,dario ? game::mafia::green_hand_car : "sedan"))
                for(const auto& v:vehicles.vehicles()) if(std::find(before.begin(),before.end(),v.id)==before.end()) {p.car=v.id;vehicle_dirty=true;break;}
        }
    };
    const auto end_gate_pickup=[&] {
        gate_pickup.active=false;gate_pickup.fade=-1;
        if(npcs.find_bot(gate_pickup_bot)>=0) npcs.set_bot_hidden(gate_pickup_bot,true);
    };
    const auto place_story=[&](bool explicit_spawn,bool respawned) {
        using game::campaign::Stage;
        place_skipper();
        // The pickup (again, if the last one is at the bottom of the sea).
        if(campaign.loan_car.empty() || vehicles.find(campaign.loan_car)<0) {
            // (Back from the menu: where it was left. A wreck is seen to, and stands at the house.)
            const bool left=campaign.loan_left && campaign.loan_health>0 && campaign.loan_engine>0;
            park_pickup(campaign.loan_car,left ? campaign.loan_at : floor_at(opening.pickup),left ? campaign.loan_yaw : opening.pickup_yaw);
            if(auto* mine=left ? vehicles.asset(verda_region,campaign.loan_car) : nullptr) {
                mine->vehicle.home=floor_at(opening.pickup);mine->vehicle.home_yaw=opening.pickup_yaw;
                mine->vehicle.health=campaign.loan_health;mine->vehicle.engine=campaign.loan_engine;mine->vehicle.fuel=campaign.loan_fuel;
            }
        }
        if(story.stage()==Stage::Free) {own_ron_house();own_lodging();}
        if(long_road.on()) place_keeper();
        // Ron at home, on his own front path, whoever comes by.
        HouseSpots spots;
        const bool ron_in=ron_house(spots);
        if(ron_in) {
            place_ron(spots.ron,spots.ron_yaw);
            if(campaign.ron_truck.empty() || vehicles.find(campaign.ron_truck)<0) park_ron_truck(spots.truck,spots.truck_yaw);
        }
        if(explicit_spawn || respawned) return;
        if(story.stage()==Stage::Free && campaign.has_position) {
            // (Saved at the wheel: beside the car, not in the middle of it.)
            Vector3 feet_at=floor_at(campaign.position);
            vehicles.step_clear(verda_region,feet_at);
            player.position=Vector3Add(feet_at,{0,1,0});player.yaw=campaign.yaw*DEG2RAD;
        } else if(story.stage()==Stage::Free && campaign.room && ron_in) {
            player.position=Vector3Add(spots.guest,{0,1,0});player.yaw=spots.guest_yaw*DEG2RAD;
        } else {
            const Vector3 ashore=floor_at(opening.ashore);
            player.position=Vector3Add(ashore,{0,1,0});player.yaw=facing(ashore,skipper.at)*DEG2RAD;
        }
    };
    // This slot's place in the story and where the player stands (the inventory and the rest with
    // `everything`; the career, territory and trucking save themselves as they change).
    const auto save_campaign=[&](bool everything) {
        if(campaign_path.empty()) return true;
        campaign.stage=story.stage();
        campaign.goals=chapters.done();
        campaign.goals.insert(campaign.goals.end(),life_ledger.done().begin(),life_ledger.done().end());
        campaign.street=street.done();
        campaign.road=static_cast<int>(long_road.step());campaign.road_boxes=long_road.boxes();
        if(story.stage()==game::campaign::Stage::Free && player_health.alive()) {
            const auto* car=vehicles.driver();
            campaign.has_position=true;
            campaign.position=car ? car->position : Vector3{player.position.x,player.position.y-1,player.position.z};
            campaign.yaw=player.yaw*RAD2DEG;
        }
        if(const auto* lent=campaign.loan_car.empty() ? nullptr : vehicles.asset(verda_region,campaign.loan_car)) {
            campaign.loan_left=true;campaign.loan_at=lent->position;campaign.loan_yaw=lent->rotation_y;
            campaign.loan_health=lent->vehicle.health;campaign.loan_engine=lent->vehicle.engine;campaign.loan_fuel=lent->vehicle.fuel;
        }
        campaign.saved_at=static_cast<std::int64_t>(std::time(nullptr));
        float best=1e30F;
        for(const auto& town:verda_region.settlements()) {
            if(town.id.starts_with("ranch_") || town.id.starts_with("hamlet_") || town.name.empty()) continue;
            const float d=std::hypot(town.center.x-campaign.position.x,town.center.z-campaign.position.z);
            if(d<best) {best=d;campaign.place=town.id=="capital_verda" ? std::string("Verda City") : town.name;}
        }
        if(!campaign.has_position) campaign.place=opening.house ? "Fora Haveno" : "Porto Luma";
        const auto text=game::campaign::serialise(campaign);
        std::error_code made;
        std::filesystem::create_directories(std::filesystem::path(campaign_path).parent_path(),made);
        bool ok=SaveFileText(campaign_path.c_str(),const_cast<char*>(text.c_str()));
        if(everything) ok=(loot_session.save(weapons) || !loot_session.can_persist()) && ok;
        return ok;
    };
    // Armour from the bag: the best vest carried soaks part of every bullet, blast and bite.
    const auto armour_level=[&]{
        if(game_mode==game::GameMode::DevLab) return 0;
        const auto& bag=loot_session.inventory();
        if(game_mode==game::GameMode::Explore && career.on_duty()) return 2;   // an officer on duty wears body armour
        return bag.count("vest_heavy")>0 ? 2 : bag.count("vest_light")>0 ? 1 : 0;
    };
    const auto hurt_player=[&](float amount){
        static constexpr float soak[]{0.0F,.30F,.45F};
        if(amount<=0) return;
        player_health.damage(amount*(1-soak[armour_level()]));
        if(amount>=1 && hurt_sound_wait<=0) {gun_audio.hurt(armour_level()>0);hurt_sound_wait=.15F;}
        haptics.hit_taken(amount);
    };
    game::vehicles::VehicleAudio vehicle_audio;
    game::radio::RadioAudio radio_audio;
    vehicles.bind_occupant_damage([&](float amount){player_health.damage(amount);});
    // Verda Transporto's shed takes a rig without its trailer: drop it (J) outside first.
    bool depot_barred=false;
    vehicles.bind_barrier([&](std::string_view id,Vector3 from,Vector3 to,float yaw) {
        const auto* driven=vehicles.driver();
        if(!driven || driven->id!=id || !freight.hitched(driven->id)) return false;
        const auto* a=vehicles.asset(verda_region,id);
        const auto* def=a ? vehicles.definition(*a) : nullptr;
        if(!def) return false;
        const float r=yaw*DEG2RAD,half=def->length*.5F;
        const Vector3 ahead{std::sin(r)*half,0,std::cos(r)*half};
        for(const auto& site:motor_sites) {
            if(site.kind!=world::motor::Kind::Depot || std::hypot(site.origin.x-to.x,site.origin.z-to.z)>60) continue;
            for(const float end:{1.0F,-1.0F}) {
                const Vector3 was=Vector3Add(from,Vector3Scale(ahead,end)),now=Vector3Add(to,Vector3Scale(ahead,end));
                if(world::motor::in_depot(site,now) && !world::motor::in_depot(site,was)) {depot_barred=true;return true;}
            }
        }
        return false;
    });
