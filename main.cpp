#include <cstdlib>
#include <iostream>
#include "first/first.h"
#include "second/second.h"
#include "third/third.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <task number> [args...]" << std::endl;
        return 1;
    }

    switch (std::atoi(argv[1])) {
        case 1:
            return runFirst(argc, argv);
        case 2:
            return runSecond(argc, argv);
        case 3:
            return runThird(argc, argv);
        default:
            std::cerr << "unknown task: " << argv[1] << std::endl;
            return 1;
    }
}
