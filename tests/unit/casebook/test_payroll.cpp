#include "outland/game/casebook/Calls.hpp"
#include "outland/game/casebook/Payroll.hpp"
#include <cassert>
#include <iostream>
using namespace outland::game::career;

static CareerFrame island(int gang) {
    CareerFrame f;
    f.depot_known = f.chief_known = true;
    f.depot = {100,0,0};
    f.chief = {200,0,0};
    f.crews = {{0,gang,{300,0,0},"Verda",5},{1,(gang+1)%5,{400,0,0},"Roka",4}};
    f.yards = {{"Porto Luma",{500,0,0}},{"Suda Haveno",{600,0,0}},
               {"Espera",{700,0,0}},{"Roka",{800,0,0}}};
    return f;
}

static void route(bool cop, bool protect, int gang) {
    Career c;
    outland::game::campaign::Phone phone;
    CareerState state;
    state.side = cop ? Side::Police : Side::Gang;
    state.gang = cop ? -1 : gang;
    state.police_stage = PoliceStage::Serving;
    c.restore(state);
    auto f = island(gang);
    const auto progress = [&]() -> const CareerState::File& {
        return cop ? c.state().police_file : c.state().gang_file;
    };
    auto tick = [&](double seconds) { f.now += seconds; c.update(f); };
    auto dispatch = [&]() {
        std::string why;
        if (c.own_show()) assert(c.ask_for_work(why));
        tick(1);
        if (c.job().kind == JobKind::None) tick(15);
    };
    for (int episode=0; episode<4; ++episode) {
        dispatch();
        assert(c.job().kind == JobKind::Payroll);
        assert(!c.due_call(f.now) && !c.callout({}));
        if (episode == 2) {
            assert(progress().protected_names == protect);
            assert(c.job().target.x == (cop ? (protect ? 700 : 800) : (protect ? 600 : 700)));
        }
        if (!cop && episode == 3) assert(c.job().pay == (protect ? 1900 : 1600));
        for (int step=0; step<3; ++step) {
            assert(c.job().done == step && !c.job().detail.empty());
            const bool choice = episode == 1 && step == 2;
            f.player = choice && protect ? f.depot : c.job().target;
            const bool watch = (episode == 0 && step == 2) || (cop && episode == 1 && step == 1) ||
                               (!cop && episode == 2 && !protect && step == 1);
            const bool drive = (episode == 0 && step == 1) || (!cop && episode == 1 && step == 0) ||
                               (episode == 2 && step != 1) || (episode == 3 && step == 1);
            const auto car = [&](bool on) {
                f.driving = on ? "car" : "";
                f.driving_police = on && cop;
            };
            car(!drive && !watch);
            tick(1); tick(9);
            assert(c.job().done == step);
            car(drive || watch);
            if (cop && (drive || watch)) {
                f.driving_police = false;
                tick(1); tick(10);
                assert(c.job().done == step);
                f.driving_police = true;
            }
            tick(1);
            if (watch) {
                tick(5);
                f.player.z += 4;
                tick(1); tick(4);
                assert(c.job().done == step && c.job().held == 4);
                tick(4);
            } else if (!drive) {
                tick(3);
                assert(c.job().done == step);
                tick(1);
            }
        }
        assert(c.job().kind == JobKind::None && progress().completed == episode+1);
        Job finished;
        assert(c.take_finished(finished) && finished.kind == JobKind::Payroll);
        assert(c.take_pay()>0 && c.take_pay()==0);
        outland::game::campaign::PhoneContext context;
        context.cop = cop;
        context.gang = !cop;
        context.payroll = progress().completed;
        context.names_safe = progress().protected_names;
        context.busy = true;
        phone.update(1,context);
        assert(!phone.on_call());
        context.busy = false;
        phone.update(1,context);
        assert(phone.take_ring() && phone.ringing());
        phone.next();
        assert(!phone.line().empty());
        if (episode == 1) {
            auto other = context;
            other.names_safe = !other.names_safe;
            assert(payroll::follow_up(phone,other)->lines != phone.call()->lines);
        }
        phone.next();
        assert(!phone.line().empty());
        phone.next();
        assert(phone.take_ended() && !phone.on_call());
        outland::game::campaign::Phone resumed;
        resumed.set_done(phone.done());
        resumed.update(1,context);
        assert(!resumed.on_call());
        const auto saved = c.serialise();
        assert(c.parse(saved) && progress().completed == episode+1);
        if (episode == 1) {
            assert(progress().pause && !c.story_due(f));
            if (cop) {
                Job call;
                call.deadline = f.now+100;
                assert(c.routine_call(call));
                c.suspect_down(true);
            } else {
                dispatch();
                const Job hit = c.job();
                assert(hit.kind == JobKind::KillRivals || hit.kind == JobKind::DriveBy);
                for (int i=0; i<hit.needed; ++i) c.killed(hit.gang,true);
                tick(1);
            }
            assert(!progress().pause);
            c.take_pay();
        }
    }
    assert(phone.done().size() == 4);
    assert(!payroll::available(c.state(),f));
    assert(c.state().jobs_done == 5);
    assert((cop ? c.state().gang_file : c.state().police_file).completed == 0);
}

int main() {
    for (bool protect : {false,true}) {
        route(true,protect,0);
        for (int gang=0; gang<5; ++gang) route(false,protect,gang);
    }
    Career c;
    auto f = island(0);
    std::string why;
    assert(c.join_police("patrol",why));
    assert(!c.story_due(f)); // mandatory training still comes first
    const auto legacy = c.serialise().substr(0,c.serialise().find(" payroll1"));
    assert(c.parse(legacy));
    assert(!c.parse(legacy+" payroll1 5 0 0 0 0 0"));
    assert(!c.parse(legacy+" payroll1 2 1"));
    CareerState s;
    s.side = Side::Gang; s.gang = 0;
    c.restore(s);
    c.update(f);
    f.now += 5;
    c.update(f);
    assert(c.job().kind == JobKind::Payroll);
    f.now = c.job().deadline+1;
    c.update(f);
    assert(!c.state().gang_file.completed && c.state().gang_file.pause && !c.take_pay());
    c.restore(s);
    c.update(f);
    f.now += 15;
    c.update(f);
    assert(c.job().kind == JobKind::Payroll);
    f.crews[0].cleared = true;
    c.update(f);
    assert(c.job().kind == JobKind::None && !c.take_pay());
    f.crews[0].cleared = false;
    f.yards.clear();
    assert(!c.story_due(f));
    std::cout << "Payroll: 12 complete routes, 48 episodes and follow-up calls, saves, gates and timeout passed\n";
}
