#include "outland/game/rescue/Scene.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cassert>
#include <cstdio>

using namespace outland;
using namespace game::rescue;
namespace campaign=game::campaign;

int main() {
    Sequence s;
    assert(!s.running());
    s.begin();
    s.update(10,true); // opening press plus a long load cannot skip
    assert(s.time<=.1F && s.step==Step::Film);
    for(int i=0;i<190;++i) s.update(.1F,false);
    assert(s.step==Step::Safe);
    assert(fade(0)==1 && fade(cut)==0 && fade(aerial)==1 && fade(wake)==1 && fade(conversation)==0);
    assert(boat_z(0)>boat_z(cut-.01F) && boat_z(cut)>boat_z(aerial));
    assert(boat_z(aerial)>-194 && boat_z(aerial)<-190);
    assert(swell(0,0,0)!=swell(0,0,1));
    s.begin();
    for(int i=0;i<6;++i) s.update(.1F,false);
    s.update(.02F,true);
    assert(s.step==Step::Safe && s.time==conversation);
    s.update(.02F,true);
    assert(s.step==Step::Safe);
    for(auto next:{Step::Name, Step::Choose}) {
        for(int i=0;i<4;++i) s.update(.1F,false);
        s.update(.02F,true);
        assert(s.step==next);
    }
    assert(!s.running());

    campaign::Story story;
    story.start(campaign::Stage::Arrival);
    story.set_player("Klara");
    resume({},story); // no film, e.g. a saved slot
    assert(!story.line() && story.stage()==campaign::Stage::Arrival);
    resume(s,story);
    assert(story.stage()==campaign::Stage::Waking && story.fade()==0);
    assert(story.line() && story.line()->text.starts_with("Klara."));
    resume(s,story);
    assert(story.line()->text.starts_with("Klara."));
    story.start(campaign::Stage::Free);
    resume(s,story);
    assert(story.stage()==campaign::Stage::Free && !story.line());

    world::terrain::TerrainHeight::set_coastal_layout(true);
    world::VerdaRegion region(true);
    Scene scene;
    scene.start(region,{},{});
    assert(!scene.clock.running());
    const auto town=world::fora_haveno::install(region);
    assert(town.models>0 && !town.missing);
    int hulls=0;
    for(const auto& place:region.settlements()) if(place.id=="fora_haveno")
        for(const auto& a:place.assets) hulls+=a.model_path=="assets/fora-haveno/city/towboat.glb";
    assert(hulls==1);
    scene.start(region,{},{});
    assert(scene.clock.running());
    scene.release();
    assert(scene.clock.step==Step::Ready);
    std::printf("Fora Haveno: %d models, %d towboat, no missing assets.\n",town.models,hulls);
}
