#pragma once

#include <optional>
#include <random>
#include <vector>

#include "arrangement.hpp"
#include "instance.hpp"
#include "solution.hpp"

struct RunOptions {
    double alpha = 0.0;                      // 0 = greedy, 1 = fully random
    const std::vector<Step>* replay = nullptr;
    size_t replayLength = 0;                 // how many recorded steps to repeat
    int forbiddenType = -1;                  // banned for the first step after the replay
};

// Wall building heuristic (George & Robinson, modified).
class Constructor {
public:
    Constructor(const Instance& inst, std::mt19937& rng);

    Solution run(const RunOptions& opts);

private:
    const Instance& inst_;
    std::mt19937& rng_;

    std::vector<int> unpacked_;
    std::vector<Space> open_;      // used as a stack
    std::vector<Space> rejected_;
    int remaining_ = 0;
    int flexWidth_ = 0;
    Solution sol_;

    void reset();
    bool isLayerSpace(const Space& s) const;
    int smallestUnpackedDim() const;
    std::vector<Arrangement> candidates(const Space& s, bool layer) const;
    std::optional<Arrangement> choose(std::vector<Arrangement> cands, const RunOptions& opts,
                                      bool forbiddenActive);
    void place(const Space& s, const Arrangement& a, bool layer);
    void addSpace(const Space& s);
    void reject(const Space& s);
};
