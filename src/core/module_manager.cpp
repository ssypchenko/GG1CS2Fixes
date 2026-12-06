// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "module_manager.h"
#include <cstdio>
#include <exception>
namespace gg1 {
std::array<State, Count> states{};
std::array<std::atomic<std::uint64_t>, Count> activations{};
// Register the game system last; no fallible module follows it.
const std::array<Module, Count> modules = {
    GameBan(), PhantomClient(), Beam(), SpawnCleanup(), HammerId(), ServerList(), TestActivator(), LeakedSpawnGroups()
};
static std::array<bool, Count> started{};
const char* StateName(State s) {
    switch (s) {
        case State::Disabled: return "Disabled";
        case State::Prepared: return "Prepared";
        case State::Registered: return "Registered";
        case State::Failed: return "Failed";
    }
    return "Unknown";
}
bool Shutdown() {
    bool success = true;
    for (auto it = modules.rbegin(); it != modules.rend(); ++it) {
        auto i = Index(it->id);
        if (!started[i]) continue;
        if (it->stop()) { started[i] = false; states[i] = State::Disabled; }
        else { states[i] = State::Failed; success = false; }
    }
    return success;
}
bool Initialise(std::string& error) {
    states.fill(State::Disabled);
    for (auto& counter : activations) counter.store(0, std::memory_order_relaxed);
    for (const auto& module : modules) {
        const auto i = Index(module.id);
        if (!config.enabled[i]) continue;
        try {
            if (!module.prepare(error)) { states[i] = State::Failed; error = std::string(Names[i]) + ": " + error; return false; }
        } catch (const std::exception& e) { states[i] = State::Failed; error = std::string(Names[i]) + ": " + e.what(); return false; }
        states[i] = State::Prepared;
    }
    for (const auto& module : modules) {
        const auto i = Index(module.id);
        if (!config.enabled[i]) continue;
        started[i] = true; // Include a partially initialised module in rollback.
        bool ok = false;
        try { ok = module.start(error); }
        catch (const std::exception& e) { error = e.what(); }
        if (!ok) {
            const auto detail = std::string(Names[i]) + ": " + error;
            bool rolledBack = Shutdown();
            states[i] = State::Failed;
            error = detail + (rolledBack ? "; changes rolled back" : "; ROLLBACK FAILED: stop the server");
            return false;
        }
        states[i] = State::Registered;
        if (config.logInitialisation) std::fprintf(stderr, "[GG1CS2Fixes] %s registered\n", Names[i]);
    }
    return true;
}
void Record(Id id, std::uint64_t count) {
    activations[Index(id)].fetch_add(count, std::memory_order_relaxed);
    if (config.logActivations) std::fprintf(stderr, "[GG1CS2Fixes] %s: %llu\n", Names[Index(id)], static_cast<unsigned long long>(count));
}
}
