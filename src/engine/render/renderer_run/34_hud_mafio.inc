// Renderer::run(), part 34_hud_mafio: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // La Mafio: gang tags over Krimuloj near by, whose turf this is, the news, the poker table.
        if(mafio.active() && !poker_open && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open())) {
            const Font& font=sign_renderer.font();
            std::vector<Vector2> tagged; // one tag per spot on screen: a crew standing together shares one
            for(const auto& body:npcs.actors()) {
                if(body.bot<0 || body.hidden || body.state==characters::NpcState::Dead) continue;
                const int gang=mafio.gang_of(body.bot);
                if(gang<0 || Vector3Distance(body.position,camera.position)>13) continue;
                const Vector3 over{body.position.x,body.position.y+2.15F,body.position.z};
                if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) continue;
                const Vector2 at=GetWorldToScreen(over,camera);
                if(std::any_of(tagged.begin(),tagged.end(),[&](Vector2 t){return std::abs(t.x-at.x)<150 && std::abs(t.y-at.y)<24;})) continue;
                const bool angry=mafio.provoked(gang,match_time);
                if(!angry && !underworld()) continue;   // a civilian sees a gangster's colours only when they come for them
                tagged.push_back(at);
                const std::string tag=std::string(angry ? "! " : "")+std::string(game::mafia::gangs[static_cast<std::size_t>(gang)].name);
                const float tw=MeasureTextEx(font,tag.c_str(),15,1).x;
                DrawRectangle(static_cast<int>(at.x-tw/2-5),static_cast<int>(at.y-2),static_cast<int>(tw+10),19,Fade(BLACK,.45F));
                DrawTextEx(font,tag.c_str(),{at.x-tw/2,at.y},15,1,angry ? Color{255,90,80,255} : game::mafia::gangs[static_cast<std::size_t>(gang)].color);
            }
            // Paul Acosta: his name and what he is up to, close by.
            if(walking_man.active()) for(const auto& body:npcs.actors()) {
                if(body.bot!=walking_man.bot() || body.hidden || body.state==characters::NpcState::Dead) continue;
                if(Vector3Distance(body.position,camera.position)>13) break;
                const Vector3 over{body.position.x,body.position.y+2.2F,body.position.z};
                if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) break;
                const Vector2 at=GetWorldToScreen(over,camera);
                const bool angry=walking_man.angry(match_time);
                const std::string title=std::string(angry ? "! " : "")+"PAUL ACOSTA  \"the walking man\"";
                const std::string sub=walking_man.activity();
                const float tw=MeasureTextEx(font,title.c_str(),15,1).x,sw=MeasureTextEx(font,sub.c_str(),13,1).x,w=std::max(tw,sw);
                DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.5F));
                DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},15,1,angry ? Color{255,90,80,255} : Color{240,214,150,255});
                DrawTextEx(font,sub.c_str(),{at.x-sw/2,at.y+1},13,1,Color{220,226,206,255});
                break;
            }
            // Vakeroj: name and ranch over each one close by (red when the family is after you).
            if(ranches.active()) for(const auto& body:npcs.actors()) {
                if(body.bot<0 || body.hidden || body.state==characters::NpcState::Dead) continue;
                const auto* v=ranches.vakero(body.bot);
                if(!v || Vector3Distance(body.position,camera.position)>13) continue;
                const Vector3 over{body.position.x,body.position.y+2.25F,body.position.z};
                if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) continue;
                const Vector2 at=GetWorldToScreen(over,camera);
                const bool angry=ranches.angry(v->ranch,match_time);
                const std::string tag=std::string(angry ? "! " : "")+v->name+"  ·  Vakero";
                const float tw=MeasureTextEx(font,tag.c_str(),15,1).x;
                DrawRectangle(static_cast<int>(at.x-tw/2-5),static_cast<int>(at.y-2),static_cast<int>(tw+10),19,Fade(BLACK,.45F));
                DrawTextEx(font,tag.c_str(),{at.x-tw/2,at.y},15,1,angry ? Color{255,90,80,255} : Color{226,190,120,255});
            }
            // News from the ranches and the big rigs.
            for(int row=0;row<2;++row) {
                const std::string& text=row==0 ? ranches.message() : freight.message();
                const float time=row==0 ? ranches.message_time() : freight.message_time();
                if(row==1 && !career.trucker() && !trucking.hired()) continue;   // the rigs' news is truckers' business
                if(time<=0) continue;
                const float alpha=std::clamp(time,0.0F,1.0F);
                const float mw=MeasureTextEx(font,text.c_str(),18,1).x;
                const int y=screen_height-(row==0 ? 312 : 348);
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-12),y-5,static_cast<int>(mw+24),28,Fade(Color{40,30,10,255},.65F*alpha));
                DrawTextEx(font,text.c_str(),{screen_width/2-mw/2,static_cast<float>(y)},18,1,Fade(Color{240,214,150,255},alpha));
            }
            if(walking_man.message_time()>0) {
                const float alpha=std::clamp(walking_man.message_time(),0.0F,1.0F);
                const float mw=MeasureTextEx(font,walking_man.message().c_str(),18,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-12),screen_height-276,static_cast<int>(mw+24),28,Fade(Color{40,30,10,255},.65F*alpha));
                DrawTextEx(font,walking_man.message().c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-271)},18,1,Fade(Color{255,226,160,255},alpha));
            }
            // Whose turf: a few seconds on arriving, or while you stand at their door.
            const int turf=mafio.turf_at({player.position.x,player.position.y-1,player.position.z},30);
            if(turf!=banner_turf) {banner_turf=turf;banner_time=5;}
            banner_time=std::max(0.0F,banner_time-GetFrameTime());
            if(turf>=0 && banner_time>0) {
                const auto& crew=mafio.crews()[static_cast<std::size_t>(turf)];
                const auto& gang=game::mafia::gangs[static_cast<std::size_t>(crew.gang)];
                const std::string title=std::string(gang.name)+"  ·  "+crew.town+" crew";
                const std::string sub=career.in_gang(crew.gang) ? std::string("Your crew - wait here for the word, bring the rig here") :
                    mafio.provoked(crew.gang,match_time) ? std::string("They are shooting at you - the police won't come") :
                    career.on_duty() ? std::string(gang.meaning)+" - they don't talk to cops" :
                    !career_path.empty() ? std::string(gang.meaning)+" - talk to their boss at the door to join" :
                    std::string(gang.meaning)+" - leave them be and they leave you be";
                const float tw=MeasureTextEx(font,title.c_str(),17,1).x,sw=MeasureTextEx(font,sub.c_str(),14,1).x;
                // A few seconds under the compass on arriving, then out of the way.
                const float alpha=std::clamp(banner_time,0.0F,1.0F);
                const float w=std::max(tw,sw)+30,x=screen_width/2.0F-w/2,y=106;
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),static_cast<int>(w),42,Fade(BLACK,.5F*alpha));
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),4,42,Fade(gang.color,alpha));
                DrawTextEx(font,title.c_str(),{x+15,y+4},17,1,Fade(gang.color,alpha));
                DrawTextEx(font,sub.c_str(),{x+15,y+24},14,1,Fade(Color{220,226,206,255},alpha));
            }
            // The Chief: his name over his head, and what he says.
            if(chief.placed && Vector3Distance(chief.at,camera.position)<14) {
                const Vector3 over{chief.at.x,chief.at.y+2.3F,chief.at.z};
                if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))>0) {
                    const Vector2 at=GetWorldToScreen(over,camera);
                    const std::string title=std::string(game::career::chief_name)+"  ·  Policio de Verda";
                    const char* sub=Vector3Distance(chief.at,{player.position.x,player.position.y-1,player.position.z})<3.2F ? "USE to talk" : "Head of every police department on Verda";
                    const float tw=MeasureTextEx(font,title.c_str(),16,1).x,sw=MeasureTextEx(font,sub,13,1).x,w=std::max(tw,sw);
                    DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.55F));
                    DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},16,1,Color{212,170,60,255});
                    DrawTextEx(font,sub,{at.x-sw/2,at.y+2},13,1,Color{170,200,255,255});
                }
            }
            // Aŭtovendejo Verda: a price on every car on show.
            for(const auto& site:motor_sites) {
                if(site.kind!=world::motor::Kind::CarLot || Vector3Distance(site.origin,camera.position)>60) continue;
                for(std::size_t i=0;i<game::autos::dealer.size() && i<world::motor::car_lot_spots.size()*world::motor::car_lot_rows.size();++i) {
                    const std::size_t lane=world::motor::car_lot_spots.size();
                    const Vector3 over=site.to_world({world::motor::car_lot_spots[i%lane],2.4F,world::motor::car_lot_rows[i/lane]});
                    if(Vector3Distance(over,camera.position)>16 ||
                       Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) continue;
                    // Only where you can see the car: never through a wall (the gun shop next door).
                    if(!bot_world.environment.line_of_sight(camera.position,over)) continue;
                    const Vector2 at=GetWorldToScreen(over,camera);
                    const auto& sale=game::autos::dealer[i];
                    const char* name=sale.name;
                    const char* price=TextFormat("%d kr  ·  USE to buy",sale.price);
                    const float tw=MeasureTextEx(font,name,15,1).x,pw=MeasureTextEx(font,price,13,1).x,w=std::max(tw,pw);
                    DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.55F));
                    DrawTextEx(font,name,{at.x-tw/2,at.y-16},15,1,WHITE);
                    DrawTextEx(font,price,{at.x-pw/2,at.y+2},13,1,GOLD);
                }
            }
            // Ron: his name over his head; his words in a box; the goal of the moment.
            if(!campaign_path.empty()) {
                // (Not when he is beside the player: the USE prompt names him, and the tag would hang far over his head.)
                if(uncle_ron.placed && Vector3Distance(uncle_ron.at,camera.position)<16 &&
                   Vector3Distance(uncle_ron.at,{player.position.x,player.position.y-1,player.position.z})>=ron_talk_range) {
                    const Vector3 over{uncle_ron.at.x,uncle_ron.at.y+2.3F,uncle_ron.at.z};
                    if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))>0) {
                        const Vector2 at=GetWorldToScreen(over,camera);
                        const char* title=game::campaign::Story::ron;
                        const char* sub=campaign.kicked_out ? "Not much to say to you" : campaign.room ? "There's a room for you at his house" :
                            "Born and raised in Verda City";
                        const float tw=MeasureTextEx(font,title,16,1).x,sw=MeasureTextEx(font,sub,13,1).x,w=std::max(tw,sw);
                        DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.55F));
                        DrawTextEx(font,title,{at.x-tw/2,at.y-16},16,1,Color{255,214,120,255});
                        DrawTextEx(font,sub,{at.x-sw/2,at.y+2},13,1,Color{220,226,206,255});
                    }
                }
                if(skipper.placed && Vector3Distance(skipper.at,camera.position)<16 &&
                   Vector3Distance(skipper.at,{player.position.x,player.position.y-1,player.position.z})>=ron_talk_range) {
                    const Vector3 over{skipper.at.x,skipper.at.y+2.3F,skipper.at.z};
                    if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))>0) {
                        const Vector2 at=GetWorldToScreen(over,camera);
                        const std::string title=std::string(game::campaign::Story::skipper)+"  ·  The towboat's skipper";
                        const float tw=MeasureTextEx(font,title.c_str(),16,1).x;
                        DrawRectangle(static_cast<int>(at.x-tw/2-6),static_cast<int>(at.y-18),static_cast<int>(tw+12),22,Fade(BLACK,.55F));
                        DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},16,1,Color{255,214,120,255});
                    }
                }
                if(const auto* line=story.line()) {
                    const float max_w=std::min(820.0F,screen_width-60.0F);
                    std::vector<std::string> lines;std::string row,word;
                    for(std::size_t i=0;i<=line->text.size();++i) {
                        const char c=i<line->text.size() ? line->text[i] : ' ';
                        if(c!=' ') {word+=c;continue;}
                        const std::string trial=row.empty() ? word : row+" "+word;
                        if(MeasureTextEx(font,trial.c_str(),19,1).x>max_w-36 && !row.empty()) {lines.push_back(row);row=word;}
                        else row=trial;
                        word.clear();
                    }
                    if(!row.empty()) lines.push_back(row);
                    const float h=58+22*static_cast<float>(lines.size()),x=screen_width/2-max_w/2,y=screen_height-140-h;   // low, like subtitles: not over the speaker
                    talk_lift=std::max(talk_lift,h);   // the message rows go up above it
                    DrawRectangleRounded({x,y,max_w,h},.08F,8,Fade(Color{12,16,12,255},.82F));
                    DrawRectangle(static_cast<int>(x),static_cast<int>(y+8),4,static_cast<int>(h-16),Color{255,214,120,255});
                    DrawTextEx(font,line->speaker,{x+18,y+10},18,1,Color{255,214,120,255});
                    for(std::size_t k=0;k<lines.size();++k) DrawTextEx(font,lines[k].c_str(),{x+18,y+34+22*static_cast<float>(k)},19,1,Color{236,240,226,255});
                    const std::string more=story.asked() ? std::string("USE - take the job   (or walk away)") : story.room_offered() ? std::string("USE - take the offer   (or walk away)") : story.stage()==game::campaign::Stage::Free ? std::string(story.saying() ? "USE - continue" : "USE - close") :
                        std::string("USE - continue  (")+std::to_string(story.line_number())+"/"+std::to_string(story.lines())+")";
                    const float mw=MeasureTextEx(font,more.c_str(),14,1).x;
                    DrawTextEx(font,more.c_str(),{x+max_w-mw-16,y+h-22},14,1,Color{170,190,150,255});
                }
                // (The first mission's goal: at the pickup, at its wheel or at the shop - it doesn't follow the player about.)
                const bool at_wheel=vehicles.driver() && vehicles.driver()->id==campaign.loan_car;
                const auto road_goal=[&] {
                    if(!long_road.on() || !story.objective().empty() || story.talking()) return false;
                    if(at_wheel || long_road.step()==game::campaign::LongRoad::Step::There) return true;
                    const int v=vehicles.find(campaign.loan_car);
                    return !vehicles.driver() && v>=0 && Vector3Distance(vehicles.vehicles()[static_cast<std::size_t>(v)].position,player.position)<300;
                }();
                if(road_goal && !map_screen.is_open() && !inventory_open && chief_line_time<=0)
                    if(const auto word=long_road.lesson(touch_ui);!word.empty()) {
                        const float ww=MeasureTextEx(font,word.c_str(),16,1).x;
                        DrawRectangle(static_cast<int>(screen_width/2-ww/2-12),166,static_cast<int>(ww+24),26,Fade(BLACK,.45F));
                        DrawTextEx(font,word.c_str(),{screen_width/2-ww/2,171},16,1,Color{226,232,214,255});
                    }
                if(const auto goal=road_goal ? long_road.objective(at_wheel) : story.objective();!goal.empty() && !map_screen.is_open()) {
                    const std::string text="> "+goal;
                    const float gw=MeasureTextEx(font,text.c_str(),19,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-gw/2-14),132,static_cast<int>(gw+28),32,Fade(BLACK,.55F));
                    DrawTextEx(font,text.c_str(),{screen_width/2-gw/2,138},19,1,Color{255,214,120,255});
                }
                // The chapters: the chapter in hand (for a while after anything changes, and in the
                // bag's QUESTS), the goal just met, and a chapter closed.
                if(story.stage()==game::campaign::Stage::Free && !map_screen.is_open() && !inventory_open) {
                    const auto progress=chapter_progress();
                    const auto thousands=[](std::int64_t n) {
                        std::string d=std::to_string(n),out;
                        for(std::size_t i=0;i<d.size();++i) {if(i>0 && (d.size()-i)%3==0) out+=',';out+=d[i];}
                        return out;
                    };
                    if(!chapters.finished() && chapter_show>0 && !chapter_full) {
                        // On its own it's one small line, the next goal, under the buttons.
                        const auto c=chapters.current(progress);
                        const float alpha=std::clamp(chapter_show,0.0F,1.0F);
                        std::string next;
                        for(const auto& g:c.goals) if(!g.done) {next=g.text+(g.count.empty() ? "" : "  "+g.count);break;}
                        const std::string line=TextFormat("CH %d  ·  %s",c.number,next.c_str());
                        const std::string hint="P";
                        const float lw=MeasureTextEx(font,line.c_str(),14,1).x,w=lw+44;
                        const float x=screen_width-w-18,y=90;
                        DrawRectangleRounded({x,y,w,26},.3F,6,Fade(Color{12,16,12,255},.6F*alpha));
                        DrawTextEx(font,line.c_str(),{x+10,y+6},14,1,Fade(Color{255,214,120,255},alpha));
                        DrawTextEx(font,hint.c_str(),{x+w-20,y+6},14,1,Fade(Color{150,160,140,255},alpha));
                    }
                    if(!chapters.finished() && chapter_show>0 && chapter_full) {
                        // Only for a while after anything changes (a slot loaded, a goal met, a
                        // new chapter) or on P, fading out; the bag's QUESTS have it any time.
                        const auto c=chapters.current(progress);
                        const float alpha=std::clamp(chapter_show,0.0F,1.0F);
                        const std::string head=TextFormat("CHAPTER %d  ·  %s",c.number,c.title.c_str());
                        float w=std::max(MeasureTextEx(font,head.c_str(),18,1).x,MeasureTextEx(font,c.subtitle.c_str(),14,1).x);
                        for(const auto& g:c.goals) w=std::max(w,MeasureTextEx(font,g.text.c_str(),15,1).x+28+MeasureTextEx(font,g.count.c_str(),13,1).x+16);
                        w=std::min(w+24,screen_width*.42F);
                        const float x=screen_width-w-18,y=170,h=76+24*static_cast<float>(c.goals.size());
                        DrawRectangleRounded({x,y,w,h},.06F,6,Fade(Color{12,16,12,255},.72F*alpha));
                        DrawRectangle(static_cast<int>(x),static_cast<int>(y+8),3,static_cast<int>(h-16),Fade(Color{255,214,120,255},alpha));
                        DrawTextEx(font,head.c_str(),{x+14,y+8},18,1,Fade(Color{255,214,120,255},alpha));
                        DrawTextEx(font,c.subtitle.c_str(),{x+14,y+29},14,1,Fade(Color{190,200,175,255},alpha));
                        for(std::size_t k=0;k<c.goals.size();++k) {
                            const auto& g=c.goals[k];
                            const float gy=y+52+24*static_cast<float>(k);
                            const Color ink=g.done ? Color{120,220,140,255} : Color{236,240,226,255};
                            DrawRectangleLines(static_cast<int>(x+14),static_cast<int>(gy+2),12,12,Fade(ink,alpha));
                            if(g.done) DrawRectangle(static_cast<int>(x+17),static_cast<int>(gy+5),6,6,Fade(ink,alpha));
                            DrawTextEx(font,g.text.c_str(),{x+34,gy},15,1,Fade(ink,alpha));
                            if(k+1==c.goals.size()) DrawTextEx(font,"P - hide",{x+14,gy+24},12,1,Fade(Color{150,160,140,255},alpha));
                            if(!g.done && !g.count.empty()) {
                                const float cw=MeasureTextEx(font,g.count.c_str(),13,1).x;
                                DrawTextEx(font,g.count.c_str(),{x+w-cw-12,gy+2},13,1,Fade(Color{170,190,150,255},alpha));
                            }
                        }
                    }
                    if(goal_toast_time>0 && chapter_banner<=0) {
                        const float alpha=std::clamp(goal_toast_time,0.0F,1.0F);
                        const std::string text="GOAL MET  ·  "+goal_toast;
                        const float tw=MeasureTextEx(font,text.c_str(),20,1).x;
                        DrawRectangle(static_cast<int>(screen_width/2-tw/2-16),176,static_cast<int>(tw+32),34,Fade(Color{14,40,22,255},.8F*alpha));
                        DrawTextEx(font,text.c_str(),{screen_width/2-tw/2,183},20,1,Fade(Color{140,235,160,255},alpha));
                    }
                    if(chapter_banner>0) {
                        // In over half a second, held, out over the last second.
                        const float alpha=std::clamp(std::min((7-chapter_banner)/.5F,chapter_banner),0.0F,1.0F);
                        const auto closed=chapters.chapter(chapter_banner_number,progress);
                        const std::string top=chapter_banner_last ? "THE END OF THE ROAD" : TextFormat("CHAPTER %d COMPLETE",chapter_banner_number);
                        const std::string mid=closed.title+"  ·  "+closed.subtitle;
                        const std::string pay="+"+thousands(closed.reward)+" kr";
                        const std::string next=chapter_banner_last ? std::string("Verda is yours. The island goes on - so can you.") :
                            [&]{const auto n=chapters.current(progress);return std::string(TextFormat("Next: Chapter %d  ·  %s",n.number,n.subtitle.c_str()));}();
                        const float cy=screen_height*.30F;
                        DrawRectangle(0,static_cast<int>(cy-14),screen_width,128,Fade(BLACK,.6F*alpha));
                        const auto centred=[&](const std::string& t,float y,float size,Color c) {
                            const float tw=MeasureTextEx(font,t.c_str(),size,1).x;
                            DrawTextEx(font,t.c_str(),{screen_width/2-tw/2,y},size,1,Fade(c,alpha));
                        };
                        centred(top,cy,34,Color{255,214,120,255});
                        centred(mid,cy+42,20,Color{236,240,226,255});
                        centred(pay,cy+66,22,Color{140,235,160,255});
                        centred(next,cy+92,16,Color{190,200,175,255});
                    }
                }
                if(autosave_note>0) {
                    const float alpha=std::clamp(autosave_note,0.0F,1.0F);
                    const char* note="Autosaved";
                    const float nw=MeasureTextEx(font,note,15,1).x;
                    DrawTextEx(font,note,{screen_width-nw-18,static_cast<float>(screen_height-40)},15,1,Fade(Color{185,202,139,255},alpha));
                }
            }
            // Dario at the Green Hand's bar: his name over his head.
            if(!campaign_path.empty()) if(const auto* bar=mafio.casino();bar && bar->gang==0 && !bar->members.empty())
                if(const auto* boss=br_bots.find(bar->members.front());boss && boss->alive() && !br_bots.hidden(bar->members.front()) &&
                   Vector3Distance(boss->position(),camera.position)<34) {
                    const Vector3 over{boss->position().x,boss->position().y+2.3F,boss->position().z};
                    if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))>0) {
                        const Vector2 at=GetWorldToScreen(over,camera);
                        const std::string title=std::string(dario_name)+"  ·  La Verda Mano";
                        const bool close=std::hypot(boss->position().x-player.position.x,boss->position().z-player.position.z)<3.2F;
                        const char* sub=close && !career.on_duty() ? "USE to talk" :
                                        campaign.met_ron ? "Head of the Green Hand - Ron's brother" : "Head of the Green Hand";
                        const float tw=MeasureTextEx(font,title.c_str(),16,1).x,sw=MeasureTextEx(font,sub,13,1).x,w=std::max(tw,sw);
                        DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.55F));
                        DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},16,1,game::mafia::gangs[0].color);
                        DrawTextEx(font,sub,{at.x-sw/2,at.y+2},13,1,Color{220,226,206,255});
                    }
                }
            // The call: the getaway car's plate, the suspects with their hands up, the cuffed; inside, the snitch.
            {
                const auto tag=[&](Vector3 over,const std::string& title,const std::string& sub,Color tint,float range) {
                    if(Vector3Distance(over,camera.position)>range) return;
                    if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) return;
                    const Vector2 at=GetWorldToScreen(over,camera);
                    const float tw=MeasureTextEx(font,title.c_str(),15,1).x,sw=sub.empty() ? 0 : MeasureTextEx(font,sub.c_str(),12,1).x,w=std::max(tw,sw);
                    DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),sub.empty() ? 22 : 34,Fade(BLACK,.6F));
                    DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},15,1,tint);
                    if(!sub.empty()) DrawTextEx(font,sub.c_str(),{at.x-sw/2,at.y+1},12,1,Color{226,226,220,255});
                };
                if(callouts.active())
                    if(const int v=vehicles.find(callouts.car());v>=0) {
                        const auto& car=vehicles.vehicles()[static_cast<std::size_t>(v)];
                        tag({car.position.x,car.position.y+2.4F,car.position.z},"SUSPECT VEHICLE  ·  "+callouts.plate(),callouts.look(),Color{255,90,80,255},140);
                    }
                for(const auto& h:mafio.heists())
                    for(const int id:h.squad) {
                        const auto* bot=br_bots.find(id);
                        if(!bot || !bot->alive() || br_bots.mounted(id) || callouts.escorting(id)) continue;
                        const Vector3 over{bot->position().x,bot->position().y+2.25F,bot->position().z};
                        if(std::find(h.surrendered.begin(),h.surrendered.end(),id)!=h.surrendered.end())
                            tag(over,"HANDS UP",Vector3Distance(bot->position(),{player.position.x,player.position.y-1,player.position.z})<game::career::Callouts::cuff_reach ? "USE to cuff him" : "walk up to cuff him",Color{255,214,120,255},40);
                        else if(career.on_duty()) tag(over,std::find(h.running.begin(),h.running.end(),id)!=h.running.end() ? "SUSPECT - RUNNING" : "SUSPECT","",Color{255,90,80,255},80);
                    }
                for(const auto& e:callouts.escorts())
                    if(const auto* bot=br_bots.find(e.bot)) tag({bot->position().x,bot->position().y+2.25F,bot->position().z},"CUFFED","",Color{150,190,255,255},30);
                // A routine call's suspect.
                if(routine.active() && career.on_duty())
                    if(const auto* bot=br_bots.find(routine.bot());bot && bot->alive() && !br_bots.mounted(routine.bot()) && !br_bots.hidden(routine.bot())) {
                        using RS=game::career::RoutineCalls::Stage;
                        const Vector3 over{bot->position().x,bot->position().y+2.25F,bot->position().z};
                        const float d=Vector3Distance(bot->position(),{player.position.x,player.position.y-1,player.position.z});
                        switch(routine.stage()) {
                            case RS::HandsUp:tag(over,"HANDS UP",d<game::career::Callouts::cuff_reach ? "USE to cuff him" : "walk up to cuff him",Color{255,214,120,255},40);break;
                            case RS::Cuffed:tag(over,"CUFFED","",Color{150,190,255,255},30);break;
                            case RS::Ticket:tag(over,"PULLED OVER",d<game::career::Callouts::cuff_reach ? "USE to write the ticket" : "walk up to write the ticket",Color{255,214,120,255},40);break;
                            case RS::Leaving:break;
                            case RS::Running:tag(over,"SUSPECT - RUNNING","",Color{255,90,80,255},80);break;
                            case RS::Fighting:tag(over,"SUSPECT - ARMED","lethal force authorised",Color{255,60,60,255},80);break;
                            default:tag(over,"SUSPECT","",Color{255,90,80,255},80);break;
                        }
                    }
                if(prison_until>=0 && !in_shu && career.state().side==game::career::Side::Gang)
                    if(const auto* mark=prison_yard.snitch()>=0 ? prison_yard.find(prison_yard.snitch()) : nullptr) {
                        const Vector3 w=prison_yard.world(*mark);
                        tag({w.x,w.y+2.25F,w.z},"SNITCH","he talked to the Policio",Color{255,90,80,255},45);
                    }
            }
            // Every other crew's boss, by his door: who to talk to about joining.
            if(game_mode==game::GameMode::Explore && !career_path.empty())
                for(const auto& crew:mafio.crews()) {
                    if(crew.disbanded || crew.members.empty() || (!campaign_path.empty() && &crew==mafio.casino() && crew.gang==0)) continue;
                    const auto* boss=br_bots.find(crew.members.front());
                    if(!boss || !boss->alive() || br_bots.hidden(crew.members.front()) || Vector3Distance(boss->position(),camera.position)>20) continue;
                    const Vector3 over{boss->position().x,boss->position().y+2.3F,boss->position().z};
                    if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))<=0) continue;
                    const Vector2 at=GetWorldToScreen(over,camera);
                    const auto& gang=game::mafia::gangs[static_cast<std::size_t>(crew.gang)];
                    const std::string title="BOSS  ·  "+std::string(gang.name);
                    const bool close=std::hypot(boss->position().x-player.position.x,boss->position().z-player.position.z)<3.2F;
                    const char* sub=career.in_gang(crew.gang) ? "Your boss" : career.on_duty() ? "Won't talk to a cop" : close ? "USE to talk - join the gang" : "Talk to him to join";
                    const float tw=MeasureTextEx(font,title.c_str(),15,1).x,sw=MeasureTextEx(font,sub,12,1).x,w=std::max(tw,sw);
                    DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),34,Fade(BLACK,.55F));
                    DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},15,1,gang.color);
                    DrawTextEx(font,sub,{at.x-sw/2,at.y+1},12,1,Color{220,226,206,255});
                }
            // The boss of Verda Transporto: his name over his head.
            if(depot_boss.placed && Vector3Distance(depot_boss.at,camera.position)<14) {
                const Vector3 over{depot_boss.at.x,depot_boss.at.y+2.3F,depot_boss.at.z};
                if(Vector3DotProduct(Vector3Subtract(over,camera.position),Vector3Subtract(camera.target,camera.position))>0) {
                    const Vector2 at=GetWorldToScreen(over,camera);
                    const std::string title=std::string(depot_boss_name)+"  ·  Verda Transporto";
                    const char* sub=Vector3Distance(depot_boss.at,{player.position.x,player.position.y-1,player.position.z})<3.2F ? "USE to talk" : "The boss - loads for the ship, the towns and the ranches";
                    const float tw=MeasureTextEx(font,title.c_str(),16,1).x,sw=MeasureTextEx(font,sub,13,1).x,w=std::max(tw,sw);
                    DrawRectangle(static_cast<int>(at.x-w/2-6),static_cast<int>(at.y-18),static_cast<int>(w+12),36,Fade(BLACK,.55F));
                    DrawTextEx(font,title.c_str(),{at.x-tw/2,at.y-16},16,1,Color{90,220,140,255});
                    DrawTextEx(font,sub,{at.x-sw/2,at.y+2},13,1,Color{220,226,206,255});
                }
            }
            // The load in hand (top right, under the buttons), and what is happening with it.
            if(trucking.hired() && trucking.job().stage!=game::freight::HaulStage::None && !map_screen.is_open()) {
                const std::string title=trucking.title()+"  ·  Verda Transporto";
                // One line: where to now (the full brief is in the bag's QUESTS).
                const auto stage=trucking.job().stage;
                std::string sub=stage==game::freight::HaulStage::Pickup ? "Pick up at "+trucking.job().from_name :
                                stage==game::freight::HaulStage::Deliver ? "Deliver to "+trucking.job().to_name : std::string("Back to the boss for your pay");
                // Under the buttons, clear of the compass: what to do now, wrapped to fit.
                const float max_w=std::min(420.0F,screen_width*.4F);
                std::vector<std::string> lines;std::string line,word;
                for(std::size_t i=0;i<=sub.size();++i) {
                    const char c=i<sub.size() ? sub[i] : ' ';
                    if(c!=' ') {word+=c;continue;}
                    const std::string trial=line.empty() ? word : line+" "+word;
                    if(MeasureTextEx(font,trial.c_str(),14,1).x>max_w-24 && !line.empty()) {lines.push_back(line);line=word;}
                    else line=trial;
                    word.clear();
                }
                if(!line.empty()) lines.push_back(line);
                // On the road with the load: when it's due and what shape it's in; else the pay and the grade.
                const auto& job=trucking.job();
                std::string status;Color tone{220,226,206,255};
                if(stage==game::freight::HaulStage::Deliver) {
                    const float due=trucking.due_in();
                    const int s=static_cast<int>(std::ceil(std::abs(due)));
                    status=TextFormat("%s %d:%02d  ·  CARGO %d%%  ·  %.0f m",due>=0 ? "DUE" : "LATE",s/60,s%60,static_cast<int>(job.condition()),
                                      std::hypot(job.to.x-player.position.x,job.to.z-player.position.z));
                    tone=due<0 ? Color{255,120,80,255} : due<45 ? Color{255,214,120,255} : Color{150,240,170,255};
                    if(job.condition()<80) tone=Color{255,150,90,255};
                } else status=TextFormat("%d kr%s  ·  %s  ·  streak %d",job.pay,job.rush ? " RUSH" : "",trucking.grade_name(),trucking.streak());
                lines.push_back(status);
                float w=MeasureTextEx(font,title.c_str(),17,1).x;
                for(const auto& l:lines) w=std::max(w,MeasureTextEx(font,l.c_str(),14,1).x);
                w=std::min(w+24,max_w);
                const float h=26+17*static_cast<float>(lines.size()),x=screen_width-w-10,y=88;
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),static_cast<int>(w),static_cast<int>(h),Fade(BLACK,.5F));
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),4,static_cast<int>(h),job.rush ? Color{255,170,60,255} : Color{90,220,140,255});
                DrawTextEx(font,title.c_str(),{x+12,y+4},17,1,Color{90,220,140,255});
                for(std::size_t k=0;k<lines.size();++k)
                    DrawTextEx(font,lines[k].c_str(),{x+12,y+24+17*static_cast<float>(k)},14,1,k+1==lines.size() ? tone : Color{220,226,206,255});
            }
            // The pizza order in hand (top right, under the load if there is one): where to, and how hot.
            if(pizza.hired() && pizza.order().stage!=game::pizza::Stage::None && !map_screen.is_open()) {
                const auto& o=pizza.order();
                const std::string title=pizza.title();
                std::string sub=o.stage==game::pizza::Stage::Pickup ? "Pull up at "+o.shop_name+" and stop" : "To "+o.customer_name+": "+o.pizzas;
                std::string timer;Color tone{255,214,120,255};
                if(o.stage==game::pizza::Stage::Deliver) {
                    const float hot=pizza.hot_left(match_time);
                    if(hot>=0) {timer=TextFormat("HOT  %d:%02d   ·   %.0f m",static_cast<int>(hot)/60,static_cast<int>(hot)%60,std::hypot(o.to.x-player.position.x,o.to.z-player.position.z));
                                if(hot<20) tone=Color{255,120,80,255};}
                    else {timer=TextFormat("GOING COLD   ·   %.0f m",std::hypot(o.to.x-player.position.x,o.to.z-player.position.z));tone=Color{150,190,255,255};}
                } else timer=TextFormat("%.0f m",std::hypot(o.from.x-player.position.x,o.from.z-player.position.z));
                // Who's driving it: the grade, and the hot streak while it runs.
                timer+=std::string("   ·   ")+pizza.grade_name()+(pizza.streak()>=2 ? TextFormat("   ·   STREAK x%d",pizza.streak()) : "");
                if(o.party && o.stage==game::pizza::Stage::Pickup) sub="PARTY ORDER - "+sub;
                const float max_w=std::min(420.0F,screen_width*.4F);
                float w=std::max({MeasureTextEx(font,title.c_str(),17,1).x,MeasureTextEx(font,sub.c_str(),14,1).x,MeasureTextEx(font,timer.c_str(),15,1).x});
                w=std::min(w+24,max_w);
                // The order wrapped onto as many lines as it needs (cut short, it lost the drink and the door).
                std::vector<std::string> rows;{
                    std::string row,word;
                    for(std::size_t i=0;i<=sub.size();++i) {
                        const char c=i<sub.size() ? sub[i] : ' ';
                        if(c!=' ') {word+=c;continue;}
                        const std::string trial=row.empty() ? word : row+" "+word;
                        if(!row.empty() && MeasureTextEx(font,trial.c_str(),14,1).x>w-24) {rows.push_back(row);row=word;}
                        else row=trial;
                        word.clear();
                    }
                    if(!row.empty()) rows.push_back(row);
                }
                const float extra=17*static_cast<float>(std::max<std::size_t>(rows.size(),1)-1),h=62+extra;
                const bool load=trucking.hired() && trucking.job().stage!=game::freight::HaulStage::None;
                const float x=screen_width-w-10,y=load ? 178.0F : 88.0F;
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),static_cast<int>(w),static_cast<int>(h),Fade(BLACK,.5F));
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),4,static_cast<int>(h),Color{214,34,30,255});
                DrawTextEx(font,title.c_str(),{x+12,y+4},17,1,Color{255,150,40,255});
                for(std::size_t k=0;k<rows.size();++k) DrawTextEx(font,rows[k].c_str(),{x+12,y+24+17*static_cast<float>(k)},14,1,Color{240,232,214,255});
                DrawTextEx(font,timer.c_str(),{x+12,y+41+extra},15,1,tone);
            }
            if(pizza.message_time()>0) {
                const float alpha=std::clamp(pizza.message_time(),0.0F,1.0F);
                const float mw=MeasureTextEx(font,pizza.message().c_str(),18,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-12),screen_height-425,static_cast<int>(mw+24),28,Fade(Color{70,20,10,255},.7F*alpha));
                DrawTextEx(font,pizza.message().c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-420)},18,1,Fade(Color{255,214,150,255},alpha));
            }
            if(trucking.message_time()>0) {
                const float alpha=std::clamp(trucking.message_time(),0.0F,1.0F);
                // Wrapped to fit (dispatch reads out the pay and the next load in one breath).
                std::vector<std::string> rows;std::string row,word;
                const std::string& text=trucking.message();
                const float fit=screen_width*.8F;
                for(std::size_t i=0;i<=text.size();++i) {
                    const char c=i<text.size() ? text[i] : ' ';
                    if(c!=' ') {word+=c;continue;}
                    const std::string trial=row.empty() ? word : row+" "+word;
                    if(MeasureTextEx(font,trial.c_str(),18,1).x>fit && !row.empty()) {rows.push_back(row);row=word;}
                    else row=trial;
                    word.clear();
                }
                if(!row.empty()) rows.push_back(row);
                float mw=0;
                for(const auto& r:rows) mw=std::max(mw,MeasureTextEx(font,r.c_str(),18,1).x);
                const float top=static_cast<float>(screen_height-389)-22.0F*static_cast<float>(rows.size()-1);
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-12),static_cast<int>(top),static_cast<int>(mw+24),static_cast<int>(6+22*rows.size()),Fade(Color{10,40,24,255},.65F*alpha));
                for(std::size_t k=0;k<rows.size();++k) {
                    const float rw=MeasureTextEx(font,rows[k].c_str(),18,1).x;
                    DrawTextEx(font,rows[k].c_str(),{screen_width/2-rw/2,top+5+22.0F*static_cast<float>(k)},18,1,Fade(Color{170,240,190,255},alpha));
                }
            }
            // The street race: lining up, the count, the place and the flares.
            if(street_race.ready()) {
                std::string status;Color tone{255,150,70,255};float size=22;
                switch(street_race.stage()) {
                    case game::racing::Stage::Lining: status="STREET RACE - line up at the flare and stop";break;
                    case game::racing::Stage::Countdown: {
                        const int n=static_cast<int>(std::ceil(street_race.countdown()));
                        status=n>0 ? std::to_string(n) : "GO!";size=64;tone=n>0 ? Color{255,210,90,255} : Color{120,255,140,255};
                        break;
                    }
                    case game::racing::Stage::Racing:
                        status=TextFormat("P%d / %d   ·   FLARE %d / %d",street_race.position(),street_race.field(),
                                          std::min(street_race.next_checkpoint()+1,static_cast<int>(street_race.checkpoints().size())),static_cast<int>(street_race.checkpoints().size()));
                        break;
                    default: break;
                }
                if(!status.empty()) {
                    const float w=MeasureTextEx(font,status.c_str(),size,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-w/2-14),118,static_cast<int>(w+28),static_cast<int>(size+14),Fade(BLACK,.5F));
                    DrawTextEx(font,status.c_str(),{screen_width/2-w/2,125},size,1,tone);
                }
            }
            if(chief_line_time>0 && !chief_line.empty()) {
                // A dialogue box, wrapped to two or three lines.
                const float alpha=std::clamp(chief_line_time,0.0F,1.0F);
                const float max_w=std::min(760.0F,screen_width-60.0F);
                std::vector<std::string> lines;std::string line,word;
                for(std::size_t i=0;i<=chief_line.size();++i) {
                    const char c=i<chief_line.size() ? chief_line[i] : ' ';
                    if(c!=' ') {word+=c;continue;}
                    const std::string trial=line.empty() ? word : line+" "+word;
                    if(MeasureTextEx(font,trial.c_str(),18,1).x>max_w && !line.empty()) {lines.push_back(line);line=word;}
                    else line=trial;
                    word.clear();
                }
                if(!line.empty()) lines.push_back(line);
                // (At the wheel, up under the goal: lower down it would cover the car.)
                const float h=static_cast<float>(lines.size())*24+20,y=std::min(static_cast<float>(screen_height)-300-h,vehicles.driver() ? 172.0F : 1e9F);
                DrawRectangle(static_cast<int>(screen_width/2-max_w/2-16),static_cast<int>(y),static_cast<int>(max_w+32),static_cast<int>(h),Fade(Color{10,16,36,255},.82F*alpha));
                DrawRectangle(static_cast<int>(screen_width/2-max_w/2-16),static_cast<int>(y),4,static_cast<int>(h),Fade(Color{212,170,60,255},alpha));
                for(std::size_t i=0;i<lines.size();++i)
                    DrawTextEx(font,lines[i].c_str(),{screen_width/2-max_w/2,y+10+static_cast<float>(i)*24},18,1,Fade(i==0 ? Color{235,215,160,255} : RAYWHITE,alpha));
            }
            // The range: its name and the drills, the drill in progress, the result.
            if(police_camp.placed() && Vector3Distance(police_camp.line(),camera.position)<30 && std::abs(player.position.y-1-police_camp.line().y)<2.5F) {   // (down on the range)
                const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
                const auto row=[&](int d) {
                    const auto& drill=game::career::drills[static_cast<std::size_t>(d)];
                    return TextFormat("%s %s   best %d/%d, need %d",police_camp.qualified(d) ? "[OK]" : "[  ]",drill.name,police_camp.best(d),drill.count,drill.pass);
                };
                const char* hint=police_camp.graduated() ? "Qualified on every drill" :
                    police_camp.at_line(feet) ? TextFormat("USE at the line: %s",game::career::drills[static_cast<std::size_t>(police_camp.next_drill())].name) :
                    "Stand in the middle booth to begin";
                // As wide as its longest line.
                float w=std::max(312.0F,MeasureTextEx(font,hint,14,1).x);
                for(int d=0;d<static_cast<int>(game::career::drills.size());++d) w=std::max(w,MeasureTextEx(font,row(d),15,1).x);
                w+=28;
                const float x=screen_width-w-10,y=screen_height*.235F;
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),static_cast<int>(w),118,Fade(BLACK,.6F));
                DrawRectangle(static_cast<int>(x),static_cast<int>(y),4,118,Color{90,150,255,255});
                DrawTextEx(font,"POLICIO RANGE - HQ BASEMENT",{x+14,y+6},18,1,Color{150,190,255,255});
                for(int d=0;d<static_cast<int>(game::career::drills.size());++d) {
                    const bool ok=police_camp.qualified(d),now=police_camp.phase()!=game::career::CampPhase::Idle && police_camp.drill()==d;
                    DrawTextEx(font,row(d),{x+14,y+32+static_cast<float>(d)*20},15,1,ok ? Color{140,230,140,255} : now ? Color{255,226,140,255} : Color{205,212,196,255});
                }
                DrawTextEx(font,hint,{x+14,y+96},14,1,Color{220,226,206,255});
                if(police_camp.phase()==game::career::CampPhase::Countdown) {
                    const char* count=TextFormat("%d",static_cast<int>(std::ceil(police_camp.clock())));
                    const float cw=MeasureTextEx(font,count,72,1).x;
                    DrawTextEx(font,count,{screen_width/2-cw/2,screen_height*.3F},72,1,Color{255,226,140,255});
                } else if(police_camp.phase()==game::career::CampPhase::Running) {
                    const auto& d=game::career::drills[static_cast<std::size_t>(police_camp.drill())];
                    const char* line=TextFormat("%s   TARGET %d/%d   HITS %d (need %d)   SHOTS %d",d.name,police_camp.shown(),d.count,police_camp.hits(),d.pass,police_camp.shots());
                    const float lw=MeasureTextEx(font,line,20,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-lw/2-14),static_cast<int>(screen_height*.18F),static_cast<int>(lw+28),32,Fade(BLACK,.6F));
                    DrawTextEx(font,line,{screen_width/2-lw/2,screen_height*.18F+6},20,1,RAYWHITE);
                }
                if(police_camp.message_time()>0) {
                    const float alpha=std::clamp(police_camp.message_time(),0.0F,1.0F);
                    const float mw=MeasureTextEx(font,police_camp.message().c_str(),19,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-mw/2-14),screen_height-166,static_cast<int>(mw+28),30,Fade(BLACK,.6F*alpha));
                    DrawTextEx(font,police_camp.message().c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-161)},19,1,Fade(Color{150,200,255,255},alpha));
                }
            }
            // At a police station: how to sign up (or why not).
            // (In its doorway or inside up to the counter, as the desk: station_desk.)
            const auto at_station=[&](Vector3 feet) {
                for(const auto& place:island_life.places())
                    if(place.kind==game::life::PlaceKind::Police && std::abs(place.door.y-feet.y)<2.0F &&
                       (std::hypot(place.door.x-feet.x,place.door.z-feet.z)<6.0F || std::hypot(place.interior.x-feet.x,place.interior.z-feet.z)<6.0F))
                        return true;
                return false;
            };
            if(!career_path.empty() && !career.on_duty() && services.active() &&
               at_station({player.position.x,player.position.y-1,player.position.z}) && !vehicles.driver()) {
                const char* line=career.state().chief_dead ? "POLICIO DE VERDA  ·  leaderless since the Chief was hit - no recruits" :
                                 career.state().record ? "POLICIO DE VERDA  ·  no criminals on the force - you have a record" :
                                 career.state().side==game::career::Side::Gang ? "POLICIO DE VERDA  ·  leave your gang before you sign up" :
                                                         "POLICIO DE VERDA  ·  USE to join: a patrol car and radio calls";
                const float lw=MeasureTextEx(font,line,17,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-lw/2-12),screen_height-246,static_cast<int>(lw+24),28,Fade(BLACK,.55F));
                DrawTextEx(font,line,{screen_width/2-lw/2,static_cast<float>(screen_height-241)},17,1,career.state().record ? Color{255,140,120,255} : Color{150,190,255,255});
            }
            // The turf you stand on: its holder and their hold (gang members); the underworld's news.
            if(player_gang()>=0) {
                const int here=territory.turf_at({player.position.x,player.position.y-1,player.position.z});
                if(here!=shown_turf) {shown_turf=here;turf_banner=4;}
                turf_banner=std::max(0.0F,turf_banner-GetFrameTime());
                if(here>=0 && turf_banner>0) {
                    const auto& t=territory.turfs()[static_cast<std::size_t>(here)];
                    const bool held=territory.controls(here,player_gang());
                    const int holder=t.ranch>=0 ? (territory.families()[static_cast<std::size_t>(t.ranch)].gang>=0 &&
                        territory.families()[static_cast<std::size_t>(t.ranch)].stance!=game::mafia::Stance::Independent ?
                        territory.families()[static_cast<std::size_t>(t.ranch)].gang : t.owner) : t.owner;
                    const std::string line=t.cleared ? t.name+"  ·  cleared by the Policio - nobody's turf" :
                        t.ranch>=0 ? t.name+"  ·  "+faction_name(t.owner)+(held ? "  ·  WITH YOU" : "") :
                        t.name+"  ·  "+gang_name(t.owner)+(held ? "  ·  YOURS" : "")+TextFormat("  ·  HOLD %d",static_cast<int>(t.hold));
                    const float lw=MeasureTextEx(font,line.c_str(),15,1).x;
                    const float x=screen_width/2.0F-(lw+30)/2,y=78;
                    DrawRectangle(static_cast<int>(x),static_cast<int>(y),static_cast<int>(lw+30),24,Fade(BLACK,.55F));
                    DrawRectangle(static_cast<int>(x),static_cast<int>(y),5,24,faction_color(holder));
                    if(t.ranch<0) DrawRectangle(static_cast<int>(x+5),static_cast<int>(y+21),static_cast<int>((lw+25)*t.hold/100),3,faction_color(holder));
                    DrawTextEx(font,line.c_str(),{x+16,y+4},15,1,held ? Color{170,240,170,255} : faction_color(holder));
                }
            }
            if(gang_news_time>0 && !gang_news.empty()) {
                const float alpha=std::clamp(gang_news_time,0.0F,1.0F);
                const float mw=MeasureTextEx(font,gang_news.c_str(),19,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-14),screen_height-384,static_cast<int>(mw+28),30,Fade(Color{30,10,10,255},.7F*alpha));
                DrawTextEx(font,gang_news.c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-379)},19,1,Fade(Color{255,190,140,255},alpha));
            }
            if(society.open && !(island_ruled && player_gang()>=0)) {
                const char* crown="VERDA IS SECURE";
                const float cw=MeasureTextEx(font,crown,18,1).x;
                DrawTextEx(font,crown,{screen_width/2-cw/2,124},18,1,Color{150,200,255,255});
            } else if((island_ruled && player_gang()>=0) || endgame.phase()==game::mafia::EndPhase::Occupied || endgame.phase()==game::mafia::EndPhase::Free) {
                using game::mafia::EndPhase;
                const auto phase=endgame.phase();
                const std::string gang=player_gang()>=0 ? gang_name(player_gang()) : std::string();
                const std::string crown=phase==EndPhase::Siege ? gang+" RULE VERDA  ·  TAKE THE REGISTARO" :
                    phase==EndPhase::Occupied ? TextFormat("RUSSIAN TROOPS HOLD %d OF %d TOWNS",endgame.garrisons_left(),static_cast<int>(endgame.garrisons().size())) :
                    phase==EndPhase::Free ? (gang.empty() ? std::string("VERDA IS FREE") : gang+" RULE A FREE VERDA") : gang+" RULE VERDA";
                const float cw=MeasureTextEx(font,crown.c_str(),18,1).x;
                DrawTextEx(font,crown.c_str(),{screen_width/2-cw/2,124},18,1,phase==EndPhase::Occupied ? Color{240,110,90,255} : Color{240,200,90,255});
            }
            // (The career - side, rank, respect, the job in hand - is in the bag's QUESTS.)
            // Doing time, or prisoners in the back of the car.
            if(game_mode==game::GameMode::Explore && (prison_until>=0 || career.custody()>0)) {
                const int left=static_cast<int>(std::ceil(std::max(0.0,prison_until-match_time)));
                const std::string line=prison_until>=0 ? TextFormat("ŜTATA MALLIBEREJO  ·  inmate No. %05d%s  ·  %d:%02d to go",career.inmate_number(),in_shu ? "  ·  SHU" : "",left/60,left%60) :
                    TextFormat("IN CUSTODY: %d  ·  drive them to the state prison in a police car",career.custody());
                const float lw=MeasureTextEx(font,line.c_str(),18,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-lw/2-12),screen_height-292,static_cast<int>(lw+24),28,Fade(BLACK,.6F));
                DrawTextEx(font,line.c_str(),{screen_width/2-lw/2,static_cast<float>(screen_height-287)},18,1,prison_until>=0 ? Color{230,180,90,255} : Color{150,190,255,255});
                if(prison_until>=0 && !in_shu) {   // the prison's day: where everyone is now; your cigarettes and contraband
                    std::string when=std::string("NOW: ")+game::law::phase_name(prison_yard.phase())+TextFormat("  ·  %d cigarettes",career.state().cigarettes);
                    if(contraband.shank>0) when+="  ·  SHANK";
                    if(contraband.file>0) when+="  ·  FILE";
                    if(prison_yard.shakedown_coming()) when+="  ·  SHAKEDOWN";
                    const float ww=MeasureTextEx(font,when.c_str(),16,1).x;
                    DrawRectangle(static_cast<int>(screen_width/2-ww/2-10),screen_height-318,static_cast<int>(ww+20),24,Fade(BLACK,.5F));
                    DrawTextEx(font,when.c_str(),{screen_width/2-ww/2,static_cast<float>(screen_height-314)},16,1,Color{220,220,200,255});
                }
            }
            // A line of talk in a box (the partner, a guard, the warden): who, what, and how to go on.
            const auto speech_box=[&](const std::string& speaker,const std::string& text,Color accent,const std::string& footer) {
                const float max_w=std::min(820.0F,screen_width-60.0F);
                std::vector<std::string> rows;std::string row,word;
                for(std::size_t i=0;i<=text.size();++i) {
                    const char c=i<text.size() ? text[i] : ' ';
                    if(c!=' ') {word+=c;continue;}
                    const std::string trial=row.empty() ? word : row+" "+word;
                    if(MeasureTextEx(font,trial.c_str(),19,1).x>max_w-36 && !row.empty()) {rows.push_back(row);row=word;}
                    else row=trial;
                    word.clear();
                }
                if(!row.empty()) rows.push_back(row);
                const float h=58+22*static_cast<float>(rows.size()),x=screen_width/2-max_w/2,y=screen_height-140-h;   // low, like subtitles: not over the speaker
                    talk_lift=std::max(talk_lift,h);   // the message rows go up above it
                DrawRectangleRounded({x,y,max_w,h},.08F,8,Fade(Color{10,14,20,255},.84F));
                DrawRectangle(static_cast<int>(x),static_cast<int>(y+8),4,static_cast<int>(h-16),accent);
                DrawTextEx(font,speaker.c_str(),{x+18,y+10},18,1,accent);
                for(std::size_t k=0;k<rows.size();++k) DrawTextEx(font,rows[k].c_str(),{x+18,y+34+22*static_cast<float>(k)},19,1,Color{236,240,226,255});
                if(!footer.empty()) {
                    const float fw=MeasureTextEx(font,footer.c_str(),14,1).x;
                    DrawTextEx(font,footer.c_str(),{x+max_w-fw-16,y+h-22},14,1,Color{170,180,190,255});
                }
            };
            if(game_mode==game::GameMode::Explore) {
                // The partner talks the officer through the first call.
                if(const auto* line=callouts.line();line && booking.stage<0 && prison_tour.line<0)
                    speech_box(line->speaker,line->text,Color{120,170,255,255},"");
                else if(const auto* tip=routine.line();tip && booking.stage<0 && prison_tour.line<0)
                    speech_box(tip->speaker,tip->text,Color{120,170,255,255},"");
                // The warden's tour.
                if(prison_tour.line>=0)
                    speech_box("Warden Brana  ·  Ŝtata Malliberejo",tour_lines[static_cast<std::size_t>(prison_tour.line)],Color{230,180,90,255},
                               TextFormat("USE - next  (%d/%d)",prison_tour.line+1,static_cast<int>(tour_lines.size())));
                // A guard's word inside, and the gang's.
                if(inside_line<inside_lines.size() && booking.stage<0)
                    speech_box(inside_lines[inside_line].speaker,inside_lines[inside_line].text,Color{230,180,90,255},
                               TextFormat("USE - continue  (%d/%d)",static_cast<int>(inside_line)+1,static_cast<int>(inside_lines.size())));
                // Your gang at the gate: their word, then the drive.
                if(gate_pickup.active && gate_pickup.line<gate_pickup.lines.size()) {
                    const Vector3 me{player.position.x,player.position.y-1,player.position.z};
                    if(gate_pickup.fade>=0) {
                        const float a=std::clamp(gate_pickup.fade/.8F,0.0F,1.0F);
                        DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,a));
                        const std::string caption=gate_pickup.has_dest ? "Off to "+gate_pickup.place+"..." : std::string("They drive you away...");
                        const float cw=MeasureTextEx(font,caption.c_str(),24,1).x;
                        if(a>.6F) DrawTextEx(font,caption.c_str(),{screen_width/2-cw/2,screen_height/2.0F-12},24,1,Fade(Color{230,226,214,255},(a-.6F)*2.5F));
                    } else if(Vector3Distance(me,gate_pickup.at)<4.5F) {
                        const auto& l=gate_pickup.lines[gate_pickup.line];
                        speech_box(l.speaker,l.text,gate_pickup.dario ? Color{46,204,96,255} : game::mafia::gangs[static_cast<std::size_t>(std::clamp(gate_pickup.gang,0,4))].color,
                                   TextFormat("USE - continue  (%d/%d)",static_cast<int>(gate_pickup.line)+1,static_cast<int>(gate_pickup.lines.size())));
                    }
                }
                // Inside: the bunk, and the snitch.
                if(prison_until>=0 && booking.stage<0 && inside_line>=inside_lines.size() && sleep_fade<0) {
                    const Vector3 me{player.position.x,player.position.y-1,player.position.z};
                    const char* prompt=nullptr;
                    std::string set_line;
                    if(workout_station>=0) {
                        set_line=TextFormat("REP %d / %d  ·  STRENGTH %d  ·  E - rack it",std::min(workout_reps,static_cast<int>(workout_t/workout_rep_seconds)+1),workout_reps,
                                            static_cast<int>(career.state().strength));
                        prompt=set_line.c_str();
                    } else if(escape_route==0 && escape_fade<0) {
                        set_line=TextFormat("Working the grate's bolts with the file... %d%%  ·  keep an eye out for guards  ·  E - leave it",
                                            static_cast<int>(100*std::min(1.0F,escape_t/game::law::escape::drain_seconds)));
                        prompt=set_line.c_str();
                    } else if(escape_route==1 && escape_fade<0) prompt="Under the sheets in a laundry cart... keep still  ·  E - climb out";
                    else if(prison_yard.player_fighting()) prompt="FIGHT  ·  FIRE - punch  ·  walk away to stop";
                    else if(Vector3Distance(me,prison_bunk(in_shu))<2.2F) prompt="E - Lie down and sleep: do your time";
                    else if(!in_shu && near_dealer(me)) {
                        const auto& deal=game::law::deals[deal_pick%game::law::deals.size()];
                        set_line=deal.kroner>0 ? TextFormat("E - Buy %s: %d kr  ·  R - next deal",deal.name,deal.kroner) :
                                                 TextFormat("E - Buy %s: %d cigarettes (you have %d)  ·  R - next deal",deal.name,deal.cigarettes,career.state().cigarettes);
                        prompt=set_line.c_str();
                    } else if(!in_shu && at_drain(me)) prompt=contraband.file>0 ? "E - Work the grate's bolts with the file (escape)" : "The drain's grate: bolted down";
                    else if(!in_shu && at_hamper(me)) prompt=game::law::escape::truck_in(prison_hour()) ? "E - Climb into a laundry cart (escape)" : "The laundry carts: the truck calls in the day";
                    else if(!in_shu && at_shelf(me) && contraband.carrying()) prompt="E - Stash it on the shelf";
                    else if(!in_shu && at_shelf(me) && contraband.stashed()) prompt="E - Take your stash off the shelf";
                    else if(const int station=in_shu ? -1 : prison_station(me);station>=0)
                        prompt=station<static_cast<int>(world::prison::benches.size()) ? "E - Lift: a set of presses (strength)" : "E - A set of pull-ups (strength)";
                    else if(const auto* mark=prison_yard.snitch()>=0 ? prison_yard.find(prison_yard.snitch()) : nullptr;
                            mark && career.state().side==game::career::Side::Gang && !in_shu && Vector3Distance(me,prison_yard.world(*mark))<2.6F)
                        prompt="E - Shank the snitch";
                    if(interaction_remaining>0 && workout_station<0) prompt=nullptr;   // the last word first (they share the line)
                    if(prompt) {
                        const float pw=MeasureTextEx(font,prompt,20,1).x;
                        DrawRectangle(static_cast<int>(screen_width/2-pw/2-12),screen_height-250,static_cast<int>(pw+24),32,Fade(BLACK,.6F));
                        DrawTextEx(font,prompt,{screen_width/2-pw/2,static_cast<float>(screen_height-245)},20,1,Color{255,214,120,255});
                    }
                }
                // Busted: the ride in (black), the booking photo; sleeping; dragged to the SHU.
                const auto black=[&](float alpha,const char* caption) {
                    DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,std::clamp(alpha,0.0F,1.0F)));
                    if(caption && alpha>.6F) {
                        const float cw=MeasureTextEx(font,caption,24,1).x;
                        DrawTextEx(font,caption,{screen_width/2-cw/2,screen_height/2.0F-12},24,1,Fade(Color{230,226,214,255},std::clamp((alpha-.6F)*2.5F,0.0F,1.0F)));
                    }
                };
                if(booking.stage==0) black(booking.t/1.4F,"BUSTED");
                if(booking.stage==1) black(1,"In the back of a Policio car - to Ŝtata Malliberejo");
                if(booking.stage==4) black(booking.t/1.0F,"The guards drag you off to the SHU");
                if(sleep_fade>=0) black(sleep_fade/1.6F,"You sleep off the rest of your sentence...");
                if(escape_route==1 && escape_fade<0) black(std::min(.85F,escape_t/1.2F),"Under the sheets, in a laundry cart...");
                if(escape_fade>=0) black(escape_fade/.8F,escape_route==0 ? "Down through the grate, along the culvert, under the wall..." :
                                                                         "Onto the truck, out through the gate...");
                if(booking.stage==2) {
                    // The booking photo: the player's face against the height chart, a board with the number.
                    if(booking.t<=dt+1e-4F || mugshot.target.id==0) {
                        if(mugshot.target.id==0) mugshot.target=LoadRenderTexture(512,512);
                        const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
                        const Vector3 ahead{std::sin(player.yaw),0,std::cos(player.yaw)};   // the way the body faces
                        Camera3D shot{};
                        shot.target={feet.x,feet.y+1.58F,feet.z};
                        shot.position=Vector3Add(shot.target,Vector3Scale(ahead,1.05F));
                        shot.up={0,1,0};shot.fovy=32;shot.projection=CAMERA_PERSPECTIVE;
                        BeginTextureMode(mugshot.target);
                        ClearBackground(Color{196,198,192,255});
                        for(int k=0;k<12;++k) {
                            const int y=40+k*38;
                            DrawRectangle(0,y,512,2,Color{120,124,126,255});
                            DrawText(TextFormat("%d",200-k*10),10,y-18,16,Color{80,84,88,255});
                        }
                        BeginMode3D(shot);
                        const auto* look=game::wardrobe::wearing(loot_session.economy(),wardrobe_catalogue);
                        character_renderer.set_player(look ? look->character : std::string());
                        characters::BodyPose pose;
                        pose.outfit=look ? outfit_texture(look->outfit) : 0U;
                        character_renderer.draw_player(feet,player.yaw,pose);
                        EndMode3D();
                        DrawRectangle(96,400,320,86,Color{22,24,26,255});
                        DrawRectangleLines(96,400,320,86,Color{200,200,196,255});
                        const char* board="ŜTATA MALLIBEREJO";
                        DrawTextEx(font,board,{256-MeasureTextEx(font,board,20,1).x/2,410},20,1,WHITE);
                        const char* number=TextFormat("No. %05d",career.inmate_number());
                        DrawTextEx(font,number,{256-MeasureTextEx(font,number,30,1).x/2,440},30,1,Color{255,214,120,255});
                        EndTextureMode();
                    }
                    DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,.82F));
                    const float s=std::min(screen_width/1000.0F,screen_height/560.0F);
                    const float cw=920*s,ch=470*s,cx=screen_width/2-cw/2,cy=screen_height/2-ch/2;
                    DrawRectangleRounded({cx,cy,cw,ch},.03F,8,Color{232,228,214,255});
                    DrawRectangle(static_cast<int>(cx),static_cast<int>(cy),static_cast<int>(cw),static_cast<int>(54*s),Color{40,46,60,255});
                    DrawTextEx(font,"POLICIO DE VERDA  ·  BOOKING",{cx+20*s,cy+14*s},26*s,1,WHITE);
                    const Rectangle photo{cx+24*s,cy+74*s,370*s,370*s};
                    DrawTexturePro(mugshot.target.texture,{0,0,512,-512},photo,{0,0},0,WHITE);
                    DrawRectangleLinesEx(photo,2,Color{40,46,60,255});
                    const float tx=cx+420*s;float ty=cy+84*s;
                    const auto row=[&](const char* label,const std::string& value,Color tint) {
                        DrawTextEx(font,label,{tx,ty},17*s,1,Color{90,96,104,255});
                        DrawTextEx(font,value.c_str(),{tx,ty+20*s},25*s,1,tint);
                        ty+=58*s;
                    };
                    const Color ink{30,32,36,255};
                    row("INMATE No.",TextFormat("%05d",career.inmate_number()),Color{160,40,30,255});
                    const auto& st=career.state();
                    row("AFFILIATION",st.side==game::career::Side::Gang ? std::string(game::mafia::gangs[static_cast<std::size_t>(std::max(0,st.gang))].name) :
                        st.side==game::career::Side::Trucker ? std::string("La Frateco de Kamionistoj") : std::string("none known"),ink);
                    row("CHARGE",justice.reports()>0 ? std::string("Wanted - taken in by the Policio") : std::string("Resisting arrest"),ink);
                    const int sentence=static_cast<int>(booking.sentence);
                    row("SENTENCE",TextFormat("%d min %02d s  ·  Ŝtata Malliberejo",sentence/60,sentence%60),ink);
                    row("NOTORIETY",TextFormat("%d / 100",static_cast<int>(st.notoriety)),ink);
                    if(booking.t>1.2F) {
                        const char* go="USE - to your cell";
                        DrawTextEx(font,go,{cx+cw-MeasureTextEx(font,go,18*s,1).x-20*s,cy+ch-34*s},18*s,1,Color{40,46,60,255});
                    }
                }
            }
            if(career.message_time()>0) {
                const float alpha=std::clamp(career.message_time(),0.0F,1.0F);
                const float mw=MeasureTextEx(font,career.message().c_str(),19,1).x;
                const Color tint=career.on_duty() ? Color{150,190,255,255} : Color{255,210,120,255};
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-14),screen_height-static_cast<int>(talk_lift)-206,static_cast<int>(mw+28),30,Fade(BLACK,.6F*alpha));
                DrawTextEx(font,career.message().c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-static_cast<int>(talk_lift)-201)},19,1,Fade(tint,alpha));
            }
            if(mafio.message_time()>0 && (!mafio.message_news() || underworld())) {
                const float alpha=std::clamp(mafio.message_time(),0.0F,1.0F);
                const float mw=MeasureTextEx(font,mafio.message().c_str(),18,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-mw/2-12),screen_height-static_cast<int>(talk_lift)-240,static_cast<int>(mw+24),28,Fade(Color{60,10,10,255},.65F*alpha));
                DrawTextEx(font,mafio.message().c_str(),{screen_width/2-mw/2,static_cast<float>(screen_height-static_cast<int>(talk_lift)-235)},18,1,Fade(Color{255,215,170,255},alpha));
            }
            if(at_table) {
                const char* line="E / USE: PLAY POKER WITH LA VERDA MANO (buy-in up to 300 kr)";
                DrawRectangle(screen_width/2-MeasureText(line,18)/2-10,screen_height-static_cast<int>(talk_lift)-176,MeasureText(line,18)+20,30,Fade(BLACK,.5F));
                DrawText(line,screen_width/2-MeasureText(line,18)/2,screen_height-static_cast<int>(talk_lift)-170,18,Color{120,230,150,255});
            }
        }
        if(train_ride.riding() && !map_screen.is_open()) {
            const std::string line=train_ride.status(GetTime());
            const Font& font=sign_renderer.font();
            const float lw=MeasureTextEx(font,line.c_str(),16,1).x;
            DrawRectangle(static_cast<int>(screen_width/2-lw/2-12),screen_height-static_cast<int>(talk_lift)-160,static_cast<int>(lw+24),26,Fade(BLACK,.55F));
            DrawTextEx(font,line.c_str(),{screen_width/2-lw/2,static_cast<float>(screen_height-static_cast<int>(talk_lift)-155)},16,1,Color{255,200,120,255});
        }
        if(bus_ride>=0 && bus_ride<static_cast<int>(bus_line.buses().size()) && !map_screen.is_open()) {
            const auto& bus=bus_line.buses()[static_cast<std::size_t>(bus_ride)];
            const std::string line=std::string(bus.dwell>0 ? "LINIO 1  ·  at " : "LINIO 1  ·  next stop: ")+
                bus_line.stops()[static_cast<std::size_t>(bus.next_stop)].town+TextFormat("  ·  %d aboard  ·  ",bus_line.aboard(bus_ride))+
                (bus.dwell>0 ? "USE to get off here" : "USE at a stop to get off");
            const Font& font=sign_renderer.font();
            const float lw=MeasureTextEx(font,line.c_str(),16,1).x;
            DrawRectangle(static_cast<int>(screen_width/2-lw/2-12),screen_height-static_cast<int>(talk_lift)-160,static_cast<int>(lw+24),26,Fade(BLACK,.55F));
            DrawTextEx(font,line.c_str(),{screen_width/2-lw/2,static_cast<float>(screen_height-static_cast<int>(talk_lift)-155)},16,1,Color{150,220,255,255});
        }
