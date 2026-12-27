#include "outland/game/rescue/Scene.hpp"
#include "outland/engine/render/WorldShading.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/NativeTouch.hpp"
#include "outland/input/PointerEvents.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/fora_haveno/Light.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <array>
#include <cmath>

namespace outland::game::rescue {
namespace {
namespace town = world::fora_haveno;
constexpr float sea = world::layout::sea_level;
constexpr char hull[] = "assets/fora-haveno/city/towboat.glb";
Vector3 point(float x, float z, float height) { return town::at(x,z,sea+height); }
Color rgb(Color a,Color b,float t) { return ColorLerp(a,b,Clamp(t,0,1)); }
Color alpha(Color c,float a) { return Fade(c,Clamp(a,0,1)); }
float fract(float n) {return n-std::floor(n);}
void vertex(Vector3 p) { rlVertex3f(p.x,p.y,p.z); }
void patch(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color tint) {
    rlColor4ub(tint.r,tint.g,tint.b,tint.a);
    vertex(a);vertex(b);vertex(c);vertex(a);vertex(c);vertex(d);
}
void glow(Camera3D camera,Vector3 p,float strength,float size,int w,int h) {
    if (Vector3DotProduct(Vector3Subtract(p,camera.position),Vector3Subtract(camera.target,camera.position))<=0) return;
    Vector2 s=GetWorldToScreenEx(p,camera,w,h);
    for (int i=5;i>0;--i) DrawCircleV(s,i*size,alpha({255,199,112,255},strength*.056F));
    DrawCircleV(s,size*.55F,alpha({255,236,182,255},strength));
}
void waves(float t, float light) {
    const bool storm=t<aerial;
    const float scale=storm ? 1.F : .11F;
    const float step=storm ? 1.65F : 5.F;
    const float first=storm ? (t<cut ? -170.F : -235.F) : -335.F;
    constexpr int across=76;
    std::array<Vector3,across+1> before{};
    const Color deep=rgb({8,22,38,255},{38,111,135,255},light);
    const Color glint=rgb({88,125,144,255},{114,186,184,255},light);
    for(int j=0;j<=74;++j) {
        const float z=first+j*step;
        Vector3 last{},old{};
        for(int i=0;i<=across;++i) {
            const float x=(i-across/2)*step;
            const auto p=point(x,z,scale*swell(x,z,t));
            if(i>0 && j>0) {
                float slope=(p.y-old.y)/(step*scale);
                float crest=Clamp((p.y-sea)/scale,0,1);
                const float white=storm ? ease(.62F,.92F,crest) : 0;
                const Color lit=rgb(deep,glint,.16F+1.25F*slope+.21F*crest);
                patch(old,before[i],p,last,rgb(lit,{183,210,216,255},white*.84F));
            }
            old=before[i]; before[i]=p; last=p;
        }
    }
}

void boat(Model& model,float x,float z,float lift,float yaw,float pitch,float roll,Color tint) {
    rlPushMatrix();
    Vector3 at=point(x,z,lift);
    rlTranslatef(at.x,at.y,at.z);
    rlRotatef(town::yaw+yaw,0,1,0);
    rlRotatef(pitch,1,0,0);
    rlRotatef(roll,0,0,1);
    DrawModel(model,{},1,tint);
    rlPopMatrix();
}
void spray(float z,float t) {
    for(int s : {-1,1}) for(int i=0;i<52;++i) {
        const float phase=fract(i*.618F+t*.68F);
        const float x=4+s*(1.48F+phase*4+.52F*std::sin(i*9.F));
        const float u=z-4.6F+phase*19;
        auto p=point(x,u,swell(x,u,t)+.1F+.46F*std::sin(phase*PI));
        auto q=point(x+s*.23F,u+.65F,swell(x,u+.65F,t)+.26F);
        DrawCylinderEx(p,q,.075F,.013F,3,alpha({191,223,231,255},.87F*(1-phase)));
    }
}

void centre(Font f,const char* line,float y,float size,float spacing,Color c,int w) {
    DrawTextEx(f,line,{(w-MeasureTextEx(f,line,size,spacing).x)/2,y},size,spacing,c);
}
void caption(Font font,int w,int h,const std::string& text) {
    const float u=std::min(w/920.F,h/490.F),size=23*u;
    const float span=std::min(w*.89F,820*u);
    const float left=(w-span)/2;
    std::array<std::string,5> rows;
    int row=0;
    for(size_t at=0;at<text.size();) {
        const size_t end=text.find(' ',at);
        const std::string word=text.substr(at,end-at);
        auto test=rows[row].empty()?word:rows[row]+" "+word;
        if(row<4 && MeasureTextEx(font,test.c_str(),size,.5F*u).x>span) rows[++row]=word;
        else rows[row]=test;
        if(end==std::string::npos) break;
        at=end+1;
    }
    const float base=h-(row+1)*size*1.22F-50*u;
    DrawRectangleGradientV(0,int(base-90*u),w,int(h-base+90*u)+1,BLANK,{1,10,17,246});
    DrawTextEx(font,"ŜIPESTRO",{left,base-30*u},19*u,2*u,{255,212,132,255});
    for(int j=0;j<=row;++j) DrawTextEx(font,rows[j].c_str(),{left,base+j*size*1.22F},size,.5F*u,RAYWHITE);
    DrawTextEx(font,"USE   /   TAP   >",{w-left-150*u,h-40*u},17*u,u,{246,218,168,255});
}
}

void Scene::start(const world::VerdaRegion& region,Vector3 skipper,Vector3 ashore) {
    release();
    for(const auto& s:region.settlements()) if(s.id==town::id) {town_=&s;break;}
    if (!town_ || campaign::Story::waking_lines().size()<3) return;
    skipper_=skipper; ashore_=ashore;
    // Use the same height sampler and world-space assets as a visit in play.
    auto land=[](float x,float z) {
        auto p=town::at(x,z);
        p.y=world::terrain::TerrainHeight::sample(p.x,p.z);
        return p;
    };
    for(int z=-196;z<302;z+=6) for(int x=-320;x<320;x+=6) {
        auto a=land(x,z), b=land(x+6,z), c=land(x+6,z+6), d=land(x,z+6);
        if(std::max({a.y,b.y,c.y,d.y})<sea-2) continue;
        const float slope=std::max(std::abs(a.y-c.y),std::abs(b.y-d.y));
        ground_.push_back({a,b,c,d,rgb({106,133,79,255},{97,94,84,255},slope*.15F)});
    }
    for(const auto& road:town_->roads) {
        auto p=road.start,q=road.end;
        auto n=Vector3Scale(Vector3Normalize(Vector3{q.z-p.z,0,p.x-q.x}),road.width*.5F);
        const int sections=std::max(1,int(Vector3Distance(p,q)/4));
        for(int i=0;i<sections;++i) {
            auto a=Vector3Lerp(p,q,float(i)/sections),b=Vector3Lerp(p,q,float(i+1)/sections);
            for(auto* v:{&a,&b}) v->y=world::terrain::TerrainHeight::sample(v->x,v->z)+.11F;
            ground_.push_back({Vector3Add(a,n),Vector3Add(b,n),Vector3Subtract(b,n),Vector3Subtract(a,n),{75,80,85,255}});
        }
    }
    clock.begin();
    held_=true;
}

bool Scene::input() const {
    return IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)||IsKeyPressed(KEY_E)||
        input::gamepad::menu_accept()||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||
        !input::PointerEvents::presses().empty()||input::touch_count()>0;
}

