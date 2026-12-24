// Renderer::run(), part 31_draw_world: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ----------------------------------------------------
        // VERDA TERRAIN
        // ----------------------------------------------------

        const ViewFrustum view(camera,static_cast<float>(screen_width)/std::max(1,screen_height));
        terrain_world.update(camera.position);
        terrain_world.draw(&view);
        if(perf.enabled()) perf.mark(FrameStage::Terrain,GetTime());

        // ----------------------------------------------------
        // VERDA FOLIAGE
        // ----------------------------------------------------

        foliage_system.draw(
            camera.position, verda_region, &view
        );
        if(perf.enabled()) perf.mark(FrameStage::Foliage,GetTime());


        // ----------------------------------------------------
        // TRAINING ARENA
        //
        // Temporary flat development pad.
        // This stays while player, targets and structures
        // are converted to terrain-aware placement.
        // ----------------------------------------------------

        /*
         * The procedural terrain is now the ground.
         *
         * The old 100 x 100 development plane and
         * debug grid have been retired.
         */

        // First region of Verda.
        double sub_t0=GetTime();
        // Houses, street trees and roads come from static meshes, except while the Creator is
        // moving them about.
        if(creator_active) {verda_region.draw(camera.position,&view);static_world.invalidate();}
        else static_world.draw(verda_region,camera.position,&view,draw_reach,dropping ? std::clamp((camera_height-60)*.006F,0.0F,3.0F) : 0.0F);
        double sub_t1=GetTime();

        draw_model_backed_world_assets(verda_region, camera.position, character_registry, view, draw_reach
#ifdef OUTLAND_STELA
            , game_mode==game::GameMode::Explore && !lan_match && !controls.aim && camera.fovy>=48
#endif
        );
        double sub_t2=GetTime();
        // Draw in the same yaw, suspension pitch, roll and tyre lift as the vehicle body.
        const auto draw_driver=[&](const world::WorldAsset& asset,const game::vehicles::VehicleDefinition& type,
                                   const std::string& id,const characters::AnimationController* anim,
                                   characters::BodyPose body,bool hat=false) {
            const float scale=asset.size.x/type.width;
            const auto cab=game::vehicles::cabin(type);
            const int index=vehicles.find(asset.id);
            rlPushMatrix();
            rlTranslatef(asset.position.x,asset.position.y,asset.position.z);
            rlRotatef(asset.rotation_y,0,1,0);
            if(index>=0) {
                const auto& state=vehicles.vehicles()[static_cast<std::size_t>(index)];
                rlRotatef(-state.pitch,1,0,0);
                rlRotatef(state.roll,0,0,1);
#ifdef OUTLAND_WATERFRONT
                if(type.rowed() && !anim && std::abs(state.speed)>.1F) {
                    body.rowing=true;
                    const auto phase=game::waterfront::stroke(state.speed,static_cast<float>(GetTime()));
                    body.reach=phase.reach;body.dip=phase.dip;
                }
#endif
            }
            rlTranslatef(0,(asset.vehicle.wheel-1)*type.wheel_radius*scale,0);
            Vector2 limits{cab.floor*scale+.015F,cab.roof*scale-(hat ? .17F : .035F)};
#ifdef OUTLAND_WATERFRONT
            if(type.rowed()) limits={}; // No cabin roof above the thwart.
#endif
            const Vector3 origin{type.seat.x*scale,type.seat.y*scale-.82F,type.seat.z*scale};
#ifdef OUTLAND_STREETSCAPE
            const float entering=static_cast<float>(GetTime()-entered_at);
            if(!anim && boarding_id==asset.id && !type.boat() && !type.two_wheeled() &&
               type.height<2.4F && entering>=0 && entering<.72F) {
                const auto pose=game::streetscape::board(origin,asset.size.x,entering);
                body.seated=pose.sit>.35F;
                body.play=characters::BodyPlay::EnterCar;
                body.play_phase=pose.sit;
                character_renderer.draw_player(pose.feet,pose.turn,body,pose.sit>.95F ? limits : Vector2{});
                rlPopMatrix();
                return;
            }
#endif
            body.seated=true;
            if(anim) {
                characters::HeldGun crown;
                character_renderer.draw(id,origin,0,1,anim,body,hat ? &crown : nullptr,limits);
                if(hat && crown.hat) draw_cowboy_hat(crown);
            } else character_renderer.draw_player(origin,0,body,limits);
            rlPopMatrix();
        };
        // Bus drivers at the wheel, drawn before the buses so their tinted glass lies over them.
        if(bus_line.running()) for(std::size_t i=0;i<bus_line.buses().size() && i<bus_drivers.size();++i) {
            const auto& bus=bus_line.buses()[i];
            if(!bus.running || bus.driver.empty() || Vector3DistanceSqr(bus.position,camera.position)>120*120) continue;
            const auto* asset=vehicles.asset(verda_region,bus.vehicle);
            const auto* type=asset ? vehicles.definition(*asset) : nullptr;
            if(!asset || !type) continue;
            draw_driver(*asset,*type,bus.driver,&bus_drivers[i],{});
        }
        // La Ringo: the bartenders, the cooks, the waitresses and the diners (game::life::Roadhouse).
        if(!island_life.empty() && game_mode==game::GameMode::Explore) {
            const auto& rests=world::highways::rest_areas();
            if(roadhouses.size()!=rests.size()) {roadhouses.assign(rests.size(),{});roadhouse_open.assign(rests.size(),false);roadhouse_gaits.assign(rests.size(),{});}
            roadhouse_sit_pose.advance(characters::AnimationAction::Idle,dt,0);
            const float hour=island_life.clock().hour();
            for(std::size_t r=0;r<rests.size();++r) {
                const auto& rest=rests[r];
                const float far=Vector3DistanceSqr({rest.building.x,camera.position.y,rest.building.z},camera.position);
                if(far>260*260) {roadhouse_open[r]=false;continue;}   // (out of sight: it starts afresh when you come back)
                auto& house=roadhouses[r];
                if(!roadhouse_open[r]) {house.start(1301U+static_cast<std::uint32_t>(island_life.clock().day())*31U+static_cast<std::uint32_t>(r)*7919U,hour);roadhouse_open[r]=true;roadhouse_gaits[r].clear();}
                house.update(vehicle_paused ? 0.0F : dt,hour);
                if(far>140*140) continue;
                const float a=rest.building_yaw*DEG2RAD,ca=std::cos(a),sa=std::sin(a);
                const float base=world::terrain::TerrainHeight::sample(rest.building.x,rest.building.z);
                const auto world_at=[&](Vector3 l){return Vector3{rest.building.x+l.x*ca+l.z*sa,base+l.y,rest.building.z-l.x*sa+l.z*ca};};
                const auto& actors=house.actors();
                auto& gaits=roadhouse_gaits[r];
                if(gaits.size()<actors.size()) gaits.resize(actors.size()+8);
                const auto plate=[&](Vector3 at,float eaten){
                    DrawCylinder(at,.15F,.15F,.02F,12,Color{240,238,230,255});
                    if(eaten<1) DrawCylinder({at.x,at.y+.02F,at.z},.1F*(1-eaten*.8F),.09F*(1-eaten*.8F),.04F,8,Color{150,92,52,255});
                };
                for(std::size_t k=0;k<actors.size();++k) {
                    const auto& p=actors[k];
                    const Vector3 at=world_at(p.at);
                    if(Vector3DistanceSqr(at,camera.position)>90*90 || !view.sphere(Vector3Add(at,{0,1,0}),1.3F)) continue;
                    const auto* who=character_registry.choose(characters::CharacterPool::Civilian,p.seed*2654435761ULL+(static_cast<std::uint64_t>(p.role)<<40));
                    if(!who) continue;
                    const float yaw=rest.building_yaw+p.yaw;
                    characters::BodyPose pose;
                    if(p.motion==game::life::RoadhouseMotion::Sit) {
                        pose.seated=true;pose.lap=true;
                        character_renderer.draw(who->id,{at.x,at.y+.1F-.92F,at.z},yaw,1,&roadhouse_sit_pose,pose);
                    } else {
                        const bool walking=p.motion==game::life::RoadhouseMotion::Walk;
                        gaits[k].advance(walking ? characters::AnimationAction::Walk : characters::AnimationAction::Idle,dt,walking ? p.speed : 0.0F);
                        character_renderer.draw(who->id,at,yaw,1,&gaits[k],pose);
                    }
                    if(p.carrying) plate(world_at({p.at.x+std::sin(p.yaw*DEG2RAD)*.4F,1.35F,p.at.z+std::cos(p.yaw*DEG2RAD)*.4F}),0);
                    if(p.plate && p.seat>=0) plate(world_at(game::life::Roadhouse::seats()[static_cast<std::size_t>(p.seat)].plate),p.eaten);
                }
                for(int k=0;k<house.pass_plates();++k) plate(world_at(game::life::Roadhouse::pass_plate(k)),0);
            }
        }
#ifdef OUTLAND_COUNTERS
        if(game_mode==game::GameMode::Explore && !island_life.empty()) {
            staff_pose.advance(characters::AnimationAction::Idle,dt,0);
            for(std::size_t i=0;i<staff.size();++i) {
                const auto& w=staff[i];
                if(w.existing || Vector3DistanceSqr(w.feet,camera.position)>80*80 ||
                   !view.sphere(Vector3Add(w.feet,{0,1,0}),1.3F)) continue;
                if(const auto* who=character_registry.choose(characters::CharacterPool::Civilian,0xCAFEULL+i*7919ULL))
                    character_renderer.draw(who->id,w.feet,w.yaw,1,&staff_pose,{});
            }
        }
