#include "runtime/story_layout.hpp"
#include "runtime/story_controls.hpp"
#include "runtime/utage_runtime.hpp"

#include <array>
#include <cmath>

namespace het::story_layout {
namespace {
using namespace het::utage;

const StoryLayoutMethods& Methods() { return runtime::Snapshot().story; }

void* Get(void* owner, const void* method, void** args = nullptr) {
    if (!owner) return nullptr;
    void* exception = nullptr;
    void* result = api.runtime_invoke(method, owner, args, &exception);
    return exception ? nullptr : result;
}

template<class T>
bool ReadValue(void* owner, const void* method, T& out, void** args = nullptr) {
    void* value = Get(owner, method, args);
    if (!value) return false;
    std::memcpy(&out, api.object_unbox(value), sizeof(T));
    return true;
}

template<class T>
bool Set(void* owner, const void* method, T value) {
    void* args[] = {&value};
    return api.Invoke(method, owner, args);
}

bool ReadRect(void* transform, Rect& out) {
    return transform && api.object_get_class(transform) == Methods().rect_transform
        && ReadValue(transform, Methods().rect, out)
        && std::isfinite(out.width) && std::isfinite(out.height)
        && out.width > 0 && out.height > 0;
}

struct AnchorChange {
    Root node;
    Geometry before{};
    bool changed = false;

    bool Convert(void* root, const char* path, Vec2 low, Vec2 high) {
        node = Root(Find(root, path));
        if (!before.Read(node.Get())) return false;
        changed = true; // Also roll back a partial setter sequence.
        return before.Reanchored(low, high).Apply(node.Get());
    }
};

struct Overflow {
    bool vertical = false;
    bool horizontal = false;
    float firstOverHeight = 0;
    bool Any() const { return vertical || horizontal; }
};

struct Typography {
    int size = 0;
    float letters = 0, lines = 0;
};

struct Window {
    Root ui, panel, text, body, generator, rendered, font;
    std::array<AnchorChange, 5> anchors{};
    Vec2 nativeSize{};
    Typography original{}, applied{};
    float extraHeight = 0;
    bool pendingFont = false;

    bool Bind(void* owner, void* transform, void* root, void* message) {
        const auto& m = Methods();
        panel = Root(transform);
        text = Root(message);
        body = Root(api.Get(message, "get_transform"));
        generator = Root(Get(message, m.generator));
        Geometry window{};
        if (!window.Read(transform) || window.min.y != 0 || window.max.y != 0 || window.pivot.y != 0
            || !ReadValue(message, m.font_size, original.size) || original.size <= 0
            || !ReadValue(message, m.line_spacing, original.lines) || !std::isfinite(original.lines)
            || !ReadValue(generator.Get(), m.letter_spacing, original.letters)
            || !std::isfinite(original.letters)) return false;
        nativeSize = window.size;
        applied = original;
        ui = Root(owner);
        // MessageTexts and the text rect already stretch. Keep name, Auto, Close
        // and Utage's page icon on their native anchors.
        return anchors[0].Convert(root, "SkipButton", {1, 0}, {1, 0})
            && anchors[1].Convert(root, "AdiitiveButton", {.5f, 0}, {.5f, 0})
            && anchors[2].Convert(root, "BackLogButton", {1, 1}, {1, 1})
            && anchors[3].Convert(root, "VoiceUIController", {.5f, 1}, {.5f, 1})
            && anchors[4].Convert(root, "MessageWindowCanvas/Image", {0, 0}, {1, 1});
    }

    bool SetType(Typography next) {
        const auto& m = Methods();
        // A setter may throw while notifying listeners after writing its value.
        // Remember attempted overrides so Release can restore all three independently.
        auto change = [](void* owner, const void* setter, auto& current, auto target, auto baseline) {
            if (current == target) return true;
            bool written = Set(owner, setter, target);
            if (written || target != baseline) current = target;
            return written;
        };
        bool ok = change(generator.Get(), m.set_letter_spacing, applied.letters, next.letters, original.letters);
        ok &= change(text.Get(), m.set_line_spacing, applied.lines, next.lines, original.lines);
        ok &= change(text.Get(), m.set_font_size, applied.size, next.size, original.size);
        return ok;
    }

    bool RestorePage() {
        if (extraHeight > 0) {
            if (!Set(panel.Get(), Methods().set_size, nativeSize)) return false;
            extraHeight = 0;
        }
        return SetType(original);
    }

