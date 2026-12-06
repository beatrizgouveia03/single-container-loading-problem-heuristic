#include "constructor.hpp"

#include <algorithm>
#include <limits>

namespace {

bool tryMerge(const Space& a, const Space& b, Space& out) {
    for (int axis = 0; axis < 3; ++axis) {
        bool aligned = true;
        for (int i = 0; i < 3; ++i) {
            if (i == axis) continue;
            if (a.pos[i] != b.pos[i] || a.size[i] != b.size[i]) aligned = false;
        }
        if (!aligned) continue;

        const Space& first = a.pos[axis] <= b.pos[axis] ? a : b;
        const Space& second = (&first == &a) ? b : a;
        if (first.pos[axis] + first.size[axis] != second.pos[axis]) continue;

        out = first;
        out.size[axis] = first.size[axis] + second.size[axis];
        return true;
    }
    return false;
}

// Restricted candidate list: keep arrangements with utilization >= beta,
// where beta = MVU + alpha * (mVU - MVU).
Arrangement selectFromRcl(const std::vector<Arrangement>& cands, double alpha, std::mt19937& rng) {
    double best = -std::numeric_limits<double>::infinity();
    double worst = std::numeric_limits<double>::infinity();
    for (const auto& c : cands) {
        best = std::max(best, c.utilization);
        worst = std::min(worst, c.utilization);
    }
    double beta = best + alpha * (worst - best);

    std::vector<const Arrangement*> rcl;
    for (const auto& c : cands) {
        if (c.utilization >= beta - 1e-12) rcl.push_back(&c);
    }
    if (alpha <= 0.0) return *rcl.front();

    std::uniform_int_distribution<size_t> pick(0, rcl.size() - 1);
    return *rcl[pick(rng)];
}

}  // namespace

Constructor::Constructor(const Instance& inst, std::mt19937& rng) : inst_(inst), rng_(rng) {}

void Constructor::reset() {
    unpacked_.clear();
    for (const auto& t : inst_.types) unpacked_.push_back(t.quantity);
    remaining_ = inst_.totalBoxes();
    flexWidth_ = inst_.container[1];
    open_.clear();
    rejected_.clear();
    sol_ = Solution{};
    open_.push_back({{0, 0, 0}, inst_.container});
}

bool Constructor::isLayerSpace(const Space& s) const {
    return s.pos[1] == 0 && s.pos[2] == 0 && s.size[1] == inst_.container[1] &&
           s.size[2] == inst_.container[2];
}

int Constructor::smallestUnpackedDim() const {
    int smallest = std::numeric_limits<int>::max();
    for (size_t t = 0; t < inst_.types.size(); ++t) {
        if (unpacked_[t] > 0) smallest = std::min(smallest, inst_.types[t].smallestDim());
    }
    return smallest;
}

std::vector<Arrangement> Constructor::candidates(const Space& s, bool layer) const {
    std::vector<Arrangement> result;
    for (size_t t = 0; t < inst_.types.size(); ++t) {
        if (unpacked_[t] == 0) continue;

        std::optional<Arrangement> best;
        for (size_t o = 0; o < inst_.types[t].orientations.size(); ++o) {
            auto a = makeArrangement(inst_, static_cast<int>(t), static_cast<int>(o), unpacked_[t],
                                     s, layer, flexWidth_);
            if (a && (!best || a->utilization > best->utilization)) best = a;
        }
        if (best) result.push_back(*best);
    }
    return result;
}

std::optional<Arrangement> Constructor::choose(std::vector<Arrangement> cands,
                                               const RunOptions& opts, bool forbiddenActive) {
    size_t step = sol_.steps.size();
    if (opts.replay && step < opts.replayLength) {
        const Step& wanted = (*opts.replay)[step];
        for (const auto& c : cands) {
            if (c.type == wanted.type && c.orientation == wanted.orientation) return c;
        }
    }

    if (forbiddenActive) {
        cands.erase(std::remove_if(cands.begin(), cands.end(),
                                   [&](const Arrangement& c) { return c.type == opts.forbiddenType; }),
                    cands.end());
    }
    if (cands.empty()) return std::nullopt;
    return selectFromRcl(cands, opts.alpha, rng_);
}

void Constructor::addSpace(const Space& s) {
    if (s.size[0] <= 0 || s.size[1] <= 0 || s.size[2] <= 0) return;

    int smallest = smallestUnpackedDim();
    bool tooSmall = s.size[0] < smallest || s.size[1] < smallest || s.size[2] < smallest;
    if (tooSmall) {
        reject(s);
    } else {
        open_.push_back(s);
    }
}

void Constructor::reject(const Space& s) {
    for (size_t i = 0; i < rejected_.size(); ++i) {
        Space merged;
        if (tryMerge(rejected_[i], s, merged)) {
            rejected_.erase(rejected_.begin() + i);
            open_.push_back(merged);
            return;
        }
    }
    rejected_.push_back(s);
}

void Constructor::place(const Space& s, const Arrangement& a, bool layer) {
    const Vec3& b = a.box;
    long long boxVolume = static_cast<long long>(b[0]) * b[1] * b[2];

    auto put = [&](int x, int y, int z) {
        sol_.placements.push_back({a.type, {s.pos[0] + x, s.pos[1] + y, s.pos[2] + z}, b});
    };
    for (int ix = 0; ix < a.nx; ++ix)
        for (int iy = 0; iy < a.ny; ++iy)
            for (int iz = 0; iz < a.nz; ++iz) put(ix * b[0], iy * b[1], iz * b[2]);
    for (int k = 0; k < a.partial; ++k) put(0, a.ny * b[1], k * b[2]);

    unpacked_[a.type] -= a.count;
    remaining_ -= a.count;
    sol_.usedVolume += a.count * boxVolume;
    sol_.steps.push_back({a.type, a.orientation});

    int depth = a.nx * b[0];
    int width = a.ny * b[1];
    int height = a.nz * b[2];
    int usedWidth = width + (a.partial > 0 ? b[1] : 0);
    if (layer) flexWidth_ = usedWidth;

    const Vec3& p = s.pos;
    const Vec3& z = s.size;

    // Creation order matters: spaces are consumed last-in-first-out.
    addSpace({{p[0] + depth, p[1], p[2]}, {z[0] - depth, z[1], z[2]}});
    addSpace({{p[0], p[1] + usedWidth, p[2]}, {depth, z[1] - usedWidth, z[2]}});
    if (a.partial > 0) {
        int used = a.partial * b[2];
        addSpace({{p[0], p[1] + width, p[2] + used}, {depth, b[1], z[2] - used}});
    }
    addSpace({{p[0], p[1], p[2] + height}, {depth, width, z[2] - height}});
}

Solution Constructor::run(const RunOptions& opts) {
    reset();
    bool forbiddenActive = opts.forbiddenType >= 0;

    while (!open_.empty() && remaining_ > 0) {
        Space s = open_.back();
        open_.pop_back();

        bool layer = isLayerSpace(s);
        auto choice = choose(candidates(s, layer), opts, forbiddenActive);
        if (!choice) {
            reject(s);
            continue;
        }

        place(s, *choice, layer);
        if (sol_.steps.size() > opts.replayLength) forbiddenActive = false;
    }
    return sol_;
}
