#include "domino.h"
#include <algorithm>
#include <random>
#include <thread>

namespace {

void markSeen(const std::vector<Domino>& data, std::size_t from, std::size_t to, int maxValue,
              std::vector<char>& seen) {
    for (std::size_t i = from; i < to; ++i) {
        const int lo = std::min(data[i].left, data[i].right);
        const int hi = std::max(data[i].left, data[i].right);
        seen[static_cast<std::size_t>(lo) * (maxValue + 1) + hi] = 1;
    }
}

std::vector<Domino> collectMissing(const std::vector<char>& seen, int maxValue) {
    std::vector<Domino> missing;
    for (int a = 0; a <= maxValue; ++a) {
        for (int b = a; b <= maxValue; ++b) {
            if (!seen[static_cast<std::size_t>(a) * (maxValue + 1) + b]) {
                missing.push_back({a, b});
            }
        }
    }
    return missing;
}

std::size_t tableSize(int maxValue) {
    return static_cast<std::size_t>(maxValue + 1) * (maxValue + 1);
}

}

std::string toString(const Domino& d) {
    return "[" + std::to_string(d.left) + "|" + std::to_string(d.right) + "]";
}

std::vector<Domino> fullSet(int maxValue) {
    std::vector<Domino> set;
    for (int a = 0; a <= maxValue; ++a) {
        for (int b = a; b <= maxValue; ++b) {
            set.push_back({a, b});
        }
    }
    return set;
}

std::vector<Domino> randomDominoes(std::size_t size, int maxValue, int exclude, unsigned seed) {
    std::mt19937 gen(seed);
    std::vector<Domino> pool = fullSet(maxValue);
    std::shuffle(pool.begin(), pool.end(), gen);
    pool.resize(pool.size() - static_cast<std::size_t>(exclude));

    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    std::bernoulli_distribution flip(0.5);
    std::vector<Domino> data(size);
    for (Domino& d : data) {
        d = pool[pick(gen)];
        if (flip(gen)) {
            std::swap(d.left, d.right);
        }
    }
    return data;
}

std::vector<Domino> findMissing(const std::vector<Domino>& data, int maxValue) {
    std::vector<char> seen(tableSize(maxValue), 0);
    markSeen(data, 0, data.size(), maxValue, seen);
    return collectMissing(seen, maxValue);
}

std::vector<Domino> findMissingParallel(const std::vector<Domino>& data, int maxValue, int threads) {
    const auto count = static_cast<std::size_t>(std::max(threads, 1));
    const std::size_t chunk = (data.size() + count - 1) / count;
    std::vector<std::vector<char>> local(count, std::vector<char>(tableSize(maxValue), 0));

    std::vector<std::thread> pool;
    for (std::size_t t = 0; t < count; ++t) {
        const std::size_t from = std::min(t * chunk, data.size());
        const std::size_t to = std::min(from + chunk, data.size());
        pool.emplace_back(markSeen, std::cref(data), from, to, maxValue, std::ref(local[t]));
    }
    for (std::thread& t : pool) {
        t.join();
    }

    std::vector<char> seen(tableSize(maxValue), 0);
    for (const std::vector<char>& table : local) {
        for (std::size_t i = 0; i < seen.size(); ++i) {
            seen[i] |= table[i];
        }
    }
    return collectMissing(seen, maxValue);
}
