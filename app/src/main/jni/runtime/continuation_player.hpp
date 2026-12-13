#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

namespace het::runtime { class HookBatch; }

namespace het::continuation {
bool Install(runtime::HookBatch& batch, std::string& error);
bool CaptureEnabled();
void RegisterSceneLabels(void* scenario, std::unordered_map<std::string, std::string> owners);
std::string SceneForLabel(void* scenario, const std::string& label);
bool IsPlaying();
void EndSession();
void LeaveChoice();
void BeginPage(void* engine, void* page);
void AtChoice(void* engine, void* page);
bool HandleSelection(void* selection);
void Selected(void* selection);
size_t RouteSize();
void RestoreRoute(size_t size);
std::string SceneForGeneratedPage(void* page);
std::string LabelForGeneratedPage(void* page);
// Claims only a previously accepted delivery for this visit.
bool TakePlayback();
bool TakePlaybackFailure(std::string* reason);
bool Play(void* engine, void* page);
bool RetryAtCurrentChoice();
void ReportError(const char* message);
} // namespace het::continuation
