// Careers: joining a gang or the police, respect and ranks, jobs and their pay, and the one-way door.
#include "outland/game/career/Career.hpp"
#include "outland/game/career/Armory.hpp"
#include "outland/game/law/HitAndRun.hpp"
#include <cmath>
#include <iostream>
using namespace outland::game::career;
namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
CareerFrame world(double now) {
    CareerFrame f;
    f.now = now;
    f.player = {0, 0, 0};
    f.gang_names = {"La Verda Mano", "Montaj Lupoj", "La Ora Ankro"};
    f.crews = {{0, 0, {30, 0, 0}, "Verda", 6}, {1, 1, {400, 0, 0}, "Roka", 4}, {2, 2, {-600, 0, 0}, "Espera", 4}};
    f.rigs = {{"semi_1", {200, 0, 200}, "supply rig"}};
    f.towns = {{"Verda", {0, 0, 0}}, {"Roka", {400, 0, 0}}, {"Espera", {-600, 0, 0}}, {"Porto Luma", {0, 0, 900}}};
    return f;
}
// Run the clock until a job of `kind` is offered (other offers are turned down by failing them).
bool wait_for(Career& c, JobKind kind, double& now) {
    for (int i = 0; i < 400; ++i) {
        now += 1;
        std::string why;
        if (c.own_show() && c.job().kind == JobKind::None) c.ask_for_work(why);   // a Soldato asks the boss
        c.update(world(now));
        if (c.job().kind == kind) return true;
        if (c.job().kind != JobKind::None) { now += 2000; c.update(world(now)); }   // let it lapse
    }
    return false;
}
}

// An officer who has done the routine work: on the Gang Task Force.
void task_force(Career& c) {
    auto st = c.state();
    st.routine_done = Career::task_force_calls;
    st.task_force = true;
    c.restore(st);
}

