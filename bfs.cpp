#include "knapsack_algorithms.h"
#include <algorithm>
#include <limits>
#include <new>
#include <queue>
#include <vector>

struct BfsState {
    int i;
    ll cap, val;
    vector<int> taken;
};

Result knapsackBfs(const Instance& inst, Run& run) {
    Result r; r.algo = "bfs";
    queue<BfsState> q;
    q.push({0, inst.W, 0, vector<int>()});
    ll best = -1, nodes = 0;
    vector<int> bestItems;
    size_t maxQueue = 1;

    size_t stateBytes = sizeof(BfsState) + 8 * inst.items.size();
    size_t avail = memAvailable();
    size_t qLimit = avail ? avail / stateBytes / 2 : (size_t)20000000;

    while (!q.empty()) {
        BfsState s = q.front();
        q.pop();
        if ((++nodes & 0xFFFF) == 0 && run.tick()) {
            r.status = ST_TIMEOUT;
            r.nodes = nodes;
            return r;
        }
        if (s.i == (int)inst.items.size()) {
            if (s.val > best) { best = s.val; bestItems = s.taken; }
            continue;
        }
        const Item& it = inst.items[s.i];
        q.push({s.i + 1, s.cap, s.val, s.taken});
        if (it.weight <= s.cap) {
            q.push({s.i + 1, s.cap - it.weight, s.val + it.value, s.taken});
            q.back().taken.push_back((int)s.i);
        }
        if (q.size() > maxQueue) maxQueue = q.size();
        if (q.size() > qLimit) {
            r.status = ST_OOM;
            r.note = "queue would need about " + fmtBytes(q.size() * stateBytes);
            return r;
        }
    }
    r.value = best;
    r.items = bestItems;
    r.nodes = nodes;
    run.maxQueue = (ll)maxQueue;
    r.memBytes = maxQueue * stateBytes;
    return r;
}
