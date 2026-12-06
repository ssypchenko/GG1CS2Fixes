// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "module_manager.h"
#include <fstream>
#include <filesystem>
#include <vendor/nlohmann/json.hpp>
#include <cstdio>

namespace gg1 {
Configuration config;
using Json = nlohmann::json;
static bool Boolean(const Json& object, const char* name, bool& result) {
    const auto it = object.find(name);
    if (it == object.end()) return true;
    if (!it->is_boolean()) return false;
    result = it->get<bool>();
    return true;
}
bool LoadConfiguration(const std::string& path, std::string& error) {
    config = {};
    std::error_code ec;
    bool exists = std::filesystem::exists(path, ec);
    if (ec) { error = "Cannot inspect configuration: " + ec.message(); return false; }
    if (!exists) {
        std::fprintf(stderr, "[GG1CS2Fixes] Configuration absent; all modules disabled.\n");
        return true;
    }
    std::ifstream file(path);
    if (!file) { error = "Cannot read configuration"; return false; }
    auto root = Json::parse(file, nullptr, false, true);
    if (!root.is_object() || !root.contains("ConfigVersion") || root["ConfigVersion"] != 1 ||
        !root.contains("Modules") || !root["Modules"].is_object()) {
        error = "Invalid configuration or unsupported ConfigVersion"; return false;
    }
    for (const auto& [key, value] : root.items()) {
        if (key != "ConfigVersion" && key != "Modules" && key != "Logging")
            std::fprintf(stderr, "[GG1CS2Fixes] Unknown configuration key: %s\n", key.c_str());
    }
    const auto& values = root["Modules"];
    for (const auto& [key, value] : values.items()) {
        std::size_t i = 0;
        for (; i < Count && key != Names[i]; ++i) {}
        if (i == Count) {
            std::fprintf(stderr, "[GG1CS2Fixes] Unknown module: %s\n", key.c_str()); continue;
        }
        if (i == Index(Id::PlayerList)) {
            if (!value.is_object() || !Boolean(value, "Enabled", config.enabled[i])) {
                error = "ServerListPlayersFix requires an object and Boolean Enabled"; return false;
            }
            auto interval = value.find("UpdateIntervalSeconds");
            if (interval != value.end()) {
                if (!interval->is_number_integer() || *interval < 1 || *interval > 300) {
                    error = "UpdateIntervalSeconds must be an integer from 1 to 300"; return false;
                }
                config.updateIntervalSeconds = interval->get<int>();
            }
            for (const auto& [k, v] : value.items())
                if (k != "Enabled" && k != "UpdateIntervalSeconds")
                    std::fprintf(stderr, "[GG1CS2Fixes] Unknown ServerListPlayersFix key: %s\n", k.c_str());
        } else {
            if (!value.is_boolean()) { error = key + " must be Boolean"; return false; }
            config.enabled[i] = value.get<bool>();
        }
    }
    if (auto it = root.find("Logging"); it != root.end()) {
        if (!it->is_object() || !Boolean(*it, "LogModuleInitialisation", config.logInitialisation) ||
            !Boolean(*it, "LogFixActivations", config.logActivations)) {
            error = "Invalid Logging section"; return false;
        }
        if (auto level = it->find("Level"); level != it->end() && *level != "Information") {
            error = "Only Information logging level is supported"; return false;
        }
        for (const auto& [k, v] : it->items())
            if (k != "Level" && k != "LogModuleInitialisation" && k != "LogFixActivations")
                std::fprintf(stderr, "[GG1CS2Fixes] Unknown logging key: %s\n", k.c_str());
    }
    return true;
}
}
