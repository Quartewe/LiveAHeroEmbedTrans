#pragma once

namespace het::story_controls {
// The native controls live under a window's RootChildren and share one text mode.
void Bind(int index, void* root);
void Release(int index);
void Update(bool restoring);
void EndSession();
}
