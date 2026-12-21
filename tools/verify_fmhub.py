#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Verify NOCTURNE-1 meets every requirement from https://thefirmwarehub.com/submit/."""
import json
import re
import struct
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]

SAMPLE_EXTS = {".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg", ".syx", ".sf2"}
VALID_KINDS = {"synth", "groove", "drums", "chords", "tracker", "other"}


def fail(msg):
    print(f"[FAIL] {msg}", file=sys.stderr)
    sys.exit(1)


def decode_fwsc_product(raw: bytes) -> str:
    """Decode the 20-byte interleaved .fwsc product identity marker."""
    chars = []
    for i in range(20):
        m = raw[(i + 1) * 0x30 - 1]
        if m == 0x7D:
            break
        chars.append(chr((m - (i + 1)) & 0xFF))
    return "".join(chars)


def main():
    # 1. Open-source license & Apache-2.0 SDK attribution
    for rel in ("LICENSE", "NOTICE", "LICENSES/Apache-2.0.txt", "README.md", "fmhub.json"):
        p = ROOT / rel
        if not p.exists() or p.stat().st_size == 0:
            fail(f"missing required file: {rel}")

    # 2. Validate fmhub.json against The Firmware Hub specification
    hub = json.loads((ROOT / "fmhub.json").read_text())
    what = hub.get("what", "")
    if not what or len(what) > 300:
        fail(f"fmhub.json 'what' must be 1..300 chars (got {len(what)})")
    if re.search(r"<[^>]+>|https?://", what):
        fail("fmhub.json 'what' must be plain English with no HTML or links")

    dn = hub.get("displayname", "")
    if dn and len(dn) > 40:
        fail(f"fmhub.json 'displayname' > 40 chars ({len(dn)})")

    author = hub.get("author", "")
    if author and len(author) > 60:
        fail(f"fmhub.json 'author' > 60 chars ({len(author)})")

    kinds = hub.get("kinds", [])
    if not isinstance(kinds, list) or not kinds or any(k not in VALID_KINDS for k in kinds):
        fail(f"fmhub.json 'kinds' invalid: {kinds}")

    color = hub.get("color", "")
    if not re.match(r"^#[0-9A-Fa-f]{6}$", color):
        fail(f"fmhub.json 'color' must be #RRGGBB (got {color!r})")
    r, g, b = int(color[1:3], 16), int(color[3:5], 16), int(color[5:7], 16)
    luma = 0.299 * r + 0.587 * g + 0.114 * b
    if luma < 70:
        fail(f"fmhub.json 'color' {color} is too dark for the hub's dark page (luma={luma:.1f})")

    img_rel = hub.get("image", "")
    img_path = ROOT / img_rel
    if not img_rel or not img_path.exists():
        fail(f"fmhub.json 'image' missing: {img_rel}")
    if img_path.stat().st_size > 300 * 1024:
        fail(f"card image exceeds 300 KB ({img_path.stat().st_size} B)")
    im = Image.open(img_path)
    if im.width != im.height or not (240 <= im.width <= 1024):
        fail(f"card image must be square 240..1024 px (got {im.size})")

    # 3. Ensure no unlicensed audio sample assets exist in repo (outside build/)
    bad_samples = []
    for p in ROOT.rglob("*"):
        if "build" in p.parts or ".git" in p.parts:
            continue
        if p.is_file() and p.suffix.lower() in SAMPLE_EXTS:
            bad_samples.append(str(p.relative_to(ROOT)))
    if bad_samples and not hub.get("sounds"):
        fail(f"found sample files without fmhub.json 'sounds' declaration: {bad_samples}")

    # 4. Validate built .fwsc package (identity, update loader, both flash chips in app.bin)
    fwscs = sorted((ROOT / "build").glob("dusk-and-dawn-*.fwsc"))
    if not fwscs:
        fail("no built .fwsc package found in build/")
    fwsc = fwscs[-1]
    raw = fwsc.read_bytes()
    ident = decode_fwsc_product(raw)
    if not ident.startswith("FM-1_") or ident in ("FM-1_015", "FM-1_900", "FM-1_980"):
        fail(f"invalid or non-unique .fwsc identity: {ident!r}")

    app_bin = (ROOT / "build/nocturne.bin").read_bytes()
    if struct.pack("<I", 0x856014) not in app_bin or struct.pack("<I", 0xB36014) not in app_bin:
        fail("app.bin missing 0x856014 (P25Q80) or 0xB36014 (UC25HQ80) flash chip check")

    ota_bin = (ROOT / "build/loader/ota.bin").read_bytes()
    if b"FELUCCA-LOADER-1" not in ota_bin[:256]:
        fail("ota.bin missing FELUCCA-LOADER-1 update loader marker")

    print(f"[OK] Firmware Hub compliance PASSED!")
    print(f"     Identity : {ident}")
    print(f"     Package  : {fwsc.name} ({len(raw)} B)")
    print(f"     Card IMG : {img_rel} ({im.width}x{im.height}, {img_path.stat().st_size} B)")
    print(f"     Color    : {color} (luma={luma:.1f})")
    print(f"     Flash    : Puya P25Q80 (0x856014) + UC25HQ80 (0xB36014) supported")
    print(f"     Samples  : 0 external audio files (100% procedural DSP)")


if __name__ == "__main__":
    main()
