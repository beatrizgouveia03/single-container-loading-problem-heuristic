#include "stability.hpp"

#include <algorithm>

namespace {

int overlap(int aStart, int aSize, int bStart, int bSize) {
    return std::min(aStart + aSize, bStart + bSize) - std::max(aStart, bStart);
}

bool sideIsCovered(const Instance& inst, const Solution& sol, const Placement& box, int axis,
                   bool positive) {
    if (!positive && box.pos[axis] == 0) return true;
    if (positive && box.pos[axis] + box.size[axis] == inst.container[axis]) return true;

    int other = 1 - axis;
    int facePlane = positive ? box.pos[axis] + box.size[axis] : box.pos[axis];

    for (const auto& o : sol.placements) {
        if (&o == &box) continue;
        int neighbourPlane = positive ? o.pos[axis] : o.pos[axis] + o.size[axis];
        if (neighbourPlane != facePlane) continue;
        if (overlap(box.pos[other], box.size[other], o.pos[other], o.size[other]) <= 0) continue;
        if (overlap(box.pos[2], box.size[2], o.pos[2], o.size[2]) <= 0) continue;
        return true;
    }
    return false;
}

}  // namespace

double measurement2(const Instance& inst, const Solution& sol) {
    if (sol.placements.empty()) return 0.0;

    int unstable = 0;
    for (const auto& box : sol.placements) {
        int covered = 0;
        for (int axis = 0; axis < 2; ++axis) {
            covered += sideIsCovered(inst, sol, box, axis, false);
            covered += sideIsCovered(inst, sol, box, axis, true);
        }
        if (covered < 3) ++unstable;
    }
    return 100.0 * unstable / static_cast<double>(sol.placements.size());
}
