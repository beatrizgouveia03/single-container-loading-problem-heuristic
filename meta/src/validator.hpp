#pragma once

#include <string>

#include "instance.hpp"
#include "solution.hpp"

// Checks bounds, quantities, orientations, overlaps and full bottom support.
bool validate(const Instance& inst, const Solution& sol, std::string& error);
