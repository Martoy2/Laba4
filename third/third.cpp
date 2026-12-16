#include "third.h"
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include "banker.h"

namespace {

bool readVector(std::vector<int>& v, std::size_t size) {
    v.resize(size);
    for (int& x : v) {
        if (!(std::cin >> x)) {
            return false;
        }
    }
    return true;
}

bool readMatrix(Matrix& mtx, std::size_t rows, std::size_t cols) {
    mtx.resize(rows);
    for (std::vector<int>& row : mtx) {
        if (!readVector(row, cols)) {
            return false;
        }
    }
    return true;
}

void printSafety(const Banker& banker) {
    std::vector<int> order;
    if (banker.isSafe(order)) {
        std::cout << "SAFE, sequence:";
        for (int p : order) {
            std::cout << " P" << p;
        }
        std::cout << std::endl;
    } else {
        std::cout << "UNSAFE" << std::endl;
    }
}

void processThread(Banker& banker, int process, unsigned seed) {
    std::mt19937 gen(seed);
    std::uniform_int_distribution<int> pause(1, 5);
    while (true) {
        std::vector<int> need = banker.need(process);
        std::vector<int> part(need.size(), 0);
        bool any = false;
        for (std::size_t j = 0; j < need.size(); ++j) {
            part[j] = std::uniform_int_distribution<int>(0, need[j])(gen);
            any = any || need[j] > 0;
        }
        if (!any) {
            break;
        }
        bool empty = true;
        for (int v : part) {
            empty = empty && v == 0;
        }
        if (empty) {
            part = need;
        }
        banker.requestBlocking(process, part, std::cout);
        std::this_thread::sleep_for(std::chrono::milliseconds(pause(gen)));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(pause(gen)));
    banker.release(process, std::cout);
}

void simulate(Banker& banker) {
    std::cout << "simulation:" << std::endl;
    std::random_device rd;
    std::vector<std::thread> pool;
    for (int p = 0; p < banker.processes(); ++p) {
        pool.emplace_back(processThread, std::ref(banker), p, rd());
    }
    for (std::thread& t : pool) {
        t.join();
    }
    std::cout << "all processes finished, available:";
    for (int v : banker.available()) {
        std::cout << " " << v;
    }
    std::cout << std::endl;
}

}

int runThird(int argc, char* argv[]) {
    std::size_t n = 0;
    std::size_t m = 0;
    std::vector<int> available;
    Matrix maximum;
    Matrix allocation;
    if (!(std::cin >> n >> m) || n == 0 || m == 0 || !readVector(available, m) || !readMatrix(maximum, n, m) ||
        !readMatrix(allocation, n, m)) {
        std::cerr << "error: expected <n> <m>, available, max and allocation matrices" << std::endl;
        return 1;
    }

    try {
        Banker banker(available, maximum, allocation);
        std::cout << "need:" << std::endl;
        for (int p = 0; p < banker.processes(); ++p) {
            std::cout << "P" << p << ":";
            for (int v : banker.need(p)) {
                std::cout << " " << v;
            }
            std::cout << std::endl;
        }
        std::cout << "state: ";
        printSafety(banker);

        std::string command;
        while (std::cin >> command) {
            if (command != "REQUEST") {
                std::cerr << "error: unknown query: " << command << std::endl;
                return 1;
            }
            int process = 0;
            std::vector<int> req;
            if (!(std::cin >> process) || !readVector(req, m)) {
                std::cerr << "error: REQUEST needs process and " << m << " numbers" << std::endl;
                return 1;
            }
            const RequestStatus status = banker.request(process, req);
            std::cout << "REQUEST P" << process << ":";
            for (int v : req) {
                std::cout << " " << v;
            }
            std::cout << " -> " << statusName(status);
            if (status == RequestStatus::Granted) {
                std::cout << ", state: ";
                printSafety(banker);
            } else {
                std::cout << std::endl;
            }
        }

        std::vector<int> order;
        if (argc > 2 && std::string(argv[2]) == "sim") {
            if (!banker.isSafe(order)) {
                std::cerr << "error: state is unsafe, simulation could deadlock" << std::endl;
                return 1;
            }
            simulate(banker);
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
