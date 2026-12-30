#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Builds the live engine for the browser, then the interface as one self-contained page: build/dusk-and-dawn-ui.html
# Needs clang, lld, wasi-libc and node. On Ubuntu: apt-get install clang lld wasi-libc libclang-rt-dev-wasm32 nodejs
set -e
cd "$(dirname "$0")/../.."
mkdir -p build
clang --target=wasm32-wasi --sysroot=/usr -I/usr/include/wasm32-wasi -L/usr/lib/wasm32-wasi \
    -O3 -ffast-math -msimd128 -mexec-model=reactor -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-const-variable -Wno-missing-field-initializers \
    -Wl,--export-dynamic -Wl,--strip-all -Wl,-z,stack-size=262144 \
    desktop/ui/wasm/ui_bridge.c -lm -o build/dd_ui.wasm
[ -n "$1" ] || node desktop/ui/bundle.mjs
