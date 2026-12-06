// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "leaked_spawn_groups_system.h"
CGameSystem g_GameSystem;
CBaseGameSystemFactory** CBaseGameSystemFactory::sm_pFirst=nullptr;
CGameSystemStaticCustomFactory<CGameSystem>* CGameSystem::sm_Factory=nullptr;
namespace {
CGameSystemEventDispatcher** dispatchers=nullptr;
CUtlVector<AddedGameSystem_t>* gameSystems=nullptr;
CBaseGameSystemFactory** factoryHead=nullptr;
}
namespace gg1 {
namespace {
bool Prepare(std::string& error) {
    factoryHead=static_cast<CBaseGameSystemFactory**>(RipRelative("IGameSystem_InitAllSystems_pFirst",3,sizeof(void*),error));
    if (!factoryHead) return false;
    dispatchers=static_cast<CGameSystemEventDispatcher**>(RipRelative("IGameSystem_LoopPostInitAllSystems_pEventDispatcher",3,sizeof(void*),error));
    if (!dispatchers) return false;
    gameSystems=static_cast<CUtlVector<AddedGameSystem_t>*>(RipRelative("IGameSystem_LoopDestroyAllSystems_s_GameSystems",2,sizeof(CUtlVector<AddedGameSystem_t>),error));
    return gameSystems!=nullptr;
}
bool Start(std::string&) {
    CBaseGameSystemFactory::sm_pFirst=factoryHead;
    CGameSystem::sm_Factory=new CGameSystemStaticCustomFactory<CGameSystem>("GG1CS2Fixes_GameSystem",&g_GameSystem);
    return CGameSystem::sm_Factory!=nullptr;
}
bool Stop() {
    if (!CGameSystem::sm_Factory) return true;
    if (!dispatchers || !gameSystems || !factoryHead) return false;
    auto* dispatcher=*dispatchers;
    if (dispatcher && dispatcher->m_funcListeners) {
        auto& listeners=*dispatcher->m_funcListeners;
        FOR_EACH_VEC_BACK(listeners,i) {
            auto& entries=listeners[i];
            FOR_EACH_VEC_BACK(entries,j) {
                if (entries[j]==&g_GameSystem) entries.FastRemove(j);
            }
        }
    }
    FOR_EACH_VEC_BACK(*gameSystems,i) {
        if ((*gameSystems)[i].m_pGameSystem==&g_GameSystem) gameSystems->FastRemove(i);
    }
    auto* factory=CGameSystem::sm_Factory;
    factory->DestroyGameSystem(&g_GameSystem);
    if (!factory->Destroy()) { Panic("Game system factory removal failed. Stop the server.\n"); return false; }
    CGameSystem::sm_Factory=nullptr;
    return true;
}
}
Module LeakedSpawnGroups() { return {Id::Leaked,Prepare,Start,Stop}; }
}
GS_EVENT_MEMBER(CGameSystem,PostSpawnGroupLoad) {
    auto* server=GetNetworkGameServer();
    if (!server) return;
    auto& groups=server->m_SpawnGroups;
    for (auto* base:server->m_Clients) {
        if (!base) continue;
        auto* client=static_cast<CServerSideClient*>(base);
        auto& loaded=client->m_LoadedSpawnGroups;
        // The loaded group vector is sorted. Check IDs as well as count.
        bool matches = loaded.Count() == groups.Count();
        if (matches) {
            int i = 0;
            for (const auto& group : groups) {
                if (loaded[i++] != group.key) { matches = false; break; }
            }
        }
        if (matches) continue;
        loaded.RemoveAll();
        for (const auto& group:groups) loaded.AddToTail(group.key);
        gg1::Record(gg1::Id::Leaked);
    }
}
