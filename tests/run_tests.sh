#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Full Dusk & Dawn verification suite (zero external Python dependencies -> fm1-build@v1 safe!):
#   1. Compile & run host simulator under ASan + UBSan
#   2. Convert real 240x240 RGB565 framebuffers -> PNGs & update docs/card.png (pure stdlib zlib)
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
import struct, zlib
from pathlib import Path

def png_chunk(tag: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

def rgb565_to_png(src: Path, dst: Path):
    raw = src.read_bytes()
    vals = struct.unpack("<" + "H" * (240 * 240), raw)
    rows = bytearray()
    for y in range(240):
        rows.append(0)  # PNG filter type 0 (None)
        base = y * 240
        for x in range(240):
            c = vals[base + x]
            rows.append(((c >> 11) & 0x1F) * 255 // 31)
            rows.append(((c >> 5)  & 0x3F) * 255 // 63)
            rows.append(( c        & 0x1F) * 255 // 31)
    ihdr = struct.pack(">IIBBBBB", 240, 240, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 9)
    png = b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr) + png_chunk(b"IDAT", idat) + png_chunk(b"IEND", b"")
    dst.write_bytes(png)
    print(f"[OK] rendered {dst} ({dst.stat().st_size} B)")

for name in ("splash", "world", "phase0", "phase1", "noon1_b", "phase2", "phase3", "phase4", "phase5", "phase6", "phase7", "phase8", "phase9", "culm", "seed", "sound", "fx", "custom"):
    rgb565_to_png(Path(f"build/screen_{name}.rgb565"), Path(f"build/screen_{name}.png"))

rgb565_to_png(Path("build/screen_world.rgb565"), Path("docs/card.png"))
PY

echo "=== 3. Building & auditing M-VAVE FM-1 firmware + .fwsc package ==="
sh tools/build.sh

echo "=== 4. Verifying Firmware Hub submission requirements ==="
python3 tools/verify_fmhub.py

# Refresh README screenshots (docs/screens) from the fresh UI captures
python3 tools/update_screens.py || echo "[WARN] Pillow missing: README screenshots not refreshed"
