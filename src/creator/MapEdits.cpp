#include "outland/creator/MapEdits.hpp"
#ifdef OUTLAND_DEV_TOOLS
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/Settlement.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <limits>
#include <ostream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace outland::creator::map_edits {
namespace {
bool near(float a, float b, float tolerance = 1e-3F) {return std::fabs(a - b) <= tolerance;}
bool same_colour(Color a, Color b) {return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;}
bool same(const world::WorldAsset& a, const world::WorldAsset& b) {
    return a.model_path == b.model_path && a.type == b.type && a.collision == b.collision && a.purpose == b.purpose
        && near(a.position.x, b.position.x) && near(a.position.y, b.position.y) && near(a.position.z, b.position.z)
        && near(a.size.x, b.size.x) && near(a.size.y, b.size.y) && near(a.size.z, b.size.z)
        && near(a.rotation_y, b.rotation_y, .01F)
        && same_colour(a.primary_color, b.primary_color) && same_colour(a.secondary_color, b.secondary_color);
}
// Things the game itself adds while it runs: never part of an edit.
bool runtime(const world::WorldAsset& asset) {return !asset.vehicle.definition.empty();}
} // namespace

std::vector<Edit> diff(const world::VerdaRegion& base, const world::terrain::TerrainEdits::Cells& base_land,
                       const world::VerdaRegion& edited, const world::terrain::TerrainEdits::Cells& edited_land) {
    std::vector<Edit> removes, adds;
    std::unordered_map<std::string, const world::WorldAsset*> now;
    std::unordered_map<std::string, std::string> now_town;
    for (const auto& town : edited.settlements())
        for (const auto& asset : town.assets) if (!runtime(asset)) {now[asset.id] = &asset; now_town[asset.id] = town.id;}
    std::unordered_set<std::string> was;
    for (const auto& town : base.settlements())
        for (const auto& asset : town.assets) {
            if (runtime(asset)) continue;
            was.insert(asset.id);
            const auto found = now.find(asset.id);
            if (found != now.end() && now_town[asset.id] == town.id && same(asset, *found->second)) continue;
            removes.push_back({Edit::Kind::Remove, town.id, asset});
            if (found != now.end()) adds.push_back({Edit::Kind::Add, now_town[asset.id], *found->second});   // moved or changed
        }
    for (const auto& town : edited.settlements())
        for (const auto& asset : town.assets)
            if (!runtime(asset) && asset.id.starts_with("creator_") && !was.contains(asset.id))
                adds.push_back({Edit::Kind::Add, town.id, asset});
    // Roads: matched by their ends, town by town.
    const auto same_road = [](const world::Road& a, const world::Road& b) {
        return a.type == b.type && near(a.width, b.width) && near(a.start.x, b.start.x) && near(a.start.y, b.start.y)
            && near(a.start.z, b.start.z) && near(a.end.x, b.end.x) && near(a.end.y, b.end.y) && near(a.end.z, b.end.z);
    };
    for (const auto& town : base.settlements()) {
        const world::Settlement* after = nullptr;
        for (const auto& t : edited.settlements()) if (t.id == town.id) after = &t;
        if (!after) continue;
        std::vector<bool> used(after->roads.size(), false);
        for (const auto& road : town.roads) {
            bool kept = false;
            for (std::size_t i = 0; i < after->roads.size() && !kept; ++i)
                if (!used[i] && same_road(road, after->roads[i])) used[i] = kept = true;
            if (!kept) {Edit edit{Edit::Kind::RemoveRoad, town.id}; edit.road = road; removes.push_back(edit);}
        }
        for (std::size_t i = 0; i < after->roads.size(); ++i)
            if (!used[i]) {Edit edit{Edit::Kind::AddRoad, town.id}; edit.road = after->roads[i]; adds.push_back(edit);}
    }
    // The land, sorted so the file reads west to east.
    std::vector<world::terrain::TerrainEdits::Key> keys;
    for (const auto& [k, cell] : edited_land) {
        const auto found = base_land.find(k);
        if (found == base_land.end() || !(found->second == cell)) keys.push_back(k);
    }
    for (const auto& [k, cell] : base_land) if (!edited_land.contains(k)) keys.push_back(k);
    std::sort(keys.begin(), keys.end());
    for (const auto k : keys) {
        Edit edit{Edit::Kind::Land};
        edit.x = world::terrain::TerrainEdits::key_x(k);
        edit.z = world::terrain::TerrainEdits::key_z(k);
        if (const auto found = edited_land.find(k); found != edited_land.end()) edit.cell = found->second;
        adds.push_back(edit);
    }
    removes.insert(removes.end(), adds.begin(), adds.end());
    return removes;
}

