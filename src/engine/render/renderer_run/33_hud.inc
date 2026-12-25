// Renderer::run(), part 33_hud: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // HUD
        // ====================================================

        // (No title, mode name or camera label in play: as much of the game in view as can be.)

        if(!island_life.empty() && !creator_active) {
            const auto clock_label=island_life.clock().label();
            const int clock_width=MeasureText(clock_label.c_str(),18);
#ifdef OUTLAND_WAYFINDER
            if(game_mode!=game::GameMode::Explore || lan_match)
#endif
            DrawText(clock_label.c_str(),screen_width/2-clock_width/2,10,18,BLACK);
            const Vector3 feet{player.position.x,player.position.y-1.0F,player.position.z};
            if(const auto* resident=poker_open || vehicles.driver() || story.talking() ? nullptr : island_life.facing(feet,Vector3Subtract(camera.target,camera.position),3.5F)) {
                // Names are Esperanto (Paŭlo, Kovač): drawn with the sign font, which has the letters.
                auto line=island_life.describe(*resident);
                if(const auto* verdan=verdan_of(*resident)) line+=acquaintances.friend_of(verdan->id) ? "  - a friend" : acquaintances.met(verdan->id)>0 ? "  - you've met" : "";
                const Font& font=sign_renderer.font();
                const int width=static_cast<int>(MeasureTextEx(font,line.c_str(),17,1).x);
                // Over the USE prompt (which sits at screen_height-134), clear of the weapon panel.
                DrawRectangle(screen_width/2-width/2-8,screen_height-166,width+16,26,Fade(BLACK,.55F));
                DrawTextEx(font,line.c_str(),{static_cast<float>(screen_width/2-width/2),static_cast<float>(screen_height-162)},17,1,RAYWHITE);
            }
        }

        const int center_x=screen_width/2, center_y=screen_height/2;
        // A red dot shows its dot once the gun is up (in third person, as soon as aiming starts).
        const bool red_dot_up=controls.aim && !driving && weapons.available() && sight==game::combat::Sight::RedDot && !creator_active;
        if(scoped && !creator_active) game::combat::CombatRenderer::draw_sight_view(sight,screen_width,screen_height,1);
        else if(red_dot_up) game::combat::CombatRenderer::draw_sight_view(sight,screen_width,screen_height,(fp_aim_blend-.6F)/.4F);
        // On iron sights the sights are the aim: the crosshair gives way to them.
        const bool irons_up=controls.aim && !driving && weapons.available() && sight==game::combat::Sight::Iron && !creator_active && fp_aim_blend>.7F;
#ifdef OUTLAND_STREETSCAPE
        if(weapon_input.braced && !scoped && !inventory_open && !map_screen.is_open())
            DrawTextEx(GetFontDefault(),"BRACED",{screen_width*.5F-28,screen_height*.5F+48},14,1,{151,231,194,235});
