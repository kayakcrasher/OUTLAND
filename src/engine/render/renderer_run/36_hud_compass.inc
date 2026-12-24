// Renderer::run(), part 36_hud_compass: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // The compass's marks, to lead the player: the job or orders and the waypoint set on the map
        // (always on the strip, with how far), the safe circle in Battle Royale, and the places that
        // matter close by - your crew, rival hideouts, the police, the hospital, shops, the bus.
        std::vector<game::hud::CompassMark> compass_marks;
        {
            using game::hud::Glyph;
            const Vector3 me=player.position;
            const auto flat=[&](Vector3 at){return std::hypot(at.x-me.x,at.z-me.z);};
            if(const auto& pin=map_screen.pin();pin) {
                if(flat(*pin)<18 && !map_screen.is_open()) {
                    map_screen.clear_pin();interaction_message="Waypoint reached";interaction_remaining=2.5F;
                } else compass_marks.push_back({*pin,Glyph::Waypoint,Color{255,110,210,255},"WAYPOINT",true});
            }
            if(career.job().kind!=game::career::JobKind::None && flat(career.job().target)>14)
                compass_marks.push_back({career.job().target,Glyph::Objective,career.on_duty() ? Color{90,150,255,255} : Color{255,196,70,255},career.job().title,true});
#ifdef OUTLAND_CASEBOOK
            if(career.job().kind==game::career::JobKind::Payroll && career.job().done==2 &&
                        (career.on_duty() ? career.state().police_file : career.state().gang_file).completed==1 &&
               (career.on_duty() ? career.state().police_file : career.state().gang_file).completed==1)
                compass_marks.push_back({haul_world.depot,Glyph::Objective,Color{90,222,188,255},"PROTECT NAMES",true});
#endif
            if(!campaign_path.empty() && !story.objective().empty() && skipper.placed && flat(skipper.at)>4)
                compass_marks.push_back({skipper.at,Glyph::Objective,Color{255,214,120,255},"THE SKIPPER",true});
            // The first mission: the skipper who would ask it; the pickup; the shop.
            if(!campaign_path.empty() && !story.intro() && opening.house) {
                using Step=game::campaign::LongRoad::Step;
                const Color gold{255,214,120,255};
                const int v=long_road.on() ? vehicles.find(campaign.loan_car) : -1;
                const bool wheel=v>=0 && vehicles.driver() && vehicles.driver()->id==campaign.loan_car;
                if(long_road.step()==Step::Open && campaign.lodging && skipper.placed && flat(skipper.at)>4 && flat(skipper.at)<300)
                    compass_marks.push_back({skipper.at,Glyph::Objective,gold,"THE SKIPPER",false});
                if(v>=0 && !wheel && long_road.step()!=Step::There) {
                    const Vector3 at=vehicles.vehicles()[static_cast<std::size_t>(v)].position;
                    if(flat(at)>3) compass_marks.push_back({at,Glyph::Objective,gold,"THE PICKUP",flat(at)<400});
                }
                if((wheel || long_road.step()==Step::There) && keeper.placed && flat(keeper.at)>4)
                    compass_marks.push_back({keeper.at,Glyph::Objective,gold,"FAJREJO",true});
            }
            // Ron, from down his own street.
            if(!campaign_path.empty() && !story.intro() && uncle_ron.placed && flat(uncle_ron.at)>4 && flat(uncle_ron.at)<120)
                compass_marks.push_back({uncle_ron.at,Glyph::Objective,Color{255,214,120,255},"RON",false});
            // Dario at the Green Hand's bar: on the strip only from close by. Nobody is sent to him.
            if(!campaign_path.empty() && !story.intro() && career.state().side==game::career::Side::Civilian)
                if(const auto* bar=mafio.casino();bar && bar->gang==0 && !bar->disbanded && !bar->members.empty()) {
                    const auto* boss=br_bots.find(bar->members.front());
                    const Vector3 at=boss && boss->alive() ? boss->position() : bar->door;
                    if(flat(at)>3.5F && flat(at)<120)
                        compass_marks.push_back({at,Glyph::Hideout,game::mafia::gangs[0].color,"DARIO",false});
                }
            if(trucking.hired() && trucking.job().stage!=game::freight::HaulStage::None && flat(trucking.target())>game::freight::Trucking::stop_radius)
                compass_marks.push_back({trucking.target(),Glyph::Objective,Color{90,220,140,255},trucking.title(),true});
            if(pizza.hired() && pizza.order().stage!=game::pizza::Stage::None && flat(pizza.target())>game::pizza::Delivery::door_reach)
                compass_marks.push_back({pizza.target(),Glyph::Objective,Color{255,150,40,255},pizza.order().stage==game::pizza::Stage::Pickup ? "PICOLANDO" : "PIZZA",true});
            if(street.active() && game_mode==game::GameMode::Explore) {
                const Vector3 at=street.where(br_bots,vehicles);
                if(flat(at)>4) compass_marks.push_back({at,Glyph::Objective,Color{255,210,70,255},street.title(),true});
            }
            if(game_mode==game::GameMode::BattleRoyale && !mode_session.terminal()) {
                const auto zone=mode_session.zone();
                const bool next=zone.next_radius<zone.radius-1;
                const Vector2 centre=next ? zone.next_center : zone.center;
                const float radius=next ? zone.next_radius : zone.radius;
                const float out=std::hypot(me.x-centre.x,me.z-centre.y)-radius;
                if(out>-15) compass_marks.push_back({{centre.x,0,centre.y},Glyph::Zone,Color{120,190,255,255},"SAFE ZONE",true});
                for(const auto& drop:supply_drops.drops()) if(!drop.looted && flat(drop.at)>4 && flat(drop.at)<1600)
                    compass_marks.push_back({drop.at,Glyph::Objective,Color{255,80,60,255},drop.landed ? "SUPPLY DROP" : "SUPPLY DROP (FALLING)",true});
            }
            // The player's side (LAN): each teammate on the strip, by name.
            for(const auto& r:lan_play.remotes())
                if(r.known && (r.state.flags&net::StateAlive) && teammate(r.slot) && (flat(r.shown)>6 || down(r)))
                    compass_marks.push_back({r.shown,Glyph::Objective,down(r) ? Color{255,150,70,255} : Color{120,235,140,255},
                                             down(r) ? r.name+" - DOWN" : r.name,false});
            if(game::rules_for(game_mode).civilian_life) {
                // The nearest of each, if close enough to matter.
                const auto nearest=[&](Glyph glyph,Color colour,const std::string& label,float range,auto&& points) {
                    const Vector3* best=nullptr;float d=range;
                    for(const Vector3& at:points) if(const float f=flat(at);f<d) {d=f;best=&at;}
                    if(best) compass_marks.push_back({*best,glyph,colour,label,false});
                };
                if(const auto* site=services.nearest_medical(player.position);site && flat(site->door)<2500)
                    compass_marks.push_back({site->door,Glyph::Hospital,Color{220,50,50,255},site->hospital ? "HOSPITAL" : "CLINIC",false});
                if(gate_pickup.active && gate_pickup.fade<0 && !gate_pickup.lines.empty())
                    compass_marks.push_back({gate_pickup.at,Glyph::Objective,Color{140,220,140,255},gate_pickup.lines.front().speaker,true});
                if(prison_until>=0) {
                    if(const auto* mark=prison_yard.snitch()>=0 && career.state().side==game::career::Side::Gang && !in_shu ? prison_yard.find(prison_yard.snitch()) : nullptr)
                        compass_marks.push_back({prison_yard.world(*mark),Glyph::Objective,Color{255,90,80,255},"SNITCH",true});
                    compass_marks.push_back({prison_bunk(in_shu),Glyph::Home,Color{230,180,90,255},"BUNK",false});
                    if(const auto* d=!in_shu && prison_yard.dealer()>=0 ? prison_yard.find(prison_yard.dealer()) : nullptr)
                        compass_marks.push_back({prison_yard.world(*d),Glyph::Objective,Color{140,220,140,255},"DEALER",false});
                }
                if(career.custody()>0) compass_marks.push_back({prison_intake,Glyph::Objective,Color{90,150,255,255},"PRISON",true});
                else if(!callouts.escorts().empty()) compass_marks.push_back({prison_intake,Glyph::Police,Color{90,150,255,255},"PRISON",false});
                else if(flat(prison_intake)<900) compass_marks.push_back({prison_intake,Glyph::Police,Color{170,170,176,255},"PRISON",false});
                {
                    std::vector<Vector3> stations;
                    for(const auto& unit:services.units()) if(unit.kind==game::services::UnitKind::Police) stations.push_back(unit.home);
                    nearest(Glyph::Police,Color{70,130,255,255},"POLICE",career.on_duty() ? 2500.0F : 700.0F,stations);
                }
                {   // Picolando: the nearest pizzeria (from anywhere while delivering).
                    std::vector<Vector3> shops;
                    for(const auto& shop:pizza_world.shops) shops.push_back(shop.door);
                    nearest(Glyph::Shop,Color{214,34,30,255},"PICOLANDO",pizza.hired() ? 1e9F : 450.0F,shops);
                }
                {   // Marnafto: the nearest filling station - from far off when the tank runs low.
                    std::vector<Vector3> pumps;
                    for(const auto& site:motor_sites) if(site.kind==world::motor::Kind::Gas) pumps.push_back(site.origin);
                    float range=500;
                    if(const auto* v=vehicles.driver()) if(const auto* a=vehicles.asset(verda_region,v->id);a && a->vehicle.fuel<.3F) range=4000;
                    nearest(Glyph::Shop,Color{238,122,26,255},"MARNAFTO",range,pumps);
                    // At a rig's wheel: the nearest diesel lane (from anywhere once the tank is under 35%).
                    if(const auto* v=vehicles.driver())
                        if(const auto* a=vehicles.asset(verda_region,v->id);a && a->model_path.find("semi_body")!=std::string::npos)
                            nearest(Glyph::Shop,Color{238,122,26,255},"DIZELO",a->vehicle.fuel<.35F ? 1e9F : 900.0F,diesel_lanes);
                }
                {   // Freŝa: the nearest supermarket, from further off.
                    std::vector<Vector3> doors;
                    for(const auto& shop:economy.shops()) if(shop.kind=="grocery") doors.push_back(shop.door);
                    nearest(Glyph::Shop,Color{60,170,80,255},"FREŜA",700.0F,doors);
                }
                {   // Armilejo: the nearest gun shop, from further off.
                    std::vector<Vector3> doors;
                    for(const auto& shop:economy.shops()) if(shop.kind=="guns") doors.push_back(shop.door);
                    nearest(Glyph::Shop,Color{196,160,70,255},"ARMILEJO",900.0F,doors);
                }
                for(const char* kind:{"general","medical","hardware","pub"}) {
                    std::vector<Vector3> doors;
                    for(const auto& shop:economy.shops()) if(shop.kind==kind && shop.name!="Picolando") doors.push_back(shop.door);   // a pizzeria is no pub to point at
                    const std::string k=kind;
                    nearest(Glyph::Shop,k=="medical" ? Color{240,120,140,255} : k=="hardware" ? Color{200,160,90,255} : k=="pub" ? Color{230,170,60,255} : Color{120,210,130,255},
                            k=="general" ? "GENERAL STORE" : k=="medical" ? "PHARMACY" : k=="hardware" ? "HARDWARE" : "PUB",450.0F,doors);
                }
                {
                    std::vector<Vector3> shelters;
                    for(const auto& stop:bus_line.stops()) shelters.push_back(stop.shelter);
                    nearest(Glyph::Bus,Color{250,205,40,255},"BUS STOP",260.0F,shelters);
                }
                if(clothing_store && flat(clothing_store->front)<900)
                    compass_marks.push_back({clothing_store->front,Glyph::Shop,Color{60,200,130,255},"VESTAĴEJO",false});
                if(penthouse.found() && game::economy::Penthouse::owned(loot_session.economy()))
                    compass_marks.push_back({penthouse.to_world({0,0,0}),Glyph::Home,Color{255,214,90,255},"HOME",false});
                if(garage_here && game::economy::SkyMansion::owned(loot_session.economy()))
                    compass_marks.push_back({garage_site.to_world(world::garage::door),Glyph::Home,Color{255,214,90,255},"HOME",false});
                if(tower_here && game::economy::SkyPenthouse::owned(loot_session.economy()))
                    compass_marks.push_back({tower_site.to_world(world::tower::door),Glyph::Home,Color{255,214,90,255},"HOME",false});
                // A ball game on (or about to be) within a drive: its park on the compass.
                if(!league.fixtures().empty())
                    for(int p=0;p<5;++p) {
                        const auto& site=parks[static_cast<std::size_t>(p)];
                        if(site.team<0 || flat(site.origin)>1400) continue;
                        const auto live=league.live(p,island_life.clock().minutes);
                        if(live.phase==game::sports::Phase::Pregame || live.phase==game::sports::Phase::Playing)
                            compass_marks.push_back({site.to_world(world::ballpark::gate),Glyph::Shop,game::sports::teams[static_cast<std::size_t>(p)].secondary,"PLAY BALL",false});
                    }
                // Hideouts: your own crew's (the nearest, anywhere) and any rival's close by.
                const int mine=player_gang();
                std::vector<Vector3> own;
                for(const auto& crew:mafio.crews()) {
                    const auto& gang=game::mafia::gangs[static_cast<std::size_t>(crew.gang)];
                    if(crew.gang==mine) own.push_back(crew.door);
                    else if((mine>=0 || career.on_duty()) && flat(crew.door)<400.0F)   // a rival's, close by (not a civilian's business)
                        compass_marks.push_back({crew.door,Glyph::Hideout,gang.color,std::string(gang.name)+" - "+crew.town,false});
                }
                if(mine>=0) {
                    nearest(Glyph::Hideout,game::mafia::gangs[static_cast<std::size_t>(mine)].color,"YOUR CREW",1e9F,own);
                    std::vector<Vector3> docks;
                    for(const auto& dock:smuggling_docks) docks.push_back(dock.point);
                    nearest(Glyph::Dock,Color{90,210,230,255},"DOCKS",700.0F,docks);
                }
                for(const auto& t:territory.turfs()) if(t.ranch>=0 && flat(t.centre)<600) {
                    const auto& family=territory.families()[static_cast<std::size_t>(t.ranch)];
                    compass_marks.push_back({t.centre,Glyph::Ranch,Color{176,128,74,255},family.name.empty() ? t.name : family.name+" ranch",false});
                }
                for(int i=0;career.on_duty() && i<patrol_open && i<static_cast<int>(patrol_posts.size());++i)
                    if(flat(patrol_posts[static_cast<std::size_t>(i)].at)<1400)
                        compass_marks.push_back({patrol_posts[static_cast<std::size_t>(i)].at,Glyph::Police,Color{214,170,100,255},"ŜOSEA PATROLO",false});
                if(career.on_duty() && police_camp.placed())
                    compass_marks.push_back({police_camp.line(),Glyph::Camp,Color{215,60,50,255},"THE RANGE (HQ)",false});
            }
        }
        // The compass, in every circumstance: where the camera looks.
        if(!map_screen.is_open() && !poker_open)
        {
#ifdef OUTLAND_WAYFINDER
            if(game_mode==game::GameMode::Explore && !lan_match) {
                if(!inventory_open && !pause_menu.is_open() && !shop_open && !store_open && !motor_menu.is_open() &&
                   !gear_menu.is_open() && !mode_session.terminal() && !creator_active) {
                    if(screen_width<620)
                        game::hud::draw_compass(game::hud::bearing(Vector3Subtract(camera.target,camera.position)),screen_width,32,camera.position,compass_marks,screen_width*2/3);
                    else game::wayfinder::navigation(screen_width,game::hud::bearing(Vector3Subtract(camera.target,camera.position)),player.position,compass_marks);
                    if(const auto* driver=vehicles.driver();driver && !vehicles.boat(driver->id)) {
                        game::hud::Speedometer gauge;
                        gauge.speed=driver->speed;gauge.boosting=driver->boosting;gauge.handbrake=controls.crouch;
                        if(const auto* asset=vehicles.asset(verda_region,driver->id)) gauge.fuel=asset->vehicle.fuel;
                        game::wayfinder::drive(game::wayfinder::dashboard(screen_width,screen_height),gauge,driver->position,driver->yaw,
                                                verda_region,compass_marks,driver->id==campaign.loan_car && long_road.on() ? long_road.ahead() : std::span<const Vector3>{});
                    }
                }
            } else
#endif
            game::hud::draw_compass(game::hud::bearing(Vector3Subtract(camera.target,camera.position)),screen_width,32,camera.position,compass_marks);
        }
        // Battle Royale: a banner when a new circle is marked and when the zone starts to close.
        if(game_mode==game::GameMode::BattleRoyale && !mode_session.terminal() && !map_screen.is_open()) {
            const auto zone=mode_session.zone();
            if(zone.phase!=zone_seen_phase || zone.shrinking!=zone_seen_shrinking) {
                if(zone_seen_phase>=0) {
                    circle_banner=zone.shrinking ? "THE ZONE IS CLOSING" : zone.phase>=static_cast<int>(mode_session.circle.phases.size()) ? "FINAL ZONE" : "NEW SAFE ZONE MARKED";
                    circle_banner_time=3.5F;gun_audio.zone_warning();
                }
                zone_seen_phase=zone.phase;zone_seen_shrinking=zone.shrinking;
            }
            if(drop_banner>0) {
                drop_banner-=dt;
                const char* text="SUPPLY DROP INCOMING - FOLLOW THE RED SMOKE";
                const int size=26,tw=MeasureText(text,size);
                const auto alpha=static_cast<unsigned char>(255*std::clamp(drop_banner,0.0F,1.0F));
                const int y=screen_height/4+(circle_banner_time>0 ? 64 : 0);
                DrawRectangle(screen_width/2-tw/2-18,y-8,tw+36,size+16,Color{70,16,12,static_cast<unsigned char>(alpha*.75F)});
                DrawText(text,screen_width/2-tw/2,y,size,Color{255,150,120,alpha});
            }
            // The medals the player's kills earned, stacked under the crosshair and fading.
            {
                int row=0;
                for(auto& m:medal_calls) {
                    m.time-=dt;
                    if(m.time<=0) continue;
                    const float alpha=std::clamp(m.time/.6F,0.0F,1.0F),grow=std::clamp((2.6F-m.time)/.15F,0.0F,1.0F);
                    const int size=static_cast<int>(18+8*grow);
                    const char* text=TextFormat("%s  +%d",m.name.c_str(),m.xp);
                    const int tw=MeasureText(text,size),y=screen_height/2+70+row*34;
                    DrawRectangle(screen_width/2-tw/2-12,y-5,tw+24,size+10,Fade(BLACK,.5F*alpha));
                    DrawText(text,screen_width/2-tw/2,y,size,Fade(Color{255,210,90,255},alpha));
                    ++row;
                }
                std::erase_if(medal_calls,[](const MedalCall& m){return m.time<=0;});
            }
            if(circle_banner_time>0) {
                circle_banner_time-=dt;
                const int size=34,tw=MeasureText(circle_banner.c_str(),size);
                const auto alpha=static_cast<unsigned char>(255*std::clamp(circle_banner_time,0.0F,1.0F));
                DrawRectangle(screen_width/2-tw/2-20,screen_height/4-10,tw+40,size+20,Color{20,30,60,static_cast<unsigned char>(alpha*.7F)});
                DrawText(circle_banner.c_str(),screen_width/2-tw/2,screen_height/4,size,Color{170,210,255,alpha});
            }
        }
        // The drop's own HUD: what to press, the route, an altimeter.
        if(game_mode==game::GameMode::BattleRoyale && dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed &&
           !mode_session.terminal() && !map_screen.is_open() && !pause_menu.is_open()) {
            using game::aircraft::DiveStage;
            const auto centred=[&](const char* text,int y,int size,Color colour) {
                const int tw=MeasureText(text,size);
                DrawRectangle(screen_width/2-tw/2-14,y-6,tw+28,size+12,Fade(BLACK,.55F));
                DrawText(text,screen_width/2-tw/2,y,size,colour);
            };
            const int base=screen_height-(touch_ui ? 250 : 150);
            if(skydiver.stage()==DiveStage::Aboard) {
                const auto& ride=drop_fleet[static_cast<std::size_t>(drop_ride)];
                const int jumpers=static_cast<int>(std::count_if(bot_jumps.begin(),bot_jumps.end(),[&](const auto& j){return j.helicopter==drop_ride && drop_clock<j.jump_time;}))+1;
                centred(TextFormat("HELICOPTER %d OF %d: %s  |  %d ABOARD",drop_ride+1,static_cast<int>(drop_fleet.size()),game::aircraft::heading_name(ride.heading),jumpers),140,18,Color{255,220,120,255});
                centred(touch_ui ? "TAP JUMP TO LEAVE THE HELICOPTER" : "SPACE: JUMP   |   M: MAP (the bright line is your route)",base,24,RAYWHITE);
                if(drop_clock<switch_window && drop_fleet.size()>1)
                    centred(TextFormat(touch_ui ? "TAP LOAD TO SWITCH HELICOPTER (%d s)" : "R: SWITCH HELICOPTER (%d s)",static_cast<int>(std::ceil(switch_window-drop_clock))),base+40,20,Color{170,220,255,255});
                const float left=game::aircraft::last_jump_time(ride)-drop_clock;
                if(left<15) centred(TextFormat("LAST LAND AHEAD - AUTO JUMP IN %d",static_cast<int>(std::ceil(std::max(0.0F,left)))),base+40,20,Color{255,150,90,255});
            } else {
                const Vector3 body=skydiver.position();
                const float ground=world::physics::WorldCollision::ground_height(body,body.y-1,verda_region);
                const float height=std::max(0.0F,skydiver.height_above(ground));
                if(skydiver.stage()==DiveStage::Freefall) {
                    centred(skydiver.can_deploy() ? (touch_ui ? "TAP JUMP TO OPEN THE PARACHUTE" : "SPACE: OPEN THE PARACHUTE") : "FREEFALL",base,24,RAYWHITE);
                    centred("FORWARD: GLIDE   |   LOOK DOWN + FORWARD: DIVE",base+40,17,Color{220,220,220,255});
                } else {
                    centred("STEER WHERE YOU LOOK   |   FORWARD: FASTER   |   BACK: BRAKE",base,18,RAYWHITE);
                }
                // Altimeter on the right: height above the ground, the auto-open mark, the speed.
                const int bar_x=screen_width-70,bar_top=screen_height/2-130,bar_h=260;
                DrawRectangle(bar_x-6,bar_top-30,62,bar_h+70,Fade(BLACK,.5F));
                DrawRectangle(bar_x+14,bar_top,10,bar_h,Fade(WHITE,.25F));
                const auto y_of=[&](float metres){return bar_top+bar_h-static_cast<int>(std::clamp(metres/700.0F,0.0F,1.0F)*bar_h);};
                DrawRectangle(bar_x+8,y_of(game::aircraft::Skydiver::auto_open)-1,22,3,Color{255,170,60,255});
                DrawRectangle(bar_x+6,y_of(height)-3,26,6,Color{120,220,255,255});
                DrawText(TextFormat("%.0f m",height),bar_x-2,bar_top-24,16,RAYWHITE);
                DrawText(TextFormat("%.0f km/h",Vector3Length(skydiver.velocity())*3.6F),bar_x-4,bar_top+bar_h+8,13,LIGHTGRAY);
            }
        }
        if(poker_open) poker_table.draw(poker,loot_session.economy().money-poker_buy_in,"LA VERDA MANO",screen_width,screen_height,static_cast<float>(GetTime()));
        if(map_screen.is_open()) {
            game::MapScreen::View view;
            view.player=player.position;view.yaw=player.yaw;view.font=&sign_renderer.font();
            if(long_road.on()) view.road=long_road.ahead();
            if(game_mode==game::GameMode::BattleRoyale) {
                const auto zone=mode_session.zone();
                view.circle_radius=zone.radius;view.circle_center=zone.center;
                if(zone.next_radius<zone.radius-1) {view.next_radius=zone.next_radius;view.next_center=zone.next_center;}
                if(dropping && drop_flying) {
                    view.flight=true;
                    for(const auto& path:drop_fleet) {
                        const bool mine=path.index==drop_ride && skydiver.stage()==game::aircraft::DiveStage::Aboard;
                        view.flights.push_back({path.start,path.end,game::aircraft::helicopter_position(path,drop_clock),mine});
                    }
                }
            }
            for(const auto& stop:bus_line.stops()) view.stops.push_back(stop.shelter);
            if(bus_line.running()) for(const auto& bus:bus_line.buses()) if(bus.running) view.buses.push_back({bus.position,bus.yaw});
            // The underworld only on a map that is its business: a cop knows every hideout and what
            // the Policio cleared; a gangster their own gang's; nobody else any of it.
            for(const auto& crew:mafio.crews()) {
                const auto& gang=game::mafia::gangs[static_cast<std::size_t>(crew.gang)];
                const bool known=career.on_duty() || crew.gang==player_gang();
                if(!known) continue;
                if(crew.disbanded) {view.cleared.push_back(crew.door);continue;}
                view.turf.push_back({crew.door,gang.color});
                if(crew.base) view.bases.push_back({crew.door,gang.color,std::string(gang.name)});
            }
            // The truckers' brotherhood's home: La Ringo Okcidento (a brother's map).
            if(game::rules_for(game_mode).civilian_life && career.trucker())
                view.bases.push_back({world::highways::brotherhood_home().front_door(0),Color{232,140,40,255},"LA FRATECO - LA RINGO",true});
            // A gangster's map: who holds every town and ranch, the tags, the standings.
            if(const int mine=player_gang();mine>=0 && !territory.turfs().empty()) {
                view.gang_map=true;
                int yours=0;
                for(std::size_t i=0;i<territory.turfs().size();++i) {
                    const auto& t=territory.turfs()[i];
                    const bool held=territory.controls(static_cast<int>(i),mine);
                    yours+=held;
                    if(t.ranch>=0) {
                        const auto& family=territory.families()[static_cast<std::size_t>(t.ranch)];
                        const bool tied=family.stance!=game::mafia::Stance::Independent && family.gang>=0;
                        const std::string holder=family.name+(family.stance==game::mafia::Stance::Allied ? " - with "+gang_name(family.gang) :
                            family.stance==game::mafia::Stance::Extorted ? " - pays "+gang_name(family.gang) : family.fierce ? " - fiercely independent" : " - independent");
                        view.territory.push_back({t.centre,t.radius,tied ? faction_color(family.gang) : faction_color(t.owner),t.name,holder,100,held,true});
                    } else if(t.cleared) view.territory.push_back({t.centre,t.radius,Color{90,150,255,255},t.name,"cleared by the Policio",0,false,false});
                    else view.territory.push_back({t.centre,t.radius,faction_color(t.owner),t.name,gang_name(t.owner),t.hold,held,false});
                }
                for(const auto& tag:territory.tags()) view.tags.push_back({tag.position,faction_color(tag.gang)});
                for(const int f:territory.ranking()) {
                    std::string line=faction_name(f);
                    if(f<game::mafia::gang_count) line+=TextFormat("  -  %d towns, %d ranches",territory.towns_of(f),territory.ranches_with(f));
                    else line+=territory.families()[static_cast<std::size_t>(f-game::mafia::gang_count)].stance==game::mafia::Stance::Independent ? "  -  their own ranch" : "";
                    if(f==mine) line+="  (YOU)";
                    view.standings.push_back({line,faction_color(f)});
                }
                view.gang_goal=island_ruled ? "YOUR GANG RULES VERDA" :
                    TextFormat("Take the island: %d of %d turfs are yours",yours,static_cast<int>(territory.turfs().size()));
            }
            if(game::rules_for(game_mode).civilian_life && penthouse.found()) {
                view.home=penthouse.to_world({0,0,0});
                view.home_owned=game::economy::Penthouse::owned(loot_session.economy());
            }
            view.marks=compass_marks;
            // The ballparks on the map, each in its club's colour.
            if(game::rules_for(game_mode).civilian_life)
                for(const auto& site:parks)
                    if(site.team>=0)
                        view.marks.push_back({site.to_world(world::ballpark::gate),game::hud::Glyph::Shop,game::sports::teams[static_cast<std::size_t>(site.team)].primary,
                            TextFormat("%s BALLPARK",game::sports::teams[static_cast<std::size_t>(site.team)].nick),false});
            // Picolando's four pizzerias.
            if(game::rules_for(game_mode).civilian_life)
                for(const auto& shop:pizza_world.shops)
                    view.marks.push_back({shop.door,game::hud::Glyph::Shop,Color{214,34,30,255},shop.name,false});
            if(game::rules_for(game_mode).civilian_life && tower_here && !game::economy::SkyPenthouse::owned(loot_session.economy()))
                view.marks.push_back({tower_site.to_world(world::tower::door),game::hud::Glyph::Home,Color{230,90,90,255},
                    TextFormat("PENTHOUSE FOR SALE %lld kr",static_cast<long long>(game::economy::SkyPenthouse::price)),false});
            // The marinas (your boats; the boatyard at Suda Haveno) and Parkumejo Centra's valet (your cars).
            if(game::rules_for(game_mode).civilian_life && verda_region.coastal_layout())
                for(const auto& m:world::marina::marinas)
                    view.marks.push_back({m.desk(),game::hud::Glyph::Dock,Color{90,170,230,255},m.boatyard ? "BOATEJO & BOATFAREJO" : "BOATEJO",false});
            if(game::rules_for(game_mode).civilian_life && verda_region.coastal_layout()) {
                for(const auto& r:world::boat_ramps::ramps) view.marks.push_back({r.top(),game::hud::Glyph::Dock,Color{90,170,230,255},"LANĈEJO",false});
                view.marks.push_back({world::aquarium::front(),game::hud::Glyph::Dock,Color{90,200,230,255},"AKVARIO",false});
                if(aquarium_hunt.started())
                    for(std::size_t i=0;i<game::aquarium::lost_count;++i)
                        if(aquarium_hunt.state(i)==game::aquarium::State::Lost)
                            view.marks.push_back({game::aquarium::seen_centre(i),game::hud::Glyph::Objective,Color{250,214,40,255},
                                                  std::string("FIŜO: ")+game::fishing::info(game::aquarium::lost[i].species).name,false});
                for(const auto& g:world::home_garage::garages) {
                    const bool mine=std::find(loot_session.economy().properties.begin(),loot_session.economy().properties.end(),
                                              std::string(g.owner))!=loot_session.economy().properties.end();
                    if(mine) view.marks.push_back({g.keypad(),game::hud::Glyph::Home,Color{255,214,90,255},"VIA GARAĜO",false});
                    else if(g.price>0) view.marks.push_back({g.keypad(),game::hud::Glyph::Home,Color{230,90,90,255},"GARAĜO "+std::to_string(g.price/1000)+" 000 kr",false});
                }
            }
            if(game::rules_for(game_mode).civilian_life && garage_here)
                view.marks.push_back({garage_site.to_world(world::garage::valet_desk),game::hud::Glyph::Shop,Color{90,170,230,255},"PARKISTO",false});
            if(game::rules_for(game_mode).civilian_life && garage_here && !game::economy::SkyMansion::owned(loot_session.economy()))
                view.marks.push_back({garage_site.to_world(world::garage::door),game::hud::Glyph::Home,Color{230,90,90,255},
                    TextFormat("MANSION FOR SALE %lld kr",static_cast<long long>(game::economy::SkyMansion::price)),false});
            for(const auto& home:homes_for_sale) {
                const bool mine=game::economy::owns(loot_session.economy(),home);
                view.marks.push_back({home.board,game::hud::Glyph::Home,mine ? Color{255,214,90,255} : Color{230,90,90,255},
                    mine ? "HOME" : TextFormat("FOR SALE %lld kr",static_cast<long long>(home.price)),false});
            }
            if(clothing_store && std::hypot(clothing_store->front.x-player.position.x,clothing_store->front.z-player.position.z)>=900)
                view.marks.push_back({clothing_store->front,game::hud::Glyph::Shop,Color{60,200,130,255},"VESTAĴEJO",false});
            view.marks.push_back({prison_intake,game::hud::Glyph::Police,Color{170,170,176,255},"ŜTATA MALLIBEREJO",false});
            for(int i=0;career.on_duty() && i<patrol_open && i<static_cast<int>(patrol_posts.size());++i) {   // a cop's map: every outpost
                const auto& post=patrol_posts[static_cast<std::size_t>(i)];
                if(std::hypot(post.at.x-player.position.x,post.at.z-player.position.z)>=1400)
                    view.marks.push_back({post.at,game::hud::Glyph::Police,Color{214,170,100,255},"ŜOSEA PATROLO",false});
            }
            if(game::rules_for(game_mode).civilian_life && !territory.turfs().empty() && underworld()) {
                const auto balance=territory.balance(player_gang());
                view.law=balance.law;view.crime=balance.crime;
                if(player_gang()>=0) view.crime_color=game::mafia::gangs[static_cast<std::size_t>(player_gang())].color;
            }
            map_screen.draw(verda_region,view,settings,screen_width,screen_height);
        }
