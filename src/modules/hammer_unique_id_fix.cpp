// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
namespace gg1 {
namespace {
void* address=nullptr;
bool patched=false;
bool Prepare(std::string& error) {
    address=Signature("SetSchemaHammerUniqueId",error);
    if (!address) return false;
    if (*static_cast<std::uint8_t*>(address)!=0x75) { error="Hammer patch expected JNZ (0x75)"; return false; }
    return true;
}
bool Start(std::string& error) {
    if (!ReplaceCodeByte(address,0x75,0xEB,error)) return false;
    patched=true; Record(Id::Hammer); return true;
}
bool Stop() {
    if (!patched) return true;
    std::string error;
    if (!ReplaceCodeByte(address,0xEB,0x75,error)) { Panic("Hammer patch rollback: %s\n",error.c_str()); return false; }
    patched=false; address=nullptr; return true;
}
}
Module HammerId() { return {Id::Hammer,Prepare,Start,Stop}; }
}
