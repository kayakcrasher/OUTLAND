// Renderer::run(), part 30_draw_setup: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // DRAW
        // ====================================================

#ifdef OUTLAND_DEV_TOOLS
        // The pictures for the asset drawer and the hotbar (the hotbar needs its eight from the start,
        // or it shows only the names).
        if (game_mode == game::GameMode::DevLab) asset_thumbnails.render_pending(character_registry, creator_touch_ui.inventory_open() ? 2 : 1);
#endif
        // ----------------------------------------------------
        // TIME OF DAY
        // ----------------------------------------------------
        float hour=12;
        switch(game_mode) {
            case game::GameMode::Explore:hour=island_life.empty() ? 12.0F : island_life.clock().hour();break;
            case game::GameMode::BattleRoyale:hour=15.5F;break;
            default:
                if(IsKeyPressed(KEY_F6)) dev_hour=std::fmod(dev_hour+23,24.0F);
                if(IsKeyPressed(KEY_F7)) dev_hour=std::fmod(dev_hour+1,24.0F);
                hour=dev_hour;break;
        }
#ifdef OUTLAND_DEV_TOOLS
        if(const char* forced=std::getenv("OUTLAND_DEV_HOUR")) hour=static_cast<float>(std::atof(forced));
#endif
        auto sky=world::sky::sky_at(hour);
        // Indoors at the bank, the police headquarters, Kristala Turo and the truck depot the lights are on after dark.
        float indoors=0;
#ifdef OUTLAND_SKYLINE
        if(tower_here) indoors=game::skyline::kristala::lit(tower_site,camera.position);
#endif
#ifdef OUTLAND_BANKA
        indoors=std::max(indoors,city_bank.lit(camera.position));
#endif
#ifdef OUTLAND_POLICE_HQ
        indoors=std::max(indoors,game::police_hq::lit(camera.position));
#endif
#ifdef OUTLAND_TRANSPORTO
        for(const auto& site:motor_sites) if(site.kind==world::motor::Kind::Depot) indoors=std::max(indoors,game::transporto::lit(site,camera.position));
#endif
        if(indoors*sky.lamps>0) sky.ambient=ColorLerp(sky.ambient,Color{255,240,214,255},indoors*sky.lamps);
        last_daylight=sky.daylight;
        {
            std::size_t assets=0;
            for(const auto& settlement:verda_region.settlements()) assets+=settlement.assets.size();
#ifdef OUTLAND_ROKA
            if(assets!=lit_asset_count) {roka_works=world::roka::installed(verda_region);roka_lights.rebuild(verda_region);roka_park=world::roka::park(verda_region);}
#endif
#ifdef OUTLAND_SKYLINE
            if(assets!=lit_asset_count) tower_glow.rebuild(verda_region);
#endif
            if(assets!=lit_asset_count) {
                scene_lights=world::sky::collect_lights(verda_region);lit_asset_count=assets;
#ifdef OUTLAND_LUMA_PORT
                for(const auto& town:verda_region.settlements()) for(const auto& a:town.assets) if(a.model_path==game::luma::crane_id)
                    for(const auto& f:game::luma::floodlights(a.position,a.rotation_y)) scene_lights.push_back({world::sky::LightKind::StreetLamp,f.bulb,f.ground,f.radius});
#endif
            }
            // Signs follow Creator edits once the builder is closed (a rebuild takes a moment).
            if(!creator_active && game_mode!=game::GameMode::Home && world_size()!=signed_world) rebuild_signs();
        }

        if(bench.enabled()) {
            bench.start();
            if(bench.recording()) {
                if(!bench_yaw_set) {bench_yaw=player.yaw;bench_yaw_set=true;}
                player.yaw=bench.yaw(bench_yaw);
            }
        }
        if(perf.enabled()) perf.mark(FrameStage::Simulation,GetTime());
        // The world is drawn at a scaled resolution and stretched to the screen; the HUD stays sharp.
        // The scale follows the frame rate unless OUTLAND_RENDER_SCALE fixes it.
        render_scale.update(GetFrameTime(),last_submit_seconds);
        world_draw_stats().models=world_draw_stats().meshes=0;
        // (In device pixels: on a HiDPI browser screen the canvas holds more pixels than the screen's
        // CSS size the HUD is laid out in.)
        const float scene_scale=direct_scene ? 1.0F : render_scale.scale();
        const int scene_width=std::max(64,static_cast<int>(static_cast<float>(GetRenderWidth())*scene_scale));
        const int scene_height=std::max(64,static_cast<int>(static_cast<float>(GetRenderHeight())*scene_scale));
        if(!direct_scene && (scene_target.id==0 || scene_target.texture.width!=scene_width || scene_target.texture.height!=scene_height)) {
            // (Only the target changes: the recorded roads, houses and trees are world-space meshes
            // and stay - re-recording them all at every resolution step froze the browser.)
            if(scene_target.id!=0) UnloadRenderTexture(scene_target);
            scene_target=LoadRenderTexture(scene_width,scene_height);
            SetTextureFilter(scene_target.texture,TEXTURE_FILTER_BILINEAR);
            // (At 24 bits: an unsized depth buffer is 16 on some drivers, and the land beat the roads.)
            if(IsRenderTextureValid(scene_target)) {
                static int reported=-1;
                const int depth=render::deepen_depth(scene_target);
                if(depth!=reported) {reported=depth;TraceLog(LOG_INFO,"RENDER: scene depth buffer %d bits",depth);}
            }
            if(!IsRenderTextureValid(scene_target) || !rlFramebufferComplete(scene_target.id)) {
                TraceLog(LOG_WARNING,"RENDER: the scene buffer is incomplete on this driver - drawing the world directly");
                UnloadRenderTexture(scene_target);
                scene_target={};
                direct_scene=true;
            }
        }
        if(!driving) {
            const Vector3 shake=combat_feedback.shake();
            camera.position=Vector3Add(camera.position,shake);camera.target=Vector3Add(camera.target,shake);
        }
        // Out of a LAN match with the side fighting on: over a teammate's shoulder.
        if(mode_session.squad_fighting())
            if(const auto* who=lan_play.find(static_cast<std::uint8_t>(std::max(0,spectate_slot)));who && who->known) {
                const float yaw=who->shown_yaw*DEG2RAD;   // their look (degrees)
                const Vector3 back{-std::sin(yaw),0,-std::cos(yaw)};
                const Vector3 look{who->shown.x,who->shown.y+1.6F,who->shown.z};
                camera.position=Vector3Add(look,Vector3Add(Vector3Scale(back,5.5F),{0,1.8F,0}));
                camera.target=look;
            }
        // The warden's tour: the camera glides from one view of the prison to the next.
        if(prison_tour.line>=0) {
            Vector3 eye{},look{};
            tour_shot(prison_tour.line,eye,look);
            const float k=1-std::exp(-dt*1.6F);
            prison_tour.eye=Vector3Lerp(prison_tour.eye,eye,k);prison_tour.look=Vector3Lerp(prison_tour.look,look,k);
            camera.position=prison_tour.eye;camera.target=prison_tour.look;
        }
