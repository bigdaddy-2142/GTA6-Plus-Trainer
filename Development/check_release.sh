#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ $# != 3 ]]; then
  echo "Usage: $0 /absolute/path/original-trainer.dll /absolute/path/candidate.asi /absolute/path/MapBlips.asi"
  exit 2
fi
gcc -O2 -pthread -o test_loader test_loader.c test_resize_shim.s
mkdir -p release-check
for mode in $(seq 0 21); do
  ./test_loader "$1" "$2" "$mode" "$3" > "release-check/mode-$mode.txt" 2>&1 || { cat "release-check/mode-$mode.txt"; exit 1; }
done
grep -q 'PASS RELEASE GATE: actual relocated RawInputData' release-check/mode-0.txt
grep -q 'PASS RELEASE GATE: relocated dedicated raw mouse sink callback' release-check/mode-0.txt
grep -q 'PASS controller isolation:' release-check/mode-0.txt
grep -q 'PASS branding: original title, measured neon emblem' release-check/mode-0.txt
grep -q 'PASS Plus theme:' release-check/mode-0.txt
grep -q 'PASS Stay Clean:' release-check/mode-0.txt
grep -q 'PASS nearest garage actions:' release-check/mode-0.txt
grep -q 'PASS Force Everyone Out: all three stock action calls restored.' release-check/mode-0.txt
grep -q 'PASS Force Everyone Out native translation and no Plus emblem' release-check/mode-0.txt
grep -q 'PASS Rename Vehicle:' release-check/mode-0.txt
grep -q "PASS garage layout: one full-width group with two interior columns" release-check/mode-0.txt
grep -q "PASS garage emblems:" release-check/mode-0.txt
grep -q 'PASS Saved cars group' release-check/mode-0.txt
echo "Offline release gate: PASS (22 loader modes)."
echo "LIVE INPUT CAPTURE: still requires the actual game checks in RELEASE-CHECKLIST.md before verified publication."