void write(std::ostream& output, const std::vector<Edit>& edits) {
    const auto old = output.precision(std::numeric_limits<float>::max_digits10);
    for (const auto& edit : edits) {
        const auto& a = edit.asset;
        const auto& r = edit.road;
        if (edit.kind == Edit::Kind::AddRoad) {
            output << "road " << std::quoted(edit.town) << ' ' << r.start.x << ' ' << r.start.y << ' ' << r.start.z << "  "
                   << r.end.x << ' ' << r.end.y << ' ' << r.end.z << "  " << r.width << ' ' << static_cast<int>(r.type) << '\n';
            continue;
        }
        if (edit.kind == Edit::Kind::RemoveRoad) {
            output << "unroad " << std::quoted(edit.town) << ' ' << r.start.x << ' ' << r.start.z << "  " << r.end.x << ' ' << r.end.z << '\n';
            continue;
        }
        if (edit.kind == Edit::Kind::Land) {
            output << "land " << edit.x << ' ' << edit.z << ' ' << edit.cell.raise << ' ' << static_cast<int>(edit.cell.ground) << '\n';
            continue;
        }
        if (edit.kind == Edit::Kind::Remove) {
            output << "remove " << std::quoted(edit.town) << ' ' << std::quoted(a.model_path) << ' '
                   << a.position.x << ' ' << a.position.y << ' ' << a.position.z << ' ' << a.rotation_y << ' ' << std::quoted(a.id) << '\n';
            continue;
        }
        const auto c = [](Color k) {
            return std::to_string(k.r) + ' ' + std::to_string(k.g) + ' ' + std::to_string(k.b) + ' ' + std::to_string(k.a);
        };
        output << "add " << std::quoted(edit.town) << ' ' << std::quoted(a.id) << ' ' << static_cast<int>(a.type) << ' '
               << std::quoted(a.model_path) << "  " << a.position.x << ' ' << a.position.y << ' ' << a.position.z << "  "
               << a.size.x << ' ' << a.size.y << ' ' << a.size.z << "  " << a.rotation_y << "  "
               << c(a.primary_color) << "  " << c(a.secondary_color) << "  " << (a.collision ? 1 : 0);
        if (a.purpose != world::BuildingPurpose::Auto) output << ' ' << static_cast<int>(a.purpose);
        output << '\n';
    }
    output.precision(old);
}

bool read(std::istream& input, std::vector<Edit>& edits, std::string& error) {
    std::string line;
    for (int number = 1; std::getline(input, line); ++number) {
        if (const auto hash = line.find('#'); hash != std::string::npos && line.find('"') > hash) line.resize(hash);
        std::istringstream in(line);
        std::string word;
        if (!(in >> word)) continue;
        Edit edit;
        auto& a = edit.asset;
        if (word == "remove") {
            edit.kind = Edit::Kind::Remove;
            in >> std::quoted(edit.town) >> std::quoted(a.model_path) >> a.position.x >> a.position.y >> a.position.z;
            // Optional: the turn and the id, to tell apart two of the same thing in one place.
            a.rotation_y = std::numeric_limits<float>::quiet_NaN();
            if (!in.fail()) {
                float yaw = 0;
                if (in >> yaw) {a.rotation_y = yaw; if (!(in >> std::quoted(a.id))) {a.id.clear(); in.clear(std::ios::eofbit);}}
                else in.clear(std::ios::eofbit);
            }
        } else if (word == "add") {
            int type = 0, collision = 1, k[8]{};
            in >> std::quoted(edit.town) >> std::quoted(a.id) >> type >> std::quoted(a.model_path)
               >> a.position.x >> a.position.y >> a.position.z >> a.size.x >> a.size.y >> a.size.z >> a.rotation_y;
            for (int& value : k) in >> value;
            in >> collision;
            a.type = static_cast<world::AssetType>(type);
            const auto u = [](int v) {return static_cast<unsigned char>(v < 0 ? 0 : v > 255 ? 255 : v);};
            a.primary_color = {u(k[0]), u(k[1]), u(k[2]), u(k[3])};
            a.secondary_color = {u(k[4]), u(k[5]), u(k[6]), u(k[7])};
            a.collision = collision != 0;
            if (in) {
                int purpose = 0;
                if (in >> purpose) {
                    if (!world::valid_building_purpose(purpose)) {error = "line " + std::to_string(number) + ": unknown purpose"; return false;}
                    a.purpose = static_cast<world::BuildingPurpose>(purpose);
                } else in.clear(std::ios::eofbit);
            }
        } else if (word == "road") {
            edit.kind = Edit::Kind::AddRoad;
            int type = 0;
            auto& r = edit.road;
            in >> std::quoted(edit.town) >> r.start.x >> r.start.y >> r.start.z >> r.end.x >> r.end.y >> r.end.z >> r.width >> type;
            if (type < 0 || type > static_cast<int>(world::RoadType::Roundabout)) {error = "line " + std::to_string(number) + ": unknown road type"; return false;}
            r.type = static_cast<world::RoadType>(type);
        } else if (word == "unroad") {
            edit.kind = Edit::Kind::RemoveRoad;
            in >> std::quoted(edit.town) >> edit.road.start.x >> edit.road.start.z >> edit.road.end.x >> edit.road.end.z;
        } else if (word == "land") {
            edit.kind = Edit::Kind::Land;
            int ground = 0;
            in >> edit.x >> edit.z >> edit.cell.raise >> ground;
            if (ground < 0 || ground >= world::terrain::ground_count || !std::isfinite(edit.cell.raise) || std::fabs(edit.cell.raise) > 500) {
                error = "line " + std::to_string(number) + ": land out of range"; return false;
            }
            edit.cell.ground = static_cast<world::terrain::Ground>(ground);
        } else {
            error = "line " + std::to_string(number) + ": starts with '" + word + "', not add, remove, road, unroad or land";
            return false;
        }
        if (in.fail()) {error = "line " + std::to_string(number) + ": could not read it"; return false;}
        edits.push_back(std::move(edit));
    }
    return true;
}