#endif
        // Freŝa: a cashier at the first till of each supermarket, facing the belt.
        if(!fresa_stores.empty() && game_mode==game::GameMode::Explore) {
            fresa_cashier_pose.advance(characters::AnimationAction::Idle,dt,0);
            for(const auto& store:fresa_stores) {
                Vector3 at=store.at(-9.25F,0,-7.4F);
                if(Vector3DistanceSqr(at,camera.position)>80*80 || !view.sphere(Vector3Add(at,{0,1,0}),1.3F)) continue;
                at.y=world::terrain::TerrainHeight::sample(store.origin.x,store.origin.z)+.15F;   // the shop floor
                if(const auto* who=character_registry.choose(characters::CharacterPool::Civilian,0xF2E5AULL+static_cast<std::uint64_t>(store.index)*7919ULL))
                    character_renderer.draw(who->id,at,store.yaw+90,1,&fresa_cashier_pose,{});
            }
        }
        // The people on the buses (seated, two by two down the aisle) and those waiting at the stops.
        if(bus_line.running()) {
            bus_rider_pose.advance(characters::AnimationAction::Idle,dt,0);
            for(const auto& bus:bus_line.buses()) {
                if(!bus.running || Vector3DistanceSqr(bus.position,camera.position)>70*70) continue;
                const auto* asset=vehicles.asset(verda_region,bus.vehicle);
                const auto* type=asset ? vehicles.definition(*asset) : nullptr;
                if(!asset || !type) continue;
                const float scale=asset->size.x/type->width;
                characters::BodyPose sitting;sitting.seated=true;sitting.lap=true;
                for(std::size_t k=0;k<bus.riders.size() && k<20;++k) {
                    if(bus.riders[k].character.empty()) continue;
                    const int row=static_cast<int>(k/2);
                    const Vector3 local{k%2 ? -.62F : .62F,type->seat.y,type->seat.z-1.6F-static_cast<float>(row)*.95F};
                    const auto seat=game::vehicles::VehicleSystem::world_point(local,asset->position,asset->rotation_y,scale);
                    character_renderer.draw(bus.riders[k].character,{seat.x,seat.y+.1F-.92F,seat.z},asset->rotation_y,1,&bus_rider_pose,sitting);
                }
            }
            for(const auto& stop:bus_line.stops()) {
                if(stop.crowd.empty() || Vector3DistanceSqr(stop.shelter,camera.position)>70*70) continue;
                Vector3 to_road=Vector3Subtract(stop.kerb,stop.shelter);to_road.y=0;
                const float length=Vector3Length(to_road);
                to_road=length>.1F ? Vector3Scale(to_road,1/length) : Vector3{0,0,1};
                const Vector3 along{-to_road.z,0,to_road.x};
                const float facing=std::atan2(to_road.x,to_road.z)*RAD2DEG;
                for(std::size_t k=0;k<stop.crowd.size() && k<8;++k) {
                    const float side=(static_cast<float>(k)-3.5F)*.9F;
                    Vector3 at=Vector3Add(Vector3Add(stop.shelter,Vector3Scale(to_road,1.6F+.3F*static_cast<float>(k%2))),Vector3Scale(along,side));
                    at.y=world::terrain::TerrainHeight::sample(at.x,at.z);
                    at.y=std::max(at.y,world::physics::WorldCollision::ground_height({at.x,at.y+1.5F,at.z},at.y+1.5F,verda_region));
                    character_renderer.draw(stop.crowd[k],at,facing+static_cast<float>((k*37)%30)-15,1,&bus_rider_pose,characters::BodyPose{});
                }
            }
        }
        // La Levita's passengers: who waits on the platforms near the camera, and who rides the trains
        // passing (island life's riders, and the city's other passengers - more on a platform the
        // longer since the last train, none just after one has taken them).
        if(verda_region.coastal_layout() && !island_life.empty() && std::abs(camera.position.x)<520 && camera.position.z<460 && camera.position.z>-460) {
            namespace north=world::north;namespace lv=game::transit::levita;
            train_rider_pose.advance(characters::AnimationAction::Idle,dt,0);
            const auto& people=island_life.residents();
            const auto riders=island_life.train_riders();
            const double now=GetTime();
            const float street=levita_street();
            const auto face=[&](std::uint64_t h)->const std::string& {return people[static_cast<std::size_t>(h%people.size())].character_id;};
            const auto hash=[](std::uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);};
            // The platforms.
            for(std::size_t i=0;i<north::stations.size();++i) {
                const Vector2 c=north::stations[i].at;
                if(Vector2Distance(c,{camera.position.x,camera.position.z})>90) continue;
                const float s0=north::station_s(i);
                for(int track=0;track<2;++track) {
                    if(lv::train_standing(static_cast<int>(i),track,now)>=0) continue;
                    // Since the last train called, on a fixed 2 s grid: it only moves when a train calls, so
                    // the waiting crowd keeps its places and faces until then (BUG-017: measured back
                    // from the running clock, it flipped between two crowds every few frames).
                    const double called=lv::last_called(static_cast<int>(i),track,now);
                    const double since=now-called;
                    const auto epoch=static_cast<std::uint64_t>(std::max(0.0,called)/2);
                    // Each waiting body keeps its own spot: a resident by who they are, the city's other
                    // passengers by their place in this wait, so one boarding never moves the rest.
                    struct Waiting { std::string id; std::uint64_t spot; };
                    std::vector<Waiting> crowd;
                    for(const auto& rider:riders) if(!rider.aboard && rider.station==static_cast<int>(i) && rider.track==track)
                        crowd.push_back({people[static_cast<std::size_t>(rider.resident)].character_id,hash(0x51ULL+static_cast<std::uint64_t>(rider.resident))});
                    const int extra=std::min(9,static_cast<int>(since/18.0)+static_cast<int>(hash(i*7+track)%3));
                    for(int k=0;k<extra;++k) {
                        const auto seed=hash(epoch*131+i*17+static_cast<std::uint64_t>(track*5+k));
                        crowd.push_back({face(seed),seed});
                    }
                    const float side=track==0 ? -1.0F : 1.0F;
                    Vector2 h{};north::at(s0,&h);
                    const float facing=std::atan2(side*h.y,-side*h.x)*RAD2DEG;   // toward the track
                    for(std::size_t k=0;k<crowd.size() && k<12;++k) {
                        if(crowd[k].id.empty()) continue;
                        const auto spot=hash(crowd[k].spot+i);
                        float along=-16+static_cast<float>(spot%3000)/100.0F;
                        // Clear of the benches (2 m long at -10, 0 and 10 m, reaching to 5.7 m out): a body
                        // stood on one looked sunk into the seat.
                        for(const float bench:{-10.0F,0.0F,10.0F}) if(std::abs(along-bench)<1.4F) along=bench+(along<bench ? -1.4F : 1.4F);
                        const Vector2 p=north::beside(s0+along,side*(5.9F+static_cast<float>((spot>>20)%2)*.5F));
                        character_renderer.draw(crowd[k].id,{p.x,street+north::l_platform,p.y},facing+static_cast<float>((spot>>24)%40)-20,1,&train_rider_pose,characters::BodyPose{});
                    }
                }
            }
            // The trains: standing in the aisle and by the doors, facing about.
            for(int k=0;k<north::train_count;++k) {
                const auto t=north::train(k,now);
                const auto mid=north::car(t,0).at;
                if(Vector2Distance({mid.x,mid.z},{camera.position.x,camera.position.z})>110) continue;
                std::vector<std::string> aboard;
                for(const auto& rider:riders)
                    if(rider.aboard && rider.track==t.track && (rider.resident%2)==(k%2)) aboard.push_back(people[static_cast<std::size_t>(rider.resident)].character_id);
                // The leg it is on: a new load of passengers at each station.
                // (On a fixed 3 s grid, so the load can't flip between two as the clock runs.)
                const double grid=std::floor(now/3)*3;
                int leg=static_cast<int>(grid/3);
                for(double back=grid;back>grid-200 && lv::standing_at(k,back)<0;back-=3) leg=static_cast<int>(back/3);
                // Standing at a station: the load that came aboard there, from when it arrived (not a fresh
                // shuffle every 30 s while it stands).
                if(lv::standing_at(k,now)>=0) {
                    // (The first grid time it stands at: just after it pulls in, the next one.)
                    double arrived=lv::standing_at(k,grid)>=0 ? grid : grid+3;
                    while(arrived>grid-200 && lv::standing_at(k,arrived-3)>=0) arrived-=3;
                    leg=-1-static_cast<int>(arrived/3);
                }
                const auto load=hash(static_cast<std::uint64_t>(k)*7919+static_cast<std::uint64_t>(static_cast<std::int64_t>(leg)));
                const int extra=6+static_cast<int>(load%11);
                for(int j=0;j<extra;++j) aboard.push_back(face(hash(load+static_cast<std::uint64_t>(j)*31)));
                for(std::size_t j=0;j<aboard.size() && j<22;++j) {
                    if(aboard[j].empty() || (train_ride.riding() && train_ride.train()==k && j==0)) continue;
                    const auto car=north::car(t,static_cast<int>(j%2));
                    const float a=car.yaw*DEG2RAD;
                    const float x=(j/2)%2 ? .75F : -.75F,z=-6.0F+static_cast<float>((j/4)%6)*2.3F+static_cast<float>(hash(load+j)%40)/100.0F;
                    const Vector3 at{car.at.x+x*std::cos(a)+z*std::sin(a),street+car.at.y+1.0F,car.at.z-x*std::sin(a)+z*std::cos(a)};
                    if(!view.sphere({at.x,at.y+1,at.z},1.5F)) continue;
                    character_renderer.draw(aboard[j],at,car.yaw+(x>0 ? -90.0F : 90.0F),1,&train_rider_pose,characters::BodyPose{});
                }
            }
        }
        // La Verda Basballigo at its parks: the crowd in the stands (home fans on the first-base side,
        // the visitors' followers across the diamond), both clubs on the field, the ball, a brawl when
        // tempers go, and after the final a riot's fires.
        if(game::rules_for(game_mode).civilian_life && !league.fixtures().empty()) {
            using namespace game::sports;
            namespace BP=world::ballpark;
            const double now=island_life.clock().minutes;
            crowd_pose.advance(characters::AnimationAction::Idle,dt,0);
            cheer_pose.advance(characters::AnimationAction::Walk,dt,.6F);
            brawl_pose.advance(characters::AnimationAction::Attack,dt,0);
            field_pose.advance(characters::AnimationAction::Idle,dt,0);
            run_pose.advance(characters::AnimationAction::Run,dt,7.0F);
            walk_pose.advance(characters::AnimationAction::Walk,dt,1.5F);
            const auto jersey=[&](int team){return team>=0 && team<5 ? outfits.team[static_cast<std::size_t>(team)].id : 0U;};
#ifdef OUTLAND_ROKA
            // Under Roka's floodlights people are drawn once the night has been laid over the scene.
            roka_lit_count=0;
            const bool roka_floods=game::roka::floodlights(sky)>.3F;
#endif
            const auto draw_at_park=[&](int park,const std::string& id,Vector3 feet_at,float yaw,float scale,const characters::AnimationController* anim,const characters::BodyPose& pose) {
#ifdef OUTLAND_ROKA
                if(roka_floods && roka_park.team==park) {
                    if(roka_lit_count==roka_lit.size()) roka_lit.emplace_back();
                    auto& who=roka_lit[roka_lit_count++];
                    who.id=id;who.feet=feet_at;who.yaw=yaw;who.anim=anim;who.pose=pose;
                    return;
                }
#else
                (void)park;
#endif
                character_renderer.draw(id,feet_at,yaw,scale,anim,pose);
            };
            for(int p=0;p<5;++p) {
                const auto& site=parks[static_cast<std::size_t>(p)];
                if(site.team<0 || Vector3DistanceSqr(site.origin,camera.position)>280*280) continue;
                // The scoreboard's face: the line score (or the club's name), on the board beyond centre field (facing the plate).
                if(park_boards.on[static_cast<std::size_t>(p)]) {
                    const auto& face=park_boards.face[static_cast<std::size_t>(p)];
                    const Vector3 tl=site.to_world({7.7F,9.75F,59.3F}),tr=site.to_world({-7.7F,9.75F,59.3F});
                    const Vector3 br=site.to_world({-7.7F,5.25F,59.3F}),bl=site.to_world({7.7F,5.25F,59.3F});
                    rlDisableBackfaceCulling();
                    rlSetTexture(face.texture.id);
                    rlBegin(RL_QUADS);
                    rlColor4ub(255,255,255,255);
                    rlTexCoord2f(0,1);rlVertex3f(tl.x,tl.y,tl.z);
                    rlTexCoord2f(0,0);rlVertex3f(bl.x,bl.y,bl.z);
                    rlTexCoord2f(1,0);rlVertex3f(br.x,br.y,br.z);
                    rlTexCoord2f(1,1);rlVertex3f(tr.x,tr.y,tr.z);
                    rlEnd();
                    rlSetTexture(0);
                    rlEnableBackfaceCulling();
                }
                const auto live=league.live(p,now);
                const bool riot=league.rioting(p,now);
                if(live.phase==Phase::Quiet && !riot) continue;
                const int fixture=live.fixture>=0 ? live.fixture : static_cast<int>(league.fixtures().size())-1;
                const auto& g=league.fixtures()[static_cast<std::size_t>(fixture)];
                const float facing=site.yaw;
                // The crowd: the town's own people who came to watch (island life), in their seats -
                // the home crowd by first base, the visitors' followers by third.
                if(live.phase!=Phase::Quiet) {
                    const auto it=game_fans.find(fixture);
                    const float off=Vector3Distance(site.origin,camera.position);
                    const int step=off>120 ? 2 : 1;   // fewer bodies from further off (a phone draws every one)
                    if(it!=game_fans.end())
                        for(int k=0;k<static_cast<int>(it->second.size());k+=step) {
                            const auto& fan=it->second[static_cast<std::size_t>(k)];
                            const auto& residents=island_life.residents();
                            if(fan.resident<0 || fan.resident>=static_cast<int>(residents.size())) continue;
                            const auto& r=residents[static_cast<std::size_t>(fan.resident)];
                            if(!island_life.in_the_stands(r)) continue;
                            const int row=fan.seat%BP::rows, place=fan.seat/BP::rows;
#ifdef OUTLAND_ROKA
                            // Roka's park has terraces: two in three of a crowd would rather stand.
                            const bool standing=roka_park.team==p && k%3!=1;
                            const auto stood=standing ? world::roka::terrace_place(site,fan.home,k) : world::roka::Standing{};
                            const Vector3 seat=standing ? stood.at : site.seat(fan.home,row,place);
#else
                            const Vector3 seat=site.seat(fan.home,row,place);
#endif
                            if(Vector3DistanceSqr(seat,camera.position)>170*170 || !view.sphere(seat,1.2F)) continue;
                            if(stand_seat.on && Vector3DistanceSqr(seat,stand_seat.at)<.6F*.6F) continue;   // the player's seat
                            const bool cheering=(fan.home ? park_cheer_home : park_cheer_away)[static_cast<std::size_t>(p)]>match_time;
                            characters::BodyPose pose;
                            const bool up=cheering && (k%3!=0);
                            pose.seated=!up;pose.lap=true;
#ifdef OUTLAND_ROKA
                            if(standing) {
                                pose.seated=pose.lap=false;
                                draw_at_park(p,r.character_id,seat,stood.yaw+static_cast<float>((k*29)%24)-12,1,up ? &cheer_pose : &crowd_pose,pose);
                                continue;
                            }
#endif
                            const Vector3 at=up ? seat : Vector3{seat.x,seat.y-.42F,seat.z};
                            draw_at_park(p,r.character_id,at,site.seat_yaw(fan.home)+static_cast<float>((k*29)%24)-12,1,up ? &cheer_pose : &crowd_pose,pose);
                        }
                }
                // The game itself (game::sports::scene): the pitch, the swing, the ball in play, the
                // throw, the runners - and the teams lined up before it and celebrating after.
                if(Vector3DistanceSqr(site.origin,camera.position)<200*200) {
                    const auto line=league.linescore(fixture);
                    const auto sc=game::sports::scene(g,line,now-league.first_pitch_at(fixture),60.0F/std::max(1.0F,island_life.config().time_scale));
                    for(const auto& f:sc.figures) {
                        Vector3 feet=site.to_world(f.at);
                        if(Vector3DistanceSqr(feet,camera.position)>170*170 || !view.sphere(Vector3Add(feet,{0,1,0}),1.3F)) continue;
                        characters::BodyPose pose;
                        pose.outfit=f.role==Role::Umpire ? 0U : jersey(f.home ? g.home : g.away);
                        pose.play_phase=f.phase;
                        // His own gait: running or walking at the speed he is really covering ground
                        // (each man out of step with the next), standing still otherwise; and his
                        // facing turning to where he's going rather than snapping round.
                        const std::uint64_t key=static_cast<std::uint64_t>(p)*1000000ULL+(f.home ? 100000ULL : 0ULL)+
                            static_cast<std::uint64_t>(f.role)*1000ULL+static_cast<std::uint64_t>(f.index+100);
                        auto& body=field_bodies[key];
                        const float target_yaw=site.yaw+f.yaw;
                        const bool moving=(f.motion==Motion::Run || f.motion==Motion::Walk) && f.speed>.3F;
                        const auto action=moving ? (f.motion==Motion::Run && f.speed>2.6F ? characters::AnimationAction::Run : characters::AnimationAction::Walk)
                                                 : characters::AnimationAction::Idle;
                        const float pace=moving ? std::min(f.speed,9.0F) : 0.0F;
                        if(match_time-body.seen>1.0) {
                            body.yaw=target_yaw;
                            body.gait.advance(action,static_cast<float>(key%97)*.011F,pace);   // a step of his own
                        }
                        body.seen=match_time;
                        body.gait.advance(action,dt,pace);
                        const float turn=std::remainder(target_yaw-body.yaw,360.0F);
                        body.yaw+=turn*std::min(1.0F,dt*(moving ? 9.0F : 12.0F));
                        characters::AnimationController* anim=&body.gait;
                        switch(f.motion) {
                            case Motion::Run:case Motion::Walk:break;
                            case Motion::Sit:pose.seated=true;anim=&crowd_pose;feet.y+=.03F;break;
                            case Motion::Ready:pose.play=characters::BodyPlay::Ready;break;
                            case Motion::Squat:pose.play=characters::BodyPlay::Squat;break;
                            case Motion::Stance:pose.play=characters::BodyPlay::Stance;break;
                            case Motion::Swing:pose.play=characters::BodyPlay::Swing;break;
                            case Motion::Pitch:pose.play=characters::BodyPlay::Pitch;break;
                            case Motion::Throw:pose.play=characters::BodyPlay::Throw;break;
                            case Motion::Catch:pose.play=characters::BodyPlay::Catch;break;
                            case Motion::Scoop:pose.play=characters::BodyPlay::Scoop;break;
                            case Motion::Cheer:pose.play=characters::BodyPlay::Cheer;feet.y+=.35F*std::abs(std::sin(f.phase*2*PI));break;
                            default:break;
                        }
                        draw_at_park(p,f.role==Role::Umpire ? std::string("character_18_police") : outfit_body,feet,body.yaw,1,anim,pose);
                    }
                    // Forget the players of plays long gone.
                    if(field_bodies.size()>400) std::erase_if(field_bodies,[&](const auto& kv){return match_time-kv.second.seen>10;});
                    for(const auto& bat:sc.bats) {
                        const Vector3 a=site.to_world(bat.grip),b=site.to_world(bat.tip);
                        if(Vector3DistanceSqr(a,camera.position)<120*120) DrawCylinderEx(a,b,.018F,.034F,6,Color{196,160,112,255});
                    }
                    if(sc.ball) DrawSphere(site.to_world(sc.ball_at),.09F,RAYWHITE);
                    // The tracer: a bright line along the batted ball's flight, so you see where it went.
                    if(sc.trail.size()>1 && Vector3DistanceSqr(site.origin,camera.position)<180*180) {
                        const Color glow=Fade(Color{255,240,120,255},sc.trail_fade);
                        for(std::size_t k=1;k<sc.trail.size();++k) {
                            const Vector3 a=site.to_world(sc.trail[k-1]),b=site.to_world(sc.trail[k]);
                            if(Vector3DistanceSqr(a,b)<1e-4F) continue;
                            DrawCylinderEx(a,b,.11F,.11F,6,glow);
                        }
                    }
                }
                // A brawl: fans of both clubs at it in the car park behind the grandstand, by the gate.
                const bool brawl=park_fight_until[static_cast<std::size_t>(p)]>match_time || riot;
                if(brawl) {
                    const int pairs=riot ? 8 : 3;
                    for(int k=0;k<pairs;++k) {
                        const Vector3 c{static_cast<float>(k-pairs/2)*3.2F,0,-63.0F-static_cast<float>(k%2)*2.4F};
                        const Vector3 a=site.to_world({c.x-.45F,0,c.z}),b=site.to_world({c.x+.45F,0,c.z});
                        characters::BodyPose home_pose;home_pose.outfit=jersey(g.home);
                        characters::BodyPose away_pose;away_pose.outfit=jersey(g.away);
                        character_renderer.draw(outfit_body,a,facing+90,1,&brawl_pose,home_pose);
                        character_renderer.draw(outfit_body,b,facing-90,1,&brawl_pose,away_pose);
                    }
                }
                // The riot's fires: burning bins in the car park and on the field.
                if(riot)
                    for(int k=0;k<5;++k) {
                        const Vector3 at=site.to_world({static_cast<float>(k-2)*11.0F,0,k%2 ? -62.0F : -26.0F});
                        const float flick=.75F+.25F*std::sin(static_cast<float>(match_time)*13+static_cast<float>(k)*2);
                        DrawCylinder(at,.45F,.45F,.9F,10,Color{60,62,66,255});
                        DrawSphere(Vector3Add(at,{0,1.2F,0}),.55F*flick,Fade(ORANGE,.85F));
                        DrawSphere(Vector3Add(at,{0,1.7F,0}),.35F*flick,Fade(YELLOW,.8F));
                        DrawSphere(Vector3Add(at,{0,3.0F+flick,0}),1.1F,Fade(DARKGRAY,.35F));
                    }
            }
        }
        // Drivers at the wheel of the side-by-sides and the big rigs (Vakeroj in their hats).
        {
            std::vector<std::pair<std::string,std::pair<std::string,bool>>> seated;
            for(const auto& d:ranches.drivers()) seated.push_back({d.vehicle,{d.character,d.hat}});
            for(const auto& d:freight.drivers()) seated.push_back({d.vehicle,{d.character,d.hat}});
            for(const auto& d:pizza_fleet.seats()) seated.push_back({d.vehicle,{d.character,false}});
            ranch_seats.resize(seated.size());
            for(std::size_t i=0;i<seated.size();++i) {
                const auto* asset=vehicles.asset(verda_region,seated[i].first);
                const auto* type=asset ? vehicles.definition(*asset) : nullptr;
                if(!asset || !type || seated[i].second.first.empty() || Vector3DistanceSqr(asset->position,camera.position)>110*110) continue;
                ranch_seats[i].advance(characters::AnimationAction::Idle,dt,0);
                draw_driver(*asset,*type,seated[i].second.first,&ranch_seats[i],{},seated[i].second.second);
            }
        }
        // Everyone else at a wheel, drawn before the cars so the glass lies over them: residents
        // driving their own cars, police and ambulance crews on the move, anyone else at the wheel
        // of an autopiloted car (somebody from round here), and the player, seen from outside.
        {
            std::unordered_set<std::string> taken;
            for(const auto& bus:bus_line.buses()) taken.insert(bus.vehicle);
            for(const auto& d:ranches.drivers()) taken.insert(d.vehicle);
            for(const auto& d:freight.drivers()) taken.insert(d.vehicle);
            for(const auto& d:pizza_fleet.seats()) taken.insert(d.vehicle);
            const std::string mine=vehicles.driver() ? vehicles.driver()->id : std::string();
            car_seat_pose.advance(characters::AnimationAction::Idle,dt,0);
            // A motorcycle's rider: astride, banked with the bike into its turn (the bike leans about
            // its tyres' contact, so the hips swing out sideways with it).
            const auto astride=[&](const std::string& vehicle,const world::WorldAsset& asset,const game::vehicles::VehicleDefinition& type,
                                   Vector3& hips,characters::BodyPose& pose) {
                if(!type.two_wheeled()) return;
                pose.ride=true;
                const int i=vehicles.find(vehicle);
                if(i<0) return;
                const auto& v=vehicles.vehicles()[static_cast<std::size_t>(i)];
                const float lean=(v.roll+game::vehicles::lean_degrees(type,v.steering,v.speed))*DEG2RAD;
                const float height=hips.y-asset.position.y,a=asset.rotation_y*DEG2RAD;
                const Vector3 right{std::cos(a),0,-std::sin(a)};
                hips=Vector3Add(hips,Vector3Scale(right,-height*std::sin(lean)));
                hips.y=asset.position.y+height*std::cos(lean);
                pose.body_roll=lean;
            };
            const auto sit=[&](const std::string& vehicle,const std::string& character) {
                if(character.empty() || vehicle==mine || !taken.insert(vehicle).second) return;
                const auto* asset=vehicles.asset(verda_region,vehicle);
                const auto* type=asset ? vehicles.definition(*asset) : nullptr;
                if(!asset || !type || asset->vehicle.destroyed || Vector3DistanceSqr(asset->position,camera.position)>90*90) return;
                if(asset->vehicle.mods[9]>=2) return;   // limo tint: nobody sees in
                if(!type->two_wheeled()) {
                    draw_driver(*asset,*type,character,&car_seat_pose,{});
                    return;
                }
                auto seat=game::vehicles::VehicleSystem::world_point(type->seat,asset->position,asset->rotation_y,asset->size.x/type->width);
                characters::BodyPose sitting;sitting.seated=true;
                astride(vehicle,*asset,*type,seat,sitting);
                character_renderer.draw(character,{seat.x,seat.y+.1F-.92F,seat.z},asset->rotation_y,1,&car_seat_pose,sitting);
            };
            if(game::rules_for(game_mode).civilian_life) {
                const auto& owned=island_life.island().cars;
                const auto& states=island_life.cars();
                for(std::size_t k=0;k<states.size() && k<owned.size();++k) {
                    if(!states[k].driving || !states[k].physical || states[k].lost) continue;
                    const int owner=owned[k].owner;
                    if(owner>=0 && owner<static_cast<int>(island_life.residents().size()))
                        sit(owned[k].vehicle,island_life.residents()[static_cast<std::size_t>(owner)].character_id);
                }
                for(const auto& u:services.units()) {
                    using game::services::UnitState;
                    if(!u.crew.empty() || (u.state!=UnitState::Responding && u.state!=UnitState::Pursuit && u.state!=UnitState::Returning && u.state!=UnitState::Patrol)) continue;
                    sit(u.vehicle,u.kind==game::services::UnitKind::Ambulance ? "character_25_doctor" :
                        u.kind==game::services::UnitKind::Highway ? game::services::EmergencyServices::trooper_characters[0] : "character_18_police");
                }
            }
            for(const auto& car:vehicles.vehicles()) {
                if(!vehicles.autopiloted(car.id) || taken.contains(car.id)) continue;
                if(const auto* who=character_registry.choose(characters::CharacterPool::Civilian,std::hash<std::string>{}(car.id))) sit(car.id,who->id);
            }
            // The player at the wheel, seen from outside (not from the cab), in their own clothes.
            if(!mine.empty() && !boat_fish && player.third_person && !vehicle_renderer.cab() && !riding_now) {
                const auto* asset=vehicles.asset(verda_region,mine);
                const auto* type=asset ? vehicles.definition(*asset) : nullptr;
                if(asset && type && asset->vehicle.mods[9]<2) {
                    const auto* look=game::wardrobe::wearing(loot_session.economy(),wardrobe_catalogue);
                    const bool uniform=game_mode==game::GameMode::Explore && career.on_duty() && character_registry.find(police_uniform);
                    character_renderer.set_player(uniform ? uniform_body(look) : look ? look->character : std::string());
                    characters::BodyPose body;body.seated=true;
                    body.outfit=uniform ? 0U : look ? outfit_texture(look->outfit) : 0U;
                    if(type->two_wheeled()) {
                        auto seat=vehicles.seat(verda_region);
                        astride(mine,*asset,*type,seat,body);
                        character_renderer.draw_player({seat.x,seat.y+.1F-.92F,seat.z},asset->rotation_y*DEG2RAD,body);
                    } else draw_driver(*asset,*type,{},nullptr,body);
                }
            }
        }
