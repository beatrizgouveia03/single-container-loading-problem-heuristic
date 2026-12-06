#include "grasp.hpp"

#include <chrono>

Grasp::Grasp(const Instance& inst, const GraspParams& params)
    : inst_(inst), params_(params), rng_(params.seed), builder_(inst, rng_) {}

// Cut the sequence at a random step, ban the type chosen there and
// rebuild the rest greedily.
Solution Grasp::neighbour(const Solution& current) {
    std::uniform_int_distribution<size_t> pick(0, current.steps.size() - 1);
    size_t cut = pick(rng_);

    RunOptions opts;
    opts.alpha = 0.0;
    opts.replay = &current.steps;
    opts.replayLength = cut;
    opts.forbiddenType = current.steps[cut].type;
    return builder_.run(opts);
}

Solution Grasp::localSearch(Solution current) {
    while (!current.steps.empty()) {
        Solution best = current;
        for (int i = 0; i < params_.neighbours; ++i) {
            Solution candidate = neighbour(current);
            if (candidate.usedVolume > best.usedVolume) best = std::move(candidate);
        }
        if (best.usedVolume <= current.usedVolume) break;
        current = std::move(best);
    }
    return current;
}

Solution Grasp::solve() {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto timeIsUp = [&] {
        if (params_.timeLimit <= 0.0) return false;
        return std::chrono::duration<double>(Clock::now() - start).count() >= params_.timeLimit;
    };

    RunOptions greedy;
    Solution best = localSearch(builder_.run(greedy));

    for (int it = 0; it < params_.iterations; ++it) {
        if (best.placements.size() == static_cast<size_t>(inst_.totalBoxes())) break;
        if (timeIsUp()) break;

        RunOptions opts;
        opts.alpha = params_.alpha;
        Solution candidate = localSearch(builder_.run(opts));
        if (candidate.usedVolume > best.usedVolume) best = std::move(candidate);
    }
    return best;
}
