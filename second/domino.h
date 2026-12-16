#ifndef INC_LABA4_DOMINO_H
#define INC_LABA4_DOMINO_H
#include <cstddef>
#include <string>
#include <vector>

struct Domino {
    int left = 0;
    int right = 0;
};

std::string toString(const Domino& d);

std::vector<Domino> fullSet(int maxValue);

std::vector<Domino> randomDominoes(std::size_t size, int maxValue, int exclude, unsigned seed);

std::vector<Domino> findMissing(const std::vector<Domino>& data, int maxValue);
std::vector<Domino> findMissingParallel(const std::vector<Domino>& data, int maxValue, int threads);

#endif
