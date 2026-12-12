## 4. Experimental Comparison for the Fractional Knapsack Problem

### What we tested

To see how the three strategies behave in practice, we ran each of them on 15,000 benchmark instances, for a total of 45,000 runs (recorded in the *Strategy Results* sheet). Every run passed the solution check.

| Strategy | Average time (µs) | Median time (µs) | Average value | Average gap from best |
|---|---:|---:|---:|---:|
| Highest value | 99.97 | 12.55 | 357,476.85 | 7.76% |
| Lowest weight | 117.62 | 15.70 | 345,378.43 | 8.50% |
| Value-to-weight ratio | 190.70 | 23.50 | 382,634.16 | 0.00% |

In short, the two simpler strategies are faster, but they leave value on the table.

We also compared which items each strategy picked. All three made exactly the same choice in only 1,501 instances, so in the other 13,499 at least two of them disagreed. Compared with the ratio strategy, highest value chose differently 10,409 times and lowest weight 11,990 times.

### Do the three strategies always produce the same solution?

No, and usually they dont. In only 1,501 of the 15,000 instances did all three select the same items in the same fractions.

### Which strategy produces the highest total value?

The value to weight ratio strategy. It reached the best value in all 15,000 instances, with an average of 382,634.16. Highest-value-first averaged 357,476.85, and lowest-weight-first averaged 345,378.43.

### Does highest-value-first guarantee an optimal solution?

No. It found the optimum in 6,534 instances, but on average it fell 7.76% short of the best value. In its worst case, the gap reached 87.23%.

The reason is intuitive: a very valuable item may also be very heavy, using up space that several lighter items could have filled more profitably.

### Does lowest-weight-first guarantee an optimal solution?

No. It found the optimum in only 4,551 instances, with an average gap of 8.50% and a worst case of 78.42%.

Light items fit easily, but being light does not make an item worth taking.

### Why does the value-to-weight ratio guarantee an optimal solution?

In the fractional knapsack problem, we can take any fraction of an item. What matters, then, is how much value we get from each unit of capacity.

Suppose item *i* has a better ratio than item *j*:

$$\frac{v_i}{w_i} > \frac{v_j}{w_j}$$

If a solution uses some of item *j* while part of item *i* is still available, we can swap some of *j* for the same weight of *i*. The knapsack weighs exactly as much as before, but its total value goes up. So any solution that skips a better-ratio item in favor of a worse one can be improved.

Filling the knapsack in order of decreasing ratio leaves no such improvement to make, which is why the result is optimal. This is known as an *exchange argument*.

### Do all strategies have the same theoretical complexity?

Yes. Each one sorts the items and then goes through them once.

- **Time complexity:** O(n log n)
- **Auxiliary space:** about O(n), for the sorted list and the selected items

The only difference is what they sort by.

### Is there a meaningful difference in execution time?

The ratio strategy was consistently slower, taking on average about 1.9 times as long as highest-value-first. In absolute terms, however, the difference is tiny.

| Strategy | Average, all runs (µs) | Median, all runs (µs) | Average at 10,000 items (µs) |
|---|---:|---:|---:|
| Highest value | 99.97 | 12.55 | about 793 |
| Lowest weight | 117.62 | 15.70 | about 922 |
| Value-to-weight ratio | 190.70 | 23.50 | about 1,503 |

Even with 10,000 items, the slowest strategy averaged only about 1.5 milliseconds. All three follow the same which is O(n log n) growth pattern, so this is a difference in constant factors, not in how well they scale. The extra floating-point division needed to compute the ratios likely explains part of it.

### Conclusion

Our experiments agree with the theory:

- Choosing by highest value or lowest weight can work, but neither guarantees an optimal solution.
- Choosing by value to weight ratio was optimal on every benchmark instance.
- All three strategies have the same asymptotic time and space complexity.

The ratio strategy costs a little more time, but what we get in return is well worth it: better solutions that are optimal every time.
