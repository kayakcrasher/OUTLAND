// Renderer::run(), part 03_setup_explore: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
    // Explore: the Stela Turo penthouse, for sale; once bought, home (sleep there, wake there).
    game::economy::Penthouse penthouse;
#ifdef OUTLAND_STELA
    game::stela::Lift stela_lift;
#endif
    bool was_in_penthouse=false;
    // Parkumejo Centra, the multi-storey car park downtown: cars drive on its decks and ramps, and the
    // mansion on its roof is for sale (game::economy::SkyMansion), with its own parking bay.
    world::garage::Site garage_site;
    bool garage_here=false,was_in_mansion=false,was_in_bay=false;
    // Kristala Turo (world::tower): its elevator between the lobby and the penthouse (a ride: the
    // screen dims, the floors count, the doors open on the other end), the penthouse for sale.
    world::tower::Site tower_site;
#ifdef OUTLAND_BANKA
    game::banka::Bank city_bank;
#endif
    bool tower_here=false,was_in_suite=false,lift_up=false;
    float lift_ride=-1;
    constexpr float lift_time=2.4F;
    // Homes for sale round the island (besides the penthouse): vacant while listed this session.
    std::vector<game::economy::Listing> homes_for_sale;
    std::vector<game::economy::Vacated> vacated_homes;
    const game::economy::Listing* home_here=nullptr;   // the listing the player stands in
    const game::economy::Listing* was_in_home=nullptr;
    game::ModeSession mode_session;
    game::PlayUI play_ui;
    game::economy::Economy economy;
#ifdef OUTLAND_COUNTERS
    game::counters::Staff staff;
    characters::AnimationController staff_pose;
#endif

    std::string economy_error;
    if(!economy.load(item_registry,character_root+"/assets/verda/economy/offers.tsv",economy_error))
        TraceLog(LOG_WARNING,"Economy unavailable: %s",economy_error.c_str());
    bool shop_open=false;
    const game::economy::Shop* current_shop=nullptr;
    std::string shop_status;
    game::GameMode queued_mode=game::GameMode::Home;
    // Time of day: Explore follows island life's clock, Battle Royale keeps fair afternoon light,
    // the Dev Lab sets the hour by hand (F6 / F7).
    float dev_hour=12.0F, last_daylight=1.0F;
    // Crime and the police (Explore): crimes queue up during the frame and are judged after it.
    game::law::Justice justice;
    struct QueuedCrime {game::law::CrimeKind kind;int victim;};
    std::vector<QueuedCrime> crimes;
    std::vector<game::ai::BotTracer> police_tracers;
    std::vector<world::sky::LightSource> scene_lights;
#ifdef OUTLAND_SKYLINE
    game::skyline::TowerGlow tower_glow;
#endif
#ifdef OUTLAND_ROKA
    bool roka_works=false;   // the works stand on this map: smoke, glow and skyline (game::roka)
    game::roka::NightLights roka_lights;
    world::ballpark::Site roka_park;    // the ballpark, with its terraces and chimneys (team -1: without)
    struct LitPerson { std::string id; Vector3 feet{}; float yaw{0}; const characters::AnimationController* anim{nullptr}; characters::BodyPose pose; };
    std::vector<LitPerson> roka_lit;    // this frame's crowd and players under its floodlights (kept, to reuse its memory)
    std::size_t roka_lit_count=0;
    double roka_scored=-1000;           // match_time of the home side's last run there
    const game::roka::NightLights::Models roka_model=[&](const std::string& path){return get_world_asset_model(path,character_registry);};
#endif
    std::size_t lit_asset_count=static_cast<std::size_t>(-1);
    game::sound::SoundBus sound_bus; // every noise on Verda this session, heard by bots, NPCs and residents
    double match_time=0;
    // Paul Acosta, "the walking man": Ruldomaro to the casino and the bar and home again (Explore).
    game::life::WalkingMan walking_man;
    // The Vakeroj on their ranches, their cattle and side-by-sides; the big rigs (Explore).
    game::ranch::Ranches ranches;
#ifdef OUTLAND_LUMA_PORT
    game::luma::Terminal terminal;
