#pragma once

#include "knapsack_types.h"

Result knapsackDfsRec(const Instance& inst, Run& run);
Result knapsackDfsIter(const Instance& inst, Run& run);
Result knapsackBfs(const Instance& inst, Run& run);
Result dpTopDown(const Instance& inst, Run& run);
Result dpBottomUp(const Instance& inst, Run& run);
