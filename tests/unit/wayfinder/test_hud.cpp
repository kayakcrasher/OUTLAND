#include "outland/game/wayfinder/Hud.hpp"
#include <cassert>
#include <cmath>
using namespace outland::game;
int main() {
    using namespace wayfinder;
    Rectangle r{20,30,160,100};
    const auto east=project({1,0,3},{51,9,3},r,320);
    assert(east.x==125 && east.y==80);
    assert(project({},{0,0,-20},r,320).y==70);
    Vector2 a{-100,80},b{300,80};
    assert(clip(a,b,r) && std::abs(a.x-20)<.01F && std::abs(b.x-180)<.01F);
    a={60,200};b={60,-100};
    assert(clip(a,b,r) && a.y==130 && b.y==30);
    a={-1,0};b={-1,140};assert(!clip(a,b,r));
    Marks m;
    assert(!target({},m));
    m.push_back({{0,0,1},hud::Glyph::Shop,WHITE,"Store",false});
    assert(!target({},m));
    m.push_back({{40,0,0},hud::Glyph::Objective,WHITE,"A",true});
    m.push_back({{0,0,20},hud::Glyph::Objective,WHITE,"B",true});
    assert(target({},m)==&m[2]);
    m.push_back({{0,0,400},hud::Glyph::Waypoint,WHITE,"Pin",true});
    assert(target({},m)==&m[3]);
    for(const auto dim:{Vector2{640,360},Vector2{1050,590},Vector2{1920,1080}}) {
        const auto d=dashboard(dim.x,dim.y);
        assert(d.y>dim.y*.6F && d.y+d.height<=dim.y);
        assert(d.x>dim.x*.26F && d.x+d.width<dim.x*.44F);
    }
}