#endif
    game::freight::Freight freight;
    // The player's trailers (docs/trailers.md), and what HITCH would do with one now (for the
    // HUD's label and the touch button; "" nothing), and a touch on that button (read next frame).
    game::towing::Towing towing;
    std::string tow_action;
    bool tow_pressed=false;
    // Garaĝo Okcidenta (docs/garage.md): its roller door up (its owner near), and the boat picked
    // at the Boatfarejo while the delivery is chosen (a slip, or on a new trailer).
    std::array<float,world::home_garage::garages.size()> home_door{};   // how far each roller door is up (m)
    std::size_t home_choice=0;   // the garage whose keypad is open
    float home_service=0;
    std::string home_kept_note;   // the home whose one-car spot the player's car was last left in
    int boat_choice=-1;
    std::vector<characters::AnimationController> ranch_seats; // drivers' idle
    characters::AnimationController car_seat_pose;            // everyone else at a wheel
    // Outsiders: Paul Acosta, the Vakeroj, and an officer's backup (against a gang at war with the officer).
    mafio.set_outsiders([&](int a,int b,double now){
        if(endgame.ours(a) || endgame.ours(b)) return endgame.hostile(a,b);   // the parliament's guard, the occupiers
        if(routine.suspect(a) || routine.suspect(b)) return routine.hostile(a,b);   // a routine call's suspect: only the officer, only while he resists
        if(street.ours(a) || street.ours(b)) return street.hostile(a,b);            // a street event's bad guys: the player, while they fight
        const auto officer=[&](int id){return backup.officer(id) || cb_backup.officer(id) || (player_crew.partner()>=0 && id==player_crew.partner());};
        if(officer(a) || officer(b)) {
            const int gang=mafio.gang_of(officer(a) ? b : a);
            return gang>=0 && mafio.provoked(gang,now);
        }
        return walking_man.hostile_to(a,b,now) || ranches.hostile_to(a,b,now);});
    bot_drivers.reserve(std::string(game::life::WalkingMan::car_marker));
    bot_drivers.reserve("vehicle_spawn_sxs_");
    bot_drivers.reserve("vehicle_spawn_semi_");
    // A cattleman hat on a head (the crown from the body's pose): its band ~10 cm below the top.
    const auto draw_cowboy_hat=[&](const characters::HeldGun& head,const char* model="assets/verda/ranch/cowboy_hat.glb") {
        Model* hat=get_world_asset_model(model,character_registry);
        if(!hat || !head.hat) return;
        const Vector3 up=Vector3Normalize(head.crown_up);
        Vector3 forward=Vector3Subtract(head.crown_forward,Vector3Scale(up,Vector3DotProduct(head.crown_forward,up)));
        if(Vector3Length(forward)<1e-3F) return;
        forward=Vector3Normalize(forward);
        const Vector3 right=Vector3CrossProduct(up,forward);
        // A little back from the head-top joint (heads are deeper behind it), sized for hair.
        constexpr float size=1.12F;
        const Vector3 at=Vector3Subtract(Vector3Subtract(head.crown,Vector3Scale(up,.125F)),Vector3Scale(forward,.025F));
        Matrix m=MatrixIdentity();
        m.m0=right.x*size;m.m1=right.y*size;m.m2=right.z*size;
        m.m4=up.x*size;m.m5=up.y*size;m.m6=up.z*size;
        m.m8=forward.x*size;m.m9=forward.y*size;m.m10=forward.z*size;
        m.m12=at.x;m.m13=at.y;m.m14=at.z;
        rlPushMatrix();
        rlMultMatrixf(MatrixToFloat(m));
        DrawModel(*hat,{0,0,0},1,WHITE);
        rlPopMatrix();
    };
    // The Chief's peaked cap: navy crown, gold band and badge, black peak (built from parts).
    const auto draw_chief_cap=[&](const characters::HeldGun& head) {
        if(!head.hat) return;
        const Vector3 up=Vector3Normalize(head.crown_up);
        Vector3 forward=Vector3Subtract(head.crown_forward,Vector3Scale(up,Vector3DotProduct(head.crown_forward,up)));
        if(Vector3Length(forward)<1e-3F) return;
        forward=Vector3Normalize(forward);
        const Vector3 right=Vector3CrossProduct(up,forward);
        const Vector3 at=Vector3Subtract(Vector3Subtract(head.crown,Vector3Scale(up,.075F)),Vector3Scale(forward,.02F));
        Matrix m=MatrixIdentity();
        m.m0=right.x;m.m1=right.y;m.m2=right.z;m.m4=up.x;m.m5=up.y;m.m6=up.z;m.m8=forward.x;m.m9=forward.y;m.m10=forward.z;
        m.m12=at.x;m.m13=at.y;m.m14=at.z;
        rlPushMatrix();
        rlMultMatrixf(MatrixToFloat(m));
        const Color navy{22,36,84,255},gold{212,170,60,255},black{14,14,16,255};
        DrawCylinder({0,0,0},.112F,.112F,.065F,14,navy);                 // the band
        DrawCylinder({0,.018F,0},.1135F,.1135F,.022F,14,gold);            // gold braid
        DrawCylinder({0,.065F,.008F},.112F,.142F,.035F,14,navy);          // the crown, flaring out
        DrawCylinder({0,.1F,.008F},.142F,.142F,.008F,14,navy);
        rlPushMatrix();rlTranslatef(0,.006F,.1F);rlRotatef(-14,1,0,0);
        DrawCube({0,0,0},.2F,.012F,.085F,black);                         // the peak
        rlPopMatrix();
        DrawCube({0,.065F,.135F},.04F,.045F,.012F,gold);                 // the badge
        rlPopMatrix();
    };
    // Picolando's cap: a red baseball cap, the front panel white with a little pizza on it, a red peak.
    const auto draw_picolando_cap=[&](const characters::HeldGun& head) {
        if(!head.hat) return;
        const Vector3 up=Vector3Normalize(head.crown_up);
        Vector3 forward=Vector3Subtract(head.crown_forward,Vector3Scale(up,Vector3DotProduct(head.crown_forward,up)));
        if(Vector3Length(forward)<1e-3F) return;
        forward=Vector3Normalize(forward);
        const Vector3 right=Vector3CrossProduct(up,forward);
        const Vector3 at=Vector3Subtract(Vector3Subtract(head.crown,Vector3Scale(up,.07F)),Vector3Scale(forward,.02F));
        Matrix m=MatrixIdentity();
        m.m0=right.x;m.m1=right.y;m.m2=right.z;m.m4=up.x;m.m5=up.y;m.m6=up.z;m.m8=forward.x;m.m9=forward.y;m.m10=forward.z;
        m.m12=at.x;m.m13=at.y;m.m14=at.z;
        rlPushMatrix();
        rlMultMatrixf(MatrixToFloat(m));
        const Color red{206,32,28,255},dark{150,22,20,255},white{244,242,236,255},cheese{255,210,70,255},pepperoni{168,34,28,255};
        DrawCylinder({0,0,0},.113F,.11F,.045F,14,red);                  // the band
        DrawCylinder({0,.045F,0},.11F,.075F,.045F,14,red);              // the crown, rounding over
        DrawCylinder({0,.09F,0},.075F,.02F,.022F,14,red);
        DrawSphere({0,.113F,0},.014F,dark);                             // the button on top
        rlPushMatrix();rlTranslatef(0,.05F,.095F);rlRotatef(-18,1,0,0);
        DrawCube({0,0,0},.11F,.075F,.012F,white);                       // the front panel
        DrawCylinder({0,0,.007F},.022F,.022F,.004F,10,cheese);          // the pizza on it
        DrawCube({-.008F,.006F,.01F},.007F,.007F,.003F,pepperoni);
        DrawCube({.009F,-.005F,.01F},.007F,.007F,.003F,pepperoni);
        rlPopMatrix();
        rlPushMatrix();rlTranslatef(0,.008F,.13F);rlRotatef(-10,1,0,0);
        DrawCube({0,0,0},.19F,.012F,.09F,red);                          // the peak
        DrawCube({0,-.007F,0},.17F,.003F,.08F,dark);
        rlPopMatrix();
        rlPopMatrix();
    };
    // The occupiers' steel helmet: an olive shell over the crown with a rim (built from parts).
    const auto draw_helmet=[&](const characters::HeldGun& head) {
        if(!head.hat) return;
        const Vector3 up=Vector3Normalize(head.crown_up);
        Vector3 forward=Vector3Subtract(head.crown_forward,Vector3Scale(up,Vector3DotProduct(head.crown_forward,up)));
        if(Vector3Length(forward)<1e-3F) return;
        forward=Vector3Normalize(forward);
        const Vector3 right=Vector3CrossProduct(up,forward);
        const Vector3 at=Vector3Subtract(Vector3Subtract(head.crown,Vector3Scale(up,.085F)),Vector3Scale(forward,.015F));
        Matrix m=MatrixIdentity();
        m.m0=right.x;m.m1=right.y;m.m2=right.z;m.m4=up.x;m.m5=up.y;m.m6=up.z;m.m8=forward.x;m.m9=forward.y;m.m10=forward.z;
        m.m12=at.x;m.m13=at.y;m.m14=at.z;
        rlPushMatrix();
        rlMultMatrixf(MatrixToFloat(m));
        const Color olive{78,86,52,255},dark{52,58,36,255};
        DrawCylinder({0,0,0},.128F,.132F,.012F,16,dark);                // the rim
        DrawCylinder({0,.012F,0},.122F,.118F,.045F,16,olive);           // the sides
        DrawCylinder({0,.057F,0},.118F,.085F,.035F,16,olive);           // shoulder of the dome
        DrawCylinder({0,.092F,0},.085F,.02F,.03F,16,olive);             // the crown
        rlPopMatrix();
    };
    const auto krimulo_hostile=[&](int bot){return !mafio.active() || mafio.provoked(mafio.gang_of(bot),match_time) ||
        walking_man.hostile_to(bot,game::ai::BattleRoyaleBots::player_id,match_time) ||
        ranches.hostile_to(bot,game::ai::BattleRoyaleBots::player_id,match_time) ||
        endgame.hostile(bot,game::ai::BattleRoyaleBots::player_id);};

    // Combat feedback (numbers, kill marker, hurt flash and arrow, shake) and frag grenades.
    game::combat::CombatFeedback combat_feedback;
    game::combat::Grenades grenades;
    game::combat::SightMounts sight_mounts;            // the optic on each gun
    std::array<int,game::combat::attachments.size()> sight_seen{}; // bag counts last frame
    float health_seen=100;          // player health after the last combat step
    Vector3 hurt_from{};            // who hurt the player this step, if anyone in particular
    bool hurt_directional=false;
    std::vector<Vector3> pending_kills; // the player's kills this step (marked after the hits)
    Vector3 last_player_feet{};
    // Model assets resolve beside the executable first (packaged builds), then the working directory.
    world::physics::MeshCollisionLibrary::add_root(GetApplicationDirectory());
