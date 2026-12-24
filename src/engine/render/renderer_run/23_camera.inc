// Renderer::run(), part 23_camera: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // CAMERA POSITION
        // ====================================================

        environment_audio.update(player.position, player.grounded && !driving, !driving, verda_region);
        vehicle_audio.update(vehicles,verda_region,dt,vehicle_paused || environment_audio.muted(),environment_audio.volume(),&camera.position);
        {
            const bool radio_paused=vehicle_paused || pause_menu.is_open();
            if(!radio_paused) radio_clock+=dt;
            // What the breaks talk about: the island's hour, and La Verda Basballigo's latest result.
            int winner=-1,loser=-1,radio_hour=12;
            if(game_mode==game::GameMode::Explore && !island_life.empty()) {
                const double now=island_life.clock().minutes;
                radio_hour=static_cast<int>(island_life.clock().hour());
                double latest=-1;
                for(int i=0;i<static_cast<int>(league.fixtures().size());++i) {
                    const double pitch=league.first_pitch_at(i);
                    if(pitch>now) continue;
                    const auto& line=league.linescore(i);
                    if(pitch+line.length>now || pitch+line.length<latest) continue;
                    const auto& f=league.fixtures()[static_cast<std::size_t>(i)];
                    const int home=line.total(true),away=line.total(false);
                    if(home==away) continue;
                    latest=pitch+line.length;
                    winner=home>away ? f.home : f.away;loser=home>away ? f.away : f.home;
                }
            }
            car_radio.set_context(radio_hour,winner,loser);
            car_radio.update(vehicles.driver()!=nullptr && player_health.alive(),radio_clock,radio_paused ? 0.0F : dt);
#ifdef OUTLAND_REPAIRS
            const float gain=game_mode==game::GameMode::Explore && !vehicles.driver() && player_health.alive() ? jukeboxes.listen(shop_feet) : 0.F;
            auto& pub=jukeboxes.receiver;
            pub.set_context(radio_hour,winner,loser);
            pub.update(gain>0,radio_clock,radio_paused ? 0.F : dt);
            if(gain>0) radio_audio.update(pub,radio_paused,environment_audio.muted() ? 0.F : gain*environment_audio.volume()*settings.radio_volume);
            else
#endif
            radio_audio.update(car_radio,radio_paused,environment_audio.muted() ? 0.0F : environment_audio.volume()*settings.radio_volume);
        }

        // The camera punch of each shot fades in a blink; the climb itself is in player.pitch.
        recoil_pitch *= std::exp(-dt * 14.0F);
        recoil_yaw *= std::exp(-dt * 14.0F);
        const float shot_pitch = std::clamp(player.pitch + recoil_pitch, -1.2F, 1.15F);
        const float shot_yaw = player.yaw + recoil_yaw;
        const Vector3 look_direction{std::sin(shot_yaw) * std::cos(shot_pitch),
            std::sin(shot_pitch), std::cos(shot_yaw) * std::cos(shot_pitch)};
        const Vector3 gun_right{std::cos(shot_yaw), 0.0F, -std::sin(shot_yaw)};

#ifdef OUTLAND_STAIRS
        stair_motion.update(position_before_move,player.position,dt,player.grounded && player_health.alive() &&
            !driving && !swimming && !creator_flying && !riding_now && !vaulted && !player_health.downed());
#endif
#ifdef OUTLAND_STREETSCAPE
        // Low cover must intercept a waist-high ray but leave the sight line clear.
        const bool low=controls.crouch && !driving && !riding_now && !swimming && !creator_flying && !player_health.downed();
        bool steady=false;
        if(low && controls.aim && weapons.available() && player.grounded && movement_amount<.12F) {
            const auto obstacle=[&](float h) {
                const auto a=Vector3Add(player.position,{0,h-1,0});
                const auto b=Vector3Add(a,{std::sin(shot_yaw)*1.25F,0,std::cos(shot_yaw)*1.25F});
                const auto k=combat_world.trace_segment(a,b,false,false).kind;
                return k==game::combat::HitKind::Building || k==game::combat::HitKind::Vehicle ||
                       k==game::combat::HitKind::Structure || k==game::combat::HitKind::Tree;
            };
            steady=game::streetscape::supported(low,controls.aim,player.grounded,movement_amount,obstacle(.76F),obstacle(1.13F));
        }
        street_motion.stance(dt,low,steady);
        if(street_motion.near_door && !street_motion.previous_door && street_motion.reach<=0 && !controls.aim) street_motion.reach=.46F;
