#ifndef INC_LABA4_STOPWATCH_H
#define INC_LABA4_STOPWATCH_H
#include <chrono>

class Stopwatch {
public:
    void start() {
        begin = std::chrono::steady_clock::now();
    }

    double elapsedMs() const {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
    }

private:
    std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
};

#endif
