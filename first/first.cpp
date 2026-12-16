#include "first.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include "race.h"

namespace {

constexpr std::size_t SHOW = 60;
constexpr int MAX_NAMED = 26;

char threadName(int id) {
    return static_cast<char>('A' + id);
}

void printRace(const RaceResult& r) {
    const std::size_t n = std::min(r.chars.size(), SHOW);
    std::cout << "  chars:   " << r.chars.substr(0, n) << (r.chars.size() > n ? "..." : "") << std::endl;
    std::cout << "  threads: ";
    for (std::size_t i = 0; i < n; ++i) {
        std::cout << threadName(r.writers[i]);
    }
    std::cout << (r.chars.size() > n ? "..." : "") << std::endl;
    std::cout << "  finish:  ";
    for (std::size_t i = 0; i < r.finishOrder.size(); ++i) {
        std::cout << (i == 0 ? "" : " ") << threadName(r.finishOrder[i]);
    }
    std::cout << std::endl;
}

}

int runFirst(int argc, char* argv[]) {
    const int threads = argc > 2 ? std::atoi(argv[2]) : 4;
    const int perThread = argc > 3 ? std::atoi(argv[3]) : 15;
    if (threads <= 0 || perThread <= 0) {
        std::cerr << "error: expected positive <threads> <chars per thread>" << std::endl;
        return 1;
    }

    const bool details = threads <= MAX_NAMED;
    const auto total = static_cast<std::size_t>(threads) * perThread;
    std::cout << "threads: " << threads << ", chars per thread: " << perThread << ", total: " << total << std::endl;

    std::random_device rd;
    for (Primitive p : ALL_PRIMITIVES) {
        const RaceResult r = runRace(p, threads, perThread, rd());
        std::cout << std::left << std::setw(10) << primitiveName(p) << std::right << std::fixed
                  << std::setprecision(3) << std::setw(10) << r.ms << " ms" << std::setw(10)
                  << r.ms * 1e6 / static_cast<double>(total) << " ns/char" << std::endl;
        if (r.chars.size() != total) {
            std::cout << "  error: lost writes, " << r.chars.size() << " of " << total << std::endl;
        }
        if (details) {
            printRace(r);
        }
    }
    return 0;
}
