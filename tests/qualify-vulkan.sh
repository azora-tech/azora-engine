#!/usr/bin/env bash
# Run the native engine and verify an actual Vulkan readback without a desktop.
set -euo pipefail
cd "$(dirname "$0")/.."
export AZORA_RENDERER=vulkan AZORA_HEADLESS=1 AZORA_FRAME_LIMIT=8
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export AZORA_COMPILER_BIN="${AZORA_COMPILER_BIN:-$PWD/../azora-lang/build/release/azora}"
export AZORA_STDLIB="${AZORA_STDLIB:-$PWD/../azora-lang/std}"
for project in particles render-stages local-lights foliage weather-parts; do
    bash tools/harness.sh "tests/$project"
done

# scene-game tests a 120 Hz fixed timestep even when the game default differs.
AZORA_PHYSICS_RATE=120 bash tools/build.sh tests/scene-game run | grep -Fx 'scene game passed'

# The third-person scene also exercises skinning, project materials and textures.
scratch="$(mktemp -d "${TMPDIR:-/tmp}/azora-vulkan.XXXXXX")"
trap 'rm -rf "$scratch"' EXIT
export AZORA_WINDOW_SIZE=640x384 AZORA_CAPTURE="3:$scratch/frame.png"
bash tools/build.sh templates/third-person run > "$scratch/scene.log" 2>&1 || {
    cat "$scratch/scene.log"
    exit 1
}
if grep -E 'Validation Error|VUID-|azora-vulkan: (missing|invalid|.*failed)' "$scratch/scene.log"; then
    exit 1
fi
python3 - "$scratch/frame.png" <<'PY'
from pathlib import Path
import struct
import sys
import zlib

png = Path(sys.argv[1]).read_bytes()
if png[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack_from(">IIBB", png, 16) != (640, 384, 8, 6):
    sys.exit("Expected a 640x384 RGBA capture")
data = bytearray()
offset = 8
while offset < len(png):
    size, chunk = struct.unpack_from(">I4s", png, offset)
    if chunk == b"IDAT":
        data.extend(png[offset+8:offset+8+size])
    offset += size + 12
raw = zlib.decompress(data)
# Each row has one filter byte. A solid clear can have at most five
# different filtered rows plus the first row, regardless of clear color.
stride = 640 * 4 + 1
if len(raw) != stride * 384 or len({raw[i:i+stride] for i in range(0, len(raw), stride)}) < 16:
    sys.exit("The capture is incomplete or blank")
print("PASS Vulkan scene capture")
PY
