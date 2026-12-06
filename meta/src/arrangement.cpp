#include "arrangement.hpp"

#include <algorithm>

std::optional<Arrangement> makeArrangement(const Instance& inst, int type, int orientation,
                                           int available, const Space& space, bool newLayer,
                                           int flexWidth) {
    const Vec3& box = inst.types[type].orientations[orientation];
    for (int i = 0; i < 3; ++i) {
        if (box[i] > space.size[i]) return std::nullopt;
    }

    int maxX = newLayer ? 1 : space.size[0] / box[0];
    int maxY = space.size[1] / box[1];
    int maxZ = space.size[2] / box[2];
    if (newLayer) maxY = std::min(maxY, std::max(1, flexWidth / box[1]));

    Arrangement a;
    a.type = type;
    a.orientation = orientation;
    a.box = box;
    a.nz = std::min(maxZ, available);
    a.ny = std::min(maxY, available / a.nz);
    a.nx = std::min(maxX, available / (a.nz * a.ny));

    int full = a.nx * a.ny * a.nz;
    int rest = available - full;
    if (a.ny < maxY && rest > 0) a.partial = rest;
    a.count = full + a.partial;

    double boxVolume = static_cast<double>(box[0]) * box[1] * box[2];
    double reference = newLayer
                           ? static_cast<double>(box[0]) * inst.container[1] * inst.container[2]
                           : static_cast<double>(space.volume());
    a.utilization = a.count * boxVolume / reference;
    return a;
}