void Scene::update(bool accept) {
    if(!IsWindowFocused()) return;
    clock.update(GetFrameTime(),accept && !held_);
    held_=accept;
    if(clock.step==Step::Choose) {
        release();
        clock.step=Step::Choose; // retain just the handoff until the player confirms
    }
}

void Scene::release() {
    if(target_.id) UnloadRenderTexture(target_);
    target_={};
    tug_=dinghy_=nullptr;
    keel_=-1.25F;
    std::vector<Placement>().swap(placements_);
    models_.reset();
    std::vector<Patch>().swap(ground_);
    town_=nullptr;
    clock={};
}

void Scene::load_models() {
    models_=std::make_unique<assets::ModelCache>(town_->assets.size()+2);
    tug_=models_->load(hull);
    dinghy_=models_->load("assets/verda/vehicles/runtime/boat_dinghy.glb");
    for(const auto& a:town_->assets) {
        if(a.model_path.empty() || !a.vehicle.definition.empty()) continue;
        if(a.model_path==hull) keel_=a.position.y-sea;
        if(auto* model=models_->load(a.model_path))
            placements_.push_back({model,a.position,a.rotation_y});
    }
}

void Scene::world_pass(float t,int w,int h,characters::CharacterRenderer& people) {
    const bool storm=t<aerial, awake=t>=wake;
    const float day=ease(10.6F,14.5F,t);
    const float flash=.26F*std::exp(-std::pow((t-2.32F)*7.F,2.F));
    const auto horizon=rgb({69,90,112,255},{252,223,167,255},day);
    ClearBackground(horizon);
    DrawRectangleGradientV(0,0,w,h,rgb({6,12,29,255},{72,157,203,255},day),horizon);
    if(storm) {
        for(int i=0;i<20;++i) {
            const float x=fract(.388F*i+.012F*t);
            DrawEllipse(int(x*w),int((.076F+std::sin(i*2.9F)*.062F)*h),w*.18F,h*.109F,
                        {8,17,34,50});
        }
    }
    Camera3D cam{{},{},{0,1,0},42,CAMERA_PERSPECTIVE};
    const float z=boat_z(t);
    const float daze=1-ease(wake,conversation,t);
    if(t<cut) {
        cam.position=point(-12,z-14,5.6F-.69F*t);
        cam.target=point(4,z,2.85F);
        cam.fovy=44;
    } else if(storm) {
        cam.position=point(-9+1.4F*(t-cut),-202,2.75F+.27F*std::sin(2*t));
        cam.target=point(.8F,-187+(z+187)*.24F,2.05F);
        cam.fovy=48;
    } else if(!awake) {
        const float progress=ease(aerial,wake,t);
        cam.position=point(-68+72*progress,-210+92*progress,89-24*progress);
        cam.target=point(0,12,5);
        cam.fovy=50;
    } else {
        auto dir=Vector3Normalize(Vector3Subtract(ashore_,skipper_));
        cam.position=Vector3Add(skipper_,Vector3Scale(dir,1.06F+.64F*daze));
        cam.position.y=skipper_.y+1.51F-.58F*daze+.009F*std::sin(t*2);
        cam.target=Vector3Add(skipper_,{.125F*daze*std::sin(t*3),1.64F+.1F*daze,0});
        cam.up=Vector3Normalize({.18F*daze*std::cos(t*3.2F),1,0});
        cam.fovy=38+11*daze;
    }
    const Color tint=rgb(storm ? Color{77,99,122,255} : Color{93,108,142,255},
                         {255,239,211,255},day+flash);
    BeginMode3D(cam);
    DrawPlane(point(0,-55,-.62F),{1500,1300},rgb({16,36,54,255},{42,110,139,255},day));
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for(const auto& g:ground_) patch(g.a,g.b,g.c,g.d,ColorTint(g.color,tint));
    if(!awake) waves(t,day);
    rlEnd();
    rlEnableBackfaceCulling();
    for(const auto& a:placements_) {
        if(storm && a.model==tug_) continue;
        if(awake && Vector3DistanceSqr(a.at,cam.position)>115*115) continue;
        DrawModelEx(*a.model,a.at,{0,1,0},a.yaw,{1,1,1},tint);
    }
    Vector3 lamp{};
    if(storm) {
        const float y=.62F*swell(4,z,t);
        const float pitch=std::atan2(.64F*(swell(4,z-4,t)-swell(4,z+4,t)),8.F);
        if(tug_)
            boat(*tug_,4,z,y+keel_,180,-pitch*RAD2DEG,4.6F*std::sin(2.1F*t),rgb(tint,WHITE,.28F));
        lamp=point(3.4F,z-2.89F,y+5.36F+pitch*2.8F);
        DrawSphere(lamp,.19F,{255,237,168,255});
        const auto end=point(-.8F+2.3F*std::sin(2*t),z-27,.3F);
        DrawCylinderEx(lamp,end,.13F,2.4F,12,{255,234,163,29});
        spray(z,t);
        if(t>=cut && dinghy_) {
            boat(*dinghy_,-.5F,-194,swell(-.5F,-194,t)-.49F,123,6+6*std::cos(3*t),24+7*std::sin(2*t),{180,149,120,255});
        }
    }
    if(awake) {
        const auto dir=Vector3Subtract(ashore_,skipper_);
        // Use the standing mesh here. The walking rig can displace the face in close-up.
        people.draw("character_03",skipper_,std::atan2(dir.x,dir.z)*RAD2DEG,1,nullptr);
    }
    if(!awake && day<1) {
        world::sky::SkyState sky;
        sky.lamps=1-day;
        town::draw_light(cam.position,sky,t);
    }
    EndMode3D();
    if(storm) {
        glow(cam,lamp,1,h*.014F,w,h);
        for(int i=0;i<320;++i) {
            float x=w*fract(i*.618F-t*.43F), y=h*fract(i*.41737F+t*(1.62F+.13F*(i%7)));
            DrawLineV({x,y},{x-h*.005F,y+h*.024F},Color{182,209,232,static_cast<unsigned char>(27+i%43)});
        }
        DrawRectangle(0,0,w,h,alpha({191,217,255,255},flash));
    }

}

