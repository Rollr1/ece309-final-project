// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <unordered_map>
#include <utility>

bool DepGraph::add_node(const std::string& name) {
    if (requires_.find(name) != requires_.end()) return false;
    requires_.emplace(name, std::vector<std::string>{});
    required_by_.emplace(name, std::vector<std::string>{});
    return true;
}

bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    auto it = requires_.find(from);
    if (it == requires_.end()) return false;
    auto& edges = it->second;
    if (std::find(edges.begin(), edges.end(), to) != edges.end()) return false;
    edges.push_back(to);
    required_by_[to].push_back(from);
    return true;
}

bool DepGraph::has_node(const std::string& name) const {
    return requires_.find(name) != requires_.end();
}

std::size_t DepGraph::node_count() const noexcept { return requires_.size(); }

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    const auto it = requires_.find(name);
    if (it != requires_.end()) return it->second;
    static const std::vector<std::string> none;
    return none;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    out->clear();
    if (!has_node(root)) {
        *error = "unknown: " + root;
        return false;
    }

    // 0 = white, 1 = gray (on the current path), 2 = black (finished).
    std::unordered_map<std::string, int> color;
    std::vector<std::string> path;
    std::function<bool(const std::string&)> visit = [&](const std::string& node) {
        color[node] = 1;
        path.push_back(node);
        for (const std::string& dependency : requires_.find(node)->second) {
            if (!has_node(dependency)) {
                *error = "missing: " + dependency + " (required by " + node + ")";
                return false;
            }
            const int state = color[dependency];
            if (state == 1) {
                const auto begin = std::find(path.begin(), path.end(), dependency);
                std::string message = "cycle: ";
                for (auto p = begin; p != path.end(); ++p) {
                    if (p != begin) message += " -> ";
                    message += *p;
                }
                message += " -> " + dependency;
                *error = std::move(message);
                return false;
            }
            if (state == 0 && !visit(dependency)) return false;
        }
        path.pop_back();
        color[node] = 2;
        out->push_back(node);
        return true;
    };
    return visit(root);
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    std::vector<std::string> result;
    std::unordered_map<std::string, bool> seen;
    std::queue<std::pair<std::string, std::size_t>> pending;
    seen.emplace(name, true);
    pending.emplace(name, 0);

    std::size_t level = 0;
    std::vector<std::string> current_level;
    while (!pending.empty()) {
        const auto [node, distance] = pending.front();
        pending.pop();
        if (distance != level) {
            std::sort(current_level.begin(), current_level.end());
            result.insert(result.end(), current_level.begin(), current_level.end());
            current_level.clear();
            level = distance;
        }
        const auto it = required_by_.find(node);
        if (it == required_by_.end()) continue;
        for (const std::string& dependent : it->second) {
            if (seen.emplace(dependent, true).second) {
                current_level.push_back(dependent);
                pending.emplace(dependent, distance + 1);
            }
        }
    }
    std::sort(current_level.begin(), current_level.end());
    result.insert(result.end(), current_level.begin(), current_level.end());
    return result;
}
