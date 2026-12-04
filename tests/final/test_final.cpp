// tests/final/test_final.cpp — YOUR TEST SUITE (spec section 8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec section 8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

TEST(heap_empty_throws) {
    MinHeap<int> heap;
    bool top_threw = false;
    bool pop_threw = false;
    try { (void)heap.top(); } catch (const std::out_of_range&) { top_threw = true; }
    try { (void)heap.pop(); } catch (const std::out_of_range&) { pop_threw = true; }
    CHECK(top_threw);
    CHECK(pop_threw);
}

TEST(heap_custom_comparator) {
    MinHeap<int, std::greater<int>> heap;
    for (int value : {3, 1, 4, 2}) heap.push(value);
    std::vector<int> got;
    while (!heap.empty()) got.push_back(heap.pop());
    CHECK_EQ(got, (std::vector<int>{4, 3, 2, 1}));
}

TEST(heap_topk_edges_and_random) {
    CHECK(top_k(std::vector<int>{1, 2, 3}, 0).empty());
    CHECK_EQ(top_k(std::vector<int>{1, 2, 3}, 8), (std::vector<int>{3, 2, 1}));

    std::mt19937 rng(309);
    std::uniform_int_distribution<int> dist(-100000, 100000);
    std::vector<int> values(100000);
    for (int& value : values) value = dist(rng);
    const auto start_topk = std::chrono::steady_clock::now();
    const std::vector<int> best = top_k(values, 10);
    const auto end_topk = std::chrono::steady_clock::now();
    std::vector<int> sorted = values;
    const auto start_sort = std::chrono::steady_clock::now();
    std::sort(sorted.begin(), sorted.end());
    const auto end_sort = std::chrono::steady_clock::now();
    std::reverse(sorted.begin(), sorted.end());
    sorted.resize(10);
    CHECK_EQ(best, sorted);
    const auto topk_us = std::chrono::duration_cast<std::chrono::microseconds>(end_topk - start_topk).count();
    const auto sort_us = std::chrono::duration_cast<std::chrono::microseconds>(end_sort - start_sort).count();
    std::printf("heap timing (100,000 items): top_k k=10 %lld us; full sort %lld us\n",
                static_cast<long long>(topk_us), static_cast<long long>(sort_us));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

TEST(lru_get_refreshes_and_update_no_evict) {
    LruCache<std::string, int> cache(3);
    cache.put("a", 1); cache.put("b", 2); cache.put("c", 3);
    REQUIRE(cache.get("a") != nullptr);
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"a", "c", "b"}));
    cache.put("c", 30);
    REQUIRE(cache.get("c") != nullptr);
    CHECK_EQ(*cache.get("c"), 30);
    CHECK_EQ(cache.size(), std::size_t{3});
    CHECK_EQ(cache.stats().evictions, std::size_t{0});
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"c", "a", "b"}));
}

TEST(lru_capacity_0_and_1) {
    LruCache<std::string, int> zero(0);
    zero.put("x", 1);
    CHECK(zero.get("x") == nullptr);
    CHECK_EQ(zero.size(), std::size_t{0});
    CHECK_EQ(zero.stats().evictions, std::size_t{0});

    LruCache<std::string, int> one(1);
    one.put("a", 1); one.put("b", 2);
    CHECK(!one.contains("a"));
    CHECK(one.contains("b"));
    CHECK_EQ(one.stats().evictions, std::size_t{1});
}

TEST(lru_erase_head_middle_tail_and_stats) {
    LruCache<std::string, int> cache(4);
    cache.put("a", 1); cache.put("b", 2); cache.put("c", 3); cache.put("d", 4);
    CHECK(cache.erase("d"));
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"c", "b", "a"}));
    CHECK(cache.erase("b"));
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK(cache.erase("a"));
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"c"}));
    CHECK(!cache.erase("missing"));
    CHECK(cache.erase("c")); // now it only has one node left
    CHECK(cache.keys_mru_to_lru().empty());
    CHECK_EQ(cache.stats().hits, std::size_t{0});
    CHECK_EQ(cache.stats().misses, std::size_t{0});
}

