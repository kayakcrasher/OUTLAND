// Renderer::run(), part 14_motor_trade: #included by src/engine/render/Renderer.cpp at that spot only.
// Not a header: it is the function's own text, moved here so the file is readable. Edit it as
// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.
// ---- (the text of run() starts on the next line) ----
        // ====================================================
        // THE MOTOR TRADE (game::autos): Marnafto's pumps, the Meĥanikejo bays, the car lot
        // ====================================================
        if(game_mode==game::GameMode::Explore && game::rules_for(game_mode).civilian_life && !creator_active) {
            using game::autos::MenuRow;
            namespace autos=game::autos;
            auto& wallet=loot_session.economy();
            const auto kr=[](int n){return std::to_string(n)+" kr";};
            // What the Fiŝmerkato pays for a fish (the hold's catch is sold at its price).
            const auto fish_price=[&](const char* item) {
                for(const auto& o:economy.offers()) if(o.kind=="fishmarket" && o.item==item) return o.sell;
                return 0;
            };
            const auto landed_price=[&](const auto& fish) {
                const int base=fish_price(game::fishing::info(fish.species).item);
#ifdef OUTLAND_WATERFRONT
                return game::waterfront::price(fish,base);
#else
                return base;
#endif
            };
            // The cars the player bought: back where they were left, as they were fitted.
            const auto store_owned=[&]() {
                wallet.cars.clear();
                for(const auto& c:owned_cars) wallet.cars.push_back(autos::serialise(c));
                // (The trailers too, each with what rides on it: matched to its car on load.)
                for(const auto& t:towing.trailers()) {
                    std::string cargo;
                    Vector3 at{};
                    if(const auto* a=t.cargo.empty() ? nullptr : vehicles.asset(verda_region,t.cargo)) {cargo=a->vehicle.definition;at=a->position;}
                    wallet.cars.push_back(game::towing::serialise(t,cargo,at));
                }
            };
            // The player's garages (docs/garage.md): Garaĝo Okcidenta once bought, Garaĝo ĉe la Maro with
            // its house. What's parked inside one doesn't count toward the 12 out in the world.
            namespace home=world::home_garage;
            const auto garage_owned=[&](const home::Garage& g) {
                return std::find(wallet.properties.begin(),wallet.properties.end(),std::string(g.owner))!=wallet.properties.end();
            };
            const auto in_own_garage=[&](Vector3 at) {
                for(const auto& g:home::garages) if(g.inside(at) && garage_owned(g)) return &g;
                return static_cast<const home::Garage*>(nullptr);
            };
            // Every home of the player's keeps one car of theirs (docs/storage.md): the first of their
            // own left in its spot (the drive, or the kerb out front) doesn't count toward the 12 out.
            // (Only their own: a stolen car left there is just a car in the street.)
            const auto kept_at_home=[&](std::vector<char>& taken,Vector3 at)->const game::economy::Listing* {
                if(taken.size()!=homes_for_sale.size()) taken.assign(homes_for_sale.size(),0);
                for(std::size_t k=0;k<homes_for_sale.size();++k)
                    if(!taken[k] && game::economy::parked_at(homes_for_sale[k],at) && game::economy::owns(loot_session.economy(),homes_for_sale[k]))
                        {taken[k]=1;return &homes_for_sale[k];}
                return nullptr;
            };
            const auto owned_out=[&]() {
                std::size_t n=0;
                std::vector<char> taken;
                for(const auto& c:owned_cars) n+=c.stored.empty() && !in_own_garage(c.at) && !kept_at_home(taken,c.at) ? 1 : 0;
                return n;
            };
            // ---- The trailers (docs/trailers.md) and the boat ramps.
            namespace ramps=world::boat_ramps;
            const auto nearest_ramp=[&](Vector3 near)->const ramps::Ramp& {
                const ramps::Ramp* best=&ramps::ramps[0];
                float d=1e30F;
                for(const auto& r:ramps::ramps) if(const float e=std::hypot(r.origin.x-near.x,r.origin.z-near.z);e<d) {d=e;best=&r;}
                return *best;
            };
            // A new trailer, left dropped above the top of a ramp: its tail to the slipway, its
            // coupler up toward the road (hitch it and back her straight down).
            const auto new_trailer=[&](const ramps::Ramp& r) {
                game::towing::Trailer t;
                t.axles=r.to_world({0,0,-7});
                t.coupler=r.to_world({0,0,-7-game::towing::coupler_to_axles});
                t.axles.y=vehicles.ground(t.axles,t.axles.y+8);
                t.coupler.y=vehicles.ground(t.coupler,t.coupler.y+8)+game::towing::ball_height;
                return t;
            };
            const auto is_mine=[&](const std::string& id) {
                return !id.empty() && std::any_of(owned_cars.begin(),owned_cars.end(),[&](const autos::OwnedCar& c){return c.vehicle==id;});
            };
            const auto spawn_owned=[&](autos::OwnedCar& c) {
                if(!vehicles.spawn(verda_region,c.at,c.yaw,c.definition)) return false;
                c.vehicle=vehicles.last_spawned();
                vehicles.place(verda_region,c.vehicle,c.at,c.yaw);
                if(auto* a=vehicles.asset(verda_region,c.vehicle)) {
                    autos::apply(c.mods,a->vehicle);
                    a->vehicle.fuel=c.fuel;
                    a->vehicle.marker="owned_"+c.vehicle;   // nobody else's (island life leaves it be)
                }
                vehicle_dirty=true;
                return true;
            };
            // ---- Storage (docs/storage.md): the marinas' slips and Parkumejo Centra's valet.
            namespace marina=world::marina;
            const auto vehicle_name=[&](const std::string& definition)->std::string {
                const auto* d=vehicles.registry().find(definition);
                return d && !d->name.empty() ? d->name : definition;
            };
            // In a menu row beside its price: without the "Verda " every boat's name starts with.
            const auto short_name=[&](const std::string& definition) {
                auto name=vehicle_name(definition);
                if(name.starts_with("Verda ")) name.erase(0,6);
                return name;
            };
            // A boat into the first free slip at marina `m` that takes her (out of storage, or new).
            const auto launch=[&](autos::OwnedCar& c,int m)->bool {
                const auto* d=vehicles.registry().find(c.definition);
                const auto& site=marina::marinas[static_cast<std::size_t>(m)];
                if(!d || !d->boat() || d->length>site.longest || d->width>site.pitch-marina::finger_width-.5F) return false;
                for(int i=0;i<site.slips();++i) {
                    const auto at=site.berth(i,d->length);
                    const float yaw=site.berth_yaw(i);
                    if(!vehicles.fits(verda_region,at,yaw,c.definition)) continue;
                    const auto before=c;
                    c.at=at;c.yaw=yaw;c.stored.clear();
                    if(spawn_owned(c)) return true;
                    c=before;
                }
                return false;
            };
            // The player's boat lying in one of marina `m`'s slips (out, in the world), else nullptr.
            const auto berthed=[&](const autos::OwnedCar& c,int m)->const world::WorldAsset* {
                const auto* a=c.stored.empty() ? vehicles.asset(verda_region,c.vehicle) : nullptr;
                const auto* d=a ? vehicles.definition(*a) : nullptr;
                if(!d || !d->boat() || (vehicles.driver() && vehicles.driver()->id==c.vehicle)) return nullptr;
                return marina::marinas[static_cast<std::size_t>(m)].slip_at(a->position)>=0 ? a : nullptr;
            };
            if(!owned_ready && player_health.alive()) {
                owned_ready=true;
                int kept=0,moved=0;
                // The trailers first (and what rides on each): a boat on one is no boat in the water.
                struct Riding { game::towing::Trailer t; std::string definition; Vector3 at{}; bool taken{false}; };
                std::vector<Riding> riding;
                towing.clear();
                for(const auto& text:wallet.cars)
                    if(Riding r;game::towing::is_trailer_line(text) && game::towing::parse(text,r.t,r.definition,r.at)) riding.push_back(r);
                for(const auto& text:wallet.cars) {
                    autos::OwnedCar c;
                    if(game::towing::is_trailer_line(text) || !autos::parse(text,c)) continue;
                    // Riding a trailer: made there, and held on its deck (towing.follow).
                    if(c.stored.empty()) {
                        const auto ride=std::find_if(riding.begin(),riding.end(),[&](const Riding& r){
                            return !r.taken && r.definition==c.definition && Vector3Distance(r.at,c.at)<3;});
                        if(ride!=riding.end() && vehicles.spawn_carried(verda_region,c.at,c.yaw,c.definition)) {
                            c.vehicle=vehicles.last_spawned();
                            if(auto* a=vehicles.asset(verda_region,c.vehicle)) {
                                autos::apply(c.mods,a->vehicle);a->vehicle.fuel=c.fuel;a->vehicle.marker="owned_"+c.vehicle;
                                ride->t.boat=vehicles.definition(*a) && vehicles.definition(*a)->boat();
                            }
                            ride->taken=true;ride->t.cargo=c.vehicle;vehicle_dirty=true;
                            owned_cars.push_back(c);
                            continue;
                        }
                    }
                    // (In storage: not on the map. Out, but no room where it was left - a marina
                    // built over its berth, a car parked in: the valet or the nearest marina keeps it.)
                    // (A boat left where a marina now stands, but not in one of its slips - the
                    // old berths off Suda's quay: into a free slip there, else into its shed.)
                    bool moored=false;
                    if(const auto* d=vehicles.registry().find(c.definition);c.stored.empty() && d && d->boat())
                        for(std::size_t m=0;m<marina::marinas.size() && !moored;++m)
                            if(marina::marinas[m].near(c.at) && marina::marinas[m].slip_at(c.at)<0) {
                                if(!launch(c,static_cast<int>(m))) {c.stored=std::string(marina::marinas[m].id);++kept;}
                                moored=true;++moved;
                            }
                    if(moored) {owned_cars.push_back(c);continue;}
                    if(c.stored.empty() && !spawn_owned(c)) {
                        const auto* d=vehicles.registry().find(c.definition);
                        if(!d) continue;
                        c.stored=d->boat() ? std::string(world::marina::nearest(c.at).id) : std::string("garage");
                        ++kept;
                    }
                    owned_cars.push_back(c);
                }
                for(auto& r:riding) {
                    r.t.tow.clear();
                    if(!r.taken) r.t.cargo.clear();
                    towing.add(r.t);
                }
                towing.follow(verda_region,vehicles);
                // A trailer left on a car's ball: hitched again.
                for(const auto& c:owned_cars)
                    if(!c.vehicle.empty())
                        if(const int i=towing.hitchable(verda_region,vehicles,c.vehicle);i>=0) towing.trailers()[static_cast<std::size_t>(i)].tow=c.vehicle;
                if(moved>0) store_owned();
                if(kept>0) {
                    store_owned();
                    interaction_message=TextFormat("%d of yours couldn't stay where %s left - %s in storage (La Parkisto, or the Boatejo)",kept,
                                                   kept>1 ? "they were" : "it was",kept>1 ? "they're" : "it's");
                    interaction_remaining=6;
                }
                // Other people's boats, moored in about a third of the slips (after the player's own
                // have theirs): a trawler where she fits, else a dinghy or a rowing boat. Not saved;
                // taking one is theft (marker "moored_").
                const std::uint64_t moored_seed=std::random_device{}();
                for(std::size_t m=0;m<marina::marinas.size();++m) {
                    const auto& site=marina::marinas[m];
                    for(int i=0;i<site.slips();++i) {
                        const auto h=moored_seed*2654435761ULL+m*977+static_cast<std::uint64_t>(i)*131;
                        if((h>>7)%3!=0) continue;
                        std::string type=(h>>11)%2==0 ? "boat_trawler" : (h>>13)%2==0 ? "boat_dinghy" : "boat_rowing";
                        const auto* d=vehicles.registry().find(type);
                        if(d && d->length>site.longest) {type="boat_dinghy";d=vehicles.registry().find(type);}
                        if(!d) continue;
                        const auto at=site.berth(i,d->length);
                        const float yaw=site.berth_yaw(i);
                        if(!vehicles.fits(verda_region,at,yaw,type) || !vehicles.spawn(verda_region,at,yaw,type)) continue;
                        const auto id=vehicles.last_spawned();
                        vehicles.place(verda_region,id,at,yaw);
                        if(auto* a=vehicles.asset(verda_region,id)) a->vehicle.marker="moored_"+id;
                    }
                }
#ifdef OUTLAND_FORA_HAVENO
                // The far harbour's own rowing boat, at the foot of the water stair: anyone may take her.
                {
                    namespace fora=world::fora_haveno;
                    const auto at=fora::at(fora::row_boat.x,fora::row_boat.y,world::layout::sea_level);
                    if(vehicles.fits(verda_region,at,fora::yaw+90,"boat_rowing") && vehicles.spawn(verda_region,at,fora::yaw+90,"boat_rowing"))
                        vehicles.place(verda_region,vehicles.last_spawned(),at,fora::yaw+90);
                }
#endif
#ifdef OUTLAND_DEV_TOOLS
                // OUTLAND_DEV_AQUARIUM: La Granda Forfluo's save line to start from ("v1 S 00h...").
                if(const char* aq=std::getenv("OUTLAND_DEV_AQUARIUM"); aq && *aq) {
                    game::aquarium::Hunt dev;
                    if(dev.parse(aq)) wallet.aquarium=dev.serialise();
                }
                // OUTLAND_DEV_HOME=1: the garages are the player's (Domo ĉe la Maro with its own).
                if(const char* own=std::getenv("OUTLAND_DEV_HOME"); own && *own=='1')
                    for(const auto& g:home::garages) if(!garage_owned(g)) wallet.properties.push_back(std::string(g.owner));
                // OUTLAND_DEV_MONEY=N: that much in the wallet; OUTLAND_DEV_DRIVE=hatchback: at the wheel of one.
                if(const char* cash=std::getenv("OUTLAND_DEV_MONEY")) wallet.money=std::max<long long>(0,std::atoll(cash));
                if(const char* type=std::getenv("OUTLAND_DEV_DRIVE")) {
                    const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
                    if(vehicles.spawn(verda_region,feet,player.yaw*RAD2DEG,type)) {
                        const auto id=vehicles.last_spawned();
                        // (A boat stays where spawn found water for her, off the quay.)
                        if(!std::string_view(type).starts_with("boat_")) vehicles.place(verda_region,id,feet,player.yaw*RAD2DEG);
                        const int index=vehicles.find(id);
                        if(index>=0) vehicles.enter(verda_region,index,feet);
                        // OUTLAND_DEV_OWN=1: and it's the player's own (to try the valet).
                        if(const char* own=std::getenv("OUTLAND_DEV_OWN"); own && *own=='1')
                            if(const auto* a=vehicles.asset(verda_region,id)) {
                                autos::OwnedCar c;
                                c.definition=type;c.vehicle=id;c.at=a->position;c.yaw=a->rotation_y;
                                if(auto* mine=vehicles.asset(verda_region,id)) mine->vehicle.marker="owned_"+id;
                                owned_cars.push_back(c);store_owned();
                            }
                        // OUTLAND_DEV_TRAILER=boat_dinghy (or "empty"): a trailer of the player's own hitched behind it,
                        // with that boat (the player's own) on it.
                        if(const char* load=std::getenv("OUTLAND_DEV_TRAILER"))
                            if(const auto* a=vehicles.asset(verda_region,id);a && towing.trailers().size()<game::towing::max_trailers) {
                                game::towing::Trailer t;
                                const Vector3 back{std::sin(a->rotation_y*DEG2RAD),0,std::cos(a->rotation_y*DEG2RAD)};
                                t.coupler=Vector3Subtract(a->position,Vector3Scale(back,3.1F));
                                t.axles=Vector3Subtract(t.coupler,Vector3Scale(back,game::towing::coupler_to_axles));
                                t.tow=id;
                                if(std::string_view(load)!="empty")
                                    if(const auto* d=vehicles.registry().find(load);d && vehicles.spawn_carried(verda_region,t.axles,a->rotation_y,load)) {
                                        autos::OwnedCar c;
                                        c.definition=load;c.vehicle=vehicles.last_spawned();c.at=t.axles;c.yaw=a->rotation_y;
                                        if(auto* b=vehicles.asset(verda_region,c.vehicle)) b->vehicle.marker="owned_"+c.vehicle;
                                        t.cargo=c.vehicle;t.boat=d->boat();
                                        owned_cars.push_back(c);
                                    }
                                towing.add(t);
                                towing.follow(verda_region,vehicles);
                                store_owned();
                            }
                        // OUTLAND_DEV_MODS="paint engine tires bumper plating gun tank exhaust spoiler tint rims glow livery suspension brakes horn": fitted.
                        autos::Mods m;
                        if(const char* fit=std::getenv("OUTLAND_DEV_MODS"); fit && autos::parse(fit,m))
                            if(auto* car=vehicles.asset(verda_region,id)) autos::apply(m,car->vehicle);
                    }
                }
#endif
            }
            // The brotherhood's rig for a new brother: in the truck park at the depot, the player's to keep.
            if(owned_ready && career.rig_due() && depot_boss.placed && player_health.alive()) {
                autos::OwnedCar c;
                c.definition="semi";
                // The last bay in La Ringo's truck park, kept for him.
                const auto& home=world::highways::brotherhood_home();
                const Vector3 bay=home.bay(world::highways::truck_bays-1);
                c.at={bay.x,world::terrain::TerrainHeight::sample(bay.x,bay.z),bay.z};c.yaw=home.bay_yaw();
                if(owned_out()<autos::max_owned && spawn_owned(c)) {
                    owned_cars.push_back(c);store_owned();
                    chief_line=std::string(brotherhood_man)+": \"Every brother drives his own. Your rig's in the last bay out back, box trailer hitched, "
                               "tank full. Take her into the company's shed for armour and a roof gun when you can afford it.\"";chief_line_time=10;
                }
                career.rig_issued();
            }
            {
                std::string own;
                for(const auto& c:owned_cars) if(c.definition=="semi") {own=c.vehicle;break;}
                trucking.set_own_rig(own);
            }
            if((owned_sync-=dt)<=0 && !owned_cars.empty()) {
                owned_sync=3;
                for(auto& c:owned_cars)
                    if(const auto* a=vehicles.asset(verda_region,c.vehicle)) {c.at=a->position;c.yaw=a->rotation_y;c.fuel=a->vehicle.fuel;c.mods=autos::mods_of(a->vehicle);}
                store_owned();
            }
            const auto served=[&]()->world::WorldAsset*{return motor_car.empty() ? nullptr : vehicles.asset(verda_region,motor_car);};
            // The car's figures, out of ten, for the workshop's heading (autos::stats).
            const auto car_figures=[&](const world::WorldAsset* car,const autos::Mods& m)->std::string {
                const auto* d=car ? vehicles.definition(*car) : nullptr;
                if(!d) return "What can we do for you?";
                const auto f=autos::stats(d->acceleration,d->top_speed,d->steer,d->brake,d->health,m);
                return TextFormat("Pull %.1f · Speed %.1f · Grip %.1f · Stops %.1f · Tough %.1f  (of 10)",
                                  f.acceleration,f.speed,f.handling,f.braking,f.toughness);
            };
            const auto open_motor=[&](MotorScreen screen,int selected) {
                std::vector<MenuRow> rows;
                std::string title,subtitle,back="BACK";
                const auto* car=served();
                const auto mods=car ? autos::mods_of(car->vehicle) : autos::Mods{};
                const auto part_rows=[&](const auto& parts,int fitted) {
                    for(std::size_t i=0;i<parts.size();++i) {
                        const bool on=static_cast<int>(i)==fitted;
                        rows.push_back({parts[i].name,parts[i].detail,on ? "Fitted" : parts[i].price>0 ? kr(parts[i].price) : "Free",!on,on});
                    }
                };
                switch(screen) {
                case MotorScreen::Pump: {
                    title="MARNAFTO";subtitle="Nafto el niaj propraj platformoj";back="LEAVE";
                    const int cost=car ? autos::fill_cost(car->vehicle.fuel) : 0;
                    rows.push_back({"Fill up",TextFormat("%d%% in the tank",car ? static_cast<int>(car->vehicle.fuel*100+.5F) : 0),cost>0 ? kr(cost) : "Full",cost>0});
                    break;
                }
                case MotorScreen::Depot: {
                    // Verda Transporto's shed: the company's mechanics service a rig and fit it out for the road.
                    title="VERDA TRANSPORTO · SERVO";subtitle=career.trucker() ? "A brother pays 30% less" : "Service and fit-out for working trucks";back="LEAVE";
                    const int service=car ? autos::repair_cost(car->vehicle)+(car->vehicle.fuel<.999F ? autos::fill_cost(car->vehicle.fuel) : 0) : 0;
                    rows.push_back({"Service",service>0 ? "repairs, new tyres, a full tank" : "nothing to do",service>0 ? kr(service) : "",service>0});
                    rows.push_back({"Engine",autos::engines[static_cast<std::size_t>(mods.engine)].name,""});
                    rows.push_back({"Armour plating",autos::platings[static_cast<std::size_t>(mods.plating)].name,""});
                    rows.push_back({"Roof gun",autos::guns[static_cast<std::size_t>(mods.gun)].name,""});
                    rows.push_back({"Fuel tanks",autos::tanks[static_cast<std::size_t>(mods.tank)].name,""});
                    rows.push_back({"Paint",mods.paint>=0 ? autos::paints[static_cast<std::size_t>(mods.paint)].name : "Factory colour",""});
                    rows.push_back({"Front bumper",autos::bumpers[static_cast<std::size_t>(mods.bumper)].name,""});
                    break;
                }
                case MotorScreen::Plating: title="KIRASO";subtitle="Steel against bullets";part_rows(autos::platings,mods.plating);break;
                case MotorScreen::Gun: title="TEGMENTA PAFILO";subtitle="A gun on the roof - gangs think twice";part_rows(autos::guns,mods.gun);break;
                case MotorScreen::Tanks: title="BENZINUJOJ";subtitle="More road between the diesel lanes";part_rows(autos::tanks,mods.tank);break;
#ifdef OUTLAND_WORKSHOP
                case MotorScreen::Builds:
                    title="TUNING PACKS";subtitle="Select a build for a fitted-parts quote";
                    rows=game::workshop::builds(mods,car && car->vehicle.definition=="semi");
                    break;
                case MotorScreen::Estimate: {
                    auto q=game::workshop::quote(mods,car && car->vehicle.definition=="semi",package_index);
                    title=game::workshop::packages[package_index].name;
                    subtitle=game::workshop::comparison(mods,q.mods);
                    rows=std::move(q.changes);
                    rows.push_back({"Install package","Only changed parts are charged",game::workshop::kr(q.price),rows.size()>0});
                    break;
                }
                case MotorScreen::Service:
                    title="SERVICE";subtitle="Choose the work to carry out";
                    if(car) rows=game::workshop::service(car->vehicle);
                    break;
                case MotorScreen::Performance:
                case MotorScreen::Style:
#endif
                case MotorScreen::Workshop: {
                    title="MEĤANIKEJO";subtitle=car_figures(car,mods);back="LEAVE";
                    const int repair=car ? autos::repair_cost(car->vehicle) : 0;
#ifdef OUTLAND_WORKSHOP
                    if(screen==MotorScreen::Workshop) {
                        rows={{"Service",repair?"Inspect damage and repair":"No damage",repair?kr(repair):"OK"},
                              {"Tuning packs","Compare builds before fitting","5 builds"},
                              {"Performance","Engine, tyres, brakes and handling","6 jobs"},
                              {"Customise","Paint, livery, wheels and accessories","7 jobs"}};
                        break;
                    }
                    title=screen==MotorScreen::Performance?"PERFORMANCE":"CUSTOMISE";
                    back="BACK";
#endif
                    rows.push_back({"Paint",mods.paint>=0 ? autos::paints[static_cast<std::size_t>(mods.paint)].name : "Factory colour",""});
                    rows.push_back({"Livery",autos::liveries[static_cast<std::size_t>(mods.livery)].name,""});
                    rows.push_back({"Engine",autos::engines[static_cast<std::size_t>(mods.engine)].name,""});
                    rows.push_back({"Tyres",autos::tires[static_cast<std::size_t>(mods.tires)].name,""});
                    rows.push_back({"Suspension",autos::suspensions[static_cast<std::size_t>(mods.suspension)].name,""});
                    rows.push_back({"Brakes",autos::brake_kits[static_cast<std::size_t>(mods.brakes)].name,""});
                    rows.push_back({"Front bumper",autos::bumpers[static_cast<std::size_t>(mods.bumper)].name,""});
                    rows.push_back({"Exhaust",autos::exhausts[static_cast<std::size_t>(mods.exhaust)].name,""});
                    rows.push_back({"Spoiler",autos::spoilers[static_cast<std::size_t>(mods.spoiler)].name,""});
                    rows.push_back({"Window tint",autos::tints[static_cast<std::size_t>(mods.tint)].name,""});
                    rows.push_back({"Rims",autos::rims[static_cast<std::size_t>(mods.rims)].name,""});
                    rows.push_back({"Underglow",autos::glows[static_cast<std::size_t>(mods.glow)].name,""});
                    rows.push_back({"Horn",autos::horns[static_cast<std::size_t>(mods.horn)].name,""});
#ifdef OUTLAND_WORKSHOP
                    auto all=std::move(rows);
                    rows.clear();
                    if(screen==MotorScreen::Performance)
                        for(int i:game::workshop::performance) rows.push_back(all[i]);
                    else for(int i:game::workshop::styling) rows.push_back(all[i]);
                    break;
#else
                    rows.push_back({"Repair",repair>0 ? "body, engine and tyres" : "nothing to fix",repair>0 ? kr(repair) : "",repair>0});
                    break;
#endif
                }
                case MotorScreen::Paint:
                    title="FARBO";subtitle="A new colour, sprayed while you wait";
                    rows.push_back({"Factory colour","as it left the works",mods.paint<0 ? "Fitted" : "Free",mods.paint>=0,mods.paint<0});
                    for(std::size_t i=0;i<autos::paints.size();++i) {
                        const bool on=static_cast<int>(i)==mods.paint;
                        rows.push_back({autos::paints[i].name,"",on ? "Fitted" : kr(autos::paints[i].price),!on,on});
                    }
                    break;
                case MotorScreen::Engine: {
                    // Petrol engines for a car, diesels for a big rig (cheapest first).
                    const bool diesel=car && car->vehicle.definition=="semi";
                    title="MOTORO";subtitle=diesel ? "More pull for the hills and the heavy loads" : "More power";
                    for(const int i:autos::engine_choices(diesel)) {
                        const auto& e=autos::engines[static_cast<std::size_t>(i)];
                        const bool on=i==mods.engine;
                        rows.push_back({e.name,e.detail,on ? "Fitted" : e.price>0 ? kr(e.price) : "Free",!on,on});
                    }
                    break;
                }
                case MotorScreen::Tires: title="PNEŬOJ";subtitle="Bigger or smaller wheels";part_rows(autos::tires,mods.tires);break;
                case MotorScreen::Bumper: title="BUFROJ";subtitle="Something on the front";part_rows(autos::bumpers,mods.bumper);break;
                case MotorScreen::Exhaust: title="ELLASILO";subtitle="Let it be heard";part_rows(autos::exhausts,mods.exhaust);break;
                case MotorScreen::Spoiler: title="SPOILERO";subtitle="Something on the back";part_rows(autos::spoilers,mods.spoiler);break;
                case MotorScreen::Tint: title="FENESTROJ";subtitle="Darker glass";part_rows(autos::tints,mods.tint);break;
                case MotorScreen::Rims: title="RADRINGOJ";subtitle="New wheels";part_rows(autos::rims,mods.rims);break;
                case MotorScreen::Glow: title="SUBLUMO";subtitle="Lights under the car";part_rows(autos::glows,mods.glow);break;
                case MotorScreen::Livery: title="LIVREO";subtitle="Painted on over the colour";part_rows(autos::liveries,mods.livery);break;
                case MotorScreen::Suspension: title="SUSPENDO";subtitle="Down low for the road, up high for the hills";part_rows(autos::suspensions,mods.suspension);break;
                case MotorScreen::Brakes: title="BREMSOJ";subtitle="Stop shorter";part_rows(autos::brake_kits,mods.brakes);break;
                case MotorScreen::Horn: title="KORNO";subtitle="Try it out on the street - H";part_rows(autos::horns,mods.horn);break;
                case MotorScreen::Dealer:
                    title="AŬTOVENDEJO VERDA";subtitle="Drive it home today";back="LEAVE";
                    for(const auto& sale:autos::dealer) rows.push_back({sale.name,sale.detail,kr(sale.price),true});
                    break;
                case MotorScreen::Boats:
                    title="BOATFAREJO";subtitle="Into a free slip at the Boatejo, or on a trailer of your own - she's yours";back="BACK";
                    for(const auto& sale:autos::boatyard) rows.push_back({sale.name,sale.detail,kr(sale.price),true});
                    rows.push_back({std::string(game::towing::name),"a trailer for a pickup: hauls a rowing boat, a dinghy or a car",kr(game::towing::price),true});
                    break;
                case MotorScreen::Delivery: {
                    // A boat that fits a trailer: into a slip here, or on a new trailer of her own.
                    const auto& sale=autos::boatyard[static_cast<std::size_t>(std::clamp(boat_choice,0,static_cast<int>(autos::boatyard.size())-1))];
                    title=sale.name;subtitle="How would you like her?";back="BACK";
                    rows.push_back({"In a slip here","kept on the water: walk out along the finger and USE",kr(sale.price),true});
                    rows.push_back({std::string("On a new ")+std::string(game::towing::name),
                                    std::string("left on her trailer at the top of ")+std::string(nearest_ramp(player.position).name)+" - tow her with a pickup",
                                    kr(sale.price+game::towing::price),true});
                    break;
                }
                case MotorScreen::HomeGarage: {
                    // A garage's keypad: for sale (or with its house), or the owner's list of what's inside.
                    const auto& g=home::garages[std::min(home_choice,home::garages.size()-1)];
                    title=std::string(g.name);back="LEAVE";
                    if(!garage_owned(g) && g.price==0) {
                        subtitle="It comes with Domo ĉe la Maro, the house beside it - buy the house (its VENDATA board) and it's yours";
                        rows.push_back({"Room for a pickup and your boat on her trailer","the door opens for you alone","",false});
                    } else if(!garage_owned(g)) {
                        subtitle="For sale: room for a big rig and its trailer - or your boat on her trailer and two cars besides";
                        rows.push_back({std::string("Buy ")+std::string(g.name),"the door opens for you alone; what you park inside is kept, repaired and filled up",
                                        kr(g.price),true});
                    } else {
                        subtitle="Yours. Park inside: it's kept here, repaired and filled up, and doesn't count toward the 12 out";
                        for(const auto& c:owned_cars)
                            if(c.stored.empty() && g.inside(c.at)) rows.push_back({vehicle_name(c.definition),"parked inside","",false});
                        if(rows.empty()) rows.push_back({"Nothing parked inside yet","drive in - the door rises as you come up the apron","",false});
                    }
                    break;
                }
                case MotorScreen::Marina: {
                    // The kiosk: your boats in this marina's slips (into the shed), and every boat of
                    // yours in storage (out into a free slip here) - and at Suda Haveno, the boatyard.
                    const auto& site=world::marina::marinas[static_cast<std::size_t>(std::max(marina_open,0))];
                    title=std::string(site.name);back="LEAVE";
                    subtitle=TextFormat("Storage: %d of %d places taken (cars and boats)",static_cast<int>(autos::in_storage(owned_cars)),
                                        static_cast<int>(autos::max_stored));
                    storage_rows.clear();
                    if(site.boatyard) {rows.push_back({"Buy a boat","the Boatfarejo: a rowing boat, a dinghy or a trawler","",true});storage_rows.push_back(-1);}
                    for(std::size_t j=0;j<owned_cars.size();++j)
                        if(berthed(owned_cars[j],std::max(marina_open,0))) {
                            rows.push_back({"Store: "+short_name(owned_cars[j].definition),"lifted out and kept in the shed - launch her at any Boatejo","Free",true});
                            storage_rows.push_back(static_cast<int>(j));
                        }
                    for(std::size_t j=0;j<owned_cars.size();++j) {
                        const auto& c=owned_cars[j];
                        const auto* d=vehicles.registry().find(c.definition);
                        if(c.stored.empty() || !d || !d->boat()) continue;
                        const auto* kept=world::marina::find(c.stored);
                        rows.push_back({"Launch: "+short_name(c.definition),std::string("kept at ")+(kept ? std::string(kept->name) : c.stored),"Free",true});
                        storage_rows.push_back(static_cast<int>(j));
                    }
                    {
                        // The holds of the boats lying in this Boatejo's slips (and any catch elsewhere).
                        int fish=0,total=0,away=0;
                        for(const auto& [boat,hold]:fish_holds) {
                            const auto* a=vehicles.asset(verda_region,hold_vehicle(boat));
                            const bool here=a && site.slip_at(a->position)>=0;
                            for(const auto& f:hold) {
                                if(here) {++fish;total+=landed_price(f);} else ++away;
                            }
                        }
                        if(fish>0) {
                            rows.push_back({"Sell your catch",TextFormat("%d fish - the Havenestro sends them up to the Fiŝmerkato",fish),kr(total),true});
                            storage_rows.push_back(-3);
                        } else if(away>0) {
                            rows.push_back({"Your catch is out on the water",TextFormat("%d fish in a hold - bring her into a slip here to sell them",away),"",false});
                            storage_rows.push_back(-4);
                        }
                    }
                    if(rows.empty()) rows.push_back({"Nothing of yours here","tie a boat up in a slip to keep her","",false});
                    break;
                }
                case MotorScreen::Valet:
                case MotorScreen::Call: {
                    // Parkumejo Centra's valet: a stored car brought round to the bay (or, called, to you).
                    const bool call=screen==MotorScreen::Call;
                    title="LA PARKISTO";back=call ? "HANG UP" : "LEAVE";
                    subtitle=call ? TextFormat("He drives it to you, wherever you are: %d kr",valet_fee) :
                                    "Leave a car in the yellow bay and USE: it's kept here, safe, off the street";
                    storage_rows.clear();
                    for(std::size_t j=0;j<owned_cars.size();++j)
                        if(owned_cars[j].stored=="garage") {
                            rows.push_back({vehicle_name(owned_cars[j].definition),call ? "brought to the road beside you" : "brought round to the yellow bay",
                                            call ? kr(valet_fee) : "Free",true});
                            storage_rows.push_back(static_cast<int>(j));
                        }
                    if(rows.empty()) rows.push_back({"No car in storage","drive one into the yellow bay inside the entrance and USE","",false});
                    break;
                }
                default: return;
                }
                motor_screen=screen;
                motor_menu.set_font(sign_renderer.font());
                motor_menu.open(title,subtitle,std::move(rows),back,selected);
            };
            const auto leave_motor=[&]() {
                motor_menu.close();motor_screen=MotorScreen::None;motor_served=motor_site;motor_car.clear();
                input_system.cancel_controls();
            };
            if(depot_barred) {
                depot_barred=false;
                interaction_message="The trailer won't go in the shed - drop it out here first (J), then drive in";interaction_remaining=4;
            }
            // Pull up at a pump or into a workshop bay (and stop): the attendant or the mechanic comes over.
            const auto* driven=vehicles.driver();
            if(!motor_menu.is_open() && player_health.alive()) {
                for(std::size_t i=0;i<motor_sites.size();++i) {
                    const auto& site=motor_sites[i];
                    const bool there=driven && Vector3Distance(site.origin,driven->position)<40 &&
                        ((site.kind==world::motor::Kind::Gas && world::motor::at_pump(site,driven->position)) ||
                         ((site.kind==world::motor::Kind::Mechanic || site.kind==world::motor::Kind::Depot) && world::motor::bay_at(site,driven->position)>=0));
                    if(static_cast<int>(i)==motor_served) {if(!there) motor_served=-1;continue;}
                    if(!there || std::abs(driven->speed)>.6F) continue;
                    motor_site=static_cast<int>(i);motor_car=driven->id;
                    open_motor(site.kind==world::motor::Kind::Gas ? MotorScreen::Pump : site.kind==world::motor::Kind::Depot ? MotorScreen::Depot : MotorScreen::Workshop,0);
                    break;
                }
            }
            // Marnafto's diesel lanes: a big rig pulled up beside the island and stopped fills by
            // itself - on Verda Transporto's account in one of its rigs while you drive for it.
            if(driven && player_health.alive() && !motor_menu.is_open())
                if(auto* rig=vehicles.asset(verda_region,driven->id);rig && rig->model_path.find("semi_body")!=std::string::npos) {
                    const bool at=std::any_of(diesel_lanes.begin(),diesel_lanes.end(),[&](Vector3 p){
                        return std::hypot(p.x-driven->position.x,p.z-driven->position.z)<game::freight::Diesel::reach;});
                    if(!at || std::abs(driven->speed)>game::freight::Diesel::still) diesel_paid=0;
                    else if(rig->vehicle.fuel<.999F) {
                        const bool company=trucking.hired() && game::freight::Trucking::company_rig(driven->id);
                        const auto before=rig->vehicle.fuel;
                        const auto paid=game::freight::Diesel::fill(rig->vehicle.fuel,dt,company,wallet.money,diesel_owed,rig->vehicle.range);
                        diesel_paid+=paid;vehicle_dirty=true;
                        if(paid>0) loot_session.changed();
                        interaction_message=rig->vehicle.fuel<=before ? std::string("DIZELO - not enough kronoj") :
                            TextFormat("DIZELO  %d%%  -  %s",static_cast<int>(rig->vehicle.fuel*100),
                                       company ? "on Verda Transporto's account" : TextFormat("%lld kr",static_cast<long long>(diesel_paid)));
                        interaction_remaining=1.5F;
                    } else if(diesel_paid>=0) {interaction_message="DIZELO - tank full";interaction_remaining=2;diesel_paid=-1;}
                }
            // The car lot, on foot: the salesman's desk opens the list; at a car on show, USE buys that one.
            const Vector3 lot_feet{player.position.x,player.position.y-1,player.position.z};
            const int at_desk=!driven && !motor_menu.is_open() ? car_lot_desk(lot_feet) : -1;
            int show_site=-1;
            const int show_car=!driven && !motor_menu.is_open() ? car_on_show(lot_feet,show_site) : -1;
            // Hands over a car: it waits at the lot's exit, nose to the street (nullptr: sold; else why not).
            const auto sell=[&](int k,int site)->const char* {
                const auto& sale=autos::dealer[static_cast<std::size_t>(k)];
                if(owned_cars.size()>=autos::max_owned+autos::max_stored) return "That's enough cars for anyone";
                if(owned_out()>=autos::max_owned) return "You've 12 out already - leave one with La Parkisto at Parkumejo Centra first";
                if(site<0 || site>=static_cast<int>(motor_sites.size()) || wallet.money<sale.price) return "Not enough kronoj";
                const auto& lot=motor_sites[static_cast<std::size_t>(site)];
                autos::OwnedCar c;
                c.definition=sale.definition;
                c.yaw=lot.yaw+180;
                // (At the exit, or the next clear spot beside it - never on a car already waiting
                // there or among the cars on show.)
                bool placed=false;
                for(const auto& spot:world::motor::car_lot_deliveries) {
                    c.at=lot.to_world(spot);
                    c.at.y=world::terrain::TerrainHeight::sample(c.at.x,c.at.z);
                    if(!vehicles.fits(verda_region,c.at,c.yaw,c.definition)) continue;
                    if((placed=spawn_owned(c))) break;
                }
                if(!placed) return "Come back in a minute - the lot's exit is blocked";
                wallet.money-=sale.price;loot_session.changed();
                owned_cars.push_back(c);store_owned();
                interaction_message=std::string("Your new ")+sale.name+" is waiting by the lot's exit. It's yours: it'll be where you leave it";interaction_remaining=6;
                return nullptr;
            };
            // The boatyard: a boat for a berth off the quay (the first free one that fits her).
            // (Or on a new trailer of her own, left above the top of the nearest ramp.)
            const auto sell_boat=[&](int k,bool trailer=false)->const char* {
                if(k<0 || k>=static_cast<int>(autos::boatyard.size())) return "?";
                const auto& sale=autos::boatyard[static_cast<std::size_t>(k)];
                if(owned_cars.size()>=autos::max_owned+autos::max_stored) return "That's enough boats and cars for anyone";
                if(owned_out()>=autos::max_owned) return "You've 12 out already - leave one in storage first";
                if(wallet.money<sale.price+(trailer ? game::towing::price : 0)) return "Not enough kronoj";
                autos::OwnedCar c;
                c.definition=sale.definition;
                if(trailer) {
                    const auto* d=vehicles.registry().find(c.definition);
                    if(!d || !game::towing::fits(true,d->length,d->width)) return "She's too big for a trailer";
                    if(towing.trailers().size()>=game::towing::max_trailers) return "You've 4 trailers already";
                    const auto& r=nearest_ramp(player.position);
                    auto t=new_trailer(r);
                    Vector3 at{};
                    float yaw=0,pitch=0;
                    game::towing::cargo_place(t,true,-2*d->body_offset,at,yaw,pitch);
                    if(!vehicles.spawn_carried(verda_region,at,yaw,c.definition)) return "Come back in a minute";
                    c.vehicle=vehicles.last_spawned();c.at=at;c.yaw=yaw;
                    if(auto* a=vehicles.asset(verda_region,c.vehicle)) {a->vehicle.fuel=c.fuel;a->vehicle.marker="owned_"+c.vehicle;}
                    t.cargo=c.vehicle;t.boat=true;
                    towing.add(t);
                    vehicle_dirty=true;
                    wallet.money-=sale.price+game::towing::price;loot_session.changed();
                    owned_cars.push_back(c);store_owned();
                    interaction_message=std::string("Your ")+sale.name+" is on her trailer at the top of "+std::string(r.name)+
                                        ". Back a pickup up to it and HITCH (J) - or launch her down the slipway";
                    interaction_remaining=7;
                    return nullptr;
                }
                if(!launch(c,marina_open<0 ? 0 : marina_open)) return "Every slip she fits is taken - take one of your boats out first";
                TraceLog(LOG_INFO,"OUTLAND boatyard: %s at %.1f %.1f",c.definition.c_str(),c.at.x,c.at.z);
                wallet.money-=sale.price;loot_session.changed();
                owned_cars.push_back(c);store_owned();
                interaction_message=std::string("Your ")+sale.name+" is in her slip at the Boatejo. Walk out along the finger and USE";interaction_remaining=6;
                return nullptr;
            };
            // A trailer alone, left above the top of the nearest ramp.
            const auto sell_trailer=[&]()->const char* {
                if(towing.trailers().size()>=game::towing::max_trailers) return "You've 4 trailers already";
                if(wallet.money<game::towing::price) return "Not enough kronoj";
                const auto& r=nearest_ramp(player.position);
                towing.add(new_trailer(r));
                wallet.money-=game::towing::price;loot_session.changed();store_owned();
                interaction_message=std::string("Your ")+std::string(game::towing::name)+" is at the top of "+std::string(r.name)+
                                    ". Back a pickup up to its coupler and HITCH (J)";
                interaction_remaining=6;
                return nullptr;
            };
            // A marina's kiosk: the boats kept there (and at Suda Haveno, the boatyard's).
            if(const int m=!driven && !motor_menu.is_open() ? marina_desk(lot_feet) : -1;m>=0) {
                use_available=true;
                if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                    input_system.player().interact=false;
                    motor_site=-1;motor_car.clear();marina_open=m;
                    open_motor(MotorScreen::Marina,0);
                }
            }
            // Parkumejo Centra's valet's booth: the cars kept there.
            if(!driven && !motor_menu.is_open() && valet_desk(lot_feet)) {
                use_available=true;
                if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                    input_system.player().interact=false;
                    motor_site=-1;motor_car.clear();
                    open_motor(MotorScreen::Valet,0);
                }
            }
            // A car of yours stopped in the valet's yellow bay: USE leaves it with him, kept in storage.
            if(driven && garage_here && game::rules_for(game_mode).civilian_life && std::abs(driven->speed)<.8F && garage_site.in_valet_bay(driven->position)) {
                const auto mine=std::find_if(owned_cars.begin(),owned_cars.end(),[&](const autos::OwnedCar& c){return c.vehicle==driven->id;});
                const auto* type=vehicles.asset(verda_region,driven->id) ? vehicles.definition(*vehicles.asset(verda_region,driven->id)) : nullptr;
                if(mine!=owned_cars.end() && type && !type->boat()) {
                    if(autos::in_storage(owned_cars)>=autos::max_stored) {store_prompt="La Parkisto is full: 20 kept already";}
                    else {
                        store_prompt=touch_ui ? "USE - Leave it with La Parkisto (kept in storage)" : "E - Leave it with La Parkisto (kept in storage)";
                        if(controls.interact && !inventory_open && !motor_menu.is_open()) {
                            input_system.player().interact=false;
                            Vector3 out{};
                            const std::string id=driven->id;
                            if(vehicles.exit(verda_region,out,true)) {
                                player.position=Vector3Add(out,{0,1,0});player.vertical_velocity=0;vehicle_renderer.reset_camera();
                                if(auto* a=vehicles.asset(verda_region,id)) {mine->at=a->position;mine->yaw=a->rotation_y;mine->fuel=a->vehicle.fuel;mine->mods=autos::mods_of(a->vehicle);}
                                vehicles.remove(verda_region,id);
                                mine->vehicle.clear();mine->stored="garage";store_owned();loot_session.changed();vehicle_dirty=true;
                                interaction_message="La Parkisto takes your "+vehicle_name(mine->definition)+" up to the decks. Ask at the booth, or VOKU MIAN AŬTON (pause menu)";
                                interaction_remaining=6;
                            }
                        }
                    }
                }
            }
            // A motor boat stopped in a marina's slip: the marina fills her tank.
            if(driven && std::abs(driven->speed)<.6F)
                if(auto* boat=vehicles.asset(verda_region,driven->id))
                    if(const auto* type=vehicles.definition(*boat);type && type->boat() && !type->rowed() && boat->vehicle.fuel<.97F &&
                       std::any_of(marina::marinas.begin(),marina::marinas.end(),[&](const marina::Marina& m){return m.slip_at(boat->position)>=0;})) {
                        const int cost=autos::fill_cost(boat->vehicle.fuel);
                        if(wallet.money>=cost) {
                            boat->vehicle.fuel=autos::fill(boat->vehicle.fuel,wallet.money);loot_session.changed();vehicle_dirty=true;
                            interaction_message=TextFormat("The Boatejo fills your tank - %d kr",cost);interaction_remaining=3;
                        }
                    }
            // CALL MY CAR (the pause menu): the valet's list of the cars he keeps, for a fee.
            if(call_pressed) {
                call_pressed=false;
                if(!driven && !motor_menu.is_open()) {motor_site=-1;motor_car.clear();open_motor(MotorScreen::Call,0);}
            }
            // The valet on his way: the car turns up on the nearest road beside the player.
            if(valet_call>=0 && (valet_call_in-=dt)<=0) {
                valet_call_in=3;   // (no room yet: he tries again in a moment)
                auto& c=owned_cars[static_cast<std::size_t>(std::min<int>(valet_call,static_cast<int>(owned_cars.size())-1))];
                const world::roads::RoadGraph graph(verda_region);
                const Vector3 near=player.position;
                const auto spot=graph.nearest(near);
                bool placed=false;
                if(spot.edge>=0 && c.stored=="garage" && std::hypot(spot.point.x-near.x,spot.point.z-near.z)<120) {
                    const float heading=std::atan2(spot.direction.x,spot.direction.z)*RAD2DEG;
                    const Vector3 right{-spot.direction.z,0,spot.direction.x};
                    for(const int k:{0,1,-1,2,-2,3,-3}) {
                        Vector3 p=Vector3Add(spot.point,Vector3Add(Vector3Scale(right,spot.width*.3F),Vector3Scale(spot.direction,7.0F*static_cast<float>(k))));
                        p.y=vehicles.ground(p,p.y+60);
                        if(!vehicles.fits(verda_region,p,heading,c.definition)) continue;
                        const auto before=c;
                        c.at=p;c.yaw=heading;c.stored.clear();
                        if((placed=spawn_owned(c))) break;
                        c=before;
                    }
                }
                if(placed) {
                    store_owned();loot_session.changed();
                    interaction_message="La Parkisto is here with your "+vehicle_name(c.definition)+" - parked on the road beside you";interaction_remaining=5;
                    valet_call=-1;
                } else if(c.stored!="garage") valet_call=-1;
            }