#ifdef OUTLAND_DEV_TOOLS
    // OUTLAND_COLLISION_AUDIT=1: load every catalog model through raylib and confirm the collision
    // mesh matches what is drawn (mesh order and bounds), then exit.
    if (const char* audit = std::getenv("OUTLAND_COLLISION_AUDIT"); audit && *audit == '1') {
        int checked = 0, mismatched = 0, knocked = 0;
        const creator::CreatorAssetRegistry catalog;
        for (const auto& asset : catalog.assets()) {
            const auto* shape = world::physics::MeshCollisionLibrary::get(asset.model_path);
            if (!shape) continue;
            // What the game draws for it (its replacement, if a feature swaps it), as the renderer and the
            // model cache resolve it; the bank is drawn whole near by (game::banka).
            std::string drawn = drawn_model_path(asset.model_path);
#ifdef OUTLAND_POLICE_HQ
            if (drawn == "assets/verda/city/civic/police_hq.glb") drawn = "assets/police-hq/cefejo.glb";
#endif
#ifdef OUTLAND_BANKA
            if (drawn == game::banka::bank) drawn = game::banka::full;
#endif
            const std::string packaged = std::string(GetApplicationDirectory()) + drawn;
            Model model = LoadModel((FileExists(packaged.c_str()) ? packaged : drawn).c_str());
            const auto bounds = GetModelBoundingBox(model);
            const bool same = model.meshCount == static_cast<int>(shape->mesh_knocked_out.size()) &&
                Vector3Distance(bounds.min, shape->source_min) < .01F && Vector3Distance(bounds.max, shape->source_max) < .01F;
            if (!same) {
                ++mismatched;
                TraceLog(LOG_WARNING, "COLLISION AUDIT mismatch %s (drawn: %s): meshes %d/%zu bounds (%.2f %.2f %.2f)-(%.2f %.2f %.2f) vs (%.2f %.2f %.2f)-(%.2f %.2f %.2f)",
                    asset.model_path.c_str(), drawn.c_str(), model.meshCount, shape->mesh_knocked_out.size(), bounds.min.x, bounds.min.y, bounds.min.z,
                    bounds.max.x, bounds.max.y, bounds.max.z, shape->source_min.x, shape->source_min.y, shape->source_min.z,
                    shape->source_max.x, shape->source_max.y, shape->source_max.z);
            }
            knocked += shape->knocked_out > 0;
            ++checked;
            UnloadModel(model);
        }
        TraceLog(LOG_INFO, "COLLISION AUDIT: %d models checked, %d mismatched, %d with windows knocked out", checked, mismatched, knocked);
        // (Not CloseWindow() here: what this function set up before the audit is released on the way
        // out and needs the window's graphics context - closing it first crashed, BUG-020.)
        return;
    }
