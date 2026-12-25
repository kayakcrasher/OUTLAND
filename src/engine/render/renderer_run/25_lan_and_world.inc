// Renderer::run(), part 25_lan_and_world: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // LAN play: what the others did since the last frame.
        const bool lan_royale=lan_match && game_mode==game::GameMode::BattleRoyale;
        if(lan_match) {
            lan.poll(GetTime());
            if(!lan.active() && !lan_host_lost) {
                // The host has gone (or this was the host and the network went): the match goes on here alone.
                lan_host_lost=true;interaction_message="LAN: the connection is gone - the match goes on here";interaction_remaining=4;
                for(const auto& remote:std::vector<game::lan::Remote>(lan_play.remotes())) lan_play.remove(remote.slot,npcs,vehicles);
            }
            const Vector3 ear_forward=Vector3Subtract(camera.target,camera.position);
            for(const auto& message:lan.take_inbox()) {
                const auto from=message.header.from;
                switch(message.header.type) {
                case net::Msg::State: {
                    net::PlayerState state;
                    if(net::decode(message.payload,state)) lan_play.received(from,lan.name_of(from),state,GetTime());
                    break;
                }
                case net::Msg::Hit: {
                    net::Hit hit;
                    if(net::decode(message.payload,hit) && player_health.alive() && !mode_session.terminal() &&
                       !(hit.attacker>=0 && teammate(static_cast<std::uint8_t>(hit.attacker)))) {
                        hurt_player(hit.amount);hurt_from=hit.from;hurt_directional=true;lan_last_attacker=hit.attacker;
                    }
                    break;
                }
                case net::Msg::Died: {
                    net::Died died;
                    if(!net::decode(message.payload,died)) break;
                    const auto victim=lan.name_of(from);
                    if(died.killer>=0 && died.killer==static_cast<std::int32_t>(lan.slot())) {br_bots.credit_player_kill(victim);gun_audio.kill_confirm();}
                    else if(died.killer>=0) br_bots.add_feed(lan.name_of(static_cast<std::uint8_t>(died.killer))+" ELIMINATED "+victim);
                    else br_bots.add_feed(victim+" IS OUT");
                    break;
                }
                case net::Msg::Taken: {
                    net::Taken taken;
                    if(net::decode(message.payload,taken)) loot_session.edit_world().taken_elsewhere(taken.pickup,taken.remaining);
                    break;
                }
                case net::Msg::Dropped: {
                    net::Dropped dropped;
                    if(net::decode(message.payload,dropped))
                        loot_session.edit_world().drop(item_registry,dropped.item,dropped.quantity,dropped.position,dropped.loaded,dropped.pickup);
                    break;
                }
                case net::Msg::BotSnapshot: {
                    net::BotSnapshot snapshot;
                    if(!lan_royale || lan.hosting() || !net::decode(message.payload,snapshot)) break;
                    lan_play.apply(snapshot,br_bots,vehicles,verda_region,dt);
                    for(const auto& b:snapshot.bots)
                        if(b.flags & net::BotFiring) if(const auto* bot=br_bots.find(b.id))
                            gun_audio.world_shot(bot->weapon(),{b.feet.x,b.feet.y+1.4F,b.feet.z},camera.position,ear_forward);
                    break;
                }
                case net::Msg::BotHit: {
                    net::BotHit hit;
                    if(!lan_royale || !lan.hosting() || !net::decode(message.payload,hit)) break;
                    const auto who=lan.name_of(from);
                    if(br_bots.damage_bot_by(hit.bot,hit.amount,hit.from,match_time,who)) {
                        lan.send(net::Msg::KillCredit,net::KillCredit{hit.bot},from);
                        // Everyone else reads it in the feed.
                        if(!br_bots.feed().empty())
                            for(const auto& player_entry:lan.roster().players)
                                if(player_entry.slot!=0 && player_entry.slot!=from) lan.send(net::Msg::Feed,net::Feed{br_bots.feed().back()},player_entry.slot);
                    }
                    break;
                }
                case net::Msg::KillCredit: {
                    net::KillCredit credit;
                    if(net::decode(message.payload,credit)) {br_bots.credit_kill(credit.bot);gun_audio.kill_confirm();}
                    break;
                }
                case net::Msg::Feed: {
                    net::Feed feed;
                    if(net::decode(message.payload,feed)) br_bots.add_feed(feed.text);
                    break;
                }
                case net::Msg::Grenade: {
                    net::Grenade grenade;
                    if(!net::decode(message.payload,grenade)) break;
                    if(grenade.rocket) grenades.launch_rocket(grenade.origin,grenade.velocity,true,teammate(from));
                    else grenades.spawn_remote(grenade.origin,grenade.velocity,teammate(from));
                    break;
                }
                case net::Msg::Leave: {
                    const auto* remote=lan_play.find(from);
                    br_bots.add_feed((remote ? remote->name : lan.name_of(from))+" LEFT");
                    lan_play.remove(from,npcs,vehicles);
                    break;
                }
                default: break;
                }
            }
            for(const auto& [where,weapon]:lan_play.take_shots())
                gun_audio.world_shot(static_cast<game::combat::WeaponId>(std::min<int>(weapon,static_cast<int>(game::combat::weapon_count)-1)),where,camera.position,ear_forward);
            lan_play.update(dt,npcs,&character_registry,vehicles,verda_region);
        }
        // A LAN client mirrors the host's bots instead of running its own (unless the host has gone).
        const bool bots_mirrored=lan_royale && lan.active() && !lan.hosting();
        {
            const Vector3 feet{player.position.x,player.position.y-1.0F,player.position.z};
            if(game_mode==game::GameMode::BattleRoyale && bots_mirrored) {
                br_bots.sync_bodies(npcs,&character_registry);
            } else if(game_mode==game::GameMode::BattleRoyale && !vehicle_paused) {
                game::ai::BattleRoyaleFrame frame;
                frame.dt=dt;frame.now=match_time;frame.player_feet=feet;
                frame.player_velocity=dt>0 ? Vector3Scale(Vector3Subtract(feet,last_player_feet),1.0F/dt) : Vector3{};
                frame.player_alive=player_health.alive() && !player_health.downed();
                frame.player_fired=weapons.events().shots>0;
                frame.player_weapon=weapons.selected();
                frame.player_in_vehicle=driving;
                if(lan_royale) frame.others=lan_play.others();
                frame.bot_grenades=!lan_royale;   // (a LAN client mirrors the bots and would never see them)
                const double bots_t0=GetTime();
                bot_drivers.update(dt,br_bots,vehicles,verda_region,feet,player_health.alive(),mode_session.radius(),bot_world.environment.line_of_sight,mode_session.center());
                br_bots.update(frame,bot_world);
                br_bots.sync_bodies(npcs,&character_registry);
                world_draw_stats().bots=world_draw_stats().bots*.9+(GetTime()-bots_t0)*1000*.1;
                hurt_player(br_bots.events().player_damage);
                const Vector3 ear_forward=Vector3Subtract(camera.target,camera.position);
                for(const Vector3 past:br_bots.events().near_misses) gun_audio.near_miss(past,camera.position,ear_forward);
                for(const Vector3 strike:br_bots.events().ricochets) gun_audio.ricochet(strike,camera.position,ear_forward);
                // The bots' grenades: the bang, the shake and the buzz, as for the player's own.
                for(const Vector3 bang:br_bots.events().blasts) {
                    gun_audio.explosion(bang,camera.position,ear_forward);
                    const float near=Vector3Distance(bang,feet);
                    haptics.explosion(near);
                    combat_feedback.blast(std::clamp(1-near/45,0.0F,1.0F)*.6F);
                }
                if(br_bots.events().player_damage>0) {hurt_from=br_bots.events().player_damage_from;hurt_directional=true;lan_last_attacker=-1;}
                // The host's bots shooting the other players: each hit goes to whoever it hit.
                if(lan_royale && lan.in_match())
                    for(const auto& hit:br_bots.events().other_hits)
                        if(game::lan::LanPlay::is_remote_body(hit.player))
                            lan.send(net::Msg::Hit,net::Hit{-std::max(1,hit.by),hit.amount,hit.from,0},game::lan::LanPlay::slot_of(hit.player));
            } else if(mafio.active() && !vehicle_paused) {
                // La Mafio: crews at their hideouts, hit squads on the road, wars and respawns.
                game::mafia::MafioFrame frame;
                frame.dt=dt;frame.now=match_time;frame.player_feet=feet;
                frame.player_velocity=dt>0 ? Vector3Scale(Vector3Subtract(feet,last_player_feet),1.0F/dt) : Vector3{};
                frame.player_alive=player_health.alive();
                // (A taser's darts aren't gunfire: no gang takes them as a shot at them.)
                frame.player_fired=weapons.events().shots>0 && weapons.selected()!=game::combat::WeaponId::Taser;
                frame.player_weapon=weapons.selected();
                frame.player_in_vehicle=driving;
                frame.aim_origin=gun_muzzle;frame.aim_direction=gun_direction;
                if(const auto* car=vehicles.driver()) {
                    const auto* a=vehicles.asset(verda_region,car->id);
                    frame.player_police_car=a && (a->vehicle.definition=="police" || a->vehicle.definition=="interceptor" || a->vehicle.definition=="highway_patrol");
                    frame.player_lights=frame.player_police_car && lights_car==car->id;
                }
                if(!player_health.alive()) mafio.forgive();
                // The street patrols: one that walks past a fresh tag of the player's on its gang's
                // wall finds it. The first: the gang hunts the player. After that: war.
                for(std::size_t i=0;i<fresh_tags.size();) {
                    const auto f=fresh_tags[i];
                    if(f.owner<0 || f.owner>=game::mafia::gang_count || mafio.spotted_by_patrol(f.at,f.owner,br_bots)<0) {++i;continue;}
                    fresh_tags.erase(fresh_tags.begin()+static_cast<std::ptrdiff_t>(i));
                    const std::string town=f.turf>=0 && static_cast<std::size_t>(f.turf)<territory.turfs().size() ? territory.turfs()[static_cast<std::size_t>(f.turf)].name : std::string("town");
                    // (They don't shoot the player for it - gang members only shoot back - but a second
                    // tag is war between the gangs.)
                    if(++tags_found[static_cast<std::size_t>(f.owner)]==1) {
                        show(gang_name(f.owner)+"'s patrol found your tag in "+town+" - they know it was you",7);
                        continue;
                    }
                    show(gang_name(f.owner)+"'s patrol found another of your tags in "+town+" - it's war between the gangs",7);
                    int from=-1,to=-1;float near_from=1e9F,near_to=1e9F;
                    for(std::size_t c=0;c<mafio.crews().size();++c) {
                        const auto& crew=mafio.crews()[c];
                        const float d=Vector3Distance(crew.door,f.at);
                        if(crew.gang==f.owner && !crew.disbanded && d<near_from) {near_from=d;from=static_cast<int>(c);}
                        if(crew.gang==f.tagger && !crew.disbanded && d<near_to) {near_to=d;to=static_cast<int>(c);}
                    }
                    if(from>=0 && to>=0) mafio.send_hit_squad(from,to,br_bots,bot_drivers,vehicles,verda_region,match_time);
                }
                const double bots_t0=GetTime();
                if(ranches.active()) {
                    game::ranch::RanchFrame ranch_frame;
                    ranch_frame.dt=dt;ranch_frame.now=match_time;ranch_frame.clock=island_life.clock();ranch_frame.player_feet=feet;
                    ranch_frame.player_alive=player_health.alive();ranch_frame.player_fired=frame.player_fired;
                    ranch_frame.aim_origin=gun_muzzle;ranch_frame.aim_direction=gun_direction;
                    if(const auto* driven=vehicles.driver()) ranch_frame.player_vehicle=driven->id;
                    ranches.update(ranch_frame,br_bots,vehicles,verda_region);
                }
                if(walking_man.active()) {
                    game::life::WalkingManFrame paul;
                    paul.dt=dt;paul.now=match_time;paul.clock=island_life.clock();paul.player_feet=feet;
                    paul.player_alive=player_health.alive();paul.player_in_vehicle=driving;
                    paul.player_fired=frame.player_fired;paul.player_aiming=controls.aim && weapons.available() && !driving;
                    paul.aim_origin=gun_muzzle;paul.aim_direction=gun_direction;
                    paul.line_of_sight=bot_world.environment.line_of_sight;
                    walking_man.update(paul,br_bots,bot_drivers,vehicles,verda_region);
                }
                // A CLEAN UP under way: that crew's dead stay down, its squads come home.
                mafio.besiege(career_path.empty() ? -1 : career.besieging(),br_bots,frame);
                mafio.update(frame,br_bots,bot_world,bot_drivers,vehicles,verda_region);
                // The player's own crew: keep up, ride along, come along for the ride.
                {
                    if(!career.on_duty() && player_crew.partner()>=0) player_crew.dismiss_partner(br_bots);
                    if(career.state().side!=game::career::Side::Gang && !player_crew.members().empty())
                        for(const int id:player_crew.dismiss(br_bots)) mafio.lend(id,false,br_bots,feet);
                    game::career::Crew::Frame cf;
                    cf.player=feet;cf.alive=player_health.alive();cf.riding=player_crew.riding(bot_drivers);
                    if(const auto* car=vehicles.driver()) {
                        cf.driving=car->id;cf.car=car->position;cf.car_yaw=car->yaw;cf.car_speed=std::abs(car->speed);
                        if(const auto* a=vehicles.asset(verda_region,car->id)) if(const auto* t=vehicles.definition(*a); t && t->two_wheeled()) cf.seats=1;
                    }
                    std::string said;
                    for(const int id:player_crew.update(cf,br_bots,verda_region,said)) mafio.lend(id,false,br_bots,feet);
                    if(!said.empty()) {interaction_message=said;interaction_remaining=3;}
                    if(!player_health.alive() && player_crew.size()>0)
                        for(const int id:player_crew.dismiss(br_bots)) mafio.lend(id,false,br_bots,feet);
                }
                // The brothers on the CB: the same, for a trucker.
                if(cb_backup.active()) {
                    if(!career.trucker()) cb_backup.dismiss(br_bots,match_time);
                    bool fighting=false;
                    for(const auto& m:mafio.members()) {
                        if(fighting) break;
                        const auto* bot=br_bots.find(m.bot);
                        fighting=bot && bot->alive() && !br_bots.hidden(m.bot) && std::hypot(bot->position().x-feet.x,bot->position().z-feet.z)<60;
                    }
                    if(const auto said=cb_backup.update(feet,match_time,player_health.alive(),fighting,br_bots,bot_drivers,vehicles,verda_region,vehicles.driver()!=nullptr);!said.empty()) {
                        interaction_message=said;interaction_remaining=3;
                    }
                }
                // A drive-by with the crew in the back: close to the target crew they open up, and what
                // they bring down counts for the job (the driver drives).
                if(const auto& job=career.job();job.kind==game::career::JobKind::DriveBy && vehicles.driver() && !player_crew.aboard_now().empty()) {
                    const Vector3 car=vehicles.driver()->position;
                    if(std::hypot(car.x-job.target.x,car.z-job.target.z)<45 && !mafio.provoked(job.gang,match_time))
                        mafio.provoke_gang(job.gang,match_time,"Your crew opens up from the car - "+gang_name(job.gang)+" shoot back");
                    if(drive_by_alive.size()!=mafio.members().size()) drive_by_alive.assign(mafio.members().size(),1);
                    for(std::size_t i=0;i<mafio.members().size();++i) {
                        const auto& m=mafio.members()[i];
                        const auto* bot=br_bots.find(m.bot);
                        const bool alive=bot && bot->alive();
                        if(drive_by_alive[i] && !alive && mafio.gang_of(m.bot)==job.gang && bot &&
                           std::hypot(bot->position().x-car.x,bot->position().z-car.z)<70) career.killed(job.gang,true);
                        drive_by_alive[i]=alive;
                    }
                } else drive_by_alive.clear();
                // The officer's backup: arrive, keep close, go home.
                if(backup.active()) {
                    if(!career.serving()) backup.dismiss(br_bots,match_time);
                    bool fighting=false;
                    for(const auto& m:mafio.members()) {
                        if(fighting) break;
                        const auto* bot=br_bots.find(m.bot);
                        fighting=bot && bot->alive() && !br_bots.hidden(m.bot) && std::hypot(bot->position().x-feet.x,bot->position().z-feet.z)<60;
                    }
                    if(const auto said=backup.update(feet,match_time,player_health.alive(),fighting,br_bots,bot_drivers,vehicles,verda_region,vehicles.driver()!=nullptr);!said.empty()) {
                        interaction_message=said;interaction_remaining=3;
                    }
                }
                // The career: what the world holds for a job, and what the player did.
                if(!career_path.empty()) {
                    game::career::CareerFrame work;
                    work.now=match_time;work.player=feet;work.alive=player_health.alive();
                    if(const auto* car=vehicles.driver()) {
                        work.driving=car->id;
                        const auto* asset=vehicles.asset(verda_region,car->id);
                        work.driving_police=asset && (asset->vehicle.definition=="police" || asset->vehicle.definition=="interceptor" ||
                                                      asset->vehicle.definition=="highway_patrol");
                    }
                    for(const auto& g:game::mafia::gangs) work.gang_names.emplace_back(g.name);
                    for(std::size_t c=0;c<mafio.crews().size();++c) {
                        const auto& crew=mafio.crews()[c];
                        int alive=0;
                        for(const int id:crew.members) if(const auto* bot=br_bots.find(id);bot && bot->alive()) ++alive;
                        work.crews.push_back({static_cast<int>(c),crew.gang,crew.door,crew.town,alive,crew.casino,crew.disbanded});
                    }
                    for(const auto& rig:freight.rigs()) {
                        const int v=vehicles.find(rig.vehicle);
                        if(v>=0) work.rigs.push_back({rig.vehicle,vehicles.vehicles()[static_cast<std::size_t>(v)].position,rig.cattle ? "cattle rig" : "supply rig"});
                    }
                    for(const auto& war:mafio.wars()) {
                        if(war.until<match_time || war.target<0) continue;
                        const auto& crew=mafio.crews()[static_cast<std::size_t>(war.target)];
                        work.wars.push_back({war.attackers,war.defenders,crew.door,crew.town});
                    }
                    for(const auto& town:verda_region.settlements()) if(!town.id.starts_with("ranch_")) work.towns.push_back({town.name,town.center});
                    work.chief=chief.at;work.chief_known=chief.placed;
                    work.crew_share=territory.balance(player_gang()).crime;
                    work.camp=police_camp.line();work.camp_known=police_camp.placed();
                    // The Ŝosea Patrolo's next outpost; the depot gate and the freight yards for the truckers.
                    if(patrol_open<static_cast<int>(patrol_posts.size())) {work.next_post=patrol_posts[static_cast<std::size_t>(patrol_open)].at;work.post_known=true;}
                    work.driving_rig=(game::freight::Trucking::company_rig(work.driving) || (!work.driving.empty() && work.driving==trucking.own_rig())) &&
                                     freight.hitched(work.driving);
                    work.depot=haul_world.depot;work.depot_known=depot_boss.placed;
                    // A strike: the big rig the player brought (the last one driven, its trailer on
                    // or not) standing in the gate, the player at its wheel or on the picket line
                    // beside it. (The rigs parked in the truck park don't count.)
                    if(const auto* d=vehicles.driver())
                        if(const auto* a=vehicles.asset(verda_region,d->id);a && a->vehicle.definition=="semi") strike_rig=d->id;
                    if(career.strike_on() && depot_boss.placed && !strike_rig.empty() &&
                       std::hypot(player.position.x-haul_world.depot.x,player.position.z-haul_world.depot.z)<strike_picket_reach)
                        if(const auto* a=vehicles.asset(verda_region,strike_rig);a && !a->vehicle.destroyed &&
                           std::hypot(a->position.x-haul_world.depot.x,a->position.z-haul_world.depot.z)<strike_gate_reach)
                            work.rig_at_gate=true;
                    for(const auto& t:haul_world.towns) if(t.name!="Verda") work.yards.push_back({t.name,t.point});
                    // The Chief stands at his post; the range runs its drill (counting the shots fired).
                    if(chief.placed) npcs.set_bot(chief_bot,chief.at,chief.yaw,100,characters::NpcState::Idle);
                    for(std::size_t i=0;i<kamionistoj.size();++i)
                        npcs.set_bot(kamionisto_bot+static_cast<int>(i),kamionistoj[i].at,kamionistoj[i].yaw,100,characters::NpcState::Idle);
                    // The picket line: out at the gate while a strike is on, signs planted beside them.
                    {
                        const bool picket=picket_placed && career.strike_on() &&
                                          std::hypot(player.position.x-haul_world.depot.x,player.position.z-haul_world.depot.z)<300;
                        if(picket!=picket_out) {
                            picket_out=picket;
                            auto signage=sign_renderer.signage();
                            std::erase_if(signage.signs,[](const game::culture::Sign& sign){return sign.place.starts_with("picket_");});
                            for(int k=0;k<picket_size;++k) {
                                npcs.set_bot_hidden(picket_bot+k,!picket);
                                if(!picket) continue;
                                const auto& at=picket_spots[static_cast<std::size_t>(k)];
                                const float yaw=picket_yaws[static_cast<std::size_t>(k)]*DEG2RAD;
                                const Vector3 aside{std::cos(yaw)*.8F,0,-std::sin(yaw)*.8F};   // at his right hand
                                game::culture::Sign sign;
                                sign.kind=game::culture::SignKind::Homemade;
                                sign.place="picket_"+std::to_string(k);
                                sign.position={at.x+aside.x,at.y+2.05F,at.z+aside.z};
                                sign.yaw=picket_yaws[static_cast<std::size_t>(k)];
                                sign.max_width=1.1F;
                                static constexpr const char* words[picket_size][2]{{"STRIKO!","LA FRATECO"},{"JUSTA SALAJRO","POR ĈIU ŜARĜO"},
                                                                                   {"STRIKO!","NI NE MOVIĜOS"},{"KAMIONISTOJ","KUNE"}};
                                sign.front={{words[k][0],.2F},{words[k][1],.12F}};
                                sign.back=sign.front;
                                sign.board=Color{240,236,226,255};sign.ink=Color{176,28,30,255};
                                sign.post=1.65F;
                                signage.signs.push_back(std::move(sign));
                            }
                            sign_renderer.set(std::move(signage));
                        }
                        if(picket_out)
                            for(int k=0;k<picket_size;++k)
                                npcs.set_bot(picket_bot+k,picket_spots[static_cast<std::size_t>(k)],picket_yaws[static_cast<std::size_t>(k)],100,characters::NpcState::Idle);
                    }
                    for(const auto& g:gun_men) npcs.set_bot(gun_man_bot+g.gang,g.at,g.yaw,100,characters::NpcState::Idle);
                    // A secure Verda: the last of the gangs gone, the Green Hand's bar opens as a cultural society.
                    static const bool dev_secure=[]{const char* v=std::getenv("OUTLAND_DEV_SECURE");return v && *v=='1';}();   // dev: the society opens at once
                    if(!society.open && mafio.active() && !mafio.crews().empty() &&
                       (dev_secure || std::all_of(mafio.crews().begin(),mafio.crews().end(),[](const game::mafia::Crew& c){return c.disbanded;})))
                        if(const auto* home=mafio.casino()) {
                            Vector3 out=Vector3Subtract(home->door,home->interior);out.y=0;
                            out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,1};
                            society={true,Vector3Add(home->door,Vector3Scale(out,2.0F)),std::atan2(out.x,out.z)*RAD2DEG};
                            const Vector3 side{-out.z,0,out.x};
                            for(int k=0;k<society_size;++k) {
                                const Vector3 at=Vector3Add(society.at,Vector3Scale(side,(static_cast<float>(k)-1.5F)*1.3F));
                                const float top=at.y+2;
                                npcs.spawn_bot(society_bot+k,outfit_body,{at.x,world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region),at.z},society.yaw);
                            }
                            TraceLog(LOG_INFO,"OUTLAND La Verda Mano Kultura Societo opens at %.0f %.0f",society.at.x,society.at.z);
                        }
                    if(society.open) {
                        Vector3 out{std::sin(society.yaw*DEG2RAD),0,std::cos(society.yaw*DEG2RAD)};
                        const Vector3 side{-out.z,0,out.x};
                        for(int k=0;k<society_size;++k) {
                            const Vector3 at=Vector3Add(society.at,Vector3Scale(side,(static_cast<float>(k)-1.5F)*1.3F));
                            const float top=at.y+2;
                            npcs.set_bot(society_bot+k,{at.x,world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region),at.z},society.yaw,100,characters::NpcState::Idle);
                        }
                    }
                    // The campaign: the story moves on (the drive home, the house handed over), Ron
                    // turns to the player when he's close, and the game saves itself now and then.
                    if(!campaign_path.empty()) {
                        campaign.played+=dt;
                        // Ron and the road the player takes.
                        if(story.stage()==game::campaign::Stage::Free) {
                            using game::campaign::Path;
                            const Path path=career.on_duty() ? Path::Cop : career.state().side==game::career::Side::Gang ? Path::Gang :
                                            trucking.hired() ? Path::Trucker : Path::None;
                            const auto react=[&](bool& heard,Path p,const char* phone) {
                                if(path!=p || heard || !campaign.met_ron) return;
                                heard=true;
                                const auto& lines=game::campaign::Story::reaction_lines(p);
                                if(!ron_pending_home) ron_pending.assign(lines.begin(),lines.end());
                                chief_line=std::string("Ron (phone): ")+phone;chief_line_time=7;
                            };
                            react(campaign.heard_trucker,Path::Trucker,"\"Verda Transporto? Come by - I want to hear everything!\"");
                            react(campaign.heard_cop,Path::Cop,"\"THE POLICIO?! Come by the house, I have to see you!\"");
                            react(campaign.heard_gang,Path::Gang,"\"...I heard whose company you keep. Come by, if you want to talk.\"");
                            // The ultimatum: out of the gang in time, or out of his house.
                            if(campaign.ultimatum && !campaign.kicked_out) {
                                if(path!=Path::Gang) {
                                    campaign.ultimatum=false;
                                    chief_line=game::campaign::address("Ron (phone): \"You left them? ...Thank you, {name}. Thank you.\"",game::campaign::given_name(campaign.name));chief_line_time=7;
                                } else if((campaign.ultimatum_left-=dt)<=0) {
                                    campaign.ultimatum=false;campaign.kicked_out=true;
                                    if(ron_home>=0 && ron_home<static_cast<int>(homes_for_sale.size())) {
                                        auto& owned=loot_session.economy().properties;
                                        std::erase(owned,homes_for_sale[static_cast<std::size_t>(ron_home)].id);
                                        loot_session.changed();furnish_island();rebuild_signs();
                                    }
                                    const auto& lines=game::campaign::Story::kicked_out_lines();
                                    if(!ron_pending_home) ron_pending.assign(lines.begin(),lines.end());
                                    chief_line="Ron (phone): \"I warned you. Don't come home.\"";chief_line_time=8;
                                }
                            }
                            // Shown the door, then out of the gang for good: he takes the player back.
                            if(campaign.kicked_out && path!=Path::Gang) {
                                campaign.kicked_out=false;
                                own_ron_house();
                                const auto& lines=game::campaign::Story::welcome_back_lines();
                                if(!ron_pending_home) ron_pending.assign(lines.begin(),lines.end());
                                chief_line=game::campaign::address("Ron (phone): \"You're out of it? Come home, {name}.\"",game::campaign::given_name(campaign.name));chief_line_time=7;
                            }
                            story.set_mood(path,campaign.kicked_out);
                        }
                        // Left Ron waiting at the prison gate: he goes home without the player.
                        if(ron_pending_home && uncle_ron.placed && Vector3Distance(uncle_ron.at,player.position)>150) {
                            ron_pending.clear();ron_pending_home=false;ron_home_now(false);
                        }
                        // Walked off mid-word (or drove away): the talk is over.
                        if(story.stage()==game::campaign::Stage::Free && story.line()) {
                            const auto who=story.speaking();
                            const bool to_skipper=who==game::campaign::Who::Skipper,to_keeper=who==game::campaign::Who::Shopkeeper;
                            if(!(to_keeper ? keeper.placed : to_skipper ? skipper.placed : uncle_ron.placed) || Vector3Distance(to_keeper ? keeper.at : to_skipper ? skipper.at : uncle_ron.at,feet)>(to_keeper ? game::campaign::LongRoad::hail+5 : story.saying() ? 12.0F : ron_talk_range+2))
                                story.hush();
                        }
                        // Off the quay without a word: no house, no pickup, nothing owed. (The offer stands.)
                        if(skipper.placed && player_health.alive() && Vector3Distance(skipper.at,player.position)>walk_away_range && story.walk_away()) {
                            interaction_message="On your own way. Verda is all yours to find";interaction_remaining=7;
                        }
                        story.update(dt);
                        if(story.take_teleport()) ron_home_now(true);
                        if(story.take_home_given()) {
                            campaign.room=campaign.met_ron=true;
                            own_ron_house();
                            interaction_message="You have a room at Ron's now - Okcidenta Verda, Verda City";interaction_remaining=6;
                        }
                        if(story.take_lodging()) {
                            campaign.lodging=true;
                            own_lodging();
                            if(const int v=vehicles.find(campaign.loan_car);v>=0) map_screen.set_pin(vehicles.vehicles()[static_cast<std::size_t>(v)].position);
                            interaction_message=opening.house ? "The house up the hill is yours to use, and the pickup beside it (marked on your map)" :
                                                                "The pickup is yours to use (marked on your map)";
                            interaction_remaining=8;
                        }
                        if(skipper.placed) npcs.set_bot(skipper_bot,skipper.at,Vector3Distance(feet,skipper.at)<9 ? facing(skipper.at,feet) : skipper.yaw,100,characters::NpcState::Idle);
                        if(uncle_ron.placed) {
                            const float near=Vector3Distance(feet,uncle_ron.at);
                            const float yaw=near<7 ? facing(uncle_ron.at,feet) : uncle_ron.yaw;
                            npcs.set_bot(uncle_ron_bot,uncle_ron.at,yaw,100,characters::NpcState::Idle);
                        }
                        // The first mission: a yes on the quay, the drive, the shop.
                        bool road_moved=false;
                        {
                            using Step=game::campaign::LongRoad::Step;
                            const auto name=game::campaign::given_name(campaign.name);
#ifdef OUTLAND_DEV_TOOLS
                            // OUTLAND_DEV_ROAD=metres: on the job, the pickup that far along the road and the player beside it.
                            if(const char* want=std::getenv("OUTLAND_DEV_ROAD");want && *want && long_road.step()==Step::Open && !story.intro()) {
                                campaign.lodging=true;own_lodging();story.set_guest(campaign.room,true);
                                ready_pickup();long_road.accept();place_keeper();find_long_road();
                                const auto road=long_road.ahead();
                                float left=static_cast<float>(std::atof(want));
                                std::size_t i=0;
                                for(;i+2<road.size() && left>0;++i) left-=Vector3Distance(road[i],road[i+1]);
                                if(i>0) {
                                    const float yaw=facing(road[i],road[i+1]);
                                    vehicles.place(verda_region,campaign.loan_car,floor_at(road[i]),yaw);
                                    const Vector3 beside{road[i].x+2.6F*std::cos(yaw*DEG2RAD),road[i].y,road[i].z-2.6F*std::sin(yaw*DEG2RAD)};
                                    player.position=Vector3Add(floor_at(beside),{0,1,0});player.yaw=yaw*DEG2RAD;
                                    find_long_road();
                                }
                            }
#endif
                            if(story.take_told()) {
                                if(long_road.step()==Step::Open) {
                                    // (The waypoint to the house has done its work: from here the gold marks lead.)
                                    if(const auto pin=map_screen.pin();pin && std::hypot(pin->x-opening.pickup.x,pin->z-opening.pickup.z)<60) map_screen.clear_pin();
                                    ready_pickup();long_road.accept();place_keeper();find_long_road();
                                } else if(long_road.step()==Step::There) {
                                    const int pay=long_road.pay();
                                    long_road.hand_over();
                                    loot_session.economy().money+=pay;loot_session.changed();gun_audio.kill_confirm();
                                    interaction_message=TextFormat("La longa vojo: %d kr. Verda is open: tap anywhere on the map to set your own way",pay);interaction_remaining=10;
                                } else if(long_road.step()==Step::Paid) {long_road.thanked();road_moved=true;}
                            }
                            if(long_road.on()) {
                                const int v=vehicles.find(campaign.loan_car);
                                const auto* a=v>=0 ? vehicles.asset(verda_region,campaign.loan_car) : nullptr;
                                game::campaign::LongRoad::Frame f;
                                f.dt=dt;f.feet=feet;f.shop=keeper.at;f.map_open=map_screen.is_open();
                                f.sound=a && a->vehicle.health>0;
                                if(a) {
                                    const auto& car=vehicles.vehicles()[static_cast<std::size_t>(v)];
                                    f.pickup=car.position;f.speed=car.speed;f.health=a->vehicle.health;
                                    f.driving=vehicles.driver() && vehicles.driver()->id==campaign.loan_car;
                                }
                                const auto news=long_road.update(f);road_moved|=news.moved_on;
                                if(!news.phone.empty()) {
                                    chief_line=game::campaign::address(news.phone,name);chief_line_time=9;
                                    if(ring_sound.stream.buffer && !environment_audio.muted()) {SetSoundVolume(ring_sound,.8F*environment_audio.volume());PlaySound(ring_sound);}
                                }
                                if(news.box_lost) {interaction_message=TextFormat("A box went over the side: %d left. Easy on the bumps",long_road.boxes());interaction_remaining=5;}
                                if(news.lost) {chief_line=game::campaign::address("Skipper (phone): \"Never mind the fish, {name}. Are you in one piece? Come and see me on the quay, we'll try again.\"",name);chief_line_time=9;
                                    // (Out in the hills with no car: the way back to him.)
                                    if(skipper.placed) {map_screen.set_pin(skipper.at);interaction_message="The skipper is marked on your map";interaction_remaining=8;}
                                }
                                // Off the line for good: the way from here.
                                if((road_wait-=dt)<=0) {road_wait=4;if(!long_road.has_road() || long_road.off_road()) find_long_road();}
                            } else road_moved|=long_road.update({}).moved_on;
                            if(keeper.placed) npcs.set_bot(keeper_bot,keeper.at,Vector3Distance(feet,keeper.at)<9 ? facing(keeper.at,feet) : keeper.yaw,100,characters::NpcState::Idle);
                        }
                        autosave_note=std::max(0.0F,autosave_note-dt);
                        const bool story_moved=story.take_changed(),moved_on=story_moved || road_moved;
                        if(moved_on || (story.stage()==game::campaign::Stage::Free && player_health.alive() && (autosave_wait-=dt)<=0)) {
                            autosave_wait=autosave_every;
                            if(save_campaign(true)) autosave_note=2.5F;
                        }
                        // The chapters: where the player stands, once a second. A goal met shows for
                        // a moment; a chapter closed pays out, has somebody ring with a word, and
                        // opens the next.
                        // (A step at most a tenth of a second: the frame after a load can take seconds.)
                        const float shown=std::min(dt,.1F);
                        chapter_banner=std::max(0.0F,chapter_banner-shown);goal_toast_time=std::max(0.0F,goal_toast_time-shown);chapter_show=std::max(0.0F,chapter_show-shown);
                        if(story_moved && story.stage()==game::campaign::Stage::Free) {chapter_show=8;chapter_full=false;}   // the story's done: the first chapter's goals
                        // P: the chapter's goals again, for a few seconds.
                        if(IsWindowFocused() && !pause_menu.is_open() && !map_screen.is_open() && !inventory_open && !creator_active && IsKeyPressed(KEY_P)) {
                            // P toggles the whole chapter (8 s); again hides it.
                            if(chapter_full && chapter_show>0) chapter_show=0; else {chapter_full=true;chapter_show=8;}
                        }
                        if(story.stage()==game::campaign::Stage::Free && player_health.alive() && (chapter_wait-=dt)<=0) {
                            chapter_wait=1;
                            const auto news=chapters.update(chapter_progress());
                            if(!news.goals_done.empty()) {
                                goal_toast=news.goals_done.back();goal_toast_time=4.5F;   // the toast says it; no panel
                                gun_audio.kill_confirm();
                            }
                            if(news.chapter_done>0) {
                                loot_session.economy().money+=news.reward;loot_session.changed();
                                chapter_banner=7;chapter_banner_number=news.chapter_done;chapter_banner_last=news.finished;
                                chapter_show=news.finished ? 0.0F : 8.0F;chapter_full=false;
                                if(!news.word.empty()) {chief_line=news.caller+": \""+news.word+"\"";chief_line_time=12;}
                                if(ring_sound.stream.buffer && !environment_audio.muted()) {SetSoundVolume(ring_sound,.8F*environment_audio.volume());PlaySound(ring_sound);}
                                haptics.hit_given(true);
                            }
                            if(!news.goals_done.empty() || news.chapter_done>0) save_campaign(news.chapter_done>0);
                            // The life ledger: a career milestone met pays out (once); a new stage of
                            // life gets a word from Ron.
                            const auto progress=chapter_progress();
                            const auto life_news=life_ledger.update(progress);
                            if(!life_news.reached.empty()) {
                                const auto& m=life_news.reached.back();
                                goal_toast=std::string(game::campaign::path_name(m.path))+": "+m.text+
                                           (life_news.reward>0 ? TextFormat("  +%lld kr",static_cast<long long>(life_news.reward)) : "");
                                if(life_news.reached.size()>1) goal_toast+=TextFormat("  (and %d more)",static_cast<int>(life_news.reached.size())-1);
                                goal_toast_time=5;
                                loot_session.economy().money+=life_news.reward;loot_session.changed();
                                gun_audio.kill_confirm();
                            }
                            if(life_news.caught_up>0) {
                                goal_toast=TextFormat("YOUR LIFE: %d milestones already behind you - see the bag",life_news.caught_up);
                                goal_toast_time=5;
                            }
                            if(life_news.stage_up>0) {
                                chief_line=(campaign.met_ron ? std::string("Ron: \"")+life_news.word+"\"  - LIFE: " : std::string("YOUR LIFE: "))+game::campaign::life_stages[life_news.stage_up].name;
                                chief_line_time=10;
                                if(ring_sound.stream.buffer && !environment_audio.muted()) {SetSoundVolume(ring_sound,.8F*environment_audio.volume());PlaySound(ring_sound);}
                            }
                            // Payday, each island morning: wages, the cut, the retainer, the rent.
                            if(!island_life.empty() && life_ledger.payday_due(island_life.clock().day(),island_life.clock().hour())) {
                                const auto pay=game::campaign::Life::payday(progress,home_prices());
                                const std::string review=life_ledger.day_review(progress);
                                std::string line;
                                if(pay.total>0) {
                                    loot_session.economy().money+=pay.total;loot_session.changed();
                                    line=TextFormat("PAYDAY  +%lld kr  -",static_cast<long long>(pay.total));
                                    for(std::size_t k=0;k<pay.lines.size();++k)
                                        line+=(k ? ",  " : "  ")+pay.lines[k].what+TextFormat(" %lld",static_cast<long long>(pay.lines[k].amount));
                                }
                                if(!review.empty()) line+=(line.empty() ? "" : "   ")+review;
                                // Sunday: the island rests (Verdan custom).
                                if(island_life.clock().weekday()==game::life::Weekday::Sunday)
                                    line+=(line.empty() ? "" : "   ")+std::string("Sunday - if it can wait until Monday, it will wait until Monday.");
                                if(!line.empty()) {interaction_message=line;interaction_remaining=pay.total>0 && !review.empty() ? 10.0F : 7.0F;}
                            }
                            if(!life_news.reached.empty() || life_news.stage_up>0 || life_news.caught_up>0) save_campaign(false);
                        }
                    }
                    // Verda Transporto: the boss at his door; the load in hand (cattle called, loaded, shipped).
                    if(depot_boss.placed) {
                        npcs.set_bot(depot_boss_bot,depot_boss.at,depot_boss.yaw,100,characters::NpcState::Idle);
                        // Armilejo's clerks stand their ground, and greet you on the way in.
                        for(auto& clerk:gun_clerks) {
                            npcs.set_bot(clerk.bot,clerk.at,clerk.yaw,100,characters::NpcState::Idle);
                            const bool inside=!vehicles.driver() && Vector3Distance(feet,clerk.at)<7.5F;
                            if(inside && !clerk.inside && match_time-clerk.greeted>90) {
                                static constexpr const char* hello[]{
                                    "Bonvenon, patrioto! Every gun in here is Verdan-made, Verdan-tested and Verdan-proud!",
                                    "Freedom isn't free, friend - but today it's on special!",
                                    "That flag out front? My grandmother stitched it. She could out-shoot the whole Policio, too.",
                                    "Protect your family, your island and your kronoj. Mostly your kronoj!",
                                    "Somebody across the sea is watching Verda. Let's give them something to look at!",
                                    "Ammo's on the shelves, pride's on the house!",
                                    "If it isn't Verdan steel, it isn't real steel!",
                                    "Por Dio, Patrujo kaj Kalibro! What can I put in your hands today?",
                                    "Green, white and loaded - just like the flag intended!",
                                    "A Verdan without a rifle is just a fellow with opinions. Let's fix that!"};
                                const auto k=static_cast<std::size_t>(std::hash<double>{}(match_time)%std::size(hello));
                                chief_line=std::string("Armilejo: \"")+hello[k]+"\"";chief_line_time=6;
                                clerk.greeted=match_time;
                            }
                            clerk.inside=inside;
                        }
                        // The harbourmasters keep to their kiosks, and hail you on the way down the gangway.
                        for(std::size_t m=0;m<harbourmasters.size() && m<world::marina::marinas.size();++m) {
                            auto& h=harbourmasters[m];
                            const auto& site=world::marina::marinas[m];
                            npcs.set_bot(h.bot,site.keeper(),site.keeper_yaw(),100,characters::NpcState::Idle);
                            const bool near=!vehicles.driver() && Vector3Distance(feet,site.desk())<9;
                            if(near && !h.near && match_time-h.greeted>90) {
                                static constexpr const char* hello[]{
                                    "Bonan matenon! Your boats are in the slips - come to the hatch and I'll sort you out.",
                                    "Mind the gangway, it's slippery when the tide's on the turn.",
                                    "Need a slip? A boat out of the shed? Step up to the hatch.",
                                    "Fuel's at the pump on the head - your slip's free to fill up too.",
                                    "Bela vetero, kvieta maro. Good day to be on the water.",
                                    "Tiuj boatoj ne estas viaj, amiko. I keep a list, and the coast does too."};
                                const auto k=static_cast<std::size_t>(std::hash<double>{}(match_time)%std::size(hello));
                                chief_line=std::string("Havenestro: \"")+(site.boatyard && k==2 ? "Boats for sale, boats in storage - come to the hatch!" : hello[k])+"\"";
                                chief_line_time=6;h.greeted=match_time;
                            }
                            h.near=near;
                        }
                        // The Horvats keep to their posts, and Ana greets you as you come in.
                        for(std::size_t k=0;k<aquarium_family.size();++k)
                            if(aquarium_family[k]) {
                                const auto& post=world::aquarium::posts[k];
                                npcs.set_bot(aquarium_family[k],Vector3Add(world::aquarium::to_world(post.at),{0,.06F,0}),world::aquarium::world_yaw(post.heading),100,characters::NpcState::Idle);
                            }
                        if(verda_region.coastal_layout()) {
                            const bool in_hall=!vehicles.driver() && world::aquarium::inside(feet);
                            if(in_hall && !aquarium_near && match_time-aquarium_greeted>90) {
                                const int home=aquarium_hunt.home();
                                chief_line=!aquarium_hunt.started() ? "Ana Horvat: \"Bonvenon! Come to the desk, please - we've had a terrible night.\"" :
                                           aquarium_hunt.done() ? "Ana Horvat: \"Bonvenon, our friend! Every tank full again - look at them.\"" :
                                           aquarium_hunt.carried()>0 ? "Ana Horvat: \"Is that a live well I hear sloshing? Bring them to the desk!\"" :
                                           "Ana Horvat: \""+std::to_string(home)+" of 22 home. Every one you bring back, Stefan sleeps a little better.\"";
                                chief_line_time=6;aquarium_greeted=match_time;
                            }
                            aquarium_near=in_hall;
                            // Nobody walks into a tank (the glass the game draws is solid).
                            if(in_hall || world::aquarium::in_tank(feet,.5F)>=0) {
                                const auto kept=world::aquarium::keep_out(feet,.35F);
                                player.position.x=kept.x;player.position.z=kept.z;
                            }
                        }
                        game::freight::TruckFrame haul;
                        haul.dt=dt;haul.now=match_time;haul.player=feet;
                        if(const auto* car=vehicles.driver()) {
                            haul.driving=car->id;haul.speed=car->speed;
                            if(const auto* a=vehicles.asset(verda_region,car->id)) haul.health=a->vehicle.health;
                        }
                        if(!haul.driving.empty() && !freight.hitched(haul.driving)) haul.driving.clear();   // no trailer, no load
                        const int ranch=trucking.job().ranch;
                        switch(trucking.update(haul)) {
                            case game::freight::TruckEvent::CallCattle: ranches.call_cattle(ranch,4);break;
                            case game::freight::TruckEvent::LoadCattle: trucking.cattle_loaded(ranches.load_cattle(ranch,4));break;
                            case game::freight::TruckEvent::ShipCattle: ranches.ship_cattle(ranch,trucking.job().head);gun_audio.kill_confirm();break;
                            case game::freight::TruckEvent::Loaded: case game::freight::TruckEvent::Delivered: gun_audio.kill_confirm();break;
                            default: break;
                        }
                        // A supermarket load in: that store's shelves are full again (its ledger starts afresh).
                        if(const int stocked=trucking.take_stocked();stocked>=0)
                            for(const auto& store:fresa_stores) {
                                if(store.index!=stocked) continue;
                                auto& ledger=loot_session.economy().stock;
                                for(const auto& shop:economy.shops())
                                    if(shop.kind=="grocery" && std::hypot(shop.door.x-store.door_point().x,shop.door.z-store.door_point().z)<25)
                                        std::erase_if(ledger,[&](const auto& line){return line.shop==shop.id;});
                                loot_session.changed();
                            }
                        if(const int pay=trucking.take_pay();pay>0) {
                            // A brother drives for the union rate.
                            const int paid=static_cast<int>(std::lround(static_cast<float>(pay)*career.haul_rate()));
                            loot_session.economy().money+=paid;loot_session.changed();
                            stats.hauled();
                            if(career.trucker()) {
                                career.haul_done();
                                interaction_message=TextFormat("Union rate: %d kr for the load (company rate %d)",paid,pay);interaction_remaining=4;
                            }
                        }
                    }
                    // Picolando: the order in hand (picked up, delivered and paid on the doorstep).
                    {
                        game::pizza::Frame order;
                        order.dt=dt;order.now=match_time;order.player=feet;
                        if(const auto* car=vehicles.driver()) {order.driving=true;order.speed=car->speed;}
                        switch(pizza.update(order,pizza_world)) {
                            case game::pizza::Event::PickedUp: case game::pizza::Event::Delivered: gun_audio.kill_confirm();break;
                            default: break;
                        }
                        if(const int pay=pizza.take_pay();pay>0) {loot_session.economy().money+=pay;loot_session.changed();}
                    }
                    // Street events: muggings, car thieves, stranded drivers... for the Policio only (off
                    // duty: on duty, the callouts), not sprung on everybody else as they roam.
                    if(game_mode==game::GameMode::Explore && (street.active() || career.state().side==game::career::Side::Police)) {
                        game::street::StreetFrame sf;
                        sf.dt=dt;sf.now=match_time;sf.player=feet;sf.alive=player_health.alive();
                        sf.yaw=std::atan2(look_direction.x,look_direction.z);
                        if(const auto* car=vehicles.driver()) {sf.driving=true;sf.yaw=car->yaw*DEG2RAD;}
                        sf.busy=career.on_duty() || prison_until>=0 || booking.stage>=0 || endgame.fighting() ||
                                (!campaign_path.empty() && story.stage()!=game::campaign::Stage::Free);
                        const auto news=street.update(sf,call_scenes,br_bots,bot_drivers,vehicles,verda_region);
                        if(news.pay>0) {loot_session.economy().money+=news.pay;loot_session.changed();gun_audio.kill_confirm();}
                        if(news.crime) street_robbery=true;
                        if(news.started) gun_audio.zone_warning();
                        if(!news.said.empty()) show(news.said,news.started ? 3.0F : 5.0F,false,!news.started);
                    }
                    if(police_camp.placed()) {
                        police_camp.update(dt,feet,weapons.events().shots);
                        if(police_camp.take_graduation()) career.passed_training();
                    }
                    chief_line_time=std::max(0.0F,chief_line_time-dt);
                    // The underworld: docks, ranches and towns, and who holds them.
                    work.docks=smuggling_docks;
                    for(const auto& place:island_life.places())
                        if(place.kind==game::life::PlaceKind::Shop && place.indoor && static_cast<std::size_t>(place.settlement)<verda_region.settlements().size()) {
                            const auto& town=verda_region.settlements()[static_cast<std::size_t>(place.settlement)];
                            work.shops.push_back({"the shop on "+(town.name.empty() ? town.id : town.name)+"'s high street",town.name.empty() ? town.id : town.name,place.interior});
                        }
                    for(std::size_t i=0;i<territory.turfs().size();++i) {
                        const auto& t=territory.turfs()[i];
                        if(t.ranch>=0) {
                            const auto& family=territory.families()[static_cast<std::size_t>(t.ranch)];
                            if(static_cast<std::size_t>(t.ranch)<ranches.ranches().size())
                                work.ranches.push_back({t.ranch,t.name,family.name,ranches.ranches()[static_cast<std::size_t>(t.ranch)].frame.gate,
                                                        territory.controls(static_cast<int>(i),player_gang())});
                        } else work.turfs.push_back({static_cast<int>(i),t.name,t.centre,t.owner,t.hold,t.cleared});
                    }
                    // AI gangs push on each other's towns (a hit squad goes in); towns change hands.
                    if(const auto raid=territory.update(dt,match_time,player_gang(),player_gang()>=0 && career.state().honourable ? 2.0F : 1.0F,
                                                        territory.balance(player_gang()).law);raid.turf>=0) {
                        const auto& target=territory.turfs()[static_cast<std::size_t>(raid.turf)];
                        int from=-1;float nearest=1e9F;
                        for(std::size_t c=0;c<mafio.crews().size();++c) {
                            const auto& crew=mafio.crews()[c];
                            const float d=Vector3Distance(crew.door,target.centre);
                            if(crew.gang==raid.attacker && d<nearest) {nearest=d;from=static_cast<int>(c);}
                        }
                        if(from>=0 && target.crew>=0) mafio.send_hit_squad(from,target.crew,br_bots,bot_drivers,vehicles,verda_region,match_time);
                        if(target.owner==player_gang()) show(gang_name(raid.attacker)+" are hitting "+target.name+" - your turf. Defend it",7);
                        else if(Vector3Distance(target.centre,feet)<700) tell(gang_name(raid.attacker)+" hit "+faction_name(target.owner)+" at "+target.name,5,underworld());
                    }
                    for(const auto& flip:territory.take_flips()) {
                        const auto& t=territory.turfs()[static_cast<std::size_t>(flip.turf)];
                        if(t.crew>=0) mafio.set_crew_gang(t.crew,flip.to);
                        tell(gang_name(flip.to)+" took "+t.name+" from "+faction_name(flip.from),7,underworld());
                        if(flip.to==player_gang()) career.turf_taken(flip.turf,t.name);
                        else if(flip.from==player_gang()) show("You lost "+t.name+" to "+gang_name(flip.to),8);
                    }
                    if(!player_health.alive() && !career_dead) {career.died();stats.died();career_dead=true;}
                    if(player_health.alive()) career_dead=false;
                    mafio.set_calm(territory.balance(player_gang()).law);   // a safer Verda has fewer gang wars
                    // Crime calls: now and then the dispatcher puts out a robbery or a drive-by instead
                    // of the next job; the call follows its suspects; the cuffed walk with the officer.
                    {
                        game::career::Callouts::Frame call;
                        call.dt=dt;call.now=match_time;call.officer=feet;call.yaw=player.yaw;call.alive=player_health.alive();
                        if(work.driving_police) if(const auto* car=vehicles.driver()) {call.police_car=car->id;call.car=car->position;}
                        // On the Gang Task Force: gang robberies and drive-bys. Before it: routine calls
                        // (domestics, drunk drivers, pharmacy robberies) between the patrols.
                        if(career.due_call(match_time)
#ifdef OUTLAND_CASEBOOK
                           && !career.story_due(work)
#endif
                        ) {
                            if(career.task_force()) {
                                if(career.state().callouts==0 || GetRandomValue(0,99)<65)
                                    callouts.dispatch(call,call_scenes,career,mafio,br_bots,vehicles,verda_region,static_cast<std::uint64_t>(GetRandomValue(1,1<<30)));
                            } else if(GetRandomValue(0,99)<75) {
                                game::career::RoutineCalls::Frame rf;
                                rf.dt=call.dt;rf.now=call.now;rf.officer=call.officer;rf.yaw=call.yaw;rf.alive=call.alive;
                                routine.dispatch(rf,call_scenes,pharmacy_scenes,career,br_bots,bot_drivers,vehicles,verda_region,static_cast<std::uint64_t>(GetRandomValue(1,1<<30)));
                            }
                        }
                        std::string said;
                        callouts.update(call,career,mafio,br_bots,vehicles,verda_region,said);
                        {
                            game::career::RoutineCalls::Frame rf;
                            rf.dt=call.dt;rf.now=call.now;rf.officer=call.officer;rf.yaw=call.yaw;rf.alive=call.alive;
                            rf.police_car=call.police_car;rf.car=call.car;rf.lights=!call.police_car.empty() && lights_car==call.police_car;
                            routine.update(rf,career,br_bots,bot_drivers,vehicles,verda_region,said);
                        }
                        if(!said.empty()) {interaction_message=said;interaction_remaining=4;}
#ifdef OUTLAND_DEV_TOOLS
                        // OUTLAND_DEV_HEIST=1: skip the chase - the officer and the car beside the scene,
                        // the getaway car gone (the suspects stop where they are), then up close to one who gave up.
                        if(const char* dev=std::getenv("OUTLAND_DEV_HEIST");dev && *dev && callouts.active()) {
                            static int step=0;static double since=0;static std::string mine;
                            for(const auto& h:mafio.heists()) {
                                if(h.car!=callouts.car()) continue;
                                if(step==0 && h.stage==game::mafia::HeistStage::Waiting && match_time>10) {
                                    const int v=vehicles.find(h.car);
                                    const Vector3 kerb=v>=0 ? vehicles.vehicles()[static_cast<std::size_t>(v)].position : h.scene;
                                    const float kerb_yaw=v>=0 ? vehicles.vehicles()[static_cast<std::size_t>(v)].yaw : 0;
                                    Vector3 out=Vector3Subtract(kerb,h.scene);
                                    out.y=0;out=Vector3Length(out)>.1F ? Vector3Normalize(out) : Vector3{0,0,1};
                                    if(const auto* car=vehicles.driver()) mine=car->id;
                                    Vector3 exit{};
                                    if(!mine.empty()) vehicles.exit(verda_region,exit,true);
                                    vehicles.remove(verda_region,h.car);
                                    const Vector3 stand=Vector3Add(h.scene,Vector3Scale(out,3));
                                    if(!mine.empty()) vehicles.place(verda_region,mine,kerb,kerb_yaw);
                                    player.position={stand.x,stand.y+1.2F,stand.z};player.vertical_velocity=0;
                                    player.yaw=std::atan2(-out.x,-out.z);
                                    step=1;since=match_time;vehicle_dirty=true;
                                    TraceLog(LOG_INFO,"OUTLAND dev heist: at the scene %.1f %.1f",stand.x,stand.z);
                                } else if(step==1 && !h.surrendered.empty() && match_time-since>3) {
                                    if(const auto* bot=br_bots.find(h.surrendered.front())) {
                                        const Vector3 b=bot->position();
                                        Vector3 to=Vector3Subtract(Vector3{player.position.x,b.y,player.position.z},b);to.y=0;
                                        to=Vector3Length(to)>.1F ? Vector3Normalize(to) : Vector3{0,0,1};
                                        player.position={b.x+to.x*2,b.y+1.2F,b.z+to.z*2};
                                        player.yaw=std::atan2(-to.x,-to.z);
                                        TraceLog(LOG_INFO,"OUTLAND dev heist: beside a suspect with his hands up");
                                    }
                                    step=2;
                                }
                                if(step>=1) TraceLog(LOG_DEBUG,"heist stage %d surrendered %d running %d",static_cast<int>(h.stage),static_cast<int>(h.surrendered.size()),static_cast<int>(h.running.size()));
                            }
                            // ...then back in the car with the cuffed (they climb in), and off to the prison.
                            if(step==2 && !callouts.escorts().empty()) {step=3;since=match_time;}
                            if(step==3 && match_time-since>5 && !vehicles.driver()) {
                                if(const int v=vehicles.find(mine);v>=0) {
                                    const Vector3 at=vehicles.vehicles()[static_cast<std::size_t>(v)].position;
                                    vehicles.enter(verda_region,v,at);vehicle_dirty=true;
                                    TraceLog(LOG_INFO,"OUTLAND dev heist: in the car, %d in custody",career.custody());
                                }
                                step=4;since=match_time;
                            }
                        }
                        if(const char* dev=std::getenv("OUTLAND_DEV_HEIST");dev && *dev) {
                            static int leg=0;static double since=0;
                            if(leg==0 && career.custody()>0 && vehicles.driver()) {leg=1;since=match_time;}
                            // (A car can't be moved with someone at the wheel: out, move it, back in.)
                            const auto move_car=[&](Vector3 to) {
                                const std::string id=vehicles.driver()->id;
                                Vector3 exit{};
                                vehicles.exit(verda_region,exit,true);
                                vehicles.place(verda_region,id,to,world::layout::prison_yaw);
                                if(const int v=vehicles.find(id);v>=0) vehicles.enter(verda_region,v,vehicles.vehicles()[static_cast<std::size_t>(v)].position);
                                vehicle_dirty=true;
                            };
                            if(leg==1 && match_time-since>3) {
                                move_car(prison_at(0,-150));leg=2;
                                TraceLog(LOG_INFO,"OUTLAND dev heist: on the prison road");
                            }
                            if(leg==2 && prison_tour.line<0 && career.state().prison_toured && vehicles.driver()) {
                                move_car(prison_at(world::prison::intake.x,world::prison::intake.y));leg=3;
                                TraceLog(LOG_INFO,"OUTLAND dev heist: at the gate");
                            }
                        }
#endif
                        if((callouts.take_partner_wanted() | routine.take_partner_wanted()) && player_crew.partner()<0) {
                            const Vector3 at=Vector3Add(feet,{std::cos(player.yaw)*1.6F,0,-std::sin(player.yaw)*1.6F});   // at the officer's side
                            if(player_crew.assign_partner(at,player.yaw*RAD2DEG+180,br_bots,match_time)) vehicle_dirty=true;
                        }
                    }
                    career.update(work);
