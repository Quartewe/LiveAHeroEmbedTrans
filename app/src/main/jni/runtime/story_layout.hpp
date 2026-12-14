#pragma once

namespace het::story_layout {
// Unity thread only. A null engine ends the previous session.
void NewSession(void* engine);
void InvalidateText();
void AfterTextChanged(void* ui);
void FontApplied(void* text, void* font);
void RefreshPendingFonts();

struct Vec2 { float x, y; };
struct Rect { float x, y, width, height; };

// RectTransform geometry in the immediate parent's bottom-left coordinates.
struct Geometry {
    Vec2 min, max, pivot, position, size;
    Rect parent;
    bool Read(void* transform);
    Rect Bounds() const;
    Geometry Reanchored(Vec2 low, Vec2 high) const;
    bool Apply(void* transform) const;
    bool SetLeft(void* transform, float left) const;
};
void* Find(void* transform, const char* name);
} // namespace het::story_layout
