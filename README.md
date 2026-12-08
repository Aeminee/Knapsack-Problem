# 0/1 and Fractional Knapsack

Five exact algorithms for 0/1 Knapsack and three greedy strategies for
Fractional Knapsack. The terminal program supports comparisons, timing, and
CSV/TXT reports.

## Build

    g++ -O2 -std=c++17 -o knapsack main.cpp knapsack_support.cpp dfs_rec.cpp dfs_iter.cpp bfs.cpp dp_top_down.cpp dp_bottom_up.cpp fractional_knapsack.cpp

Each algorithm lives in its own source file. `knapsack_algorithms.h` declares the
solver functions, while `knapsack_types.h` contains the shared input, run, and
result types. `knapsack_support.cpp` provides shared memory and size-formatting
helpers. The interactive menu still lets you run one selected method or
compare all five. Add `-Wall -Wextra` if you want compiler warnings.

## Run

    ./knapsack                                      interactive menu
    ./knapsack PATH_TO_DATASET                      run every paired dataset in a folder
    ./knapsack instances_n0010.csv items_n0010.csv  run one paired dataset
    ./knapsack demo                                  run the text examples
    ./knapsack --selftest 400                        randomized algorithm check

Options:

    -t SEC     timeout per algorithm (default 0.1 seconds)
    -r N       repetitions per algorithm (default 1)
    --max-exhaustive N  run exhaustive algorithms only when n <= N (default 20)
    -o FILE    CSV output path (default results.csv; a matching results.txt is also written)
    --swap     read items as "weight value" instead of "value weight"
    -p         force the progress line (normally shown only on a terminal)
    --no-color disable colors (also respected: NO_COLOR env var)

Colors are enabled only when stdout is a terminal, so redirecting to a file
stays clean. OK = green, TIMEOUT = yellow, OUT OF MEMORY / MISMATCH = red.

For the supplied benchmark collection, pass its root folder. The program
searches nested folders for matching `instances_*.csv` and `items_*.csv` files,
joins them by `instance_id`, runs the five Part I algorithms, and writes both a
CSV data table and a tab-separated TXT report. It also runs the three
Fractional Knapsack strategies and writes `fractional_<output-name>.csv` and a
matching TXT report:

    ./knapsack "C:/path/to/knapsack_dataset_students" -o results.csv

To run just one dataset:

    ./knapsack instances_n0010.csv items_n0010.csv

The loader joins rows using `instance_id`, reads `n` and `capacity` from the
instances file, and reads each item's `item_index`, `weight`, and `profit` from
the items file. Item indices determine item order; profit is used as value by
default. `--swap` reverses the value/weight mapping.

In the interactive menu, choose `4` and enter the dataset root folder to run
both parts of the benchmark. Choose `8` to compare fractional strategies on the
current instance, or `9` to run a fractional-only folder batch.
Choose `10` to export fractional results collected from the menu.

The default batch settings favor a fast full-dataset pass: one run per
algorithm, a 0.1-second limit per run, and exhaustive search only up to 20
items. Larger exhaustive cases are explicitly marked `SKIPPED` rather than
being allowed to dominate the run. Use `-r 3` for averaged timings and raise
`--max-exhaustive` or `-t` when investigating smaller subsets in more detail.

## Input format

The parser skips comments (`#`, `//`, `;`, `%`) and accepts these layouts
(items are read as "value weight" by default, use `--swap` to invert):

    3 50            <- n W
    60 10           <- value weight, one line per item
    100 20
    120 30

    5 20            <- n W, then "id value weight" lines
    1 10 5
    ...

    5 20            <- n W, then values on one line, weights on the next
    10 40 30 50 25
    5 9 7 8 6

    5               <- n and W on two separate lines
    20
    10 5
    ...

    20              <- capacity alone, then the item lines
    10 5
    ...

If the value/weight order looks wrong (some weights exceed W but no value
does), the program prints a note suggesting `--swap` instead of failing
silently. `example.txt` is the classic 3-item instance (optimum 220).
The `demo/` files are generated test data so you can run everything before
the course benchmark files arrive - put your real files in a folder and use
batch mode on it.

## What is printed

Per instance, a table with all five algorithms side by side: status, optimal
value, check against the reference, average time over the repetitions,
estimated extra memory, and the number of decision nodes explored (DP: cells
computed). The reference is dp-bottom (tabulation is exact); if it cannot run,
dp-top, then any algorithm that finished, is used. OK / MISMATCH is printed
per row. Item lists are verified against the instance (weight <= W, sum of
values == reported value) before being shown.

Statuses include TIMEOUT, OUT OF MEMORY, and SKIPPED. Exhaustive algorithms
above the configured item limit and top-down DP instances beyond its safe
recursion depth are marked SKIPPED with a reason. The BFS queue and DP tables
are checked against available memory before allocation; allocation failures
are also reported. An unfinished run reports no value.

