// Renderer::run(), part 20_movement: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
#ifdef OUTLAND_DEV_TOOLS
        // ====================================================
        // DEV LAB
        // ====================================================

        if (
            game_mode ==
            game::GameMode::DevLab
        ) {


            if (
                dev_lab.teleport_requested()
            ) {
#ifdef OUTLAND_DEV_TOOLS
                previous_location=player.position;has_previous_location=true;
#endif
                vehicles.leave_session();vehicle_renderer.reset_camera();
                player.position =
                    dev_lab.spawn_position(verda_region);

                player.vertical_velocity =
                    0.0F;

                player.grounded =
                    true;

                dev_lab.clear_teleport();
            }
        }

#endif
        // ====================================================
        // VIEW MODE
        // ====================================================

        // At the wheel, VIEW (V) swaps the chase camera for the cab view; on foot, third person
        // for first. On a touch screen, a tap on the speedometer does it at the wheel (no extra
        // button over the road).
        if (controls.toggle_view) {
            if(vehicles.driver()) vehicle_renderer.set_cab(!vehicle_renderer.cab());
            else player.third_person=!player.third_person;
        }
        if(vehicles.driver() && touch_ui) {
            static std::vector<int> touches_before;
            std::vector<int> touches_now;
            const Vector2 dial{screen_width*.42F,screen_height-92.0F};
            for(int i=0;i<outland::input::touch_count();++i) {
                const int id=outland::input::touch_id(i);
                touches_now.push_back(id);
                if(std::find(touches_before.begin(),touches_before.end(),id)==touches_before.end() &&
#ifdef OUTLAND_WAYFINDER
                   (game_mode==game::GameMode::Explore && !lan_match && !vehicles.boat(vehicles.driver()->id) ?
                    CheckCollisionPointRec(outland::input::touch_position(i),game::wayfinder::dashboard(screen_width,screen_height)) :
                    Vector2Distance(outland::input::touch_position(i),dial)<70))
#else
                   Vector2Distance(outland::input::touch_position(i),dial)<70)
#endif
                   vehicle_renderer.set_cab(!vehicle_renderer.cab());
            }
            touches_before=std::move(touches_now);
        }

        // ====================================================
        // SIGHTS
        // ====================================================

        // Red dots and scopes in the bag mount on guns (one gun per copy); a newly found optic goes
        // on a gun still wearing irons, and X (or SIGHT) changes the held gun's. The Dev Lab has all.
        const bool optics_unlimited=game_mode==game::GameMode::DevLab;
        const game::combat::SightMounts::Owned sights_owned=[&](game::combat::Sight optic) {
            return optics_unlimited ? 99 : loot_session.inventory().count(std::string(game::combat::sight_info(optic).item));
        };
        if(weapons.available()) {
            sight_mounts.validate(sights_owned);
            for(std::size_t i=0;i<game::combat::attachments.size();++i) {
                const int held_now=sights_owned(game::combat::attachments[i]);
                if(held_now>sight_seen[i] && !optics_unlimited)
                    sight_mounts.acquire(game::combat::attachments[i],weapons.selected(),
                        [&](game::combat::WeaponId id){return loot_session.inventory().owns_weapon(item_registry,id);},sights_owned);
                sight_seen[i]=held_now;
            }
            if(controls.sight && !driving && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open())) sight_mounts.cycle(weapons.selected(),sights_owned);
        }
        const auto sight=weapons.available() ? sight_mounts.mounted(weapons.selected()) : game::combat::Sight::Iron;
        const float sight_fov=weapons.available() ? game::combat::sight_fov(weapons.selected(),sight) : settings.field_of_view;

        // ====================================================
        // CAMERA LOOK
        // ====================================================

        // Touch aim assist (as phones get in PUBG and Fortnite): with an enemy near the crosshair
        // the look slows, and while aiming or firing the sight drifts gently onto them. Walls hide
        // them from it; mouse players get none.
        float assist=1.0F;
        if (settings.aim_assist && (input_system.touch_device() || input_system.pad_active()) && !driving && weapons.available() && player_health.alive() && !creator_active) {
            const Vector3 eye{player.position.x,player.position.y+.75F,player.position.z};
            const Vector3 view{std::sin(player.yaw)*std::cos(player.pitch),std::sin(player.pitch),std::cos(player.yaw)*std::cos(player.pitch)};
            float best=1e9F;Vector3 best_dir{};
            for(const auto& a:npcs.actors()) {
                if(a.state==characters::NpcState::Dead || a.health<=0) continue;
                const bool hostile=(a.bot>=0 && krimulo_hostile(a.bot)) || a.pool==characters::CharacterPool::Hostile || a.pool==characters::CharacterPool::Creature ||
                    (a.police && a.state==characters::NpcState::Chase);
                if(!hostile) continue;
                const Vector3 chest{a.position.x,a.position.y+1.25F,a.position.z};
                const Vector3 to=Vector3Subtract(chest,eye);
                const float distance=Vector3Length(to);
                if(distance<1 || distance>90) continue;
                const Vector3 dir=Vector3Scale(to,1/distance);
                const float angle=std::acos(std::clamp(Vector3DotProduct(view,dir),-1.0F,1.0F));
                const float cone=(controls.aim ? 4.0F : 7.0F)*DEG2RAD+std::atan(.45F/distance);
                if(angle>cone || angle>=best) continue;
                if(combat_world.trace_segment(eye,chest,false,false,false).hit()) continue;
                best=angle;best_dir=dir;
            }
            if(best<1e8F) {
                assist=.55F;
                if(controls.aim || controls.fire) {
                    const float yaw_to=std::atan2(best_dir.x,best_dir.z), pitch_to=std::asin(std::clamp(best_dir.y,-1.0F,1.0F));
                    const float pull=std::min(1.0F,dt*2.2F);
                    player.yaw+=std::remainder(yaw_to-player.yaw,2*PI)*pull;
                    player.pitch+=(pitch_to-player.pitch)*pull;
                }
            }
        }
        // Aiming down sights slows the look in proportion to the zoom, as scopes do, and by the
        // player's aiming sensitivity. Mouse and swipes turn by how far they moved (look_dx/dy);
        // the Creator's look stick turns at a rate.
        const float aim_factor =
            (controls.aim && !driving ? std::min(1.0F, sight_fov / settings.field_of_view) * settings.aim_sensitivity : 1.0F) * assist;
        const float look_speed =
            input_system
                .layout()
                .look_sensitivity *
            aim_factor;

        player.yaw -=
            controls.look_x *
            look_speed *
            dt +
            controls.look_dx * aim_factor;

        player.pitch -=
            controls.look_y *
            look_speed *
            dt +
            controls.look_dy * aim_factor;

        player.pitch =
            std::clamp(
                player.pitch,
                -1.2F,
                1.0F
            );

        // ====================================================
        // MOVEMENT DIRECTIONS
        // ====================================================

        const Vector3 forward{
            std::sin(player.yaw),
            0.0F,
            std::cos(player.yaw)
        };

        const Vector3 right{
            -std::cos(player.yaw),
            0.0F,
            std::sin(player.yaw)
        };

        bool creator_flying=false;
