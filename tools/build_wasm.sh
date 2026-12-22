#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Compile the exact unchanged Dusk & Dawn C firmware to bare-metal wasm32
# (requires clang + lld/wasm-ld; zero Emscripten dependencies).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/.."
cd "$ROOT"
mkdir -p build

clang --target=wasm32 -O2 -nostdlib \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter \
    -Wl,--no-entry \
    -Wl,--export-dynamic \
    -Wl,--initial-memory=2621440 \
    -Wl,--max-memory=4194304 \
    web/wasm/wasm_bridge.c \
    -o build/dusk_and_dawn.wasm

ls -lh build/dusk_and_dawn.wasm
