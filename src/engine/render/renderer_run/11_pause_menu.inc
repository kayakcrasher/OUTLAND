// Renderer::run(), part 11_pause_menu: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // PAUSE MENU AND RETURN HOME
        // ====================================================

        // Back to the home screen, saving first (false if the save failed and play goes on).
        const auto go_home=[&]() {
#ifdef OUTLAND_DEV_TOOLS
            if(creator_session.dirty() && !creator_session.save(verda_region)) return false;
#endif
            if(game_mode!=game::GameMode::DevLab && !loot_session.save(weapons) && loot_session.can_persist()){
                interaction_message=loot_session.status();interaction_remaining=3;return false;
            }
            save_campaign(false);campaign_path.clear();
            restore_match_fleet();
            vehicles.leave_session();vehicle_audio.stop();radio_audio.stop();vehicle_renderer.reset_camera();
            shop_open=inventory_open=false;
            if(lan_match) {lan.stop();lan_play.clear(&npcs);lan_match=false;}
            game_mode=game::GameMode::Home;
            input_system.cancel_controls();
            input::PointerEvents::capture_mouse(false);mouse_wanted=mouse_was_captured=false;
            return true;
        };
#ifdef OUTLAND_STELA
        const bool stela_available=game_mode==game::GameMode::Explore && !lan_match && !vehicles.driver() &&
            player_health.alive() && !player_health.downed() && !mode_session.terminal() && penthouse.found();
        if(!stela_available) stela_lift.close();
        const bool stela_modal=stela_lift.active();
        const auto at_stela=[&](Vector3 feet) {return stela_available && game::stela::floor_at(penthouse,feet)>=0;};
#else
        constexpr bool stela_modal=false;
        constexpr auto at_stela=[](Vector3) {return false;};
