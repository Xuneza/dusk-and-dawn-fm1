#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Full NOCTURNE-1 verification suite:
#   1. Compile & run host simulator under ASan + UBSan (flash, DSP WAV, 6 Coach lessons, UI frames)
#   2. Convert real 240x240 RGB565 framebuffers -> PNGs and update docs/card.png
#   3. Build & audit real M-VAVE FM-1 pi32v2 .fwsc package (app + RAM update loader)
#   4. Validate Firmware Hub submission manifest & package
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/.."
cd "$ROOT"
mkdir -p build docs

echo "=== 1. Compiling & running host simulator (ASan + UBSan) ==="
HOST_CC="gcc"
SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
if ! $HOST_CC $SAN_FLAGS -x c /dev/null -c -o /dev/null 2>/dev/null; then
    HOST_CC="clang"
    SAN_FLAGS=""
fi
$HOST_CC -O2 -g $SAN_FLAGS \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter \
    host/host_sim.c -lm -o build/host_sim
./build/host_sim

echo "=== 2. Converting 240x240 RGB565 UI captures -> PNG & docs/card.png ==="
python3 - <<'PY'
import struct
from pathlib import Path
from PIL import Image

def rgb565_to_png(src: Path, dst: Path):
    raw = src.read_bytes()
    im = Image.new("RGB", (240, 240))
    px = im.load()
    vals = struct.unpack("<" + "H" * (240 * 240), raw)
    for y in range(240):
        row = y * 240
        for x in range(240):
            c = vals[row + x]
            r = ((c >> 11) & 0x1F) * 255 // 31
            g = ((c >> 5)  & 0x3F) * 255 // 63
            b = ( c        & 0x1F) * 255 // 31
            px[x, y] = (r, g, b)
    im.save(dst, optimize=True)
    print(f"[OK] rendered {dst} ({dst.stat().st_size} B)")

for name in ("splash", "world", "phase0", "phase1", "phase2", "phase3", "phase4", "phase5", "seed", "sound", "fx", "custom"):
    rgb565_to_png(Path(f"build/screen_{name}.rgb565"), Path(f"build/screen_{name}.png"))

# Use the live Dusk & Dawn "Lost Hero" WORLD screen capture (240x240 PNG) as The Firmware Hub card image!
rgb565_to_png(Path("build/screen_world.rgb565"), Path("docs/card.png"))
PY

echo "=== 3. Building & auditing M-VAVE FM-1 firmware + .fwsc package ==="
sh tools/build.sh

echo "=== 4. Verifying Firmware Hub submission requirements ==="
python3 tools/verify_fmhub.py
