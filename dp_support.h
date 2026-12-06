#pragma once

#include "knapsack_types.h"
#include <cstdint>
#include <cstddef>
#include <limits>
#include <new>

inline bool allocDpTable(size_t cells, ll init, vector<ll>& table, string& why) {
    if (cells == 0 || cells > SIZE_MAX / sizeof(ll)) {
        why = "n*W is too large";
        return false;
    }
    size_t need = cells * sizeof(ll);
    size_t avail = memAvailable();
    if (avail && need > avail / 4 * 3) {
        why = "table would need " + fmtBytes(need);
        return false;
    }
    try { table.assign(cells, init); }
    catch (bad_alloc&) { why = "table would need " + fmtBytes(need); return false; }
    return true;
}

inline bool dpTableSize(size_t n, ll W, size_t& cells) {
    if (W < 0 || W == numeric_limits<ll>::max() ||
        (unsigned long long)W >= (unsigned long long)SIZE_MAX || n == SIZE_MAX)
        return false;
    size_t rows = n + 1;
    size_t columns = (size_t)W + 1;
    if (rows == 0 || columns == 0 || rows > SIZE_MAX / columns) return false;
    cells = rows * columns;
    return true;
}
