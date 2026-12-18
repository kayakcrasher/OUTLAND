#include "outland/assets/ModelCache.hpp"
#include "raylib_animation_frame.hpp"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {
int loads=0, unloads=0, animation_loads=0, animation_unloads=0, file_checks=0;
unsigned int next_texture=10;
std::vector<unsigned int> released;
}
extern "C" {
ModelAnimation* LoadModelAnimations(const char* path,int* count){
    ++animation_loads;if(std::strstr(path,"no_clips")){*count=0;return nullptr;}
    *count=1;return new ModelAnimation[1]{};
}
void UnloadModelAnimations(ModelAnimation* clips,int count){assert(count==1);++animation_unloads;delete[] clips;}
void UpdateModelAnimation(Model,ModelAnimation,outland::test::AnimationFrame){}
const char* GetApplicationDirectory() { return "/mock/"; }
bool FileExists(const char* path) { ++file_checks;return std::strstr(path,"missing")==nullptr; }
void TraceLog(int, const char*, ...) {}
unsigned int rlGetTextureIdDefault() { return 1; }
Model LoadModel(const char*) {
    ++loads;
    Model model{}; model.transform=MatrixIdentity();
    model.meshCount=1; model.meshes=new Mesh[1]{};
    model.materialCount=1; model.materials=new Material[1]{};
    model.materials[0].maps=new MaterialMap[MATERIAL_MAP_BRDF+1]{};
    const unsigned int id=next_texture++;
    model.materials[0].maps[MATERIAL_MAP_ALBEDO].texture.id=id;
    model.materials[0].maps[MATERIAL_MAP_NORMAL].texture.id=id; // Shared within model.
    model.materials[0].maps[MATERIAL_MAP_ROUGHNESS].texture.id=1; // raylib default must survive.
    return model;
}
BoundingBox GetModelBoundingBox(Model) { return {{2,-1,3},{4,5,7}}; }
void UnloadTexture(Texture2D texture) { released.push_back(texture.id); }
void UnloadModel(Model model) {
    ++unloads;
    for (int i=0; i<model.materialCount; ++i) delete[] model.materials[i].maps;
    delete[] model.materials; delete[] model.meshes;
}
}

int main() {
    {
        outland::assets::ModelCache cache(2);
        assert(!cache.load("") && !cache.load("missing.glb") && loads==0);
        Model* a=cache.load("a.glb");
        assert(a && cache.size()==1 && loads==1);
        assert(a->transform.m12==-3 && a->transform.m13==1 && a->transform.m14==-5);
        const int checks=file_checks;
        assert(cache.load("a.glb")==a && loads==1 && file_checks==checks);
        assert(cache.load("b.glb") && loads==2);
        assert(cache.load("a.glb")==a); // A is most recently used.
        assert(cache.load("c.glb") && cache.size()==2 && loads==3);
        assert(unloads==1 && released.size()==1 && released[0]==11); // B evicted, once.
        cache.clear();
        assert(cache.size()==0 && unloads==3 && released.size()==3);
        for (auto id : released) assert(id!=1);
    }
    assert(unloads==3); // Destruction after clear never unloads twice.
    {
        outland::assets::ModelCache cache(0); // Minimum usable capacity is one.
        assert(cache.load("d.glb")); assert(cache.load("e.glb"));
        assert(cache.size()==1 && unloads==4);
    }
    assert(unloads==5 && released.size()==5);
    {
        outland::assets::ModelCache cache(1);
        auto* a=cache.load("animated.glb");assert(animation_loads==0 && cache.animations(a).empty());
        assert(cache.load("animated.glb",{},true)==a && animation_loads==1 && cache.animations(a).size()==1);
        cache.mark_posed(a,true);assert(cache.posed(a));
        assert(cache.load("animated.glb",{},true)==a && animation_loads==1);
        auto* b=cache.load("no_clips.glb",{},true);assert(b && animation_loads==2 && animation_unloads==1 && cache.animations(b).empty() && !cache.posed(b));
        assert(cache.load("no_clips.glb",{},true)==b && animation_loads==2); // Failure remembered, no per-frame retry.
        assert(cache.load("other.glb",{},true) && animation_loads==3);
        cache.clear();assert(animation_unloads==2);
    }
    {
        outland::assets::ModelCache cache(2);
        cache.begin_frame(1);
        auto* a=cache.load("budget_a.glb");assert(a && !cache.deferred());
        const int before=loads;
        assert(!cache.load("budget_b.glb") && cache.deferred() && loads==before);
        assert(cache.load("budget_a.glb")==a && !cache.deferred() && loads==before);
        cache.begin_frame(1);
        assert(cache.load("budget_b.glb") && loads==before+1);
        cache.begin_frame(0);
        assert(cache.load("budget_a.glb")==a && !cache.deferred());
        assert(!cache.load("budget_c.glb") && cache.deferred());
    }
    {
        // More models on screen than the capacity: nothing drawn this frame or the last is thrown
        // out (the cache grows, to four times); once a model is off screen for a frame, it goes.
        outland::assets::ModelCache cache(2);
        cache.begin_frame(10);
        auto* a=cache.load("view_a.glb"); auto* b=cache.load("view_b.glb"); auto* c=cache.load("view_c.glb");
        assert(a && b && c && cache.size()==3);
        cache.begin_frame(10);
        assert(cache.load("view_a.glb")==a && cache.load("view_b.glb")==b && cache.load("view_c.glb")==c);
        cache.begin_frame(10);
        assert(cache.load("view_a.glb")==a && cache.size()==3);       // b and c were drawn last frame: kept
        cache.begin_frame(10);
        const int before=loads;
        assert(cache.load("view_a.glb")==a && cache.load("view_d.glb") && loads==before+1);
        assert(cache.size()==3);                                       // b (unseen two frames) made room
        cache.begin_frame(100);
        for (int k=0; k<12; ++k) assert(cache.load("many_"+std::to_string(k)+".glb"));
        assert(cache.size()==8);                                       // the ceiling: four times capacity
    }
    {
        // loaded() never loads; grant() lifts the frame's budget for the loads the world chooses.
        outland::assets::ModelCache cache(4);
        cache.begin_frame(0);
        const int before=loads;
        assert(!cache.loaded("pick_a.glb") && loads==before);
        assert(!cache.load("pick_a.glb") && cache.deferred());
        cache.grant(1);
        auto* a=cache.load("pick_a.glb");
        assert(a && loads==before+1 && cache.loaded("pick_a.glb")==a);
        assert(!cache.load("pick_b.glb") && cache.deferred());   // the grant was one load
    }
    std::cout << "[PASS] GPU cache hits, LRU eviction, texture ownership, ground pivots and cleanup\n";
}
