// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    std::size_t total = 0;
    for (const ContextItem& item : items) total += item.tokens;

    const std::size_t first_recent =
        keep_recent >= items.size() ? 0 : items.size() - keep_recent;

    // pair so ties -> oldest first
    MinHeap<std::pair<int, std::size_t>> candidates;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].role == Role::System || items[i].pinned || i >= first_recent) continue;
        candidates.push({drop_rank(items[i].role), i});
    }

    std::vector<bool> keep(items.size(), true);
    while (total > budget && !candidates.empty()) {
        const std::size_t i = candidates.pop().second;
        keep[i] = false;
        total -= items[i].tokens;
    }

    ContextPlan plan;
    for (std::size_t i = 0; i < keep.size(); ++i)
        if (keep[i]) plan.keep.push_back(i);
    plan.total_tokens = total;
    plan.over_budget = total > budget;
    return plan;
}
