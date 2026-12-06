# Source provenance

The approved base is CS2Fixes v2.2.1, commit `2219d747ca1bf4bcfd3525e11dd76c721a16ca5c`. ServerListPlayersFix comes from `ssypchenko/ServerListPlayersFix` at `70fb33c9ca949976c41d85860d87d6f416d78768` (main source identical to upstream v2.2).

The GitHub API cannot create a branch in this independent repository from an upstream commit object that is not present. Import the full original history from a network-enabled Git checkout with these commands, without merging unrelated features:

```bash
git fetch https://github.com/Source2ZE/CS2Fixes.git refs/tags/v2.2.1
git branch upstream 2219d747ca1bf4bcfd3525e11dd76c721a16ca5c
git push origin upstream
```

If a branch with that name already exists, inspect it before changing anything. Do not force-push.

The manual build uses the exact upstream checkout for SDK/schema helpers and nlohmann JSON; AMBuild compiles only the sources listed in AMBuilder. This avoids carrying unrelated features and preserves original files without rewriting them. Future updates require reviewing module-specific signatures, Schema fields, ABI and Valve fixes. No automatic merge.

| Module | Upstream source |
| --- | --- |
| F01 | src/detours.cpp, src/addresses.h, post-check only |
| F03 | src/detours.cpp, src/utils/utils.cpp |
| F10 | src/detours.cpp, src/cs2_sdk/entity/cbeam.h |
| F12 | src/detours.cpp, src/virtual_hooks.cpp (UnloadSpawnGroup, StartupServer) |
| F13 | src/gamesystem.cpp, src/gamesystem.h |
| F14 | src/patches.cpp, src/mempatch.cpp, gamedata/cs2fixes.jsonc |
| F18 | ServerListPlayersFix/serverlistplayersfix.cpp |
| M10 | src/detours.cpp, TestActivator null-activator guard |

Build references: Metamod `551efc551e811a88370d7d77e9199bc8dbfcde2a` (2.0.0.1494, prerelease); KHook `f5ce34b57db77bc250520c9861cd9136e89cb836`; AMBuild reference `5b0aa725beef33c9cf6a1b00659a010c3d9120d3` (8 November 2026). AMBuild revision is recommended but not verified by the build script. Native compilation and a full vulnerability review remain outstanding.