#ifdef OUTLAND_DEV_TOOLS
        creator_flying=creator_active && creator_controller.state().flying;
#endif
        const Vector3 position_before_move=player.position;
        const float speed = creator_flying ? (IsKeyDown(KEY_LEFT_CONTROL) && !touch_ui ? 36.0F : 12.0F):swimming ? walk_speed * (controls.sprint ? .72F : .5F) : player_health.downed() ? walk_speed * game::lan::SquadRevive::crawl : controls.crouch ? walk_speed * 0.45F : controls.aim ? walk_speed * 0.55F :
                            controls.sprint ? sprint_speed : walk_speed;

        Vector3 movement =
            Vector3Add(
                Vector3Scale(
                    forward,
                    -controls.move_y
                ),
                Vector3Scale(
                    right,
                    controls.move_x
                )
            );

        const float movement_strength =
            Vector3Length(movement);

        if (
            movement_strength >
            0.01F && !driving
        ) {
            /*
             * Preserve analog stick magnitude.
             *
             * Only clamp movement when combined inputs
             * exceed the valid unit-vector range.
             */
            if (
                movement_strength >
                1.0F
            ) {
                movement =
                    Vector3Scale(
                        movement,
                        1.0F /
                        movement_strength
                    );
            }

            const Vector3 desired_position =
                Vector3Add(
                    player.position,
                    Vector3Scale(
                        movement,
                        speed * dt
                    )
                );

#ifdef OUTLAND_STAIRS
            if(player.grounded && !creator_flying && !swimming && !driving && !riding_now)
                player.position=game::stairs::walk(player.position,desired_position,verda_region,stair_motion.remaining>0);
            else
#endif
            player.position = creator_flying ? desired_position :
                world::physics::WorldCollision::
                    resolve_player_body(
                        player.position,
                        desired_position,
                        player.position.y - 1.0F,
                        verda_region,
                        0.45F
                    );
        }

        // ====================================================
        // WINDOW VAULT
        // ====================================================
        //
        // JUMP near a real window opening performs an
        // intentional vault to the opposite side.
        //
        // The collision system determines whether the player
        // is aligned with and facing a valid window.

        bool vaulted = false;
        // The sea: whatever is under the water, a body floats with its feet swim_depth down.
        const auto swim_floor=[&](float ground) {
            return verda_region.coastal_layout() ? std::max(ground,world::layout::sea_level-game::vehicles::VehicleSystem::swim_depth) : ground;
        };
        // Swimming, JUMP climbs out onto a quay, a jetty or the breakwater in front (a ladder's
        // height at most), else it's a kick and nothing more.
        const bool kicking=swimming;   // (in the water JUMP never jumps)
        if (swimming && !driving && !creator_flying && controls.jump) {
            // Try straight ahead first, then the nearer edges of angled docks.
            for (const float offset : {0.0F, -.42F, .42F}) {
              if (!swimming) break;
              for (const float reach : {.65F, 1.05F, 1.45F, 1.9F}) {
                const float side=offset*reach, along=reach*std::sqrt(1-offset*offset);
                const Vector3 at{player.position.x+forward.x*along+right.x*side,0,player.position.z+forward.z*along+right.z*side};
                const float top=world::layout::sea_level+4.6F;
                const float floor=world::physics::WorldCollision::ground_height({at.x,top,at.z},top,verda_region,.5F);
                if (!std::isfinite(floor) || floor<world::layout::sea_level || floor>top) continue;
                if (world::physics::WorldCollision::body_blocked({at.x,floor+1,at.z},floor,verda_region,.4F)) continue;
                player.position={at.x,floor+1.0F,at.z};
                player.vertical_velocity=0;player.grounded=true;swimming=false;
                interaction_message="You climb out";interaction_remaining=1.5F;
#ifdef OUTLAND_STREETSCAPE
                street_motion.start_climb(Vector3Subtract(position_before_move,{0,1,0}),Vector3Subtract(player.position,{0,1,0}));
#endif
                break;
              }
            }
        }
        if (!driving && !creator_flying && controls.jump && player.grounded && !kicking) {
            Vector3 vault_landing{};

            const Vector3 vault_forward{
                forward.x,
                0.0F,
                forward.z
            };

            if (
                world::physics::WorldCollision::
                    window_vault_target(
                        player.position,
                        vault_forward,
                        verda_region,
                        vault_landing
                    ) ||
                world::physics::WorldCollision::
                    mesh_vault_target(
                        player.position,
                        player.position.y - 1.0F,
                        vault_forward,
                        verda_region,
                        vault_landing
                    )
            ) {
                player.position.x =
                    vault_landing.x;

                player.position.z =
                    vault_landing.z;

                // Snap onto the ground (terrain or building floor) on the destination side; over
                // a parapet, with nothing behind it, it's a fall.
                const float landing_ground=world::physics::WorldCollision::ground_height(
                    player.position,player.position.y-1.0F,verda_region);
                player.grounded=player.position.y-1.0F-landing_ground<=0.6F;
                if(player.grounded) player.position.y=landing_ground+1.0F;

                // Cancel vertical jump velocity so vaulting
                // does not immediately launch the player.
                player.vertical_velocity = 0.0F;
                vaulted = true;
#ifdef OUTLAND_STREETSCAPE
                street_motion.start_climb(Vector3Subtract(position_before_move,{0,1,0}),Vector3Subtract(player.position,{0,1,0}));
#endif
            }
        }

        // ====================================================
        // TERRAIN FOLLOW
        // ====================================================

        if (!creator_flying && player.grounded) {
            // Terrain, model floors and stairs (up to a 0.5 m step). Walking off a floor falls.
            const float ground =
                swim_floor(world::physics::WorldCollision::ground_height(
                    player.position,
                    player.position.y - 1.0F,
                    verda_region
                ));
            if (player.position.y - 1.0F - ground > 0.6F) {
                player.grounded = false;
                player.vertical_velocity = 0.0F;
            } else {
                player.position.y = ground + 1.0F;
            }
        }

        const float movement_amount =
            std::clamp(
                std::sqrt(
                    controls.move_x *
                    controls.move_x +
                    controls.move_y *
                    controls.move_y
                ),
                0.0F,
                1.0F
            );

        // ====================================================
        // JUMP + GRAVITY
        // ====================================================

        if (
            !creator_flying && controls.jump && !vaulted &&
            player.grounded && !kicking
        ) {
            player.vertical_velocity =
                jump_speed;

            player.grounded =
                false;
        }

        if (!creator_flying && !player.grounded) {
            const float feet_before = player.position.y - 1.0F;

            player.vertical_velocity -=
                gravity * dt;

            player.position.y +=
                player.vertical_velocity *
                dt;

            const float terrain_ground =
                swim_floor(world::physics::WorldCollision::landing_height(
                    player.position,
                    feet_before,
                    player.position.y - 1.0F,
                    verda_region
                ));

            const float player_ground_y =
                terrain_ground + 1.0F;

            if (
                player.position.y <=
                player_ground_y
            ) {
                player.position.y =
                    player_ground_y;

                // A hard landing thuds and is felt (in the water, a splash).
                if (player.position.y - 1.0F > world::layout::sea_level - game::vehicles::VehicleSystem::swim_depth + .05F || !verda_region.coastal_layout()) {
                    gun_audio.land(-player.vertical_velocity);
                    haptics.land(-player.vertical_velocity);
                } else if (-player.vertical_velocity > 4) {
                    interaction_message="Splash!";interaction_remaining=1.2F;
                }

                player.vertical_velocity =
                    0.0F;

                player.grounded =
                    true;
            }
        }

        // Swimming: afloat in water over the feet's depth, not in a boat.
        {
            const bool was=swimming;
            swimming=verda_region.coastal_layout() && !vehicles.driver() && !creator_flying && player.grounded &&
                     player.position.y-1.0F<world::layout::sea_level-game::vehicles::VehicleSystem::swim_depth+.05F &&
                     world::physics::WorldCollision::ground_height(player.position,player.position.y-1.0F,verda_region)<world::layout::sea_level-game::vehicles::VehicleSystem::swim_depth;
            if(swimming) {
                const float effort=std::min(movement_strength,1.0F);
                ripple_delay-=dt;
                for(auto& ring:swim_wake) ring.age+=dt;
                if(ripple_delay<=0) {
                    auto& ring=*std::max_element(swim_wake.begin(),swim_wake.end(),
                        [](const Ripple& a,const Ripple& b){return a.age<b.age;});
                    ring={{player.position.x,world::layout::sea_level+.035F,player.position.z},0};
                    ripple_delay=effort<.05F ? .85F : controls.sprint ? .18F : .28F;
                }
                swim_cycle=std::fmod(swim_cycle+dt*(.48F+effort*(controls.sprint ? .66F : .32F)),1.0F);
            }
            else {ripple_delay=0;swim_wake={};}
            if(swimming && !was && swim_hint<=0) {
                interaction_message=touch_ui ? "SPRINT to swim faster | JUMP by a quay to climb out" : "SHIFT to swim faster | JUMP by a quay to climb out";
                interaction_remaining=4;swim_hint=60;
            }
            swim_hint=std::max(0.0F,swim_hint-dt);
        }
        // Sitting in the stands at a ballpark: stay put (look round as you like).
        if(stand_seat.on) {player.position={stand_seat.at.x,stand_seat.at.y+.55F,stand_seat.at.z};player.vertical_velocity=0;player.grounded=true;}
