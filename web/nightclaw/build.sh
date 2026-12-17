#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# NightClaw in the browser: the firmware's own UI, project storage and DSP in WebAssembly (no device HAL, no imitation
# DSP), with the physical FM-1 panel page around it.
#
#   web/nightclaw/build.sh [FIRMWARE_TREE [OUT_DIR [VERSION]]]
#
# FIRMWARE_TREE: a checkout whose firmware/, host/ and web/emu/amb_web.c are compiled (default: this one). The site
# (tools/make_nightclaw_site.py) passes a worktree of the commit the installer installs, so the browser plays that
# firmware. The page, this adapter (nightclaw_web.c) and the recorder come from this checkout.
# Needs Emscripten, Python with Pillow and fontTools.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../.." && pwd)
FW=$(cd "${1:-$SRC}" && pwd)
OUT=${2:-$SRC/build/nightclaw}
VERSION=${3:-$(git -C "$FW" rev-parse --short=7 HEAD 2>/dev/null || echo local)}
mkdir -p "$OUT/assets" "$OUT/vendor/mp3" "$OUT/vendor/libflac" "$OUT/licenses"
OUT=$(cd "$OUT" && pwd)
cd "$FW"
mkdir -p build/gen web/nightclaw
python3 tools/gen_font.py build/gen/felucca_font.h >/dev/null
python3 tools/gen_words.py firmware/words.tsv web/words build/gen/ann_words.h >/dev/null
# (the adapter beside the tree's own web/emu/amb_web.c, which it includes; in this checkout it is already there)
[ "$FW" = "$SRC" ] || cp "$HERE/nightclaw_web.c" web/nightclaw/nightclaw_web.c
emcc -O2 -ffp-contract=off -std=gnu99 -Wall -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable \
    -DEN_HOST -DEN_WEB '-DEN_VERSION="WEB"' -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen \
    --no-entry -sSTANDALONE_WASM -sTOTAL_STACK=1048576 -sINITIAL_MEMORY=33554432 -sFILESYSTEM=0 \
    -o "$OUT/nightclaw.wasm" web/nightclaw/nightclaw_web.c firmware/src/dsp/amb.c firmware/src/pt/pt.c
cd "$SRC"
for f in index.html player.js worklet.js tablet-layout.mjs panel.css nightclaw_io.js audio_export.js audio_encode.js \
         audio_encode_worker.js; do
    sed "s/@VERSION@/$VERSION/g" "web/nightclaw/$f" > "$OUT/$f"
done
cp web/nightclaw/vendor/mp3/* "$OUT/vendor/mp3/"
cp web/nightclaw/vendor/libflac/* "$OUT/vendor/libflac/"
cp web/nightclaw/vendor/README.md "$OUT/licenses/CODECS.md"
for f in BSD-3-Clause-libFLAC.txt LAME-NOTICE.txt LGPL-2.0-LAME.txt MIT-libflac.js.txt MIT-wasm-media-encoders.txt; do
    cp "LICENSES/$f" "$OUT/licenses/"
done
cat > "$OUT/licenses/README.txt" <<'TXT'
The recording encoders this page loads (only when you record MP3 or FLAC), self-hosted in vendor/:

  vendor/mp3/      wasm-media-encoders 0.7.0 (MIT: MIT-wasm-media-encoders.txt), with LAME (LGPL-2.0: LGPL-2.0-LAME.txt,
                   LAME-NOTICE.txt). The LAME WebAssembly module, vendor/mp3/mp3.wasm, is a separate file and can be
                   replaced with a compatible rebuild from its source.
  vendor/libflac/  libflac.js 5.6.0 (MIT: MIT-libflac.js.txt), with libFLAC 1.3.4 (BSD-3-Clause: BSD-3-Clause-libFLAC.txt)

Versions, upstream sources and SHA-256 sums: CODECS.md. NightClaw itself: GPL-3.0-only (../LICENSE.txt).
TXT
cp "$FW/docs/assets/nightclaw-jungle.png" "$OUT/assets/jungle.png"
cp "$FW/assets/fonts/Clayborn.ttf" "$FW/assets/fonts/Clayborn-LICENSE.txt" "$OUT/assets/"
cp "$FW/LICENSE" "$OUT/LICENSE.txt"
cp "$FW/tools/research/taiko-bank-05/ATTRIBUTION.md" "$OUT/TAIKO-ATTRIBUTION.txt"
echo "NightClaw browser ($VERSION): $OUT"