#endif
        const Vector3 head_position{
            player.position.x,
#ifdef OUTLAND_STREETSCAPE
            player.position.y + .75F - .60F*street_motion.crouch,
#else
            player.position.y + (controls.crouch ? 0.15F : 0.75F),
#endif
            player.position.z
        };

        const float desired_fov = controls.aim && !driving ? sight_fov : settings.field_of_view;
        camera.fovy += (desired_fov-camera.fovy) * (1.0F-std::exp(-dt*12.0F));
        // Through a scope (2x, 4x, sniper) the view is the scope itself, in either camera.
        const bool scoped=controls.aim && !driving && weapons.available() && game::combat::sight_info(sight).scope;
        // Aiming down sights, as in PUBG: in either camera the view moves to the eye behind the
        // gun's sights (iron sights, a red dot, a scope); a quick move, not a cut.
        const bool ads=controls.aim && !driving && weapons.available() && !creator_active;
        ads_view_blend+=((ads ? 1.0F : 0.0F)-ads_view_blend)*(1.0F-std::exp(-dt*16.0F));
        if(!ads && ads_view_blend<.02F) ads_view_blend=0;
        const bool ads_view=ads_view_blend>.85F;
        Vector3 view_origin=head_position;
#ifdef OUTLAND_STAIRS
        if(!controls.aim) view_origin.y+=stair_motion.eye;
        const float stair_blend=stair_motion.close;
#else
        constexpr float stair_blend=0.F;
