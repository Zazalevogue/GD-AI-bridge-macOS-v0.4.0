// Other mods: inventory, settings, editor buttons, declared capabilities. Main thread only.
#include "Mods.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/Dispatch.hpp>
#include <Geode/loader/SettingV3.hpp>

using namespace geode::prelude;

namespace {
    std::string str(matjson::Value const& input, char const* key) {
        return input.contains(key) ? input[key].asString().unwrapOr("") : "";
    }

    // Any installed mod except this one (the AI must not change the bridge's own settings).
    Mod* otherMod(matjson::Value const& input) {
        auto mod = Loader::get()->getInstalledMod(str(input, "mod"));
        return mod == Mod::get() ? nullptr : mod;
    }

    ApiResult mods(matjson::Value const&) {
        auto list = matjson::Value::array();
        for (auto mod : Loader::get()->getAllMods()) {
            if (mod == Mod::get()) continue;
            auto entry = matjson::makeObject({
                {"id", std::string(mod->getID().c_str())},
                {"name", std::string(mod->getName().c_str())},
                {"description", mod->getDescription().value_or("")},
                {"version", mod->getVersion().toVString()},
                {"enabled", mod->isOrWillBeEnabled()},
                {"loaded", mod->isLoaded()},
                {"settings", mod->getSettingKeys().size()},
            });
            auto raw = mod->getMetadata().getRawJSON();
            if (raw.contains("data") && raw["data"].isObject() && raw["data"].contains("gd-ai-bridge")) {
                entry["bridge"] = raw["data"]["gd-ai-bridge"];
            }
            list.push(entry);
        }
        return ApiResult::ok(matjson::makeObject({{"protocol", 1}, {"mods", list}}));
    }

    ApiResult getSettings(matjson::Value const& input) {
        auto mod = otherMod(input);
        if (!mod) return ApiResult::error(404, "Unknown mod");
        auto list = matjson::Value::array();
        for (auto const& key : mod->getSettingKeys()) {
            auto setting = mod->getSetting(key);
            if (!setting) continue;
            auto entry = matjson::makeObject({
                {"key", key},
                {"name", setting->getDisplayName()},
                {"description", setting->getDescription().value_or("")},
                {"requires_restart", setting->requiresRestart()},
            });
            matjson::Value value;
            if (setting->save(value)) entry["value"] = value;
            list.push(entry);
        }
        return ApiResult::ok(matjson::makeObject({{"settings", list}}));
    }

    // Only simple types can be written; the setting itself enforces its limits.
    ApiResult setSetting(matjson::Value const& input) {
        auto mod = otherMod(input);
        if (!mod) return ApiResult::error(404, "Unknown mod");
        auto setting = mod->getSetting(str(input, "key"));
        if (!setting || !input.contains("value")) return ApiResult::error(400, "Send {\"mod\", \"key\", \"value\"}");
        auto const& v = input["value"];

        if (auto s = cast::typeinfo_pointer_cast<BoolSettingV3>(setting); s && v.isBool()) {
            s->setValue(v.asBool().unwrapOr(false));
        } else if (auto s = cast::typeinfo_pointer_cast<IntSettingV3>(setting); s && v.isNumber()) {
            s->setValue(static_cast<int64_t>(v.asDouble().unwrapOr(0)));
        } else if (auto s = cast::typeinfo_pointer_cast<FloatSettingV3>(setting); s && v.isNumber()) {
            s->setValue(v.asDouble().unwrapOr(0));
        } else if (auto s = cast::typeinfo_pointer_cast<StringSettingV3>(setting); s && v.isString()) {
            s->setValue(v.asString().unwrapOr(""));
        } else {
            return ApiResult::error(400, "Only bool, int, float and string settings can be changed, with a value of the same type");
        }
        matjson::Value now;
        (void)setting->save(now);
        return ApiResult::ok(matjson::makeObject({{"value", now}, {"requires_restart", setting->requiresRestart()}}));
    }

