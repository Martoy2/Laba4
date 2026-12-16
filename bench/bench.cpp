#include <benchmark/benchmark.h>
#include "../first/race.h"
#include "../second/domino.h"

static void BM_Race(benchmark::State& state, Primitive primitive) {
    const int threads = static_cast<int>(state.range(0));
    for (auto _ : state) {
        RaceResult r = runRace(primitive, threads, 10000, 1);
        benchmark::DoNotOptimize(r.chars.data());
    }
}
BENCHMARK_CAPTURE(BM_Race, Mutex, Primitive::Mutex)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Race, Semaphore, Primitive::Semaphore)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Race, Barrier, Primitive::Barrier)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Race, SpinLock, Primitive::SpinLock)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Race, SpinWait, Primitive::SpinWait)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Race, Monitor, Primitive::Monitor)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);

static const std::vector<Domino>& dominoData() {
    static const std::vector<Domino> data = randomDominoes(10'000'000, 6, 3, 1);
    return data;
}

static void BM_DominoSingle(benchmark::State& state) {
    const std::vector<Domino>& data = dominoData();
    for (auto _ : state) {
        benchmark::DoNotOptimize(findMissing(data, 6));
    }
}
BENCHMARK(BM_DominoSingle)->UseRealTime()->Unit(benchmark::kMillisecond);

static void BM_DominoParallel(benchmark::State& state) {
    const int threads = static_cast<int>(state.range(0));
    const std::vector<Domino>& data = dominoData();
    for (auto _ : state) {
        benchmark::DoNotOptimize(findMissingParallel(data, 6, threads));
    }
}
BENCHMARK(BM_DominoParallel)->Arg(2)->Arg(4)->Arg(8)->UseRealTime()->Unit(benchmark::kMillisecond);