void Scene::draw(int w,int h,Font font,characters::CharacterRenderer& people,const std::string& line) {
    if (!town_ || w<=0 || h<=0) return;
    if(!models_) load_models();
    const float t=clock.time;
    const float scale=std::min(1.F,1280.F/w);
    const int rw=std::max(2,int(w*scale)),rh=std::max(2,int(h*scale));
    if(!direct_ && (target_.texture.width!=rw || target_.texture.height!=rh)) {
        if(target_.id) UnloadRenderTexture(target_);
        target_=LoadRenderTexture(rw,rh);
        if(target_.id) {
            SetTextureFilter(target_.texture,TEXTURE_FILTER_BILINEAR);
            ::outland::engine::render::deepen_depth(target_);
        }
        // Some drivers refuse an offscreen buffer (it stays black): draw straight to the screen there.
        if(!target_.id || !rlFramebufferComplete(target_.id)) {
            if(target_.id) UnloadRenderTexture(target_);
            target_={};
            direct_=true;
        }
    }
    // The whole screen first: a phone wider than the picture keeps bars at the sides, and
    // whatever was in them before (static, on Android) shows unless they're cleared.
    ClearBackground(BLACK);
    if(target_.id) {
        BeginTextureMode(target_);
        world_pass(t,rw,rh,people);
        // The see-through clouds, lamp beam, glow and rain leave the picture's alpha below 1
        // where they fall, and the screen showed through it there. Make the picture solid.
        rlDrawRenderBatchActive();
        rlColorMask(false,false,false,true);
        DrawRectangle(0,0,rw,rh,WHITE);
        rlDrawRenderBatchActive();
        rlColorMask(true,true,true,true);
        EndTextureMode();
        const Rectangle src{0,0,float(rw),-float(rh)};
        const auto layer=[&](float x,float y,float a) {
            DrawTexturePro(target_.texture,src,{x,y,float(w),float(h)},{},0,alpha(WHITE,a));
        };
        layer(0,0,1);
        if(t>=wake && t<conversation) {
            const float q=1-ease(wake,conversation-.42F,t);
            layer(h*.033F*q,-h*.009F*q,.4F*q);
            layer(-h*.014F*q,h*.005F*q,.38F*q);
        }
    } else world_pass(t,w,h,people);
    const float band=h*.076F*(1-ease(16,conversation,t));
    DrawRectangle(0,0,w,int(band),BLACK);
    DrawRectangle(0,h-int(band),w,int(band),BLACK);
    if(t>=aerial && t<wake) {
        const float a=ease(9,10.1F,t)-ease(13.3F,14.45F,t);
        const float size=std::min(w*.117F,h*.183F);
        DrawRectangleGradientV(0,0,w,h/2,BLANK,alpha(BLACK,.55F*a));
        DrawRectangleGradientV(0,h/2,w,h-h/2,alpha(BLACK,.55F*a),BLANK);
        const float spacing=size*(.084F+.076F*ease(9,14,t));
        centre(font,"OUTLAND",h*.5F-size*.55F+3,size,spacing,alpha(BLACK,.65F*a),w);
        centre(font,"OUTLAND",h*.5F-size*.55F,size,spacing,alpha({255,245,218,255},a),w);
        centre(font,"FORA HAVENO",h*.5F+size*.62F,size*.21F,size*.064F,alpha({255,224,160,255},a),w);
    }
    if(clock.step==Step::Film) {
        DrawRectangle(0,0,w,h,alpha(BLACK,fade(t)));
        if(t>.85F && t<6.F) DrawTextEx(font,"SKIP  >",{w-.178F*h,h*.936F},.032F*h,1,alpha(RAYWHITE,.71F));
    } else caption(font,w,h,line);
}
}