    bool Measure(Overflow& overflow) {
        const auto& m = Methods();
        Rect area{};
        // RefreshAll rebuilds full character and line data regardless of LengthOfView.
        // Queue a mesh update without writing text, seeking the player or changing the reveal length.
        if (!ReadRect(body.Get(), area) || !api.Invoke(m.dirty, text.Get(), nullptr)
            || !api.Invoke(m.refresh, generator.Get(), nullptr)) return false;
        void* lines = Get(generator.Get(), m.lines);
        int count = api.Int(lines, "get_Count");
        if (count < 0) return false;
        overflow = {};
        for (int i = 0; i < count; ++i) {
            void* args[] = {&i};
            void* line = nullptr;
            float width = 0;
            bool over = false;
            if (!api.Call(lines, "get_Item", 1, args, &line)
                || !ReadValue(line, m.is_over, over) || !ReadValue(line, m.width, width)
                || !std::isfinite(width)) return false;
            if (over && !overflow.vertical) {
                if (!ReadValue(line, m.total_height, overflow.firstOverHeight)
                    || !std::isfinite(overflow.firstOverHeight)) return false;
                overflow.vertical = true;
            }
            overflow.horizontal |= width > area.width + .01f;
        }
        return true;
    }

    bool AdjustHeight(const StoryLayoutConfig& options, Overflow& overflow) {
        if (options.auto_adjust_height && !overflow.vertical) return true;
        // Auto uses each newly overflowing line's own rich-text metrics. A fixed
        // increase is expressed in ordinary body lines even when the page fits.
        int rounds = options.auto_adjust_height ? options.max_extra_lines : 1;
        for (int i = 0; i < rounds; ++i) {
            float increment = overflow.firstOverHeight;
            if (!options.auto_adjust_height || increment <= 0) {
                int step = 0;
                void* args[] = {&original.size};
                if (!ReadValue(text.Get(), Methods().line_height, step, args) || step <= 0) return false;
                increment = static_cast<float>(step) * (options.auto_adjust_height ? 1 : options.fixed_extra_lines);
            }
            extraHeight += increment;
            Vec2 size = nativeSize;
            size.y += extraHeight;
            if (!Set(panel.Get(), Methods().set_size, size) || !Measure(overflow)) return false;
            if (!overflow.vertical) break;
        }
        return true;
    }

    bool AdjustType(const StoryLayoutConfig& options, Overflow& overflow) {
        if (!overflow.Any()) return true;
        const auto& m = Methods();
        // Ruby positions come from the parsed content, including spans outside the
        // visible typewriter prefix. Keep native leading if ruby is present or unknown.
        void* additional = Get(Get(generator.Get(), m.info), m.additional);
        bool plain = api.Int(Get(additional, m.ruby_list), "get_Count") == 0;
        float letters = options.allow_letter_spacing_reduction ? std::max(original.letters, 0.f) : 0;
        float lines = options.allow_line_spacing_reduction && plain ? std::max(original.lines - 1.f, 0.f) : 0;
        int minimum = static_cast<int>((int64_t(original.size) * options.min_font_size_percent + 99) / 100);
        int shrink = original.size - minimum;
        // Coordinate the enabled changes along one progression from the baseline.
        // Up to one font point per round, with spacing-only steps even at 100%.
        int rounds = std::max(shrink, (letters > 0 || lines > 0) ? 5 : 0);
        for (int i = 1; i <= rounds && overflow.Any(); ++i) {
            float fraction = static_cast<float>(i) / rounds;
            Typography next = original;
            next.letters -= letters * fraction;
            next.lines -= lines * fraction;
            next.size -= static_cast<int>((int64_t(shrink) * i + rounds - 1) / rounds);
            if (!SetType(next) || !Measure(overflow)) return false;
        }
        return true;
    }

    bool Refresh(int index) {
        void* content = api.Get(text.Get(), "get_text");
        void* currentFont = api.Get(text.Get(), "get_font");
        pendingFont = false;
        if (!content || !currentFont) return false;
        // PageTextChange can fire for every typewriter tick. Identical full text
        // and font within the same visit need no further layout work.
        void* previous = rendered.Get();
        if (currentFont == font.Get() && previous && (previous == content
            || (api.string_length(previous) == api.string_length(content)
                && std::equal(api.string_chars(previous), api.string_chars(previous) + api.string_length(previous),
                              api.string_chars(content))))) return true;
        if (!RestorePage()) return false;
        Overflow overflow{};
        const auto& options = g_runtime_config.story_layout;
        if (!Measure(overflow)) return false;
        if (options.adjust_window_height) {
            if (!AdjustHeight(options, overflow)) return false;
        } else if (!AdjustType(options, overflow)) return false;
        if (extraHeight > 0 || applied.size != original.size || applied.letters != original.letters
            || applied.lines != original.lines) {
            LOGI("[StoryLayout] adjusted window=%d extraHeight=%.1f font=%d line=%.3f letter=%.3f",
                 index, extraHeight, applied.size, applied.lines, applied.letters);
        }
        if (overflow.Any()) {
            LOGW("[StoryLayout] overflow remains window=%d mode=%s vertical=%d horizontal=%d font=%d",
                 index, options.adjust_window_height ? "height" : "spacing",
                 overflow.vertical, overflow.horizontal, applied.size);
        }
        rendered = Root(content);
        font = Root(currentFont);
        return true;
    }

