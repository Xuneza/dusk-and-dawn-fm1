#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build NOCTURNE-1 for the M-VAVE FM-1:
  1. Compiles & links firmware/nocturne.c with JieLi pi32v2 clang -> build/nocturne.bin
  2. Compiles & links bsp/loader/loader.c (RAM update loader)    -> build/loader/ota.bin
  3. Audits both ELFs (RAM-only .ram_text, RAM-only loader, no soft-double / 64-bit div,
     explicit 0x856014 & 0xB36014 flash chip support, memory budgets)
  4. Packages build/nocturne-<ver>.fwsc via bsp/tools/fm1pkg.py (with verified AC79 SDK)
"""
import argparse
import hashlib
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BSP = ROOT / "bsp"
FW = ROOT / "firmware"
OUT = ROOT / "build"
LDR_OUT = OUT / "loader"

sys.path.insert(0, str(ROOT / "tools"))
import lz4blk  # noqa: E402

APP_XIP = 0x02000120
APP_SLOT = 0x8DFBC
LOADER_LOAD = 0x01C0A800
LOADER_NAME = b"usb_hid_ota.bin"
DEFAULT_PRODUCT = "FM-1_7390210"
DEFAULT_VERSION = "2.1.0"

CFLAGS = [
    "-Os",
    "-ffunction-sections",
    "-fno-builtin",
    "-Wall",
    "-Wextra",
    "-Wno-unused-function",
    "-Wno-unused-parameter",
]

FORBIDDEN_SYMS = {
    "__adddf3", "__subdf3", "__muldf3", "__divdf3",
    "__extendsfdf2", "__truncdfsf2", "__fixdfsi", "__floatsidf",
    "__divdi3", "__udivdi3", "__moddi3", "__umoddi3",
}


def run(cmd, cwd=ROOT, capture=False):
    r = subprocess.run(cmd, cwd=cwd, capture_output=capture, text=True)
    if r.returncode != 0:
        if capture:
            sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit(f"command failed ({r.returncode}): {' '.join(map(str, cmd))}")
    return r.stdout if capture else ""


def crc16(d: bytes, c: int = 0) -> int:
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else c << 1
        c &= 0xFFFF
    return c


def ldr_head(dcrc: int, a: int, b: int, attr: int, name: bytes) -> bytes:
    body = struct.pack("<HIIBBH16s", dcrc, a, b, attr, 0, 0, name)
    return struct.pack("<H", crc16(body)) + body


def ldr_wrap(image: bytes) -> bytes:
    """Pack raw RAM loader binary into SPL-compatible JLFS + 4 KiB LZ4 block container."""
    blocks = bytearray()
    for i in range(0, len(image), 4096):
        raw = image[i:i + 4096]
        c = lz4blk.compress(raw)
        if len(c) > 4096 or lz4blk.decompress(c) != raw:
            raise SystemExit(f"loader: block {i // 4096} LZ4 verify/size failed ({len(c)} B)")
        blocks += struct.pack("<II", len(c), len(raw)) + c
    inner = ldr_head(crc16(image), len(image), LOADER_LOAD, 0, LOADER_NAME)
    body = inner + bytes(blocks)
    return ldr_head(crc16(body), 0x20, len(body), 0x41, LOADER_NAME) + body


def build_loader(tc: Path) -> Path:
    LDR_OUT.mkdir(parents=True, exist_ok=True)
    cc = [str(tc / "pi32v2/bin/clang"), "-target", "pi32v2"]
    ld = str(tc / "pi32v2/bin/ld")
    objcopy = str(tc / "common/bin/objcopy")
    objdump = str(tc / "common/bin/objdump")

    inc = [f"-I{BSP / 'chip'}", f"-I{BSP / 'boards/fm1'}", f"-I{BSP / 'loader'}"]
    run([*cc, "-c", str(BSP / "loader/crt0_ldr.S"), "-o", str(LDR_OUT / "crt0_ldr.o")])
    run([*cc, *CFLAGS, *inc, "-c", str(BSP / "loader/loader.c"), "-o", str(LDR_OUT / "loader.o")])
    elf = LDR_OUT / "loader.elf"
    run([ld, "--gc-sections", "-e", "_start", "-T", str(BSP / "loader/loader.ld"),
         str(LDR_OUT / "crt0_ldr.o"), str(LDR_OUT / "loader.o"), "-o", str(elf)])

    raw_bin = LDR_OUT / "loader.bin"
    run([objcopy, "-O", "binary", "-j", ".text", str(elf), str(raw_bin)])

    # Audit: loader must reside 100% in RAM (no XIP sections, no XIP branches)
    hdr = run([objdump, "-h", str(elf)], capture=True)
    for ln in hdr.splitlines():
        m = re.match(r"\s*\d+\s+(\.\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)", ln)
        if m and int(m[2], 16) and m[1] in (".text", ".bss", ".data"):
            addr, sz = int(m[3], 16), int(m[2], 16)
            assert 0x01C00000 <= addr and addr + sz <= 0x01C80000, f"loader section outside RAM: {ln}"

    dis = run([objdump, "-d", "-mcpu=r3", "-mattr=+fprev1", str(elf)], capture=True)
    for ln in dis.splitlines():
        if re.search(r"\b(?:call|goto)\b", ln):
            t = re.search(r": ([0-9a-f]+) >", ln)
            if t:
                addr = int(t[1], 16)
                assert 0x01C00000 <= addr < 0x01C80000, f"loader jumps outside RAM: {ln}"

    raw_bytes = raw_bin.read_bytes()
    assert b"FELUCCA-LOADER-1" in raw_bytes[:128], "loader missing FELUCCA-LOADER-1 marker"
    ota_bytes = ldr_wrap(raw_bytes)
    ota_path = LDR_OUT / "ota.bin"
    ota_path.write_bytes(ota_bytes)
    print(f"[OK] loader: {len(raw_bytes)} B raw -> {len(ota_bytes)} B LZ4 ota.bin (100% RAM audited)")
    return ota_path


def build_app(tc: Path, product: str, version: str) -> Path:
    OUT.mkdir(parents=True, exist_ok=True)
    cc = [str(tc / "pi32v2/bin/clang"), "-target", "pi32v2"]
    ld = str(tc / "pi32v2/bin/ld")
    objcopy = str(tc / "common/bin/objcopy")
    objdump = str(tc / "common/bin/objdump")

    inc = [f"-I{BSP / 'chip'}", f"-I{BSP / 'boards/fm1'}", f"-I{FW}"]
    defs = [f'-DDUSKDAWN_ID="{product}"', f'-DDUSKDAWN_VER="{version}"']

    run([*cc, "-c", str(BSP / "chip/crt0.S"), "-o", str(OUT / "crt0.o")])
    run([*cc, "-c", str(BSP / "chip/fm1_vec.S"), "-o", str(OUT / "vec.o")])
    run([*cc, "-c", str(BSP / "chip/fm1_isr.S"), "-o", str(OUT / "isr.o")])
    run([*cc, *CFLAGS, *inc, *defs, "-c", str(FW / "nocturne.c"), "-o", str(OUT / "nocturne.o")])

    elf = OUT / "nocturne.elf"
    run([ld, "--gc-sections", "-e", "_start", "-T", str(FW / "app.ld"),
         str(OUT / "crt0.o"), str(OUT / "vec.o"), str(OUT / "isr.o"),
         str(OUT / "nocturne.o"), "-o", str(elf)])

    # Audit 1: Check for forbidden soft-double or 64-bit div routines
    syms = run([objdump, "-t", str(elf)], capture=True)
    found_forbidden = []
    for sym in FORBIDDEN_SYMS:
        if re.search(rf"\b{re.escape(sym)}\b", syms):
            found_forbidden.append(sym)
    if found_forbidden:
        raise SystemExit(f"AUDIT FAILED: forbidden runtime symbols linked: {found_forbidden}")

    # Audit 2: .ram_text must have zero calls/branches to XIP
    rt_dis = run([objdump, "-d", "-mcpu=r3", "-mattr=+fprev1", "-j", ".ram_text", str(elf)], capture=True)
    for ln in rt_dis.splitlines():
        if re.search(r"\b(?:call|goto)\b", ln):
            t = re.search(r": ([0-9a-f]+) >", ln)
            if t:
                addr = int(t[1], 16)
                assert 0x01C00000 <= addr < 0x01C80000, f".ram_text jumps to XIP: {ln}"

    # Audit 2b: CPU.md silicon erratum — no 64-bit multiplies adjacent to 16-bit loads
    full_dis = run([objdump, "-d", "-mcpu=r3", "-mattr=+fprev1", "-j", ".text", str(elf)], capture=True)
    lines = full_dis.splitlines()
    for idx, ln in enumerate(lines):
        if re.search(r"r\d+_r\d+\s*=.*\*", ln):
            window = "\n".join(lines[max(0, idx - 6):min(len(lines), idx + 7)])
            if re.search(r"\bh\[", window):
                raise SystemExit(f"AUDIT FAILED (CPU.md): 64-bit multiply near 16-bit load:\n{window}")

    # Audit 3: Report memory usage from section headers
    hdr = run([objdump, "-h", str(elf)], capture=True)
    sec_sz = {}
    for ln in hdr.splitlines():
        m = re.match(r"\s*\d+\s+(\.\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)", ln)
        if m:
            sec_sz[m[1]] = int(m[2], 16)

    # Extract binary sections and assemble flat app.bin at XIP 0x02000120
    run([objcopy, "-O", "binary", "-j", ".text", str(elf), str(OUT / "text.bin")])
    run([objcopy, "-O", "binary", "-j", ".data", str(elf), str(OUT / "data.bin")])
    run([objcopy, "-O", "binary", "-j", ".ram_text", str(elf), str(OUT / "rt.bin")])

    load = int(re.search(r"^([0-9a-f]+) .*\s_data_load$", syms, re.M).group(1), 16)
    rt_load = int(re.search(r"^([0-9a-f]+) .*\s_rt_load$", syms, re.M).group(1), 16)
    start = int(re.search(r"^([0-9a-f]+) .*\s_start$", syms, re.M).group(1), 16)
    assert start == APP_XIP, f"_start={hex(start)} != {hex(APP_XIP)}"

    img = bytearray((OUT / "text.bin").read_bytes())
    data = (OUT / "data.bin").read_bytes()
    rt = (OUT / "rt.bin").read_bytes()
    for at, part in sorted([(rt_load, rt), (load, data)]):
        if part:
            assert at - APP_XIP >= len(img), "sections overlap in app.bin!"
            img += b"\xff" * (at - APP_XIP - len(img)) + part
    img += b"\xff" * (-len(img) % 4)
    assert len(img) <= APP_SLOT, f"app.bin ({len(img)} B) exceeds slot ({APP_SLOT} B)"

    # Audit 4: Confirm both 32-bit flash chip JEDEC IDs (0x856014 & 0xB36014) exist in app.bin
    raw = bytes(img)
    has_puya = struct.pack("<I", 0x856014) in raw
    has_uc25 = struct.pack("<I", 0xB36014) in raw
    if not (has_puya and has_uc25):
        raise SystemExit(f"AUDIT FAILED: flash JEDEC constants missing (P25Q80={has_puya}, UC25HQ80={has_uc25})")

    app_bin = OUT / "nocturne.bin"
    app_bin.write_bytes(raw)
    print(f"[OK] app: {len(raw)} B / {APP_SLOT} B XIP ({100.0 * len(raw) / APP_SLOT:.1f}%) | "
          f"RAM (.data+.bss): {sec_sz.get('.data',0) + sec_sz.get('.bss',0)} B / 98304 B | "
          f"POOL: {sec_sz.get('.pool',0)} B / 344064 B | "
          f"Flash IDs: P25Q80(0x856014) + UC25HQ80(0xB36014) verified!")
    return app_bin


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--product", default=DEFAULT_PRODUCT)
    ap.add_argument("--version", default=DEFAULT_VERSION)
    args = ap.parse_args()
    if not args.version:
        args.version = DEFAULT_VERSION

    tc = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli/toolchain")).expanduser().resolve()
    sdk = Path(os.environ.get("AC79_SDK", Path.home() / ".jieli/ac79-sdk")).expanduser().resolve()
    if not (tc / "pi32v2/bin/clang").exists():
        raise SystemExit(f"JIELI_TOOLCHAIN not found at {tc}")
    if not (sdk / "cpu/wl82/tools/uboot.boot").exists():
        raise SystemExit(f"AC79_SDK not found at {sdk} (run bsp/tools/get_sdk.sh)")

    ota_bin = build_loader(tc)
    app_bin = build_app(tc, args.product, args.version)

    fwsc = OUT / f"dusk-and-dawn-{args.version}.fwsc"
    run([sys.executable, str(BSP / "tools/fm1pkg.py"),
         str(app_bin), str(ota_bin), str(fwsc),
         "--product", args.product, "--sdk", str(sdk)])

    sha = hashlib.sha256(fwsc.read_bytes()).hexdigest()
    (OUT / "SHA256SUMS").write_text(f"{sha}  {fwsc.name}\n")
    print(f"[OK] SHA256: {sha}  {fwsc.name}")


if __name__ == "__main__":
    main()
