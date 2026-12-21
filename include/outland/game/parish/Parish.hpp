#pragma once
#include "outland/game/culture/Faith.hpp"
#include "outland/game/culture/Signage.hpp"
namespace outland::game::parish {
using culture::Church;
Vector3 at(const Church&,float x,float y,float z);
culture::Sign plaque(const Church&);
Vector3 guest(const Church&,int index);
enum class Visit { None, Notice, Bible, Candle };
Visit nearby(const Church&,Vector3 player);
const char* prompt(Visit);
void interior(const Church&,bool lit);
}
