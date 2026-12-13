#pragma once

#include "housamo.hpp"
#include <functional>

// Runs on the FindScenarioData caller thread; the resolver must not escape.
// Export retains only label names. Task mode also registers non-owning targets
// with the existing QuestWriter; managed objects never enter the Scene pipeline.
void ExportPageRecScenarios(
    void* current_scenario, void* data_manager, const std::string& entry_label,
    std::uint64_t captured_epoch,
    const std::function<void*(const std::string&)>& resolve);

// Visits one independent Scene at a time on the hook thread. A failed visit
// leaves the sheet pending, successful siblings remain deduplicated.
using PageRecVisitor = std::function<bool(Scene, bool, const QuestTargetSet&, const std::string&)>;
bool ParsePageRecScenes(void* data, void* manager, const std::string& entry,
                        std::vector<std::string>& labels, const PageRecVisitor& visit);
Scene BuildSceneDocument(ScenarioParseResult result);
void ReuseTableTranslation(const std::string& sheet, const Scene& scene, std::uint64_t epoch);
