// Renderer::run(), part 35_menu: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // MENU (pause, settings, controls, save, quit); N still mutes.
        DrawRectangleRec(audio_button, Fade(BLACK, 0.60F));
        DrawText(touch_ui ? "MENU" : "MENU · ESC", screen_width - 165, 53, 14, RAYWHITE);
        if(environment_audio.ready() && environment_audio.muted()) DrawText("MUTED", screen_width - 62, 53, 14, Color{230,120,100,255});
        if(game_mode!=game::GameMode::DevLab) {
            const auto map_button=game::MapScreen::map_button(screen_width,screen_height);
            DrawRectangleRec(map_button,Fade(BLACK,.60F));
            DrawText(touch_ui ? "MAP" : "MAP · M",static_cast<int>(map_button.x)+14,53,14,RAYWHITE);
            if(game::rules_for(game_mode).civilian_life && !map_screen.is_open() && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()))
                build_mode.draw_hud(player_builds,screen_width,screen_height,touch_ui);
            // Entering a zone: its name, what it means, and what it is like.
            const int here=static_cast<int>(world::zones::zone_at(player.position));
            if(here!=shown_zone) {shown_zone=here;zone_banner=4.5F;}
            if(zone_banner>0 && !map_screen.is_open()) {
                zone_banner-=GetFrameTime();
                const auto& zone=world::zones::zones[static_cast<std::size_t>(here)];
                const float alpha=std::clamp(std::min(zone_banner,4.5F-zone_banner)*2,0.0F,1.0F);
                const Font& font=sign_renderer.font();
                const std::string title="ZONO "+std::string(zone.name);
                const float big=34,small=18;
                const float tw=MeasureTextEx(font,title.c_str(),big,1).x;
                const std::string sub=std::string(zone.meaning)+"  ·  "+std::string(zone.character);
                const float sw=MeasureTextEx(font,sub.c_str(),small,1).x;
                const float top=screen_height*.27F;
                DrawRectangle(static_cast<int>(screen_width/2-std::max(tw,sw)/2-18),static_cast<int>(top-10),static_cast<int>(std::max(tw,sw)+36),static_cast<int>(big+small+30),Fade(BLACK,.5F*alpha));
                DrawRectangle(static_cast<int>(screen_width/2-std::max(tw,sw)/2-18),static_cast<int>(top-10),6,static_cast<int>(big+small+30),Fade(zone.color,alpha));
                DrawTextEx(font,title.c_str(),{screen_width/2-tw/2,top},big,1,Fade(RAYWHITE,alpha));
                DrawTextEx(font,sub.c_str(),{screen_width/2-sw/2,top+big+6},small,1,Fade(Color{220,226,206,255},alpha));
            }
        }

#ifdef OUTLAND_DEV_TOOLS
        if(game_mode==game::GameMode::DevLab)dev_lab.draw_tools(screen_width,screen_height,creator_active);
