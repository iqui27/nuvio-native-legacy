#!/bin/bash
# Build and run real tizen-tpk/Video.cs against all 4 host profiles (NV_TPK40, NV_API8, NV_API9, NV_API11)
# and verify Program.cs / csproj wiring offline.
set -eu
cd "$(dirname "$0")/.."

dotnet_bin="${NUVIO_DOTNET:-}"
if [ -z "$dotnet_bin" ]; then
  dotnet_bin="$(command -v dotnet || true)"
fi
if [ -z "$dotnet_bin" ] && [ -x "$HOME/.dotnet/dotnet" ]; then
  dotnet_bin="$HOME/.dotnet/dotnet"
fi
[ -x "$dotnet_bin" ] || { echo "unverified: .NET SDK unavailable" >&2; exit 1; }

output_base="${NUVIO_HOST_TEST_DIR:-${TMPDIR:-/tmp}}"
work=$(mktemp -d "$output_base/nuvio-tpk-60-65-clock.XXXXXX")
trap 'rm -rf "$work"' EXIT

sdk8=$("$dotnet_bin" --list-sdks | awk '$1 ~ /^8\./ {v=$1} END {print v}')
if [ -n "$sdk8" ]; then printf '{"sdk":{"version":"%s"}}\n' "$sdk8" > "$work/global.json"; fi

repo="$PWD"
project="$repo/tests/tpk_60_65_clock/TpkClockGuard.csproj"

(
  cd "$work"
  for def in NV_TPK40 NV_API8 NV_API9 NV_API11; do
    DOTNET_CLI_TELEMETRY_OPTOUT=1 "$dotnet_bin" build "$project" -c Release --nologo -v q --source "$work" \
      -p:NvDefine="$def" -p:BaseIntermediateOutputPath="$work/obj-$def/" -p:OutputPath="$work/bin-$def/" \
      >"$work/build-$def.log" 2>&1 || { cat "$work/build-$def.log"; exit 1; }
    "$dotnet_bin" "$work/bin-$def/TpkClockGuard.dll"
  done
)

python3 - "$repo" <<'PY'
from pathlib import Path
import xml.etree.ElementTree as ET
import sys

repo = Path(sys.argv[1])
program = (repo / "tizen-tpk/Program.cs").read_text(encoding="utf-8")
assert "VersaoTizen()" in program, "Program.cs must expose VersaoTizen()"
assert 'Information.TryGetValue<string>("http://tizen.org/feature/platform.version"' in program
assert ", VersaoTizen());" in program, "Program.cs must pass VersaoTizen() into new Video(...)"

expected = {
    "tizen-tpk/NuvioTpk40/NuvioTpk40.csproj": "NV_TPK40",
    "tizen-tpk/NuvioTpk60/NuvioTpk60.csproj": "NV_API8",
    "tizen-tpk/NuvioTpk65/NuvioTpk65.csproj": "NV_API9",
    "tizen-tpk/NuvioTpk/NuvioTpk.csproj": "NV_API11",
}
for rel, token in expected.items():
    root = ET.parse(repo / rel).getroot()
    defs = "".join(el.text or "" for el in root.iter("DefineConstants"))
    assert token in defs, f"{rel} missing {token}"
    assert "NV_TPK40_65" not in defs, f"{rel} must not use compile-time NV_TPK40_65"
print("PASS: Program.cs VersaoTizen() wiring and csproj constant separation")
PY
