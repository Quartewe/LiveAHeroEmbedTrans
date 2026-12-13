#pragma once

#include "scene_identity.hpp"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace het::scene {

// A fall-through is an edge only if a path through the label can reach Next.
// -1 is an exit. Shared exits must never join otherwise unrelated stories.
struct LabelFlow {
    enum class Op { jump, conditionalJump, choice, beginIf, elseIf, otherwise, endIf, exit };
    struct Arm { bool entered, fallsThrough = false, hasElse = false; };

    std::vector<int> targets;
    std::vector<Arm> stack;
    bool reachable = true;
    bool choosing = false;
    bool valid = true;

    void Add(Op op, int target = -1, bool conditionalOption = false) {
        // All options can be hidden. In that case the following Jump is
        // reachable, including the escape from a repeat-until-read menu.
        if (op == Op::choice) {
            if (reachable || choosing) {
                targets.push_back(target);
                choosing = true;
                if (!conditionalOption) reachable = false;
            }
            return;
        }
        choosing = false;
        if (op == Op::beginIf) {
            stack.push_back({reachable});
        } else if (op == Op::elseIf || op == Op::otherwise || op == Op::endIf) {
            if (stack.empty()) {
                valid = false;
                return;
            }
            auto& arm = stack.back();
            arm.fallsThrough |= reachable;
            if (op == Op::endIf) {
                reachable = arm.fallsThrough || (arm.entered && !arm.hasElse);
                stack.pop_back();
            } else {
                reachable = arm.entered;
                arm.hasElse = op == Op::otherwise;
            }
        } else if (reachable) {
            targets.push_back(target);
            reachable = op == Op::conditionalJump;
        }
    }

    void Finish(int next) {
        if (!stack.empty()) valid = false;
        if (reachable) targets.push_back(next);
    }
};

struct Part {
    std::string scene;
    std::string entry;
    std::vector<size_t> labels; // Indices in the original table, including its implicit label.
};

inline std::string BareLabel(const std::string& name) {
    return name.empty() || name.front() != '*' ? name : name.substr(1);
}

// Connect in both directions. A shared branch, even behind a cycle, belongs
// to a single document. Only a component with one unambiguous root can split.
inline std::vector<Part> Partition(const std::string& sheet,
                                   const std::vector<std::string>& labels,
                                   const std::vector<LabelFlow>& flow,
                                   bool implicitPrefix) {
    const size_t count = labels.size();
    if (!count || flow.size() != count) return {};
    const auto whole = [&]() {
        Part all{sheet, {}, {}};
        for (size_t i = 0; i < count; ++i) all.labels.push_back(i);
        return std::vector<Part>{std::move(all)};
    };

    const size_t first = implicitPrefix && count > 1 ? 1 : 0;
    std::vector<std::vector<size_t>> edges(count);
    std::vector<bool> hasParent(count);
    for (size_t i = first; i < count; ++i) {
        if (!flow[i].valid) return whole();
        for (int dest : flow[i].targets) {
            if (dest < 0) continue;
            const auto j = static_cast<size_t>(dest);
            if (j < first || j >= count) return whole();
            edges[i].push_back(j);
            edges[j].push_back(i);
            hasParent[j] = true;
        }
    }

    std::vector<Part> parts;
    std::vector<bool> seen(count);
    std::unordered_map<std::string, size_t> roots;
    for (size_t i = first; i < count; ++i) {
        if (seen[i]) continue;
        Part part;
        std::vector<size_t> stack{i};
        while (!stack.empty()) {
            auto j = stack.back();
            stack.pop_back();
            if (seen[j]) continue;
            seen[j] = true;
            part.labels.push_back(j);
            if (!hasParent[j]) {
                if (!part.entry.empty()) return whole();
                part.entry = BareLabel(labels[j]);
            }
            for (size_t k : edges[j]) if (!seen[k]) stack.push_back(k);
        }
        if (part.entry.empty() || !roots.emplace(part.entry, parts.size()).second)
            return whole();
        part.scene = part.entry;
        parts.push_back(std::move(part));
    }

    // A battle resumes outside Utage. Join only a verified pair of roots.
    const std::string suffix = "_afterBattle";
    for (auto& part : parts) {
        const auto& root = part.entry;
        if (root.size() <= suffix.size() ||
            root.compare(root.size() - suffix.size(), suffix.size(), suffix) != 0) continue;
        auto base = roots.find(root.substr(0, root.size() - suffix.size()));
        if (base == roots.end()) continue;
        auto& before = parts[base->second];
        if (before.labels.empty()) return whole();
        before.labels.insert(before.labels.end(), part.labels.begin(), part.labels.end());
        part.labels.clear();
    }
    parts.erase(std::remove_if(parts.begin(), parts.end(),
        [](const Part& p) { return p.labels.empty(); }), parts.end());
    if (first) parts.front().labels.push_back(0);
    for (auto& part : parts) {
        std::sort(part.labels.begin(), part.labels.end());
        if (parts.size() == 1) part.scene = sheet;
        else if (part.scene == sheet || part.scene.size() > 200 ||
                 !translation::scene_identity::IsValid(part.scene)) return whole();
    }
    return parts;
}

} // namespace het::scene