#endif
        const int gap=static_cast<int>((controls.aim ? 3 : 8)+movement_amount*5+recoil_pitch*180);
        const Color crosshair_color=weapons.hit_marker()>0 ?
            (weapons.last_headshot() ? ORANGE : GREEN) : RAYWHITE;
        if(irons_up) {
            // Focus on the sights: the edges of the view darken a little.
            const auto edge=static_cast<unsigned char>(std::clamp((fp_aim_blend-.7F)/.3F,0.0F,1.0F)*90);
            const int band=screen_height/4;
            DrawRectangleGradientV(0,0,screen_width,band,Color{0,0,0,edge},Color{0,0,0,0});
            DrawRectangleGradientV(0,screen_height-band,screen_width,band,Color{0,0,0,0},Color{0,0,0,edge});
            DrawRectangleGradientH(0,0,band,screen_height,Color{0,0,0,edge},Color{0,0,0,0});
            DrawRectangleGradientH(screen_width-band,0,band,screen_height,Color{0,0,0,0},Color{0,0,0,edge});
        }
        if(!scoped && !red_dot_up && !irons_up) {
            DrawLine(center_x-gap-6,center_y,center_x-gap,center_y,crosshair_color);
            DrawLine(center_x+gap,center_y,center_x+gap+6,center_y,crosshair_color);
            DrawLine(center_x,center_y-gap-6,center_x,center_y-gap,crosshair_color);
            DrawLine(center_x,center_y+gap,center_x,center_y+gap+6,crosshair_color);
        }
        if (weapons.hit_marker()>0) {
            DrawLine(center_x-10,center_y-10,center_x-5,center_y-5,crosshair_color);
            DrawLine(center_x+5,center_y+5,center_x+10,center_y+10,crosshair_color);
            DrawLine(center_x-10,center_y+10,center_x-5,center_y+5,crosshair_color);
            DrawLine(center_x+5,center_y-5,center_x+10,center_y-10,crosshair_color);
        }
        // Kill confirmation: a red cross over the crosshair, and the streak.
        if (combat_feedback.kill_marker()>0) {
            const float k=combat_feedback.kill_marker()/game::combat::CombatFeedback::kill_life;
            const float r=12+10*(1-k);
            const Color red{235,52,40,static_cast<unsigned char>(255*std::min(1.0F,k*1.5F))};
            DrawLineEx({center_x-r,center_y-r},{center_x-r*.4F,center_y-r*.4F},3,red);
            DrawLineEx({center_x+r*.4F,center_y+r*.4F},{center_x+r,center_y+r},3,red);
            DrawLineEx({center_x-r,center_y+r},{center_x-r*.4F,center_y+r*.4F},3,red);
            DrawLineEx({center_x+r*.4F,center_y-r*.4F},{center_x+r,center_y-r},3,red);
            const int streak=combat_feedback.streak();
            const char* label=streak>=4 ? "RAMPAGE" : streak==3 ? "TRIPLE KILL" : streak==2 ? "DOUBLE KILL" : "ELIMINATED";
            DrawText(label,center_x-MeasureText(label,22)/2,center_y-70,22,red);
        }
        // Damage numbers float off whatever was hit: orange for heads, red for the killing blow.
        {
            const Vector3 view=Vector3Subtract(camera.target,camera.position);
            for (const auto& number:combat_feedback.numbers()) {
                if (Vector3DotProduct(view,Vector3Subtract(number.position,camera.position))<=0) continue;
                const Vector2 at=GetWorldToScreen(number.position,camera);
                const float life=std::clamp(number.life/game::combat::CombatFeedback::number_life,0.0F,1.0F);
                const unsigned char alpha=static_cast<unsigned char>(255*std::min(1.0F,life*2));
                const Color colour=number.kill ? Color{240,60,46,alpha} : number.headshot ? Color{255,170,40,alpha} : Color{255,255,255,alpha};
                const char* text=number.amount>0 ? TextFormat(number.kill ? "%.0f  X" : "%.0f",number.amount) : "X";
                const int size=number.headshot || number.kill ? 24 : 19;
                DrawText(text,static_cast<int>(at.x)-MeasureText(text,size)/2+1,static_cast<int>(at.y)+1,size,Color{0,0,0,static_cast<unsigned char>(alpha/2)});
                DrawText(text,static_cast<int>(at.x)-MeasureText(text,size)/2,static_cast<int>(at.y),size,colour);
            }
        }
        // A binding's short name for the HUD ("LMB", "R", ...).
        const auto key_of=[&](input::Action action) {
            static std::string name;
            const int code=settings.bindings[action][0]!=0 ? settings.bindings[action][0] : settings.bindings[action][1];
            name=code==input::Bindings::mouse(MOUSE_BUTTON_LEFT) ? "LMB" : code==input::Bindings::mouse(MOUSE_BUTTON_RIGHT) ? "RMB" :
                code==input::Bindings::wheel ? "WHEEL" : input::Bindings::name(code);
            return name;
        };
        // Fishing: the cast's power while winding up, STRIKE when it bites, and the line's tension in
        // the fight - keep it out of the red (reel) without letting it go slack (ease off too long).
        if(fishing.active() && !creator_active && !inventory_open) {
            namespace F=game::fishing;
            const int bw=std::min(360,screen_width-80),bx=screen_width/2-bw/2,by=screen_height-250;
            const Font& font=sign_renderer.font();
            const auto label=[&](const char* text,int y,int size,Color colour) {
                const int w=static_cast<int>(MeasureTextEx(font,text,static_cast<float>(size),1).x);
                DrawTextEx(font,text,{static_cast<float>(screen_width/2-w/2+1),static_cast<float>(y+1)},static_cast<float>(size),1,Fade(BLACK,.6F));
                DrawTextEx(font,text,{static_cast<float>(screen_width/2-w/2),static_cast<float>(y)},static_cast<float>(size),1,colour);
            };
            const std::string fire_key=touch_ui ? std::string(boat_fish ? "ROD" : "FIRE") : key_of(input::Action::Fire);
            const char* fire=fire_key.c_str();
            switch(fishing.stage()) {
                case F::Stage::Ready:
                    label(TextFormat("Hold %s to wind up the cast%s",fire,loot_session.inventory().count("bait")>0 ? "" : "  (no bait - bites come slower)"),by,18,RAYWHITE);
                    break;
                case F::Stage::Winding: {
                    DrawRectangle(bx-2,by-2,bw+4,18,Fade(BLACK,.6F));
                    const float dist=fishing.preview_distance();
                    const float x=player.position.x+std::sin(fish_yaw)*dist,z=player.position.z+std::cos(fish_yaw)*dist;
                    const bool wet=fish_water_at(x,z,player.position.y-1);
                    const Color cue=wet ? Color{76,225,195,255} : Color{255,127,95,255};
                    DrawRectangle(bx,by,static_cast<int>(bw*fishing.power()),14,cue);
                    label(TextFormat(wet ? "%.0f m - release to cast" : "%.0f m - dry land, turn toward water",dist),by-26,18,cue);
                    break;
                }
                case F::Stage::Waiting:
                    label(TextFormat("Watch the float... %s",F::water_name(fish_water)),by,17,Fade(RAYWHITE,.8F));
                    break;
                default: break;
            }
            // From a boat: how full her hold is.
            // (Not while the catch is held up: its line says where it went.)
            if(const auto* boat=boat_fish && fishing.stage()!=F::Stage::Landed ? vehicles.driver() : nullptr)
                if(const int room=hold_room_of(boat->id);room>0) {
                    const int used=hold_used(hold_key(boat->id));
                    label(TextFormat("Fish hold %d / %d",used,room),by+52,16,used>=room ? Color{255,120,90,255} : Fade(RAYWHITE,.75F));
                }
            switch(fishing.stage()) {
                case F::Stage::Bite: {
                    const float pulse=.6F+.4F*std::sin(static_cast<float>(GetTime())*18);
                    DrawRectangle(bx,by+26,bw,5,Fade(BLACK,.6F));
                    DrawRectangle(bx,by+26,static_cast<int>(bw*fishing.strike_remaining()),5,GOLD);
                    label(TextFormat("STRIKE! - %s",fire),by-8,30,Fade(Color{255,90,60,255},pulse));
                    break;
                }
                case F::Stage::Fight: {
                    const float k=std::clamp(fishing.tension(),0.0F,1.0F);
                    DrawRectangle(bx-2,by-2,bw+4,22,Fade(BLACK,.6F));
                    // The zones: slack (grey), good (green), strained (yellow), breaking (red).
                    DrawRectangle(bx,by,static_cast<int>(bw*.12F),18,Color{90,90,90,180});
                    DrawRectangle(bx+static_cast<int>(bw*.12F),by,static_cast<int>(bw*.58F),18,Color{50,120,60,180});
                    DrawRectangle(bx+static_cast<int>(bw*.7F),by,static_cast<int>(bw*.15F),18,Color{170,150,40,180});
                    DrawRectangle(bx+static_cast<int>(bw*.85F),by,bw-static_cast<int>(bw*.85F),18,Color{170,50,40,180});
                    const int nx=bx+static_cast<int>(bw*k);
                    DrawRectangle(nx-3,by-5,6,28,RAYWHITE);
                    const char* say=k>.85F ? "EASE OFF!" : k<.12F ? "REEL - it's slack!" : fishing.running() ? "It's running - careful" : "Reel it in";
                    const Color c=k>.85F ? Color{255,90,60,255} : k<.12F ? Color{200,200,200,255} : RAYWHITE;
                    label(say,by-28,20,c);
                    label(TextFormat("%.0f m out",fishing.line_out()),by+26,16,Fade(RAYWHITE,.8F));
                    break;
                }
                default: break;
            }
        }
        // At the wheel of a big rig: the trailer (dropped or hitched) - J, or a tap here on a touch screen.
        if(const auto* car=vehicles.driver();car && !creator_active && !inventory_open)
            if(const auto* asset=vehicles.asset(verda_region,car->id);asset && asset->vehicle.definition=="semi") {
                const bool on=freight.hitched(car->id);
                if(touch_ui) {
                    const Vector2 spot{screen_width*.42F-150,screen_height-92.0F};
                    DrawCircleV(spot,34,Fade(BLACK,.45F));
                    const char* l=on ? "DROP" : "HITCH";
                    DrawText(l,static_cast<int>(spot.x-MeasureText(l,16)/2.0F),static_cast<int>(spot.y-8),16,on ? RAYWHITE : ORANGE);
                } else if(std::abs(car->speed)<1) {
                    const char* l=on ? "J - DROP THE TRAILER" : "J - HITCH THE TRAILER";
                    DrawText(l,24,screen_height-236,16,on ? Color{220,220,220,200} : ORANGE);
                }
                if(asset->vehicle.gun && !touch_ui) DrawText("ROOF GUN - LMB FIRE, LOOK TO AIM",24,screen_height-256,16,Color{240,200,90,220});
            }
        // At the wheel with a trailer of the player's own to work (docs/trailers.md): what HITCH does now.
        if(const auto* car=vehicles.driver();car && !tow_action.empty() && !creator_active && !inventory_open) {
            if(touch_ui) {
                const Vector2 spot{screen_width*.42F-150,screen_height-92.0F};
                DrawCircleV(spot,34,Fade(BLACK,.45F));
                const std::string_view a=tow_action;
                const char* l=a.starts_with("DROP") ? "DROP" : a.starts_with("HITCH") ? "HITCH" : a.starts_with("LAUNCH") ? "LAUNCH" :
                              a.starts_with("WINCH") ? "WINCH" : "LOAD";
                DrawText(l,static_cast<int>(spot.x-MeasureText(l,16)/2.0F),static_cast<int>(spot.y-8),16,a.starts_with("DROP") ? RAYWHITE : ORANGE);
            } else {
                const std::string l="J - "+tow_action;
                DrawText(l.c_str(),24,screen_height-236,16,tow_action.starts_with("DROP") ? Color{220,220,220,200} : ORANGE);
            }
        }
        if(vehicles.driver() && vehicle_stuck>stuck_seconds && game_mode==game::GameMode::Explore && !creator_active && !inventory_open) {
            const auto* stuck_asset=vehicles.asset(verda_region,vehicles.driver()->id);
            const auto* stuck_type=stuck_asset ? vehicles.definition(*stuck_asset) : nullptr;
            const bool afloat=stuck_type && stuck_type->boat();
            const std::string reload_key=key_of(input::Action::Reload);
            const char* l=afloat ? (touch_ui ? "AGROUND? RELOAD - A TOW INTO DEEPER WATER" : TextFormat("AGROUND? %s - A TOW INTO DEEPER WATER",reload_key.c_str())) :
                touch_ui ? "STUCK? RELOAD - BACK ON THE ROAD" : TextFormat("STUCK? %s - BACK ON THE ROAD",reload_key.c_str());
            DrawText(l,24,screen_height-276,18,ORANGE);
        }
        // Driving with a pistol or SMG: what is in the hand for a drive-by (over the speedometer).
        if((drive_by || ride_by) && !creator_active && !inventory_open) {
            const char* line=TextFormat(ride_by ? "PASSENGER  %s  %d / %d   %s" : "DRIVE-BY  %s  %d / %d   %s",weapons.weapon().name,weapons.ammo().loaded,weapons.ammo().reserve,
                touch_ui ? "" : "LMB FIRE - LOOK TO AIM");
            const int lw=MeasureText(line,18);
            DrawRectangle(12,screen_height-206,lw+24,30,Fade(BLACK,.6F));
            DrawText(line,24,screen_height-200,18,weapons.ammo().loaded>0 ? RAYWHITE : ORANGE);
        }
        if (touch_ui && !creator_active && !inventory_open && !build_mode.active() && !driving) {
            // On a touch screen the stick lives bottom left: the gun is one short line up top instead.
            const char* held=rod_in_hands ? TextFormat("FISHING ROD  bait %d",loot_session.inventory().count("bait")) :
                weapons.available() ? TextFormat("%s  %d/%d",weapons.weapon().name,weapons.ammo().loaded,weapons.ammo().reserve) : weapons.holstered() ? "UNARMED" : "NO WEAPON - BAG";
            const bool empty=weapons.available() && weapons.ammo().loaded==0 && !weapons.unlimited();
            const char* line=weapons.reload_remaining()>0 ? TextFormat("%s  RELOADING",held) : empty ? TextFormat("%s  EMPTY - LOAD",held) : held;
            DrawText(line,17,49,16,Color{0,0,0,150});
            DrawText(line,16,48,16,weapons.reload_remaining()>0 || empty ? ORANGE : RAYWHITE);
        }
        else if (!creator_active && !inventory_open && !build_mode.active() && !driving) {
            DrawRectangle(12,screen_height-103,320,weapons.reload_remaining()>0 || (weapons.available() && weapons.ammo().loaded==0) ? 91 : 68,Fade(BLACK,.65F));
            {
                // Long names (VR7 ROCKET LAUNCHER) shrink to stay clear of the sight label.
                const char* held=rod_in_hands ? "FISHING ROD" : weapons.available()?weapons.weapon().name:weapons.holstered() ? "UNARMED" : "NO WEAPON - OPEN BAG";
                int size=19;
                while(size>12 && weapons.available() && MeasureText(held,size)>170) --size;
                DrawText(held,24,screen_height-94+(19-size)/2,size,RAYWHITE);
            }
            DrawText(TextFormat("NADES %d",grenades.count()),222,screen_height-68,16,grenades.count()>0 ? Color{190,220,150,255} : GRAY);
            if(const int armour=armour_level(); armour>0)
                DrawText(armour==2 ? "ARMOUR II  -45%" : "ARMOUR I  -30%",200,screen_height-112,14,game::inventory::LootUI::rarity_color(armour==2 ? game::inventory::Rarity::Epic : game::inventory::Rarity::Rare));
            if(weapons.available()) DrawText(game::combat::sight_info(sight).name,
                200,screen_height-92,14,sight==game::combat::Sight::Iron ? GRAY : Color{235,120,110,255});
            if (weapons.unlimited()) DrawText("AMMO UNLIMITED - DEV LAB",24,screen_height-68,18,YELLOW);
            else if(!weapons.holstered()) DrawText(TextFormat("%d / %d",weapons.ammo().loaded,weapons.ammo().reserve),
                24,screen_height-68,22,RAYWHITE);
            else if(rod_in_hands) DrawText(TextFormat("bait %d  %s: put away",loot_session.inventory().count("bait"),key_of(input::Action::NextWeapon).c_str()),24,screen_height-64,14,GRAY);
            else DrawText(TextFormat("%s: draw a gun",key_of(input::Action::NextWeapon).c_str()),24,screen_height-64,14,GRAY);
            if (weapons.reload_remaining()>0) DrawText(TextFormat("RELOADING %.1fs",weapons.reload_remaining()),
                24,screen_height-39,16,ORANGE);
            else if(weapons.available() && weapons.ammo().loaded==0 && !weapons.unlimited()) {
                // Only what needs doing: no standing list of controls (they are in the menu).
                // (FIRE reloads an empty gun too; with nothing left to load, say so.)
                const std::string line=weapons.ammo().reserve==0 ? std::string("OUT OF AMMO - FIND MORE OR SWITCH GUNS")
                                       : touch_ui ? std::string("EMPTY - FIRE OR LOAD TO RELOAD") : "EMPTY - FIRE OR "+key_of(input::Action::Reload)+" TO RELOAD";
                DrawText(line.c_str(),24,screen_height-39,12,ORANGE);
            }
        }

        if (!creator_active && player_health.alive()) {
            // Hurt: the screen's edges flash red, and an arrow points to whoever did it. Low on
            // health, the edges pulse.
            const float low=std::clamp(1-player_health.current()/(player_health.maximum()*.3F),0.0F,1.0F);
            const float pulse=low*(.22F+.12F*std::sin(static_cast<float>(GetTime())*6));
            const float edge=std::clamp(combat_feedback.flash()*.55F+pulse,0.0F,.75F);
            if (edge>0) {
                const Color red{200,20,16,static_cast<unsigned char>(255*edge)}, clear{200,20,16,0};
                const int band_w=screen_width/6, band_h=screen_height/5;
                DrawRectangleGradientH(0,0,band_w,screen_height,red,clear);
                DrawRectangleGradientH(screen_width-band_w,0,band_w,screen_height,clear,red);
                DrawRectangleGradientV(0,0,screen_width,band_h,red,clear);
                DrawRectangleGradientV(0,screen_height-band_h,screen_width,band_h,clear,red);
            }
            if (combat_feedback.indicator()>0) {
                const Vector3 look=Vector3Subtract(camera.target,camera.position);
                const Vector3 to=Vector3Subtract(combat_feedback.source(),camera.position);
                const float angle=std::atan2(to.x,to.z)-std::atan2(look.x,look.z);
                const float sx=-std::sin(angle), sy=-std::cos(angle);
                const Vector2 c{screen_width*.5F,screen_height*.5F};
                const unsigned char alpha=static_cast<unsigned char>(std::min(1.0F,combat_feedback.indicator())*220);
                const Vector2 tip{c.x+sx*150,c.y+sy*150}, base{c.x+sx*118,c.y+sy*118};
                const Vector2 side{-sy*20,sx*20};
                DrawTriangle(tip,Vector2Add(base,side),Vector2Subtract(base,side),Color{230,40,30,alpha});
                DrawTriangle(tip,Vector2Subtract(base,side),Vector2Add(base,side),Color{230,40,30,alpha});
            }
            // A bot's grenade come down within reach: GRENADE! flashes, an arrow points to it, and
            // a ring marks it where it lies on screen - time to run (the fuse is 2.8 s).
            if (game_mode==game::GameMode::BattleRoyale && !driving) {
                const Vector3 feet{player.position.x,player.position.y-1.0F,player.position.z};
                const game::combat::Grenade* close=nullptr;float nearest=1e9F;
                for (const auto& g:br_bots.grenades().live()) {
                    const float d=Vector3Distance(g.position,feet);
                    if (d<game::combat::Grenades::blast_radius+3 && d<nearest && Vector3Length(g.velocity)<9) {nearest=d;close=&g;}
                }
                if (close) {
                    const bool on=std::fmod(GetTime(),.4)<.25;
                    const char* warn="GRENADE!";
                    const int size=34;
                    DrawText(warn,screen_width/2-MeasureText(warn,size)/2,screen_height/2-120,size,on ? Color{255,70,50,255} : Color{255,200,80,255});
                    const Vector3 look=Vector3Subtract(camera.target,camera.position);
                    const Vector3 to=Vector3Subtract(close->position,camera.position);
                    const float angle=std::atan2(to.x,to.z)-std::atan2(look.x,look.z);
                    const float sx=-std::sin(angle), sy=-std::cos(angle);
                    const Vector2 c{screen_width*.5F,screen_height*.5F};
                    const Vector2 tip{c.x+sx*96,c.y+sy*96}, base{c.x+sx*70,c.y+sy*70}, side{-sy*14,sx*14};
                    DrawTriangle(tip,Vector2Add(base,side),Vector2Subtract(base,side),Color{255,170,40,230});
                    DrawTriangle(tip,Vector2Subtract(base,side),Vector2Add(base,side),Color{255,170,40,230});
                    if (Vector3DotProduct(to,look)>0) {
                        const Vector2 at=GetWorldToScreen(close->position,camera);
                        DrawRing(at,14,18,0,360,24,on ? Color{255,70,50,230} : Color{255,200,80,230});
                    }
                }
            }
        }
        if(lan_match) {
            lan_play.draw_names(camera,screen_width,screen_height,[&](std::uint8_t slot){return teammate(slot);});
            if(game_mode!=game::GameMode::BattleRoyale) {
                const char* people=TextFormat("LAN - %d PLAYERS",1+static_cast<int>(lan_play.remotes().size()));
                DrawText(people,screen_width/2-MeasureText(people,18)/2,16,18,Color{120,220,255,235});
                int line=0;
                for(const auto& entry:br_bots.feed()) DrawText(entry.c_str(),screen_width/2-MeasureText(entry.c_str(),16)/2,40+20*line++,16,Color{235,215,180,255});
            }
        }
        if (!creator_active) {
#ifdef OUTLAND_WAYFINDER
            if(game_mode==game::GameMode::Explore && !lan_match)
                game::wayfinder::status(screen_width,player_health.current(),player_health.maximum(),
                    loot_session.boost()/game::inventory::LootSession::boost_max,
                    island_life.empty() ? "" : island_life.clock().label().c_str());
            else
#endif
            // Health: a slim bar over the compass's left end, out of the way of the view.
            {
                const float share=std::clamp(player_health.current()/std::max(1.0F,player_health.maximum()),0.0F,1.0F);
                const int bw=140,bx=screen_width/2-232,by=12;
                DrawRectangle(bx-2,by-2,bw+4,14,Fade(BLACK,.55F));
                DrawRectangle(bx,by,static_cast<int>(bw*share),10,share>.5F ? Color{90,210,110,235} : share>.25F ? Color{235,190,70,235} : Color{230,70,60,240});
                const char* hp=player_health.alive() ? TextFormat("%.0f",player_health.current()) : "DOWN";
                DrawText(hp,bx+bw+8,by-2,14,player_health.alive() ? RAYWHITE : RED);
                // The boost from food and drink: a thin amber line under it while it lasts.
                if(loot_session.boost()>0 && player_health.alive())
                    DrawRectangle(bx,by+12,static_cast<int>(bw*loot_session.boost()/game::inventory::LootSession::boost_max),3,Color{240,180,60,230});
            }

            if (br_bots.active() && game_mode==game::GameMode::BattleRoyale) {
                const int alive=br_bots.alive_bots()+(player_health.alive() ? 1 : 0)+(lan_match ? lan_play.alive() : 0);
                // The match in a corner (top left, clear of the compass and the health bar): who is
                // left and your kills - and, playing as a side, how many of your side still stand.
                const char* status=TextFormat("ALIVE %d  ·  KILLS %d%s",alive,br_bots.player_kills(),
                                              lan_match && lan_sides!=net::Sides::Free ? TextFormat("  ·  %s %d",lan_sides==net::Sides::Squad ? "SQUAD" : "TEAM",side_alive()) :
                                              lan_match ? TextFormat("  ·  LAN %d",1+static_cast<int>(lan_play.remotes().size())) : "");
                const int sw=MeasureText(status,18);
                DrawRectangle(10,8,sw+16,26,Fade(BLACK,.45F));
                DrawText(status,18,12,18,RAYWHITE);
                // Kill feed down the right, under the MAP and MENU buttons, small.
                int line=0;
                for(const auto& entry:br_bots.feed()) {
                    const int fw=MeasureText(entry.c_str(),14);
                    DrawText(entry.c_str(),screen_width-fw-16,118+18*line++,14,Color{235,215,180,230});
                }
            }
        }
        bool asset_drawer_open = false;