#ifdef OUTLAND_TOWBOAT
            // ---- La trenŝipo de Fora Haveno (docs/towboat.md): in the water far from land, or at the
            // helm of a wreck or a dry tank, she's called, comes, and takes you and your boat to harbour.
            {
                namespace tb=game::towboat;
                if(driven && vehicles.boat(driven->id)) towboat_boat=driven->id;
                const auto broken=[&](const world::WorldAsset* a) {
                    const auto* d=a ? vehicles.definition(*a) : nullptr;
                    return d && d->boat() && tb::in_trouble(a->vehicle.destroyed,a->vehicle.health,a->vehicle.engine,a->vehicle.fuel,d->rowed());
                };
                const auto* lost=towboat_boat.empty() ? nullptr : vehicles.asset(verda_region,towboat_boat);
                const bool at_helm=driven && lost && driven->id==towboat_boat;
                // Their boat comes too: the one they're at the helm of, or the wreck they swam from.
                const bool tow=broken(lost) && (at_helm || Vector3Distance(lost->position,player.position)<90);
                const bool in_need=player_health.alive() && !towboat.aboard() && ((at_helm && tow) || (!driven && swimming));
                towboat_mine=in_need && !towboat.out();
                if((towboat_look-=dt)<=0) {
                    towboat_look=.5F;
                    towboat_offshore=!driven && swimming;
                    for(int k=0;k<8 && towboat_offshore;++k) for(const float r:{16.0F,40.0F}) {
                        const float a=static_cast<float>(k)*PI/4;
                        // (Shallows, or a quay or its boats to climb out by.)
                        const Vector3 there{player.position.x+std::sin(a)*r,world::layout::sea_level-.3F,player.position.z+std::cos(a)*r};
                        const float depth=world::layout::sea_level-world::terrain::TerrainHeight::sample(there.x,there.z);
                        if(depth<1 || (depth<7 && world::physics::WorldCollision::boat_blocked(there,verda_region,.25F))) {towboat_offshore=false;break;}
                    }
                }
                const bool free_hands=!inventory_open && !motor_menu.is_open() && !(shop_open||store_open) && !creator_active;
                const auto& bound=settings.bindings[input::Action::Reload];
                const std::string reload_key=input::Bindings::name(bound[0]!=0 ? bound[0] : bound[1]);
                const std::string key=at_helm ? (touch_ui ? "RELOAD - " : reload_key+" - ") : (touch_ui ? "USE - " : "E - ");
                const bool pressed=free_hands && (at_helm ? controls.reload : controls.interact);
                const std::string price=tow ? (wallet.money>=tb::fee ? " ("+std::to_string(tb::fee)+" kr)" : " (on the house)") : " (free)";
                if(towboat_mine && (at_helm || (towboat_offshore && vehicles.nearest(verda_region,lot_feet)<0) || towboat_called) && (store_prompt.empty() || towboat_called)) {
                    if(store_prompt.empty()) store_prompt=key+"Voku la trenŝipon: the towboat comes for you"+price;
                    if(!at_helm) use_available=true;
                    if(pressed || towboat_called) {
                        if(!at_helm) input_system.player().interact=false;
                        const Vector3 who{player.position.x,world::layout::sea_level,player.position.z};
                        // (The other boats about, found once: her lane is sounded in a couple of thousand places.)
                        std::vector<Vector3> others;   // (y: half her length)
                        for(const auto& v:vehicles.vehicles()) {
                            if(v.id==towboat_boat || std::abs(v.position.x-who.x)>450 || std::abs(v.position.z-who.z)>450 || std::abs(v.position.y-who.y)>3) continue;
                            const auto* a=vehicles.asset(verda_region,v.id);
                            if(const auto* d=a ? vehicles.definition(*a) : nullptr;d && d->boat()) others.push_back({v.position.x,d->length*.5F+.5F,v.position.z});
                        }
                        const bool coming=towboat.call(at_helm ? lost->position : who,[&](float x,float z) {
                            game::boats::Water w{world::layout::sea_level-world::terrain::TerrainHeight::sample(x,z),false};
                            w.solid=w.depth<tb::draught || std::any_of(others.begin(),others.end(),[&](Vector3 o){return std::hypot(o.x-x,o.z-z)<o.y;}) ||
                                world::physics::WorldCollision::boat_blocked({x,world::layout::sea_level-.3F,z},verda_region,.25F,towboat_boat);
                            return w;
                        });
                        interaction_message=coming ? "La trenŝipo de Fora Haveno is on her way - stay where you are" : "The towboat can't get in to you here - make for open water";
                        interaction_remaining=5;
                        if(coming) sound_bus.emit(game::sound::SoundKind::Horn,towboat.position(),game::sound::radius::horn*3,0,match_time);
                    }
                } else if(towboat.stage()==tb::Stage::Coming && in_need && store_prompt.empty())
                    {
                    // (Where to look for her, as the camera faces.)
                    const Vector3 to=Vector3Subtract(towboat.position(),player.position),look=Vector3Subtract(camera.target,camera.position);
                    const float ahead=to.x*look.x+to.z*look.z,right=to.z*look.x-to.x*look.z;
                    store_prompt=TextFormat("La trenŝipo is coming, %s - %.0f m",std::abs(ahead)>=std::abs(right) ? (ahead>0 ? "ahead of you" : "behind you") :
                                            right>0 ? "on your right" : "on your left",towboat.gap(player.position));
                }
                else if(towboat.stage()==tb::Stage::Alongside && in_need) {
                    if(!towboat.in_reach(player.position,at_helm)) {
                        if(store_prompt.empty()) store_prompt=TextFormat("Swim to la trenŝipo - %.0f m",towboat.gap(player.position));
                    } else {
                        store_prompt=key+(tow ? "Take her line and climb aboard"+price : std::string("Climb aboard"));
                        if(!at_helm) use_available=true;
                        if(pressed) {
                            input_system.player().interact=false;
                            Vector3 out{};
                            if(at_helm) vehicles.exit(verda_region,out,true);
                            if(boat_fish) {boat_fish=false;fishing.stop();rod_in_hands=false;}
                            const auto* d=tow ? vehicles.definition(*lost) : nullptr;
                            towboat.board(d ? d->length*.5F : 0,d ? lost->position : Vector3{},d ? lost->rotation_y : 0);
                            if(tow && wallet.money>=tb::fee) {wallet.money-=tb::fee;loot_session.changed();}
                            weapons.holster();input_system.cancel_controls();
                            player.yaw=(towboat.yaw()+150)*DEG2RAD;player.pitch=-.12F;
                            interaction_message=tow ? "Safe aboard, and your boat is on the line" : "Safe aboard";interaction_remaining=4;
                        }
                    }
                } else if(towboat.aboard()) {
                    const auto to=tb::harbours(player.position).front();
                    store_prompt=std::string(touch_ui ? "USE - " : "E - ")+"Straight to "+to.name;use_available=true;
                    if(free_hands && controls.interact) {input_system.player().interact=false;towboat.hurry();}
                    if(!player_health.alive()) towboat.moor();
                    else if(towboat.arrived()) {
                        // Ashore; their boat patched up, with enough in the tank to get about, at a berth.
                        const char* where="";
                        if(towboat.towing_boat() && lost) if(const auto* d=vehicles.definition(*lost)) {
                            auto* boat=vehicles.asset(verda_region,towboat_boat);
                            for(const auto& berth:to.berths(d->length)) {
                                if(!vehicles.fits(verda_region,berth.at,berth.yaw,d->id) || !vehicles.place(verda_region,towboat_boat,berth.at,berth.yaw)) continue;
                                boat->vehicle.destroyed=false;
                                boat->vehicle.health=std::max(boat->vehicle.health,60.0F);boat->vehicle.engine=std::max(boat->vehicle.engine,60.0F);
                                boat->vehicle.fuel=std::max(boat->vehicle.fuel,.3F);
                                where=" - your boat is patched up and moored close by";
                                for(auto& c:owned_cars) if(c.vehicle==towboat_boat) {c.at=boat->position;c.yaw=boat->rotation_y;c.fuel=boat->vehicle.fuel;store_owned();loot_session.changed();}
                                break;
                            }
                            vehicle_dirty=true;
                        }
                        towboat.moor();towboat_fade=1;
                        player.position=Vector3Add(to.ashore,{0,1,0});player.vertical_velocity=0;player.grounded=true;
                        player.yaw=to.yaw*DEG2RAD;player.pitch=0;
                        interaction_message="Ashore at "+to.name+where;interaction_remaining=6;
                    }
                }
                if(towboat.given_up() || ((towboat.stage()==tb::Stage::Coming || towboat.stage()==tb::Stage::Alongside) && !driven && !swimming && player.grounded)) towboat.dismiss();
                towboat_called=false;
            }
