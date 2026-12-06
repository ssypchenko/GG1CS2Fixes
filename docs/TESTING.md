# Verification status

Development source only. No Linux native build or CS2 runtime test has been completed. Do not treat registration as proof of compatibility.

Optional game checks:
- F01: legitimate players connect after a banned player is rejected. Check repeated banned connections, simultaneous penalties and console spam. Verify F02 is not present.
- F03: genuinely full servers reject new players; stale slots are reused without disconnecting connected players.
- F10: test parented and unparented beams and lasers.
- F12: round restart, map change and unloading spawn groups.
- F13: verify client group list after repeated group loads; check equal-count/different-ID and timing cases.
- F14: inspect Hammer IDs; check signature and original byte; verify restoration.
- F18: actual Steam users, names and scores, bots/SourceTV excluded; no duplicate plugin.
- M10: null activator filter input and normal filter operations.
- Each module individually disabled; all disabled; invalid configuration; mismatched signature; cold start and server shutdown.
- Compare tick time and CPU against the same server without the plugin.

Extended tests are optional. Report unperformed tests explicitly. Before any production use, at least compile, inspect the load log, and confirm ordinary players can connect. Retain the old plugin for rollback.

Optional standalone module-manager mock test (does not load CS2 or Metamod):

```bash
g++ -std=c++20 -Wall -Wextra -Werror src/core/module_manager.cpp tests/module_manager_test.cpp -o /tmp/gg1-module-test && /tmp/gg1-module-test
```
