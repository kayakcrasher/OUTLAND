// Renderer::run(), part 13_policio_armory: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // THE POLICIO'S DESK AND ARMORY, AND THE GANGS' GUN MEN (game::career::Armory)
        // ====================================================
        {
            using game::autos::MenuRow;
            namespace armory=game::career;
            static constexpr const char* police_ranks[]{"Kadeto","Patrolano","Serĝento","Leŭtenanto","Komisaro"};
            static constexpr const char* gang_ranks[]{"Novulo","Soldato","Kapo","Leŭtenanto","Estro"};
            const auto open_gear=[&](GearScreen screen,int selected) {
                std::vector<MenuRow> rows;
                std::string title,subtitle,back="BACK";
                const auto& bag=loot_session.inventory();
                switch(screen) {
                case GearScreen::Desk:
                    title="POLICIO DE VERDA";subtitle="The desk";back="LEAVE";
                    rows.push_back({"Partner",player_crew.partner()>=0 ? "Officer Novak rides with you" : "ask for one to ride with you","",player_crew.partner()<0});
                    rows.push_back({"Armory","free kit - the heavier guns come with rank",""});
                    rows.push_back({"Hand in your badge","leave the Policio de Verda",""});
                    break;
                case GearScreen::Armory:
                    title="ARMILEJO DE LA POLICIO";subtitle=std::string("Free - ")+career.rank_name()+"'s issue";
                    for(std::size_t i=0;i<armory::armory.size();++i) {
                        const auto& a=armory::armory[i];
                        const bool may=armory::police_may_draw(career.rank(),i);
                        const bool owned=bag.count(a.item)>0;
                        rows.push_back({a.name,may ? (owned && a.ammo[0] ? "in your bag - more rounds" : owned ? "in your bag" : "") : std::string("for a ")+police_ranks[a.police_rank],
                                        may ? "Free" : "Rank",may,owned});
                    }
                    break;
                case GearScreen::Talk: {
                    back="LEAVE";
                    const auto gang_of=[&]{return talk_crew>=0 && talk_crew<static_cast<int>(mafio.crews().size()) ? mafio.crews()[static_cast<std::size_t>(talk_crew)].gang : 0;};
                    const bool dario=talk_crew>=0 && !campaign_path.empty() && mafio.casino()==&mafio.crews()[static_cast<std::size_t>(talk_crew)] && gang_of()==0;
                    switch(talk_with) {
                    case TalkWith::OwnBoss:
                        title=gang_name(gang_of());subtitle=dario ? "Dario" : "The boss";
                        rows.push_back({"Talk","hear what he has to say",""});
                        rows.push_back({"Leave the gang","walk away - your crew goes home (you'll be asked to be sure)",""});
                        if(career.own_show()) rows.push_back({"Ask for work",career.job().kind!=game::career::JobKind::None ? "finish the job you've got first" :
                                                              "you run your own show - the boss's jobs when you want them","",career.job().kind==game::career::JobKind::None});
                        break;
                    case TalkWith::GangBoss:
                        title=gang_name(gang_of());subtitle=dario ? "Dario - looks you over" : "The boss looks you over";
                        rows.push_back({"Join "+gang_name(gang_of()),"run with the crew: the boss's jobs, respect, a cut - and the gang's enemies",""});
                        rows.push_back({"Talk","hear what he has to say",""});
                        break;
                    case TalkWith::Ivo: {
                        std::string why;
                        const bool raise=career.haul_rate()<1+game::career::Career::union_rate+game::career::Career::raise_max-1e-3F;
                        const bool free=career.job().kind==game::career::JobKind::None;
                        title="LA FRATECO DE KAMIONISTOJ";subtitle=std::string(brotherhood_man)+" - the brotherhood's work is yours to ask for";
                        rows.push_back({"Talk","shop talk",""});
                        rows.push_back({"Call a strike",!raise ? "the company has given all it will - for now" : !free ? "finish the job you've got first" :
                                        "a rig in the depot's gate for a minute: +5% on every load for good","500 kr",raise && free});
                        rows.push_back({"A contraband run",!free ? "finish the job you've got first" : "crates from a smugglers' jetty to a freight yard - the patrol will hear","2200 kr",free});
                        rows.push_back({"Leave the brotherhood","go it alone (you'll be asked to be sure)",""});
                        break;
                    }
                    case TalkWith::IvoJoin:
                        title="LA FRATECO DE KAMIONISTOJ";subtitle=std::string(brotherhood_man)+" - Verda's truckers stick together";
                        rows.push_back({"Join the brotherhood","the union rate on every load, brothers on the CB, the brotherhood's work when you ask",""});
                        rows.push_back({"Talk","what the brotherhood is",""});
                        break;
                    case TalkWith::Station: {
                        const std::string why=career.state().record ? "no criminals on the force - you have a record" :
                            career.state().side==game::career::Side::Gang ? "you still run with a gang - tell your boss you're out first" :
                            career.trucker() ? "you ride with the brotherhood - leave it first" : "a patrol car, a sidearm and radio calls";
                        const bool may=!career.state().record && career.state().side==game::career::Side::Civilian;
                        title="POLICIO DE VERDA";subtitle="The front desk";
                        rows.push_back({"Join the Policio de Verda",why,"",may});
                        break;
                    }
                    default: return;
                    }
                    break;
                }
                case GearScreen::Confirm:
                    title="ARE YOU SURE?";back="NO";
                    subtitle=pending==Pending::LeaveGang ? "Walk away from "+gang_name(talk_crew>=0 ? mafio.crews()[static_cast<std::size_t>(talk_crew)].gang : 0) :
                             pending==Pending::LeaveBrotherhood ? std::string("Leave La Frateco de Kamionistoj") : std::string("Hand in your badge");
                    rows.push_back({pending==Pending::HandInBadge ? "Yes - hand in my badge" : "Yes - I'm out",
                                    pending==Pending::HandInBadge ? "your car and calls go back to the Policio" : "you can come back another day",""});
                    break;
                case GearScreen::GunMan:
                    title="PAFILISTO";subtitle=gang_name(gear_gang)+" - for the family, no questions";back="LEAVE";
                    for(std::size_t i=0;i<armory::armory.size();++i) {
                        const auto& a=armory::armory[i];
                        if(a.gang_rank<0) continue;
                        const bool may=armory::gang_may_buy(career.rank(),i);
                        rows.push_back({a.name,may ? (a.ammo[0] ? TextFormat("with %d rounds",a.rounds) : "") : std::string("for a ")+gang_ranks[a.gang_rank],
                                        may ? std::to_string(a.gang_price)+" kr" : "Rank",may && loot_session.economy().money>=a.gang_price});
                    }
                    break;
                default: return;
                }
                gear_screen=screen;
                gear_menu.set_font(sign_renderer.font());
                gear_menu.open(title,subtitle,std::move(rows),back,selected);
                input_system.cancel_controls();
            };
            // Kit into the bag: the gun (or gear) if it isn't there, and its rounds.
            const auto issue=[&](std::size_t i) {
                const auto& a=armory::armory[i];
                auto& bag=loot_session.edit_inventory();
                const bool gear=!a.ammo[0];
                int got=0;
                if(gear) got+=bag.add(item_registry,a.item,std::max(1,a.rounds));
                else {
                    if(bag.count(a.item)==0) got+=bag.add(item_registry,a.item,1);
                    got+=bag.add(item_registry,a.ammo,a.rounds);
                }
                loot_session.changed();
                return got>0;
            };
            if(gear_open_desk) {gear_open_desk=false;open_gear(GearScreen::Desk,0);}
            if(talk_open) {talk_open=false;pending=Pending::None;open_gear(GearScreen::Talk,0);}
            if(gear_open_gun_man) {gear_open_gun_man=false;open_gear(GearScreen::GunMan,0);}
            if(gear_menu.is_open()) {
                if(!player_health.alive() || vehicles.driver()) {gear_menu.close();gear_screen=GearScreen::None;}
                const auto act=gear_menu.is_open() ? gear_menu.input(screen_width,screen_height,IsWindowFocused()) : game::autos::MenuAction{};
                if(act.back) {
                    if(gear_screen==GearScreen::Armory) open_gear(GearScreen::Desk,1);
                    else if(gear_screen==GearScreen::Confirm) open_gear(pending==Pending::HandInBadge ? GearScreen::Desk : GearScreen::Talk,0);
                    else {gear_menu.close();gear_screen=GearScreen::None;input_system.cancel_controls();}
                } else if(act.chosen>=0) {
                    const auto feet=Vector3{player.position.x,player.position.y-1,player.position.z};
                    switch(gear_screen) {
                    case GearScreen::Desk:
                        if(act.chosen==0) {
                            const Vector3 at=Vector3Add(feet,{std::cos(player.yaw)*1.2F,0,-std::sin(player.yaw)*1.2F});
                            gear_menu.set_status(player_crew.assign_partner(at,player.yaw*RAD2DEG+180,br_bots,match_time) ?
                                "Desk sergeant: \"Officer Novak rides with you from now on.\"" : "You already have a partner");
                            open_gear(GearScreen::Desk,0);
                        } else if(act.chosen==1) open_gear(GearScreen::Armory,0);
                        else {pending=Pending::HandInBadge;open_gear(GearScreen::Confirm,0);}
                        break;
                    case GearScreen::Talk: {
                        const auto done=[&]{gear_menu.close();gear_screen=GearScreen::None;input_system.cancel_controls();};
                        const int gang=talk_crew>=0 && talk_crew<static_cast<int>(mafio.crews().size()) ? mafio.crews()[static_cast<std::size_t>(talk_crew)].gang : 0;
                        const bool dario=talk_crew>=0 && !campaign_path.empty() && mafio.casino()==&mafio.crews()[static_cast<std::size_t>(talk_crew)] && gang==0;
                        const bool occupied=endgame.phase()==game::mafia::EndPhase::Occupied;
                        switch(talk_with) {
                        case TalkWith::OwnBoss:
                            if(act.chosen==0) {
                                chief_line=std::string(dario ? "Dario: " : "Boss: ")+game::career::Career::boss_talk(gang,true,island_ruled,occupied,boss_talks++);
                                chief_line_time=9;done();
                            } else if(act.chosen==2) {
                                std::string why;
                                if(career.ask_for_work(why)) {
                                    chief_line=std::string(dario ? "Dario: " : "Boss: ")+(gang==0 ? "\"Good. Go put in work - La Manos don't do down time. The word's coming.\"" :
                                                                                                         "\"Good. Go put in work - nobody here does down time. The word's coming.\"");
                                    chief_line_time=8;done();
                                } else gear_menu.set_status(why);
                            } else {pending=Pending::LeaveGang;open_gear(GearScreen::Confirm,0);}
                            break;
                        case TalkWith::GangBoss:
                            if(act.chosen==0) {
                                std::string why;
                                const std::string name=gang_name(gang);
                                if(career.join_gang(gang,name,why)) {
                                    mafio.set_player_gang(gang);services.assign_player_car({});gun_audio.kill_confirm();
                                    loot_session.edit_inventory().add(item_registry,"spray_paint",4);loot_session.changed();   // cans to mark your turf
                                    island_ruled=territory.rules_island(gang);
                                    if(gang==0 && own_dario_flat()) {
                                        chief_line="Dario: \"Welcome to the Hand. Here - the keys to a flat just down from the bar. Your hideout. "
                                                   "You chose this. Remember that you chose it.\"";chief_line_time=9;
                                    } else {chief_line="You run with "+name+" now - the boss will have work for you";chief_line_time=5;}
                                    done();
                                } else gear_menu.set_status(why);
                            } else {
                                chief_line=std::string(dario ? "Dario: " : "Boss of "+gang_name(gang)+": ")+game::career::Career::boss_talk(gang,false,false,occupied,boss_talks++);
                                chief_line_time=9;done();
                            }
                            break;
                        case TalkWith::Ivo: {
                            std::string why;
                            if(act.chosen==0) {chief_line=trucker_talk(0);chief_line_time=9;done();}
                            else if(act.chosen==1) {
                                if(career.call_strike(match_time,why)) {
                                    chief_line=std::string(brotherhood_man)+": \"That's the spirit. Get a big rig into the company's gate - your own, one off the park, trailer or no - "
                                               "and keep it there a minute. The brothers will be on the picket line with you.\"";chief_line_time=9;done();
                                } else gear_menu.set_status(why);
                            } else if(act.chosen==2) {
                                if(career.ask_for_run(why)) {chief_line=std::string(brotherhood_man)+": \"Crates came in last night. Listen to the CB - and watch for the patrol. Verdan pride, brother: hit this one and set us and the boys up for a month.\"";chief_line_time=9;done();}
                                else gear_menu.set_status(why);
                            } else {pending=Pending::LeaveBrotherhood;open_gear(GearScreen::Confirm,0);}
                            break;
                        }
                        case TalkWith::IvoJoin:
                            if(act.chosen==0) {
                                std::string why;
                                if(career.join_truckers(why,stats.km_driven())) {
                                    gun_audio.kill_confirm();
                                    chief_line=std::string(brotherhood_man)+": \"Welcome, brother. The union rate on every load, the CB when you need us. Sign on with "+
                                               depot_boss_name+" for loads - and come to me when you want the brotherhood's work.\"";chief_line_time=9;done();
                                } else gear_menu.set_status(why);
                            } else {chief_line=trucker_talk(0);chief_line_time=9;done();}
                            break;
                        case TalkWith::Station: {
                            std::string why;
                            if(career.join_police(talk_car,why)) {
                                services.assign_player_car(talk_car);mafio.set_player_gang(-1);gun_audio.kill_confirm();
                                // Issued: a sidearm and two magazines.
                                auto& bag=loot_session.edit_inventory();
                                if(!bag.owns_weapon(item_registry,game::combat::WeaponId::Pistol)) bag.add(item_registry,"pistol",1);
                                bag.add(item_registry,"pistol_ammo",30);
                                // ...and a taser: the Policio takes most of them alive.
                                if(!bag.owns_weapon(item_registry,game::combat::WeaponId::Taser)) bag.add(item_registry,"taser",1);
                                bag.add(item_registry,"taser_cartridges",8);loot_session.changed();
                                chief_line="Desk sergeant: \"Welcome to the Policio de Verda. Your car's out front - report to "+std::string(game::career::chief_name)+" at Verda City HQ.\"";
                                chief_line_time=9;done();
                            } else gear_menu.set_status(why);
                            break;
                        }
                        default: done(); break;
                        }
                        break;
                    }
                    case GearScreen::Confirm: {
                        leave_side(pending);pending=Pending::None;
                        gear_menu.close();gear_screen=GearScreen::None;input_system.cancel_controls();
                        break;
                    }
                    case GearScreen::Armory:
                        if(armory::police_may_draw(career.rank(),static_cast<std::size_t>(act.chosen))) {
                            gear_menu.set_status(issue(static_cast<std::size_t>(act.chosen)) ? "Signed out - bring it back in one piece" : "Your bag is full");
                            open_gear(GearScreen::Armory,act.chosen);
                        }
                        break;
                    case GearScreen::GunMan: {
                        // (The list skips what he doesn't sell: find the row's item.)
                        int row=-1;
                        for(std::size_t i=0;i<armory::armory.size();++i) {
                            if(armory::armory[i].gang_rank<0) continue;
                            if(++row==act.chosen) {
                                auto& wallet=loot_session.economy();
                                if(!armory::gang_may_buy(career.rank(),i)) break;
                                if(wallet.money<armory::armory[i].gang_price) {gear_menu.set_status("Not enough kronoj");break;}
                                if(issue(i)) {wallet.money-=armory::armory[i].gang_price;loot_session.changed();gear_menu.set_status("\"Pleasure doing business. You didn't get it from me.\"");}
                                else gear_menu.set_status("Your bag is full");
                                break;
                            }
                        }
                        open_gear(GearScreen::GunMan,act.chosen);
                        break;
                    }
                    default: break;
                    }
                }
            }
            // An officer getting into a police car takes the shotgun from its rack (once a car).
            if(const auto* car=vehicles.driver();car && career.on_duty())
                if(const auto* asset=vehicles.asset(verda_region,car->id);asset && armory::police_vehicle(asset->vehicle.definition) && !shotgun_cars.contains(car->id)) {
                    shotgun_cars.insert(car->id);
                    auto& bag=loot_session.edit_inventory();
                    const bool had=bag.count("shotgun")>0;
                    if(!had) bag.add(item_registry,"shotgun",1);
                    bag.add(item_registry,"shotgun_shells",10);loot_session.changed();
                    interaction_message=had ? "Shells from the car's rack: +10" : "The car's pump shotgun is in your hands - and ten shells";interaction_remaining=4;
                }
        }
