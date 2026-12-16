#ifndef INC_LABA4_BANKER_H
#define INC_LABA4_BANKER_H
#include <condition_variable>
#include <mutex>
#include <ostream>
#include <vector>

using Matrix = std::vector<std::vector<int>>;

enum class RequestStatus {
    Granted,
    ExceedsNeed,
    NoResources,
    Unsafe
};

const char* statusName(RequestStatus status);

class Banker {
public:
    Banker(std::vector<int> available, Matrix maximum, Matrix allocation);

    int processes() const;
    int resources() const;
    std::vector<int> available() const;
    std::vector<int> need(int process) const;

    bool isSafe(std::vector<int>& order) const;

    RequestStatus request(int process, const std::vector<int>& req);

    void requestBlocking(int process, const std::vector<int>& req, std::ostream& log);

    void release(int process, std::ostream& log);

private:
    std::vector<int> needLocked(int process) const;
    bool isSafeLocked(std::vector<int>& order) const;
    RequestStatus tryRequest(int process, const std::vector<int>& req);
    void checkProcess(int process) const;

private:
    mutable std::mutex m;
    std::condition_variable cv;

    std::vector<int> avail;
    Matrix max;
    Matrix alloc;
};

#endif
