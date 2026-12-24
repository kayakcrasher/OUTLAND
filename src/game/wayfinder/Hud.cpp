#include "outland/game/wayfinder/Hud.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cmath>
#include "outland/ui/HudText.hpp"

namespace outland::game::wayfinder {
namespace {
constexpr Color dark{11,25,34,230},teal{108,241,198,255},grey{190,214,223,255},gold{255,188,87,255};
void centred(const char* value,float x,float y,int size,Color c) {
    DrawText(value,static_cast<int>(x-MeasureText(value,size)*.5F),static_cast<int>(y-size*.5F),size,c);
}
}
const hud::CompassMark* target(Vector3 from,const Marks& marks) {
    const hud::CompassMark* best=nullptr;
    float nearest=0;
    for(const auto& m:marks) {
        if(m.glyph==hud::Glyph::Waypoint) return &m;
        if(!m.lead) continue;
        const float d=std::hypot(m.at.x-from.x,m.at.z-from.z);
        if(!best || d<nearest) {best=&m;nearest=d;}
    }
    return best;
}
Rectangle dashboard(int width,int height) {
    const float s=std::min({1.15F,width/960.F,height/510.F});
    return {width*.352F-77*s,height-162*s,154*s,149*s};
}
Vector2 project(Vector3 from,Vector3 point,Rectangle area,float metres) {
    const float k=area.width/metres;
    return {area.x+area.width*.5F+(point.x-from.x)*k,area.y+area.height*.5F+(point.z-from.z)*k};
}
// Clip the centreline before drawing. This also handles long roads whose
// endpoints both lie outside the viewport, without a GPU scissor flush.
bool clip(Vector2& a,Vector2& b,Rectangle area) {
    float lo=0,hi=1;
    const auto axis=[&](float start,float change,float minimum,float maximum) {
        if(std::abs(change)<1e-6F) return start>=minimum && start<=maximum;
        float x=(minimum-start)/change,y=(maximum-start)/change;
        if(x>y) std::swap(x,y);
        lo=std::max(lo,x);hi=std::min(hi,y);
        return hi>lo;
    };
    const float dx=b.x-a.x,dy=b.y-a.y;
    if(!axis(a.x,dx,area.x,area.x+area.width) || !axis(a.y,dy,area.y,area.y+area.height)) return false;
    b={a.x+dx*hi,a.y+dy*hi};a={a.x+dx*lo,a.y+dy*lo};
    return true;
}

void status(int width,float hp,float maximum,float boost,const char* clock) {
    const float x=width>=620 ? width*.5F-152 : width*.5F;
    const float fraction=std::clamp(hp/std::max(maximum,1.F),0.F,1.F);
    const Color colour=fraction>.5F ? teal : fraction>.25F ? gold : Color{255,95,87,255};
    DrawRectangleRounded({x-148,5,296,31},.45F,6,dark);
    DrawRectangleRec({x-135,18,12,4},colour);
    DrawRectangleRec({x-131,14,4,12},colour);
    centred(hp>0 ? TextFormat("%.0f",hp) : "DOWN",x-94,20,15,WHITE);
    DrawRectangleRec({x-66,16,108,8},Color{64,82,89,255});
    DrawRectangleRec({x-66,16,108*fraction,8},colour);
    if(boost>0 && hp>0) DrawRectangleRec({x-66,26,108*std::min(boost,1.F),3},gold);
    centred(clock,x+94,20,14,grey);
}

void navigation(int width,float heading,Vector3 from,const Marks& marks) {
    // One band above the weapon label and the BUILD / MAP / MENU row.
    const float room=296;
    const float x=width*.5F+152;
    if(width<620) return;
    const auto* goal=target(from,marks);
    DrawRectangleRounded({x-room*.5F,5,room,31},.45F,6,dark);
    centred(hud::point_name(heading),x-room*.5F+24,20,16,teal);
    if(!goal) {
        centred(TextFormat("%03d",static_cast<int>(std::lround(heading))%360),x-room*.5F+69,20,16,WHITE);
        // One nearby landmark per angular sector. Avoid piles of icons.
        const hud::CompassMark* bins[7]{};
        float distances[7]{};
        for(const auto& m:marks) {
            Vector3 delta{m.at.x-from.x,0,m.at.z-from.z};
            const float angle=hud::relative_bearing(heading,hud::bearing(delta));
            if(std::abs(angle)>70) continue;
            const int bin=std::min(6,static_cast<int>((angle+70)/20));
            const float dist=std::hypot(delta.x,delta.z);
            if(!bins[bin] || dist<distances[bin]) {bins[bin]=&m;distances[bin]=dist;}
        }
        for(int i=0;i<7;++i) if(const auto* m=bins[i])
            hud::draw_glyph(m->glyph,{x-33+27.F*i,20},7,m->colour);
        return;
    }
    const Vector3 d{goal->at.x-from.x,0,goal->at.z-from.z};
    const float distance=std::hypot(d.x,d.z);
    const float a=hud::relative_bearing(heading,hud::bearing(d))*DEG2RAD;
    const Vector2 p{x-room*.5F+60,20},f{std::sin(a),-std::cos(a)};
    const auto arrow=[&](float u,float v){return Vector2{p.x+u*f.x-v*f.y,p.y+u*f.y+v*f.x};};
    DrawTriangle(arrow(10,0),arrow(-7,-7),arrow(-7,7),goal->colour);
    const char* range=distance>=1000 ? TextFormat("%.1f km",distance/1000) : TextFormat("%.0f m",distance);
    const int tw=MeasureText(range,15);
    const float left=p.x+18,right=x+room*.5F-12;
    DrawText(range,static_cast<int>(right)-tw,13,15,WHITE);
    if(MeasureText(goal->label.c_str(),14)<right-left-tw-10)
        DrawText(goal->label.c_str(),static_cast<int>(left),13,14,goal->colour);
    else if(right-left-tw>26) hud::draw_glyph(goal->glyph,{left+8,20},7,goal->colour);
}

void drive(Rectangle panel,const hud::Speedometer& gauge,Vector3 car,float yaw,
           const world::VerdaRegion& region,const Marks& marks,std::span<const Vector3> road) {
    const float s=panel.width/154,x=panel.x,y=panel.y;
    const Rectangle area{x+6*s,y+6*s,142*s,95*s};
    const float span=std::clamp(300.F+std::abs(gauge.speed)*8,300.F,620.F);
    const auto map=[&](Vector3 p){return project(car,p,area,span);};
    const auto centre=map(car);
    DrawRectangleRounded(panel,.16F,6,dark);
    DrawRectangleRec(area,Color{36,63,70,245});
    for(const auto& town:region.settlements()) for(const auto& road:town.roads) {
        if(std::min(road.start.x,road.end.x)>car.x+span*.5F || std::max(road.start.x,road.end.x)<car.x-span*.5F ||
           std::min(road.start.z,road.end.z)>car.z+span*.5F || std::max(road.start.z,road.end.z)<car.z-span*.5F) continue;
        Vector2 a=map(road.start),b=map(road.end);
        if(!clip(a,b,area)) continue;
        const bool main=road.type==world::RoadType::Highway || world::one_way(road.type);
        const bool dirt=road.type==world::RoadType::Dirt || road.type==world::RoadType::Gravel;
        DrawLineEx(a,b,(main ? 4.F : dirt ? 1.6F : 2.8F)*s,main ? gold : dirt ? Color{147,139,111,255} : Color{139,166,172,255});
    }
    for(std::size_t i=0;i+1<road.size();++i) {
        Vector2 a=map(road[i]),b=map(road[i+1]);
        if(clip(a,b,area)) {DrawLineEx(a,b,4.2F*s,gold);DrawCircleV(b,2.1F*s,gold);}
    }
    const auto* goal=target(car,marks);
    for(const auto& mark:marks) {
        if(&mark==goal) continue;
        const auto p=map(mark.at);
        if(std::abs(p.x-centre.x)<62*s && std::abs(p.y-centre.y)<39*s)
            DrawCircleV(p,3*s,mark.colour);
    }
    if(goal) {
        auto p=map(goal->at);
        const float k=std::max({1.F,std::abs(p.x-centre.x)/(62*s),std::abs(p.y-centre.y)/(39*s)});
        p={centre.x+(p.x-centre.x)/k,centre.y+(p.y-centre.y)/k};
        DrawCircleV(p,8*s,dark);
        hud::draw_glyph(goal->glyph,p,6*s,goal->colour);
    }
    const float a=yaw*DEG2RAD;
    const auto tip=[&](float f,float r){return Vector2{centre.x+s*(f*std::sin(a)+r*std::cos(a)),centre.y+s*(f*std::cos(a)-r*std::sin(a))};};
    DrawCircleV(centre,11*s,dark);
    DrawTriangle(tip(10,0),tip(-6,7),tip(-6,-7),teal);
    DrawCircleV({x+18*s,y+18*s},9*s,dark);
    centred("N",x+18*s,y+18*s,static_cast<int>(13*s),WHITE);
    const int small=std::max(9,static_cast<int>(12*s));
    const char* gear=gauge.handbrake ? "P" : gauge.speed<-.3F ? "R" : gauge.speed>.3F ? "D" : "N";
    centred(gear,x+16*s,y+120*s,static_cast<int>(18*s),teal);
    centred(TextFormat("%.0f",std::abs(gauge.speed)*3.6F),x+53*s,y+119*s,static_cast<int>(25*s),WHITE);
    centred(gauge.boosting ? "BOOST" : "km/h",x+105*s,y+120*s,small,gauge.boosting ? teal : grey);
    const float fuel=std::clamp(gauge.fuel,0.F,1.F);
    centred("F",x+140*s,y+120*s,small,fuel<.2F ? RED : gold);
    DrawRectangleRec({x+9*s,y+136*s,136*s,5*s},Color{64,82,89,255});
    DrawRectangleRec({x+9*s,y+136*s,136*s*fuel,5*s},fuel<.2F ? RED : gold);
}
}
