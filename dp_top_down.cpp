#include "knapsack_algorithms.h"
#include "dp_support.h"
#include <algorithm>
#include <limits>
#include <new>
#include <queue>
#include <vector>

static ll dpTop(const vector<Item>& it, vector<ll>& memo, int i, ll c, ll W,
                Run& run, ll& nodes) {
    ll& cell = memo[(size_t)i * (W + 1) + c];
    if (cell >= 0) return cell;
    if (run.timedOut) return 0;
    if ((++nodes & 0xFFFF) == 0 && run.tick()) return 0;
    ll res;
    if (i == (int)it.size()) res = 0;
    else {
        res = dpTop(it, memo, i + 1, c, W, run, nodes);
        if (it[i].weight <= c) {
            ll take = it[i].value + dpTop(it, memo, i + 1, c - it[i].weight, W, run, nodes);
            if (take > res) res = take;
        }
    }
    cell = res;
    return res;
}

Result dpTopDown(const Instance& inst, Run& run) {
    Result r; r.algo = "dp-top";
    ll n = (ll)inst.items.size();
    ll W = inst.W;
    vector<ll> memo;
    string why;
    size_t cells = 0;
    if (!dpTableSize((size_t)n, W, cells)) {
        r.status = ST_OOM; r.note = "n*W is too large"; return r;
    }
    if (!allocDpTable(cells, -1, memo, why)) {
        r.status = ST_OOM; r.note = why; return r;
    }
    ll nodes = 0;
    ll best = dpTop(inst.items, memo, 0, W, W, run, nodes);
    if (run.timedOut) { r.status = ST_TIMEOUT; r.nodes = nodes; return r; }

    vector<int> sel;
    ll c = W;
    for (int i = 0; i < (int)n; i++) {
        const Item& it = inst.items[i];
        if (it.weight > c) continue;
        ll skip = memo[(size_t)(i + 1) * (W + 1) + c];
        ll take = it.value + memo[(size_t)(i + 1) * (W + 1) + (c - it.weight)];
        if (take > skip) { sel.push_back(i); c -= it.weight; }
    }
    r.value = best;
    r.items = sel;
    r.nodes = nodes;
    r.memBytes = memo.size() * sizeof(ll);
    return r;
}
