// Renderer::run(), part 02_setup_league: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
    // La Verda Basballigo (game::sports): the county clubs' league, their parks and buses, the
    // crowds in the stands (drawn, not simulated), fights, the championship's riot.
    game::sports::League league;
    std::array<world::ballpark::Site,5> parks{};
    std::string league_path,league_saved;
    std::array<double,5> park_fight_until{},park_cheer_home{},park_cheer_away{};   // (match_time)
    // Each park's scoreboard in centre field: the line score drawn into a texture (redrawn when it
    // changes), shown on the board's face while a game is on.
    struct ParkBoards {
        std::array<RenderTexture2D,5> face{};
        std::array<std::string,5> shows{};
        std::array<bool,5> on{};
        ~ParkBoards() { for(auto& f:face) if(f.id) UnloadRenderTexture(f); }
    } park_boards;
    // Who's going to each game (island life's residents): their seat in the home or visitors' stand.
    struct GameFan { int resident; bool home; int seat; };
    std::map<int,std::vector<GameFan>> game_fans;   // by fixture, this season
    constexpr int rioter_base=970000;
    std::vector<int> rioters;
    int riot_park=-1,riot_team=0;
    double league_bus_sync=0;
    struct StandSeat { bool on{false}; Vector3 at{}; float yaw{0}; } stand_seat;   // the player sitting in the stands
    // In the sea (docs/boats.md): the player swims - feet game::vehicles::VehicleSystem::swim_depth under the
    // surface, slower, no gun; JUMP at a quay's edge or a ladder climbs out.
    bool swimming=false;
    float swim_hint=0,swim_cycle=0;
    struct Ripple { Vector3 centre{}; float age{1}; };
    std::array<Ripple, 6> swim_wake{};
    float ripple_delay=0;
    bool shore_cast=false;
    double shore_check=0;
    // Fishing from the shore (docs/fishing.md): the round, the catches, where the float is.
    game::fishing::Session fishing;
#ifdef OUTLAND_WATERFRONT
    auto& fish_journal=loot_session.economy().fishery.journal;
#else
    game::fishing::Journal fish_journal;
#endif
    std::mt19937 fish_rng{0xF15Bu};
    bool fish_fire_was=false;
    game::fishing::Water fish_water=game::fishing::Water::Beach;
    float fish_yaw=0;   // which way the cast goes (the player's facing when it left the hands)
    // Fishing from a boat (docs/fishing.md): stopped out at sea, USE takes the rod out; the player
    // stands at her rail (on the side the cast goes) and is still her skipper.
    bool boat_fish=false;
    // The fishing rod in hands: a slot in the weapon cycle (the guns, then the rod, then empty hands)
    // once there is a rod in the bag. On foot it fishes wherever you face; on your boat, once she's
    // stopped clear of the land. (BUG-019: it used to come out only with USE at a quay's edge.)
    bool rod_in_hands=false;
    Vector3 boat_fish_at{};   // where the angler stands (feet + 1, like player.position)
    // Each boat's fish hold (game::fishing::hold_room): every catch from a boat goes in hers first,
    // then the bag. Sold at a Boatejo's kiosk, at the Fiŝmerkato's price, while she lies in one of
    // its slips. Keyed by the boat's vehicle id.
#ifdef OUTLAND_WATERFRONT
    auto& fish_holds=loot_session.economy().fishery.holds;
#else
    struct HeldFish { game::fishing::Species species; float kg; };
    std::unordered_map<std::string,std::vector<HeldFish>> fish_holds;