#ifdef OUTLAND_DEV_TOOLS
                    // OUTLAND_DEV_STRIKE=1: a brother calls a strike as soon as the depot is known.
                    if(static bool dev_strike=[]{const char* v=std::getenv("OUTLAND_DEV_STRIKE");return v && *v=='1';}();dev_strike && career.trucker() && work.depot_known) {
                        std::string why;
                        dev_strike=!career.call_strike(match_time,why);
                    }
#endif
                    // A strike on: a line on screen says where it stands (the bag has the rest).
                    if(career.strike_on() && (interaction_remaining<.3F || interaction_message.starts_with("STRIKE"))) {
                        const auto& job=career.job();
                        const int left=std::max(0,job.needed-job.done);
                        const float far=std::hypot(player.position.x-job.target.x,player.position.z-job.target.z);
                        interaction_message=career.striking() ? TextFormat("STRIKE  -  the gate is blocked: hold it %d:%02d more",left/60,left%60) :
                            far<strike_picket_reach+30 ? TextFormat("STRIKE  -  park a big rig in the gate (the marker), then hold it %d s",left) :
                            far<600 ? TextFormat("STRIKE  -  bring a big rig to Verda Transporto's gate: %.0f m",far) : std::string();
                        if(!interaction_message.empty()) interaction_remaining=.6F;
                    }
