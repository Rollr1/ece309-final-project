// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

#include <unordered_map>
#include <utility>
#include <vector>

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    for (const std::string& word : unique_tokens(text))
        postings_[word].push_back(doc_id);
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    const auto it = postings_.find(std::string(word));
    return it == postings_.end() ? nullptr : &it->second;
}

std::size_t SkillIndex::word_count() const noexcept { return postings_.size(); }

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    if (k == 0) return {};

    std::unordered_map<std::size_t, std::size_t> scores;
    for (const std::string& word : unique_tokens(query)) {
        const auto* ids = postings(word);
        if (ids == nullptr) continue;
        for (const std::size_t id : *ids) ++scores[id];
    }

    using RankedDoc = std::pair<std::size_t, std::size_t>;  // (score, doc_id)
    std::vector<RankedDoc> ranked;
    ranked.reserve(scores.size());
    for (const auto& entry : scores) ranked.emplace_back(entry.second, entry.first);

    // The weakest result comes first: lower score, then larger id.
    const auto worse = [](const RankedDoc& a, const RankedDoc& b) {
        return a.first != b.first ? a.first < b.first : a.second > b.second;
    };
    const std::vector<RankedDoc> best = top_k(ranked, k, worse);

    std::vector<std::size_t> result;
    result.reserve(best.size());
    for (const RankedDoc& doc : best) result.push_back(doc.second);
    return result;
}