#endif
    const auto hold_used=[&](const std::string& boat) {
        int used=0;
        if(const auto it=fish_holds.find(boat);it!=fish_holds.end()) for(const auto& f:it->second) used+=game::fishing::hold_space(f.species);
        return used;
    };
    // Is there open water at (x,z), below a body standing at `from_y`? (No deck, no ground over the sea.)
    const auto fish_water_at=[&](float x,float z,float from_y) {
        const float g=world::physics::WorldCollision::ground_height({x,from_y+2,z},from_y+2,verda_region);
        return !std::isfinite(g) || g<world::layout::sea_level-.05F;
    };
    // What kind of water: the Suda breakwater and rocky shores, the harbours, or off a beach.
    const auto fish_water_kind=[&](float x,float z,float stand_y) {
        namespace L=world::layout;
        if(x>L::suda_quay_x0-10 && x<L::suda_quay_x0+90 && z>L::suda_quay_z1+5 && z<L::suda_quay_z1+110) return game::fishing::Water::Rocks;
        if((x>40 && x<360 && z>2080 && z<2260) || std::hypot(x-L::fishers_jetty.x,z-L::fishers_jetty.z)<80) return game::fishing::Water::Harbour;
        if(stand_y>L::sea_level+6) return game::fishing::Water::Rocks;   // casting off a height: rock below
        return game::fishing::Water::Beach;
    };
    // Out at sea from a boat: how far the nearest land is decides the open sea or the deep sea
    // (the sea floor is level, so it is distance, not depth). Near the shore, the shore's water.
    const auto fish_sea_kind=[&](float x,float z,float stand_y) {
        namespace F=game::fishing;
        const float sea=world::layout::sea_level;
        float nearest=1e9F;
        for(const float r:{30.0F,60.0F,90.0F,F::open_sea_from,200.0F,300.0F,F::deep_sea_from}) {
            for(int k=0;k<12 && nearest>r;++k) {
                const float a=static_cast<float>(k)*PI/6;
                if(world::terrain::TerrainHeight::sample(x+std::cos(a)*r,z+std::sin(a)*r)>sea-1) nearest=r;
            }
            if(nearest<=r) break;
        }
        if(nearest>=F::deep_sea_from) return F::Water::Deep;
        if(nearest>=F::open_sea_from) return F::Water::Open;
        return fish_water_kind(x,z,stand_y);
    };
    characters::AnimationController crowd_pose,cheer_pose,brawl_pose,field_pose,run_pose,walk_pose;
    // Each ballplayer's own gait and facing (by park, side, role and index): strides that match how
    // fast he is really going and fall out of step with the next man's, and turns that take a moment.
    struct FieldBody { characters::AnimationController gait; float yaw{0}; double seen{-1e9}; };
    std::unordered_map<std::uint64_t,FieldBody> field_bodies;
    // The nearest free seat in a park's stands within reach of `feet` (false: none).
    const auto stand_seat_near=[&](Vector3 feet,Vector3& seat,float& yaw) {
        float best=2.6F;   // from the foot of the stand, or a row up
        bool found=false;
        for(const auto& site:parks) {
            if(site.team<0 || std::hypot(feet.x-site.origin.x,feet.z-site.origin.z)>90) continue;
            for(const bool home:{true,false})
                for(int row=0;row<world::ballpark::rows;++row)
                    for(int place=0;place<world::ballpark::seats_per_row;++place) {
                        const Vector3 s=site.seat(home,row,place);
                        const float d=std::hypot(s.x-feet.x,s.z-feet.z);
                        if(d<best && std::abs(s.y-feet.y)<1.6F) {best=d;seat=s;yaw=site.seat_yaw(home);found=true;}
                    }
        }
        return found;
    };
    // Who wears which body there: guards in the Policio's navy, gangsters, the island's law breakers.
    const auto prison_body=[&](bool guard,bool gang,std::uint64_t seed) -> std::string {
        if(guard) return seed%2 ? "character_18_police" : "character_21_police";
        const auto* d=character_registry.choose(gang ? characters::CharacterPool::Hostile : characters::CharacterPool::Civilian,seed);
        return d ? d->id : std::string("bot");
    };
    const auto prison_spawn=[&](const game::law::PrisonPerson& p) {
        npcs.spawn_bot(p.bot,p.character,prison_yard.world(p),prison_yard.world_yaw(p));
        npcs.set_bot_weapon(p.bot,p.guard ? static_cast<int>(game::combat::WeaponId::Rifle) : -1);
    };
    // Where the player sleeps inside: a cell on the block's back row, or (after a shanking) the SHU.
    const auto prison_cell=[&](bool shu) {
        using namespace world::prison;
        return shu ? prison_at(shu_floor.x,shu_floor.y) : prison_at(cell_floor.x,cell_floor.y);
    };
    const auto prison_bunk=[&](bool shu) {
        using namespace world::prison;
        return shu ? prison_at(shu_bunk.x,shu_bunk.y) : prison_at(cell_bunk.x,cell_bunk.y);
    };
    // Crime calls for an officer (game::career::Callouts): the places they happen, the call in hand.
    game::career::Callouts callouts;
    // A patrol officer's routine calls: domestics, drunk drivers, pharmacy robberies (before the Gang Task Force).
    game::career::RoutineCalls routine;
    // Street events off duty (Explore): muggings, car thieves, stranded drivers, ambushes, cash vans.
    game::street::StreetEvents street;
    bool street_robbery=false;     // the van's money taken this frame: a crime for the witnesses
    // A gang member's own work: a store robbed on their own account (when each till was last emptied).
    std::unordered_map<int,double> till_robbed;
    // Tased: who is down on the ground and until when (they give up; a Krimulo can be cuffed).
    std::unordered_map<int,double> tased_until;
    constexpr double tase_seconds=8;
    std::vector<game::career::CallScene> pharmacy_scenes;
    std::vector<game::career::CallScene> call_scenes;
    // Busted: the ride in (a fade), the booking photo and prison number, then a word from a guard
    // (and, for a gang member, the gang's word on a snitch in the yard). A shanking ends in the SHU.
    struct Booking { int stage{-1}; float t{0}; float sentence{0}; } booking;
    struct Mugshot { RenderTexture2D target{}; ~Mugshot() { if(target.id) UnloadRenderTexture(target); } } mugshot;
    std::vector<game::campaign::Line> inside_lines;
    std::size_t inside_line=0;
    bool in_shu=false;
    float sleep_fade=-1;
    // Yard life: a punch thrown (0..1 through it, -1: none), a set at the weights (the station, and
    // how far through the set).
    float yard_punch=-1,yard_punch_wait=0;
    bool fire_was_inside=false;
    int workout_station=-1;float workout_t=0;
    // Contraband (game::law::Contraband): what you carry and stash, the dealer's offer in view, the
    // next shakedown.
    game::law::Contraband contraband;
    std::size_t deal_pick=0;
    // An escape under way: 0 the drain's grate, 1 in the laundry cart (-1: none); how long at it;
    // then the fade out (-1: none).
    int escape_route=-1;float escape_t=0,escape_fade=-1;
    const auto at_drain=[&](Vector3 feet){return Vector3Distance(feet,prison_at(world::prison::drain.x,world::prison::drain.y))<1.4F;};
    const auto at_hamper=[&](Vector3 feet){return Vector3Distance(feet,prison_at(world::prison::laundry_hamper.x,world::prison::laundry_hamper.y))<1.5F;};
    float prison_clock=12;   // the island's hour, as the prison last saw it
    const auto prison_hour=[&]{return prison_clock;};
    float shakedown_wait=game::law::shakedown_max;
    // Your cell's shelf (where you stash), and the dealer in reach.
    const auto at_shelf=[&](Vector3 feet) {
        using namespace world::prison;
        const float x0=cell_x0+static_cast<float>(player_cell)*cell_w;
        return Vector3Distance(feet,prison_at(x0+.8F,cell_back-1.1F))<1.2F;
    };
    const auto near_dealer=[&](Vector3 feet)->const game::law::PrisonPerson* {
        if(prison_yard.dealer()<0) return nullptr;
        const auto* d=prison_yard.find(prison_yard.dealer());
        return d && Vector3Distance(feet,prison_yard.world(*d))<2.6F ? d : nullptr;
    };
    constexpr float workout_rep_seconds=1.6F;constexpr int workout_reps=10;
    // The weights' stations in reach (0-3: the benches and rack, a press; 4-5: the pull-up bars), or -1.
    const auto prison_station=[&](Vector3 feet)->int {
        const Vector3 l=world::prison::to_local(world::layout::prison_center,world::layout::prison_yaw,feet);
        for(std::size_t k=0;k<world::prison::benches.size()+world::prison::pullup_bars.size();++k) {
            const Vector2 at=k<world::prison::benches.size() ? world::prison::benches[k] : world::prison::pullup_bars[k-world::prison::benches.size()];
            if(std::hypot(l.x-at.x,l.z-at.y)<1.1F) return static_cast<int>(k);
        }
        return -1;
    };          // sleeping off the sentence: the screen goes dark, then out the gate
    // An officer's first drop-off: the warden shows them round (a camera tour, a line at a time).
    struct PrisonTour { int line{-1}; float t{0}; Vector3 eye{}, look{}; } prison_tour;
    static const std::array<const char*,5> tour_lines{{
        "So you're the officer bringing me guests. Welcome to Ŝtata Malliberejo - the only prison on Verda.",
        "Drop-offs come in the front: drive your police car up to the gate and stop. My guards take them out of the back.",
        "They're booked in at intake - a photo, a number, a bunk. You're paid for each one: 120 kronoj, more as you rise.",
        "In there: the yard and its weights, the laundry, the mess hall, and sixteen cells. Trouble-makers go to the SHU at the far end - solitary.",
        "Bring them in alive and the Chief hears about it. Now - let's see who you've got."}};
    // Where the tour's camera stands for each line (the prison's frame, height over the ground) and what it looks at.
    const auto tour_shot=[&](int line,Vector3& eye,Vector3& look) {
        const auto at=[&](float x,float z,float up){Vector3 p=prison_at(x,z);p.y+=up;return p;};
        switch(line) {
            case 0: eye=at(-85,-95,52);look=at(0,0,0);break;
            case 1: eye=at(-16,-66,7);look=at(0,-44,3);break;
            case 2: eye=at(-4,-30,9);look=at(10,-38,1);break;
            case 3: eye=at(-30,-24,16);look=at(4,26,2.5F);break;
            default: eye=at(0,-78,12);look=at(0,-50,1);break;
        }
    };
    std::string career_path,career_saved;
    float career_save_wait=0,stats_save_wait=10;
    bool career_dead=false;
    struct JoinOffer { int crew{-1}; std::string patrol_car; double until{-1}; } join_offer;
    // The police questline: Chief Marko Forta at Verda City HQ (a body in NpcSystem under his own
    // id), the range in HQ's basement, and the player's own car's lights.
    game::career::TrainingCamp police_camp;
    struct PoliceChief { Vector3 at{}; float yaw{0}; bool placed{false}; float health{100}; } chief;
    constexpr int chief_bot=910001;
    constexpr const char* chief_character="character_22_police";
    constexpr const char* police_uniform="character_17_police";   // the player's, on duty
    // (The Policio's uniform cut for the body the player came in.)
    const auto uniform_body=[&](const game::wardrobe::Look* look) {
        constexpr const char* female="character_17_female_police";
        return std::string(look && look->character.find("female")!=std::string::npos && character_registry.find(female) ? female : police_uniform);
    };
    std::string chief_line;float chief_line_time=0;
    // Verda Transporto: the boss at the depot door (a body under his own id), the loads he gives out
    // (saved beside the career) and where they go.
    game::freight::Trucking trucking;
    // Picolando: the player's pizza deliveries, the pizzerias and their households, the chain's own drivers.
    game::pizza::Delivery pizza;std::string pizza_path,pizza_saved;
    game::pizza::PizzaWorld pizza_world;game::pizza::Fleet pizza_fleet;
    game::freight::HaulWorld haul_world;
    std::vector<world::supermarkets::Store> fresa_stores;   // Freŝa's (their loading bays take the trucking loads)
    std::string trucking_path,trucking_saved;
    // The player's record (game::player::PlayerStats): kept beside the career, shown in the bag.
    game::player::PlayerStats stats;
    std::string stats_path,stats_saved;
    std::int64_t stats_money=-1;
    Vector3 stats_feet{};bool stats_placed=false;
    struct DepotBoss { Vector3 at{}; float yaw{180}; bool placed{false}; } depot_boss;
    // Armilejo's clerks: one behind every gun shop's counter, in the chain's green fatigues, and
    // loud about it. A greeting as you come in (once a visit).
    struct GunClerk { Vector3 at{}, door{}, shop{}; float yaw{0}, shop_turn{0}; int bot{0}; double greeted{-1e9}; bool inside{false}; };   // shop: the building's origin, shop_turn its rotation (radians)
    std::vector<GunClerk> gun_clerks;
    constexpr int gun_clerk_bot=930100;
    // The marinas' harbourmasters (world::marina::Marina::keeper): one inside every kiosk, at the
    // hatch over the desk; a word as you come down the gangway (once a visit).
    struct Harbourmaster { int bot{0}; double greeted{-1e9}; bool near{false}; };
    std::vector<Harbourmaster> harbourmasters;
    constexpr int harbourmaster_bot=930200;
    // Akvario de Suda Haveno (docs/aquarium.md): the Horvat family at work there (world::aquarium::
    // posts), a word as you come in (once a visit); and La Granda Forfluo, the hunt for the fish the
    // sea-water pipe flushed out (game::aquarium::Hunt, kept with the Explore wallet).
    std::array<int,world::aquarium::posts.size()> aquarium_family{};
    constexpr int aquarium_family_bot=930300;
    double aquarium_greeted=-1e9;bool aquarium_near=false;
    game::aquarium::Hunt aquarium_hunt;
    std::string aquarium_read="?";   // the save line the hunt was read from
    float aquarium_splash=0;         // the last netting's ripple, fading
    Vector3 aquarium_splash_at{};
    constexpr int depot_boss_bot=930001;
    constexpr const char* depot_boss_name=game::career::depot_boss;
    // A STRIKE at the depot's gate: the player within this of it (in the cab or on the picket
    // line), and the brothers who come out to picket with signs (hidden the rest of the time).
    constexpr float strike_picket_reach=40,strike_gate_reach=14;
    std::string strike_rig;   // the last big rig the player drove: the one that can block the gate
    constexpr int picket_bot=933000,picket_size=4;
    bool picket_out=false;
    std::array<Vector3,picket_size> picket_spots{};std::array<float,picket_size> picket_yaws{};bool picket_placed=false;
    // La Frateco de Kamionistoj, the outlaw truckers' brotherhood: its man at its home, La Ringo on
    // the ring road (Ivo Kovač, first), brothers there and at the depot's diesel lane, and a trucker
    // at a pub in every town (bodies under their own ids),
    // and the brothers who answer a member's CB call (game::career::Backup, set_truckers).
    struct Kamionisto { Vector3 at{}; float yaw{0}; std::string town; bool rep{false}; };
    std::vector<Kamionisto> kamionistoj;
    constexpr int kamionisto_bot=932000;
    constexpr const char* brotherhood_man="Ivo Kovač";
    game::career::Backup cb_backup;
    int trucker_talks=0;
    // A secure Verda's last word: La Verda Mano, the last of the gangs, lay down their guns at their
    // Verda City bar and become La Verda Mano Kultura Societo - the language, the songs, the flag.
    struct Society { bool open{false}; Vector3 at{}; float yaw{0}; } society;
    constexpr int society_bot=950000,society_size=4;
    int society_talks=0;
    // The campaign: this save slot's story (Ron's welcome on the quay), Ron himself (a body
    // under his own id), his house (one of the Okcidenta homes; the player's too, if they take the
    // spare room), his truck, and the autosave.
    game::campaign::CampaignState campaign;
    game::campaign::Story story;
    std::string campaign_path;
    // A new game's first screen: who is coming home. Their answer waits for the slot to start.
    game::campaign::ArrivalUI arrival;
    std::optional<game::campaign::Newcomer> newcomer;
    // What Ron has to say next time the player talks to him (his reaction to the road they took).
    struct HouseTag { bool found{false}; Vector3 at{}, normal{}; };
    std::vector<HouseTag> house_tags;   // per Mafio crew: where its tag is sprayed
    // The player's tags on a rival gang's walls that nobody has seen yet: a patrol of that gang
    // (game::mafia::Patrol) that comes within sight finds it. The first one found makes the gang
    // hunt the player; after that, each one is war - a squad sent at the player's nearest crew.
    struct FreshTag { Vector3 at{}; int owner{-1}, tagger{-1}, turf{-1}; };
    std::vector<FreshTag> fresh_tags;
    std::array<int,game::mafia::gang_count> tags_found{};
    std::vector<game::campaign::Line> ron_pending;
    bool ron_pending_home=false;   // ...and then he drives the player home (the prison gate)
    struct UncleRon { Vector3 at{}; float yaw{0}; bool placed{false}; } uncle_ron;
    constexpr int uncle_ron_bot=940001;
    constexpr int pizza_clerk_bot=940100;   // Picolando's counter clerks (one per pizzeria)
    constexpr float walk_away_range=60;    // this far from the skipper, the player has gone their own way
    constexpr float ron_talk_range=4.5F;   // near enough to talk to Ron (USE)
    float talk_lift=0;   // this frame: how far the bottom message rows move up to clear a talk box
    int ron_home=-1;                 // index into homes_for_sale
    // Dario, Ron's brother, heads La Verda Mano from its Verda City bar: a recruit
    // gets a flat close by (a Main Street building near the bar; index into homes_for_sale).
    int dario_flat=-1;
    constexpr const char* dario_name=game::campaign::Story::brother_name;
    float autosave_wait=0,autosave_note=0,slots_refresh=0;
    // The chapters (game::campaign::Chapters): checked once a second in free play; a goal met shows
    // for a moment, a chapter closed gets the banner (and the next one's opening).
    game::campaign::Chapters chapters;
    float chapter_wait=0,chapter_banner=0,chapter_show=0,goal_toast_time=0;
    bool chapter_full=false;   // P asked for the whole chapter; otherwise only its next goal, in one line
    int chapter_banner_number=0;bool chapter_banner_last=false;
    std::string goal_toast;
    // The life ledger (game::campaign::Life): the pillars of the player's life, the careers'
    // milestones (each paid once) and payday every island morning. Saved with the chapters' goals.
    game::campaign::Life life_ledger;
    constexpr float autosave_every=120;
    // Where the opening is: the player on the quay by the towboat, her skipper beside them, the pickup on
    // loan at the empty house up the hill (docs/fora-haveno.md). In a build without the town, the port.
    struct Opening { Vector3 ashore{},skipper{},pickup{}; float pickup_yaw{0}; bool house{false}; } opening;