#endif
    game::life::LifeSimulation island_life;
    // Esperanto signage and the flag. Rebuilt when a mode starts and after Creator edits.
    game::culture::SignRenderer sign_renderer;
    sign_renderer.load(GetApplicationDirectory());
    // La Verda Mano's clothes (tools/generate_gang_outfits.py), worn on Character_05's body: the
    // foot soldiers' white shirt with the green hand, the officers' charcoal suit and green tie.
    // Every other gang in its own colours (gang_<n>_soldato/kapo): easy to pick out on the street.
    struct Outfits {
        Texture2D soldato{}, kapo{}, occupier{}, clerk{}, armo{}, picolando{};   // picolando: the pizza clerks' red polo   // clerk: Armilejo's fatigues (tools/generate_verdan_outfits.py); armo: the Armo shirt
        std::array<Texture2D,5> gang_soldato{},gang_kapo{};
        std::array<Texture2D,5> team{};   // La Verda Basballigo's jerseys (players and fans alike)
        ~Outfits() {
            if(soldato.id) UnloadTexture(soldato);
            if(occupier.id) UnloadTexture(occupier);
            if(clerk.id) UnloadTexture(clerk);
            if(picolando.id) UnloadTexture(picolando);
            if(armo.id) UnloadTexture(armo);
            for(auto& t:team) if(t.id) UnloadTexture(t);
            if(kapo.id) UnloadTexture(kapo);
            for(auto* set:{&gang_soldato,&gang_kapo}) for(auto& t:*set) if(t.id) UnloadTexture(t);
        }
    } outfits;
    constexpr const char* outfit_body="character_05";
    {
        const auto load_outfit=[](const char* path) {
            const std::string packaged=std::string(GetApplicationDirectory())+path;
            Texture2D t=LoadTexture(FileExists(packaged.c_str()) ? packaged.c_str() : path);
            if(t.id) {GenTextureMipmaps(&t);SetTextureFilter(t,TEXTURE_FILTER_TRILINEAR);}
            return t;
        };
        outfits.soldato=load_outfit("assets/verda/characters/outfits/verda_mano_soldato.png");
        outfits.kapo=load_outfit("assets/verda/characters/outfits/verda_mano_kapo.png");
        outfits.occupier=load_outfit("assets/verda/characters/outfits/rusa_soldato.png");   // the occupiers' camouflage
        outfits.clerk=load_outfit("assets/verda/characters/outfits/armilejo_clerk.png");
        outfits.picolando=load_outfit("assets/verda/characters/outfits/picolando_clerk.png");
        outfits.armo=load_outfit("assets/verda/characters/outfits/armo_shirt.png");
        for(int k=0;k<5;++k) outfits.team[static_cast<std::size_t>(k)]=load_outfit(TextFormat("assets/verda/characters/outfits/team_%d_jersey.png",k));
        for(int g=1;g<5;++g) {
            outfits.gang_soldato[static_cast<std::size_t>(g)]=load_outfit(TextFormat("assets/verda/characters/outfits/gang_%d_soldato.png",g));
            outfits.gang_kapo[static_cast<std::size_t>(g)]=load_outfit(TextFormat("assets/verda/characters/outfits/gang_%d_kapo.png",g));
        }
    }
    // A gang member's clothes (by gang and rank).
    const auto gang_outfit=[&](int gang,bool officer)->unsigned int {
        if(gang==0) return officer ? outfits.kapo.id : outfits.soldato.id;
        if(gang<1 || gang>4) return 0U;
        return officer ? outfits.gang_kapo[static_cast<std::size_t>(gang)].id : outfits.gang_soldato[static_cast<std::size_t>(gang)].id;
    };
    // The Verdans (game::life::Verdans): the cast, their clothes, and who the player knows.
    std::vector<game::life::Verdan> verdans;
    {
        std::string error;
        if(!game::life::load_verdans(character_root+"/assets/verda/characters/verdans.tsv",verdans,error)) {
            TraceLog(LOG_WARNING,"OUTLAND %s",error.c_str());verdans.clear();
        }
    }
