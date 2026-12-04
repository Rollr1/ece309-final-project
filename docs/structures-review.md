# Data structures review

These are short worked explanations for the implementation in this repo. The examples use the actual ordering rules from the project.

## Prompts asked to Claude Opus 5.5

I used Claude Opus 5.5 to ask these review questions, then wrote out examples while checking them against the code and spec.

For the Linux check, I asked Codex to build and run the project in Docker on my Mac with sanitizers enabled.

### MinHeap and top_k

- "Explain how sift-up and sift-down work in my heap, using the array `[1, 3, 5, 4, 6]` as an example."
- "Why is my `top_k` O(n log k) and not O(n log n)? Why does it use a *min*-heap to find the *largest* items?"

### LruCache

- "Walk through my `erase` when the node is the head, the tail, and the only node. Why does the order of `map_.erase` and `delete` matter?"
- "Why do I need both the hash map and the linked list? What would each operation cost with only one of them?"

### MemoryIndex (BST)

- "Explain the three removal cases in my `remove`, including what happens when the successor has a right child."
- "Why does inserting ids 1 through n in order make my tree's height n, and what does that do to `find`? How would AVL fix it?"
- "Where exactly does my code update `count_`, and how do I know it never changes on a failed insert or remove?"

### DepGraph

- "Trace my `order_from` on the diamond `a>b, a>c, b>d, c>d`, showing colors and the path at each step."
- "Why does cycle detection need three colors? Give a graph where two colors would report a false cycle."
- "Trace my code on `a>b, a>c, c>a`. Why must the message be `cycle: a -> c -> a` with no `b`?"
- "Explain how my `dependents` BFS orders results by distance, then by name, and why it terminates when the graph has cycles."

### SkillIndex

- "Explain how my inverted index answers the query 'csv table numbers' on the three documents in Appendix E."
- "How does my comparator make the smaller doc_id win ties when `top_k` itself doesn't break ties?"
- "Why is my index so much faster than `linear_search` as the number of documents grows?"

## MinHeap and top_k

### Sift-up and sift-down

`[1, 3, 5, 4, 6]` is already a valid min-heap: every parent is less than or equal to its children. If I push `2`, it gets appended at the end: `[1, 3, 5, 4, 6, 2]`. Its parent is `5`, so they swap. Now the array is `[1, 3, 2, 4, 6, 5]`. The new parent is `1`, and `2` is not smaller, so sift-up stops.

For sift-down, pop the root `1`. Move the last value, `6`, to index 0 and shrink the array: `[6, 3, 5, 4]`. The smaller child is `3`, so swap to get `[3, 6, 5, 4]`. Now `6` has child `4`, so swap again: `[3, 4, 5, 6]`. The heap property holds again. Sift-up and sift-down each follow at most one path through the tree, so they take O(log n).

### Why top_k uses O(n log k) and a min-heap

For each of the n input values, `top_k` keeps at most k candidates. A push or replacement costs O(log k), so the total is O(n log k), with O(k) extra space. Sorting all n values would cost O(n log n) and store/order values that will not be returned.

The min-heap is useful because its root is the smallest value among the current k largest. For `{5, 1, 9, 3, 7}` and `k = 2`, the heap first keeps 5 and 1. When 9 arrives, it replaces 1. The 3 is below the root 5, so it is skipped. The 7 replaces 5. The heap has `{7, 9}`. Popping gives the values from weakest to strongest, then reversing returns `{9, 7}`.

## LruCache

### Erase at the head, tail, or only node

The list is ordered from most recent at `head_` to least recent at `tail_`. `erase` finds the node in the map, unlinks it, erases its map entry, and deletes the node.

For a head node, there is no previous node, so `unlink` moves `head_` to `node->next` and clears the new head's `prev`. For a tail node, there is no next node, so it moves `tail_` to `node->prev` and clears the new tail's `next`. If it is the only node, both neighbor pointers are null, so both `head_` and `tail_` become null. Then the map entry is erased and the node is deleted.

The order matters most in `put`'s eviction path: `map_.erase(victim->key)` must happen while `victim` is alive, because the key is stored in that node. Deleting it first would make reading `victim->key` a use-after-free. In `erase`, the iterator is erased before `delete node` for the same clean lifetime order.