#ifdef OUTLAND_BANKA
        if(bank_available && !map_screen.is_open() && !pause_menu.is_open() && !inventory_open)
            city_bank.draw(screen_width,screen_height);
#endif
        // Mouse look waits for a click in the browser (pointer lock needs one).
        if(mouse_wanted && !mouse_captured && !pause_menu.is_open() && game_mode!=game::GameMode::Home) {
            const char* line="CLICK TO PLAY  -  the mouse looks around, ESC for the menu";
            const int size=22, tw=MeasureText(line,size);
            DrawRectangle(screen_width/2-tw/2-16,screen_height/2-64,tw+32,40,Fade(BLACK,.7F));
            DrawText(line,screen_width/2-tw/2,screen_height/2-55,size,RAYWHITE);
        }
#ifdef OUTLAND_STELA
        stela_lift.draw(screen_width,screen_height);
#endif
        // Kristala Turo's elevator ride: dim, the floors counting by, then the doors open.
        if(lift_ride>=0) {
            const float a=lift_ride<.5F ? lift_ride/.5F : lift_ride>lift_time-.5F ? (lift_time-lift_ride)/.5F : 1.0F;
            DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,std::clamp(a,0.0F,1.0F)*.92F));
            const float t=std::clamp((lift_ride-.4F)/(lift_time-1.0F),0.0F,1.0F);
            const int level=static_cast<int>(std::round(lift_up ? t*25 : (1-t)*25));
            const char* text=TextFormat("KRISTALA TURO   %s %d",lift_up ? "^" : "v",level);
            const int tw=MeasureText(text,30);
            DrawText(text,screen_width/2-tw/2,screen_height/2-15,30,Fade(GOLD,std::clamp(a,0.0F,1.0F)));
        }
