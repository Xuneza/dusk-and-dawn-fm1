#!/usr/bin/env python3
"""Copy rendered 240x240 UI captures from build/ into docs/screens/ for the README,
and assemble animated GIFs (final_hour.gif, intro.gif, noon_walk.gif).

Run after `sh tests/run_tests.sh`. Each screen is upscaled 2x (nearest neighbour,
so the pixels stay crisp).
"""
from pathlib import Path
import struct
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
OUT = ROOT / "docs" / "screens"

PHASES = ["dawn1", "noon1", "dusk1", "dawn2", "noon2",
          "dusk2", "dawn3", "noon3", "dusk3", "final_hour"]
EXTRA = {"splash": "splash", "world": "world", "sound": "sound",
         "seed": "gen", "fx": "fx", "custom": "global", "save": "save"}


def up(img: Image.Image, k: int = 2) -> Image.Image:
    return img.resize((img.width * k, img.height * k), Image.NEAREST)


def load_rgb565(path: Path) -> Image.Image:
    raw = path.read_bytes()
    px = struct.unpack(f"<{240 * 240}H", raw)
    buf = bytearray(240 * 240 * 3)
    o = 0
    for c in px:
        r = (c >> 11) & 0x1F
        g = (c >> 5) & 0x3F
        b = c & 0x1F
        buf[o] = (r << 3) | (r >> 2)
        buf[o + 1] = (g << 2) | (g >> 4)
        buf[o + 2] = (b << 3) | (b >> 2)
        o += 3
    return Image.frombytes("RGB", (240, 240), bytes(buf))


def build_gif(prefix: str, count: int, out_name: str, duration_ms: int, scale: int = 2) -> None:
    frames = []
    for i in range(count):
        p = BUILD / f"{prefix}_{i:02d}.rgb565"
        if p.exists():
            frames.append(up(load_rgb565(p), scale).convert("P", palette=Image.ADAPTIVE, colors=128))
    if frames:
        frames[0].save(
            OUT / out_name,
            save_all=True,
            append_images=frames[1:],
            duration=duration_ms,
            loop=0,
            optimize=True,
        )
        print(f"[OK] animated GIF: docs/screens/{out_name} ({len(frames)} frames)")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    tiles = []
    for i, name in enumerate(PHASES):
        img = Image.open(BUILD / f"screen_phase{i}.png").convert("RGB")
        tiles.append(img)
        up(img).save(OUT / f"{i:02d}_{name}.png", optimize=True)
    for src, name in EXTRA.items():
        p = BUILD / f"screen_{src}.png"
        if p.exists():
            up(Image.open(p).convert("RGB")).save(OUT / f"{name}.png", optimize=True)
        else:
            p565 = BUILD / f"screen_{src}.rgb565"
            if p565.exists():
                up(load_rgb565(p565)).save(OUT / f"{name}.png", optimize=True)

    gap = 6
    w, h = tiles[0].size
    sheet = Image.new("RGB", (5 * w + 6 * gap, 2 * h + 3 * gap), (10, 8, 18))
    for i, t in enumerate(tiles):
        x = gap + (i % 5) * (w + gap)
        y = gap + (i // 5) * (h + gap)
        sheet.paste(t, (x, y))
    sheet.save(OUT / "journey.png", optimize=True)

    # Assemble crisp animated GIFs for the README (primary = Final Hour)
    build_gif("gif_final", 16, "final_hour.gif", duration_ms=110, scale=2)
    build_gif("gif_intro", 16, "intro.gif", duration_ms=260, scale=2)
    build_gif("gif_noon",  12, "noon_walk.gif", duration_ms=130, scale=2)
    print(f"[OK] README screenshots & GIFs updated in {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
