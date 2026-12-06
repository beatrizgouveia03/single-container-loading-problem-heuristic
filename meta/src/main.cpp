#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "grasp.hpp"
#include "instance.hpp"
#include "stability.hpp"
#include "validator.hpp"

namespace {

struct Result {
    int problem = 0;
    size_t types = 0;
    int totalBoxes = 0;
    size_t packed = 0;
    double utilization = 0.0;
    double stability = 0.0;
    double seconds = 0.0;

    bool allPacked() const { return packed == static_cast<size_t>(totalBoxes); }
};

void usage(const char* program) {
    std::cerr << "usage: " << program << " <instance-file> <problem-number|all> [options]\n"
              << "  --iterations N   GRASP iterations (default 100)\n"
              << "  --alpha A        greediness, 0 greedy .. 1 random (default 0.1)\n"
              << "  --neighbours N   neighbours per local search round (default 10)\n"
              << "  --seed S         random seed (default 1)\n"
              << "  --time T         time limit per problem in seconds (default none)\n"
              << "  --output FILE    write the placements as CSV (single problem only)\n"
              << "  --results FILE   write one summary row per problem as CSV\n";
}

void writePlacements(const std::string& path, const Solution& sol) {
    std::ofstream out(path);
    out << "type,x,y,z,depth,width,height\n";
    for (const auto& p : sol.placements) {
        out << p.type << ',' << p.pos[0] << ',' << p.pos[1] << ',' << p.pos[2] << ',' << p.size[0]
            << ',' << p.size[1] << ',' << p.size[2] << '\n';
    }
}

Result solveProblem(const Instance& inst, int number, const GraspParams& params,
                    const std::string& placementsPath) {
    auto start = std::chrono::steady_clock::now();
    Grasp grasp(inst, params);
    Solution sol = grasp.solve();
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    std::string error;
    if (!validate(inst, sol, error))
        throw std::runtime_error("problem " + std::to_string(number) + ": invalid solution, " + error);

    if (!placementsPath.empty()) writePlacements(placementsPath, sol);

    Result r;
    r.problem = number;
    r.types = inst.types.size();
    r.totalBoxes = inst.totalBoxes();
    r.packed = sol.placements.size();
    r.utilization = sol.utilization(inst);
    r.stability = measurement2(inst, sol);
    r.seconds = seconds;
    return r;
}

void printSingle(const Result& r) {
    std::cout << "box types:          " << r.types << '\n'
              << "boxes packed:       " << r.packed << " / " << r.totalBoxes << '\n'
              << "volume utilization: " << r.utilization << " %\n"
              << "measurement 2:      " << r.stability << " %\n"
              << "time:               " << r.seconds << " s\n";
}

void printRow(const Result& r) {
    std::cout << std::setw(4) << r.problem << "  types=" << std::setw(3) << r.types
              << "  packed=" << std::setw(4) << r.packed << '/' << std::setw(4) << r.totalBoxes
              << "  util=" << std::fixed << std::setprecision(2) << std::setw(6) << r.utilization
              << "%  m2=" << std::setw(6) << r.stability << "%  time=" << std::setprecision(3)
              << r.seconds << "s\n";
}

void writeResults(const std::string& path, const std::vector<Result>& results) {
    std::ofstream out(path);
    out << std::fixed << std::setprecision(4);
    out << "problem,box_types,total_boxes,packed_boxes,all_packed,utilization,measurement2,time_s\n";

    double util = 0, stab = 0, seconds = 0;
    int fullyPacked = 0;
    for (const auto& r : results) {
        out << r.problem << ',' << r.types << ',' << r.totalBoxes << ',' << r.packed << ','
            << (r.allPacked() ? 1 : 0) << ',' << r.utilization << ',' << r.stability << ','
            << r.seconds << '\n';
        util += r.utilization;
        stab += r.stability;
        seconds += r.seconds;
        fullyPacked += r.allPacked();
    }

    double n = static_cast<double>(results.size());
    out << "mean,,," << "," << fullyPacked << ',' << util / n << ',' << stab / n << ',' << seconds
        << '\n';
}

void printSummary(const std::vector<Result>& results) {
    double util = 0, stab = 0, seconds = 0;
    int fullyPacked = 0;
    for (const auto& r : results) {
        util += r.utilization;
        stab += r.stability;
        seconds += r.seconds;
        fullyPacked += r.allPacked();
    }
    double n = static_cast<double>(results.size());
    std::cout << "\nproblems:            " << results.size() << '\n'
              << "mean utilization:    " << util / n << " %\n"
              << "mean measurement 2:  " << stab / n << " %\n"
              << "fully packed:        " << fullyPacked << '\n'
              << "total time:          " << seconds << " s\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        usage(argv[0]);
        return 1;
    }

    GraspParams params;
    std::string placementsPath;
    std::string resultsPath;
    std::string problemArg = argv[2];

    for (int i = 3; i + 1 < argc; i += 2) {
        std::string key = argv[i];
        std::string value = argv[i + 1];
        if (key == "--iterations") params.iterations = std::stoi(value);
        else if (key == "--alpha") params.alpha = std::stod(value);
        else if (key == "--neighbours") params.neighbours = std::stoi(value);
        else if (key == "--seed") params.seed = static_cast<unsigned>(std::stoul(value));
        else if (key == "--time") params.timeLimit = std::stod(value);
        else if (key == "--output") placementsPath = value;
        else if (key == "--results") resultsPath = value;
        else {
            usage(argv[0]);
            return 1;
        }
    }

    try {
        if (problemArg == "all") {
            if (!placementsPath.empty()) {
                std::cerr << "--output only works with a single problem\n";
                return 1;
            }

            std::vector<Instance> instances = loadAllInstances(argv[1]);
            std::vector<Result> results;
            for (size_t i = 0; i < instances.size(); ++i) {
                results.push_back(solveProblem(instances[i], static_cast<int>(i) + 1, params, ""));
                printRow(results.back());
            }
            printSummary(results);
            if (!resultsPath.empty()) writeResults(resultsPath, results);
        } else {
            int number = std::atoi(problemArg.c_str());
            Instance inst = loadInstance(argv[1], number);
            Result r = solveProblem(inst, number, params, placementsPath);
            printSingle(r);
            if (!resultsPath.empty()) writeResults(resultsPath, {r});
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}