#ifdef OUTLAND_DEV_TOOLS
                    if(static game::career::JobKind logged=game::career::JobKind::None;career.job().kind!=logged) {
                        logged=career.job().kind;
                        if(logged!=game::career::JobKind::None) TraceLog(LOG_INFO,"OUTLAND job: %s - %s (chief %d, respect %.0f)",career.job().title.c_str(),career.job().detail.c_str(),work.chief_known ? 1 : 0,career.state().respect);
                    }
#endif
                    // What the job set off: the police tipped off, a demand at a ranch, a job paid out.
                    if(career.take_tipoff()) {
                        game::law::JusticeFrame tip;tip.now=match_time;tip.player=feet;
                        justice.tip_off(2,feet,tip,island_life,career.job().kind==game::career::JobKind::RobStore || career.job().kind==game::career::JobKind::None ?
                                        "Store robbery: the alarm went off - the police are on the way" :
                                        career.job().kind==game::career::JobKind::Contraband ? "Contraband in a big rig: the Ŝosea Patrolo is out for it" :
                                        "Contraband run: someone tipped off the police");
                    }
                    // TAG UP: the boss hands over a bag of cans with the job.
                    if(const int cans=career.take_cans();cans>0) {
                        loot_session.edit_inventory().add(item_registry,"spray_paint",cans);loot_session.changed();
                        interaction_message=TextFormat("The boss hands you %d cans of spray paint",cans);interaction_remaining=4;
                    }
                    if(career.take_extort_arrival()) {
                        const int ranch=career.job().ranch,gang=player_gang();
                        if(ranch>=0 && territory.extort(ranch,gang)) {
                            career.extort_result(true,game::mafia::family_faction(ranch));
                            show("The "+territory.families()[static_cast<std::size_t>(ranch)].name+" family pays "+gang_name(gang),6);
                        } else if(ranch>=0) {
                            const auto& family=territory.families()[static_cast<std::size_t>(ranch)];
                            if(static_cast<std::size_t>(ranch)<ranches.ranches().size())
                                ranches.provoke_ranch(ranch,match_time,"The "+family.name+" family won't be squeezed");
                            if(family.stance==game::mafia::Stance::Allied && family.gang>=0 && family.gang!=gang)
                                show(gang_name(family.gang)+" stand by the "+family.name+" family - they'll remember this",6);
                            career.extort_result(false,game::mafia::family_faction(ranch));
                        }
                    }
                    if(game::career::Job done;career.take_finished(done)) {
                        if(done.kind==game::career::JobKind::Smuggle) territory.delivered(territory.turf_at(done.target),player_gang());
                        if(done.kind==game::career::JobKind::Extort && done.ranch>=0) territory.subdued(done.ranch,player_gang());
                        if(done.kind==game::career::JobKind::HitChief && player_gang()>=0) {
                            // The Chief is dead: the gang takes Verda, and every crew wears its colours.
                            const int mine=player_gang();
                            territory.take_island(mine);
                            for(std::size_t c=0;c<mafio.crews().size();++c) mafio.set_crew_gang(static_cast<int>(c),mine);
                            territory.take_flips();
                            island_ruled=true;banner_key.clear();
                            show("THE CHIEF IS DEAD - "+gang_name(mine)+" TAKE VERDA",14);
                            gun_audio.kill_confirm();
                            game::law::JusticeFrame tip;tip.now=match_time;tip.player=feet;
                            justice.tip_off(3,feet,tip,island_life,"The Chief has been shot - every officer on the island is coming");
                        }
                        if(done.kind==game::career::JobKind::CleanUp && done.crew>=0 && static_cast<std::size_t>(done.crew)<mafio.crews().size()) {
                            // Broken up for good: the hideout stands empty, the town is nobody's.
                            mafio.disband(done.crew);
                            for(std::size_t i=0;i<territory.turfs().size();++i)
                                if(territory.turfs()[i].crew==done.crew) territory.clear_town(static_cast<int>(i));
                            banner_key.clear();
                            show("The Policio broke up the "+gang_name(mafio.crews()[static_cast<std::size_t>(done.crew)].gang)+" in "+
                                 mafio.crews()[static_cast<std::size_t>(done.crew)].town,8);
                        }
                    }
                    if(const int mine=player_gang();mine>=0 && !island_ruled && territory.rules_island(mine)) {
                        island_ruled=true;
                        show(gang_name(mine)+" RULE VERDA - every town and every ranch is yours",12);
                        gun_audio.kill_confirm();
                    }
                    // How it ends: a gang that rules Verda brings on the endgame - the Green Hand
                    // march on the parliament first; then the Russians land.
                    if(endgame.ready()) {
                        // Dev: OUTLAND_DEV_ENDGAME=siege (the Green Hand's) or =landing (another gang's win).
                        if(static const char* dev=std::getenv("OUTLAND_DEV_ENDGAME");dev && endgame.phase()==game::mafia::EndPhase::None)
                            endgame.gang_won(std::string(dev)=="siege" ? 0 : 2,match_time-(std::string(dev)=="siege" ? 0 : game::mafia::Endgame::landing_delay),br_bots);
                        if(island_ruled && player_gang()>=0 && endgame.phase()==game::mafia::EndPhase::None) {
                            endgame.gang_won(player_gang(),match_time,br_bots);
                            if(endgame.phase()==game::mafia::EndPhase::Siege) show("THE GREEN HAND MARCH ON THE REGISTARO - take the parliament",12);
                        }
                        const auto before=endgame.phase();
                        if(const auto said=endgame.update(feet,player_health.alive(),match_time,br_bots);!said.empty()) {
                            show(said,14);gun_audio.kill_confirm();
                        }
                        const auto now_phase=endgame.phase();
                        if(before==game::mafia::EndPhase::Siege && now_phase!=game::mafia::EndPhase::Siege) {
                            career.orders_done(game::career::JobKind::Siege,25000,20);
                            banner_key.clear();
                        }
                        if(before==game::mafia::EndPhase::Occupied && now_phase==game::mafia::EndPhase::Free) {
                            const int pay=endgame.take_pay();
                            if(career.state().side==game::career::Side::Civilian) {loot_session.economy().money+=pay;loot_session.changed();}
                            else career.orders_done(game::career::JobKind::Liberate,pay,30);
                        }
                        career.set_occupied(now_phase==game::mafia::EndPhase::Occupied);
                        if(now_phase==game::mafia::EndPhase::Siege && career.in_gang(0))
                            career.orders(game::career::JobKind::Siege,endgame.hall(),
                                          "Take Registaro de Verda: the parliament's guard holds the steps - put them down and walk into the hall");
                        if(now_phase==game::mafia::EndPhase::Occupied)
                            career.orders(game::career::JobKind::Liberate,endgame.objective(feet),
                                          TextFormat("Russian troops hold %d of %d towns - clear the garrison in %s",endgame.garrisons_left(),
                                                     static_cast<int>(endgame.garrisons().size()),endgame.objective_town(feet).c_str()));
                        endgame_save_wait-=dt;
                        if(endgame_save_wait<=0 && !endgame_path.empty() && game::rules_for(game_mode).civilian_life) {
                            endgame_save_wait=5;
                            if(const auto text=endgame.serialise();text!=endgame_saved && SaveFileText(endgame_path.c_str(),const_cast<char*>(text.c_str()))) endgame_saved=text;
                        }
                    }
                    gang_news_time=std::max(0.0F,gang_news_time-dt);
                    territory_save_wait-=dt;
                    if(territory_save_wait<=0 && !territory_path.empty()) {
                        territory_save_wait=10;   // (the holds drift all the time: not every moment is worth a write)
                        if(const auto text=territory.serialise();text!=territory_saved && SaveFileText(territory_path.c_str(),const_cast<char*>(text.c_str()))) territory_saved=text;
                    }
                    // An officer's first drop-off: the warden shows them round before the guards take the prisoners.
                    if(prison_tour.line<0 && !career.state().prison_toured && career.custody()>0 && work.driving_police &&
                       std::hypot(feet.x-prison_intake.x,feet.z-prison_intake.z)<200) {
                        prison_tour.line=0;prison_tour.t=0;
                        tour_shot(0,prison_tour.eye,prison_tour.look);
                        prison_tour.eye=camera.position;prison_tour.look=camera.target;   // swing over from where the player looks
                    }
                    if(prison_tour.line>=0) {
                        prison_tour.t+=dt;
                        input_system.cancel_controls();
                        if(prison_tour.t>7.5F || (prison_tour.t>1 && (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))) {
                            prison_tour.t=0;
                            if(++prison_tour.line>=static_cast<int>(tour_lines.size())) {prison_tour.line=-1;career.prison_toured();}
                        }
                    }
                    // Prisoners in the back: booked in at the prison's gate from a police car.
                    if(const int held=career.custody();held>0 && prison_tour.line<0 && work.driving_police && std::hypot(feet.x-prison_intake.x,feet.z-prison_intake.z)<25 && career.deliver()>0) {
                        interaction_message=career.message();interaction_remaining=4;gun_audio.kill_confirm();
                        stats.arrests(held);
                        // Into the yard with the rest.
                        for(int k=0;k<held;++k)
                            if(const int id=prison_yard.admit(true,prison_body);id>=0) {
                                for(const auto& p:prison_yard.people()) if(p.bot==id) prison_spawn(p);
                                jail_terms.book(id,-1,island_life.clock().minutes,true);   // a week inside, with his own
                            }
                    }
                    // The prison's people go about their day. The island's people booked in do their week:
                    // they join a gang inside, or get shanked and go to the hospital (and out from there).
                    for(const auto& e:jail_terms.update(island_life.clock().minutes)) {
                        const auto& term=e.term;
                        const std::string who=term.resident>=0 ? island_life.residents()[static_cast<std::size_t>(term.resident)].full_name() : std::string();
                        if(e.fate==game::law::JailTerms::Fate::Joined && term.inmate>=0) {
                            if(const int recruit=prison_yard.recruit(term.inmate,prison_body);recruit>=0) {
                                npcs.set_bot_hidden(term.inmate,true);
                                for(const auto& p:prison_yard.people()) if(p.bot==recruit) prison_spawn(p);
                                jail_terms.moved(term.inmate,recruit);
                            }
                            if(!who.empty()) tell("PRISON: "+who+" joined "+gang_name(term.gang)+" inside",6,underworld());
                        } else if(e.fate==game::law::JailTerms::Fate::Shanked) {
                            if(term.inmate>=0) {npcs.set_bot_hidden(term.inmate,true);prison_yard.remove(term.inmate);}
                            if(term.resident>=0) island_life.hospitalise(term.resident,services.has_hospital() ? services.hospital_door() : prison_intake,
                                                                      game::services::EmergencyServices::treatment_minutes);
                            if(!who.empty()) tell("PRISON: "+who+" wouldn't join a gang - shanked in the yard. To the hospital, then out",6,underworld());
                        } else if(e.fate==game::law::JailTerms::Fate::Released) {
                            if(term.inmate>=0) {npcs.set_bot_hidden(term.inmate,true);prison_yard.remove(term.inmate);}
                            if(term.resident>=0) island_life.set_free(term.resident);
                            if(!who.empty()) tell("PRISON: "+who+" did the week and walked out of the gate",6,career.on_duty());
                        }
                    }
                    {
                        const Vector3 me{player.position.x,player.position.y-1,player.position.z};
                        prison_yard.set_player(me,prison_until>=0 && !in_shu && inside_prison(me));
                    }
                    prison_clock=island_life.empty() ? 12.0F : island_life.clock().hour();
                    prison_yard.update(dt,prison_clock);
                    // La Verda Basballigo: the games, as the island clock runs.
                    if(game::rules_for(game_mode).civilian_life && !league.fixtures().empty()) {
                        using namespace game::sports;
                        const double now=island_life.clock().minutes;
                        const auto nick=[](int team){return std::string(teams[static_cast<std::size_t>(team)].nick);};
                        // The town turns out: ahead of each game its fans set off for the park - the
                        // home crowd from town, the visitors' followers across the island (by car if
                        // they have one) - and go home after it.
                        if(!island_life.empty())
                            for(int i=0;i<static_cast<int>(league.fixtures().size());++i) {
                                if(game_fans.count(i)) continue;
                                const double pitch=league.first_pitch_at(i);
                                if(now<pitch-League::pregame-90 || now>pitch+60) continue;
                                const auto& g=league.fixtures()[static_cast<std::size_t>(i)];
                                const int venue=island_life.ballpark(g.home);
                                auto& fans=game_fans[i];
                                if(venue<0) continue;
                                const auto& island=island_life.island();
                                const auto town_of=[&](int team) {
                                    Vector3 c{};
                                    for(const auto& site:world::layout::sites) if(std::string_view(site.id)==teams[static_cast<std::size_t>(team)].site) c=site.center;
                                    int best=-1;float d=1e9F;
                                    for(std::size_t k=0;k<island.settlement_centers.size();++k) {
                                        const float e=std::hypot(island.settlement_centers[k].x-c.x,island.settlement_centers[k].z-c.z);
                                        if(e<d) {d=e;best=static_cast<int>(k);}
                                    }
                                    return best;
                                };
                                const double until=pitch+league.linescore(i).length+League::postgame*.5;
                                const int seats=world::ballpark::rows*world::ballpark::seats_per_row;
                                for(const bool home_side:{true,false}) {
                                    const int town=town_of(home_side ? g.home : g.away);
                                    std::vector<std::pair<std::uint64_t,int>> order;
                                    int people=0;
                                    for(const auto& r:island.residents) {
                                        if(r.settlement!=town || !r.alive || r.occupation==game::life::Occupation::PoliceOfficer ||
                                           r.occupation==game::life::Occupation::Doctor) continue;
                                        ++people;
                                        // The travelling fans are the ones with a car first.
                                        const std::uint64_t h=(static_cast<std::uint64_t>(r.id)*0x9e3779b97f4a7c15ULL)^(static_cast<std::uint64_t>(i+league.season()*31)*0xc2b2ae3d27d4eb4fULL);
                                        order.push_back({(home_side || r.car<0 ? h|(1ULL<<63) : h&~(1ULL<<63)),r.id});
                                    }
                                    std::sort(order.begin(),order.end());
                                    const int want=home_side ? std::min(70,std::max(8,people*3/10))
                                                             : std::min(40,static_cast<int>(static_cast<float>(std::min(70,std::max(8,people*3/10)))*league.travelling(i)));
                                    int taken=0;
                                    for(const auto& [h,id]:order) {
                                        if(taken>=want) break;
                                        const double stagger=static_cast<double>(h%40);
                                        const double leave=home_side ? pitch-League::pregame+stagger : pitch-League::pregame-60+stagger;
                                        if(!island_life.attend(id,venue,leave,until+static_cast<double>((h>>8)%20))) continue;
                                        fans.push_back({id,home_side,(taken*37+i*11)%seats});
                                        ++taken;
                                    }
                                }
                                TraceLog(LOG_INFO,"OUTLAND ballgame %d: %zu fans on their way to the %s park",i,fans.size(),teams[static_cast<std::size_t>(g.home)].nick);
                            }
                        for(const auto& e:league.update(now)) {
                            if(e.kind==EventKind::NewSeason) {show(TextFormat("BASBALLIGO: season %d begins - five clubs, one cup",league.season()),6,true);game_fans.clear();continue;}
                            if(e.fixture<0 || e.fixture>=static_cast<int>(league.fixtures().size())) continue;
                            const auto& g=league.fixtures()[static_cast<std::size_t>(e.fixture)];
                            const auto& site=parks[static_cast<std::size_t>(g.home)];
                            const bool here=site.team>=0 && std::hypot(feet.x-site.origin.x,feet.z-site.origin.z)<320;
                            const auto score=league.live_fixture(e.fixture,now);
                            switch(e.kind) {
                                case EventKind::GameOn: {
                                    int seated=0;
                                    for(const auto& fan:game_fans[e.fixture])
                                        seated+=island_life.in_the_stands(island_life.residents()[static_cast<std::size_t>(fan.resident)]);
                                    TraceLog(LOG_INFO,"OUTLAND ballgame %d: first pitch, %d of %zu fans in their seats",e.fixture,seated,game_fans[e.fixture].size());
                                }
                                    show((g.final ? "THE FINAL: " : "PLAY BALL: ")+nick(g.away)+" at "+nick(g.home),6,true);
                                    break;
                                case EventKind::Run:
#ifdef OUTLAND_ROKA
                                    if(g.home==4 && e.team==4) roka_scored=match_time;
#endif
                                    (e.team==g.home ? park_cheer_home : park_cheer_away)[static_cast<std::size_t>(g.home)]=match_time+5;
                                    if(here) {
                                        // Who did it, and how.
                                        std::string how=nick(e.team)+" score!";
                                        if(score.play>=0) {
                                            const auto line=league.linescore(e.fixture);
                                            const auto& pl=line.plays[static_cast<std::size_t>(score.play)];
                                            how=league.roster(pl.home ? g.home : g.away).lineup[static_cast<std::size_t>(pl.batter)].name+" "+outcome_name(pl.outcome)+"!";
                                        }
                                        interaction_message=TextFormat("%s  %s %d - %d %s",how.c_str(),nick(g.home).c_str(),score.home_runs,score.away_runs,nick(g.away).c_str());interaction_remaining=4;
                                    }
                                    break;
                                case EventKind::GameOver:
                                    show(TextFormat("FINAL: %s %d, %s %d",nick(g.home).c_str(),score.home_runs,nick(g.away).c_str(),score.away_runs),7,true);
                                    break;
                                case EventKind::Fight:
                                    park_fight_until[static_cast<std::size_t>(g.home)]=match_time+45;
                                    if(here) {interaction_message="A fight breaks out between the "+nick(g.home)+" and "+nick(g.away)+" fans!";interaction_remaining=5;}
                                    else tell("BRAWL in the stands at the "+nick(g.home)+" ballpark: "+nick(g.home)+" and "+nick(g.away)+" fans",6,career.on_duty());
                                    break;
                                case EventKind::Champion:
                                    show("ĈAMPIONOJ! The "+std::string(teams[static_cast<std::size_t>(e.team)].name)+" win the Basballigo!",9,true);
                                    break;
                                case EventKind::Riot:
                                    tell("RIOT at the "+nick(g.home)+" ballpark: the "+nick(e.team)+" fans won't take it - police on the way",9,career.on_duty());
                                    riot_team=e.team;
                                    if(site.team>=0 && services.active()) services.respond(site.to_world(world::ballpark::gate),3,match_time+game::sports::League::riot_minutes*60.0/30.0,vehicles);
                                    break;
                                default: break;
                            }
                        }
                        // A riot: while one burns and the player is close, the angriest fans go for anyone
                        // near (hostile, in their club's shirts). They go home when it's over.
                        int burning=-1;
                        for(int p=0;p<5;++p) if(parks[static_cast<std::size_t>(p)].team>=0 && league.rioting(p,now)) burning=p;
                        if(burning>=0 && riot_park<0) {
                            const auto& site=parks[static_cast<std::size_t>(burning)];
                            if(std::hypot(feet.x-site.origin.x,feet.z-site.origin.z)<260) {
                                riot_park=burning;
                                const auto& fin=league.fixtures().back();
                                if(riot_team!=fin.home && riot_team!=fin.away) riot_team=league.champion(now)==fin.home ? fin.away : fin.home;
                                for(int k=0;k<12;++k) {
                                    characters::ResidentSpawn spawn;
                                    spawn.resident=rioter_base+k;
                                    spawn.character_id=outfit_body;
                                    spawn.pool=characters::CharacterPool::Hostile;
                                    const float a=static_cast<float>(k)*.9F;
                                    Vector3 local{std::cos(a)*(10.0F+static_cast<float>(k%4)*4),0,-58.0F+std::sin(a)*8};
                                    spawn.position=site.to_world(local);
                                    spawn.anchor=spawn.position;spawn.anchor_radius=14;
                                    spawn.yaw_degrees=site.yaw+static_cast<float>(k*40);
                                    npcs.spawn_resident(spawn);
                                    rioters.push_back(spawn.resident);
                                }
                                interaction_message="A riot! The "+nick(riot_team)+" fans are tearing the place up";interaction_remaining=5;
                            }
                        }
                        if(riot_park>=0 && (!league.rioting(riot_park,now) ||
                           std::hypot(feet.x-parks[static_cast<std::size_t>(riot_park)].origin.x,feet.z-parks[static_cast<std::size_t>(riot_park)].origin.z)>420)) {
                            for(const int id:rioters) npcs.despawn_resident(id);
                            rioters.clear();riot_park=-1;
                        }
                        // The clubs' buses: each in its colours; on a game day the visitors' bus is parked at
                        // the home team's park (moved while nobody's watching either end).
                        if((league_bus_sync-=dt)<=0) {
                            league_bus_sync=2;
                            for(const auto& v:vehicles.vehicles()) {
                                const auto at=v.id.find("vehicle_spawn_bus_team_");
                                if(at==std::string::npos) continue;
                                const int team=v.id.back()-'0';
                                if(team<0 || team>=team_count) continue;
                                auto* bus=vehicles.asset(verda_region,v.id);
                                if(!bus || bus->vehicle.destroyed) continue;
                                const std::size_t paint=game::autos::team_paints+static_cast<std::size_t>(team);
                                if(!bus->vehicle.painted || bus->vehicle.mods[0]!=static_cast<int>(paint)) {
                                    bus->vehicle.painted=true;bus->vehicle.mods[0]=static_cast<int>(paint);bus->vehicle.paint=game::autos::paints[paint].color;
                                }
                                if(vehicles.driver() && vehicles.driver()->id==v.id) continue;
                                int host=team;
                                for(int i=0;i<static_cast<int>(league.fixtures().size());++i) {
                                    const auto& g=league.fixtures()[static_cast<std::size_t>(i)];
                                    if(g.away==team && league.live_fixture(i,now).phase!=Phase::Quiet) host=g.home;
                                }
                                const auto& site=parks[static_cast<std::size_t>(host)];
                                if(site.team<0) continue;
                                const Vector3 bay=site.to_world(host==team ? world::ballpark::home_bus : world::ballpark::away_bus);
                                if(std::hypot(v.position.x-bay.x,v.position.z-bay.z)<8) continue;
                                if(std::hypot(feet.x-bay.x,feet.z-bay.z)<160 || std::hypot(feet.x-v.position.x,feet.z-v.position.z)<160) continue;
                                vehicles.place(verda_region,v.id,bay,site.yaw);
                            }
                        }
                    }
                    for(const auto& p:prison_yard.people())
                        npcs.set_bot(p.bot,prison_yard.world(p),prison_yard.world_yaw(p),100,prison_yard.state(p));
                    if(const int pay=career.take_pay();pay>0) {loot_session.economy().money+=pay;loot_session.changed();}
                    mafio.set_player_gang(career.state().side==game::career::Side::Gang ? career.state().gang : -1);
                    services.assign_player_car(career.on_duty() ? career.state().patrol_car : std::string());
                    services.set_player_siren(false);   // the player works their own lights (LIGHTS / L)
                    career.tick_message(dt);
                    // The record: the road and the pavement, the time, the wallet.
                    {
                        const Vector3 now{player.position.x,0,player.position.z};
                        if(const auto* car=vehicles.driver()) stats.drove(std::abs(car->speed)*dt,car->speed);
                        else if(stats_placed && !riding_now) {
                            // On foot (faster than a sprint is a ride - the bus, a passenger seat - not a walk).
                            const float step=Vector3Distance(now,stats_feet);
                            if(step<12*dt+.05F) stats.walked(step);
                        }
                        stats_feet=now;stats_placed=true;
                        stats.played(dt);
                        const std::int64_t money=loot_session.economy().money;
                        if(stats_money>=0 && money!=stats_money) stats.money(stats_money,money);
                        stats_money=money;
                    }
                    // Saved whenever it changes (at most once a second).
                    career_save_wait-=dt;
                    if(career_save_wait<=0) {
                        career_save_wait=1;
                        if(const auto text=career.serialise();text!=career_saved && SaveFileText(career_path.c_str(),const_cast<char*>(text.c_str()))) career_saved=text;
                        if(const auto text=trucking.serialise();!trucking_path.empty() && text!=trucking_saved && SaveFileText(trucking_path.c_str(),const_cast<char*>(text.c_str()))) trucking_saved=text;
                        if(const auto text=pizza.serialise();!pizza_path.empty() && text!=pizza_saved && SaveFileText(pizza_path.c_str(),const_cast<char*>(text.c_str()))) pizza_saved=text;
                        if(const auto text=league.serialise();!league_path.empty() && text!=league_saved && SaveFileText(league_path.c_str(),const_cast<char*>(text.c_str()))) league_saved=text;
                    }
                    // The stats change every second (time played): saved every ten, so the browser's
                    // storage isn't syncing all the time.
                    stats_save_wait-=dt;
                    if(stats_save_wait<=0) {
                        stats_save_wait=10;
                        if(const auto text=stats.serialise();!stats_path.empty() && text!=stats_saved && SaveFileText(stats_path.c_str(),const_cast<char*>(text.c_str()))) stats_saved=text;
                        if(const auto text=acquaintances.serialise();!acquaintances_path.empty() && text!=acquaintances_saved && SaveFileText(acquaintances_path.c_str(),const_cast<char*>(text.c_str()))) acquaintances_saved=text;
                    }
                }
                br_bots.sync_bodies(npcs,&character_registry);
                // The cuffed walk behind the officer, unarmed; a suspect with his hands up has dropped his gun.
                for(const auto& e:callouts.escorts()) if(const auto* bot=br_bots.find(e.bot)) {
                    npcs.set_bot(e.bot,bot->position(),bot->yaw(),bot->health(),e.walking ? characters::NpcState::Wander : characters::NpcState::Idle);
                    npcs.set_bot_weapon(e.bot,-1);
                }
                for(const auto& h:mafio.heists()) for(const int id:h.surrendered) if(!callouts.escorting(id)) npcs.set_bot_weapon(id,-1);
                // The tased get back up: a Krimulo nobody cuffed is on his feet again (and armed).
                for(auto t=tased_until.begin();t!=tased_until.end();) {
                    if(match_time<t->second) {npcs.set_bot_weapon(t->first,-1);++t;continue;}
                    if(mafio.active() && mafio.gang_of(t->first)>=0 && !callouts.escorting(t->first) && !mafio.surrendered(t->first)) mafio.hold(t->first,false,br_bots);
                    t=tased_until.erase(t);
                }
                // A routine call's suspect: unarmed unless he's fighting; cuffed, he walks with the officer.
                if(routine.bot()>=0) if(const auto* bot=br_bots.find(routine.bot())) {
                    if(routine.stage()==game::career::RoutineCalls::Stage::Cuffed)
                        npcs.set_bot(routine.bot(),bot->position(),bot->yaw(),bot->health(),routine.walking() ? characters::NpcState::Wander : characters::NpcState::Idle);
                    if(!routine.armed()) npcs.set_bot_weapon(routine.bot(),-1);
                }
                // A street event's people: guns out only while they fight.
                for(const auto& b:br_bots.bots()) if(street.ours(b.id()) && !street.armed(b.id())) npcs.set_bot_weapon(b.id(),-1);
                walking_man.dress(npcs);
                world_draw_stats().bots=world_draw_stats().bots*.9+(GetTime()-bots_t0)*1000*.1;
                hurt_player(br_bots.events().player_damage);
                const Vector3 ear_forward=Vector3Subtract(camera.target,camera.position);
                for(const Vector3 past:br_bots.events().near_misses) gun_audio.near_miss(past,camera.position,ear_forward);
                for(const Vector3 strike:br_bots.events().ricochets) gun_audio.ricochet(strike,camera.position,ear_forward);
                if(br_bots.events().player_damage>0) {hurt_from=br_bots.events().player_damage_from;hurt_directional=true;}
            }
            const bool finished=mode_session.terminal();
            // Riding and falling are out of the gas's reach (the line starts out over the sea).
            const bool in_drop=dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed;
            const Vector3 zone_feet=in_drop ? Vector3{mode_session.center().x,0,mode_session.center().y} : feet;
            if(lan_royale) {
                // Squad revive: the helper keeps at it while close; the downed bleed, or get up.
                if(const auto helping=squad_revive.helping();helping!=game::lan::SquadRevive::nobody) {
                    const auto* who=lan_play.find(helping);
                    const bool still=who && who->known && (who->state.flags&net::StateAlive) && down(*who) &&
                        std::hypot(who->shown.x-feet.x,who->shown.z-feet.z)<=game::lan::SquadRevive::keep_reach &&
                        player_health.alive() && !player_health.downed() && !driving && weapons.events().shots==0;
                    if(!still) squad_revive.stop_helping();
                }
                const bool helped=player_health.downed() && game::lan::SquadRevive::helped_by(lan.slot(),feet,lan_play.remotes(),teammate);
                if(squad_revive.update(dt,player_health,squad_play() && !in_drop,teammates_standing(),helped)) {
                    std::string helper="A TEAMMATE";
                    for(const auto& r:lan_play.remotes()) if(r.known && r.state.reviving==lan.slot() && teammate(r.slot)) {helper=r.name;break;}
                    const std::string line=helper+" PICKED UP "+lan.name_of(lan.slot());
                    br_bots.add_feed(line);if(lan.in_match()) lan.send(net::Msg::Feed,net::Feed{line});
                    interaction_message="BACK ON YOUR FEET";interaction_remaining=2.5F;
                }
                if(player_health.downed() && !was_downed) {
                    // Knocked down: out of any car; the side can pick you up.
                    if(vehicles.driver()) {
                        Vector3 exit{};
                        if(vehicles.exit(verda_region,exit,true)) {player.position=Vector3Add(exit,{0,1,0});player.vertical_velocity=0;vehicle_renderer.reset_camera();}
                    }
                    const std::string line=lan.name_of(lan.slot())+" IS DOWN";
                    br_bots.add_feed(line);if(lan.in_match()) lan.send(net::Msg::Feed,net::Feed{line});
                    haptics.hit_taken(60);
                }
                was_downed=player_health.downed();
                mode_session.set_lan(enemies_alive(),!bots_mirrored,teammates_alive());
            }
            mode_session.update(dt,zone_feet,player_health,br_bots,vehicle_paused);
            if(game_mode==game::GameMode::BattleRoyale && !vehicle_paused && !mode_session.terminal()) {
                // A supply drop for each new circle: announced as it leaves the plane, its loot out
                // where it lands, and the bots nearby making for it.
                const auto zone=mode_session.zone();
                auto news=supply_drops.update(dt,zone.phase,zone.next_center,zone.next_radius);
                // Driving in the match (a challenge counts the kilometres).
                if(const auto* car=vehicles.driver()) {
                    br_drive_metres+=std::abs(car->speed)*dt;
                    if(br_drive_metres>=50) {challenge(game::royale::ChallengeKind::DriveMetres,static_cast<int>(br_drive_metres));br_drive_metres=0;}
                }
                if(dev_supply_pending) {
                    dev_supply_pending=false;
                    news=supply_drops.update(0,game::royale::SupplyDrops::first_phase,{player.position.x+14,player.position.z+10},4);
                }
                if(news.announced) {drop_banner=4.5F;gun_audio.zone_warning();}
                if(news.landed) {
                    const auto& items=game::royale::crate_loot(static_cast<int>(supply_drops.drops().size()-1)+crate_roll);
                    for(std::size_t k=0;k<items.size();++k) {
                        const float a=static_cast<float>(k)*1.05F;
                        const Vector3 spot{news.where.x+std::cos(a)*1.3F,news.where.y,news.where.z+std::sin(a)*1.3F};
                        const auto* def=item_registry.find(items[k].item);
                        const int loaded=def && def->weapon && def->category==game::inventory::ItemCategory::Weapon ? game::combat::definition(*def->weapon).magazine : 0;
                        loot_session.edit_world().drop(item_registry,items[k].item,items[k].quantity,spot,loaded);
                    }
                    br_bots.lure(news.where,4,380);
                }
                const Vector3 at_feet{player.position.x,player.position.y-1,player.position.z};
                if(const int crate=supply_drops.nearest(at_feet,3);crate>=0 && supply_drops.loot(static_cast<std::size_t>(crate))) {
                    interaction_message="SUPPLY DROP - the best on the island, all around you";interaction_remaining=4;
                    challenge(game::royale::ChallengeKind::SupplyDrops,1);
                }
            }
            // Kills the hit confirmation never saw (a bot finished off by the storm after the
            // player's shots, a LAN opponent): into the tally all the same.
            if(game_mode==game::GameMode::BattleRoyale && !br_reported)
                while(br_tally.kills()<br_bots.player_kills()) {
                    const auto medals=br_tally.kill(mode_session.elapsed(),0,player_health.current(),br_tally.kills()==0 && br_bots_started-br_bots.alive_bots()<=1);
                    challenge(game::royale::ChallengeKind::Kills,1);
                    for(const auto& m:medals) {medal_calls.push_back({m.name,m.xp,2.6F});challenge(game::royale::ChallengeKind::Medals,1);}
                }
            // The match over: into the record (once), with what it was worth.
            if(game_mode==game::GameMode::BattleRoyale && mode_session.terminal() && !br_reported && !mode_session.squad_fighting()) {
                br_reported=true;
                const auto& result=mode_session.result();
                const bool won=mode_session.phase()==game::SessionPhase::Won;
                const int place=won ? 1 : std::max(1,result.placement);
                br_report=br_record.add(br_tally,place,std::max(1,result.participants));
                // The day's challenges: how the match ended, and what came in during it.
                if(place<=10) challenge(game::royale::ChallengeKind::TopTens,1);
                if(won) challenge(game::royale::ChallengeKind::Wins,1);
                challenge(game::royale::ChallengeKind::SurviveMinutes,static_cast<int>(mode_session.elapsed()/60));
                // (Each challenge's xp went into the record as it came; the report counts it too.)
                for(const auto& line:br_challenge_lines)
                    if(const auto plus=line.rfind('+');plus!=std::string::npos) br_report.xp+=std::atoi(line.c_str()+plus+1);
                br_report.level_before=br_level_at_start;
                br_report.level_after=br_record.level();
                for(int level=br_report.level_before+1;level<=br_report.level_after;++level)
                    for(const auto* c:game::royale::unlocked_at(level))
                        br_unlock_lines.push_back(std::string("UNLOCKED - ")+game::royale::cosmetic_kind_name(c->kind)+": "+c->name);
                save_royale();
            }
            if(game_mode==game::GameMode::BattleRoyale) {
                br_bots.sync_bodies(npcs,&character_registry);
                // A fallen bot leaves its kit: its gun (loaded), ammo, and sometimes meds or a vest.
                for(const auto& bot:br_bots.bots()) {
                    if(bot.alive() || std::find(bots_looted.begin(),bots_looted.end(),bot.id())!=bots_looted.end()) continue;
                    bots_looted.push_back(bot.id());
                    const Vector3 at=bot.position();
                    const auto spot=[&](int k){const float a=static_cast<float>(k)*2.1F+static_cast<float>(bot.id());return Vector3{at.x+std::cos(a)*.7F,at.y,at.z+std::sin(a)*.7F};};
                    const auto weapon=bot.weapon();
                    const std::uint32_t roll=static_cast<std::uint32_t>(bot.id())*2654435761U;
                    int k=0;
                    for(const auto& item:item_registry.items()) {
                        // Its gun, and the rounds it loads (every shotgun takes the same shells).
                        if(!item.weapon || (*item.weapon!=weapon && !(item.category==game::inventory::ItemCategory::Ammo && *item.weapon==game::combat::ammo_of(weapon)))) continue;
                        if(item.category==game::inventory::ItemCategory::Weapon)
                            loot_session.edit_world().drop(item_registry,item.id,1,spot(k++),game::combat::definition(weapon).magazine);
                        else if(item.category==game::inventory::ItemCategory::Ammo)
                            loot_session.edit_world().drop(item_registry,item.id,std::max(4,game::combat::definition(weapon).magazine*2),spot(k++));
                    }
                    if(roll%2==0) loot_session.edit_world().drop(item_registry,"bandage",1+static_cast<int>(roll%3),spot(k++));
                    if(roll%5==1) loot_session.edit_world().drop(item_registry,roll%3==0 ? "vest_heavy" : "vest_light",1,spot(k++));
                    if(roll%4==3) loot_session.edit_world().drop(item_registry,"frag_grenade",1,spot(k++));
                }
            }
            if(!finished && mode_session.terminal()) {
                shop_open=inventory_open=false;play_ui.opened();input_system.cancel_controls();
                vehicle_audio.stop();radio_audio.stop();
            }
            if(lan_match && lan.in_match()) {
                // Out of the match: tell the others (and who did it).
                if(!player_health.alive() && !lan_death_sent) {lan_death_sent=true;lan.send(net::Msg::Died,net::Died{lan_last_attacker});}
                // Where this player is, 20 times a second.
                lan_state_wait-=dt;
                lan_fired=lan_fired || weapons.events().shots>0;
                if(lan_state_wait<=0) {
                    lan_state_wait=1.0F/game::lan::LanPlay::state_rate;
                    net::PlayerState state;
                    state.time=static_cast<float>(match_time);
                    state.feet=feet;state.yaw=player.yaw;state.pitch=player.pitch;
                    state.velocity=dt>0 ? Vector3Scale(Vector3Subtract(feet,last_player_feet),1.0F/dt) : Vector3{};
                    state.health=player_health.current();
                    state.weapon=static_cast<std::uint8_t>(weapons.selected());
                    if(player_health.alive()) state.flags|=net::StateAlive;
                    if(player_health.downed()) {
                        state.status|=net::StatusDowned;
                        state.revive=static_cast<std::uint8_t>(std::clamp(squad_revive.progress(),0.0F,1.0F)*255);
                    }
                    state.reviving=squad_revive.helping();
                    if(lan_fired) state.flags|=net::StateFiring;
                    if(controls.aim) state.flags|=net::StateAiming;
                    if(player.grounded) state.flags|=net::StateGrounded;
                    if(in_drop) {
                        state.flags|=net::StateDropping;
                        state.dive=static_cast<std::uint8_t>(skydiver.stage());
                        if(skydiver.stage()==game::aircraft::DiveStage::Canopy) state.flags|=net::StateCanopy;
                    }
                    if(const auto* car=vehicles.driver()) {
                        const int index=vehicles.find(car->id);
                        if(index>=0) {
                            state.flags|=net::StateDriving;state.vehicle=static_cast<std::int16_t>(index);
                            state.car=car->position;state.car_yaw=car->yaw;state.car_speed=car->speed;
                        }
                    }
                    lan.send(net::Msg::State,state);
                    lan_fired=false;
                }
                // The host: every bot and moving car, 10 times a second, for the others to mirror.
                if(lan_royale && lan.hosting()) {
                    lan_snapshot_wait-=dt;
                    if(lan_snapshot_wait<=0) {
                        lan_snapshot_wait=1.0F/game::lan::LanPlay::snapshot_rate;
                        lan.send(net::Msg::BotSnapshot,lan_play.snapshot(br_bots,vehicles,static_cast<float>(match_time)));
                    }
                }
            }
            last_player_feet=feet;
            // Everyone else's gunfire, heard where it happened (bots, police): the bus says how far
            // it carries, which also tells pistol from rifle from sniper.
            for(const auto& heard:sound_bus.events()) {
                if(heard.serial<=gunfire_heard || heard.source==0) continue;
                // Someone running close by: a step every stride (the bus hears them every frame).
                if(heard.kind==game::sound::SoundKind::Footstep) {
                    auto& last=footstep_heard[heard.source];
                    if(match_time-last>=.31) {last=match_time;gun_audio.footstep(heard.position,camera.position,Vector3Subtract(camera.target,camera.position));}
                    continue;
                }
                if(heard.kind!=game::sound::SoundKind::Gunshot) continue;
                const float r=heard.radius;
                const auto weapon=r>=400 ? game::combat::WeaponId::Sniper : r>=290 ? game::combat::WeaponId::Rifle :
                    r>=250 ? game::combat::WeaponId::Shotgun : r>=190 ? game::combat::WeaponId::Smg : game::combat::WeaponId::Pistol;
                gun_audio.world_shot(weapon,heard.position,camera.position,Vector3Subtract(camera.target,camera.position));
            }
            gunfire_heard=sound_bus.latest();
            gun_audio.update(vehicle_paused ? 0.0F : dt);
            haptics.update(dt);
            // The nearest siren on the island, placed like a shot.
            {
                // The police wail and the ambulances' two-tone, each from its nearest.
                float loudest[2]{},pan[2]{};
                const auto hear=[&](Vector3 at,int kind) {
                    const auto mix=audio::mix_shot(at,camera.position,Vector3Subtract(camera.target,camera.position),520,1.8F);
                    if(mix.audible && mix.volume>loudest[kind]) {loudest[kind]=mix.volume;pan[kind]=mix.pan;}
                };
                if(!vehicle_paused) for(const auto& unit:services.units()) {
                    if(!unit.siren) continue;
                    const int v=vehicles.find(unit.vehicle);
                    if(v<0) continue;
                    hear(vehicles.vehicles()[static_cast<std::size_t>(v)].position,unit.kind==game::services::UnitKind::Ambulance ? 1 : 0);
                }
                // The player's own car, lights on: its siren too (loudest at the wheel).
                if(const int lit=lights_car.empty() || vehicle_paused ? -1 : vehicles.find(lights_car);lit>=0) {
                    const auto* a=vehicles.asset(verda_region,lights_car);
                    hear(vehicles.vehicles()[static_cast<std::size_t>(lit)].position,a && a->vehicle.definition=="ambulance" ? 1 : 0);
                }
                gun_audio.siren(loudest[0]*.8F,pan[0]);
                gun_audio.two_tone(loudest[1]*.8F,pan[1]);
            }
            // The drop: rotor thump near the helicopters (loud aboard), wind rising with the fall.
            {
                float rotor=0,wind=0,pitch=1;
                if(game_mode==game::GameMode::BattleRoyale && dropping && !vehicle_paused && !pause_menu.is_open()) {
                    using game::aircraft::DiveStage;
                    if(drop_flying) {
                        float nearest=1e9F;
                        for(const auto& path:drop_fleet)
                            nearest=std::min(nearest,Vector3Distance(camera.position,game::aircraft::helicopter_position(path,drop_clock)));
                        rotor=skydiver.stage()==DiveStage::Aboard ? .75F : std::clamp(.8F/(1+nearest/45),0.0F,.8F);
                    }
                    if(skydiver.stage()==DiveStage::Freefall) {
                        const float speed=Vector3Length(skydiver.velocity());
                        wind=std::clamp(speed/60,0.0F,1.0F)*.85F;pitch=.8F+speed/140;
                    } else if(skydiver.stage()==DiveStage::Canopy) {wind=.16F;pitch=.75F;}
                }
                gun_audio.drop_loops(rotor,wind,pitch);
            }
            // Warnings you hear: a pulse each second outside the zone, your heart when badly hurt.
            const float sound_dt=vehicle_paused ? 0.0F : dt;
            hurt_sound_wait-=sound_dt;zone_sound_wait-=sound_dt;heart_sound_wait-=sound_dt;
            if(game_mode==game::GameMode::BattleRoyale && player_health.alive() && !mode_session.terminal() &&
               !(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed) &&
               mode_session.distance(feet)>mode_session.radius() && zone_sound_wait<=0) {gun_audio.zone_warning();zone_sound_wait=1;}
            const float health_share=player_health.current()/std::max(1.0F,player_health.maximum());
            if(player_health.alive() && health_share<.35F && heart_sound_wait<=0 && !mode_session.terminal()) {
                gun_audio.heartbeat(1.2F-health_share*2);heart_sound_wait=.75F+health_share*1.2F;
            }
            // Whatever hurt the player this step - shots, bites, blasts, crashes, the zone - shows.
            const float drop=health_seen-player_health.current();
            if(drop>.01F && player_health.alive()) combat_feedback.hurt(drop,hurt_from,hurt_directional);
            health_seen=player_health.current();hurt_directional=false;
            combat_feedback.update(vehicle_paused ? 0.0F : dt);
        }
        {
            // Gait follows real ground speed (walk 6 m/s is a jog, sprint 10 m/s a run); firing a
            // gun keeps the legs moving rather than switching to a melee "attack" pose.
            const float ground_speed=dt>0 ? std::hypot(player.position.x-position_before_move.x,player.position.z-position_before_move.z)/dt : 0.0F;
            const auto locomotion=!player.grounded ? characters::AnimationAction::Idle :
                ground_speed>3.2F ? characters::AnimationAction::Run :
                ground_speed>.15F ? characters::AnimationAction::Walk : characters::AnimationAction::Idle;
            character_renderer.update_player(!player_health.alive() ? characters::AnimationAction::Death : locomotion,dt,
                player.grounded ? ground_speed : -1.0F);
        }

