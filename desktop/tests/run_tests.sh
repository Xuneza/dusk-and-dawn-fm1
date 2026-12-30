#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Builds the desktop engine and runs its tests side by side (needs a C compiler; about half a minute).
set -e
cd "$(dirname "$0")/../.."
mkdir -p build
CC="${CC:-cc}"
FLAGS="-Wall -Wextra -Werror -Wno-unused-function -Wno-unused-variable -Wno-unused-parameter"
$CC -O3 -ffast-math -fno-finite-math-only $FLAGS desktop/tests/test_engine.c -lm -o build/test_engine
$CC -O2 -g -fsanitize=address,undefined $FLAGS desktop/tests/test_engine.c -lm -o build/test_engine_san
pids=""
for t in notes copies journey levels presets clicks; do ./build/test_engine $t & pids="$pids $!"; done
./build/test_engine_san copies & pids="$pids $!"
bad=0
for p in $pids; do wait "$p" || bad=1; done
[ $bad = 0 ] && echo "ALL DESKTOP ENGINE TESTS PASSED"
exit $bad
