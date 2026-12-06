#include "knapsack_algorithms.h"
#include <algorithm>
#include <limits>
#include <new>
#include <queue>
#include <vector>

struct DfsFrame {
    int i;
    ll cap, val;
    vector<int> taken;
};

Result knapsackDfsIter(const Instance& inst, Run& run) {
    Result r; r.algo = "dfs-iter";
    vector<DfsFrame> st;
    st.push_back({0, inst.W, 0, vector<int>()});
    ll best = -1, nodes = 0;
    vector<int> bestItems;
    size_t maxStack = 1;

    while (!st.empty()) {
        DfsFrame f = st.back();
        st.pop_back();
        if ((++nodes & 0xFFFF) == 0 && run.tick()) {
            r.status = ST_TIMEOUT;
            r.nodes = nodes;
            return r;
        }
        if (f.i == (int)inst.items.size()) {
            if (f.val > best) { best = f.val; bestItems = f.taken; }
            continue;
        }
        const Item& it = inst.items[f.i];
        st.push_back({f.i + 1, f.cap, f.val, f.taken});
        if (it.weight <= f.cap) {
            st.push_back({f.i + 1, f.cap - it.weight, f.val + it.value, f.taken});
            st.back().taken.push_back((int)f.i);
        }
        if (st.size() > maxStack) maxStack = st.size();
    }
    r.value = best;
    r.items = bestItems;
    r.nodes = nodes;
    run.maxStack = (ll)maxStack;
    r.memBytes = maxStack * (sizeof(DfsFrame) + 8 * inst.items.size());
    return r;
}
