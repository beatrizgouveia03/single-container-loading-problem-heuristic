#pragma once

#include "instance.hpp"
#include "solution.hpp"

// Percentage of boxes that are not surrounded on at least three lateral sides
// (Bischoff & Ratcliff's "measurement 2"). Lower is better.
double measurement2(const Instance& inst, const Solution& sol);
