# Dynamic Programming Comparison

## Benchmark method and results

The benchmark includes 1,000 runs per algorithm and item-count setting. Each run records the instance, capacity, algorithm, run status, solution check, returned value, execution time, explored nodes, and memory use. Execution times below are converted from microseconds to milliseconds. A solution is treated as valid when its run status and solution check are both `OK`.

Across all instances where both DP implementations returned valid solutions, their values agreed: **7,486 comparable instances and zero mismatches**. The value checks for the five algorithms also agreed on the 1,290 instances where all five completed (1,000 instances with 10 items and 290 with 20 items).

The following timing comparison uses only instances that all five approaches solved successfully. It reports the mean recorded time for those same instances, so the methods are compared on a shared set. Times are in milliseconds.

| Items | Shared instances | Recursive DFS | Iterative DFS | BFS | Top-Down DP | Bottom-Up DP |
|---:|---:|---:|---:|---:|---:|---:|
| 10 | 1,000 | 0.0063 | 0.0899 | 0.1254 | 0.0217 | 0.0269 |
| 20 | 290 | 0.6240 | 12.1523 | 24.3477 | 0.1358 | 0.0464 |

In this shared set, recursive DFS was fastest at 10 items. At 20 items, Bottom-Up DP was fastest, followed by Top-Down DP; the exhaustive methods took longer. All three exhaustive algorithms were skipped above 20 items, so there is no shared timing comparison at larger sizes.

## Do both implementations always return the same optimal value?

For each instance where both DP methods returned a checked, valid solution, yes: they returned the same value in all 7,486 comparable cases. An instance where a method timed out, ran out of memory, or was skipped has no returned result to compare. On the 1,290 instances where all five algorithms completed, all five returned the same checked value.

## What are the advantages and limitations of memoization and tabulation?

**Top-Down DP (memoization)** evaluates a state when it is reached, then saves its result. It can avoid work on states that are never needed and its recursive structure closely follows the recurrence. Recursion adds function-call overhead and uses the call stack. Top-Down was skipped at item counts above 1,000.

**Bottom-Up DP (tabulation)** calculates states iteratively in an order that avoids recursion and its stack limit. It makes the computation order predictable, but the implementation may fill and store many states whether or not they are needed. The recorded memory use grows substantially with problem size, and many large-instance runs ended with timeouts or memory errors.

## Is one implementation consistently faster than the other?

No. On the all-five shared instances, Top-Down averaged 0.0217 ms and Bottom-Up 0.0269 ms at 10 items, while at 20 items Bottom-Up averaged 0.0464 ms and Top-Down 0.1358 ms. Across all successful runs, Top-Down was faster at 10, 250, and 650 items; Bottom-Up was faster at 20, 30, 50, 75, 100, 150, 400, and 1,000 items. The larger-size averages come from only the runs that completed and should be read alongside the completion rates, which fall sharply at those sizes.

## How does the knapsack capacity affect execution time and memory consumption?

For a two-dimensional knapsack DP table, the number of states is proportional to **(n + 1) × (W + 1)**, where *n* is the item count and *W* is the capacity. A larger capacity means more states to calculate and store, so execution time and memory use generally increase. Top-Down may save resources when it reaches only part of the state space; Bottom-Up computes the table iteratively.

Capacity (*W*) and memory were recorded for each run. For Bottom-Up, the mean memory among successful runs rises from about 204 KB at 10 items to about 18.1 MB at 100 items and about 90.8 MB at 250 items. These rows group by item count, and capacity varies between instances, so they show combined benchmark growth rather than the isolated effect of changing capacity alone.

## Why can dynamic programming solve larger instances than exhaustive search?

Exhaustive search considers item subsets and can require work proportional to **2^n**. Dynamic programming stores and reuses answers to repeated subproblems; its usual time cost for this table-based approach is proportional to **nW**. When capacity is manageable, avoiding repeated subset exploration lets DP solve more items. All three exhaustive methods were skipped above 20 items, while Bottom-Up returned checked solutions on some instances up to 10,000 items. At those largest sizes, however, only 100 of 1,000 runs succeeded.

## Does dynamic programming always perform efficiently when the capacity becomes very large?

No. Knapsack DP is **pseudo-polynomial**: its work and table size depend on the numeric capacity, not just on the number of bits used to write it. A very large capacity can require too many states, leading to long execution times or memory exhaustion. The benchmark shows substantial timeouts and memory errors at large item counts; it does not demonstrate that DP will remain efficient for arbitrarily large capacities. Top-Down also has the item-count skip limit, while Bottom-Up completed some runs through 10,000 items.
