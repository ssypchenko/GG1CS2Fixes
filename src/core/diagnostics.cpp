// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "native.h"
#include "version_gen.h"
#include <cstdarg>
#include <cstdio>
void Message(const char* fmt, ...) {
    char buffer[1024]{};
    va_list args; va_start(args,fmt); V_vsnprintf(buffer,sizeof(buffer),fmt,args); va_end(args);
    ConColorMsg(Color(255,0,255,255),"[GG1CS2Fixes] %s",buffer);
}
void Panic(const char* fmt, ...) {
    char buffer[1024]{};
    va_list args; va_start(args,fmt); V_vsnprintf(buffer,sizeof(buffer),fmt,args); va_end(args);
    Warning("[GG1CS2Fixes] %s",buffer);
}
CON_COMMAND_F(gg1fixes_status, "Show GG1CS2Fixes module registration status", FCVAR_GAMEDLL) {
    for (std::size_t i=0;i<gg1::Count;++i)
        Message("%-26s %s\n",gg1::Names[i],gg1::StateName(gg1::states[i]));
    Message("Registered does not certify runtime compatibility.\n");
}
CON_COMMAND_F(gg1fixes_stats, "Show GG1CS2Fixes activation counters", FCVAR_GAMEDLL) {
    for (std::size_t i=0;i<gg1::Count;++i)
        Message("%-26s %llu\n",gg1::Names[i],static_cast<unsigned long long>(gg1::activations[i].load(std::memory_order_relaxed)));
    gg1::PrintServerListDiagnostics();
}
CON_COMMAND_F(gg1fixes_version, "Show GG1CS2Fixes build information", FCVAR_GAMEDLL) {
    Message("%s | Linux x64 | CS2Fixes v2.2.1 | ServerListPlayersFix v2.2\n",PLUGIN_FULL_VERSION);
    Message("SDK: 64de8f6101e0697d935ff607b2da4e7dd3bc94c7\n");
}
