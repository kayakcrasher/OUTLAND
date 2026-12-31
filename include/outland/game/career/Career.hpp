#pragma once
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

// A life in Verda's underworld or on its police force (Explore).
//
// The player can walk into a gang's hideout and join it, or into a police station and sign up.
// Either way they earn RESPECT (0-100) doing the work - a gang sends them to kill rivals, rob
// the big rigs and go on drive-bys; the Policio gives them a patrol car and radio calls (patrols,
// raids on the Krimuloj, breaking up gang wars). Respect raises their rank and their pay; failing
// a job, dying or betraying their own costs it.
//
// Honour and notoriety: a gang that kills other gangsters and defends its towns is HONOURABLE.
// A gang member who hurts the people of Verda or its police (reported: assault, murder) keeps his
// honour with the gang - but the crime goes on his record for good, and his NOTORIETY (0-100)
// rises: the island learns his name (and a stint in prison grows with it). The Policio never takes a player with a record, nor one still
// running with a gang (they leave first), and no gang takes a cop (the badge goes back first).
// A crime on duty puts an officer off the force for good.
//
// The police campaign: once serving, the Chief's orders are to rid Verda of the gangs, a town at
// a time - every crew broken up for good. He will not have Verda City touched until every other
// town is clean; then the capital, and Verda is free.
//
// The other road's summit: a gang member who reaches Leŭtenanto may get the boss's order to kill
// the Chief himself - late in the game, once the gang runs at least three quarters of the island. Do it and the gang takes the whole island (and 500 000 kronoj); the Policio
// is left without a head and takes no more recruits.
//
// The cops' road also builds AUTHORITY (0-100): every job done, every prisoner booked, every town
// cleaned. Authority is what the Ŝosea Patrolo is built on: at each step the Chief orders THE
// PATROL - drive a police car out to the next outpost site on the ring and open it. The cop's
// ending is a SECURE VERDA: every gang gone, the patrol on the roads - and La Verda Mano, the last
// of them, turned from a gang into a cultural society.
//
// The third road: the OUTLAW TRUCKERS (La Frateco de Kamionistoj, the truckers' brotherhood).
// Verda's trucking is a tough grind, so the truckers stick together: Esperantista working class
// in every town, holding out for higher pay. A member drives for the union rate (more for every
// load), strikes at the depot for a raise, runs contraband loads past the Ŝosea Patrolo, and can
// call the brotherhood on the CB when trouble comes.
//
// This class is the rules and the bookkeeping only; the game tells it what happened (kills,
// crimes, where the player is and what they drive) and what the world holds (crews, rigs,
// towns), and reads back the job, the respect and the pay.
namespace outland::game::career {

enum class Side : std::uint8_t { Civilian, Gang, Police, Trucker };
enum class JobKind : std::uint8_t { None, KillRivals, RobRig, DriveBy, Patrol, Raid, BreakUpWar, Quest, Smuggle, Extort, TakeTurf, CleanUp, HitChief, Callout,
                                     RobStore, TagUp, Siege, Liberate, BuildPost, Contraband, Strike
#ifdef OUTLAND_CASEBOOK
                                     , Payroll
#endif
};
// A recruit's road onto the force: report to the Chief at Verda City HQ, qualify at the training
// camp's range, report back for the badge and the Interceptor, then serve (calls).
enum class PoliceStage : std::uint8_t { Report, Training, Graduated, Serving };
inline constexpr const char* chief_name = "Ĉefo Marko Forta";
inline constexpr const char* depot_boss = "Tomaso Rado";   // Verda Transporto's boss (a STRIKE is against him)
const char* job_name(JobKind kind);

struct CrewSpot {                // a gang crew's hideout
    int crew{-1}, gang{-1};
    Vector3 door{};
    std::string town;
    int alive{0};                // members standing
    bool capital{false};         // Verda City's (the Chief leaves it for last)
    bool cleared{false};         // broken up by the Policio for good
};
struct RigSpot { std::string vehicle; Vector3 position{}; std::string name; };
struct WarSpot { int attackers{-1}, defenders{-1}; Vector3 where{}; std::string town; };
struct TownSpot { std::string name; Vector3 centre{}; };            // patrol stops (towns, not ranches)
struct DockSpot { std::string name; Vector3 point{}; };            // where contraband comes ashore
struct RanchSpot { int ranch{-1}; std::string name, family; Vector3 gate{}; bool yours{false}; };
struct ShopSpot { std::string name, town; Vector3 till{}; };          // a shop that can be robbed (its counter)
struct TurfSpot { int turf{-1}; std::string name; Vector3 centre{}; int owner{-1}; float hold{100}; bool cleared{false}; };

// What the world holds this frame, and what the player is doing.
struct CareerFrame {
    double now{0};
    Vector3 player{};              // feet
    bool alive{true};
    std::string driving;           // vehicle id at the player's wheel ("" on foot)
    bool driving_police{false};    // ...and it is a police car (any: a patrol car, the Interceptor, a cruiser)
    std::vector<CrewSpot> crews;
    std::vector<RigSpot> rigs;
    std::vector<WarSpot> wars;
    std::vector<TownSpot> towns;
    std::vector<std::string> gang_names;   // by gang index
    // The police questline's places: the Chief at Verda City HQ and the training camp.
    Vector3 chief{}, camp{};
    bool chief_known{false}, camp_known{false};
    float crew_share{0};           // the share of the island's towns the player's gang runs (0..1)
    // The underworld's map: docks, ranches, towns (turf) and who holds them.
    std::vector<DockSpot> docks;
    std::vector<RanchSpot> ranches;
    std::vector<TurfSpot> turfs;
    std::vector<ShopSpot> shops;
    // The Ŝosea Patrolo: where its next outpost goes (THE PATROL).
    Vector3 next_post{};
    bool post_known{false};
    // The truckers: the player at the wheel of a big rig, Verda Transporto's depot gate, and the
    // freight yards a contraband load goes to.
    bool driving_rig{false};
    Vector3 depot{};
    bool depot_known{false};
    // A STRIKE: the big rig the player brought (trailer on or not) standing in the depot's gate, the player at
    // it (at the wheel, or on the picket line beside it).
    bool rig_at_gate{false};
    std::vector<TownSpot> yards;
};

struct Job {
    JobKind kind{JobKind::None};
    std::string title, detail;     // "KILL RIVALS", "Take out 3 Montaj Lupoj at Roka"
    Vector3 target{};              // the waypoint
    int gang{-1}, crew{-1};        // whose people (KillRivals, DriveBy, Raid, BreakUpWar)
    int needed{0}, done{0};
    std::string vehicle;           // the rig to rob
    bool taken{false};             // RobRig: the rig is in the player's hands; Smuggle: the load; Extort: the demand made; RobStore: the till
    int ranch{-1};                 // Extort: the family's ranch
    int turf{-1};                  // TakeTurf: the town
    double deadline{0};
    bool routine{false};           // a routine call (counts toward the Gang Task Force)
    double held_since{-1};         // STRIKE: when the gate was last seen held (-1: not held now)
    float held{0};                 // ...and for how long in all (the clock stops while it's open)
    float hold_for{0};             // Payroll: seconds this step is to be held (0: none, or not there yet)
#ifdef OUTLAND_CASEBOOK
    Vector3 watch_anchor{};
#endif
    int pay{0};
    float respect{0};
};

struct CareerState {
    Side side{Side::Civilian};
    int gang{-1};
    float respect{0};
    bool record{false};            // a crime on file: the Policio will not have them
    bool honourable{true};         // the gang's honour (crimes against the people no longer take it)
    float notoriety{0};            // 0-100: how much the island fears the name (crimes, the big hit)
    int defended{0};               // raiders taken down on the gang's own turf
    bool chief_dead{false};        // the Chief was hit (for good): the Policio is leaderless
    int jobs_done{0};
    std::string patrol_car;        // the officer's car (vehicle id)
    PoliceStage police_stage{PoliceStage::Report};
    int callouts{0};               // crime calls answered (the first comes with a partner and a lesson)
    bool prison_toured{false};     // the warden showed the officer how the prison works
    int inmate{0};                 // the player's prison number, once booked (0: never)
    bool inside_told{false};       // a guard told the new inmate how it works inside
    float authority{0};            // a cop's AUTHORITY (0-100): what the Ŝosea Patrolo is built on
    int outposts_built{0};         // Ŝosea Patrolo outposts the player opened (THE PATROL)
    float union_raise{0};          // a trucker's raises won on strike, on top of the union rate
    bool rig_issued{false};        // the brotherhood handed the trucker a rig of their own (once)
    int routine_done{0};           // routine calls done (patrols, domestics, drunk drivers, pharmacy robberies)
    bool task_force{false};        // on the Gang Task Force: the gang work (raids, gang wars, the Chief's orders)
    bool bones{false};             // a gang member's first kill for the gang: they've earned their bones
    int scores{0};                 // a gang member's own work: stores robbed on their own account
    float strength{0};             // 0-100: built at the prison's weights (harder punches, fists hurt less)
    int workout_day{-1};           // the island day of the last set...
    int workout_sets{0};           // ...and how many sets that day
    int yard_wins{0};              // inmates put down in the yard
#ifdef OUTLAND_CASEBOOK
    struct File {
        int completed{};
        bool protected_names{};
        bool pause{}; // allow ordinary work between acts and after a failed job
    } police_file, gang_file;
#endif
    int cigarettes{0};             // the prison's money (kept between stays)
};

class Career {
public:
    static constexpr float respect_max = 100;
    static constexpr double job_gap = 12;          // seconds between one job and the next offer
    static constexpr float arrive_radius = 25;     // a delivery, reached
    static constexpr float patrol_radius = 40;     // a town on a patrol, shown the flag
    static constexpr float drop_radius = 22;       // a robbed rig delivered at the hideout
    // A job's time limit is never less than this for the way there: as the crow flies, so much
    // longer by road, at an easy 43 km/h, and some to do the work in (BUG-077).
    static constexpr float drive_winding = 1.4F, drive_speed = 12, drive_slack = 150;
    [[nodiscard]] static double drive_time(float distance);