#endif
        if (player.third_person && !scoped) {
            const float distance = 3.6F-1.4F*stair_blend;
            camera.position = Vector3Add(Vector3Subtract(view_origin, Vector3Scale(look_direction,distance)),
                Vector3Add(Vector3Scale(gun_right,-.7F+.5F*stair_blend), {0,.7F,0}));
            auto obstruction = combat_world.trace_segment(view_origin,camera.position,false,false);
            if (obstruction.hit()) {
                // Under an awning or a doorway's lintel: at shoulder height the way back is often clear.
                // (Pulled in along the high line instead, the camera ended up nose to the shop's sign.)
                const Vector3 low=Vector3Add(Vector3Subtract(view_origin,Vector3Scale(look_direction,distance)),
                    Vector3Add(Vector3Scale(gun_right,-.7F+.5F*stair_blend),{0,-.15F,0}));
                const auto low_hit=combat_world.trace_segment(view_origin,low,false,false);
                if(!low_hit.hit() || low_hit.fraction>obstruction.fraction+.15F) {camera.position=low;obstruction=low_hit;}
            }
            if (obstruction.hit()) {
                camera.position=Vector3Lerp(view_origin,camera.position,
                    std::max(0.0F,obstruction.fraction-.08F));
            }
#ifdef OUTLAND_STAIRS
            if(stair_blend>.05F)
                camera.position=game::stairs::clear_view(view_origin,camera.position,[&](Vector3 a,Vector3 b) {
                    return combat_world.trace_segment(a,b,false,false).hit();
                });
#endif
            // Shop signs are boards on the facade, not in the collision: the camera stops in front of
            // one instead of going through it (inside a shop, it showed the sign's back from 30 cm).
            for(const auto& sign:sign_renderer.signage().signs) {
                if(Vector3DistanceSqr(sign.position,view_origin)>12*12) continue;
                const Vector3 n{std::sin(sign.yaw),0,std::cos(sign.yaw)},side{n.z,0,-n.x};
                const float d0=Vector3DotProduct(Vector3Subtract(view_origin,sign.position),n);
                const float d1=Vector3DotProduct(Vector3Subtract(camera.position,sign.position),n);
                if((d0>0)==(d1>0) || std::abs(d0-d1)<1e-4F) continue;
                const float t=d0/(d0-d1);
                const Vector3 q=Vector3Lerp(view_origin,camera.position,t);
                if(std::abs(Vector3DotProduct(Vector3Subtract(q,sign.position),side))>sign.max_width*.5F+.3F || std::abs(q.y-sign.position.y)>1.2F) continue;
                camera.position=Vector3Lerp(view_origin,camera.position,std::max(0.0F,t-.12F));
            }
            camera.target=Vector3Add(view_origin,Vector3Scale(look_direction,25.0F));
            if(ads_view_blend>0) {
                const float k=ads_view_blend*ads_view_blend*(3-2*ads_view_blend);
                camera.position=Vector3Lerp(camera.position,view_origin,k);
                camera.target=Vector3Add(camera.position,look_direction);
            }
        } else {
            camera.position=view_origin;
            camera.target=Vector3Add(view_origin,look_direction);
        }

        // The drop: the camera rides behind the helicopter's door, then follows the jumper, further
        // back under the canopy so it is in the frame; it eases between them.
        if(dropping && skydiver.stage()!=game::aircraft::DiveStage::Landed) {
            using game::aircraft::DiveStage;
            const Vector3 view_dir{std::sin(player.yaw)*std::cos(player.pitch),std::sin(player.pitch),std::cos(player.yaw)*std::cos(player.pitch)};
            const bool aboard=skydiver.stage()==DiveStage::Aboard;
            const bool canopy=skydiver.stage()==DiveStage::Canopy;
            const Vector3 focus=aboard ? game::aircraft::helicopter_position(drop_fleet[static_cast<std::size_t>(drop_ride)],drop_clock) :
                Vector3Add(player.position,{0,canopy ? 2.6F*skydiver.canopy() : 0.3F,0});
            // Aboard, far enough back to see the helicopter; in freefall above the diver's back.
            const float back=aboard ? 48.0F : canopy ? 9.5F+3.5F*skydiver.canopy() : 7.0F;
            const float lift=aboard ? 14.0F : canopy ? 1.5F : 3.4F;
            const Vector3 wanted=Vector3Add(Vector3Subtract(focus,Vector3Scale(view_dir,back)),{0,lift,0});
            drop_camera=drop_camera_ready ? Vector3Lerp(drop_camera,wanted,1-std::exp(-dt*(aboard ? 10.0F : 7.0F))) : wanted;
            // Freefall shakes a little with speed.
            const float shake=skydiver.stage()==DiveStage::Freefall ? std::min(1.0F,-skydiver.velocity().y/60)*.06F : 0;
            const float t=static_cast<float>(GetTime());
            camera.position=Vector3Add(drop_camera,{shake*std::sin(t*31),shake*std::sin(t*27+1),shake*std::cos(t*29)});
            camera.target=Vector3Add(focus,Vector3Scale(view_dir,20));
            drop_camera_ready=true;
            camera.fovy+=((skydiver.stage()==DiveStage::Freefall ? settings.field_of_view+10.0F : settings.field_of_view)-camera.fovy)*(1-std::exp(-dt*3));
        } else drop_camera_ready=false;
        // High above the island the town draws further out, so the ground below reads.
        const float camera_height=camera.position.y-world::terrain::TerrainHeight::sample(camera.position.x,camera.position.z);
        // High in the drop the land is streamed farther (coarser) round the camera, and roads,
        // houses and trees reach out with it - never past its edge, or they hang in the sky.
        terrain_world.set_radius(dropping && camera_height>60 ? world::terrain::TerrainWorld::far_radius : world::terrain::TerrainWorld::ground_radius);
        const float draw_reach=dropping ? std::clamp(1+(camera_height-40)/280,1.0F,std::max(1.0F,(terrain_world.reach()-24)/340)) : 1.0F;

        if (game_mode == game::GameMode::DevLab && IsKeyPressed(KEY_T)) combat_world.reset_targets();
        combat_world.update(dt,game_mode == game::GameMode::DevLab);
        // Riding with the crew: in the passenger seat, the camera behind the car; out at the end.
        riding_now=false;
        if(const int ride=player_crew.ride_car().empty() ? -1 : vehicles.find(player_crew.ride_car());ride>=0) {
            const auto car=vehicles.vehicles()[static_cast<std::size_t>(ride)];
            const float a=car.yaw*DEG2RAD;
            const Vector3 passenger_side{-std::cos(a),0,std::sin(a)};
            if(player_crew.riding(bot_drivers) && player_health.alive()) {
                riding_now=true;
                player.position={car.position.x+passenger_side.x*.45F,car.position.y+1.2F,car.position.z+passenger_side.z*.45F};
                player.vertical_velocity=0;
            } else {
                Vector3 out{car.position.x+passenger_side.x*2.4F,0,car.position.z+passenger_side.z*2.4F};
                out.y=world::physics::WorldCollision::ground_height({out.x,car.position.y+2,out.z},car.position.y+2,verda_region);
                if(!std::isfinite(out.y)) out.y=world::terrain::TerrainHeight::sample(out.x,out.z);
                player.position=Vector3Add(out,{0,1,0});player.vertical_velocity=0;
                player_crew.end_ride(br_bots,bot_drivers,vehicles,verda_region);
                vehicle_renderer.reset_camera();
                if(player_health.alive()) {interaction_message="Here we are";interaction_remaining=3;}
            }
        } else if(!player_crew.ride_car().empty()) player_crew.end_ride(br_bots,bot_drivers,vehicles,verda_region);
        // Aboard La Levita: standing in the car, carried round with it (looking about as you like).
        if(train_ride.riding()) {
            if(player_health.alive()) {
                const auto place=train_ride.where(GetTime(),levita_street());
                player.position=Vector3Add(place.feet,{0,1,0});player.vertical_velocity=0;
            } else train_ride.leave();
        }
