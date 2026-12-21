#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Assemble a self-contained portable Flash Kit (build/dusk-and-dawn-flash-kit/) and ZIP archive
so Xuneza can test-flash Dusk & Dawn onto a real M-VAVE FM-1 in either of two ways:
  1. Browser Web-MIDI Installer (Chrome/Edge): run start_web_installer.py -> opens http://localhost:8765/
  2. Command-Line USB-MIDI Installer: python3 fm1_install.py install/dusk-and-dawn-1.2.0.fwsc
"""
import shutil
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSION = "1.2.0"
FWSC_NAME = f"dusk-and-dawn-{VERSION}.fwsc"
KIT = ROOT / "build" / "dusk-and-dawn-flash-kit"
ZIP_OUT = ROOT / "build" / f"dusk-and-dawn-{VERSION}-flash-kit.zip"

START_SERVER_PY = '''#!/usr/bin/env python3
"""Launch local HTTPS-exempt localhost server for the Dusk & Dawn Web-MIDI FM-1 Installer."""
import http.server
import os
import socketserver
import threading
import webbrowser
from pathlib import Path

PORT = 8765
os.chdir(Path(__file__).resolve().parent / "install")


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass


with socketserver.TCPServer(("127.0.0.1", PORT), QuietHandler) as httpd:
    url = f"http://localhost:{PORT}/"
    print(f"Dusk & Dawn Web-MIDI Flasher running at: {url}")
    print("Open that URL in Chrome or Edge (Web-MIDI requires Chrome/Edge). Press Ctrl+C to stop.")
    threading.Timer(0.6, lambda: webbrowser.open(url)).start()
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\\nStopped.")
'''

INSTRUCTIONS_TXT = f'''Dusk & Dawn (by Xuneza) — M-VAVE FM-1 Flash Kit
================================================

Package: {FWSC_NAME}
Identity: FM-1_7390120
Flash Chips Supported: Puya P25Q80 (0x856014) AND UC25HQ80 (0xB36014)

Before you flash:
- Connect your M-VAVE FM-1 directly to your computer with a USB data cable and switch it ON.
- Back up any projects/presets from your current firmware first.
- Do NOT unplug USB while Step 2 ("Writing") is running.

OPTION A — Browser Web-MIDI Installer (Recommended, Zero Dependencies)
----------------------------------------------------------------------
1. Run:
       python3 start_web_installer.py
2. Open http://localhost:8765/ in Google Chrome or Microsoft Edge.
3. Click "Connect FM-1" and allow MIDI SysEx permission when prompted.
4. Click "Install to FM-1" and wait for verification ("Installed & verified: FM-1_7390120").

OPTION B — Command-Line Python Installer (macOS / Linux / Windows)
------------------------------------------------------------------
1. Install MIDI dependencies once:
       pip3 install mido python-rtmidi
2. Check connection:
       python3 fm1_install.py --info
3. Flash Dusk & Dawn:
       python3 fm1_install.py install/{FWSC_NAME}

How to return to Stock V15/V16 or another firmware
--------------------------------------------------
- While Dusk & Dawn is running, open The Firmware Hub or this Web-MIDI Installer,
  choose M-VAVE's official FM-1.fwsc (or any other firmware), and click Install.
- Emergency Rescue: hold OCT- while switching the FM-1 ON to boot straight into
  Safe USB-MIDI Rescue mode.
'''


def main():
    fwsc = ROOT / "build" / FWSC_NAME
    if not fwsc.exists():
        raise SystemExit(f"Run tools/build.sh first so build/{FWSC_NAME} exists.")

    if KIT.exists():
        shutil.rmtree(KIT)
    (KIT / "install").mkdir(parents=True)

    shutil.copy2(ROOT / "web/install/index.html", KIT / "install/index.html")
    shutil.copy2(ROOT / "docs/card.png", KIT / "install/card.png")
    shutil.copy2(fwsc, KIT / "install" / FWSC_NAME)
    shutil.copy2(ROOT / "bsp/tools/fm1_install.py", KIT / "fm1_install.py")
    shutil.copy2(ROOT / "LICENSE", KIT / "LICENSE")
    shutil.copy2(ROOT / "NOTICE", KIT / "NOTICE")
    shutil.copy2(ROOT / "LICENSES/Apache-2.0.txt", KIT / "Apache-2.0.txt")
    (KIT / "start_web_installer.py").write_text(START_SERVER_PY)
    (KIT / "FLASH_INSTRUCTIONS.txt").write_text(INSTRUCTIONS_TXT)

    with zipfile.ZipFile(ZIP_OUT, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for p in sorted(KIT.rglob("*")):
            if p.is_file():
                zf.write(p, p.relative_to(KIT))

    print(f"[OK] Flash kit ready: {KIT}")
    print(f"[OK] Portable ZIP   : {ZIP_OUT} ({ZIP_OUT.stat().st_size} B)")


if __name__ == "__main__":
    main()