    void Release(int index) {
        story_controls::Release(index);
        if (ui.Get()) {
            bool ok = RestorePage();
            for (auto& anchor : anchors)
                if (anchor.changed && !anchor.before.Apply(anchor.node.Get())) ok = false;
            if (!ok) LOGW("[StoryLayout] could not restore all window properties window=%d", index);
        }
        *this = Window{};
    }
};

Root session;
Window windows[2];

bool RefreshWindow(int index) {
    if (!windows[index].Refresh(index)) {
        LOGW("[StoryLayout] measurement failed window=%d, restoring", index);
        windows[index].Release(index);
        return false;
    }
    return true;
}
} // namespace

void* Find(void* transform, const char* name) {
    if (!transform) return nullptr;
    void* args[] = {api.string_new(name)};
    void* child = nullptr;
    return api.Call(transform, "Find", 1, args, &child) ? child : nullptr;
}

bool Geometry::Read(void* transform) {
    const auto& m = Methods();
    return transform && api.object_get_class(transform) == m.rect_transform
        && ReadRect(api.Get(transform, "get_parent"), parent)
        && ReadValue(transform, m.anchor_min, min) && ReadValue(transform, m.anchor_max, max)
        && ReadValue(transform, m.pivot, pivot) && ReadValue(transform, m.position, position)
        && ReadValue(transform, m.size, size);
}

Rect Geometry::Bounds() const {
    return {min.x * parent.width + position.x - pivot.x * size.x,
            min.y * parent.height + position.y - pivot.y * size.y,
            (max.x - min.x) * parent.width + size.x,
            (max.y - min.y) * parent.height + size.y};
}

Geometry Geometry::Reanchored(Vec2 low, Vec2 high) const {
    // RectTransform anchors refer to opposite edges. Preserve both edges by
    // removing the new anchor span from the live size, then compensating the pivot.
    Rect bounds = Bounds();
    Geometry target = *this;
    target.min = low;
    target.max = high;
    target.size = {bounds.width - (high.x - low.x) * parent.width,
                   bounds.height - (high.y - low.y) * parent.height};
    target.position = {bounds.x - low.x * parent.width + pivot.x * target.size.x,
                       bounds.y - low.y * parent.height + pivot.y * target.size.y};
    return target;
}

bool Geometry::Apply(void* transform) const {
    const auto& m = Methods();
    return Set(transform, m.set_anchor_min, min) && Set(transform, m.set_anchor_max, max)
        && Set(transform, m.set_size, size) && Set(transform, m.set_position, position);
}

bool Geometry::SetLeft(void* transform, float left) const {
    Vec2 target = position;
    target.x = left - min.x * parent.width + pivot.x * size.x;
    return Set(transform, Methods().set_position, target);
}

void NewSession(void* engine) {
    for (int i = 0; i < 2; ++i) windows[i].Release(i);
    session = Root(engine);
}

void InvalidateText() {
    for (auto& window : windows) window.rendered.Reset();
}

void AfterTextChanged(void* ui) {
    if (!session.Get() || api.Get(ui, "get_Engine") != session.Get()) return;
    void* text = Get(ui, Methods().text);
    if (!text) return;
    for (int i = 0; i < 2; ++i) {
        if (windows[i].ui.Get() == ui && windows[i].text.Get() == text) {
            RefreshWindow(i);
            return;
        }
    }
    void* panel = api.Get(ui, "get_transform");
    auto name = api.Text(api.Get(panel, "get_name"));
    int index = name == "MessageWindow" ? 0 : name == "MessageWindowEcho" ? 1 : -1;
    if (index < 0) return;
    auto& window = windows[index];
    window.Release(index);
    void* root = Find(panel, "RootChildren");
    if (!root || !window.Bind(ui, panel, root, text)) {
        LOGW("[StoryLayout] cannot bind %s, restoring", name.c_str());
        window.Release(index);
        return;
    }
    if (!RefreshWindow(index)) return;
    story_controls::Bind(index, root);
    LOGI("[StoryLayout] bound %s height=%.1f font=%d line=%.3f letter=%.3f", name.c_str(),
         window.nativeSize.y, window.original.size, window.original.lines, window.original.letters);
}

void FontApplied(void* text, void* font) {
    for (auto& window : windows) {
        if (text && window.text.Get() == text) window.pendingFont = window.font.Get() != font;
    }
}

void RefreshPendingFonts() {
    for (int i = 0; i < 2; ++i)
        if (windows[i].pendingFont) RefreshWindow(i);
}
} // namespace het::story_layout
