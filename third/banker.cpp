#include "banker.h"
#include <stdexcept>
#include <string>

namespace {

std::string toString(const std::vector<int>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) {
        s += (i == 0 ? "" : " ") + std::to_string(v[i]);
    }
    return s;
}

bool lessOrEqual(const std::vector<int>& a, const std::vector<int>& b) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] > b[i]) {
            return false;
        }
    }
    return true;
}

}

const char* statusName(RequestStatus status) {
    switch (status) {
        case RequestStatus::Granted:
            return "GRANTED";
        case RequestStatus::ExceedsNeed:
            return "DENIED: exceeds declared maximum";
        case RequestStatus::NoResources:
            return "WAIT: not enough resources";
        case RequestStatus::Unsafe:
            return "WAIT: state would be unsafe";
    }
    return "?";
}

Banker::Banker(std::vector<int> available, Matrix maximum, Matrix allocation)
    : avail(std::move(available)), max(std::move(maximum)), alloc(std::move(allocation)) {
    if (max.size() != alloc.size()) {
        throw std::invalid_argument("Banker: max and allocation sizes differ");
    }
    for (int v : avail) {
        if (v < 0) {
            throw std::invalid_argument("Banker: negative available");
        }
    }
    for (std::size_t i = 0; i < max.size(); ++i) {
        if (max[i].size() != avail.size() || alloc[i].size() != avail.size()) {
            throw std::invalid_argument("Banker: wrong row size");
        }
        for (std::size_t j = 0; j < avail.size(); ++j) {
            if (alloc[i][j] < 0 || alloc[i][j] > max[i][j]) {
                throw std::invalid_argument("Banker: P" + std::to_string(i) + " allocation exceeds max");
            }
        }
    }
}

int Banker::processes() const {
    return static_cast<int>(max.size());
}

int Banker::resources() const {
    return static_cast<int>(avail.size());
}

std::vector<int> Banker::available() const {
    std::lock_guard<std::mutex> lock(m);
    return avail;
}

std::vector<int> Banker::need(int process) const {
    std::lock_guard<std::mutex> lock(m);
    checkProcess(process);
    return needLocked(process);
}

bool Banker::isSafe(std::vector<int>& order) const {
    std::lock_guard<std::mutex> lock(m);
    return isSafeLocked(order);
}

RequestStatus Banker::request(int process, const std::vector<int>& req) {
    std::lock_guard<std::mutex> lock(m);
    checkProcess(process);
    return tryRequest(process, req);
}

void Banker::requestBlocking(int process, const std::vector<int>& req, std::ostream& log) {
    std::unique_lock<std::mutex> lock(m);
    checkProcess(process);
    bool waiting = false;
    while (true) {
        const RequestStatus status = tryRequest(process, req);
        if (status == RequestStatus::Granted) {
            log << "P" << process << " gets " << toString(req) << ", available: " << toString(avail) << std::endl;
            return;
        }
        if (status == RequestStatus::ExceedsNeed) {
            throw std::invalid_argument("Banker: request exceeds need");
        }
        if (!waiting) {
            log << "P" << process << " asks " << toString(req) << " -> " << statusName(status) << std::endl;
            waiting = true;
        }
        cv.wait(lock);
    }
}

void Banker::release(int process, std::ostream& log) {
    {
        std::lock_guard<std::mutex> lock(m);
        checkProcess(process);
        for (std::size_t j = 0; j < avail.size(); ++j) {
            avail[j] += alloc[process][j];
            alloc[process][j] = 0;
            max[process][j] = 0;
        }
        log << "P" << process << " finished, available: " << toString(avail) << std::endl;
    }
    cv.notify_all();
}

std::vector<int> Banker::needLocked(int process) const {
    std::vector<int> need(avail.size());
    for (std::size_t j = 0; j < avail.size(); ++j) {
        need[j] = max[process][j] - alloc[process][j];
    }
    return need;
}

bool Banker::isSafeLocked(std::vector<int>& order) const {
    std::vector<int> work = avail;
    std::vector<bool> finished(max.size(), false);
    order.clear();

    bool progress = true;
    while (progress) {
        progress = false;
        for (std::size_t i = 0; i < max.size(); ++i) {
            if (!finished[i] && lessOrEqual(needLocked(static_cast<int>(i)), work)) {
                for (std::size_t j = 0; j < work.size(); ++j) {
                    work[j] += alloc[i][j];
                }
                finished[i] = true;
                order.push_back(static_cast<int>(i));
                progress = true;
            }
        }
    }
    return order.size() == max.size();
}

RequestStatus Banker::tryRequest(int process, const std::vector<int>& req) {
    if (req.size() != avail.size()) {
        throw std::invalid_argument("Banker: wrong request size");
    }
    for (int v : req) {
        if (v < 0) {
            throw std::invalid_argument("Banker: negative request");
        }
    }
    if (!lessOrEqual(req, needLocked(process))) {
        return RequestStatus::ExceedsNeed;
    }
    if (!lessOrEqual(req, avail)) {
        return RequestStatus::NoResources;
    }

    for (std::size_t j = 0; j < avail.size(); ++j) {
        avail[j] -= req[j];
        alloc[process][j] += req[j];
    }
    std::vector<int> order;
    if (isSafeLocked(order)) {
        return RequestStatus::Granted;
    }
    for (std::size_t j = 0; j < avail.size(); ++j) {
        avail[j] += req[j];
        alloc[process][j] -= req[j];
    }
    return RequestStatus::Unsafe;
}

void Banker::checkProcess(int process) const {
    if (process < 0 || process >= static_cast<int>(max.size())) {
        throw std::out_of_range("Banker: no process P" + std::to_string(process));
    }
}