#ifdef OUTLAND_RESCUE
        if(!campaign_path.empty() && film_cover>0) DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,std::min(film_cover,1.0F)));
#endif
        if(!campaign_path.empty() && story.fade()>0) {
            DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,story.fade()));
            if(story.fade()>.6F) {
                const char* caption=story.caption();
                const Font& f=sign_renderer.font();
                const float cw=MeasureTextEx(f,caption,26,1).x;
                DrawTextEx(f,caption,{screen_width/2-cw/2,screen_height/2-13.0F},26,1,Fade(Color{236,240,226,255},(story.fade()-.6F)/.4F));
            }
        }
        if(touch_editor.is_open()) touch_editor.draw(settings,screen_width,screen_height,&sign_renderer.font());
        else pause_menu.draw(settings,screen_width,screen_height,&sign_renderer.font(),can_quit_game);
        // The FPS counter: always in development builds, and when SETTINGS turns it on.
#ifdef OUTLAND_DEV_TOOLS
        constexpr bool dev_fps=true;
#else
        constexpr bool dev_fps=false;
#endif
        if(dev_fps || settings.show_fps) DrawFPS(screen_width - 90, 10);

        if(perf.enabled()) {
            DrawRectangle(8,screen_height-102,std::min(screen_width-16,670),70,Fade(BLACK,.8F));
            DrawText(TextFormat("CPU ms: sim %.1f | terrain %.1f | grass %.1f | world %.1f | bodies %.1f",
                perf.average(FrameStage::Simulation),perf.average(FrameStage::Terrain),perf.average(FrameStage::Foliage),
                perf.average(FrameStage::World),perf.average(FrameStage::Characters)),16,screen_height-94,14,RAYWHITE);
            DrawText(TextFormat("peak ms: %.1f / %.1f / %.1f / %.1f / %.1f | terrain %d | grass work %d (max 24)",
                perf.peak(FrameStage::Simulation),perf.peak(FrameStage::Terrain),perf.peak(FrameStage::Foliage),
                perf.peak(FrameStage::World),perf.peak(FrameStage::Characters),terrain_world.chunk_count(),foliage_system.evaluations_last_frame()),16,screen_height-70,14,GOLD);
            DrawText("Submission timings only; compare FPS on device. OUTLAND_PERF=0 hides this panel.",16,screen_height-48,12,LIGHTGRAY);
            // The same numbers in the log every two seconds, for runs nobody is watching.
            static double next_log=0;
            if(GetTime()>=next_log) {
                next_log=GetTime()+2;
                TraceLog(LOG_INFO,"PERF fps %d frame %.1f ms scale %.2f models %d meshes %d [region %.2f assets %.2f cars %.2f signs %.2f] {bots %.2f npcs %.2f vehicles %.2f} | sim %.2f terrain %.2f grass %.2f world %.2f bodies %.2f",GetFPS(),GetFrameTime()*1000,render_scale.scale(),world_draw_stats().models,world_draw_stats().meshes,world_draw_stats().region,world_draw_stats().assets,world_draw_stats().cars,world_draw_stats().signs,world_draw_stats().bots,world_draw_stats().npcs,world_draw_stats().vehicles,
                    perf.average(FrameStage::Simulation),perf.average(FrameStage::Terrain),perf.average(FrameStage::Foliage),
                    perf.average(FrameStage::World),perf.average(FrameStage::Characters));
            }
        }
