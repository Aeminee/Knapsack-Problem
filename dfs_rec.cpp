#include "knapsack_algorithms.h"
#include <algorithm>
#include <limits>
#include <new>
#include <queue>
#include <vector>

static void dfsRec(const vector<Item>& it, int i, ll cap, ll cur,
                   vector<int>& curItems, ll& best, vector<int>& bestItems,
                   Run& run, ll& nodes) {
    if (run.timedOut) return;
    if ((++nodes & 0xFFFF) == 0 && run.tick()) return;
    if (i == (int)it.size()) {
        if (cur > best) { best = cur; bestItems = curItems; }
        return;
    }
    dfsRec(it, i + 1, cap, cur, curItems, best, bestItems, run, nodes);
    if (it[i].weight <= cap) {
        curItems.push_back(i);
        dfsRec(it, i + 1, cap - it[i].weight, cur + it[i].value, curItems, best, bestItems, run, nodes);
        curItems.pop_back();
    }
}

Result knapsackDfsRec(const Instance& inst, Run& run) {
    Result r; r.algo = "dfs-rec";
    ll best = -1, nodes = 0;
    vector<int> curItems, bestItems;
    dfsRec(inst.items, 0, inst.W, 0, curItems, best, bestItems, run, nodes);
    r.nodes = nodes;
    if (run.timedOut) { r.status = ST_TIMEOUT; return r; }
    r.value = best;
    r.items = bestItems;
    r.memBytes = (inst.items.size() + 2) * 96;
    return r;
}
