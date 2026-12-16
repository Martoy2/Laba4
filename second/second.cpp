#include "second.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include "domino.h"
#include "../common/stopwatch.h"

namespace {

constexpr int MAX_VALUE_LIMIT = 100;
constexpr std::size_t SHOW = 20;

void printTiles(const std::vector<Domino>& tiles) {
    for (std::size_t i = 0; i < tiles.size(); ++i) {
        std::cout << (i == 0 ? "" : " ") << toString(tiles[i]);
    }
    std::cout << std::endl;
}

bool readInput(std::vector<Domino>& data, int& threads, int& maxValue) {
    std::size_t n = 0;
    if (!(std::cin >> n >> threads >> maxValue)) {
        std::cerr << "error: expected <size> <threads> <max value>" << std::endl;
        return false;
    }
    if (maxValue < 0 || maxValue > MAX_VALUE_LIMIT) {
        std::cerr << "error: max value must be in 0.." << MAX_VALUE_LIMIT << std::endl;
        return false;
    }
    data.resize(n);
    for (Domino& d : data) {
        if (!(std::cin >> d.left >> d.right)) {
            std::cerr << "error: expected " << n << " dominoes" << std::endl;
            return false;
        }
        if (d.left < 0 || d.left > maxValue || d.right < 0 || d.right > maxValue) {
            std::cerr << "error: bad domino " << toString(d) << ", values must be in 0.." << maxValue << std::endl;
            return false;
        }
    }
    return true;
}

}

int runSecond(int argc, char* argv[]) {
    std::vector<Domino> data;
    int threads = 0;
    int maxValue = 6;

    if (argc <= 2) {
        if (!readInput(data, threads, maxValue)) {
            return 1;
        }
    } else {
        const long long size = std::atoll(argv[2]);
        threads = argc > 3 ? std::atoi(argv[3]) : 4;
        maxValue = argc > 4 ? std::atoi(argv[4]) : 6;
        const int exclude = argc > 5 ? std::atoi(argv[5]) : 3;
        const int tiles = (maxValue + 1) * (maxValue + 2) / 2;
        if (size <= 0 || maxValue < 0 || maxValue > MAX_VALUE_LIMIT || exclude < 0 || exclude >= tiles) {
            std::cerr << "error: usage: 2 <size > 0> <threads> [max 0.." << MAX_VALUE_LIMIT
                      << "] [exclude 0.." << tiles - 1 << "]" << std::endl;
            return 1;
        }
        std::random_device rd;
        data = randomDominoes(static_cast<std::size_t>(size), maxValue, exclude, rd());
    }
    if (threads <= 0) {
        std::cerr << "error: threads must be positive" << std::endl;
        return 1;
    }

    std::cout << "size: " << data.size() << ", threads: " << threads << ", values: 0.." << maxValue
              << ", full set: " << fullSet(maxValue).size() << " tiles" << std::endl;
    if (data.size() <= SHOW) {
        std::cout << "data: ";
        printTiles(data);
    }

    Stopwatch sw;
    sw.start();
    const std::vector<Domino> single = findMissing(data, maxValue);
    const double singleMs = sw.elapsedMs();

    sw.start();
    const std::vector<Domino> parallel = findMissingParallel(data, maxValue, threads);
    const double parallelMs = sw.elapsedMs();

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "single thread: " << singleMs << " ms" << std::endl;
    std::cout << threads << " threads: " << parallelMs << " ms (speedup x" << std::setprecision(2)
              << singleMs / parallelMs << ")" << std::endl;

    const bool same = std::equal(single.begin(), single.end(), parallel.begin(), parallel.end(),
                                 [](const Domino& a, const Domino& b) {
                                     return a.left == b.left && a.right == b.right;
                                 });
    if (!same) {
        std::cerr << "error: results differ" << std::endl;
        return 1;
    }
    if (single.empty()) {
        std::cout << "missing tiles: none, the set is complete" << std::endl;
    } else {
        std::cout << "missing tiles (" << single.size() << "): ";
        printTiles(single);
    }
    return 0;
}