#ifdef OUTLAND_PARISH
        if(game_mode==game::GameMode::Explore)
            for(std::size_t i=0;i<churches.size();++i)
                if(Vector3DistanceSqr(camera.position,churches[i].centre)<45*45)
                    game::parish::interior(churches[i],i<candles.size() && candles[i]);
#endif
        // The Sunday (or feast-day) service: the congregation inside, facing the front - in the
        // pews of a Baptist chapel, standing before the iconostasis in an Orthodox church - and the
        // minister at the pulpit (game::culture::Gathering; the model: tools/generate_city_kit.py).
        if(sermon_church>=0 && sermon_church<static_cast<int>(churches.size())) {
            const auto& church=churches[static_cast<std::size_t>(sermon_church)];
            if(Vector3DistanceSqr(church.centre,camera.position)<90*90) {
                const bool baptist=church.denomination==game::culture::Denomination::Baptist;
#ifdef OUTLAND_PARISH
                const auto place=[&](Vector3 local){return game::parish::at(church,local.x,local.y,local.z);};
#else
                const auto place=[&](Vector3 local){return game::vehicles::VehicleSystem::world_point(local,church.centre,church.yaw,1);};
#endif
                for(int k=0;k<sermon_people;++k) {
                    Vector3 local;
                    if(baptist) {
                        // On the pew seats, filled from the front (the body's origin goes where a
                        // seated body's would on a bus seat: seat +.1 -.92).
                        const Vector3 seat=game::culture::pew_seat(k);
                        local={seat.x,seat.y+.1F-.92F,seat.z};
                    } else {
                        // The faithful stand, in loose rows, before the iconostasis.
                        const int row=k/8,col=k%8;
                        local={-3.6F+static_cast<float>(col)*1.0F+static_cast<float>((k*7)%5)*.06F,.25F,2.2F-static_cast<float>(row)*1.25F};
                    }
                    const auto r=static_cast<std::uint32_t>(sermon_church*131+k*977);
                    const bool green=k<sermon_green;
                    const auto* who=green ? nullptr : character_registry.choose(characters::CharacterPool::Civilian,r);
                    const std::string body=green || !who ? std::string(outfit_body) : who->id;
                    if(!character_registry.find(body)) continue;
                    characters::BodyPose pose;pose.seated=baptist;pose.lap=true;
                    if(green) pose.outfit=k==0 ? outfits.kapo.id : outfits.soldato.id;
                    character_renderer.draw(body,place(local),church.yaw+static_cast<float>(static_cast<int>(r%9))-4,1,&car_seat_pose,pose);
                }
                // The minister: at the pulpit (Baptist), before the royal doors (Orthodox), facing them.
                if(const auto* who=character_registry.choose(characters::CharacterPool::Civilian,static_cast<std::uint32_t>(sermon_church*7919+3)))
                    character_renderer.draw(who->id,place(baptist ? Vector3{0,.42F,6.0F} : Vector3{0,.25F,4.6F}),church.yaw+180,1,&car_seat_pose,characters::BodyPose{});
            }
        }
        vehicle_renderer.draw(vehicles,verda_region,camera.position);
        // The first mission's fish: the boxes that are left, in the back of the pickup.
        if(long_road.loaded())
            if(const int v=vehicles.find(campaign.loan_car);v>=0)
                if(const auto& car=vehicles.vehicles()[static_cast<std::size_t>(v)];Vector3DistanceSqr(car.position,camera.position)<150*150)
                    if(Model* box=get_world_asset_model("assets/verda/fishing/cool_box.glb",character_registry)) {
                        rlPushMatrix();
                        rlTranslatef(car.position.x,car.position.y,car.position.z);
                        rlRotatef(car.yaw,0,1,0);rlRotatef(-car.pitch,1,0,0);rlRotatef(car.roll,0,0,1);
                        for(int k=0;k<long_road.boxes();++k)
                            DrawModelEx(*box,{k%2 ? .36F : -.36F,.86F,-.95F-.52F*static_cast<float>(k/2)},{0,1,0},static_cast<float>((k*37)%9-4),{1.25F,1.1F,1.25F},WHITE);
                        rlPopMatrix();
                    }
        // The big rigs' trailers, hitched to their tractors.
        for(const auto& trailer:freight.trailers()) {
            if(Vector3DistanceSqr(trailer.centre,camera.position)>320*320) continue;
            Model* model=get_world_asset_model(trailer.model,character_registry);
            if(!model) continue;
            rlPushMatrix();
            rlTranslatef(trailer.centre.x,trailer.centre.y,trailer.centre.z);
            rlRotatef(trailer.yaw,0,1,0);
            rlRotatef(-trailer.pitch,1,0,0);
            DrawModel(*model,{0,0,0},1,WHITE);
            // (A boat hauler's boat, her keel on the bunks.)
            if(!trailer.cargo.empty())
                if(Model* boat=get_world_asset_model(trailer.cargo,character_registry))
                    DrawModel(*boat,{0,game::towing::bunks+trailer.cargo_keel,game::towing::boat_middle},1,WHITE);
            rlPopMatrix();
        }
        // The player's trailers (game::towing; what rides on them is drawn as the vehicle it is).
        if(Model* model=towing.trailers().empty() ? nullptr : get_world_asset_model(game::towing::model,character_registry))
            for(const auto& t:towing.trailers()) {
                const auto pose=game::towing::pose(t);
                if(Vector3DistanceSqr(pose.centre,camera.position)>320*320) continue;
                rlPushMatrix();
                rlTranslatef(pose.centre.x,pose.centre.y,pose.centre.z);
                rlRotatef(pose.yaw,0,1,0);
                rlRotatef(-pose.pitch,1,0,0);
                DrawModel(*model,{0,0,0},1,WHITE);
                rlPopMatrix();
            }
        // The garages' roller doors, each rolled up as far as it is (world::home_garage).
        for(const auto& town:verda_region.settlements())
            for(const auto& a:town.assets)
                if(const auto* g=world::home_garage::by_door(a.model_path);
                   g && Vector3DistanceSqr(a.position,camera.position)<320*320 &&
                   home_door[static_cast<std::size_t>(g-world::home_garage::garages.data())]<g->door_height-.05F)
                    if(Model* model=get_world_asset_model(a.model_path,character_registry)) {
                        const float up=home_door[static_cast<std::size_t>(g-world::home_garage::garages.data())];
                        const float left=1-up/g->door_height;
                        rlPushMatrix();
                        rlTranslatef(a.position.x,a.position.y+up,a.position.z);
                        rlRotatef(a.rotation_y,0,1,0);
                        rlScalef(1,left,1);
                        DrawModel(*model,{0,0,0},1,WHITE);
                        rlPopMatrix();
                    }
        // Akvario de Suda Haveno's tanks: the fish brought home swimming their rounds (a school for the
        // small kinds), then the water over them; and the lost fish out in the sea, breaking the
        // surface now and then, the aquarium's yellow tag on each (docs/aquarium.md).
        if(verda_region.coastal_layout()) {
            namespace aqw=world::aquarium;
            namespace aqg=game::aquarium;
            const float now=static_cast<float>(GetTime());
            const auto fish_model=[&](game::fishing::Species species) {
                const std::string path=std::string("assets/verda/fishing/")+game::fishing::info(species).item+".glb";
                return get_world_asset_model(path.c_str(),character_registry);
            };
            if(Vector3DistanceSqr(aqw::origin,camera.position)<90*90) {
                for(std::size_t ti=0;ti<aqw::tanks.size();++ti) {
                    const auto& tank=aqw::tanks[ti];
                    const auto box=aqw::water(tank);
                    const Vector3 mid{(box.min.x+box.max.x)*.5F,(box.min.y+box.max.y)*.5F,(box.min.z+box.max.z)*.5F};
                    const Vector3 size{box.max.x-box.min.x,box.max.y-box.min.y,box.max.z-box.min.z};
                    int lane=0;
                    for(std::size_t i=0;i<aqg::lost_count;++i) {
                        const auto& f=aqg::lost[i];
                        if(f.tank!=static_cast<int>(ti) || aquarium_hunt.state(i)!=aqg::State::Home) continue;
                        Model* m=fish_model(f.species);
                        if(!m) continue;
                        const BoundingBox mb=GetModelBoundingBox(*m);
                        const float len=mb.max.z-mb.min.z;
                        const int n=aqg::school(f.species);
                        ++lane;
                        for(int k=0;k<n;++k) {
                            // An oval round the tank, each fish its own lane, height and pace.
                            const float h=static_cast<float>((i*7919U+static_cast<std::size_t>(k)*104729U)%1000U)/1000.0F;
                            const float rx=std::max(.3F,size.x*.5F-len*.6F-.25F)*(.55F+.4F*h);
                            const float rz=std::max(.3F,size.z*.5F-len*.6F-.25F)*(.55F+.4F*(1-h));
                            const float pace=(.18F+.25F*h)/std::max(.6F,std::sqrt(len))*(lane%2 ? 1.0F : -1.0F);
                            const float a=now*pace+static_cast<float>(k)*.35F+static_cast<float>(i);
                            const float y=box.min.y+.35F+(size.y-.9F)*(.15F+.7F*(.5F+.5F*std::sin(h*12+now*.2F)));
                            const Vector3 at{mid.x+std::cos(a)*rx,std::min(y,box.max.y-.4F),mid.z+std::sin(a)*rz};
                            const float way=pace<0 ? -1.0F : 1.0F;
                            const Vector3 ahead{-std::sin(a)*rx*way,0,std::cos(a)*rz*way};
                            const float yaw=std::atan2(ahead.x,ahead.z)*RAD2DEG;
                            DrawModelEx(*m,at,{0,1,0},yaw,{1,1,1},WHITE);
                        }
                    }
                    DrawCubeV(mid,size,Color{60,150,190,54});
                    DrawCubeWiresV(mid,size,Color{150,210,230,90});
                }
            }
            for(std::size_t i=0;i<aqg::lost_count;++i) {
                if(aquarium_hunt.state(i)!=aqg::State::Lost) continue;
                const auto& f=aqg::lost[i];
                if(Vector3DistanceSqr(f.at,camera.position)>160*160) continue;
                Model* m=fish_model(f.species);
                if(!m) continue;
                const BoundingBox mb=GetModelBoundingBox(*m);
                const float len=mb.max.z-mb.min.z;
                const int n=std::min(aqg::school(f.species),6);
                for(int k=0;k<n;++k) {
                    const float r=1.2F+len*.8F+static_cast<float>(k)*.3F;
                    const float a=now*(.5F/std::sqrt(std::max(.3F,len)))+static_cast<float>(k)*.9F+static_cast<float>(i);
                    // Now and then one leaps clear.
                    const float cycle=std::fmod(now*.3F+static_cast<float>(i)*.37F+static_cast<float>(k)*.13F,1.0F);
                    const float leap=cycle<.18F ? std::sin(cycle/.18F*PI)*(.5F+len*.2F) : 0;
                    const Vector3 at{f.at.x+std::cos(a)*r,f.at.y-.18F+leap,f.at.z+std::sin(a)*r};
                    const float yaw=std::atan2(-std::sin(a),std::cos(a))*RAD2DEG;
                    DrawModelEx(*m,at,{0,1,0},yaw,{1,1,1},WHITE);
                    if(k==0) DrawSphere({at.x,at.y+std::max(.06F,(mb.max.y-mb.min.y)*.5F),at.z},.08F+len*.02F,Color{250,214,40,255});   // the tag
                }
                const float ring=1.5F+std::fmod(now*.7F+static_cast<float>(i),1.0F)*2.5F;
                DrawCircle3D({f.at.x,f.at.y+.03F,f.at.z},ring,{1,0,0},90,Fade(WHITE,.45F));
            }
            if(aquarium_splash>0) {
                DrawCircle3D({aquarium_splash_at.x,aquarium_splash_at.y+.04F,aquarium_splash_at.z},1+4*(1-aquarium_splash),{1,0,0},90,Fade(WHITE,aquarium_splash));
                aquarium_splash=std::max(0.0F,aquarium_splash-GetFrameTime());
            }
        }
        // Cattle: in the ranches' pastures and corrals, going up the chutes, and in the stockyard.
        if(ranches.active()) {
            Model* hereford=get_world_asset_model("assets/verda/ranch/cow_hereford.glb",character_registry);
            Model* angus=get_world_asset_model("assets/verda/ranch/cow_angus.glb",character_registry);
            const auto draw_cow=[&](const game::ranch::Cow& cow) {
                if(cow.state==game::ranch::CowState::Gone || Vector3DistanceSqr(cow.position,camera.position)>240*240) return;
                Model* model=cow.angus ? angus : hereford;
                if(!model || !view.sphere({cow.position.x,cow.position.y+.8F,cow.position.z},1.6F)) return;
                const bool dead=cow.state==game::ranch::CowState::Dead;
                const float bob=dead ? 0.0F : .035F*std::abs(std::sin(cow.stride*2.2F));
                rlPushMatrix();
                rlTranslatef(cow.position.x,cow.position.y+bob,cow.position.z);
                rlRotatef(cow.yaw,0,1,0);
                if(dead) {rlTranslatef(.45F,.35F,0);rlRotatef(88,0,0,1);}
                else rlRotatef(2.5F*std::sin(cow.stride*2.2F),0,0,1); // the walk's sway
                DrawModel(*model,{0,0,0},1,WHITE);
                rlPopMatrix();
            };
            for(const auto& ranch:ranches.ranches()) for(const auto& cow:ranch.herd) draw_cow(cow);
            for(const auto& cow:ranches.stockyard().pen) draw_cow(cow);
            for(const auto& cow:ranches.cattle_quay().pen) draw_cow(cow);
        }
        // Stella Maris (world::harbour): where her timetable has her - alongside with her brow and the
        // cattle gangway down, coming or going, or away at sea.
        if(verda_region.coastal_layout()) {
            const auto pose=world::harbour::at(island_life.clock().minutes);
#ifdef OUTLAND_LUMA_PORT
            terminal.update(match_time,pose.alongside,game::luma::service(trucking.job(),freight));
#endif
            // (Her assets found once per world: the ship, her brow, the cattle gangway.)
            static std::vector<world::WorldAsset> harbour_pieces;
            static std::size_t harbour_world=static_cast<std::size_t>(-1);
            if(harbour_world!=world_size()) {
                harbour_world=world_size();
                harbour_pieces.clear();
                for(const auto& town:verda_region.settlements()) for(const auto& a:town.assets)
#ifdef OUTLAND_LUMA_PORT
                    if(a.model_path==game::luma::crane_id) harbour_pieces.push_back(a);
                    else
#endif
                    if(a.model_path.ends_with("civic/cargo_ship.glb") || a.model_path.ends_with("civic/ship_brow.glb") || a.model_path.ends_with("civic/cattle_gangway.glb"))
                        harbour_pieces.push_back(a);
            }
#ifdef OUTLAND_TOWBOAT
            // La trenŝipo: at her berth in Fora Haveno, or out on a rescue with one of the family on deck.
            {
                static world::WorldAsset berth;
                static std::size_t berth_world=static_cast<std::size_t>(-1);
                if(berth_world!=world_size()) {
                    berth_world=world_size();berth={};
                    for(const auto& town:verda_region.settlements()) if(town.id==world::fora_haveno::id)
                        for(const auto& a:town.assets) if(a.model_path.ends_with("fora-haveno/city/towboat.glb")) berth=a;
                }
                const Vector3 at=towboat.out() ? towboat.position() : berth.position;
                if(!berth.model_path.empty() && Vector3DistanceSqr(at,camera.position)<(towboat.out() ? 600.0F*600.0F : 320.0F*320.0F) && view.sphere({at.x,at.y+3,at.z},towboat.out() ? 40.0F : 10.0F))
                    if(Model* model=get_world_asset_model(berth.model_path,character_registry)) {
                        if(towboat.out()) game::towboat::draw(towboat,*model,{0,berth.position.y-world::layout::sea_level,.12F},vehicles.sea_time());
                        else DrawModelEx(*model,berth.position,{0,1,0},berth.rotation_y,{1,1,1},WHITE);
                    }
            }
#endif
            for(const auto& a:harbour_pieces) {
#ifdef OUTLAND_LUMA_PORT
                if(a.model_path==game::luma::crane_id) {
                    if(Vector3DistanceSqr(a.position,camera.position)<420.F*420.F && view.sphere(a.position,44)) {
                        const auto lift=a.position.z<world::layout::cargo_z-10 ? terminal.north() : terminal.south();
                        for(const auto& piece:game::luma::parts(lift,a.position,a.rotation_y))
                            if(Model* model=get_world_asset_model(piece.path,character_registry))
                                DrawModelEx(*model,piece.at,{0,1,0},a.rotation_y,piece.scale,WHITE);
                    }
                    continue;
                }
#endif
                const bool ship=a.model_path.ends_with("civic/cargo_ship.glb");
                if(ship ? pose.at_sea : !pose.alongside) continue;
                const Vector3 at=ship ? Vector3{a.position.x+pose.offset.x,a.position.y,a.position.z+pose.offset.y} : a.position;
                if(Vector3DistanceSqr(at,camera.position)>2400.0F*2400.0F || !view.sphere({at.x,at.y+10,at.z},ship ? 60.0F : 12.0F)) continue;
                if(Model* model=get_world_asset_model(a.model_path,character_registry))
                    DrawModelEx(*model,at,{0,1,0},a.rotation_y+(ship ? pose.yaw : 0.0F),{1,1,1},WHITE);
            }
        }
        // La Levita's four trains (world::north) on their timetable round the loop, each car on its own
        // stretch of the line (round the curves too).
        if(verda_region.coastal_layout() && camera.position.z<520 && camera.position.z>-500 && std::abs(camera.position.x)<600)
            if(Model* car_model=get_world_asset_model("assets/verda/city/north/l_car.glb",character_registry)) {
                static const float street=world::terrain::TerrainHeight::sample(0,0);
                for(int k=0;k<world::north::train_count;++k) {
                    const auto t=world::north::train(k,GetTime());
                    for(int which=0;which<2;++which) {
                        const auto c=world::north::car(t,which);
                        const Vector3 at{c.at.x,street+c.at.y,c.at.z};
                        if(!view.sphere({at.x,at.y+2,at.z},9)) continue;
                        DrawModelEx(*car_model,at,{0,1,0},c.yaw,{1,1,1},WHITE);
                    }
                }
            }
        double sub_t3=GetTime();
        sign_renderer.draw(camera.position,camera.target,static_cast<float>(GetTime()));
        // The traffic signals' lamps, on island traffic's signal clock.
        render::draw_signals(island_life.signals(),island_life.signal_clock(),camera.position);
        double sub_t4=GetTime();
        static double sub_avg[4]{};
        for(int k=0;k<4;++k) {const double t[]{sub_t0,sub_t1,sub_t2,sub_t3,sub_t4};sub_avg[k]=sub_avg[k]*.9+(t[k+1]-t[k])*1000*.1;}
        world_draw_stats().region=sub_avg[0];world_draw_stats().assets=sub_avg[1];world_draw_stats().cars=sub_avg[2];world_draw_stats().signs=sub_avg[3];

