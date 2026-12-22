#!/usr/bin/env python3
"""Copy rendered 240x240 UI captures from build/ into docs/screens/ for the README.

Run after `sh tests/run_tests.sh`. Each screen is upscaled 2x (nearest neighbour,
so the pixels stay crisp). The script also builds docs/screens/journey.png, a
5x2 grid of all 10 phases.
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
OUT = ROOT / "docs" / "screens"

PHASES = ["dawn1", "noon1", "dusk1", "dawn2", "noon2",
          "dusk2", "dawn3", "noon3", "dusk3", "final_hour"]
EXTRA = {"splash": "splash", "world": "world", "sound": "sound",
         "seed": "seed", "fx": "fx"}


def up(img: Image.Image, k: int = 2) -> Image.Image:
    return img.resize((img.width * k, img.height * k), Image.NEAREST)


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

    gap = 6
    w, h = tiles[0].size
    sheet = Image.new("RGB", (5 * w + 6 * gap, 2 * h + 3 * gap), (10, 8, 18))
    for i, t in enumerate(tiles):
        x = gap + (i % 5) * (w + gap)
        y = gap + (i // 5) * (h + gap)
        sheet.paste(t, (x, y))
    sheet.save(OUT / "journey.png", optimize=True)
    print(f"[OK] README screenshots updated in {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