    // Joining. False (with why) when the door is shut.
    bool join_gang(int gang, const std::string& gang_name, std::string& why);
    bool join_police(const std::string& patrol_car, std::string& why);
    // La Frateco de Kamionistoj (any but a cop or a gangster), once they've put the miles in:
    // `km_driven` on the player's wheels (game::player::PlayerStats), at least brotherhood_km.
    static constexpr double brotherhood_miles = 50, brotherhood_km = brotherhood_miles * 1.609344;
    bool join_truckers(std::string& why, double km_driven = brotherhood_km);
    // The Policio's Gang Task Force: an officer starts on routine calls (patrols, domestic
    // disputes, drunk drivers, pharmacy robberies); after task_force_calls of them the Chief takes
    // them onto the task force, and the gang work begins (raids, gang wars, the Chief's orders,
    // gang robberies and drive-bys).
    static constexpr int task_force_calls = 10;
    [[nodiscard]] bool task_force() const { return state_.side == Side::Police && state_.task_force; }
    [[nodiscard]] int routine_done() const { return state_.routine_done; }
    // A routine call put out by the game (game::career::RoutineCalls): taken like a callout, and
    // counted toward the task force when done.
    bool routine_call(Job call);
    [[nodiscard]] bool trucker() const { return state_.side == Side::Trucker; }
    // The brotherhood's rate: what a member's load pays against the company's (1 + union_rate +
    // the raises won on strike, up to raise_max).
    static constexpr float union_rate = .25F, strike_raise = .05F, raise_max = .25F;
    static constexpr double strike_seconds = 60;   // a STRIKE: the gate held this long (in all)
    // The brotherhood's work only comes when a brother asks Ivo for it (nothing else on).
    // A CONTRABAND RUN comes over the CB at the next update; false (with why) when he can't.
    bool ask_for_run(std::string& why);
    // Ivo calls a strike when a brother asks (nothing else on, a raise still to win). False with why.
    bool call_strike(double now, std::string& why);
    [[nodiscard]] bool strike_on() const { return job_.kind == JobKind::Strike; }
    [[nodiscard]] bool striking() const { return strike_on() && job_.held_since >= 0; }
    [[nodiscard]] float haul_rate() const { return trucker() ? 1 + union_rate + state_.union_raise : 1; }
    // A load delivered for Verda Transporto: a member earns respect for it.
    void haul_done();
    // The brotherhood's rig, handed over once (the game spawns it; it is the player's to keep).
    [[nodiscard]] bool rig_due() const { return trucker() && !state_.rig_issued; }
    void rig_issued() { state_.rig_issued = true; }
    // AUTHORITY: what a cop has built. THE PATROL comes up at each step (outpost_authority(n) for
    // the n-th outpost the player opens, up to max_built).
    static constexpr float authority_max = 100;
    static constexpr int max_built = 4;
    [[nodiscard]] static float outpost_authority(int built) { return 15 + 20 * static_cast<float>(built); }
    [[nodiscard]] float authority() const { return state_.authority; }
    [[nodiscard]] int outposts_built() const { return state_.outposts_built; }
    // Walk away (the record stays).
    void quit();

