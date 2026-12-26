#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/sky/DayNight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
using namespace outland::world;
namespace {
void check(bool condition,const std::string& message) {
    if(!condition) {std::cerr<<"FAIL: "<<message<<'\n';std::exit(1);}
}
int diff(Color a,Color b) {return std::max({std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)});}
}
int main() {
    const auto noon=sky::sky_at(12),midnight=sky::sky_at(0);
    check(noon.ambient.r==255 && noon.ambient.g==255 && noon.ambient.b==255,"noon is unlit by the multiply");
    check(noon.daylight==1 && noon.lamps==0 && noon.stars==0,"noon: full day, lamps off, no stars");
    check(noon.sun.y>.9F && noon.moon.y<0,"sun overhead at noon");
    check(midnight.daylight==0 && midnight.lamps==1 && midnight.stars==1,"midnight: dark, lamps on, stars out");
    check(midnight.sun.y<0 && midnight.moon.y>.5F,"moon up at midnight");
    check(midnight.ambient.r<80 && midnight.ambient.b>midnight.ambient.r,"nights are dark and blue");
    check(sky::sky_at(7.5F).lamps==0 && sky::sky_at(20.5F).lamps>.9F,"lamps off in the morning, on at night");
    check(sky::sky_at(5.0F).sun.y<0 && sky::sky_at(7.0F).sun.y>0 && sky::sky_at(19.0F).sun.y<0,"sunrise around 6, sunset around 18-19");
    // Warm light at the ends of the day.
    const auto dusk=sky::sky_at(18.8F);
    check(dusk.horizon.r>dusk.horizon.b+60,"sunset horizon is warm");
    // Smooth: minute to minute nothing jumps.
    for(int minute=0;minute<24*60;++minute) {
        const auto a=sky::sky_at(minute/60.0F),b=sky::sky_at((minute+1)/60.0F);
        check(diff(a.ambient,b.ambient)<=6 && diff(a.zenith,b.zenith)<=6 && diff(a.horizon,b.horizon)<=8,"smooth colours at minute "+std::to_string(minute));
        check(std::abs(a.daylight-b.daylight)<=.02F && std::abs(a.lamps-b.lamps)<=.05F,"smooth daylight at minute "+std::to_string(minute));
    }
    for(float h=4.5F;h<8;h+=.25F) check(sky::sky_at(h+.25F).daylight>=sky::sky_at(h).daylight,"dawn brightens");
    for(float h=17;h<21;h+=.25F) check(sky::sky_at(h+.25F).daylight<=sky::sky_at(h).daylight,"dusk darkens");
    // Hours wrap; nonsense is noon.
    check(diff(sky::sky_at(25).ambient,sky::sky_at(1).ambient)==0 && diff(sky::sky_at(-1).zenith,sky::sky_at(23).zenith)==0,"hours wrap");
    check(sky::sky_at(NAN).daylight==1,"NaN hour is noon");
    // The sky drawn before the multiply shows as wanted after it.
    for(const float h:{0.0F,5.5F,12.0F,19.5F,22.0F}) {
        const auto s=sky::sky_at(h);
        const auto pre=sky::before_multiply(s.zenith,s.ambient);
        const Color shown{static_cast<unsigned char>(pre.r*s.ambient.r/255),static_cast<unsigned char>(pre.g*s.ambient.g/255),static_cast<unsigned char>(pre.b*s.ambient.b/255),255};
        check(diff(shown,s.zenith)<=3,"pre-multiplied sky at "+std::to_string(h));
    }
    // Lights in the published world: downtown's street lights and the trailer park's fire pit.
    VerdaRegion region(true);
    check(outland::creator::CreatorMapIO::load(region,std::string(OUTLAND_SOURCE_DIR)+"/maps/verda_world.map"),"load world map");
    const auto lights=sky::collect_lights(region);
    int lamps=0,fires=0;
    for(const auto& light:lights) {
        if(light.kind==sky::LightKind::StreetLamp) {
            ++lamps;
            check(light.bulb.y>light.ground.y+5.5F && light.radius>5,"lamp heads are up on the pole");
            check(std::hypot(light.bulb.x-light.ground.x,light.bulb.z-light.ground.z)<2,"pool under the lamp head");
        } else ++fires;
    }
    std::cout<<lamps<<" street lamps, "<<fires<<" fires\n";
    check(lamps>=80 && fires>=1,"street lamps and the park fire are lights");
    // The headlights' pool lies just over the road: on the flat, up a hill, down one, over a crest and
    // into a dip (BUG-060: level, it was under any road that rose).
    for(const auto& [name,road]:std::vector<std::pair<std::string,std::function<float(float)>>>{
            {"flat",[](float) {return 5.0F;}},{"up",[](float z) {return 5+z*.12F;}},{"down",[](float z) {return 5-z*.12F;}},
            {"steep",[](float z) {return 5+z*.3F;}},{"crest",[](float z) {return 5-z*z/160;}},{"dip",[](float z) {return 5+z*z/160;}},
            {"foot of a hill",[](float z) {return 5+std::max(0.0F,z-7)*.15F;}}}) {
        const auto pool=sky::headlight_pool({0,road(0),0},0,[&](Vector3 at,float) {return road(at.z);});
        check(pool.front().middle.z>.5F && pool.back().middle.z>18 && pool[4].bright==1 && pool[4].left.x<-4 && pool[4].right.x>4,"the pool reaches ahead: "+name);
        for(std::size_t i=0;i+1<pool.size();++i)
            for(float t=0;t<=1;t+=.1F) {
                const auto p=Vector3Lerp(pool[i].middle,pool[i+1].middle,t);
                const float over=p.y-road(p.z);
                check(over>.03F && over<.25F,"the headlights lie on the road, "+name+": "+std::to_string(over)+" at "+std::to_string(p.z));
            }
    }
    // Off a quay's edge it stays level; turned, it goes with the car; with no ground given, level.
    check(sky::headlight_pool({0,5,0},0,[](Vector3 at,float) {return at.z>8 ? -6.0F : 5.0F;}).back().middle.y>5,"not hung over a quay");
    const auto east=sky::headlight_pool({0,5,0},90,{});
    check(east[4].middle.x>9.9F && std::abs(east[4].middle.z)<.01F && std::abs(east[4].middle.y-5.12F)<.001F,"ahead of the car, level");
    std::cout<<"day/night tests passed\n";
}
