#pragma once

#include <optional>

#include "geometry.hpp"
#include "instance.hpp"

// A block of identical boxes: nx * ny * nz, plus an optional incomplete
// column of `partial` boxes placed next to it along the width.
struct Arrangement {
    int type = -1;
    int orientation = -1;
    Vec3 box{};
    int nx = 0, ny = 0, nz = 0;
    int partial = 0;
    int count = 0;
    double utilization = 0.0;
};

// newLayer: the block is one box deep and the number of columns is limited by flexWidth.
std::optional<Arrangement> makeArrangement(const Instance& inst, int type, int orientation,
                                           int available, const Space& space, bool newLayer,
                                           int flexWidth);
