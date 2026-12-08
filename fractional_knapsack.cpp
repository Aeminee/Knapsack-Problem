#include "fractional_knapsack.h"

#include <algorithm>
#include <chrono>

using namespace std;

static const char* FRACTIONAL_ALGO_IDS[] = {
    "fractional-value",
    "fractional-weight",
    "fractional-ratio"
};

FractionalResult fractionalGreedy(const Instance& inst, FractionalStrategy strategy,
                                  Run& run) {
    FractionalResult result;
    if (strategy < FRACTIONAL_HIGHEST_VALUE || strategy >= FRACTIONAL_STRATEGY_COUNT) {
        result.status = ST_ERROR;
        result.note = "unknown fractional strategy";
        return result;
    }

    result.algo = FRACTIONAL_ALGO_IDS[strategy];
    vector<int> order;
    order.reserve(inst.items.size());
    for (size_t i = 0; i < inst.items.size(); i++) {
        const Item& item = inst.items[i];
        if (item.weight == 0) {
            if (item.value > 0) {
                result.selections.push_back({(int)i, 1.0L});
                result.value += (long double)item.value;
            }
        } else {
            order.push_back((int)i);
        }
    }

    sort(order.begin(), order.end(), [&](int a, int b) {
        const Item& x = inst.items[a];
        const Item& y = inst.items[b];
        if (strategy == FRACTIONAL_HIGHEST_VALUE) {
            if (x.value != y.value) return x.value > y.value;
            if (x.weight != y.weight) return x.weight < y.weight;
        } else if (strategy == FRACTIONAL_LOWEST_WEIGHT) {
            if (x.weight != y.weight) return x.weight < y.weight;
            if (x.value != y.value) return x.value > y.value;
        } else {
            long double xRatio = (long double)x.value / (long double)x.weight;
            long double yRatio = (long double)y.value / (long double)y.weight;
            if (xRatio != yRatio) return xRatio > yRatio;
        }
        return a < b;
    });

    long double remaining = (long double)inst.W;
    result.nodes = (ll)inst.items.size();
    for (int itemIndex : order) {
        if (chrono::steady_clock::now() >= run.deadline) {
            result.status = ST_TIMEOUT;
            result.note = "time limit exceeded";
            result.value = 0;
            result.selections.clear();
            return result;
        }
        const Item& item = inst.items[itemIndex];
        if (item.value <= 0) continue;

        if (remaining <= 0) break;

        long double fraction = min(1.0L, remaining / (long double)item.weight);
        result.selections.push_back({itemIndex, fraction});
        result.value += (long double)item.value * fraction;
        remaining -= (long double)item.weight * fraction;
        if (remaining < 0) remaining = 0;
    }
    result.memBytes = order.capacity() * sizeof(int) +
                      result.selections.capacity() * sizeof(FractionalSelection);
    return result;
}
