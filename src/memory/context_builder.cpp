// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    ContextPlan plan;
    std::vector<bool> keep(items.size(), true);
    std::size_t total = 0;
    for (const ContextItem& item : items) total += item.tokens;
    const std::size_t recent_start = keep_recent >= items.size() ? 0 : items.size() - keep_recent;
    MinHeap<std::pair<int, std::size_t>> droppable;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const bool protected_item = items[i].role == Role::System || items[i].pinned || i >= recent_start;
        if (!protected_item) droppable.push({drop_rank(items[i].role), i});
    }
    while (total > budget && !droppable.empty()) {
        const std::size_t index = droppable.pop().second;
        keep[index] = false;
        total -= items[index].tokens;
    }
    for (std::size_t i = 0; i < keep.size(); ++i)
        if (keep[i]) plan.keep.push_back(i);
    plan.total_tokens = total;
    plan.over_budget = total > budget;
    return plan;
}
