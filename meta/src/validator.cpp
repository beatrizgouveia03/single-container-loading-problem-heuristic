#include "validator.hpp"

#include <algorithm>

namespace {

int overlap(int aStart, int aSize, int bStart, int bSize) {
    return std::min(aStart + aSize, bStart + bSize) - std::max(aStart, bStart);
}

}  // namespace

bool validate(const Instance& inst, const Solution& sol, std::string& error) {
    std::vector<int> used(inst.types.size(), 0);
    const auto& boxes = sol.placements;

    for (size_t i = 0; i < boxes.size(); ++i) {
        const Placement& a = boxes[i];
        const auto& orients = inst.types[a.type].orientations;
        if (std::find(orients.begin(), orients.end(), a.size) == orients.end()) {
            error = "box " + std::to_string(i) + " has an invalid orientation";
            return false;
        }
        for (int k = 0; k < 3; ++k) {
            if (a.pos[k] < 0 || a.pos[k] + a.size[k] > inst.container[k]) {
                error = "box " + std::to_string(i) + " is outside the container";
                return false;
            }
        }
        ++used[a.type];
    }

    for (size_t t = 0; t < used.size(); ++t) {
        if (used[t] > inst.types[t].quantity) {
            error = "type " + std::to_string(t) + " used more than available";
            return false;
        }
    }

    for (size_t i = 0; i < boxes.size(); ++i) {
        const Placement& a = boxes[i];
        long long supported = 0;

        for (size_t j = 0; j < boxes.size(); ++j) {
            if (i == j) continue;
            const Placement& b = boxes[j];

            int ox = overlap(a.pos[0], a.size[0], b.pos[0], b.size[0]);
            int oy = overlap(a.pos[1], a.size[1], b.pos[1], b.size[1]);
            int oz = overlap(a.pos[2], a.size[2], b.pos[2], b.size[2]);
            if (ox > 0 && oy > 0 && oz > 0) {
                error = "boxes " + std::to_string(i) + " and " + std::to_string(j) + " overlap";
                return false;
            }
            if (b.pos[2] + b.size[2] == a.pos[2] && ox > 0 && oy > 0)
                supported += static_cast<long long>(ox) * oy;
        }

        long long footprint = static_cast<long long>(a.size[0]) * a.size[1];
        if (a.pos[2] > 0 && supported != footprint) {
            error = "box " + std::to_string(i) + " is not fully supported";
            return false;
        }
    }
    return true;
}