TEST(lru_stats_and_clear) {
    LruCache<std::string, int> cache(2);
    CHECK(cache.get("missing") == nullptr);
    cache.put("a", 1);
    cache.put("b", 2);
    REQUIRE(cache.get("a") != nullptr);
    cache.put("c", 3);
    CHECK_EQ(cache.stats().hits, std::size_t{1});
    CHECK_EQ(cache.stats().misses, std::size_t{1});
    CHECK_EQ(cache.stats().evictions, std::size_t{1});
    cache.clear();
    CHECK_EQ(cache.size(), std::size_t{0});
    CHECK_EQ(cache.stats().hits, std::size_t{1});
    CHECK_EQ(cache.stats().misses, std::size_t{1});
    CHECK_EQ(cache.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

TEST(bst_remove_leaf_one_child_and_root) {
    MemoryIndex tree;
    for (std::uint64_t id : {50, 30, 70, 40, 80})
        REQUIRE(tree.insert(MemoryRecord{id, std::to_string(id)}));

    REQUIRE(tree.remove(40)); // leaf
    CHECK(tree.find(40) == nullptr);
    REQUIRE(tree.insert(MemoryRecord{40, "40"}));
    REQUIRE(tree.remove(30)); // one child takes its spot
    CHECK(tree.find(30) == nullptr);
    REQUIRE(tree.find(40) != nullptr);
    REQUIRE(tree.remove(50)); // root has two children here

    std::vector<std::uint64_t> ids;
    tree.for_each_in_order([&](const MemoryRecord& record) { ids.push_back(record.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{40, 70, 80}));
    CHECK_EQ(tree.size(), std::size_t{3});
}

TEST(bst_height_sequential_and_shuffled) {
    MemoryIndex ordered;
    MemoryIndex shuffled;
    std::vector<std::uint64_t> ids(1000);
    for (std::size_t i = 0; i < ids.size(); ++i) {
        ids[i] = static_cast<std::uint64_t>(i + 1);
        REQUIRE(ordered.insert(MemoryRecord{ids[i], "x"}));
    }
    std::mt19937 rng(309);
    std::shuffle(ids.begin(), ids.end(), rng);
    for (const std::uint64_t id : ids)
        REQUIRE(shuffled.insert(MemoryRecord{id, "x"}));

    CHECK_EQ(ordered.height(), std::size_t{1000});
    CHECK(shuffled.height() < ordered.height());
    std::printf("bst height (1,000 ids): ordered %zu; shuffled %zu\n",
                ordered.height(), shuffled.height());

    MemoryIndex five_thousand;
    for (std::uint64_t id = 1; id <= 5000; ++id)
        REQUIRE(five_thousand.insert(MemoryRecord{id, "x"}));
    CHECK_EQ(five_thousand.height(), std::size_t{5000});
    CHECK(five_thousand.find(5000) != nullptr);
}

TEST(bst_duplicate_missing_and_small_shape) {
    MemoryIndex tree;
    for (std::uint64_t id : {5, 3, 7, 2, 4, 6, 8})
        REQUIRE(tree.insert(MemoryRecord{id, std::to_string(id)}));
    CHECK_EQ(tree.height(), std::size_t{3});
    CHECK(!tree.insert(MemoryRecord{4, "replacement"}));
    CHECK(tree.find(99) == nullptr);
    CHECK(!tree.remove(99));
    CHECK_EQ(tree.find(4)->text, std::string("4"));
    CHECK_EQ(tree.size(), std::size_t{7});

    std::vector<std::uint64_t> ids;
    tree.for_each_in_order([&](const MemoryRecord& record) { ids.push_back(record.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{2, 3, 4, 5, 6, 7, 8}));
}

// Example 4 (ctx): the worked example in spec section 4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

TEST(ctx_protected_survive_over_budget) {
    std::vector<ContextItem> items{
        {Role::System, 10, false}, {Role::Tool, 5, false},
        {Role::User, 10, true}, {Role::Assistant, 7, false}};
    const ContextPlan plan = select_context(items, 15, 1);
    CHECK_EQ(plan.keep, (std::vector<std::size_t>{0, 2, 3}));
    CHECK_EQ(plan.total_tokens, std::size_t{27});
    CHECK(plan.over_budget);
}

TEST(ctx_fits_keeps_everything) {
    std::vector<ContextItem> items{{Role::User, 2, false}, {Role::Assistant, 3, false}};
    const ContextPlan plan = select_context(items, 5, 0);
    CHECK_EQ(plan.keep, (std::vector<std::size_t>{0, 1}));
    CHECK_EQ(plan.total_tokens, std::size_t{5});
    CHECK(!plan.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

TEST(pol_each_policy_cases) {
    CommandRequest req;
    req.program = "git";
    req.args = {"status"};
    AllowlistPolicy allowlist({"git"});
    CHECK(allowlist.evaluate(req).kind == Decision::Kind::Allow);
    req.program = "python3";
    CHECK(allowlist.evaluate(req).kind == Decision::Kind::Deny);

    ArgumentPatternPolicy patterns({";", "rm -rf", ""});
    req.program = "echo";
    req.args = {"hello"};
    CHECK(patterns.evaluate(req).kind == Decision::Kind::Allow);
    req.args = {"hello;", "world"};
    CHECK(patterns.evaluate(req).kind == Decision::Kind::Deny);

    ConfirmPolicy confirm({"python3"});
    req.program = "python3";
    CHECK(confirm.evaluate(req).kind == Decision::Kind::Ask);
    req.program = "ls";
    CHECK(confirm.evaluate(req).kind == Decision::Kind::Allow);
}

TEST(pol_chain_short_circuit_calls) {
    PolicyChain chain;
    auto allow = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "allow");
    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "deny");
    auto later = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "later");
    FixedPolicy* allow_ptr = allow.get();
    FixedPolicy* deny_ptr = deny.get();
    FixedPolicy* later_ptr = later.get();
    REQUIRE(chain.add(std::move(allow)));
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(later)));
    CommandRequest req;
    Decision result = chain.evaluate(req);
    CHECK(result.kind == Decision::Kind::Deny);
    CHECK_EQ(result.policy, std::string("deny"));
    CHECK_EQ(allow_ptr->calls, 1);
    CHECK_EQ(deny_ptr->calls, 1);
    CHECK_EQ(later_ptr->calls, 0);
}

TEST(pol_nested_chain_keeps_leaf_name) {
    auto inner = std::make_unique<PolicyChain>();
    REQUIRE(inner->add(std::make_unique<FixedPolicy>(Decision::Kind::Deny, "leaf")));
    PolicyChain outer;
    REQUIRE(outer.add(std::move(inner)));
    Decision result = outer.evaluate(CommandRequest{});
    CHECK(result.kind == Decision::Kind::Deny);
    CHECK_EQ(result.policy, std::string("leaf"));
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

TEST(graph_build_edge_and_requirement_cases) {
    DepGraph graph;
    CHECK(graph.add_node("a"));
    CHECK(graph.add_node("b"));
    CHECK(!graph.add_node("a"));
    CHECK(!graph.add_edge("missing", "a"));
    CHECK(graph.add_edge("a", "b"));
    CHECK(!graph.add_edge("a", "b"));
    CHECK(graph.add_edge("a", "outside"));
    CHECK_EQ(graph.node_count(), std::size_t{2});
    CHECK_EQ(graph.requirements("a"), (std::vector<std::string>{"b", "outside"}));
    CHECK(graph.requirements("unknown").empty());

    DepGraph chain;
    for (const char* name : {"x", "y", "z"}) chain.add_node(name);
    chain.add_edge("x", "y");
    chain.add_edge("y", "z");
    std::vector<std::string> order;
    std::string error;
    REQUIRE(chain.order_from("x", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"z", "y", "x"}));
}

TEST(graph_self_cycle_three_cycle_and_missing) {
    DepGraph self;
    self.add_node("a");
    self.add_edge("a", "a");
    std::vector<std::string> order;
    std::string error;
    CHECK(!self.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> a"));

    DepGraph cycle;
    for (const char* name : {"a", "b", "c"}) cycle.add_node(name);
    cycle.add_edge("a", "b");
    cycle.add_edge("b", "c");
    cycle.add_edge("c", "a");
    CHECK(!cycle.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> b -> c -> a"));
    CHECK(!cycle.order_from("gone", &order, &error));
    CHECK_EQ(error, std::string("unknown: gone"));

    DepGraph cycle_below_root;
    for (const char* name : {"root", "b", "c"}) cycle_below_root.add_node(name);
    cycle_below_root.add_edge("root", "b");
    cycle_below_root.add_edge("b", "c");
    cycle_below_root.add_edge("c", "b");
    CHECK(!cycle_below_root.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("cycle: b -> c -> b"));

    DepGraph missing;
    missing.add_node("owner");
    missing.add_edge("owner", "absent");
    CHECK(!missing.order_from("owner", &order, &error));
    CHECK_EQ(error, std::string("missing: absent (required by owner)"));
}

TEST(graph_dependents_are_sorted_by_level_and_handle_cycles) {
    DepGraph graph;
    for (const char* name : {"base", "alpha", "zeta", "child-a", "child-z"})
        graph.add_node(name);
    graph.add_edge("alpha", "base");
    graph.add_edge("zeta", "base");
    graph.add_edge("child-a", "alpha");
    graph.add_edge("child-z", "zeta");
    graph.add_edge("base", "child-a"); // makes a cycle; base should not show up again
    CHECK_EQ(graph.dependents("base"),
             (std::vector<std::string>{"alpha", "zeta", "child-a", "child-z"}));
    CHECK(graph.dependents("unknown").empty());
}

TEST(graph_long_chain) {
    DepGraph graph;
    for (int i = 0; i < 5000; ++i) graph.add_node(std::to_string(i));
    for (int i = 0; i < 4999; ++i)
        CHECK(graph.add_edge(std::to_string(i), std::to_string(i + 1)));
    std::vector<std::string> order;
    std::string error;
    REQUIRE(graph.order_from("0", &order, &error));
    CHECK_EQ(order.size(), std::size_t{5000});
    CHECK_EQ(order.front(), std::string("4999"));
    CHECK_EQ(order.back(), std::string("0"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

TEST(index_distinct_words_and_empty_results) {
    SkillIndex index;
    index.add(4, "csv csv report");
    REQUIRE(index.postings("csv") != nullptr);
    CHECK_EQ(*index.postings("csv"), (std::vector<std::size_t>{4}));
    CHECK_EQ(index.search("CSV csv", 5), (std::vector<std::size_t>{4}));
    CHECK(index.search("", 5).empty());
    CHECK(index.search("unknown", 5).empty());
    CHECK(index.search("csv", 0).empty());
}

TEST(index_timing_scaling) {
    const std::vector<std::size_t> sizes{100, 1000, 5000};
    const std::string query = "needle group7";
    const std::size_t repeats = 20;
    std::size_t sink = 0;

    for (const std::size_t doc_count : sizes) {
        std::vector<std::string> docs;
        SkillIndex index;
        docs.reserve(doc_count);
        for (std::size_t i = 0; i < doc_count; ++i) {
            std::string text = "record group" + std::to_string(i % 100) +
                               " value" + std::to_string(i % 13);
            if (i % 100 == 0) text += " needle";
            docs.push_back(std::move(text));
            index.add(i, docs.back());
        }

        CHECK_EQ(index.search(query, 10), linear_search(docs, query, 10));
        const auto index_start = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < repeats; ++i)
            sink += index.search(query, 10).size();
        const auto index_end = std::chrono::steady_clock::now();

        const auto linear_start = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < repeats; ++i)
            sink += linear_search(docs, query, 10).size();
        const auto linear_end = std::chrono::steady_clock::now();

        const double index_us = std::chrono::duration<double, std::micro>(
                                    index_end - index_start).count() / repeats;
        const double linear_us = std::chrono::duration<double, std::micro>(
                                     linear_end - linear_start).count() / repeats;
        std::printf("index timing (%zu docs): index %.2f us/query, linear %.2f us/query\n",
                    doc_count, index_us, linear_us);
    }
    CHECK(sink > 0);
}

// =========================================================================
// Your tests (at least 12 more). Spec section 8 lists what they must cover.
// =========================================================================

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