int main() {
    // A gang: join, get jobs, earn respect and pay.
    {
        Career c;
        std::string why;
        check(c.join_gang(0, "La Verda Mano", why) && c.state().side == Side::Gang && !c.state().record && c.state().honourable,
              "join a gang: honourable, no record");
        check(!c.join_gang(0, "La Verda Mano", why), "already in");
        check(std::string(c.rank_name()) == "Novulo" && c.state().respect == 0, "start at the bottom");
        double now = 0;
        check(wait_for(c, JobKind::KillRivals, now), "a hit is offered");
        const auto hit = c.job();
        check(hit.gang != 0 && hit.needed >= 2 && hit.target.x != 0, "on a rival crew");
        const float before = c.state().respect;
        c.killed(0, false);                                   // one of their own
        check(c.state().side == Side::Civilian, "killing your own as a Novulo gets you thrown out");
        check(c.join_gang(0, "La Verda Mano", why), "back in");
        check(wait_for(c, JobKind::KillRivals, now), "another hit");
        const int target = c.job().gang;
        c.killed(target == 1 ? 2 : 1, false);                 // someone else: not this job
        for (int k = 0; k < c.job().needed; ++k) c.killed(target, false);
        c.update(world(now));
        check(c.job().kind == JobKind::None && c.state().respect > before && c.state().jobs_done == 1, "job done: respect");
        check(c.earned_bones(), "the first kill for the gang: bones earned");
        const int pay = c.take_pay();
        check(pay > 0 && c.take_pay() == 0, "and pay, once");

        // A drive-by only counts from a car.
        check(wait_for(c, JobKind::DriveBy, now), "a drive-by is offered");
        check(c.job().detail.find("they shoot") != std::string::npos, "it says who shoots: the driver can't (BUG-097)");
        const int rivals = c.job().gang;
        c.killed(rivals, false);
        check(c.job().done == 0, "on foot does not count");
        c.killed(rivals, true); c.killed(rivals, true);
        c.update(world(now));
        check(c.job().kind == JobKind::None && c.state().jobs_done == 2, "from the car it does");

        // Rob the rig: take it, drive it home.
        check(wait_for(c, JobKind::RobRig, now), "a rig job is offered");
        auto f = world(now);
        f.driving = "semi_1"; f.player = {200, 0, 200};
        c.update(f);
        check(c.job().taken && std::abs(c.job().target.x - 30) < .1F, "at the wheel: now the hideout");
        f.player = {35, 0, 4};
        c.update(f);
        check(c.job().kind == JobKind::None && c.state().jobs_done == 3, "delivered");
        check(c.take_pay() >= 900, "the rig pays best");

        // Too slow fails, and costs respect.
        check(wait_for(c, JobKind::KillRivals, now), "another hit");
        c.turf_taken(9, "Sablovalo");   // (some respect to lose: the jobs passed over on the way cost some)
        const float had = c.state().respect;
        now += 1000;
        c.update(world(now));
        check(c.job().kind == JobKind::None && c.state().respect < had, "a lapsed job costs respect");

        // Still in a gang: not on the force.
        check(!c.join_police("car", why) && why.find("leave") != std::string::npos, "leave the gang first");
        // Honour: defending the town is a just fight; hurting the people of Verda ends it.
        const float r0 = c.state().respect;
        c.defended("Verda");
        check(c.state().defended == 1 && c.state().respect > r0 && c.state().honourable, "defending your town");
        c.crime(true);
        check(c.state().honourable && c.state().record && c.state().side == Side::Gang && c.state().notoriety == Career::notoriety_serious,
              "a crime: the gang keeps your honour; a record, and notoriety");
        c.crime(false);
        check(c.state().honourable && c.state().notoriety == Career::notoriety_serious + Career::notoriety_minor, "notoriety rises");
        Career saved;
        check(saved.parse(c.serialise()) && saved.state().honourable && saved.state().record && saved.state().defended == 1 &&
              saved.state().notoriety == c.state().notoriety, "honour and notoriety are saved");
        c.quit();
        check(!c.join_police("car", why) && why.find("record") != std::string::npos, "the record shuts the police door");
    }
    // The underworld's jobs: smuggling (a load, a tip-off, home), extortion (pay or fight), turf.
    {
        Career c;
        std::string why;
        c.join_gang(0, "La Verda Mano", why);
        const auto full = [](double now) {
            auto f = world(now);
            f.docks = {{"Porto Luma docks", {1800, 0, -400}}};
            f.ranches = {{2, "Ranĉo Sunleviĝo", "Volkov", {730, 0, -180}, false}};
            f.turfs = {{0, "Verda", {0, 0, 0}, 0, 100}, {1, "Roka", {400, 0, 0}, 4, 35}, {2, "Espera", {-600, 0, 0}, 2, 90}};
            return f;
        };
        bool smuggle = false, extort = false, turf = false;
        double now = 0;
        for (int i = 0; i < 3000 && !(smuggle && extort && turf); ++i) {
            now += 1;
            auto f = full(now);
            if (c.own_show() && c.job().kind == JobKind::None) c.ask_for_work(why);   // a Soldato asks the boss
            c.update(f);
            const auto kind = c.job().kind;
            if (kind == JobKind::Smuggle && !smuggle) {
                smuggle = true;
                f.player = {1800, 0, -405};
                f.driving = "";
                c.update(f);
                check(!c.job().taken, "the load needs a car");
                f.driving = "van";
                c.update(f);
                check(c.job().taken && c.take_tipoff() && !c.take_tipoff() && std::abs(c.job().target.x - 30) < .1F, "loaded, the police tipped, now home");
                f.player = {32, 0, 2};
                c.update(f);
                Job done;
                check(c.job().kind == JobKind::None && c.take_finished(done) && done.kind == JobKind::Smuggle && c.take_pay() >= 1300, "delivered");
            } else if (kind == JobKind::Extort && !extort) {
                extort = true;
                check(c.job().ranch == 2, "the family's ranch");
                f.player = {735, 0, -170};
                c.update(f);
                check(c.take_extort_arrival() && !c.take_extort_arrival(), "the demand is made");
                const Vector3 yard{760, 0, -120};
                c.extort_result(false, 7, &yard);
                check(c.job().needed == 2 && c.job().gang == 7, "they fight");
                check(c.job().target.x == 760 && c.job().target.z == -120, "the marker goes to the farmyard, not the gate (BUG-101)");
                c.killed(3, false);
                check(c.standing(now).find("0 / 2 DOWN") == 0, ("how many are left: " + c.standing(now)).c_str());
                c.killed(7, false); c.killed(7, false);
                c.update(f);
                Job done;
                check(c.job().kind == JobKind::None && c.take_finished(done) && done.kind == JobKind::Extort && done.ranch == 2, "beaten, they pay");
            } else if (kind == JobKind::TakeTurf && !turf) {
                turf = true;
                check(c.job().turf == 1 && c.job().gang == 4, "the weakest rival town first");
                // (BUG-100: told to tag their walls, you get the cans; and the panel says how far off it is.)
                check(c.take_cans() >= 5 && c.take_cans() == 0, "the boss hands over cans for a take-over (once)");
                f.turfs[1].hold = 51.2F;
                c.update(f);
                check(c.standing(now).find("THEIR HOLD 51") == 0, ("the panel shows the hold left: " + c.standing(now)).c_str());
                c.turf_taken(2, "Espera");
                check(c.job().kind == JobKind::TakeTurf, "another town falling is not this job");
                c.turf_taken(1, "Roka");
                Job done;
                check(c.job().kind == JobKind::None && c.take_finished(done) && done.kind == JobKind::TakeTurf, "Roka taken");
            } else if (kind != JobKind::None) {
                now += 2000; f.now = now; c.update(f);
            }
        }
        check(smuggle && extort && turf, "all three jobs come up");
        // A Soldato runs his own show: no job unless he asks; and he can rob a store on his own account.
        {
            Career s;
            s.join_gang(1, "Montaj Lupoj", why);
            auto st = s.state(); st.respect = 20; s.restore(st);
            check(s.own_show(), "a Soldato runs his own show");
            double t = 0;
            for (int i = 0; i < 100; ++i) { t += 1; s.update(world(t)); }
            check(s.job().kind == JobKind::None, "no job comes unasked");
            check(s.ask_for_work(why), "he asks the boss");
            for (int i = 0; i < 20 && s.job().kind == JobKind::None; ++i) { t += 1; s.update(world(t)); }
            check(s.job().kind != JobKind::None, "and the boss has work");
            // The job runs out: why, and then where the next one comes from (BUG-088).
            {
                Career late;
                late.join_gang(1, "Montaj Lupoj", why);
                auto senior = late.state(); senior.respect = 50; late.restore(senior);
                check(late.ask_for_work(why), "a Kapo asks");
                for (int i = 0; i < 20 && late.job().kind == JobKind::None; ++i) { t += 1; late.update(world(t)); }
                late.update(world(late.job().deadline + 1));
                check(late.job().kind == JobKind::None && late.message().find("respect)") != std::string::npos, "too late: said why");
                for (int i = 0; i < 45; ++i) late.tick_message(.1F);
                check(late.message().find("ask the boss") != std::string::npos && late.message_time() > 4, "then: ask the boss");
                for (int i = 0; i < 60; ++i) late.tick_message(.1F);
                check(late.message_time() == 0, "and that's all");
            }
            const float r0 = s.state().respect;
            const int take = s.freelance_robbery(.5F);
            check(take >= Career::freelance_take_min && s.take_pay() >= take && s.state().respect > r0 && s.state().record && s.take_tipoff(),
                  "a store robbed on his own account: the take, respect, a record, the police tipped off");
            Career back;
            check(back.parse(s.serialise()) && back.state().scores == 1, "saved");
        }
        // A store robbery (a gun out at the counter, the till, home with the police after you) and
        // a tag up (the cans with the job; five tags in the rival town, none elsewhere).
        {
            Career r;
            r.join_gang(0, "La Verda Mano", why);
            const auto robbing = [&](double t) {
                auto f = full(t);
                f.shops = {{"the shop on Roka's high street", "Roka", {420, 0, 15}}};
                return f;
            };
            bool robbery = false, tag_up = false;
            for (int i = 0; i < 6000 && !(robbery && tag_up); ++i) {
                now += 1;
                auto f = robbing(now);
                r.update(f);
                const auto kind = r.job().kind;
                if (kind == JobKind::RobStore && !robbery) {
                    robbery = true;
                    check(std::abs(r.job().target.x - 420) < .1F && r.job().pay >= 400 && r.job().title == "STORE ROBBERY", "the shop, and a till worth having");
                    check(!r.take_tipoff(), "nobody called yet");
                    check(r.robbed() && !r.robbed() && r.job().taken && r.take_tipoff(), "the till taken (once), the alarm goes off");
                    check(r.job().detail.find("back to the hideout") != std::string::npos && r.job().detail.find("Rob ") == std::string::npos,
                          "the brief is what's left to do (BUG-090)");
                    f.player = {420, 0, 15};
                    r.update(f);
                    check(std::abs(r.job().target.x - 30) < .1F, "now home to the hideout");
                    f.player = {31, 0, 1};
                    r.update(f);
                    Job done;
                    check(r.job().kind == JobKind::None && r.take_finished(done) && done.kind == JobKind::RobStore && r.take_pay() >= 400, "home with it");
                } else if (kind == JobKind::TagUp && !tag_up) {
                    tag_up = true;
                    const int town = r.job().turf;
                    check((town == 1 || town == 2) && r.job().needed == 5 && r.job().title == "TAG UP", "a rival town, five tags");
                    check(r.take_cans() >= 5 && r.take_cans() == 0, "the boss hands over the cans (once)");
                    r.tagged(0);
                    check(r.job().done == 0, "a tag at home doesn't count");
                    for (int k = 0; k < 4; ++k) r.tagged(town);
                    check(r.job().kind == JobKind::TagUp && r.job().done == 4, "four of five");
                    r.tagged(town);
                    Job done;
                    check(r.job().kind == JobKind::None && r.take_finished(done) && done.kind == JobKind::TagUp && r.take_pay() >= 900, "tagged up");
                } else if (kind != JobKind::None) {
                    now += 2000; f.now = now; r.update(f);
                }
            }
            check(robbery && tag_up, "both new jobs come up");
            check(!r.robbed(), "no robbery on: nothing to take");
        }
        // A town the Policio cleared is nobody's to take; a load with no hideout left to go to is off.
        Career d;
        d.join_gang(0, "La Verda Mano", why);
        bool cleared_turf = false, lost_home = false;
        for (int i = 0; i < 6000 && !(cleared_turf && lost_home); ++i) {
            now += 1;
            auto f = full(now);
            f.turfs[1].cleared = true;
            d.update(f);
            const auto kind = d.job().kind;
            if (kind == JobKind::TakeTurf && !cleared_turf) {
                cleared_turf = true;
                check(d.job().turf == 2, "a cleared town is never the one to take");
            } else if (kind == JobKind::Smuggle && !lost_home) {
                lost_home = true;
                f.player = {1800, 0, -405};
                f.driving = "van";
                d.update(f);
                f.crews[0].cleared = true;   // the crew's hideout broken up meanwhile
                d.update(f);
                check(d.job().kind == JobKind::None, "no hideout to run it to: the job is off, not stuck");
            }
            if (d.job().kind != JobKind::None) { now += 2000; f.now = now; d.update(f); }
        }
        check(cleared_turf && lost_home, "both come up");
    }
    // Every job leaves time for the way there, however far off it is (BUG-077): the same island
    // four times the size, and a patrol whose towns lie at its ends.
    {
        for (int seed = 0; seed < 6; ++seed) {
            Career c;
            std::string why, car = "police_1";
            const bool cop = seed % 2 == 1;
            if (cop) { c.join_police(car, why); auto st = c.state(); st.police_stage = PoliceStage::Serving; c.restore(st); if (seed > 1) task_force(c); }
            else c.join_gang(0, "La Verda Mano", why);
            double now = seed * 37;
            int offers = 0, legs = 0;
            for (int i = 0; i < 600; ++i) {
                now += 1;
                if (c.own_show() && c.job().kind == JobKind::None) c.ask_for_work(why);
                auto f = world(now);
                for (auto& t : f.towns) { t.centre.x *= 9; t.centre.z *= 6; }
                for (auto& k : f.crews) k.door.x *= 9;
                f.wars = {{1, 2, {5500, 0, 0}, "Roka"}};
                f.docks = {{"the quay", {5000, 0, 1000}}};
                c.update(f);
                const auto& job = c.job();
                if (job.kind == JobKind::None || job.kind == JobKind::Quest) continue;
                ++offers;
                const auto room = [&](Vector3 from) { return job.deadline - now >= Career::drive_time(std::hypot(job.target.x - from.x, job.target.z - from.z)) - 1.5; };
                check(room(f.player), "time enough to drive there");
                if (job.kind == JobKind::Patrol) {
                    f.driving = car; f.driving_police = true;
                    now = job.deadline - 5;   // there in the last seconds
                    f.now = now; f.player = job.target;
                    c.update(f);
                    if (c.job().kind == JobKind::Patrol) { ++legs; check(room(f.player), "and on to the next town"); }
                }
                now += 9000; f.now = now; c.update(f);   // let it lapse
            }
            check(offers > 5 && (!cop || legs > 0), "jobs came up");
        }
    }

    // The police: patrols in the car, raids, calls; going bad.
    {
        Career c;
        std::string why;
        check(c.join_police("police_1", why) && c.on_duty() && std::string(c.rank_name()) == "Kadeto", "sworn in");
        // The questline: report to the Chief, train, report back, then the Interceptor and calls.
        auto q = world(1);
        q.chief = {11, 0, -175}; q.chief_known = true; q.camp = {-400, 0, -60}; q.camp_known = true;
        c.update(q);
        check(c.job().kind == JobKind::Quest && std::abs(c.job().target.x - 11) < .1F && !c.serving(), "orders: report to the Chief");
        for (int i = 0; i < 30; ++i) { q.now += 1; c.update(q); }
        check(c.job().kind == JobKind::Quest, "no calls for a recruit");
        bool car = false;
        c.chief_talk(car);
        c.update(q);
        check(!car && c.police_stage() == PoliceStage::Training && std::abs(c.job().target.x + 400) < .1F, "sent to the camp");
        c.chief_talk(car);
        check(!car && c.police_stage() == PoliceStage::Training, "not until qualified");
        c.died();
        check(c.state().respect == 0 && c.on_duty(), "dying in training costs nothing");
        c.passed_training();
        c.update(q);
        check(c.police_stage() == PoliceStage::Graduated && std::abs(c.job().target.x - 11) < .1F, "qualified: back to the Chief");
        c.chief_talk(car);
        check(car && c.serving() && std::string(c.rank_name()) == "Patrolano", "the Interceptor, and a promotion");
        c.issue_car("interceptor_1");
        check(c.state().patrol_car == "interceptor_1", "the new car is the patrol car");
        double now = 0;
        check(wait_for(c, JobKind::Patrol, now), "a patrol call");
        auto f = world(now);
        check(c.standing(now) == "0 / 3 TOWNS  \u00b7  15:00", "the panel: how far along, and how long left (BUG-078)");
        check(c.standing(now + 895) == "0 / 3 TOWNS  \u00b7  0:05", "the clock runs");
        for (int stop = 0; stop < 3; ++stop) {
            f.player = c.job().target;
            f.driving = "some_other_car";
            f.driving_police = false;
            c.update(f);
            check(c.job().done == stop, "a patrol needs a police car");
            if (stop == 1) { f.driving = "police_7"; f.driving_police = true; }   // any police car will do
            else f.driving = "interceptor_1";
            c.update(f);
        }
        check(c.job().kind == JobKind::None && c.state().jobs_done == 1, "patrol done");
        // The Gang Task Force: routine calls first.
        check(c.routine_done() == 1 && !c.task_force(), "a patrol is a routine call");
        {
            bool raid = false;
            for (int i = 0; i < 40 && !raid; ++i) {
                auto w = world(now += 40);
                c.update(w);
                raid = c.job().kind == JobKind::Raid || c.job().kind == JobKind::CleanUp || c.job().kind == JobKind::BreakUpWar;
                if (c.job().kind != JobKind::None) c.update(world(now += 2000));   // let it lapse
            }
            check(!raid, "no gang work off the task force");
        }
        bool told = false;
        check(c.chief_talk(told).find("more calls") != std::string::npos && !c.task_force(), "the Chief: do the routine work first");
        {
            Job domestic;
            domestic.title = "DOMESTIC DISPUTE";
            domestic.needed = 1;
            domestic.deadline = now + 900;
            domestic.pay = 300;
            domestic.respect = 6;
            const int before = c.routine_done();
            check(c.routine_call(domestic) && c.job().routine, "a routine call taken");
            check(c.arrested(-1) && c.custody() == 1, "a civilian suspect in the back of the car");
            c.suspect_down(true);
            check(c.job().kind == JobKind::None && c.routine_done() == before + 1 && c.state().callouts == 0, "a routine call counts (not as a gang callout)");
            c.deliver();
            c.take_pay();
        }
        {
            auto st = c.state();
            st.routine_done = Career::task_force_calls;
            c.restore(st);
        }
        check(c.chief_talk(told).find("Gang Task Force") != std::string::npos && c.task_force(), "ten calls: the Chief takes you onto the task force");
        {
            Career back;
            check(back.parse(c.serialise()) && back.task_force() && back.routine_done() == Career::task_force_calls, "the task force is saved");
            Career old;
            check(old.parse("career 8 2 -1 30 0 12 police_7 3 1 0 0 0 0 0 0 0 0 0 0 0") && old.task_force(), "an officer from an older save with the work done is on it");
        }
        check(wait_for(c, JobKind::Raid, now), "a raid call");
        const int gang = c.job().gang;
        c.arrested(gang);                                    // one taken alive (USE)
        check(c.job().done == 1 && c.custody() == 1, "an arrest counts on a raid, and he's in custody");
        for (int k = 1; k < c.job().needed; ++k) c.killed(gang, false);
        c.update(world(now));
        check(c.state().jobs_done == 3, "raid done");   // (a patrol and a domestic before it)
        const int paid = c.take_pay();
        for (int k = 0; k < 5; ++k) c.arrested(gang);
        check(c.custody() == Career::custody_max && c.take_pay() == 0 && paid > 0, "custody pays nothing till delivered; the car holds four");
        check(c.deliver() == Career::custody_max && c.custody() == 0 && c.take_pay() >= Career::booking_pay * Career::custody_max,
              "booked in at the prison: paid");
        // Gang war calls when there is one.
        Career d;
        d.join_police("police_2", why);
        { bool car = false; d.chief_talk(car); d.passed_training(); d.chief_talk(car); task_force(d); }
        bool war_call = false;
        for (int i = 0; i < 400 && !war_call; ++i) {
            auto w = world(i);
            w.wars = {{1, 2, {400, 0, 0}, "Roka"}};
            d.update(w);
            war_call = d.job().kind == JobKind::BreakUpWar;
            if (d.job().kind != JobKind::None && !war_call) { w.now += 2000; d.update(w); i += 2000; }
        }
        check(war_call, "a gang war brings a call");
        {
            // The shooting stops before the officer gets there: the call points at a crew of theirs.
            auto w = world(d.job().deadline - 10);
            d.update(w);
            check(d.job().kind == JobKind::BreakUpWar && (std::abs(d.job().target.x - 400) < 1 || std::abs(d.job().target.x + 600) < 1),
                  "a war that's over: on to the nearest of either crew");
            d.killed(1, false); d.killed(2, false);
            d.update(w);
            check(d.job().kind == JobKind::None, "and two of them stopped ends it");
        }

        // Busted: the state prison. The job is off; a gang member who does his time gains respect.
        {
            Career g;
            g.join_gang(1, "Montaj Lupoj", why);
            double t = 0;
            wait_for(g, JobKind::KillRivals, t);
            const float before = g.state().respect;
            const float sentence = g.jailed();
            check(sentence >= 60 && g.job().kind == JobKind::None, "a sentence, and the job is off");
            g.released();
            check(g.state().respect > before, "did his time: respect");
        }
        // A bystander caught in a gunfight with a gang: crossfire, no crime - unless the dead pile
        // up (murder).
        {
            Career s;
            s.join_police("police_2", why);
            const float respect = s.state().respect;
            for (int i = 0; i < 5; ++i) s.stray_round(false);
            check(s.on_duty() && !s.state().record && s.strays() == 0 && s.state().respect == respect, "wounded in the crossfire: no crime");
            for (int i = 1; i < Career::stray_limit; ++i) s.stray_round(true);
            check(s.on_duty() && !s.state().record, "a death in the crossfire: still on duty");
            s.stray_round(true);
            check(!s.on_duty() && s.state().record, "a trail of dead bystanders is murder: the badge goes");
        }
        // A cop can always go bad: a serious crime ends it, and leaves a record.
        c.crime(false);
        check(c.on_duty(), "a minor matter is overlooked");
        c.crime(true);
        check(!c.on_duty() && c.state().record, "a crime on duty: fired, with a record");
        check(!c.join_police("police_1", why), "and never back");
        Career e;
        e.join_police("police_3", why);
        check(!e.join_gang(1, "Montaj Lupoj", why) && e.on_duty() && why.find("badge") != std::string::npos, "a cop can't join a gang");
        e.quit();
        check(e.join_gang(1, "Montaj Lupoj", why) && !e.state().record, "the badge handed in, they can");
    }
    // The police campaign: the towns first, Verda City last, then the gangs are gone.
    {
        Career c;
        std::string why;
        c.join_police("police_1", why);
        { bool car = false; c.chief_talk(car); c.passed_training(); c.chief_talk(car); task_force(c); }
        auto f = world(0);
        f.crews[0].capital = true;   // Verda's crew
        double now = 0;
        bool order = false;
        for (int i = 0; i < 400 && !order; ++i) {
            f.now = now += 1;
            c.update(f);
            order = c.job().kind == JobKind::CleanUp;
            if (c.job().kind != JobKind::None && !order) { f.now = now += 2000; c.update(f); }
        }
        check(order && c.job().crew != 0, "the Chief's orders: a town first, not Verda City");
        { bool car = false; check(c.chief_talk(car).find("start out there") != std::string::npos, "the Chief says the towns first"); }
        // Every one of them down: the crew is broken up. Their dead stay down meanwhile, and going
        // down yourself doesn't call it off.
        const int first = c.job().crew;
        check(c.besieging() == first, "the crew is under siege");
        c.died();
        check(c.job().kind == JobKind::CleanUp, "the Chief's orders stand when you go down");
        f.crews[static_cast<std::size_t>(first)].alive = 0;
        c.update(f);
        check(c.job().kind == JobKind::None && c.state().jobs_done >= 1, "a town cleaned up");
        Job done;
        check(c.take_finished(done) && done.kind == JobKind::CleanUp && done.crew == first, "the game hears which crew to break up");
        f.crews[static_cast<std::size_t>(first)].cleared = true;
        for (auto& crew : f.crews) if (!crew.capital) { crew.cleared = true; crew.alive = 0; }
        check(Career::capital_allowed(f), "the towns are clean");
        order = false;
        for (int i = 0; i < 400 && !order; ++i) {
            f.now = now += 1;
            c.update(f);
            order = c.job().kind == JobKind::CleanUp;
            if (c.job().kind != JobKind::None && !order) { f.now = now += 2000; c.update(f); }
        }
        check(order && c.job().crew == 0, "then Verda City");
        f.crews[0].alive = 0;
        c.update(f);
        f.crews[0].cleared = true;
        c.update(f);
        check(c.verda_clean() && c.state().respect >= 95, "Verda is clean: Komisaro");
        // The work goes on (BUG-073): an outpost to open, patrols; never a crew that isn't there.
        {
            auto quiet = f;
            quiet.wars.clear();
            quiet.next_post = {300, 0, 900};
            quiet.post_known = true;
            bool post = false, patrol = false, gangs = false;
            for (int i = 0; i < 3000 && !(post && patrol); ++i) {
                quiet.now = now += 1;
                c.update(quiet);
                post |= c.job().kind == JobKind::BuildPost;
                patrol |= c.job().kind == JobKind::Patrol;
                gangs |= c.job().kind == JobKind::Raid || c.job().kind == JobKind::CleanUp || c.job().kind == JobKind::BreakUpWar;
                if (c.job().kind == JobKind::BuildPost) {
                    quiet.driving_police = true;
                    quiet.player = quiet.next_post;
                    quiet.now = now += 1;
                    c.update(quiet);
                    quiet.driving_police = false;
                    quiet.player = {};
                } else if (c.job().kind != JobKind::None) { quiet.now = now += 2000; c.update(quiet); }
                if (c.state().outposts_built >= Career::max_built) quiet.post_known = false;
            }
            check(post && c.state().outposts_built > 0, "an outpost can still be opened once the gangs are gone");
            check(patrol && !gangs, "and there are patrols, but no gang work");
        }
        // One who cleared them all before the Chief took them on still gets the ten calls that lead there.
        {
            Career early;
            early.join_police("police_3", why);
            { bool car = false; early.chief_talk(car); early.passed_training(); early.chief_talk(car); }
            auto quiet = f;
            quiet.wars.clear();
            bool patrol = false;
            for (int i = 0; i < 400 && !patrol; ++i) { quiet.now = now += 1; early.update(quiet); patrol = early.job().kind == JobKind::Patrol; }
            check(early.verda_clean() && !early.task_force() && patrol, "the ordinary work that leads to the Task Force still comes");
        }
        // An officer warned off the capital too early loses a little respect.
        Career d;
        d.join_police("police_2", why);
        { bool car = false; d.chief_talk(car); d.passed_training(); d.chief_talk(car); task_force(d); }
        const float r = d.state().respect;
        d.warned_off_capital(100);
        d.warned_off_capital(105);
        check(std::abs(d.state().respect - (r - 3)) < .01F, "warned off Verda City (once in a while)");
    }
    // The big hit: a Leŭtenanto gets the boss's order on the Chief; 500 000 and the island.
    {
        Career c;
        std::string why;
        c.join_gang(0, "La Verda Mano", why);
        auto st = c.state(); st.respect = 75; c.restore(st);
        auto f = world(0);
        f.chief = {11, 0, -185}; f.chief_known = true;
        f.crew_share = .5F;   // half the island: not yet
        bool early = false;
        double t = 0;
        for (int i = 0; i < 400; ++i) {
            f.now = t += 1;
            c.update(f);
            early |= c.job().kind == JobKind::HitChief;
            if (c.job().kind != JobKind::None) c.restore(st);
        }
        check(!early, "no hit on the Chief before the gang runs three quarters of Verda");
        f.crew_share = .8F;
        bool order = false;
        double now = t;
        for (int i = 0; i < 400 && !order; ++i) {
            f.now = now += 1;
            c.update(f);
            order = c.job().kind == JobKind::HitChief;
            if (c.job().kind != JobKind::None && !order) c.restore(st);   // turned down, at no cost
        }
        check(order && std::abs(c.job().target.z + 185) < .1F, "the boss orders the Chief dead");
        c.take_pay();
        c.chief_killed();
        check(c.take_pay() == Career::hit_pay && c.state().chief_dead && c.job().kind == JobKind::None, "the hit pays 500 000 kronoj");
        Job done;
        check(c.take_finished(done) && done.kind == JobKind::HitChief, "the game hears the Chief is dead");
        check(c.state().record && c.state().honourable && c.state().notoriety >= Career::notoriety_hit, "killing the Chief: a record, and a name");
        Career back;
        check(back.parse(c.serialise()) && back.state().chief_dead, "the Chief stays dead");
        back.quit();
        check(!back.join_police("car", why) && why.find("no head") != std::string::npos, "the Policio takes nobody now");
        // Below Leŭtenanto: never ordered.
        Career low;
        low.join_gang(1, "Montaj Lupoj", why);
        bool ordered = false;
        for (int i = 0; i < 300; ++i) { f.now = now += 1; low.update(f); ordered |= low.job().kind == JobKind::HitChief;
            if (low.job().kind != JobKind::None) { f.now = now += 2000; low.update(f); } }
        check(!ordered, "only a Leŭtenanto gets that order");
    }
    // How it ends: the morale lines, and orders that stand (THE SIEGE, LIBERATION).
    {
        std::string why;
        Career cop;
        cop.join_police("car", why);
        bool car = false;
        const auto first = cop.chief_talk(car);
        check(first.find("becoming lawless") != std::string::npos && first.find("sovereignty is at stake") != std::string::npos, "the Chief speaks of lawlessness and sovereignty");
        cop.set_occupied(true);
        check(cop.chief_talk(car).find("Russian") != std::string::npos, "the Chief under occupation");
        check(Career::boss_talk(0, true, false, false, 0).find("only gang capable of uniting") != std::string::npos, "the Green Hand unite the people");
        check(Career::boss_talk(0, true, false, false, 2).find("Esperantista Loyalists") != std::string::npos, "Esperantista Loyalists");
        check(Career::boss_talk(0, true, false, false, 1).find("got it out for us") != std::string::npos, "Dario on the Ĉefo");
        check(Career::boss_talk(0, true, false, false, 3).find("La Manos don't do down time") != std::string::npos, "put in work");
        check(Career::boss_talk(0, true, true, false, 0).find("parliament") != std::string::npos, "then the parliament");
        check(Career::boss_talk(0, false, false, false, 0).find("Want in?") != std::string::npos, "the Green Hand's pitch");
        check(Career::boss_talk(3, true, false, false, 0).find("drifting apart") != std::string::npos, "the other gangs see it too");
        check(Career::boss_talk(2, true, false, true, 0).find("Soldiers") != std::string::npos, "a boss under occupation");

        Career g;
        g.join_gang(0, "La Verda Mano", why);
        CareerFrame f;
        f.now = 10;
        g.orders(JobKind::Siege, {5, 0, 5}, "Take the parliament");
        check(g.job().kind == JobKind::Siege && g.job().target.x == 5, "THE SIEGE ordered");
        f.now = 1e6; g.update(f);
        check(g.job().kind == JobKind::Siege, "no deadline on orders");
        check(g.standing(f.now).empty(), "nor a clock on the panel");
        g.died();
        check(g.job().kind == JobKind::Siege, "the orders stand when you go down");
        g.orders(JobKind::Siege, {9, 0, 9}, "Take the parliament");
        check(g.job().target.x == 9, "the waypoint moves");
        g.take_pay();
        g.orders_done(JobKind::Siege, 25000, 20);
        Job done;
        check(g.job().kind == JobKind::None && g.take_finished(done) && done.kind == JobKind::Siege && g.take_pay() == 25000, "the siege pays flat");
        g.orders(JobKind::Liberate, {1, 0, 1}, "Clear the garrison");
        g.orders_done(JobKind::Liberate, 100000, 30);
        check(g.take_pay() == 100000, "liberation pays");
        Career recruit;
        recruit.join_police("car", why);
        recruit.orders(JobKind::Liberate, {1, 0, 1}, "Clear the garrison");
        check(recruit.job().kind != JobKind::Liberate, "a recruit's orders are the camp's");
        Career nobody;
        nobody.orders(JobKind::Liberate, {1, 0, 1}, "Clear the garrison");
        check(nobody.job().kind == JobKind::None, "a civilian takes no orders");
    }
    // AUTHORITY and THE PATROL: a cop builds the Ŝosea Patrolo.
    {
        std::string why;
        Career cop;
        cop.join_police("car", why);
        bool car = false;
        cop.chief_talk(car); cop.passed_training(); cop.chief_talk(car);   // serving
        task_force(cop);
        check(cop.serving() && cop.authority() == 0, "a new officer has no authority yet");
        CareerFrame f;
        f.next_post = {500, 0, 0}; f.post_known = true;
        double now = 0;
        bool ordered = false;
        for (int i = 0; i < 200 && !ordered; ++i) { f.now = now += 20; cop.update(f); ordered = cop.job().kind == JobKind::BuildPost;
            if (cop.job().kind != JobKind::None && !ordered) { f.now = now += 5000; cop.update(f); } }
        check(!ordered, "no outpost without authority");
        CareerState st = cop.state(); st.authority = Career::outpost_authority(0); cop.restore(st);
        for (int i = 0; i < 50 && !ordered; ++i) { f.now = now += 20; cop.update(f); ordered = cop.job().kind == JobKind::BuildPost; }
        check(ordered && cop.job().target.x == 500, "THE PATROL: the Chief sends the officer to the site");
        f.player = {500, 0, 5}; f.driving = "police_1"; f.driving_police = true;
        f.now = now += 1; cop.update(f);
        check(cop.outposts_built() == 1 && cop.authority() > Career::outpost_authority(0), "the outpost is open, and authority grows");
        Career back;
        check(back.parse(cop.serialise()) && back.outposts_built() == 1 && back.authority() == cop.authority(), "authority and outposts saved");
    }
    // The outlaw truckers: the brotherhood, the union rate, a strike and a contraband run.
    {
        std::string why;
        Career t;
        check(t.haul_rate() == 1, "a civilian drives for the company rate");
        check(!t.join_truckers(why, 30) && why.find("50 miles") != std::string::npos && !t.trucker(), "the brotherhood wants 50 miles driven first");
        check(t.join_truckers(why, 81) && t.trucker() && std::string(t.rank_name()) == "Novulo", "joined the brotherhood");
        check(t.haul_rate() > 1.2F, "the union rate");
        check(!t.join_police("car", why) && !t.join_gang(1, "Montaj Lupoj", why), "a brother joins nobody else first");
        Career cop;
        cop.join_police("car", why);
        check(!cop.join_truckers(why), "no badges in the brotherhood");
        t.haul_done();
        check(t.state().respect == 3, "a load is respect");
        CareerFrame f;
        f.depot = {0, 0, 0}; f.depot_known = true;
        f.docks.push_back({"the jetty", {1000, 0, 0}});
        f.yards.push_back({"Roka", {-1000, 0, 0}});
        double now = 0;
        bool strike = false, run = false;
        // The brotherhood's work is voluntary: nothing comes over the CB unasked.
        for (int i = 0; i < 50; ++i) { f.now = now += 20; f.player = {5000, 0, 5000}; t.update(f); }
        check(t.job().kind == JobKind::None, "no brotherhood work unasked");
        for (int i = 0; i < 400 && !(strike && run); ++i) {
            f.now = now += 20; f.player = {5000, 0, 5000}; f.driving.clear(); f.driving_rig = false;
            if (t.job().kind == JobKind::None) {
                if (!strike) t.call_strike(f.now, why);
                else check(t.ask_for_run(why), "asking Ivo for a run");
            }
            t.update(f);
            const auto kind = t.job().kind;
            if (kind == JobKind::Strike && !strike) {
                // A rig in the gate (trailer or not): the clock runs while it's held, waits while
                // it's open, and the company gives in after a minute held in all.
                f.player = {3, 0, 0}; f.rig_at_gate = true;
                const float before = t.haul_rate();
                f.now = now += 1; t.update(f);
                check(t.job().kind == JobKind::Strike && t.striking() && t.job().needed == static_cast<int>(Career::strike_seconds), "the gate is blocked");
                for (int s = 0; s < 30; ++s) { f.now = now += 1; t.update(f); }
                check(t.job().done == 30, "half a minute held");
                f.rig_at_gate = false;
                for (int s = 0; s < 20; ++s) { f.now = now += 1; t.update(f); }
                check(t.strike_on() && !t.striking() && t.job().done == 30, "the gate open: the clock waits");
                f.rig_at_gate = true;
                for (int s = 0; s < 31 && t.strike_on(); ++s) { f.now = now += 1; t.update(f); }
                check(t.job().kind == JobKind::None && t.haul_rate() > before, "strike won: the rate goes up");
                f.rig_at_gate = false;
                strike = true;
            } else if (kind == JobKind::Contraband && !run) {
                f.player = {1000, 0, 3}; f.driving = "vehicle_spawn_semi_depot_1"; f.driving_rig = true;
                f.now = now += 1; t.update(f);
                check(t.job().taken && t.take_tipoff() && t.job().target.x == -1000, "the crates aboard, the patrol tipped off");
                t.take_pay();
                f.player = {-1000, 0, 3};
                f.now = now += 1; t.update(f);
                check(t.job().kind == JobKind::None && t.take_pay() > 2000, "the run pays");
                run = true;
            } else if (kind != JobKind::None) { f.now = now += 5000; t.update(f); }
        }
        check(strike && run, "the brotherhood's work comes up");
        // Ivo calls a strike when asked (nothing else on, a raise still to win).
        {
            Career b;
            b.join_truckers(why);
            CareerFrame g;
            g.depot = {10, 0, 20}; g.depot_known = true; g.player = {5000, 0, 5000}; g.now = 1;
            b.update(g);
            if (b.job().kind != JobKind::None) { g.now = 6000; b.update(g); }
            check(b.call_strike(g.now, why) && b.strike_on() && b.job().target.x == 10, "Ivo calls a strike");
            check(!b.call_strike(g.now, why), "one strike at a time");
        }
        Career back;
        check(back.parse(t.serialise()) && back.trucker() && back.haul_rate() == t.haul_rate(), "a brother saved and loaded");
        t.quit();
        check(!t.trucker() && t.haul_rate() == 1, "out of the brotherhood");
    }
    // The armory: free for an officer, by rank; the gun man sells to the gang by rank.
    {
        using outland::game::career::armory;
        check(outland::game::career::police_may_draw(0, 0) && !outland::game::career::police_may_draw(0, armory.size() - 1), "a Kadeto draws a sidearm, not a rocket launcher");
        check(outland::game::career::police_may_draw(4, armory.size() - 1), "a Komisaro draws anything");
        bool shotgun_for_patrolano = false;
        for (std::size_t i = 0; i < armory.size(); ++i)
            if (std::string(armory[i].item) == "shotgun") shotgun_for_patrolano = outland::game::career::police_may_draw(1, i);
        check(shotgun_for_patrolano, "a Patrolano draws a shotgun");
        check(!outland::game::career::gang_may_buy(0, armory.size() - 1) && outland::game::career::gang_may_buy(4, armory.size() - 1), "the heavy stuff for an Estro");
        check(outland::game::career::police_vehicle("interceptor") && !outland::game::career::police_vehicle("semi"), "police cars carry a shotgun");
    }
    // HIT AND RUN: stop and wait, or run and be wanted (prison if busted); the lights excuse an officer.
    {
        outland::game::law::HitAndRun h;
        check(!h.struck({0, 0, 0}, true) && !h.pending(), "the lights on: not their fault");
        check(h.struck({0, 0, 0}, false) && h.pending(), "a pedestrian hit");
        using Out = outland::game::law::HitAndRun::Outcome;
        Out out = Out::None;
        for (int i = 0; i < 20 && out == Out::None; ++i) out = h.update({5, 0, 5}, true, 1);
        check(out == Out::Stayed && !h.wanted() && h.busted() == 0, "stayed for the ambulance: no charges");
        h.struck({0, 0, 0}, false);
        h.update({10, 0, 0}, false, 1);
        check(h.update({200, 0, 0}, false, 1) == Out::Ran && h.wanted(), "drove off: hit and run");
        check(h.busted() == outland::game::law::HitAndRun::sentence && !h.wanted(), "busted for it: mandatory time");
        h.struck({0, 0, 0}, false);
        h.update({200, 0, 0}, false, 1);
        h.lost_them();
        check(!h.wanted() && h.busted() == 0, "the police gave up");
    }
    // Ranks and saving.
    {
        check(Career::rank_of(0) == 0 && Career::rank_of(15) == 1 && Career::rank_of(40) == 2 && Career::rank_of(100) == 4, "ranks");
        Career c;
        std::string why;
        c.join_gang(2, "La Ora Ankro", why);
        Career back;
        check(back.parse(c.serialise()) && back.state().side == Side::Gang && back.state().gang == 2 && back.state().honourable, "saved and loaded");
        check(back.parse("career 2 1 2 10 1 0 - 0") && back.state().record && back.state().honourable, "older saves keep their record");
        Career cop;
        cop.join_police("police_9", why);
        { bool car = false; cop.chief_talk(car); }
        check(back.parse(cop.serialise()) && back.on_duty() && back.state().patrol_car == "police_9" &&
              back.police_stage() == PoliceStage::Training, "an officer keeps the car and the training stage");
        check(back.parse("career 1 2 -1 30 0 4 police_7") && back.serving(), "an officer from before the questline is serving");
        check(!back.parse("career 1 7 0 0 0 0 -") && !back.parse("nonsense"), "bad saves refused");
    }
    if (failures) return 1;
    std::cout << "[PASS] Careers: gangs, police, respect, jobs, the one-way door\n";
    return 0;
}