    // Something the player did.
    void killed(int gang, bool from_vehicle);        // a Krimulo of `gang` (-1: not a Krimulo)
    // An officer cuffed a Krimulo of `gang` (USE): counts as a takedown for the call and goes in
    // the back of the car - in custody until delivered to the state prison. False (and nothing
    // happens) when the car is full.
    bool arrested(int gang);
    static constexpr int custody_max = 4;
    static constexpr int booking_pay = 120;        // kronoj a prisoner, at the prison
    [[nodiscard]] int custody() const { return custody_; }
    // At the prison's intake in a police car: everyone in custody booked in. Returns how many.
    int deliver();
    // A crime in progress (game::mafia's heists), the call put out by the game: a serving officer
    // with nothing on takes it. `needed` suspects to stop (cuffed and in the car, or down).
    bool callout(Job call);
    // A serving officer with nothing on, due the next call (the game may put out a callout instead).
#ifdef OUTLAND_CASEBOOK
    [[nodiscard]] bool story_due(const CareerFrame&) const;
#endif
    [[nodiscard]] bool due_call(double now) const {
        return serving() && !jailed_ && job_.kind == JobKind::None && next_offer_ >= 0 && now >= next_offer_;
    }
    // A suspect stopped: cuffed and in the car (`alive`), or down.
    void suspect_down(bool alive);
    void callout_failed(const std::string& why);
    // The call's waypoint moves with the suspects.
    void track(Vector3 target) { if (job_.kind == JobKind::Callout) job_.target = target; }
    // The officer's first look round the state prison (the warden's tour), once.
    void prison_toured() { state_.prison_toured = true; }
    // Inside: a guard has told the new inmate the ropes (once).
    void inside_told() { state_.inside_told = true; }
    // Inside: the player shanked a snitch for the gang (off to the SHU).
    void shanked_snitch();
    // A set at the prison's weights on island `day`: strength gained (0: the muscles are done for
    // the day). The career's message says how it went.
    static constexpr int sets_per_day = 5;
    static constexpr float strength_max = 100;
    float work_out(int day);
    // An inmate put down in the yard (a gang member earns a little respect for it).
    void yard_win();
    int& cigarettes() { return state_.cigarettes; }
    // The player's prison number (given at the first booking, kept for good).
    [[nodiscard]] int inmate_number() const { return state_.inmate; }
    // The player was arrested (one star, caught): off to the state prison. The job in hand is off;
    // a gang member who does his time quietly earns a little respect for it. Returns the sentence
    // (seconds).
    // Sentences, in real seconds (2 real minutes are an island hour).
    static constexpr float sentence_base = 360, sentence_record = 240, sentence_per_notoriety = 4.8F, sentence_max = 1200;
    float jailed();
    void released();
    // Over the wall: free, and on file for it.
    void escaped();
    [[nodiscard]] bool in_prison() const { return jailed_; }
    // The crew a CLEAN UP is breaking up (-1: none): its dead stay down until the job ends.
    [[nodiscard]] int besieging() const { return state_.side == Side::Police && job_.kind == JobKind::CleanUp ? job_.crew : -1; }
    void crime(bool serious);
    static constexpr float notoriety_max = 100, notoriety_serious = 8, notoriety_minor = 3, notoriety_hit = 30;                        // a crime someone reported (assault, murder, attacking police)
    // An officer in a gunfight with a gang hit a bystander: crossfire, no crime. Only a trail of
    // dead (`stray_limit` killed before the next job is done) is murder, and costs the badge.
    void stray_round(bool killed);
    static constexpr int stray_limit = 3;
    [[nodiscard]] int strays() const { return strays_; }
    // The Chief went down on a HitChief job.
    void chief_killed();
    static constexpr int hit_pay = 500000;              // kronoj, flat (no rank bonus)
    static constexpr float hit_rank_respect = 70;       // Leŭtenanto and up get the order...
    static constexpr float hit_island_share = .75F;     // ...once the gang runs three quarters of Verda
    // A rival gangster taken down on the player's own gang's turf (defending the town).
    void defended(const std::string& town);
    // An officer shot at Verda City's crew before the Chief allowed it.
    void warned_off_capital(double now);
    // The police campaign: crews still standing outside Verda City, and in it.
    [[nodiscard]] static int towns_left(const CareerFrame& frame);
    [[nodiscard]] static bool capital_allowed(const CareerFrame& frame) { return towns_left(frame) == 0; }
    [[nodiscard]] bool verda_clean() const { return verda_clean_; }
    void died();
    // The police questline. Talking to the Chief moves a recruit on (and says what he says);
    // `issue_car` comes back true when he hands over the Interceptor (the game spawns it and
    // calls issue_car with its id).
    std::string chief_talk(bool& issue_car);
    void issue_car(const std::string& vehicle) { state_.patrol_car = vehicle; }
    // The camp's range: every drill qualified.
    void passed_training();
    // The underworld (Renderer and the territory): the load is aboard and the police got a tip
    // (once); the demand was made at a ranch (once) - pay up or fight; a turf changed hands.
    bool take_tipoff() { const bool t = tipoff_; tipoff_ = false; return t; }
    bool take_extort_arrival() { const bool a = demanded_; demanded_ = false; return a; }
    void extort_result(bool paid, int family_faction, const Vector3* yard = nullptr);
    void turf_taken(int turf, const std::string& name);
    // STORE ROBBERY: the player, gun out at the job's counter, took the till (once): the alarm goes
    // off (take_tipoff) and the takings go home to the hideout. False when there's no robbery on.
    static constexpr float till_reach = 4.5F;      // USE this close to the counter
    bool robbed();
    // A gang member's own work. From Soldato (the second rank) they run their own show: the boss's
    // jobs come only when asked for (ask_for_work); a Novulo is sent. Any member may rob a store
    // on their own account (freelance_robbery: the take, respect, the police tipped off).
    [[nodiscard]] bool own_show() const { return state_.side == Side::Gang && rank() >= 1; }
    bool ask_for_work(std::string& why);
    static constexpr int freelance_take_min = 250, freelance_take_max = 700;   // kronoj from a till
    static constexpr float freelance_respect = 3;
    int freelance_robbery(float roll);   // returns the take (0: not a gang member)
    [[nodiscard]] bool earned_bones() const { return state_.bones; }
    // TAG UP: a tag sprayed on a wall in `turf` (Territory's index). The job wants `needed` of them
    // in its rival town; the boss hands over the cans with the job (take_cans).
    void tagged(int turf);
    int take_cans() { const int c = cans_; cans_ = 0; return c; }
    // How it ends (game::mafia::Endgame): orders that stand until done - THE SIEGE of the
    // parliament (the Green Hand, once they rule Verda) and LIBERATION (the Russian garrisons,
    // for anyone with a side). `orders` sets them, or moves the waypoint; `orders_done` pays out
    // `pay` flat with `respect`.
    void orders(JobKind kind, Vector3 target, const std::string& detail);
    void orders_done(JobKind kind, int pay, float respect);
    // Verda under occupation (the Russian troops have landed): the Chief and the bosses say so.
    void set_occupied(bool occupied) { occupied_ = occupied; }
    // A gang boss's word to the player (`member`: one of his own). The Green Hand's
    // Esperantista Loyalists believe they alone can unite the people; the others want their share.
    // `ruled`: the player's gang runs every town. Varies with `line`.
    [[nodiscard]] static std::string boss_talk(int gang, bool member, bool ruled, bool occupied, int line);
    // The last job finished well (kind, where, ranch), once - the territory pays out on it.
    bool take_finished(Job& out) { if (finished_.kind == JobKind::None) return false; out = finished_; finished_ = {}; return true; }
    [[nodiscard]] PoliceStage police_stage() const { return state_.police_stage; }
    [[nodiscard]] bool serving() const { return on_duty() && state_.police_stage == PoliceStage::Serving; }

