#include "race.h"
#include <atomic>
#include <barrier>
#include <latch>
#include <mutex>
#include <random>
#include <semaphore>
#include <thread>
#include "primitives.h"
#include "../common/stopwatch.h"

namespace {

char randomChar(std::mt19937& gen) {
    std::uniform_int_distribution<int> dist(33, 126);
    return static_cast<char>(dist(gen));
}

template <typename Acquire, typename Release>
RaceResult lockRace(int threads, int perThread, unsigned seed, Acquire acquire, Release release) {
    const auto total = static_cast<std::size_t>(threads) * perThread;
    RaceResult res;
    res.chars.reserve(total);
    res.writers.reserve(total);
    res.finishOrder.assign(threads, -1);
    std::atomic<int> place{0};
    std::latch start(threads);

    Stopwatch sw;
    sw.start();
    std::vector<std::thread> pool;
    for (int id = 0; id < threads; ++id) {
        pool.emplace_back([&, id] {
            std::mt19937 gen(seed + id);
            start.arrive_and_wait();
            for (int i = 0; i < perThread; ++i) {
                const char c = randomChar(gen);
                acquire();
                res.chars.push_back(c);
                res.writers.push_back(id);
                release();
            }
            res.finishOrder[place.fetch_add(1)] = id;
        });
    }
    for (std::thread& t : pool) {
        t.join();
    }
    res.ms = sw.elapsedMs();
    return res;
}

RaceResult barrierRace(int threads, int perThread, unsigned seed) {
    const auto total = static_cast<std::size_t>(threads) * perThread;
    RaceResult res;
    res.chars.assign(total, ' ');
    res.writers.assign(total, -1);
    res.finishOrder.assign(threads, -1);
    std::atomic<int> place{0};
    std::barrier sync(threads);

    Stopwatch sw;
    sw.start();
    std::vector<std::thread> pool;
    for (int id = 0; id < threads; ++id) {
        pool.emplace_back([&, id] {
            std::mt19937 gen(seed + id);
            for (int i = 0; i < perThread; ++i) {
                const auto pos = static_cast<std::size_t>(i) * threads + id;
                res.chars[pos] = randomChar(gen);
                res.writers[pos] = id;
                sync.arrive_and_wait();
            }
            res.finishOrder[place.fetch_add(1)] = id;
        });
    }
    for (std::thread& t : pool) {
        t.join();
    }
    res.ms = sw.elapsedMs();
    return res;
}

}

const char* primitiveName(Primitive primitive) {
    switch (primitive) {
        case Primitive::Mutex:
            return "Mutex";
        case Primitive::Semaphore:
            return "Semaphore";
        case Primitive::Barrier:
            return "Barrier";
        case Primitive::SpinLock:
            return "SpinLock";
        case Primitive::SpinWait:
            return "SpinWait";
        case Primitive::Monitor:
            return "Monitor";
    }
    return "?";
}

RaceResult runRace(Primitive primitive, int threads, int perThread, unsigned seed) {
    switch (primitive) {
        case Primitive::Mutex: {
            std::mutex m;
            return lockRace(threads, perThread, seed, [&] { m.lock(); }, [&] { m.unlock(); });
        }
        case Primitive::Semaphore: {
            std::binary_semaphore s(1);
            return lockRace(threads, perThread, seed, [&] { s.acquire(); }, [&] { s.release(); });
        }
        case Primitive::Barrier:
            return barrierRace(threads, perThread, seed);
        case Primitive::SpinLock: {
            SpinLock s;
            return lockRace(threads, perThread, seed, [&] { s.lock(); }, [&] { s.unlock(); });
        }
        case Primitive::SpinWait: {
            SpinWait s;
            return lockRace(threads, perThread, seed, [&] { s.lock(); }, [&] { s.unlock(); });
        }
        case Primitive::Monitor: {
            Monitor mon;
            return lockRace(threads, perThread, seed, [&] { mon.enter(); }, [&] { mon.exit(); });
        }
    }
    return {};
}
