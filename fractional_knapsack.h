#pragma once

#include "knapsack_types.h"

struct FractionalSelection {
    int itemIndex;
    long double fraction;
};

struct FractionalResult {
    string algo;
    Status status = ST_OK;
    long double value = 0;
    vector<FractionalSelection> selections;
    double avgUs = 0;
    int runs = 0;
    ll nodes = 0;
    size_t memBytes = 0;
    string note;
};

enum FractionalStrategy {
    FRACTIONAL_HIGHEST_VALUE,
    FRACTIONAL_LOWEST_WEIGHT,
    FRACTIONAL_HIGHEST_RATIO,
    FRACTIONAL_STRATEGY_COUNT
};

FractionalResult fractionalGreedy(const Instance& inst, FractionalStrategy strategy,
                                  Run& run);
