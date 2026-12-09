# Knapsack Execution Report: Answers

## 1. Compare the returned solutions

All successful solutions passed the validity checks: the selected items fit within the capacity and their total profit matched the reported value. Whenever multiple algorithms returned a valid solution for the same instance, their optimal values agreed. Runs that timed out, were skipped, or ran out of memory could not be compared.

## 2. Largest instances each algorithm can solve

Here, “largest solved” means the largest item count at which the algorithm returned a valid solution for at least one instance. It does not mean every instance of that size was solved.

| Algorithm | Largest size with at least one successful run |
|---|---:|
| Recursive DFS | 20 items |
| Iterative DFS | 20 items |
| BFS | 20 items |
| Top-down dynamic programming | 1,000 items |
| Bottom-up dynamic programming | 10,000 items |

In the exhaustive-search experiments, DFS and BFS also had occasional successful runs at 75 items, but they did not solve all instances at that size. All three exhaustive methods solved every instance and repetition only at 10 items.

## 3. Do the three exhaustive algorithms always return the same optimal value?

Whenever recursive DFS, iterative DFS, and BFS all returned valid solutions for the same instance, their optimal values agreed. They did not all finish on every instance, so this conclusion applies to completed, comparable runs rather than every benchmark case.

## 4. Do recursive and iterative DFS have different theoretical complexities? Why might their measured execution times differ?

No. Both DFS implementations explore the same include-or-exclude choices. In the worst case, each takes **O(2^n)** time. Their extra memory is generally **O(n)**: recursive DFS uses the function call stack, while iterative DFS stores pending states on an explicit stack.

Their measured times can still differ because of function-call overhead, stack and data-structure handling, implementation details, compiler behavior, and timing noise. In the measured small cases, recursive DFS is faster than iterative DFS, but that does not imply a different theoretical complexity.

## 5. How do DFS and BFS differ in memory consumption?

DFS follows one branch at a time and keeps track of pending branches, so its search memory is generally proportional to the search depth. BFS keeps the states waiting at the current level. That frontier can become very large, so BFS can use exponentially more memory in the worst case.

This difference is reflected in the measured small cases: BFS uses more memory than either DFS implementation.

## 6. How does the number of items affect execution time?

For exhaustive search, each item adds another include-or-exclude decision. The number of possible subsets therefore grows exponentially, roughly doubling with each added item. The exhaustive-search report shows completion becoming unreliable beyond 20 items and very few successful runs at 30 items and above.

Dynamic programming also takes longer as instances grow. Its cost depends on capacity as well as item count, since the DP table covers item and capacity combinations. A large table can also exceed available memory.

## 7. At what problem size do exhaustive search approaches become impractical?

In these experiments, exhaustive search becomes unreliable around **20 items**: not every run completed at that size. At **30 items**, most attempted runs timed out. The separate report found some successes as high as 75 items, but only for a small portion of the instances. The practical limit depends on the time limit and the instance; for this benchmark, exhaustive search is not dependable beyond about 20–30 items.