    void update(const CareerFrame& frame);

    [[nodiscard]] const CareerState& state() const { return state_; }
    [[nodiscard]] const Job& job() const { return job_; }
    // Where the job in hand stands, for the panel on the screen: how many of how many, and the time
    // left ("1 / 3 DOWN  ·  4:12"). Empty with nothing to count and no hurry. (BUG-078.)
    [[nodiscard]] std::string standing(double now) const;
    [[nodiscard]] bool on_duty() const { return state_.side == Side::Police; }
    [[nodiscard]] bool in_gang(int gang) const { return state_.side == Side::Gang && state_.gang == gang; }
    [[nodiscard]] int rank() const { return rank_of(state_.respect); }
    [[nodiscard]] const char* rank_name() const;
    [[nodiscard]] static int rank_of(float respect);
    // Pay for a job scales with rank: +25% a rank.
    [[nodiscard]] float pay_scale() const { return 1.0F + .25F * static_cast<float>(rank()); }
    // Money earned since last asked (paid into the player's wallet).
    int take_pay() { const int p = pay_; pay_ = 0; return p; }
    // A line for the screen (a new job, a job done, a promotion, the sack).
    [[nodiscard]] const std::string& message() const { return message_; }
    [[nodiscard]] float message_time() const { return message_time_; }
    void tick_message(float dt) {
        // (A line with another behind it makes way a second early, before it fades.)
        if (message_time_ > dt + (lines_.empty() ? 0.0F : 1.0F)) { message_time_ -= dt; return; }
        message_time_ = 0;
        if (lines_.empty()) return;
        message_ = std::move(lines_.front());
        lines_.erase(lines_.begin());
        message_time_ = 5;
    }

