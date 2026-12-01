#!/usr/bin/env bash
# Launch s_sprite2 in openMSX with debugging enabled (DEBUG_BREAK/DEBUG_PRINT).
#
# Usage:
#   ./run.sh [extra openMSX arguments...]
#
# Environment overrides:
#   OPENMSX_BIN  path to the openMSX executable
#   ROM          path to the ROM (default: out/s_sprite2.rom)
#   MACHINE      openMSX machine (default: C-BIOS_MSX2)
#   EXT          extra extension (default: none; set to "" to disable)

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

OPENMSX_BIN="${OPENMSX_BIN:-$(command -v openmsx || true)}"
if [[ -z "$OPENMSX_BIN" || ! -x "$OPENMSX_BIN" ]]; then
	echo "openMSX executable not found; set OPENMSX_BIN" >&2
	exit 1
fi

ROM="${ROM:-$SCRIPT_DIR/out/s_sprite2.rom}"
if [[ ! -f "$ROM" ]]; then
	echo "ROM not found: $ROM" >&2
	echo "Run ./build.sh first, or set ROM to another image." >&2
	exit 1
fi

MACHINE="${MACHINE:-C-BIOS_MSX2}"
EXT="${EXT-}"

#ARGS=(-machine "$MACHINE" -cart "$ROM" -ext debugdevice -script "$SCRIPT_DIR/debug_print_pvm.tcl")
ARGS=(-machine "$MACHINE" -cart "$ROM" -script "../../tools/script/openMSX/debugger_pvm.tcl")
echo ARGS:${ARGS[@]}
if [[ -n "$EXT" ]]; then
	ARGS+=(-ext "$EXT")
fi

exec "$OPENMSX_BIN" "${ARGS[@]}" "$@"