    std::string labelOf(CCNode* node) {
        if (auto l = typeinfo_cast<CCLabelBMFont*>(node)) return l->getString();
        if (auto l = typeinfo_cast<CCLabelTTF*>(node)) return l->getString();
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            auto text = labelOf(child);
            if (!text.empty()) return text;
        }
        return "";
    }

    // Walk the visible scene; `path` is the list of child indexes, e.g. "2.0.5".
    void collect(CCNode* node, std::string const& path, std::string owner, std::string const& filter, matjson::Value& out) {
        if (!node->isVisible() || out.size() >= 300) return;
        std::string id = node->getID().c_str();
        // Mods name their nodes "author.mod/name".
        if (auto slash = id.find('/'); slash != std::string::npos) owner = id.substr(0, slash);

        if (auto item = typeinfo_cast<CCMenuItem*>(node); item && item->isEnabled()) {
            if (filter.empty() || owner == filter) {
                out.push(matjson::makeObject({
                    {"path", path},
                    {"id", id},
                    {"mod", owner},
                    {"label", labelOf(node)},
                    {"class", std::string(cocos::getObjectName(node))},
                }));
            }
        }
        int i = 0;
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            auto next = path.empty() ? std::to_string(i) : path + "." + std::to_string(i);
            collect(child, next, owner, filter, out);
            i++;
        }
    }

    ApiResult getUi(matjson::Value const& input) {
        if (!LevelEditorLayer::get()) return ApiResult::error(409, "Open a level in the editor first");
        auto scene = CCDirector::get()->getRunningScene();
        auto list = matjson::Value::array();
        collect(scene, "", "", str(input, "mod"), list);
        return ApiResult::ok(matjson::makeObject({{"buttons", list}}));
    }

    ApiResult pressButton(matjson::Value const& input) {
        if (!LevelEditorLayer::get()) return ApiResult::error(409, "Open a level in the editor first");
        CCNode* node = CCDirector::get()->getRunningScene();
        for (auto const& part : string::split(str(input, "path"), ".")) {
            auto index = numFromString<int>(part);
            if (!index) return ApiResult::error(400, "Send {\"path\", \"id\"} exactly as returned by GET /ui");
            auto children = node->getChildren();
            auto i = index.unwrap();
            if (!children || i < 0 || i >= static_cast<int>(children->count()) ) {
                return ApiResult::error(409, "The interface changed, list it again");
            }
            node = static_cast<CCNode*>(children->objectAtIndex(i));
            if (!node->isVisible()) return ApiResult::error(409, "The interface changed, list it again");
        }
        auto item = typeinfo_cast<CCMenuItem*>(node);
        if (!item || !item->isEnabled() || std::string(node->getID().c_str()) != str(input, "id")) {
            return ApiResult::error(409, "The interface changed, list it again");
        }
        // Keep the button alive: its callback may remove it from the screen.
        Ref<CCMenuItem> keep = item;
        item->activate();
        return ApiResult::ok(matjson::makeObject({{"pressed", true}}));
    }

    // Transport: a Geode Dispatch event named "ribomdev.gd-ai-bridge/call/<mod id>".
    ApiResult callCapability(matjson::Value const& input) {
        auto mod = otherMod(input);
        if (!mod || !mod->isLoaded()) return ApiResult::error(404, "Mod is not installed or not loaded");
        auto capability = str(input, "capability");
        auto raw = mod->getMetadata().getRawJSON();
        bool declared = false;
        if (raw.contains("data") && raw["data"].contains("gd-ai-bridge")) {
            auto const& decl = raw["data"]["gd-ai-bridge"];
            if (decl["protocol"].asInt().unwrapOr(0) == 1) {
                for (auto const& c : decl["capabilities"]) {
                    if (c["id"].asString().unwrapOr("") == capability) declared = true;
                }
            }
        }
        if (!declared) return ApiResult::error(400, "The mod does not declare this capability");

        matjson::Value args = input.contains("input") ? input["input"] : matjson::Value::object();
        matjson::Value result;
        auto event = std::string("ribomdev.gd-ai-bridge/call/") + mod->getID().c_str();
        bool handled = Dispatch<std::string_view, matjson::Value const&, matjson::Value&>(event)
            .send(capability, args, result);
        if (!handled) return ApiResult::error(501, "The mod declares this capability but did not answer");
        return ApiResult::ok(matjson::makeObject({{"result", result}}));
    }
}

std::vector<ApiRoute> modRoutes() {
    return {
        {"GET", "/mods", "Installed Geode mods with state and optional gd-ai-bridge declaration", mods},
        {"GET", "/mods/settings", "Settings of a mod. Query: mod", getSettings},
        {"POST", "/mods/settings", "Change a setting: {\"mod\", \"key\", \"value\"} (bool, int, float, string)", setSetting},
        {"GET", "/ui", "Visible buttons on screen, including those added by mods. Query: mod", getUi},
        {"POST", "/ui/press", "Press a button: {\"path\", \"id\"} from GET /ui", pressButton},
        {"POST", "/capabilities/call", "Call a declared capability: {\"mod\", \"capability\", \"input\"}", callCapability},
    };
}