#ifdef OUTLAND_DEV_TOOLS
        // Dev builds: OUTLAND_DEV_EYE="x,y,z,tx,ty,tz" holds the camera there (aerial screenshots).
        if(const char* eye=std::getenv("OUTLAND_DEV_EYE")) {
            Vector3 e{},t{};
            if(std::sscanf(eye,"%f,%f,%f,%f,%f,%f",&e.x,&e.y,&e.z,&t.x,&t.y,&t.z)==6) {camera.position=e;camera.target=t;}
        }
#endif
        // The parks' scoreboards: the line score as it stands (Linescore::box - the same runs as the
        // panel's), drawn into each board's texture before the scene.
        park_boards.on.fill(false);
        if(game::rules_for(game_mode).civilian_life && !league.fixtures().empty()) {
            using namespace game::sports;
            const double now=island_life.clock().minutes;
            for(int p=0;p<5;++p) {
                const auto& site=parks[static_cast<std::size_t>(p)];
                if(site.team<0 || Vector3DistanceSqr(site.origin,camera.position)>260*260) continue;
                const auto live=league.live(p,now);
                auto& face=park_boards.face[static_cast<std::size_t>(p)];
                if(face.id==0) face=LoadRenderTexture(640,200);
                park_boards.on[static_cast<std::size_t>(p)]=face.id!=0;
                if(face.id==0) continue;
                const Font& font=sign_renderer.font();
                const auto cell=[&](const std::string& text,float x,float y,float size,Color ink){
                    const float w=MeasureTextEx(font,text.c_str(),size,1).x;
                    DrawTextEx(font,text.c_str(),{x-w/2,y},size,1,ink);
                };
                const Color amber{255,206,84,255},white{238,240,232,255},dim{120,140,128,255};
                const auto upper=[](std::string n){for(auto& c:n) c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));return n;};
                // No game on: the home club's name and the league.
                if(live.phase==Phase::Quiet || live.fixture<0) {
                    const std::string key="idle";
                    if(park_boards.shows[static_cast<std::size_t>(p)]==key) continue;
                    park_boards.shows[static_cast<std::size_t>(p)]=key;
                    const auto& club=teams[static_cast<std::size_t>(site.team)];
                    BeginTextureMode(face);
                    ClearBackground(Color{14,30,22,255});
                    DrawRectangle(0,0,640,14,club.primary);DrawRectangle(0,186,640,14,club.secondary);
                    cell(upper(club.name),320,52,56,white);
                    cell("LA VERDA BASBALLIGO",320,124,28,amber);
                    EndTextureMode();
                    continue;
                }
                const auto& g=league.fixtures()[static_cast<std::size_t>(live.fixture)];
                const auto line=league.linescore(live.fixture);
                const double t=now-league.first_pitch_at(live.fixture);
                const auto box=line.box(t);
                // Seven innings on the board; extra ones as they start.
                int started=0;
                for(int k=0;k<static_cast<int>(box.away.size());++k) if(box.away[static_cast<std::size_t>(k)]>=0) started=k+1;
                const int columns=std::max(League::innings,started);
                const auto name=[&](int team){return upper(teams[static_cast<std::size_t>(team)].nick);};
                const std::string state=live.phase==Phase::Pregame ? TextFormat("FIRST PITCH %02d:%02d",static_cast<int>(League::first_pitch)/60,static_cast<int>(League::first_pitch)%60) :
                    live.phase==Phase::Over ? std::string(g.final ? "FINAL - LA FINALO" : "FINAL") :
                    TextFormat("%s %d   %d OUT",live.top ? "TOP" : "BOT",live.inning,std::min(live.outs,2));
                // What it shows, as text: redrawn only when that changes.
                std::string key=state+"|"+std::to_string(g.away)+"|"+std::to_string(g.home);
                for(const int r:box.away) key+=","+std::to_string(r);
                for(const int r:box.home) key+=";"+std::to_string(r);
                for(int k=0;k<2;++k) key+=TextFormat("/%d.%d.%d",box.runs[k],box.hits[k],box.errors[k]);
                if(park_boards.shows[static_cast<std::size_t>(p)]==key) continue;
                park_boards.shows[static_cast<std::size_t>(p)]=key;
                BeginTextureMode(face);
                ClearBackground(Color{14,30,22,255});
                const float name_w=214,col_w=std::min(40.0F,(640-name_w-150)/static_cast<float>(columns));
                for(int c=0;c<columns;++c) cell(std::to_string(c+1),name_w+col_w*(static_cast<float>(c)+.5F),6,28,dim);
                const float tx=name_w+col_w*static_cast<float>(columns)+4;
                cell("R",tx+23,6,28,amber);cell("H",tx+69,6,28,dim);cell("E",tx+115,6,28,dim);
                for(int row=0;row<2;++row) {
                    const bool home_row=row==1;
                    const float y=44+static_cast<float>(row)*54;
                    const auto& team=teams[static_cast<std::size_t>(home_row ? g.home : g.away)];
                    DrawRectangle(8,static_cast<int>(y),12,40,team.primary);
                    // The city's name, made to fit its column.
                    const std::string city=name(home_row ? g.home : g.away);
                    float size=38;
                    while(size>18 && MeasureTextEx(font,city.c_str(),size,1).x>name_w-34) size-=1;
                    DrawTextEx(font,city.c_str(),{26,y+20-size/2},size,1,white);
                    const auto& runs=home_row ? box.home : box.away;
                    for(int c=0;c<columns && c<static_cast<int>(runs.size());++c)
                        if(runs[static_cast<std::size_t>(c)]>=0) cell(std::to_string(runs[static_cast<std::size_t>(c)]),name_w+col_w*(static_cast<float>(c)+.5F),y+1,38,white);
                    const std::size_t k=home_row ? 1 : 0;
                    cell(std::to_string(box.runs[k]),tx+23,y+1,38,amber);
                    cell(std::to_string(box.hits[k]),tx+69,y+1,38,white);
                    cell(std::to_string(box.errors[k]),tx+115,y+1,38,white);
                }
                DrawRectangle(0,152,640,2,dim);
                cell(state,320,160,34,amber);
                EndTextureMode();
            }
        }
        if(direct_scene) BeginDrawing();
        else BeginTextureMode(scene_target);

        // The sky is drawn before the world, pre-divided by the ambient multiply that follows.
        ClearBackground(world::sky::before_multiply(sky.horizon,sky.ambient));
        DrawRectangleGradientV(0,0,scene_width,scene_height*3/5,world::sky::before_multiply(sky.zenith,sky.ambient),
            world::sky::before_multiply(sky.horizon,sky.ambient));

        // High in the drop everything is far away: a farther near plane keeps the depth buffer
        // precise enough that roads do not flicker through the ground below.
#ifdef OUTLAND_CITYFIX
#ifdef OUTLAND_ROKA
        const double usual_near=roka_works ? game::roka::near_plane(camera.position.x,camera.position.z,
            !player.third_person || ads_view_blend>0 || scoped,RL_CULL_DISTANCE_NEAR) : RL_CULL_DISTANCE_NEAR;
#else
        const double usual_near=RL_CULL_DISTANCE_NEAR;
#endif
        const double scene_near=cityfix::near_plane(camera.position.x,camera.position.z,
            !player.third_person || ads_view_blend>0 || scoped,
            dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed,usual_near);
        rlSetClipPlanes(scene_near,RL_CULL_DISTANCE_FAR);
#else
        rlSetClipPlanes(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed ? .6 : RL_CULL_DISTANCE_NEAR,RL_CULL_DISTANCE_FAR);
#endif
        render::shading_frame(sky);
        BeginMode3D(camera);
        render::shading_begin();

