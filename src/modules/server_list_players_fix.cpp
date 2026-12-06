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
void UpdatePlayers() {
    auto* globals=GetGlobals();
    auto* entities=GameEntitySystem();
    auto* steam=SteamGameServer();
    if (!globals || !entities || !steam) return;
    for (int i=0;i<globals->maxClients;++i) {
        CPlayerSlot slot(i);
        auto* id=g_pEngineServer2->GetClientSteamID(slot);
        if (!id || !id->IsValid() || !id->BIndividualAccount()) continue;
        auto* entity=entities->GetEntityInstance(CEntityIndex(i+1));
        if (!entity || !entity->GetClassname() || V_strcmp(entity->GetClassname(),"cs_player_controller")) continue;
        auto* controller=static_cast<CBasePlayerController*>(entity);
        if (!controller->IsConnected() || controller->m_bIsHLTV() || controller->m_steamID()!=id->ConvertToUint64()) continue;
        const char* name=controller->GetPlayerName();
        if (name && *name && steam->BUpdateUserData(*id,name,g_pSource2GameClients->GetPlayerScore(slot)))
            Record(Id::PlayerList);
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
    for (const auto* name:{"m_steamID","m_iszPlayerName","m_iConnected","m_bIsHLTV"}) {
        bool found=false;
        for (int i=0;i<info->m_nNumFields;++i)
            if (!V_strcmp(info->m_pFields[i].m_pName,name) && info->m_pFields[i].m_nSingleInheritanceOffset>0) { found=true; break; }
        if (!found) { error=std::string("Missing player Schema field: ")+name; return false; }
    }
    return true;
}
bool Start(std::string& error) {
    next={}; return InstallVirtual(hook,g_pSource2Server,error,&IServerGameDLL::GameFrame,nullptr,Frame);
}
bool Stop() { hook.reset(); next={}; return true; }
}
Module ServerList() { return {Id::PlayerList,Prepare,Start,Stop}; }
}