#ifdef OUTLAND_DEV_TOOLS
        if (
            game_mode ==
            game::GameMode::DevLab
        ) {
            creator_controller.draw_world_overlay(
                verda_region
            );
            if(creator_active && builder_cursor_on) {
                const auto& state=creator_controller.state();
                const auto ground=[](float x,float z){return Vector3{x,world::terrain::TerrainHeight::sample(x,z)+.15F,z};};
                if(state.build_tool==creator::BuildTool::Terrain) {
                    // The brush: its rim on the land, and a smaller ring where it's at full strength.
                    const Color ink=state.brush>=creator::shape_brushes ? world::terrain::TerrainEdits::ground_colour(static_cast<world::terrain::Ground>(state.brush-creator::shape_brushes+1)) : YELLOW;
                    for(const float scale:{1.0F,.45F}) {
                        const float r=state.brush_radius*scale;
                        for(int k=0;k<48;++k) {
                            const float a0=k*2*PI/48,a1=(k+1)*2*PI/48;
                            DrawLine3D(ground(builder_cursor.x+std::cos(a0)*r,builder_cursor.z+std::sin(a0)*r),ground(builder_cursor.x+std::cos(a1)*r,builder_cursor.z+std::sin(a1)*r),scale<1 ? Fade(ink,.6F) : ink);
                        }
                    }
                    DrawLine3D(builder_cursor,Vector3Add(builder_cursor,{0,2,0}),ink);
                } else if(state.build_tool==creator::BuildTool::Road) {
                    DrawCylinderWires(builder_cursor,.6F,.6F,.4F,10,YELLOW);
                    if(state.road_open) {
                        // The road to be: its edges on the land.
                        const Vector3 a=builder_road_from,b=builder_cursor;
                        const float dx=b.x-a.x,dz=b.z-a.z,length=std::max(.01F,std::hypot(dx,dz));
                        const float sx=dz/length*state.road_width*.5F,sz=-dx/length*state.road_width*.5F;
                        const int steps=std::max(1,static_cast<int>(length/2));
                        for(int k=0;k<steps;++k) {
                            const float t0=static_cast<float>(k)/steps,t1=static_cast<float>(k+1)/steps;
                            for(const float side:{-1.0F,1.0F})
                                DrawLine3D(ground(a.x+dx*t0+sx*side,a.z+dz*t0+sz*side),ground(a.x+dx*t1+sx*side,a.z+dz*t1+sz*side),YELLOW);
                            DrawLine3D(ground(a.x+dx*t0,a.z+dz*t0),ground(a.x+dx*t1,a.z+dz*t1),Fade(YELLOW,.5F));
                        }
                        DrawCylinderWires(a,.6F,.6F,.4F,10,ORANGE);
                    }
                }
            }

            draw_creator_model_preview(
                creator_controller, character_registry
            );
        }
