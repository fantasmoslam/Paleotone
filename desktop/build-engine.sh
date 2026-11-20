#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/nightclaw-pc
x86_64-w64-mingw32-gcc -O2 -ffp-contract=off -std=c99 -w -DEN_HOST -DEN_DESKTOP -c firmware/src/pt/pt.c -o build/nightclaw-pc/pt.o
# (the VST3 host: the SDK's C header needs C11's anonymous unions, so gnu99 for it alone)
x86_64-w64-mingw32-gcc -O2 -std=gnu99 -Wall -Wextra -Idesktop/vst3 -c desktop/vst_host.c -o build/nightclaw-pc/vst_host.o
x86_64-w64-mingw32-gcc -O2 -ffp-contract=off -std=c99 -Wall -Wextra -Wno-unused-function -Wno-misleading-indentation -DEN_HOST -DEN_DESKTOP -shared -static-libgcc -o build/nightclaw-pc/nightclaw-engine.dll desktop/pc_engine.c desktop/pc_audio.c firmware/src/dsp/amb.c build/nightclaw-pc/pt.o build/nightclaw-pc/vst_host.o -lole32 -luuid -lm
# (the self-test's own VST3 instrument: a few sine voices that report what reached them; NightClaw.exe --self-test loads it)
mkdir -p "build/nightclaw-pc/qa/NightClaw Test Synth.vst3/Contents/x86_64-win"
x86_64-w64-mingw32-gcc -O2 -std=gnu99 -Wall -Wextra -Idesktop/vst3 -shared -static-libgcc -o "build/nightclaw-pc/qa/NightClaw Test Synth.vst3/Contents/x86_64-win/NightClaw Test Synth.vst3" desktop/vst3/test_synth.c -lm
