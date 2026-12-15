#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/AnimationController.hpp"
#include "outland/characters/AnimationAssetCatalog.hpp"
#include <algorithm>
#include <raymath.h>
#include <cmath>
#include "outland/characters/SkeletalGait.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace outland::characters;
int main() {
    SetTraceLogLevel(LOG_WARNING);
    CharacterRegistry registry;std::string error;
    assert(registry.load(std::string(OUTLAND_SOURCE_DIR)+"/assets/verda/characters/character_manifest.tsv",error));
    int clips_seen=0,bodies=0,mapped_body=0;
    for(const auto& asset:registry.assets()) {
        auto info=std::find_if(animation_asset_catalog.begin(),animation_asset_catalog.end(),[&](const auto& entry){return entry.id==asset.id;});
        assert(info!=animation_asset_catalog.end());
        int count=0;auto* clips=LoadModelAnimations((std::filesystem::path(OUTLAND_SOURCE_DIR)/asset.model_path).c_str(),&count);
        assert(count==info->clips);int mapped=0;
        for(int i=0;i<count;++i) {
            assert(clips && clips[i].boneCount==info->joints && clips[i].keyframeCount>=2);
            for(int frame=0;frame<clips[i].keyframeCount;++frame) assert(clips[i].keyframePoses[frame]);
            if(AnimationController::classify(clips[i].name)!=AnimationAction::None) ++mapped;
            Model rig{};rig.skeleton.boneCount=clips[i].boneCount;auto source=audited_bones(info->topology);assert(source.size()==static_cast<std::size_t>(clips[i].boneCount));std::vector<BoneInfo> bones(source.begin(),source.end());rig.skeleton.bones=bones.data();rig.skeleton.bindPose=clips[i].keyframePoses[0];
            assert(AnimationController::compatible(rig,clips[i]));
            if(asset.pool!=CharacterPool::Arms) {
                rig.transform=asset.z_up ? MatrixRotateX(-PI*.5F):MatrixIdentity();SkeletalGait gait;
                assert(gait.sample(rig,AnimationAction::Walk,.25,-1,asset.facing_degrees));
                for(const auto& pose:gait.pose())assert(std::isfinite(pose.translation.x) && std::isfinite(pose.rotation.w));
            }
        }
        assert(mapped==info->mapped_clips);
        if(asset.pool!=CharacterPool::Arms) {++bodies;mapped_body+=mapped;}
        clips_seen+=count;
        if(clips) UnloadModelAnimations(clips,count);
    }
    assert(bodies==89 && clips_seen==115 && mapped_body==0);   // (7 Verdan bodies, each with its base body's clip)
    std::cout<<"[PASS] Real raylib CPU decoder audited all 91 production GLBs and 115 clips without a window\n";
}
