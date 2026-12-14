#include "translation/native_translation_pipeline.hpp"
#include "housamo.hpp"
#include "scene/page_rec.hpp"
#include "shadowhook.h"
#include "runtime/choice_back.hpp"
#include "runtime/continuation_source.hpp"
#include "runtime/lah_page_rec.hpp"
#include "runtime/lah_font.hpp"
#include "runtime/story_layout.hpp"
#include "runtime/utage_runtime.hpp"

#include <atomic>
#include <cstdint>
#include <utility>

using RawFuncPtr = void (*)(void* self, void* pageData, void* method);
using RawFindScenarioDataPtr = void* (*)(void* self, void* label, void* method);
using PageTextChangeFn = void (*)(void* self, void* adv_page, void* method);
using SelectionInitFn = void (*)(void* self, void* data, void* button_clicked_event, void* method);
using SelectionClearAllFn = void (*)(void* self, void* method);

// 原函数指针
static RawFuncPtr RawInitBase = nullptr; // 所有内容
static RawFuncPtr RawInitText = nullptr; // Text专用
static RawFindScenarioDataPtr RawFindScenarioData = nullptr;
static std::atomic<RawFindScenarioDataPtr> PositionFindScenarioData{nullptr};
void* FindScenarioDataForPosition(void* manager, void* label, const void* method) {
    const auto lookup = PositionFindScenarioData.load(std::memory_order_acquire);
    return lookup ? lookup(manager, label, const_cast<void*>(method)) : nullptr;
}
static void* (*PageRecStringNew)(const char*) = nullptr;
static PageTextChangeFn RawPageTextChange = nullptr;
static RawFuncPtr RawMessageTextChanged = nullptr;
static SelectionInitFn RawSelectionInit = nullptr;
static SelectionClearAllFn RawSelectionClearAll = nullptr;

static void* HookFindScenarioData(void* self, void* label, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawFindScenarioData(self, label, method);
    // Sample once at the capture admission boundary.  Every downstream
    // path compares this token; none is allowed to create a replacement epoch.
    const std::uint64_t captured_epoch = capture_pause_epoch.load(
        std::memory_order_acquire);
    void* scenario_data = nullptr;
    if (RawFindScenarioData) {
        scenario_data = RawFindScenarioData(self, label, method);
    }
    if (IsContinuationScenario(scenario_data)) return scenario_data;

    if (stop_reason.load(std::memory_order_acquire) == StopReason::user_pause
        || captured_epoch != capture_pause_epoch.load(
            std::memory_order_acquire)) {
        LOGI("[FindScenarioData] user pause, skipping scenario catch");
        return scenario_data;
    }

    std::string entry_label = read_il2cpp_string(label);

    if (g_runtime_config.enable_page_rec_debug) {
        ExportPageRecScenarios(scenario_data, self, entry_label, captured_epoch,
            [self, method](const std::string& name) -> void* {
                void* managed_label = PageRecStringNew(name.c_str());
                return managed_label ? RawFindScenarioData(self, managed_label, method) : nullptr;
            });
        return scenario_data;
    }

    if (!valid_ptr(scenario_data)) {
        LOGW("[FindScenarioData] scenarioData invalid entry=%s", entry_label.c_str());
        return scenario_data;
    }

    if (entry_label.empty()) {
        LOGW("[FindScenarioData] entry label is empty scenarioData=%p", scenario_data);
        return scenario_data;
    }

    // Admission is per logical Scene, after resolving this entry's owner.
    if (!CatchScenario(scenario_data, entry_label, {}, captured_epoch, self)) {
        LOGE("[FindScenarioData] failed to catch entry=%s", entry_label.c_str());
    }
    return scenario_data;
}

static void HookInitBase(void* self, void* pageData, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawInitBase(self, pageData, method);
    if (pageData == nullptr) {
        LOGE("[InitBase] pageData is nullptr!"); 
        if (RawInitBase) {
            RawInitBase(self, pageData, method);
        }
        return;
    };
    if (RawInitBase) {
        // 调用原函数
        RawInitBase(self, pageData, method);
    }
    CommandExamine(pageData, "base");
    return;
}

static void HookInitText(void* self, void* pageData, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawInitText(self, pageData, method);
    if (pageData == nullptr) {
        LOGE("[InitText] pageData is nullptr!"); 
        if (RawInitText) {
            RawInitText(self, pageData, method);
            return;
        }
    };
    if (RawInitText) {
        // 调用原函数
        RawInitText(self, pageData, method);  
    }
    CommandExamine(pageData, "text");  
    return;
}

static void ObservePageTextChange(void* self, void* adv_page, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawPageTextChange(self, adv_page, method);
    if (adv_page == nullptr) {
        LOGE("[PageTextChange] adv_page is nullptr!"); 
    };
    if (RawPageTextChange) {
        // 调用原函数
        RawPageTextChange(self, adv_page, method);  
    }
    SubmitPageTextChangeFn(adv_page);
    return;
}

// PageTextChange (including RemakeText) and ReadPageData both dispatch here.
// Utage has already set the full text and the independent typewriter length.
static void ObserveMessageTextChanged(void* ui, void* window, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawMessageTextChanged(ui, window, method);
    RawMessageTextChanged(ui, window, method);
    if (!g_runtime_config.enable_page_rec_debug || g_runtime_config.enable_page_rec_tasks)
        ApplyLahMessageFont(ui);
    het::story_layout::AfterTextChanged(ui);
}

static void ObserveSelectionClearAll(void* self, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawSelectionClearAll(self, method);
    ClearSelectionItems();
    if (RawSelectionClearAll) {
        // 调用原函数
        RawSelectionClearAll(self, method);  
    }
    LOGI("[SelectionClearAll] Cleared all selection items");
    return;
}

static void ObserveSelectionChange(void* self, void* data, void* button_clicked_event, void* method) {
    if (!het::runtime::BusinessEnabled()) return RawSelectionInit(self, data, button_clicked_event, method);
    if (data == nullptr) {
        LOGE("[SelectionInit] data is nullptr!"); 
    };
    if (RawSelectionInit) {
        // 调用原函数
        RawSelectionInit(self, data, button_clicked_event, method);  
    }
    SubmitSelectionItem(self);
    ApplyLahSelectionFont(self);
    return;
}

bool InstallCoreHooks(het::runtime::HookBatch& batch, std::string& error) {
    const auto& config = g_runtime_config;
    const auto& methods = het::runtime::Snapshot().methods;
    if (config.enable_page_rec_debug) {
        PageRecStringNew = het::utage::api.string_new;
    }
#define ADD(field, replacement, original) \
    if (!batch.Add(#replacement, methods.field, reinterpret_cast<void*>(replacement), \
                   reinterpret_cast<void**>(&original), error)) return false
    ADD(find_scenario_data, HookFindScenarioData, RawFindScenarioData);
    PositionFindScenarioData.store(RawFindScenarioData, std::memory_order_release);
    ADD(message_text_changed, ObserveMessageTextChanged, RawMessageTextChanged);
    if (!config.enable_page_rec_debug || config.enable_page_rec_tasks) {
        ADD(page_text_change, ObservePageTextChange, RawPageTextChange);
        ADD(ugui_selection_clear_all, ObserveSelectionClearAll, RawSelectionClearAll);
        ADD(ugui_selection_init, ObserveSelectionChange, RawSelectionInit);
    }
    if (config.enable_page_rec_debug) {
        ADD(init_base, HookInitBase, RawInitBase);
        ADD(init_text, HookInitText, RawInitText);
        if (!InstallLahPageRecHook(batch, error)) return false;
    }
#undef ADD
    return true;
}