#ifdef OUTLAND_TOWBOAT
        // La trenŝipo at sea: on her after deck once aboard, their boat behind her on the line.
        if(towboat.out()) {
            const float sea_clock=vehicles.sea_time();
            if(towboat.update(dt,player.position,world::layout::sea_level,sea_clock)) sound_bus.emit(game::sound::SoundKind::Horn,towboat.position(),game::sound::radius::horn,0,match_time);
            if(towboat.aboard()) {
                player.position=Vector3Add(towboat.deck(),{0,1,0});player.vertical_velocity=0;swimming=false;
                if(towboat.towing_boat()) vehicles.place(verda_region,towboat_boat,towboat.tow(),towboat.tow_yaw());
            }
        }
        if(towboat.out()!=towboat_away) {
            // Her berth is empty (or not): nothing there to walk on or run into.
            towboat_away=towboat.out();
            for(auto& town:verda_region.runtime_settlements()) if(town.id==world::fora_haveno::id)
                for(auto& a:town.assets) if(a.model_path.ends_with("fora-haveno/city/towboat.glb")) a.collision=!towboat_away;
        }
        towboat_fade=std::max(0.0F,towboat_fade-dt*.8F);
#endif
        // On the bus: a seat halfway down, the camera behind the bus; off if it leaves the line.
        if(bus_ride>=0) {
            const bool ok=bus_ride<static_cast<int>(bus_line.buses().size()) && bus_line.buses()[static_cast<std::size_t>(bus_ride)].running &&
                          bus_line.buses()[static_cast<std::size_t>(bus_ride)].player && player_health.alive();
            if(ok && bus_line.player_arrived(bus_ride)) {
                // At the stop the bell was rung for (or the one for the waypoint): off.
                const std::string town=bus_line.stops()[static_cast<std::size_t>(bus_line.buses()[static_cast<std::size_t>(bus_ride)].next_stop)].town;
                const Vector3 at=bus_exit_point(bus_line,bus_ride,verda_region);
                bus_line.alight(bus_ride);
                player.position=Vector3Add(at,{0,1,0});player.vertical_velocity=0;
                bus_ride=-1;vehicle_renderer.reset_camera();
                interaction_message="Off the bus at "+town;interaction_remaining=3;
            } else if(ok) {
                const auto& bus=bus_line.buses()[static_cast<std::size_t>(bus_ride)];
                const float a=bus.yaw*DEG2RAD;
                player.position={bus.position.x-std::cos(a)*.6F-std::sin(a)*1.0F,bus.position.y+1.3F,bus.position.z+std::sin(a)*.6F-std::cos(a)*1.0F};
                player.vertical_velocity=0;
            } else {
                if(bus_ride<static_cast<int>(bus_line.buses().size())) {
                    const auto& bus=bus_line.buses()[static_cast<std::size_t>(bus_ride)];
                    bus_line.alight(bus_ride);
                    const float a=bus.yaw*DEG2RAD;
                    Vector3 at{bus.position.x-std::cos(a)*3.0F,0,bus.position.z+std::sin(a)*3.0F};
                    at.y=world::terrain::TerrainHeight::sample(at.x,at.z);
                    player.position=Vector3Add(at,{0,1,0});
                }
                bus_ride=-1;vehicle_renderer.reset_camera();
            }
        }
        {
            // A rig's trailer: the camera rides over it.
            float trailer=0;
            // (Only one it is towing: a dropped trailer left behind used to drag the camera back
            // to it, further and further as the rig drove away.)
            if(const auto* v=vehicles.driver();v && freight.hitched(v->id))
                for(const auto& t:freight.trailers())
                    if(t.vehicle==v->id) trailer=std::min(Vector3Distance({t.centre.x,0,t.centre.z},{v->position.x,0,v->position.z}),12.0F)*1.6F;
            if(const auto* v=vehicles.driver())
                if(const int i=towing.hitched_to(v->id);i>=0) {
                    const auto c=game::towing::pose(towing.trailers()[static_cast<std::size_t>(i)]).centre;
                    trailer=std::min(Vector3Distance({c.x,0,c.z},{v->position.x,0,v->position.z}),9.0F)*1.4F;
                }
            vehicle_renderer.set_trailer(trailer);
        }
        if(vehicles.driver())vehicle_renderer.camera(camera,vehicles,verda_region,dt,vehicle_orbit,vehicle_pitch,combat_world);
        else if(bus_ride>=0) vehicle_renderer.camera(camera,vehicles,verda_region,dt,vehicle_orbit,vehicle_pitch,combat_world,bus_line.buses()[static_cast<std::size_t>(bus_ride)].vehicle);
        else if(riding_now) vehicle_renderer.camera(camera,vehicles,verda_region,dt,vehicle_orbit,vehicle_pitch,combat_world,player_crew.ride_car());
