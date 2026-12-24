#pragma once
#include "outland/game/career/Career.hpp"
#include <iosfwd>

namespace outland::game::career::payroll {
bool available(const CareerState&, const CareerFrame&);
Job begin(const CareerState&, const CareerFrame&);
enum class Result { Waiting, Advanced, Completed, Unavailable };
Result advance(const CareerState&, Job&, const CareerFrame&);
std::string settle(CareerState&, const Job&, bool success);
void save(std::ostream&, const CareerState&);
bool load(std::istream&, CareerState&);
}
