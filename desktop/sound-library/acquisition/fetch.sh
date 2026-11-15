#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Fetches the shortlisted CC0 sample sources at pinned commits, only the instruments we audition,
# into build/sources (not committed: about 600 MB). Then checks every file against SHA256SUMS.
#   sh desktop/sound-library/acquisition/fetch.sh
set -eu
cd "$(dirname "$0")"; HERE=$(pwd); cd ../../..
OUT=build/sources; mkdir -p "$OUT"
fetch() { # name url commit paths...
  name=$1 url=$2 commit=$3; shift 3
  if [ ! -d "$OUT/$name/.git" ]; then
    GIT_LFS_SKIP_SMUDGE=1 git clone -q --filter=blob:none --no-checkout "$url" "$OUT/$name"
  fi
  git -C "$OUT/$name" sparse-checkout set --no-cone "$@"
  git -C "$OUT/$name" checkout -q "$commit"
}
fetch vcsl https://github.com/sgossner/VCSL c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e /LICENSE /README.md \
  "/Aerophones/Free Aerophones/Harmonica-Hohner-Special20-C/" "/Aerophones/Free Aerophones/Harmonica-Hohner-Super64/" \
  "/Membranophones/Struck Membranophones/Bass Drum 2/" "/Membranophones/Struck Membranophones/Timpani 1/" \
  "/Membranophones/Struck Membranophones/Frame Drum/" "/Membranophones/Struck Membranophones/Tom 1/" \
  "/Idiophones/Struck Idiophones/Anvil/" "/Idiophones/Struck Idiophones/Gong 1/" \
  "/Idiophones/Struck Idiophones/Slit Drum/" "/Idiophones/Struck Idiophones/Slapstick/"
fetch vsco https://github.com/sgossner/VSCO-2-CE 440300901dfe9275fd84e0b7763af1f8443ae62e /LICENSE /README.md /Readme.txt \
  "/Brass/Trumpet/" "/Strings/Cello Section/" "/Percussion/Timpani/"
(cd "$OUT" && sha256sum -c --quiet "$HERE/SHA256SUMS") && echo "All files match SHA256SUMS."
