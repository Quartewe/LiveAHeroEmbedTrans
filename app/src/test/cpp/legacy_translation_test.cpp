// g++ -std=c++17 -Iapp/src/main/jni -isystem app/src/main/jni/third_party/rapidjson/include app/src/test/cpp/legacy_translation_test.cpp
#include "scene/legacy_translation.hpp"
#include <cassert>

int main() {
    using het::scene::legacy::Project;
    const std::string old = R"({
      "scene":"table","translated":{"zh-cn":true},"protect":[],
      "provider":{"zh-cn":"manual"},"summary":{"zh-cn":"whole table"},
      "scene_items":[
        {"order":{"label_index":1,"page_no":0,"cmd_index":0,"sub_index":0},
         "speaker":"mc","text":"same","translations":{"zh-cn":"other"}},
        {"branches":[{"options":[
          {"order":{"label_index":8,"page_no":0,"cmd_index":0,"sub_index":0},
           "speaker":"mc","text":"same","translations":{"zh-cn":"selected"}}
        ]}]}
      ]})";
    const std::string empty = R"({
      "scene":"part","translated":{"zh-cn":false},"protect":[],"provider":{},"summary":{},
      "scene_items":[{"branches":[{"options":[
        {"order":{"label_index":8,"page_no":0,"cmd_index":0,"sub_index":0},
         "speaker":"mc","text":"same","translations":{}}
      ]}]}]})";
    auto result = empty;
    assert(!Project(old, "different", "zh-cn", result));
    assert(!Project(old, "table", "en", result));
    assert(result == empty);
    assert(Project(old, "table", "zh-cn", result));
    rapidjson::Document doc;
    doc.Parse(result.c_str());
    assert(doc["scene"] == "part" && doc["translated"]["zh-cn"].IsTrue());
    assert(doc["provider"]["zh-cn"] == "manual" && doc["summary"].ObjectEmpty());
    assert(doc["scene_items"][0]["branches"][0]["options"][0]["translations"]["zh-cn"] == "selected");

    for (const std::string token : {"same", "mc", "8"}) {
        auto changed = empty;
        changed.replace(changed.find(token), token.size(), token == "8" ? "9" : "different");
        const auto before = changed;
        assert(!Project(old, "table", "zh-cn", changed));
        assert(changed == before);
    }
}
