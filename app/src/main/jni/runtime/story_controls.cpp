#include "runtime/story_controls.hpp"
#include "runtime/story_layout.hpp"
#include "runtime/story_text.hpp"
#include "runtime/utage_runtime.hpp"

namespace het::story_controls {
namespace {
using namespace het::utage;
using story_layout::Find;
using story_layout::Geometry;
using story_layout::Rect;
struct Color { float r, g, b, a; };
struct Control {
    Root object, toggle, label, nativeAuto, log, logObject, logButton;
    Geometry autoGeometry{}, logGeometry{};
    Color normal{};
    bool moved = false, visible = false, enabled = true;
};
Control windows[2];

void* Named(void* owner, const char* method, const char* name) {
    if (!owner) return nullptr;
    void* args[] = {api.string_new(name)};
    // GetComponent also has a System.Type overload.
    static void* stringClass = api.Class("System", "String");
    const void* fn = api.Overload(api.object_get_class(owner), method, 1, 0, stringClass);
    if (!fn) return nullptr;
    void* ex = nullptr;
    void* result = api.runtime_invoke(fn, owner, args, &ex);
    return ex ? nullptr : result;
}

void* StaticCall(void* klass, const char* name, void** args, int count, int parameter, void* type) {
    const void* method = api.Overload(klass, name, count, parameter, type);
    if (!method) return nullptr;
    void* exception = nullptr;
    void* result = api.runtime_invoke(method, nullptr, args, &exception);
    return exception ? nullptr : result;
}

void DestroyObject(void* object, bool immediate) {
    if (!object) return;
    static void* klass = api.Class("UnityEngine", "Object");
    void* args[] = {object};
    StaticCall(klass, immediate ? "DestroyImmediate" : "Destroy", args, 1, 0, klass);
}

void* CloneUnder(void* original, void* parent) {
    static const void* instantiate = []() -> const void* {
        void* object = api.Class("UnityEngine", "Object");
        void* transform = api.Class("UnityEngine", "Transform");
        if (!object || !transform) return nullptr;
        void* it = nullptr;
        while (const void* method = api.class_get_methods(object, &it)) {
            if (std::strcmp(api.method_get_name(method), "Instantiate") == 0 &&
                api.method_get_param_count(method) == 2 &&
                api.class_from_type(api.method_get_param(method, 0)) == object &&
                api.class_from_type(api.method_get_param(method, 1)) == transform)
                return method;
        }
        return nullptr;
    }();
    if (!instantiate || !original) return nullptr;
    void* args[] = {original, parent};
    void* exception = nullptr;
    void* result = api.runtime_invoke(instantiate, nullptr, args, &exception);
    return exception ? nullptr : result;
}

bool SetBool(void* owner, const char* method, bool value) {
    void* args[] = {&value};
    return api.Call(owner, method, 1, args);
}

template<class T> bool ReadValue(void* owner, const char* getter, T& out) {
    void* boxed = api.Get(owner, getter);
    if (!boxed) return false;
    out = *static_cast<T*>(api.object_unbox(boxed));
    return true;
}

bool ShowState(Control& control) {
    if (!control.toggle.Get()) return false;
    bool selected = IsQuestOriginalText();
    void* title[] = {api.string_new(selected ? "原文" : "译文")};
    Color color = selected ? Color{1.0f, 0.83f, 0.32f, control.normal.a} : control.normal;
    void* args[] = {&color};
    return SetBool(control.toggle.Get(), "SetIsOnWithoutNotify", selected)
        && api.Call(control.label.Get(), "set_text", 1, title)
        && api.Call(control.label.Get(), "set_color", 1, args);
}

bool SyncAvailability(Control& control, bool restoring) {
    bool visible = api.Bool(control.logObject.Get(), "get_activeSelf");
    bool enabled = !restoring && api.Bool(control.logButton.Get(), "get_interactable");
    if (enabled != control.enabled && !SetBool(control.toggle.Get(), "set_interactable", enabled)) return false;
    if (visible != control.visible && !SetBool(control.object.Get(), "SetActive", visible)) return false;
    control.visible = visible;
    control.enabled = enabled;
    return true;
}

bool Create(Control& control, void* parent) {
    control.nativeAuto = Root(Find(parent, "AutoButton"));
    control.log = Root(Find(parent, "BackLogButton"));
    control.logObject = Root(api.Get(control.log.Get(), "get_gameObject"));
    control.logButton = Root(Named(control.logObject.Get(), "GetComponent", "Button"));
    Geometry close{};
    if (!control.logButton.Get() || !control.autoGeometry.Read(control.nativeAuto.Get())
        || !control.logGeometry.Read(control.log.Get()) || !close.Read(Find(parent, "CloseButton"))) return false;
    Rect autoBox = control.autoGeometry.Bounds();
    Rect logBox = control.logGeometry.Bounds();
    Rect closeBox = close.Bounds();
    float gap = logBox.x - (autoBox.x + autoBox.width);
    float logLeft = closeBox.x + closeBox.width - logBox.width;
    float autoLeft = logLeft - gap - autoBox.width;
    float textLeft = autoLeft - gap - logBox.width;
    if (gap < 0 || textLeft < 0 || logBox.width <= 0 || autoBox.width <= 0) return false;

    control.object = Root(CloneUnder(control.logObject.Get(), parent));
    void* clone = control.object.Get();
    if (!clone || !SetBool(clone, "SetActive", false)) return false;
    void* rect = api.Get(clone, "get_transform");
    void* label = Named(Find(rect, "Label"), "GetComponent", "Text");
    void* image = Named(clone, "GetComponent", "Image");
    void* logButton = Named(clone, "GetComponent", "Button");
    void* typeArgs[] = {api.string_new("UnityEngine.UI.Toggle, UnityEngine.UI")};
    void* toggleType = StaticCall(api.Class("System", "Type"), "GetType", typeArgs, 1, 0, api.Class("System", "String"));
    if (!label || !image || !logButton || !toggleType || !ReadValue(label, "get_color", control.normal)) return false;

    // The clone contains LOG's persistent click listener. Replace that Selectable before showing it.
    DestroyObject(Named(clone, "GetComponent", "UguiButtonSe"), true);
    DestroyObject(logButton, true);
    void* toggle = nullptr;
    void* addArgs[] = {toggleType};
    void* graphicArgs[] = {image};
    void* nameArgs[] = {api.string_new("HetTextModeButton")};
    if (Named(clone, "GetComponent", "Button")
        || !api.Call(clone, "AddComponent", 1, addArgs, &toggle) || !toggle
        || !api.Call(toggle, "set_targetGraphic", 1, graphicArgs)
        || !api.Call(clone, "set_name", 1, nameArgs)
        || !control.logGeometry.SetLeft(rect, textLeft)) return false;
    control.toggle = Root(toggle);
    control.label = Root(label);
    if (!ShowState(control)) return false;
    // Move only the native RectTransforms. Keep their hit areas, listeners and visibility.
    control.moved = true;
    return control.autoGeometry.SetLeft(control.nativeAuto.Get(), autoLeft)
        && control.logGeometry.SetLeft(control.log.Get(), logLeft)
        && SyncAvailability(control, false);
}
} // namespace

void Release(int index) {
    auto& control = windows[index];
    if (control.object.Get()) {
        SetBool(control.object.Get(), "SetActive", false);
        DestroyObject(control.object.Get(), false);
    }
    if (control.moved) {
        bool ok = control.autoGeometry.SetLeft(control.nativeAuto.Get(), control.autoGeometry.Bounds().x);
        if (!control.logGeometry.SetLeft(control.log.Get(), control.logGeometry.Bounds().x) || !ok)
            LOGW("[StoryControls] failed to restore horizontal positions window=%d", index);
    }
    control = Control{};
}

void Bind(int index, void* root) {
    if (!g_runtime_config.show_story_text_button || windows[index].object.Get()) return;
    if (!Create(windows[index], root)) {
        Release(index);
        LOGW("[StoryControls] cannot bind window=%d, restored native row", index);
        return;
    }
    LOGI("[StoryControls] text mode control ready window=%d", index);
}

void Update(bool restoring) {
    for (int i = 0; i < 2; ++i) {
        auto& control = windows[i];
        if (!control.toggle.Get()) continue;
        if (!SyncAvailability(control, restoring)) {
            Release(i);
            continue;
        }
        bool selected = IsQuestOriginalText();
        bool on = api.Bool(control.toggle.Get(), "get_isOn", selected);
        if (on != selected) {
            if (control.enabled && control.visible) {
                story_layout::InvalidateText();
                SetQuestOriginalText(on);
            }
            for (int j = 0; j < 2; ++j)
                if (windows[j].toggle.Get() && !ShowState(windows[j])) Release(j);
            break;
        }
    }
}

void EndSession() {
    SetQuestOriginalText(false, false);
}
} // namespace het::story_controls
