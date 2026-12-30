#include "outland/game/casebook/Payroll.hpp"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

namespace outland::game::career::payroll {
namespace {
enum Place { Depot, Port, South, Roka, Espera, Base };
enum Action { Search, Watch, Drive, Decide };
struct Beat { Place place; Action action; const char* text; };
struct Episode { const char* title; Beat steps[3]; };

// The same missing night shift, seen from opposite sides of the payroll book.
// The second delivery decides which copy survives. No chapter rewrites territory.
constexpr Episode police[] = {
    {"I  ·  La nokta skipo", {{
        Depot, Search, "Forta: Twelve signatures. No wages. Check the depot clock cards on foot, 4s."},
        {Port, Drive, "All twelve clocked in at Porto Luma. Take a patrol car to the freight yard."},
        {Port, Watch, "Park the patrol car for 8s. Watch which desk takes the empty pay bags."}}},
    {"II  ·  La nomoj", {{
        South, Search, "The bags went south with the Anchor's allies. Check the Suda Haveno weigh slips on foot, 4s."},
        {South, Watch, "Two slips, one truck. Park a patrol car for 8s to identify the second shift."},
        {Base, Decide, "Choose on foot, 4s. File the names at HQ (marker), or protect the drivers at the Verda Transporto depot."}}},
    {"III  ·  Du kopioj", {{
        Roka, Drive, "The list leaked. Drive a patrol car to Roka before the Iron Dogs confront the signers."},
        {Roka, Search, "Check the union time book on foot, 4s. Which names appear twice?"},
        {Depot, Drive, "The second signatures are perfect copies. Bring the book to the depot in a patrol car."}}},
    {"IV  ·  La verda mano", {{
        Depot, Search, "A Green Hand on the last envelope. Check its postmark on foot, 4s."},
        {Espera, Drive, "Posted in Espera. Take a patrol car to the yard for the missing pay."},
        {Base, Search, "Forta: My father wore that hand. I was ten when they killed him. Bring me proof, not a list of enemies. HQ, on foot, 4s."}}}
};
constexpr Episode gang[] = {
    {"I  ·  Malplena sako", {{
        Port, Search, "The night crew got empty pay bags. Find the Anchor's shipping seal at Porto Luma yard on foot, 4s."},
        {South, Drive, "The Anchor and the Frogs share a sea route. Drive the seal to Suda Haveno yard."},
        {South, Watch, "Park and watch for 8s. Someone is loading the same bag twice."}}},
    {"II  ·  La prezo", {{
        Roka, Drive, "The duplicate bag went to Feraj Hundoj. Drive to their city, Roka."},
        {Roka, Search, "Match the twelve pay slips to the union book on foot, 4s. Your boss wants the names."},
        {Base, Decide, "Choose on foot, 4s. Give the list to your boss (marker), or hide the names at the Verda Transporto depot."}}},
    {"III  ·  La ŝuldo", {{
        Espera, Drive, "Your boss traded the list for a location. Drive to Espera. The Wolves have the cash."},
        {Espera, Watch, "Park at the freight yard for 8s. Wait for the last shift to leave."},
        {Base, Drive, "You have twelve envelopes. Drive them to the marked hideout before the morning count."}}},
    {"IV  ·  La salajro", {{
        Depot, Search, "Your boss skimmed 300 kr. Check the depot books on foot, 4s, before the drivers see the shortage."},
        {Roka, Drive, "The Iron Dogs demand fair pay. Drive to Roka and cover the shortage from your fee."},
        {Base, Search, "Twelve receipts. One of them has your name on the back. Report to the marked hideout on foot, 4s."}}}
};
constexpr Episode police_private = {"III  ·  Sen nomoj", {{
    Espera, Drive, "The drivers trust you. One left a key in Espera. Take a patrol car to the yard."},
    {Espera, Search, "Open the locker on foot, 4s. Leave the names out of your notebook."},
    {Depot, Drive, "A forged stamp, still wet. Drive it to the depot in a patrol car for comparison."}}};
constexpr Episode gang_private = {"III  ·  La rezervo", {{
    South, Drive, "You hid the list. The drivers offer a lead instead. Drive to Suda Haveno."},
    {South, Search, "Check behind the last scale on foot, 4s. The Frogs left a second key."},
    {Depot, Drive, "Twelve sealed envelopes. Drive them to the depot before your boss notices."}}};
constexpr Episode gang_return = {"IV  ·  La salajro", {{
    Roka, Search, "The Iron Dogs want proof the workers got paid. Collect twelve receipts in Roka on foot, 4s."},
    {Port, Drive, "Drive to Porto Luma. Trade the receipts for the original shipping seal."},
    {Base, Search, "Your boss wants the list. All you have is a broken seal. Face the crew on foot, 4s."}}};

const auto& file(const CareerState& s) {
    return s.side == Side::Police ? s.police_file : s.gang_file;
}
const Episode& episode(const CareerState& s) {
    const auto& f = file(s);
    const bool cop = s.side == Side::Police;
    if (f.protected_names && f.completed == 2) return cop ? police_private : gang_private;
    if (f.protected_names && f.completed == 3 && !cop) return gang_return;
    return cop ? police[f.completed] : gang[f.completed];
}
const Vector3* point(Place place, const CareerFrame& f, const CareerState& s) {
    if (place == Depot) return f.depot_known ? &f.depot : nullptr;
    if (place == Base) {
        if (s.side == Side::Police) return f.chief_known ? &f.chief : nullptr;
        for (const auto& c : f.crews)
            if (!c.cleared && c.gang == s.gang) return &c.door;
        return nullptr;
    }
    const char* town = place == Port ? "Porto Luma" : place == South ? "Suda Haveno" :
                       place == Roka ? "Roka" : "Espera";
    for (const auto& yard : f.yards) if (yard.name == town) return &yard.centre;
    return nullptr;
}
const char* motive(int gang) {
    switch (gang) {
        case 0: return "The Green Hand promised the Iron Dogs fair wages.";
        case 1: return "Our families came to Espera for work. Who took their pay?";
        case 2: return "Nobody trades through our port on a forged seal.";
        case 3: return "If the Anchor loses this route, the Frogs lose it too.";
        case 4: return "We were a union once. Twelve of ours went unpaid.";
        default: return "Twelve drivers went unpaid.";
    }
}
void set_step(Job& job, const CareerState& s, const CareerFrame& f) {
    const auto& beat = episode(s).steps[job.done];
    job.target = *point(beat.place, f, s);
    job.detail = beat.text;
    if (s.side == Side::Gang && !s.gang_file.completed && !job.done)
        job.detail = std::string(motive(s.gang)) + " Find the seal at Porto Luma yard on foot, 4s.";
    job.held_since = -1;
    job.held = job.hold_for = 0;
}
}

bool available(const CareerState& s, const CareerFrame& f) {
    if (s.side != Side::Police && s.side != Side::Gang) return false;
    if (s.side == Side::Police && s.police_stage != PoliceStage::Serving) return false;
    if (s.chief_dead || file(s).completed >= 4 || file(s).pause) return false;
    if (!f.depot_known || !point(Base, f, s)) return false;
    for (const auto& step : episode(s).steps) if (!point(step.place, f, s)) return false;
    return true;
}

Job begin(const CareerState& s, const CareerFrame& f) {
    if (!available(s, f)) return {};
    Job j;
    j.kind = JobKind::Payroll;
    j.title = episode(s).title;
    j.needed = 3;
    j.pay = 850 + file(s).completed * 350;
    // On the list route the player covers the missing envelope out of the job fee.
    if (s.side == Side::Gang && s.gang_file.completed == 3 && !s.gang_file.protected_names)
        j.pay -= 300;
    j.respect = 6 + file(s).completed;
    j.routine = s.side == Side::Police;
    j.deadline = f.now + 1200;
    set_step(j, s, f);
    return j;
}

Result advance(const CareerState& s, Job& j, const CareerFrame& f) {
    if (!available(s, f)) return Result::Unavailable;
    const auto& beat = episode(s).steps[j.done];
    // Freight markers are snapped to the road graph in XZ. Their stored Y
    // need not match the terrain at the driver's feet.
    const auto nearby = [&](Vector3 p, float radius) {
        return std::hypot(f.player.x-p.x, f.player.z-p.z) <= radius;
    };
    const auto target = *point(beat.place, f, s);
    if (target.x != j.target.x || target.z != j.target.z) {
        j.target = target;
        j.held_since = -1;
    }
    const bool choice = beat.action == Decide && nearby(f.depot, 9);
    const bool foot = beat.action == Decide || beat.action == Search;
    const bool vehicle = s.side == Side::Police ? f.driving_police : !f.driving.empty();
    const bool present = choice || nearby(target, foot ? 9 : 20);
    if (beat.action == Decide && j.taken != choice) j.held_since = -1;
    if (!f.alive || !present || (foot ? !f.driving.empty() : !vehicle)) {
        j.held_since = -1;
        j.held = j.hold_for = 0;
        j.taken = choice;
        return Result::Waiting;
    }
    j.taken = choice;
    if (j.held_since < 0 || (beat.action == Watch && !nearby(j.watch_anchor, 2))) {
        j.watch_anchor = f.player;
        j.held_since = f.now;
    }
    j.held = static_cast<float>(f.now - j.held_since);
    const float seconds = beat.action == Drive ? 0 : beat.action == Watch ? 8 : 4;
    j.hold_for = seconds;
    if (j.held < seconds) return Result::Waiting;
    if (++j.done == j.needed) return Result::Completed;
    set_step(j, s, f);
    return Result::Advanced;
}

std::string settle(CareerState& s, const Job& j, bool success) {
    if (s.side != Side::Police && s.side != Side::Gang) return {};
    const bool cop = s.side == Side::Police;
    auto& f = cop ? s.police_file : s.gang_file;
    if (j.kind != JobKind::Payroll) {
        if (success) f.pause = false;
        return {};
    }
    if (!success) { f.pause = true; return {}; }
    ++f.completed;
    if (f.completed == 2) {
        f.protected_names = j.taken;
        f.pause = true;
        return j.taken ? "Names withheld. Do one regular job while the drivers check the books." :
                         "The list changes hands. Do one regular job while the trail cools.";
    }
    if (f.completed == 1 && cop) return "Forta: My father wore the Green Hand. Don't judge a man by a mark.";
    if (f.completed == 1) return "A second pay bag, under a different seal. Someone is taking two wages.";
    if (f.completed == 3 && cop) return "Forta: Someone copied a whole shift. Follow the envelopes.";
    if (f.completed != 4) return {};
    if (cop) return f.protected_names ? "Forta: Twelve paid. Twelve safe. My father never got that chance." :
                                       "Forta: We found the pay. Next time, keep the witnesses off the list.";
    return f.protected_names ? "Twelve paid in full. The drivers remember who kept their names safe." :
                               "Your boss got the list. The twelve got paid. You covered the cut.";
}

void save(std::ostream& out, const CareerState& s) {
    out << " payroll1";
    for (const auto& f : {s.police_file, s.gang_file})
        out << ' ' << f.completed << ' ' << f.protected_names << ' ' << f.pause;
}
bool load(std::istream& in, CareerState& s) {
    std::string key;
    if (!(in >> key)) return in.eof(); // pre-story saves
    if (key != "payroll1") return false;
    for (auto* f : {&s.police_file, &s.gang_file}) {
        if (!(in >> f->completed >> f->protected_names >> f->pause) ||
            f->completed < 0 || f->completed > 4 || (f->completed < 2 && f->protected_names)) return false;
    }
    return true;
}
}