#endif
        if(const auto* driver=vehicles.driver()) {
            game::hud::Speedometer gauge;
            gauge.speed=driver->speed;gauge.boosting=driver->boosting;gauge.handbrake=controls.crouch;
            if(const auto* asset=vehicles.asset(verda_region,driver->id)) {
                if(const auto* definition=vehicles.definition(*asset)) gauge.top_speed=definition->top_speed;
                gauge.fuel=asset->vehicle.fuel;
            }
            // Bottom middle, between the steering stick and the pedals.
#ifdef OUTLAND_WAYFINDER
            if(game_mode!=game::GameMode::Explore || lan_match || vehicles.boat(driver->id))
#endif
            game::hud::draw_speedometer(gauge,{screen_width*.42F,screen_height-92.0F},66);
            // The car radio's "now playing", small and out of the way: tucked left of the gauge for a
            // few seconds after getting in, tuning or a new song. (Titles are Esperanto: the sign font.)
            if(const float shown=car_radio.note(); shown>0 && interaction_remaining<=0 && !map_screen.is_open() && !inventory_open) {   // (a message there has the line)
                const Font& font=sign_renderer.font();
                const std::string station=car_radio.note_station(),song=car_radio.note_title();
#ifdef OUTLAND_WAYFINDER
                const bool dash=game_mode==game::GameMode::Explore && !lan_match && !vehicles.boat(driver->id);
                const float right=dash ? screen_width*.52F : screen_width*.42F-82;
                const float top=dash ? game::wayfinder::dashboard(screen_width,screen_height).y-40 : screen_height-110.F;
#else
                const float right=screen_width*.42F-82,top=screen_height-110.0F;
#endif
                const auto line=[&](const std::string& text,float y,float size,Color ink) {
                    const float w=MeasureTextEx(font,text.c_str(),size,1).x;
                    DrawTextEx(font,text.c_str(),{right-w+1,y+1},size,1,Fade(BLACK,.6F*shown));
                    DrawTextEx(font,text.c_str(),{right-w,y},size,1,Fade(ink,shown));
                };
                line(station,top,13,Color{170,215,180,255});
                line(song,top+16,15,Color{235,235,235,255});
            }
            drive_hint=std::max(0.0F,drive_hint-GetFrameTime());
            if(const auto* hull=vehicles.boat(driver->id)) {
                const char* hint=hull->grinding>.05F ? "SHALLOW - reverse away" :
                    controls.brake ? "Sea anchor" : drive_hint>0 ? (touch_ui ? "Hold STOP to anchor" : "Hold SPACE to stop | E exit") : nullptr;
                if(hint && !boat_fish) DrawText(hint,static_cast<int>(screen_width*.42F)-74,screen_height-178,15,YELLOW);
            } else if(!touch_ui && drive_hint>0)
                DrawText("W/S drive | A/D steer | SPACE handbrake | SHIFT boost | C park | H horn | V cab view | E exit",
                         static_cast<int>(screen_width*.42F)+84,screen_height-26,15,YELLOW);
        }
        else if(!creator_active && !inventory_open && store_prompt.empty() && vehicles.nearest(verda_region,{player.position.x,player.position.y-1,player.position.z})>=0)DrawText("USE - Enter vehicle",screen_width/2-120,screen_height-100,20,YELLOW);
        if(game_mode!=game::GameMode::DevLab && !mode_session.terminal() && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !inventory_open) {
            const int objective_bottom=game::PlayUI::draw_objective(mode_session,screen_width);
            if(game_mode==game::GameMode::BattleRoyale) {
                // The zone: its phase, the countdown, and how far the next circle is.
                const auto zone=mode_session.zone();
                const int phases=static_cast<int>(mode_session.circle.phases.size());
                const int left=static_cast<int>(std::ceil(zone.remaining));
                const float to_next=std::hypot(loot_feet.x-zone.next_center.x,loot_feet.z-zone.next_center.y)-zone.next_radius;
                const char* line=zone.phase>=phases ? TextFormat("FINAL ZONE  |  %.0f HP/s outside",zone.damage) :
                    zone.shrinking ? TextFormat("PHASE %d/%d  |  ZONE CLOSING %d:%02d",zone.phase+1,phases,left/60,left%60) :
                                     TextFormat("PHASE %d/%d  |  ZONE CLOSES IN %d:%02d",zone.phase+1,phases,left/60,left%60);
                const std::string first=line;
                const char* where=to_next>0 ? TextFormat("NEXT ZONE %.0f m away",to_next) : "INSIDE THE NEXT ZONE";
                DrawRectangle(12,objective_bottom+1,std::max(MeasureText(first.c_str(),18),MeasureText(where,16)+24)+16,48,Fade(BLACK,.5F));
                DrawText(first.c_str(),20,objective_bottom+6,18,zone.shrinking ? Color{255,170,70,255} : RAYWHITE);
                DrawText(where,44,objective_bottom+28,16,to_next>0 ? Color{255,255,255,230} : Color{140,230,150,255});
                // An arrow pointing the way to the next zone, turned with the view.
                const float want=std::atan2(zone.next_center.x-loot_feet.x,zone.next_center.y-loot_feet.z);
                const Vector3 look=Vector3Subtract(camera.target,camera.position);
                const float turn=std::remainder(want-std::atan2(look.x,look.z),2*PI);
                const Vector2 at{30,static_cast<float>(objective_bottom+36)};
                const Vector2 dir{-std::sin(turn),-std::cos(turn)}, side{-dir.y,dir.x};
                const auto tip=Vector2Add(at,Vector2Scale(dir,9)),l=Vector2Add(Vector2Subtract(at,Vector2Scale(dir,6)),Vector2Scale(side,6)),r=Vector2Subtract(Vector2Subtract(at,Vector2Scale(dir,6)),Vector2Scale(side,6));
                const Color arrow=to_next>0 ? Color{255,255,255,240} : Color{140,230,150,255};
                DrawTriangle(tip,r,l,arrow);DrawTriangle(tip,l,r,arrow);
            }
            if(game_mode==game::GameMode::Explore) {
                DrawText(TextFormat("%lld kr",static_cast<long long>(loot_session.economy().money)),20,objective_bottom+6,16,GOLD);
                // The street event in hand: what, where, how far.
                if(street.active()) {
                    const Vector3 at=street.where(br_bots,vehicles);
                    const float far=std::hypot(at.x-player.position.x,at.z-player.position.z);
                    const std::string head=std::string("STREET  ·  ")+street.title()+TextFormat("  ·  %.0f m",far);
                    // The detail wrapped to a narrow card (it sits beside the action, not across it).
                    std::vector<std::string> lines{""};
                    {
                        std::istringstream words(street.detail());
                        std::string word;
                        while(words>>word) {
                            const std::string trial=lines.back().empty() ? word : lines.back()+" "+word;
                            if(MeasureText(trial.c_str(),13)>330 && !lines.back().empty()) lines.push_back(word);
                            else lines.back()=trial;
                        }
                    }
                    int w=MeasureText(head.c_str(),16);
                    for(const auto& l:lines) w=std::max(w,MeasureText(l.c_str(),13));
                    w+=24;
                    const int y=objective_bottom+30,h=30+16*static_cast<int>(lines.size());
                    DrawRectangle(14,y,w,h,Fade(BLACK,.55F));
                    DrawRectangle(14,y,4,h,Color{255,210,70,255});
                    DrawText(head.c_str(),26,y+6,16,Color{255,210,70,255});
                    for(std::size_t k=0;k<lines.size();++k) DrawText(lines[k].c_str(),26,y+27+16*static_cast<int>(k),13,RAYWHITE);
                }
                if(const float fixing=street.helping(match_time);fixing>=0) {
                    const int bw=260,bx=screen_width/2-bw/2,by=screen_height-210;
                    DrawText("CHANGING THE WHEEL - stay close",bx,by-20,16,RAYWHITE);
                    DrawRectangle(bx,by,bw,12,Fade(BLACK,.6F));
                    DrawRectangle(bx,by,static_cast<int>(bw*fixing),12,Color{255,210,70,255});
                }
                // At a shop's door: the same boxed prompt as every other, where the others sit (under a
                // resident's name, so the two never overlap).
                if(nearby_shop && !at_table && !poker_open && store_prompt.empty() && !shop_open && !inventory_open) {
                    const Font& font=sign_renderer.font();
                    const std::string line="USE - Shop: "+nearby_shop->name;
                    const float width=MeasureTextEx(font,line.c_str(),20,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-width/2-10),screen_height-134,static_cast<int>(width+20),30,Fade(BLACK,.55F));
                    DrawTextEx(font,line.c_str(),{screen_width/2-width/2,static_cast<float>(screen_height-129)},20,1,YELLOW);
                }
                if(home_here) {
                    const bool owned=game::economy::owns(loot_session.economy(),*home_here);
                    const std::string line=!owned ? home_here->name+" - FOR SALE "+std::to_string(home_here->price)+" kr   USE: BUY" :
                        "Home: "+home_here->name+" - USE by the bed: SLEEP";
                    const Font& font=sign_renderer.font();
                    const float tw=MeasureTextEx(font,line.c_str(),20,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-tw/2-14),screen_height-252,static_cast<int>(tw+28),32,Fade(BLACK,.6F));
                    DrawTextEx(font,line.c_str(),{screen_width/2-tw/2,static_cast<float>(screen_height-246)},20,1,owned ? Color{140,220,150,255} : GOLD);
                }
                // La Verda Basballigo's scoreboard at a park with a game on (sitting in the stands: the table too).
                if(game::rules_for(game_mode).civilian_life && !league.fixtures().empty()) {
                    using namespace game::sports;
                    const double now=island_life.clock().minutes;
                    for(int p=0;p<5;++p) {
                        const auto& site=parks[static_cast<std::size_t>(p)];
                        if(site.team<0 || std::hypot(loot_feet.x-site.origin.x,loot_feet.z-site.origin.z)>170) continue;
                        const auto live=league.live(p,now);
                        const bool riot=league.rioting(p,now);
                        if(live.phase==Phase::Quiet && !riot) continue;
                        const int fixture=live.fixture>=0 ? live.fixture : static_cast<int>(league.fixtures().size())-1;
                        const auto& g=league.fixtures()[static_cast<std::size_t>(fixture)];
                        const auto& home=teams[static_cast<std::size_t>(g.home)];
                        const auto& away=teams[static_cast<std::size_t>(g.away)];
                        const auto score=league.live_fixture(fixture,now);
                        const Font& font=sign_renderer.font();
                        const float x=static_cast<float>(screen_width-400),y=250;
                        const bool table=stand_seat.on;
                        DrawRectangle(static_cast<int>(x),static_cast<int>(y),380,table ? 236 : 96,Fade(BLACK,.7F));
                        DrawTextEx(font,g.final ? "BASBALLIGO - LA FINALO" : "BASBALLIGO",{x+12,y+8},16,1,GOLD);
                        DrawRectangle(static_cast<int>(x+12),static_cast<int>(y+32),10,22,away.primary);
                        // The city, then its runs in a column of their own (the names are long).
                        DrawTextEx(font,away.nick,{x+28,y+32},22,1,RAYWHITE);
                        DrawTextEx(font,TextFormat("%d",score.away_runs),{x+190,y+32},22,1,GOLD);
                        DrawRectangle(static_cast<int>(x+12),static_cast<int>(y+60),10,22,home.primary);
                        DrawTextEx(font,home.nick,{x+28,y+60},22,1,RAYWHITE);
                        DrawTextEx(font,TextFormat("%d",score.home_runs),{x+190,y+60},22,1,GOLD);
                        const int pitch_minute=static_cast<int>(League::first_pitch);
                        const char* state=riot ? "RIOT!" : live.phase==Phase::Pregame ? TextFormat("%02d:%02d start",pitch_minute/60,pitch_minute%60) :
                            live.phase==Phase::Over ? "FINAL" : TextFormat("%s %d",live.top ? "TOP" : "BOT",live.inning);
                        DrawTextEx(font,state,{x+232,y+34},20,1,riot ? RED : GOLD);
                        if(live.phase==Phase::Playing && !riot) {
                            // The outs, and a little diamond with the runners on.
                            DrawTextEx(font,TextFormat("%d OUT",std::min(live.outs,2)),{x+232,y+62},18,1,RAYWHITE);
                            // Who's up, the count, and who's pitching (and how many he's thrown).
                            if(live.play>=0) {
                                const auto line=league.linescore(live.fixture);
                                const auto& pl=line.plays[static_cast<std::size_t>(live.play)];
                                const auto& batting=league.roster(pl.home ? g.home : g.away);
                                const auto& pitching=league.roster(pl.home ? g.away : g.home);
                                int thrown=0;
                                for(const auto& q:line.plays) if(q.home==pl.home && q.pitcher==pl.pitcher && q.at<=pl.at) thrown+=q.pitches;
                                const float yb=y+(table ? 240.0F : 100.0F);
                                DrawRectangle(static_cast<int>(x),static_cast<int>(yb),380,46,Fade(BLACK,.7F));
                                DrawTextEx(font,TextFormat("AB  %s  %d-%d",batting.lineup[static_cast<std::size_t>(pl.batter)].name.c_str(),pl.balls,pl.strikes),{x+12,yb+4},16,1,RAYWHITE);
                                DrawTextEx(font,TextFormat("P   %s  (%d)",pitching.staff[static_cast<std::size_t>(pl.pitcher)].name.c_str(),thrown),{x+12,yb+24},16,1,Fade(RAYWHITE,.8F));
                            }
                            const Vector2 c{x+345,y+62};
                            const std::array<Vector2,3> bag{{{c.x+11,c.y},{c.x,c.y-11},{c.x-11,c.y}}};
                            for(int k=0;k<3;++k) {
                                const bool on=(live.bases>>k)&1;
                                DrawPoly(bag[static_cast<std::size_t>(k)],4,6,45,on ? GOLD : Fade(RAYWHITE,.25F));
                            }
                        }
                        if(table) {
                            DrawTextEx(font,TextFormat("Season %d table",league.season()),{x+12,y+96},16,1,GOLD);
                            int row=0;
                            for(const auto& s:league.standings(now)) {
                                const auto& team=teams[static_cast<std::size_t>(s.team)];
                                DrawRectangle(static_cast<int>(x+12),static_cast<int>(y+122+row*22),8,16,team.primary);
                                DrawTextEx(font,TextFormat("%d. %s  %d-%d",row+1,team.name,s.wins,s.losses),{x+26,y+120+row*22.0F},17,1,RAYWHITE);
                                ++row;
                            }
                        }
                        break;
                    }
                }
                if(tower_here && !vehicles.driver() && lift_ride<0 && tower_site.in_penthouse(loot_feet)) {
                    const bool owned=game::economy::SkyPenthouse::owned(loot_session.economy());
                    const auto bed=tower_site.to_world(world::tower::bed);
                    const bool by_bed=std::hypot(loot_feet.x-bed.x,loot_feet.z-bed.z)<2.4F && std::abs(loot_feet.y-bed.y)<1.5F;
                    bool up=false;
                    const char* line=tower_site.at_elevator(loot_feet,up) ? nullptr :
                        !owned ? TextFormat("PENTHOUSE FOR SALE - %lld kronoj (terrace and pool)   E / USE: BUY",static_cast<long long>(game::economy::SkyPenthouse::price)) :
                        by_bed ? "E / USE: SLEEP UNTIL MORNING" : nullptr;
                    if(line) {
                        const int tw=MeasureText(line,22);
                        DrawRectangle(screen_width/2-tw/2-14,screen_height-252,tw+28,34,Fade(BLACK,.6F));
                        DrawText(line,screen_width/2-tw/2,screen_height-246,22,GOLD);
                    }
                }
                if(garage_here && !vehicles.driver() && garage_site.in_mansion(loot_feet)) {
                    const bool owned=game::economy::SkyMansion::owned(loot_session.economy());
                    const auto bed=garage_site.to_world(world::garage::bed);
                    const bool by_bed=std::hypot(loot_feet.x-bed.x,loot_feet.z-bed.z)<2.4F && std::abs(loot_feet.y-bed.y)<1.5F;
                    const char* line=!owned ? TextFormat("MANSION FOR SALE - %lld kronoj (with its own parking bay)   E / USE: BUY",static_cast<long long>(game::economy::SkyMansion::price)) :
                        by_bed ? "E / USE: SLEEP UNTIL MORNING" : nullptr;
                    if(line) {
                        const int tw=MeasureText(line,22);
                        DrawRectangle(screen_width/2-tw/2-14,screen_height-252,tw+28,34,Fade(BLACK,.6F));
                        DrawText(line,screen_width/2-tw/2,screen_height-246,22,GOLD);
                    }
                }
                if(penthouse.inside(loot_feet) && !at_stela(loot_feet)) {
                    const bool owned=game::economy::Penthouse::owned(loot_session.economy());
                    const char* line=!owned ? TextFormat("PENTHOUSE FOR SALE - %lld kronoj   E / USE: BUY",static_cast<long long>(game::economy::Penthouse::price)) :
                        penthouse.near_bed(loot_feet) ? "E / USE: SLEEP UNTIL MORNING" : nullptr;
                    if(line) {
                        const int tw=MeasureText(line,22);
                        DrawRectangle(screen_width/2-tw/2-14,screen_height-252,tw+28,34,Fade(BLACK,.6F));
                        DrawText(line,screen_width/2-tw/2,screen_height-246,22,GOLD);
                    }
                }
            }
        }
        if(store_open) store_ui.draw(wardrobe_catalogue,loot_session.economy(),mafio.player_gang()==0,store_status,screen_width,screen_height);
        if(motor_menu.is_open()) motor_menu.draw(static_cast<long long>(loot_session.economy().money),screen_width,screen_height);
        if(gear_menu.is_open()) gear_menu.draw(static_cast<long long>(loot_session.economy().money),screen_width,screen_height);
        else if(!store_prompt.empty() && !inventory_open && !(shop_open||poker_open)) {
            const Font& font=sign_renderer.font();
            const float size=20,width=MeasureTextEx(font,store_prompt.c_str(),size,1).x;
#ifdef OUTLAND_TOWBOAT
            const int clear_of_dial=vehicles.driver() ? 112 : 0;   // (at a helm or a wheel: over the dial)
#else
            constexpr int clear_of_dial=0;
#endif
            DrawRectangle(static_cast<int>(screen_width/2-width/2-10),screen_height-134-clear_of_dial,static_cast<int>(width+20),30,Fade(BLACK,.55F));
            DrawTextEx(font,store_prompt.c_str(),{screen_width/2-width/2,static_cast<float>(screen_height-129-clear_of_dial)},size,1,YELLOW);
        }
        if(shop_open && current_shop) play_ui.draw_shop(economy,*current_shop,loot_session.economy(),item_registry,loot_session.inventory(),shop_status,screen_width,screen_height);
        // Squad revive: down (the bleed and the pick-up), or picking a teammate up.
        if(squad_play() && !mode_session.terminal()) {
            const auto bar=[&](const char* title,float fill,Color colour,int y) {
                const int w=320,x=screen_width/2-w/2,tw=MeasureText(title,20),box=std::max(w,tw);
                DrawRectangle(screen_width/2-box/2-12,y-30,box+24,52,Fade(BLACK,.6F));
                DrawText(title,screen_width/2-tw/2,y-25,20,colour);
                DrawRectangle(x,y,w,10,Fade(WHITE,.15F));
                DrawRectangle(x,y,static_cast<int>(w*std::clamp(fill,0.0F,1.0F)),10,colour);
            };
            const int y=screen_height/2+90;
            if(player_health.downed()) {
                if(squad_revive.progress()>0) bar("BEING PICKED UP - HOLD ON",squad_revive.progress(),Color{120,235,140,255},y);
                else bar("YOU'RE DOWN - CRAWL TO COVER FOR A TEAMMATE",squad_revive.bleed(),Color{235,80,60,255},y);
            } else if(const auto helping=squad_revive.helping();helping!=game::lan::SquadRevive::nobody)
                if(const auto* who=lan_play.find(helping))
                    bar(TextFormat("PICKING UP %s",who->name.c_str()),static_cast<float>(who->state.revive)/255.0F,Color{120,235,140,255},y);
        }
        // Out, with the side fighting on: follow them (the result comes when the side wins or falls).
        if(mode_session.squad_fighting()) {
            const auto* who=lan_play.find(static_cast<std::uint8_t>(std::max(0,spectate_slot)));
            const std::string line=TextFormat("YOU'RE OUT  ·  YOUR %s FIGHTS ON  ·  WATCHING %s",lan_sides==net::Sides::Squad ? "SQUAD" : "TEAM",
                                              who ? who->name.c_str() : "-");
            const char* keys=touch_ui ? "TAP TO WATCH THE NEXT  ·  HOME / H" : "TAB: WATCH THE NEXT  ·  H: HOME";
            const int lw=MeasureText(line.c_str(),22),kw=MeasureText(keys,16);
            DrawRectangle(screen_width/2-lw/2-16,screen_height-128,lw+32,64,Fade(BLACK,.6F));
            DrawText(line.c_str(),screen_width/2-lw/2,screen_height-120,22,Color{120,230,140,255});
            DrawText(keys,screen_width/2-kw/2,screen_height-90,16,LIGHTGRAY);
        } else if(mode_session.terminal()) {
            play_ui.draw_result(mode_session,screen_width,screen_height);
            // Battle Royale: what the match was worth, the medals, new bests, and the level.
            if(game_mode==game::GameMode::BattleRoyale && br_reported) {
                const int cx=screen_width/2;
                const auto under=game::PlayUI::result_button(0,screen_width,screen_height);
                int y=static_cast<int>(under.y+under.height)+22;
                const auto line=[&](const std::string& t,int size,Color c){const int tw=MeasureText(t.c_str(),size);DrawText(t.c_str(),cx-tw/2,y,size,c);y+=size+6;};
                std::string medals;
                for(const auto& m:br_tally.medals()) medals+=(medals.empty() ? "" : "  ·  ")+m.name;
                if(!medals.empty()) line(medals,16,Color{255,210,90,255});
                std::string worth;
                for(const auto& l:br_report.lines) worth+=(worth.empty() ? "" : "    ")+l;
                line(worth+TextFormat("    =  +%d XP",br_report.xp),16,Color{200,210,190,255});
                for(const auto& b:br_report.bests) line("NEW BEST - "+b,18,Color{120,230,150,255});
                for(const auto& c:br_challenge_lines) line("CHALLENGE DONE - "+c+" XP",16,Color{255,196,70,255});
                for(const auto& u:br_unlock_lines) {
                    // (The island's font: the names are Esperanto.)
                    const std::string t=u+"  (LOCKER, on the home screen)";
                    const Vector2 size=MeasureTextEx(sign_renderer.font(),t.c_str(),17,1);
                    DrawTextEx(sign_renderer.font(),t.c_str(),{static_cast<float>(cx)-size.x/2,static_cast<float>(y)},17,1,Color{140,210,255,255});
                    y+=23;
                }
                // The level bar.
                const int level=br_record.level();
                const float into=1-static_cast<float>(br_record.to_next())/static_cast<float>(std::max<std::int64_t>(1,br_record.step()));
                const int bw=360,bx=cx-bw/2;
                y+=4;
                DrawRectangle(bx,y,bw,12,Color{40,46,40,255});
                DrawRectangle(bx,y,static_cast<int>(bw*std::clamp(into,0.0F,1.0F)),12,Color{255,196,70,255});
                DrawRectangleLines(bx,y,bw,12,Color{120,130,110,255});
                const char* lv=br_report.level_after>br_report.level_before ? TextFormat("LEVEL UP!  LEVEL %d",level) : TextFormat("LEVEL %d  ·  %lld XP TO LEVEL %d",level,static_cast<long long>(br_record.to_next()),level+1);
                y+=18;
                line(lv,16,br_report.level_after>br_report.level_before ? Color{255,214,90,255} : RAYWHITE);
                line(TextFormat("%d MATCHES  ·  %d WINS  ·  %d TOP 10  ·  %d KILLS  ·  BEST %d KILLS  ·  LONGEST %.0f m",
                                br_record.matches,br_record.wins,br_record.top_tens,br_record.kills,br_record.best_kills,br_record.longest),14,Color{170,180,165,255});
            }
        }
        // Outside the circle: red at the edges of the screen, pulsing, and the way back.
        if(game_mode==game::GameMode::BattleRoyale && !mode_session.terminal() && player_health.alive()) {
            const float outside=mode_session.distance(loot_feet)-mode_session.radius();
            if(outside>0 && !(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed)) {
                // Inside the gas: the whole view goes blue, deeper as the damage rises.
                DrawRectangle(0,0,screen_width,screen_height,Color{70,110,255,static_cast<unsigned char>(std::clamp(30+mode_session.zone_damage()*3,30.0F,90.0F))});
                const float pulse=.55F+.45F*std::sin(static_cast<float>(GetTime())*5);
                const auto edge=static_cast<unsigned char>(110*pulse);
                const int band=std::max(40,screen_height/7);
                DrawRectangleGradientV(0,0,screen_width,band,Color{90,140,255,edge},Color{90,140,255,0});
                DrawRectangleGradientV(0,screen_height-band,screen_width,band,Color{90,140,255,0},Color{90,140,255,edge});
                DrawRectangleGradientH(0,0,band,screen_height,Color{90,140,255,edge},Color{90,140,255,0});
                DrawRectangleGradientH(screen_width-band,0,band,screen_height,Color{90,140,255,0},Color{90,140,255,edge});
                const char* warning=TextFormat("OUTSIDE THE ZONE - %.0f m TO SAFETY - %.0f HP/s",outside,mode_session.zone_damage());
                const int ww=MeasureText(warning,22);
                DrawRectangle(screen_width/2-ww/2-12,screen_height/2+90,ww+24,34,Fade(BLACK,.6F));
                DrawText(warning,screen_width/2-ww/2,screen_height/2+96,22,Color{150,190,255,255});
            }
        }
        for(const int id:retired_bots) npcs.set_bot_hidden(id,true);
        // The Green Hand's GT is theirs: an outsider at the wheel has the gang after them.
        if(const auto* car=vehicles.driver();car && game_mode==game::GameMode::Explore && mafio.active()) {
            const auto* a=vehicles.asset(verda_region,car->id);
            if(a && a->vehicle.definition==game::mafia::green_hand_car && player_gang()!=0 && !gt_stolen) {
                gt_stolen=true;
                interaction_message="You took La Verda Mano's GT - the Green Hand will want it back";interaction_remaining=4;
            } else if(a && a->vehicle.definition==game::mafia::green_hand_car && player_gang()==0 && !gt_stolen) {
                gt_stolen=true;interaction_message="The crew's Verda Mano GT - bring it back in one piece";interaction_remaining=3;
            }
        } else gt_stolen=false;
        // The Ŝosea Patrolo grows with the law: an outpost more for every quarter of the towns the
        // Policio has cleared (all five once Verda is clean), each with its cruiser and two troopers.
        if(game::rules_for(game_mode).civilian_life && services.active() && !territory.turfs().empty() && !patrol_posts.empty()) {
            const float law=territory.balance(-1).law;
            int want=std::min(static_cast<int>(patrol_posts.size()),
                              game::services::outposts_open(law,law>=.999F)+career.outposts_built());   // the law's reach, and what an officer's authority built
#ifdef OUTLAND_DEV_TOOLS
            // OUTLAND_DEV_PATROL=N: open N outposts at once.
            if(const char* dev=std::getenv("OUTLAND_DEV_PATROL")) want=std::clamp(std::atoi(dev),want,static_cast<int>(patrol_posts.size()));
#endif
            if(patrol_open<want) {
                const auto& post=patrol_posts[static_cast<std::size_t>(patrol_open)];
                std::vector<std::string> before;for(const auto& v:vehicles.vehicles()) before.push_back(v.id);
                if(vehicles.spawn(verda_region,post.parking,post.parking_yaw,"highway_patrol"))
                    for(const auto& v:vehicles.vehicles())
                        if(std::find(before.begin(),before.end(),v.id)==before.end()) {services.add_highway(v.id,v.position,v.yaw);break;}
                // The outpost itself: the city kit's small modular building, in the nearest town's assets.
                if(auto& towns=verda_region.runtime_settlements();!towns.empty()) {
                    std::size_t near=0;
                    for(std::size_t t=1;t<towns.size();++t)
                        if(Vector3Distance(towns[t].center,post.at)<Vector3Distance(towns[near].center,post.at)) near=t;
                    world::WorldAsset asset;
                    asset.id="patrol_outpost_"+std::to_string(patrol_open+1);
                    asset.type=world::AssetType::House;
                    asset.purpose=world::BuildingPurpose::Police;
                    asset.model_path=game::services::outpost_model;
                    asset.rotation_y=post.yaw+180;
                    {
                        const float r=asset.rotation_y*DEG2RAD;
                        const Vector2 c=game::services::outpost_model_centre;
                        asset.position={post.at.x+c.x*std::cos(r)+c.y*std::sin(r),post.at.y,post.at.z-c.x*std::sin(r)+c.y*std::cos(r)};
                    }
                    asset.size={14,3.8F,6};
#ifdef OUTLAND_GRADE
                    world::grade::forecourt(towns[near],post.at);
#endif
                    asset.collision=true;
                    towns[near].assets.push_back(std::move(asset));
                    world::physics::MeshCollisionLibrary::preload(verda_region);
                    world::physics::WorldCollision::invalidate_index();
                    static_world.invalidate();
                }
                services.post_troopers(post.at,post.yaw,npcs);
                if(patrol_open>0) {interaction_message="The Ŝosea Patrolo opens another outpost on the ring road";interaction_remaining=4;}
                TraceLog(LOG_INFO,"OUTLAND Ŝosea Patrolo outpost %d at %.0f %.0f",patrol_open+1,post.at.x,post.at.z);
                ++patrol_open;
            }
            // Ranchers in trouble call the patrol: the nearest cruiser rides out, the law is told.
            if(ranches.active())
                for(std::size_t r=0;r<ranches.ranches().size() && r<ranch_alarm.size();++r) {
                    const auto& ranch=ranches.ranches()[r];
                    const bool trouble=ranch.provoked_until>match_time;
                    if(trouble && !ranch_alarm[r] && ranch.spec) {
                        const Vector3 gate=ranch.frame.at(0,110);
                        services.guard(gate,vehicles);
                        game::law::JusticeFrame call;call.now=match_time;call.player={player.position.x,player.position.y-1,player.position.z};
                        justice.tip_off(1,call.player,call,island_life,"The "+std::string(ranch.spec->family)+" ranch called the Ŝosea Patrolo");
                    }
                    ranch_alarm[r]=trouble;
                }
        }
        // The mural: a side wall of the Verda City hideout (or its back), the one with the most
        // open ground in front of it.
        if(game::rules_for(game_mode).civilian_life && mafio.active() && !green_hand_mural.placed && mural_attempts<30 &&
           (mural_wait-=GetFrameTime())<=0) {
            mural_wait=2;++mural_attempts;
            if(const auto* home=mafio.casino()) {
                const game::life::Place* place=nullptr;
                for(const auto& p:island_life.places()) if(p.building_id==home->building) {place=&p;break;}
                Vector3 out=Vector3Subtract(home->door,home->interior);out.y=0;
                if(place && Vector3Length(out)>.1F) {
                    out=Vector3Normalize(out);
                    const float yaw=place->building_yaw*DEG2RAD;
                    const Vector3 lx{std::cos(yaw),0,-std::sin(yaw)},lz{std::sin(yaw),0,std::cos(yaw)};
                    const Vector3 centre{place->interior.x,home->interior.y,place->interior.z};
                    const float tall=std::max(3.0F,place->building_size.y);
                    float best=0;
                    // Walls, seen through the street trees.
                    const auto solid=[&](Vector3 a,Vector3 b) {
                        auto hit=combat_world.trace_segment(a,b,false,false,false);
                        for(int k=0;k<4 && hit.kind==game::combat::HitKind::Tree;++k) {
                            a=Vector3Add(hit.position,Vector3Scale(Vector3Normalize(Vector3Subtract(b,a)),.8F));
                            hit=combat_world.trace_segment(a,b,false,false,false);
                        }
                        return hit;
                    };
                    for(const Vector3 want:{Vector3{-out.z,0,out.x},Vector3{out.z,0,-out.x},Vector3Negate(out)}) {
                        // Square to the building: the face whose axis is nearest.
                        const bool along_x=std::abs(Vector3DotProduct(want,lx))>std::abs(Vector3DotProduct(want,lz));
                        const Vector3 axis=Vector3Scale(along_x ? lx : lz,Vector3DotProduct(want,along_x ? lx : lz)<0 ? -1.0F : 1.0F);
                        const float reach=(along_x ? place->building_size.x : place->building_size.z)*.5F;
                        const float length=along_x ? place->building_size.z : place->building_size.x;
                        float width=std::min(length*.85F,11.0F),height=width*game::mafia::GangLogos::mural_height/game::mafia::GangLogos::mural_width;
                        if(height>tall*.8F) {height=tall*.8F;width=height*game::mafia::GangLogos::mural_width/game::mafia::GangLogos::mural_height;}
                        if(width<3) continue;
                        const float y=centre.y+std::min(.8F+height*.5F,tall-.25F-height*.5F);
                        const Vector3 face{centre.x+axis.x*reach,y,centre.z+axis.z*reach};
                        const auto wall=solid(Vector3Add(face,Vector3Scale(axis,6)),Vector3Subtract(face,Vector3Scale(axis,3)));
                        if((wall.kind!=game::combat::HitKind::Building && wall.kind!=game::combat::HitKind::Structure) || std::abs(wall.normal.y)>.3F) continue;
                        // Both ends on the same wall, and open ground in front.
                        const Vector3 run{-axis.z,0,axis.x};
                        bool flat=true;
                        for(const float s:{-.45F,.45F}) {
                            const Vector3 end=Vector3Add(wall.position,Vector3Scale(run,s*width));
                            const auto edge=solid(Vector3Add(end,Vector3Scale(axis,2)),Vector3Subtract(end,Vector3Scale(axis,1)));
                            flat=flat && (edge.kind==game::combat::HitKind::Building || edge.kind==game::combat::HitKind::Structure) && std::abs(Vector3DotProduct(Vector3Subtract(edge.position,wall.position),axis))<.4F;
                        }
                        if(!flat) continue;
                        // Outdoors: open sky in front of it (a wall shared with the next building is not).
                        bool outdoors=true;
                        for(const float s:{-.3F,.3F}) {
                            const Vector3 from=Vector3Add(Vector3Add(wall.position,Vector3Scale(axis,2.5F)),Vector3Scale(run,s*width));
                            const auto roof=combat_world.trace_segment(from,Vector3Add(from,{0,30,0}),false,false,false);
                            outdoors=outdoors && (!roof.hit() || roof.kind==game::combat::HitKind::Tree);
                        }
                        if(!outdoors) continue;
                        float open=0;
                        for(const float s:{-.35F,0.0F,.35F}) {
                            const Vector3 from=Vector3Add(Vector3Add(wall.position,Vector3Scale(axis,.3F)),Vector3Scale(run,s*width));
                            const auto view=combat_world.trace_segment(from,Vector3Add(from,Vector3Scale(axis,14)),false,false,false);
                            open+=view.hit() ? Vector3Distance(from,view.position) : 14.0F;
                        }
                        if(open>best+1) {best=open;green_hand_mural={wall.position,axis,width,true};}
                    }
                    if(green_hand_mural.placed) banner_key.clear();   // the walls are in: hang the banners on them
                    if(green_hand_mural.placed)
                        TraceLog(LOG_INFO,"OUTLAND Green Hand mural at %.1f %.1f %.1f facing %.2f %.2f, %.1f m wide",green_hand_mural.centre.x,green_hand_mural.centre.y,
                                 green_hand_mural.centre.z,green_hand_mural.normal.x,green_hand_mural.normal.z,green_hand_mural.width);
                }
            }
        }
        // La Verda Mano's banners: over each hideout it holds (on a staff off the wall above the
        // door) and on a pole beside the flag in the square of every town it holds.
        if(game::rules_for(game_mode).civilian_life && mafio.active()) {
            std::string key;
            for(const auto& crew:mafio.crews()) key+=static_cast<char>('0'+crew.gang);
            if(key!=banner_key) {
                banner_key=key;
                std::vector<game::culture::FlagPole> banners;
                for(const auto& crew:mafio.crews()) {
                    if(crew.gang!=0) continue;
                    Vector3 out=Vector3Subtract(crew.door,crew.interior);out.y=0;
                    if(Vector3Length(out)<.1F) continue;
                    out=Vector3Normalize(out);
                    const Vector3 side{-out.z,0,out.x};
                    game::culture::FlagPole pole;
                    pole.place="verda_mano:"+crew.building;pole.design=game::culture::FlagDesign::VerdaMano;
                    const Vector3 from=Vector3Add(crew.door,Vector3Add(Vector3Scale(out,1.2F),{0,3.5F,0}));
                    const auto wall=combat_world.trace_segment(from,Vector3Subtract(from,Vector3Scale(out,4.5F)),false,false,false);
                    if((wall.kind==game::combat::HitKind::Building || wall.kind==game::combat::HitKind::Structure) && std::abs(wall.normal.y)<.4F) {
                        pole.base=Vector3Add(wall.position,Vector3Scale(out,.05F));
                        pole.tip=Vector3Add(pole.base,Vector3Scale(Vector3Normalize(Vector3Add(Vector3Scale(out,.75F),{0,.66F,0})),3.2F));
                        pole.width=2.3F;
                    } else {
                        const Vector3 foot=Vector3Add(crew.door,Vector3Add(Vector3Scale(out,2.2F),Vector3Scale(side,2.6F)));
                        pole.base={foot.x,world::terrain::TerrainHeight::sample(foot.x,foot.z),foot.z};
                        pole.tip=Vector3Add(pole.base,{0,6.5F,0});
                        pole.width=1.8F;
                    }
                    pole.fly=side;
                    banners.push_back(pole);
                }
                for(const auto& flag:sign_renderer.signage().flags) {
                    const auto colon=flag.place.rfind(":square");
                    if(colon==std::string::npos) continue;
                    const std::string town=flag.place.substr(0,colon);
                    const auto held=std::find_if(territory.turfs().begin(),territory.turfs().end(),
                        [&](const game::mafia::Turf& t){return t.id==town && t.ranch<0 && t.owner==0;});
                    if(held==territory.turfs().end()) continue;
                    const Vector3 across=Vector3Normalize(Vector3{-flag.fly.z,0,flag.fly.x});
                    game::culture::FlagPole pole;
                    pole.place="verda_mano:"+flag.place;pole.design=game::culture::FlagDesign::VerdaMano;
                    const Vector3 foot=Vector3Add(flag.base,Vector3Scale(across,2.8F));
                    pole.base={foot.x,world::terrain::TerrainHeight::sample(foot.x,foot.z),foot.z};
                    pole.tip=Vector3Add(pole.base,{0,std::max(5.0F,flag.tip.y-flag.base.y-1.2F),0});
                    pole.fly=flag.fly;pole.width=std::max(2.0F,flag.width*.85F);
                    banners.push_back(pole);
                }
                // La Verda Mano's own chapel flies its banner by the door, whoever holds the town.
                for(const auto& church:churches) {
                    if(!church.green_hand) continue;
                    const float a=church.yaw*DEG2RAD;
                    const Vector3 out{-std::sin(a),0,-std::cos(a)},side{std::cos(a),0,-std::sin(a)};
                    const Vector3 foot=Vector3Add(church.door,Vector3Add(Vector3Scale(side,-4.6F),Vector3Scale(out,-.5F)));
                    game::culture::FlagPole pole;
                    pole.place="verda_mano:chapel";pole.design=game::culture::FlagDesign::VerdaMano;
                    pole.base={foot.x,world::terrain::TerrainHeight::sample(foot.x,foot.z),foot.z};
                    pole.tip=Vector3Add(pole.base,{0,7.5F,0});
                    pole.fly=side;pole.width=2.2F;
                    banners.push_back(pole);
                }
                sign_renderer.set_banners(std::move(banners));
            }
        }
