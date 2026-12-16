#include "primitives.h"
#include <thread>

void SpinLock::lock() {
    while (flag.test_and_set(std::memory_order_acquire)) {
    }
}

void SpinLock::unlock() {
    flag.clear(std::memory_order_release);
}

void SpinWait::lock() {
    int spins = 0;
    while (busy.exchange(true, std::memory_order_acquire)) {
        while (busy.load(std::memory_order_relaxed)) {
            if (++spins > SPIN_LIMIT) {
                std::this_thread::yield();
            }
        }
    }
}

void SpinWait::unlock() {
    busy.store(false, std::memory_order_release);
}

void Monitor::enter() {
    std::unique_lock<std::mutex> lock(m);
    cv.wait(lock, [this] { return !busy; });
    busy = true;
}

void Monitor::exit() {
    {
        std::lock_guard<std::mutex> lock(m);
        busy = false;
    }
    cv.notify_one();
}
