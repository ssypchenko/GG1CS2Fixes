// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#pragma once
#include <ISmmPlugin.h>
#include "engine2/ivengineserver2.h"
#include "engine2/isource2server.h"
#include "engine2/inetworkserverservice.h"
#include "engine2/networkgameserverbase.h"
#include "engine2/igameresourceservice.h"
#include "engine2/serversideclient.h"
#include "gameentitysystem.h"
#include "interfaces/interfaces.h"
#include "schemasystem/schemasystem.h"
#include "tier0/convar.h"
#include "khook.hpp"
#include "module_manager.h"
PLUGIN_GLOBALVARS();
#include <memory>
#include <mutex>
#include <string>

extern IVEngineServer2* g_pEngineServer2;
extern CGameEntitySystem* g_pEntitySystem;
CNetworkGameServerBase* GetNetworkGameServer();
CGlobalVars* GetGlobals();
void Message(const char* format, ...);
void Panic(const char* format, ...);

namespace gg1 {
void PrintServerListDiagnostics();
// KHook's Configure and Add queue registration. Check that the API accepted
// the request; this does not establish that the asynchronous patch has run.
template<class Hook> class CheckedFunction : public Hook {
public:
    using Hook::Hook;
    bool Register(void* address) {
        if (!address) return false;
        this->Configure(address);
        std::lock_guard lock(this->_hooks_stored);
        return this->_associated_hook_id != KHook::INVALID_HOOK;
    }
};
template<class Hook> class CheckedVirtual : public Hook {
public:
    using Hook::Hook;
    template<class T> bool Register(T* instance) {
        if (!instance) return false;
        this->Add(instance);
        std::lock_guard lock(this->_hooks_stored);
        return !this->_hook_ids_addr.empty();
    }
};
template<class H, class... Args>
bool InstallFunction(std::unique_ptr<H>& hook, void* address, std::string& error, Args... args) {
    hook = std::make_unique<H>(args...);
    if (hook->Register(address)) return true;
    hook.reset();
    error = "KHook rejected function registration";
    return false;
}
template<class H, class T, class... Args>
bool InstallVirtual(std::unique_ptr<H>& hook, T* instance, std::string& error, Args... args) {
    hook = std::make_unique<H>(args...);
    if (hook->Register(instance)) return true;
    hook.reset();
    error = "KHook rejected virtual registration";
    return false;
}
}
