#pragma once
#include <string>

namespace het::runtime { class HookBatch; }
bool InstallLahFontHook(het::runtime::HookBatch& batch, std::string& error);

// Called on the Unity thread by the existing story display hooks.
void ApplyLahMessageFont(void* ui);
void ApplyLahSelectionFont(void* selection);
