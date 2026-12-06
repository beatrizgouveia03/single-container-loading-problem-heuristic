#pragma once

#include <vector>

#include "geometry.hpp"
#include "instance.hpp"

struct Placement {
    int type = 0;
    Vec3 pos{};
    Vec3 size{};
};

// One constructive decision: which box type, in which orientation.
struct Step {
    int type = 0;
    int orientation = 0;
};

struct Solution {
    std::vector<Placement> placements;
    std::vector<Step> steps;
    long long usedVolume = 0;

    double utilization(const Instance& inst) const {
        return 100.0 * static_cast<double>(usedVolume) / static_cast<double>(inst.containerVolume());
    }
};
