// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/module_manager.h"
#include <cassert>
#include <string>
#include <vector>
#include <iostream>
using namespace gg1;
namespace gg1 { Configuration config; }
static std::vector<std::string> calls;
static int rejectPrepare=-1, rejectStart=-1;
template<Id id> bool Prepare(std::string& error) {
    calls.push_back("prepare:"+std::string(Names[Index(id)]));
    if (static_cast<int>(id)==rejectPrepare) { error="preflight failure"; return false; }
    return true;
}
template<Id id> bool Start(std::string& error) {
    calls.push_back("start:"+std::string(Names[Index(id)]));
    if (static_cast<int>(id)==rejectStart) { error="registration failure"; return false; }
    return true;
}
template<Id id> bool Stop() {
    calls.push_back("stop:"+std::string(Names[Index(id)])); return true;
}
template<Id id> Module Mock() { return {id,Prepare<id>,Start<id>,Stop<id>}; }
namespace gg1 {
Module GameBan(){return Mock<Id::Ban>();}
Module PhantomClient(){return Mock<Id::Phantom>();}
Module Beam(){return Mock<Id::Beam>();}
Module SpawnCleanup(){return Mock<Id::Cleanup>();}
Module LeakedSpawnGroups(){return Mock<Id::Leaked>();}
Module HammerId(){return Mock<Id::Hammer>();}
Module ServerList(){return Mock<Id::PlayerList>();}
Module TestActivator(){return Mock<Id::Activator>();}
}
int main() {
    std::string error;
    assert(Initialise(error));
    assert(calls.empty());
    assert(Shutdown());
    config.enabled[Index(Id::Ban)]=true;
    config.enabled[Index(Id::PlayerList)]=true;
    rejectPrepare=static_cast<int>(Id::PlayerList);
    assert(!Initialise(error));
    assert((calls==std::vector<std::string>{"prepare:GameBanFix","prepare:ServerListPlayersFix"}));
    calls.clear(); rejectPrepare=-1;
    rejectStart=static_cast<int>(Id::PlayerList);
    assert(!Initialise(error));
    assert((calls==std::vector<std::string>{"prepare:GameBanFix","prepare:ServerListPlayersFix","start:GameBanFix","start:ServerListPlayersFix","stop:ServerListPlayersFix","stop:GameBanFix"}));
    calls.clear(); rejectStart=-1;
    assert(Initialise(error));
    assert(states[Index(Id::Ban)]==State::Registered && states[Index(Id::Beam)]==State::Disabled);
    Record(Id::Ban,3);
    assert(activations[Index(Id::Ban)].load()==3);
    assert(Shutdown());
    assert(states[Index(Id::Ban)]==State::Disabled);
    assert(Shutdown());
    std::cout<<"Module manager mock tests passed\n";
}