Report apply(world::VerdaRegion& region, const std::vector<Edit>& edits) {
    Report report;
    auto& towns = region.editable_settlements();
    std::unordered_set<std::string> ids;
    for (const auto& town : towns) for (const auto& asset : town.assets) ids.insert(asset.id);
    const auto where = [](const Edit& edit) {
        std::ostringstream text;
        text << std::fixed << std::setprecision(1) << edit.asset.model_path << " at " << edit.asset.position.x << ", "
             << edit.asset.position.z << " in " << edit.town;
        return text.str();
    };
    auto land = world::terrain::TerrainEdits::cells();
    bool land_changed = false;
    for (const auto& edit : edits) {
        if (edit.kind == Edit::Kind::Land) {
            const auto k = world::terrain::TerrainEdits::key(edit.x, edit.z);
            if (edit.cell == world::terrain::TerrainCell{}) land.erase(k); else land[k] = edit.cell;
            land_changed = true;
            ++report.land;
            continue;
        }
        world::Settlement* town = nullptr;
        for (auto& t : towns) if (t.id == edit.town) town = &t;
        if (!town) {report.missed.push_back("no town " + edit.town + ": " + where(edit)); continue;}
        if (edit.kind == Edit::Kind::AddRoad) {town->roads.push_back(edit.road); ++report.roads; continue;}
        if (edit.kind == Edit::Kind::RemoveRoad) {
            const auto ends = [&](const world::Road& road) {
                const auto d = [](Vector3 a, Vector3 b) {return std::hypot(a.x - b.x, a.z - b.z);};
                return d(road.start, edit.road.start) <= 2 && d(road.end, edit.road.end) <= 2;
            };
            const auto found = std::find_if(town->roads.begin(), town->roads.end(), ends);
            if (found == town->roads.end()) {
                std::ostringstream text;
                text << std::fixed << std::setprecision(1) << "no road from " << edit.road.start.x << ", " << edit.road.start.z
                     << " to " << edit.road.end.x << ", " << edit.road.end.z << " in " << edit.town;
                report.missed.push_back(text.str());
            } else {town->roads.erase(found); ++report.roads;}
            continue;
        }
        if (edit.kind == Edit::Kind::Remove) {
            // The nearest of that model within a metre: ids change when the generator changes, places rarely do.
            // Ties (two of a thing back to back) go to the same turn, then the same id.
            std::size_t best = town->assets.size();
            float best_score = std::numeric_limits<float>::max();
            for (std::size_t i = 0; i < town->assets.size(); ++i) {
                const auto& a = town->assets[i];
                if (a.model_path != edit.asset.model_path || std::fabs(a.position.y - edit.asset.position.y) > 3) continue;
                const float d = std::hypot(a.position.x - edit.asset.position.x, a.position.z - edit.asset.position.z);
                if (d > 1.0F) continue;
                float score = d;
                if (std::isfinite(edit.asset.rotation_y)) {
                    const float turn = std::fabs(std::remainder(a.rotation_y - edit.asset.rotation_y, 360.0F));
                    score += turn / 180.0F * .5F;
                }
                if (!edit.asset.id.empty() && a.id != edit.asset.id) score += .01F;
                if (score < best_score) {best_score = score; best = i;}
            }
            if (best == town->assets.size()) {report.missed.push_back("nothing to remove: " + where(edit)); continue;}
            ids.erase(town->assets[best].id);
            town->assets.erase(town->assets.begin() + static_cast<std::ptrdiff_t>(best));
            ++report.removed;
        } else {
            auto asset = edit.asset;
            if (asset.id.empty()) asset.id = "creator_edit";
            for (int n = 2; ids.contains(asset.id); ++n) asset.id = edit.asset.id + "_" + std::to_string(n);
            ids.insert(asset.id);
            town->assets.push_back(std::move(asset));
            ++report.added;
        }
    }
    if (land_changed) world::terrain::TerrainEdits::replace(std::move(land));
    return report;
}

bool load_base(world::VerdaRegion& region, world::terrain::TerrainEdits::Cells& land, const std::string& path) {
    auto live = world::terrain::TerrainEdits::cells();
    const bool loaded = CreatorMapIO::load(region, path);
    land = world::terrain::TerrainEdits::cells();
    world::terrain::TerrainEdits::replace(std::move(live));
    if (!loaded) return false;
    region.plant_ballpark_trees();
    return true;
}
} // namespace outland::creator::map_edits
#endif
