#!/usr/bin/env bash
# Build and run Sprite2 API tests in openMSX (headless).
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

OPENMSX_BIN="${OPENMSX_BIN:-$(command -v openmsx || true)}"
if [[ -z "$OPENMSX_BIN" || ! -x "$OPENMSX_BIN" ]]; then
	echo "openMSX not found; set OPENMSX_BIN" >&2
	exit 1
fi

OUTDIR="${OUTDIR:-/tmp/opencode/s_sprite2-test}"
ROM="${ROM:-$SCRIPT_DIR/out/sprite2_test.rom}"

mkdir -p "$OUTDIR"
rm -f "$OUTDIR/debug.txt"

echo "== Building test ROM =="
bash build.sh

echo "== Running tests in openMSX =="
SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}" \
SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}" \
OUTDIR="$OUTDIR" \
timeout 30 "$OPENMSX_BIN" \
	-machine C-BIOS_MSX2 \
	-cart "$ROM" \
	-ext debugdevice \
	-command "set renderer none" \
	-script "$SCRIPT_DIR/run_test.tcl" \
	> "$OUTDIR/openmsx.log" 2>&1 || true

echo "== openMSX log tail =="
tail -n 40 "$OUTDIR/openmsx.log" || true

if [[ -f "$OUTDIR/debug.txt" ]]; then
	echo "== debug output =="
	cat "$OUTDIR/debug.txt"
	if grep -q "SPRITE2_TEST_END PASS" "$OUTDIR/debug.txt"; then
		echo "RESULT: PASS"
		exit 0
	fi
fi

echo "RESULT: FAIL"
exit 1
