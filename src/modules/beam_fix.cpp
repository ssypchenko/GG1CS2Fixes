// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include "entity/cbeam.h"
namespace gg1 {
namespace {
using Hook=CheckedFunction<KHook::Member<CBeam,void,const Vector*>>;
void* originAddress=nullptr;
void* endAddress=nullptr;
std::unique_ptr<Hook> originHook,endHook;
bool HasField(const char* cls,const char* field) {
    auto* info=schema::GetSchemaClassInfo(cls);
    if (!info) return false;
    for (int i=0;i<info->m_nNumFields;++i)
        if (!V_strcmp(info->m_pFields[i].m_pName,field) && info->m_pFields[i].m_nSingleInheritanceOffset>0) return true;
    return false;
}
KHook::Return<void> Origin(CBeam* beam,const Vector* position) {
    if (!beam || !position || !beam->m_CBodyComponent() || !beam->m_CBodyComponent->m_pSceneNode() || beam->m_CBodyComponent()->m_pSceneNode()->m_pParent())
        return {KHook::Action::Ignore};
    beam->SetAbsOrigin(*position);
    Record(Id::Beam);
    return {KHook::Action::Supersede};
}
KHook::Return<void> End(CBeam* beam,const Vector* position) {
    if (!beam || !position || !beam->m_CBodyComponent() || !beam->m_CBodyComponent->m_pSceneNode() || beam->m_CBodyComponent()->m_pSceneNode()->m_pParent())
        return {KHook::Action::Ignore};
    beam->m_vecEndPos=*(const VectorWS*)position;
    Record(Id::Beam);
    return {KHook::Action::Supersede};
}
bool Prepare(std::string& error) {
    originAddress=Signature("SetBeamOrigin",error);
    if (!originAddress) return false;
    endAddress=Signature("SetBeamEndPos",error);
    if (!endAddress) return false;
    if (!HasField("CBaseEntity","m_CBodyComponent") || !HasField("CBodyComponent","m_pSceneNode") ||
        !HasField("CGameSceneNode","m_pParent") || !HasField("CGameSceneNode","m_vecAbsOrigin") ||
        !HasField("CBeam","m_vecEndPos")) { error="Required beam Schema fields are unavailable"; return false; }
    return true;
}
bool Start(std::string& error) {
    return InstallFunction(originHook,originAddress,error,Origin,nullptr) &&
           InstallFunction(endHook,endAddress,error,End,nullptr);
}
bool Stop() { endHook.reset(); originHook.reset(); return true; }
}
Module Beam() { return {Id::Beam,Prepare,Start,Stop}; }
}