    // Persistence (Explore: beside the player's loot profile).
    [[nodiscard]] std::string serialise() const;
    bool parse(const std::string& text);
    void restore(const CareerState& state) { state_ = state; job_ = {}; }
    // Which jobs come up: different every session.
    void seed(std::uint64_t value) {
        std::uint64_t z = value + 0x9e3779b97f4a7c15ULL;   // splitmix64: nearby seeds, unrelated runs
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        rng_ = (z ^ (z >> 31)) | 1;
    }

private:
    void offer(const CareerFrame& frame);
    void more_time(const CareerFrame& frame);   // the next leg of the job in hand: time enough for the way
    [[nodiscard]] const CrewSpot* home_of(const CareerFrame& frame) const;   // the player's gang's nearest hideout still standing
    void finish(bool success, const std::string& why);
    void gain(float amount);
    // What a job's end has to say (the pay, a promotion, who to see next) is said line after line; anything
    // else takes the last one's place at once (BUG-088).
    void say(std::string text) {
        if (closing_ || !lines_.empty()) { lines_.push_back(std::move(text)); return; }
        message_ = std::move(text);
        message_time_ = 5;
    }
    float random();

    CareerState state_;
    Job job_;
    double next_offer_{0};
    int pay_{0};
    int custody_{0};
    int strays_{0};                  // bystanders killed in crossfire since the last job done
    bool jailed_{false};             // doing time: no work till released
    bool tipoff_{false}, demanded_{false};
    int cans_{0};                    // spray cans the boss hands over with a TAG UP or TAKE TURF
    static constexpr int take_turf_cans = 6;
    float turf_hold_{-1};            // TAKE TURF: the owner's grip on the town now, for the job's panel (-1: not known)
    bool verda_clean_{false};
    bool occupied_{false};
    void build_authority(float amount);
    Vector3 contraband_drop_{};      // a CONTRABAND RUN's freight yard
    Vector3 depot_{};                // Verda Transporto's gate, as last seen (a strike called by Ivo)
    JobKind asked_{JobKind::None};   // a brother asked Ivo for this work (the brotherhood's jobs are voluntary)
    bool depot_known_{false};
    [[nodiscard]] Job strike_job(double now) const;
    int chief_talks_{0};             // the Chief varies what he says
    double capital_warned_{-1e9};
    int campaign_left_{-1};
    Job finished_;
    std::string message_;
    std::vector<std::string> lines_;   // still to be said
    bool closing_{false};              // a job is being closed
    float message_time_{0};
    std::uint64_t rng_{0x2545f4914f6cdd1dULL};
};

} // namespace outland::game::career
