#pragma once

#include <array>
#include <string>
#include <vector>

#include "geometry.hpp"

struct BoxType {
    int id = 0;
    Vec3 dims{};
    std::array<bool, 3> canBeVertical{};
    int quantity = 0;
    std::vector<Vec3> orientations;  // each one is {depth, width, height}

    long long volume() const;
    int smallestDim() const;
    void buildOrientations();
};

struct Instance {
    Vec3 container{};
    std::vector<BoxType> types;

    long long containerVolume() const;
    int totalBoxes() const;
};

// Reads a problem in the OR-Library "thpack" format (Bischoff & Ratcliff sets).
// problemIndex is 1-based.
Instance loadInstance(const std::string& path, int problemIndex);

// Reads every problem in the file, in order.
std::vector<Instance> loadAllInstances(const std::string& path);