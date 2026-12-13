// g++ -std=c++17 -Iapp/src/main/jni app/src/test/cpp/scene_partition_test.cpp
#include "scene/scene_partition.hpp"
#include <cassert>

using het::scene::LabelFlow;
using het::scene::Partition;
using Op = LabelFlow::Op;

int main() {
    // The implicit empty label must not become the name of the first route.
    std::vector<std::string> labels{"book", "story_a", "alt", "merge", "story_b"};
    std::vector<LabelFlow> flow(5);
    flow[0].Finish(1);
    flow[1].Add(Op::conditionalJump, 3);
    flow[1].Finish(2);
    flow[2].Add(Op::jump, 3);
    flow[2].Finish(3);
    flow[3].Add(Op::exit);
    flow[3].Finish(4);
    flow[4].Finish(-1);
    auto split = Partition("book", labels, flow, true);
    assert(split.size() == 2);
    assert(split[0].scene == "story_a" && split[1].scene == "story_b");
    assert(split[0].labels == std::vector<size_t>({0, 1, 2, 3}));
    assert(split[1].labels == std::vector<size_t>({4}));

    // A shared real destination keeps both roots together.
    flow[4].targets = {3};
    auto shared = Partition("book", labels, flow, true);
    assert(shared.size() == 1 && shared[0].scene == "book");

    std::vector<LabelFlow> stops(2);
    stops[0].Add(Op::exit);
    stops[0].Finish(1);
    stops[1].Finish(-1);
    auto battle = Partition("sheet", {"quest", "quest_afterBattle"}, stops, false);
    assert(battle.size() == 1 && battle[0].scene == "sheet" && battle[0].entry == "quest");
    assert(Partition("sheet", {"quest", "other_afterBattle"}, stops, false).size() == 2);
    assert(Partition("sheet", {"*a", "*b"}, stops, false)[0].scene == "a");

    // A loop with no external root cannot name a second document.
    stops[1].targets = {1};
    assert(Partition("sheet", {"a", "loop"}, stops, false).size() == 1);

    // In quest_main23_4 all choices can become hidden and a Jump then
    // leads out of the menu. The exit must not become its own Scene.
    LabelFlow menu;
    menu.Add(Op::choice, 1, true);
    menu.Add(Op::choice, 2, true);
    menu.Add(Op::conditionalJump, 3);
    menu.Finish(1);
    assert((menu.targets == std::vector<int>{1, 2, 3, 1}));
    LabelFlow options;
    options.Add(Op::choice, 1);
    options.Add(Op::choice, 2);
    options.Finish(3);
    assert((options.targets == std::vector<int>{1, 2}));

    // Only a conditional with at least one continuing arm can reach Next.
    LabelFlow conditional;
    conditional.Add(Op::beginIf);
    conditional.Add(Op::jump, 2);
    conditional.Add(Op::otherwise);
    conditional.Add(Op::exit);
    conditional.Add(Op::endIf);
    conditional.Finish(1);
    assert((conditional.targets == std::vector<int>{2, -1}));
    LabelFlow conditionalNext;
    conditionalNext.Add(Op::beginIf);
    conditionalNext.Add(Op::exit);
    conditionalNext.Add(Op::endIf);
    conditionalNext.Finish(1);
    assert((conditionalNext.targets == std::vector<int>{-1, 1}));
}