#endif
        // ESC, the MENU button, or the browser taking the mouse back (its ESC) pauses. ESC first
        // closes the poker table, the map, the bag or a shop.
        {
            const bool lost_mouse=mouse_wanted && mouse_was_captured && !mouse_captured;
            mouse_was_captured=mouse_captured;
            // A controller's MENU/START works as ESC; its B also backs out of the bag and the shops.
            const bool pad_back=input::gamepad::menu_pressed() || ((inventory_open || shop_open || store_open) && input::gamepad::back_pressed());
            const bool escape=IsKeyPressed(KEY_ESCAPE) || pad_back;
            const bool menu_tapped=!pause_menu.is_open() && pause_menu.tapped_menu_button(screen_width,screen_height,IsWindowFocused());
            if(!stela_modal && !pause_menu.is_open() && !poker_open && !map_screen.is_open()) {
                if(escape && inventory_open) {inventory_open=false;input_system.cancel_controls();}
                else if(escape && shop_open) {shop_open=false;input_system.cancel_controls();}
                else if(escape && store_open) {store_open=false;input_system.cancel_controls();}
                else if(escape && (motor_menu.is_open()||gear_menu.is_open())) {}   // (its own ESC: back, or leave)
                else if(escape && build_mode.active()) {}
                else if(escape || lost_mouse || menu_tapped) {pause_menu.open();input_system.cancel_controls();}
            }
        }
        // Leaving a side, from the boss's / Ivo's / the desk's confirm screen or the pause menu's LEAVE.
        const auto leave_side=[&](Pending what) {
            const auto feet2=Vector3{player.position.x,player.position.y-1,player.position.z};
            if(what==Pending::LeaveGang) {
                for(const int id:player_crew.dismiss(br_bots)) mafio.lend(id,false,br_bots,feet2);
                career.quit();mafio.set_player_gang(-1);island_ruled=false;join_offer={};
                chief_line=career.state().record ? "You walked away - your record stays" : "You walked away with your honour - your record is clean";
            } else if(what==Pending::LeaveBrotherhood) {
                if(cb_backup.active()) cb_backup.dismiss(br_bots,match_time);
                career.quit();
                chief_line=std::string(brotherhood_man)+": \"Going it alone? Out there? ...Your call, brother. The door's open if you come back.\"";
            } else if(what==Pending::HandInBadge) {
                career.quit();services.assign_player_car({});lights_car.clear();join_offer={};
                if(backup.active()) backup.dismiss(br_bots,match_time);
                player_crew.dismiss_partner(br_bots);
                chief_line="You handed in your badge";
            }
            chief_line_time=5;
        };
        const auto side_to_leave=[&] {
            if(!game::rules_for(game_mode).civilian_life || career.in_prison()) return Pending::None;
            switch(career.state().side) {
            case game::career::Side::Gang: return Pending::LeaveGang;
            case game::career::Side::Police: return Pending::HandInBadge;
            case game::career::Side::Trucker: return Pending::LeaveBrotherhood;
            default: return Pending::None;
            }
        };
        if(pause_menu.is_open()) {
            settings.volume=environment_audio.volume();settings.muted=environment_audio.muted();
            // The touch layout editor, opened from SETTINGS, takes the screen until DONE or CANCEL.
            if(touch_editor.is_open()) {
                if(touch_editor.update(settings,screen_width,screen_height,IsWindowFocused())==game::TouchLayoutEditor::Result::Done) {apply_settings();store_settings();}
                if(!touch_editor.is_open()) input_system.cancel_controls();
            }
            {
                const auto side=side_to_leave();
                pause_menu.set_leave(side==Pending::LeaveGang ? "LEAVE THE GANG" : side==Pending::HandInBadge ? "HAND IN YOUR BADGE" :
                                     side==Pending::LeaveBrotherhood ? "LEAVE THE BROTHERHOOD" : "");
                // A car with Parkumejo Centra's valet: he'll bring it (game::autos::OwnedCar::stored).
                const bool kept=game_mode==game::GameMode::Explore && game::rules_for(game_mode).civilian_life && !vehicles.driver() &&
                    std::any_of(owned_cars.begin(),owned_cars.end(),[](const game::autos::OwnedCar& c){return c.stored=="garage";});
                pause_menu.set_call(kept && valet_call<0 ? "VOKU MIAN AŬTON" : "");
#ifdef OUTLAND_TOWBOAT
                if(towboat_mine) pause_menu.set_call("VOKU LA TRENŜIPON");   // (in trouble at sea)
#endif
            }
            const auto result=touch_editor.is_open() ? game::PauseMenu::Result::None :
                pause_menu.update(settings,screen_width,screen_height,IsWindowFocused(),GetFrameTime(),can_quit_game);
            if(result==game::PauseMenu::Result::EditTouchLayout) touch_editor.open(settings);
            if(result==game::PauseMenu::Result::SettingsChanged) {apply_settings();store_settings();}
            if(result==game::PauseMenu::Result::Resume) input_system.cancel_controls();
            if(result==game::PauseMenu::Result::Call) {
#ifdef OUTLAND_TOWBOAT
                towboat_called=towboat_mine;
                if(!towboat_mine)
#endif
                    call_pressed=true;
                input_system.cancel_controls();}
            if(result==game::PauseMenu::Result::Leave) {
                if(gear_menu.is_open()) {gear_menu.close();gear_screen=GearScreen::None;}
                leave_side(side_to_leave());pending=Pending::None;input_system.cancel_controls();
            }
            if(result==game::PauseMenu::Result::Save) {
                bool saved=game_mode==game::GameMode::DevLab || loot_session.save(weapons) || !loot_session.can_persist();
                saved=save_campaign(false) && saved;
                save_vehicles();
                if(!builds_path.empty() && game::rules_for(game_mode).civilian_life) {
                    std::string builds_error;
                    if(!player_builds.save(builds_path,builds_error)) {saved=false;TraceLog(LOG_WARNING,"Player builds: %s",builds_error.c_str());}
                }
                store_settings();
                pause_menu.set_status(saved ? std::string("GAME SAVED") : std::string("SAVE FAILED - ")+loot_session.status());
            }
            if(result==game::PauseMenu::Result::Restart) {
                // Saves like QUIT TO MENU, then straight back into the same mode, fresh. Not in a LAN match.
                const auto mode=game_mode;
                if(lan_match) {pause_menu.open();pause_menu.set_status(std::string("LEAVE THE LAN MATCH TO RESTART"));}
                else if(!go_home()) {pause_menu.open();pause_menu.set_status(std::string("COULD NOT SAVE - ")+interaction_message);}
                else queued_mode=mode;
                continue;
            }
            if(result==game::PauseMenu::Result::QuitHome || result==game::PauseMenu::Result::QuitGame) {
                if(!go_home()) {pause_menu.open();pause_menu.set_status(std::string("COULD NOT SAVE - ")+interaction_message);continue;}
                if(result==game::PauseMenu::Result::QuitGame) break;
                // Finish this frame so the Home screen does not reuse the same click.
                BeginDrawing();
                home_screen.draw(screen_width, screen_height);
                EndDrawing();
                continue;
            }
        } else pause_menu.update(settings,screen_width,screen_height,false,GetFrameTime(),can_quit_game);

        if(mode_session.terminal()) {
            // Out, with the side fighting on: watch them (TAB or a tap for the next); H goes home.
            auto action=game::ResultAction::None;
            if(mode_session.squad_fighting()) {
                std::vector<std::uint8_t> watchable;
                for(const auto& r:lan_play.remotes()) if(r.known && (r.state.flags&net::StateAlive) && teammate(r.slot)) watchable.push_back(r.slot);
                const bool next=IsWindowFocused() && (IsKeyPressed(KEY_TAB) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
                const auto current=std::find(watchable.begin(),watchable.end(),static_cast<std::uint8_t>(std::max(0,spectate_slot)));
                if(!watchable.empty() && (current==watchable.end() || spectate_slot<0)) spectate_slot=watchable.front();
                else if(next && !watchable.empty()) spectate_slot=*(current+1==watchable.end() ? watchable.begin() : current+1);
                if(IsWindowFocused() && IsKeyPressed(KEY_H)) action=game::ResultAction::Home;
            } else action=play_ui.result_input(screen_width,screen_height,IsWindowFocused());
            if(action!=game::ResultAction::None) {
                if(!loot_session.save(weapons) && loot_session.can_persist()) {
                    interaction_message=loot_session.status();interaction_remaining=3;
                } else {
                    queued_mode=action==game::ResultAction::Restart ? game_mode : game::GameMode::Home;
                    respawn_at_hospital=action==game::ResultAction::Restart && game_mode==game::GameMode::Explore && !player_health.alive();
                    death_at=player.position;
                    if(lan_match) {
                        const bool again=action==game::ResultAction::Restart && lan.in_match();
                        if(again && game_mode!=game::GameMode::BattleRoyale) lan_restart=true; // back into the same world, with the others
                        else if(again) {queued_mode=game::GameMode::Home;lan.end_match();lan_screen_open=true;lan_match=false;} // the lobby, for the next one
                        else {lan.stop();lan_match=false;}
                        lan_play.clear(&npcs);
                    }
                    restore_match_fleet();
                    vehicles.leave_session();vehicle_audio.stop();radio_audio.stop();vehicle_renderer.reset_camera();
                    shop_open=inventory_open=false;input_system.cancel_controls();
                    game_mode=game::GameMode::Home;continue;
                }
            }
        }