#ifdef OUTLAND_TOWBOAT
        if(towboat.aboard()) {
            // Off her quarter, looking where the player looks.
            const Vector3 focus=towboat.point({0,3,-3});
            const Vector3 way{std::sin(player.yaw)*std::cos(player.pitch),std::sin(player.pitch),std::cos(player.yaw)*std::cos(player.pitch)};
            camera.position=Vector3Subtract(focus,Vector3Scale(way,17));
            camera.position.y=std::max(camera.position.y,world::layout::sea_level+1.2F);
            camera.target=focus;
        }
#endif
        const Vector3 camera_direction=Vector3Normalize(Vector3Subtract(camera.target,camera.position));

#ifdef OUTLAND_DEV_TOOLS
        {
            if(!creator_active) input_system.set_arrows_reserved(false);
            if (creator_active) {
                const bool desktop_build=!touch_ui && mouse_captured && !creator_touch_ui.inventory_open() && !dev_modal && IsWindowFocused();
                creator_controller.update(
                    verda_region,
                    camera.position,
                    camera_direction,
                    touch_ui && !creator_touch_ui.inventory_open() && !dev_modal && IsWindowFocused()
                );
                bool desktop_edit=false;
                builder_cursor_on=false;
                auto& build_state=creator_controller.state();
                if(desktop_build && IsKeyPressed(KEY_T)) {
                    build_state.build_tool=static_cast<creator::BuildTool>((static_cast<int>(build_state.build_tool)+1)%3);
                    build_state.road_open=false;builder_stroke=false;creator_controller.clear_selection();
                }
                if(!desktop_build) builder_stroke=false;
                if(desktop_build && build_state.build_tool!=creator::BuildTool::Place) {
                    creator_controller.hide_preview();creator_controller.clear_selection();
                    auto& state=build_state;
                    if(IsKeyPressed(KEY_F)) {state.flying=!state.flying;state.noclip=state.flying;}
                    // Where the crosshair meets the land (objects don't stop it).
                    {
                        const Vector3 from=camera.position,dir=camera_direction;
                        float previous=from.y-world::terrain::TerrainHeight::sample(from.x,from.z);
                        for(float d=.5F;d<=220;d+=.5F) {
                            const Vector3 p=Vector3Add(from,Vector3Scale(dir,d));
                            const float above=p.y-world::terrain::TerrainHeight::sample(p.x,p.z);
                            if(previous>=0 && above<=0) {
                                const Vector3 q=Vector3Add(from,Vector3Scale(dir,d-.5F+.5F*previous/std::max(.0001F,previous-above)));
                                builder_cursor={q.x,world::terrain::TerrainHeight::sample(q.x,q.z),q.z};builder_cursor_on=true;break;
                            }
                            previous=above;
                        }
                    }
                    const float wheel=GetMouseWheelMove();
                    if(state.build_tool==creator::BuildTool::Terrain) {
                        if(wheel!=0) state.brush=(state.brush+(wheel<0 ? 1 : -1)+creator::brush_count)%creator::brush_count;
                        for(int k=0;k<9;++k) if(IsKeyPressed(KEY_ONE+k)) state.brush=k;
                        if(IsKeyPressed(KEY_RIGHT_BRACKET)) state.brush_radius=std::min(40.0F,state.brush_radius+(state.brush_radius<6 ? 1.0F : 2.0F));
                        if(IsKeyPressed(KEY_LEFT_BRACKET)) state.brush_radius=std::max(1.0F,state.brush_radius-(state.brush_radius<=6 ? 1.0F : 2.0F));
                        const bool left=IsMouseButtonDown(MOUSE_BUTTON_LEFT),right=IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && state.brush<2;
                        if(!left && !right) builder_stroke=false;
                        else if(builder_cursor_on) {
                            if(!builder_stroke) {creator_session.begin_stroke(verda_region);builder_stroke=true;builder_flatten_to=builder_cursor.y;}
                            using Edits=world::terrain::TerrainEdits;
                            const float x=builder_cursor.x,z=builder_cursor.z,r=state.brush_radius,step=std::min(dt,.1F);
                            bool changed=false;
                            switch(state.brush) {
                                case 0: changed=Edits::raise(x,z,r,(right ? -1.5F : 1.5F)*step);break;
                                case 1: changed=Edits::raise(x,z,r,(right ? 1.5F : -1.5F)*step);break;
                                case 2: changed=Edits::flatten(x,z,r,builder_flatten_to,6*step);break;
                                case 3: changed=Edits::smooth(x,z,r,5*step);break;
                                case 4: changed=Edits::restore(x,z,r,3*step);break;
                                default: changed=Edits::paint(x,z,r,static_cast<world::terrain::Ground>(state.brush-creator::shape_brushes+1));break;
                            }
                            if(changed) creator_session.stroke_changed();
                        }
                    } else {
                        // Roads: click a point, then the next; each pair is a road, the chain goes on.
                        if(wheel!=0) state.road_kind=(state.road_kind+(wheel<0 ? 1 : -1)+3)%3;
                        if(IsKeyPressed(KEY_RIGHT_BRACKET)) state.road_width=std::min(16.0F,state.road_width+1);
                        if(IsKeyPressed(KEY_LEFT_BRACKET)) state.road_width=std::max(3.0F,state.road_width-1);
                        if(IsKeyPressed(KEY_G)) state.road_grade=!state.road_grade;
                        if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) state.road_open=false;
                        if(builder_cursor_on) builder_cursor=creator_controller.snap_road_point(verda_region,builder_cursor);
                        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && builder_cursor_on) {
                            if(!state.road_open) {builder_road_from=builder_cursor;state.road_open=true;}
                            else if(std::hypot(builder_cursor.x-builder_road_from.x,builder_cursor.z-builder_road_from.z)<2) {builder_note="Too short - pick a point further on";builder_note_time=2;}
                            else {
                                const Vector3 a=builder_road_from,b=builder_cursor;
                                const bool laid=creator_session.edit(verda_region,[&]{return creator_controller.lay_road(verda_region,a,b,state.road_kind,state.road_width,state.road_grade);});
                                if(laid) {
                                    builder_road_from={b.x,world::terrain::TerrainHeight::sample(b.x,b.z),b.z};
                                    foliage_system.invalidate();world::physics::WorldCollision::invalidate_index();
                                }
                            }
                        }
                    }
                }
                if(desktop_build && build_state.build_tool==creator::BuildTool::Place) {
                    // Minecraft-style: the ghost sits where the crosshair lands; right click places it,
                    // left click removes what the crosshair is on, middle click takes it in hand.
                    const Ray aim{camera.position,camera_direction};
                    creator_controller.aim_preview(verda_region,aim);
                    auto& state=build_state;
                    if(IsKeyPressed(KEY_R)) creator_controller.rotate_preview(IsKeyDown(KEY_LEFT_SHIFT) ? -state.rotation_step() : state.rotation_step());
                    if(IsKeyPressed(KEY_G)) state.grid_step=state.grid_step<=0 ? 1.0F : state.grid_step<1.5F ? 1.5F : 0.0F;
                    if(IsKeyPressed(KEY_RIGHT_BRACKET)) state.placement_height+=state.height_step();
                    if(IsKeyPressed(KEY_LEFT_BRACKET)) state.placement_height-=state.height_step();
                    if(IsKeyPressed(KEY_BACKSLASH)) state.placement_height=0;
                    if(IsKeyPressed(KEY_F)) {state.flying=!state.flying;state.noclip=state.flying;}
                    if(IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
                        if(creator_controller.pick_asset(verda_region,aim)) {builder_note=std::string("Picked: ")+creator_controller.selected_asset()->name;builder_note_time=2.5F;}
                    }
                    if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                        if(!creator_controller.preview().valid) {builder_note="Nothing to build on there - aim at the ground or an object";builder_note_time=2.5F;}
                        else if(creator_controller.preview().blocked) {builder_note="Blocked - something is in the way";builder_note_time=2.5F;}
                        else {creator_controller.clear_selection();desktop_edit=creator_session.edit(verda_region,[&]{return creator_controller.place_selected(verda_region);});}
                    }
                    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && creator_controller.select_target(verda_region,aim.position,aim.direction))
                        desktop_edit=creator_session.edit(verda_region,[&]{return creator_controller.delete_selected(verda_region);});
                    // Keep the thing under the crosshair outlined, so a left click is no surprise.
                    // (The inspector holds on to what it shows until the mouse moves, so sliding one
                    // of two things in the same place doesn't jump to the other.)
                    const bool held=builder_inspect && creator_controller.selection().valid() && Vector2Length(GetMouseDelta())<.5F;
                    if(!desktop_edit) {if(!held) creator_controller.select_target(verda_region,aim.position,aim.direction);}
                    else creator_controller.clear_selection();
                    // The inspector: I shows what the crosshair is on; the arrows slide it (the way
                    // you face), PAGE UP / DOWN lift it, , and . turn it. ALT: bigger steps.
                    if(IsKeyPressed(KEY_I)) builder_inspect=!builder_inspect;
                    input_system.set_arrows_reserved(builder_inspect && creator_controller.selection().valid());
                    if(builder_inspect && creator_controller.selection().valid()) {
                        const bool big=IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);   // (SHIFT flies down)
                        const float step=big ? 1.0F : .1F;
                        Vector3 forward{camera_direction.x,0,camera_direction.z};
                        if(std::fabs(forward.x)>std::fabs(forward.z)) forward={forward.x>0 ? 1.0F : -1.0F,0,0};
                        else forward={0,0,forward.z>0 ? 1.0F : -1.0F};
                        const Vector3 right{-forward.z,0,forward.x};
                        Vector3 by{};
                        if(IsKeyPressed(KEY_UP)) by=Vector3Scale(forward,step);
                        if(IsKeyPressed(KEY_DOWN)) by=Vector3Scale(forward,-step);
                        if(IsKeyPressed(KEY_RIGHT)) by=Vector3Scale(right,-step);
                        if(IsKeyPressed(KEY_LEFT)) by=Vector3Scale(right,step);
                        if(IsKeyPressed(KEY_PAGE_UP)) by.y=step;
                        if(IsKeyPressed(KEY_PAGE_DOWN)) by.y=-step;
                        bool changed=false;
                        if(Vector3Length(by)>0) changed=creator_session.edit(verda_region,[&]{return creator_controller.nudge_selected(verda_region,by);});
                        const float turn=IsKeyPressed(KEY_PERIOD) ? 1.0F : IsKeyPressed(KEY_COMMA) ? -1.0F : 0.0F;
                        if(turn!=0) changed=creator_session.edit(verda_region,[&]{return creator_controller.rotate_selected(verda_region,turn*(big ? 45.0F : 5.0F));});
                        if(changed) {foliage_system.invalidate();world::physics::WorldCollision::invalidate_index();}
                    }
                    if(desktop_edit) {foliage_system.invalidate();world::physics::WorldCollision::invalidate_index();}
                }

                if(creator_touch_ui.actions().world_pointer)creator_touch_ui.resolve_world_press(creator_controller,verda_region,
                    GetScreenToWorldRayEx(creator_touch_ui.actions().world_point,camera,screen_width,screen_height));
                const auto& action=creator_touch_ui.actions();
                if(action.select)creator_controller.select_target(verda_region,camera.position,camera_direction);
                (void)desktop_edit;
                if(action.place && creator_session.edit(verda_region,[&]{return creator_controller.place_selected(verda_region);}))creator_controller.clear_selection();
                if(action.move)creator_session.edit(verda_region,[&]{return creator_controller.move_selected(verda_region);});
                if(action.duplicate)creator_session.edit(verda_region,[&]{return creator_controller.duplicate_selected(verda_region);});
                if(action.erase)creator_session.edit(verda_region,[&]{return creator_controller.delete_selected(verda_region);});
                if(action.rotate) {
                    const float step=creator_controller.state().rotation_step();
                    if(creator_controller.selection().valid())creator_session.edit(verda_region,[&]{return creator_controller.rotate_selected(verda_region,step);});
                    else creator_controller.rotate_preview(step);
                }
                // Building purposes (Explore's homes, shops, pubs...): USE button, U / Shift+U.
                if(action.purpose || (IsKeyPressed(KEY_U) && creator_controller.selection().valid())) {
                    const int direction=IsKeyDown(KEY_LEFT_SHIFT) ? -1 : 1;
                    creator_session.edit(verda_region,[&]{return creator_controller.cycle_selected_purpose(verda_region,direction);});
                }
                {
                    bool applicable=false;
                    const auto purpose=creator_controller.selected_purpose(verda_region,applicable);
                    creator_touch_ui.set_purpose_label(applicable ? std::string("USE: ")+world::building_purpose_name(purpose) : std::string());
                }
                if(action.undo){creator_session.undo(verda_region);creator_controller.clear_selection();}
                if(action.redo){creator_session.redo(verda_region);creator_controller.clear_selection();}
                if(action.save)creator_session.save(verda_region);
                if(action.export_world) {
                    if(creator_session.export_world(verda_region))TraceLog(LOG_INFO,"World exported to %s",creator_session.export_path().c_str());
                }
                if(action.load){creator_session.load(verda_region);creator_controller.clear_selection();}
                if(action.place || action.move || action.duplicate || action.erase || action.rotate || action.undo || action.redo || action.load) {
                    foliage_system.invalidate();world::physics::WorldCollision::invalidate_index();
                }
                vehicle_dirty|=vehicles.reconcile(verda_region);
                creator_touch_ui.set_status(builder_note_time>0 ? builder_note : creator_session.status());
                builder_note_time=std::max(0.0F,builder_note_time-dt);

            }
        }
#endif
        {
            // The builder moved or painted the land: the chunks over it are built again (while a
            // brush is held, a few times a second rather than every frame).
            terrain_flush=std::max(0.0F,terrain_flush-dt);
            float x0=0,z0=0,x1=0,z1=0;
            if((!builder_stroke || terrain_flush<=0) && world::terrain::TerrainEdits::take_dirty(x0,z0,x1,z1)) {
                terrain_world.rebuild_area(x0,z0,x1,z1);foliage_system.invalidate();terrain_flush=.15F;
            }
        }
#ifdef OUTLAND_DEV_TOOLS
        if(game_mode==game::GameMode::DevLab && vehicle_dirty)creator_session.runtime_changed();
        creator_session.update(dt,verda_region);
#endif
        vehicle_save_timer+=dt;
        if(vehicle_save_timer>=2) {save_vehicles();vehicle_save_timer=0;}
        const Vector3 far_point=Vector3Add(camera.position,Vector3Scale(camera_direction,500.0F));
        const auto aimed_hit=combat_world.trace_segment(camera.position,far_point);
        const Vector3 aim_point=aimed_hit.hit() ? aimed_hit.position : far_point;
