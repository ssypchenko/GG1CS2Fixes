// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "entity2/entityidentity.h"
#include "entity2/variant.h"
namespace gg1 {
namespace {
using Hook=CheckedFunction<KHook::Member<CEntityIdentity,bool,CUtlSymbolLarge*,CEntityInstance*,CEntityInstance*,variant_t*,CPulseArgumentPack*,CPulseInputParamMap*>>;
void* address=nullptr;
std::unique_ptr<Hook> hook;
KHook::Return<bool> Pre(CEntityIdentity* entity,CUtlSymbolLarge* input,CEntityInstance* activator,CEntityInstance*,variant_t*,CPulseArgumentPack*,CPulseInputParamMap*) {
    if (!activator && entity && input && entity->GetClassname() && input->String() &&
        !V_strnicmp(entity->GetClassname(),"filter_",7) && !V_strcasecmp(input->String(),"TestActivator")) {
        Record(Id::Activator);
        return {KHook::Action::Supersede,true};
    }
    return {KHook::Action::Ignore,false};
}
bool Prepare(std::string& error) { address=Signature("CEntityIdentity_AcceptInput",error); return address!=nullptr; }
bool Start(std::string& error) { return InstallFunction(hook,address,error,Pre,nullptr); }
bool Stop() { hook.reset(); address=nullptr; return true; }
}
Module TestActivator() { return {Id::Activator,Prepare,Start,Stop}; }
}
