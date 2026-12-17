# NightClaw's site: browser version, guide and installer

Site: https://fantasmoslam.github.io/NIghtClaw-FM1-Installer/ (repository fantasmoslam/NIghtClaw-FM1-Installer, which
holds only the generated site)

| Path | What it is | Made from |
| --- | --- | --- |
| `/` | Landing page: what NightClaw is, a minute of seven scenes, the three ways in | `web/nightclaw/site/index.html` |
| `guide/` | The guide, eighteen chapters, every button, page and knob | `web/nightclaw/site/guide.html` |
| `play/` | The browser version (`?view=tablet`: the tablet view) | `web/nightclaw/` (`build.sh`) |
| `install/` | The web installer, and the way back to M-VAVE's firmware | `web/nightclaw_install.html` |
| `firmware/`, `source/` | The package the installer writes, its SHA-256, and its complete source | the package, `git archive` |

All of it is one firmware commit, the commit of the package the installer installs (f9b11d6 at present): the
browser version plays that firmware, the guide's screens are drawn by it, its knob tables are that commit's own knob
labels and help lines (`firmware/src/app/ui.c`), its instrument lists are read from that build, and the recordings
are rendered by it. The pages, the browser adapter and the recorder come from the checkout that runs the generator.

## Making the site

```sh
git fetch --depth 1 origin COMMIT
python3 tools/make_nightclaw_site.py nightclaw-FM-1_942.fwsc COMMIT OUT_DIR    # about 25 seconds
node tests/host/nightclaw_site_test.mjs OUT_DIR                               # about 30 seconds
```

`OUT_DIR` is a checkout of the site repository; everything in it except `.git` is replaced. Needs Emscripten, a C
compiler, Node, ffmpeg, Python with Pillow and fontTools; the check uses Playwright's Chromium where installed.

- `web/nightclaw/site/shots.amb` is the script the host simulator (`host/amb_host.c`) follows to draw the guide's
  screens; `make_assets.py` runs it and renders the recordings (a minute of each scene from switch-on, MASTER at half,
  no level change, MP3 160 kbit/s). `voices.mjs` reads the instrument lists from the build.
- The generator fails, listing every case, if a placeholder is left (`@VERSION@`, `@VOICES:TRACK@`,
  `<!--knobs:Page name-->`) or names a page or track the firmware does not have.
- The site check reports every problem in one pass: the package against the installer's metadata, the source
  archive's commit, every local link and #anchor in every page, the 27 knob tables, the recordings; then in headless
  Chromium the installer reaching "Ready to install", every page at 390, 820 and 1280 px (no errors, nothing wider
  than the window, fonts and images loaded), and the player switching on and recording an MP3 and a FLAC that are not
  silent.

## The browser version

The player runs NightClaw's application, UI, project storage and DSP in WebAssembly (the host emulator's platform
layer), inside an FM-1 panel adapted from Paleotone's emulator: eight knobs, fourteen buttons, twenty-seven touch keys
and the live screen. The browser renders on one core, where the FM-1 splits the audio over two.

- Mouse, touch and the computer keyboard (shortcuts printed on the panel). Shift-click or right-click latches a button.
  Losing focus, hiding the page or Release all releases everything.
- Tablet view (`?view=tablet`) fills the window with larger controls; layout checks cover thirteen sizes. This is
  geometry checking, not a test on a physical tablet.
- MIDI in (Chrome or Edge): notes play the Lead, on any channel, as on the FM-1 (the firmware moves each note to the
  scale and ignores velocity and CCs). MIDI clock is not passed to the browser version. With REC held, keys F3-G5
  press the panel's own keys. Panel CC mapping: CC 112-119 turn the knobs (absolute or relative), CC 25-40 press the
  buttons; these are Paleotone's numbers, and an MPK mini's factory knobs (CC 70-77) must be reprogrammed to use them.
- Recording: WAV (24-bit), MP3 or FLAC, up to ten minutes, encoded in the browser (Paleotone's recorder and its
  vendored encoders: wasm-media-encoders 0.7.0 with LAME, libflac.js 5.6.0; licences in `LICENSES/` and the build's
  `licenses/`). An encoder failure falls back to WAV and says so.
- Saving: GLO held, as on the FM-1, kept in this browser (localStorage). Export saved scenes writes a JSON file
  (format `nightclaw-browser-state` 1, CRC-checked); Import loads it, in any browser.

```sh
sh web/nightclaw/build.sh FIRMWARE_TREE OUT_DIR VERSION     # FIRMWARE_TREE: a checkout of the firmware to play
node tests/host/nightclaw_web_test.mjs OUT_DIR
node tests/host/nightclaw_tablet_test.mjs
node web/nightclaw/audio_export_test.mjs && node web/nightclaw/audio_encode_test.mjs
python3 -m http.server 8000 --bind 127.0.0.1 --directory OUT_DIR
```

The engine test boots the shipped WASM and checks the twenty scenes, voices and beats, calls, pages, octave, Hold,
save and reboot, MIDI notes (and that CCs and clock are refused); it runs the shipped worklet at 44.1 and 48 kHz for
timing, the physical panel's encoder and button protocol, MIDI, recording and MASTER silence; and the panel CC map and
the saved-scene file format. The GitHub workflow `nightclaw-web.yml` runs these against the site's commit and
publishes nothing. (Before this site, that workflow published the player to Paleotone's gh-pages `nightclaw/`; that
copy is no longer updated.)

Not covered by automated checks: a real MIDI controller, a real install from the page, physical tablets, and
listening.

## Credits

FM-1 panel adapted from Paleotone main 6f027f0, after charlesvestal's X0X and Felucca; recorder from Paleotone main.
Original copyright and GPL notices are kept in the files. Clayborn (Frank Baranowski) and Barlow Semi Condensed:
SIL OFL 1.1. Taiko samples, and the site's recordings, which include them: CC BY-SA 4.0.
