# Final project design log

Author: Noah
P2/P3 code: my own project files.
Tools: Codex helped with code review, and Claude Opus 5.5 was used to ask review questions. CMake and AppleClang built the project. ctest ran the test suites.

## 1. LRU cache

The cache uses a hash map from each key to its node, plus a doubly linked list ordered from most recently used at `head_` to least recently used at `tail_`. The map finds a node in expected O(1), and the list can move or unlink that known node with a fixed number of pointer changes.

On a `get` hit for a middle node `n`, `unlink` makes `n->prev->next` point to `n->next` and makes `n->next->prev` point to `n->prev`. Then `push_front` sets `n->prev` to null and `n->next` to the old head, sets the old head's `prev` to `n`, and updates `head_` to `n`. The tail does not move in this case.

When `put` evicts the tail, the old tail's previous node becomes the new `tail_`, and its `next` becomes null. If it was the only node, both `head_` and `tail_` become null. The code erases the victim's map entry before deleting it because the key lives inside that node. The new node then gets `prev = nullptr` and `next = head_`. The old head's `prev` points to it, `head_` moves to it, and an empty list also sets `tail_` to it. Each operation does a fixed amount of list work, so both are expected O(1), based on average O(1) hash lookup.

## 2. Heap and top_k

`MinHeap` stores values in a vector. Sift-up compares a new value with its parent and swaps upward while it is smaller. Sift-down moves the last value to the root, then swaps with the smaller child until the heap property is restored. For example, `top_k({5, 1, 9, 3, 7}, 2)` keeps 5 and 1, replaces 1 with 9, skips 3, and replaces 5 with 7. The min-heap root is the weakest of the current best two, so it is the threshold to beat. Popping returns the kept values smallest-first, then reversing makes the result largest-first.

The heap never holds more than `k` elements. Each input value causes at most one O(log k) insertion or replacement, so the total is O(n log k), with O(k) extra space. Sorting all n inputs would be O(n log n). In one local run on 100,000 seeded integers with `k = 10`, `top_k` took 5,290 microseconds and full sort took 7,177 microseconds. This is one run, not a general benchmark.

## 3. BST height

Inserting ids 1 through 1,000 in order gave height 1,000. Shuffling the same ids with seed 309 gave height 28. These are from the `bst_height_sequential_and_shuffled` test on my Mac build. Increasing ids always go right, so the unbalanced tree becomes a chain. `find` can then visit all n nodes, which is O(n). AVL rotations would keep the height O(log n), making lookup more predictable.

## 4. Three colors in DFS

On the diamond `a>b, a>c, b>d, c>d`, DFS marks `a`, then `b`, then `d` gray as each enters the current path. `d` has no requirements, so it turns black and is appended. Then `b` turns black. DFS visits `c`, which reaches black `d` and skips it because that dependency is already finished. The final post-order is `{d, b, c, a}`.

Gray means a node is on the current path, so an edge back to gray is a cycle. Black means its requirements are done. With only visited/not-visited colors, the second visit to `d` in the diamond could be mistaken for a cycle. For `a>b, a>c, c>a`, `b` is already black when DFS finds the edge back to gray `a`, so the cycle message is `cycle: a -> c -> a`, with no `b`.

## 5. Inverted index timing

I generated documents with a group and value word, adding `needle` to every hundredth document. The query was `needle group7`. I built the index before timing and ran each search 20 times. These are average microseconds per query from the local AppleClang build with project sanitizers enabled.

| Documents | SkillIndex search | linear_search |
|---:|---:|---:|
| 100 | 27.29 us | 1,327.45 us |
| 1,000 | 81.30 us | 12,897.36 us |
| 5,000 | 245.77 us | 64,744.58 us |

Both methods return the same results in the timing test. The index gets slower as its posting lists grow, but it only visits entries for the query words. `linear_search` retokenizes every document for every query, so its time grows with the full collection. The numbers depend on this query, generated text, machine, and sanitizer build.

## 6. Threat model

The default policy chain checks the program against an allowlist, blocks configured command text patterns, asks before selected programs, and limits the number of allowed requests in a time window. This can catch mistakes and reject commands the configuration explicitly disallows. It does not constrain what an allowed interpreter can do, so allowing `python3` does not make `python3 -c ...` safe. In this harness, command results are simulated, and the policy chain is not an operating-system sandbox.

## 7. Design change

If this tree were used beyond the assignment, I would replace the plain BST with an AVL tree. The measurement shows why: ordered inserts made height 1,000, compared with 28 for the shuffled input, so ordinary `find` can degrade to a full scan. The assignment asks for an unbalanced BST for the core part, so I kept that behavior. Rotations would be my next change if memory counts could grow and predictable lookup time mattered.
