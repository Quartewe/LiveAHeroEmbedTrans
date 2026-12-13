#pragma once

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <array>
#include <map>
#include <string>

namespace het::scene::legacy {

using Row = std::array<int, 4>;
using Json = rapidjson::Value;
struct Index {
    std::map<Row, const Json*> texts;
    std::map<Row, std::map<std::string, std::string>> tokens;
};

inline bool ReadOrder(const Json& item, Row& key) {
    if (!item.IsObject() || !item.HasMember("order") || !item["order"].IsObject()) return false;
    const auto& order = item["order"];
    int i = 0;
    for (const char* name : {"label_index", "page_no", "cmd_index", "sub_index"}) {
        if (!order.HasMember(name) || !order[name].IsInt()) return false;
        key[i++] = order[name].GetInt();
    }
    return true;
}

template<typename Value, typename Visit>
bool VisitTexts(Value& items, const Visit& visit, int depth = 0) {
    if (!items.IsArray() || depth > 256) return false;
    for (auto& item : items.GetArray()) {
        if (!item.IsObject()) return false;
        if (item.HasMember("text")) {
            Row key;
            if (!ReadOrder(item, key) || !item.HasMember("translations") ||
                !item["translations"].IsObject() || !visit(key, item)) return false;
        }
        for (const char* field : {"branches", "options", "following_text"}) {
            if (item.HasMember(field) && !VisitTexts(item[field], visit, depth + 1)) return false;
        }
    }
    return true;
}

inline bool ReadTokens(const Json& doc, Index& index) {
    if (!doc.HasMember("protect") || !doc["protect"].IsArray()) return false;
    for (const auto& token : doc["protect"].GetArray()) {
        Row key;
        if (!ReadOrder(token, key) || !token.HasMember("label") || !token["label"].IsString() ||
            !token.HasMember("origin") || !token["origin"].IsString()) return false;
        if (!index.tokens[key].emplace(token["label"].GetString(), token["origin"].GetString()).second)
            return false;
    }
    return true;
}

// Project a completed whole-table translation onto a newly captured tree.
// Never copy an unrelated summary or mark a partially matched Scene complete.
inline bool Project(const std::string& oldJson, const std::string& sheet,
                    const std::string& language, std::string& captured) {
    rapidjson::Document old, doc;
    old.Parse(oldJson.data(), oldJson.size());
    doc.Parse(captured.data(), captured.size());
    auto lang = language.c_str();
    if (!old.IsObject() || !doc.IsObject() || !old.HasMember("scene") ||
        old["scene"] != sheet.c_str() || !old.HasMember("translated") ||
        !old["translated"].IsObject() || !old["translated"].HasMember(lang) ||
        !old["translated"][lang].IsTrue() || !old.HasMember("scene_items") ||
        !doc.HasMember("scene_items") || !doc.HasMember("translated") ||
        !doc["translated"].IsObject() || !doc["translated"].HasMember(lang)) return false;

    Index previous, current;
    if (!ReadTokens(old, previous) || !ReadTokens(doc, current)) return false;
    if (!VisitTexts(old["scene_items"], [&](Row key, const Json& item) {
        return previous.texts.emplace(key, &item).second;
    })) return false;

    auto& allocator = doc.GetAllocator();
    size_t matched = 0;
    if (!VisitTexts(doc["scene_items"], [&](Row key, Json& item) {
        auto found = previous.texts.find(key);
        if (found == previous.texts.end()) return false;
        const auto& row = *found->second;
        if (row["text"] != item["text"] || !row.HasMember("speaker") ||
            !item.HasMember("speaker") || row["speaker"] != item["speaker"] ||
            previous.tokens[key] != current.tokens[key]) return false;
        auto& translations = item["translations"];
        if (translations.HasMember(lang)) return true; // retain current official text
        const auto& saved = row["translations"];
        if (!saved.HasMember(lang) || !saved[lang].IsString() || !saved[lang].GetStringLength())
            return false;
        translations.AddMember(rapidjson::StringRef(lang), Json(saved[lang], allocator), allocator);
        ++matched;
        return true;
    }) || !matched) return false;
    doc["translated"][lang].SetBool(true);
    for (const char* field : {"provider", "model"}) {
        if (old.HasMember(field) && old[field].IsObject() && old[field].HasMember(lang) &&
            old[field][lang].IsString() && doc.HasMember(field) && doc[field].IsObject() &&
            !doc[field].HasMember(lang))
            doc[field].AddMember(rapidjson::StringRef(lang), Json(old[field][lang], allocator), allocator);
    }
    rapidjson::StringBuffer bytes;
    rapidjson::Writer<rapidjson::StringBuffer> writer(bytes);
    if (!doc.Accept(writer)) return false;
    captured.assign(bytes.GetString(), bytes.GetSize());
    return true;
}

} // namespace het::scene::legacy
