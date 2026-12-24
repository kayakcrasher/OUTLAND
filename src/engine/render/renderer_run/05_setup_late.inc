// Renderer::run(), part 05_setup_late: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
    // The tank: about 25 km of driving in Explore (a bigger engine drinks more); Marnafto fills it.
    vehicles.bind_fuel([&](const std::string& id,float metres) {
        if(game_mode!=game::GameMode::Explore) return 0.0F;
        const auto* a=vehicles.asset(verda_region,id);
        // A big rig's tank goes four times as far (game::freight::Diesel).
        // Bigger tanks go further; a bigger diesel drinks a little more.
        if(a && a->model_path.find("semi_body")!=std::string::npos)
            return metres/(game::freight::Diesel::range_km*1000*a->vehicle.range)*(1+(std::max(1.0F,a->vehicle.power)-1)*.25F);
        return metres/25000.0F*(a ? std::max(1.0F,a->vehicle.power) : 1.0F);
    });
    const auto gang_name=[](int faction) -> std::string {
        return faction>=0 && faction<game::mafia::gang_count ? std::string(game::mafia::gangs[static_cast<std::size_t>(faction)].name) : std::string("?");
    };
    const auto faction_name=[&](int faction) -> std::string {
        if(faction<game::mafia::gang_count) return gang_name(faction);
        return "the "+territory.families()[static_cast<std::size_t>(faction-game::mafia::gang_count)].name+" family";
    };
    const auto faction_color=[&](int faction) -> Color {
        if(faction>=0 && faction<game::mafia::gang_count) return game::mafia::gangs[static_cast<std::size_t>(faction)].color;
        return Color{176,128,74,255};   // the ranching families: saddle brown
    };
    const auto player_gang=[&]{return career.state().side==game::career::Side::Gang ? career.state().gang : -1;};
    // What each home the player bought cost (not Ron's, not Dario's flat, not the stash).
    const auto home_prices=[&] {
        std::vector<std::int64_t> prices;
        const auto& wallet=loot_session.economy();
        for(const auto& id:wallet.properties) {
            if(id==game::economy::Stash::property_id) continue;
            if(id==world::home_garage::okcidenta.id) {prices.push_back(world::home_garage::okcidenta.price);continue;}
            if(id==game::economy::Penthouse::property_id) {prices.push_back(game::economy::Penthouse::price);continue;}
            if(id==game::economy::SkyMansion::property_id) {prices.push_back(game::economy::SkyMansion::price);continue;}
            if(id==game::economy::SkyPenthouse::property_id) {prices.push_back(game::economy::SkyPenthouse::price);continue;}
            for(std::size_t i=0;i<homes_for_sale.size();++i) {
                if(homes_for_sale[i].id!=id) continue;
                if(static_cast<int>(i)!=ron_home && static_cast<int>(i)!=dario_flat && static_cast<int>(i)!=lodging_home) prices.push_back(homes_for_sale[i].price);
                break;
            }
        }
        return prices;
    };
    // Where the player stands, as the chapters read it.
    const auto chapter_progress=[&] {
        game::campaign::Progress p;
        const auto& wallet=loot_session.economy();
        p.money=wallet.money;p.earned=stats.earned();p.km_driven=stats.km_driven();
        p.outfits=static_cast<int>(wallet.wardrobe.size());p.cars=static_cast<int>(std::count_if(wallet.cars.begin(),wallet.cars.end(),[](const std::string& c){return !game::towing::is_trailer_line(c);}));
        for(const auto& id:wallet.properties) {
            const bool given=(ron_home>=0 && ron_home<static_cast<int>(homes_for_sale.size()) && homes_for_sale[static_cast<std::size_t>(ron_home)].id==id) ||
                             (dario_flat>=0 && dario_flat<static_cast<int>(homes_for_sale.size()) && homes_for_sale[static_cast<std::size_t>(dario_flat)].id==id) ||
                             (lodging_home>=0 && lodging_home<static_cast<int>(homes_for_sale.size()) && homes_for_sale[static_cast<std::size_t>(lodging_home)].id==id) ||
                             id==game::economy::Stash::property_id || id==world::home_garage::okcidenta.id;
            if(!given) ++p.homes;
        }
        p.pizzas=pizza.deliveries();p.loads=std::max(stats.loads(),trucking.trips());p.jobs=career.state().jobs_done+(long_road.finished() ? 1 : 0);
        p.race_wins=campaign.race_wins;
        p.street=street.done();
        const auto side=career.state().side;
        p.road=side==game::career::Side::Trucker ? game::campaign::Road::Trucker : side==game::career::Side::Police ? game::campaign::Road::Cop :
               side==game::career::Side::Gang ? game::campaign::Road::Gang : game::campaign::Road::None;
        p.rank=side==game::career::Side::Civilian ? 0 : career.rank();
        p.task_force=career.state().task_force;p.outposts=career.state().outposts_built;p.rig=career.state().rig_issued;
        if(const int gang=player_gang();gang>=0) {p.towns=territory.towns_of(gang);p.rules_island=territory.rules_island(gang);}
        p.green_hand=player_gang()==0;p.met_ron=campaign.met_ron;p.room=campaign.room && !campaign.kicked_out;p.lodging=campaign.lodging;
        p.liberated=endgame.phase()==game::mafia::EndPhase::Free;
        // The rest, for the life ledger.
        p.pizza_grade=pizza.grade();p.pizza_streak=pizza.best_streak();p.pizza_parties=pizza.parties();
        p.truck_grade=game::freight::truck_grade(p.loads);
        p.brotherhood=side==game::career::Side::Trucker || career.state().rig_issued || career.state().union_raise>0;
        p.union_raise=career.state().union_raise;
        p.respect=career.state().respect;p.authority=career.state().authority;p.notoriety=career.state().notoriety;
        p.bones=career.state().bones;p.scores=career.state().scores;
        p.arrests=stats.arrests();p.km_walked=stats.km_walked();p.hours=stats.hours_played();
        for(const auto price:home_prices()) p.property_value+=price;
        return p;
    };
    // What reaches the news line on the screen (SETTINGS > Messages): the player's own business
    // (their race, their load, their turf, their job) unless messages are off; the island's
    // goings-on (feasts, the league) only on AUTO, and only once they've played a while - a
    // newcomer isn't told what's going on round Verda. Faction news (`tell`: gang raids, prison,
    // hit-and-runs, ballpark riots) shows only to those it concerns (a gang member, the police).
    // What isn't shown goes round as gossip.
    const auto show=[&](std::string text,float seconds,bool island=false,bool gossip=true) {
        const bool wanted=settings.news!=game::GameSettings::News::Off &&
            (!island || (settings.news==game::GameSettings::News::Auto && stats.hours_played()>=game::GameSettings::news_after_hours));
        if(wanted) {gang_news=std::move(text);gang_news_time=seconds;if(!gossip) gossip_heard=gang_news;}
        else if(gossip) quiet_news=std::move(text);
    };
    // Battle Royale: the record and the day's challenges and locker, from disk and back.
    const auto load_royale=[&]{
        br_record_path=game::inventory::LootSave::profile_path(map_path,game::GameMode::BattleRoyale)+".record";
        br_progress_path=game::inventory::LootSave::profile_path(map_path,game::GameMode::BattleRoyale)+".progress";
        br_record={};br_progress={};
        if(FileExists(br_record_path.c_str())) if(char* text=LoadFileText(br_record_path.c_str())) {
            if(!game::royale::Record::parse(text,br_record)) br_record={};
            UnloadFileText(text);
        }
        if(FileExists(br_progress_path.c_str())) if(char* text=LoadFileText(br_progress_path.c_str())) {
            if(!game::royale::Progression::parse(text,br_progress)) br_progress={};
            UnloadFileText(text);
        }
        br_progress.roll(game::royale::Progression::today());
        royale_loaded=true;
    };
    const auto save_royale=[&]{
        if(br_record_path.empty()) return;
        std::error_code made;
        std::filesystem::create_directories(std::filesystem::path(br_record_path).parent_path(),made);
        const auto record=br_record.serialise(),progress=br_progress.serialise();
        if(!SaveFileText(br_record_path.c_str(),const_cast<char*>(record.c_str()))) TraceLog(LOG_WARNING,"OUTLAND royale: could not save %s",br_record_path.c_str());
        if(!SaveFileText(br_progress_path.c_str(),const_cast<char*>(progress.c_str()))) TraceLog(LOG_WARNING,"OUTLAND royale: could not save %s",br_progress_path.c_str());
    };
    // Something toward the day's challenges (offline matches only); one completed pays its xp now.
    const auto challenge=[&](game::royale::ChallengeKind kind,int amount) {
        if(game_mode!=game::GameMode::BattleRoyale || lan_match || br_progress_path.empty()) return;
        br_progress.roll(game::royale::Progression::today());
        const auto done=br_progress.add(kind,amount);
        for(const auto& c:done) {
            br_record.xp+=c.xp;
            medal_calls.push_back({"CHALLENGE  "+c.text,c.xp,3.4F});
            br_challenge_lines.push_back(c.text+TextFormat("  +%d",c.xp));
        }
        if(!done.empty()) save_royale();
    };
    // The player's parachute in the locker's colour: the model's green panels repainted.
    const auto player_chute_model=[&](const std::string& id) -> Model* {
        const auto* look=game::royale::cosmetic(id);
        if(!look) return nullptr;
        if(!player_chute_loaded) {
            player_chute_loaded=true;
            const Model* shared=get_world_asset_model("assets/verda/aircraft/parachute.glb",character_registry);
            if(!shared || shared->meshCount<1) return nullptr;
            player_chute=LoadModel(TextFormat("%s/assets/verda/aircraft/parachute.glb",GetWorkingDirectory()));
            if(player_chute.meshCount<1 || !player_chute.meshes[0].colors) {UnloadModel(player_chute);player_chute={};return nullptr;}
            const auto& m=player_chute.meshes[0];
            player_chute_colours.assign(m.colors,m.colors+static_cast<std::size_t>(m.vertexCount)*4);
        }
        if(player_chute.meshCount<1) return nullptr;
        if(player_chute_colour!=id) {
            player_chute_colour=id;
            auto& m=player_chute.meshes[0];
            for(int v=0;v<m.vertexCount;++v) {
                const unsigned char* o=&player_chute_colours[static_cast<std::size_t>(v)*4];
                unsigned char* c=&m.colors[static_cast<std::size_t>(v)*4];
                c[0]=o[0];c[1]=o[1];c[2]=o[2];c[3]=o[3];
                if(o[1]<=o[0]+40) continue;   // the white panels and the black lines stay
                const float shade=static_cast<float>(o[1])/158.0F;
                Color paint=look->colour;
                if(look->rainbow) paint=ColorFromHSV(std::fmod(std::atan2(m.vertices[v*3],m.vertices[v*3+2])*RAD2DEG+360.0F,360.0F),.8F,1);
                c[0]=static_cast<unsigned char>(std::min(255.0F,paint.r*shade));
                c[1]=static_cast<unsigned char>(std::min(255.0F,paint.g*shade));
                c[2]=static_cast<unsigned char>(std::min(255.0F,paint.b*shade));
            }
            UpdateMeshBuffer(m,3,m.colors,m.vertexCount*4,0);
        }
        return &player_chute;
    };
    // The home screen's Battle Royale panel (level, the day's challenges, the LOCKER button), and the
    // locker itself: three columns, a row for each cosmetic.
    const auto royale_panel=[&](int w,int h) -> Rectangle {(void)h;return {static_cast<float>(w-390),112,370,370};};
    const auto locker_button=[&](int w,int h) -> Rectangle {const auto p=royale_panel(w,h);return {p.x+20,p.y+p.height-60,p.width-40,44};};
    const auto locker_entries=[&](game::royale::CosmeticKind kind) {
        std::vector<const game::royale::Cosmetic*> list{nullptr};   // the default first
        for(const auto& c:game::royale::cosmetics()) if(c.kind==kind) list.push_back(&c);
        return list;
    };
    const auto locker_row=[&](int column,int row,int w,int h) -> Rectangle {
        (void)h;
        const float cw=std::min(380.0F,(static_cast<float>(w)-80)/3);
        const float x0=(static_cast<float>(w)-3*cw-40)/2;
        return {x0+static_cast<float>(column)*(cw+20),150+static_cast<float>(row)*46,cw,40};
    };
    const auto locker_close=[&](int w,int h) -> Rectangle {return {static_cast<float>(w)/2-100,static_cast<float>(h)-86,200,48};};
    const auto default_name=[](game::royale::CosmeticKind kind) {
        return kind==game::royale::CosmeticKind::Hat ? "No hat" : kind==game::royale::CosmeticKind::Outfit ? "Your own clothes" : "Verda green";
    };
    const auto draw_royale_home=[&](int w,int h) {
        if(w<1150) return;
        const auto panel=royale_panel(w,h);
        DrawRectangleRounded(panel,.04F,8,Color{20,26,21,225});
        DrawRectangleRoundedLines(panel,.04F,8,Color{120,140,110,255});
        int y=static_cast<int>(panel.y)+16;
        const int x=static_cast<int>(panel.x)+20,width=static_cast<int>(panel.width)-40;
        DrawText("BATTLE ROYALE",x,y,20,RAYWHITE);
        const int level=br_record.level();
        DrawText(TextFormat("LEVEL %d",level),x+width-MeasureText(TextFormat("LEVEL %d",level),20),y,20,Color{255,206,80,255});
        y+=30;
        const float into=1-static_cast<float>(br_record.to_next())/static_cast<float>(std::max<std::int64_t>(1,br_record.step()));
        DrawRectangle(x,y,width,10,Color{40,46,40,255});
        DrawRectangle(x,y,static_cast<int>(width*std::clamp(into,0.0F,1.0F)),10,Color{255,196,70,255});
        y+=16;
        DrawText(TextFormat("%lld XP to level %d  ·  %d matches  ·  %d wins",static_cast<long long>(br_record.to_next()),level+1,br_record.matches,br_record.wins),x,y,13,Color{170,180,165,255});
        y+=30;
        DrawText("TODAY'S CHALLENGES",x,y,16,Color{140,210,255,255});
        y+=26;
        for(const auto& c:br_progress.challenges()) {
            DrawText(c.text.c_str(),x,y,14,c.done ? Color{120,230,150,255} : RAYWHITE);
            const char* xp=TextFormat("+%d XP",c.xp);
            DrawText(xp,x+width-MeasureText(xp,14),y,14,Color{255,206,80,255});
            y+=19;
            DrawRectangle(x,y,width-90,7,Color{40,46,40,255});
            DrawRectangle(x,y,static_cast<int>((width-90)*std::clamp(static_cast<float>(c.progress)/static_cast<float>(std::max(1,c.target)),0.0F,1.0F)),7,
                          c.done ? Color{120,230,150,255} : Color{140,210,255,255});
            const char* of=c.done ? "DONE" : c.kind==game::royale::ChallengeKind::DriveMetres ? TextFormat("%.1f / %d km",c.progress/1000.0F,c.target/1000) :
                TextFormat("%d / %d",c.progress,c.target);
            DrawText(of,x+width-MeasureText(of,12),y-3,12,Color{170,180,165,255});
            y+=24;
        }
        DrawText("New challenges every day.",x,y,12,Color{130,140,125,255});
        y+=26;
        // The next unlock.
        const game::royale::Cosmetic* next=nullptr;
        for(const auto& c:game::royale::cosmetics()) if(c.level>level) {next=&c;break;}
        // (The island's font: the names are Esperanto.)
        const Font& font=sign_renderer.font();
        std::string upcoming=next ? TextFormat("Next: level %d - %s",next->level,next->name.c_str()) : "Every unlock is yours.";
        // Kept inside the panel: the English gloss goes first, then letters.
        if(MeasureTextEx(font,upcoming.c_str(),14,1).x>330) if(const auto cut=upcoming.find(" (");cut!=std::string::npos) upcoming.erase(cut);
        while(upcoming.size()>4 && MeasureTextEx(font,upcoming.c_str(),14,1).x>330) upcoming.erase(upcoming.size()-4),upcoming+="...";
        DrawTextEx(font,upcoming.c_str(),{static_cast<float>(x),static_cast<float>(y)},14,1,Color{200,200,190,255});
        const auto b=locker_button(w,h);
        const bool hovered=CheckCollisionPointRec(GetMousePosition(),b);
        DrawRectangleRounded(b,.15F,8,hovered ? Color{80,100,72,240} : Color{38,45,38,230});
        DrawRectangleRoundedLines(b,.15F,8,WHITE);
        const char* label="LOCKER";
        DrawText(label,static_cast<int>(b.x+b.width/2)-MeasureText(label,20)/2,static_cast<int>(b.y)+12,20,RAYWHITE);
    };
    const auto draw_locker=[&](int w,int h) {
        DrawRectangle(0,0,w,h,Color{14,18,15,245});
        const char* title="LOCKER";
        DrawText(title,w/2-MeasureText(title,34)/2,40,34,RAYWHITE);
        const char* sub=TextFormat("Level %d  ·  worn in Battle Royale  ·  levels unlock more",br_record.level());
        DrawText(sub,w/2-MeasureText(sub,15)/2,84,15,Color{170,180,165,255});
        const int level=br_record.level();
        for(int column=0;column<3;++column) {
            const auto kind=static_cast<game::royale::CosmeticKind>(column);
            const auto head=locker_row(column,-1,w,h);
            DrawText(game::royale::cosmetic_kind_name(kind),static_cast<int>(head.x),static_cast<int>(head.y)+14,18,Color{140,210,255,255});
            const auto entries=locker_entries(kind);
            for(int row=0;row<static_cast<int>(entries.size());++row) {
                const auto* c=entries[static_cast<std::size_t>(row)];
                const auto r=locker_row(column,row,w,h);
                const bool locked=c && c->level>level;
                const bool worn=br_progress.loadout.slot(kind)==(c ? c->id : std::string());
                const bool hovered=!locked && CheckCollisionPointRec(GetMousePosition(),r);
                DrawRectangleRounded(r,.15F,6,worn ? Color{70,96,64,245} : hovered ? Color{52,64,50,240} : Color{30,36,31,235});
                DrawRectangleRoundedLines(r,.15F,6,worn ? Color{150,230,140,255} : locked ? Color{70,76,70,255} : Color{120,130,115,255});
                if(c && kind==game::royale::CosmeticKind::Chute) {
                    const Color swatch=c->rainbow ? ColorFromHSV(std::fmod(static_cast<float>(GetTime())*60,360.0F),.8F,1) : c->colour;
                    DrawRectangle(static_cast<int>(r.x)+10,static_cast<int>(r.y)+12,16,16,locked ? Fade(swatch,.3F) : swatch);
                } else if(!c && kind==game::royale::CosmeticKind::Chute) DrawRectangle(static_cast<int>(r.x)+10,static_cast<int>(r.y)+12,16,16,Color{0,158,72,255});
                const int tx=static_cast<int>(r.x)+(kind==game::royale::CosmeticKind::Chute ? 34 : 12);
                const std::string name=c ? c->name : default_name(kind);
                DrawTextEx(sign_renderer.font(),name.c_str(),{static_cast<float>(tx),r.y+10},17,1,locked ? Color{110,116,108,255} : RAYWHITE);
                const char* tag=locked ? TextFormat("LEVEL %d",c->level) : worn ? "WORN" : "";
                DrawText(tag,static_cast<int>(r.x+r.width)-MeasureText(tag,13)-10,static_cast<int>(r.y)+14,13,locked ? Color{200,150,90,255} : Color{150,230,140,255});
            }
        }
        const auto b=locker_close(w,h);
        DrawRectangleRounded(b,.15F,8,CheckCollisionPointRec(GetMousePosition(),b) ? Color{80,100,72,240} : Color{38,45,38,230});
        DrawRectangleRoundedLines(b,.15F,8,WHITE);
        DrawText("BACK",static_cast<int>(b.x+b.width/2)-MeasureText("BACK",20)/2,static_cast<int>(b.y)+14,20,RAYWHITE);
    };
    // The locker's clicks (true while it is open: the home screen underneath takes none).
    const auto locker_input=[&](int w,int h) {
        if(!royale_loaded) load_royale();
        const bool click=IsWindowFocused() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const Vector2 at=GetMousePosition();
        if(!locker_open) {
            if(click && w>=1150 && CheckCollisionPointRec(at,locker_button(w,h))) {locker_open=true;return true;}
            return false;
        }
        if(IsKeyPressed(KEY_ESCAPE) || (click && CheckCollisionPointRec(at,locker_close(w,h)))) {locker_open=false;save_royale();return true;}
        if(click)
            for(int column=0;column<3;++column) {
                const auto kind=static_cast<game::royale::CosmeticKind>(column);
                const auto entries=locker_entries(kind);
                for(int row=0;row<static_cast<int>(entries.size());++row)
                    if(CheckCollisionPointRec(at,locker_row(column,row,w,h))) {
                        const auto* c=entries[static_cast<std::size_t>(row)];
                        if(br_progress.wear(kind,c ? c->id : std::string(),br_record.level())) save_royale();
                    }
            }
        return true;
    };
    const auto tell=[&](std::string text,float seconds,bool involved) {
        if(involved) show(std::move(text),seconds);
        else quiet_news=std::move(text);
    };
    const auto underworld=[&]{return player_gang()>=0 || career.on_duty();};
    // Who a body fights for: a gang (its crew), a ranching family, or -1.
    const auto faction_of=[&](int bot) -> int {
        if(bot<0) return -1;
        if(mafio.active()) if(const int g=mafio.gang_of(bot);g>=0) return g;
        if(ranches.active()) if(const auto* v=ranches.vakero(bot)) return game::mafia::family_faction(v->ranch);
        return -1;
    };
    // Set while a bot's round is being applied (bot_world.world_damage): the hit is real, but it is
    // not the player's - nobody blames them for it (a rival's round through a Krimulo's windscreen
    // used to set his whole gang on the player) and no kill is theirs.
    bool bot_round=false;
    combat_world.bind_vehicles([&](Vector3 start,Vector3 end,bool occupants){return vehicles.trace(verda_region,start,end,occupants);},[&](const game::combat::BulletHit& hit,float amount){
        vehicles.damage(verda_region,hit,amount);vehicle_dirty=true;
        // Through the glass into a bot at the wheel.
        if((hit.kind==game::combat::HitKind::VehicleWindow || hit.kind==game::combat::HitKind::VehicleOccupant) &&
           hit.target>=0 && static_cast<std::size_t>(hit.target)<vehicles.vehicles().size()) {
            const int driver=bot_drivers.driver_of(vehicles.vehicles()[static_cast<std::size_t>(hit.target)].id);
            if(driver>=0 && mafio.active() && !bot_round) {mafio.provoke(driver,match_time);walking_man.provoke(driver,match_time);ranches.provoke(driver,match_time);}
            if(driver>=0 && br_bots.damage_bot(driver,amount*.8F,hit.position,match_time) && !bot_round) {
                pending_kills.push_back(hit.position);
                career.killed(faction_of(driver),vehicles.driver()!=nullptr);
                territory.killed(faction_of(driver),hit.position,player_gang());
            }
        }
    });
    // The player's damage to a person (bullets and grenades): bots, residents, police.
    // Returns true when it kills. Hurting a resident is a crime if anyone saw it.
    const auto damage_actor=[&](int actor,float damage,Vector3 attacker) -> bool {
        if(actor<0 || static_cast<std::size_t>(actor)>=npcs.actors().size()) return false;
        // Battle Royale bodies belong to their bot brains; everyone else is an NpcSystem actor.
        const auto& body=npcs.actors()[static_cast<std::size_t>(actor)];
        const Vector3 where=body.position;
        // The taser: darts on wires, about 10 m. A man it hits goes down and gives up - no wound.
        if(weapons.selected()==game::combat::WeaponId::Taser && !lan_match) {
            const Vector3 me{player.position.x,player.position.y-1,player.position.z};
            if(body.bot<0 || body.bot==chief_bot || Vector3Distance(me,where)>game::combat::taser_reach) return false;
            std::string said;
            if(routine.suspect(body.bot)) routine.stun(br_bots,said);
            else if(mafio.active() && mafio.gang_of(body.bot)>=0 && !callouts.escorting(body.bot)) {
                if(mafio.surrender(body.bot,br_bots)) said="Tased! He's down - USE to cuff him";
                else {mafio.hold(body.bot,true,br_bots);said="Tased! He's down for a few seconds - USE to arrest him";}
            } else return false;
            tased_until[body.bot]=match_time+tase_seconds;
            if(!said.empty()) {interaction_message=said;interaction_remaining=3;}
            gun_audio.kill_confirm();
            return false;
        }
        if(body.bot==chief_bot) {
            // Nobody shoots the Chief - unless the boss ordered it (THE BIG HIT).
            if(!chief.placed || career.job().kind!=game::career::JobKind::HitChief) return false;
            chief.health-=damage;
            if(chief.health>0) return false;
            npcs.set_bot(chief_bot,chief.at,chief.yaw,0,characters::NpcState::Dead);
            chief.placed=false;
            career.chief_killed();
            pending_kills.push_back(where);
            return true;
        }
        if(lan_match && game::lan::LanPlay::is_remote_body(body.bot)) {
            // Someone on the player's side: no friendly fire.
            if(teammate(game::lan::LanPlay::slot_of(body.bot))) return false;
            // Another player: the hit is theirs to take, and their death theirs to tell.
            if(lan.in_match()) lan.send(net::Msg::Hit,net::Hit{static_cast<std::int32_t>(lan.slot()),damage,attacker,static_cast<std::uint8_t>(weapons.selected())},
                                        game::lan::LanPlay::slot_of(body.bot));
            return false;
        }
        if(lan_match && lan.active() && !lan.hosting() && body.bot>=0 && game_mode==game::GameMode::BattleRoyale) {
            // A bot: the host runs them, and says whether this killed.
            if(lan.in_match()) lan.send(net::Msg::BotHit,net::BotHit{static_cast<std::uint16_t>(body.bot),damage,attacker},0);
            return false;
        }
        bool killed=false;
        if(body.bot>=0) {
            if(mafio.active()) mafio.provoke(body.bot,match_time); // hurt a Krimulo: the gang shoots back
            walking_man.provoke(body.bot,match_time);             // or Paul Acosta: so does he
            ranches.provoke(body.bot,match_time);                 // or a Vakero: the whole family
            killed=br_bots.damage_bot(body.bot,damage,attacker,match_time);
        }
        else if(npcs.damage(static_cast<std::size_t>(actor),damage,attacker)) {
            const auto& victim=npcs.actors()[static_cast<std::size_t>(actor)];
            killed=victim.health<=0;
            if(victim.resident>=0) crimes.push_back({victim.police ? game::law::CrimeKind::AttackOnPolice :
                victim.health<=0 ? game::law::CrimeKind::Murder : game::law::CrimeKind::Assault,victim.resident});
        }
        if(killed) pending_kills.push_back(where);
        if(killed && body.bot>=0) {
            const int victim=faction_of(body.bot);
            career.killed(victim,vehicles.driver()!=nullptr);
            territory.killed(victim,where,player_gang());
            // The Chief has not given the word on Verda City yet.
            if(const int vcrew=mafio.active() ? mafio.crew_of(body.bot) : -1;vcrew>=0 && career.serving() &&
               mafio.crews()[static_cast<std::size_t>(vcrew)].casino &&
               std::any_of(mafio.crews().begin(),mafio.crews().end(),[](const game::mafia::Crew& c){return !c.disbanded && !c.casino;}))
                career.warned_off_capital(match_time);
            // A rival gangster down on your own gang's turf: you defended the town.
            if(const int mine=player_gang();mine>=0 && victim>=0 && victim<game::mafia::gang_count && victim!=mine)
                if(const int turf=territory.turf_at(where);turf>=0) {
                    const auto& t=territory.turfs()[static_cast<std::size_t>(turf)];
                    if(t.ranch<0 && !t.cleared && t.owner==mine) {territory.defended(turf,mine);career.defended(t.name);}
                }
        }
        return killed;
    };
    combat_world.bind_actors([&](Vector3 start,Vector3 end) {
        const auto hit=npcs.trace_segment(start,end);
        return game::combat::BulletHit{hit.actor>=0 ? game::combat::HitKind::Npc : game::combat::HitKind::None,
            hit.fraction,hit.position,hit.normal,hit.actor,hit.headshot,hit.legs ? 2 : 0};
    },[&](int actor,float damage,Vector3 attacker) {damage_actor(actor,damage,attacker);});
    // The range's pop-up targets take real bullets.
    combat_world.bind_drill([&](Vector3 a,Vector3 b){return police_camp.trace(a,b);},[&](int target,bool head){police_camp.hit(target,head);});
    // Battle Royale bots see, walk and shoot through the same world as the player.
    game::ai::BotWorld bot_world;
    bot_world.environment.line_of_sight=[&](Vector3 a,Vector3 b){return !combat_world.trace_segment(a,b,false,false,true).hit();};
    bot_world.environment.move=[&](Vector3 current,Vector3 desired) {
        const int steps=std::max(1,static_cast<int>(std::ceil(Vector3Distance(current,desired)/.2F)));
        const auto origin=current;
        for(int i=1;i<=steps;++i) current=world::physics::WorldCollision::resolve_body_movement(
            current,Vector3Lerp(origin,desired,static_cast<float>(i)/steps),current.y,verda_region,.35F);
        current.y=world::physics::WorldCollision::ground_height(current,current.y,verda_region);
        return current;
    };
    bot_world.trace=[&](Vector3 a,Vector3 b){return combat_world.trace_segment(a,b,false,false,true);};
    // The bots' grenades bounce off the same walls, roofs and ground as the player's.
    bot_world.grenade_world.collide=[&](Vector3 a,Vector3 b,Vector3& point,Vector3& normal) {
        const auto hit=combat_world.trace_segment(a,b,false,false,true);
        if(!hit.hit()) return false;
        point=hit.position;normal=hit.normal;return true;
    };
    bot_world.sounds=&sound_bus;
    // Walkable-space graph shared by bots and NPCs. Exploring new ground is spread over frames
    // (cell budget per search) and at most two searches run per frame across every mover.
    world::navigation::NavGrid nav_grid(verda_region);
    nav_grid.set_max_new_cells(250);
    nav_grid.set_max_expansions(8000);
    int nav_searches_this_frame=0;
    bool nav_was_building=false;
    const world::navigation::PathFinder nav_finder=[&](Vector3 from,Vector3 to,world::navigation::NavPath& path) {
        if(nav_searches_this_frame>=2) return false;
        ++nav_searches_this_frame;
        return nav_grid.find_path(from,to,path);
    };
    bot_world.environment.find_path=nav_finder;
    npcs.set_path_finder(nav_finder);
    bot_world.world_damage=[&](const game::combat::BulletHit& hit,float amount,Vector3 from) {
        if(hit.kind==game::combat::HitKind::Vehicle || hit.kind==game::combat::HitKind::VehicleWindow ||
            hit.kind==game::combat::HitKind::VehicleOccupant) {bot_round=true;combat_world.damage_hit(hit,amount,from);bot_round=false;}
    };
    float recoil_pitch = 0.0F, recoil_yaw = 0.0F;
    float fp_aim_blend = 0.0F, crouch_blend = 0.0F, ads_view_blend = 0.0F;
    float recoil_debt = 0.0F, recoil_settle = 0.0F, recoil_quiet = 0.0F; // climb owed back after a burst
    bool trigger_ready = false;

    Camera3D camera{};

    camera.up = {
        0.0F,
        1.0F,
        0.0F
    };

    camera.fovy = 70.0F;
    camera.projection =
        CAMERA_PERSPECTIVE;

#ifdef OUTLAND_STAIRS
    game::stairs::Motion stair_motion;
#endif
    constexpr float walk_speed =
        6.0F;

    constexpr float sprint_speed =
        10.0F;

    constexpr float gravity =
        22.0F;

    constexpr float jump_speed =
        8.5F;

    if(bench.enabled()) queued_mode=bench.royale() ? game::GameMode::BattleRoyale : game::GameMode::Explore;
