# GG1CS2Fixes development rules
- Linux x64 only. C++20, AMBuild 2.2. Build manually, locally or via workflow_dispatch. No automatically triggered CI or publication.
- Only F01, F03, F10, F12, F13, F14, F18 and M10 are approved.
- Do not introduce unrelated hooks, timers, events, player managers, gameplay changes or competitive cooldown filtering.
- Initialise only explicitly enabled modules. Validate signatures and dependencies before mutation. Roll back on failure.
- Use British English for comments, logs and documentation. Preserve upstream GPL notices and record source revisions.
- Compile where possible, and report actual verification separately from proposed optional game tests.