#ifdef OUTLAND_ARCADE
    {
        std::vector<game::life::Verdan> extra;
        std::string error;
        if(game::life::load_verdans(character_root+"/assets/arcade/residents.tsv",extra,error))
            verdans.insert(verdans.end(),extra.begin(),extra.end());
        else TraceLog(LOG_WARNING,"Market Street: %s",error.c_str());
    }
#endif
    struct VerdanOutfits {
        std::vector<Texture2D> textures;
        ~VerdanOutfits() {for(auto& t:textures) if(t.id) UnloadTexture(t);}
    } verdan_outfits;
    for(const auto& v:verdans) {
        Texture2D t{};
        if(!v.outfit.empty()) {
#ifdef OUTLAND_ARCADE
            const std::string path=character_root+(v.outfit.starts_with("verdan_arcade_") ?
                "/assets/arcade/" : "/assets/verda/characters/outfits/")+v.outfit+".png";
#else
            const std::string path=character_root+"/assets/verda/characters/outfits/"+v.outfit+".png";
#endif
            if(FileExists(path.c_str())) {t=LoadTexture(path.c_str());if(t.id) {GenTextureMipmaps(&t);SetTextureFilter(t,TEXTURE_FILTER_TRILINEAR);}}
        }
        verdan_outfits.textures.push_back(t);
    }
    game::life::Acquaintances acquaintances;
    std::string acquaintances_path,acquaintances_saved;
    // The Verdan a resident is, if any.
    const auto verdan_of=[&](const game::life::Resident& r)->const game::life::Verdan* {
        return r.verdan>=0 && r.verdan<static_cast<int>(verdans.size()) ? &verdans[static_cast<std::size_t>(r.verdan)] : nullptr;
    };
    const auto outfit_texture=[&](const std::string& outfit)->unsigned int {
        if(outfit=="verda_mano_soldato") return outfits.soldato.id;
        if(outfit=="verda_mano_kapo") return outfits.kapo.id;
        if(outfit=="armo_shirt") return outfits.armo.id;
        return 0U;
    };
    std::size_t signed_world=static_cast<std::size_t>(-1);
    const auto world_size=[&]{
        std::size_t n=0;
        for(const auto& settlement:verda_region.settlements()) n+=settlement.assets.size()+settlement.buildings.size()+settlement.gameplay_markers.size();
        return n;
    };
    const auto rebuild_signs=[&]{
        world::physics::MeshCollisionLibrary::preload(verda_region);
        auto signage=game::culture::build_signage(verda_region,island_life.island().places.empty() ?
            game::life::build_island(verda_region,&character_registry) : island_life.island());
        // Vestaĵejo Verda's board over its windows.
        if(clothing_store) {
            std::erase_if(signage.signs,[&](const game::culture::Sign& sign){return sign.place==clothing_store->place_id;});
            game::culture::Sign sign;
            sign.kind=game::culture::SignKind::Shopfront;
            sign.place=clothing_store->place_id;
            sign.position=clothing_store->sign;
            sign.yaw=clothing_store->yaw+180;   // the face looks out of the shop front
            sign.max_width=clothing_store->width*.7F;
            sign.front={{"VESTAĴEJO VERDA",.36F},{"VESTOJ · ĈAPELOJ · KOSTUMOJ",.17F}};
            sign.board=Color{0,96,52,255};sign.ink=Color{255,244,214,255};
            signage.signs.push_back(std::move(sign));
        }
        // The highway gantries at downtown's ends: a green board over each carriageway, facing the
        // traffic under it (traffic keeps right: southbound at -x, northbound at +x).
        for(const auto& town:verda_region.settlements())
            for(const auto& a:town.assets) {
                if(!a.model_path.ends_with("highway_gantry.glb")) continue;
                const bool north=a.position.z<0;
                const auto board=[&](float x,float yaw,const char* top,const char* bottom) {
                    game::culture::Sign sign;
                    sign.kind=game::culture::SignKind::Distance;
                    sign.place=a.id;
                    sign.position={x,a.position.y+7.75F,a.position.z+(yaw>90 ? -.62F : .62F)};
                    sign.yaw=yaw;
                    sign.max_width=7.2F;
                    sign.front={{top,.62F},{bottom,.42F}};
                    sign.board=Color{0,106,62,255};sign.ink=WHITE;
                    signage.signs.push_back(std::move(sign));
                };
                if(north) {
                    board(-5.4F,180,"BONVENON AL VERDA","CENTRO · PARLAMENTO");
                    board(5.4F,0,"ESPERA  1,5 km","NORDO ·  RINGVOJO");
                } else {
                    board(5.4F,0,"BONVENON AL VERDA","CENTRO · STELA TURO");
                    board(-5.4F,180,"SUDA HAVENO  1,6 km","SUDO ·  RINGVOJO");
                }
            }
        // Commercial fronts belong to culture::shopfronts. Only station platforms need extra boards.
        for(const auto& town:verda_region.settlements())
            for(const auto& a:town.assets) {
                if(!a.model_path.ends_with("north/l_station.glb")) continue;
                // The model's own origin (the asset stands at its bounds' centre).
                Vector3 origin=a.position;
                const float yaw=a.rotation_y*DEG2RAD;
                if(const auto* mesh=world::physics::MeshCollisionLibrary::get(a.model_path)) {
                    const float cx=(mesh->source_min.x+mesh->source_max.x)*.5F,cz=(mesh->source_min.z+mesh->source_max.z)*.5F;
                    origin.x-=cx*std::cos(yaw)+cz*std::sin(yaw);origin.z-=-cx*std::sin(yaw)+cz*std::cos(yaw);origin.y-=mesh->source_min.y;
                }
                const auto local=[&](float x,float y,float z) {return Vector3{origin.x+x*std::cos(yaw)+z*std::sin(yaw),origin.y+y,origin.z-x*std::sin(yaw)+z*std::cos(yaw)};};
                game::culture::Sign sign;
                sign.kind=game::culture::SignKind::Shopfront;
                sign.place=a.id;
                // The nearest of the line's stations; a board over each platform, facing the tracks.
                std::string name="CENTRO";
                float best=1e9F;
                for(const auto& st:world::north::stations) {
                    const float d=std::hypot(st.at.x-origin.x,st.at.y-origin.z);
                    if(d<best) {best=d;name=st.name;for(auto& ch:name) ch=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));}
                }
                for(const float side:{-1.0F,1.0F}) {
                    auto board=sign;
                    board.place=a.id+(side<0 ? "_a" : "_b");
                    // Along the back railing (the platform runs 3.9-6.9 m out), short of the stair's landing
                    // at the +Z end: read from across the tracks and from the trains. (In mid-platform, at
                    // 5.4 m, it hung at head height right where riders wait, and from its own platform
                    // you saw only its blank back, a big green slab blocking the view - BUG-017.)
                    // Sat on the railing (its top 1.1 m up), low enough that the camera, behind a rider
                    // standing on the platform, looks over it rather than into its face.
                    board.position=local(side*6.7F,world::north::l_platform+1.65F,-3.0F);
                    board.yaw=a.rotation_y+(side<0 ? 90.0F : 270.0F);   // (faces across, toward the tracks)
                    board.max_width=5.0F;
                    board.front={{name,.5F},{"LA LEVITA · ĈIRKAŬ LA URBO",.2F}};
                    board.back=board.front;   // (and the name for the street below)
                    board.board=Color{18,60,44,255};board.ink=WHITE;
                    signage.signs.push_back(std::move(board));
                }
            }
        // VENDATA boards in front of the homes for sale.
        for(const auto& home:homes_for_sale) {
            if(game::economy::owns(loot_session.economy(),home) || home.price<=0) continue;   // (Ron's is not for sale)
            game::culture::Sign sign;
            sign.kind=game::culture::SignKind::Shopfront;
            sign.place=home.id;
            const float ground=home.house ? world::terrain::TerrainHeight::sample(home.board.x,home.board.z) : home.centre.y;
            sign.position={home.board.x,ground+1.75F,home.board.z};
            sign.yaw=home.yaw+180;   // facing the street
            sign.max_width=1.6F;
            sign.front={{"VENDATA",.26F},{TextFormat("%lld kr",static_cast<long long>(home.price)),.2F}};
            sign.board=Color{176,32,36,255};sign.ink=WHITE;
            signage.signs.push_back(std::move(sign));   // its post is drawn with the world (below)
        }
        sign_renderer.set(std::move(signage));
        signed_world=world_size();
    };
    wardrobe_catalogue.build(character_registry);
    // The pubs' and the lived-in homes' furniture, and Vestaĵejo Verda, as ordinary world assets
    // ("furnish_*"; they collide like any prop). Rebuilt with island life each session.