#ifdef OUTLAND_DEV_TOOLS
        if(creator_flying) {
            if(IsWindowFocused() && !creator_touch_ui.inventory_open())player.position.y+=creator_touch_ui.actions().fly_vertical*speed*dt;
            player.vertical_velocity=0;player.grounded=false;player.third_person=false;
        }
#endif
        if(vehicles.driver()){player.position=boat_fish ? boat_fish_at : Vector3Add(vehicles.seat(verda_region),{0,1,0});player.vertical_velocity=0;player.grounded=false;}
        // ====================================================
        // THE DROP: aboard, in freefall, under the canopy
        // ====================================================
        if(dropping) {
            using game::aircraft::DiveStage;
            const bool drop_paused=pause_menu.is_open() || mode_session.terminal() || !IsWindowFocused();
            if(!drop_paused) drop_clock+=dt;
            if(skydiver.stage()==DiveStage::Aboard) {
                // At the helicopter's open door. RELOAD (R / LOAD) moves to the next helicopter while
                // they are all still out over the sea; JUMP leaves; nobody rides past the last land.
                if(!drop_paused && drop_switch && drop_clock<switch_window && drop_fleet.size()>1) {
                    drop_ride=(drop_ride+1)%static_cast<int>(drop_fleet.size());
                    const auto& next=drop_fleet[static_cast<std::size_t>(drop_ride)];
                    player.yaw=std::atan2(next.direction.x,next.direction.z);
                    interaction_message=TextFormat("Boarded helicopter %d: %s",drop_ride+1,game::aircraft::heading_name(next.heading));
                    interaction_remaining=2.5F;
                }
                const auto& ride=drop_fleet[static_cast<std::size_t>(drop_ride)];
                player.position=game::aircraft::helicopter_door(ride,drop_clock);
                if(!drop_paused && ((drop_action && drop_clock>1.5F) || drop_clock>=game::aircraft::last_jump_time(ride))) {
                    skydiver.jump(player.position,Vector3Scale(ride.direction,ride.speed*.6F),player.yaw);
                    haptics.land(10);
                }
            } else if(skydiver.airborne() && !drop_paused) {
                dive_input.yaw=player.yaw;dive_input.pitch=player.pitch;dive_input.deploy=drop_action;
                const Vector3 body=skydiver.position();
                const float below=world::physics::WorldCollision::ground_height(body,body.y-1.0F,verda_region);
                // The sea has no floor to land on: treat the water as the ground.
                skydiver.update(dt,dive_input,std::max(below,world::layout::sea_level+.3F));
                player.position=skydiver.position();
                if(skydiver.opened_now()) {gun_audio.chute_open();haptics.explosion(25);}
                if(skydiver.landed_now()) {
                    gun_audio.land(std::max(5.0F,skydiver.landing_speed()));haptics.land(9);
                    player.grounded=true;
                    interaction_message="Landed. Find a gun, the circle is coming.";interaction_remaining=3.5F;
                }
            }
            if(skydiver.stage()!=DiveStage::Landed) {player.vertical_velocity=0;player.grounded=false;}
            // Bots touch down where they planned and come to life.
            for(std::size_t i=0;i<bot_jumps.size() && i<bot_landed.size();++i)
                if(!bot_landed[i] && drop_clock>=bot_jumps[i].land_time) {bot_landed[i]=1;br_bots.set_mounted(bot_jumps[i].bot,false);}
            drop_flying=drop_clock<game::aircraft::last_jump_time(drop_fleet)+game::aircraft::flight_linger;
            const bool all_down=std::all_of(bot_landed.begin(),bot_landed.end(),[](char landed){return landed!=0;});
            if(drop_drivers_pending && all_down) {
                // Down on the ground: some of them find a car and drive in toward the zone.
                bot_drivers.start(br_bots,vehicles,verda_region,drop_seed,mode_session.radius(),14,mode_session.center());
                drop_drivers_pending=false;
            }
            if(skydiver.stage()==DiveStage::Landed && all_down && !drop_flying) dropping=false;
        }
