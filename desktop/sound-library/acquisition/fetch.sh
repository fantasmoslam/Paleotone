#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Fetches the shortlisted sample sources (CC0, plus Sonatina under CC Sampling Plus 1.0) at pinned commits, only the instruments we audition,
# into build/sources (not committed: about 600 MB). Then checks every file against SHA256SUMS.
#   sh desktop/sound-library/acquisition/fetch.sh [source names...]   (default: all; e.g. "sso leeoskar vsco")
set -eu
cd "$(dirname "$0")"; HERE=$(pwd); cd ../../..
OUT=build/sources; mkdir -p "$OUT"
WANT="${*:-vcsl vsco sso leeoskar}"
fetch() { # name url commit paths...
  name=$1 url=$2 commit=$3; shift 3
  case " $WANT " in *" $name "*) ;; *) return 0;; esac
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
fetch sso https://github.com/peastman/sso 32bbdb169aef636b8216029a2e056424ba7c2abb /LICENSE /README.md \
  "/Sonatina Symphonic Orchestra/Samples-looped/Trumpet/" \
  "/Sonatina Symphonic Orchestra/Brass - Performance/includes/trumpet-solo-looped.sfz"
fetch leeoskar https://github.com/NeoSoundFonts/SimonePiervergili-LeeOskar 6a6f36088c99d4018c86c4c5496f97bceff4ee53 \
  /LICENSE /README.md "/Lee Oskar.sfz" /samples/
pat=$(echo $WANT | sed "s/ /|/g")
(cd "$OUT" && grep -E "^[0-9a-f]{64}  ($pat)/" "$HERE/SHA256SUMS" | sha256sum -c --quiet -) && echo "All files of $WANT match SHA256SUMS."