#ifdef OUTLAND_DEV_TOOLS
        asset_drawer_open = game_mode == game::GameMode::DevLab && creator_touch_ui.inventory_open();
#endif
        if (touch_ui && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !mode_session.terminal() && !asset_drawer_open && !pause_menu.is_open()) touch_hud.draw(
            controls,
            input_system.drawn_layout(screen_width,screen_height),
            screen_width,
            screen_height,
            !creator_active && !build_mode.active(),
            weapons.available() && weapons.weapon().automatic && !driving ? (weapons.single_fire() ? "SINGLE" : "AUTO") : nullptr,
            weapons.available() && !driving && sight!=game::combat::Sight::Sniper ?
                (sight==game::combat::Sight::RedDot ? "DOT" : sight==game::combat::Sight::Scope2x ? "2X" : sight==game::combat::Sight::Scope4x ? "4X" : "IRON") : nullptr,
            driving,
            creator_active,
            dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed
        );

#ifdef OUTLAND_DEV_TOOLS
        if (
            game_mode ==
            game::GameMode::DevLab && !creator_active
        ) {
            dev_lab.draw_overlay(
                player.position,
                player.yaw,
                player.pitch,
                player.grounded
            );
        }

#endif

#ifdef OUTLAND_DEV_TOOLS
        if(creator_active && !creator_touch_ui.inventory_open() && !dev_lab.tools_open()) {
            // A plus with a dark edge, readable on sky and on concrete.
            const int cx=screen_width/2,cy=screen_height/2;
            DrawRectangle(cx-10,cy-2,20,4,Fade(BLACK,.6F));DrawRectangle(cx-2,cy-10,4,20,Fade(BLACK,.6F));
            DrawRectangle(cx-9,cy-1,18,2,WHITE);DrawRectangle(cx-1,cy-9,2,18,WHITE);
        }
        if(creator_active && builder_inspect && !creator_touch_ui.inventory_open() && !dev_lab.tools_open()) {
            auto lines=creator_controller.describe_selected(verda_region);
            if(lines.empty()) lines={"INSPECT","aim at something"};
            lines.push_back("ARROWS slide 0.1 m  PG UP/DN lift  , . turn 5  ALT x10/45  DEL remove  I close");
            int width=0;
            for(const auto& line:lines) width=std::max(width,MeasureText(line.c_str(),18));
            const int x=16,y=96,h=static_cast<int>(lines.size())*22+14;
            DrawRectangle(x,y,width+24,h,Fade(BLACK,.72F));
            DrawRectangleLines(x,y,width+24,h,Fade(GOLD,.8F));
            for(std::size_t i=0;i<lines.size();++i)
                DrawText(lines[i].c_str(),x+12,y+8+static_cast<int>(i)*22,18,i==0 ? GOLD : i+1==lines.size() ? LIGHTGRAY : RAYWHITE);
        }
        if (
            game_mode ==
            game::GameMode::DevLab
        ) {
            // Builder toolbar reports the selected asset and operation status.

            creator_touch_ui.draw(
                creator_controller,
                screen_width,
                screen_height
            );
        }
