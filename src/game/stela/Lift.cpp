#include "outland/game/stela/Lift.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/NativeTouch.hpp"
#include "outland/input/PointerEvents.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::stela {
namespace {
constexpr float shutter = .38F;
constexpr Color ink{9,32,36,255}, brass{235,184,99,255}, jade{19,110,91,255}, ivory{255,240,200,255};
constexpr int columns = 6;
struct Layout {
    float scale, x, y;
    Layout(int w, int h) : scale(std::min({w/640.F,h/366.F,2.F})),
        x((w-600*scale)/2), y((h-338*scale)/2) {}
    Rectangle box(float u,float v,float w,float h) const {
        return {x+u*scale,y+v*scale,w*scale,h*scale};
    }
    Rectangle button(int i) const {
        return box(28+92*(i%columns),101+69*(i/columns),84,61);
    }
};
void label(const char* text, float x, float y, float size, Color color) {
    int s=std::max(1,static_cast<int>(size));
    DrawText(text,static_cast<int>(x)-MeasureText(text,s)/2,static_cast<int>(y)-s/2,s,color);
}
void star(float x,float y,float radius) {
    for(int i=0;i<10;++i) {
        auto point=[&](int k) {
            float a=k*PI/5, r=radius*(k%2 ? .45F : 1.F);
            return Vector2{x+std::sin(a)*r,y-std::cos(a)*r};
        };
        DrawTriangle({x,y},point(i+1),point(i),brass);
    }
}
}

int floor_at(const economy::Penthouse& tower, Vector3 feet) {
    if(!tower.found()) return -1;
    const auto p=tower.to_local(feet);
    if(p.z > -3.17F || std::hypot(p.x-.15F,p.z+4.55F)>1.5F) return -1;
    int i=static_cast<int>(std::round((p.y-.25F)/3.6F));
    return i>=0 && i<floors && std::abs(p.y-landing(i).y)<.75F ? i : -1;
}

bool Lift::open(const economy::Penthouse& tower, Vector3 feet) {
    if(active()) return false;
    origin_=floor_at(tower,feet);
    if(!active()) return false;
    focus_=origin_;
    return true;
}

void Lift::choose(int floor) {
    if(!active() || destination_>=0) return;
    if(floor<0 || floor>=floors || floor==origin_) { close(); return; }
    destination_=floor;
    duration_=2*shutter+.45F+.105F*std::abs(origin_-destination_);
}

int Lift::advance(float dt) {
    if(destination_<0) return -1;
    elapsed_+=std::clamp(dt,0.F,.1F);
    if(!arrived_ && elapsed_>=duration_*.5F) {
        arrived_=true;
        return destination_;
    }
    if(elapsed_>=duration_) close();
    return -1;
}

void Lift::input(int width, int height) {
    if(!active() || destination_>=0 || !IsWindowFocused()) return;
    namespace pad=outland::input::gamepad;
    const Layout panel(width,height);
    int hit=-1;
    auto tap=[&](Vector2 p) {
        for(int i=0;i<=floors;++i)
            if(CheckCollisionPointRec(p,panel.button(i))) hit=i;
    };
    std::unordered_set<int> current;
    const auto buffered=input::PointerEvents::presses();
    const int count=input::touch_count();
    for(int i=0;i<count;++i) {
        int id=input::touch_id(i);
        if(id>=0 && current.insert(id).second && !touches_.contains(id) && buffered.empty())
            tap(input::touch_position(i));
    }
    if(count==0 && buffered.empty() && touches_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        tap(GetMousePosition());
    touches_=std::move(current);
    if(warm_) { warm_=false; return; } // USE may still be down on the first frame.
    if(IsKeyPressed(KEY_ESCAPE) || pad::back_pressed()) { close(); return; }
    for(auto p:buffered) tap(p);
    const int dx=pad::menu_horizontal()+IsKeyPressed(KEY_RIGHT)-IsKeyPressed(KEY_LEFT);
    const int dy=pad::menu_vertical()+IsKeyPressed(KEY_DOWN)-IsKeyPressed(KEY_UP);
    focus_=(focus_+dx+columns*dy+floors+1)%(floors+1);
    if(hit>=0) choose(hit);
    else if(IsKeyPressed(KEY_ENTER) || pad::menu_accept()) choose(focus_);
}

void Lift::draw(int width,int height) const {
    if(!active()) return;
    Layout panel(width,height);
    float s=panel.scale, cx=width*.5F, cy=height*.5F;
    if(destination_>=0) {
        float cover=std::min({1.F,elapsed_/shutter,(duration_-elapsed_)/shutter});
        float edge=std::ceil(cx*cover);
        for(float x:{0.F,width-edge}) {
            DrawRectangleRec({x,0,edge,float(height)},ink);
            for(float f:{.07F,.11F,.89F,.93F})
                DrawRectangleRec({x+edge*f,0,2*s,float(height)},brass);
        }
        if(cover>=1) {
            float t=(elapsed_-shutter)/(duration_-2*shutter);
            int display=origin_+1+int(std::round((destination_-origin_)*t));
            // Keep the counter clear of the moving door pinstripes.
            DrawRectangleRec(panel.box(166,38,268,262),ink);
            DrawRectangleLinesEx(panel.box(166,38,268,262),2*s,brass);
            DrawRectangleLinesEx(panel.box(173,45,254,248),s,brass);
            star(cx,cy-78*s,22*s);
            label("STELA TURO",cx,cy-35*s,22*s,brass);
            label(TextFormat("%02d",display),cx,cy+25*s,78*s,ivory);
            label(destination_>origin_ ? "SUPREN" : "SUBEN",cx,cy+89*s,18*s,brass);
        }
        return;
    }
    DrawRectangle(0,0,width,height,Fade(BLACK,.61F));
    DrawRectangleRec(panel.box(0,0,600,338),ink);
    for(float a:{4.F,10.F})
        DrawRectangleLinesEx(panel.box(a,a,600-2*a,338-2*a),s,brass);
    for(int side:{-1,1}) {
        star(cx+side*148*s,panel.y+45*s,16*s);
        DrawRectangleRec(panel.box(side<0 ? 28 : 472,44,100,2),brass);
    }
    label("STELA TURO",cx,panel.y+45*s,30*s,ivory);
    label(TextFormat("LIFTO   /   %02d  /  17",origin_+1),cx,panel.y+77*s,17*s,brass);
    for(int i=0;i<=floors;++i) {
        auto b=panel.button(i);
        bool here=i==origin_;
        DrawRectangleRec(b,here ? brass : (i==focus_ ? jade : Color{18,62,64,255}));
        DrawRectangleLinesEx(b,i==focus_ ? 3*s : s,i==focus_ ? ivory : brass);
        auto color=here ? ink : ivory;
        float x=b.x+b.width*.5F,y=b.y+b.height*.5F;
        const char* subtitle=here ? "NUN" : i==0 ? "HALO" : i==16 ? "SUITO" : nullptr;
        if(i==floors) label("FERMI",x,y,17*s,brass);
        else label(TextFormat("%02d",i+1),x,y-(subtitle ? 9*s : 0),28*s,color);
        if(subtitle) label(subtitle,x,y+16*s,13*s,color);
    }
}
}
