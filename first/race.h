#ifndef INC_LABA4_RACE_H
#define INC_LABA4_RACE_H
#include <string>
#include <vector>

enum class Primitive { Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor };

inline constexpr Primitive ALL_PRIMITIVES[] = {Primitive::Mutex, Primitive::Semaphore, Primitive::Barrier,
                                               Primitive::SpinLock, Primitive::SpinWait, Primitive::Monitor};

const char* primitiveName(Primitive primitive);

struct RaceResult {
    std::string chars;
    std::vector<int> writers;
    std::vector<int> finishOrder;
    double ms = 0;
};

RaceResult runRace(Primitive primitive, int threads, int perThread, unsigned seed);

#endif
