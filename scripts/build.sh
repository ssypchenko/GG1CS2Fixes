#!/usr/bin/env bash
# Run this script as a child process. No build is started automatically.
set -Eeuo pipefail
trap 'status=$?; printf "Build failed at line %s (status %s): %s\n" "$LINENO" "$status" "$BASH_COMMAND" >&2; exit "$status"' ERR
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ $# != 2 ]]; then
  printf 'Usage: bash scripts/build.sh /path/to/CS2Fixes /path/to/metamod-source\n' >&2
  exit 2
fi
[[ "$(uname -s)" == Linux && "$(uname -m)" == x86_64 ]] || { printf 'Linux x64 is required.\n' >&2; exit 2; }
upstream="$(cd -- "$1" && pwd)"
metamod="$(cd -- "$2" && pwd)"
check_revision() {
  local path="$1" expected="$2"
  [[ "$(git -C "$path" rev-parse HEAD)" == "$expected" ]] || { printf 'Unexpected revision in %s; expected %s\n' "$path" "$expected" >&2; exit 2; }
  [[ -z "$(git -C "$path" status --porcelain --untracked-files=no)" ]] || { printf 'Tracked changes in %s; use a clean dependency checkout.\n' "$path" >&2; exit 2; }
}
check_revision "$upstream" 2219d747ca1bf4bcfd3525e11dd76c721a16ca5c
check_revision "$upstream/sdk" 64de8f6101e0697d935ff607b2da4e7dd3bc94c7
check_revision "$upstream/hl2sdk-manifests" 1600a504c89d81e15938719336b7f750b8417d47
check_revision "$metamod" "$(git -C "$metamod" rev-parse 'refs/tags/2.0.0.1494^{commit}')"
check_revision "$metamod/third_party/khook" f5ce34b57db77bc250520c9861cd9136e89cb836
command -v ambuild >/dev/null
command -v python3 >/dev/null
test -f "$upstream/vendor/nlohmann/json.hpp"
test -f "$upstream/src/cs2_sdk/schema.cpp"
export GG1_UPSTREAM="$upstream" HL2SDKCS2="$upstream/sdk" HL2SDKMANIFESTS="$upstream/hl2sdk-manifests" MMSOURCE_DEV="$metamod"
mkdir -p "$root/build"
build_dir="$(mktemp -d "$root/build/manual.XXXXXXXX")"
cd "$build_dir"
python3 "$root/configure.py" --enable-optimize --sdks cs2 --targets x86_64 --hl2sdk-manifests "$HL2SDKMANIFESTS" --mms_path "$MMSOURCE_DEV"
ambuild
printf 'Package directory: %s/package/cs2\n' "$build_dir"
