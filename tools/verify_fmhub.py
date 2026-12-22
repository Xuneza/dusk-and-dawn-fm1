#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Verify Dusk & Dawn meets every requirement from https://thefirmwarehub.com/kb/ and /submit/
(zero third-party Python dependencies — pure stdlib so zvenson/fm1-build@v1 passes cleanly)."""
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

SAMPLE_EXTS = {".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg", ".syx", ".sf2"}
VALID_KINDS = {"synth", "groove", "drums", "chords", "tracker", "other"}
VALID_DEVICES = {"m-vave-fm-1", "m-vave-smk-37-pro", "m-vave-smk-37-elite", "m-vave-mke-p37"}
ALLOWED_FIELDS = {
    "what", "displayname", "author", "kinds", "devices", "video",
    "play", "editor", "cheat", "image", "sounds", "color", "verify", "smk37",
}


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


def read_png_size(path: Path):
    data = path.read_bytes()
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        fail(f"card image is not a valid PNG: {path}")
    return struct.unpack(">II", data[16:24])


def main():
    # 1. Open-source license & Apache-2.0 SDK attribution
    for rel in ("LICENSE", "NOTICE", "LICENSES/Apache-2.0.txt", "README.md", "fmhub.json"):
        p = ROOT / rel
        if not p.exists() or p.stat().st_size == 0:
            fail(f"missing required file: {rel}")

    # 2. Validate fmhub.json against The Firmware Hub specification (no unknown fields!)
    hub = json.loads((ROOT / "fmhub.json").read_text())
    unknown = set(hub.keys()) - ALLOWED_FIELDS
    if unknown:
        fail(f"fmhub.json has unknown fields: {sorted(unknown)}")

    what = hub.get("what", "")
    if not (20 <= len(what) <= 300):
        fail(f"fmhub.json 'what' must be 20..300 chars (got {len(what)})")
    if re.search(r"<[^>]+>|https?://", what):
        fail("fmhub.json 'what' must be plain English with no HTML or links")

    dn = hub.get("displayname", "")
    if dn and not (2 <= len(dn) <= 40):
        fail(f"fmhub.json 'displayname' must be 2..40 chars ({len(dn)})")

    author = hub.get("author", "")
    if author and (len(author) > 60 or re.search(r"https?://", author)):
        fail(f"fmhub.json 'author' invalid ({author!r})")

    kinds = hub.get("kinds", [])
    if not isinstance(kinds, list) or not kinds or any(k not in VALID_KINDS for k in kinds):
        fail(f"fmhub.json 'kinds' invalid: {kinds}")

    devices = hub.get("devices", [])
    if devices and (not isinstance(devices, list) or any(d not in VALID_DEVICES for d in devices)):
        fail(f"fmhub.json 'devices' invalid: {devices}")

    for url_field in ("play", "editor", "cheat", "video"):
        v = hub.get(url_field)
        if v and not v.startswith("https://"):
            fail(f"fmhub.json '{url_field}' must be an https:// URL (got {v!r})")

    sounds = hub.get("sounds", "")
    if sounds and not re.match(r"^(none|own(\b|:)|CC0:|public domain:|licensed:)", sounds):
        fail(f"fmhub.json 'sounds' must start with own/CC0/public domain/licensed/none (got {sounds!r})")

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
    w, h = read_png_size(img_path)
    if w != h or not (240 <= w <= 1024):
        fail(f"card image must be square 240..1024 px (got {w}x{h})")

    # 3. Ensure no undeclared audio sample assets exist in repo (outside build/)
    bad_samples = []
    for p in ROOT.rglob("*"):
        if "build" in p.parts or ".git" in p.parts:
            continue
        if p.is_file() and p.suffix.lower() in SAMPLE_EXTS:
            bad_samples.append(str(p.relative_to(ROOT)))
    if bad_samples and not sounds:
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
    print(f"     Card IMG : {img_rel} ({w}x{h}, {img_path.stat().st_size} B)")
    print(f"     Color    : {color} (luma={luma:.1f})")
    print(f"     Sounds   : {sounds}")
    print(f"     Play URL : {hub.get('play', '-')}")
    print(f"     Flash    : Puya P25Q80 (0x856014) + UC25HQ80 (0xB36014) supported")


if __name__ == "__main__":
    main()