#ifdef OUTLAND_REPAIRS
    game::repairs::Jukeboxes jukeboxes;
#endif
    const auto furnish_island=[&]{
        for(auto& town:verda_region.runtime_settlements())
            std::erase_if(town.assets,[](const world::WorldAsset& a){return a.id.starts_with("furnish_");});
        clothing_store.reset();
        const auto& places=island_life.places();
        auto& towns=verda_region.runtime_settlements();
        int capital=-1;
        for(std::size_t t=0;t<towns.size();++t) if(towns[t].id=="capital_verda") capital=static_cast<int>(t);
        const auto* site=capital>=0 ? game::interiors::store_site(places,capital,towns[static_cast<std::size_t>(capital)].center) : nullptr;
        // Every home somebody lives in is furnished; homes for sale stand empty.
        std::vector<bool> lived_in(places.size(),false);
        for(const auto& r:island_life.residents()) if(r.home>=0 && r.home<static_cast<int>(places.size())) lived_in[static_cast<std::size_t>(r.home)]=true;
        auto pieces=game::interiors::furnish(places,[](float x,float z){return world::terrain::TerrainHeight::sample(x,z);},site ? site->id : std::string(),&lived_in);
        // The hidden stash, in an empty house, until the player has taken it.
        {
            std::vector<std::string> listed;
            for(const auto& home:homes_for_sale) listed.push_back(home.building);
            stash=game::interiors::stash_site(places,lived_in,[](float x,float z){return world::terrain::TerrainHeight::sample(x,z);},listed);
            if(stash) {
                TraceLog(LOG_INFO,"OUTLAND stash in %s at %.1f %.1f",stash->place_id.c_str(),stash->at.x,stash->at.z);
                if(!game::economy::Stash::taken(loot_session.economy())) pieces.push_back(stash->bag);
            }
        }
        if(site) {
            clothing_store=game::interiors::clothing_store(*site,std::max(0,static_cast<int>(wardrobe_catalogue.looks().size())-1));
            pieces.insert(pieces.end(),clothing_store->pieces.begin(),clothing_store->pieces.end());
        }
        // The homes the player owns come furnished - and Ron's, who lives in his.
        for(const auto& home:homes_for_sale) if(!home.furnished && (game::economy::owns(loot_session.economy(),home) ||
            (ron_home>=0 && &home-homes_for_sale.data()==ron_home))) {
            const auto furniture=game::interiors::furnish_home(game::economy::place_of(home),home.centre.y);
            pieces.insert(pieces.end(),furniture.begin(),furniture.end());
        }
#ifdef OUTLAND_COUNTERS
        // A counter in the shops that have none, for the attendant to stand behind.
        {
            const auto desks=game::counters::desks(staff);
            pieces.insert(pieces.end(),desks.begin(),desks.end());
        }
#endif
        int pubs=0,homes=0;
        for(std::size_t k=0;k<places.size();++k) {
            const auto& place=places[k];
            if(site && place.id==site->id) continue;
            if(place.kind==game::life::PlaceKind::Pub && game::interiors::shell_of(place)!=game::interiors::Shell::None) ++pubs;
            else if(game::interiors::furnished_home(place) && lived_in[k]) {
                if(++homes<=2 || game::interiors::shell_of(place)==game::interiors::Shell::House)
                    TraceLog(LOG_INFO,"OUTLAND furnished home %s at %.0f %.0f",place.id.c_str(),place.interior.x,place.interior.z);
            }
        }
        std::size_t n=0;
        for(const auto& piece:pieces) {
            // Into the nearest town's assets (they draw and collide with it).
            std::size_t near=0;
            for(std::size_t t=1;t<towns.size();++t)
                if(Vector3Distance(towns[t].center,piece.at)<Vector3Distance(towns[near].center,piece.at)) near=t;
            world::WorldAsset asset;
            asset.id="furnish_"+std::to_string(++n);
            asset.type=world::AssetType::Sign;
            asset.model_path=piece.model;
            asset.position=piece.at;
            asset.rotation_y=piece.yaw;
            asset.size=game::interiors::footprint(piece.model);
            asset.collision=piece.solid;
            if(!towns.empty()) towns[near].assets.push_back(std::move(asset));
        }
#ifdef OUTLAND_REPAIRS
        jukeboxes.collect(verda_region);
#endif
        world::physics::MeshCollisionLibrary::preload(verda_region);
        world::physics::WorldCollision::invalidate_index();
        static_world.invalidate();
        TraceLog(LOG_INFO,"OUTLAND furnished: %d pubs and %d homes, %d pieces%s",pubs,homes,static_cast<int>(n),
                 clothing_store ? TextFormat("; Vestaĵejo Verda in %s, door %.1f %.1f facing %.0f, %d mannequins",clothing_store->place_id.c_str(),
                     clothing_store->front.x,clothing_store->front.z,clothing_store->yaw+180,static_cast<int>(clothing_store->mannequins.size())) : "");
    };
    game::vehicles::VehicleRegistry vehicle_registry;
    std::string vehicle_error;
    if(!vehicle_registry.load((std::string(character_root)+"/assets/verda/vehicles/vehicle_manifest.tsv"),vehicle_error))
        TraceLog(LOG_ERROR,"Vehicle catalog: %s",vehicle_error.c_str());
    game::vehicles::VehicleSystem vehicles(vehicle_registry);
#ifdef OUTLAND_WATERFRONT
    const auto hold_key=[&](const std::string& id){return game::waterfront::key(owned_cars,id);};
    const auto hold_vehicle=[&](const std::string& id){return game::waterfront::current(owned_cars,id);};
#else
    const auto hold_key=[](const std::string& id)->const std::string& {return id;};
    const auto hold_vehicle=hold_key;
#endif
    const auto hold_room_of=[&](const std::string& boat) {
        const auto* a=vehicles.asset(verda_region,boat);
        const auto* d=a ? vehicles.definition(*a) : nullptr;
        return d && d->boat() ? game::fishing::hold_room(d->length) : 0;
    };
    game::vehicles::VehicleRenderer vehicle_renderer;