#ifdef OUTLAND_FORA_HAVENO
    {
        namespace fora=world::fora_haveno;
        const float stones=fora::low+fora::quay_top;
        opening.ashore=fora::at(fora::ashore.x,fora::ashore.y,stones);opening.skipper=fora::at(fora::skipper.x,fora::skipper.y,stones);
        opening.pickup=fora::at(fora::lodging_pickup.x,fora::lodging_pickup.y,fora::high);opening.pickup_yaw=fora::lodging_pickup_yaw;opening.house=true;
    }
#else
    opening.ashore={world::harbour::brow_foot.x-.8F,world::layout::cargo_quay_height,world::harbour::brow_foot.z+1.2F};
    opening.skipper={world::harbour::waiting.x,world::layout::cargo_quay_height,world::harbour::waiting.z};
    opening.pickup={world::harbour::pickup_bay.x,world::layout::cargo_quay_height,world::harbour::pickup_bay.z};opening.pickup_yaw=270;
#endif
    // The skipper of Fora Haveno's towboat, on the quay beside her (nobody is given a name here).
    struct Skipper { Vector3 at{}; float yaw{0}; bool placed{false}; } skipper;
    constexpr int skipper_bot=940002;
    int lodging_home=-1;             // the empty house: index into homes_for_sale
    // The first mission (docs/long-road.md): the skipper's fish to the shop in Fajrejo, its shopkeeper
    // out on the lot, and the roads it is found on.
    game::campaign::LongRoad long_road;
    struct { Vector3 at{}; float yaw{0}; bool placed{false}; } keeper;
    constexpr int keeper_bot=940003;
    std::unique_ptr<world::roads::RoadGraph> road_graph;
    float road_wait=0;
    std::string lights_car;          // the police car whose lights the player switched on ("" none)
    // Who runs Verda: every town and ranch, their holders and holds, the tags on the walls (saved
    // beside the career); the logos the tags are painted with; the underworld's news.
    game::mafia::Territory territory;
    game::mafia::GangLogos gang_logos;
    std::string territory_path,territory_saved;
    float territory_save_wait=0;
    std::string gang_news;float gang_news_time=0;
    std::string quiet_news;   // news the player isn't part of: not on the screen, only passed round by word of mouth
    bool island_ruled=false;
    // How it ends when the gangs win: the Green Hand's siege of the parliament, then the Russian
    // landing and the garrisons to clear (saved beside the territory).
    game::mafia::Endgame endgame;
    std::string endgame_path,endgame_saved;
    float endgame_save_wait=0;
    int boss_talks=0;                // the bosses vary what they say
    std::vector<game::career::DockSpot> smuggling_docks;
    // Marnafto's diesel lanes for the big rigs (found by model; game::freight::Diesel).
    std::vector<Vector3> diesel_lanes;
    float diesel_owed=0;std::int64_t diesel_paid=0;
    // La Verda Mano's colours: the gable mural on the Verda City hideout, and the banners over the
    // hideouts and town squares it holds (rebuilt when a town changes hands).
    struct Mural { Vector3 centre{}, normal{}; float width{0}; bool placed{false}; } green_hand_mural;
    std::string banner_key;
    int mural_attempts=0;float mural_wait=0;
    bool gt_stolen=false;
    // La Ŝosea Patrolo: its outposts on the ring road (how many are open grows with the law), the
    // art for the booths and the cruisers' doors, and which ranches have already called them.
    std::vector<game::services::Outpost> patrol_posts;
    int patrol_open=0;
    game::services::HighwayPatrolArt patrol_art;
    // Furniture in the pubs and some homes; Vestaĵejo Verda, the clothing store, and what you wear.
    std::optional<game::interiors::ClothingStore> clothing_store;
    std::optional<game::interiors::StashSite> stash;   // the holdall of a million kronoj (game::economy::Stash)
    game::wardrobe::Catalogue wardrobe_catalogue;
    game::wardrobe::StoreUI store_ui;
    // Whether anything is in reach of USE (the touch USE button shows only then).
    bool use_available=false;
    double entered_at=-10;   // when the player last got in at a driver's door (GetTime)
