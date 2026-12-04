# Final project design log

Author: Noah
P2/P3 code: my own project files.
Tools: I used Codex for code review only, and Claude Opus 5.5 to ask review questions. I built and tested on macOS with CMake and AppleClang. I used Docker Desktop on my Mac to run the Linux build and tests in Ubuntu 24.04 with GCC 13.3. The Linux build used AddressSanitizer and UndefinedBehaviorSanitizer with warnings treated as errors. All four ctest groups passed on macOS and Linux.

I wrote the review questions and answers in [structures-review.md](structures-review.md).

## 1. LRU cache

I use a hash map to find each node and a doubly linked list to track recent use. A hit moves its node to the head. Both steps take expected O(1) time. When I evict the tail, I erase its map entry before deleting the node because its key is stored there. If it was the only node, both list pointers become null.

For a middle-node hit, I connect the old previous node to the old next node, then connect the old next node back to the previous one. I set the hit node's `prev` to null and its `next` to the old head, then point the old head back to it and update `head_`. The tail stays where it was. When `put` evicts, I move `tail_` to its previous node and clear that node's `next`. I erase the map entry while the victim key is still available, then delete it. The new node points to the old head, the old head points back to it, and `head_` changes. If the list was empty, I also set `tail_`. These are a fixed number of pointer changes, whatever the list size.

## 2. Heap and top_k

My heap stores values in a vector. Sift-up swaps a new value with its parent while it is smaller. Sift-down moves the last value to the root, then swaps it with the smaller child. For `[1, 3, 5, 4, 6]`, pushing 2 swaps it with 5 and stops at 1. Popping 1 moves 6 to the root, then swaps it with 3 and 4.

`top_k` keeps at most k values, so its work is O(n log k) and its extra space is O(k). The min-heap root is the smallest of the current largest candidates. I timed 100,000 seeded integers with k = 10: `top_k` took 5,290 microseconds and sorting took 7,177. That is one local run, not a general benchmark.

## 3. BST height

I inserted ids 1 through 1,000 in order and got height 1,000. With the same ids shuffled using seed 309, height was 28. Ordered inserts make a chain, so `find` can take O(n). An AVL tree would rotate after updates and keep height, and lookup, at O(log n).

## 4. DFS colors

For `a>b, a>c, b>d, c>d`, DFS finishes `d`, then `b`, then `c`, then `a`. The output is `{d, b, c, a}`. Gray means a node is on the current path. Black means its requirements are done. In the diamond, the second visit to `d` finds a black node, not a cycle.

For `a>b, a>c, c>a`, `b` is already finished when DFS follows `c` back to gray `a`. The cycle is `a -> c -> a`.

## 5. Inverted index timing

I made documents with group and value words, adding `needle` to every hundredth document. I built the index first, then averaged 20 searches for `needle group7` on my Mac with sanitizers enabled.

| Documents | SkillIndex | linear_search |
|---:|---:|---:|
| 100 | 27.29 us | 1,327.45 us |
| 1,000 | 81.30 us | 12,897.36 us |
| 5,000 | 245.77 us | 64,744.58 us |

Both searches returned the same results. The index reads postings for query words. `linear_search` retokenizes every document each time. A common word can still have a long posting list, so these results depend on the query and test data.

## 6. Threat model

My policy chain checks an allowlist, blocks configured command patterns, asks before selected programs, and limits allowed requests over time. It can reject configured commands, but it does not restrict an allowed interpreter. Allowing `python3` does not make `python3 -c ...` safe. This harness simulates command results and is not an operating-system sandbox.

## 7. Design change

I would replace the plain BST with an AVL tree if I used this beyond the assignment. My ordered insert test reached height 1,000, so lookup can become a full scan. The assignment asks for an unbalanced BST, so I kept it. Rotations would be my next change if the tree grew and predictable lookup time mattered.
