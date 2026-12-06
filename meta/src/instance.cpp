#include "instance.hpp"

#include <algorithm>
#include <fstream>
#include <istream>
#include <stdexcept>

long long BoxType::volume() const {
    return static_cast<long long>(dims[0]) * dims[1] * dims[2];
}

int BoxType::smallestDim() const {
    return *std::min_element(dims.begin(), dims.end());
}

void BoxType::buildOrientations() {
    orientations.clear();
    for (int up = 0; up < 3; ++up) {
        if (!canBeVertical[up]) continue;
        int a = dims[(up + 1) % 3];
        int b = dims[(up + 2) % 3];
        for (const Vec3& o : {Vec3{a, b, dims[up]}, Vec3{b, a, dims[up]}}) {
            if (std::find(orientations.begin(), orientations.end(), o) == orientations.end())
                orientations.push_back(o);
        }
    }
}

long long Instance::containerVolume() const {
    return static_cast<long long>(container[0]) * container[1] * container[2];
}

int Instance::totalBoxes() const {
    int total = 0;
    for (const auto& t : types) total += t.quantity;
    return total;
}

// The header is "p seed" in thpack1-7 and just "p" in thpack8, so read it as a line.
static void skipHeaderLine(std::istream& in) {
    std::string line;
    in >> std::ws;
    std::getline(in, line);
}

static Instance readProblem(std::istream& in) {
    Instance inst;
    int typeCount = 0;

    skipHeaderLine(in);
    in >> inst.container[0] >> inst.container[1] >> inst.container[2];
    in >> typeCount;
    if (!in || typeCount <= 0) throw std::runtime_error("malformed instance file");

    inst.types.resize(typeCount);
    for (auto& t : inst.types) {
        int flag[3];
        in >> t.id >> t.dims[0] >> flag[0] >> t.dims[1] >> flag[1] >> t.dims[2] >> flag[2] >>
            t.quantity;
        for (int i = 0; i < 3; ++i) t.canBeVertical[i] = flag[i] != 0;
        t.buildOrientations();
    }
    if (!in) throw std::runtime_error("malformed instance file");

    for (int d : inst.container) {
        if (d <= 0) throw std::runtime_error("invalid container dimensions");
    }
    for (const auto& t : inst.types) {
        bool valid = t.quantity >= 0 && !t.orientations.empty();
        for (int d : t.dims) valid = valid && d > 0;
        if (!valid) throw std::runtime_error("invalid box type " + std::to_string(t.id));
    }
    return inst;
}

std::vector<Instance> loadAllInstances(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);

    int problemCount = 0;
    in >> problemCount;
    if (!in || problemCount <= 0) throw std::runtime_error("malformed instance file");

    std::vector<Instance> all;
    all.reserve(problemCount);
    for (int p = 0; p < problemCount; ++p) all.push_back(readProblem(in));
    return all;
}

Instance loadInstance(const std::string& path, int problemIndex) {
    std::vector<Instance> all = loadAllInstances(path);
    if (problemIndex < 1 || problemIndex > static_cast<int>(all.size()))
        throw std::runtime_error("problem index out of range (file has " +
                                 std::to_string(all.size()) + ")");
    return std::move(all[problemIndex - 1]);
}