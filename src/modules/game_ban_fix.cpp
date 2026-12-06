// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "tier0/utlmap.h"
namespace gg1 {
namespace {
struct CGcBanInformation_t { uint32_t m_uiReason; double m_dblUnk; double m_dblExpiration; uint32_t m_uiAccountId; };
using BanMap = CUtlOrderedMap<uint32,CGcBanInformation_t,uint32>;
using Hook = CheckedFunction<KHook::Function<void>>;
BanMap* map = nullptr;
void* address = nullptr;
std::unique_ptr<Hook> hook;
KHook::Return<void> Post() {
    // Preserve the original ban check and do not implement F02.
    if (!KHook::WasOriginalFunctionSkipped() && map && map->Count()>0) {
        auto count=map->Count();
        map->RemoveAll();
        Record(Id::Ban,static_cast<std::uint64_t>(count));
    }
    return {KHook::Action::Ignore};
}
bool Prepare(std::string& error) {
    address=Signature("GameSystem_Think_CheckSteamBan",error);
    if (!address) return false;
    map=static_cast<BanMap*>(RipRelative("CCSGameRules__sm_mapGcBanInformation",3,sizeof(BanMap),error));
    return map!=nullptr;
}
bool Start(std::string& error) { return InstallFunction(hook,address,error,nullptr,Post); }
bool Stop() { hook.reset(); map=nullptr; address=nullptr; return true; }
}
Module GameBan() { return {Id::Ban,Prepare,Start,Stop}; }
}
