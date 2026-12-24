#include "outland/game/streetscape/Street.hpp"
#include "outland/game/streetscape/Motion.hpp"
#include <rlgl.h>

namespace outland::game::streetscape {
namespace {
constexpr Color iron{37,50,52,255}, cream{242,220,172,255}, brass{207,147,66,255};
constexpr Color oak{162,92,49,255}, leaf{60,122,71,255}, fern{105,153,73,255};
void box(float x,float y,float z,float w,float h,float d,Color c) {
    DrawCube({x,y,z},w,h,d,c);
}
void tub(float x,float y,float z,float width,Color bloom) {
    box(x,y+.18F,z,width,.36F,.41F,{137,67,43,255});
    box(x,y+.35F,z,width+.05F,.08F,.45F,{185,94,62,255});
    for(int i=-1;i<=1;i++) {
        const float u=x+i*width*.29F;
        DrawSphereEx({u,y+.45F,z},width>.7F ? .21F : .145F,3,6,i ? leaf : fern);
        DrawSphereEx({u,y+(width>.7F ? .62F : .56F),z-.065F},.061F,3,5,bloom);
    }
}
void bench() {
    for(float x:{-.77F,.77F}) {
        box(x,.23F,bench_z,.075F,.46F,.46F,iron);
        box(x,.64F,bench_z+.22F,.065F,.55F,.065F,iron);
        box(x,.56F,bench_z-.12F,.048F,.24F,.048F,iron);
        box(x,.68F,bench_z+.04F,.08F,.05F,.38F,iron);
    }
    for(int n=0;n<4;n++) box(0,.45F,bench_z-.18F+n*.12F,1.72F,.065F,.104F,oak);
    for(int n=0;n<3;n++) box(0,.61F+n*.125F,bench_z+.19F,1.72F,.102F,.055F,oak);
    for(float x:{-1.19F,1.19F}) tub(x,0,bench_z,.51F,{255,181,56,255});
}
}
void decorate(std::string_view path,Vector3 at,float yaw,float height,Vector3 camera) {
    const auto area=district(path,at);
    if(area==District::None || height<6) return;
    const float distance=Vector3Distance(camera,at);
    if(distance>118) return;
    const int key=static_cast<int>(std::abs(at.x)*3+std::abs(at.z)*7)%5;
    const bool wide=path.find("18m")!=path.npos;
    const bool north=area==District::North;
    const bool awning=!wide || path.find("dark_18m")!=path.npos;
    const float wall=north ? -8.57F : awning ? -9.2F : -9.775F;
    const float half=north ? 8 : wide ? 9 : 6;
    constexpr Color west[]={{27,93,76,255},{161,54,38,255},{42,82,71,255},{121,49,48,255},{179,98,32,255}};
    constexpr Color east[]={{37,87,125,255},{29,105,127,255},{64,86,119,255},{28,112,117,255},{31,68,101,255}};
    const Color accent=area==District::West ? west[key] : east[key];
    rlPushMatrix();
    rlTranslatef(at.x,at.y,at.z);
    rlRotatef(yaw,0,1,0);
    if(seating(path,at,yaw)) {
        rlPushMatrix();rlTranslatef(bench_x,0,0);bench();rlPopMatrix();
    }
    if(north) {
        // Leave murals intact. Dress only the projecting fire escape rail.
        for(int level=0;level<(path.find("_shop")!=path.npos ? 0 : 2);level++) {
            const float u=3.1F+key*.56F;
            if(distance<65) tub(u,3.4F+level*3.4F,-9.25F,1.15F,level ? cream : brass);
        }
        rlPopMatrix();
        return;
    }
    // Stepped parapets echo the floor caps, well above existing signage.
    const float rim=height-.08F;
    const float crown=half*(key%2 ? .38F : .6F);
    box(0,rim+.19F,wall,2*crown,.47F,.42F,accent);
    box(0,rim+.46F,wall,2*crown+.14F,.10F,.54F,cream);
    if(key%2) {
        box(0,rim+.57F,wall,crown,.31F,.38F,accent);
        box(0,rim+.75F,wall,crown+.12F,.08F,.48F,brass);
    }
    for(float x:{-half+.32F,half-.32F}) {
        box(x,rim+.12F,wall,.38F,.34F,.4F,accent);
        box(x,rim+.32F,wall,.5F,.08F,.52F,cream);
    }
    if(distance<75) {
        // The 12 m fronts and dark 18 m model already have a flat canopy.
        // Trim only the lip. Do not place a second sign on an existing shop.
        const float span=half-1.F;
        const float front=wall-(awning ? 1.64F : 1.14F);
        if(!awning) box(0,3.02F,wall-.54F,span*2,.12F,1.16F,accent);
        box(0,2.95F,front,span*2,.24F,.09F,accent);
        box(0,2.81F,front,span*2+.02F,.05F,.11F,brass);
        if(distance<45) {
            const int stripes=wide ? 13 : 9;
            for(int i=0;i<stripes;i++)
                box(span*((2*i+1.F)/stripes-1),2.95F,front-.063F,.26F,.235F,.045F,cream);
        }
        for(float x:{-span+.28F,span-.28F}) {
            box(x,2.76F,wall-.2F,.10F,.44F,.4F,iron);
            box(x,2.52F,wall-.32F,.22F,.32F,.21F,{255,198,102,255});
            box(x,2.33F,wall-.32F,.24F,.06F,.24F,iron);
        }
    }
    rlPopMatrix();
}
void parcel(Vector3 centre,Vector3 aim,bool pizza) {
    rlPushMatrix();
    rlTranslatef(centre.x,centre.y,centre.z);
    rlRotatef(std::atan2(aim.x,aim.z)*RAD2DEG,0,1,0);
    if(pizza) {
        box(0,0,0,.39F,.07F,.39F,cream);
        box(0,.025F,0,.4F,.026F,.4F,{178,48,33,255});
        box(0,.041F,0,.31F,.009F,.31F,cream);
        DrawCylinder({0,.046F,0},.115F,.115F,.008F,12,{196,62,35,255});
        for(int i=-1;i<=1;++i) box(i*.05F,.055F,0,.023F,.006F,.12F,cream);
    } else {
        box(0,.036F,0,.39F,.17F,.30F,{171,124,78,255});
        box(0,.038F,0,.045F,.18F,.31F,cream);
        box(-.095F,.127F,0,.115F,.008F,.09F,{237,226,186,255});
    }
    rlPopMatrix();
}
}
