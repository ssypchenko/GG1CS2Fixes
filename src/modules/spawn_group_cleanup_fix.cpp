// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "entity2/entitykeyvalues.h"
#include <set>
namespace gg1 {
namespace {
using CreateHook=CheckedFunction<KHook::Member<CGameEntitySystem,ILoadingSpawnGroup*,SpawnGroupHandle_t,const CUtlVector<const CEntityKeyValues*>*,const matrix3x4a_t*,const char*,CreateSpawnGroupType_t,const void*,CUtlVector<CEntityHandle>*,bool>>;
using UnloadHook=CheckedVirtual<KHook::Virtual<IVEngineServer2,void,SpawnGroupHandle_t,ESpawnGroupUnloadOption>>;
using StartupHook=CheckedVirtual<KHook::Virtual<INetworkServerService,void,const GameSessionConfiguration_t&,ISource2WorldSession*,const char*>>;
std::set<SpawnGroupHandle_t> unloading;
void* address=nullptr;
std::unique_ptr<CreateHook> createHook;
std::unique_ptr<UnloadHook> unloadHook;
std::unique_ptr<StartupHook> startupHook;
KHook::Return<ILoadingSpawnGroup*> Create(CGameEntitySystem*,SpawnGroupHandle_t group,const CUtlVector<const CEntityKeyValues*>*,const matrix3x4a_t*,const char* filter,CreateSpawnGroupType_t,const void*,CUtlVector<CEntityHandle>*,bool) {
    if (!filter || V_strcmp(filter,"cs_respawn") || !unloading.contains(group)) return {KHook::Action::Ignore,nullptr};
    Record(Id::Cleanup); return {KHook::Action::Supersede,nullptr};
}
KHook::Return<void> Unload(IVEngineServer2*,SpawnGroupHandle_t group,ESpawnGroupUnloadOption) {
    unloading.insert(group); return {KHook::Action::Ignore};
}
KHook::Return<void> Startup(INetworkServerService*,const GameSessionConfiguration_t&,ISource2WorldSession*,const char*) {
    unloading.clear(); return {KHook::Action::Ignore};
}
bool Prepare(std::string& error) { address=Signature("CGameEntitySystem_CreateEntities",error); return address!=nullptr; }
bool Start(std::string& error) {
    unloading.clear();
    return InstallVirtual(startupHook,g_pNetworkServerService,error,&INetworkServerService::StartupServer,nullptr,Startup) &&
           InstallVirtual(unloadHook,g_pEngineServer2,error,&IVEngineServer2::UnloadSpawnGroup,Unload,nullptr) &&
           InstallFunction(createHook,address,error,Create,nullptr);
}
bool Stop() { createHook.reset(); unloadHook.reset(); startupHook.reset(); unloading.clear(); return true; }
}
Module SpawnCleanup() { return {Id::Cleanup,Prepare,Start,Stop}; }
}