#endif

        // Training-only geometry is not authored map data; hide it in the builder.
        if(!creator_active) {
        // Central training structure (DEV only; downtown's main intersection is here otherwise).
        if (combat_world.training_range()) {
        const float structure_ground_y =
            world::terrain::TerrainHeight::sample(
                0.0F,
                0.0F
            );

        const Vector3 structure_position{
            0.0F,
            structure_ground_y + 1.5F,
            0.0F
        };

        DrawCube(
            structure_position,
            4.0F,
            3.0F,
            4.0F,
            DARKGRAY
        );

        DrawCubeWires(
            structure_position,
            4.0F,
            3.0F,
            4.0F,
            BLACK
        );
        }

        game::combat::CombatRenderer::draw_world(weapons,combat_world);
        if(roof_gun_ready) game::combat::CombatRenderer::draw_world(roof_gun,combat_world);
        // Roof guns on the rigs fitted with them: a post and the gun, aimed where the driver looks (or ahead).
        for(const auto& v:vehicles.vehicles()) {
            const auto* asset=vehicles.asset(verda_region,v.id);
            if(!asset || !asset->vehicle.gun || Vector3DistanceSqr(v.position,camera.position)>200*200) continue;
            const auto* def=vehicles.definition(*asset);
            const float roof=v.position.y+(def ? def->height : 3.0F);
            const Vector3 mount{v.position.x,roof+.45F,v.position.z};
            const bool mine=vehicles.driver() && vehicles.driver()->id==v.id;
            const float a=v.yaw*DEG2RAD;
            Vector3 aim=mine ? Vector3Normalize(Vector3Subtract(Vector3Add(camera.position,Vector3Scale(camera_direction,300.0F)),mount)) : Vector3{std::sin(a),0,std::cos(a)};
            DrawCylinder({v.position.x,roof,v.position.z},.09F,.12F,.45F,8,Color{40,42,46,255});
            DrawCylinder({v.position.x,roof+.05F,v.position.z},.55F,.55F,.08F,12,Color{70,74,78,255});   // the ring mount
            game::combat::CombatRenderer::draw_gun(Vector3Subtract(mount,Vector3Scale(aim,.25F)),aim,{0,1,0},game::combat::WeaponId::Rifle,0,
                                                   mine ? roof_gun.muzzle_flash() : 0,false);
        }
        // Armilejo's gun wall: the real guns on the pegs, one of every gun the chain sells (three rows
        // of six on the back wall, tools/generate_city_kit.py gun_shop), and one on each window stand.
        for(const auto& clerk:gun_clerks) {
            if(Vector3DistanceSqr(clerk.shop,camera.position)>45*45) continue;
            const float c=std::cos(clerk.shop_turn),s=std::sin(clerk.shop_turn);
            const auto at=[&](float lx,float ly,float lz) {
                return Vector3{clerk.shop.x+lx*c+lz*s,clerk.shop.y+ly,clerk.shop.z-lx*s+lz*c};
            };
            const Vector3 along{c,0,-s};   // the shop's local +X: barrels point that way
            for(std::size_t k=0;k<game::combat::weapon_count;++k) {
                const auto id=static_cast<game::combat::WeaponId>(k);
                const float x=-4.75F+1.9F*static_cast<float>(k%6),y=2.55F-.6F*static_cast<float>(k/6);
                // Long guns: the grip a little behind the slot's centre, so the whole gun sits on its pegs.
                // Handguns hang three abreast to fill their slot.
                if(game::combat::weapons[k].hold==game::combat::WeaponHold::Pistol) {
                    for(const float dx:{-.45F,0.0F,.45F}) game::combat::CombatRenderer::draw_gun(at(x+dx-.05F,y,4.12F),along,{0,1,0},id,0,0,false);
                } else game::combat::CombatRenderer::draw_gun(at(x-.2F,y,4.12F),along,{0,1,0},id,0,0,false);
            }
            game::combat::CombatRenderer::draw_gun(at(-3.6F-.2F,1.22F,-4.04F),along,{0,1,0},game::combat::WeaponId::Lmg,0,0,false);
            game::combat::CombatRenderer::draw_gun(at(3.6F-.2F,1.22F,-4.04F),along,{0,1,0},game::combat::WeaponId::Sniper,0,0,false);
        }
        // A drive-by's flash at the driver's window.
        if((drive_by || ride_by) && weapons.muzzle_flash()>0) {
            DrawSphere(gun_muzzle,.12F,Color{255,228,135,255});
            DrawCylinderEx(gun_muzzle,Vector3Add(gun_muzzle,Vector3Scale(gun_direction,.45F)),.09F,0,6,Color{255,169,65,255});
        }
        // Frag grenades (the player's, other players', and the bots') and every blast.
        const auto draw_frags=[&](const game::combat::Grenades& set) {
        if(Model* grenade_model=set.live().empty() ? nullptr : get_world_asset_model("assets/verda/combat/frag_grenade.glb",character_registry))
            for(const auto& g:set.live()) {
                if(g.rocket) continue;
                // Tumbling through the air, settling once it has stopped.
                const float spin=g.fuse*720.0F*std::min(1.0F,Vector3Length(g.velocity)/4.0F);
                DrawModelEx(*grenade_model,Vector3Subtract(g.position,{0,.05F,0}),Vector3Normalize({1,.3F,.2F}),spin,{1.6F,1.6F,1.6F},WHITE);
            }
        for(const auto& e:set.explosions()) {
            const float t=e.age/game::combat::Grenades::explosion_life, big=e.rocket ? 1.5F : 1.0F;
            if(t<.25F) {
                // The fireball: a solid white-hot core inside an additive orange burst.
                const float k=t/.25F;
                DrawSphere(e.position,(1.0F+k*3.2F)*big,Color{236,110,24,static_cast<unsigned char>(235*(1-k*.6F))});
                if(k<.6F) DrawSphere(e.position,(.6F+k*2.0F)*big,Color{255,214,120,255});
                BeginBlendMode(BLEND_ADDITIVE);
                DrawSphere(e.position,(.5F+k*1.4F)*big,Color{static_cast<unsigned char>(200*(1-k)),static_cast<unsigned char>(150*(1-k)),static_cast<unsigned char>(60*(1-k)),255});
                EndBlendMode();
            }
            const float rise=std::min(1.0F,t*1.6F);
            DrawSphere({e.position.x,e.position.y+.6F+t*2.6F,e.position.z},(1.0F+rise*2.4F)*big,Fade(Color{72,70,66,255},.6F*(1-t)));
        }
        };
        draw_frags(grenades);
        if(game_mode==game::GameMode::BattleRoyale) draw_frags(br_bots.grenades());
        // Rockets in flight: a dark body nose-first, the motor's flame and a trail of smoke.
        for(const auto& g:grenades.live()) {
            if(!g.rocket) continue;
            const Vector3 heading=Vector3Normalize(g.velocity);
            const Vector3 tail=Vector3Subtract(g.position,Vector3Scale(heading,.7F));
            DrawCylinderEx(tail,g.position,.05F,.05F,8,Color{70,76,58,255});
            DrawCylinderEx(g.position,Vector3Add(g.position,Vector3Scale(heading,.18F)),.05F,0,8,Color{92,98,70,255});
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSphere(tail,.14F,Color{255,190,90,255});
            DrawCylinderEx(tail,Vector3Subtract(tail,Vector3Scale(heading,.6F)),.09F,0,6,Color{255,140,50,255});
            EndBlendMode();
            const float flown=game::combat::Grenades::rocket_life-g.fuse;
            for(int k=1;k<=16;++k) {
                const float back=static_cast<float>(k)*.8F;
                if(back>flown*Vector3Length(g.velocity)) break;
                DrawSphere(Vector3Subtract(tail,Vector3Scale(heading,back)),.14F+.045F*static_cast<float>(k),Fade(Color{196,192,184,255},.55F-.03F*static_cast<float>(k)));
            }
        }
        }
        // A pump or bolt works through the cycle after each shot of a slow gun.
        const auto& held_weapon=weapons.weapon();
        const float gun_work=!held_weapon.automatic && held_weapon.interval>.5F ?
            std::sin(std::clamp(1-weapons.cooldown()/held_weapon.interval,0.0F,1.0F)*PI)*(weapons.cooldown()>0 ? 1.0F : 0.0F) : 0.0F;
        const float gun_reload=weapons.reload_remaining()/held_weapon.reload_seconds;
        // The rod, its line and the float (or the catch), from the hands: `grip` is the reel seat,
        // `aim` along the rod, `up` the rod's top side.