### Why the cache needs both structures

The hash map finds a key's node in expected O(1) time. The linked list tracks which node was used most recently and lets the code unlink or move a known node with a few pointer updates. With only the map, a cache could find values quickly but would need to scan all entries to find the least recent one. With only the list, finding a requested key would take O(n). Together they support expected O(1) lookup, refresh, and eviction.

## MemoryIndex

### The three remove cases

If the target is a leaf, the code deletes it and sets its parent's pointer to null. If it has one child, the parent's pointer is set to that child, then the target node is deleted. For example, if 30 has only a right child 40, removing 30 makes its parent point directly to 40.

If the target has two children, the code finds the smallest node in the right subtree, called the successor. It moves that record into the target node, then removes the successor from its old spot. The successor has no left child, but it can have a right child. In that case `*next = old_next->right` attaches that child where the successor used to be, so the subtree is not lost.

### Ordered ids, height, and count_

Inserting 1, 2, ..., n makes each new id larger than every id already in the tree. It keeps going down the right side, creating a chain with height n. `find` can then visit all n nodes in the worst case, so lookup is O(n). An AVL tree rotates after updates to keep the height O(log n), making lookup O(log n) in the worst case.

`insert` increments `count_` after it allocates and attaches the new node. A duplicate returns before that point. `remove` returns false as soon as the search reaches a null link. After either a one-child or two-child removal succeeds, it decrements `count_` once below the branches. `clear` sets the count to zero after freeing the nodes.

## DepGraph

### DFS on the diamond

For `a>b, a>c, b>d, c>d`, the DFS visits requirements in the order they were added. It starts with `a` gray and path `[a]`, then `b` gray with `[a,b]`, then `d` gray with `[a,b,d]`. `d` has no requirements, so it turns black, is appended, and leaves the path. Then `b` turns black. Next `c` turns gray with path `[a,c]`. Its edge to `d` sees a black node, so the already completed `d` is skipped. Finally `c` and then `a` turn black. The output is `{d, b, c, a}`.

Three colors distinguish not visited (white), on the current recursion path (gray), and fully processed (black). If a program only remembers "visited", it may call the second visit to `d` in the diamond a cycle. That is a false alarm: the edge reaches a finished node, not an ancestor on the current path.

For `a>b, a>c, c>a`, DFS finishes `b` first. It then visits `c` with path `[a,c]`. The edge from `c` back to `a` reaches a gray node, so the path segment is `a -> c -> a`. The finished `b` is black and no longer in the path, so it is not included in the cycle message.

### Dependents BFS

`dependents` walks the reverse edges. If `paper` is required by `draft` and `draft` is required by `final`, starting at `paper` finds `draft` at distance 1 and `final` at distance 2. The implementation sorts each breadth-first level alphabetically before appending it, so shorter paths always come first and names break ties within a level. A `seen` set marks each name the first time it is queued, including the starting name. That prevents a cycle from re-adding a node or looping forever.

## SkillIndex

### Query example from Appendix E

The three documents are `0: "format numbers"`, `1: "csv report table numbers"`, and `2: "table format"`. Their posting lists include `csv -> [1]`, `table -> [1, 2]`, and `numbers -> [0, 1]`.

For query `"csv table numbers"`, doc 1 matches all three query words and scores 3. Docs 0 and 2 each match one word, so they score 1. Results are `{1, 0, 2}`: doc 1 first, then the equal-score documents with smaller id first.

### Tie-breaking and why the index helps

The search comparator treats a lower score as worse. When scores tie, a larger `doc_id` is worse. `top_k` uses that ordering to keep the best pairs, then returns them best-first, so the smaller id wins the tie even though `top_k` itself has no special tie rule.

The index tokenizes each document once when it is added. A query then reads only the posting lists for its distinct query words and counts those document ids. `linear_search` retokenizes every document for every query. As the collection grows, that repeats work over all document text, while the index does work related to the query words and the documents that contain them. A common word can still have a long posting list, so the index is not constant-time, but it avoids rescanning unrelated documents.
