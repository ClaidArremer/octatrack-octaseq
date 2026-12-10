#!/usr/bin/env bash
# Copy OCTASEQ's module, its patches to octabam and its remix into an octabam checkout.
#   scripts/install-into-octabam.sh /path/to/octabam
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
ob="${1:?usage: $0 /path/to/octabam}"
[ -f "$ob/tools/build/build_bus.py" ] || { echo "$ob is not an octabam checkout" >&2; exit 1; }
apply() {  # patch: applied once; a clash is reported, not forced
    if git -C "$ob" apply --check "$here/octabam/patches/$1.patch" 2>/dev/null; then
        git -C "$ob" apply "$here/octabam/patches/$1.patch" && echo "  patched: $1"
    else
        echo "  [!] $1.patch does not apply to this octabam checkout (made for octabam ad1523f2)" >&2; exit 1
    fi
}
mkdir -p "$ob/modules/octaseq" "$ob/remixes/octaseq-alone"
cp -R "$here/octabam/modules/octaseq/." "$ob/modules/octaseq/"
cp "$here/octabam/remixes/octaseq-alone/"* "$ob/remixes/octaseq-alone/"
# SCALES: OCTASEQ's KEYBOARD takes the CHROMATIC LED pass and hands MIDI tracks back to kl_chromatic
if grep -q '0x400442E2, bytes.fromhex' "$ob/modules/scales/manifest.py"; then apply scales-leds; fi
# STORE: OCTASEQ keeps its settings with the project (octaseq.work)
grep -q '"OCTASEQ", "os"' "$ob/modules/store/manifest.py" || apply store-octaseq
echo "OCTASEQ installed. Build: (cd \"$ob\" && make image REMIX=octaseq-alone BUILD=1 VERSION=OCTASEQ1)"
