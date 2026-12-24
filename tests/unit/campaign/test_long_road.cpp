// The first mission: asked, driven, handed over and paid; boxes lost to knocks; the pickup lost; saved.
#include "outland/game/campaign/LongRoad.hpp"
#include <cmath>
#include <iostream>
using namespace outland::game::campaign;
using Step = LongRoad::Step;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
// A road 3.6 km east, its top at 1.2 km.
std::vector<Vector3> road() {
    std::vector<Vector3> points;
    for (int i = 0; i <= 360; ++i) points.push_back({i * 10.0F, 55 - std::abs(i - 120) * .3F, 0});
    return points;
}
}

int main() {
    LongRoad m;
    check(m.step() == Step::Open && !m.on() && m.objective(false).empty() && m.lesson(false).empty(), "nothing until it is asked");
    check(m.asking().size() >= 3 && !m.update({}).moved_on, "the skipper would ask");
    m.hand_over();
    m.thanked();
    check(m.step() == Step::Open, "nothing to hand over yet");

    m.accept();
    m.set_road(road());
    LongRoad::Frame f;
    f.dt = .1F;
    f.shop = {3600, 0, 12};
    f.feet = {0, 0, 30};
    auto news = m.update(f);
    check(m.step() == Step::Pickup && news.moved_on && m.loaded() && m.boxes() == 6, "said yes: six boxes in the back");
    check(!m.objective(false).empty() && m.lesson(true) != m.lesson(false), "where to go, and which button");
    check(!m.update(f).moved_on, "told once");

    // The drive.
    f.driving = true;
    f.speed = 15;
    int calls = 0;
    float called_at[2]{}, last = 1e9F;
    bool shrinks = true, map = false, line = false;
    for (float x = 0; x <= 3590; x += 1.5F) {
        f.pickup = f.feet = {x, 55 - std::abs(x / 10 - 120) * .3F, 2};
        news = m.update(f);
        if (!news.phone.empty() && calls < 2) called_at[calls++] = x;
        else check(news.phone.empty(), "two calls, no more");
        shrinks &= m.left() <= last + .01F;
        last = m.left();
        line |= m.lesson(false).find("gold line") != std::string::npos;
        map |= m.lesson(false).find("Press M") != std::string::npos;
    }
    check(m.step() == Step::Driving && shrinks && last < 20, "the road gets shorter all the way");
    check(calls == 2 && called_at[0] > 500 && called_at[1] > 1100 && called_at[1] < 1250, "the skipper rings out of town, and at the top");
    check(line && map, "the little map, then the big one");
    check(m.ahead().size() < 8 && m.objective(true).find("Vilaĝa Vendejo") != std::string::npos, "pull up at the shop");
    check(m.objective(true) != m.objective(false), "on foot, it says to bring the pickup");
    check(m.step() == Step::Driving, "still at the wheel: not there yet");
    f.driving = false;
    f.speed = 0;
    m.update(f);
    check(m.step() == Step::There && m.pay() == 600, "out, and there, with all six");
    const auto beside = [&](float metres) { return Vector3{f.shop.x + metres, f.shop.y, f.shop.z}; };
    // (Two pickups like the player's are parked before the shop: past them USE is the shopkeeper's, not a theft.)
    check(m.by_shop(beside(9.4F), f.shop) && !m.by_shop(beside(12), f.shop), "handed over from behind the parked pickups");
    const auto words = m.handing_over();
    check(words.size() == 4 && std::string(words[0].speaker) == LongRoad::keeper && words[1].text.find("Six boxes") != std::string::npos, "the shopkeeper counts");
    m.hand_over();
    check(m.finished() && !m.on() && m.update(f).moved_on, "handed over");
    check(!m.by_shop(f.shop, f.shop), "and not twice");
    m.thanked();
    check(m.step() == Step::Done, "and the skipper has said so");
    m.accept();
    check(m.step() == Step::Done, "once is once");

    // The map opened: no need to be told.
    LongRoad seen;
    seen.accept();
    seen.set_road(road());
    LongRoad::Frame g;
    g.dt = .1F;
    g.shop = f.shop;
    g.driving = g.map_open = true;
    g.speed = 15;
    for (int i = 0; i < 400; ++i) { seen.update(g); check(seen.lesson(false).find("Press M") == std::string::npos, "knows the map already"); }

    // Carried on past the top: no calls about what is behind.
    LongRoad later;
    later.restore(2, 6);
    auto rest = road();
    rest.erase(rest.begin(), rest.begin() + 150);   // (the game finds the road from where the pickup is)
    later.set_road(rest);
    LongRoad::Frame h;
    h.dt = .1F;
    h.shop = f.shop;
    h.driving = true;
    bool quiet = true;
    for (float x = 1500; x < 3590; x += 10) { h.pickup = {x, 50, 0}; const auto n = later.update(h); quiet &= n.phone.empty(); }
    check(quiet, "nothing rings past the top");

    // The road found again just short of the top (a reload, a detour): the call still comes there.
    LongRoad resumed;
    resumed.restore(2, 6);
    auto on = road();
    on.erase(on.begin(), on.begin() + 110);
    resumed.set_road(on);
    int rang = 0;
    for (float x = 1100; x < 1400; x += 1.5F) { h.pickup = {x, 52, 0}; rang += !resumed.update(h).phone.empty(); }
    check(rang == 1, "and at the top it still rings");

    // Knocks. (A pickup already dented costs nothing.)
    LongRoad rough;
    rough.accept();
    g.health = 60;
    check(!rough.update(g).box_lost && rough.boxes() == 6, "old dents are old");
    g.health = 56;
    check(!rough.update(g).box_lost, "a scrape");
    g.health = 50;
    check(rough.update(g).box_lost && rough.boxes() == 5, "that one cost a box");
    g.health = 100;
    rough.update(g);
    check(rough.boxes() == 5, "mending the pickup doesn't mend the fish");
    g.health = 1;
    rough.update(g);
    check(rough.boxes() == 1 && rough.pay() == 100, "but the last box always gets there");

    // Off the line, it says so; back on it, not.
    LongRoad lost;
    lost.accept();
    lost.set_road(road());
    g.health = 100;
    g.pickup = {40, 0, 200};
    lost.update(g);
    check(lost.off_road(), "astray");
    g.pickup = {60, 0, 3};
    lost.update(g);
    check(!lost.off_road(), "and back");

    // The pickup in the sea: asked again, in other words, with six fresh boxes.
    const auto first = lost.asking().front().text;
    g.sound = false;
    news = lost.update(g);
    check(news.lost && lost.step() == Step::Open && lost.asking().front().text != first, "lost: the skipper has more");
    lost.accept();
    check(lost.boxes() == 6 && lost.step() == Step::Pickup, "again");

    // Saved with the slot; an old slot is one that hasn't been asked.
    CampaignState state, back;
    state.stage = Stage::Free;
    check(parse(serialise(state), back) && back.road == 0 && back.road_boxes == 6, "not asked yet");
    state.road = static_cast<int>(Step::Driving);
    state.road_boxes = 4;
    check(parse(serialise(state), back) && back.road == 2 && back.road_boxes == 4, "saved on the road");
    LongRoad again;
    again.restore(back.road, back.road_boxes);
    check(again.step() == Step::Driving && again.boxes() == 4 && again.pay() == 400, "and carried on");
    again.restore(99, -5);
    check(again.step() == Step::Done && again.boxes() == 1, "nonsense is made sense of");

    // The story's side: a favour asked, taken at its last line or not at all.
    Story story;
    story.start(Stage::Free);
    story.set_player("Klara");
    story.set_guest(false, true);
    check(story.tell(m.asking(), Who::Skipper, true) && story.saying() && story.speaking() == Who::Skipper && !story.asked(), "asking");
    while (!story.asked()) story.talk();
    check(!story.room_offered() && !story.take_told(), "the last line waits for a yes");
    story.hush();
    check(!story.talking() && !story.take_told(), "walked off: no");
    story.tell(m.asking(), Who::Skipper, true);
    for (std::size_t i = 0; i < m.asking().size(); ++i) story.talk();
    check(!story.talking() && story.take_told() && !story.take_told(), "yes, once");
    story.tell(words, Who::Shopkeeper);
    bool named = false;
    while (story.saying()) { check(!story.asked(), "nothing asked"); named |= story.line()->text.find("Klara") != std::string::npos; story.talk(); }
    check(named && story.take_told(), "the shopkeeper, to the end");
    story.talk(Who::Skipper);
    story.talk(Who::Skipper);
    check(!story.take_told(), "small talk is not a favour");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "long road ok\n";
    return 0;
}
