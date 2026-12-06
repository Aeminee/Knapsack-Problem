#include "knapsack_algorithms.h"
#include "dp_support.h"
#include <algorithm>
#include <limits>
#include <new>
#include <queue>
#include <vector>

Result dpBottomUp(const Instance& inst, Run& run) {
    Result r; r.algo = "dp-bottom";
    size_t n = inst.items.size();
    size_t cells = 0;
    if (!dpTableSize(n, inst.W, cells)) {
        r.status = ST_OOM; r.note = "n*W is too large"; return r;
    }
    size_t rowLen = (size_t)inst.W + 1;
    vector<ll> dp;
    string why;
    if (!allocDpTable(cells, 0, dp, why)) {
        r.status = ST_OOM; r.note = why; return r;
    }

    ll nodes = 0;
    bool aborted = false;
    for (size_t i = 1; i <= n && !aborted; i++) {
        const Item& it = inst.items[i - 1];
        ll* cur  = &dp[i * rowLen];
        ll* prev = &dp[(i - 1) * rowLen];
        for (ll c = 0; c <= inst.W; c++) {
            if ((++nodes & 0xFFFF) == 0 && run.tick()) { aborted = true; break; }
            ll best = prev[c];
            if (it.weight <= c) {
                ll take = it.value + prev[c - it.weight];
                if (take > best) best = take;
            }
            cur[c] = best;
        }
    }
    if (aborted || run.timedOut) { r.status = ST_TIMEOUT; r.nodes = nodes; return r; }

    vector<int> sel;
    ll c = inst.W;
    for (size_t i = n; i >= 1; i--) {
        if (dp[i * rowLen + c] != dp[(i - 1) * rowLen + c]) {
            sel.push_back((int)(i - 1));
            c -= inst.items[i - 1].weight;
        }
    }
    reverse(sel.begin(), sel.end());

    r.value = dp[n * rowLen + inst.W];
    r.items = sel;
    r.nodes = nodes;
    r.memBytes = dp.size() * sizeof(ll);
    return r;
}

struct Config {
    double timeoutSec = 0.1;
    int repeats = 1;
    int maxExhaustiveN = 20;
    bool progress = false;
    bool swapOrder = false;
    string csvPath = "results.csv";
};
