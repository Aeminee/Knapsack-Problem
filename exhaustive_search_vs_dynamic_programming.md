## 3. Exhaustive Search versus Dynamic Programming

### Theoretical time and space complexity

Let *n* be the number of items and *W* the knapsack capacity.

| Approach | Worst-case time | Worst-case space | Reason |
|---|---:|---:|---|
| Recursive DFS | O(2^n) | O(n) | It explores include/exclude choices, keeping a recursion path and selected-item lists. |
| Iterative DFS | O(2^n) | O(n^2) in this implementation | It explores the same choices, but its stack frames copy selected-item vectors. A compact stack can reduce this to O(n). |
| BFS | O(2^n) | O(n Â· 2^n) | It may keep a whole level of search states in its queue; each state also stores selected items. |
| Top-Down DP | O(nW) time bound; up to O(nW) states | O(nW) | It memoizes subproblems. This implementation allocates the full memo table, even though it evaluates states recursively. |
| Bottom-Up DP | O(nW) | O(nW) | It fills a table for each item and capacity. |

These bounds describe worst cases. DFS and BFS may visit fewer states when items cannot fit, but their search can still grow exponentially. DP avoids repeating subproblems, although its cost grows with numeric capacity.

### Empirical execution time and memory consumption

The table below compares average recorded execution time on the same instances where all five algorithms returned checked solutions. Memory is the mean recorded memory over successful runs at that item count; those memory means are calculated over each algorithm's successful runs, so the memory columns are not restricted to the shared timing subset. Times are milliseconds; memory is MB (decimal, approximately).

| Items | Shared cases | Recursive DFS time / memory | Iterative DFS time / memory | BFS time / memory | Top-Down time / memory | Bottom-Up time / memory |
|---:|---:|---:|---:|---:|---:|---:|
| 10 | 1,000 | 0.0063 / 0.0012 | 0.0899 / 0.0008 | 0.1254 / 0.0601 | 0.0217 / 0.2037 | 0.0269 / 0.2037 |
| 20 | 290 | 0.6240 / 0.0021 | 12.1523 / 0.0019 | 24.3477 / 11.5860 | 0.1358 / 0.7668 | 0.0464 / 0.7668 |

The data broadly matches the complexity analysis. At 20 items, the breadth-first queue used far more memory and took the longest among the methods in the shared subset, consistent with its large frontier. DFS used little memory but its time grew sharply as more branches had to be explored. DP used more memory than depth-first search because it stores a table, but it was much faster than BFS and iterative DFS in the 20-item shared set. The DP table's memory also rose as item count and capacity grew.

### Maximum problem size handled within a reasonable execution time

For a clear reliability measure, â€œhandledâ€ here means **all 1,000 instances at a given item count returned a checked solution**. By that measure, recursive DFS handled 20 items; iterative DFS and BFS handled 10 items; Top-Down and Bottom-Up DP handled 100 items. At 20 items, iterative DFS solved 515 of 1,000 instances and BFS solved 290. Top-Down solved 859 of 1,000 at 150 items; Bottom-Up solved 998. Bottom-Up still returned checked solutions for 100 of 1,000 instances at 10,000 items, but that is occasional success, not reliable handling of the whole size group. The exhaustive methods were skipped above 20 items.

### Correctness of the obtained solutions

Every result counted as successful passed its recorded solution check. On the 1,290 cases where all five algorithms completed (1,000 at 10 items and 290 at 20 items), the algorithms returned the same value. Top-Down and Bottom-Up also agreed on all 7,486 instances where both returned checked solutions. Timeouts, memory errors, and skipped runs produced no solution to validate.

### Relationship between theory and measured results

The exponential search bound helps explain why exhaustive methods become unreliable as item count grows: the number of possible choices can nearly double with each added item. In the measurements, exhaustive search completed all cases at 10 items, but only some methods completed all cases at 20 items, and none were run above that size. DP's O(nW) behavior explains why it handled many more items when capacities were manageable. Its memory use and timeouts at larger sizes also match the theory: increasing *W* enlarges the DP table, so DP does not remove the capacity-related limit. These measurements illustrate the expected trends, while the exact times and success rates depend on the tested instances and configured run limits.