#ifdef OUTLAND_STREETSCAPE
    game::streetscape::Motion street_motion;
    std::string boarding_id;
#endif
    int banner_turf=-1;float banner_time=0;   // the crew banner shows a few seconds on arriving
    float drive_hint=0;                       // the driving keys, shown for a while after getting in
    bool store_open=false;
    std::string store_status,store_prompt;
    // The motor trade (game::autos): Marnafto's pumps, the Meĥanikejo bays, the car lot's desk.
    game::autos::AutoMenu motor_menu;
    enum class MotorScreen{None,Pump,Workshop,Paint,Engine,Tires,Bumper,Dealer,Boats,Marina,Valet,Call,HomeGarage,Delivery,Depot,Plating,Gun,Tanks,Exhaust,Spoiler,Tint,Rims,Glow,
#ifdef OUTLAND_WORKSHOP
                           Builds,Estimate,Service,Performance,Style,
#endif
                           Livery,Suspension,Brakes,Horn};
    // The workshop's rows in order (then Repair).
    static constexpr std::array<MotorScreen,13> workshop_rows{MotorScreen::Paint,MotorScreen::Livery,MotorScreen::Engine,MotorScreen::Tires,
        MotorScreen::Suspension,MotorScreen::Brakes,MotorScreen::Bumper,MotorScreen::Exhaust,MotorScreen::Spoiler,MotorScreen::Tint,
        MotorScreen::Rims,MotorScreen::Glow,MotorScreen::Horn};
