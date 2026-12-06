// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "version_gen.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>

IVEngineServer2* g_pEngineServer2 = nullptr;
CGameEntitySystem* g_pEntitySystem = nullptr;
CNetworkGameServerBase* GetNetworkGameServer() {
    return g_pNetworkServerService ? g_pNetworkServerService->GetIGameServer() : nullptr;
}
CGlobalVars* GetGlobals() {
    return g_pEngineServer2 ? g_pEngineServer2->GetServerGlobals() : nullptr;
}
class GG1CS2Fixes final : public ISmmPlugin {
public:
    bool Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late);
    bool Unload(char* error, size_t maxlen);
    bool Pause(char* error, size_t maxlen);
    bool Unpause(char*, size_t) { return true; }
    void AllPluginsLoaded() {}
    const char* GetAuthor() { return PLUGIN_AUTHOR; }
    const char* GetName() { return PLUGIN_DISPLAY_NAME; }
    const char* GetDescription() { return PLUGIN_DESCRIPTION; }
    const char* GetURL() { return PLUGIN_URL; }
    const char* GetLicense() { return PLUGIN_LICENSE; }
    const char* GetVersion() { return PLUGIN_FULL_VERSION; }
    const char* GetDate() { return __DATE__; }
    const char* GetLogTag() { return PLUGIN_LOGTAG; }
};
GG1CS2Fixes g_GG1CS2Fixes;
PLUGIN_EXPOSE(GG1CS2Fixes,g_GG1CS2Fixes);
bool GG1CS2Fixes::Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late) {
    PLUGIN_SAVEVARS();
    const std::string dir=std::string(Plat_GetGameDirectory())+"/csgo/addons/gg1cs2fixes/";
    std::string detail;
    try {
        if (!gg1::LoadConfiguration(dir+"configs/modules.jsonc",detail)) {
            V_snprintf(error,maxlen,"%s",detail.c_str()); return false;
        }
        const auto enabled=[](gg1::Id id) { return gg1::config.enabled[gg1::Index(id)]; };
        bool any=std::any_of(gg1::config.enabled.begin(),gg1::config.enabled.end(),[](bool v){return v;});
        if (any && !KHook::__exported__khook) { V_snprintf(error,maxlen,"KHook is unavailable; check the Metamod version"); return false; }
        if (late && any) { V_snprintf(error,maxlen,"Restart the server to load enabled GG1CS2Fixes modules"); return false; }
        GET_V_IFACE_CURRENT(GetEngineFactory,g_pCVar,ICvar,CVAR_INTERFACE_VERSION);
        if (enabled(gg1::Id::Phantom)||enabled(gg1::Id::Cleanup)||enabled(gg1::Id::PlayerList)) {
            GET_V_IFACE_CURRENT(GetEngineFactory,g_pEngineServer2,IVEngineServer2,SOURCE2ENGINETOSERVER_INTERFACE_VERSION);
        }
        if (enabled(gg1::Id::Phantom)||enabled(gg1::Id::Cleanup)||enabled(gg1::Id::Leaked)) {
            GET_V_IFACE_ANY(GetEngineFactory,g_pNetworkServerService,INetworkServerService,NETWORKSERVERSERVICE_INTERFACE_VERSION);
        }
        if (enabled(gg1::Id::PlayerList)||enabled(gg1::Id::Beam)) {
            GET_V_IFACE_CURRENT(GetEngineFactory,g_pSchemaSystem,ISchemaSystem,SCHEMASYSTEM_INTERFACE_VERSION);
            GET_V_IFACE_CURRENT(GetEngineFactory,g_pGameResourceServiceServer,IGameResourceService,GAMERESOURCESERVICESERVER_INTERFACE_VERSION);
        }
        if (enabled(gg1::Id::PlayerList)) {
            GET_V_IFACE_ANY(GetServerFactory,g_pSource2Server,ISource2Server,SOURCE2SERVER_INTERFACE_VERSION);
            GET_V_IFACE_ANY(GetServerFactory,g_pSource2GameClients,IServerGameClients,SOURCE2GAMECLIENTS_INTERFACE_VERSION);
        }
        const bool needsSignatures=enabled(gg1::Id::Ban)||enabled(gg1::Id::Phantom)||enabled(gg1::Id::Beam)||enabled(gg1::Id::Cleanup)||enabled(gg1::Id::Leaked)||enabled(gg1::Id::Hammer)||enabled(gg1::Id::Activator);
        if (needsSignatures && !gg1::LoadGameData(dir+"gamedata/gg1cs2fixes.jsonc",detail)) {
            V_snprintf(error,maxlen,"%s",detail.c_str()); return false;
        }
        if (!gg1::Initialise(detail)) { V_snprintf(error,maxlen,"%s",detail.c_str()); return false; }
        META_CONVAR_REGISTER(FCVAR_RELEASE|FCVAR_GAMEDLL);
        Message("Initialisation completed. KHook registration is asynchronous; runtime tests are required.\n");
        return true;
    } catch (const std::exception& e) {
        const bool ok=gg1::Shutdown();
        V_snprintf(error,maxlen,"%s%s",e.what(),ok?"":"; rollback failed");
        return false;
    }
}
bool GG1CS2Fixes::Unload(char* error,size_t maxlen) {
    if (!gg1::Shutdown()) { V_snprintf(error,maxlen,"Cannot safely remove all modules; stop the server"); return false; }
    ConVar_Unregister();
    return true;
}
bool GG1CS2Fixes::Pause(char* error,size_t maxlen) {
    V_snprintf(error,maxlen,"Pause is unsupported; change the configuration and restart");
    return false;
}
