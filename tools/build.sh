#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build NOCTURNE-1 firmware + update loader + flashable .fwsc package.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/.jieli/ac79-sdk}"
exec python3 "$HERE/build_pkg.py" "$@"