#ifdef OUTLAND_WORKSHOP
    int package_index=0;
#endif
    MotorScreen motor_screen=MotorScreen::None;
    std::vector<world::motor::Site> motor_sites;
    // The churches (game::culture::Faith): a word about each the first time the player walks up.
    std::vector<game::culture::Church> churches;
#ifdef OUTLAND_PARISH
    game::parish::Visit visit{};
    std::vector<bool> candles;
#endif
    int church_seen=-1;   // the church whose door the player stands at (-1: none)
    // Word gets around (game::culture::Gossip): the island's news, and what it says about the player.
    game::culture::Gossip gossip;std::string gossip_heard;
    // Street racing on the ring at night (game::racing): Fulmo and the boys at the Marnafto station.
    game::racing::StreetRace street_race;
    constexpr int race_bot=986000;
    bool race_cars_out=false,race_bots_out=false;
    // Ron and Dario on the phone (the campaign, in free play).
    game::campaign::Phone phone;
    // Sundays and feasts: the bells, and the faithful outside the nearest church.
    constexpr int crowd_bot=987000;
    int crowd_church=-1,crowd_size=0,crowd_green=0;bool crowd_candles=false;
    std::vector<Vector3> crowd_spots;
    game::culture::Service crowd_phase=game::culture::Service::None;
    std::vector<float> crowd_heading;   // leaving: the way each one walks home (degrees)
    // The service: the congregation inside the church (drawn in the pews), and the minister.
    int sermon_church=-1,sermon_people=0,sermon_green=0;
    float bell_clock=0;int feast_said_day=-1;
    Sound bell_sound{},ring_sound{};bool chimes_ready=false;
    int motor_site=-1,motor_served=-1;   // the site in use; one whose menu was closed (not again till the car leaves it)
    std::string motor_car;               // the car being served
    std::vector<game::autos::OwnedCar> owned_cars;   // the cars the player bought (this session's ids)
    // Storage (docs/storage.md): the marina whose kiosk's list is open (-1: none), the valet's call
    // (a stored car on its way to the player: its index in owned_cars, the seconds to go), and the
    // pause menu's CALL MY CAR, pressed.
    int marina_open=-1,valet_call=-1;float valet_call_in=0;bool call_pressed=false;
    std::vector<int> storage_rows;   // the open storage list's rows: an owned_cars index (-1: buy a boat)
    static constexpr int valet_fee=150;   // the valet's call: he drives a stored car to you
    bool owned_ready=false;
    float owned_sync=0;
    characters::AnimationController mannequin_pose;
    mannequin_pose.advance(characters::AnimationAction::Idle,0);
    std::array<bool,game::mafia::family_count> ranch_alarm{};
    std::vector<int> retired_bots;   // crews broken up in an earlier session: not drawn            // an outsider at the wheel of the Verda Mano GT (once a drive)
    game::casino::Poker poker;
    game::casino::PokerTable poker_table;
    bool poker_open=false;
    int poker_buy_in=0; // the wallet changes only when the player leaves (by the net win or loss)
    // Explore: the Policio's patrol cars and Hospitalo de Verda's ambulances.
    game::services::EmergencyServices services;
    bool respawn_at_hospital=false; // the player died in Explore: the ambulance took them in
    Vector3 death_at{};             // ...from here, to the nearest clinic or the hospital