#endif
            // ---- Akvario de Suda Haveno (docs/aquarium.md): the desk, where Ana Horvat tells you about
            // the night the tanks drained and takes the lost fish home; and the lost fish themselves,
            // netted as you come up to one - from the quay or swimming, or from a boat out at sea.
            if(verda_region.coastal_layout()) {
                namespace aqw=world::aquarium;
                namespace aqg=game::aquarium;
                if(aquarium_read!=wallet.aquarium) {
                    if(!aquarium_hunt.parse(wallet.aquarium)) aquarium_hunt={};
                    aquarium_read=wallet.aquarium;
                }
                const auto save_hunt=[&] {wallet.aquarium=aquarium_hunt.serialise();aquarium_read=wallet.aquarium;loot_session.changed();};
                const auto fish_name=[](std::size_t i) {
                    const auto& kind=game::fishing::info(aqg::lost[i].species);
                    return std::string(kind.name)+" ("+kind.english+")";
                };
                if(!driven && !motor_menu.is_open() && aqw::at_desk(lot_feet)) {
                    use_available=true;
                    if(store_prompt.empty())
                        store_prompt=std::string(touch_ui ? "USE - " : "E - ")+
                                     (aquarium_hunt.carried()>0 ? "Bring the fish home ("+std::to_string(aquarium_hunt.carried())+" in the live well)" : "Talk to Ana Horvat");
                    if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                        input_system.player().interact=false;
                        if(!aquarium_hunt.started()) {
                            aquarium_hunt.start();save_hunt();
                            interaction_message="Ana Horvat: \"The valve on the sea-water pipe failed in the night and drained every tank into the sea. "
                                                "Twenty-two of our fish are out there - in the harbours, off the rocks, out on the open sea and far out in the deep. "
                                                "Bring them home to us? Your map shows where each was seen. A boat for the ones out at sea.\"";
                            interaction_remaining=14;
                        } else if(aquarium_hunt.carried()>0) {
                            const int n=aquarium_hunt.carried();
                            const auto pay=aquarium_hunt.deliver();
                            wallet.money+=pay;save_hunt();
                            interaction_message=aquarium_hunt.done() ?
                                "Ana Horvat: \"All twenty-two home! Stefan is in tears - he says the place is half yours now. Take this: "+kr(pay)+".\"" :
                                "Ana Horvat: \""+std::to_string(n)+(n==1 ? " more home in its tank" : " more home in their tanks")+" - thank you! "+kr(pay)+". "+
                                std::to_string(aqg::lost_count-static_cast<std::size_t>(aquarium_hunt.home()))+" still out there.\"";
                            interaction_remaining=8;
                        } else if(aquarium_hunt.done()) {
                            interaction_message="Ana Horvat: \"Every tank full, thanks to you. Free entry for life - and Stefan wants you at Sunday dinner.\"";
                            interaction_remaining=6;
                        } else {
                            const int i=aquarium_hunt.nearest_lost(lot_feet,1e9F);
                            interaction_message="Ana Horvat: \""+std::to_string(aquarium_hunt.home())+" of 22 home. Someone saw a "+
                                                (i>=0 ? fish_name(static_cast<std::size_t>(i))+" "+aqg::lost[static_cast<std::size_t>(i)].where : std::string("fish"))+".\"";
                            interaction_remaining=7;
                        }
                    }
                }
                // Netting: up to a lost fish, slow (on the quay, swimming, or a boat barely moving).
                {
                    const Vector3 at=driven ? driven->position : lot_feet;
                    const int i=aquarium_hunt.nearest_lost(at,12);
                    if(i>=0) {
                        const auto& fish=aqg::lost[static_cast<std::size_t>(i)];
                        const auto* boat_asset=driven ? vehicles.asset(verda_region,driven->id) : nullptr;
                        const auto* boat_type=boat_asset ? vehicles.definition(*boat_asset) : nullptr;
                        const bool in_boat=boat_type && boat_type->boat();
                        const float reach=aqg::net_reach(fish.reach)+(in_boat ? boat_type->length*.5F : 0);
                        const float d=std::hypot(at.x-fish.at.x,at.z-fish.at.z);
                        const bool slow=!driven || (in_boat && std::abs(driven->speed)<3);
                        if(d<reach && slow && (!driven || in_boat) && at.y<fish.at.y+7) {
                            if(aqg::needs_boat(fish.reach) && !in_boat) {
                                if(store_prompt.empty()) store_prompt="Too big to net swimming - bring a boat";
                            } else {
                                aquarium_hunt.net(static_cast<std::size_t>(i));save_hunt();
                                aquarium_splash=1;aquarium_splash_at=fish.at;
                                interaction_message="Netted! "+fish_name(static_cast<std::size_t>(i))+" - into the live well. Bring it home to Akvario de Suda Haveno ("+
                                                    std::to_string(aquarium_hunt.carried())+" carried)";
                                interaction_remaining=6;
                            }
                        }
                    }
                }
            }
            // ---- The garages: the keypad by each door (for sale, or the owner's list).
            for(std::size_t gi=0;gi<home::garages.size();++gi) {
                const auto& g=home::garages[gi];
                if(driven || motor_menu.is_open() || !g.at_keypad(lot_feet)) continue;
                use_available=true;
                if(store_prompt.empty())
                    store_prompt=std::string(touch_ui ? "USE - " : "E - ")+std::string(g.name)+
                                 (garage_owned(g) ? " (yours)" : g.price>0 ? " - for sale, "+kr(g.price) : " - comes with the house");
                if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                    input_system.player().interact=false;
                    motor_site=-1;motor_car.clear();home_choice=gi;
                    open_motor(MotorScreen::HomeGarage,0);
                }
            }
            // Each roller door: up for its owner coming up the apron (or inside), and while anything
            // stands in the doorway; down otherwise. Solid while down.
            for(std::size_t gi=0;gi<home::garages.size();++gi) {
                const auto& g=home::garages[gi];
                auto& door=home_door[gi];
                const Vector3 who=driven ? driven->position : lot_feet;
                bool up=garage_owned(g) && (g.out_front(who) || g.inside(who,-1));
                if(door>.5F)
                    for(const auto& v:vehicles.vehicles()) if(g.in_doorway(v.position)) up=true;
                const float was=door;
                door=std::clamp(door+(up ? 2.4F : -1.6F)*dt,0.0F,g.door_height);
                const bool open=door>g.door_height-.4F;
                if((was>g.door_height-.4F)!=open) {
                    for(auto& town:verda_region.runtime_settlements())
                        for(auto& a:town.assets) if(a.model_path.ends_with(g.door_model)) a.collision=!open;
                    world::physics::WorldCollision::invalidate_index();
                }
            }
            // What's parked inside: repaired and filled up (the owner's own, stopped).
            if((home_service+=dt)>2) {
                home_service=.01F;
                for(const auto& c:owned_cars) {
                    auto* a=c.vehicle.empty() ? nullptr : vehicles.asset(verda_region,c.vehicle);
                    const auto* g=a ? in_own_garage(a->position) : nullptr;
                    if(!g || a->vehicle.destroyed) continue;
                    const int i=vehicles.find(c.vehicle);
                    if(i<0 || std::abs(vehicles.vehicles()[static_cast<std::size_t>(i)].speed)>.5F) continue;
                    if(autos::repair_cost(a->vehicle)>0 || a->vehicle.fuel<.99F) {
                        autos::repair(a->vehicle);a->vehicle.fuel=1;vehicle_dirty=true;
                        if(driven && driven->id==c.vehicle) {interaction_message=std::string(g->name)+": repaired and filled up";interaction_remaining=3;}
                    }
                }
            }
            // Your own car stopped in one of your homes' one-car spots: say it's kept there (once a stop).
            {
                std::string here;
                if(driven && std::abs(driven->speed)<.5F)
                    for(const auto& c:owned_cars) if(c.vehicle==driven->id && c.stored.empty() && !in_own_garage(driven->position)) {
                        for(const auto& home:homes_for_sale)
                            if(game::economy::parked_at(home,driven->position) && game::economy::owns(loot_session.economy(),home)) {here=home.id;
                                if(here!=home_kept_note) {
                                    bool full=false;   // (one car a home: another of yours already in the spot)
                                    for(const auto& o:owned_cars) full=full || (o.vehicle!=c.vehicle && o.stored.empty() && game::economy::parked_at(home,o.at));
                                    interaction_message=full ? home.name+" keeps one car, and one of yours is already here" :
                                                               "Kept at home: "+home.name+" - your car here doesn't count toward the 12 out";
                                    interaction_remaining=4;
                                }
                                break;}
                        break;
                    }
                home_kept_note=here;
            }
            // ---- The trailers: HITCH (J, or the button) does what fits where you are - hitch or drop
            // one, drive a car up onto one, launch a boat off one down a ramp, winch a boat back on.
            {
                const bool go=(controls.hitch || tow_pressed) && !motor_menu.is_open();
                tow_pressed=false;
                tow_action.clear();
                auto* da=driven ? vehicles.asset(verda_region,driven->id) : nullptr;
                const auto* dd=da ? vehicles.definition(*da) : nullptr;
                std::string said;
                // Out of the vehicle onto the ground beside trailer `i` (to load it, or after).
                const auto step_off=[&](int i)->bool {
                    Vector3 out{};
                    if(!vehicles.exit(verda_region,out,true)) return false;
                    const auto pose=game::towing::pose(towing.trailers()[static_cast<std::size_t>(i)]);
                    const float a=pose.yaw*DEG2RAD;
                    Vector3 side{pose.centre.x+std::cos(a)*2.6F,0,pose.centre.z-std::sin(a)*2.6F};
                    side.y=vehicles.ground(side,pose.centre.y+3);
                    player.position=Vector3Add(side,{0,1,0});player.vertical_velocity=0;vehicle_renderer.reset_camera();
                    return true;
                };
                if(da && dd && da->vehicle.definition!="semi" && std::abs(driven->speed)<1.0F && !creator_active) {
                    if(const int i=towing.hitched_to(driven->id);i>=0) {
                        auto& t=towing.trailers()[static_cast<std::size_t>(i)];
                        const auto* r=ramps::at(game::towing::pose(t).centre,2);
                        if(r && r->on(game::towing::pose(t).centre,2) && !t.cargo.empty() && t.boat) {
                            tow_action="LAUNCH THE BOAT";
                            if(go) said=towing.launch(verda_region,vehicles,i,*r) ? "Off she slides into the water - walk down the jetty and USE to board her"
                                                                                : "No room in the water off the foot - wait for it to clear";
                        } else {
                            tow_action="DROP THE TRAILER";
                            if(go) said=towing.drop_or_hitch(verda_region,vehicles,driven->id);
                        }
                    } else if(dd->boat()) {
                        if(const auto* r=ramps::off_foot(da->position,18))
                            if(const int i=towing.on_ramp(*r);i>=0) {
                                tow_action="WINCH ONTO THE TRAILER";
                                if(go) {
                                    const std::string id=driven->id;
                                    if(!is_mine(id)) said="Only your own boat goes on your trailer";
                                    else if(!game::towing::fits(true,dd->length*dd->world_scale(),dd->width*dd->world_scale())) said="She's too big for the trailer - keep her in a slip at a Boatejo";
                                    else if(step_off(i)) {said=towing.load(verda_region,vehicles,i,id);vehicle_dirty=true;store_owned();}
                                }
                            }
                    } else {
                        std::string why;
                        if(const int i=towing.hitchable(verda_region,vehicles,driven->id,&why);i>=0) {
                            tow_action="HITCH THE TRAILER";
                            if(go) said=towing.drop_or_hitch(verda_region,vehicles,driven->id);
                        } else if(const int k=is_mine(driven->id) ? towing.loadable(verda_region,vehicles,driven->id) : -1;k>=0) {
                            tow_action="DRIVE UP ONTO THE TRAILER";
                            if(go) {
                                const std::string id=driven->id;
                                if(step_off(k)) {said=towing.load(verda_region,vehicles,k,id);vehicle_dirty=true;store_owned();}
                            }
                        } else if(go && game::towing::can_tow(dd->id) && !why.empty()) said=why;
                    }
                }
                if(!said.empty()) {interaction_message=said;interaction_remaining=4;}
                // On foot beside a trailer with a car on it: USE takes it off the back.
                if(!driven && !motor_menu.is_open())
                    if(const int i=towing.nearest(lot_feet,4.5F);i>=0) {
                        const auto& t=towing.trailers()[static_cast<std::size_t>(i)];
                        if(!t.cargo.empty() && store_prompt.empty()) {
                            use_available=true;
                            store_prompt=t.boat ? std::string("Your boat comes off at a Lanĉejo: back the trailer down a slipway and HITCH")
                                                : std::string(touch_ui ? "USE - " : "E - ")+"Unload the car (off the back)";
                            if(!t.boat && controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                                input_system.player().interact=false;
                                if(towing.unload(verda_region,vehicles,i)) {vehicle_dirty=true;store_owned();interaction_message="Unstrapped and rolled off the back";}
                                else interaction_message="No room behind the trailer to roll it off";
                                interaction_remaining=3;
                            }
                        }
                    }
            }
            if(at_desk>=0) {
                use_available=true;
                if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                    input_system.player().interact=false;
                    motor_site=at_desk;motor_car.clear();
                    open_motor(MotorScreen::Dealer,0);
                }
            } else if(show_car>=0) {
                use_available=true;
                if(controls.interact && !inventory_open && !(shop_open||store_open) && !poker_open) {
                    input_system.player().interact=false;
                    if(const char* why=sell(show_car,show_site)) {interaction_message=why;interaction_remaining=3;}
                }
            }
            // (Walked off from a kiosk or the valet's booth: its list closes.)
            if(motor_menu.is_open() && (motor_screen==MotorScreen::Boats || motor_screen==MotorScreen::Delivery || motor_screen==MotorScreen::Marina) &&
               marina_desk(lot_feet)<0) leave_motor();
            if(motor_menu.is_open() && motor_screen==MotorScreen::HomeGarage && !home::garages[std::min(home_choice,home::garages.size()-1)].at_keypad(lot_feet)) leave_motor();
            if(motor_menu.is_open() && motor_screen==MotorScreen::Valet && !valet_desk(lot_feet)) leave_motor();
            if(motor_menu.is_open()) {
                const auto act=motor_menu.input(screen_width,screen_height,IsWindowFocused());
                auto* car=served();
                const bool at_depot=motor_site>=0 && motor_site<static_cast<int>(motor_sites.size()) &&
                    motor_sites[static_cast<std::size_t>(motor_site)].kind==world::motor::Kind::Depot;
                const auto pay=[&](int price) {
                    if(at_depot && career.trucker()) price=price*7/10;   // the brotherhood's price at the company shed
                    if(wallet.money<price) {motor_menu.set_status("Not enough kronoj");return false;}
                    wallet.money-=price;loot_session.changed();return true;
                };
                const auto fit=[&](autos::Mods m,int price,const char* done) {
                    if(!car || !pay(price)) return;
                    autos::apply(m,car->vehicle);vehicle_dirty=true;
                    for(auto& c:owned_cars) if(c.vehicle==car->id) c.mods=m;
                    store_owned();
                    motor_menu.set_status(done);
                };
                const int chosen=act.chosen;
                const auto mods=car ? autos::mods_of(car->vehicle) : autos::Mods{};
                if(act.back) {
                    if(at_depot && (motor_screen==MotorScreen::Paint || motor_screen==MotorScreen::Engine || motor_screen==MotorScreen::Bumper ||
                                    motor_screen==MotorScreen::Plating || motor_screen==MotorScreen::Gun || motor_screen==MotorScreen::Tanks))
                        open_motor(MotorScreen::Depot,motor_screen==MotorScreen::Engine ? 1 : motor_screen==MotorScreen::Plating ? 2 : motor_screen==MotorScreen::Gun ? 3 :
                                                      motor_screen==MotorScreen::Tanks ? 4 : motor_screen==MotorScreen::Paint ? 5 : 6);
                    else if(motor_screen==MotorScreen::Delivery) open_motor(MotorScreen::Boats,std::max(boat_choice,0));
#ifdef OUTLAND_WORKSHOP
                    else if(motor_screen==MotorScreen::Estimate) open_motor(MotorScreen::Builds,package_index);
                    else if(motor_screen==MotorScreen::Builds || motor_screen==MotorScreen::Service ||
                            motor_screen==MotorScreen::Performance || motor_screen==MotorScreen::Style)
                        open_motor(MotorScreen::Workshop,motor_screen==MotorScreen::Service?0:motor_screen==MotorScreen::Builds?1:motor_screen==MotorScreen::Performance?2:3);
                    else if(const auto it=std::find(workshop_rows.begin(),workshop_rows.end(),motor_screen);it!=workshop_rows.end()){
                        int index=static_cast<int>(it-workshop_rows.begin());
                        auto reopen=[&](const auto& list,MotorScreen group){
                            auto pos=std::find(std::begin(list),std::end(list),index);
                            if(pos!=std::end(list)) open_motor(group,static_cast<int>(pos-std::begin(list)));
                        };
                        reopen(game::workshop::performance,MotorScreen::Performance);
                        reopen(game::workshop::styling,MotorScreen::Style);
                    }
#else
                    else if(const auto row=std::find(workshop_rows.begin(),workshop_rows.end(),motor_screen);row!=workshop_rows.end())
                        open_motor(MotorScreen::Workshop,static_cast<int>(row-workshop_rows.begin()));
#endif
                    else leave_motor();
                } else if(chosen>=0 && (motor_screen==MotorScreen::Marina || motor_screen==MotorScreen::Valet || motor_screen==MotorScreen::Call)) {
                    const int j=chosen<static_cast<int>(storage_rows.size()) ? storage_rows[static_cast<std::size_t>(chosen)] : -2;
                    auto* c=j>=0 && j<static_cast<int>(owned_cars.size()) ? &owned_cars[static_cast<std::size_t>(j)] : nullptr;
                    if(motor_screen==MotorScreen::Marina) {
                        if(j==-1) open_motor(MotorScreen::Boats,0);
                        else if(j==-3) {
                            // The hold's catch, at the Fiŝmerkato's price.
                            const auto& site=world::marina::marinas[static_cast<std::size_t>(std::max(marina_open,0))];
                            int fish=0,total=0;
                            for(auto& [boat,hold]:fish_holds) {
                                const auto* a=vehicles.asset(verda_region,hold_vehicle(boat));
                                if(!a || site.slip_at(a->position)<0) continue;
                                for(const auto& f:hold) {++fish;total+=landed_price(f);}
                                hold.clear();
                            }
                            wallet.money+=total;loot_session.changed();
                            motor_menu.set_status(TextFormat("%d fish sold - %d kr",fish,total));
                            open_motor(MotorScreen::Marina,0);
                        }
                        else if(c && c->stored.empty()) {
                            // Into the shed: off the water, kept until launched at any marina.
                            if(autos::in_storage(owned_cars)>=autos::max_stored) motor_menu.set_status("Storage is full: 20 kept already");
                            else {
                                if(auto* a=vehicles.asset(verda_region,c->vehicle)) {c->fuel=a->vehicle.fuel;c->mods=autos::mods_of(a->vehicle);}
                                vehicles.remove(verda_region,c->vehicle);
                                c->vehicle.clear();c->stored=std::string(world::marina::marinas[static_cast<std::size_t>(std::max(marina_open,0))].id);
                                store_owned();loot_session.changed();vehicle_dirty=true;
                                motor_menu.set_status(("Your "+vehicle_name(c->definition)+" is lifted out and kept in the shed").c_str());
                                open_motor(MotorScreen::Marina,0);
                            }
                        } else if(c) {
                            if(owned_out()>=autos::max_owned) motor_menu.set_status("You've 12 out already - store one first");
                            else if(launch(*c,std::max(marina_open,0))) {
                                store_owned();loot_session.changed();vehicle_dirty=true;
                                const auto name=vehicle_name(c->definition);
                                leave_motor();
                                interaction_message="Your "+name+" is in her slip. Walk out along the finger and USE";interaction_remaining=5;
                            } else motor_menu.set_status("No free slip here takes her - try another Boatejo, or move a boat");
                        }
                    } else if(c && c->stored=="garage") {
                        if(owned_out()>=autos::max_owned) motor_menu.set_status("You've 12 out already - leave one with La Parkisto first");
                        else if(motor_screen==MotorScreen::Call) {
                            if(wallet.money<valet_fee) motor_menu.set_status("Not enough kronoj");
                            else {
                                wallet.money-=valet_fee;loot_session.changed();
                                valet_call=j;
                                const float far=garage_here ? std::hypot(garage_site.origin.x-player.position.x,garage_site.origin.z-player.position.z) : 600;
                                valet_call_in=std::clamp(12+far/40,12.0F,60.0F);
                                const auto name=vehicle_name(c->definition);
                                leave_motor();
                                interaction_message=TextFormat("La Parkisto is on the way with your %s - about %d seconds",name.c_str(),static_cast<int>(valet_call_in));
                                interaction_remaining=5;
                            }
                        } else {
                            const auto before=*c;
                            c->at=garage_site.valet_bay();c->yaw=garage_site.valet_yaw();c->stored.clear();
                            if(vehicles.fits(verda_region,c->at,c->yaw,c->definition) && spawn_owned(*c)) {
                                store_owned();loot_session.changed();vehicle_dirty=true;
                                const auto name=vehicle_name(c->definition);
                                leave_motor();
                                interaction_message="Your "+name+" is waiting in the yellow bay";interaction_remaining=4;
                            } else {*c=before;motor_menu.set_status("The bay's taken - move the car standing in it first");}
                        }
                    }
                } else if(chosen>=0 && (car || motor_screen==MotorScreen::Dealer || motor_screen==MotorScreen::Boats || motor_screen==MotorScreen::Delivery ||
                                        motor_screen==MotorScreen::HomeGarage)) {
                    switch(motor_screen) {
                    case MotorScreen::Pump: {
                        const float before=car->vehicle.fuel;
                        const auto money=wallet.money;
                        car->vehicle.fuel=autos::fill(before,wallet.money);
                        loot_session.changed();vehicle_dirty=true;
                        motor_menu.set_status(car->vehicle.fuel>before ? TextFormat("Filled up: %lld kr. Thank you for choosing Marnafto",static_cast<long long>(money-wallet.money)) : "Not enough kronoj");
                        open_motor(MotorScreen::Pump,0);
                        break;
                    }
                    case MotorScreen::Depot: {
                        const bool rig=car->vehicle.definition=="semi" || car->vehicle.definition=="truck";
                        if(chosen==0) {
                            const int cost=autos::repair_cost(car->vehicle)+(car->vehicle.fuel<.999F ? autos::fill_cost(car->vehicle.fuel) : 0);
                            if(cost>0 && pay(cost)) {autos::repair(car->vehicle);car->vehicle.fuel=1;vehicle_dirty=true;motor_menu.set_status("Serviced: good as new, tank full");}
                            open_motor(MotorScreen::Depot,0);
                        } else if((chosen==2 || chosen==3) && !rig) motor_menu.set_status("Plating and roof guns are for working trucks - a rig or a pickup");
                        else if(chosen==4 && car->vehicle.definition!="semi") motor_menu.set_status("Long-range tanks are for big rigs");
                        else open_motor(chosen==1 ? MotorScreen::Engine : chosen==2 ? MotorScreen::Plating : chosen==3 ? MotorScreen::Gun :
                                        chosen==4 ? MotorScreen::Tanks : chosen==5 ? MotorScreen::Paint : MotorScreen::Bumper,0);
                        break;
                    }
                    case MotorScreen::Plating: {auto m=mods;m.plating=chosen;fit(m,autos::platings[static_cast<std::size_t>(chosen)].price,chosen ? "Plated - let them shoot" : "The plating comes off");open_motor(MotorScreen::Plating,chosen);break;}
                    case MotorScreen::Tanks: {auto m=mods;m.tank=chosen;fit(m,autos::tanks[static_cast<std::size_t>(chosen)].price,chosen ? "The new tanks are in - more road between fills" : "Back to the factory tanks");open_motor(MotorScreen::Tanks,chosen);break;}
                    case MotorScreen::Gun: {auto m=mods;m.gun=chosen;fit(m,autos::guns[static_cast<std::size_t>(chosen)].price,chosen ? "The gun is on the roof - FIRE at the wheel works it" : "The gun comes off");open_motor(MotorScreen::Gun,chosen);break;}
#ifdef OUTLAND_WORKSHOP
                    case MotorScreen::Service: {
                        int fee=game::workshop::cost(car->vehicle,chosen);
                        if(fee>0 && pay(fee)){
                            game::workshop::repair(car->vehicle,chosen);
                            vehicle_dirty=true;
                            motor_menu.set_status("Service complete");
                        }
                        open_motor(MotorScreen::Service,chosen);
                        break;
                    }
                    case MotorScreen::Builds:
                        package_index=chosen;
                        open_motor(MotorScreen::Estimate,0);
                        break;
                    case MotorScreen::Estimate: {
                        auto q=game::workshop::quote(mods,car->vehicle.definition=="semi",package_index);
                        if(!q.changes.empty() && chosen==static_cast<int>(q.changes.size()))
                            fit(q.mods,q.price,"Package installed");
                        open_motor(MotorScreen::Builds,package_index);
                        break;
                    }
                    case MotorScreen::Performance:
                        open_motor(workshop_rows[game::workshop::performance[chosen]],0);break;
                    case MotorScreen::Style:
                        open_motor(workshop_rows[game::workshop::styling[chosen]],0);break;
#endif
                    case MotorScreen::Workshop:
#ifdef OUTLAND_WORKSHOP
                        open_motor(chosen==0?MotorScreen::Service:chosen==1?MotorScreen::Builds:
                                   chosen==2?MotorScreen::Performance:MotorScreen::Style,0);
                        break;
#else
                        if(chosen<static_cast<int>(workshop_rows.size())) {open_motor(workshop_rows[static_cast<std::size_t>(chosen)],0);break;}
                        if(pay(autos::repair_cost(car->vehicle))) {autos::repair(car->vehicle);vehicle_dirty=true;motor_menu.set_status("Good as new");}
                        open_motor(MotorScreen::Workshop,static_cast<int>(workshop_rows.size()));
                        break;
#endif
                    case MotorScreen::Paint: {
                        auto m=mods;m.paint=chosen-1;
                        fit(m,chosen==0 ? 0 : autos::paints[static_cast<std::size_t>(chosen-1)].price,chosen==0 ? "Back to the factory colour" : "A fresh coat of paint");
                        open_motor(MotorScreen::Paint,chosen);
                        break;
                    }
                    case MotorScreen::Engine: {
                        const auto choices=autos::engine_choices(car->vehicle.definition=="semi");
                        if(chosen>=static_cast<int>(choices.size())) break;
                        auto m=mods;m.engine=choices[static_cast<std::size_t>(chosen)];
                        fit(m,autos::engines[static_cast<std::size_t>(m.engine)].price,"The new engine is in");open_motor(MotorScreen::Engine,chosen);break;
                    }
                    case MotorScreen::Tires: {auto m=mods;m.tires=chosen;fit(m,autos::tires[static_cast<std::size_t>(chosen)].price,"New tyres on");open_motor(MotorScreen::Tires,chosen);break;}
                    case MotorScreen::Bumper: {auto m=mods;m.bumper=chosen;fit(m,autos::bumpers[static_cast<std::size_t>(chosen)].price,"Bolted on");open_motor(MotorScreen::Bumper,chosen);break;}
                    case MotorScreen::Exhaust: {auto m=mods;m.exhaust=chosen;fit(m,autos::exhausts[static_cast<std::size_t>(chosen)].price,chosen ? "Give it a rev - hear that?" : "Quiet again");open_motor(MotorScreen::Exhaust,chosen);break;}
                    case MotorScreen::Spoiler: {auto m=mods;m.spoiler=chosen;fit(m,autos::spoilers[static_cast<std::size_t>(chosen)].price,chosen ? "Bolted to the boot" : "The spoiler comes off");open_motor(MotorScreen::Spoiler,chosen);break;}
                    case MotorScreen::Tint: {auto m=mods;m.tint=chosen;fit(m,autos::tints[static_cast<std::size_t>(chosen)].price,chosen ? "Tinted" : "Clear glass again");open_motor(MotorScreen::Tint,chosen);break;}
                    case MotorScreen::Rims: {auto m=mods;m.rims=chosen;fit(m,autos::rims[static_cast<std::size_t>(chosen)].price,"New rims on");open_motor(MotorScreen::Rims,chosen);break;}
                    case MotorScreen::Glow: {auto m=mods;m.glow=chosen;fit(m,autos::glows[static_cast<std::size_t>(chosen)].price,chosen ? "Lit up underneath" : "The lights come off");open_motor(MotorScreen::Glow,chosen);break;}
                    case MotorScreen::Livery: {auto m=mods;m.livery=chosen;fit(m,autos::liveries[static_cast<std::size_t>(chosen)].price,chosen ? "Painted on - looks the part" : "Back to plain paint");open_motor(MotorScreen::Livery,chosen);break;}
                    case MotorScreen::Suspension: {auto m=mods;m.suspension=chosen;fit(m,autos::suspensions[static_cast<std::size_t>(chosen)].price,
                        chosen==3 ? "Lifted - mind your head getting in" : chosen ? "Down low - mind the kerbs" : "Back to the factory springs");open_motor(MotorScreen::Suspension,chosen);break;}
                    case MotorScreen::Brakes: {auto m=mods;m.brakes=chosen;fit(m,autos::brake_kits[static_cast<std::size_t>(chosen)].price,chosen ? "New brakes in - go easy the first few stops" : "Factory brakes again");open_motor(MotorScreen::Brakes,chosen);break;}
                    case MotorScreen::Horn: {auto m=mods;m.horn=chosen;fit(m,autos::horns[static_cast<std::size_t>(chosen)].price,"Wired in - give it a toot (H)");open_motor(MotorScreen::Horn,chosen);break;}
                    case MotorScreen::Dealer: {
                        if(const char* why=sell(chosen,motor_site)) {motor_menu.set_status(why);break;}
                        leave_motor();
                        break;
                    }
                    case MotorScreen::Boats: {
                        // A boat that fits a trailer: how she's to come (a slip, or a trailer).
                        if(chosen==static_cast<int>(autos::boatyard.size())) {
                            if(const char* why=sell_trailer()) {motor_menu.set_status(why);break;}
                            leave_motor();
                            break;
                        }
                        if(const auto* d=chosen<static_cast<int>(autos::boatyard.size()) ? vehicles.registry().find(autos::boatyard[static_cast<std::size_t>(chosen)].definition) : nullptr;
                           d && game::towing::fits(true,d->length,d->width)) {
                            boat_choice=chosen;
                            open_motor(MotorScreen::Delivery,0);
                            break;
                        }
                        if(const char* why=sell_boat(chosen)) {motor_menu.set_status(why);break;}
                        leave_motor();
                        break;
                    }
                    case MotorScreen::Delivery: {
                        if(const char* why=sell_boat(boat_choice,chosen==1)) {motor_menu.set_status(why);break;}
                        leave_motor();
                        break;
                    }
                    case MotorScreen::HomeGarage: {
                        const auto& g=home::garages[std::min(home_choice,home::garages.size()-1)];
                        if(garage_owned(g) || g.price<=0) break;
                        if(wallet.money<g.price) {motor_menu.set_status("Not enough kronoj - "+kr(g.price));break;}
                        wallet.money-=g.price;
                        wallet.properties.push_back(std::string(g.id));
                        loot_session.changed();
                        leave_motor();
                        interaction_message=std::string(g.name)+" is yours! The door rises as you come up the apron. Park inside: kept, repaired and filled up";
                        interaction_remaining=7;
                        break;
                    }
                    default: break;
                    }
                }
            }
        }
        if(controls.interact && !creator_active && !inventory_open && !(shop_open||store_open||motor_menu.is_open()||gear_menu.is_open()) && !poker_open && !at_table) {
            Vector3 exit{};
            if(train_ride.riding()) {
                // Aboard La Levita: off onto the platform at the station it stands at.
                Vector3 out{};
                if(train_ride.alight(GetTime(),levita_street(),out)) {
                    player.position=Vector3Add(out,{0,1,0});player.vertical_velocity=0;
                    interaction_message="Off La Levita";
                } else {
                    const int next=game::transit::levita::next_stop(train_ride.train(),GetTime());
                    interaction_message=std::string("Get off at the next station: ")+(next>=0 ? world::north::stations[static_cast<std::size_t>(next)].name : "?");
                }
                interaction_remaining=3;
            } else if(bus_ride>=0) {
                // On the bus: off at a stop, toward the shelter.
                if(bus_line.alight(bus_ride)) {
                    player.position=Vector3Add(bus_exit_point(bus_line,bus_ride,verda_region),{0,1,0});player.vertical_velocity=0;
                    bus_ride=-1;vehicle_renderer.reset_camera();
                    interaction_message="Off the bus";
                } else {
                    // Between stops: ring the bell, and off at the next one.
                    const auto& bus=bus_line.buses()[static_cast<std::size_t>(bus_ride)];
                    bus_line.set_destination(bus_ride,bus.next_stop);
                    interaction_message="Ding! Getting off at the next stop: "+bus_line.stops()[static_cast<std::size_t>(bus.next_stop)].town;
                }
            } else if(riding_now) {
                // USE in the passenger seat: "Pull over here."
                player_crew.end_ride(br_bots,bot_drivers,vehicles,verda_region);
                interaction_message="Your crew pulls over";
            } else if(vehicles.driver()){
                // (Not on the press that got you in, or a second tap right after it: a double tap
                // on USE used to drop you straight back out.)
                Vector3 shore{};
                const auto* boat=vehicles.asset(verda_region,vehicles.driver()->id);
                const auto* boat_def=boat ? vehicles.definition(*boat) : nullptr;
                if(GetTime()-entered_at<.75) {}
                // Fishing from her: USE puts the rod away (you're back at the helm).
                else if(boat_fish) {
                    boat_fish=false;fishing.stop();rod_in_hands=false;
                    interaction_message="Rod away - back at the helm";interaction_remaining=2;
                }
                // Stopped out at sea with a rod in the bag: the rod comes out over the side.
                else if(boat_def && boat_def->boat() && game::rules_for(game_mode).civilian_life && std::abs(vehicles.driver()->speed)<1.5F &&
                        loot_session.inventory().count("fishing_rod")>0 && !vehicles.landing(verda_region,shore)) {
                    boat_fish=true;fishing.start();rod_in_hands=true;weapons.holster();
                    fish_yaw=boat->rotation_y*DEG2RAD+PI/2;
                    interaction_message=touch_ui ? "Hold ROD to cast, release to throw. HELM puts it away, SWIM goes overboard"
                                                 : "Rod out over the side - hold FIRE to wind up, let go to cast. USE puts it away, SPACE goes over the side";
                    interaction_remaining=5;
                }
                else if(vehicles.exit(verda_region,exit)){player.position=Vector3Add(exit,{0,1,0});player.vertical_velocity=0;vehicle_renderer.reset_camera();interaction_message="Exited vehicle";}
                else interaction_message="Stop and leave space beside the vehicle to exit";
            }else {
                const Vector3 feet{player.position.x,player.position.y-1,player.position.z};
                int vehicle=vehicles.nearest(verda_region,feet);
                // Residents' cars: a moving one can't be boarded; taking one is a crime.
                const std::string id=vehicle>=0 ? vehicles.vehicles()[static_cast<std::size_t>(vehicle)].id : std::string();
                // On a platform of La Levita beside a standing train: aboard, for the fare.
                if(verda_region.coastal_layout() && game::transit::levita::platform_at(feet,levita_street()).station>=0 &&
                   game::transit::levita::train_standing(game::transit::levita::platform_at(feet,levita_street()).station,
                                                         game::transit::levita::platform_at(feet,levita_street()).track,GetTime())>=0) {
                    constexpr int fare=game::transit::levita::fare;
                    if(loot_session.economy().money<fare) interaction_message="The fare is "+std::to_string(fare)+" kr";
                    else if(train_ride.board(feet,GetTime(),levita_street())) {
                        loot_session.economy().money-=fare;loot_session.changed();
                        input_system.cancel_controls();
                        player.yaw=train_ride.where(GetTime(),levita_street()).yaw;
                        interaction_message="On La Levita - "+std::to_string(fare)+" kr. USE at a station to get off";
                    }
                    interaction_remaining=3;
                    vehicle=-1;
                }
                // At a bus standing at its stop: on board, for the fare.
                else if(const int b=bus_line.running() && game::rules_for(game_mode).civilian_life ? bus_line.bus_at_stop(feet,12) : -1;b>=0) {
                    constexpr int fare=game::transit::bus_fare;
                    if(loot_session.economy().money<fare) interaction_message="The bus fare is "+std::to_string(fare)+" kr";
                    else if(!bus_line.board(b)) interaction_message="The bus is full - wait for the next one";
                    else {
                        loot_session.economy().money-=fare;loot_session.changed();
                        bus_ride=b;input_system.cancel_controls();vehicle_orbit=vehicle_pitch=0;vehicle_renderer.reset_camera();
                        // Going somewhere on the map: off at the stop nearest the waypoint.
                        const int here=bus_line.buses()[static_cast<std::size_t>(b)].next_stop;
                        const int there=map_screen.pin() ? bus_line.nearest_stop(*map_screen.pin()) : -1;
                        if(there>=0 && there!=here) {
                            bus_line.set_destination(b,there);
                            interaction_message="Linio 1 to "+bus_line.stops()[static_cast<std::size_t>(there)].town+" - "+std::to_string(fare)+" kr. You'll be let off there";
                        } else interaction_message="On Linio 1 - "+std::to_string(fare)+" kr. USE to ring the bell for the next stop";
                    }
                    interaction_remaining=3;
                    vehicle=-1;
                }
                // At the passenger door with the crew about: one of them drives you - to the map's
                // waypoint, or else the job in hand.
                bool passenger=false;
                if(vehicle>=0 && player_crew.size()>0 && game_mode==game::GameMode::Explore) {
                    const auto& car=vehicles.vehicles()[static_cast<std::size_t>(vehicle)];
                    const float a=car.yaw*DEG2RAD;
                    passenger=(feet.x-car.position.x)*-std::cos(a)+(feet.z-car.position.z)*std::sin(a)>.4F;
                }
                if(passenger) {
                    const auto& car=vehicles.vehicles()[static_cast<std::size_t>(vehicle)];
                    std::optional<Vector3> goal=map_screen.pin();
                    if(!goal && !career_path.empty() && career.job().kind!=game::career::JobKind::None) goal=career.job().target;
                    if(!goal) interaction_message="Set a waypoint on the map (M) or take a job - your crew will drive you there";
                    else if(island_life.car_moving(id) && std::abs(car.speed)>3) interaction_message="It's moving";
                    else if(std::hypot(goal->x-car.position.x,goal->z-car.position.z)<70) interaction_message="That's just round the corner - walk it";
                    else if(const int driver=player_crew.ride(id,car.position,*goal,br_bots,bot_drivers,vehicles,verda_region);driver>=0) {
                        if(game::rules_for(game_mode).civilian_life) island_life.take_car(id);
                        input_system.cancel_controls();vehicle_orbit=vehicle_pitch=0;vehicle_renderer.reset_camera();
                        interaction_message=driver==player_crew.partner() ? "Your partner drives - USE to get out" : "Your crew drives - USE to get out";
                    } else interaction_message="Your crew can't find a road from here";
                }
                else if(vehicle>=0 && island_life.car_moving(id) && std::abs(vehicles.vehicles()[static_cast<std::size_t>(vehicle)].speed)>3) interaction_message="It's moving";
                else if(vehicle>=0 && vehicles.enter(verda_region,vehicle,feet)){
                    vehicle_orbit=vehicle_pitch=0;input_system.cancel_controls();drive_hint=8;entered_at=GetTime();
#ifdef OUTLAND_STREETSCAPE
                    boarding_id=id;
#endif
                    interaction_message=touch_ui ? "Steer left, GAS and BRAKE right; USE gets out; tap the speedometer for the cab view" : "";
                    // Somebody's boat off a marina's slip: cast off, and it's theft.
                    if(auto* a=vehicles.asset(verda_region,id);a && a->vehicle.marker.starts_with("moored_")) {
                        a->vehicle.marker.clear();
                        crimes.push_back({game::law::CrimeKind::CarTheft,-1});
                        interaction_message="You cast off somebody else's boat - that's theft";
                    }
                    if(game::rules_for(game_mode).civilian_life) {
                        const auto taken=island_life.take_car(id);
                        const bool rig=std::any_of(freight.rigs().begin(),freight.rigs().end(),[&](const auto& r){return r.vehicle==id && r.running;});
                        if(rig) {crimes.push_back({game::law::CrimeKind::Assault,-1});crimes.push_back({game::law::CrimeKind::CarTheft,-1});interaction_message="You pulled the trucker out - the rig and its load are yours";}
                        else if(taken.occupied) {crimes.push_back({game::law::CrimeKind::Assault,taken.owner});interaction_message="You pulled the driver out - carjacking";}
                        else if(taken.owner>=0) crimes.push_back({game::law::CrimeKind::CarTheft,-1});
                    }
                }
            }
            interaction_remaining=3;
        }
        const bool driving=vehicles.driver()!=nullptr;
