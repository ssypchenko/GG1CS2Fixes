# GG1CS2Fixes

Development source for a minimal Linux x64 Metamod plugin. **Not a tested or deployable release.**

Only F01, F03, F10, F12, F13, F14, F18 and M10 are included. All other CS2Fixes functionality, including competitive cooldown filtering, is excluded. Each approved module is explicitly enabled in the supplied configuration; absent modules are disabled. Configuration changes require a full server restart.

## Manual Linux build

Use a Linux x64 Steam Runtime 3-compatible build environment, AMBuild 2.2, Python 3, a C++20 compiler and lld. The build is never triggered automatically.

Install AMBuild from the selected upstream revision in your build environment (a Python virtual environment is recommended):

```bash
python3 -m pip install 'git+https://github.com/alliedmodders/ambuild.git@5b0aa725beef33c9cf6a1b00659a010c3d9120d3'
```

Clone the exact upstream source and Metamod revisions, including submodules:

```bash
git clone --recurse-submodules --branch v2.2.1 https://github.com/Source2ZE/CS2Fixes.git
git clone --recurse-submodules --branch 2.0.0.1494 https://github.com/alliedmodders/metamod-source.git
```

From this repository, run:

```bash
bash scripts/build.sh /absolute/path/to/CS2Fixes /absolute/path/to/metamod-source
```

The script verifies dependency revisions and creates a new build directory. It does not modify the source checkouts. The optional GitHub workflow runs only on manual dispatch; see below. Metamod 2.0.0.1494 is a prerelease; the target server's exact version must be checked before deployment.

## Configuration and deployment

After a successful build and review, stop the server. Back up the existing configuration. Disable standalone ServerListPlayersFix, CS2Fixes and GameBanFix. Copy the generated package's contents to `game/csgo`, preserving existing user configuration on upgrades. Set only the desired module flags in `addons/gg1cs2fixes/configs/modules.jsonc`. Start the server; check `meta list`, `gg1fixes_status`, `gg1fixes_stats`, `gg1fixes_version`. Use a full restart rather than hot-loading or unloading.

To roll back, stop the server, remove the GG1 VDF from `addons/metamod`, restore the previous ServerListPlayersFix loader if needed, and restart.

See [source provenance](docs/UPSTREAM.md) and [verification status](docs/TESTING.md). GPL-3.0; original authors and notices retained.

## Manual GitHub build

Open [Actions — Build Linux](https://github.com/ssypchenko/GG1CS2Fixes/actions/workflows/build-linux.yml), select `Run workflow` on `main`, and start the build. Alternatively run `gh workflow run build-linux.yml --repo ssypchenko/GG1CS2Fixes --ref main`. No push, pull request or scheduled build is configured. A successful run publishes an installation artifact named `GG1CS2Fixes-linux` for 30 days, not a GitHub Release. The Steam Runtime 3 image tag follows upstream; the resolved image digest is recorded in each run log.