#endif

        if(inventory_open) {
            // The bag's QUESTS: everything in hand, in full (the HUD keeps to one line each).
            std::vector<game::inventory::QuestNote> quests;
            const auto metres=[&](Vector3 at){return std::hypot(at.x-player.position.x,at.z-player.position.z);};
            if(!campaign_path.empty() && !story.objective().empty())
                quests.push_back({"THE STORY",story.objective(),
                                  skipper.placed ? TextFormat("%.0f m",metres(skipper.at)) : "",Color{255,214,120,255}});
            // The chapter in hand: its goals still to meet, with how far along each is.
            if(!campaign_path.empty() && story.stage()==game::campaign::Stage::Free) {
                if(const auto goal=long_road.objective(vehicles.driver()!=nullptr);!goal.empty())
                    quests.push_back({"LA LONGA VOJO",goal,TextFormat("%d kr",long_road.pay()),Color{255,214,120,255}});
                const auto progress=chapter_progress();
                if(chapters.finished()) quests.push_back({"THE CAMPAIGN","Every chapter closed. Verda is yours - the island goes on, and so can you.","",Color{255,214,120,255}});
                else {
                    const auto c=chapters.current(progress);
                    int met=0;
                    for(const auto& g:c.goals) met+=g.done;
                    for(const auto& g:c.goals) if(!g.done)
                        quests.push_back({TextFormat("CHAPTER %d  ·  %s  (%d/%d)",c.number,c.subtitle.c_str(),met,static_cast<int>(c.goals.size())),
                                          g.text+" - "+g.hint,g.count,Color{255,214,120,255}});
                }
            }
            if(career.state().side!=game::career::Side::Civilian) {
                const bool cop=career.on_duty(),trucker=career.trucker();
                const Color tint=cop ? Color{110,160,255,255} : trucker ? Color{230,150,60,255} : game::mafia::gangs[static_cast<std::size_t>(std::max(0,career.state().gang))].color;
                const std::string who=cop ? std::string("POLICIO DE VERDA") : trucker ? std::string("LA FRATECO DE KAMIONISTOJ") :
                    std::string(game::mafia::gangs[static_cast<std::size_t>(std::max(0,career.state().gang))].name);
                const auto& job=career.job();
                if(job.kind!=game::career::JobKind::None) {
                    const int left=static_cast<int>(std::max(0.0,job.deadline-match_time));
                    std::string status=job.kind==game::career::JobKind::Quest ? std::string() :
                        job.kind==game::career::JobKind::RobRig ? std::string(job.taken ? "rig taken - to the hideout" : "find the rig") :
                        std::to_string(job.done)+" of "+std::to_string(job.needed);
#ifdef OUTLAND_CASEBOOK
                    if(job.kind==game::career::JobKind::Payroll) {
                        status="Step "+std::to_string(job.done+1)+"/"+std::to_string(job.needed);
                        if(job.held>0) status+=TextFormat("  ·  %.1fs",job.held);
                    }
#endif
                    if(job.kind!=game::career::JobKind::Quest) status+=TextFormat("  ·  %d:%02d left",left/60,left%60);
                    status+=TextFormat("  ·  %.0f m",metres(job.target));
                    quests.push_back({std::string(job.title)+"  ·  "+who,job.detail,status,tint});
                }
                // Who you are on the island: rank, respect, honour and your crew.
                std::string standing=TextFormat("Respect %d",static_cast<int>(career.state().respect));
                if(cop) standing+=TextFormat("  ·  authority %d  ·  %d outposts built",static_cast<int>(career.authority()),career.outposts_built());
                if(cop && career.task_force()) standing+="  ·  GANG TASK FORCE";
                else if(trucker) standing+=TextFormat("  ·  union rate +%d%%",static_cast<int>(std::lround((career.haul_rate()-1)*100)));
                if(!cop) standing+=career.state().notoriety>0 ? TextFormat("  ·  notoriety %d",static_cast<int>(career.state().notoriety)) :
                                   std::string(trucker ? "" : career.state().honourable ? "  ·  honourable" : "  ·  no honour");
                const std::string task_force=!cop || !career.serving() || career.task_force() ? std::string() :
                    career.routine_done()>=game::career::Career::task_force_calls ? std::string(" Ten routine calls done - see the Chief about the Gang Task Force.") :
                    std::string(TextFormat(" Routine calls: %d of %d for the Gang Task Force.",career.routine_done(),game::career::Career::task_force_calls));
                const std::string with=cop ? (player_crew.partner()>=0 ? "Your partner rides with you." : "No partner - ask at a station's desk.")+task_force :
                    trucker ? std::string("Every town has a brother in it - Z on the CB calls two to your side.") :
                    TextFormat("Your crew: %d of %d - recruit your gang's men with USE.",static_cast<int>(player_crew.members().size()),game::career::Crew::max_gang);
                quests.push_back({who+"  ·  "+career.rank_name(),
                                  (job.kind!=game::career::JobKind::None ? std::string() : std::string(cop ? "On patrol - a call will come over the radio. " : trucker ? "Listening to the CB - the brotherhood will have work. " : "Waiting for the word from the boss. "))+with,
                                  standing,tint});
            }
            if(trucking.hired() && trucking.job().stage!=game::freight::HaulStage::None) {
                std::string brief=trucking.detail();
                if(!brief.empty()) brief[0]=static_cast<char>(std::toupper(static_cast<unsigned char>(brief[0])));
                quests.push_back({trucking.title()+"  ·  Verda Transporto",brief,TextFormat("%d kr  ·  %.0f m",trucking.job().pay,metres(trucking.target())),Color{90,220,140,255}});
            }
            if(pizza.hired() && pizza.order().stage!=game::pizza::Stage::None) {
                const float hot=pizza.hot_left(match_time);
                quests.push_back({pizza.title(),pizza.detail(),TextFormat("%d kr + tip  ·  %.0f m%s",pizza.order().pay,metres(pizza.target()),
                                  pizza.order().stage==game::pizza::Stage::Deliver ? (hot>=0 ? TextFormat("  ·  hot for %d s",static_cast<int>(hot)) : "  ·  going cold") : ""),
                                  Color{255,150,40,255}});
            }
            // The life the player has built (campaign free play): the stage, the five pillars, and
            // every career they've started with its next milestone.
            if(!campaign_path.empty() && story.stage()==game::campaign::Stage::Free) {
                const auto progress=chapter_progress();
                const auto life=game::campaign::summarise(progress);
                const Color life_tint{150,225,170,255};
                game::inventory::QuestNote note{TextFormat("YOUR LIFE  ·  %s  ·  %d / 100",game::campaign::life_stages[life.stage].name,life.score),
                    life.stage+1<game::campaign::life_stage_count ?
                        std::string(TextFormat("%d more to \"%s\". ",game::campaign::life_stages[life.stage+1].score-life.score,game::campaign::life_stages[life.stage+1].name)) +
                        "Work, a home, wheels, savings and a name: build them all." :
                        std::string("You've built a life on Verda. The island goes on - so can you."),
                    "",life_tint,{}};
                for(int k=0;k<game::campaign::pillar_count;++k) {
                    const auto pillar=static_cast<game::campaign::Pillar>(k);
                    note.table.emplace_back(game::campaign::pillar_name(pillar),std::to_string(life.pillars[static_cast<std::size_t>(k)]));
                }
                std::string makeup;
                for(int k=0;k<game::campaign::pillar_count;++k)
                    makeup+=(k ? "  ·  " : "")+life.notes[static_cast<std::size_t>(k)];
                note.status=makeup;
                quests.push_back(std::move(note));
                const auto payday=game::campaign::Life::payday(progress,home_prices());
                std::string others;
                for(const auto& c:life_ledger.careers(progress)) {
                    if(!c.started) {others+=(others.empty() ? "" : "; ")+std::string(game::campaign::path_name(c.path))+": "+c.standing;continue;}
                    quests.push_back({TextFormat("%s  ·  %s  ·  %d/%d",game::campaign::path_name(c.path),c.standing.c_str(),c.milestones_met,c.milestones),
                                      c.next.empty() ? std::string("Every milestone met.") : "Next: "+c.next,"",life_tint});
                }
                if(payday.total>0) {
                    std::string lines;
                    for(const auto& l:payday.lines) lines+=(lines.empty() ? "" : ", ")+l.what+TextFormat(" %lld kr",static_cast<long long>(l.amount));
                    quests.push_back({TextFormat("PAYDAY  ·  %lld kr every morning",static_cast<long long>(payday.total)),lines+".","",life_tint});
                }
                if(!others.empty()) quests.push_back({"OTHER ROADS",others+".","",Color{150,170,160,255}});
            }
            // The player's record, last (read it any time in the bag).
            if(!stats_path.empty()) {
                game::inventory::QuestNote record{"YOUR STATS","","",Color{170,200,235,255},{}};
                for(const auto& line:stats.lines()) record.table.emplace_back(line.label,line.value);
                quests.push_back(std::move(record));
            }
            loot_ui.set_font(&sign_renderer.font());
            loot_ui.set_quests(std::move(quests));
            loot_ui.draw_inventory(item_registry,loot_session,weapons,screen_width,screen_height);
        }
        if(!creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !mode_session.terminal()){
            const int nearby=loot_session.world().nearest(loot_feet,2.8F,reachable_pickup);
            if(nearby>=0){const auto& pickup=loot_session.world().state().pickups[static_cast<std::size_t>(nearby)];
                const auto* item=item_registry.find(pickup.item);
                if(item) {
                    const auto rarity=game::inventory::rarity_of(item->id);
                    const char* line=TextFormat("E / USE: %s x%d  %s",item->name.c_str(),pickup.quantity,game::inventory::rarity_name(rarity));
                    DrawRectangle(screen_width/2-190,screen_height-146,MeasureText(line,18)+20,30,Fade(BLACK,.5F));
                    DrawText(line,screen_width/2-180,screen_height-140,18,game::inventory::LootUI::rarity_color(rarity));
                }
            }
        }