#ifdef OUTLAND_WATERFRONT
        game::waterfront::activity(camera.position,static_cast<float>(GetTime()),character_renderer,car_seat_pose);
#endif
        // World-space rings stay behind the swimmer and fade over one second.
        if(swimming) for(const auto& ring:swim_wake) if(ring.age<1)
            DrawCircle3D(ring.centre,.23F+.57F*ring.age,{1,0,0},90,Fade(Color{184,240,241,255},.58F*(1-ring.age)));
        const auto draw_fishing_gear=[&](Vector3 grip,Vector3 aim,Vector3 up) {
            namespace F=game::fishing;
            const float t=static_cast<float>(GetTime());
            const Vector3 ahead{std::sin(fish_yaw),0,std::cos(fish_yaw)};
            const Vector3 butt=Vector3Subtract(grip,Vector3Scale(aim,.46F));
            // Where the float is.
            const float water_y=world::layout::sea_level+.03F;
            const Vector3 from{player.position.x,water_y,player.position.z};
            Vector3 bob{};
            bool on_water=false;
            const auto stage=fishing.stage();
            // The blank bends toward the pull: the float when it is out, else droops a little.
            constexpr int segments=8;
            constexpr float length=2.4F;
            Vector3 pull=Vector3Scale(up,-1);
            float bend=.04F+.7F*fishing.rod_bend();
            if(stage==F::Stage::Waiting || stage==F::Stage::Bite || stage==F::Stage::Fight) {
                const float out=stage==F::Stage::Fight ? fishing.line_out() : fishing.cast_distance();
                bob=Vector3Add(from,Vector3Scale(ahead,out));
                bob.y=water_y+.03F*std::sin(t*2.1F)-fishing.dip();
                on_water=true;
                pull=Vector3Normalize(Vector3Subtract(bob,butt));
            }
            pull=Vector3Subtract(pull,Vector3Scale(aim,Vector3DotProduct(pull,aim)));
            if(Vector3LengthSqr(pull)>1e-6F) pull=Vector3Normalize(pull); else pull=Vector3Scale(up,-1);
            const auto along=[&](float k) {   // k 0..1 from butt to tip
                return Vector3Add(Vector3Add(butt,Vector3Scale(aim,length*k)),Vector3Scale(pull,bend*length*.35F*k*k));
            };
            // The blank: dark green, a cork handle round the hands, the reel under the seat.
            for(int i=0;i<segments;++i) {
                const float a=static_cast<float>(i)/segments,b=static_cast<float>(i+1)/segments;
                DrawCylinderEx(along(a),along(b),.013F-.009F*a,.013F-.009F*b,6,Color{38,62,44,255});
            }
            DrawCylinderEx(butt,along(.17F),.019F,.017F,8,Color{176,138,92,255});
            const Vector3 seat=along(.2F);
            const Vector3 reel=Vector3Subtract(seat,Vector3Scale(up,.06F));
            DrawCylinderEx(seat,reel,.006F,.006F,5,Color{60,60,64,255});
            DrawCylinderEx(Vector3Subtract(reel,Vector3Scale(aim,.035F)),Vector3Add(reel,Vector3Scale(aim,.035F)),.034F,.034F,10,Color{150,150,156,255});
            const Vector3 tip=along(1);
            // The line: from the tip, sagging to the float (tight in the fight).
            if(stage==F::Stage::Flying) {
                const float f=fishing.flight(),d=fishing.cast_distance()*f;
                bob=Vector3Add(from,Vector3Scale(ahead,d));
                bob.y=tip.y+(water_y-tip.y)*f+4.0F*f*(1-f)*std::min(6.0F,fishing.cast_distance()*.3F);
            } else if(!on_water) {
                bob=Vector3Subtract(tip,{0,stage==F::Stage::Landed ? .25F : .55F,0});
                bob=Vector3Add(bob,Vector3Scale(ahead,.04F*std::sin(t*1.7F)));
            }
            const float sag=on_water ? (stage==F::Stage::Fight ? .12F*(1-fishing.tension()) : .5F) : 0;
            Vector3 last=tip;
            for(int i=1;i<=10;++i) {
                const float k=i/10.0F;
                Vector3 p=Vector3Lerp(tip,bob,k);
                p.y-=sag*4*k*(1-k)*std::min(1.0F,Vector3Distance(tip,bob)/8);
                DrawLine3D(last,p,Color{230,230,220,200});
                last=p;
            }
            if(stage==F::Stage::Landed) {
                // The catch, hanging head-up from the hook (the models are lofted tail at z=0 along +Z).
                const auto& fish=fishing.last_catch();
                const auto& kind=F::info(fish.species);
                const std::string path=std::string("assets/verda/fishing/")+kind.item+".glb";
                if(Model* m=get_world_asset_model(path.c_str(),character_registry)) {
                    const float size=std::cbrt(std::max(fish.kg,.05F)/std::max(kind.max_kg*.5F,.05F));
                    const float scale=std::clamp(size,.5F,kind.heavy>=.4F ? 1.3F : 1.6F);
                    const BoundingBox box=GetModelBoundingBox(*m);
                    const float len=(box.max.z-box.min.z)*scale;
                    const Vector3 at{bob.x,bob.y-len,bob.z};
                    DrawModelEx(*m,at,{1,0,0},-90,{scale,scale,scale},WHITE);
                }
            } else {
                // The float: red over white.
                // Grows with distance from the eye (a real one is lost on the water at 28 m).
                const float r=.035F*std::clamp(Vector3Distance(camera.position,bob)/7.0F,1.0F,5.0F);
                const Vector3 top=Vector3Add(bob,{0,r*.6F,0});
                DrawSphere(top,r,Color{236,236,230,255});
                DrawCylinderEx(top,Vector3Add(top,{0,r*2.2F,0}),r*.8F,r*.15F,8,Color{214,40,32,255});
            }
            if(on_water && stage!=F::Stage::Fight) {
                // Rings on the water round it, wider when it dips.
                const float ring=.12F+.08F*std::sin(t*2.1F)+fishing.dip()*3;
                DrawCircle3D({bob.x,water_y+.01F,bob.z},ring,{1,0,0},90,Fade(WHITE,.5F));
            }
        };
        // First person: the rod comes from the right hand, below the view.
        if(fishing.active() && !driving && !creator_active && (!player.third_person || ads_view) && !scoped) {
            const Vector3 ahead{std::sin(fish_yaw),0,std::cos(fish_yaw)};
            const float a=fishing.rod_angle();
            const Vector3 aim=Vector3Normalize(Vector3Add(Vector3Scale(ahead,std::cos(a)),{0,std::sin(a),0}));
            const Vector3 rod_up=Vector3Normalize(Vector3Subtract(Vector3Scale({0,1,0},std::cos(a)),Vector3Scale(ahead,std::sin(a))));
            const Vector3 right{-std::cos(fish_yaw),0,std::sin(fish_yaw)};
            const Vector3 grip=Vector3Add(Vector3Add(camera.position,Vector3Scale(right,.22F)),Vector3Add(Vector3Scale(ahead,.35F),{0,-.42F,0}));
            draw_fishing_gear(grip,aim,rod_up);
        }
        if(weapons.available() && !fishing.active() && !driving && !creator_active && !player_health.downed() && (!player.third_person || ads_view) && !scoped)
            game::combat::CombatRenderer::draw_gun(gun_grip,look_direction,view_up,weapons.selected(),gun_reload,weapons.muzzle_flash(),true,gun_work,sight);
        if(!creator_active)loot_ui.draw_world(item_registry,loot_session.world(),loot_feet,loot_session.inventory().state().light);
        // Battle Royale's supply drops: the crate under its chute, then on the ground in red smoke
        // with a beam over it until someone has been at it.
        if(game_mode==game::GameMode::BattleRoyale) for(const auto& drop:supply_drops.drops()) {
            if(Vector3DistanceSqr(drop.at,camera.position)>1500.0F*1500.0F) continue;
            const Vector3 c{drop.at.x,drop.at.y+.6F,drop.at.z};
            DrawCube(c,1.3F,1.2F,1.3F,Color{72,84,52,255});
            DrawCubeWires(c,1.32F,1.22F,1.32F,Color{30,34,24,255});
            DrawCube({c.x,c.y,c.z},1.34F,.18F,1.34F,Color{200,40,30,255});       // the red band
            if(!drop.landed) {
                // The chute: a canopy on its lines.
                const Vector3 canopy{c.x,c.y+7.5F,c.z};
                DrawCylinder(canopy,3.4F,.6F,1.4F,14,Color{220,60,40,235});
                DrawCylinderWires(canopy,3.4F,.6F,1.4F,14,Color{120,20,15,255});
                for(int k=0;k<4;++k) {
                    const float a=static_cast<float>(k)*PI/2+PI/4;
                    DrawLine3D({c.x+std::cos(a)*.6F,c.y+.6F,c.z+std::sin(a)*.6F},{canopy.x+std::cos(a)*3.2F,canopy.y,canopy.z+std::sin(a)*3.2F},Color{40,40,40,255});
                }
            } else if(!drop.looted) {
                const float t=static_cast<float>(GetTime());
                for(int k=0;k<9;++k) {
                    // The smoke: puffs rising and spreading, drifting with the wind.
                    const float u=std::fmod(t*.22F+static_cast<float>(k)/9.0F,1.0F);
                    const Vector3 puff{c.x+u*4.5F,c.y+.8F+u*16,c.z+u*1.5F+std::sin(t+static_cast<float>(k))*.4F};
                    DrawSphere(puff,.7F+u*2.6F,Fade(Color{215,45,35,255},.45F*(1-u)));
                }
                const float pulse=.7F+.3F*std::sin(t*3);
                DrawCylinder(drop.at,.18F,.05F,90,8,Fade(Color{255,70,50,255},.5F*pulse));
                DrawCylinder(drop.at,.6F,.05F,60,10,Fade(Color{255,70,50,255},.14F*pulse));
            }
        }

        // A street event's cash van: its money bags on the pavement, the bank's seal on each.
        for(const auto& bag:street.bags()) {
            if(Vector3DistanceSqr(bag,camera.position)>220.0F*220.0F) continue;
            // A canvas sack: a squat body, its neck tied off, the bank's red seal on the tie.
            DrawSphereEx({bag.x,bag.y+.24F,bag.z},.27F,8,10,Color{186,160,104,255});
            DrawCylinder({bag.x,bag.y+.42F,bag.z},.09F,.13F,.16F,8,Color{170,146,94,255});
            DrawCylinder({bag.x,bag.y+.5F,bag.z},.1F,.1F,.05F,8,Color{160,40,30,255});
            DrawSphere({bag.x,bag.y+.6F,bag.z},.07F,Color{176,150,98,255});
            DrawCylinder(bag,.05F,.02F,6,6,Fade(Color{255,215,90,255},.35F));
        }
        if(perf.enabled()) perf.mark(FrameStage::World,GetTime());
        // People hold what they carry: police their pistols, Battle Royale bots their loadout.
        // Hats: the Vakeroj's cattleman hats (game::ranch).
        const auto draw_hat=[&](const characters::NpcInstance& actor,const characters::HeldGun& held) {
            if(actor.bot>=0 && ranches.vakero(actor.bot) && actor.state!=characters::NpcState::Dead) draw_cowboy_hat(held);
            if(actor.bot==chief_bot) draw_chief_cap(held);
            if(actor.bot>=pizza_clerk_bot && actor.bot<pizza_clerk_bot+8 && actor.state!=characters::NpcState::Dead) draw_picolando_cap(held);
            if(actor.bot>=0 && endgame.soldier(actor.bot)) draw_helmet(held);
            if(actor.resident>=0 && actor.state!=characters::NpcState::Dead && services.trooper(actor.resident))
                draw_cowboy_hat(held,"assets/verda/ranch/trooper_hat.glb");
        };
        // The VENDATA boards' posts (the boards are signs).
        for(const auto& home:homes_for_sale) {
            if(std::hypot(home.board.x-camera.position.x,home.board.z-camera.position.z)>120 || game::economy::owns(loot_session.economy(),home)) continue;
            const float ground=home.house ? world::terrain::TerrainHeight::sample(home.board.x,home.board.z) : home.centre.y;
            DrawCube({home.board.x,ground+.7F,home.board.z},.09F,1.4F,.09F,Color{120,124,128,255});
        }
        // Vestaĵejo Verda's mannequins (every look but your own clothes), and the hats on the stand.
        if(clothing_store && std::hypot(clothing_store->centre.x-camera.position.x,clothing_store->centre.z-camera.position.z)<60) {
            const auto& looks=wardrobe_catalogue.looks();
            // Only the floor you are on (from the street: the ground floor, through the windows),
            // and the nearest score of those in view (each is a posed body).
            std::vector<std::pair<float,std::size_t>> shown;
            for(std::size_t i=0;i<clothing_store->mannequins.size() && i+1<looks.size();++i) {
                const auto& m=clothing_store->mannequins[i];
                const float d=Vector3Distance(m.at,camera.position);
                if(std::abs(m.at.y-(player.position.y-1))>2.2F || d>34 || !view.sphere({m.at.x,m.at.y+1,m.at.z},1.2F)) continue;
                shown.emplace_back(d,i);
            }
            std::sort(shown.begin(),shown.end());
            if(shown.size()>20) shown.resize(20);
            for(const auto& [d,i]:shown) {
                const auto& m=clothing_store->mannequins[i];
                const auto& look=looks[i+1];
                characters::BodyPose pose;
                pose.outfit=outfit_texture(look.outfit);
                character_renderer.draw(look.character,m.at,m.yaw,1,&mannequin_pose,pose);
            }
            for(std::size_t i=0;i<clothing_store->hats.size() && i<wardrobe_catalogue.hats().size();++i)
                if(Model* hat=get_world_asset_model(wardrobe_catalogue.hats()[i].model,character_registry))
                    DrawModelEx(*hat,clothing_store->hats[i],{0,1,0},clothing_store->hat_yaw,{1.12F,1.12F,1.12F},WHITE);
        }
        character_renderer.draw_npcs(npcs, camera.position, &view,
            [&](const characters::NpcInstance& actor,characters::BodyPose& body) {
                // Your gang's driver at the prison gate (Dario in the Green Hand's suit).
                if(actor.bot==gate_pickup_bot) {body.outfit=gate_pickup.dario ? outfits.kapo.id : gang_outfit(gate_pickup.gang,false);return;}
                // The prison's people: down, fists up, a punch, a lift, cheering a fight on.
                if(actor.bot>=game::law::PrisonYard::first_bot && actor.bot<game::law::PrisonYard::first_bot+4096)
                    if(const auto* who=prison_yard.find(actor.bot);who && !who->guard) {
                        if(game::law::PrisonYard::downed(*who)) {body.downed=1;return;}
                        using M=game::law::PrisonMove;
                        switch(who->move) {
                            case M::Guard:body.play=characters::BodyPlay::Guard;break;
                            case M::Punch:body.play=characters::BodyPlay::Punch;body.play_phase=who->move_phase;break;
                            case M::Press:body.play=characters::BodyPlay::Press;body.play_phase=who->move_phase;break;
                            case M::PullUp:body.play=characters::BodyPlay::PullUp;body.play_phase=who->move_phase;break;
                            case M::Cheer:body.play=characters::BodyPlay::Cheer;body.play_phase=who->move_phase;break;
                            case M::None:break;
                        }
                    }
                // Armilejo's clerks in the chain's fatigues.
                if(actor.bot>=gun_clerk_bot && actor.bot<gun_clerk_bot+64 && outfits.clerk.id) body.outfit=outfits.clerk.id;
                // Picolando's clerks in the chain's red polo.
                if(actor.bot>=pizza_clerk_bot && actor.bot<pizza_clerk_bot+8 && outfits.picolando.id) body.outfit=outfits.picolando.id;
                // The Verdans in their own clothes.
                if(actor.resident>=0 && actor.bot<0 && !island_life.empty()) {
                    const auto& people=island_life.island().residents;
                    const auto at=static_cast<std::size_t>(actor.resident);
                    if(at<people.size() && people[at].id==actor.resident && people[at].verdan>=0 &&
                       people[at].verdan<static_cast<int>(verdan_outfits.textures.size())) {
                        if(const auto id=verdan_outfits.textures[static_cast<std::size_t>(people[at].verdan)].id) body.outfit=id;
                    }
                }
                // Every gang in its colours: officers sharp, soldiers in the gang's shirt (the Green Hand's white).
                if(actor.bot>=0 && actor.character_id==outfit_body && mafio.active())
                    if(const int gang=mafio.gang_of(actor.bot);gang>=0) body.outfit=gang_outfit(gang,mafio.officer(actor.bot));
                // The occupiers in camouflage.
                if(actor.bot>=0 && actor.character_id==outfit_body && endgame.soldier(actor.bot)) body.outfit=outfits.occupier.id;
                // Rioters after the final: their club's shirt.
                if(actor.resident>=rioter_base && actor.resident<rioter_base+40) {body.outfit=outfits.team[static_cast<std::size_t>(std::clamp(riot_team,0,4))].id;return;}
                // A gang's gun man: the gang's colours, a rifle slung (in his hands).
                if(actor.bot>=gun_man_bot && actor.bot<gun_man_bot+5) body.outfit=gang_outfit(actor.bot-gun_man_bot,true);
                // La Verda Mano at their chapel on a Sunday: the suits.
                if(actor.bot>=crowd_bot && actor.bot<crowd_bot+crowd_green) {body.outfit=actor.bot==crowd_bot ? outfits.kapo.id : outfits.soldato.id;return;}
                // The Green Hand's cultural society: their colours, no guns.
                if(actor.bot>=society_bot && actor.bot<society_bot+society_size) {body.outfit=actor.bot==society_bot ? outfits.kapo.id : outfits.soldato.id;return;}
                // Another player knocked down (squad play): on their knees, no gun.
                if(game::lan::LanPlay::is_remote_body(actor.bot))
                    if(const auto* who=lan_play.find(game::lan::LanPlay::slot_of(actor.bot));who && down(*who)) {body.downed=1;return;}
                // Tased: down on the ground for a few seconds (unless already cuffed).
                if(actor.bot>=0 && !callouts.escorting(actor.bot))
                    if(const auto t=tased_until.find(actor.bot);t!=tased_until.end() && match_time<t->second &&
                       !(routine.suspect(actor.bot) && routine.stage()==game::career::RoutineCalls::Stage::Cuffed)) {body.downed=1;return;}
                // Arrests: hands up, or cuffed behind the back.
                if(actor.bot>=0 && routine.suspect(actor.bot)) {
                    if(routine.stage()==game::career::RoutineCalls::Stage::Cuffed) {body.cuffed=1;return;}
                    if(routine.hands_up(actor.bot)) {body.hands_up=1;return;}
                }
                if(actor.bot>=0 && mafio.active()) {
                    if(callouts.escorting(actor.bot)) {body.cuffed=1;return;}
                    if(mafio.surrendered(actor.bot)) {body.hands_up=1;return;}
                }
                const int weapon=actor.weapon>=0 ? actor.weapon : actor.armed ? 0 : -1;
                if(weapon<0 || weapon>=static_cast<int>(game::combat::weapon_count)) return;
                const auto id=static_cast<game::combat::WeaponId>(weapon);
                const auto gun=game::combat::gun_layout(id);
                body.hold=game::combat::definition(id).hold==game::combat::WeaponHold::Pistol ? characters::BodyHold::Pistol : characters::BodyHold::Shouldered;
                body.stock=gun.stock;body.support=gun.support;
                if(actor.state==characters::NpcState::Wander) body.aim_pitch=-.45F; // low ready while walking
            },
            [&](const characters::NpcInstance& actor,const characters::HeldGun& held) {
                if(held.held) {
                    const int weapon=actor.weapon>=0 ? actor.weapon : 0;
                    game::combat::CombatRenderer::draw_gun(held.grip,held.aim,held.up,static_cast<game::combat::WeaponId>(weapon),0,0,false);
                }
                if(held.hat) draw_hat(actor,held);
            });
        // Their muzzles flash as they fire, so you see who is shooting at you.
        // No tracer lines (real rounds are not seen in flight); the muzzle flash shows the shooter.
        for(const auto& tracer:br_bots.tracers()) if(tracer.life>.05F) DrawSphere(tracer.start,.1F,Color{255,222,150,235});
        for(const auto& tracer:police_tracers) if(tracer.life>.05F) DrawSphere(tracer.start,.1F,Color{255,222,150,235});

