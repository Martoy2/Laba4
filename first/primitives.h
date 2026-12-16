#ifndef INC_LABA4_PRIMITIVES_H
#define INC_LABA4_PRIMITIVES_H
#include <atomic>
#include <condition_variable>
#include <mutex>

class SpinLock {
public:
    void lock();
    void unlock();

private:
    std::atomic_flag flag;
};

class SpinWait {
public:
    void lock();
    void unlock();

private:
    static constexpr int SPIN_LIMIT = 100;
    std::atomic<bool> busy{false};
};

class Monitor {
public:
    void enter();
    void exit();

private:
    std::mutex m;
    std::condition_variable cv;
    bool busy = false;
};

#endif