At the end of a batch run, a summary computed from the actual results:
largest instance solved per algorithm, value agreement, dfs-iter vs dfs-rec
time ratio, DFS vs BFS memory ratio, where exhaustive search becomes
impractical, DP speedup over exhaustive search, and what happens when W is
very large. Both output files contain one row per algorithm per instance, including
status, correctness check, reference value, selected item indices (0-based),
runs, average time in microseconds, nodes, memory, and any timeout/skip note.

## The five algorithms (what to say at the defense)

All five explore/encode the same decision tree: item i is either excluded or
included (if it fits). The only difference is how the tree is explored.

**dfs-rec** - recursive exhaustive search. `solve(i, cap)` leaves item i out,
then takes it if `w[i] <= cap`, recursing on i+1. The best value seen at the
leaves is kept together with the current path (a small vector, pushed/popped
around the "include" call) so the selected items come straight out of the
recursion. Time O(2^n) nodes, O(n) memory for the call stack - the tree is
explored depth-first, so at any moment only one path from the root is alive.

**dfs-iter** - the same tree, but the recursion is replaced by an explicit
stack of frames `{i, cap, val, taken}`. Popping a frame and pushing its two
children (exclude first, include second, so "include" is processed first)
simulates the recursion. Each frame copies the list of items taken from the
root - that is what makes reconstruction trivial but also what makes it
slower than the recursive version (heap allocations for every push), even
though both expand exactly the same O(2^n) nodes. Stack size stays O(n).

**bfs** - same tree explored level by level with a queue. Each state
`{i, cap, val, taken}` at level i is expanded into its two children of
level i+1. The queue therefore holds a whole level: up to 2^i states, i.e.
O(2^n) memory in the worst case, while DFS only holds O(n) frames. This is
the DFS-vs-BFS memory answer in one sentence. bfs also detects (early,
via MemAvailable) when the next pushes would eat the RAM and reports
OUT OF MEMORY.

**dp-top** - top-down dynamic programming (recursion + memoization).
State: `f(i, c)` = best value reachable using items i..n-1 with capacity c.
Base case: `f(n, c) = 0`. Recurrence: `f(i, c) = f(i+1, c)` if `w[i] > c`,
else `max(f(i+1, c), v[i] + f(i+1, c - w[i]))`. Each state is computed once
and stored in an `(n+1) x (W+1)` table initialized to -1, so the O(2^n) tree
collapses to at most n*(W+1) distinct states. The selected items are read
back by walking from (0, W): item i is taken iff `v[i] + f(i+1, c-w[i]) >
f(i+1, c)`. Time O(n*W), space O(n*W).

**dp-bottom** - the same recurrence filled iteratively (tabulation).
Table `dp[i][c]` = best value using the first i items with capacity c,
base case `dp[0][c] = 0`, and the row i is filled from row i-1 with the
recurrence above. The selected items are found by walking the table
backwards: row i differs from row i-1 exactly where item i-1 was taken.
Time O(n*W), space O(n*W). Same complexity as dp-top, but no recursion
overhead and every reachable state is computed (that is why dp-top can be
faster when few states are actually reachable, and slower otherwise - check
the "nodes" column).

Complexity table (n items, capacity W):

    algorithm   time      extra memory
    dfs-rec     O(2^n)    O(n)             (call stack)
    dfs-iter    O(2^n)    O(n)             (explicit stack)
    bfs         O(2^n)    O(2^n)           (one level in the queue)
    dp-top      O(n*W)    O(n*W)           (memo table)
    dp-bottom   O(n*W)    O(n*W)           (dp table)

Notes you will likely be asked about:

- All algorithms must agree on the value: they solve the same problem
  exactly. They may return different item lists when several selections
  reach the same optimal value (the program detects and prints that case).
- Exhaustive search doubles with each item: n=25 is ~33M nodes, n=30 is ~1G.
  DP cost grows with n*W instead, so it wins as soon as n is large - but a
  very large W makes the table bigger than RAM (demo_largeW.txt: 30.5 GB),
  which is the DP weakness worth mentioning.
- The timeout is checked every 65536 nodes/rows inside every algorithm, so
  a run never hangs; a timed-out run reports TIMEOUT with no value.

## Fractional Knapsack strategies

- **fractional-value** sorts by value descending.
- **fractional-weight** sorts by weight ascending.
- **fractional-ratio** sorts by value/weight descending; this strategy is
  optimal for Fractional Knapsack.

Each result reports its total value and selected items as `index:fraction`
(0-based item indices). Values and fractions are written with six decimal
places. The first two strategies are heuristics and are not guaranteed optimal.
All three sort the items, so their worst-case time is O(n log n); they use
O(n) auxiliary memory for the sorted order and selected-item list.

## Files

    main.cpp             input, menu, benchmarking, and reporting
    fractional_knapsack.cpp / .h  fractional greedy strategies and result types
    knapsack_types.h     shared input, run, and result types
    example.txt          tiny hand-checkable instance (optimum 220)
    demo/                generated instances n=15..27 + a huge-W one
    sample_output.txt    a real captured session (batch + menu + progress)
    results_sample.csv   the CSV produced by the sample batch run
