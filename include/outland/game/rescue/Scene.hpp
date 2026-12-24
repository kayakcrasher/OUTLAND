#pragma once
#include "outland/game/rescue/Sequence.hpp"
#include "outland/game/campaign/Campaign.hpp"
#include "outland/assets/ModelCache.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/characters/CharacterRenderer.hpp"
#include <memory>
#include <vector>
#include <string>

namespace outland::game::rescue {
// Resume with the first line that uses the newly chosen name.
inline void resume(const Sequence& sequence, campaign::Story& story) {
    if(sequence.step!=Step::Choose || story.stage()!=campaign::Stage::Arrival) return;
    story.talk(campaign::Who::Skipper); // open the conversation
    story.talk(campaign::Who::Skipper); // already heard how we got ashore
    story.talk(campaign::Who::Skipper); // already answered the question
}

class Scene {
public:
    ~Scene() { release(); }
    void start(const world::VerdaRegion&, Vector3 skipper, Vector3 ashore);
    void update(bool accept);
    void draw(int width, int height, Font font, characters::CharacterRenderer&, const std::string& line);
    void release();
    Sequence clock;
    bool input() const;
private:
    struct Patch { Vector3 a,b,c,d; Color color; };
    const world::Settlement* town_ = nullptr;
    Vector3 skipper_{}, ashore_{};
    std::vector<Patch> ground_;
    // This scene owns a fixed model set. Reserve room for every placement
    // plus both boats so no cached pointer can be evicted during the film.
    std::unique_ptr<assets::ModelCache> models_;
    struct Placement { Model* model; Vector3 at; float yaw; };
    std::vector<Placement> placements_;
    Model *tug_=nullptr, *dinghy_=nullptr;
    float keel_=-1.25F;
    void load_models();
    RenderTexture2D target_{};
    bool direct_ = false; // the driver has no offscreen buffers
    bool held_ = false;
    void world_pass(float t, int w, int h, characters::CharacterRenderer&);
};
}
