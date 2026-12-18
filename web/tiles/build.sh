#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# PALEOTONE tiled screens: the browser version (web/emu) built with web/tiles/tiles_web.c's additions, and the page.
#   sh web/tiles/build.sh  ->  build/tiles/{index.html, tiles.wasm, tiles.js, worklet.js, ...}
# Needs what web/emu/build.sh needs (clang, wasm-ld, wasi-libc) and the generated headers in build/gen.
# Serve the folder (python3 -m http.server -d build/tiles 8000 --bind 127.0.0.1) and open http://127.0.0.1:8000/:
# a file:// page cannot load the worklet.
set -e
cd "$(dirname "$0")/../.."
[ -f build/gen/felucca_tables.h ] || { echo "tiles: no build/gen (run ./build.sh, or tools/build.py's generate(), once)"; exit 1; }
CC="${EMU_CC:-clang}"
mkdir -p build/tiles
# shellcheck disable=SC2086
"$CC" --target=wasm32-wasi -mexec-model=reactor ${EMU_OPT:--O2} -ffp-contract=off -std=gnu99 -w ${EMU_CFLAGS:-} \
    -Iweb/emu/wasi -Ibuild/gen -Ifirmware/src -Itests \
    -Wl,--export-dynamic -Wl,-z,stack-size=1048576 -Wl,--initial-memory=33554432 \
    -o build/tiles/tiles.wasm web/tiles/tiles_web.c
cp web/tiles/index.html web/tiles/tiles.js build/tiles/
cp web/emu/worklet.js web/emu/wasi_stubs.js web/emu/emu_io.js web/emu/audio_export.js build/tiles/
echo "tiles: build/tiles ($(wc -c < build/tiles/tiles.wasm) B wasm)"
