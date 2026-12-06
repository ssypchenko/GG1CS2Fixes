// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

namespace gg1 {
enum class Id : std::size_t { Ban, Phantom, Beam, Cleanup, Leaked, Hammer, PlayerList, Activator, Count };
constexpr std::size_t Count = static_cast<std::size_t>(Id::Count);
constexpr std::size_t Index(Id id) { return static_cast<std::size_t>(id); }
inline constexpr std::array<const char*, Count> Names = {
    "GameBanFix", "PhantomClientFix", "BeamFix", "SpawnGroupCleanupFix",
    "LeakedSpawnGroupsFix", "HammerUniqueIdFix", "ServerListPlayersFix", "TestActivatorCrashFix"
};
struct Configuration {
    std::array<bool, Count> enabled{};
    int updateIntervalSeconds = 5;
    bool logInitialisation = true;
    bool logActivations = false;
};
enum class State { Disabled, Prepared, Registered, Failed };
struct Module {
    Id id;
    bool (*prepare)(std::string&);
    bool (*start)(std::string&);
    bool (*stop)();
};
extern Configuration config;
extern std::array<State, Count> states;
extern std::array<std::atomic<std::uint64_t>, Count> activations;
extern const std::array<Module, Count> modules;
bool LoadConfiguration(const std::string& path, std::string& error);
bool Initialise(std::string& error);
bool Shutdown();
void Record(Id id, std::uint64_t count = 1);
const char* StateName(State state);
Module GameBan();
Module PhantomClient();
Module Beam();
Module SpawnCleanup();
Module LeakedSpawnGroups();
Module HammerId();
Module ServerList();
Module TestActivator();
}