#ifdef OUTLAND_TOWBOAT
        if(towboat_fade>0) DrawRectangle(0,0,screen_width,screen_height,Fade(BLACK,std::min(1.0F,towboat_fade)));
#endif
        if (interaction_remaining > 0) {
            // Word-wrapped to most of the screen's width, the last line where a single one sits.
            std::vector<std::string> lines;
            std::string current;
            const int room=static_cast<int>(screen_width*.82F);
            std::size_t at=0;
            while(at<interaction_message.size()) {
                std::size_t end=interaction_message.find(' ',at);
                if(end==std::string::npos) end=interaction_message.size();
                const std::string word=interaction_message.substr(at,end-at);
                const std::string tried=current.empty() ? word : current+" "+word;
                if(!current.empty() && MeasureTextEx(sign_renderer.font(),tried.c_str(),18,1).x>room) {lines.push_back(current);current=word;}
                else current=tried;
                at=end+1;
            }
            if(!current.empty()) lines.push_back(current);
            const int top=screen_height-static_cast<int>(talk_lift)-205-static_cast<int>(lines.size()-1)*22;
            for(std::size_t i=0;i<lines.size();++i) {
                // On a dark band: white words vanished against a white wall or the sky.
                const float lw=MeasureTextEx(sign_renderer.font(),lines[i].c_str(),18,1).x;
                DrawRectangle(static_cast<int>(screen_width/2-lw/2-10),top+static_cast<int>(i)*22-2,static_cast<int>(lw+20),22,Fade(BLACK,.5F));
                DrawTextEx(sign_renderer.font(),lines[i].c_str(),{screen_width/2-lw/2,static_cast<float>(top+static_cast<int>(i)*22)},18,1,RAYWHITE);
            }
        }

