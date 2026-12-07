// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
// ServerListPlayersFix: Copyright (C) 2024 Poggu, GPL-3.0.
#include "core/native.h"
#include "entity/cbaseplayercontroller.h"
#include "steam/steam_gameserver.h"
#include <chrono>
namespace gg1 {
namespace {
using Hook=CheckedVirtual<KHook::Virtual<IServerGameDLL,void,bool,bool,bool>>;
std::unique_ptr<Hook> hook;
using Clock=std::chrono::steady_clock;
Clock::time_point next{};
// Polling diagnostics: no extra work on frames between polling cycles.
enum class Metric : std::size_t {
    Cycles, NoGlobals, NoEntitySystem, NoSteam, SlotsScanned, SteamIds,
    Controllers, EmptyNames, Attempts, Accepted, Rejected, Count
};
constexpr std::size_t MetricCount = static_cast<std::size_t>(Metric::Count);
std::array<std::atomic<std::uint64_t>, MetricCount> metrics{};
constexpr std::array<const char*, MetricCount> metricNames = {
    "Poll cycles", "No globals", "No entity system", "No Steam API", "Slots scanned",
    "Steam IDs returned", "Controllers found", "Empty names", "Update attempts",
    "Updates accepted", "Updates rejected"
};
void CountMetric(Metric metric) {
    metrics[static_cast<std::size_t>(metric)].fetch_add(1, std::memory_order_relaxed);
}
void UpdatePlayers() {
    CountMetric(Metric::Cycles);
    auto* globals=GetGlobals();
    if (!globals) { CountMetric(Metric::NoGlobals); return; }
    auto* entities=GameEntitySystem();
    if (!entities) { CountMetric(Metric::NoEntitySystem); return; }
    auto* steam=SteamGameServer();
    if (!steam) { CountMetric(Metric::NoSteam); return; }

    // Match ServerListPlayersFix v2.2. The engine can supply IDs for bots
    // which do not pass the individual Steam account validation.
    // Never manufacture an ID, name or score; use the engine's own data.
    for (int i=0;i<globals->maxClients;++i) {
        CountMetric(Metric::SlotsScanned);
        CPlayerSlot slot(i);
        auto* id=g_pEngineServer2->GetClientSteamID(slot);
        if (!id) continue;
        CountMetric(Metric::SteamIds);
        auto* entity=entities->GetEntityInstance(CEntityIndex(i+1));
        if (!entity) continue;
        CountMetric(Metric::Controllers);
        auto* controller=static_cast<CBasePlayerController*>(entity);
        const char* name=controller->GetPlayerName();
        if (!name) { CountMetric(Metric::EmptyNames); continue; }
        if (!*name) CountMetric(Metric::EmptyNames);
        CountMetric(Metric::Attempts);
        if (steam->BUpdateUserData(*id,name,g_pSource2GameClients->GetPlayerScore(slot))) {
            CountMetric(Metric::Accepted);
            Record(Id::PlayerList);
        } else {
            CountMetric(Metric::Rejected);
        }
    }
}
KHook::Return<void> Frame(IServerGameDLL*,bool,bool,bool) {
    auto now=Clock::now();
    if (now>=next) { next=now+std::chrono::seconds(config.updateIntervalSeconds); UpdatePlayers(); }
    return {KHook::Action::Ignore};
}
bool Prepare(std::string& error) {
    auto* info=schema::GetSchemaClassInfo("CBasePlayerController");
    if (!info) { error="Player controller Schema class unavailable"; return false; }
    for (const auto* name:{"m_iszPlayerName"}) {
        bool found=false;
        for (int i=0;i<info->m_nNumFields;++i)
            if (!V_strcmp(info->m_pFields[i].m_pName,name) && info->m_pFields[i].m_nSingleInheritanceOffset>0) { found=true; break; }
        if (!found) { error=std::string("Missing player Schema field: ")+name; return false; }
    }
    return true;
}
bool Start(std::string& error) {
    for (auto& metric : metrics) metric.store(0, std::memory_order_relaxed);
    next={}; return InstallVirtual(hook,g_pSource2Server,error,&IServerGameDLL::GameFrame,nullptr,Frame);
}
bool Stop() { hook.reset(); next={}; return true; }
}
void PrintServerListDiagnostics() {
    if (states[Index(Id::PlayerList)] != State::Registered) return;
    Message("ServerListPlayersFix polling diagnostics:\n");
    for (std::size_t i=0; i<MetricCount; ++i)
        Message("  %-23s %llu\n", metricNames[i], static_cast<unsigned long long>(metrics[i].load(std::memory_order_relaxed)));
}
Module ServerList() { return {Id::PlayerList,Prepare,Start,Stop}; }
}
