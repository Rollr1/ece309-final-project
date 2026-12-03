# Final project design log (review draft)

Author: Noah
P2/P3 code: starter project files. 

This draft covers the first two work blocks. Sections 3, 4, 5 and 7 need results from later work before this becomes the final 700 to 1,000 word log.

## 1. LRU cache: why `get` and `put` are O(1)

The cache uses two structures: an `unordered_map` from key to node, and a doubly linked list running from most recently used at the head to least recently used at the tail. The map finds a node in expected O(1) time, and since each node already points to its neighbors, moving it or evicting it from the list is O(1) too. I wrote the list by hand instead of using `std::list` so the pointer updates the assignment asks about are visible in the code.

On a hit for a middle node `n`, `get` looks `n` up in the map and calls `move_to_front`, which first calls `unlink`: `n->prev->next` becomes `n->next`, and `n->next->prev` becomes `n->prev`. Then `push_front` sets `n->prev` to null, points `n->next` at the old head, sets the old head's `prev` to `n`, and makes `n` the new `head_`. The tail stays put for a middle node. That's a fixed number of pointer writes no matter how many entries are cached.

When `put` gets a new key and the cache is full, the tail is evicted. The code unlinks it, erases its key from the map while the node still exists, and only then deletes it; doing it in the other order would read the key out of freed memory. Then it allocates the new node, pushes it to the head, and adds it to the map. Updating an existing key just replaces the value and moves that node to the head, with no eviction. A capacity of zero returns before allocating anything. All of this is expected O(1), with the usual caveat that `unordered_map` lookups are O(1) on average.

## 2. Heap and `top_k`

`MinHeap` stores its elements in a vector. `push` appends and swaps the new element up while the comparator says it should come before its parent. `pop` saves the root, moves the last element to index 0, shrinks the vector, and sifts down toward the smaller child. Calling `top` or `pop` on an empty heap throws `std::out_of_range`. Every comparison goes through the comparator, so callers can pass a custom ordering and the stored type doesn't need `operator<`.

`top_k` keeps at most `k` items in a min-heap. The root is the weakest of the current best `k`, so an item that doesn't beat it is thrown away in O(1), and one that does replaces the root in O(log k). For `n` items that's O(n log k) time and O(k) extra space. On my macOS sanitizer build, the test with 100,000 seeded random integers took 5,290 microseconds for `top_k` with `k = 10` and 7,177 microseconds for a full sort. That's a single run on one machine, so it only shows the expected direction for this input.

## 3. BST height

I inserted ids 1 through 1,000 in order and got a height of 1,000. With the same ids shuffled using seed 309, the height was 28. These numbers came from the `bst_height_sequential_and_shuffled` test on my Mac build. The shuffled result can vary with the C++ library's shuffle implementation, so 28 is just the measurement from this run.

The ordered inserts always go to the right because each new id is larger than the last one. That makes the tree act like a linked list, so `find` can check every node and take O(n) time. Shuffling makes the shape less lopsided for this input, but it does not guarantee a balanced tree. An AVL tree would rotate after inserts and removes to keep the height around O(log n), which would make the lookup time more predictable.

## 4. Three colors in DFS (pending)

Add the diamond-graph example and explain why a gray node means "on the current path" while a black node means "fully processed."

## 5. Inverted index versus linear scan (pending)

Add the query timings for 100, 1,000 and 5,000 documents once SkillIndex and its timing test are done.

## 6. Threat model

The policy chain can reject commands whose program isn't on the allowlist, block command lines containing configured substrings, ask for confirmation before selected programs, and cap how many commands run in a time window. That cuts down on accidental or explicitly banned commands. It does nothing about an interpreter that is allowed: if `python3` is on the allowlist, `python3 -c ...` can do anything the interpreter and environment permit. So the chain is a guardrail on command requests, and it shouldn't be mistaken for a sandbox around arbitrary code.

## 7. Design change (pending)

Describe one design decision I'd change after finishing the remaining data structures and integration work, with the implementation or test evidence behind it.
