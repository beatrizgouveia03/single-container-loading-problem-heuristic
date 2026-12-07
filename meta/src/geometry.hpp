#pragma once

#include <array>

using Vec3 = std::array<int, 3>;

struct Space {
    Vec3 pos{};
    Vec3 size{};

    long long volume() const {
        return static_cast<long long>(size[0]) * size[1] * size[2];
    }
};
