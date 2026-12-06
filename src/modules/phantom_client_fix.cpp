// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "core/native.h"
#include "core/gamedata.h"
#include <immintrin.h>
namespace gg1 {
namespace {
using Hook=CheckedFunction<KHook::Function<CServerSideClient*,int64_t,const __m128i*,unsigned int,int64_t,char,void*>>;
void* address=nullptr;
std::unique_ptr<Hook> hook;
KHook::Return<CServerSideClient*> Pre(int64_t,const __m128i*,unsigned int,int64_t,char,void*) {
    auto* server=GetNetworkGameServer();
    auto* globals=GetGlobals();
    // If dependencies are not ready, leave the engine in charge.
    if (!server || !globals || globals->maxClients!=server->m_Clients.Count())
        return {KHook::Action::Ignore,nullptr};
    for (auto* client:server->m_Clients) {
        if (client && client->GetSignonState()<SIGNONSTATE_CONNECTED) {
            Record(Id::Phantom);
            return {KHook::Action::Supersede,static_cast<CServerSideClient*>(client)};
        }
    }
    return {KHook::Action::Supersede,nullptr};
}
bool Prepare(std::string& error) { address=Signature("GetFreeClient",error); return address!=nullptr; }
bool Start(std::string& error) { return InstallFunction(hook,address,error,Pre,nullptr); }
bool Stop() { hook.reset(); address=nullptr; return true; }
}
Module PhantomClient() { return {Id::Phantom,Prepare,Start,Stop}; }
}
