#pragma once

#include <random>

#include "constructor.hpp"
#include "instance.hpp"
#include "solution.hpp"

struct GraspParams {
    int iterations = 100;
    double alpha = 0.1;
    int neighbours = 10;      // neighbours evaluated per local search round
    unsigned seed = 1;
    double timeLimit = 0.0;   // seconds, 0 = no limit
};

class Grasp {
public:
    Grasp(const Instance& inst, const GraspParams& params);

    Solution solve();

private:
    const Instance& inst_;
    GraspParams params_;
    std::mt19937 rng_;
    Constructor builder_;

    Solution localSearch(Solution current);
    Solution neighbour(const Solution& current);
};
