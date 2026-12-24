#include "outland/game/parish/Parish.hpp"
#include <rlgl.h>
#include <cmath>

namespace outland::game::parish {
static bool chapel(const Church& c) {return c.denomination==culture::Denomination::Baptist;}
// World assets are ground-centred. The portico extends the GLB bounds
// to [-11.2,9.35] and [-10.6,8.3] along the local front/back axis.
static float shift(const Church& c) {return chapel(c)?.925F:1.15F;}
Vector3 at(const Church& c,float x,float y,float z) {
    const float a=c.yaw*DEG2RAD;
    z+=shift(c);
    return {c.centre.x+x*std::cos(a)+z*std::sin(a),c.centre.y+y,c.centre.z-x*std::sin(a)+z*std::cos(a)};
}
culture::Sign plaque(const Church& c) {
    culture::Sign s;
    const bool b=chapel(c);
    s.position=b?at(c,3.35F,1.85F,-9.09F):at(c,3,1.85F,-8.09F);
    s.yaw=c.yaw+180;
    s.max_width=b?2.48F:1.76F;
    s.board=b?Color{19,68,53,255}:Color{23,39,78,255};
    s.ink=b?Color{255,246,214,255}:Color{255,215,128,255};
    s.front={{"PREĜEJO",.23F},{culture::denomination_name(c.denomination),.19F},{std::string("Sankta ")+c.saint,.15F}};
    return s;
}
Vector3 guest(const Church& c,int i) {
    // Two banks beside the portico. Keep the central path and the street clear.
    const int columns=chapel(c)?3:4;
    const int slot=i/2;
    return at(c,(i%2?1:-1)*(2.28F+(slot%columns)*(chapel(c)?1.05F:1.22F)),
              0,-(chapel(c)?9.6F:8.6F)-1.12F*(slot/columns));
}
Visit nearby(const Church& c,Vector3 p) {
    if(std::abs(p.y-c.centre.y-1.2F)>1.4F) return Visit::None;
    auto near=[&](Vector3 q,float r){return std::hypot(p.x-q.x,p.z-q.z)<r;};
    const float a=c.yaw*DEG2RAD;
    const float z=(p.x-c.centre.x)*std::sin(a)+(p.z-c.centre.z)*std::cos(a);
    if(z-shift(c)<-(chapel(c)?9.F:8.F) && near(plaque(c).position,2.45F)) return Visit::Notice;
    if(chapel(c)) return near(at(c,0,0,5.2F),2.25F)?Visit::Bible:Visit::None;
    return near(at(c,-2.5F,0,-3),1.9F)?Visit::Candle:Visit::None;
}
const char* prompt(Visit v) {
    if(v==Visit::Bible) return "Read the pulpit Bible";
    if(v==Visit::Candle) return "Light a candle";
    return "Read the church notice";
}
void interior(const Church& c,bool lit) {
    rlPushMatrix();
    auto origin=at(c,0,0,0);
    rlTranslatef(origin.x,origin.y,origin.z);
    rlRotatef(c.yaw,0,1,0);
    const Color gold{215,170,78,255},cream{255,238,192,255},wine{117,29,42,255};
    const bool b=chapel(c);
    const float floor=b?.21F:.26F;
    DrawCube({0,floor,-2},1.55F,.01F,10,b?Color{24,79,60,255}:wine);
    for(float side:{-1.F,1.F}) DrawCube({side*.70F,floor+.009F,-2},.04F,.005F,10,gold);
    if(b) {
        DrawCube({0,1.57F,5.2F},.78F,.04F,.48F,wine);
        for(float side:{-1.F,1.F}) {
            DrawCube({side*.18F,1.61F,5.2F},.34F,.05F,.43F,cream);
            for(int i=0;i<8;++i) DrawCube({side*.18F,1.638F,5.05F+i*.04F},.25F,.003F,.008F,DARKBROWN);
        }
    } else {
        // Carved frames and haloed figures within the six existing icon panels.
        for(float x:{-4.95F,-3.15F,-1.75F,2.05F,3.45F,5.25F}) {
            for(float side:{-1.F,1.F}) {
                DrawCube({x+side*.45F,2.1F,5.33F},.065F,1.48F,.08F,DARKBROWN);
                DrawCube({x,2.1F+side*.7F,5.33F},.96F,.07F,.08F,DARKBROWN);
            }
            DrawCylinderEx({x,2.39F,5.36F},{x,2.39F,5.31F},.26F,.26F,20,gold);
            DrawSphereEx({x,2.36F,5.29F},.155F,8,12,Color{173,109,62,255});
            DrawCylinder({x,1.45F,5.33F},.18F,.34F,.76F,12,Color{34,63,98,255});
        }
        for(auto base:{Vector3{-2.5F,1.2F,-3},Vector3{2.5F,1.2F,-3},Vector3{0,1.2F,1}})
            for(int i=-2;i<=2;++i) {
                const float h=.26F-.04F*std::abs(i);
                Vector3 p{base.x+i*.12F,base.y,base.z};
                DrawCylinder(p,.03F,.035F,h,8,cream);
                if(base.x>=0 || lit) DrawCylinder({p.x,p.y+h,p.z},0,.045F,.11F,8,ORANGE);
            }
    }
    rlPopMatrix();
}
}
