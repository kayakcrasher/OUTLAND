#pragma once
#include "outland/game/waterfront/Rowing.hpp"
#include <raylib.h>
#include <string>
#include "outland/characters/CharacterRenderer.hpp"
namespace outland::game::waterfront {
std::string display_model(const std::string& source);
Vector3 mooring(const std::string& path, Vector3 at, float time);
void oars(float scale, Stroke phase);
void activity(Vector3 camera, float time, characters::CharacterRenderer& actors, const characters::AnimationController& idle);
}
