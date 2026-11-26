# FM-1 developer reference for PALEOTONE

The facts PALEOTONE's firmware has to live with, gathered from the community's
[FM-1 Firmware Developers' Wiki](https://sbegueria.github.io/fm1-dev-wiki/)
([source](https://github.com/sbegueria/fm1-dev-wiki), read at commit
[`9e2d460`](https://github.com/sbegueria/fm1-dev-wiki/tree/9e2d46008fb87282d05ed77b21c2a15e35342fa5), 2026-11-26).
Read this before changing anything that touches the hardware, the boot path, the flash or the installer.

How the file is laid out:

1. [PALEOTONE against the wiki](#1-paleotone-against-the-wiki): what this tree already does right, and what it
   still does differently from the wiki's current advice, with the file to look at.
2. [Quick reference](#2-quick-reference): the numbers and rules you reach for most, each linked to its full page in
   part 3.
3. [The wiki, in full](#3-the-wiki-in-full): every page of the wiki, unchanged except that headings are moved down
   two levels and links between its pages point inside this file.

**Trust levels.** The wiki tags every fact: **[HW]** measured on a unit, **[SDK]** JieLi's SDK, **[RE]** reverse
engineering of stock firmware, **[CODE]** used by working firmware, **[?]** unverified or disputed. Keep the tags
when you quote a fact; a **[?]** is not a fact. The wiki moves fast (most of it is dated October and November 2026):
when something here matters, check the live page.

**Licence.** Parts 2 and 3 are the wiki's text and its adaptation, under
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) (© the wiki's contributors; credit:
"FM-1 Firmware Developers' Wiki", https://github.com/sbegueria/fm1-dev-wiki). This file as a whole is shared under
the same licence. Code excerpts quoted inside the wiki keep their own licences, named next to each excerpt (GPL-3.0
for Felucca's, MPL-2.0 for felucca-bsp's and fm1-base's, MIT for m-bootloader's). This file is documentation, not
part of the firmware build. The wiki is unofficial and not affiliated with M-VAVE or JieLi.

---

## 1. PALEOTONE against the wiki

PALEOTONE is SLOOP 2.8.4 (Felucca lineage, GPL-3.0-only) with its own copy of the hardware layer in
`firmware/hal/`, not the felucca-bsp submodule. The wiki's warning for such trees: "A private copy of Felucca's
platform stops getting fixes the day you copy it, and Felucca itself is no longer actively maintained
(2026-11-24)... If you keep a copy, compare it with felucca-bsp now and then"
([Choosing a Base](#wiki-choosing-a-base)). What follows compares this tree, as of the commit that added this file,
with the wiki and with felucca-bsp at
[`fdd709f`](https://github.com/hugelton/felucca-bsp/tree/fdd709fd0066b878b03c144776404d63811db13e).

### Already in line with the wiki

| Topic | What the wiki asks | Where PALEOTONE does it |
| --- | --- | --- |
| Newer flash chip | accept both `0x856014` (Puya) and `0xB36014` (UC25HQ80), or saves stay in RAM and installs are refused | `firmware/hal/fm1_flash_map.h` `FL_JEDEC_OK`; `0xEB6014` for the SMK-37 |
| Supply voltages | raise VDC14 to 7 and SYSVDD to 15, a step every 100 µs, VDC14 first, before the second core | `firmware/hal/fm1_sys.h` `fm1_supplies_stock()`, first thing in `fm1_cstart` |
| PA2 before a power-on key check | drive PA2 low first, or no key reads (Dinghy's rescue bug) | `firmware/src/recovery.c` `recovery_key()` calls `fm1_lcd_backlight_on()` first |
| Safe start | reset reason first, watchdog early, boot counter in NOINIT, safe mode after two failed starts | `firmware/src/main.c` `fm1_cstart`, `firmware/src/bootguard.h` |
| Soft key | answer `F0 22 24 35 7D F7` with download mode | `firmware/src/usb.c` `UBOOT_KEY` |
| Download mode from the keys | OCT− + OCT+ held 5 s, countdown, RAM kept | `firmware/src/main.c` |
| RAM code calls nothing | `.ram_text` may not contain a `call`; no ROM addresses | `tools/build.py` checks both |
| Divide-by-zero trap | off (clang hoists guarded divides); test divisors yourself | `firmware/hal/fm1_irq.h` clears `EMU_CON` bit 2 |
| USB SIE spacing | at `-O2` inlined SIE accessors stop EP1 IN | the build uses `-Os` (`tools/build.py` `CFLAGS`), the case that worked |
| USB audio ring | size the ring for your render block (Dinghy's 256-frame bug) | `firmware/src/usb.c` `_Static_assert(UA_HI + HALF_FRAMES + UA_MAXF < UA_N)` |
| TIMER5 above ALNK0 | the scan may nest into the render | TIMER5 at priority 4 (`firmware/src/main.c`), ALNK0 at 3 (`firmware/src/audio.c`) |
| Own identity | an `FM-1_` identity of three digits (M-UPGRADE 3.11 refuses longer ones) | `FM-1_988` (`.github/workflows/paleotone-fm1.yml`) |

### Different from the wiki's current advice

Ordered by how likely each is to bite a user. None of these has been tested on a unit for this note; each says
what the wiki reports and where the code is.

1. **Newer FM-1 screens.** `firmware/src/lcd.c` (the FM-1 branch of `LCD_SEQ`) sends only SWRESET, SLPOUT,
   COLMOD, MADCTL, INVON and NORON, and says "voltage and gamma stay at the defaults". The wiki **[HW]**: newer FM-1s
   (the FM-1 / M-VAVE logo under the screen, most with the UC25HQ80 flash) show "washed-out colours, no reds, or a
   blank screen" with exactly that sequence. The fix is M-VAVE's full set-up in M-VAVE's order at 12 MHz; first-run
   panels look the same with it ([Display](#wiki-display); Dinghy
   [`docs/NEWER-FM1-SCREEN.md`](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md), in Dinghy
   0.6.1). The table is in the Display page below; `LCD_BAUD` is already 4 (12 MHz).
2. **No clock restore.** Nothing in `firmware/` checks or sets the system clock (`0x10014`, PLL1 at `0x119A8`).
   The wiki **[HW]**: "The FM-1 runs at whatever clock the bootloader left, unless your firmware sets it." M-VAVE's
   V16 bootloader hands over **320 MHz**, not 360, and an official V16 install writes that bootloader, which every
   later community install keeps. Under it "every firmware was 11 % slower", and the LCD's SPI with it. A unit that
   has ever had V16 runs PALEOTONE 11 % slower until stock V15 is put back with M-UPGRADE. felucca-bsp's
   `chip/fm1_clock.h` (`fm1_clock_stock()`, MPL-2.0, can sit in a GPL tree) puts 360 MHz back from RAM with
   interrupts off ([Clocks and Power](#wiki-clocks-and-power), [Boot Chain](#wiki-boot-chain-and-bootloaders)).
   The UARTs are on the 48 MHz PLL here (`hal/fm1_uart.h`), so TRS MIDI is not affected.
3. **Flash wait can return to XIP while the part is busy.** `firmware/hal/fm1_flash.h` `fl_wait_ready()` gives up
   after a bound (500 ms for an erase) and the caller then runs `fl_exit()`, which turns XIP back on. The wiki
   **[CODE]**: with a part still busy "the next code fetched from flash was then whatever the bus returned".
   felucca-bsp's fix since 2026-11-05 (`chip/fm1_flash_wait.h`, commit
   [2d37ec8](https://github.com/hugelton/felucca-bsp/commit/2d37ec8)) waits for the busy bit and, past a longer
   bound, resets the flash part and then the chip, never going back to XIP ([Flash Storage](#wiki-flash-storage)).
4. **The update loader writes the first sector first.** `firmware/loader/ldr_core.c` writes the app area in address
   order from `0x4000`. The wiki **[HW]**: once `0x4000` is rewritten a cut install can leave "a half-old, half-new
   app that the bootloader **started**" (DUB-1 1.5.0 beta 1). DUB-1 1.5.0, ChoralRoot, TransitFM1 and m-bootloader
   erase `0x4000` first and write it last, so a cut install falls back to the staged loader at power-on
   ([Update Protocol](#wiki-update-protocol-and-installers)).
5. **USB audio packet pacing.** `firmware/src/usb.c` sends 44 or 45 frames a packet "and one more or one fewer
   while the ring's fill drifts out of its band". The wiki **[HW]**: steering by ring fill caused ~5-sample dropouts
   on iOS and, with long renders, a frame too many per render, so macOS clocked the FM-1 at 44,292 Hz and
   recordings warbled. felucca-bsp now sends 44 frames a millisecond and one more every ~8.5 ms, following the
   crystal ([5b0879b](https://github.com/hugelton/felucca-bsp/commit/5b0879b),
   [d18879b](https://github.com/hugelton/felucca-bsp/commit/d18879b); [Audio Output](#wiki-audio-output)). Worth a
   long recording test on macOS.
6. **USB interface order on macOS.** PALEOTONE's interfaces are audio control 0, MIDI 1, audio streaming 2
   (`firmware/src/usb.c`). The wiki **[HW]**: "macOS 13 to 15 create no USB audio device while MIDI is interface 1";
   Felucca 1.8.3 moved MIDI last (`FELUCCA_UAC_MIDI_LAST`). SLOOP's 2.7.2 change reordered the audio-control
   collection instead, for another cause; whether that also satisfies macOS 13–15 is not known here
   ([MIDI and USB](#wiki-midi-and-usb)).
7. **The identity number.** `FM-1_988` falls in the wiki's `FM-1_98N` range, listed for Doom
   ([Update Protocol](#wiki-update-protocol-and-installers), "Package identities"). There is no registry; installers
   tell firmwares apart by this string, so check the FM-1 Firmware Hub for a clash.
8. **The NOINIT boot guard is not `volatile`.** `bootguard_t bootguard` (`firmware/src/core.h`) is a plain global
   in `.noinit`. The wiki **[HW]**: a *static* record there was shrunk by the compiler to 1-bit flags, and leftover
   RAM then passed as valid, sending the first boot after an install to download mode
   ([felucca-bsp#17](https://github.com/hugelton/felucca-bsp/issues/17)). It also says global guards "were checked to be
   kept whole", so this is likely fine; declaring it `volatile` removes the doubt ([Debugging](#wiki-debugging)).
9. **Things felucca-bsp has gained since this copy was taken**, to compare when time allows: the fast install
   (only changed sectors, resumable), the "UPDATING / DO NOT UNPLUG" loader screen, the SETUP-after-STALL fix
   ([3c80360](https://github.com/hugelton/felucca-bsp/commit/3c80360)), real-time MIDI clock out from the fast tick,
   a USB serial number so macOS tells several FM-1s apart, and the sliced flash erase that keeps audio running
   during saves ([Choosing a Base](#wiki-choosing-a-base), [MIDI and USB](#wiki-midi-and-usb),
   [Flash Storage](#wiki-flash-storage)).

---

## 2. Quick reference

Adapted from the wiki. Each line points to the page in part 3 with the details and the sources.

### The chip and the board ([Hardware Overview](#wiki-hardware-overview))

- JieLi **AC791N** (WL82, "AC79"), CPU **pi32v2**, two cores, single-precision FPU (`-mcpu=r3 -mfprev1`; doubles
  are software). PALEOTONE, like SLOOP and Dinghy, builds integer-only. [SDK] [CODE]
- **360 MHz** under the stock V15 bootloader, **320 MHz** under V16's (HSB/LSB 180/60 or 160/53.3 MHz). [HW]
- 512 KB SRAM window `0x01C00000`–`0x01C7FFFF`; no external RAM. Flash 1 MiB, XIP at `0x02000000`
  (flash offset `off` reads at `0x02000000 + off − 0x4000`); every app starts at **`0x02000120`**. [CODE]
- Screen 240×240 ST7789 RGB565 on SPI1 (PC9 CLK, PC10 MOSI, PC7 CS, PC8 D/C), no TE line, backlight PA2 active low.
  **PA2 is also the key matrix 74HC595's /OE.** [HW]
- 27 keys F3–G5, 14 buttons, 7 encoders in one diode matrix (11 columns via 2×74HC595 on PA4/PA3/PA1; rows PA0,
  PA5–PA8, PB7); MASTER on ADC ch 4 (PB6); battery on ADC ch 3 (PB1, **never drive low: 8 s resets the chip**);
  headphone switch PB5 (low = plugged). [HW] [CODE]
- Audio: ALNK0 (`0x12E00`), PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 data; **44,117.6 Hz** (24 MHz / 544), not 44,100.
  Samples are signed **Q23** in the low 24 bits of an `int32_t`, sign-extended, not shifted; the driver does not
  clip. [CODE] [HW]
- MIDI: USB-MIDI (full speed) in and out; TRS jack is **in only** (UART1 RX, PH8, 31,250 baud). [CODE]
- No debug header. Recovery is over USB only. [HW]

### Memory and flash ([Memory Map](#wiki-memory-map), [Flash Storage](#wiki-flash-storage))

| Flash range | Stock use |
| --- | --- |
| `0x00000`–`0x03FFF` | boot area (header, directory, bootloader at `0xA0`, chip key). **Never write it.** |
| `0x04000`–`0x92FFF` | app area (`app.bin` at `0x4120`; slot `0x8DFBC` = 581,564 bytes) |
| `0x93000`–`0xE8FFF` | VM (stock data really at `0xE8000`: RF calibration records) |
| `0xE9000`–`0xE9FFF` | BTIF (Bluetooth address) |
| `0xEA000`–`0xFBFFF` | USR (patches, resources) |
| `0xFF000`–`0xFFFFF` | `key_mac`, unit-specific |

- Felucca family: `0xE0000`… is the update loader's staging area (**never store data there**); M-VAVE's V15 stages
  at `0xE6000`. V16's regions end at `0xECFFF` and it can scribble on V15's `0xF2000`–`0xFBFFF`. [HW] [CODE]
- Don't trust what you find in flash: check a magic, a version and a CRC, fall back to defaults. Another firmware
  may have left its data in the same sectors. [CODE]
- A 4 KiB erase takes **17–18 ms with interrupts off** on the Puya part (a page program 1.7 ms): longer than an
  audio half. Zero the audio buffer first and save when the music is stopped. [HW]
- Code that runs while the flash is busy: in RAM, no flash constants, no calls, interrupts off, called through a far
  pointer (`FL_FAR`). Never go back to XIP while the part is busy. [CODE]
- RAM top `0x01C7FD50`–`0x01C7FFFF` is reserved (boot info, update record at `0x01C7FD88`, vectors at
  `0x01C7FE00`). `usb_update_mode\0` at `0x01C7FD80` plus a soft reset enters download mode. [CODE] [HW]

### Boot and leaving the app ([Boot Chain](#wiki-boot-chain-and-bootloaders))

- Mask ROM → bootloader (`uboot.boot`, RAM `0x01C02000`) → app at `0x02000120`, or the staged update loader at
  `0x01C0A800` when an update record is pending. [RE] [CODE]
- Start order: interrupts masked, stacks, `.data`/RAM code copied, `.bss` cleared → keep the reset reason → arm the
  watchdog → **clock and voltages to stock** → vectors and guards → NOINIT boot counter (`volatile`) → screen,
  inputs, audio, USB. [CODE]
- **An official M-VAVE install, or any package with a stock head written by M-VAVE's loader, puts the stock
  bootloader back.** Felucca-family loaders never write the head. [HW]
- Stop the audio DMA before a reset, the update loader or download mode, or the last buffer loops as a buzz. Put the
  clock back to 360 MHz before any reset if you raised it. [CODE]

### Packages and installing ([Package Format](#wiki-firmware-package-format), [Update Protocol](#wiki-update-protocol-and-installers))

- `.fwsc`: 20 marker bytes hide the identity (`(char + i + 1) & 0xFF` after each 0x2F-byte block, `0x7D` = none) →
  UFW container `AC791N` → `flash.bin` (type 0) and `ota.bin` (type 100). All CRCs are CRC16 poly `0x1021`, init 0
  (XMODEM). The app area is SFC-encrypted with the chip key `0x980F`. [CODE]
- Protocol: SysEx `F0 pack7(00 59 cmd len24 body chk) F7`; the device pulls, the host answers. `0x11` identity,
  `F0 22 24 35 7F F7` upgrade, `0x30` reads of up to 512 bytes, "success?" at `0xE0000000` (step 1) and
  `0xF0000000` (step 2). **The device drops an answer whose declared length is wrong.** [RE] [CODE] [HW]
- Felucca-family firmware stages a non-M-VAVE loader only if the package has the mark `FELUCCA-LOADER-1`. [CODE]
- M-UPGRADE 3.11 takes only `NAME_` and 1–3 digits. Felucca-family installers resume only with loaders they
  recognise. [HW]
- A unit on M-VAVE's FM1 Open blocks Felucca-style installers: put stock V15 back first. [CODE]
- Stock V15 `.fwsc` SHA-256 `db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a`; V16 (718,196 bytes)
  `d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5`. M-VAVE's download address serves V16 since
  2026-10-21. Going V16 → V15 can leave garbage presets and one-note playing without a backup. [CODE] [HW]

### Recovery ([Recovery](#wiki-recovery))

- Back up the whole 1 MiB first ([M-Flasher](https://github.com/jvitkauskas/m-flasher)). Label backups yourself:
  two units have reported the same id.
- Ladder: another installer → OCT− + OCT+ 5 s (download mode, `4C4A:8057` "WL80UBOOT1.00") → safe mode after two
  failed starts → m-bootloader REC/PLAY → [M-Unbricker](https://github.com/jvitkauskas/m-unbricker) from a second unit
  → USB_KEY dongle (`0x16EF` on D+/D− at power-on; never connect VBUS). [CODE] [HW]
- Download-mode tools write only `[0x4000, 0x93000)`, sector by sector, read back; never the boot area or above
  `0x93000`. [HW]
- "Don't power-cycle it twice in a row in update mode": a second arrival drops into ROM USB boot. [CODE]

### Writing firmware ([Programming Guide](#wiki-programming-guide), [Performance](#wiki-performance))

- The render runs in the ALNK0 interrupt and must finish inside one half: **5.8 ms at 256 frames** (PALEOTONE's
  `HALF_FRAMES`), 2.9 ms at 128 (Felucca since 1.0). The "free half changed" check misses even numbers of
  transitions: also time each render against the period. [CODE]
- **Measure the worst block**, not the average; show peak and dropout count and the build stamp on screen.
- **Put the audio hot path in SRAM.** DUB-1's A/B test: peaks fell 6–35 % and dropouts stopped; M-VAVE runs all its
  DSP from SRAM. A host profile does not predict the device's heavy blocks. [HW]
- **64-bit multiply erratum:** 32×32→64 multiplies inlined among 16-bit loads now and then leave a register one bit
  off. Put such multiplies in `noinline` functions. [HW]
- Spread bursts (preset loads) over blocks; compute envelopes and LFOs at control rate; multiply by inverses;
  flush tiny feedback states. Shed voices under load instead of dropping out (Felucca: >85 % for two halves). [CODE]
- Screen: draw into RAM strips and DMA them; DMA sources in RAM only; never a DMA of length 0; fonts from flash and
  full clears evict audio code from the cache. [CODE] [HW]
- Keys: press after 2 closed frames, release after ~9 ms; encoders are relative and one detent is a full quadrature
  cycle (felucca-bsp) [CODE]. Scan at 10 kHz costs ~7.5 % of core 0.
- Second core: some units' core 1 misreads shared RAM; use a check word per job and fall back to one core. The
  firmware must sound right on one core. [HW]

### Keys other software claims at power-on ([Controls](#wiki-controls))

| Keys | Who | Does |
| --- | --- | --- |
| REC at power-on | m-bootloader (and fm1-base) | ROM download mode |
| PLAY at power-on | m-bootloader | recovery menu |
| OCT− + OCT+ | Felucca, SLOOP | calibration |
| OCT− + OCT+ held 5 s | Felucca and forks | download mode, RAM kept |
| OCT− alone | SLOOP, Dinghy | USB rescue |

### USB identities ([MIDI and USB](#wiki-midi-and-usb))

`4C4A:C755` stock firmware · `4D4A:4155` M-VAVE's update loader (`ota-FM-1_015`) · `1209:0001` Felucca family ·
`1209:0002` "Felucca Update" (`ota-FM-1_900`) and m-bootloader's MIDI mode · `4C4A:8057` ROM download mode.

### The SMK-37 ([SMK-37](#wiki-smk-37))

Same chip, bootloader and loader; different panel wiring (4×74HC595 by DMA, 8 matrix rows on PA2, PA5–PA7, PA9,
PH6, PH8, PH9), no key LEDs, flash ID `0xEB6014`, the 3.5 mm jack is MIDI **out**. **Factory calibration at
`0xC1000` and BTIF at `0xC0000`: never write them, and never leave USRFLASH (`0xC2000`–`0xEAFFF`) blank when stock
firmware may start** (it has erased the calibration). [HW] [RE]

---

## 3. The wiki, in full

Every page of the [FM-1 Firmware Developers' Wiki](https://github.com/sbegueria/fm1-dev-wiki) at commit `9e2d460`
(2026-11-26), in its navigation order. Changes from the original: the Jekyll front matter and the repeated footer
are removed, headings are moved down two levels, links to other wiki pages point to the page's place in this file
(links to a section inside another page land on that page's start), and the block diagram is linked from the wiki's
repository. Each page ends with a link to its source file. Text: CC BY-SA 4.0, © the wiki's contributors.

Pages: [Home](#wiki-home) · [Getting Started](#wiki-getting-started) · [Choosing a Base](#wiki-choosing-a-base) ·
[Recovery](#wiki-recovery) · [fm1-base as a Base](#wiki-fm1-base) · [Hardware Overview](#wiki-hardware-overview) ·
[Memory Map](#wiki-memory-map) · [Clocks and Power](#wiki-clocks-and-power) · [Pinout](#wiki-pinout) ·
[Audio Output](#wiki-audio-output) · [Display](#wiki-display) · [Controls](#wiki-controls) ·
[MIDI and USB](#wiki-midi-and-usb) · [SMK-37](#wiki-smk-37) · [Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders) ·
[Firmware Package Format](#wiki-firmware-package-format) · [Update Protocol and Installers](#wiki-update-protocol-and-installers) ·
[Flash Storage](#wiki-flash-storage) · [Programming Guide](#wiki-programming-guide) · [Performance](#wiki-performance) ·
[Second Core](#wiki-second-core) · [Debugging](#wiki-debugging) · [Simulators and Emulators](#wiki-simulators-and-emulators) ·
[Known Projects](#wiki-known-projects) · [Tools](#wiki-tools) · [AI Skills](#wiki-ai-skills) ·
[Open Questions](#wiki-open-questions) · [Glossary](#wiki-glossary) · [Contributing](#wiki-contributing) ·
[License](#wiki-license)

---

<a id="wiki-home"></a>

### FM-1 Firmware Developers' Wiki

![A block diagram of the FM-1: the AC791N chip with its flash, USB and MIDI, screen, audio, controls, battery and radio](https://raw.githubusercontent.com/sbegueria/fm1-dev-wiki/9e2d460/docs/img/fm1-block-diagram.svg)

An unofficial, community-written knowledge base for people who write their own firmware for the
**M-VAVE FM-1** pocket synthesizer, and for its sibling, the **SMK-37 Pro / Elite** keyboard. Both are built
around a JieLi AC791N (WL82 family) chip.

> **Unofficial.** This wiki is not affiliated with, endorsed by or supported by M-VAVE or JieLi. "M-VAVE",
> "FM-1" and "SMK-37" are names of their owners, used here only to say which hardware we mean.
> **Installing firmware is at your own risk.** Read [Recovery](#wiki-recovery) before you install anything you built yourself.

#### Who this is for

- You want to write or change firmware for the FM-1, and want to know what the hardware really does.
- You already have a firmware, and want to know why it drops out, crashes, or installs badly.
- You use an AI assistant to write code, and want facts that you (and it) can check.

You don't need to be an embedded developer. You do need to read the sources each page cites.

#### Why a wiki

The FM-1 scene grew very fast in 2026: dozens of firmwares, several bases, many tools. Much of what people know
lives in READMEs, code comments, issues and Reddit threads. Some of it has been copied from project to project
without anyone checking it again. A wrong "fact" in a comment can end up shaping a whole design.

This wiki tries to collect what is known, **say where each fact comes from, and say how sure we are.**
See [Contributing](#wiki-contributing) for the rules.

#### How sure we are: the tags

Every fact on a technical page carries one of these tags:

| Tag | Meaning |
| --- | --- |
| **[HW]** | Measured or seen on a real unit. The page says by whom, or which project. |
| **[SDK]** | Read in JieLi's AC79 SDK (headers, linker scripts, documentation). True for the chip family; not always checked on an FM-1. |
| **[RE]** | From reverse engineering of M-VAVE's stock firmware or tools. |
| **[CODE]** | Used by working community firmware, so it works in practice, but nobody wrote down a measurement. |
| **[?]** | Reported, guessed or disputed. Listed in [Open Questions](#wiki-open-questions). |

When two sources disagree, both are shown and the point goes to [Open Questions](#wiki-open-questions).

#### Start here

1. [Getting Started](#wiki-getting-started): the toolchain, the SDK files, a first build, a first install.
2. [Choosing a Base](#wiki-choosing-a-base): which existing code to start from.
3. [Recovery](#wiki-recovery): how to get a unit back when an install goes wrong. **Read it before your first install.**
4. [Hardware Overview](#wiki-hardware-overview): what is in the box.
5. [fm1-base as a Base](#wiki-fm1-base): what a newer, MPL-licensed base offers, and the licence in both directions.
6. [Programming Guide](#wiki-programming-guide): the audio deadline, interrupts, the screen, and the traps.

#### All pages

**Hardware:** [Hardware Overview](#wiki-hardware-overview) · [Memory Map](#wiki-memory-map) · [Clocks and Power](#wiki-clocks-and-power) · [Pinout](#wiki-pinout) · [Audio Output](#wiki-audio-output) ·
[Display](#wiki-display) · [Controls](#wiki-controls) · [MIDI and USB](#wiki-midi-and-usb) · [SMK-37](#wiki-smk-37)

**Boot, packages and installing:** [Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders) · [Firmware Package Format](#wiki-firmware-package-format) ·
[Update Protocol and Installers](#wiki-update-protocol-and-installers) · [Recovery](#wiki-recovery) · [Flash Storage](#wiki-flash-storage)

**Writing firmware:** [Programming Guide](#wiki-programming-guide) · [Performance](#wiki-performance) · [Second Core](#wiki-second-core) · [Debugging](#wiki-debugging) ·
[Simulators and Emulators](#wiki-simulators-and-emulators)

**Community:** [Known Projects](#wiki-known-projects) · [Tools](#wiki-tools) · [AI Skills](#wiki-ai-skills) · [Open Questions](#wiki-open-questions) · [Glossary](#wiki-glossary) · [Contributing](#wiki-contributing) · [License](#wiki-license)

#### Related lists

This wiki is about *how things work*. For a list of every firmware, editor and tool, see
[awesome-fm-1](https://github.com/cicloid/awesome-fm-1) (CC0) and the
[FM-1 resource hub](https://github.com/aroum/fm1-custom-fw). We link to them rather than copy them.

#### How this wiki started

It grew out of a post on r/MVaveFM1,
["All right, stop, collaborate and listen"](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/)
(October 2026), which asked for a shared place for FM-1 firmware knowledge, so people stop repeating the same
mistakes. Much of the first content comes from that thread, from the projects it links, and from the notes of
the firmwares listed in [Known Projects](#wiki-known-projects).

<sub>Source page: [Home.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Home.md)</sub>

---

<a id="wiki-getting-started"></a>

### Getting Started

From nothing to your own firmware running on an FM-1. This page follows the Felucca-family toolchain, which most
open firmwares use. M-VAVE's own open kit ([FM1 Open](https://github.com/m-vave/fm1_open)) uses a different,
Windows-only build; see [Choosing a Base](#wiki-choosing-a-base).

> Before your first install, read [Recovery](#wiki-recovery) and make a full flash backup with
> [M-Flasher](https://github.com/jvitkauskas/m-flasher). It takes a minute and it is your way back.

#### 1. What you need

| Thing | Why | Where |
| --- | --- | --- |
| JieLi's toolchain (clang 4.0.1 for the pi32v2 CPU) | compiles and links for the FM-1's CPU | JieLi's package server (below). Linux x86-64 and Windows builds exist. |
| Three files from JieLi's AC79 SDK (Apache-2.0) | the package needs JieLi's first-stage loader and two config blobs | [fw-AC79_AIoT_SDK on Gitee](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) |
| Python 3 | the build scripts, packaging, installing | your system |
| On macOS or Windows: Docker, or a Linux VM | the Linux toolchain runs only on x86-64 Linux | Docker Desktop, podman, WSL2 |
| A USB data cable | installing over USB-MIDI | |

**[CODE]** The JieLi Linux toolchain is fetched like this in Felucca-derived trees (`tools/get_toolchain.sh`):

```sh
curl -fL https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C ~/.jieli
```

m-bootloader pins an exact toolchain release, `jieli-linux-toolchains-20250324.1`, and checks its SHA-256
([m-bootloader README](https://github.com/jvitkauskas/m-bootloader)). Pinning a version and a hash is a good habit.

**[CODE]** The SDK files a Felucca-style package uses are `cpu/wl82/tools/uboot.boot`, `cfg_tool.bin` and
`cfg/eq_cfg_hw.bin`. Felucca-family trees build against the tag `AC79NN_SDK_V1.2.1_2023-12-13`:

```sh
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
    https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
```

Some build scripts check these three files by SHA-256, so a package made from another SDK version is noticed.

**[CODE]** The hashes pinned by mvave-fm1's build container (`docker/vendor/README.md`, which says they are the
Optimist project's); Dinghy's `tools/build.py` checks the same three SDK hashes:

| File | SHA-256 |
| --- | --- |
| `jieli-linux-toolchains-20250324.1.tar.xz` | `f686586bcfb45e0f0bb27fd2b39c7a7f313cb4f0e88a66a14da621ffa8225958` |
| `uboot.boot` | `4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4` |
| `cfg_tool.bin` | `276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b` |
| `cfg/eq_cfg_hw.bin` | `41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d` |

The same toolchain archive is also served from `https://jl-update.oss-cn-shenzhen.aliyuncs.com/jieli-linux-toolchains-20250324.1.tar.xz`.
**JieLi's hosts geo-block some regions:** from one developer's network `pkgman.jieliapp.com` answered "Connection
denied by Geolocation" and Gitee and Aliyun failed (mvave-fm1, 2026-10-22). Download the files on another
machine, check the hashes, and copy them over. Don't turn off certificate checks to get round it.

##### Building in a container

If you don't want JieLi's toolchain on your computer, or you are on macOS or Windows,
[mvave-fm1](https://github.com/maxfridbe/mvave-fm1) (MIT) has a podman image (Debian bookworm, the toolchain, the
three SDK files, Python with Pillow) and a script, `mvave-build.sh`, that builds Felucca-family firmwares unchanged:

```sh
./mvave-build.sh fetch-vendor        # toolchain + SDK files into docker/vendor/, hash-checked
./mvave-build.sh image
./mvave-build.sh clone dinghy
./mvave-build.sh run dinghy tests/run_host.sh    # host run: WAV + PNG screens
./mvave-build.sh build dinghy                    # -> out/dinghy/dinghy.fwsc
```

**[CODE]** Its CI built Dinghy, Felucca and ORBIT this way (2026-10-22); no container-built package had been
flashed then. Install from the host, never from inside the container. Its notes say JieLi's licence does not
allow passing the toolchain on, so keep the image local (don't push it to a registry) **[?]**. Felucca's font
generation needs Pillow with Raqm (`libraqm0`, `libfribidi0`, `libharfbuzz0b` on Debian).

**An open toolchain is coming.** [pi32v2-isa](https://github.com/jvitkauskas/pi32v2-isa) and its LLVM fork build
m-bootloader, fm1-base, Felucca and SLOOP with nothing of JieLi's, and the results run on hardware (its README,
October 2026). Watch that project if you need a toolchain you can audit.

#### 2. Pick a starting point

Don't start from an empty file. The hard parts (start-up, the audio interrupt, USB-MIDI, the update path, a crash
screen) are done and tested in several bases. [Choosing a Base](#wiki-choosing-a-base) compares them.

The smallest documented starting points:
- [Dinghy](https://github.com/zvenson/dinghy) (GPL-3.0): "the plumbing done and documented", with a four-voice sine.
- [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0, beta): a template app on
  [felucca-bsp](https://github.com/hugelton/felucca-bsp), with a host simulator and a browser emulator.

#### 3. First build

Each base has its own build command; read its BUILDING or README. What a good build does, whichever base:

- compiles with the FPU on: `-mcpu=r3 -mfprev1` (see [Performance](#wiki-performance));
- links at the address the boot chain jumps to, `0x02000120` **[CODE]**;
- checks the image: its size against the app slot, that no `double` crept in (the FPU is single precision),
  that code which runs with the flash off calls nothing in flash;
- wraps the app and an update loader into a `.fwsc` package ([Firmware Package Format](#wiki-firmware-package-format)).

If your build prints a check as failed, **do not install the package it leaves behind.** Some scripts leave the
previous package in place when a check fails. Compare the package's hash or a build stamp before installing.

#### 4. First install

Most open firmwares install over USB-MIDI with the same protocol M-VAVE's updater uses
([Update Protocol and Installers](#wiki-update-protocol-and-installers)):

- from a browser (Chrome or Edge, Web MIDI with SysEx), on the project's install page; or
- from the command line, e.g. `python3 tools/fm1_install.py build/app.fwsc` in Felucca-family trees.

**If the unit runs M-VAVE's FM1 Open firmware**, many installers refuse or fail: put M-VAVE's stock firmware (V15)
back first ([Update Protocol and Installers](#wiki-update-protocol-and-installers)).

#### 5. When something goes wrong

- The unit shows a crash screen: read the PC address on it, then [Debugging](#wiki-debugging).
- The unit doesn't start: [Recovery](#wiki-recovery).
- The sound clicks or drops out: [Performance](#wiki-performance).

#### Next

[Hardware Overview](#wiki-hardware-overview) · [Programming Guide](#wiki-programming-guide) · [Simulators and Emulators](#wiki-simulators-and-emulators)

#### Sources

- Felucca-family build: [Felucca BUILDING.md](https://github.com/hugelton/Felucca/blob/main/BUILDING.md); DUB-1's
  `BUILDING.md`, `tools/get_toolchain.sh`, `tools/build.py` (GPL-3.0).
- [m-bootloader](https://github.com/jvitkauskas/m-bootloader) (toolchain pin), [pi32v2-isa](https://github.com/jvitkauskas/pi32v2-isa).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) `docker/vendor/README.md`, `readme/build-container.md`
  (MIT; hashes from [Optimist](https://github.com/w0ts/optimist)); see [AI Skills](#wiki-ai-skills).
- [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) and its
  [documentation](https://doc.zh-jieli.com/AC79/zh-cn/master/index.html) (Chinese).

<sub>Source page: [Getting-Started.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Getting-Started.md)</sub>

---

<a id="wiki-choosing-a-base"></a>

### Choosing a Base

"Should I start from a Felucca fork, or from M-VAVE's official open firmware?" This question came up in the
r/MVaveFM1 thread and was left open. Here is what each road gives you. The table is a summary; the profiles below
it say more, with a source for each point. The facts were checked in each repository on **2026-11-26**. Check them
again: these projects move fast.

#### The roads

| Base | Licence | What it is | Build on | Status, 2026-11-26 | Good for |
| --- | --- | --- | --- | --- | --- |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) | MPL-2.0 | The chip and board layer only: clock, interrupts, flash, USB, update loader, packaging. No sound, no UI. | JieLi clang; headers `-Ichip -Iboards/fm1` | Beta, active | A firmware that wants a shared, reviewed hardware layer. |
| [fm1-base](https://github.com/charlesvestal/fm1-base) | MPL-2.0 (a build with Ableton Link: GPL-3.0-only) | felucca-bsp plus a platform layer, a host simulator, a browser emulator and installers; optional Bluetooth, WiFi, USB audio. Deep page: [fm1-base as a Base](#wiki-fm1-base) | Linux x86-64; macOS in a container | Beta, very active | A new firmware that wants everything above the hardware done. Your app may use any licence. |
| [Felucca](https://github.com/hugelton/Felucca) and its forks (X0X, SLOOP, …) | GPL-3.0-only | A complete multi-engine synth; the origin of most community platform code. | Linux x86-64; macOS through Docker | 1.8.3; **not actively maintained** since 2026-11-24 | Forking a working instrument. Your firmware stays GPL-3.0. |
| [Dinghy](https://github.com/zvenson/dinghy) | GPL-3.0-only | Felucca's platform (as SLOOP carries it), documented, with a four-voice sine and a kit of MIDI basics; FM-1 and SMK-37. | Linux x86-64; macOS or Windows with Docker or WSL | 0.6.1, active | Learning the plumbing; a GPL firmware that also runs on the SMK-37. |
| [foma](https://github.com/konsumer/foma) | GPL-3.0-only | Dinghy made smaller: one C file, a Docker toolchain, an emulator and installer on one page. Can also run on M-VAVE's SDK. | Docker only | Last commit 2026-11-09 | A first firmware with nothing installed but Docker. |
| [fm1-nes](https://github.com/Keitark/fm1-nes) | Apache-2.0, with GPL-3.0 parts in its USB builds | A firmware built inside JieLi's SDK, with app-only updates that keep the bootloader. | Windows (the tested host) | Dormant since 2026-10-09 | Reading how to use the SDK's RTOS and drivers. |
| [FM1 Open](https://github.com/m-vave/fm1_open) (M-VAVE), [smk37_open](https://github.com/m-vave/smk37_open) | GPLv3 with an SDK linking exception; the engine is a binary | M-VAVE's open app: 8 tracks, DX7 and other engines, a web workbench. | Windows x64 only | V14 (2026-10-21); no maintainer reply since 2026-10-24 | Extending M-VAVE's own app. |
| [Optimist](https://github.com/w0ts/optimist) | GPL-3.0-only | A modular firmware built in the browser from the parts you pick; on fm1-base since 0.4.1. | macOS arm64, Linux x86-64 (open LLVM) | 0.4 (2026-11-23), active | Adding an engine or effect to a shared firmware (its CONTRIBUTING.md); its hardware notes. |

#### The bases, one by one

Each profile has the same parts: status, licence, how it works inside, how to build it, how to test it without a
unit, how it installs, which hardware it supports, what to read, and its limits.

##### Felucca

- **Status.** Release 1.8.3 (2026-11-22). Since 2026-11-24 its README says: "Felucca is not actively maintained";
  the author now works on Fune ([README](https://github.com/hugelton/Felucca/blob/ac8cc0e/README.md), commit
  `ac8cc0e`). It targets the FM-1 only. Earlier ports (SDL2 desktop, libretro, PortMaster, M5Stack CoreS3) are kept,
  unsupported, on the `research/platforms` branch. A fork no longer gets fixes from upstream; felucca-bsp and
  fm1-base are where platform fixes now land.
- **Licence.** GPL-3.0-only as a whole. Six engines (ANALOG, LOFI, TRIO, WHEEL, NOISE, PHASE) come from
  [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) under MIT, and the hardware layer is felucca-bsp
  (MPL-2.0); both are git submodules (the hardware layer since 1.7.0, its release notes). Ports keep their licences: PHYS from DaisySP and Rings (MIT), FM6 from msfa
  (Apache-2.0). A fork stays GPL ([LICENSING.md](https://github.com/hugelton/Felucca/blob/ac8cc0e/LICENSING.md)).
- **Inside. [CODE]** Bare metal. The audio renders in the I2S interrupt, one half buffer at a time: **128 frames,
  2.9 ms** at 44.1 kHz (`firmware/src/core.h` `HALF_FRAMES`). It has been 128 since Felucca 1.0
  ([727f272](https://github.com/hugelton/Felucca/commit/727f272), 2026-10-05); forks taken before 1.0 still use 256.
  After two halves in a row above 85 % of the half's time, it fades out one voice (`audio.c`, `SHED_TICKS`). Four
  parts share 8 voices; patterns have 64 steps (`core.h`). The second core is built in since 1.6.1
  (`FELUCCA_CPU2`), off by default (MENU > SYSTEM > 2ND CORE) ([BUILDING.md](https://github.com/hugelton/Felucca/blob/ac8cc0e/BUILDING.md)).
- **Engines.** ANALOG, PHASE, LOFI, TRIO, WHEEL, NOISE, SAMPLE, SLICE, GRAIN, FORMANT, DRUM, PHYS and FM6; an ADPCM
  engine is in the tree but not built by default (one voice costs about three ANALOG voices, BUILDING.md).
- **Build.** `./build.sh`. The JieLi toolchain (clang 4.0.1) runs only on Linux x86-64; on macOS each tool runs in a
  `linux/amd64` Docker container. It also needs three files of the AC79 SDK, and Python with Pillow and fontTools.
  Older notes cite `firmware/hal/fm1_audio.h` and similar: those files now live in the submodule, under
  `firmware/bsp/chip/` and `firmware/bsp/boards/fm1/`.
- **Without a unit.** Host tests (`tests/run_tests.sh`) render every engine and preset and compare hashes with
  `tests/golden.txt`. A browser demo (Emscripten, `web/emu/`) is on the project site; it does not emulate USB, TRS MIDI
  or the user sample slots.
- **Installing.** Release identity `FM-1_918` (1.8.x). Web installer (Chrome, Edge) or `tools/fm1_install.py`. The
  installer offers the way back to stock V15, and to V16 since 2026-11-15 (tested Felucca → V16 → Felucca on an FM-1;
  after V16, Felucca reads its project and sample areas as empty) ([5044cce](https://github.com/hugelton/Felucca/commit/5044cce)).
  **[CODE]** Holding OCT− and OCT+ for 5 s starts the chip's download mode (UBOOT) with RAM intact; a countdown shows
  from 2 s, and letting go cancels (`firmware/src/main.c`). **[HW]** On 1.8.1 this gave `4C4A:8057` "WL80UBOOT1.00",
  and the flash was dumped with jl-uboot-tool (ronbarrantes, [Felucca#320](https://github.com/hugelton/Felucca/issues/320), 2026-11-09).
- **Hardware.** The newer UC25HQ80 flash (`0xB36014`) is recognised from 1.8.2
  ([f4cbb6a](https://github.com/hugelton/Felucca/commit/f4cbb6a), 2026-11-03). On such a unit, 1.8.1 and earlier keep
  saves in RAM only and cannot start an update; the way out is stock V15 first, then 1.8.2 or later (README, 1.8.2
  release notes). No SMK-37 support.
- **Read.** BUILDING.md (every build flag, with why), LICENSING.md, `docs/signed-audio-arithmetic.md`,
  `docs/trs-uart-events.md`, and the comments in `audio.c` and `main.c`.

##### felucca-bsp

- **Status.** Beta, active: the last merge was on 2026-11-26 ([#51](https://github.com/hugelton/felucca-bsp/pull/51),
  a USB network adapter). Many contributors send pull requests (Henri David, Charles Vestal, Julius Vitkauskas,
  keremimo and others). Expect file names and layout to change (README).
- **Licence.** MPL-2.0, file by file. Your own code on top may use any licence, and it can be combined with GPL code.
  A Felucca fork cannot move to MPL-2.0 by using it ([README](https://github.com/hugelton/felucca-bsp/blob/fdd709f/README.md),
  [LICENSING.md](https://github.com/hugelton/felucca-bsp/blob/fdd709f/LICENSING.md)).
- **Inside. [CODE]** No sound code and no user interface. `chip/` holds clock, interrupts, guards, flash, USB
  (MIDI, serial, audio in and out, an opt-in MIDI host, mass storage, a network adapter), timers, the update session
  and boot entry. `boards/fm1/` holds the panel, key scan (velocity and pressure, off by default), ADC, checked
  stereo Q23 audio DMA and the headphone switch. The firmware picks its own audio half size.
- **Experimental parts.** Second core, expanded flash, cache RAM, and the **sliced erase** (`FL_ERASE_SLICED`, merged
  2026-11-22 in [#46](https://github.com/hugelton/felucca-bsp/pull/46)). **[HW]** For the sliced erase, Henri David and
  Charles Vestal measured on an FM-1 with the Puya flash: erase windows of about 1 ms with interrupts off, 19 per
  sector, about 24 ms per sector in all, no blank failures and no audio dropouts over about 2,500 erases. The USB
  audio input still gets breaks during these erases (#46 comments, 2026-11-22). The README still calls a higher clock a
  "concept", while `fm1_clock_pll1` exists and fm1-base uses it ([fm1-base as a Base](#wiki-fm1-base)).
- **Build.** Not built alone: a firmware includes it (`-Ichip -Iboards/fm1`) and builds it with the JieLi toolchain.
  `tools/` has the package builder `fm1pkg.py`, the installer `fm1_install.py` and `fm1_rescue` (stock firmware back
  through download mode).
- **Without a unit.** Host tests of single parts (`tests/`); no simulator of its own.
- **Installing. [HW]** Its update loader has the **fast install**: the installer says hello (command `0x31`), the
  loader compares each 4 KiB sector by CRC and asks only for the ones that differ, and a cut-off install resumes.
  Measured on an FM-1: a whole install in 23.4 s, 149 answers and 675 KB sent, against 2,797 answers and 1.69 MB the old
  way (hdavid, [#26](https://github.com/hugelton/felucca-bsp/pull/26), 2026-11-01). The pull request was closed
  unmerged, but the code is on main (`loader/loader.c`), and `fm1_install.py` uses it since
  [628cbd0](https://github.com/hugelton/felucca-bsp/commit/628cbd0) (2026-11-05). A host that does not say hello gets the
  classic install.
- **Hardware.** FM-1: supported. M-VAVE Galaxia: supported. M-VAVE Pocket AMP: board code checked on a unit. SMK-37
  Pro and Elite: "planned" in the README; an open pull request adds a board layer
  ([#30](https://github.com/hugelton/felucca-bsp/pull/30), keremimo, opened 2026-11-06, not merged on 2026-11-26).
  The flash driver accepts both the Puya (`0x856014`) and the UC25HQ80 (`0xB36014`) (`chip/fm1_flash.h`).
- **Read.** `docs/BOARD_IO.md` (panel, audio sample format and rate, underruns), `docs/EXPERIMENTAL.md`,
  `docs/FLASH.md`, `docs/CPU.md` (the 64-bit multiply erratum), `docs/USB_HOST.md`.

##### fm1-base

The deep page is [fm1-base as a Base](#wiki-fm1-base). In short:

- **Status.** Beta, very active (commits up to 2026-11-26). Expect `plat.h` and `fm1.toml` to change before 1.0.
- **Licence.** MPL-2.0; your app may use any licence. A build with Ableton Link (`link = true`) is GPL-3.0-only as a
  whole, and the build refuses it unless `fm1.toml` says so.
- **Inside. [CODE]** Bare metal on felucca-bsp. The app's `app_render` runs in the audio interrupt, one block of
  `APP_BLOCK` frames (the template: 256, 5.8 ms). Options let a render be copied in only while its half is free
  (`audio_aside`), or run a block ahead (`audio_ahead`). The second core is a worker for part of the render. JieLi's
  WiFi runs in a task of its own; fm1-base's own Bluetooth and WiFi stacks run from the main loop.
- **Build.** `tools/build.py` and the app's `fm1.toml`. Linux x86-64 natively; macOS through a pinned container image
  (Docker or podman). Every download is pinned by hash in `tools/toolchain.lock`.
- **Without a unit.** A host simulator, a browser emulator and `.rfm1` builds for RemoteFM1 on iOS.
- **Installing.** Identity `id_prefix` plus the version (default prefix `FM-1_0`). Its own update loader with the fast
  install; an installer page; `fm1_install.py`.
- **Hardware.** UC25HQ80 since 2026-11-05; the newer screens with `lcd_panel = true`; a microSD card mod with
  `sd = true`. FM-1 only.

##### Dinghy

- **Status.** 0.6.1 (2026-11-26), active (zvenson) ([CHANGELOG.md](https://github.com/zvenson/dinghy/blob/14cda7a/CHANGELOG.md)).
- **Licence.** GPL-3.0-only, as Felucca and SLOOP. The screen mirror code is MIT
  ([LICENSING.md](https://github.com/zvenson/dinghy/blob/14cda7a/LICENSING.md)).
- **Inside. [CODE]** Felucca's platform as SLOOP carries it, bare metal. Your `app_audio()` runs in the audio
  interrupt every 5.8 ms with 256 frames at 44.1 kHz (`docs/API.md`; `platform.c` `HALF_FRAMES 256`). `dinghy.c` is
  the app: a four-voice sine and a GLOBAL page. Since 0.6, a kit of headers from OberVave adds MIDI clock sync (a PI
  loop; 5 minutes with no drift in a host test), MIDI basics (channel, pitch bend, sustain, CC 7), FM-1 Mirror, a
  backup over SysEx and VIBE LINK. Storage: settings (4 KB), 8 blobs of 4 KB and 8 slots of 16 KB, each with a CRC.
- **Build.** `./build.sh` with the JieLi toolchain and three SDK files: Linux x86-64 natively, or macOS / Windows with
  Docker or WSL. The build refuses a 64-bit division, a call into the chip ROM, too much RAM, and a register touched
  outside `hal/`. `./build.sh --board smk37` builds for the SMK-37.
- **Without a unit.** Host mode: the same `dinghy.c` on the computer, the sound as a WAV, the screen as PNGs, keys,
  knobs and MIDI from a script. No browser emulator in the repository.
- **Installing.** Identity `FM-1_99Y` (`SMK-37 Pro_99Y`) for release 0.Y. `tools/fm1_install.py` or the
  [FM-1 Firmware Hub](https://thefirmwarehub.com). USB rescue: hold OCT− while switching on; two crashes at boot go
  there by themselves. **[HW]** But on at least two units, OCT− at power-on never opened the rescue (Dinghy 0.3 and 0.4):
  the keys can't be read until the screen's pins are set up, and PA2 also enables the key matrix's driver. The fix is
  in an open pull request ([dinghy#4](https://github.com/zvenson/dinghy/pull/4), sgarrettnelson 2026-10-17, confirmed by
  KevosG 2026-11-06; not merged on 2026-11-26).
- **Hardware.** UC25HQ80 since 0.5 (2026-11-07). **The newer screens** (units with the FM-1 / M-VAVE logo under the
  screen) showed washed-out colours, no reds or a blank screen; 0.6.1 sends M-VAVE's own panel set-up in M-VAVE's
  order and keeps the display clock at 12 MHz. Found and measured by Jake Handy for
  [h1](https://github.com/jakehandy/h1) 0.3.1. [docs/NEWER-FM1-SCREEN.md](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md)
  explains it for every FM-1 firmware. SMK-37 Pro, Elite and MKE-P37: the board layer is M. Geisler's; that code runs in
  OberVave, and Dinghy's own SMK-37 builds are tested on the host (README).
- **Known issue. [HW]** The USB audio input repeats about 1.7 % of its frames: its ring was sized for 128-frame renders,
  and the platform renders 256 ([dinghy#13](https://github.com/zvenson/dinghy/issues/13), kurzhaar168, 2026-11-14, open).
- **Read.** `docs/API.md`, `docs/RULES.md` (the chip's rules and the build checks), `docs/MAKE-IT-YOURS.md`
  (identity, releases, the hub), `docs/SMK37.md`, `docs/NEWER-FM1-SCREEN.md`.

##### foma

- **Status.** Last commit 2026-11-09 ([885100f](https://github.com/konsumer/foma/commit/885100f)).
- **Licence.** GPL-3.0-only. `bigscreen/` is MIT. The `mvave` platform keeps M-VAVE's terms (below)
  ([LICENSING.md](https://github.com/konsumer/foma/blob/885100f/LICENSING.md)).
- **Inside. [CODE]** "Dinghy made smaller": Felucca's platform via SLOOP and Dinghy, under a smaller API like an
  Arduino sketch: `setup()`, `loop()`, `audio()`. `audio()` gets 256 frames every 5.8 ms (README; `platform/fm1.c`).
  Optional parts in `firmware.json`: USB audio, TRS MIDI, MIDI clock, Bluetooth MIDI. Bluetooth uses Henri David's
  stack (from Optimist, as fm1-base carries it); it measures the radio's VCO bands at every start, and the first
  `bt_enable` pauses the sound while the radio starts (README).
- **Two platforms.** `"platform": "felucca"` (the default) is all source. `"platform": "mvave"` runs your code on
  M-VAVE's FM1 SDK from FM1 Open (FreeRTOS, USB, Bluetooth and flash in their binary library). The README lists the cost:
  about **46 KiB of flash** for your code and data, about 160 KiB of RAM, saved settings lost when you switch, identity
  `FM-1_8` plus six digits, and no OCT− rescue.
- **Build.** Docker only: `./fm1 dev` pulls the `konsumer/foma-toolchain` image (`linux/amd64`), builds, and serves a page
  that rebuilds on every save. Windows: `fm1.cmd` with Docker Desktop. `./fm1 flash` runs on the computer (macOS,
  Linux; not Windows yet: use the page).
- **Without a unit.** The page's emulator: your code compiled to WebAssembly with plain `clang --target=wasm32
  -nostdlib`, not Emscripten (`tools/build.py`). It has no USB audio input and no Bluetooth.
- **Installing.** Identity from `firmware.json` (default `FM-1_95`). The page installs, rescues, finishes a cut-off
  install, and puts back stock V15 after checking it by hash.
- **Hardware.** UC25HQ80 since 2026-11-07 ([foma#8](https://github.com/konsumer/foma/pull/8)). No SMK-37.
- **Read.** The README's "rules of the chip" and `platform/fm1.h`.

##### fm1-nes

- **Status.** Dormant: no commit since 2026-10-09, and the author's own pull requests #9 and #11 (2026-10-02) are still
  open on 2026-11-26. The README calls it experimental.
- **Licence.** The project's own code is Apache-2.0. The USB audio and serial parts were taken from
  [Keitark/fm1-mdx](https://github.com/Keitark/fm1-mdx) (GPL-3.0), so the serial-only and composite firmware binaries
  carry GPLv3 terms as a whole ([THIRD_PARTY.md](https://github.com/Keitark/fm1-nes/blob/90d41c5/THIRD_PARTY.md)).
- **Inside.** Built inside JieLi's AC79 SDK (pinned commit `e30b1ee`), with the SDK's kernel and drivers. The NES player
  is an example that uses the screen, audio, keys and knobs together. With the composite USB build, a computer plays
  through the FM-1 and a serial console shares the cable (`USB_AUDIO.md`).
- **Build.** The tested host is Windows (Python 3.11, Git, CMake, the JieLi toolchain) (`GETTING_STARTED.md`).
- **Installing. [HW]** App-only updates: a `.fm1app` holds only the app, written through download mode with a patched
  jl-uboot-tool. Only the changed sectors are written, and the bootloader is kept. It accepts only reviewed stock
  layouts (010 and V14), and it checks for the Puya flash ID `0x856014`, so it refuses UC25HQ80 units. Tested on the
  maintainer's V14 unit on 2026-10-03: 51 sectors changed ([APP_UPDATES.md](https://github.com/Keitark/fm1-nes/blob/90d41c5/APP_UPDATES.md), README).
- **Read.** `APP_UPDATES.md`, `VALIDATION.md` (what was and wasn't tested), `PROVENANCE.md`, `USB_AUDIO.md`.

##### FM1 Open and smk37_open (M-VAVE)

- **Status.** FM1 Open V14 ([4c7496d](https://github.com/m-vave/fm1_open/commit/4c7496d), 2026-10-21, the last push).
  M-VAVE's staff answered issues and pull requests within days up to
  [#11](https://github.com/m-vave/fm1_open/issues/11) (2026-10-24). Issues and pull requests #12 to #24 have no reply
  from them as of 2026-11-26; among them the Docker build for macOS and Linux
  ([#17](https://github.com/m-vave/fm1_open/pull/17), open since 2026-11-04). smk37_open V01 (2026-10-24): its four
  issues and pull requests have no reply.
- **Licence.** The app is GPLv3 with an extra permission (GPL section 7) to link the binary engine
  `sdk/lib/libfm1_engine.a`. The engine may be copied and redistributed, commercial use included, only for M-VAVE FM1
  devices. The boot and update files and the stock V15 recovery image in the kit are Apache-2.0
  ([LICENSE.md](https://github.com/m-vave/fm1_open/blob/4c7496d/LICENSE.md),
  [THIRD_PARTY.md](https://github.com/m-vave/fm1_open/blob/4c7496d/THIRD_PARTY.md)). This exception came after
  Charles Vestal raised the GPL question; M-VAVE took the code offline for a few days, and V12 "addresses my concerns"
  ([fm1_open#1](https://github.com/m-vave/fm1_open/issues/1), 2026-10-14 to 10-16). THIRD_PARTY.md says the engine
  library contains FreeRTOS and micro-ecc.
- **Inside. [CODE]** An RTOS app on M-VAVE's binary SDK. The SDK renders blocks of **128 frames**, stereo Q23
  (`sdk/include/fm1_block.h`), in the audio interrupt; the app's code runs in a control task, a MIDI routing task and a
  Bluetooth task (`sdk/include/fm1.h`). Audio code goes in RAM (`.volatile_ram_code`). The nominal rate is 44,100 Hz;
  the board file sets the hardware rate to 44,118 Hz (`app/board/fm1_audio.h`). 8 tracks, 64 steps, 8 voices; engines
  DX7, 303, 808, PSG, Pluck and Sample (`app/instrument.h`). MIDI in from DIN, USB and BLE; out to USB and BLE (README).
- **Build.** Windows x64 only: PowerShell and JieLi's Windows toolchain 2.5.3, with 22 toolchain files checked by hash
  (`sdk/manifest.json`). A Linux build pull request was closed (#14); the Docker one (#17) is open.
- **Without a unit.** The [workbench](https://open.m-vave.com/fm1-workbench): update, preview the instrument in the
  browser, manage projects, samples and DX7 voices, and download "Source + SDK". The browser build is made from the same
  C sources with WASI SDK 27 (README).
- **Installing.** Identity `FM-1_80000NN` (V14: `FM-1_8000014`, `app/version.h`). The workbench updates over Web MIDI
  (`sdk/WebUpdate.js`) and can go back to stock V15. M-VAVE's M-UPGRADE 3.11 does not find FM-1s that run open firmware
  ([fm1_open#20](https://github.com/m-vave/fm1_open/issues/20), Charles Vestal, 2026-11-05).
- **Hardware.** The FM-1 only; the SMK-37 Pro and Elite have their own kit, smk37_open, with the same app model and
  separate builds per model. The kit says nothing about the UC25HQ80 flash. **[?]**
- **Known limit.** On smk37_open, the control task runs every 10 ms, so MIDI out from the sequencer has 10–14 ms of
  jitter ([smk37_open#4](https://github.com/m-vave/smk37_open/issues/4), SeattleUser0, 2026-11-10). Whether FM1 Open's SDK
  does the same was not checked. **[?]**
- **Read.** README, LICENSE.md, THIRD_PARTY.md, the headers in `sdk/include/`.

##### Optimist

- **Status.** Release 0.4 (2026-11-23); the tree is at 0.4.1. Since 0.4.1 it is "based on fm1-base upstream main
  (2026-11-22)" ([docs/RELEASE-0.4.1.md](https://github.com/w0ts/optimist/blob/b32f7321/docs/RELEASE-0.4.1.md)).
- **Licence.** GPL-3.0-only. Its Bluetooth stack and WiFi code are `GPL-3.0-only OR MPL-2.0`, which is how fm1-base and
  foma can use them; the Ableton Link port stays GPL-3.0-only (README).
- **Inside.** A modular firmware: a browser "builder" picks engines, effects and pages, and builds them. It credits
  SLOOP, Felucca, Melodee, Clipper, X0X and others for its parts (README).
- **Build.** macOS arm64 and Linux x86-64, natively, with the open pi32v2-llvm compiler instead of JieLi's clang
  ([BUILDING.md](https://github.com/w0ts/optimist/blob/b32f7321/BUILDING.md)). Or a cloud build: the site opens a filled-in
  GitHub issue, and a workflow answers with the package (`docs/WEB.md`).
- **Without a unit.** A web simulator (Emscripten) and a full-system emulator (`python tools/optimist.py emu`).
- **Installing.** Release identity `FM-1_709000401` (0.4.1). Its installer uses m-bootloader 3.0. `docs/INSTALL-PATHS.md`
  has a table of which way each installer takes, by running firmware and package.
- **Hardware.** UC25HQ80 since 0.4 ([optimist#261](https://github.com/w0ts/optimist/issues/261)).
- **Read.** `docs/INSTALL-PATHS.md`, `docs/BLE-HW-FACTS.md`, `docs/WIFI-HW-FACTS.md`, `docs/MEMORY-MAP.md`,
  `docs/DUAL-CORE.md`, `docs/SD-CARD-DESIGN.md`.

#### Things to weigh

**Licence.** Felucca's code is GPL-3.0-only. A Felucca fork stays GPL and cannot relicense by using felucca-bsp
([felucca-bsp README](https://github.com/hugelton/felucca-bsp)). MPL-2.0 files (felucca-bsp, fm1-base) can be part
of a GPL work and stay MPL file by file. To link JieLi's closed Bluetooth or WiFi libraries, fm1-base's notes say
the firmware has to have no GPL file in it at all ([fm1-base DESIGN.md](https://github.com/charlesvestal/fm1-base/blob/main/DESIGN.md)).
FM1 Open's app links a binary engine under a linking exception, and that engine may only be used on M-VAVE FM1 devices.
Read [License](#wiki-license) and each project's LICENSE before you mix code.

**Shared fixes.** A private copy of Felucca's platform stops getting fixes the day you copy it, and Felucca itself is no
longer actively maintained (2026-11-24). Since early October 2026 the shared base gained, among others: the stock
clock set at start-up, M-VAVE's supply voltages, an "UPDATING / DO NOT UNPLUG" screen in the update loader, installer
handling of FM1 Open, the UC25HQ80 flash, and the fast install. If you keep a copy, compare it with felucca-bsp now and
then. fm1-base ships a Claude skill, `felucca-to-fm1-base`, that moves a Felucca-based firmware onto it and keeps the
firmware's GPL.

**Newer units.** Two changes in newer FM-1s break old copies of the platform: the UC25HQ80 flash (saves stay in RAM,
updates are refused) and a screen that needs M-VAVE's full panel set-up. Check that your base handles both (profiles
above; [Dinghy's note](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md)).

**Simulator.** fm1-base, Felucca-family trees, Dinghy, foma, FM1 Open and others build the same app for the computer,
so you can test without flashing. This matters more than it seems: see [Simulators and Emulators](#wiki-simulators-and-emulators).

**RTOS or bare metal.** Felucca, Dinghy, foma (on its default platform) and fm1-base are bare metal: the audio renders in
an interrupt and the UI runs in a main loop. fm1-nes, FM1 Open and foma's `mvave` platform run on JieLi's or M-VAVE's
SDK (a FreeRTOS-derived kernel, per [FM-1-RE](https://github.com/AL-255/FM-1-RE); FM1 Open's THIRD_PARTY.md names
FreeRTOS). Opinions differ on what is better for a synth: in the thread, one developer recommended FreeRTOS on both
cores, another went without it because of its overhead next to heavy DSP. Both have shipped firmware.

**Audio block size.** Felucca renders 128 frames (2.9 ms), Dinghy and foma 256 (5.8 ms), fm1-base lets the app choose,
FM1 Open's SDK uses 128. A smaller block gives less latency and less time per render. Code ported between bases must
follow the new size: Dinghy's USB audio issue (#13) came from exactly this.

**Build system.** The thread's author recommends CMake (with or without Ninja) over a custom `build.py`. The
Felucca family's `build.py` is shared lineage, not something to reinvent. If you start fresh, pick what you and
your contributors can maintain. Host platforms differ a lot: FM1 Open needs Windows, foma needs Docker, the
JieLi-toolchain bases need Linux x86-64 or a container, and Optimist's open compiler runs natively on Apple silicon.

**The SMK-37.** If you want your firmware on the SMK-37 too, see [SMK-37](#wiki-smk-37) before you design your UI. Of the
bases here, Dinghy builds for it, and M-VAVE has a separate kit (smk37_open). felucca-bsp's SMK-37 board is still a pull
request.

#### Sources

All checked on 2026-11-26.

- [Felucca](https://github.com/hugelton/Felucca) at `ac8cc0e`: `README.md`, `BUILDING.md`, `LICENSING.md`,
  `firmware/src/core.h`, `audio.c`, `main.c`; commits [727f272](https://github.com/hugelton/Felucca/commit/727f272),
  [f4cbb6a](https://github.com/hugelton/Felucca/commit/f4cbb6a), [5044cce](https://github.com/hugelton/Felucca/commit/5044cce);
  [release 1.8.3](https://github.com/hugelton/Felucca/releases/tag/v1.8.3); [Felucca#320](https://github.com/hugelton/Felucca/issues/320).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `fdd709f`: `README.md`, `docs/EXPERIMENTAL.md`,
  `chip/fm1_flash.h`, `loader/loader.c`; pull requests [#26](https://github.com/hugelton/felucca-bsp/pull/26),
  [#30](https://github.com/hugelton/felucca-bsp/pull/30), [#46](https://github.com/hugelton/felucca-bsp/pull/46),
  [#51](https://github.com/hugelton/felucca-bsp/pull/51); commit [628cbd0](https://github.com/hugelton/felucca-bsp/commit/628cbd0).
- [fm1-base](https://github.com/charlesvestal/fm1-base) at `3039770`: see [fm1-base as a Base](#wiki-fm1-base).
- [Dinghy](https://github.com/zvenson/dinghy) at `14cda7a`: `README.md`, `CHANGELOG.md`, `LICENSING.md`, `docs/API.md`,
  `docs/NEWER-FM1-SCREEN.md`, `firmware/src/platform.c`; [dinghy#4](https://github.com/zvenson/dinghy/pull/4),
  [dinghy#13](https://github.com/zvenson/dinghy/issues/13).
- [foma](https://github.com/konsumer/foma) at `885100f`: `README.md`, `LICENSING.md`, `tools/build.py`, `platform/fm1.c`;
  [foma#8](https://github.com/konsumer/foma/pull/8).
- [fm1-nes](https://github.com/Keitark/fm1-nes) at `90d41c5`: `README.md`, `THIRD_PARTY.md`, `APP_UPDATES.md`,
  `GETTING_STARTED.md`.
- [FM1 Open](https://github.com/m-vave/fm1_open) at `4c7496d`: `README.md`, `LICENSE.md`, `THIRD_PARTY.md`,
  `sdk/include/fm1.h`, `fm1_block.h`, `app/instrument.h`, `app/board/fm1_audio.h`, `app/version.h`; its issues and pull
  requests #1 to #24. [smk37_open](https://github.com/m-vave/smk37_open) at `b2d6bcb`: `README.md`, issues #1 to #4.
- [Optimist](https://github.com/w0ts/optimist) at `b32f7321`: `README.md`, `BUILDING.md`, `docs/RELEASE-0.4.1.md`,
  `docs/RELEASE-0.4.md`, `docs/WEB.md`.
- [The r/MVaveFM1 thread](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/).

<sub>Source page: [Choosing-a-Base.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Choosing-a-Base.md)</sub>

---

<a id="wiki-recovery"></a>

### Recovery

What to do when an FM-1 doesn't start, or no installer finds it. **Read this before your first install.**

> Use these tools at your own risk. Every tool below makes, or asks you to make, a full flash backup first. Keep
> that backup: it holds your unit's own data (presets, calibration).

#### First: make a backup while things work

[M-Flasher](https://github.com/jvitkauskas/m-flasher) (MIT; Windows, macOS, Linux) backs up the whole 1 MiB flash
through the chip's download mode. On a unit running stock firmware or Felucca, it switches the unit into download
mode over USB-MIDI by itself (its DOWNLOAD MODE button sends `F0 22 24 35 7D F7`). Do this once, before anything
else.

A backup can also come over USB MIDI, with no download mode: m-bootloader's MIDI mode, and its **RAM stage** on a unit
without m-bootloader, answer read commands for the whole flash, boot area and key area included. The stage goes on
through the running firmware's own update route and writes nothing but its own copy in the update-loader area
(m-bootloader README, SPEC §11.6–§11.7). The 3.0 release notes report the whole flash read this way and matching, on an
FM-1 and an SMK-37 Pro (2026-11-22). **[HW]**

**Don't trust a tool's "same unit" check alone.** Two different FM-1s with the Puya flash reported the same unit id
(`4150354433333610`) in M-Flasher 0.12.1, so its restore could take one unit's backup for the other's and write that
unit's factory data ([m-flasher#61](https://github.com/jvitkauskas/m-flasher/issues/61), wellingtonsaam 2026-11-16,
open). Label your backups yourself. **[HW]**

#### The ladder: from easiest to hardest

| The unit… | Try | Tag |
| --- | --- | --- |
| starts, but the firmware is broken or unwanted | install another firmware, or stock V15 or V16, with a web or command-line installer ([Update Protocol and Installers](#wiki-update-protocol-and-installers)) | [CODE] |
| starts, but its installer can't reach it | Felucca and forks: hold **OCT− and OCT+ for 5 s** (a countdown shows from 2 s; letting go cancels). fm1-base firmwares: hold **REC at power-on** (the screen says "UPDATE MODE"). Both put the chip in ROM **download mode** (`4C4A:8057`), not the update loader: use M-Flasher, MvaveFM1Unbricker or `fm1_rescue` | [CODE] [HW] |
| starts but crashes at once, twice | Felucca-family firmwares fall into a **safe mode** (no audio, USB on) after two failed starts: install from there | [CODE] |
| has m-bootloader | hold **REC** at power-on (download mode) or **PLAY** (menu: SD card, boot app or boot anyway, download mode, MIDI mode). With a firmware that fails its check, the menu opens by itself in **MIDI mode**, so a browser installer can reinstall the unit with no keys pressed | [HW] |
| is dead, and you have a second, working FM-1 or SMK-37 | [M-Unbricker](https://github.com/jvitkauskas/m-unbricker) (below) | [HW] |
| shows on USB as `4C4A:8057` / `WL80UBOOT1.00` (the disk may be named `WL82 UBOOT1.00`) | it is already in ROM download mode: use M-Flasher, [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker), or `fm1_rescue` | [HW] |
| shows nothing on USB, but the firmware is crashing | without hardware (MvaveFM1Unbricker README): **leave it on for two minutes** (Felucca-family watchdog and boot-loop guard enter ROM boot after two failed boots); **hold OCT− and OCT+ at power-on for 10 s** (if the firmware reaches its main loop; on Felucca this is the download-mode key above); **three quick restarts** (on 10 s, off, three times: three crashed boots land in ROM boot, which is also how a unit can get there by accident) | [CODE] |
| shows nothing at all on USB | force download mode with a **USB_KEY dongle** (below) | [HW] |

The OCT− + OCT+ key is in Felucca's `firmware/src/main.c` (at [ac8cc0e](https://github.com/hugelton/Felucca/blob/ac8cc0e/firmware/src/main.c),
2026-11-24) and was seen on a unit running 1.8.1: it came up as `4c4a:8057` "WL80UBOOT1.00", and jl-uboot-tool read the
flash twice with matching dumps ([Felucca#320](https://github.com/hugelton/Felucca/issues/320), ronbarrantes
2026-11-09). On Linux the UBOOT disk reports no medium, so jl-uboot-tool retried its open for ever until it opened the
disk with `O_NONBLOCK` (same comment). fm1-base's REC key is in `device/main_fm1.c` (3039770). Optimist's
`docs/INSTALL-PATHS.md` lists the keys for more firmwares.

##### On a Mac, a unit in download mode

Download mode appears as a mass-storage disk. macOS tries to mount it, upsets it, and it reboots a few seconds
later. Felucca-family `fm1_rescue` (macOS) waits for it, takes it away from macOS (hence `sudo`) and keeps it
(its header comments). **[HW]**

##### On Linux, with MvaveFM1Unbricker

[MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker) (MIT) does the backup and restore through
jl-uboot-tool on Linux and Windows. **macOS is not supported** for the flash work (jl-uboot-tool has no macOS SCSI
back end), though its `softkey` command works on macOS too. Its `restore` writes only `[0x4000, 0x93000)`, and only
from a package whose firmware region (`0x4000…0x92FFF`, `0x8F000` bytes) has the official V15 hash
`6edf3c37fb5bbbc33607c89375ee024d5477c17914d72221c8c68e58a8255686`. Before the backup it also reads 512 bytes of
RAM at `0x01C7C000` (where Melodee leaves its crash record) as `retained-ram.bin`. (Its README.) **[CODE]**

Lessons from one run (mvave-fm1's firmware skill §10, Fedora with a toolbox container, 2026-10-22): **[HW]**
- In a toolbox or distrobox, run `modprobe sg` on the host, and `chmod 666 /dev/sg0` on the host **each time** the
  unit re-enumerates; inside the container even root could not open the node.
- **A download-mode session lasted about one tool run.** Running `info` and then `backup` separately made the chip
  reset and come back as a normal FM-1. Run `backup` straight after `softkey`, and redo both if the node goes.
- `softkey` needs `--yes` when there is no terminal.
- That unit, reporting `FM-1_015`, had a firmware region hash of `8c1d13a5…`, **not** the official V15 region hash.
  Keep your own dump: it, not the official file, is the way back to exactly what your unit had
  ([Open Questions](#wiki-open-questions)).
- Keep flash dumps out of public repositories: they hold your songs, sounds and settings.

**A disputed antivirus report.** A user reported a Microsoft Defender detection on MvaveFM1Unbricker
([Reddit thread](https://www.reddit.com/r/MVaveFM1/comments/1xu1d30/severe_virus_in_mvavefm1unbricker/)). The author
disputes it. The resource hub notes that neither malware nor a false positive has been independently established
([RESOURCES.md](https://github.com/aroum/fm1-custom-fw/blob/main/RESOURCES.md), 2026-11-24). This wiki has not
checked either claim. **[?]**

##### With a second unit: M-Unbricker

[M-Unbricker](https://github.com/jvitkauskas/m-unbricker) (MIT, by m-bootloader's author; a web page for Chrome or
Edge, Chrome on Android, or the MIDIWeb app on iOS) uses a **working** FM-1 or SMK-37 to revive a broken one over a
USB-C cable, with no dongle (its README, 2026-11-26): **[HW]** (the author's tests)

1. The page starts m-bootloader's RAM stage on the working unit through its firmware's update route (or uses
   m-bootloader's MIDI mode), then runs M-Unbricker there as a RAM app. The working unit's firmware and settings stay.
2. With the cable moved to the broken unit, the working unit sends the **USB_KEY** (`0x16EF`) and the calibration
   pulses, then acts as a USB host to the broken unit's ROM download mode.
3. It writes a fresh **m-bootloader**, **erases everything else up to `0xFEFFF`**, and verifies it. `0xFF000` and up
   (and on the SMK-37, `0xC0000`–`0xC1FFF`, its Bluetooth pairing and calibration) are never written. The repaired
   unit then waits in m-bootloader's MIDI mode for a firmware from any browser installer.

Either model repairs either model; the README reports it tested both ways, and on an FM-1 that hung at start with no
USB at all. Your songs and settings on the broken unit are erased: back up first if the unit still reaches download
mode.

#### How the download-mode tools write

[FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter), MvaveFM1Unbricker, `fm1_rescue` and
M-Flasher follow the same safety rules, which were checked on hardware:

1. A flash loader runs in RAM (JieLi's `wl82loader.bin` from [jl-uboot-tool](https://github.com/kagaimiq/jl-uboot-tool),
   checked against its hash; or m-bootloader's own MIT flash loader in M-Flasher).
2. The chip key must be `0x980F` and the flash a known 1 MiB part, or nothing is done. Older tools know only
   `856014` (Puya); units since about autumn 2026 carry `B36014` (UC25HQ80): `fm1_rescue` accepts it from DUB-1
   1.4.4, and felucca-bsp's from 2026-11-05 ([f690fa6](https://github.com/hugelton/felucca-bsp/commit/f690fa6))
   ([Hardware Overview](#wiki-hardware-overview)).
3. The whole flash is read and saved first.
4. Only `[0x4000, 0x93000)` is written, and only the 4 KiB sectors that differ; each is erased, written and read
   back. The boot area below `0x4000` and the device data above `0x93000` are not touched.
5. A final full read must match the expected image.

(From `fm1_rescue.py`'s header, which credits FM-1 Transporter's `docs/PROTOCOL.md`.) felucca-bsp's current
`fm1_rescue.py` takes V15 or V16: it picks the package whose head (`[0, 0x4000)`) equals the unit's, writes nothing if
none does, and writes up to the end of that package's app area: `0x93000` for V15, `0xA9000` for V16 (its header,
felucca-bsp fdd709f). **[CODE]**

#### The newer flash chip: firmwares that can't install anything

Units with the UC25HQ80 flash (`0xB36014`) running a firmware that knows only the Puya part keep saves in RAM, and
**start no update at all**: installers stop "after 0 requests", and M-UPGRADE times out. **[HW]**

- **Felucca 1.8.1 and earlier** (fixed in 1.8.2, 2026-11-13, commit
  [f4cbb6a](https://github.com/hugelton/Felucca/commit/f4cbb6a)). The way out, from the 1.8.2 release notes: hold
  OCT− and OCT+ for 5 s (download mode), put V15 back with a tool such as M-Flasher, then install 1.8.2
  ([Felucca#320](https://github.com/hugelton/Felucca/issues/320), #324; the fix confirmed on a unit by mistakenideas).
- **fm1-base releases from before 2026-11-05** (fixed by fm1-base PR #35). Run felucca-bsp's `fm1_rescue.sh` once to
  put M-VAVE's firmware back; then current releases install normally. Still open: a unit whose first 16 KB match
  neither V15 nor V16, which the rescue script refuses to write over (fm1-x0x#55)
  ([fm1-base#36](https://github.com/charlesvestal/fm1-base/issues/36), charlesvestal 2026-11-21).
- fm1-nes's app-only updater accepts only `0x856014` (its `APP_UPDATES.md`, 90d41c5). **[CODE]**

#### USB_KEY: when nothing answers

**[HW]** The mask ROM listens for a "USB key" on the USB data lines at power-on: the 16-bit word `0x16EF`, MSB
first, D+ as clock and D− as data sampled on the rising edge, at about 50 kHz (10 µs half periods), with 150 µs
gaps. The chip acknowledges by holding both lines low for 1–2 ms. Then release the lines and move the cable to
the computer (m-bootloader SPEC §4.3). This works even when the bootloader itself is broken.

Ready-made dongles:
- [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter): Seeed XIAO RP2040 (recommended) or a
  Raspberry Pi Debug Probe; three wires (D+, D−, GND), **no VBUS** (the FM-1 runs on its battery). Also reads and
  writes the flash itself.
- [flipper-fm1-recovery](https://github.com/merthsoft/flipper-fm1-recovery): a Flipper Zero.
- Lunar Modulator's [USB_KEY dongle notes](https://github.com/ip2k/lunar-modulator/blob/main/docs/10-usb-key-dongle.md).

#### The stock firmware

M-VAVE's V15 package is linked from [awesome-fm-1](https://github.com/cicloid/awesome-fm-1#official). Its SHA-256 is
`db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a`. Check the hash of any copy you use. M-VAVE's
FM1 Open lists this file (`sdk/firmware/FM-1_015.fwsc`) as "distributed by M-VAVE under the Apache License,
Version 2.0", binary redistribution included, with the Apache-2.0 terms
([THIRD_PARTY.md](https://github.com/m-vave/fm1_open/blob/4c7496d/THIRD_PARTY.md) at 4c7496d). **[CODE]**

The tools that pin stock files by hash now accept **V15 and V16**: felucca-bsp's `fm1_rescue.py` (above), fm1-base's
installer (since 2026-11-05, [fce9ebb](https://github.com/charlesvestal/fm1-base/commit/fce9ebb)) and Felucca's web
installer and `fm1_install.py` (since 2026-11-15, [5044cce](https://github.com/hugelton/Felucca/commit/5044cce),
[Felucca#329](https://github.com/hugelton/Felucca/issues/329)). The V16 file they pin is the one below
(`FM-1_016`, 718,196 bytes, `d017fb65…`). Older copies of these tools accept only V15. **[CODE]**

**Since 2026-10-21 M-VAVE's download address serves V16, not V15** (awesome-fm-1; the resource hub). The V15 file
is kept in M-VAVE's FM1 Open repository (`sdk/firmware/FM-1_015.fwsc` at commit `b178ac4`, linked from
awesome-fm-1) and in the Internet Archive (linked from czietz's
[fm1-firmware-patcher](https://github.com/czietz/fm1-firmware-patcher)). A V15-only tool given today's download
will refuse it. **[CODE]** Checked for this wiki on 2026-10-29: the FM1 Open copy has the V15 hash above; the
download address gave a 718,196-byte file with SHA-256
`d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5` (the resource hub lists another hash for V16,
starting `a21368e0`, so M-VAVE may have replaced the file again; check before you rely on either).

**V15 and V16 use the flash differently.** V16 writes 88 KiB more (its `flash.bin` ends at `0xA9000`, not
`0x93000`) and moves the app. Switching between V16 and Felucca erases Felucca's saved projects and samples
(Felucca#329, kurogedelic 2026-11-15, tested on an FM-1). **[HW]** **Going from V16 back to V15 leaves garbage presets
and wrong pitch, with any bootloader**: V16 overwrites the presets once it runs, and official updates don't restore
them; only a backup with the original area does (m-bootloader README). On one unit, V15 then played one note at a
time: V16 had changed V15's area `0xF2000`–`0xFBFFF`, though its own regions end at `0xECFFF`; V15's settings record
at `0xFBD80`–`0xFBE09` read `FF` bytes where V15's factory data has zeros, and restoring `0xFA000`–`0xFBFFF` from V15's
factory data made it polyphonic again ([fm1_open#16](https://github.com/m-vave/fm1_open/issues/16), ocean 2026-11-02,
open, no answer from M-VAVE). **[HW]** Keep a backup made **before** your first V16 install.

**Back on stock, presets look garbled** after Felucca-family firmwares, which keep their data inside the stock
settings range: use stock **System > Reset Patches** (TransitFM1 README; mvave-fm1). **Felucca 0.9-beta to 1.0.x**
could soft-brick on its old preset layout; the fix reported is erasing `0x97000` (length `0x8000`) and `0xFC000`
(length `0x2000`) in download mode, which deletes that user data (resource hub §1.3). **[CODE] [?]**

#### The SMK-37

The tools above work on the SMK-37 too, with its own data to protect ([SMK-37](#wiki-smk-37)). Its calibration
(`0xC1000`), Bluetooth pairing (`0xC0000`) and `key_mac` (`0xFF000`) are unique to the unit, and so are the presets
and wheel values in USRFLASH (`0xC2000`–`0xEAFFF`).

**A backup without the soft key.** Whether stock SMK firmware answers the soft key is disputed ([SMK-37](#wiki-smk-37)).
genkigenki's [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) (CC BY-NC 4.0; 02 §3, at `54252ff`,
2026-10-17) gets there through a custom update loader instead, before anything is installed. **[HW]** (one SMK-37 Pro):

1. Run only the first, checking step of an install of a custom SMK package. Stock firmware accepts the package and
   restarts into the custom update loader; the app area is not rewritten yet.
2. Send that loader the soft key. The keyboard comes back as the mass-storage disk `WL82 UBOOT1.00`.
3. Read the whole 1 MiB twice with [jl-uboot-tool](https://github.com/kagaimiq/jl-uboot-tool). Both dumps must be
   1,048,576 bytes with the same SHA-256, and `trimdat` must sit at `0xC1224`. If not, read again.
4. Keep the dump in two places. Power-cycle: the loader comes up again, because its update record is still there.
   Finish the custom install, or install the stock package to stay stock.

A SLOOP-based SMK firmware enters download mode by itself (OCTAVE− and OCTAVE+ held 5 s while stopped, or `uboot yes`
in its serial console). After two failed starts it opens a USB recovery screen that answers as `SMK-37 Pro_000` and
takes a new package; after a third it drops into download mode (02 §3.2, §5). **[CODE]**

**Writing in download mode.** Never write `0x0`–`0x3FFF`, `0xC0000`–`0xC1FFF` or `0xFF000` and up, except from your
own dump if they were damaged. Work in whole 4 KiB sectors and read each back. The stock app area is
`0x4000`–`0x9CFFF`; without your own dump, install the stock package normally instead (02 §5.1). **[RE]**

> **Going back to stock: don't erase USRFLASH.** Stock SMK firmware has been seen to reset its presets and **erase
> the calibration and Bluetooth sectors when USRFLASH is blank** (m-bootloader SPEC §5.5). **[HW]** fm1-to-smk37's
> return-to-stock section (02 §6) suggests erasing the ranges its port used, USRFLASH included, to `0xFF` for a clean
> state. Don't erase USRFLASH: write `0x9D000`–`0xBFFFF` and `0xC2000`–`0xEAFFF` back from a backup of the **same
> unit** made before its first custom install. Without one, install the stock package and leave those ranges as they
> are; the kit notes it is not known whether stock firmware reformats them by itself. An M-Unbricker repair also
> leaves USRFLASH erased (it erases everything but the boot, calibration, Bluetooth and key areas); the m-bootloader it
> installs keeps a copy of the calibration and puts it back if it is erased ([SMK-37](#wiki-smk-37)), but restore
> USRFLASH from your backup before stock firmware runs if you can.

**Rescue dongles and M-Unbricker.** The kit's recovery table (2026-10-17) says no USB_KEY dongle had been tried on an
SMK-37. Since then M-Unbricker, which sends the USB_KEY from a working unit, reports that either model repairs
either model (above; its README, 2026-11-26). **[HW]**

#### Never do this

- Don't write the boot area (`[0, 0x4000)`) unless you are installing a bootloader with a tool made for it.
- Don't copy another unit's flash wholesale: the areas above `0x93000` can hold unit data (on the SMK-37,
  factory calibration). See [Flash Storage](#wiki-flash-storage). A tool's "same unit" check is not proof (m-flasher#61, above).
- Don't connect VBUS from a dongle to the FM-1.
- Don't leave an SMK-37's USRFLASH (`0xC2000`–`0xEAFFF`) erased when stock firmware may start (above).

#### Sources

- [m-bootloader](https://github.com/jvitkauskas/m-bootloader) README, SPEC.md §4.2, §4.3, §5.5, §11.6, §11.7
  (eb4f2c1, 2026-11-23); [v3.0 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0);
  [M-Flasher](https://github.com/jvitkauskas/m-flasher) README; [m-flasher#61](https://github.com/jvitkauskas/m-flasher/issues/61).
- [M-Unbricker](https://github.com/jvitkauskas/m-unbricker) README (MIT; 204f88d, 2026-11-26).
- [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) `docs/02-update-and-recovery.md` §3, §5, §6 (CC BY-NC 4.0;
  54252ff, 2026-10-17).
- Felucca `firmware/src/main.c` (ac8cc0e), [Felucca#320](https://github.com/hugelton/Felucca/issues/320),
  [#329](https://github.com/hugelton/Felucca/issues/329), [1.8.2 release notes](https://github.com/hugelton/Felucca/releases/tag/v1.8.2)
  (GPL-3.0-only); felucca-bsp `tools/fm1_rescue.py` (fdd709f; MPL-2.0).
- [fm1-base](https://github.com/charlesvestal/fm1-base) `device/main_fm1.c` (3039770), [fm1-base#36](https://github.com/charlesvestal/fm1-base/issues/36).
- [Optimist](https://github.com/w0ts/optimist) `docs/INSTALL-PATHS.md` (f7dc1b9, 2026-11-21).
- M-VAVE's [FM1 Open](https://github.com/m-vave/fm1_open) `THIRD_PARTY.md` (4c7496d), [fm1_open#16](https://github.com/m-vave/fm1_open/issues/16).
- [fm1-nes](https://github.com/Keitark/fm1-nes) `APP_UPDATES.md` (90d41c5).
- FM-1 resource hub [RESOURCES.md](https://github.com/aroum/fm1-custom-fw/blob/main/RESOURCES.md) (e0ae52c, 2026-11-24).
- [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter) README;
  [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker).
- Felucca-family `tools/fm1_rescue.py`, `tools/fm1_rescue.sh` (GPL-3.0-only).
- [fm1-dub#14](https://github.com/sbegueria/fm1-dub/issues/14): M-Flasher installing a community `.fwsc` on a UC25HQ80 (2026-11-22).
- [MvaveFM1Unbricker README](https://github.com/Quixotic7/MvaveFM1Unbricker) (MIT), "does not show up as WL82
  UBOOT1.00" and `restore` sections.
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) firmware skill §5, §10 (MIT).
- [TransitFM1 README](https://github.com/Quixotic7/TransitFM1); [fm1-firmware-patcher README](https://github.com/czietz/fm1-firmware-patcher).
- [FM-1 resource hub REVERSE_ENGINEERING.md](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) §1.3.
- [awesome-fm-1](https://github.com/cicloid/awesome-fm-1), "Firmware update and recovery".

<sub>Source page: [Recovery.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Recovery.md)</sub>

---

<a id="wiki-fm1-base"></a>

### fm1-base as a Base

[fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) is a base for new FM-1 firmware: the
platform layer above the hardware, on top of [felucca-bsp](https://github.com/hugelton/felucca-bsp). In the
r/MVaveFM1 "Claude skill" thread a commenter recommended it as "much better than using Felucca as base", with
"BLE, WIFI, Velocity, USB Audio, Dual Core, USB Midi, Aftertouch", and warned that "since it's not GPL, you won't
be able to easily bring in engines from other firmwares that are GPL". This page checks both points against the
repository. It was first written at commit `d8ff8f4` (2026-10-29) and checked again at `0fa7f55` / `3039770`
(2026-11-26). Its status is **beta**, and its interface (`include/plat.h`, `fm1.toml`) may change before 1.0 (its
README). The project is very active: read its README for anything newer. See [Choosing a Base](#wiki-choosing-a-base)
for the other roads.

#### How it is built

```
your app (any licence)          app_init, app_frame (UI, ~60/s), app_render (audio), app_tick (1 kHz)
  |  include/plat.h             the platform interface: about 230 plat_* functions in groups, only the ones you turn on
fm1-base (MPL-2.0)              device/ (FM-1), host/ (simulator), web/ (emulator, installer), tools/build.py
felucca-bsp (MPL-2.0, submodule)  chip, board, update loader, packaging
```

**[CODE]** One `tools/build.py` driven by the firmware's `fm1.toml` (name, package identity, USB names, sources,
optional parts). It checks the rules (no `double`, no hardware access outside the BSP and fm1-base's device
files, no call into the chip ROM; a note, not an error, on 64-bit multiplies next to loads) and packs the `.fwsc` with felucca-bsp's `fm1pkg.py`.
The same app runs on the FM-1, in the host simulator and in the browser (DESIGN.md). Proof firmwares: CTL-1
(Bluetooth MIDI) and Radio (WiFi); RemoteFM1 0.2, LOOM-8, AMB-1, Polly, MONK-1, Boardwalk and Optimist (since 0.4.1)
also build on it.

**The size of `plat.h`.** DESIGN.md still says `plat.h` is "the union of what the 13 firmwares use today (68 functions)".
That was the start. On 2026-11-26 `include/plat.h` declares about 230 distinct `plat_*` names (counted with a search
for `plat_` followed by a bracket). Read `plat.h` itself, not the count.

**The audio block. [CODE]** The app chooses it: `APP_BLOCK` in `app.h` (the template: 256 frames, 5.8 ms at 44.1 kHz;
`device/unity.c`). `app_render` runs in the audio interrupt. Two options help with late renders: `audio_aside`
renders into a buffer of its own and copies it into the DMA half only while that half is still free (Henri David's;
2 KiB of RAM), and `audio_ahead` renders one block ahead, so a render may take up to two halves without a dropout, for
one block more of latency (`tools/build.py` help text).

**Build hosts. [CODE]** Linux x86-64 runs JieLi's toolchain natively. On macOS it runs in a container (Docker or podman),
with the image pinned. `tools/setup_toolchain.sh` fetches the toolchain, the SDK's three files and the other tools,
each checked against `tools/toolchain.lock` (README).

#### The features the thread named

All **[CODE]** from fm1-base's README, DESIGN.md, `include/plat.h` and `tools/build.py`, unless tagged otherwise.

| Feature | How you turn it on | How it is done |
| --- | --- | --- |
| **USB MIDI** | always | 4-byte USB-MIDI packets; ports `PORT_USB`, `PORT_BLE`, `PORT_TRS`. Out to USB and Bluetooth only: **the TRS jack is in only**. Per-port counters, queue room for a sequencer's note-offs, `plat_midi_in_from()` for MIDI thru, `plat_midi_rt` for a clock tick sent at once from the fast tick (`APP_TICK_FAST`). USB **host** (a USB-MIDI keyboard into the FM-1) with `usb_host = true`, from felucca-bsp; the FM-1 gives the port no power. `usb_serial = true` gives a serial number from the chip's ID, so macOS tells several FM-1s apart. |
| **USB audio** | on by default (`usb_audio_in`, `usb_audio_out`) | The master output recorded by a computer, and a computer playing through the FM-1 (mixed after the app, at MASTER). `usb_audio_channels = 4…10` adds the app's own channels after the master (44.1 kHz only); then the input scan's timer stays at 10 kHz, so the stream is serviced every 0.1 ms. `usb_midi_last` (on by default) lists MIDI after the audio interfaces, which macOS 13 to 15 need to show the audio device. Off in a build with JieLi's WiFi (it needs the RAM). |
| **Dual core** | `cpu2 = true` | felucca-bsp's `chip/fm1_cpu1.h` (from Melodee): a worker for part of the render, one job at a time (`plat_cpu2_run`, `plat_cpu2_wait`), started in `app_init` at power-on before audio and timers. A misread job, a fault, a job not back in **8 ms** or no answer at start **restarts the FM-1** with the reason in the crash record; two failed starts are safe mode. With `cpu2_fallback = true` it is given up instead and the render does the work on one core until power-off. See [Second Core](#wiki-second-core). |
| **Velocity and aftertouch** | `#define APP_TOUCH` in app.h | No hardware change (lib/touch.h, from CTL-1 and MONK-1, the Velo work). The **20 keys on the analog rows (F3 to C5)** are sensed through the scan's ADC readings: velocity at each press and a **pressure** (0–127) while held, i.e. per-key aftertouch. The **7 top-row keys (C#5 to G5)** have no converter: a velocity from a probe through the LED line, **no pressure**. Velocity curve and pressure sensitivity −5..+5. Off by default. The readings were measured at the default input rate (10 kHz) only. See [Controls](#wiki-controls). |
| **BLE MIDI** | `ble = true` (+ `ble_central` for the FM-1 to connect to a keyboard) | Two stacks. **JieLi's** binary libraries through a shim (needs the AC79 SDK). Or **fm1-base's own stack** (`ble_stack = "own"`, Henri David's from Optimist, MPL-2.0): nothing of JieLi's is linked (the build checks), the radio calibrates itself at each start, and it adds pairing and **A2DP audio** to headphones (150–300 ms late: for listening, not playing). Own stack: one BLE MIDI link at a time. Tried on one FM-1 with a Mac, an iPhone, headphones and a speaker **[HW]**. |
| **WiFi** | `wifi = true`; with `wifi_stack = "own"` beside the own Bluetooth stack | Two stacks, as for Bluetooth. **JieLi's** WiFi libraries and lwIP from the SDK, network code in its own task (`plat_net_task`), not with `ble`: about 300 KB of flash, 100 KB of RAM and 276 KB of pool, leaving an app about 170 KB of flash. **fm1-base's own stack** (merged 2026-11-25, [c734409](https://github.com/charlesvestal/fm1-base/commit/c734409), from Optimist): a WPA2-PSK station with a small IP layer (ARP, DHCP, IGMP and UDP; **no TCP and no DNS**), run from the main loop, beside Bluetooth. Options: MODE AP (`wifi_ap`: the FM-1 as an access point, 192.168.4.1, up to four clients), MODE JANK (`wifi_jank`: FM-1s in an open ad-hoc group, no keys), a USB network adapter on the cable (`usb_net`, merged 2026-11-26, [0fa7f55](https://github.com/charlesvestal/fm1-base/commit/0fa7f55)), and **Ableton Link** (`link`, GPL-3.0-only: below). |

**Where the own WiFi stack was tried. [HW]** On an FM-1 in Optimist's firmware, with the same code before it moved:
a WPA2 join, a DHCP lease, Link discovery and Live in sync (2026-10-27); MODE AP with an iPhone running Ableton Note,
which joined and showed one Link peer (2026-10-28). Not tried on an FM-1: this fm1-base build itself, WiFi beside
Bluetooth audio, a long soak ([docs/wifi/README.md](https://github.com/charlesvestal/fm1-base/blob/3039770/docs/wifi/README.md)).
In fm1-base it is tested on the host simulator's own network.

**Bluetooth fixes and open problems. [HW]** BLE MIDI links to some devices (a CME WIDI Master) dropped within seconds,
and a dead link stayed CONNECTED; fixed in the own stack's radio code
([fm1-base#34](https://github.com/charlesvestal/fm1-base/issues/34), Jeremy-MW, 2026-11-03). A Roland FP-30X refused
notes on an unencrypted link: the own stack now pairs and asks again
([#44](https://github.com/charlesvestal/fm1-base/pull/44), [#45](https://github.com/charlesvestal/fm1-base/pull/45),
2026-11-08). Still open: with `ble_central`, a device can't connect while a computer is already connected; the other
order works ([#10](https://github.com/charlesvestal/fm1-base/issues/10), 2026-10-23).

##### What each costs

Measured on the template (October and November 2026, its README), in KB:

| | Flash | RAM | Pool |
| --- | --- | --- | --- |
| The template without a radio | 77 | 27 | 68 |
| BLE MIDI on JieLi's stack | + 124 | + 45 | + 24 |
| BLE MIDI on the own stack | + 41 to 46 | + 10 | + 1 |
| Own stack with pairing, devices and Bluetooth audio | + 57 to 62 | + 8 | + 30 |
| WiFi on JieLi's stack (from fm1-radio) | + about 300 | + about 100 | + about 276 |
| WiFi on the own stack (on the own Bluetooth stack) | + 18.6 | + 3.8 | 0 |
| Ableton Link too | + 8.8 | + 1.8 | 0 |
| MODE AP too | + 6.4 | 0 | + 1.7 |

The default slot is 581 KB of flash, 96 KB of RAM (128 KB with JieLi's WiFi) and a 336 KB pool (304 KB with JieLi's
WiFi). **On JieLi's libraries, Bluetooth or WiFi, not both**: together they don't fit. **On fm1-base's own stacks, both**
(README, "Bluetooth and WiFi"). When this page was first written (`d8ff8f4`, 2026-10-29) only JieLi's WiFi existed,
so "not both" was true for every build then. **[CODE]**

##### Other parts added since October

All **[CODE]** from `tools/build.py`'s help text and the README, unless tagged otherwise; each is off by default.

- **More room.** `app_end` gives the app area a later end, up to `0xE0000` (at `0xCE000`, app.bin up to 823,228 bytes).
  fm1-base's update loaders erase an older, bigger app's code above their own end; Felucca's and M-VAVE's loaders
  don't. m-bootloader's MIDI mode writes the whole area, but not the resource region (README, "A bigger app slot").
  `ram_layout = "packed"` puts RAM code, `.data`/`.bss` and the pool in one SRAM budget of 464 KB; the radio's DMA
  must stay below `0x01C20000`, and the build checks it. `cache_ram_ways = 2, 4 or 7` turns data-cache ways into RAM at
  `0x01F28000` (with 7, flash data reads over 16 KiB are 57× slower on an FM-1). `boot_pack` stores RAM code and data
  LZMA-packed (from Melodee). `PLAT_SPARE` (2026-11-25): about 13.8 KB of NOINIT RAM, zeroed at boot.
- **CPU and input.** `cpu_clock = 396` runs the CPU at 396 MHz instead of 360, JieLi's top clock "not for mass
  production". fm1-base puts 360 back before every reset and update. **[HW]** Tried on one FM-1: no dropouts on a heavy
  synth, installs both ways clean ([a6630fe](https://github.com/charlesvestal/fm1-base/commit/a6630fe), 2026-11-10).
  `input_hz` (10000 by default, or 5000, 2000, 1000) slows the key scan; at 10 kHz its GPIO work is about 7.5 % of core 0.
  The build's table gives latency and LED flicker per rate; the freed CPU is estimated, not measured.
- **Storage and data.** A microSD card through the [m-card](https://github.com/jvitkauskas/m-card) board (`sd`, FatFs,
  `docs/SD.md`), the card or the app's blocks as a USB drive (`msc`), a resource region written after the app (`resources`),
  up to four extra flash regions (`extras = ["FILE@ADDR"]`), crash records kept in flash (`crash_history`).
- **Tools for hosts.** The companion services over USB (`companion`, SysEx, `docs/COMPANION.md`); `firmware.json`
  written by every build, for hubs and installers (`docs/FIRMWARE-JSON.md`); backup and restore (`backup`); screen
  mirroring (`mirror`); the headphone switch (`headphones`).
- **The newer screens.** `lcd_panel = true` sends M-VAVE's own ST7789V set-up after the reset (porch, gate, VCOM, supplies,
  60 Hz, gammas) ([1677a14](https://github.com/charlesvestal/fm1-base/commit/1677a14), 2026-10-28). The display clock
  stays fm1-base's default, which `device/lcd.c` gives as 60 MHz (about 44 MHz measured). Dinghy's note on the newer
  panels says they need M-VAVE's 12 MHz as well
  ([NEWER-FM1-SCREEN.md](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md)). Whether
  `lcd_panel` alone is enough on the newer units is not stated. **[?]**
- **The newer flash. [HW]** The store, data area, backup and update loader accept the UC25HQ80 (`0xB36014`) since
  2026-11-05. A unit that has an older fm1-base release on such a chip can't install anything itself; felucca-bsp's
  `fm1_rescue.sh` puts stock firmware back once. Still open: units whose protected first 16 KB match neither V15 nor V16
  ([fm1-base#36](https://github.com/charlesvestal/fm1-base/issues/36), Charles Vestal, 2026-11-21).
- **Installing.** The fast install (only changed sectors, resumable) from felucca-bsp, used by `fm1_install.py` and the
  web pages since [5ab0a19](https://github.com/charlesvestal/fm1-base/commit/5ab0a19) (2026-11-05). The identity is
  `id_prefix` plus the version as XXYYZZ (default prefix `FM-1_0`). The plain handshake answers only the name and the
  first three digits (`FM-1_11000100` → `FM-1_110`), because M-UPGRADE 3.11 takes only `NAME_` and one to three digits;
  a handshake with the body `01` gets the whole identity (DESIGN.md, "Build"). The site ships m-bootloader 2.4.
- **The browser emulator's parts.** See [Simulators and Emulators](#wiki-simulators-and-emulators).

Also in it since the start: crash record and log readable over USB and from the installer page, `tools/fm1_remote.py`
to drive the panel and read the screen, the screen reader, profiling calls (`plat_cycles*`, `plat_stalls*`,
`plat_cpu_peak_pct`), power readings, `.rfm1` builds for RemoteFM1 on iOS.

#### How it differs from Felucca as a base

| | Felucca (and its forks) | fm1-base |
| --- | --- | --- |
| What it is | a complete instrument (engines, sequencer, UI) you fork and cut down | a platform and a template; the instrument is yours |
| Status (2026-11-26) | not actively maintained since 2026-11-24 | beta, very active |
| Licence | GPL-3.0-only | MPL-2.0, file by file |
| Hardware layer | felucca-bsp as a submodule since 1.7; older forks carry their own `hal/` copy | felucca-bsp as a pinned submodule: shared fixes |
| Interface to the app | the platform's functions, used directly | `plat.h`; optional parts compiled in only when asked |
| Audio block | 128 frames (2.9 ms) | the app's choice (the template: 256) |
| Radios | not in Felucca's firmware as far as we know [?] | BLE and WiFi (two stacks each), A2DP, Ableton Link |
| Engines to start from | many, in the GPL family | none of Felucca's (see below) |

#### The licence, in both directions

**fm1-base is MPL-2.0, file by file** (`LICENSING.md`): changes to its files are published under MPL-2.0; an
app's own files may use any licence, closed ones included. Its files do not carry MPL's "Incompatible With
Secondary Licenses" notice, so they can be combined with GPL code. How it got there: Leo Kuroshita gave
permission for his Felucca code in felucca-bsp and fm1-base to be MPL-2.0
([felucca-bsp#4](https://github.com/hugelton/felucca-bsp/issues/4)); keremimo agreed for his part
([felucca-bsp#3](https://github.com/hugelton/felucca-bsp/pull/3)); no code by other Felucca contributors is in it.
That permission does **not** relicense Felucca itself. The own Bluetooth and WiFi stacks are Henri David's, offered
as `GPL-3.0-only OR MPL-2.0` and taken under MPL-2.0 (LICENSING.md).

**One opt-in part is GPL-3.0-only: Ableton Link** (`link/`, a C port of Link's tempo, beat and start/stop, by Henri
David). A firmware built with `link = true` is distributed under GPL-3.0-only as a whole, and `tools/build.py` refuses it
unless `fm1.toml` says `licence = "GPL-3.0-only"` (or `-or-later`) (LICENSING.md, README).

| Direction | Can you? | Why |
| --- | --- | --- |
| **fm1-base into a GPL firmware** (a Felucca fork moving onto it) | **Yes** | MPL-2.0 files may be part of a GPL work and stay MPL-2.0 file by file (fm1-base README). Its skill `felucca-to-fm1-base` does this and keeps the firmware's GPL. The firmware as a whole is distributed under the GPL. |
| **GPL code into an fm1-base app that is not GPL** (Felucca's engines, sequencer, UI; code from X0X, Melodee, Jangada and other GPL forks) | **No**, unless the firmware becomes GPL | GPL code makes the whole firmware GPL. To stay MPL or closed, take third-party parts from their own upstream (MIT, BSD, Apache-2.0…), or rewrite from behaviour, not by translating Felucca's source (`skill/felucca-to-fm1-base/RULES.md`). This is the thread's point. |
| **A GPL firmware linking JieLi's binary BT or WiFi libraries** | **No**, by fm1-base's reading | "A GPL-3.0 firmware that links them can't be distributed without an extra permission from the GPL code's copyright holders" (RULES.md). An MPL-2.0 firmware can. So JieLi's WiFi, and BLE on JieLi's stack, need a firmware with no GPL file in it. |
| **A GPL firmware with BLE (and WiFi) on fm1-base's own stacks** | **Yes, in practice [CODE]** | The own stacks link nothing of JieLi's. Ableton Link needs `wifi_stack = "own"`, which needs `ble_stack = "own"`, and makes the firmware GPL-3.0-only; fm1-base ships such a firmware itself (`examples/link`, GPL-3.0-only). Their parts are MPL-2.0 (offered as `GPL-3.0-only OR MPL-2.0` at source), Apache-2.0 (SBC encoder, radio tables) and BSD-2-Clause (micro-ecc). fm1-base still does not say in words that any GPL firmware may use the own stacks without Link; this is the wiki's reading, not legal advice. |

Relicensing a Felucca-based firmware to MPL-2.0 (to link JieLi's radio libraries) needs every line to be the
author's own or from a permissive source; `tools/provenance.py` finds lines copied from Felucca, including those
that came through contributors' pull requests (RULES.md). **[CODE]**

#### When to choose it

- A **new** firmware, or one that wants WiFi or Bluetooth with JieLi's libraries: fm1-base, kept free of GPL code.
- A **Felucca fork** that wants shared platform fixes, velocity/pressure, the own BLE and WiFi stacks, or the cpu2
  wrapper: move onto fm1-base and stay GPL ([AI Skills](#wiki-ai-skills): `felucca-to-fm1-base`). Optimist did this in
  0.4.1.
- A firmware that wants **Felucca's engines**: stay in the GPL family (Felucca, or fm1-base under a GPL app).

#### Sources

- [fm1-base](https://github.com/charlesvestal/fm1-base) `README.md`, `DESIGN.md`, `LICENSING.md`,
  `include/plat.h`, `lib/touch.h`, `tools/build.py`, `device/unity.c`, `device/lcd.c`, `docs/wifi/README.md`,
  `skill/felucca-to-fm1-base/RULES.md` (MPL-2.0; first at commit `d8ff8f4`, 2026-10-29; checked again at
  `3039770` and `0fa7f55`, 2026-11-26). Commits [c734409](https://github.com/charlesvestal/fm1-base/commit/c734409),
  [0fa7f55](https://github.com/charlesvestal/fm1-base/commit/0fa7f55), [a6630fe](https://github.com/charlesvestal/fm1-base/commit/a6630fe),
  [1677a14](https://github.com/charlesvestal/fm1-base/commit/1677a14), [5ab0a19](https://github.com/charlesvestal/fm1-base/commit/5ab0a19).
- fm1-base issues and pull requests [#10](https://github.com/charlesvestal/fm1-base/issues/10),
  [#34](https://github.com/charlesvestal/fm1-base/issues/34), [#36](https://github.com/charlesvestal/fm1-base/issues/36),
  [#44](https://github.com/charlesvestal/fm1-base/pull/44), [#45](https://github.com/charlesvestal/fm1-base/pull/45).
- [felucca-bsp#4](https://github.com/hugelton/felucca-bsp/issues/4), [felucca-bsp#3](https://github.com/hugelton/felucca-bsp/pull/3).
- [Dinghy `docs/NEWER-FM1-SCREEN.md`](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md) (2026-11-26).
- [Optimist `docs/RELEASE-0.4.1.md`](https://github.com/w0ts/optimist/blob/b32f7321/docs/RELEASE-0.4.1.md).
- [Mozilla Public License 2.0](https://www.mozilla.org/en-US/MPL/2.0/) §3.3 (distribution of a Larger Work with
  Secondary Licenses) and its [FAQ](https://www.mozilla.org/en-US/MPL/2.0/FAQ/).
- The r/MVaveFM1 thread ["Claude skill"](https://www.reddit.com/r/MVaveFM1/comments/1xh6o7m/claude_skill/), a
  commenter's reply (the commenter's name is not recorded here).

<sub>Source page: [FM1-Base.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/FM1-Base.md)</sub>

---

<a id="wiki-hardware-overview"></a>

### Hardware Overview

What is inside an FM-1, as far as the community knows. Each line has its tag (see [Home](#wiki-home)).

#### The chip

| | | Tag |
| --- | --- | --- |
| SoC | JieLi **AC791N**, WL82 family ("AC79" in JieLi's SDK). The r/MVaveFM1 thread names the part **AC79118B**; the [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) reads **AC7911B**, QFN-48, marking `JL C156211-11A-B`, from board photos. FM-1-RE reads the marking on its unit as `C156211-11B8`, **LQFP48** ([`docs/01-firmware-analysis.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/01-firmware-analysis.md), "SoC / CPU"). None is checked here **[?]** ([Open Questions](#wiki-open-questions)). Strings like `JL-BR22` in the stock firmware come from linked libraries and do not identify the chip. | [RE] [SDK] |
| CPU | JieLi **pi32v2**, 32-bit, little endian, 16-bit instruction words. Toolchain target `-mcpu=r3`. | [SDK] [CODE] |
| Cores | **Two.** The SDK defines `CPU_CORE_NUM 2`. Several firmwares run work on the second core. See [Second Core](#wiki-second-core). | [SDK] [HW] |
| FPU | **Single-precision** hardware floating point, enabled with `-mfprev1`. Doubles are done in software (slow). M-VAVE's V13 links software helpers for doubles only, none for single floats ([Performance](#wiki-performance)). | [SDK] [CODE] [RE] |
| Caches | I-cache and D-cache (SDK). The data cache has **8 ways of 4 KiB**; 1 to 7 of them can be used as plain RAM at `0x01F28000` + way × 4 KiB, as M-VAVE's V15 does with 7. On one FM-1, 2 ways ran as RAM for days; with 7, flash data reads over 16 KiB were 57× slower (Optimist, 2026-10-18 to 25; felucca-bsp `chip/fm1_cache_ram.h`, `docs/EXPERIMENTAL.md`). I-cache size and layout: see [Performance](#wiki-performance) and [Open Questions](#wiki-open-questions). | [SDK] [HW] [?] |
| Clock | **360 MHz** under M-VAVE's 015 (V15) bootloader (measured). M-VAVE's **016** (V16) bootloader hands the firmware **320 MHz** (LSB 53.3 MHz), measured with a boot probe on one FM-1 (m-bootloader [`docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md), 2026-11-14 and 21). m-bootloader: its SPEC sets 360 MHz, and the same probe read 360 MHz under 2.3; [Clocks and Power](#wiki-clocks-and-power) reports 320 MHz under 1.2. The SDK calls 320 MHz its maximum. | [HW] |
| SRAM | The SDK says **578 KB** of on-chip SRAM in total. Firmwares use the window `0x01C00000`–`0x01C80000` (512 KB). There is **no external RAM** on the FM-1. | [SDK] [CODE] |
| Accelerators | Hardware FFT/IFFT and matrix maths, AES-128/256, SHA, random numbers, CRC16 (SDK). Only CRC16 is known to be used by community firmware. | [SDK] |
| Radio | WiFi 802.11b/g/n and Bluetooth 5.0 (dual mode). On **JieLi's closed libraries** a firmware has BLE or WiFi, not both: together they don't fit in RAM. **fm1-base's own stacks** (no JieLi code) run BLE and WiFi together, since 2026-11-25: a WPA2-PSK station with ARP, DHCP, IGMP and UDP only (no TCP, no DNS), an access-point mode, and opt-in Ableton Link (GPL-3.0-only) ([fm1-base README](https://github.com/charlesvestal/fm1-base/blob/3039770/README.md), merge [c734409](https://github.com/charlesvestal/fm1-base/commit/c734409)). fm1-base's notes: the WiFi MAC has Ralink RT3070's register layout at `0x30000` (JieLi's wl30 core), the BLE baseband registers are at `0x28000` (`docs/wifi/README.md`, `docs/bt/BLE-HW-FACTS.md`). See [fm1-base as a Base](#wiki-fm1-base). | [SDK] [HW] [RE] |

#### The board

| | | Tag |
| --- | --- | --- |
| Flash | 1 MiB SPI NOR, executed in place (XIP) through the SFC. Two JEDEC IDs seen: `856014` (Puya, the earlier units) and `B36014` (**UC25HQ80**, on units sold since about autumn 2026; same size, same chip key). Chip key `0x980F` on known units. A firmware that checks the ID must accept both: DUB-1 1.4.3 accepted only `856014`, so on a UC25HQ80 nothing saved ("NOT SAVED · FLASH ERROR") and it refused installs over itself; fixed in 1.4.4 (fm1-dub#14, PR #15), `fm1_rescue` too. M-Flasher's device info shows the ID. | [HW] |
| Flash part | JEDEC manufacturer `0x85` is Puya; the hub names the **Puya P25Q80H** (8 Mbit) and says the die is **inside the SoC's package** (SiP), wired to the SFC on PD0, PD1, PD4, PD5, PD6. Other notes speak of a SOIC-8 part on the board ([Flash Storage](#wiki-flash-storage)). | [?] |
| Screen | 240×240 colour TFT, ST7789-class, RGB565, on SPI1. Backlight on PA2 (active low). See [Display](#wiki-display). | [HW] |
| Keys | 27 note keys (F3 to G5) and 14 buttons in one diode matrix behind two 74HC595 shift registers. | [HW] |
| Encoders | 7 quadrature encoders in the same matrix. | [HW] |
| Pots | MASTER on the ADC (PB6). The battery's divider on PB1. | [HW] |
| LEDs | Key and button LEDs, multiplexed with the matrix columns. | [HW] |
| Audio | Stereo out through the chip's ALNK0 (I2S) block: PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 data (felucca-bsp and M-VAVE's FM1 Open). About **44,117.6 Hz**, from the 24 MHz crystal. Whether the converter is inside the chip or a separate codec is disputed: see [Audio Output](#wiki-audio-output). | [CODE] [?] |
| Headphone jack | A switch on PB5: low with headphones in. | [HW] |
| MIDI | USB-MIDI device (USB 1.1 full speed); TRS MIDI in on UART1 (PH8). | [CODE] |
| USB | One USB port: device mode normally (stock firmware enumerates as `4C4A:C755`); the chip's mask-ROM download mode for recovery. USB host is possible with external power. | [HW] |
| Power | Battery with a charger; the core and SRAM supply (SYSVDD) and VDC14 set by firmware. See [Clocks and Power](#wiki-clocks-and-power). | [HW] |
| Debug | **No debug header** on the board. Recovery is over USB only. | [HW] |
| Card slot | None. A mod ([m-card](https://github.com/jvitkauskas/m-card)) puts a microSD card on the screen's SPI1: see [Pinout](#wiki-pinout). | [HW] [CODE] |

Pin details: [Pinout](#wiki-pinout). Addresses: [Memory Map](#wiki-memory-map).

#### The SMK-37

The SMK-37 Pro / Elite uses the same chip family with more keys, pads, faders and a different panel wiring.
See [SMK-37](#wiki-smk-37).

#### What runs on it from the factory

M-VAVE's stock firmware is a DX7-compatible six-operator FM synth. **V16** came out on 2026-10-21 (eight parts,
20-note polyphony, 64-step patterns, per awesome-fm-1 and the hub); before it, **V15**. M-VAVE replaces the file at
its download address with each release, so that address now gives V16. Most custom-firmware installers and
recovery tools were written against V15 ([Recovery](#wiki-recovery)). **[CODE]** Reverse
engineering of V13 found an msfa/Dexed-derived engine, a FreeRTOS-derived SMP kernel, JieLi's UI, USB, BLE and
storage stacks ([FM-1-RE architecture](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md); its code
addresses need `0x120` added, see [Memory Map](#wiki-memory-map)). Its notes find the
stock synth on the same ALNK0 output as the open firmwares ([Audio Output](#wiki-audio-output)).
None of that is needed by a custom firmware: the open firmwares replace the whole application.

#### Sources

- JieLi AC79 SDK: `README.md` (chip summary), `include_lib/driver/cpu/wl82/asm/cpu.h` (`CPU_CORE_NUM`).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp): `chip/fm1_clock.h`, `chip/fm1_sys.h`, `boards/fm1/`.
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §2, §8.
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13): `docs/architecture.md`, `docs/01-firmware-analysis.md`.
- Felucca-derived HAL headers (`hal/fm1_input.h`, `fm1_lcd_hw.h`, `fm1_adc.h`, `fm1_audio.h`, `fm1_uart.h`;
  GPL-3.0-only, © Leo Kuroshita), as in DUB-1 and other Felucca forks. Since Felucca 1.7.0 they are felucca-bsp's
  `boards/fm1/` and `chip/` files (MPL-2.0); felucca-bsp `chip/fm1_cache_ram.h`, `boards/fm1/fm1_jack.h`,
  `boards/fm1/fm1_audio.h` and `docs/EXPERIMENTAL.md` at `fdd709f`.
- [m-bootloader `docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md) (the clock each bootloader hands over).
- [fm1-base](https://github.com/charlesvestal/fm1-base) at `3039770`: `README.md`, `docs/wifi/README.md`, `docs/bt/BLE-HW-FACTS.md` (MPL-2.0).
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) `app/board/fm1_audio.h` at `4c7496d`.
- `fm1_rescue.py` in Felucca-family trees (flash ID and chip key checks).
- [fm1-dub#14](https://github.com/sbegueria/fm1-dub/issues/14), [#15](https://github.com/sbegueria/fm1-dub/pull/15): the UC25HQ80 (`B36014`) on new units, M-Flasher's device info from two owners (2026-11).
- [FM-1 resource hub REVERSE_ENGINEERING.md](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) §1.1, §1.2
  (part marking, package, flash part, from board photos and JieLi's AC7911B datasheet; no licence declared, so
  summarised here, not copied).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) firmware skill §10 (USB ID `4C4A:C755` seen on a stock unit,
  2026-10-22).
- [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) "Official" (V16, October 2026).

<sub>Source page: [Hardware-Overview.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Hardware-Overview.md)</sub>

---

<a id="wiki-memory-map"></a>

### Memory Map

Addresses as the CPU sees them. See [Flash Storage](#wiki-flash-storage) for the flash's own layout.

#### CPU address space

| Range | What | Tag |
| --- | --- | --- |
| `0x00010000`… | Low-speed peripherals (clock, power, timers, UART, SPI, ADC, P33 bridge…) | [SDK] [CODE] |
| `0x00028000`–`0x00028054` | BLE baseband registers. The per-link registers are a block in SRAM that the engine reaches by DMA. | [RE] [CODE] |
| `0x00030000`–`0x00031FFF` | WiFi MAC and BBP window: JieLi's wl30 core, with the register layout of Ralink's RT3070 | [RE] [CODE] |
| `0x00040000`… | High-speed peripherals, including the SFC (flash controller) at `0x40200` and XIP decryption at `0x40300` | [SDK] [CODE] |
| `0x00050000`… | GPIO (`0x50000 + 0x40 × port`, A=0 … H=7) and pin mux (`0x51000`…) | [SDK] [CODE] |
| `0x01C00000`–`0x01C7FFFF` | Internal SRAM used by firmware (512 KB). Code can run from it. | [CODE] [HW] |
| `0x01C02000` | Where the mask ROM loads and starts the bootloader | [RE] |
| `0x01C0A800` | Where the staged update loader is decompressed and started | [RE] [CODE] |
| `0x01C30000`… | Where m-bootloader's RAM apps are linked and run (up to below `0x01C7FD80`) | [CODE] |
| `0x01C7FD50`–`0x01C7FFFF` | Reserved: boot info from the bootloader, the boot/update mailbox, the interrupt vector table at `0x01C7FE00` | [CODE] |
| `0x01EEE000`… | CPU control block ("corex2"): cache control (`0x01EEE008`), debug/guard limits, performance counters | [SDK] |
| `0x01EEF000`… | Interrupt controller (`ICFG`, pending), exception and trace registers | [CODE] |
| `0x01F00000`… | Cache internal arrays (the bootloader clears some ranges here to invalidate) | [RE] |
| `0x01F28000`… | The data cache's 8 ways of 4 KiB, one after another. 1 to 7 of them can be made plain RAM ([Performance](#wiki-performance)). | [HW] |
| `0x02000000`… | Flash XIP window, decrypted and cached. Flash offset `off` (≥ `0x4000`) reads at `0x02000000 + off − 0x4000`. | [CODE] |
| `0x02000120` | Entry point of every known application image | [CODE] [RE] |
| `0x04000000` | External RAM window. **Absent on the FM-1** (but see the SDRAM question in [Open Questions](#wiki-open-questions)). | [SDK] [RE] |
| `0xFFC00000`–`0xFFCFFFFF` | The chip's ROM. Dinghy's build refuses any call to, or constant loaded from, this range: a constant that happens to fall in it (`-32767 << 7` = `0xFFC00080`) trips the check too. | [CODE] |

**ROM services.** **[RE]** M-VAVE's V13 calls the ROM at fixed addresses: `0xFFC00404` flash read, `0xFFC00476`
flash write, `0xFFC05C4C` delay, `0xFFC00EEA` / `0xFFC00F2E` P33 read / write (FM-1-RE
[`io/09-storage.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/09-storage.md) §1,
[`io/07-input.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/07-input.md) §1,
[`io/01-boot.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/01-boot.md) §5, marked high).

##### The stock app runs at `0x02000120`

**[RE]** Felucca-family code maps flash `0x4120` (where `app.bin` starts) to `0x02000120`, and working firmware
proves it for open firmwares. FM-1-RE reads M-VAVE's V13 `app.bin` as if its first byte were at `0x02000000`
(`docs/architecture.md` §2: `flash_offset − 0x4120 + 0x02000000`, vectors at `0x020000A0`). This wiki's reading of
FM-1-RE's own data (2026-11-26) is that **the stock app is linked at `0x02000120` too**, and FM-1-RE's app addresses
are 0x120 low:

- The stock package's metadata, as FM-1-RE unpacked it, gives `entry-point: 33554720`, which is `0x02000120`
  (`firmware-images/v13/raw_fw/FM-1.fwsc_unpack/jlfw.yaml`). `docs/01-firmware-analysis.md` converts it as `0x020000A0`.
- The start-up code jumps to the literal `0x02001C24`, but FM-1-RE finds that function starting at its `0x02001B04`,
  0x120 lower. The entry handed to core 1, `0x020001B8`, is FM-1-RE's core-1 vector `0x02000098` + 0x120
  (`io/01-boot.md` §4, §5.2 "Anomaly note").
- Tables sit 0x120 below the addresses the code loads for them (`io/04-synth-engine.md` §1 "Reading note";
  `io/05-midi.md` §3.3).
- The start-up code copies `.data`, `0x9E7C` bytes, from `0x02084820`, then 32 bytes from `0x0208E69C`
  (`io/01-boot.md` §2, §2.1). `app.bin` is `0x8E59C` bytes. Placed at `0x02000000`, the copies would run 0x100 bytes past
  the end of the file; placed at `0x02000120`, they end exactly at its last byte (this wiki's arithmetic).
- fm1-to-smk37 says independently that stock `app.bin` runs at `0x02000120`, checked with tables of string pointers
  ([`docs/05-reverse-engineering.md`](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/05-reverse-engineering.md)
  §3, stock 016). felucca-bsp's package builder writes `0x02000120` into the `app_area_head` entry (`tools/fm1pkg.py`).

FM-1-RE calls the offsets "anomalies" or a "shard artifact" and does not conclude; its `io/01-boot.md` header says
the plain mapping was verified. Both readings are shown here. **When you use an FM-1-RE address of code or data in
`app.bin`, add `0x120`** to get the address the CPU uses. Its RAM, register and ROM addresses are not affected, nor
an address it computed from a literal in the code (that one is already the CPU's).

#### One firmware's RAM layout (example)

This is the layout of Felucca's linker script as used in DUB-1 (GPL-3.0-only, © Leo Kuroshita). Other firmwares
divide RAM differently; the reserved top is the same for all.

```ld
MEMORY
{
    XIP    (rx)  : ORIGIN = 0x02000120, LENGTH = 0x8DFBC   /* the app slot: 581,564 bytes */
    RAMTEXT (rwx): ORIGIN = 0x01C00000, LENGTH = 0x6000    /* code that runs while the flash is busy */
    RAM    (rwx) : ORIGIN = 0x01C08000, LENGTH = 96K       /* .data, .bss */
    POOL   (rw)  : ORIGIN = 0x01C20000, LENGTH = 0x54000   /* big buffers: delay lines, canvases */
    NOINIT (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50    /* survives a reset: crash record, boot counters */
}
```

Points to know:
- **The app slot is `0x8DFBC` bytes** (581,564) in the stock layout. The package builder refuses a bigger image.
  fm1-base can move the app area's end with `app_end` (up to `0xE0000`; `0xCE000` gives an `app.bin` of
  823,228 bytes), and its update loader writes the bigger area ([Flash Storage](#wiki-flash-storage)). **[CODE]**
- **Any SRAM can hold code.** The "(rw)" on the pool is only a linker label. M-VAVE's own open firmware marks its
  render functions to run from SRAM. See [Performance](#wiki-performance). **[CODE] [HW]**
- **Stacks** sit high in RAM with guard bands under them; Felucca's hardware guards fault on a write into a band.
  See [Debugging](#wiki-debugging). **[CODE]**
- **Leave `0x01C7FD50` and up alone** until your vectors are set up. The bootloader passes boot info there, and
  the update path writes its record at `0x01C7FD88` (112 bytes). Writing `usb_update_mode\0` at `0x01C7FD80`
  and resetting enters the mask ROM's download mode. **[CODE] [HW]**
- Dinghy's layout differs again: a 360 KB pool from `0x01C1A000`, stacks in `0x01C74000`–`0x01C7C000` with
  256-byte guard bands (mvave-fm1 development skill §3). **[CODE]**
- `NOINIT` survives a reset **and** an entry into download mode: MvaveFM1Unbricker reads 512 bytes at
  `0x01C7C000` through the ROM's loader to recover Melodee's crash record. **[CODE]**
- fm1-base's figures for its template: 96 KB of RAM for `.data`/`.bss` and a 336 KB pool (128 KB and 304 KB in a
  WiFi build). With `ram_layout = "packed"` the RAM code, `.data`/`.bss` and the pool share **one budget of 464 KB**
  instead, 8 KB kept spare. `PLAT_SPARE` puts a buffer in NOINIT's room past the records that must survive a reset
  (about 13.8 KB of its 15.7 KB), zeroed at boot (fm1-base README "What each costs", `include/plat.h`, at
  [3039770](https://github.com/charlesvestal/fm1-base/tree/3039770)). **[CODE]**
- **The radio's frame DMA does not reach above `0x01C20000`.** fm1-base's own WiFi stack keeps its frame buffers
  below that address, and its build checks it (README). **[CODE]**
- Felucca itself has since changed its layout: at [ac8cc0e](https://github.com/hugelton/Felucca/tree/ac8cc0e)
  (2026-11-24) `firmware/app.ld` has 72 KB of RAM and a pool of `0x5A000` from `0x01C1A000`. **[CODE]**
- M-VAVE's V13, for comparison: `.data` (`0x9E7C` bytes) at `0x01C00000`, `.bss` after it up to `0x01C211FB`, core 0's
  stacks topped at `0x01C14BB4` and `0x01C15BB4`, core 1's at `0x01C15EB4` and `0x01C16EB4`, and the same vector table
  at `0x01C7FE00` (FM-1-RE [`io/01-boot.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/01-boot.md) §1,
  marked high). **[RE]**

#### Calling between flash and RAM

**[CODE]** A call from XIP code (`0x02…`) to RAM code (`0x01C…`) is out of the CPU's direct call range (23 bits).
Felucca calls RAM code through a pointer the compiler can't fold back:

```c
/* from felucca-bsp chip/fm1_flash.h (MPL-2.0, © Leo Kuroshita); Felucca's own copy was hal/fm1_flash.h before 1.7.0 */
static inline void *fl_far(void *p) { void *volatile q = p; return q; }
#define FL_FAR(fn) ((__typeof__(&fn))fl_far((void *)&fn))
```

Code that runs while the flash is switched off (erasing, programming) must touch only registers, the stack and
RAM: no constants in flash, no library calls, no helpers in flash. Felucca's build checks that its `.ram_text`
section contains no `call` instruction.

#### Sources

- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §2.1, §2.2, §4.2, §6, §11.8 (RAM apps).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13; last commit 2026-09-08):
  [`docs/architecture.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) §2,
  [`docs/01-firmware-analysis.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/01-firmware-analysis.md),
  [`docs/io/01-boot.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/01-boot.md) §1, §2, §4, §5,
  [`docs/io/04-synth-engine.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/04-synth-engine.md) §1,
  [`docs/io/05-midi.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/05-midi.md) §3.3,
  [`docs/io/07-input.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/07-input.md) §1,
  [`docs/io/09-storage.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/09-storage.md) §1,
  [`firmware-images/v13/raw_fw/FM-1.fwsc_unpack/jlfw.yaml`](https://github.com/AL-255/FM-1-RE/blob/main/firmware-images/v13/raw_fw/FM-1.fwsc_unpack/jlfw.yaml).
- [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) `docs/05-reverse-engineering.md` §3 (CC BY-NC 4.0; cited, not copied).
- Felucca's `firmware/app.ld` (GPL-3.0-only). [felucca-bsp](https://github.com/hugelton/felucca-bsp) `chip/fm1_xip.h`,
  `chip/fm1_flash.h`, `chip/fm1_sys.h`, `docs/EXPERIMENTAL.md` (MPL-2.0); Felucca has used them as its
  `firmware/bsp` submodule since 1.7.0, and its `hal/` copies are gone.
- [fm1-base README](https://github.com/charlesvestal/fm1-base), "What each costs", "A bigger app slot";
  `docs/bt/BLE-HW-FACTS.md` §1 and `docs/wifi/README.md` (radio registers).
- [Dinghy](https://github.com/zvenson/dinghy) `docs/RULES.md`, `tools/build.py` (GPL-3.0); [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) development skill §3.
- [MvaveFM1Unbricker README](https://github.com/Quixotic7/MvaveFM1Unbricker) (`retained-ram.bin`).

<sub>Source page: [Memory-Map.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Memory-Map.md)</sub>

---

<a id="wiki-clocks-and-power"></a>

### Clocks and Power

#### The CPU clock depends on the bootloader

**The FM-1 runs at whatever clock the bootloader left, unless your firmware sets it.** This is the most
important fact on this page.

| Started by | System clock | Bus clocks (HSB / LSB) | Tag |
| --- | --- | --- | --- |
| M-VAVE's stock bootloader, **015** boot area (V15) | **360 MHz** (PLL1 540 MHz × 2/3) | 180 / 60 MHz | [HW] |
| M-VAVE's stock bootloader, **016** boot area (V16) | **320 MHz** (the 480 MHz main PLL; PLL1 left off) | 160 / 53.3 MHz | [HW] |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader) 1.2 | **320 MHz**, PLL1 off (felucca-bsp's reading) | 160 / 53 MHz | [HW], disputed below |
| m-bootloader 2.3 | **360 MHz** (as 015) | 180 / 60 MHz | [HW] |
| JieLi SDK tables | "up to 320 MHz" (SDK's stated maximum) | | [SDK] |

The 015, 016 and m-bootloader 2.3 rows come from a boot probe: a program installed as the application, which
records the clock registers it finds at entry. It ran on one FM-1 (flash `0x856014`) on 2026-11-14 and
2026-11-21 (m-bootloader [`docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md),
[121cfbe](https://github.com/jvitkauskas/m-bootloader/commit/121cfbe)). Under 016 the flash controller's
chip-select-high field is 8, not 9, to suit HSB 160 MHz. The 016 bootloader is the file of JieLi's AC79 SDK 1.2.13;
015's is SDK 1.1.9 (same source).

Under a 320 MHz start, "every firmware was 11 % slower", and every divider set for a 60 MHz peripheral clock
(the LCD's SPI, the UARTs) ran slow too (felucca-bsp `chip/fm1_clock.h`, measured with fm1-x0x's debug build,
2026-10-23). A firmware tuned near its CPU limit will drop out under such a bootloader and its author may never
know why.

**A disagreement on m-bootloader 1.2.** felucca-bsp read 320 MHz with PLL1 off "under m-bootloader 1.2"
(2026-10-23). m-bootloader's own sources say every version sets 360 MHz: its SPEC §3.2 ("the bootloader always
establishes the 360 MHz configuration"), the 1.3 release notes (2026-11-04: "still runs at 360 MHz as before"), and
1.2's source, which starts PLL1 (`src/platform.c` `hal_clock_a` at tag v1.2). The registers felucca-bsp read are the
ones the 016 bootloader leaves. Why the two readings differ is not known **[?]**. Either way, current
m-bootloader (2.3 measured, 3.0 by its SPEC) hands the application 360 MHz.

**What to do:** at start-up, before the audio and the timers, check the clock and put it back to the stock
360 MHz if it differs. felucca-bsp's `chip/fm1_clock.h` (MPL-2.0) does this with m-bootloader's own sequence,
from RAM, with interrupts off. fm1-base calls it at every start ("whichever bootloader started us").

##### V16's boot area starts the app at 320 MHz

**[HW]** M-UPGRADE writes the 016 boot area when it installs V16 (m-bootloader
[1.3 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v1.3), 2026-11-04; the
[3.0 notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0) list "M-VAVE's own update from V15 to
V16 through M-UPGRADE, which put the stock bootloader back" as tested). Its `isd_config.ini` says
`SYS_CLK = 320,000,000`, and the boot probe above saw that bootloader hand the app 320 MHz.

So a unit that has had V16 installed starts every later firmware at 320 MHz, unless that firmware resets the clock
or an install puts another boot area back. Community update loaders write only the app area, so they leave the 016
boot area in place (fm1-base [#14](https://github.com/charlesvestal/fm1-base/issues/14): "the loader writes only
0x4000..0x92FFF"). **Not known:** the clock V16's own firmware sets for itself. Neither probe sees it.
(kmplngj's boot-area tool had already read the 320 MHz key, `docs/boot-area-survey.md`, 2026-10.)

**[RE]** M-VAVE's FM1 Open kit ships the same choice: its `sdk/tools/pack/boot-config.bin` (at
[4c7496d](https://github.com/m-vave/fm1_open/tree/4c7496d)) says `SYS_CLK` 320 MHz, `VDDIO` 4, `DVDD` 11,
`DCDC14` 3, as V16's does. SMK37 Open's says 360 MHz, `DVDD` 15, `DCDC14` 7. Both kits carry byte-identical
`uboot.boot` and `ota.bin`. Whether an FM1 Open install writes this boot area on a unit has not been checked.

##### The registers

**[HW]** Read off FM-1s under M-VAVE's 015 bootloader (felucca-bsp `chip/fm1_clock.h`; the same three words were read
independently on another unit by DUB-1's Setup page in October 2026, and by m-bootloader's boot probe in November 2026):

| Register | Address | Stock value | Meaning |
| --- | --- | --- | --- |
| System clock source | `0x10014` [7:0] | `6` | 6 = PLL1 × 2/3 (the 016 bootloader leaves `2`: the 480 MHz main PLL, 320 MHz) |
| PLL1 control 0 | `0x119A8` | `0x0940022B` | enable/run, reference divider (`0` under 016) |
| PLL1 control 1 | `0x119AC` | `0x0750310C` | multiplier: 24 MHz / 12 × 270 = 540 MHz (`0` under 016) |
| Main PLL | `0x119A0` / `0x119A4` | `0x45400203` / `0x3F503026` | the same under 015, 016 and m-bootloader 2.3 |
| HSB / LSB dividers | `0x10008` | `0x00010200` | HSB /2 = 180 MHz, LSB /3 = 60 MHz |
| Clock mux | `0x1000C` | `0x1C1` | bit 8: the system clock from the PLL mux |

##### Measuring the clock

- **[HW]** A one-instruction loop runs 51.43 times per µs at 360 MHz and 45.71 at 320 MHz (felucca-bsp).
  Timing a fixed loop against TIMER4 (24 MHz, from the crystal) gives the clock without trusting any register.
- **[HW]** The core's cycle counter (`C0_TL_CKCNT`, `0x01EEE218`) counts **only when bits 0–2 of `DBG_CON`
  (`0x01EEE344`) are set**. They are 0 at boot, which is why it did not move on DUB-1's unit (October 2026).
  `DBG_CON` is written behind the debug unlock (`DBG_WR_EN`). Measured on one FM-1 (stock bootloader, V15 board):
  360,031 counts per ms with the bits set, 0 before and after (hellsend,
  [felucca-bsp#18](https://github.com/hugelton/felucca-bsp/issues/18), 2026-10-30). The SDK's `cpu_effic_init`
  sets the same bits. felucca-bsp's `fm1_perf_stalls_enable(1)` sets them
  ([dfa1648](https://github.com/hugelton/felucca-bsp/commit/dfa1648), 2026-11-21). **Not known:** whether they are
  safe to leave on while an app runs (they may also arm fault exceptions). felucca-bsp sets them only when asked.

##### Going faster

**[CODE]** felucca-bsp's `fm1_clock_pll1(mul)` sets another PLL1 multiplier by the stock steps: PLL1 =
24 / 12 × mul MHz, the system clock 2/3 of it. `mul` 297 gives **396 MHz**, "JieLi's top, which its SDK marks not
for mass production" (the file's comment). HSB and LSB follow (198 / 66 MHz), so the LCD's SPI and the UARTs run 10%
faster. The audio PLL is not touched. A soft reset keeps the PLL, so a firmware that raises it must call
`fm1_clock_restore()` before its resets and before the update loader
([d61bfcb](https://github.com/hugelton/felucca-bsp/commit/d61bfcb), Charles Vestal, 2026-11-10).

**[HW]** fm1-base offers it as `cpu_clock = 396` in `fm1.toml`, off by default. "Tried on one FM-1: no dropouts on
a heavy synth that needed it, installs both ways clean" ([a6630fe](https://github.com/charlesvestal/fm1-base/commit/a6630fe),
2026-11-10). Two hung starts fall back to 360 MHz. The build warns on every build that uses it. One trap: with the
restore called while interrupts were on, an update or download-mode request from a 396 MHz firmware hung and the
watchdog reset the unit into the same firmware (one FM-1 with flash `0xB36014`). The fix turns interrupts off
around every restore (tokumine, [fm1-base#87](https://github.com/charlesvestal/fm1-base/pull/87), merged
2026-11-22).

felucca-bsp's README and `docs/EXPERIMENTAL.md` still call a higher clock a "concept" (at
[fdd709f](https://github.com/hugelton/felucca-bsp/tree/fdd709f), 2026-11-26). Raising the clock moves the flash
timing, SPI and UART dividers and USB's 48 MHz with it. The thread's advice still holds: use M-VAVE's settings
(360 MHz, its voltages) unless you have a reason not to, and try anything faster on several units.

**[?]** One user's Skiff unit crashed with both cores on at 360 MHz under m-bootloader. It ran fine at 360 MHz
under the stock 015 and 016 bootloaders, and fine at 320 MHz (Skiff's own setting) under m-bootloader. Another
user's units were not affected (Audio-C, [m-flasher#55](https://github.com/jvitkauskas/m-flasher/issues/55),
2026-11-14 and 15). The cause is not known: m-bootloader leaves the same core voltages as the stock bootloaders
(STOCK-V15-V16.md).

#### Time bases

| Timer | Use in Felucca-family firmware | Tag |
| --- | --- | --- |
| TIMER4 (`0x10800`) | Free-running from the 24 MHz crystal, period `0xFFFFFFFF`: the time base. Wraps every 178.9 s; use unsigned differences. Not used by the ROM or the first-stage loader. | [CODE] |
| TIMER5 (`0x10900`) | System tick: key-matrix scan, USB poll (2 kHz), ms counter. IRQ 63. 10 kHz by default. Since 2026-11-10 felucca-bsp also takes 5, 2 or 1 kHz (`FM1_INPUT_HZ`; period 6 MHz / rate), and fm1-base's `input_hz`. fm1-base estimates the scan at ~7.5% of core 0 at 10 kHz. | [CODE] |
| ALNK0 (I2S) | The audio interrupt: one per half buffer. See [Audio Output](#wiki-audio-output). | [CODE] |

TIMER4 runs from the crystal, so it keeps true time whatever the CPU clock is. That makes it the right reference
for a CPU-load meter.

#### Supply voltages

**Two sources disagree on what M-VAVE's firmware sets.** Both are shown here; see [Open Questions](#wiki-open-questions).

| Rail | Register (P33) | Steps | Bootloader leaves [HW] | V15's code sets, read statically [RE] | Read while V15 or V16 ran, by a probe [HW] |
| --- | --- | --- | --- | --- | --- |
| VDC14 ("domain") | `P3_ANA_CON6` (`0x06`) [2:0] | 1.25 V + 50 mV a step | 3 (1.40 V) | 7 (1.60 V) | 3 (1.40 V) |
| SYSVDD ("core", core and SRAM) | `P3_ANA_CON9` (`0x09`) [3:0] | 0.93 V + 30 mV a step | 11 (1.26 V) | 15 (1.38 V) | 9 (1.20 V) |
| VDDIO (I/O) | `P3_ANA_CON5` (`0x05`) | | 015: not written; 016: 4 (3.2 V) | 4 (3.2 V) | 7 (3.5 V) |

How each was taken:
- **[RE]** fc79 read V15's start-up code: its `app_core` task runs the SDK's `__hw_power_init` with
  `P33_CON_SET(6,0,3,7)` (VDC14 7) and `P33_CON_SET(9,0,4,15)` (SYSVDD 15), and VDDIOM 4. "A second independent
  pass confirmed each of them" ([fm1-x0x#21](https://github.com/charlesvestal/fm1-x0x/issues/21), 2026-10-14).
  felucca-bsp `chip/fm1_sys.h` and fm1-base set these levels from that reading. X0X 1.0.9 runs at them.
- **[HW]** m-bootloader's voltage probe is a RAM app that reads the P33 registers. It runs after the ROM's
  download mode, entered from the running firmware by a soft reset. P33 settings survive that reset, so the probe
  sees what the firmware left. One FM-1 (`0x856014`), 2026-11-21: under V15 and V16 firmware, with any bootloader,
  I/O code 7, core 9, domain 3 ([0403adc](https://github.com/jvitkauskas/m-bootloader/commit/0403adc);
  STOCK-V15-V16.md, "The voltages while firmware runs"). The same document says the chip powers up with the I/O rail
  at 3.5 V, and that 016's 3.2 V "lasts only from start-up until its firmware starts".

The two may describe different moments (static code versus registers after a reset into download mode), or one may
be wrong. Nobody has yet read the registers from inside a running V15.

**[HW]** "At the boot loader's, under load (both cores, or WiFi in fm1-radio), some units read flash and SRAM wrong"
(felucca-bsp `chip/fm1_sys.h`, from fm1-x0x#21). felucca-bsp raises
them a step every 100 µs, VDC14 first, because SYSVDD is regulated from it.

**[RE]** By fc79's reading, M-VAVE's firmware also moves the 1.3 V supply from its linear regulator onto the DC-DC,
tunes the DC-DC, sets VDDIO to 3.2 V and puts the WiFi regulator on automatic. felucca-bsp's `fm1_power_stock()`
reproduces the sequence. **[HW]** The always-on P33 domain keeps these across a reset, so a unit's state depends on
what ran last. On one FM-1, WiFi heard far less without them (felucca-bsp, 2026-10-23).

**I/O voltage and the bootloaders.** **[CODE]** m-bootloader 2.0 to 2.4 set I/O code 4 (3.2 V) on the FM-1, copying
016's `VDDIO` key ([5a2a57e](https://github.com/jvitkauskas/m-bootloader/commit/5a2a57e), 2026-11-04). The write was
removed in [551f76e](https://github.com/jvitkauskas/m-bootloader/commit/551f76e) ([PR #38](https://github.com/jvitkauskas/m-bootloader/pull/38), 2026-11-21), so 3.0 leaves the
I/O voltage as it finds it. **[?]** One user heard louder USB noise after installing the bootloader
([m-flasher#70](https://github.com/jvitkauskas/m-flasher/issues/70), 2026-11-20); no link to the voltage has been
shown.

The cost of the higher voltages is battery life (the thread's author; not measured here).

##### The P33 bridge

Power, reset, the watchdog and the analog settings live in the always-on "P33" domain, reached through a serial
bridge at `0x13E00`. Access it with interrupts off so nothing else uses the bridge at the same time. **[CODE]**

#### Battery

The battery's divider is on ADC channel 3 (PB1). **Never drive or pull PB1 low:** held low for 8 s it resets the
chip (felucca-bsp `boards/fm1/fm1_adc.h`, from `isd_config`). **[CODE]** fm1-base has `plat_battery` for charge bars.
FM-1-RE decodes the same stock setting, `RESET=PB01_08_0`: PB1, 8 s, active low
([`TODO_aug2.md`](https://github.com/AL-255/FM-1-RE/blob/main/TODO_aug2.md), "PB01 is a reset input"). **[RE]**

**How stock V13 reads it.** **[RE]** It sums ADC channel 3 over 256 ticks of its input timer and turns the average into
four levels, with cuts at raw values of about 520, 531, 550 and 591. Around each reading it drives GPIO 149
high, then low, and reads bit 1 of `0x51004`, which FM-1-RE takes for a charger or USB-present flag; those two roles are
its guess (FM-1-RE [`io/07-input.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/07-input.md) §4.2). **[?]**
What those raw values mean in volts is still open ([Open Questions](#wiki-open-questions)).

#### Sources

- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `chip/fm1_clock.h` (MPL-2.0, © Charles Vestal),
  `chip/fm1_sys.h`, `chip/fm1_perf.h`, `chip/fm1_time.h`, `chip/fm1_timer.h`, `boards/fm1/fm1_adc.h`,
  `docs/EXPERIMENTAL.md` (at fdd709f); [issue #18](https://github.com/hugelton/felucca-bsp/issues/18).
  Felucca has taken these files from felucca-bsp (its `firmware/bsp` submodule) since 1.7.0; its old `hal/` copies
  are gone.
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §3.2;
  [docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md) (121cfbe);
  [release notes](https://github.com/jvitkauskas/m-bootloader/releases).
- [fm1-base](https://github.com/charlesvestal/fm1-base) `tools/build.py` (`cpu_clock`, `input_hz`), `docs/SECOND-CORE.md`;
  [PR #87](https://github.com/charlesvestal/fm1-base/pull/87); [issue #14](https://github.com/charlesvestal/fm1-base/issues/14).
- [FM1 Open](https://github.com/m-vave/fm1_open) and [SMK37 Open](https://github.com/m-vave/smk37_open) `sdk/tools/pack/boot-config.bin`.
- JieLi AC79 SDK `README.md`.
- [fm1-x0x#21](https://github.com/charlesvestal/fm1-x0x/issues/21) (voltages; fc79's reading of V15).
- [m-flasher#55](https://github.com/jvitkauskas/m-flasher/issues/55), [#70](https://github.com/jvitkauskas/m-flasher/issues/70).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13) `docs/io/07-input.md` §4.2, `TODO_aug2.md`.
- [kmplngj/Felucca `docs/boot-area-survey.md`](https://github.com/kmplngj/Felucca/blob/main/docs/boot-area-survey.md) (GPL-3.0-only).

<sub>Source page: [Clocks-and-Power.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Clocks-and-Power.md)</sub>

---

<a id="wiki-pinout"></a>

### Pinout

What each pin of the AC791N does on the FM-1, from working drivers. "Port" registers are at
`0x50000 + 0x40 × port` (A=0, B=1, C=2, H=7) with `OUT +0`, `IN +4`, `DIR +8` (1 = input), `DIE +0xC` (digital
input enable), `PU +0x10`, `PD +0x14`, `HD0 +0x18`, `HD +0x1C`. **[SDK] [CODE]**

SMK-37 wiring differs: see [SMK-37](#wiki-smk-37).

| Pin | Function | Notes | Tag |
| --- | --- | --- | --- |
| PA0 | Matrix row (encoders) | pull-up, low = closed | [CODE] |
| PA1 | 74HC595 latch (RCLK) | | [CODE] [HW] |
| PA2 | LCD backlight, active low | **also the key matrix 74HC595's /OE** (below) | [HW] [CODE] |
| PA3 | 74HC595 clock (SRCLK) | | [CODE] [HW] |
| PA4 | 74HC595 data (SER) | | [CODE] [HW] |
| PA5–PA8 | Matrix rows | pull-ups; low = closed | [CODE] [HW] |
| PA9, PA10 | LED lines | light the LED in the selected column | [CODE] [HW] |
| PB1 | ADC ch 3: battery divider | never drive low (resets the chip after 8 s) | [CODE] |
| PB5 | Headphone jack switch, input | low with headphones in, high with nothing plugged; bounces ~150 ms on a plug (below) | [HW] |
| PB6 | ADC ch 4: MASTER pot | | [CODE] |
| PB7 | Matrix row (encoder 6) | | [CODE] |
| PC0, PC1, PC2 | I2S MCLK, BCLK, LRCK (ALNK0) | felucca-bsp and M-VAVE's FM1 Open agree | [CODE] |
| PC3 | ALNK0 clock / RX | FM1 Open only: "RX supplies the interrupt clock"; no analogue input connected | [CODE] |
| PC6 | I2S data out | felucca-bsp: "not a codec reset or mute pin"; FM1 Open: "DAC" ([Audio Output](#wiki-audio-output)) | [CODE] |
| PC7 | LCD CS, active low | SPI1; also the microSD mod's CS, inverted (below) | [CODE] [HW] |
| PC8 | LCD D/C (0 command, 1 data) | the microSD mod's data in (card DO) during a card session | [CODE] [HW] |
| PC9 | LCD SPI clock | | [CODE] [HW] |
| PC10 | LCD SPI data out | | [CODE] [HW] |
| PH6, PH9 | LED lines | | [CODE] [HW] |
| PH8 | TRS MIDI in → UART1 RX | 31250 baud, through input channel 1 | [CODE] |
| USB D+/D− | USB0 full-speed device | also the USB_KEY recovery signal ([Recovery](#wiki-recovery)) | [HW] |

#### The package pins, from the resource hub

The [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) (§1.2) maps
every pin of the 48-pin package, from Felucca-family drivers, board photos, JieLi's AC7911B datasheet and
reference schematics. Where it goes beyond the drivers, it is **[?]** here until someone checks it on a board:

| Pin(s) | The hub says | Tag |
| --- | --- | --- |
| PC0, PC1, PC2, PC6 | I2S MCLK, BCLK, LRCK, and the codec's power/reset line (active high), to an external codec. **The PC6 part disagrees** with felucca-bsp and FM1 Open, which both make PC6 the data line (table above). | [?] |
| DACL (pin 13) | the chip's own DAC, left channel, as an auxiliary line next to the codec | [?] |
| PD0, PD1, PD4, PD5, PD6 | the internal flash: CS, DI, CLK, DO, and a flash power gate | [?] |
| PH8 / PH7 | share one package pin; PH7 is UART1 TX on the die, but the TRS jack's input circuit only passes MIDI in | [?] |
| 74HC595 outputs | 16 outputs, 11 used as columns: **5 spare** outputs on the second register | [CODE] [?] |
| All 48 pins | in use: no free GPIO pad to solder to | [?] |

The hub also suggests ways to get a MIDI *out* (routing UART1 TX to the USB D+ pin when no computer is attached,
or to a freed pin through the output crossbar). **[?]** Since 2026-11-18 the hub's `HARDWARE_MODS.md` lists a
"Hardware DIN MIDI Out Mod (by ehn96)": a 3.3 V DIN-5 MIDI out, "verified with Dinghy v0.3.0 (which outputs hardware
MIDI out on pin 39, recommends 74LVC1G07 buffer)". The linked repository (`ehn96/dinghy`) returned 404 on
2026-11-26, and Dinghy's own source (0.6.1) has no MIDI out on a pin. Unchecked here. **[?]**

#### The key matrix and PA2

**[HW]** "PA2 MUST be driven low while the FM-1 matrix is scanned." On the FM-1, PA2 (the backlight enable) also
enables the key matrix: with PA2 high or left as an input, no key reads closed. The ROM leaves PA2 undriven, so a
key check at start-up sees nothing until PA2 is driven low (m-bootloader SPEC §8.2). A bootloader menu or a
"hold a key at power-on" feature must drive PA2 low first; this also turns the backlight on.

**[CODE]** The reason, per a comment in Felucca's `firmware/src/lcd.c`: "PA2 is also the key matrix 595's /OE, so
with it high no button, key or knob reads". **[HW]** Dinghy 0.3 and 0.4 check OCT− for their USB rescue before
anything drives PA2, so on some units the rescue never opens: 0 closed reads of any key in 82 scan frames, and the
rescue opened once `fm1_lcd_hw_init()` ran before the check (sgarrettnelson, 2026-10-17; KevosG, 2026-11-06, on a
second unit; [zvenson/dinghy PR #4](https://github.com/zvenson/dinghy/pull/4), still open on 2026-11-26, and Dinghy
0.6.1's `fm1_cstart()` still checks first).

#### Matrix layout

**[CODE]** 11 columns selected through the shift registers (a column's bit low = selected; idle word `FFFF`),
6 rows read on PA0, PA5, PA6, PA7, PA8 and PB7. Felucca's key map (then `hal/fm1_input.h`, GPL-3.0-only; the same
table is now in felucca-bsp's `boards/fm1/fm1_input.h`, MPL-2.0):

```c
/* key id at (physical column, packed row bit), -1 = none;
 * ids 0..13 buttons, 14..40 note keys (note 0 = F3 .. 26 = G5) */
static const int8_t FM1_KEYMAP[6][11] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},          /* PA0: encoders */
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},          /* PA5 */
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},          /* PA6 */
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},          /* PA7 */
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},          /* PA8 */
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},          /* PB7: encoder 6 */
};
```

Button 0 is OCT−, button 1 is OCT+. The other button ids map to the panel's labelled buttons in each firmware's
own table. For the bootloader keys, m-bootloader reads OCT− on PA8 with column word `F7FE`, OCT+ on PA8 with
`EFFD`, PLAY on PA6 with `FBFF`, REC on PA6 with `FF7F` **[HW]**.

Allow ~10 µs after selecting a column before reading the rows. **[CODE] [HW]**

#### The headphone jack

**[HW]** The headphone jack's switch is on **PB5**, an input as the boot leaves it: **low with headphones in**, high
with nothing plugged. It bounces for ~150 ms on a plug. Read on one FM-1 with a probe of the input registers
(Henri David, 2026-10-29). felucca-bsp's `boards/fm1/fm1_jack.h` reads it and never writes the pin; its commit says
the header itself "has not run in a firmware on a device"
([7bcea16](https://github.com/hugelton/felucca-bsp/commit/7bcea16)). fm1-base offers it as `plat_headphones()` with
`headphones = true` in `fm1.toml`. **[CODE]**

#### A microSD card on the screen's bus (a mod)

The FM-1 has no card slot. A mod puts a microSD card, in SPI mode, on the LCD's SPI1, tapping four of the panel's
lines. The [m-card](https://github.com/jvitkauskas/m-card) board does this. **[CODE] [HW]**

| Card pin | FM-1 pin | Notes |
| --- | --- | --- |
| CLK | PC9 (SPI1 clock) | through 470 Ω on m-card |
| DI | PC10 (SPI1 data out) | through 470 Ω, 47 kΩ pull-up |
| DO | PC8, the panel's D/C | through 220 Ω, 47 kΩ pull-up; SPI1's data input while a card session is open |
| CS | **NOT PC7**, an inverter on the panel's CS | the card is selected while the panel's CS is high, the panel while it's low |

There is no card-detect line: a firmware finds a card by asking it. A session first sends the panel a NOP, so
whatever is clocked while the card is deselected is ignored by the panel (m-bootloader SPEC §11.5; felucca-bsp
`boards/fm1/fm1_sd_hw.h`, [db8bbc3](https://github.com/hugelton/felucca-bsp/commit/db8bbc3), Julius Vitkauskas,
2026-11-15). On one FM-1 with an earlier SD board, driving PC9 hard during card sessions raised the fastest clock
that read correctly from 8.57 to 10 MHz; not measured on m-card
([c76eb34](https://github.com/hugelton/felucca-bsp/commit/c76eb34)). **[HW]**

**[HW]** The LCD's 10-pin flat-cable connector **J12**, as probed with a meter (Julius, 2026-10-27; Optimist
`docs/SD-CARD-DESIGN.md`):

| J12 pin | Net | Chip pin |
| --- | --- | --- |
| 1, 10 | GND | |
| 2 | PC8, LCD D/C | 31 |
| 3 | PC7, LCD CS | 32 |
| 4 | PC9, clock | 30 |
| 5 | PC10, data out | 29 |
| 7 | 3.3 V (a working card prototype ran from it, 2026-10-28) | |
| 6, 8, 9 | not probed | |

Pin 1 is the leg next to the board's dot. On the SMK-37 the card's pins differ: see m-bootloader SPEC §11.5.

#### Sources

- Felucca's HAL (`hal/fm1_gpio.h`, `fm1_input.h`, `fm1_lcd_hw.h`, `fm1_adc.h`, `fm1_audio.h`, `fm1_uart.h`;
  GPL-3.0-only, © Leo Kuroshita), as in DUB-1. Since Felucca 1.7.0 (2026-10-28) these live in the
  [felucca-bsp](https://github.com/hugelton/felucca-bsp) submodule (MPL-2.0): `chip/fm1_gpio.h`, `chip/fm1_uart.h`,
  `boards/fm1/fm1_input.h`, `fm1_lcd_hw.h`, `fm1_adc.h`, `fm1_audio.h`. Felucca keeps its own `firmware/hal/fm1_uart.h`.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `fdd709f`: `boards/fm1/` (`fm1_audio.h` and
  `docs/BOARD_IO.md`, [e7a22e3](https://github.com/hugelton/felucca-bsp/commit/e7a22e3); `fm1_jack.h`,
  [7bcea16](https://github.com/hugelton/felucca-bsp/commit/7bcea16); `fm1_sd_hw.h`,
  [db8bbc3](https://github.com/hugelton/felucca-bsp/commit/db8bbc3), [c76eb34](https://github.com/hugelton/felucca-bsp/commit/c76eb34)).
- [Felucca](https://github.com/hugelton/Felucca) `firmware/src/lcd.c` at `ac8cc0e` (PA2 as /OE).
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) `app/board/fm1_audio.h` at `4c7496d`.
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §2.2, §8.2, §8.4, §11.5 (at `eb4f2c1`, 2026-11-23).
- [zvenson/dinghy PR #4](https://github.com/zvenson/dinghy/pull/4) (PA2 and the rescue key).
- [Optimist `docs/SD-CARD-DESIGN.md`](https://github.com/w0ts/optimist/blob/b32f7321/docs/SD-CARD-DESIGN.md) §3 (J12).
- [FM-1 resource hub REVERSE_ENGINEERING.md](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md)
  §1.2 (commit `d269391`, 2026-10-28; no licence declared, summarised only); `HARDWARE_MODS.md` item 7
  ([7ad4fe4](https://github.com/aroum/fm1-custom-fw/commit/7ad4fe4), 2026-11-18).

<sub>Source page: [Pinout.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Pinout.md)</sub>

---

<a id="wiki-audio-output"></a>

### Audio Output

#### The path

**[CODE]** Open firmwares in the Felucca family output audio through the chip's **ALNK0** block (I2S-style audio
link, registers at `0x12E00`), fed by **double-buffered DMA**:

- The firmware owns one buffer split into two halves. Each half holds `N` stereo frames as `int32_t` pairs
  (L, R).
- **The sample format** (felucca-bsp's driver contract, since 2026-10-25): signed **Q23**, the 24 significant bits in
  bits 23:0, sign-extended into the 32-bit word, **not** shifted left by 8. Positive full scale is `0x007FFFFF`,
  negative full scale `0xFF800000`, silence `0`. A 16-bit PCM sample becomes this format when multiplied by 256.
  The driver does not clip: clip before you store. **[CODE]** (`boards/fm1/fm1_audio.h`, `docs/BOARD_IO.md`;
  [e7a22e3](https://github.com/hugelton/felucca-bsp/commit/e7a22e3)). M-VAVE's FM1 Open SDK uses the same
  format: stereo signed Q23 (`sdk/include/fm1_block.h`, `fm1_engine_control.h`). **[CODE]**
- When the DMA finishes one half, ALNK0 raises its interrupt (`FM1_IRQ_ALNK0`). The interrupt handler fills the
  half the DMA just left, while the DMA plays the other one.
- **Felucca uses 128-frame halves: 2.9 ms** per half. That is your hard deadline per block. Felucca changed from
  256 frames (5.8 ms) to 128 in **1.0** ([727f272](https://github.com/hugelton/Felucca/commit/727f272),
  2026-10-05). Forks taken from Felucca before 1.0 still use 256 (Dinghy's `platform.c`, for example). FM1 Open
  also renders 128-frame blocks (`FM1_BLOCK_FRAMES 128`). **[CODE]**

```c
/* the shape of the ALNK0 handler in Felucca-family firmware (GPL-3.0-only) */
void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half();
        render_block(&abuf[half * HALF_WORDS]);    /* must finish inside one half: 2.9 ms at 128 frames */
        fm1_audio_ack_half();
        if (fm1_audio_free_half() != half)
            xruns++;                               /* the DMA moved on while we rendered: a dropout */
    }
}
```

The last check is cheap, but it **does not catch every dropout**. felucca-bsp's `docs/BOARD_IO.md` says pending
bits can coalesce, and the before/after compare "misses an even number of transitions; it cannot prove that no
underrun occurred". To be sure, also time each render against the frame period and track the gaps between
interrupts. **[CODE]** Show both on screen during development ([Debugging](#wiki-debugging)).

Felucca also sheds load on its own: when two halves in a row take more than **85%** of a half (the render plus the
nested TIMER5 work), it fades out one voice, then one more each half while it lasts (`SHED_TICKS` in
`firmware/src/audio.c`). **[CODE]**

##### Bring-up

**[CODE]** felucca-bsp's `fm1_audio_init()` drives four GPIOs on port C around the ALNK0 set-up, with 5 ms waits.
Since 2026-10-25 its source names them **PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 data**, and says: "PC6 is the I2S data
line, not a codec reset or mute pin" ([e7a22e3](https://github.com/hugelton/felucca-bsp/commit/e7a22e3)). Before
that, Felucca called them "codec control lines". `fm1_audio_stop()` drives the data line low.

**[CODE]** The checked start, `fm1_audio_init_checked()`, refuses to start (`FM1_AUDIO_ERR_CLOCK`) unless the audio
PLL reads as the stock set-up: `0x119A0 == 0x45400203` and `0x119A4 & 0x07FFFFFF == 0x07503026`. It never retunes
that PLL. A refused start is silence with nothing logged, so check its return value
([4d39207](https://github.com/hugelton/felucca-bsp/commit/4d39207), 2026-11-05).

Stop the DMA (`fm1_audio_stop()`) before a crash screen or before entering the ROM's download mode; otherwise the
last buffer loops as a buzz. Zero the buffer before flash erases, which run with interrupts off. **[CODE]**

#### What is on the other end: disputed

| Source | Says | Tag |
| --- | --- | --- |
| felucca-bsp `boards/fm1/fm1_audio.h` (fdd709f) | first line still "ALNK0 I2S → external codec"; the pins PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 data | [CODE] |
| M-VAVE's [FM1 Open](https://github.com/m-vave/fm1_open/blob/4c7496d/app/board/fm1_audio.h) `app/board/fm1_audio.h` (2026-10) | "ALNK0: 24-bit stereo, two DMA halves, 128 frames"; PC0 MCLK, PC1 SCLK, PC2 LRCLK, **PC3 clock/RX**, **PC6 DAC**; "RX supplies the interrupt clock; FM1 has no connected analogue input" | [CODE] |
| [FM-1-RE](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) | "internal audio DAC", the stock firmware running its audio server at **44118 Hz** with 64-sample blocks. Its later audio notes find stock V13's synth sent through the `0x12E00` block, which is ALNK0 here (below). | [RE] |
| [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) §1.2 | an **external codec** on I2S: PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 the codec's power/reset; the chip's own DAC (DACL pin) as an auxiliary line. From board photos and JieLi's reference schematics; no codec part number given. | [?] |
| The hub's `HARDWARE_MODS.md` (2026-11-18), on the TNFM mod | cutting the output filter capacitors C98, C99, C100, C102 "to disconnect the internal DAC" | [?] |

Two code sources (felucca-bsp and M-VAVE's own) now agree that **PC6 carries the audio data**, not a codec reset. The
hub's "PC6 = power/reset" disagrees with both. Whether the converter is on-chip or a separate part is still open:
no one has given a part number. See [Open Questions](#wiki-open-questions). If you know, please add a photo or a
measurement.

##### What M-VAVE's own firmware uses

**[RE]** FM-1-RE's notes on stock **V13** ([`io/03-audio-dac.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/03-audio-dac.md)
§5.2, §5.3, marked med) find the synth's output going through the DMA block at **`0x12E00`**, the block open firmwares
call ALNK0. Its interrupt is **IRQ 11**, with the handler in RAM, and the set-up configures GPIO 32, 33, 34 and 38: PC0, PC1,
PC2 and PC6. So the stock firmware and the open firmwares use the same output. The chip's DAC block with its DMA at
`0x12F00` and a hardware sample-rate converter serves FM-1-RE's "generic" path: USB and Bluetooth audio, and system
tones. FM-1-RE's own overview (the same file, top, and `architecture.md`) still draws the synth into the `0x12F00` DAC;
both are its words. FM-1-RE's code addresses need `0x120` added ([Memory Map](#wiki-memory-map)).

More from the same notes **[RE]**:
- The engine renders **64-frame blocks** of 16-bit stereo, into two 256-byte halves at `0x01C10694` and `0x01C10794`,
  then runs six effect slots. Its configuration block says 44,118 Hz and 12 voices (§5.2, high).
- The DAC's DC-offset and level trims are calibrated by sweeps and saved, 6 bytes, as VM record 110 (§6.3, med).

#### Sample rate

**[CODE]** The rate is not exactly 44,100 Hz. felucca-bsp's contract: on the stock audio PLL, one frame is **544
ticks of the 24 MHz crystal**, so the rate is 24,000,000 / 544 ≈ **44,117.647 Hz**, about +400 ppm above 44,100. The
crystal's own tolerance comes on top. Use this rate for deadline sums; use 44,100 only where a protocol asks for the
advertised rate. `docs/BOARD_IO.md` says this ratio was "corroborated by prior FM-1 DMA-event measurements against
TIMER4 and USB frame timing". M-VAVE's FM1 Open uses the same figure (`FM1_AUDIO_HARDWARE_RATE 44118U`), and
FM-1-RE reported 44,118 Hz for the stock firmware.

**[HW]** A USB measurement agrees: with the USB audio input following the crystal, macOS's clock for the FM-1 read
**44,122 Hz** (Charles Vestal, felucca-bsp [d18879b](https://github.com/hugelton/felucca-bsp/commit/d18879b),
2026-11-11, one FM-1).

Under 360 and 320 MHz: m-bootloader's measurements found the same main PLL values (`0x45400203` / `0x3F503026`)
under M-VAVE's 015 and 016 bootloaders and under m-bootloader ([`docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md),
2026-11-21). So the audio rate probably does not change with the system clock, but no one has recorded it under
each. **[?]**

#### USB audio

**[CODE]** Felucca 1.0 and fm1-base can expose the master output as a USB Audio Class 1 input (16-bit stereo,
44.1 kHz, isochronous asynchronous IN), so a computer can record the FM-1 over the cable. fm1-base also supports
the other direction (the computer plays through the FM-1). The USB packet service must run every 1 ms frame, so in
Felucca-family firmware it runs nested inside the audio render from the 10 kHz timer interrupt.

**The packets follow the crystal.** **[HW]** felucca-bsp's USB audio input sends 44 frames a millisecond and one
more every ~8.5 ms, the pattern of the 44,117.6 Hz crystal rate. Two older ways of steering the packet size by how
full the ring was caused trouble on hardware:
- runs of long or short packets: iOS's Camera filled the short runs with silence, ~5 samples of dropout about once
  a second ([5b0879b](https://github.com/hugelton/felucca-bsp/commit/5b0879b), 2026-11-06);
- with long renders, a frame too many every render (+0.39%): macOS took the FM-1's rate as **44,292 Hz**, and
  recordings that resample on the host's clock warbled. A test tone was off by 6,400 ppm; after the fix, within
  7 ppm ([d18879b](https://github.com/hugelton/felucca-bsp/commit/d18879b), 2026-11-11; in fm1-base
  [2d2aa16](https://github.com/charlesvestal/fm1-base/commit/2d2aa16)).

**[HW] [?]** Forks with their own `usb.c` may still have a ring sized for the wrong block. In Dinghy (256-frame
renders, ring band set for 128), ~1.7% of the frames sent were repeats and recordings came out ~30 cents flat. A
larger band and ring fixed it on the reporter's unit ([zvenson/dinghy#13](https://github.com/zvenson/dinghy/issues/13),
kurzhaar168, 2026-11-14, still open on 2026-11-26).

**More channels.** **[HW]** `FELUCCA_UAC_CH` (fm1-base: `usb_audio_channels`) gives a USB input of 4, 6, 8 or 10
channels of 16 bits at 44.1 kHz: the master on 1 and 2, the app's own on the rest. A 10-channel packet is 920 bytes,
under full speed's 1023. LOOM-8 recorded 10 inputs on macOS with no gaps
([91583ec](https://github.com/hugelton/felucca-bsp/commit/91583ec), 2026-11-06). At 10 channels a packet takes
~0.6 ms on the bus. Serviced at 2 kHz, it crackled and the pitch dropped in Ableton Live; it now runs at every
0.1 ms tick ([fm1-base b2bb9b7](https://github.com/charlesvestal/fm1-base/commit/b2bb9b7)).

M-VAVE's view, for FM1 Open: "Eight separate audio tracks over USB are currently not supported because the
available USB bandwidth is insufficient for that configuration" (cream100,
[m-vave/fm1_open#6](https://github.com/m-vave/fm1_open/issues/6), 2026-10-21). Their channel width is not stated.
Both statements stand: the 10-channel input above is 16-bit.

**Other options.** felucca-bsp also has, each off by default: 24-bit input, an asynchronous 24-bit output, the
input on the computer's clock, and input and output as two named functions
([PR #49](https://github.com/hugelton/felucca-bsp/pull/49), Henri David, merged 2026-11-21). On one FM-1, 60 s of
playback and 3 × 60 s of recording at 44.1 kHz ran with no underruns (Charles Vestal, same PR). The new options'
own device runs were still to be reported. **[CODE]**

**Stock firmware** has only the other direction. **[RE]** Its "FM-1 Audio" function is a UAC1 **playback** device
(computer to FM-1): 24-bit stereo at 44.1 kHz, an isochronous OUT endpoint (EP2) of 288 bytes. Read from the
descriptor bytes in V13 (FM-1-RE [`io/06-usb.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/06-usb.md)
§1, §6, marked high).

**FM1 Open** mixes USB playback (Q23, with the host's left/right gain) and Bluetooth A2DP audio (16-bit) into the
output, and sends the final mix to the USB input (`app/audio_output.c`). **[CODE]** M-VAVE tested stereo USB
playback on an FM-1 under Windows (fo#6, 2026-10-21). **[HW]**

**48 kHz.** kmplngj's Felucca fork offers the USB audio input at **44.1 or 48 kHz** (`FELUCCA_UAC_48K`, on by default;
44.1 kHz only up to 1.0.5.2), per its `BUILDING.md`. **[CODE]** The 44.1 → 48 kHz resampler in felucca-bsp's
`usb.c` (`uac_tap48`) had the 64-bit multiply pattern that fails on this CPU
([felucca-bsp#16](https://github.com/hugelton/felucca-bsp/issues/16), dsablic). The fix,
[14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd), moves each multiply out of line. It ran 30
minutes at 48 kHz on an FM-1 with no fault (dsablic, 2026-11-18). It costs 1.67× the instructions (in an emulator),
and on the device that firmware sent ~10% too few frames, which dsablic put down to its own scheduling and code
running from flash. **[HW]**

**macOS 13–15** show no USB audio device while MIDI is USB interface 1. Felucca **1.8.3** (2026-11-22) moves MIDI
after the audio streaming interface (`FELUCCA_UAC_MIDI_LAST`). Also, quit Chrome while testing: Chrome holding the
FM-1 open keeps macOS's audio service away from it. See [MIDI and USB](#wiki-midi-and-usb). **[HW]**

#### Choosing a block size

Shorter halves give lower latency and less time per block. Longer halves give more slack against an occasional
heavy block (a note-on, a parameter change), at the cost of latency. Felucca since 1.0 and FM1 Open use 128 frames
(2.9 ms); older Felucca forks use 256 (5.8 ms). Whatever you pick, measure the **worst** block, not the average:
see [Performance](#wiki-performance). If your firmware has a USB audio input, size its ring for your block (see
above).

#### Sources

- [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `fdd709f` (MPL-2.0): `boards/fm1/fm1_audio.h`,
  `docs/BOARD_IO.md` (Kerem Kilic, [e7a22e3](https://github.com/hugelton/felucca-bsp/commit/e7a22e3), 2026-10-25;
  [4d39207](https://github.com/hugelton/felucca-bsp/commit/4d39207)), `chip/usb.c` (commits
  [5b0879b](https://github.com/hugelton/felucca-bsp/commit/5b0879b),
  [d18879b](https://github.com/hugelton/felucca-bsp/commit/d18879b),
  [91583ec](https://github.com/hugelton/felucca-bsp/commit/91583ec),
  [14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd)); issue
  [#16](https://github.com/hugelton/felucca-bsp/issues/16); PR [#49](https://github.com/hugelton/felucca-bsp/pull/49).
  Since Felucca 1.7.0 these files are Felucca's `firmware/bsp` submodule; they used to be Felucca's `hal/fm1_audio.h`
  and `src/usb.c`.
- [Felucca](https://github.com/hugelton/Felucca) at `ac8cc0e` (GPL-3.0-only): `firmware/src/core.h` (`HALF_FRAMES`),
  `firmware/src/audio.c`; [727f272](https://github.com/hugelton/Felucca/commit/727f272) (1.0); the
  [1.8.3 release notes](https://github.com/hugelton/Felucca/releases/tag/v1.8.3); the main loop of its derivatives
  (`main_fm1.c` in X0X, AMB-1, DUB-1).
- [fm1-base](https://github.com/charlesvestal/fm1-base) commits [2d2aa16](https://github.com/charlesvestal/fm1-base/commit/2d2aa16),
  [b2bb9b7](https://github.com/charlesvestal/fm1-base/commit/b2bb9b7) (MPL-2.0).
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) at `4c7496d`: `app/board/fm1_audio.h`, `app/audio_output.c`,
  `sdk/include/fm1_block.h`; issue [#6](https://github.com/m-vave/fm1_open/issues/6).
- [m-bootloader `docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md) (PLL values under each bootloader).
- [zvenson/dinghy#13](https://github.com/zvenson/dinghy/issues/13).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13): `docs/architecture.md` §1, §4;
  [`docs/io/03-audio-dac.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/03-audio-dac.md) §1, §5.2, §5.3, §6.3;
  [`docs/io/06-usb.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/06-usb.md) §1, §6.
- [kmplngj/Felucca BUILDING.md](https://github.com/kmplngj/Felucca/blob/main/BUILDING.md) (build options).
- [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw) `REVERSE_ENGINEERING.md` §1.2, item 3; `HARDWARE_MODS.md`
  item 8 ([7ad4fe4](https://github.com/aroum/fm1-custom-fw/commit/7ad4fe4), 2026-11-18).

<sub>Source page: [Audio-Output.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Audio-Output.md)</sub>

---

<a id="wiki-display"></a>

### Display

| | | Tag |
| --- | --- | --- |
| Panel | 240×240, ST7789-class controller, RGB565, high byte first, origin (0,0), no row offset | [HW] |
| Bus | SPI1 (registers at `0x11D00`), write only; CLK PC9, MOSI PC10, CS PC7 (active low), D/C PC8 | [HW] |
| Backlight | PA2, active low. PA2 is also the key matrix 74HC595's /OE ([Pinout](#wiki-pinout)). | [HW] [CODE] |
| Shared bus | A microSD mod can share SPI1 with the panel ([Pinout](#wiki-pinout)). | [CODE] [HW] |
| Tearing line (TE) | **None** on the FM-1 | [CODE] |

#### Commands

The usual ST7789 set: `2A` column window and `2B` row window (two big-endian 16-bit inclusive endpoints each),
`2C` memory write, then the pixels. m-bootloader's FM-1 start-up sequence: `01` reset (wait 150 ms), `11` sleep
out (wait 120 ms), `3A 55` (16-bit pixels), `36 00`, `21` (inversion on), `13`, clear, `29` display on, backlight
on (m-bootloader SPEC §8.4). **[HW]**

##### The newer FM-1s' panel needs the full set-up

**[HW]** Newer FM-1s (the FM-1 / M-VAVE logo under the screen, most with the UC25HQ80 flash, `B36014`) show
**washed-out colours, no reds, or a blank screen** with firmwares that send the ST7789V only a reset, the pixel
format (`3A`), the scan direction (`36`) and inversion (`21`). Everything else then stays at the panel's power-on
defaults, which suit the first FM-1s' panels but not the newer ones. The fix is M-VAVE's own register values, in
M-VAVE's order, with the SPI clock kept at **12 MHz**. The first FM-1s look the same with it. Found and measured by
Jake Handy for h1 0.3.1; written up for every firmware in Dinghy's
[`docs/NEWER-FM1-SCREEN.md`](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md)
(2026-11-26; in Dinghy since 0.6.1).

| Command | Data | Meaning |
| --- | --- | --- |
| `01` | wait 150 ms | software reset |
| `28` | wait 100 ms | display off |
| `11` | wait 120 ms | sleep out |
| `B2` | `0C 0C 0C 00 33` | porch |
| `B7` | `56` | gate control |
| `BB` | `18` | VCOM |
| `C0` | `2C` | LCM control |
| `C2` | `01` | VDV/VRH enable |
| `C3` | `1F` | VRH |
| `C4` | `20` | VDV |
| `C6` | `0F` | frame rate, 60 Hz |
| `D0` | `A6 A1` | power control 1 |
| `E0`, `E1` | `D0 0D 14 0B 0B 07 3A 44 50 08 13 13 2D 32` (both) | positive and negative gamma |
| `36` | `00` | top-left origin, RGB |
| `3A` | `55` | RGB565 |
| `E7` | `00` | one data line |
| `51` | `FF` | brightness, full |
| `21` | | inversion on (IPS) |
| `13` | | normal display |
| clear, then `29` | | display on |

**[CODE]** These are the values in M-VAVE's own FM1 Open source (`app/board/lcd.inc`, `display_setup[]`), which runs
the panel at `baud` 4 (12 MHz). M-VAVE's list also sets the window (`2A`, `2B`) and sends `20` (inversion off) early,
before the final `21`; it has no `01` or `13`. fm1-base sends M-VAVE's set-up with `lcd_panel = true` in `fm1.toml`
(opt-in, [1677a14](https://github.com/charlesvestal/fm1-base/commit/1677a14), 2026-10-28).

**[RE]** M-VAVE's older **V13** does the same: SPI1 with `baud` 4, a 21-command panel set-up table, and drawing
through two 240×24 strip buffers (11,520 bytes each), with no full-screen framebuffer in RAM (FM-1-RE
[`io/08-display.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/08-display.md) §1, marked high).

#### SPI speed

**[CODE] [HW]** The SPI clock is the peripheral clock (LSB, 60 MHz at stock) divided by `baud + 1`:

| `baud` | Clock | Seen |
| --- | --- | --- |
| 4 | 12 MHz | Felucca's original, felucca-bsp's `fm1_lcd.h` default, M-VAVE's FM1 Open, m-bootloader. A 240×72 strip took 23 ms, longer than the panel's 16.7 ms refresh: visible tearing. |
| 0 | 60 MHz nominal (~44 MHz effective, measured) | Used by several firmwares (fm1-base among them). ST7789 parts are rated to about 62 MHz. **Not for the newer panels:** Dinghy's note says they need 12 MHz, "at least on the `0xB36014` units" (above). |

The LSB changes with the system clock, and every SPI speed with it **[HW]**: 60 MHz at 360 MHz; **53.3 MHz** at the
320 MHz that M-VAVE's 016 (V16) bootloader hands over, 11% slower (m-bootloader
[`docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md),
2026-11-21); 66 MHz at 396 MHz (felucca-bsp `fm1_sd_hw.h`). This page used to give 320 MHz as m-bootloader's
clock; m-bootloader's SPEC (§3.2) sets 360 MHz, and a boot probe under m-bootloader 2.3 read 360 MHz (same file).
See [Clocks and Power](#wiki-clocks-and-power).

#### Drawing without tearing (as far as anyone got)

With no TE line, you can't sync to the panel's refresh in hardware. Notes from Felucca-family firmware:
- Draw into a RAM canvas in horizontal strips (e.g. 240×72), and send each strip by DMA while you draw the next.
  DMA source buffers must be in RAM, never in flash.
- Leave the last transfer running and wait for it only when you next touch the LCD or that buffer.
- Reading the panel's scanline (`RDSCL`) over the data wire is possible, but timing writes to it did **not** stop
  the tearing on hardware (a comment in Felucca-derived `lcd.c`). **[CODE]**
- Never start a DMA with a count of zero: it never completes. **[HW] [CODE]**

#### Turning the backlight off

**[HW] [?]** PA2 is both the backlight and the key matrix's enable, so switching PA2 off to darken the screen also
stops the keys. kmplngj's Felucca fork reviewed the known firmwares and found none that turns the backlight off
physically while keeping the keys working (2026-10-22). An experiment sending the ST7789 brightness commands
`0x51`/`0x53` was reported with **wrong colours and unreadable text** right after install, and was rolled back;
M-VAVE's own source sets `0x51 = 255` with PA2 on, which is a lead, not proof that `0x51 = 0` darkens this
panel's backlight (`docs/display-power-research-2026-10-22.md`, `docs/lcd-backlight-probe.md`). That fork's
"all dark" mode blanks the image and the LEDs; the backlight stays powered.

#### The screen and the audio share the CPU

On a single-core firmware, drawing runs between audio interrupts. Big clears, fonts read from flash and
full-screen redraws can push the audio code out of the instruction cache, so a heavy screen can cause audio
peaks. Measure the audio load with your busiest screen showing. See [Performance](#wiki-performance).

#### Sources

- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §2.2, §3.2, §8.4;
  [`docs/STOCK-V15-V16.md`](https://github.com/jvitkauskas/m-bootloader/blob/121cfbe/docs/STOCK-V15-V16.md).
- Felucca's `hal/fm1_lcd_hw.h` and `src/lcd.c` (GPL-3.0-only), with the SPI speed notes from DUB-1's copy. Since
  Felucca 1.7.0, `fm1_lcd_hw.h` is in the [felucca-bsp](https://github.com/hugelton/felucca-bsp) submodule
  (`boards/fm1/fm1_lcd_hw.h`, MPL-2.0), beside the newer panel driver `boards/fm1/fm1_lcd.h` (`docs/BOARD_IO.md`);
  `lcd.c` is now `firmware/src/lcd.c`.
- [Dinghy `docs/NEWER-FM1-SCREEN.md`](https://github.com/zvenson/dinghy/blob/14cda7a/docs/NEWER-FM1-SCREEN.md) and
  `CHANGELOG.md` 0.6.1 (GPL-3.0); credit to Jake Handy ([jakehandy/h1](https://github.com/jakehandy/h1)).
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) `app/board/lcd.inc` at `4c7496d` (GPL-3.0 with a linking exception).
- [fm1-base](https://github.com/charlesvestal/fm1-base) `lcd_panel` ([1677a14](https://github.com/charlesvestal/fm1-base/commit/1677a14)).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) `docs/io/08-display.md` §1 (WTFPL; stock V13).
- [kmplngj/Felucca](https://github.com/kmplngj/Felucca) `docs/display-power-research-2026-10-22.md`, `docs/lcd-backlight-probe.md`, `docs/lcd-colour-ab-2026-10-22.md` (GPL-3.0-only).

<sub>Source page: [Display.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Display.md)</sub>

---

<a id="wiki-controls"></a>

### Controls

The FM-1's panel: **27 note keys** (F3 to G5), **14 buttons**, **7 encoders**, the **MASTER** pot, and LEDs under
keys and buttons. Wiring: [Pinout](#wiki-pinout).

#### Scanning

**[CODE] [HW]** All keys, buttons and encoders share one matrix: 11 columns selected by two 74HC595 shift
registers (bit-banged on PA4/PA3/PA1), 6 rows read with pull-ups (closed = low).

Two ways to scan, both used by Felucca-family firmware:
- **Polled:** one full frame (11 columns, ~0.6 ms) from the main loop.
- **From a timer interrupt:** one column per tick at ~10 kHz, a full frame every 11 ticks. Rows are sampled one
  tick after the column was latched (it needs ~10 µs to settle). This keeps a steady rhythm even when the main loop
  is busy, and it lets the LEDs stay lit between ticks.

If your audio interrupt is long, let the scan timer interrupt nest into it (give it a higher priority), or the
scan stutters and encoders miss steps. X0X and the firmwares derived from it run TIMER5 at priority 4, above ALNK0 at 3, for this reason.
M-VAVE's FM1 Open does the same: TIMER5 at 10 kHz (IRQ 63) at priority 5, above ALNK0 (IRQ 11) at 4
(`app/board/device.c`, `fm1_audio.h`). **[CODE]**

**The scan rate.** **[CODE]** In felucca-bsp the tick rate is a build option, `FM1_INPUT_HZ`: 10,000 (the default),
5,000, 2,000 or 1,000 ticks a second (fm1-base: `input_hz` in `fm1.toml`). TIMER5's period is 6 MHz /
`FM1_INPUT_HZ`, and every time in the scan is derived from it
([e36cb7c](https://github.com/hugelton/felucca-bsp/commit/e36cb7c), Charles Vestal, 2026-11-10). The scan's GPIO
work is ~7.5% of core 0 at 10 kHz. A slower tick frees CPU but costs latency and LED refresh (from
`boards/fm1/fm1_input.h`; the knob figures come from a host test):

| Rate | Frame (LED refresh) | Press counted after | Release after | Knob, fastest kept |
| --- | --- | --- | --- | --- |
| 10,000 | 1.1 ms (909 Hz) | 1.1–2.2 ms | 8.8 ms | ~225 clicks/s |
| 5,000 | 2.2 ms (455 Hz) | 2.2–4.4 ms | 8.8 ms | ~113 |
| 2,000 | 5.5 ms (182 Hz) | 0–5.5 ms | 11 ms | ~45 |
| 1,000 | 11 ms (91 Hz) | 0–11 ms | 22 ms | ~23 |

At 2,000 and 1,000 some LED effects flicker, per the same file. With velocity on, the battery is read in the
MASTER pot's slot of the scan, every `FM1_BATT_EVERY`-th time (~0.2 s), because the main loop can't use the ADC
while the scan owns it. **[CODE]**

**How the stock firmware scans.** **[RE]** M-VAVE's **V13** (FM-1-RE
[`io/07-input.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/07-input.md) §2, §3) scans 41 key positions
(27 keys and 14 buttons make 41) on a 20 ms timer, and keeps 7 encoder slots. A press or release counts after 3 scans
in a row; a long press after 41 scans, about 0.8 s. Pressing scanner positions 0 and 1 together only resets the octave
and semitone shift, in V13 and V14; it is not a factory or update mode (FM-1-RE marks this high).

#### Debounce

Felucca uses an integrating debounce of 8 frames (~5 ms). **[CODE]**

felucca-bsp's `boards/fm1/fm1_input.h` (at `fdd709f`) describes an **asymmetric** debounce: a press counts after
2 closed frames in a row (1.1–2.2 ms at 10 kHz), a release after ~9 ms open (8 frames at 10 kHz). Its reasoning: the
matrix has diodes and no ghosting, so a closed sample is a closed key; the long release stops a bouncing contact
from ending a note early or playing it twice. **[CODE]**

#### Encoders

**[CODE]** The encoders are plain quadrature, read through the same matrix. Felucca's decoder learns each
encoder's rest (detent) states while it sits still (~25 ms), and emits a step only on reaching a rest state after
at least two net transitions. That gives one click = one step at any speed, whether a detent is a half or a full
quadrature cycle, which differs between units. (felucca-bsp's current `fm1_input.h` says instead that "an FM-1
detent is one full quadrature cycle (4 transitions)" and keeps one rest state per knob. Both statements are kept
here: if your unit differs, please report it.)

**The encoders are relative.** A firmware can't read a knob's position after a page change, only the next steps.

#### MASTER

The MASTER pot is on ADC channel 4 (PB6), 10-bit, polled from the main loop. **[CODE]**

FM-1-RE's input notes call ADC channels 3 and 4 the "pitch and mod wheels". The FM-1 has no wheels: channel 4 is
MASTER and channel 3 the battery's divider ([Pinout](#wiki-pinout)). Its own reading of V13's code fits that: channel 3
feeds the battery level and channel 4 an analog-change event (`io/07-input.md` §4.2). The "Pitch Up" and "Pitch Dn"
strings it found are not explained.

#### LEDs

**[CODE] [HW]** LEDs share the matrix columns: four LED lines (PH6, PH9, PA9, PA10) light the LED on the selected
column. Brightness depends on how long a column stays selected. Felucca keeps an LED lit ~40 µs per column and
dims by lighting it in fewer frames.

#### Velocity and pressure from the keys

**[CODE]** The keys have no velocity sensor, but [Velo](https://github.com/charlesvestal/fm1-velocity) reads
velocity and aftertouch "from the M-VAVE FM-1's keys, no hardware mods", and felucca-bsp and fm1-base include
it (off by default). How it works is documented in those repositories.

**[CODE]** In fm1-base (`lib/touch.h`, `#define APP_TOUCH`): the **20 keys on the analog rows (F3 to C5)** are read
through the scan's ADC readings, giving a velocity per press and a **pressure** (0–127) while held, which works as
per-key aftertouch. The **7 top-row keys (C#5 to G5)** have no converter: a velocity from a probe through the LED
line, and no pressure. Curve and sensitivity are adjustable (−5..+5). See [fm1-base as a Base](#wiki-fm1-base).

#### Hold-at-power-on keys

Different bootloaders and firmwares claim different keys at power-on. Avoid clashing with them:

| Keys at power-on / held | Who | Does |
| --- | --- | --- |
| REC held at power-on | m-bootloader | ROM download mode |
| PLAY held at power-on | m-bootloader | recovery menu |
| OCT− + OCT+ | Felucca, SLOOP | calibration (at start) |
| OCT− + OCT+ held 5 s (while running) | Felucca and many forks | the ROM's download mode (UBOOT), RAM kept |
| OCT− alone | SLOOP, Snoop37, Dinghy | USB rescue (Dinghy: see below) |
| REC held at power-on | fm1-base | the ROM's download mode (UBOOT; `enter_uboot`), though the screen says "UPDATE MODE (REC)" |

(m-bootloader SPEC §8.2; project READMEs.) Note the two uses of REC: under m-bootloader, the bootloader acts first.

**OCT− + OCT+ held 5 s in Felucca** enters the chip's ROM download mode, **UBOOT** (USB `4C4A:8057`), not an update
loader. A countdown shows from 2 s; letting go cancels it. Felucca stops the audio, detaches USB and jumps to UBOOT
with RAM intact (`firmware/src/main.c` at [`ac8cc0e`](https://github.com/hugelton/Felucca/blob/ac8cc0e/firmware/src/main.c),
in Felucca since 0.8-beta). **[CODE]** On a UC25HQ80 unit stuck on Felucca 1.8.1, this was the way out: the unit
showed up as `4c4a:8057` "WL80UBOOT1.00", and the whole flash was dumped twice with jl-uboot-tool, the dumps
matching. On Linux the UBOOT disk reports no medium; open it with `O_NONBLOCK`
(ronbarrantes, [hugelton/Felucca#320](https://github.com/hugelton/Felucca/issues/320), 2026-11-09). **[HW]**

**Dinghy's OCT− rescue** checks the key before anything drives PA2, so on some units it never opens (Dinghy 0.3
and 0.4 on two units; the check is unchanged in 0.6.1). Drive PA2 low before any power-on key check
([Pinout](#wiki-pinout)). **[HW]**

#### Sources

- Felucca's `hal/fm1_input.h` (GPL-3.0-only) and its derivatives' `main_fm1.c`. Since Felucca 1.7.0 the input driver
  is felucca-bsp's [`boards/fm1/fm1_input.h`](https://github.com/hugelton/felucca-bsp/blob/fdd709f/boards/fm1/fm1_input.h)
  (MPL-2.0; rate options [e36cb7c](https://github.com/hugelton/felucca-bsp/commit/e36cb7c)) and `chip/fm1_timer.h`.
- [Felucca](https://github.com/hugelton/Felucca) `firmware/src/main.c` at `ac8cc0e`; issue [#320](https://github.com/hugelton/Felucca/issues/320).
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) `app/board/device.c`, `app/board/fm1_audio.h` at `4c7496d`.
- [zvenson/dinghy PR #4](https://github.com/zvenson/dinghy/pull/4); Dinghy `firmware/src/platform.c` at `14cda7a`.
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §8.2.
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) `docs/io/07-input.md` §2, §3, §4.2 (WTFPL; stock V13, V14).
  Its code addresses need `0x120` added ([Memory Map](#wiki-memory-map)).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp), [fm1-base](https://github.com/charlesvestal/fm1-base) READMEs; fm1-base `lib/touch.h` (MPL-2.0).

<sub>Source page: [Controls.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Controls.md)</sub>

---

<a id="wiki-midi-and-usb"></a>

### MIDI and USB

#### The ports

| Port | Direction | How | Tag |
| --- | --- | --- | --- |
| USB-MIDI | in and out | USB0 full-speed device, class compliant | [HW] |
| TRS MIDI | **in** | UART1 RX on PH8, 31250 baud, RX by DMA into a ring | [CODE] [HW] |
| TRS MIDI out | ? | M-VAVE's FM1 Open lists only USB and BLE as outputs. No known open firmware sends on the TRS jack. The resource hub says the jack's circuit only passes MIDI **in** (an input buffer), so there is no TRS out without a hardware change. The hub now also lists a DIN MIDI out mod that it says works with a Dinghy 0.3.0 fork; unchecked ([Pinout](#wiki-pinout)). Stock V13 does have a UART transmit path: it copies incoming MIDI into the UART's TX DMA (`0x12114`/`0x12118`) as MIDI thru (FM-1-RE `io/05-midi.md` §1, §2.1, marked high) **[RE]**. Whether anything reaches the jack is the circuit question above. | [?] |
| BLE MIDI | in and out | JieLi's closed Bluetooth stack, or fm1-base's own (`ble = true`, `ble_stack = "own"`) | [HW] |

Felucca's UART header first said its MIDI-in driver was "untested on hardware". Since Felucca 1.0 (2026-10-05,
[727f272](https://github.com/hugelton/Felucca/commit/727f272)) it says "RX verified on hardware", and 1.0 added TRS
MIDI in, clock, bend and sustain. felucca-bsp's `chip/fm1_uart.h` carries the same line. Dinghy's older copy
still says "Untested on hardware". fm1-base lists MIDI "over USB and TRS" in its platform.

**BLE MIDI notes (fm1-base).** **[HW]** Links to some centrals (a CME WIDI Master at a 7.5 ms interval) dropped
within seconds, and a dead link stayed "connected"; three fixes in the own stack's receive window and supervision
timer held a link for 10+ minutes ([0eec347](https://github.com/charlesvestal/fm1-base/commit/0eec347), from
Jeremy Murray-Wakefield, [fm1-base#34](https://github.com/charlesvestal/fm1-base/issues/34), 2026-11-04). As a
central, a Roland FP-30X refused notifications until the link was paired, and once more after encryption; fm1-base
pairs and asks again ([PR #44](https://github.com/charlesvestal/fm1-base/pull/44) on JieLi's stack,
[PR #45](https://github.com/charlesvestal/fm1-base/pull/45) on its own, 2026-11-08 and 18). Still open on
2026-11-26: a device can't connect while a computer is connected
([fm1-base#10](https://github.com/charlesvestal/fm1-base/issues/10)).

**Stock BLE MIDI (V13).** **[RE]** FM-1-RE reads the stock GATT database: the standard BLE-MIDI service, its
characteristic value at handle `0x72` (notify, and write without response), beside two JieLi vendor services. The
default connection interval runs from 33.75 to 410 ms, and the app asks for the fast end
([`io/10-bluetooth.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/10-bluetooth.md) §1, §4, §6, marked med).

#### USB identities seen on the FM-1

| VID:PID | Name | Who | Tag |
| --- | --- | --- | --- |
| `4C4A:C755` | "FM-1 MIDI 1" (and an "FM-1 Audio" UAC1 function) | stock firmware (ID seen by mvave-fm1 on a V15 unit, 2026-10-22) | [RE] [HW] |
| `4D4A:4155` | `ota-FM-1` | **M-VAVE's own update loader**: a capture saw it enumerate this way and answer `ota-FM-1_015` between step 1 (48 reads) and step 2 (1,167 reads) of a stock V15 install (FM-1-RE `io/12-v15-reflash-proof.md`, one unit, 2026-09-04) | [HW] |
| `1209:0001` | the firmware's name | Felucca and forks (pid.codes **test** ID) | [CODE] |
| `1209:0002` | "Felucca Update" | Felucca's update loader | [CODE] |
| `1209:0002` | "FM-1 Update" (answers as `ota-FM-1_900`) | m-bootloader's MIDI mode (SPEC §11.6) | [CODE] |
| `4C4A:8057` | `WL80UBOOT1.00` / `UBOOT1.00`, mass storage; the disk shows as `WL82 UBOOT1.00` (SCSI vendor `WL82`, product `UBOOT1.00`: m-bootloader SPEC §4.2; seen so on an SMK-37 Pro, fm1-to-smk37 02 §3.1) | the chip's mask-ROM download mode | [HW] |

**[RE]** In stock V13 the device descriptor template has `4C4A:4155`, not the `C755` seen on units; where `C755` comes
from is not found (FM-1-RE [`io/06-usb.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/06-usb.md) §1). Its
USB serial number is 16 hex digits made from 8 bytes at `0x01C20190`, which FM-1-RE calls the chip ID (§4.4, marked
high). Its "FM-1 Audio" function is playback, from the computer ([Audio Output](#wiki-audio-output)).

`1209:0001` is pid.codes' shared test PID. A firmware that wants its own identity can apply to
[pid.codes](https://pid.codes) for one.

**Installers must not probe every MIDI port they see.** Felucca's installer only opens ports whose names match the
FM-1 or known firmware names, so it never sends SysEx to other gear. Some FM-1s show up under unexpected names;
[fm-static](https://seajaysec.github.io/fm-static/) exists for that case.

#### SysEx messages to know

| Message | Meaning | Tag |
| --- | --- | --- |
| `F0 22 24 35 7D F7` | **Soft key**: the running firmware enters the ROM's download mode (writes `usb_update_mode` at `0x01C7FD80` and resets). Stock firmware (FM-1 015; SMK-37 016) and Felucca answer it (m-bootloader SPEC §4.2). M-Flasher's DOWNLOAD MODE button sends it. **Disputed for the SMK-37:** [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) (02 §2, 2026-10-17) found that the SMK's stock app doesn't answer it, only the Felucca/SLOOP loader and app ([SMK-37](#wiki-smk-37)). | [HW] [?] |
| `F0 22 24 35 7F F7` | **Upgrade**: start an M-UPGRADE update session | [RE] [CODE] |
| `F0 00 32 45 00 00 00 40 7F F7` | handshake query used by Felucca's installer. The answer unpacks to a 34-byte identity block starting `00 59 11`. Stock firmware answers **only** parameter ID `0x40`: a scan of all other IDs got no reply (resource hub). | [CODE] [RE] |
| `F0 43 0n …` | Yamaha DX7 voice and bank SysEx (stock firmware) | [RE] |
| `F0 43 10 gg pp vv F7` | DX7 parameter change: stock V13 writes value `vv` at address `gg × 128 + pp` of the edit buffer (FM-1-RE `io/05-midi.md` §5.1) | [RE] |

The update session's framing is on [Update Protocol and Installers](#wiki-update-protocol-and-installers). Any firmware that wants to be updatable
by the community's installers should answer the soft key and the upgrade message.

**On a stock unit with the stock bootloader, the soft key is the only way into download mode without hardware.**
That's why M-Flasher can back up a stock unit before you change anything.

#### USB implementation notes (Felucca family)

**[CODE]**
- The USB controller is a MUSB-style SIE. Felucca's driver polls it from the 10 kHz timer interrupt at 2 kHz; no
  USB interrupt is used. Everything that touches the controller's INDEX register runs in one place, so nothing
  can interleave.
- **Space out the controller's register accesses.** **[HW]** Built at `-O2 -mcpu=r3`, felucca-bsp's `sie_wr` and
  `sie_rd` were inlined, back-to-back SIE accesses ran a few cycles apart, and EP1 IN stopped: 0 of 10 identity
  requests answered, against 10 of 10 at `-Os` (dsablic, [felucca-bsp#14](https://github.com/hugelton/felucca-bsp/issues/14),
  2026-10-28; reproduced by Charles Vestal). Fixed by making them `noinline`
  ([14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd)). m-bootloader found the same: accesses through
  `0x11804` a few cycles apart made the controller babble on IN, and the host disabled the port, on about a third of
  transmits (SPEC §11.6).
- **Receive buffers need 4 bytes more than the packet size**: the controller's DMA writes past a full packet
  (m-bootloader SPEC §11.6). **[HW]**
- **A SETUP right after a STALL.** **[HW]** About 11% of control requests that followed a STALLed one at once timed
  out (196 of 1,800 on macOS), because the SETUP that arrived with the STALL's interrupt was not handled in that pass.
  Fixed in felucca-bsp [3c80360](https://github.com/hugelton/felucca-bsp/commit/3c80360) (imijes,
  [felucca-bsp#28](https://github.com/hugelton/felucca-bsp/issues/28), 2026-11-21).
- **Interface order for macOS.** **[HW]** macOS 13 to 15 create no USB audio device while MIDI is interface 1. With
  `FELUCCA_UAC_MIDI_LAST` the order is audio control 0, audio streaming 1, MIDI 2; Linux still gets its MIDI port.
  Tested on macOS 15.8.2 (dhilowitz, [hugelton/Felucca PR #322](https://github.com/hugelton/Felucca/pull/322)); in
  Felucca **1.8.3** (2026-11-22, [78ad72c](https://github.com/hugelton/Felucca/commit/78ad72c),
  [#67](https://github.com/hugelton/Felucca/issues/67)). fm1-base: `usb_midi_last`. Quit Chrome when testing:
  Chrome holding the FM-1 open keeps macOS's audio service away from it.
- MIDI in goes into a ring that the audio interrupt drains; MIDI out comes from a ring the audio interrupt fills.
  The audio code never waits on USB.
- If the USB poll falls inside the audio render, it waits for the next tick outside it, because both share the
  MIDI queues.
- Optional functions: a CDC-ACM serial port (a console during development) and a UAC1 audio input
  ([Audio Output](#wiki-audio-output)). Newer ones in felucca-bsp, each off by default **[CODE]**:
  - a USB mass-storage **disk mode** (`FELUCCA_MSC`, [PR #25](https://github.com/hugelton/felucca-bsp/pull/25),
    2026-11-02): no MIDI or audio while it is on;
  - a **CDC-NCM network adapter** (`FELUCCA_NCM`, [PR #51](https://github.com/hugelton/felucca-bsp/pull/51),
    2026-11-26), for fm1-base's own WiFi stack (`usb_net`);
  - **real-time MIDI sent at once** (`FELUCCA_MIDI_RT`): a clock tick goes into EP1 from the 0.1 ms tick. Through the
    normal queue, it waited for the 2 kHz poll, and clock out scattered by 418 µs (standard deviation), up to 1.5 ms,
    on a Mac ([f4692d7](https://github.com/hugelton/felucca-bsp/commit/f4692d7), 2026-11-10) **[HW]**;
  - a **USB serial number** (`FELUCCA_USB_SERIAL_FN`; fm1-base `usb_serial`, from the chip's ID): without one, macOS's
    MIDI setup tells FM-1s apart by USB port only, so a renamed FM-1, or two swapped, show an old name
    ([290da0d](https://github.com/hugelton/felucca-bsp/commit/290da0d)).
- **MIDI timing in FM1 Open-style SDKs.** **[HW]** In M-VAVE's SDK, MIDI is sent from the control task
  (`fm1_midi_send`, "Control task context"). On the SMK37 Open SDK that task runs every 10 ms, so sequencer MIDI out
  had 10–14 ms of jitter on DIN and USB (SeattleUser0,
  [m-vave/smk37_open#4](https://github.com/m-vave/smk37_open/issues/4), 2026-11-10, one developer; no reply by
  2026-11-26). Not measured on FM1 Open.
- **USB host** (for plugging a USB MIDI keyboard into the FM-1) is ported in felucca-bsp from Melodee, opt-in, and
  needs **external power**: the FM-1's port does not supply VBUS. Input has run on hardware; the BSP port and the
  output path still need validation (felucca-bsp `docs/EXPERIMENTAL.md`). An Elektron Digitone II needed a 50 ms root
  reset (USB 2.0's TDRSTR) instead of 30 ms, and declares 512-byte bulk endpoints even at full speed, now used as 64
  bytes; with both, it was found and its MIDI clock arrived on an FM-1 (Henri David,
  [felucca-bsp PR #36](https://github.com/hugelton/felucca-bsp/pull/36), merged 2026-11-18). **[HW]**

#### Sources

- Felucca's `src/usb.c`, `src/ota.c`, `hal/fm1_usb.h`, `hal/fm1_uart.h`, `tools/fm1_install.py` (GPL-3.0-only).
  Since Felucca 1.7.0 (2026-10-28) `usb.c`, `ota.c` and `fm1_usb.h` are felucca-bsp's `chip/usb.c`, `chip/ota.c`,
  `chip/fm1_usb.h` (MPL-2.0), in Felucca's `firmware/bsp` submodule; `fm1_uart.h` is `firmware/hal/fm1_uart.h`.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `fdd709f`: commits and PRs linked above; issues
  [#14](https://github.com/hugelton/felucca-bsp/issues/14), [#28](https://github.com/hugelton/felucca-bsp/issues/28).
- [Felucca](https://github.com/hugelton/Felucca) PR [#322](https://github.com/hugelton/Felucca/pull/322), issue
  [#67](https://github.com/hugelton/Felucca/issues/67), [1.8.3 release notes](https://github.com/hugelton/Felucca/releases/tag/v1.8.3).
- [fm1-base](https://github.com/charlesvestal/fm1-base) commit [0eec347](https://github.com/charlesvestal/fm1-base/commit/0eec347), PRs #44, #45, issues #10, #34.
- [M-VAVE FM1 Open](https://github.com/m-vave/fm1_open) `sdk/include/fm1.h` at `4c7496d`; [smk37_open#4](https://github.com/m-vave/smk37_open/issues/4).
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §4.2, §11.6 (at `eb4f2c1`, 2026-11-23).
- [FM1 Open README](https://github.com/m-vave/fm1_open) (MIDI section).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13 unless said): [architecture](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) §1, §5;
  [`io/05-midi.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/05-midi.md) §1, §2.1, §5.1;
  [`io/06-usb.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/06-usb.md) §1, §4.4, §6;
  [`io/10-bluetooth.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/10-bluetooth.md) §1, §4, §6;
  [`io/12-v15-reflash-proof.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/12-v15-reflash-proof.md) (V15, 2026-09-04).
  Its code addresses need `0x120` added ([Memory Map](#wiki-memory-map)).
- [felucca-bsp docs/EXPERIMENTAL.md](https://github.com/hugelton/felucca-bsp/blob/main/docs/EXPERIMENTAL.md).
- [FM-1 resource hub REVERSE_ENGINEERING.md](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) §1.2, §4.1, §4.2.
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) firmware skill §2, §10.

<sub>Source page: [MIDI-and-USB.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/MIDI-and-USB.md)</sub>

---

<a id="wiki-smk-37"></a>

### SMK-37

The M-VAVE SMK-37 Pro and Elite are 37-key controllers with 16 pads, 8 encoders, 4 faders, pitch and mod wheels,
a colour screen and a built-in synth. Inside: **the same JieLi AC791N (WL82) chip as the FM-1, the same
second-stage bootloader, the same update loader and the same chip key. Only the panel wiring is different**
(genkigenki's [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37)). **[HW]** The MKE-P37 and the Donner
Starrykey 37 Play share this hardware and run the same firmware, one package per model name (fm1-to-smk37 01). **[RE]**

"The same bootloader" means the FM-1's **V15** one. The SMK-37's stock 016 packages carry JieLi's AC79 SDK 1.1.9
`uboot.boot`, the same file as FM-1 V15's, and their boot configuration is byte-identical to FM-1 V15's after the
chip-key record (360 MHz). FM-1 V16 brought a newer bootloader with a 320 MHz set-up; the SMK-37 has nothing like it
(m-bootloader [docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md),
121cfbe, 2026-11-21). **[RE]**

In the r/MVaveFM1 thread, several people asked that the SMK-37 be treated as a first-class target from the start,
so the community doesn't split in two.

**About fm1-to-smk37's facts.** Its hardware map marks each fact *verified* (checked on one SMK-37 Pro with a custom
firmware: its debug console, a flash read in download mode, or plain use) or *analysis* (read from stock firmware 016,
not yet confirmed on a unit). This page tags them **[HW]** and **[RE]**. Its text is under
[CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) (its `LICENSE`), so this page gives its facts in
our own words with a link, not its tables; read the originals for the full detail. Checked at commit `54252ff`
(2026-10-17).

#### What differs from the FM-1

| | FM-1 | SMK-37 Pro / Elite | Tag |
| --- | --- | --- | --- |
| Key matrix | 2 × 74HC595, 16-bit word, MSB first | 4 × 74HC595, a 32-bit word shifted by DMA on SPI2 pin group C (CLK PA3, MOSI PA4), sent **least significant byte first**, MSB first within each byte; latch PA1; output enable PA0, active low | [HW] |
| Matrix rows | PA0, PA5–PA8, PB7 | eight return lines, rows 0–7: PA2, PA5, PA6, PA7, PA9, PH6, PH8, PH9. Keybed on rows 0–4, the 18 buttons on rows 5 and 6 (PH6, PH8), the encoders on row 7 (PH9). The four keys m-bootloader reads (`<`, `>`, SEQ PLAY, SEQ REC) are all on PH8 | [HW] |
| LEDs | PA9, PA10, PH6, PH9 lines | **no key LEDs.** 19 button LED lines in two groups (see below), whose commons sit on the high-speed USB PHY's D+/D− pads (`0x16A0C`); 16 RGB pad LEDs | [HW] |
| Analog inputs | MASTER pot (PB6) and battery (PB1) on the ADC | three 8:1 muxes on ADC ch1 (PA8), ch8 (PC9) and ch2 (PA10): 16 pads, 4 faders, both wheels, pedal, battery | [HW] |
| Screen SPI1 | group B: CLK PC9, MOSI PC10, CS PC7, D/C PC8; backlight PA2 | group A: CLK PB6, MOSI PB7, CS PC8, D/C PB5; no controllable backlight (it is on whenever the unit is on); `BAUD` 4, about 12 MHz | [HW] |
| Panel init | m-bootloader sends a short ST7789 sequence; M-VAVE's firmware and FM1 Open send the full one too (FM1 Open `app/board/lcd.inc`), and newer FM-1 panels need it ([Display](#wiki-display)) | full ST7789 sequence with porch, gate, VCOM, voltages and gamma; not the FM-1's values (VCOM `32` against M-VAVE's FM-1 `18`, other gamma) | [HW] [CODE] |
| Flash layout (stock) | firmware `[0x4000, 0x93000)` | firmware `[0x4000, 0x9D000)`, VM `[0x9D000, 0xC0000)`, USRTRIM and USRFLASH (below) | [HW] |
| Calibration | none known | **factory calibration** at `0xC1000` (`trimdat` marker) and wheel values in the presets header: **unit-specific, never copy between units** | [HW] |
| Flash chip (JEDEC ID) | `0x856014` (Puya), or `0xB36014` (UC25HQ80) on newer units | `0xEB6014` on two units reported so far ([fm1_open#11](https://github.com/m-vave/fm1_open/issues/11), dsgnloopz 2026-10-21; the SMK-37 Pro in m-bootloader's [v3.0 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0)); the same ID on fm1-to-smk37's unit. Firmware that checks the ID must accept it | [HW] |
| MIDI jack | TRS MIDI in | **no MIDI input.** The 3.5 mm jack is **MIDI OUT**: UART1 transmit on PC7, 31,250 baud (`BAUD` 383 from the 48 MHz UART clock), as stock 016 sets it up. Snoop37 2.6.4 has a driver built that way, not yet confirmed on a unit; a community spec sheet calls the jack type A, not measured (fm1-to-smk37 01 §9) | [RE] |
| Bootloader keys (m-bootloader) | REC / PLAY | SEQ REC / SEQ PLAY | [HW] |
| Soft key | first USB-MIDI port "FM-1 MIDI 1" | first of three ports, "… Private"; **disputed**, see below | [HW] [?] |
| Audio | | the same path; fm1-to-smk37's port needed no change to the audio driver, and the synth engines run unchanged | [HW] |

(m-bootloader SPEC §5.5, §8.2–§8.4; M-VAVE's [smk37_open](https://github.com/m-vave/smk37_open) README;
fm1-to-smk37 01 §1–§9.) An earlier version of this page said the SMK has a DIN MIDI out, with no source; the jack is
the 3.5 mm one above.

**Two sources disagree on the soft key.** m-bootloader's SPEC (§4.2, at eb4f2c1, 2026-11-23) says M-VAVE's stock 016
on the SMK-37 Pro and Elite enters download mode on `F0 22 24 35 7D F7` received on its first USB-MIDI port, the one
named "… Private", and that this was seen on an SMK-37 Pro with M-VAVE's bootloader. **[HW]** fm1-to-smk37
(02 §2, 2026-10-17) says only the Felucca/SLOOP update loader and app understand it, "not the stock app", and its
backup method starts a custom update loader first, then sends the soft key to that ([Recovery](#wiki-recovery)). **[HW]**
It doesn't say which of the three ports it tried. If a stock SMK doesn't answer the soft key, the kit's route still
works. **[?]**

#### The panel in detail

A summary of fm1-to-smk37's hardware map (01 §4–§7), in our words. The key, button and encoder codes, the mux table
and the LED tables are there.

**Keys, buttons and encoders.** **[HW]**
- The matrix has 16 columns and 8 rows. In the 32-bit word, bits 31–16 select one column (active low, one at a
  time), and the low 16 bits drive the button LEDs, except bits 5–3, which carry the analog mux address.
- The order inside a scan step matters: read the rows (they belong to the column latched one step earlier), pulse
  the latch, then start the DMA of the next column's word. With another order, the kit's codes shift by one column.
- Each of the 37 keys has two contacts. Velocity, as stock firmware does it: the time from the first to the second
  contact in 0.1 ms units goes through **that key's five-point curve from the factory calibration**, giving 0–1023;
  the MIDI velocity is that value shifted right by 3. The note ends when the first contact opens.
- Encoders K1–K8 are quadrature pairs on row 7. One detent is a whole quadrature cycle, 4 counts: divide by 4 for
  one step per click.
- The kit's port scans one column per tick of a 10 kHz timer: a frame takes 1.6 ms, 625 frames a second, against
  the FM-1's 909. Code that counts time in scan frames runs at another speed on the SMK; count milliseconds
  (fm1-to-smk37 08). **[CODE]**

**Button LEDs.** The 19 LED lines are the low bits of the 595 word, active low, multiplexed in two groups: one scan
frame shows group 0, the next group 1. The group commons are bits 17 and 18 of `0x16A0C` (low = on), with that
register's GPIO-mode bits kept set. **[HW]** for the LEDs the kit's port drives, **[RE]** for the rest of its table.
One line is the second colour of SEQ PLAY's LED (fm1-to-smk37 08, "Hardware").

**Pads, faders and wheels.** **[HW]**
- The top row of pads is hardware pads 0–7 (mux A), the bottom row 8–15 (mux B), both left to right. The same index
  serves the pad's reading and its LED. Checked with a test on a unit (2026-10-10); older notes that say the
  opposite are wrong (01 §6.3).
- Each pad's velocity goes through its own five-point curve from the calibration. Pressure while held uses the stock
  formula (01 §6.3). **[RE]**
- Use the SMK's ADC timing (a conversion takes about 40 µs). The FM-1's setting takes about 200 µs, so at one
  conversion per 100 µs tick it never finishes and the pads and faders read nothing.
- Faders read up to 1023. Filter them with a **signed** filter: an unsigned IIR wraps when a fader moves down.
- On the tested unit the pitch wheel rests near 535 and travels about 445–640; the mod wheel reads about 474–629, and
  **up gives the lower value**. The travel differs between units: calibrate at power-on, or teach the ends.
- The pedal and the battery sit on the third mux (addresses 6 and 7). Stock firmware's battery levels are at raw 530,
  560 and 602; the divider ratio is not known. **[RE]**

**Screen and pad LEDs.** **[HW]**
- The panel is an ST7789V, 240 × 240, with no window offset and no reset pin (**[RE]** for the reset).
- The 16 pad LEDs are WS2812-class, colour order **GRB**, one SPI byte per LED bit, on PC10: SPI1's MOSI in pin
  group B. So they share SPI1 with the screen (group A). The simple way: wait until the screen's DMA is done and its
  CS (PC8) is high, switch to group B at a slower clock (`BAUD` 8), send the LED frame by DMA, then switch back.
  Never switch the group while a DMA runs.
- The chain doesn't run in pad order; the kit gives the mapping (01 §4).
- The reset gap: the kit's verified frame starts with 36 zero bytes (01 §4), while its pitfalls list says newer
  WS2812 parts need about 250, or the chain shifts and a pad lights its neighbour (08, "Hardware"). Both are the
  kit's own; the longer reset costs little.

**Pins to leave alone.** PH6, PH8, PH9 and PA9 are LED or MIDI pins on the FM-1 and matrix inputs on the SMK; PA2 is
a matrix row too. Driving them as on the FM-1 shorts them against the matrix. **[HW]** PB1 is the charger status
(low = charging), and held low for 8 s it resets the chip: never drive it or turn on its pull-down, and don't copy the
FM-1's ADC set-up, which reads the battery there. There is no soft power latch: the power switch is a slide switch.
**[RE]**

#### Flash and calibration

The stock layout, from stock 016's region table (fm1-to-smk37 01 §2; m-bootloader SPEC §5.5 agrees): **[RE]**

| Range | Stock use |
| --- | --- |
| `[0x00000, 0x04000)` | boot area, byte-identical to the FM-1's |
| `[0x04000, 0x9D000)` | app area (`app.bin` at `0x4120`) |
| `[0x9D000, 0xC0000)` | VM |
| `[0xC0000, 0xC1000)` | BTIF: Bluetooth pairing |
| `[0xC1000, 0xC2000)` | USRTRIM: **factory calibration** |
| `[0xC2000, 0xEB000)` | USRFLASH: presets, with the unit's wheel values in their header |
| `[0xEB000, 0xF4000)` | not in the table |
| `[0xF4000, 0xFE000)` | USR: stock resources |
| `[0xFF000, 0x100000)` | `key_mac` |

The region table's offsets are absolute, not relative to `0x4000` ([Flash Storage](#wiki-flash-storage)).

**The calibration record** at `0xC1000` holds five-point curves: one for each of the 16 pads from `+0x008`, one for
each of the 37 keys from `+0x0A8`, and one more (the pedal's) at `+0x21A`; the marker `trimdat` and a zero byte follow
at `+0x224`, flash `0xC1224`. **[RE]** fm1-to-smk37's port reads it and never writes it, and key velocity with the
factory curves works on the tested unit. **[HW]**

> **Stock firmware rewrites calibration in two cases.**
> - If the record fails its check (marker wrong, or a curve not strictly rising), stock firmware writes default curves
>   over it (fm1-to-smk37 01 §2.1). **[RE]**
> - If USRFLASH is blank, stock firmware has been seen to reset the presets and **erase USRTRIM and BTIF**, and
>   default presets don't bring the wheel values back (m-bootloader SPEC §5.5). **[HW]**
>
> So **never leave USRFLASH (`0xC2000`–`0xEAFFF`) erased when stock firmware may start.** fm1-to-smk37's
> return-to-stock section (02 §6, "Data left behind") offers erasing its data ranges, USRFLASH included, to `0xFF`
> for a clean state; by m-bootloader's observation that can cost the unit its calibration. Write those ranges back
> from your own backup of the same unit instead ([Recovery](#wiki-recovery)).

**fm1-to-smk37's port map.** **[CODE]** App slot `0x97400` bytes (the stock app's size); its own store
`0x9D000`–`0xBAFFF`, with an owner tag at `0xAF000`; update staging `0xBB000`–`0xBFFFF`; user samples
`0xC2000`–`0xE9FFF`, **over the stock presets and the wheel values in them**: only a backup brings those back. It
never writes `0x0`–`0x3FFF`, `0xC0000`–`0xC1FFF`, `0xF4000`–`0xFDFFF` or anything from `0xFF000`, with an allow-list
checked at build time and a second guard in the flash driver. On its first start it clears data without its owner
tag, the stock settings in VM included. An FM-1 firmware's settings at `0xFC000`/`0xFD000` fall inside the SMK's USR
and must move (01 §2.2; 02 §4; 08 "Flash and data").

#### Packages and updates

The update path is the FM-1's ([Update Protocol and Installers](#wiki-update-protocol-and-installers)). Stock SMK-37 Pro
016 accepts a SLOOP-style package built for the SMK and starts the custom update loader from it (fm1-to-smk37 02 §1).
**[HW]** From fm1-to-smk37 02 §2 and 08, **[RE]** unless marked:

- **Identities.** Stock app `SMK-37 Pro_016`. The update loader is the same file on both devices and takes its USB
  name from the update record: stock's is `ota-SMK-37 Pro_016` (18 bytes, zero-padded). A custom app that hands over
  to that loader must write this name, not `ota-FM-1_015`, or M-VAVE's tool may not recognise the loader on a return
  to stock. The kit's custom loader answers `ota-SMK-37 Pro_900`, the same name as m-bootloader's MIDI mode.
- **Marker blocks.** Stock Pro 016 packages use 36 blocks (14 identity characters, then 22 blocks of `0x7D`); the
  older v011 used 20 ([Firmware Package Format](#wiki-firmware-package-format)). An installer that assumes 20 reads a
  016 package 16 bytes out of place. The kit's rule: keep counting blocks while fewer than 20 or while the marker is
  `0x7D`, check the CRCs of `flash.bin` and `ota.bin`, and fall back to 20 if they fail.
- **Stored CRCs.** In stock packages the CRCs stored for the small resource files (USR, `isd_config.ini`,
  `script.ver`, `blimit.bin`) don't match the bytes served; only `flash.bin` and `ota.bin` match. An installer that
  checks every file rejects every stock package.
- **Region table.** An SMK package should carry the stock SMK region table with the stock flags, so the official
  loader treats it the same way (02 §2.3).
- **The stock app resets** after the check step even when the handshake fails; SLOOP's loader is stricter.
- **Models.** The stock updater takes only the unit's own model, so the kit builds one package per model (Pro,
  Elite, MKE-P37). The Starrykey 37 Play's name, `STARRYKEY-37 PLAY` plus a version, is 21 characters and doesn't fit
  a 20-block identity; the kit uses its Pro build there. Its installers take any SMK model's package on any SMK model,
  but never FM-1 on SMK or the other way. Only the Pro was tested. **[CODE]**
- **The resume path.** One installer checked the model on a fresh install but not when the unit was already in
  update mode, so an SMK could be handed an FM-1 package (found in a SLOOP review; Felucca 1.1.5 forks too). Check the
  model on both paths (08, "Identity, models and installers"). **[CODE]**

#### USB and MIDI

- Stock VID:PID `4353:B64B` with names "SMK-37 Pro Midi", "SMK-37 Pro Audio" and others (fm1-to-smk37 01 §10). **[RE]**
  Installers must also accept MIDI port names that contain `SMK`.
- Download mode is the FM-1's, `4C4A:8057`. On fm1-to-smk37's unit the disk showed as **`WL82 UBOOT1.00`**
  (02 §3.1). **[HW]** That is the SCSI vendor `WL82` and product `UBOOT1.00`; the USB string may read
  `WL80UBOOT1.00`, as on FM-1s (m-bootloader SPEC §4.2; [MIDI and USB](#wiki-midi-and-usb)).
- Felucca-family firmware brings its own USB descriptors, and they work unchanged on the SMK. **[HW]**
- The SMK gives **no VBUS** on its USB-C port: USB host experiments need a powered hub or a 5 V supply (fm1-to-smk37
  08). **[HW]**
- MIDI out on the jack, as Snoop37 does it (06, "TRS jack: MIDI out"): hand each USB-MIDI packet to the jack's driver
  too, convert it by its code index number, drop SysEx, queue whole messages in a 256-byte ring, and send one byte per
  timer tick, giving up on a byte after 3 ms. Never wait in a loop. The update loader builds `usb.c` too, so guard the
  hook out of the loader build (08). **[CODE]**

#### Where to look

- **M-VAVE's [smk37_open](https://github.com/m-vave/smk37_open)**: SMK37 OPEN V01, the same app as FM1 Open, with a
  binary SDK; board drivers in `app/board/`. Licence: GPLv3 with an SDK linking exception. A documented reference
  for the SMK's pins, pads and faders. What its code does (at b2d6bcb, 2026-10-24): **[CODE]**
  - Identities `SMK-37 Pro_8000001` and `SMK-37 Elite_8000001`; update families 8 (Pro) and 9 (Elite). The kit pins
    M-VAVE's stock V16 packages (dated 2026-08-12): Pro `2d98ce72…`, Elite `b2ee38ab…`. The stock Pro V16 package
    uses 36 identity marker slots, not 20 ([Firmware Package Format](#wiki-firmware-package-format)).
  - It **does not read the factory calibration** at `0xC1000`. It reads its own records 51–54, or falls back to
    default curves (`app/board/scan.c`).
  - Its package uses the FM-1's layout (`sdk/Package.cs`): its VM ends at `0x7B000`, its BTIF is `[0x7B000, 0x7C000)`,
    and its `USER` region is `[0x7C000, 0xFF000)`. Against the SMK's stock map, that USER region starts inside the
    stock app area (which runs to `0x9CFFF`) and spans the stock VM, the calibration and Bluetooth sectors
    `0xC0000`–`0xC1FFF`, USRFLASH and USR. fm1-to-smk37 says an SMK package should carry the stock SMK region table
    (02 §2.3). Whether SMK37 Open's firmware or updater ever writes the calibration is not known
    ([Open Questions](#wiki-open-questions) 41). **[?]**
  - Its return to stock writes only the stock `USR` resource, `0xF4000`–`0xFDFFF` (37,382 bytes, checked by
    SHA-256), with the comment "Never touch calibration, user patterns, VM or Bluetooth addresses"
    (`sdk/WebUpdate.js`).
  - M-VAVE has not answered its issues #1, #2, #4 or pull request #3 (checked 2026-11-26).
- **[fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37)** (CC BY-NC 4.0): a kit to move an FM-1 firmware to
  the SMK-37 with a coding agent, keeping the FM-1 build byte-identical; the SMK hardware map; a list of ports already
  done (SLOOP, X0X, FoMni, Felucca and others) with their upstream pull requests; pitfalls and mapping patterns.
  The ported firmware code lives in the firmwares' own repositories, under their licences (its README).
- **[m-bootloader](https://github.com/jvitkauskas/m-bootloader)**: tested on the SMK-37 Pro; its SPEC has the
  SMK's scan, LED and panel facts. It also guards the SMK's factory calibration (keeps a copy and puts it back if it
  is erased). Its MIDI mode answers as `ota-SMK-37 Pro_900` and never writes `0xC0000`–`0xC1FFF`; it can't tell a
  Pro from an Elite, so an Elite installed through it reports itself as a Pro (SPEC §11.6). The 3.0 code was tested
  on an SMK-37 Pro under its 2.4 version strings; the exact 3.0 build was not (v3.0 release notes). **[HW]**
- **[M-Unbricker](https://github.com/jvitkauskas/m-unbricker)**: a working SMK-37 can revive a dead FM-1, and the
  other way round; it never writes the SMK's `0xC0000`–`0xC1FFF` ([Recovery](#wiki-recovery)). **[HW]**
- **felucca-bsp**: its README still lists the SMK-37 Pro and Elite as "Planned" (fdd709f, 2026-11-26). A board layer
  is **in progress** in pull request [felucca-bsp#30](https://github.com/hugelton/felucca-bsp/pull/30) (keremimo,
  open since 2026-11-06, updated 2026-11-26): `boards/smk37/` for the SMK-37 Pro, Elite and MKE-P37, with the app area
  `0x4000`–`0x9D000`, MIDI out on UART1, and the boot head, BTIF, USRTRIM (calibration), USR and key_mac never written.
  Its board facts come from fm1-to-smk37, marked *verified* or *analysis*; its audio set-up is not yet measured on an
  SMK. **[CODE]**
- fm1-base "needs a PR for SMK-37 support".

#### Advice for a firmware that wants both

- Keep the board's facts (pins, matrix, LEDs, panel) behind one board layer, chosen at build time
  (e.g. `BOARD_SMK37`), so the FM-1 build stays byte-identical. More in the
  [Programming Guide](#wiki-programming-guide).
- Decide early what the pads, faders and extra keys do in your UI: it's easier than retrofitting.
- **Never write the SMK's calibration area**, and never ship an image that contains one unit's calibration.
- **Back up the whole flash before the first install, and keep it.** USRFLASH holds the unit's presets and wheel
  values, and a firmware that stores data there overwrites them.
- Test with M-VAVE's stock firmware back on the unit afterwards: stock firmware has been seen to reset presets and
  erase USRTRIM/BTIF when USRFLASH is blank (m-bootloader SPEC §5.5). **So don't erase USRFLASH on the way back to
  stock; restore it from your backup** (above).
- Back up before installing Baud Girl: it overwrites the SMK-37's stock presets, so stock firmware installed
  afterwards has none until a backup is restored, and its installer rewrites the Bluetooth sector at `0xC0000`, which
  may lose pairings; calibration stays (m-bootloader README). **[HW]**
- Not every SMK firmware takes the same update path. ChanceTheMaker's SMK firmware (`SMK-37_9NN`) answers the upgrade
  message by starting its own updater, `ota-SMK-37_930`, which takes only its own kind of package (m-bootloader SPEC
  §11.7). **[HW]**

#### Further reading

From [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) (CC BY-NC 4.0); its README is the landing page, with
the porting steps, the list of ports and their upstream pull requests, a table of the flash ranges a port must never
write, and a contents table.

- [01-hardware.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/01-hardware.md): the SMK-37 datasheet
  against the FM-1, with the key, button, encoder, mux and LED tables.
- [02-update-and-recovery.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/02-update-and-recovery.md):
  update protocol, package container, full backup, recovery and return to stock (read the calibration warning
  above first).
- [05-reverse-engineering.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/05-reverse-engineering.md):
  how the facts were obtained, with public tools.
- [07-develop-for-both.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/07-develop-for-both.md) and
  [08-pitfalls.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/08-pitfalls.md): one source for both
  boards, and what went wrong in earlier ports.
- [10-smk37-to-fm1.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/10-smk37-to-fm1.md): the reverse
  port, a firmware made for the SMK getting an FM-1 target.

The kit disagrees with itself on two points: its hardware map gives the screen's SPI clock as `BAUD` 4, about 12 MHz,
verified, while 10 §5 speaks of "the SMK's 20 MHz LCD clock"; and the pad LED reset (36 or about 250 zero bytes,
above). Its recovery section (02 §5) says no rescue dongle had been tried on an SMK; since then M-Unbricker reports
reviving units in both directions ([Recovery](#wiki-recovery)).

#### Sources

- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §4.2, §5.5, §8, §11.6,
  §11.7, README and [docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md)
  (eb4f2c1); [v3.0 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0).
- [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) (genkigenki; CC BY-NC 4.0, per its `LICENSE`) at
  `54252ff` (2026-10-17): README, `docs/01-hardware.md` §1–§11, `docs/02-update-and-recovery.md` §1–§6,
  `docs/05-reverse-engineering.md` §2, `docs/06-mapping-patterns.md` "TRS jack: MIDI out", `docs/07-develop-for-both.md`,
  `docs/08-pitfalls.md`, `docs/10-smk37-to-fm1.md` §5.
- [smk37_open](https://github.com/m-vave/smk37_open) `app/version.h`, `app/board/scan.c`, `sdk/Package.cs`,
  `sdk/WebUpdate.js` (b2d6bcb); [FM1 Open](https://github.com/m-vave/fm1_open) `app/board/lcd.inc` (4c7496d),
  [fm1_open#11](https://github.com/m-vave/fm1_open/issues/11).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) README (fdd709f), [PR #30](https://github.com/hugelton/felucca-bsp/pull/30).
- [M-Unbricker](https://github.com/jvitkauskas/m-unbricker) README (204f88d).
- [smk37_open](https://github.com/m-vave/smk37_open) README.
- [r/MVaveFM1 thread](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/).

<sub>Source page: [SMK-37.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/SMK-37.md)</sub>

---

<a id="wiki-boot-chain-and-bootloaders"></a>

### Boot Chain and Bootloaders

#### From power-on to your code

```
mask ROM ──> bootloader ("uboot.boot", flash 0xA0, runs from RAM at 0x01C02000)
               │  sets clocks, reads the flash directory, sets up XIP decryption and the cache
               ├──> your app at 0x02000120 (XIP)                 normal start
               └──> staged update loader at 0x01C0A800 (RAM)     if an update record is pending
```

1. **The mask ROM** reads the flash header at offset 0, finds the boot container at `0xA0` (decoded with the fixed
   key `0xFFFF`), loads its payload to `0x01C02000` and jumps to it. **[RE] [HW]**
2. **The bootloader** (JieLi calls it the SPL or `uboot.boot`) sets the clock, reads the app directory, programs
   the SFC and the XIP key, invalidates the cache and starts the app at `0x02000120`. If an update record is
   pending, it starts the staged update loader instead. **[RE] [CODE]**
3. **Your app** starts with the clock, cache and XIP as the bootloader left them. Everything else (stacks, `.data`,
   `.bss`, vectors, peripherals) is yours to set up. **[CODE]**

The full contract, with every field, is in
[m-bootloader's SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §4–§6. It is the most
complete public description of the FM-1's boot path. m-bootloader no longer calls itself "clean room" (since
2026-11-13, commit [207cc85](https://github.com/jvitkauskas/m-bootloader/commit/207cc85)): it calls itself an
"independent reimplementation", written from a specification that was made by studying JieLi's bootloader. How the
two sides were kept apart, and where that was not strict, is in its
[docs/PROVENANCE.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/PROVENANCE.md).

#### The bootloaders you will meet

| Bootloader | Licence | Notes |
| --- | --- | --- |
| M-VAVE's stock V15 (`FM-1_015`): JieLi's AC79 SDK 1.1.9 `uboot.boot` | see below | Hands the app 360 MHz (clock select 6, from the second PLL). No keys, no menu. Checks only the file table, not the firmware. The SMK-37's stock 016 carries this same file. **[HW]** Most community packages, including Felucca's, carry an SDK `uboot.boot` in their head ([Firmware Package Format](#wiki-firmware-package-format)). |
| M-VAVE's stock V16 (`FM-1_016`): JieLi's AC79 SDK 1.2.13 `uboot.boot` | see below | Its `isd_config` asks for **320 MHz**: clock select 2, from the 480 MHz main PLL, with the second PLL left off, so HSB 160 MHz and LSB 53.3 MHz. It also sets the I/O supply to 3.2 V, which lasts only until the firmware sets its own. It is the same file as FM1 Open's `sdk/tools/pack/uboot.boot`. **[HW]** |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader) | MIT | Version 3.0 (2026-11-22), rewritten in Rust; it does what 2.4 does. **REC** at power-on: download mode. **PLAY** at power-on: a menu with SD card (with a card mod), Boot app or Boot anyway (once, past a bad checksum), Download mode and **MIDI mode** (install from a browser over USB MIDI, below). The menu opens by itself in MIDI mode when the firmware fails its check (`APP BAD CRC`, `APP INCOMPLETE`, `APP NOT FOUND`). Checks every firmware file's checksum before starting it. Tested on FM-1 and SMK-37 Pro. Details below. |
| fm1-bootloader | (withdrawn) | A C restructuring of the SDK's stock bootloader, from a byte-identical reconstruction. **Withdrawn by its author** (the repository returns "not found", checked 2026-11-26): it is derived from JieLi's code, and whether the SDK's Apache-2.0 licence covers JieLi's bootloader binary is "not certain" (m-bootloader `docs/PROVENANCE.md`, [cfa70fa](https://github.com/jvitkauskas/m-bootloader/commit/cfa70fa), 2026-11-13). |

The two stock rows come from m-bootloader's
[docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md)
([121cfbe](https://github.com/jvitkauskas/m-bootloader/commit/121cfbe)): boot probes on one FM-1 (Puya flash)
on 2026-11-14 and 2026-11-21, and the packages' boot areas. The firmware's own clock, set after the bootloader, is
not measured there ([Clocks and Power](#wiki-clocks-and-power)).

**The stock bootloader's licence: two readings.** M-VAVE's FM1 Open lists `uboot.boot`, `ota.bin`,
`cfg_tool.bin`, `boot-config.bin` and the V15 package as "distributed by M-VAVE under the Apache License, Version 2.0"
([THIRD_PARTY.md](https://github.com/m-vave/fm1_open/blob/4c7496d/THIRD_PARTY.md) at 4c7496d). m-bootloader's
provenance notes say JieLi ships the bootloader only as a binary in an Apache-2.0 SDK, "without source or terms of
its own", and that whether that licence covers the binary "is not certain". Both are statements by the projects,
not legal advice.

**Installing an official M-VAVE update, or a firmware whose package carries the stock bootloader, puts the stock
bootloader back** (m-bootloader README; Baud Girl's installer does it too). **[HW]** M-VAVE's own V15 → V16 update
through M-UPGRADE did this on an FM-1 (m-bootloader
[v3.0 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0), 2026-11-22), and the probes above
read V16's bootloader on a unit running V16. So **an official V16 install brings the V16 bootloader and its
320 MHz set-up**; going back to V15 brings V15's. Felucca-family update loaders never write the boot area. If you rely on
m-bootloader's menu, check after each install. SLOOP's installer was seen to keep m-bootloader (SPEC §13).

##### m-bootloader in more detail

- **Two stages.** Stage 0 is the ROM entry and all that download mode needs: power and clock, the key scan, REC. It
  unpacks stage 1 (Upkr-packed) through `0x01C0A800` (SPEC §4.4). Holding REC at power-on "bypasses almost all the
  bootloader code" (its author, [m-bootloader#37](https://github.com/jvitkauskas/m-bootloader/issues/37),
  2026-11-21). **[CODE]**
- **The clock it hands over.** Version 1.2 left the clock at 320 MHz. Since 2.3 it hands the app 360 MHz, as stock
  V15 does: clock select 6, the same PLL, bus and flash-controller values (measured with 2.3 on one FM-1,
  2026-11-14, STOCK-V15-V16.md). The specification now asks for 360 MHz always (SPEC §3.2). **[HW]**
- **The I/O supply.** 2.4 lowered the I/O supply from the chip's 3.5 V at power-on to 3.2 V until the firmware set its
  own; later versions leave it at 3.5 V (README). **[HW]**
- **1.2 over a V16 boot area** stops at its menu with `BAD CONFIG` on every start, as it rejects V16's 320 MHz
  configuration; Boot app still starts the firmware, and 1.3 or later fixes it (README; fm1-base
  [4cc3781](https://github.com/charlesvestal/fm1-base/commit/4cc3781)). **[HW]**
- **No more "wipe user data".** Version 2.4 (2026-11-13) removed the menu's Wipe user data item
  ([2e7a96b](https://github.com/jvitkauskas/m-bootloader/commit/2e7a96b)): firmwares keep their settings in
  different places, so erasing the declared areas could make things worse. Use the firmware's own reset, or restore
  a backup.
- **MIDI mode** answers as `ota-FM-1_900` (`ota-SMK-37 Pro_900`) on USB `1209:0002` "FM-1 Update", writes only
  `[0x4000, size)`, erases `0x4000` first and writes it last, and also answers read-only host commands (backup over
  MIDI, RAM apps). See [Update Protocol and Installers](#wiki-update-protocol-and-installers) and [Recovery](#wiki-recovery).
- **The SD card item** loads and runs `/MBOOT/MENU.BIN` from a microSD card on the panel's SPI1, with a card mod
  (SPEC §11.5); it touches the card only while the menu is open.
- **The newer flash (UC25HQ80, `0xB36014`).** The sources disagree; see [Open Questions](#wiki-open-questions). The README's
  warning was removed on 2026-11-23 ([eb4f2c1](https://github.com/jvitkauskas/m-bootloader/commit/eb4f2c1)); asked
  whether 2.4 had been tested on that chip, the author answered "Yes" (m-bootloader#37, 2026-11-21); the
  [v3.0 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0) list "the UC25HQ80" under
  "Not tested"; M-Flasher's install dialog still says such units "have had little testing with m-bootloader"
  (`web/app.js` on main, 2026-11-26). **[?]**

#### What your app should do at start

From Felucca-family firmware and felucca-bsp. **[CODE]**

1. Mask interrupts, set the stack pointers, copy `.data` and any RAM code from flash, clear `.bss`.
2. Read and keep the **reset reason** first thing (P33's reset source: power-on, watchdog, VDDIO low, long press,
   soft reset).
3. Arm the **watchdog** early, and feed it from the main loop.
4. Put the **clock** and the **supply voltages** back to stock ([Clocks and Power](#wiki-clocks-and-power)).
5. Set up the interrupt table (all 128 vectors to a fatal stub first) and the hardware guards ([Debugging](#wiki-debugging)).
6. Count boots in a `NOINIT` area: if the firmware crashes twice during start-up, come up in a **safe mode** with
   no audio and USB on, so the user can install something else. Felucca-family firmwares do this.
   **Make that record `volatile`** (or otherwise keep the compiler from shrinking it). In felucca-bsp's `hwtest`
   example, a `static` record in `.noinit` that was only ever given its magic word was shrunk by the compiler to
   1-bit flags. Whatever RAM V15 or V16 left behind then passed for a valid record, and the first boot after an
   install landed in download mode, 3 of 3 times from V15 and 2 of 2 from V16
   ([felucca-bsp#17](https://github.com/hugelton/felucca-bsp/issues/17), hellsend 2026-10-28, charlesvestal
   2026-10-31; fixed in [14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd)). fm1-base's and
   Felucca-based firmwares' guards are globals and were checked to be kept whole. **[HW]**
7. Only then: the screen, the inputs, the audio, USB.

#### Leaving your app

| To | How | Tag |
| --- | --- | --- |
| Reboot | chip reset through P33 (`P3_PR_PWR` bit 4) | [CODE] |
| ROM download mode | write `usb_update_mode\0` (16 bytes) at `0x01C7FD80`, then a software reset (power control `0x10000` bit 4). Don't jump into the ROM directly. | [HW] |
| The update loader | write the 112-byte `UPDATA_PARM` record at `0x01C7FD88` (and its copy in flash), then reset: the bootloader starts the staged loader | [CODE] |

Stop the audio DMA before any of these ([Audio Output](#wiki-audio-output)).

**Put the clock back first** if your firmware raised it. A soft reset keeps the PLL, so the bootloader, the update
loader or the ROM would start above stock. felucca-bsp's `fm1_clock_restore()` does this, and fm1-base calls it
before every reset and update ([d61bfcb](https://github.com/hugelton/felucca-bsp/commit/d61bfcb), `chip/fm1_clock.h`;
fm1-base `device/main_fm1.c` `enter_uboot`). **[CODE]**

#### Sources

- [m-bootloader](https://github.com/jvitkauskas/m-bootloader) README and SPEC.md §3.2, §4, §6, §7, §11.5, §11.6, §13
  (at [eb4f2c1](https://github.com/jvitkauskas/m-bootloader/commit/eb4f2c1), 2026-11-23);
  [docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md) (121cfbe,
  2026-11-21); [docs/PROVENANCE.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/PROVENANCE.md) (207cc85,
  cfa70fa); release notes [v2.4](https://github.com/jvitkauskas/m-bootloader/releases/tag/v2.4) and
  [v3.0](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0);
  [m-bootloader#37](https://github.com/jvitkauskas/m-bootloader/issues/37) (2026-11-21).
- [M-Flasher](https://github.com/jvitkauskas/m-flasher) `web/app.js` (main, 2026-11-26).
- M-VAVE's [FM1 Open](https://github.com/m-vave/fm1_open) `THIRD_PARTY.md` (4c7496d).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) issue #17, commits 14610bd and d61bfcb (MPL-2.0);
  [fm1-base](https://github.com/charlesvestal/fm1-base) `device/main_fm1.c` (3039770), commit 4cc3781.
- [FM-1-RE architecture](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) §3.
- Felucca's start-up and its derivatives' (GPL-3.0-only). Since Felucca 1.7.0 the hardware layer is the
  felucca-bsp submodule: `chip/fm1_sys.h`, `chip/crt0.S` there (MPL-2.0); older forks keep `hal/fm1_sys.h`.

<sub>Source page: [Boot-Chain-and-Bootloaders.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Boot-Chain-and-Bootloaders.md)</sub>

---

<a id="wiki-firmware-package-format"></a>

### Firmware Package Format (.fwsc)

The `.fwsc` file that M-VAVE's updater and the community installers send. This page describes it as Felucca's
open package builder writes it (`tools/fm1pkg_make.py`, GPL-3.0-only; the same in felucca-bsp's `tools/fm1pkg.py`,
MPL-2.0). M-VAVE's own packages have the same structure (FM-1-RE).

**All integrity checks in the format are CRC16 (polynomial 0x1021, initial value 0).** **[CODE]**

**A name to ignore.** FM-1-RE calls this CRC `jl_crc16` and names it "CRC-16/CCITT-FALSE", whose initial value is
`0xFFFF` ([`io/11-ota-protocol.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md), "Known open
items"). M-VAVE's own files say initial value 0, which is CRC-16/XMODEM: in the stock V13 package as FM-1-RE unpacked it,
the stored CRCs of the `uboot.boot`, `isd_config.ini` and `app_dir_head` entries, and both CRCs in the header of the
stock `ota.bin` (`analysis/device/ota-loader/ota_stock.bin`), match with 0 and not with `0xFFFF` (this wiki's check,
2026-11-26, with Python's `binascii.crc_hqx`). felucca-bsp's `tools/fm1pkg.py` and `fm1_install.py` and m-bootloader's
`tools/bankcb.py` all start from 0. So FM-1-RE's name is off, not the algorithm. **[RE] [CODE]**

#### Layers, outside in

```
.fwsc
 └─ the identity: one marker byte after each of the first 20 blocks of 0x2F bytes
     └─ UFW container ("AC791N"): a 0x40-byte header, a file list, the files
         ├─ flash.bin   (type 0)   the flash image, 0x93000 bytes
         │    ├─ head [0, 0x4000): flash header, JLFS directory, uboot.boot at 0xA0, isd_config (chip key)
         │    └─ app area 0x4000..: app_area_head, app.bin, cfg_tool.bin, region descriptors, cfg/eq_cfg_hw.bin
         │                          all SFC-encrypted with the chip key
         └─ ota.bin     (type 100) the update loader
```

##### The identity

The package's model and version (for example `FM-1_900`) is hidden in the file: after each of the first 20
blocks of `0x2F` bytes comes one marker byte, `(char + i + 1) & 0xFF` for character `i`, or `0x7D` for none.
Strip the 20 marker bytes and you have the "logical image" that the device reads during an update. **[CODE]**
Not every package uses 20: M-VAVE's stock SMK-37 Pro V16 package uses **36** marker slots; the Elite's and SMK37 Open's
use 20 (SMK37 Open `sdk/WebUpdate.js`, b2d6bcb). **[CODE]**

```python
# from Felucca's tools/fm1_install.py (GPL-3.0-only)
def product_of(raw):
    return "".join(chr((m - i - 1) & 0xFF) for i in range(20) if (m := raw[i * 0x30 + 0x2F]) != 0x7D)
```

Installers compare the package's model (the part before `_`) with what the running device reports. Identities
seen: `FM-1_…` (stock and many open firmwares), `ota-FM-1_900` (Felucca's loader answering). M-VAVE's FM1 Open
releases are `FM-1_8000012` to `FM-1_8000014` (V12–V14, `app/version.h`); its packager takes only `FM-1_8` and six
digits, and its web updater also accepts the names `FM1_OFFICIAL_OPEN` and `FM1_COMMUNITY_nn`
(`sdk/WebUpdate.js` line 58, 4c7496d). SMK37 Open uses `SMK-37 Pro_8000001` and `SMK-37 Elite_8000001`. **[CODE]**
The full list, and M-UPGRADE 3.11's limit of three digits, are in
[Update Protocol and Installers](#wiki-update-protocol-and-installers).

##### The UFW container

A 0x40-byte header (CRC16 of the header and of the file list, the total size, the file count, the chip name
`AC791N`), then one 0x50-byte entry per file (type, index, CRC16, offset, size, padded size, name at +0x40),
each encrypted with JieLi's ENC stream cipher (key `0xFFFF`). Files start on 0x100-byte boundaries. **[CODE]**

##### The flash image

- **Head** (`[0, 0x4000)`): a 32-byte flash header with JieLi's SDK default values; JLFS directory entries for
  `uboot.boot`, `isd_config.ini`, `app_dir_head` and `key_mac`; the SDK's bootloader at `0xA0`; an `isd_config`
  blob that decodes to the chip key. Each 32-byte header and entry is ENC-encrypted with `0xFFFF`. **Felucca's
  update loader never writes the head; M-VAVE's does** (an official V15 → V16 update replaced m-bootloader with the package's stock bootloader:
  [Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders)).
- **App area** (`0x4000`…): an `app_area_head` entry, then entries for `app.bin` (padded to the full slot,
  `0x8DFBC` bytes), `cfg_tool.bin`, region descriptors (VM, protection range, BTIF, USR), and a nested `cfg`
  directory holding the SDK's default `eq_cfg_hw.bin`. The whole area is encrypted with the **SFC cipher**: ENC
  per 32-byte block, the key mixed with the block address (`key ^ (offset >> 2)`), with the chip key.

**M-VAVE's V15 and V16 differ in size.** **[CODE]** From the values Felucca's installer pins for the unmodified files
(`web/fm1pkg.js`, [5044cce](https://github.com/hugelton/Felucca/commit/5044cce), 2026-11-15):

| | V15 (`FM-1_015`) | V16 (`FM-1_016`) |
| --- | --- | --- |
| `.fwsc` size, SHA-256 | 699,956 B, `db1642b2…` | 718,196 B, `d017fb65…` |
| `flash.bin` size | 602,112 B (`0x93000`) | 692,224 B (to `0xA9000`) |
| `app.bin` in `flash.bin` | at `0x4120`, `0x8DFBC` B | at `0x4140`, 597,928 B |
| `ota.bin` | 19,969 B | 19,969 B |

V16's package also carries a 5-byte `farg.cfg` whose purpose is unknown (m-bootloader `docs/STOCK-V15-V16.md`).
**[RE]**

##### The update loader (`ota.bin`)

**[RE]** M-VAVE's `ota.bin` (19,969 bytes; the same in V13 and V14), as FM-1-RE checked it byte by byte
([`io/11-ota-protocol.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md), "Known open items",
"ota.bin container format"):
- an outer 32-byte header: header CRC, data CRC (over the rest of the file), data offset `0x20`, data length `0x4DE1`,
  the name `usb_hid_ota.bin`;
- an inner boot header: its own two CRCs, the image size `0x5B1C`, the load address **`0x01C0A800`**, the same name;
- six **LZ4 block** chunks that share one dictionary, decompressing to 4 KiB each (the last `0xB1C`). The inner data CRC
  covers the decompressed image.

The bootloader decompresses it to `0x01C0A800` and starts it ([Update Protocol and Installers](#wiki-update-protocol-and-installers)).

##### More entries: resources and extra regions

felucca-bsp's loader (fm1-base builds) knows two more entry types. Both are written **after** the app, and a failure
in them never fails the install. **[CODE]**
- **Type 101, `res.bin`**: an app's resource region, with its flash address at offset `0x14`, "as Melodee's". It is
  kept when the flash already holds it whole, left alone over saves, and written only in whole sectors of the data
  area ([18eadad](https://github.com/hugelton/felucca-bsp/commit/18eadad), 2026-11-13). So a host that serves only
  the package (The Firmware Hub, M-UPGRADE) brings the app's resources too.
- **Type 102, extra regions**: an app's read-only data outside the app and data areas (fm1-base
  `tools/fm1pkg_make.py --extra`), each written first sector last
  ([d5e5d90](https://github.com/hugelton/felucca-bsp/commit/d5e5d90), 2026-11-26).

A firmware may also ask for a bigger app area, ending up to `0xE0000` instead of `0x93000` (felucca-bsp `FL_APP_END`,
[13e4c44](https://github.com/hugelton/felucca-bsp/commit/13e4c44); fm1-base `app_end`, whose README gives `app.bin`
up to 823,228 bytes at `0xCE000`). fm1-base's loaders erase an older app's code above their own end; Felucca's and
M-VAVE's loaders don't (fm1-base README, "A bigger app slot"). **[CODE]**

##### Ciphers

```python
# from Felucca's tools/fm1pkg_make.py (GPL-3.0-only)
def enc(buf, off, size, key=0xFFFF):          # JieLi ENC stream cipher, in place
    for i in range(size):
        buf[off + i] ^= key & 0xFF
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xFFFF

def sfc(buf, off, size, base, key):           # SFC cipher: ENC per 32-byte block
    for i in range(0, size, 32):
        enc(buf, off + i, min(size - i, 32), key ^ ((off + i - base) >> 2))
```

The chip key on known FM-1s is `0x980F`. **[HW]**

#### The SDK files inside

Three files come from JieLi's AC79 SDK (Apache-2.0): `uboot.boot` (the bootloader), `cfg_tool.bin` and
`cfg/eq_cfg_hw.bin`. Two `uboot.boot` versions are in use: SDK 1.1.9's in FM-1 V15 and the SMK-37's 016, SDK
1.2.13's in FM-1 V16 and FM1 Open's kit ([Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders)). On the licence
of these binaries, see the same page. Open projects don't commit them; the build reads them from an SDK checkout and some check
them by SHA-256. Because the SDK's `uboot.boot` is in the head, **installing a full package with a stock head puts
the stock bootloader back** where the installer writes the head. The Felucca loader writes only the app area.

#### Tools that read or write packages

- Felucca / felucca-bsp: `fm1pkg_make.py` / `fm1pkg.py` (build), `fm1_install.py` (install).
- [jl-misctools](https://github.com/kagaimiq/jl-misctools): JieLi container utilities.
- [FM-1-RE](https://github.com/AL-255/FM-1-RE): unpacked stock V13 and V14 packages and their metadata
  (`firmware-images/`), and `scripts/extract_ota_loader.py`, which checks and unpacks the stock `ota.bin`.
- [M-Flasher](https://github.com/jvitkauskas/m-flasher): installs M-VAVE's `.fwsc` through download mode and
  shows a flash map of what will change. **[HW]** It installs community packages too: DUB-1's `.fwsc` went on
  at the first try over SHRUB v1.29 on a UC25HQ80 unit (`download-mode`, then FLASH FIRMWARE), and back to
  stock V15 the same way (fm1-dub#14). M-UPGRADE (3.11.1211, macOS) refuses a community package: "Invalid OTA
  firmware: missing or incomplete model, version, or metadata".

#### Sources

- Felucca's `tools/fm1pkg_make.py`, `tools/fm1_install.py` (GPL-3.0-only, © Leo Kuroshita).
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §5;
  [docs/STOCK-V15-V16.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/STOCK-V15-V16.md) (121cfbe).
- Felucca's `web/fm1pkg.js` (commit 5044cce).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) commits 18eadad, d5e5d90, 13e4c44 (MPL-2.0);
  [fm1-base](https://github.com/charlesvestal/fm1-base) README "A bigger app slot" (3039770).
- M-VAVE's [FM1 Open](https://github.com/m-vave/fm1_open) `sdk/WebUpdate.js`, `app/version.h` (4c7496d);
  [SMK37 Open](https://github.com/m-vave/smk37_open) `app/version.h`, `sdk/WebUpdate.js` (b2d6bcb).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL): [architecture](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) §2;
  [`docs/io/11-ota-protocol.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md) ("Known open items");
  `firmware-images/v13/raw_fw/FM-1.fwsc_unpack/decrypted.bin` and `analysis/device/ota-loader/ota_stock.bin` (the CRC check).
- felucca-bsp `tools/fm1pkg.py`, `tools/fm1_install.py` (MPL-2.0); m-bootloader `tools/bankcb.py` (MIT): the CRC16's initial value.
- [fm1-dub#14](https://github.com/sbegueria/fm1-dub/issues/14): M-Flasher and M-UPGRADE with DUB-1's package (2026-11-22).

<sub>Source page: [Firmware-Package-Format.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Firmware-Package-Format.md)</sub>

---

<a id="wiki-update-protocol-and-installers"></a>

### Update Protocol and Installers

How a firmware gets onto an FM-1 over a plain USB cable, without download mode. This is the path every
"install from the browser" page uses.

#### The protocol (M-UPGRADE's)

The protocol was reverse-engineered from M-VAVE's updater and stock firmware
([FM-1-RE OTA protocol](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md)), and is
implemented by Felucca's update path (`src/ota.c`, `loader/`, `tools/fm1_install.py`, `web/fm1ota.js`).

**Framing [CODE]:** SysEx `F0 pack7(00 59 cmd len24 body chk) F7`. `pack7` packs 8-bit bytes into 7-bit bytes,
least significant bit first. The checksum is the complement of the byte sum over the body.

**The device pulls the package; the host only answers.** **[RE] [CODE]**

**[RE]** The read messages in more detail (resource hub §4.3, from FM-1-RE's protocol notes): on the wire a
request or answer starts `F0 00 32 41 41` (the packed form of `00 59 30`); `f1`, `addr` and `len` are 32-bit
little-endian values sent as four 7-bit groups; `len` carries `(length << 4) | flash type`; in a request `f1` is 0,
in an answer `f1 = length >> 4`. The answer's data is followed by a checksum byte,
`~(flash type + sum(data) + sum of the 4 address bytes + sum of the 3 length bytes) & 0xFF`. The final
"success?" request is address `0xF0000000`, length 8; the host answers `"success\0"`.

**FM-1-RE has since corrected that reading for answers of odd lengths** ([`io/11-ota-protocol.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md),
"Read-request / data-response framing"). Build the whole message first, then pack it: `00 59 30`, a 24-bit body length
(8 for a request, data length + 8 for an answer), the flash type, the 32-bit address, the 24-bit requested length, the
data, and the checksum (the complement of the sum from the flash type to the end of the data). The fixed
`00 32 41 41` start only happens to give the right length for aligned blocks. **[RE]** **The device drops an answer
whose declared length is wrong**: body length + 7 must equal the unpacked length. In a stock V15 install, the loader's
last request was for 481 bytes; the old builder declared 488 instead of 489, the answer was dropped, and the install
stalled. Declaring 489 fixed it (FM-1-RE [`io/12-v15-reflash-proof.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/12-v15-reflash-proof.md),
one unit, 2026-09-04). **[HW]** Felucca-family installers build the length from the data
(`fm1_install.py`), so this trap is for new hosts.

1. **Handshake.** The host asks for the identity (cmd `0x11`); the device answers with a string like `FM-1_900`
   (model, underscore, version) in a 27-byte body. The installer checks the model against the package's
   ([Firmware Package Format](#wiki-firmware-package-format)). Identities and their pitfalls: [below](#package-identities).
2. **Upgrade.** The host sends `F0 22 24 35 7F F7`.
3. **Step 1, the running firmware.** It asks for parts of the package with read requests (cmd `0x30`: an address
   in the logical image and a length, up to 512 bytes), checks them, and **stages the package's update loader**
   in a spare flash area (Felucca uses `0xE0000`). It then asks "success?" (`0xE0000000`). Only after the host
   confirms does it write the update record (`UPDATA_PARM`: in flash near the staging area, and at RAM
   `0x01C7FD88`) and reset. **Nothing is committed before the host's "success"**; any failure erases the staging
   area and the firmware carries on.
4. **The bootloader** sees the record and starts the staged loader from RAM (`0x01C0A800`).
5. **Step 2, the loader.** A small RAM program (Felucca's answers as `ota-FM-1_900`, USB `1209:0002`) reads the
   whole package again with read requests and writes the app area, then reports (`0xF0000000`) and restarts.
6. **Check.** The installer waits for the device to come back and reads its identity again.

Felucca's loader writes only `[0x4000, 0x93000)` and the update-record area, **never the head** (the
bootloader). It runs with interrupts off, polling USB at ~2 kHz and feeding the watchdog. **[CODE]** felucca-bsp's
loader (used by fm1-base) can also write a bigger app area, up to `0xE0000`, for a firmware that asks (`FL_APP_END`,
[13e4c44](https://github.com/hugelton/felucca-bsp/commit/13e4c44), 2026-11-21), and an app's resource and extra regions
after the app ([Firmware Package Format](#wiki-firmware-package-format)). **M-VAVE's own loader does write the head**: an
official V15 → V16 update replaced m-bootloader with the stock bootloader from V16's package
([Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders)).
**[HW]**

**Where the loader is staged differs.** Felucca-family firmwares stage it at `0xE0000`. **M-VAVE's V15 stages it
at `0xE6000`**: a flash read after V15 installed TransitFM1 showed TransitFM1's loader there and `0xE0000…0xE4FFF`
erased (TransitFM1 `docs/SAFETY.md`, 2026-10-17). **[HW]** A firmware's rescue code that looks for a staged loader
only at `0xE0000` won't find V15's.

m-bootloader's SPEC §11.7 ([f1b6863](https://github.com/jvitkauskas/m-bootloader/commit/f1b6863), 2026-11-06) gives
the rule, found by offering packages that differ in one field: **[HW]**
- Stock firmware stores `ota.bin` so that it **ends where its update record begins**: `0xE7F00` on FM-1 V15
  (`0xBEF00` on the SMK-37's 016), with 20,224 bytes reserved before it. (A loader of about 8 KiB then starts near
  `0xE6000`, as TransitFM1 saw.)
- **V16 takes the place from the package's `VM` record** when the package has a `flash.bin`: it stores the loader to end
  `0x3000` below the end of the listed `VM`. With no `flash.bin` it used its own `VM` and ended at `0xD7000`; with one
  listing `VM` at `0x93000` + `0x56000` it ended at `0xE6000`, inside V16's own `SEQ64` area. Listing `VM` as zero stored
  nothing on V16, and on V15 reached `0xEA000`, over `BTIF`. So a package's region table decides where V16 writes.
- **What M-VAVE's firmware checks in `flash.bin` before it stages anything** (a refusal writes nothing): at `+0` a flash
  header with a correct CRC, file-system version `0x10`, block alignment 16, and `0.01` at `+4` and `AC791N_STORY` at
  `+16` as stored; a boot-area record named `app_dir_head`; and at `+0x4000` valid `app_area_head` and `VM` records.
  It is not the size.
- **Felucca-family firmware** (SLOOP, ChoralRoot, Melodee) stores an updater other than M-VAVE's only if the package
  lists a `flash.bin` and has the mark `FELUCCA-LOADER-1` among the first literals of its stream
  ([e1f4db7](https://github.com/jvitkauskas/m-bootloader/commit/e1f4db7)). **[CODE]** Felucca's own `fm1_install.py`
  looks for the same mark (`LOADER_MARK`). For M-VAVE's loader, which rewrites the head, Felucca checks the head: before
  1.7.0 it had to equal Felucca's own (an install of FM1 Open V14 stopped "after 2 requests", error `-5`); since 1.7.0 it
  accepts any well-formed package whose boot area the FM-1 can boot
  ([Felucca#296](https://github.com/hugelton/Felucca/issues/296), 2026-10-28;
  felucca-bsp [afd83ed](https://github.com/hugelton/felucca-bsp/commit/afd83ed)). **[CODE]**

##### M-VAVE's side, from FM-1-RE

FM-1-RE studied the stock update path on V13 and V14, and installed V15 with its own client. Its code addresses need
`0x120` added ([Memory Map](#wiki-memory-map)).
- **M-VAVE's loader** enumerates as `4D4A:4155` and answers `ota-FM-1_015`; the normal firmware is `4C4A:C755`
  (`io/12-v15-reflash-proof.md`, one unit, 2026-09-04). **[HW]**
- **M-UPGRADE's timing** (its update worker, decompiled): it waits 2,000 ms after each upgrade command before reading
  requests, gives each receive 8,000 ms, and keeps the MIDI port open 3,000 ms after answering `0xE0000000`. It sends
  no keep-alive (`io/11-ota-protocol.md`, "Terminal signals and timing"). **[RE]**
- **The loader's finish.** M-VAVE's loader asks "success?" (`0xF0000000`) at most four times and goes on even if no
  answer matches; it then resets the chip. The stock `isd_config` has `UPDATE_JUMP=0`, the SDK's normal reset path,
  not a jump into the ROM ([`TODO_aug2.md`](https://github.com/AL-255/FM-1-RE/blob/main/TODO_aug2.md), "The stock
  loader maps to the SDK `updata_mode` framework"; `analysis/device/ota-loader/finish-gates.md`). **[RE]**
- **The firmware refuses repeats too**, not only M-UPGRADE. V13 refused to stage a package whose `cfg` entry header
  equalled the one stored. Changing one padding byte got past that check, but a second, unidentified check still
  stopped the modified packages (`io/11-ota-protocol.md`, "Known open items", 2026-07-21). **[HW]**
- **Downgrades are host policy, at least partly.** A V15-derived test build that reported `FM-1_016` went back to stock
  V15 through the normal protocol (`io/12-v15-reflash-proof.md`), and a bundled M-UPGRADE log shows V10 installing
  `FM-1_008`. **[HW]**
- **Forcing another loader in through step 1** worked only up to 19,456 bytes (`0x4C00`) of loader. In that test set,
  sizes that were not a multiple of 512 bytes were refused, and longer payloads read back stale at the tail. The stock
  loader is 19,937 bytes, so this limit is for replacement loaders, not stock updates
  ([`ota-loader-shrinking.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/ota-loader-shrinking.md), modified
  packages, one unit, 2026-07-21). **[HW]** The loader's own format: [Firmware Package Format](#wiki-firmware-package-format).

##### The order of the write, and the unprotected window

**[CODE]** V15, Felucca and most custom firmwares write the app area in address order. Once the first sector
(`0x4000`, where the bootloader jumps) is rewritten, no rescue code is left on the unit, so almost the whole
one-to-two-minute write is unprotected: a pulled cable or a flat battery can leave the FM-1 dark.

ChoralRoot's **boot stub** (flash `0x4120…0x4FFF`, documented in its `docs/BOOT-SAFETY.md`) and the loaders that
use it reverse this: the stub checks the firmware before starting it and starts update mode if the write was cut
off, and the loader writes the new firmware's **first sector last**. [TransitFM1](https://github.com/Quixotic7/TransitFM1)
carries the same stub, byte for byte, and measured on the host (power cut after every erase and every programmed
page, the real stub code judging the flash) that only the final sector, about 0.1 s, stays unprotected when
leaving for a stub-less firmware such as V15, and none between stub-carrying firmwares (its README, 0.1.3). **[CODE]**

**[HW]** Without a boot stub, the stock bootloader alone does the same when the first sector is blank. A cut
install that had already rewritten `0x4000` left a half-old, half-new app that the bootloader **started** (the
mixed app crashed; 2026-10-31, DUB-1 1.5.0 beta 1). DUB-1's update loader since 1.5.0 erases `0x4000` first (as
soon as any sector differs) and writes it last: a deliberate cut at about 35% (cable out and power off together,
2026-11-23) left `0x4000` erased; at power-on the bootloader ran the staged loader from the update record in
flash, which was back on USB as "Felucca Update" about 7 s later, and the installer resumed and finished. One
power cut, one unit (a Puya flash): the bootloader's rule (a blank app start: the flash update record) seen once.
DUB-1's loader also keeps the RAM update record armed while it writes, with a start counter (3 tries), so a reset
of the loader itself comes straight back (host-tested only).

A unit that comes back in update mode shows three short flashes of the key lights and a black screen, and
enumerates as `ota-FM-1` ("Felucca Update"). **Don't power-cycle it twice in a row in update mode**: a second
arrival with no normal boot in between drops into the ROM's USB boot (TransitFM1 README). **[CODE]**

m-bootloader's MIDI mode does the same (`0x4000` erased first and written last; SPEC §11.6). **[CODE]**

An update cut off by the FM-1's own flat battery can leave a unit with no USB device at all: the half-written
firmware hangs before its own safety code runs, and the bootloader does not fall back to the update loader at
power-on. Only a USB_KEY dongle helps then ([Recovery](#wiki-recovery); MvaveFM1Unbricker README). **[HW] [?]**

##### The fast install (felucca-bsp's loader)

**[HW]** felucca-bsp's loader, from Henri David's pull request
[felucca-bsp#26](https://github.com/hugelton/felucca-bsp/pull/26) (merged 2026-11-05 as 028f5c1 and others), can write
only the sectors that changed, with 4 KiB reads, and resume a cut-off install:

1. Before step 2's upgrade message, the host sends **cmd `0x31`** with body `[1, 4096 as 16-bit LE]` (version 1, its
   largest read). A loader that knows it answers with its own read size. No answer within 0.5 s: the classic install.
2. The loader reads a **sector table** at `0xD0000000` + `flash.bin`'s offset: per 4 KiB sector, its CRC16 (the UFW's)
   and its CRC-32 (zlib), little-endian, 6 bytes a sector. Combined, the CRC16s must give `flash.bin`'s CRC16, or the
   install is refused (`-12`) before anything is erased.
3. A sector whose two CRCs already match the flash is kept and never sent. The others come as one 4 KiB read each, are
   erased as they arrive, checked, programmed and verified. A cut-off install resumes the same way.
4. The loader reports progress with **cmd `0x32`** `[sectors compared, total]` (16-bit LE each).

Hosts that speak it: felucca-bsp's and fm1-base's `tools/fm1_install.py` and `web/fm1ota.js` (fm1-base
[5ab0a19](https://github.com/charlesvestal/fm1-base/commit/5ab0a19), felucca-bsp
[628cbd0](https://github.com/hugelton/felucca-bsp/commit/628cbd0)), and Optimist's installers. They send no hello for a
package without the Felucca loader mark, so M-VAVE's loader never sees it. Measured on an FM-1: a full install's step 2
in 23.4 s (PR #26); classic 55 s and fast 12 s with nothing changed, and a kill at 21% resumed (charlesvestal,
2026-11-05). On the host, one package took 149 answers and 674,990 bytes, against 2,797 answers and 1,690,475 bytes
the classic way (PR #26).

**Note:** M-VAVE's FM1 Open uses the same command numbers, `0x31` and `0x32`, for something else (below). **[CODE]**

##### Package identities

The identity answered in the handshake (`FM-1_` and a number) tells installers which firmware they talk to.
Numbers seen **[CODE]** (mvave-fm1's development skill, from the resource hub; the projects' sources as linked;
Optimist's `docs/INSTALL-PATHS.md`, 2026-11-21, for Baud Girl, Lunar and Optimist):

| Identity | Firmware |
| --- | --- |
| `FM-1_014`, `FM-1_015` | M-VAVE stock V14, V15 (also answered by TransitFM1, so every installer writes over it) |
| `FM-1_016` | M-VAVE stock V16 (Felucca `web/fm1pkg.js`, 5044cce) |
| `FM-1_020` … `FM-1_098` | Baud Girl |
| `FM-1_099` | m-bootloader's M-UPGRADE installer packages (labelled 099 because M-UPGRADE refuses the version a unit has) |
| `FM-1_5NN` | Lunar |
| `FM-1_700`, `FM-1_720` … `769` | Optimist's own firmware |
| `FM-1_8000012` … `FM-1_8000014` | M-VAVE's FM1 Open V12 to V14 (`app/version.h`; its packager takes only `FM-1_8` + 6 digits) |
| `FM-1_8` + 6 digits | foma built with `"platform": "mvave"` (on the FM1 Open SDK; foma README) |
| `FM-1_900` | SLOOP, ORBIT |
| `FM-1_91N` | Felucca (1.8.x: `FM-1_918`) |
| `FM-1_93N`, `FM-1_97N`, `FM-1_98N`, `FM-1_99N` | sloopDX, zp12, Doom, Dinghy (Dinghy 0.Y: `FM-1_99Y`) |
| `FM-1_982` | OpenIFW-fm1 |
| `FM-1_000` | ORBIT's rescue; Optimist's USB rescue; an fm1-base development build with the default prefix |
| `ota-FM-1_900`, `ota-SMK-37 Pro_900` | Felucca-family update loaders, and m-bootloader's MIDI mode |
| fm1-base: `id_prefix` + `XXYYZZ` | each fm1-base firmware's own scheme (below) |

**fm1-base's scheme** (from its `tools/build.py` and `DESIGN.md` "Build", 3039770): each firmware picks an `id_prefix`
in its `fm1.toml`, `FM-1_` and digits (default `FM-1_0`; the template uses `FM-1_11`). A development build answers the
prefix + `00`; release X.Y.Z answers the prefix + `XXYYZZ`, two digits each. Examples: CTL-1 1.0 `FM-1_6010000`;
RemoteFM1 uses prefix `52`. ("FM-1_0 + 6 digits" in Optimist's notes is the default prefix only.)

**M-UPGRADE 3.11's limit, and the short answer.** M-UPGRADE 3.11 (on m-vave.com since 2026-11-03) accepts an identity
only as a name, `_` and 1 to 3 digits, and refuses the rest as if the unit did not answer: CTL-1 `FM-1_6010000`,
PERF-1 `FM-1_7001608` and FM1 Open `FM-1_8000014` were all refused
([fm1_open#20](https://github.com/m-vave/fm1_open/issues/20), charlesvestal 2026-11-05, open). **[HW]** So felucca-bsp's
`chip/ota.c` (used by fm1-base) answers the plain `0x11` with the name, `_` and the **first three digits only**
(`FM-1_6010000` → `FM-1_601`), and the whole identity only to `0x11` with the one-byte body `01`. fm1-base's installers
ask that way when the plain answer is three digits. The scheme is PERF-1's. Update loaders always answer whole.
**[CODE]** Short answers can collide: PERF-1's would be `FM-1_700`, which Optimist uses too. **[?]**

**Bytes 24–26 of the identity reply** can carry the flash's JEDEC ID (felucca-bsp
[#29](https://github.com/hugelton/felucca-bsp/pull/29), Felucca 1.8.2; 0 = not read). fm1-base tried it and took it
out again on 2026-11-06: The Firmware Hub's installer then found "No FM-1" (it stripped only trailing zeros), while
M-UPGRADE 3.11 and the Felucca-family installers read the text to its first zero
([3ae2a65](https://github.com/charlesvestal/fm1-base/commit/3ae2a65)). **[HW]**

Pick your own identity and keep the `FM-1_` form: installers resume a cut-off install only with loaders they
recognise. There is no registry; check the hub before choosing. **[?]**

##### A firmware's side of the bargain

To be installable by the community's installers, a firmware should:
- answer the identity handshake and the upgrade message;
- run step 1 itself, or hand over to a loader that does (Felucca's `ota.c` takes hooks from the app: send a
  SysEx, get the next SysEx, time, idle, flash erase/program/read, show progress, commit);
- answer the soft key `F0 22 24 35 7D F7` with download mode ([MIDI and USB](#wiki-midi-and-usb));
- offer a way into download mode from the keys, in case its UI or USB is broken (Felucca: OCT− + OCT+ for 5 s;
  fm1-base: REC at power-on; both reset into the ROM's download mode, [Recovery](#wiki-recovery)).

##### Reading the flash over MIDI, and a trap

m-bootloader's MIDI mode and RAM stage answer read-only host commands, in the same frame (SPEC §11.6,
[bced20b](https://github.com/jvitkauskas/m-bootloader/commit/bced20b)): `0x12` (who is answering: `MBOOT`, kind,
chip key, capacity, JEDEC ID, the flash's unique ID, version), `0x23` (read up to 512 bytes of raw flash), `0x24`
(the chip's CRC-32 of a range), `0x25` (load and run a RAM app), and `F0 22 24 35 7E F7` (restart). **[CODE]**

**[HW]** **Stock firmware's update service uses the same frame, and on some versions its `0x21` erases a flash sector
with no check.** The frame's checksum does not cover the command byte, and `0x21` and `0x23` differ by one bit. A host
must send `0x12` first to learn what is answering, and never build these commands from data (SPEC §11.6).

#### Installers

| Installer | Platform | Notes |
| --- | --- | --- |
| M-UPGRADE (M-VAVE) | Windows, macOS | the official updater; refuses the version a unit already has. 3.11 (since 2026-11-03) accepts only identities of 1–3 digits (above). On macOS it rejected the whole scan while a MIDI device with two ports was plugged in ([fm1_open#18](https://github.com/m-vave/fm1_open/issues/18), pfkellogg 2026-11-04) |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader)'s MIDI mode | on the unit | not an installer but a target: browser installers (Felucca's, SLOOP's, Melodee's, ChoralRoot's) install through it, from a phone too; Baud Girl's refuses it (README) |
| Project web pages (Felucca family, fm1-base, …) | Chrome or Edge with Web MIDI SysEx | most common for open firmware |
| `tools/fm1_install.py` (Felucca, felucca-bsp, fm1-base) | Python, mido + python-rtmidi | finishes a cut-off install if the unit is still in update mode |
| [fm1-linux-update](https://github.com/fuleo/fm1-linux-update) | Linux | stock V14 → V15 |
| [FM1Kit](https://github.com/ocean/FM1Kit) | iOS, macOS (Swift) | not widely tested (its README) |
| [Slipway](https://github.com/Discodave-Glitch/slipway) | Windows | lists firmwares, keeps stock V15 as the way back |
| ORBIT's `tools/fm1_install.py` | Python | the Felucca installer with exit codes: 0 done, 1 cancelled or error, 2 bad arguments or package, 3 FM-1 not found, 4 connection lost, 5 timeout, 6 wrong model or foreign loader (mvave-fm1 firmware skill §5.3) |
| [TransitFM1](https://github.com/Quixotic7/TransitFM1) | web, Python | a silent stopover firmware between two custom firmwares (below) |
| [FM-1-RE](https://github.com/AL-255/FM-1-RE) `tools/fm1_ota.py` | Python (Linux, ALSA) | the reverse-engineered protocol, byte-exact (per the resource hub). Its framing was corrected after the 2026-09-04 install, which ran through a Windows adapter; its ALSA transport had no hardware test of that fix (`io/12-v15-reflash-proof.md`) |
| [M-Flasher](https://github.com/jvitkauskas/m-flasher) | Windows, macOS, Linux | not this protocol: writes through download mode ([Recovery](#wiki-recovery)) |
| [fm1-nes](https://github.com/Keitark/fm1-nes) `scripts/jltool_update.py` | Windows | not this protocol: app-only updates through download mode and jl-uboot-tool; only onto stock 010/V14 layouts and the Puya flash; "not hardware-qualified" beyond one V14 bench install (51 sectors changed, 2026-10-03; `APP_UPDATES.md`) |

#### Known problems

**M-VAVE's FM1 Open blocks other installers.** FM1 Open's updater only accepts a package it was armed for. A
unit on FM1 Open gives confusing errors with Felucca-style installers. fm1-base's installer detects it and says
to put M-VAVE's stock firmware (V15) back first; FM1 Open's own workbench can return to V15. **[CODE]** How FM1 Open
arms an update (its `sdk/WebUpdate.js`, 4c7496d): **[CODE]**
- `0x11`, the identity (27 bytes), then **`0x31`**: a 47-byte capability block starting `FMC1`, with the family
  (FM-1 7; SMK-37 Pro 8, Elite 9 in SMK37 Open), a state byte and a 32-byte build hash.
- **`0x32`** arms the update with the family, the image size and the package's build hash; then the usual
  `F0 22 24 35 7F F7`.
- Its loader answers `ota-FM1C_` + 16 hex digits of the build hash; M-VAVE's stock loader answers `ota-FM-1_015`.
- Its return to stock accepts only the V15 file by SHA-256 (`db1642b2…`) and can restore V15's factory voices.

The other way round is fixed: Felucca up to 1.6.1 refused FM1 Open's package (its head check); since 1.7.0 it accepts
any well-formed package (Felucca#296, above).

**Installs that stop half-way.** Reported with Felucca-family installers: "the loader stopped answering after
562 requests" (about half the package), a blank screen, then "FM-1 not found"; unplugging, replugging and
installing again finished it (DUB-1, October 2026). The upstream installers have the same error path and no
automatic reconnect. The cause (a USB drop, the loader's poll falling behind) is not known. **[HW] [?]** One known
cause of a stall in a new host: an answer with a wrong declared length, which the device drops (above).
- A progress screen in the loader helps users tell a stall from a dead link: felucca-bsp's loader now shows
  "UPDATING / DO NOT UNPLUG" and a bar (2026-10-23).
- If a write was cut off, the unit usually stays in update mode on the next start: run the installer again.

**Custom over custom.** Installing one custom firmware straight over another has bricked units. The common
advice is to go through stock V15 first, but V15's own write is in address order, so the step out of V15 is the
risky one. [TransitFM1](https://github.com/Quixotic7/TransitFM1) (GPL-3.0) is a stopover that answers as V15,
carries ChoralRoot's boot stub and writes the next firmware itself, first sector last. **TransitFM1 0.1.2 was
withdrawn**: it let Baud Girl's installer write an image larger than its loader writes, and the unit was left dark;
0.1.3 refuses such packages (TransitFM1 README, tested on a unit 2026-10-18). For Baud Girl, go through V15. **[HW]**

**V16 and the V15 download.** M-VAVE's firmware download address now serves **V16** (2026-10-21). Older tools that
accept only the V15 file by hash will refuse it; current Felucca, fm1-base and felucca-bsp tools take V15 and V16
([Recovery](#wiki-recovery)). V15 is kept in M-VAVE's FM1 Open repository at `sdk/firmware/FM-1_015.fwsc` (commit
`b178ac4`, linked from awesome-fm-1). **What is now known about V16** **[HW]**:
- It answers **`FM-1_016`** (Felucca `web/fm1pkg.js`; fm1_open#16).
- The community's installers work over it: Felucca 1.8.2 → V16 → Felucca → V16 on an FM-1
  ([Felucca#329](https://github.com/hugelton/Felucca/issues/329), kurogedelic 2026-11-15); felucca-bsp's `hwtest` installed
  over stock V16 with `fm1_install.py` ([felucca-bsp#17](https://github.com/hugelton/felucca-bsp/issues/17),
  charlesvestal 2026-10-31); M-Unbricker's helper started through V16's update route (its README).
- Where it stages its loader depends on the package (above).
- Whether V16 answers the soft key `F0 22 24 35 7D F7` is not written down in the sources checked here. **[?]**

**The wrong MIDI port name.** Some units enumerate under another name and installers say "not found";
[fm-static](https://seajaysec.github.io/fm-static/) handles that.

#### Sources

- Felucca's `src/ota.c`, `loader/loader.c`, `tools/fm1_install.py` (GPL-3.0-only).
- [DUB-1](https://github.com/sbegueria/fm1-dub) `firmware/loader/ldr_core.c` (from 1.5.0), `tests/ldr_test.c`; the cut-install test, 2026-11-23.
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13/V14, and a V15 install), OTA protocol and host-updater analysis:
  [`docs/io/11-ota-protocol.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md),
  [`docs/io/12-v15-reflash-proof.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/12-v15-reflash-proof.md),
  [`docs/ota-loader-shrinking.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/ota-loader-shrinking.md),
  [`TODO_aug2.md`](https://github.com/AL-255/FM-1-RE/blob/main/TODO_aug2.md),
  [`analysis/device/ota-loader/finish-gates.md`](https://github.com/AL-255/FM-1-RE/blob/main/analysis/device/ota-loader/finish-gates.md).
- [m-bootloader](https://github.com/jvitkauskas/m-bootloader) README (M-UPGRADE behaviour).
- [FM-1 resource hub REVERSE_ENGINEERING.md](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) §4.
- [TransitFM1](https://github.com/Quixotic7/TransitFM1) README and `docs/SAFETY.md` (GPL-3.0; 0.1.3, 2026-10-18).
- [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker) README (flat-battery case).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) skills (identities, ORBIT installer exit codes);
  [RemoteFM1](https://github.com/Quixotic7/RemoteFM1) README; [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) "Official".
- [fm1-base](https://github.com/charlesvestal/fm1-base) (`tools/fm1_install.py`, `web/installer.html`, `tools/build.py`,
  `DESIGN.md`, at 3039770; commits 5ab0a19, 3ae2a65),
  [felucca-bsp](https://github.com/hugelton/felucca-bsp) (`chip/ota.c` at fdd709f; PR #26, #29; issue #17; commits
  628cbd0, 13e4c44, afd83ed).
- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §11.6, §11.7 (eb4f2c1) and README.
- [Felucca](https://github.com/hugelton/Felucca) issues #296, #329; commit 5044cce.
- M-VAVE's [FM1 Open](https://github.com/m-vave/fm1_open) `sdk/WebUpdate.js`, `app/version.h` (4c7496d); issues
  [#18](https://github.com/m-vave/fm1_open/issues/18), [#20](https://github.com/m-vave/fm1_open/issues/20);
  [SMK37 Open](https://github.com/m-vave/smk37_open) `sdk/WebUpdate.js` (b2d6bcb).
- [Optimist](https://github.com/w0ts/optimist) `docs/INSTALL-PATHS.md` (f7dc1b9); [foma](https://github.com/konsumer/foma) README (885100f);
  [Dinghy](https://github.com/zvenson/dinghy) CHANGELOG (14cda7a); [fm1-nes](https://github.com/Keitark/fm1-nes) `APP_UPDATES.md` (90d41c5).

<sub>Source page: [Update-Protocol-and-Installers.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Update-Protocol-and-Installers.md)</sub>

---

<a id="wiki-flash-storage"></a>

### Flash Storage

The FM-1 has one 1 MiB SPI NOR flash. It holds the boot area, your code (run in place) and any data you save.

#### The stock layout

**[RE] [HW]** As declared by M-VAVE's FM-1 images (m-bootloader SPEC §5.5; FM-1-RE):

| Range | Stock use |
| --- | --- |
| `[0x00000, 0x04000)` | Boot area: flash header, directory, bootloader at `0xA0`, `isd_config` (chip key) |
| `[0x04000, 0x93000)` | Firmware (the app area; `app.bin` at `0x4120`) |
| `[0x93000, 0xE9000)` | VM: JieLi's key/value config store |
| `[0xE9000, 0xEA000)` | BTIF: Bluetooth pairing |
| `[0xEA000, 0xFC000)` | USR: user patches and resources |
| `[0xFF000, 0x100000)` | Unit reservation (`key_mac`) |

**Reading a region table.** **[RE]** In SMK-37 stock 016, the region table (in the decrypted flash from `0x4060`)
gives VM, BTIF, USRTRIM, USRFLASH and USR as **absolute** flash offsets, not relative to the app area at `0x4000`.
Some unpackers add `0x4000` and report these regions 16 KiB too high. The FM-1 ranges above are given as absolute
offsets too (m-bootloader SPEC §5.5). Each entry also carries flags; a
package for a device should carry that device's table with the stock flags, so the official loader treats it the same
way (genkigenki's [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) 01 §2, 02 §2.3, 05 §2; read from SMK-37
stock 016). The SMK-37's own layout, with its calibration and the risk of a blank USRFLASH, is on [SMK-37](#wiki-smk-37).

**Where the stock data really is.** **[HW]** On one FM-1 that had run stock V15 (read 2026-10-08), the SDK's VM
was at **`0xE8000`** (at most 4 KiB, since BTIF follows), not at the start of the declared range: magic `55 AA AA 55`, then
records 106, 107, 187, 108, 113 and 109, which hold the radio's RF calibration. BTIF at **`0xE9000`** holds the
Bluetooth address (record 102). `0x93000`–`0x96FFF` and `0xE7000` read `FF` (fm1-base's
`docs/bt/BLE-HW-FACTS.md` §1, §14.1, a document that came from Optimist; one unit).

**[CODE]** These two sectors sit inside ranges that some firmwares use for big data. fm1-base's `PLAT_XDATA1`
window (`0xE5000`–`0xFBFFF`) covers both, and LOOM-8's sample bank and Polly's QY70 bank fill that range. "On a unit
where either bank was loaded large enough, the VM at 0xE8000 and BTIF at 0xE9000 are probably gone already"
(charlesvestal, [fm1-base#14](https://github.com/charlesvestal/fm1-base/issues/14), 2026-10-31, still open). Since
2026-11-21 neither of fm1-base's Bluetooth stacks reads the stock VM: the own stack calibrates at every start and
takes its address from the flash's unique ID. What stock firmware does with an empty VM and BTIF is not known.

**V16 moved things.** **[HW]** One user compared full flash dumps (ocean,
[fm1_open#16](https://github.com/m-vave/fm1_open/issues/16), 2026-11-02). V16's own regions end at `0xECFFF`
(VM `0xBA000`, SEQ64 `0xDA000`, BTIF `0xEC000`). Yet after V16 had run, V15's USR region at `0xF2000`–`0xFBFFF` had
changed too. V15's settings record at `0xFBD80`–`0xFBE09` then read `FF` bytes, and V15 played **one note at a time**
after going back. Restoring only `0xFA000`–`0xFBFFF` to V15's factory data fixed it. V15's own update and voice
commands can't put that record back. One unit; no answer from M-VAVE in the issue by 2026-11-26.

**M-VAVE's FM1 Open** declares a different layout **[CODE]** (`sdk/Package.cs`, at
[4c7496d](https://github.com/m-vave/fm1_open/tree/4c7496d)): the app from `0x4000`, then its VM (at least 32 KiB)
up to `0x7B000`, BTIF `[0x7B000, 0x7C000)`, and USER `[0x7C000, 0xFF000)` (536,576 bytes). Inside USER, projects
take the first 68 KiB, a 456 KiB sample bank follows, and the last five sectors hold the four DX7 banks and the
tuning and session settings (`app/instrument.h`).

**Third-party firmwares use these areas differently.** Felucca/SLOOP can keep projects and samples inside the
stock VM range and settings elsewhere; Baud Girl moves its VM to `0xD9000`. Gaps are not necessarily free: another
firmware may have used them. m-bootloader 2.4 (2026-11-13) removed its "Wipe user data" menu item for this reason:
"Firmwares keep their settings, projects and samples in different places, often outside the areas they declare or
next to data you want" ([v2.4 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v2.4)).

**Practical rule:** when your firmware starts, don't trust what it finds in its storage. Check a magic number,
a version and a CRC on everything you load, and fall back to defaults. Another firmware may have left its own data
in the same sectors.

#### One firmware's map (example)

Felucca's family, as in X0X, AMB-1 and DUB-1 **[CODE]**:

| Where | What |
| --- | --- |
| `0xFC000` | the project / global settings (Felucca's `FL_GLOB`) |
| `0xDC000` | panel calibration (Felucca's user-preset area) |
| `0xE0000`… | **the update loader's staging area: never store data here** |

Other Felucca-family firmwares use more of the flash. Dinghy's and Felucca's layout as summarised in mvave-fm1's
development skill (§3), and TransitFM1's notes **[CODE]**:

| Where | What |
| --- | --- |
| `0x97000…0xDFFFF` | songs and sounds (Felucca family), inside the stock VM range |
| `0xE0000…0xE4FFF` | update-loader staging; the update record's flash copy at `0xE4F00` (TransitFM1, ChoralRoot) |
| `0xE5000…0xE6FFF` | Felucca's autosave, A/B |
| `0xE6000` | where **M-VAVE's V15** stages its update loader ([Update Protocol and Installers](#wiki-update-protocol-and-installers)) |
| `0xE7000` | Felucca's FM6 voice bank |
| `0xFC000…0xFEFFF` | settings and globals (`SETTINGS_AT = 0xFC000` in Dinghy) |

Note the overlaps (`0xE6000` in two rows): each firmware's map is its own, and a firmware that follows V15 may find
V15's loader where it keeps data. Never assume a sector is free because your own map says so. **[?]**

**Three address spaces.** A physical flash offset, an offset into the decoded `app.bin` (byte 0 = flash `0x4120`
in the stock layout) and a CPU address in the XIP window (`0x02000120`) are different numbers for the same byte.
Never copy an address from another firmware or revision into a write (mvave-fm1 development skill §3).

#### Writing safely: A/B sectors, header last

**[CODE]** Felucca-family storage (`src/storage.c`, GPL-3.0-only) gives every object two 4 KiB sectors. A save
goes to the copy that is *not* current: erase it, program the payload (from offset 256), then the 32-byte header at
offset 0 **last**. The header is the commit record (magic, type, slot, sequence number, length, CRC-32 of the
payload, CRC of the header). On load, the valid copy with the highest sequence number wins. A save cut off by power
loss leaves the previous copy in charge.

#### Erasing and programming with code running from flash

**[CODE]** While the flash is being erased or programmed, it can't be read, so XIP stops. The code that drives
the erase must:

- live in RAM (a `.ram_text` section copied at start-up);
- touch only registers, the stack and RAM buffers: **no constants in flash, no library calls, no helper functions
  in flash**;
- run with **interrupts off** (an interrupt handler in flash would fetch from the flash);
- be called through a far pointer ([Memory Map](#wiki-memory-map)).

Felucca's build checks that `.ram_text` contains no `call`. Its sequence follows the SDK's flash driver
(`enter_spi_code`, `norflash_erase`, `norflash_wait_ok`, `exit_spi_code`).

**Never go back to XIP while the part is busy.** **[CODE]** felucca-bsp's old driver gave up waiting after a fixed
bound (500 ms for an erase, 10 ms for a page program) and switched XIP back on while the part could still be busy.
The next code fetched from flash was then "whatever the bus returned". Since 2026-11-05 it waits until the busy bit
clears; past a longer bound (2 s, 50 ms) it resets the flash part (`66h`, `99h`) and then the chip, never returning
to XIP (`chip/fm1_flash.h`, `chip/fm1_flash_wait.h`;
[2d37ec8](https://github.com/hugelton/felucca-bsp/commit/2d37ec8), from jvitkauskas's
[PR #12](https://github.com/hugelton/felucca-bsp/pull/12)). The bounds are generic NOR figures, not measurements
of the FM-1's part. If your driver is older, check this.

**The audio stops while you erase.** With interrupts off, the audio DMA keeps looping the last buffer: zero the
buffer first, or it buzzes. **[HW]** On FM-1s with the Puya part (`856014`) a 4 KiB sector erase takes about
**17–18 ms** with interrupts off (felucca-bsp `docs/EXPERIMENTAL.md`: 17 ms; charlesvestal: 17.9 ms, 2026-11-22),
against the datasheet's 8 ms typical and 12 ms maximum. A page program holds them off for 1.70 ms (hdavid). That is
longer than an audio half (2.9 or 5.8 ms), so it is an audible gap. Save when the user asks, or when the music is
stopped, not in the middle of a performance. FM1 Open's flash calls say the same: "Writes/erases briefly silence
audio" (`sdk/include/fm1.h`).

**Erasing in short windows.** **[HW]** The sliced erase (hdavid's, from Optimist; felucca-bsp `FL_ERASE_SLICED`,
fm1-base `FM1B_ERASE_SLICED`, both off by default) suspends the erase (`75h`) after about 1 ms, lets the interrupts
and XIP run, and resumes it (`7Ah`). Measured on FM-1s with the `856014` part and both cores rendering
([felucca-bsp#46](https://github.com/hugelton/felucca-bsp/pull/46), merged 2026-11-22):

| | Sliced | Inline (control) |
| --- | --- | --- |
| Longest interrupts-off window | ~1.0 ms (hdavid); 1.7 ms with the restore's page programs (charlesvestal) | 17.4 ms |
| Time per sector | 21–25 ms (19 windows) | 17.9 ms |
| Audio underruns | 0 | 6 in one pass |
| Sectors erased and checked blank | about 2,500 + 438, no failures | 73 |

The render and the second core keep running, but the 2 kHz USB service does not keep up: a USB audio recording
made during 8.9 s of erases had 634 breaks (hdavid). Not tested: the suspend on the newer UC25HQ80 part (`B36014`).
felucca-bsp's `docs/EXPERIMENTAL.md` still says the sliced erase was "never run on a device"; the PR's measurements
supersede that.

#### Big data beyond the app slot

The app slot is 581,564 bytes in the stock layout. Data that doesn't fit (samples, wavetables) can live elsewhere
in the flash and be read through the XIP window or by SPI reads. fm1-base offers `plat_data*` with a data area and
two more windows (`PLAT_XDATA0`, and `PLAT_XDATA1` at `0xE5000`–`0xFBFFF`, which covers the stock VM and BTIF
sectors above).

**[CODE]** fm1-base can also make the app area bigger: `app_end` in `fm1.toml`, on a 4 KiB boundary from `0x93000`
up to `0xE0000`. `0xCE000` allows an `app.bin` of 823,228 bytes. The data area then starts at `app_end`. fm1-base's
update loaders erase an older app's code above their own end; "Loaders from fm1-base before this, Felucca's and
M-VAVE's don't", so that code stays in the next app's data sectors until it is overwritten (README "A bigger app
slot", [03fe71b](https://github.com/charlesvestal/fm1-base/commit/03fe71b), 2026-11-06).
Anything read through XIP is decrypted on the fly if it is outside the "plain" window that the SFC is told about
(Felucca's `fl_plain_window_init`). **[CODE]**

#### Bigger flash

felucca-bsp has code for a larger flash part soldered in place of the stock SOIC-8, never run on a device. How
much the XIP window maps is unknown (felucca-bsp `docs/EXPERIMENTAL.md`). **[?]**

#### Sources

- [m-bootloader SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) §5.5.
- [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) `docs/01-hardware.md` §2, `docs/02-update-and-recovery.md`
  §2.3, `docs/05-reverse-engineering.md` §2 (CC BY-NC 4.0; 54252ff, 2026-10-17).
- [FM-1-RE architecture](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) §2.
- Felucca's `firmware/src/storage.c` (GPL-3.0-only).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `chip/fm1_flash.h`, `chip/fm1_flash_wait.h`, `chip/fm1_xip.h`,
  [EXPERIMENTAL.md](https://github.com/hugelton/felucca-bsp/blob/main/docs/EXPERIMENTAL.md) (MPL-2.0); Felucca's
  `hal/` copies moved there in 1.7.0. [PR #12](https://github.com/hugelton/felucca-bsp/pull/12),
  [PR #46](https://github.com/hugelton/felucca-bsp/pull/46) and its comments.
- [fm1-base README](https://github.com/charlesvestal/fm1-base), `docs/bt/BLE-HW-FACTS.md` §14;
  [issue #14](https://github.com/charlesvestal/fm1-base/issues/14).
- [FM1 Open](https://github.com/m-vave/fm1_open) `sdk/Package.cs`, `app/instrument.h`, `sdk/include/fm1.h`;
  [issue #16](https://github.com/m-vave/fm1_open/issues/16).
- [m-bootloader v2.4 release notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v2.4).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) development skill §3 (MIT); [Dinghy](https://github.com/zvenson/dinghy) (GPL-3.0).
- [TransitFM1 docs/SAFETY.md](https://github.com/Quixotic7/TransitFM1/blob/main/docs/SAFETY.md) (record at `0xE4F00`; V15's loader at `0xE6000`).

<sub>Source page: [Flash-Storage.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Flash-Storage.md)</sub>

---

<a id="wiki-programming-guide"></a>

### Programming Guide

How a bare-metal FM-1 firmware is usually put together, and the rules that keep it from crashing or dropping out.
The shape here is the Felucca family's (Felucca, X0X, AMB-1, DUB-1, fm1-base and many more). RTOS-based firmwares
(FM1 Open, fm1-nes) differ; see [Choosing a Base](#wiki-choosing-a-base).

#### The shape of a firmware

```
start-up ── clock, voltages, guards, vectors, storage, screen, inputs, audio, USB
   │
   ├── ALNK0 interrupt (prio 3)      every 2.9 or 5.8 ms: render one half buffer       ← the deadline
   ├── TIMER5 interrupt (prio 4)     10 kHz: key matrix column, USB poll at 2 kHz, ms counter
   └── main loop                     UI at ~60 frames/s, storage, everything slow
```

- **Audio in the interrupt.** The render runs inside the ALNK0 handler. It must finish before the DMA reaches the
  other half ([Audio Output](#wiki-audio-output)).
- **The half's size differs between bases.** **[CODE]** Felucca has used **128-frame halves (2.9 ms)** since 1.0
  (`HALF_FRAMES` 256 → 128 in [727f272](https://github.com/hugelton/Felucca/commit/727f272), 2026-10-05).
  Forks taken from Felucca before 1.0 keep 256. fm1-base (`APP_BLOCK`, `include/fm1b_config.h`) and Dinghy
  (`firmware/src/platform.c`) use **256 frames (5.8 ms)**. M-VAVE's FM1 Open uses 128 (`FM1_BLOCK_FRAMES`). A
  smaller half halves the latency, and also the time any one block may take.
- **Input and USB in a faster timer** that may nest into the audio render, so key scans and USB keep their rhythm.
- **Everything else in the main loop**, which only gets the time the interrupts leave.
- **Hand-offs through lock-free rings or single-writer flags.** The main loop never waits for the audio, and the
  audio never waits for anything. A ring with one writer and one reader, and a compiler barrier on publish, is
  enough on one core.

#### Rules for the audio code

1. **Measure the worst block**, not the average. A meter that shows the peak of the last ~2 s, and a dropout
   counter, are worth more than any optimisation ([Debugging](#wiki-debugging), [Performance](#wiki-performance)).
2. **No floating-point doubles.** The FPU is single precision. Write `1.0f`, use `sinf`, not `sin`. Check the
   link map for soft-double routines (`__adddf3`, `__muldf3`, …), and make the build fail if it finds one.
   *Two traditions:* Felucca, DUB-1 and FM1 Open compile with the FPU on (`-mfprev1`) and use `float`. The SLOOP /
   Dinghy line builds **integers only** (Q15 levels, Q12 gains, 32-bit phase accumulators, no 64-bit division
   since `__udivdi3` is not linked), and its docs say the chip has "no FPU". Whose statement holds for the chip is
   in [Open Questions](#wiki-open-questions); for your build, what matters is which flags and libraries it links.
3. **No flash access from the audio path while the flash may be busy.** Saves erase the flash with interrupts off;
   the audio code must not run then, and the DMA buffer should be zeroed ([Flash Storage](#wiki-flash-storage)).
4. **Spread bursts of work.** Changing a whole preset, regrowing patterns or loading a sample in one block makes
   a spike. Spread it over a few blocks; 30–40 ms is not heard.
5. **Compute slow things slowly.** Envelopes, LFOs and smoothing every 32, 64 or 128 frames (a "control rate").
6. **Multiply, don't divide.** Precompute `1/x` when `x` changes.
7. **Keep 64-bit integer multiplies out of line** in hot fixed-point code: see the CPU erratum in [Performance](#wiki-performance).
8. **Flush tiny floats.** Feedback states decaying towards zero can go subnormal. Whether this FPU slows down on
   subnormals is not established **[?]**; flushing state below ~1e-20 to 0 costs little and removes the doubt.

#### Rules for the UI code

- Draw into RAM canvases and send them by DMA in strips ([Display](#wiki-display)).
- Expect the UI to steal cache from the audio. Measure the audio load with the busiest screen up.
- Keep the UI frame rate steady; don't redraw what didn't change.
- Encoders are relative: show a value when it changes.

#### Rules for the whole firmware

- **Registers only in one place.** Felucca keeps every register access in its hardware layer: since 1.7.0 that is
  the felucca-bsp submodule (`firmware/bsp`, `chip/` and `boards/fm1/`), plus what is left in `hal/`. Its build
  refuses register addresses, volatile casts or inline assembly in the app's sources (`tools/build.py`). This keeps
  hardware facts in one reviewable place, and makes the code testable on a computer.
- **A platform interface.** If the app only talks to the hardware through a `plat.h`-style interface, the same app
  can run in a host simulator and a browser emulator ([Simulators and Emulators](#wiki-simulators-and-emulators)).
- **Survive bad starts.** Boot counters in a `NOINIT` area, a safe mode after two failed starts, a crash screen
  with the PC, a watchdog ([Debugging](#wiki-debugging)).
- **Start the clock and voltages as M-VAVE's firmware has them** ([Clocks and Power](#wiki-clocks-and-power)).
- **Be installable**: answer the update protocol and the soft key ([Update Protocol and Installers](#wiki-update-protocol-and-installers)).
  A firmware without an update path locks the unit to it until someone uses download mode. Keep a key-held
  rescue at power-on as well (OCT− in SLOOP, ORBIT and Dinghy).
- **Check divisors**: in the Felucca family a division by zero gives a wrong value, not a crash ([Debugging](#wiki-debugging)).
- **Don't trust the flash's contents** ([Flash Storage](#wiki-flash-storage)).

#### The RTOS shape: FM1 Open

**[CODE]** M-VAVE's FM1 Open (at [4c7496d](https://github.com/m-vave/fm1_open/tree/4c7496d)) runs on JieLi's RTOS,
with fixed contexts (`sdk/include/fm1*.h`): `fm1_engine_render()` runs in the I2S/DMA interrupt, once per 128-frame
block of stereo Q23; most other calls belong to a control task, and some work runs on a Bluetooth task. Audio code is
marked `FM1_AUDIO_CODE` (section `.volatile_ram_code`, in RAM) because "Audio code and every callee must be safe
during Flash programming". Its tables go in `.volatile_ram.fm1`. Flash calls come only from the control task, with
interrupts on.

#### A minimal render callback (sketch)

```c
/* a sketch, not from any one project: the shape of a block render */
#define FRAMES 128u                                 /* your base's half: 128 (Felucca) or 256 (fm1-base, Dinghy) */
static void render_block(int32_t *out)              /* called from the ALNK0 handler */
{
    uint32_t t0 = fm1_ticks();                      /* TIMER4, 24 MHz */
    for (uint32_t i = 0; i < FRAMES; i++) {
        float l, r;
        synth_tick(&l, &r);                         /* your DSP, single-precision floats */
        out[2 * i]     = to_q23(l);                 /* signed Q23 in the low 24 bits, sign-extended */
        out[2 * i + 1] = to_q23(r);
    }
    load_update(fm1_ticks() - t0, FRAMES);          /* peak and mean, for the screen */
}
```

The sample format is felucca-bsp's (`boards/fm1/fm1_audio.h`, `docs/BOARD_IO.md`): "signed Q23 in int32_t
(sign-extended low 24 bits, NOT shifted left by 8)", full scale `0x007FFFFF`. **[CODE]**

#### Targeting both FM-1 and SMK-37

The SMK-37 has the FM-1's chip with other panel wiring ([SMK-37](#wiki-smk-37)). genkigenki's
[fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) kit (CC BY-NC 4.0, at `54252ff`, 2026-10-17) describes how
its ports keep one source for both; its
[07-develop-for-both.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/07-develop-for-both.md) and
[08-pitfalls.md](https://github.com/genkigenki/fm1-to-smk37/blob/main/docs/08-pitfalls.md) have the detail. In
short, as practice from those ports: **[CODE]**

- **Board code in board files.** Input, screen, pad LEDs and flash map live in the board's own files. Shared code
  has few, short `#if BOARD_SMK37` blocks (identities, UI mapping, storage layout).
- **The FM-1 build stays byte-identical** with the SMK flag off: that is the test that nothing changed for FM-1
  users. Compare per area. `__DATE__` makes builds differ from day to day, so compare on the same day as the baseline.
- **Write features against what the board has**, not which board it is: a few capability constants (pads, faders,
  wheels, RGB) with an FM-1 fallback for each feature (pad colours on the key LEDs, faders as a menu page). With the
  constants at zero the compiler drops the SMK paths.
- **Build both, in order:** the SMK package, copied out; then the FM-1 build last, since both write the same
  intermediates and the tests expect FM-1 binaries; then the tests. Build the emulator or simulator too, if the
  project has one.
- **No literals for panel sizes.** Size arrays and loops by the board's button and LED counts (the SMK has 18 buttons
  to the FM-1's 14), and count time in milliseconds, not scan frames (625 a second on the SMK port, 909 on the FM-1).
- **Fix the fork's own hardware code**: power-on key combos, flash ID checks that accept only `0x856014`, boot stubs.
  On the SMK, never drive PB1, and treat PH8 and PA2 as matrix rows, not outputs.
- **Each firmware owns its data**: an owner tag or a data family, so two firmwares never read each other's records
  as their own.
- **Check the model on every install path**, fresh installs and resumes alike: never an FM-1 package on an SMK, or the
  other way.
- **Labels move**: an FM-1 firmware's on-screen "K1"–"K4" (its KNOB 1–4) are K5–K8 on the SMK.
- **Never write the SMK's calibration**, and read [SMK-37](#wiki-smk-37) on what stock firmware does with a blank
  USRFLASH before you put data there.

#### Where next

[Performance](#wiki-performance) · [Debugging](#wiki-debugging) · [Second Core](#wiki-second-core) · [Simulators and Emulators](#wiki-simulators-and-emulators)

#### Sources

- The main loops and HALs of Felucca-family firmwares (GPL-3.0-only): [Felucca](https://github.com/hugelton/Felucca)
  `firmware/src/core.h`, `firmware/src/audio.c`, `firmware/src/main.c`, `tools/build.py` (at ac8cc0e);
  [fm1-base DESIGN.md](https://github.com/charlesvestal/fm1-base/blob/main/DESIGN.md), `include/fm1b_config.h`.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `boards/fm1/fm1_audio.h`, `docs/BOARD_IO.md` (MPL-2.0).
- [FM1 Open](https://github.com/m-vave/fm1_open) `sdk/include/fm1.h`, `fm1_block.h`, `fm1_engine_control.h`.
- [Dinghy docs/RULES.md](https://github.com/zvenson/dinghy/blob/main/docs/RULES.md) (integer-only rules); [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) development skill §5, §7.
- [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) `docs/07-develop-for-both.md`, `docs/08-pitfalls.md`
  (CC BY-NC 4.0; 54252ff, 2026-10-17).
- The tips of the [r/MVaveFM1 thread](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/) by u/ZenLegume and its comments.

<sub>Source page: [Programming-Guide.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Programming-Guide.md)</sub>

---

<a id="wiki-performance"></a>

### Performance

The FM-1 has plenty of CPU for one good synth voice set, and not much spare. Most audio dropouts come from a
few heavy blocks, not from a high average. This page collects what is known about where the time goes.

#### Measure first

- **Time each block** with TIMER4 (24 MHz crystal, independent of the CPU clock): load = block time / block period.
- **Keep the peak** of a window (e.g. the heaviest block of each ~2 s), not only a running mean.
- **Count dropouts:** after rendering, check whether the DMA's free half changed ([Audio Output](#wiki-audio-output)).
  This catches some late refills but "misses an even number of transitions; it cannot prove that no underrun
  occurred" (felucca-bsp `docs/BOARD_IO.md`). Compare the render time with the half's period too. **[CODE]**
- **Time stages inside the render** (voices, effects, mix) the same way, and show the heaviest block's breakdown.
  Show it on the device: a computer's profile does not predict the device's (below).
- **Show the build stamp** on the same screen, so you know which build you measured.

The core's own cycle counter (`C0_TL_CKCNT`) counts only once bits 0–2 of `DBG_CON` are set; they are 0 at boot
(**[HW]**, one FM-1, [felucca-bsp#18](https://github.com/hugelton/felucca-bsp/issues/18), 2026-10-30; see
[Clocks and Power](#wiki-clocks-and-power)). The same bits start the three stall counters (`C0_IF_UACNT`,
`C0_RD_UACNT`, `C0_WR_UACNT`): in that test's measuring loop they read 4, 210,020 and 0 per ms. Whether the stall
counts show cache misses has not been tested **[?]**. Whether the bits are safe to leave on while an app runs is not
known. TIMER4 always runs and needs nothing.

#### Flash, XIP and the instruction cache

**[SDK]** The chip runs code from flash through an instruction cache (XIP). **[CODE]** Every open firmware does
by default.

**[HW]** What developers have seen:
- u/ZenLegume (r/MVaveFM1): with all DSP in SRAM, the DSP core's load "is fairly static for a given number of
  voices, with a little bit of jitter". After one change it became "heavier and much more erratic, bouncing up and
  down rapidly": some DSP code had ended up running from flash. Moving it back fixed it. His advice: **run the hot
  code from SRAM**; XiP looks fine "until your otherwise lightly loaded system starts having buffer underruns
  because a background process on the other core was fetching some data from flash".
- M-VAVE's FM1 Open marks about 60 functions (every engine's render, the mixers, the effects) as
  `sram_required` in its build script: **M-VAVE runs its whole DSP from SRAM**.
- DUB-1 (single core, October 2026): with the engine in flash, which pieces peaked highest on the device did
  not match a computer's profile of the same code at all, a sign of a code-layout (cache) effect. The engine's
  code had grown to ~93 KB with a ~55 KB hot path, and the UI's code runs on the same core between audio blocks.
  An earlier test with ~62 KB of engine in RAM gave the same average load and evener peaks.

**[HW]** DUB-1's A/B test (2026-10-26, one FM-1 at the stock 360 MHz, M-VAVE's bootloader). Both builds were
identical except that B runs the engine's hot path (55 KB: the render loop, the voices, the effects, the audio
interrupt) from a 64 KB SRAM region, the rest of the engine staying in flash. The audio block is 256 frames
(5.80 ms). Each figure is the heaviest block of a ~2 s window, timed with TIMER4 and read from the device's screen
after a minute of play:

| Piece | Peak, flash (A) | Peak, SRAM (B) | Mean, A → B | Dropouts, A → B |
| --- | --- | --- | --- | --- |
| Haze | 5.1 ms (88%) | 3.7 ms (64%) | 3.3 → 2.8 ms | 2 → 0 |
| Night Drive | 4.7 ms | 4.4 ms | 2.7 → 2.6 ms | 1 → 0 |
| Fog | 4.6 ms | 3.0 ms | 3.4 → 2.7 ms | 1 → 0 |
| Pressure | 4.5 ms | 3.4 ms | 3.0 → 2.5 ms | 1 → 0 |
| Steppers | 4.6 ms | 3.3 ms | 2.8 → 2.4 ms | 1 → 0 |

- Peaks fell by 6–35%, means by 5–25%, and the dropouts stopped. The arithmetic was the same in both builds, so
  the difference is time spent fetching code from flash.
- The stages that gained most were long loops over many small functions: the noise stage halved
  (0.6 → 0.3 ms) and the final mix (echoes, reverb, master) went from 1.2–1.4 to 1.0–1.1 ms.
- What B didn't fix are peaks from real work: Night Drive's chord and pings starting in the same block.
- Conclusion: on a single core with a UI, **put the audio path in SRAM**. It agrees with ZenLegume's dual-core
  experience and with M-VAVE's own `sram_required` list.

**[?]** The I-cache size and layout. Notes in DUB-1 give 32 KB, 8 ways × 4 KB, 32-byte lines; the SDK defines a
32-byte line (`CACHE_LINE_COUNT 32`) and has per-way registers (`ICACHE_WAY`, `DCACHE_WAY`); m-bootloader clears
cache arrays at `0x01F00000`… when it invalidates. Nobody has published a measurement of the I-cache. See [Open Questions](#wiki-open-questions).

**The data cache, and using it as RAM.** felucca-bsp's `chip/fm1_cache_ram.h` (from Optimist, hdavid, MPL-2.0)
turns 1 to 7 of the **data cache's 8 ways of 4 KiB** into plain RAM at `0x01F28000` + way × 4 KiB, with the SDK's
`cache_way_config` sequence. **[RE]** M-VAVE's V15 runs that sequence with 7 ways (felucca-bsp
`docs/EXPERIMENTAL.md`). **[HW]** On one FM-1 (Optimist, 2026-10-18 to 25): the memory test passes, the ways read as
fast as main RAM, and 2 ways were in daily use for days without a fault. But the flash's data goes through the ways
left as cache: **with 7 ways as RAM, flash data reads over 16 KiB were 57× slower.** Fewer ways are the safer
choice. Not known: whether the second core and DMA can read the ways. **[CODE]** fm1-base offers
`cache_ram_ways = 2`, 4 or 7 (`include/plat.h`, `plat_cache_ram`).

##### Putting hot code in RAM

**[CODE]** The recipe Felucca-family firmwares use for their flash driver, extended to DSP:

1. A linker region in SRAM (e.g. carve 64 KB out of the pool) and an output section for it, loaded from flash
   (`> FAST AT > XIP`).
2. Mark hot functions with `__attribute__((section(".fast_text")))`, or put whole object files' `.text` there in
   the linker script and mark the cold ones to stay in flash.
3. Copy the section at start-up, with `.data`, before anything calls it.
4. Open the PC-limit guard over the region, or the guard faults on the first fetch ([Debugging](#wiki-debugging)).
5. Calls between flash and RAM need far calls ([Memory Map](#wiki-memory-map)). Calls inside the region are short.
6. Jump tables and constant tables stay in flash unless you move them too (`-fno-jump-tables`; tables `const` in
   a RAM data section).
7. Make the build check the region's size and the pool's headroom.

If all engines don't fit, load the current one into a reserved SRAM area when the user picks it (ZenLegume).

#### Compiler and linker flags

**[CODE]** The FPU needs `-mcpu=r3 -mfprev1` (the SDK's own flags). Without them floats are done in software.
**[RE]** M-VAVE's V13 links software helpers for doubles only (`__adddf3`, `__muldf3`, `__divdf3` and others) and none
for single-precision floats, which fits single floats done in hardware (FM-1-RE
[`docs/function-index.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/function-index.md), this wiki's search,
2026-11-26).

Common practice:
- `-O2` for the hot DSP files, `-Os` (or `-Oz`) for the rest. Code size matters for the cache too.
- `-ffunction-sections` and `--gc-sections`.
- `-ffp-contract=off` (no fused multiply-add) if you want the device and a host build to give the same samples.

**[CODE]** M-VAVE's FM1 Open (`sdk/Build.ps1`, at commit 4c7496d) compiles with
`-target pi32v2 -integrated-as -mcpu=r3 -mfprev1 -flto -ffunction-sections -fdata-sections -fno-common
-mllvm -pi32v2-large-program=true -O2 -fwrapv -fno-fast-math -ffp-contract=off`, `-Oz` for control-side files,
and links with LTO through the gold plugin with `-pi32v2-enable-simd=true`, `-enable-ipra=true`,
`-pi32v2-enable-rep-memop`, `-inline-threshold=5`, `-global-merge-on-const`, `--gc-sections`. What each of these
gains on the FM-1 has not been benchmarked publicly. **[?]**

**[HW]** Optimisation level can change how hardware accesses are spaced. Built at `-O2 -mcpu=r3`, felucca-bsp's
USB code inlined its SIE register accessors, so SIE accesses ran a few cycles apart, and EP1 IN stopped: 0 of 10
identity requests got an answer, against 10 of 10 at `-Os` (dsablic,
[felucca-bsp#14](https://github.com/hugelton/felucca-bsp/issues/14), 2026-10-28; reproduced by charlesvestal on
fm1-base's template). The fix makes `sie_wr` and `sie_rd` `noinline`
([14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd), 2026-10-31). If you build the platform layer
with other flags than its authors do, test USB again.

#### The CPU erratum: 64-bit multiplies

**[HW]** felucca-bsp `docs/CPU.md`: on the FM-1 at 360 MHz, code that inlines 32×32→64-bit multiplies among
16-bit loads now and then leaves a register **one bit off** (a loop index 0x12 read as 0x00800012), and the
firmware crashes. Found in fm1-radio's AAC decoder. Interrupts off, no instruction pairing, a `nop` after each
multiply, and a lower core voltage did not help. **Moving the multiplies into `noinline` functions did.**

```c
/* the workaround, from felucca-bsp docs/CPU.md (MPL-2.0) */
__attribute__((noinline)) int32_t mul_q31(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 31); }
```

It cost that decoder ~50% of its speed. Floating-point code (no 64-bit multiplies) never showed it. Not known:
the exact instruction pairs, whether 320 MHz avoids it. To find exposed code, look in the disassembly for
`rN_rM = rA * rB` beside `h[...]` loads. kmplngj's Felucca fork automates that search over a build's disassembly
(`tests/mul64_hload_check.py`, `docs/mul64-hload-audit.md`); it lists places to look, and no fault has been
reproduced on that firmware.

**[HW]** A second case: felucca-bsp's 44.1 → 48 kHz USB resampler (`uac_tap48` in `chip/usb.c`) had the pattern,
about 2.3 million 64-bit multiply-accumulates a second while a host records at 48 kHz (dsablic,
[felucca-bsp#16](https://github.com/hugelton/felucca-bsp/issues/16), 2026-10-28; no failure had been seen). The fix
puts each multiply-accumulate in an out-of-line `uac_mac48` with no load beside it (14610bd, 2026-10-31). A
30-minute 48 kHz recording on an FM-1 then ran with no crash and no corrupted audio (dsablic, 2026-11-18). The cost:
1.67× the instructions per call in fm1-emu. On the device dsablic saw about 10% fewer frames than 48 kHz. He thinks
this is because the code and its coefficients run from flash, and says SIDOU's scheduling causes the shortfall, not
`usb.c`. Moving the resampler into RAM is planned, not done (charlesvestal, same issue).

#### Integer maths

From u/ZenLegume's tips (r/MVaveFM1):
- Where a calculation needs 64 bits in the middle, don't keep the 64-bit value in a variable: cast and shift
  inline, so the compiler can drop the high word. (And mind the erratum above.)
- Multiply by a precomputed inverse instead of dividing.

#### Small things that add up

- **memcpy/memset.** Byte-loop versions in early Felucca-family `libc.c` are slow; fm1-base made them 7–9× faster
  (its commit log). Matters if you clear canvases or copy buffers every frame.
- **Clearing the screen** (240×240×2 = 115 KB) every frame costs real time and evicts cache.
- **Fonts read from flash** while drawing evict audio code from the cache.
- **The input scan.** fm1-base estimates the key-matrix scan's GPIO work at ~7.5% of core 0 at the default
  10 kHz. Its `input_hz` (5000, 2000 or 1000; felucca-bsp's `FM1_INPUT_HZ`) gives some of that back, at the cost of
  key latency and LED flicker: it frees ~4% at 5 kHz. The freed figures are estimated, not measured (fm1-base
  `tools/build.py`). **[CODE]**

#### Shed load instead of dropping out

A firmware can watch its own load and back off before it drops out: fewer voices, a cheaper filter stage, a
shorter tail, while the load is high. Users hear a thinner sound rather than a click.

**[CODE]** Felucca does this: when two halves in a row take more than 85% of a half's time (the render plus TIMER5
nested in it), it fades one voice out (`firmware/src/audio.c`, `SHED_TICKS`, at
[ac8cc0e](https://github.com/hugelton/Felucca/tree/ac8cc0e)). Its halves are 128 frames (2.9 ms) since 1.0.

#### A faster clock

**[HW]** felucca-bsp can run the CPU at 396 MHz (`fm1_clock_pll1`), and fm1-base offers it as `cpu_clock = 396`.
It is past JieLi's rating for mass production and has been tried on one FM-1 (2026-11-10). See
[Clocks and Power](#wiki-clocks-and-power) before you use it.

#### The second core

Two cores could roughly double the headroom, with caveats: [Second Core](#wiki-second-core). Felucca has had a
second-core option since 1.6.1 (MENU > SYSTEM > 2ND CORE, beta, off by default). **[CODE]**

#### Sources

- [r/MVaveFM1 thread](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/) (u/ZenLegume's post and replies).
- [FM1 Open `sdk/Build.ps1`](https://github.com/m-vave/fm1_open) (compile and link flags, `sram_required`).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `docs/CPU.md`, `docs/EXPERIMENTAL.md`, `chip/fm1_perf.h`,
  `chip/fm1_cache_ram.h`; issues [#14](https://github.com/hugelton/felucca-bsp/issues/14),
  [#16](https://github.com/hugelton/felucca-bsp/issues/16), [#18](https://github.com/hugelton/felucca-bsp/issues/18).
- [Felucca](https://github.com/hugelton/Felucca) `firmware/src/audio.c`, `BUILDING.md` (GPL-3.0-only, at ac8cc0e).
- JieLi AC79 SDK `include_lib/driver/cpu/wl82/asm/cache.h`, `csfr.h`.
- DUB-1's CPU notes (October 2026) and Felucca's `tools/build.py` checks (GPL-3.0-only).
- [fm1-base](https://github.com/charlesvestal/fm1-base) commit history, `tools/build.py`, `include/plat.h` (at 3039770).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) `docs/function-index.md` (WTFPL; stock V13).
- [kmplngj/Felucca `docs/mul64-hload-audit.md`](https://github.com/kmplngj/Felucca/blob/main/docs/mul64-hload-audit.md) (GPL-3.0-only).

<sub>Source page: [Performance.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Performance.md)</sub>

---

<a id="wiki-second-core"></a>

### Second Core

The AC791N has **two cores** (JieLi's SDK: `CPU_CORE_NUM 2`; "dual-core floating-point DSP"). Many open firmwares
use only one. Using the second can roughly double the DSP headroom, but it brings a hardware problem some units
have, and new kinds of bugs.

#### What is established

From felucca-bsp's [EXPERIMENTAL.md](https://github.com/hugelton/felucca-bsp/blob/main/docs/EXPERIMENTAL.md)
(October 2026):

- **[HW]** Melodee's second-core code (keremimo; MPL-2.0 by agreement) runs on the device in Melodee and X0X, and
  is used by NuSaw, SPH-16 and LOOM-8. Its model: **a worker that runs one job at a time for core 0**
  (`fm1_cpu1_run`, `fm1_cpu1_wait`).
- **[HW]** Core 1 is started at power-on, **before the audio and the timers**, with the PC limits open while it
  boots through the ROM. It has its own guards (a stack limit in its own bank). It can be held at a start, safely
  (`fm1_cpu1_stop`: the delayed bus flag cleared).
- **[HW]** **Some units' core 1 misreads shared RAM** (keremimo/melodee#17,
  [charlesvestal/fm1-x0x#10](https://github.com/charlesvestal/fm1-x0x/issues/10), measured by Jangada's
  maintainer). The defence used: a **check word on each job**; a misread, a fault or a late job **retires** the
  second core, and the firmware runs on one core until power-off (`fm1_cpu1_bar`). Core 1's faults are handled
  without a crash.
- **[HW]** The core supply matters: "at the boot loader's [voltages], under load (both cores, or WiFi …), some
  units read flash and SRAM wrong" (felucca-bsp `chip/fm1_sys.h`). felucca-bsp and fm1-base raise VDC14 and SYSVDD
  to the levels read from V15's code before starting core 1. What V15 really leaves in those registers is disputed:
  see [Clocks and Power](#wiki-clocks-and-power).
- felucca-bsp's `docs/EXPERIMENTAL.md` still calls its own copy **beta**: "this version not yet on a device" (at
  fdd709f, 2026-11-26). fm1-base turns it on with `cpu2 = true`. **[HW]** Since then it has run on FM-1s in
  fm1-base builds: in the sliced-erase tests of [felucca-bsp#46](https://github.com/hugelton/felucca-bsp/pull/46)
  (2026-11-22), charlesvestal's run gave the second core a job every block, 647 jobs with none given up or misread,
  and hdavid's ran both cores rendering through about 2,500 sector erases with no audio underruns. Both units had
  the `856014` flash.

**[CODE]** Felucca has built the same code in since 1.6.1 (`FELUCCA_CPU2=1`, the default; from felucca-bsp's
`chip/fm1_cpu1.h` since [987b205](https://github.com/hugelton/Felucca/commit/987b205), 2026-10-26). The user turns
it on in MENU > SYSTEM > 2ND CORE (beta, off by default), and it applies from the next power-on. A misread, a fault
or a late job sends Felucca back to one core (`BUILDING.md`, `firmware/src/felucca.c`, at ac8cc0e). No device
report of it was found (2026-11-26).

Other firmwares that describe themselves as dual-core include SLOOP (both cores, per pi32v2-isa's table) and
GammaWave. See [Known Projects](#wiki-known-projects).

**[RE]** M-VAVE's own firmware uses core 1 too, but not as a second RTOS core. In V15 the system library carries a
"modified" `CPU_CORE_NUM 1` (the public SDK has 2), so the RTOS runs on one core. Core 1 is still started
(`EnableOtherCpu`, entry at `0x01C7FFF8`) and runs a bare-metal worker loop from RAM. What it does is not proven;
the reader guesses it renders audio (fc79, [fm1-x0x#21](https://github.com/charlesvestal/fm1-x0x/issues/21),
"Update 4", 2026-10-14).

**[RE]** FM-1-RE's reading of the older **V13** differs. Its kernel looks SMP: per-core current-task pointers and a
context-switch interrupt per core, 127 and 126 ([`io/02-rtos.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/02-rtos.md)
§1, §2, marked high). The start-up writes core 1's entry to `0x01C7FFF8`, sets bit 3 of `0x10008`, rings the CPU
control block at `0x01EEE004`, and waits for core 1's acknowledgement byte at `0x01C1FF08`. Core 1's stacks are at
`0x01C15EB4` and `0x01C16EB4`, and its entry code sets them and returns into RAM code
([`io/01-boot.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/01-boot.md) §4, §5.2, marked med). FM-1-RE's
own hardware map says the opposite, "Single CPU core (`CPU_CORE_NUM 1`)" (`docs/reversing/01-hardware-map.md`). So:
V13 starts core 1 through the same mailbox as V15; whether its RTOS runs on both cores, and whether V15 changed
that, is still open.
FM-1-RE's code addresses need `0x120` added ([Memory Map](#wiki-memory-map)).

#### The worker's idle loop: one unit's finding

**[HW]** In kmplngj's Felucca fork, a unit repeatedly reported invalid second-core jobs (bad sequence, function
or checksum), even with an **empty** worker job and all real DSP on core 0, and with different RAM layouts. Making
the worker's idle branch execute **32 NOPs in RAM before polling the mailbox again** stopped it (41,419 dispatched
sub-blocks with no bad job, against failures after 432 to 14,064 without the pacing). One unit, an empirical fix:
the mechanism (silicon, cache, bus, compiler) is not known (kmplngj/Felucca `docs/cpu2-idle-polling.md`, issue
#554, 2026-10-22). It may be the same misread the check word catches above
([Open Questions](#wiki-open-questions)). That fork's worker times a job out after 4 ms; fm1-base's after 8 ms.

**[CODE]** fm1-base wraps the worker as `plat_cpu2_*` (`cpu2 = true`): by default a failure **restarts** the FM-1
with the reason recorded and two failed starts give safe mode; with `cpu2_fallback = true` the core is given up
and the render runs on one core until power-off ([fm1-base as a Base](#wiki-fm1-base)).

#### Design advice

- **Your firmware must sound right on one core.** Some units can't use the second one reliably, and the fallback
  will happen on someone's unit. Design what core 1 does so that losing it sheds something (a voice, an effect),
  not the whole sound.
- **One core should own the audio, through to filling the DMA buffer** (u/ZenLegume's suggestion, offered as
  speculation): it hands jobs to the other core, rather than the UI core treating the second as optional extra
  power. Jobs a block behind (e.g. the effects bus a block late) are easy to pipeline.
- **Keep the hand-off small and explicit**: a job descriptor, input and output buffers, a check word. Shared state
  touched by both cores is where bugs hide.
- **A UI on core 1** is another option: less DSP freed, but the audio core's cache no longer has the UI's code
  pushed through it between blocks.
- **Flash contention:** both cores fetching from XIP share the flash. Code that core 0 needs at a deadline should
  be in SRAM ([Performance](#wiki-performance)).

#### The clock and the bootloader

**[?]** One user's Skiff unit crashed with both cores on at 360 MHz under m-bootloader. It ran fine under the stock
015 and 016 bootloaders, and fine at 320 MHz under m-bootloader. Another user's units were not affected (Audio-C,
[m-flasher#55](https://github.com/jvitkauskas/m-flasher/issues/55), 2026-11-14 and 15). One unit; the cause is not
known. If you test the second core, note which bootloader and clock the unit runs
([Clocks and Power](#wiki-clocks-and-power)).

#### How to test stability

From the r/MVaveFM1 discussion (u/Nukkebeer's question, u/ZenLegume's reply):
- Watch a **DSP-core load meter**: steady load with a little jitter is good; erratic jumps point to code fetched
  from flash.
- Long soak tests: an hour per patch or piece, the busiest screen showing, dropouts and job errors counted.
- Count the check-word failures, faults and late jobs, and show them in a debug page. On a unit that misreads,
  you want to see the fallback happen, not a crash.

#### FreeRTOS or not

The thread's author suggests FreeRTOS on both cores, or FreeRTOS on one and bare-metal DSP on the other.
keremimo (Melodee) disagreed: its "overhead is too expensive to rock next to heavy synths that split their work in
two cores … I went without it. It paid off." Both approaches have shipped.

#### Sources

- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `docs/EXPERIMENTAL.md`, `chip/fm1_sys.h`, `chip/fm1_cpu1.h`;
  [PR #46](https://github.com/hugelton/felucca-bsp/pull/46) comments.
- [Felucca](https://github.com/hugelton/Felucca) `BUILDING.md`, `firmware/src/felucca.c` (GPL-3.0-only, at ac8cc0e).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13) `docs/io/01-boot.md` §4, §5.2, `docs/io/02-rtos.md`
  §1, §2, `docs/reversing/01-hardware-map.md`.
- [fm1-x0x#21](https://github.com/charlesvestal/fm1-x0x/issues/21) (fc79's reading of V15);
  [m-flasher#55](https://github.com/jvitkauskas/m-flasher/issues/55).
- [kmplngj/Felucca `docs/cpu2-idle-polling.md`](https://github.com/kmplngj/Felucca/blob/main/docs/cpu2-idle-polling.md) (GPL-3.0-only).
- [fm1-base](https://github.com/charlesvestal/fm1-base) `include/plat.h` (the `plat_cpu2_*` group).
- [r/MVaveFM1 thread](https://www.reddit.com/r/MVaveFM1/comments/1xe8c9x/all_right_stop_collaborate_and_listen/).
- JieLi AC79 SDK `README.md`, `include_lib/driver/cpu/wl82/asm/cpu.h`.
- [fm1-base DESIGN.md](https://github.com/charlesvestal/fm1-base/blob/main/DESIGN.md) (which firmwares use `plat_cpu2_*`).

<sub>Source page: [Second-Core.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Second-Core.md)</sub>

---

<a id="wiki-debugging"></a>

### Debugging

The FM-1 has no debug header. Everything has to come out through the screen, USB, or memory that survives a reset.

#### A crash screen with the PC

**[CODE]** Felucca-family firmware points all 128 interrupt vectors at a fatal stub, enables the CPU-exception
vector, and on any fault writes a **crash record** (PC, cause registers, a count) into a `NOINIT` area that
survives the reset. It shows the record on screen, then resets. On the next start the firmware can show "crashed
at PC …" for a moment.

To find the line: look up the PC in your build's disassembly (`objdump -d app.elf`) or symbol map. Keep the ELF
of every build you hand out, and show a **build stamp** (commit and time) on a settings or info page so you know
which ELF a report belongs to.

#### Hardware guards

**[CODE]** The CPU control block (`0x01EEE000`…) has limits that raise the CPU exception. felucca-bsp's
`chip/fm1_guard.h` (MPL-2.0; Felucca's `hal/fm1_guard.h` until 1.7.0) uses:

| Guard | Catches |
| --- | --- |
| EMU stack limit | the stack pointer leaving the stacks' range |
| Write limits | core 0 writing into the 256-byte guard bands under the stacks, or into `0x01C7FD50`–`0x01C7FFFF` (boot info, mailbox, vectors) once the vectors are set |
| Bus-invalid | fetch, read or write of unmapped space (the NULL page, writes into XIP) |
| PC limit | instruction fetch outside the code's range (two windows: flash, and RAM code) |

If you add code in RAM, widen the PC-limit window, or the guard faults on the first fetch ([Performance](#wiki-performance)).

**[RE]** M-VAVE's V13 uses the stack guard per task: at each context switch it writes the new task's stack range to
`0x01EEF0E0` and `0x01EEF0DC`, plus `0x200` for core 1 (FM-1-RE
[`io/02-rtos.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/02-rtos.md) §2.1, marked high).

#### Survive a crash loop

**[CODE]** Count starts in `NOINIT`. If the firmware crashes or hangs (watchdog) in its first ~30 s twice in a
row, start in a **safe mode**: no audio, no engine, just the screen and USB with the update path, so the user can
install something else. Clear the count once the firmware has run long enough.

**Make the `NOINIT` record `volatile`.** **[HW]** felucca-bsp's `examples/hwtest` kept its boot guard as a plain
`static` struct in `.noinit`, only ever given its magic number. The compiler treated it as zero at start and shrank
the magic and a counter to 1-bit flags, so the 32-bit check was gone. Whatever RAM stock V15 left behind then passed
as a record: the first boot after an install landed in download mode (UBOOT) 3 times out of 3 (hellsend,
[felucca-bsp#17](https://github.com/hugelton/felucca-bsp/issues/17), 2026-10-28), and 2 of 2 over V16
(charlesvestal). Declared `volatile`, and with counters above 1 refused as well, it came back on its own 2 of 2
times ([14610bd](https://github.com/hugelton/felucca-bsp/commit/14610bd), 2026-10-31). fm1-base's and
Felucca-based firmwares' guards are globals and were checked whole in their built images. If you write your own,
make it `volatile` and check the emitted code.

Arm the **watchdog** early in start-up and feed it from the main loop. The reset reason (P33) tells you next time
whether it was the watchdog.

**[CODE]** The watchdog is in P33 (`P3_WDT_CON`, P33 register `0x80`). Dinghy's `hal/fm1_sys.h` arms it in reset
mode with a timeout code from `0xA` (1 s) to `0xF` (32 s), and its platform uses `0x0D`; mvave-fm1's skill calls
that 8 s, which fits a doubling per step. Feed it from the main loop at least that often.

#### Divide by zero: the trap is off in the Felucca family

**[CODE]** The CPU can trap a division by zero (Dinghy clears bit 2 of `EMU_CON` to turn the trap off). SLOOP 2.4
and Felucca 1.0.3.1 turned it **off**, and Dinghy follows: JieLi's clang treats a divide as harmless and may hoist
a loop-invariant division *ahead of* the test that guards it, so a guarded divide could trap. With the trap off,
such a hoisted divide gives a value nobody uses; the price is that a real divide by zero gives a **wrong value**
instead of a crash report. Test divisors yourself, and build the host simulator with
`-fsanitize=integer-divide-by-zero` to catch real ones (Dinghy `hal/fm1_irq.h`, whose comment cites
"#61, after PR #111 by spinkham"; `docs/RULES.md`).

#### On-screen meters

Show, on a debug or settings page:
- the audio load: now and the peak of the last ~2 s ([Performance](#wiki-performance));
- the dropout count;
- the clock (from its registers, or the cycle counter against TIMER4 once `DBG_CON` bits 0–2 are set:
  [Clocks and Power](#wiki-clocks-and-power)) and the build stamp;
- the supply rails, if you set them (fm1-base's `tools/fm1_remote.py log` prints them as the bootloader left them
  and as they are now);
- per-stage timing of the heaviest block, if you have it;
- second-core job errors, if you use it ([Second Core](#wiki-second-core)).

Put a dark, semi-transparent panel behind debug text if it sits over an animation: you want to keep the
animation running (it is part of the load you are measuring) and still read the numbers.

#### Nothing hidden in the stock firmware

**[RE]** FM-1-RE searched stock V13 and V14 for a way in and found none
([`TODO_aug2.md`](https://github.com/AL-255/FM-1-RE/blob/main/TODO_aug2.md), "No hidden console or recovery chord has
been found"; `analysis/device/debug-surfaces.md`):
- no serial console: the stock `isd_config.ini` sets a debug baud rate (`UTBD`) but no debug pin (`UTTX`) and no UART
  update pin (`UTRX`); the application's UART is the MIDI input;
- no USB serial port, and none of the SDK's factory, test or AT command frames;
- no trace of the SDK's online configuration tool protocol (frames starting `5A AA A5`), which can read and write flash;
- the two-key chord in the key scanner only resets octave and semitone ([Controls](#wiki-controls)).

So a crash in stock firmware tells you nothing over USB; the community's own tools are below.

#### Over USB

| Tool | What | Tag |
| --- | --- | --- |
| A CDC-ACM serial port | felucca-bsp's `chip/usb.c` adds one with `FELUCCA_CDC=1`; Felucca builds it in by default for its text console (`BUILDING.md`, MENU > USB SERIAL) | [CODE] |
| `fm1_debug.py` (X0X debug builds) | peek and poke registers and RAM in a few allowed ranges, time a loop against TIMER4 | [CODE] |
| `tools/fm1_remote.py` (fm1-base) | press buttons and keys, turn encoders, read back what the screen says, the last crash and the radio's log | [CODE] |
| "Report a problem" (fm1-base's installer page) | reads the crash record and log in the browser, ready to copy | [CODE] |
| MvaveFM1Unbricker in download mode | saves 512 bytes of `NOINIT` (`0x01C7C000`) as `retained-ram.bin` before its backup: a crash record survives a trip into download mode | [CODE] |
| `fm1t memr` (FM-1 Transporter) | read memory, e.g. a debug struct in `NOINIT` (named in a Felucca-family code comment; how it reaches RAM not checked here) | [?] |

Restrict register peeks to known ranges: a read of a gated peripheral block can fault.

#### Keep hardware facts honest

- Keep register addresses in one place (a HAL) with a comment saying **where each fact comes from** and whether it
  was verified on hardware. A header that says "Not verified on hardware" is more useful than one that is silent.
- When a fact is in doubt, compare with [felucca-bsp](https://github.com/hugelton/felucca-bsp) and
  [m-bootloader's SPEC](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md), which more people read.
- If a build check fails, make sure no stale package is left where you'd pick it up.

#### Sources

- [felucca-bsp](https://github.com/hugelton/felucca-bsp) `chip/fm1_irq.h`, `fm1_guard.h`, `fm1_sys.h`, `fm1_debug.h`,
  `fm1_perf.h`, `usb.c` (MPL-2.0), which Felucca has used as its `firmware/bsp` submodule since 1.7.0 (its `hal/`
  copies are gone); [issue #17](https://github.com/hugelton/felucca-bsp/issues/17).
- Felucca's `BUILDING.md` and its derivatives' main loops (GPL-3.0-only).
- [fm1-base README](https://github.com/charlesvestal/fm1-base) ("Development over USB"), `docs/SECOND-CORE.md` ("The supplies").
- [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter).
- [Dinghy](https://github.com/zvenson/dinghy) `firmware/hal/fm1_sys.h`, `fm1_irq.h`, `firmware/src/platform.c`, `docs/RULES.md` (GPL-3.0).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) development skill §3, §7; [MvaveFM1Unbricker README](https://github.com/Quixotic7/MvaveFM1Unbricker).
- [FM-1-RE](https://github.com/AL-255/FM-1-RE) (WTFPL; stock V13, V14): `docs/io/02-rtos.md` §2.1, `TODO_aug2.md`,
  [`analysis/device/debug-surfaces.md`](https://github.com/AL-255/FM-1-RE/blob/main/analysis/device/debug-surfaces.md).
  Its code addresses need `0x120` added ([Memory Map](#wiki-memory-map)).

<sub>Source page: [Debugging.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Debugging.md)</sub>

---

<a id="wiki-simulators-and-emulators"></a>

### Simulators and Emulators

Testing on a computer is faster, safer and repeatable. There are two different kinds of tool, and they answer
different questions.

#### Host simulators: your app, built for the computer

**[CODE]** The firmware's app (UI, engine, storage logic) is compiled with the computer's compiler against a
simulated platform layer instead of the hardware. Felucca-family trees, fm1-base and others do this. A script
drives it (press keys, turn encoders, wait), and it writes audio, screenshots and logs.

Good for:
- **Regression tests**: render a scenario, compare the audio and the screen byte for byte with the last good run.
- Catching crashes, out-of-bounds accesses (build with ASan/UBSan), logic bugs.
- Screenshots for the manual.

To keep the device and the host giving the same samples: single-precision floats everywhere, the same maths
library on both, and `-ffp-contract=off` on both (no fused multiply-add).

**It does not tell you the device's timing.** A host profile does not predict which blocks are heavy on the FM-1:
code layout, the cache and flash fetches decide that. One firmware's heaviest piece on the device was among the
lightest on the host (DUB-1, October 2026). Measure on the device ([Performance](#wiki-performance)).

**What the bases offer (checked 2026-11-26). [CODE]**

- **fm1-base**: a scripted host simulator (`host/plat_host.c`). Besides keys, knobs and MIDI, a script can dump the
  whole flash to a 1 MiB image or load one (`flash_dump`, `flash_load`), type on the USB serial console and check the
  reply (`console`, `expect_console`), and drive an SD card. Its own network (`host/wifi_air.c`) runs the WiFi and
  Ableton Link tests with no radio.
- **Felucca**: host unit and regression tests (`tests/run_tests.sh`) that render every engine and preset and compare
  hashes with `tests/golden.txt`; they also compare a cost figure with baseline files (`tests/cpu_baseline.txt`,
  `tests/target_budget.txt`); how those figures relate to the device's timing is not described here.
- **Dinghy**: host mode (`tests/run_host.sh`): the same app, the sound as a WAV, the screen as PNGs, from a script.

#### Browser emulators of the app

**[CODE]** The same host build compiled to WebAssembly, with a picture of the panel. fm1-base, Felucca and many forks
publish one. Good for showing a firmware before anyone installs it. The compilers differ (checked 2026-11-26):

| Project | Compiler | Notes |
| --- | --- | --- |
| fm1-base | Emscripten (`tools/build.py --web`) | Optional parts (`emu = [...]` in `fm1.toml`, since 2026-10-27): `midi`, `port`, `data`, `image`, `backup`, `wasm`, `reboot`; `resample` (44.1 kHz played at the browser's rate) is on unless left out. Since 2026-11-10, **Copy session** turns what you played into a host-simulator script, so a problem seen in the browser can be replayed and tested ([91798ae](https://github.com/charlesvestal/fm1-base/commit/91798ae)). The same build makes `.rfm1` files for RemoteFM1 on iOS. |
| Felucca | Emscripten (`web/emu/`) | A demo: it keeps the flash's storage sectors in the browser; USB, TRS MIDI and the user sample slots are not emulated (BUILDING.md). |
| foma | plain `clang --target=wasm32 -nostdlib`, **not Emscripten** (`tools/build.py`) | `./fm1 dev` rebuilds on every save, and the page reloads when `build.json` changes. No USB audio input and no Bluetooth in the emulator (README). |
| FM1 Open (M-VAVE) | WASI SDK 27 | The [workbench](https://open.m-vave.com/fm1-workbench) previews the instrument in the browser beside the updater and the project, sample and DX7 managers; the browser build comes from the same C sources (README). It previews MIDI settings without sending performance MIDI out. |
| Optimist | Emscripten | A web simulator; `python tools/optimist.py emu` also runs a full-system emulator (BUILDING.md). |

#### The FM-1 as a panel for a computer

**[CODE]** [RemoteFM1](https://github.com/Quixotic7/RemoteFM1) (GPL-3.0) is a firmware that sends every key,
button, encoder and the MASTER pot to the computer as plain MIDI (keys as notes on channel 16, buttons on channel
15, encoders as relative CCs 16–22, MASTER as 14-bit CC 7/39), and shows on its screen and LEDs what the computer
sends back (16×16 tiles, only the changed ones; over USB-MIDI SysEx, a vendor bulk interface at about 830 KB/s, or
Bluetooth MIDI). A firmware built for the emulator then runs on the computer with the real panel: no reflash per
change. ChoralRoot, Felucca and Melodee run this way through [FM1VST](https://github.com/Quixotic7/FM1VST). It
does not model the device's CPU time. Version 0.2.3, tested on an FM-1 on 2026-10-28 (its README).

#### Full-system emulators: the chip itself

These emulate the AC791N and run real firmware images unchanged:

| Project | Licence | Notes |
| --- | --- | --- |
| [fm1-emu](https://github.com/joakimeriksson/fm1-emu) | MIT | runs community firmwares unchanged in the browser, natively or as an AU/VST3 plugin; an SMK-37 emulator too |
| [fm1-emulator](https://github.com/simonjohansson/fm1-emulator) | GPL-3.0 | Rust; runs `.fwsc`, `.elf`, `.bin` with the screen, buttons and USB serial |
| [m-wave-fm1-browser-emulator](https://github.com/shcherbakov7/m-wave-fm1-browser-emulator) | GPL-3.0 | Rust/WebAssembly, both cores; Russian README |

Good for: running a package before flashing it, debugging start-up, testing installers and recovery code paths.
How closely they model timing, the cache and the flash is described in each project, not here. **[?]**

#### Sources

- Each project's README (October 2026); [awesome-fm-1](https://github.com/cicloid/awesome-fm-1).
- Checked again on 2026-11-26: [fm1-base](https://github.com/charlesvestal/fm1-base) `tools/build.py`, `host/plat_host.c`,
  `web/emu/parts/` (commits [b01ecd5](https://github.com/charlesvestal/fm1-base/commit/b01ecd5),
  [91798ae](https://github.com/charlesvestal/fm1-base/commit/91798ae)); [Felucca](https://github.com/hugelton/Felucca)
  `BUILDING.md` (`ac8cc0e`); [foma](https://github.com/konsumer/foma) `README.md`, `tools/build.py` (`885100f`);
  [FM1 Open](https://github.com/m-vave/fm1_open) `README.md` (`4c7496d`); [Dinghy](https://github.com/zvenson/dinghy)
  `README.md` (`14cda7a`); [Optimist](https://github.com/w0ts/optimist) `BUILDING.md` (`b32f7321`).
- [RemoteFM1 README](https://github.com/Quixotic7/RemoteFM1) and `docs/PROTOCOL.md`.
- Felucca-family `host/` simulators and `web/emu/`; [fm1-base DESIGN.md](https://github.com/charlesvestal/fm1-base/blob/main/DESIGN.md).

<sub>Source page: [Simulators-and-Emulators.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Simulators-and-Emulators.md)</sub>

---

<a id="wiki-known-projects"></a>

### Known Projects

Projects that hold **developer knowledge**: bases, references and specifications. For the full list of firmwares,
editors and tools, see [awesome-fm-1](https://github.com/cicloid/awesome-fm-1), the
[FM-1 resource hub](https://github.com/aroum/fm1-custom-fw) and the
[FM-1 Firmware Atlas](https://github.com/wero1414/atlas-fm-1). (The FM-1 Firmware Database,
`stanleygurvich/fm1-firmware-database`, no longer exists: GitHub answers "not found" on 2026-11-26.) Licences and
descriptions are from each project's README and LICENSE file (October 2026; checked again on 2026-11-26). For how the
bases compare, see [Choosing a Base](#wiki-choosing-a-base).

#### Bases and platforms

| Project | Licence | What |
| --- | --- | --- |
| [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments) | GPL-3.0-only | The first big open firmware; the origin of most community platform code. Not actively maintained since 2026-11-24 (README); release 1.8.3 |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) | MPL-2.0 | The chip and board layer split out of Felucca, beta; FM-1, Galaxia, Pocket AMP |
| [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) | MPL-2.0 | A platform and template on felucca-bsp, with host simulator, browser emulator, BLE MIDI, WiFi, USB audio, velocity and pressure, second core; beta. See [fm1-base as a Base](#wiki-fm1-base) |
| [Dinghy](https://github.com/zvenson/dinghy) | GPL-3.0-only | The smallest documented firmware to build on; FM-1 and SMK-37 |
| [foma](https://github.com/konsumer/foma) | GPL-3.0-only | One C file, Docker, a WebAssembly preview and installer on one page; can also run on M-VAVE's SDK |
| [fm1-nes](https://github.com/Keitark/fm1-nes) | Apache-2.0; GPL-3.0 parts from fm1-mdx in its USB builds | Source-only integration with JieLi's SDK; app-only updates. No commit since 2026-10-09 |
| [FM1 Open](https://github.com/m-vave/fm1_open) (M-VAVE) | GPLv3 + SDK linking exception | M-VAVE's open app with a binary engine SDK; builds on Windows only. V14 (2026-10-21); no reply from M-VAVE on issues since 2026-10-24 |
| [smk37_open](https://github.com/m-vave/smk37_open) (M-VAVE) | as above | The same for the SMK-37 |
| [Optimist](https://github.com/w0ts/optimist) | GPL-3.0-only | A modular firmware built in the browser from the parts you pick; from SLOOP / Felucca, on fm1-base since 0.4.1 (`docs/RELEASE-0.4.1.md`) |

#### Specifications and reverse engineering

| Project | Licence | What |
| --- | --- | --- |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader) and its [SPEC.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) | MIT | An open bootloader with a recovery menu and MIDI mode, in Rust since 3.0 (2026-11-22). Its [PROVENANCE.md](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/PROVENANCE.md) calls it "an independent reimplementation", written from a specification that was made by studying JieLi's bootloader; it says it contains no JieLi code. It no longer calls itself clean-room (changed on 2026-11-13, [207cc85](https://github.com/jvitkauskas/m-bootloader/commit/207cc85)). The spec is the most complete public description of boot, flash formats, keys and panel |
| [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw) `REVERSE_ENGINEERING.md` | none declared | Pin-by-pin package map from board photos and JieLi's datasheet, the stock updater's internals, protocol notes, case opening; **mixes FM-1 facts with generic AC79 material** (e.g. 4–8 MB flash), so check each point |
| [FM-1-RE](https://github.com/AL-255/FM-1-RE) | WTFPL | Analysis of M-VAVE's stock firmware, mostly **V13** (some V14 and V15): architecture, memory map, OTA protocol, Ghidra scripts; last commit 2026-09-08. Each claim cites a code address and a confidence (high, med, low). Start with its README's "Start here"; [`docs/architecture.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/architecture.md) maps the subsystem notes in `docs/io/01`–`12`. Worth reading: [audio](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/03-audio-dac.md), [MIDI](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/05-midi.md), [USB](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/06-usb.md), [the update protocol](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/11-ota-protocol.md), [a recorded V15 install](https://github.com/AL-255/FM-1-RE/blob/main/docs/io/12-v15-reflash-proof.md), [`TODO_aug2.md`](https://github.com/AL-255/FM-1-RE/blob/main/TODO_aug2.md) (safety and open questions), [the toolchain notes](https://github.com/AL-255/FM-1-RE/blob/main/docs/04-toolchain-and-vendoring.md). **Its addresses of code and data in `app.bin` are 0x120 below the CPU's** ([Memory Map](#wiki-memory-map)) |
| [pi32v2-isa](https://github.com/jvitkauskas/pi32v2-isa) | MIT-0 | The instruction set as a table, an open assembler/linker, and an LLVM fork that builds FM-1 firmware |
| fm1-bootloader (jvitkauskas) | withdrawn | Was the stock bootloader as readable C. Withdrawn by its author: the repository is gone (2026-11-26). m-bootloader's PROVENANCE.md says why: it was derived from JieLi's bootloader, and whether JieLi's Apache-2.0 SDK licence covers that binary is not certain ([cfa70fa](https://github.com/jvitkauskas/m-bootloader/commit/cfa70fa), 2026-11-13) |
| [m-apps](https://github.com/jvitkauskas/m-apps) | MIT | Rust programs that run from RAM on the FM-1 and SMK-37 (m-bootloader's RAM app format, SPEC §11.8). Early. Its `AGENTS.md` has a "Traps" section of hardware pitfalls found so far |
| [m-card](https://github.com/jvitkauskas/m-card) | CC0-1.0 | A microSD add-on board for the FM-1 that needs no soldering to the device; used by m-bootloader's SD item and fm1-base's `sd` option |
| [jieli-ida](https://github.com/donlon/jieli-ida) | MIT | IDA Pro processor module and ELF loader for pi32v2 (work in progress; tested with IDA Pro 9.4) |
| [skiff-fm1](https://github.com/chancehouston/skiff-fm1) | MIT (its firmware folder: GPL-3.0-only) | `m-vave-fm1-open-source-dossier.md`: a survey of the hardware, flash layout, update and recovery paths and the ecosystem, with confidence tags (November 2026); its own SysEx installer that logs both directions |
| [fw-AC791N_SDK](https://github.com/GizClaw/fw-AC791N_SDK) (GizClaw) | Apache-2.0 (its LICENSE) | A GitHub import of an AC791N SDK from gitcode.com/yunthinker (Chinese README). Not compared with JieLi's AC79 SDK here **[?]** |
| [jielie](https://github.com/kagaimiq/jielie) (kagaimiq) | | Reference site for JieLi SoCs; USB_KEY notes |
| [ghidra-jieli](https://github.com/kagaimiq/ghidra-jieli) | | Ghidra processor module for pi32v2 |
| [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) and [docs](https://doc.zh-jieli.com/AC79/zh-cn/master/index.html) | Apache-2.0 | The vendor SDK (Chinese docs) |

#### Firmwares with notes worth reading

Many firmwares document hardware lessons in their own docs. Some that have shaped this wiki:

- [fm1-x0x](https://github.com/charlesvestal/fm1-x0x): debug builds for register reads, second-core use; issues #10
  (core 1 misreads) and #21 (voltages).
- [Melodee](https://github.com/keremimo/melodee): the second-core worker, USB MIDI host.
- [SLOOP](https://github.com/isod89/sloop-fm1): a groovebox on both cores.
- [Jangada](https://github.com/zednaked/jangada): core supply raising; measured the core-1 misreads.
- [fm1-radio](https://github.com/charlesvestal/fm1-radio): WiFi, HE-AAC; found the 64-bit multiply erratum.
- [Lunar Modulator](https://github.com/ip2k/lunar-modulator): a USB_KEY dongle write-up.
- [Dinghy](https://github.com/zvenson/dinghy): `docs/RULES.md`, the integer-only rules and the build checks (64-bit
  division, ROM addresses, registers outside `hal/`); the div-by-zero trap left off.
- [TransitFM1](https://github.com/Quixotic7/TransitFM1): `docs/SAFETY.md`, power-cut tests of every flash
  operation of an install; where V15 stages its loader.
- [ORBIT](https://github.com/dspaudio/orbit) (SLOOP lineage): explicit "tested on hardware or not" release notes.
- [kmplngj/Felucca](https://github.com/kmplngj/Felucca): dated investigation notes with exact images (deadline misses, the second core's idle polling, display power), diagnostics and agent workflows ([AI Skills](#wiki-ai-skills)).
- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1): AI skills and a build container ([AI Skills](#wiki-ai-skills)).
- [DUB-1](https://github.com/sbegueria/fm1-dub): CPU-load notes on XIP and the cache, clock registers on a
  settings page.
- [Dinghy `docs/NEWER-FM1-SCREEN.md`](https://github.com/zvenson/dinghy/blob/main/docs/NEWER-FM1-SCREEN.md): why the
  newer FM-1s' screens look washed out with many firmwares, and M-VAVE's full panel set-up (found by Jake Handy for
  [h1](https://github.com/jakehandy/h1)).
- [fm1-mdx](https://github.com/Keitark/fm1-mdx) (GPL-3.0): an MDX/PDX karaoke player on JieLi's SDK; fm1-nes reuses its
  USB audio and serial code. No commit since 2026-10-08.
- [fm1-dock](https://github.com/joakimeriksson/fm1-dock) (GPL-3.0, based on Dinghy): one firmware with synths as modules
  in flash slots, deployed over MIDI; `docs/RULES.md`, `docs/API.md`.
- [Optimist](https://github.com/w0ts/optimist): `docs/INSTALL-PATHS.md` (which installer takes which way),
  `docs/BLE-HW-FACTS.md`, `docs/WIFI-HW-FACTS.md`, `docs/MEMORY-MAP.md`.

Add yours: see [Contributing](#wiki-contributing).

#### Sources

Each project's README and LICENSE file, linked above; repository status and licences checked with GitHub's API on
2026-11-26 (`gh repo view`, `gh api repos/OWNER/REPO/license`). Felucca README at
[ac8cc0e](https://github.com/hugelton/Felucca/commit/ac8cc0e); m-bootloader `docs/PROVENANCE.md` and commits
[207cc85](https://github.com/jvitkauskas/m-bootloader/commit/207cc85), [cfa70fa](https://github.com/jvitkauskas/m-bootloader/commit/cfa70fa);
FM-1-RE README and `docs/` at [ec832f2](https://github.com/AL-255/FM-1-RE/commit/ec832f2) (2026-09-08);
fm1-nes `THIRD_PARTY.md` at [90d41c5](https://github.com/Keitark/fm1-nes/commit/90d41c5); Optimist `docs/RELEASE-0.4.1.md`.

<sub>Source page: [Known-Projects.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Known-Projects.md)</sub>

---

<a id="wiki-tools"></a>

### Tools

Tools for building, installing, recovering and inspecting. Each links to its source; check its README for the
current state.

#### Toolchains

| Tool | Notes |
| --- | --- |
| JieLi Linux toolchain (clang 4.0.1, pi32v2) | `https://pkgman.jieliapp.com/s/linux-toolchain`; m-bootloader pins `20250324.1` by SHA-256 |
| JieLi Windows toolchain 2.5.3 | used by FM1 Open; `C:\JL\pi32` |
| [pi32v2-llvm](https://github.com/jvitkauskas/pi32v2-llvm) / [pi32v2-isa](https://github.com/jvitkauskas/pi32v2-isa) | open assembler, linker, objdump and LLVM; builds FM-1 firmwares that run on hardware. Optimist builds with it natively on macOS arm64 and Linux x86-64; m-bootloader 3.0 pins release `pi32v2-23.1.6-2` |
| [pi32v2-rust](https://github.com/jvitkauskas/pi32v2-rust) | Rust 1.100.0 with a port to pi32v2, built on pi32v2-llvm (its description: "proof-of-concept"). Release `pi32v2-1.100.0-1` builds m-bootloader 3.0, m-apps and M-Unbricker. Licence file: Apache-2.0 |
| [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) `mvave-build.sh` | podman image with the JieLi toolchain and SDK files, hash-pinned; builds Felucca-family firmwares unchanged ([Getting Started](#wiki-getting-started)) |

#### Packaging and installing

| Tool | Notes |
| --- | --- |
| `fm1pkg.py` / `fm1pkg_make.py` (felucca-bsp, Felucca) | builds a `.fwsc` from an app and a loader ([Firmware Package Format](#wiki-firmware-package-format)) |
| `fm1_install.py` (felucca-bsp, Felucca, fm1-base) | USB-MIDI installer; `--info` reads the identity. Since 2026-11-05 it tries the **fast install** first (only the changed sectors, resumable) and falls back to the classic install with loaders that don't answer ([felucca-bsp 628cbd0](https://github.com/hugelton/felucca-bsp/commit/628cbd0); [Choosing a Base](#wiki-choosing-a-base)) |
| Web installers (Felucca family, fm1-base) | Chrome/Edge, Web MIDI with SysEx |
| M-UPGRADE (M-VAVE) | official updater, Windows/macOS |
| [fm1-linux-update](https://github.com/fuleo/fm1-linux-update) | stock updates from Linux |
| [Slipway](https://github.com/Discodave-Glitch/slipway) | Windows: firmware list and installer |
| [FM1Kit](https://github.com/ocean/FM1Kit) | Swift: install from iOS/macOS |
| [fm-static](https://seajaysec.github.io/fm-static/) | web installer for units with odd MIDI port names |
| [TransitFM1](https://github.com/Quixotic7/TransitFM1) | silent stopover firmware between two custom firmwares; answers as V15, writes the next firmware first sector last ([Update Protocol and Installers](#wiki-update-protocol-and-installers)) |
| [FM-1-RE](https://github.com/AL-255/FM-1-RE) `tools/fm1_ota.py` | the stock update protocol from Python (Linux, ALSA). `tools/verify_reflash_record.py` checks its recorded V15 install offline, without opening MIDI ports ([Update Protocol and Installers](#wiki-update-protocol-and-installers)) |
| [fm1-firmware-patcher](https://github.com/czietz/fm1-firmware-patcher) (Unlicense) | binary patches of stock V15 and V16 (detune, aftertouch, colours); the patched file may not be shared |
| [FM-1 Macropad Patch](https://github.com/smememe/fm1-macropad-patch) (MIT) | patch of stock V15: every input sends a USB-MIDI note |
| [fm1buddy](https://github.com/konsumer/fm1buddy) (GPL-3.0) | an ESP32-S3 touchscreen box (Freenove 2.8", no soldering) that runs an FM-1 or SMK-37 without a computer: installs firmware from SD or over Wi-Fi, backs up and recovers, routes USB and Bluetooth MIDI gear, records the FM-1's USB audio to WAV (README, 2026-11-26) |
| [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) `mooring/catalog.json` | a signed list of firmware packages ("Mooring firmware list", revision 11, issued 2026-11-16): 235 entries, each with its SHA-256, size, download address and loader family, plus the SHA-256 of each known update loader and where it comes from. `catalog.signed.json` is the signed envelope, `catalog.json.intoto.jsonl` an in-toto attestation. Which installer reads it is not said in the repository **[?]** |

#### Recovery and flash access

| Tool | Notes |
| --- | --- |
| [M-Flasher](https://github.com/jvitkauskas/m-flasher) | backup, restore, install, bootloader install; Windows, macOS, Linux |
| [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter) | RP2040 dongle: USB_KEY plus flash read/write |
| [jl-uboot-tool](https://github.com/kagaimiq/jl-uboot-tool) | JieLi flasher and dumper; source of `wl82loader.bin` |
| [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker) | soft-brick recovery over a plain cable; double-read full backup; Linux and Windows for flash work (no macOS SCSI back end), `softkey` on macOS too ([Recovery](#wiki-recovery)) |
| [flipper-fm1-recovery](https://github.com/merthsoft/flipper-fm1-recovery) | Flipper Zero as the USB key |
| `fm1_rescue` (Felucca family, felucca-bsp) | macOS: stock V15 back through download mode; `fm1_rescue.sh` / `fm1_rescue.py` in felucca-bsp take the UC25HQ80 flash too (fm1-base#36, 2026-11-21) |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader) (MIT) | replaces the stock bootloader: REC at power-on for download mode, PLAY for a recovery menu, a MIDI mode that installs a package from a browser installer with no firmware running, an SD card item. Rust since 3.0 (2026-11-22). Official M-VAVE updates put the stock bootloader back (3.0 release notes) ([Boot Chain and Bootloaders](#wiki-boot-chain-and-bootloaders)) |
| [M-Unbricker](https://github.com/jvitkauskas/m-unbricker) (MIT) | one working FM-1 or SMK-37 revives a broken one over a USB-C cable, from a web page: the working unit runs it from RAM, sends USB_KEY to the broken unit, writes a fresh m-bootloader and erases the rest up to `0xFEFFF`; it never writes `0xFF000` and up, nor the SMK-37's `0xC0000`–`0xC1FFF`. Tested FM-1 ↔ SMK-37 Pro both ways, by its author (README, 2026-11-26) |

#### Inspecting

| Tool | Notes |
| --- | --- |
| `objdump -d` (JieLi or pi32v2-isa) | look up a crash PC |
| `fm1_debug.py` (fm1-x0x debug builds) | register peek/poke, clock loop |
| `fm1_remote.py` (fm1-base) | drive the panel and read the screen over USB |
| [RemoteFM1](https://github.com/Quixotic7/RemoteFM1) | the FM-1 as a USB/Bluetooth panel for a firmware running on the computer ([Simulators and Emulators](#wiki-simulators-and-emulators)) |
| [jl-misctools](https://github.com/kagaimiq/jl-misctools) | JieLi containers and key files |
| [jieli-ida](https://github.com/donlon/jieli-ida) (MIT) | IDA Pro processor module and ELF loader for pi32v2, work in progress (tested with IDA Pro 9.4) |
| [m-apps](https://github.com/jvitkauskas/m-apps) (MIT) | Rust programs run from RAM without touching the flash (`hello`, `usbdisk`, `slots`, `mp3`, a launcher); `make run` starts one through M-Flasher's `run-ram` (0.9.2 or newer) and prints its log. Early. `AGENTS.md` lists traps found on the hardware |
| Ghidra + [ghidra-jieli](https://github.com/kagaimiq/ghidra-jieli) | disassemble stock firmware. **[RE]** FM-1-RE found that it mis-decodes the 6-byte long `call` (prefix `80 ff`), which broke flow-following, and that JieLi's own `objdump` decodes `app.bin` more accurately; its [`docs/04-toolchain-and-vendoring.md`](https://github.com/AL-255/FM-1-RE/blob/main/docs/04-toolchain-and-vendoring.md) shows how to wrap a raw `app.bin` for it. Load stock `app.bin` at `0x02000120` ([Memory Map](#wiki-memory-map)) |
| Emulators | see [Simulators and Emulators](#wiki-simulators-and-emulators) |
| `tools/fm1_bootarea.py` ([kmplngj/Felucca](https://github.com/kmplngj/Felucca)) | offline, read-only: names a dump's or package's boot area (V15, V16, m-bootloader), checks CRCs, reads the chip key and the declared clock |
| `tests/mul64_hload_check.py` (kmplngj/Felucca) | scans a build's disassembly for 64-bit multiplies next to 16-bit loads, the erratum's pattern ([Performance](#wiki-performance)) |
| `tools/fm1_diagnostics.py` (kmplngj/Felucca) | read-only collector of a device's health, input, crash and boot-clock data over the USB serial console |
| `tools/provenance.py` ([fm1-base](https://github.com/charlesvestal/fm1-base)) | finds lines copied from Felucca in a project, for relicensing ([fm1-base as a Base](#wiki-fm1-base)) |
| AI assistant skills | see [AI Skills](#wiki-ai-skills) |

#### Sources

Each tool's README, linked above. Checked on 2026-11-26 with GitHub's API (repository, description, licence file):
pi32v2-rust, fm1buddy, M-Unbricker, m-apps, jieli-ida; [m-bootloader](https://github.com/jvitkauskas/m-bootloader)
README and [release 3.0](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0);
[awesome-fm-1](https://github.com/cicloid/awesome-fm-1) `mooring/` at commit `671ce25` (2026-11-16);
[felucca-bsp](https://github.com/hugelton/felucca-bsp) `README.md` at `fdd709f`;
[fm1-base#36](https://github.com/charlesvestal/fm1-base/issues/36); [FM-1-RE](https://github.com/AL-255/FM-1-RE)
`docs/04-toolchain-and-vendoring.md`, `tools/README.md`, `docs/io/12-v15-reflash-proof.md`.

<sub>Source page: [Tools.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Tools.md)</sub>

---

<a id="wiki-ai-skills"></a>

### AI Skills

Many FM-1 firmwares are written with an AI coding assistant. A **skill** is a folder of instructions (a
`SKILL.md` file, plain Markdown) that an assistant such as Claude Code loads when a task matches it. A good skill
saves the assistant from re-learning the FM-1 every session. A bad one spreads a wrong "fact" into every project
that uses it. This page lists the FM-1 skills we know of, what they teach, and where they disagree with this wiki.

> **Read a skill like any other source.** A skill is a summary of other people's READMEs, written (often by an AI)
> at one date. Where it states a fact, look for the fact's tag on this wiki. Where the two disagree, the point is
> in [Open Questions](#wiki-open-questions). See also "Using AI assistants" in [Contributing](#wiki-contributing).

#### mvave-fm1

The thread ["Claude skill"](https://www.reddit.com/r/MVaveFM1/comments/1xh6o7m/claude_skill/), posted on
r/MVaveFM1 by u/LordApophis99 (October 2026): "Did my best to make you guys a claude skill for
interacting/building firmwares". It links the repo
[github.com/maxfridbe/mvave-fm1](https://github.com/maxfridbe/mvave-fm1) (MIT, first published 2026-10-22): two
Claude Code skills and a podman build container.

| Part | What it covers |
| --- | --- |
| `skills/mvave-fm1-firmware/` | Back up, install (ORBIT as the worked example), go back to stock, unbrick: device states and USB IDs, the SysEx update protocol, the flash map, the tools, eight hard safety rules, and "lessons from a real run" on Linux. |
| `skills/mvave-fm1-software-development/` | Write firmware: five development paths (Felucca family, FM1 Open, bare metal, binary patches of stock, modular builders), the hardware API of Dinghy's `platform.c`, the memory and flash maps, the chip's rules as Dinghy's build enforces them, build and package steps, package identities, a catalogue of ~130 firmwares by lineage, and a list of non-negotiables for shipping. |
| `docker/Containerfile`, `mvave-build.sh` | A podman image with JieLi's Linux toolchain and the three SDK files, all pinned by SHA-256, that builds Felucca-family firmwares (Dinghy, Felucca, ORBIT, SLOOP, Optimist) unchanged. See [Getting Started](#wiki-getting-started). |

**How to use it.** Copy or symlink the two folders in `skills/` into `~/.claude/skills/` (or a project's
`.claude/skills/`); the assistant then loads them when you ask it to back up, flash or write FM-1 firmware. They
are also plain Markdown, so you can read them yourself. The skills' own order of work: **back up first**, then
flash, then develop.

**What it says it verified** (its README, 2026-10-22), which is a good model for any skill:
- **[HW]** on one FM-1 under Linux: the identity read, a full-flash backup read twice and compared (with
  [MvaveFM1Unbricker](https://github.com/Quixotic7/MvaveFM1Unbricker)), and an install of the ORBIT 0.7.1 release
  package, after which the unit answered `FM-1_900`.
- **[CODE]** In CI (GitHub Actions): the image built with the hash-checked toolchain, and Dinghy, Felucca and
  ORBIT built with no failing step. No container-built package had been flashed.
- **Not verified:** flashing a container-built package, rolling back from a custom firmware to stock, and the
  claims taken from other repositories' docs. The firmware catalogue comes from the
  [FM-1 resource hub](https://github.com/aroum/fm1-custom-fw) README; only the platform bases were read in depth.

**Useful things in it that this wiki did not have** are now on their pages, each with its source:
the container build ([Getting Started](#wiki-getting-started)); the Linux recovery lessons and the ways into ROM boot
without hardware ([Recovery](#wiki-recovery)); the package identities ([Update Protocol and
Installers](#wiki-update-protocol-and-installers)); the Felucca-family flash map ([Flash Storage](#wiki-flash-storage));
Dinghy's build checks ([Memory Map](#wiki-memory-map), [Debugging](#wiki-debugging)).

##### Where the skills and this wiki disagree

As of 2026-10-29. Each is in [Open Questions](#wiki-open-questions).

| The skill says | This wiki says | Notes |
| --- | --- | --- |
| "no FPU", "integers only" | single-precision FPU with `-mfprev1` **[SDK] [CODE]** | The skill repeats Dinghy's `docs/RULES.md`. Dinghy's build has no float support linked; the chip's FPU is another matter. |
| SoC "AC7911B" | "AC79118B" from the first r/MVaveFM1 thread **[?]** | The hub reads the marking from board photos. |
| Flash "inside the package (Puya P25Q80H)" | a part soldered as SOIC-8 (felucca-bsp's notes on a bigger flash) | |
| OTA loader on USB `4D4A:4155`, ORBIT's included | Felucca's loader, and ORBIT's, are `1209:0002` "Felucca Update" **[CODE]** | `4D4A:4155` is from the hub's notes on M-VAVE's loader. |
| Audio "into an external codec" | disputed: external codec or internal DAC | |
| RemoteFM1 and TransitFM1 answer as `FM-1_015` | RemoteFM1 0.2 answers as `FM-1_52XXYYZZ` (its README, 2026-10-28) | the skill was written at 0.1; projects move fast |

None of these is a reason to avoid the skill. They are the reason to keep the tags.

##### Suggestions from the thread

- **Add fm1-base.** A commenter suggested adding [fm1-base](https://github.com/charlesvestal/fm1-base) to the
  development skill, as a base with "BLE, WIFI, Velocity, USB Audio, Dual Core, USB Midi, Aftertouch", "much
  better than using Felucca as base", but not GPL, so GPL engines from other firmwares can't easily be brought in.
  As of commit `5607a60` the skill's five paths don't include it. What fm1-base offers and what its licence
  allows in each direction: [fm1-base as a Base](#wiki-fm1-base).
- **Make the firmware skill generic.** The same commenter noted that `mvave-fm1-firmware` is written around ORBIT
  (its install example, rescue keys, identities and file formats). Most of it holds for any Felucca-family
  firmware (the update protocol, MvaveFM1Unbricker, the safety rules), but the identity `FM-1_900`, the loader name
  `ota-FM-1_9XX`, OCT− rescue and ORP7/OPB2 files are ORBIT's. If you use it for another firmware, swap those for
  your firmware's ([Update Protocol and Installers](#wiki-update-protocol-and-installers), "Package identities").
- u/kmplngj replied that he would check what he could use, and pointed to the skills and tooling in his Felucca
  fork (below).

#### Other skills and agent kits

| Project | Licence | What |
| --- | --- | --- |
| [fm1-base](https://github.com/charlesvestal/fm1-base) `felucca-to-fm1-base` | MPL-2.0 | Moves a Felucca-based firmware onto fm1-base, keeping its GPL ([Choosing a Base](#wiki-choosing-a-base)). |
| [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) | CC BY-NC 4.0 (its `LICENSE`; the ported firmware code stays under its own licences) | A prompt, an agent playbook (`AGENTS.md`) and a kit for porting an FM-1 firmware to the SMK-37 with a coding agent, keeping the FM-1 build byte-identical; hardware map, pitfalls, mapping patterns ([SMK-37](#wiki-smk-37), [Programming Guide](#wiki-programming-guide)). |
| [Felucca Editor](https://github.com/hunterxiong2026/fm1-felucca-editor-2026) | MIT | Edits Felucca 1.5 sounds, tracks and songs over SysEx; also packaged as a Claude skill. Chinese README. |
| [SLOOP Editor Skill](https://github.com/hunterxiong2026/fm1-sloop-editor-2026) | MIT | Drives SLOOP 2.4.1 over SysEx (a DeepSeek harness skill). Chinese README. |
| [kmplngj/Felucca](https://github.com/kmplngj/Felucca) `.agents/skills/` | GPL-3.0-only | A Felucca fork run largely by agents (below). |
| Dinghy's [docs/RULES.md](https://github.com/zvenson/dinghy/blob/main/docs/RULES.md) | GPL-3.0 | Not a skill, but written to be read by agents and people; the source of most of mvave-fm1's "chip rules". |

(Descriptions from each README and [awesome-fm-1](https://github.com/cicloid/awesome-fm-1), October 2026; fm1-to-smk37's
licence from its `LICENSE` at `54252ff`, checked 2026-11-26.)

#### kmplngj's Felucca fork: skills and tooling

[kmplngj/Felucca](https://github.com/kmplngj/Felucca) (Jan Kampling, GPL-3.0-only) is a personal fork of
Felucca that collects features from upstream and other forks and works on CPU, RAM and size. Its agent set-up is
the most complete public one for FM-1 work we know of (commit `c543e24`, 2026-10-29) **[CODE]**:

- **One set of instructions for every agent.** `AGENTS.md` holds the commands, the architecture, the invariants
  ("three builds": firmware, host tests and browser emulator compile the same sources; every resource budget;
  older saved data still loads) and a table "before you … read …". `CLAUDE.md` only imports it, so Claude Code and
  Codex read the same file. Skills live in `.agents/skills/`.
- **Six skills:** `issue-delivery` (an issue or PR through validation, review and hand-off, or an explicitly
  requested backlog), `full-stop` and `full-send` (the same, ending at a verified PR, or merging once every gate
  passes), `pr-testing` (writing FM-1 hardware test steps and expected results for the user), `firmware-watch`
  (reviewing other firmwares' commits for ideas worth adopting, with a JSON/JSONL ledger of what was assessed) and
  `sol-loop` (a bounded code review by another model). `docs/ai-workflows.md` explains them for other projects.
- **No merge without hardware.** Tagged releases need an FM-1 test report and the maintainer's approval; agents
  write the test steps, the owner runs them.
- **Measurement tools** (in `tools/` and `tests/`): a read-only device diagnostics collector over the USB serial
  console (`tools/fm1_diagnostics.py`; boot clock registers, crash context, render-stage timing as opt-in build
  flags), an offline boot-area identifier for dumps and packages (`tools/fm1_bootarea.py`: M-VAVE V15/V16 or
  m-bootloader, CRCs, chip key, the clock declared in `isd_config.ini`), a static scan of the disassembly for the
  64-bit-multiply erratum pattern (`tests/mul64_hload_check.py`), golden-hash and CPU-baseline regression tests,
  a per-function target budget check on the disassembly (`tests/target_budget.py`), and screenshots over USB.
- **Dated investigation notes** in `docs/` (audio deadline misses on note attacks, the second core's idle polling,
  display power), each with the exact images tested. The hardware findings are on [Second Core](#wiki-second-core),
  [Display](#wiki-display) and [Clocks and Power](#wiki-clocks-and-power).

#### Writing a skill for the FM-1

What the good ones do:
- **Say what was verified and how**, and what was only read. mvave-fm1's "Status" section and ORBIT's release
  notes are examples.
- **Link sources** for each fact, and date them.
- **Put safety first**: a verified full-flash backup before any write; never write below `0x4000`; keep an update
  path in every firmware ([Recovery](#wiki-recovery)).
- **Point at this wiki's tags** rather than copying tables that will go stale.

#### Sources

- [mvave-fm1](https://github.com/maxfridbe/mvave-fm1) README, `readme/build-container.md`, both `SKILL.md` files
  (MIT, © 2026 maxfridbe), commit `5607a60` (2026-10-22).
- [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) (CC0), "Tools" and "Editors" entries.
- [RemoteFM1 README](https://github.com/Quixotic7/RemoteFM1) (0.2.3, 2026-10-28).
- [Dinghy docs/RULES.md](https://github.com/zvenson/dinghy/blob/main/docs/RULES.md).
- The r/MVaveFM1 thread ["Claude skill"](https://www.reddit.com/r/MVaveFM1/comments/1xh6o7m/claude_skill/),
  posted by u/LordApophis99; a commenter's reply (name not recorded here); u/kmplngj's reply.
- [kmplngj/Felucca](https://github.com/kmplngj/Felucca) `AGENTS.md`, `CLAUDE.md`, `.agents/skills/*/SKILL.md`,
  `docs/ai-workflows.md`, `docs/diagnostics.md`, `docs/boot-area-survey.md`, `docs/mul64-hload-audit.md`
  (GPL-3.0-only; commit `c543e24`, 2026-10-29).

<sub>Source page: [AI-Skills.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/AI-Skills.md)</sub>

---

<a id="wiki-open-questions"></a>

### Open Questions

Things nobody has settled in public, or where sources disagree. If you can answer one, add the measurement or
the source, move the fact to its page with the right tag, and leave a line here saying it was resolved.

Each entry: **the question**, what we know, and how to find out.

#### Hardware

1. **The audio converter.** Felucca's HAL says ALNK0 I2S feeds an "external codec"; FM-1-RE says an "internal
   audio DAC". Which part is it, and what do the control lines PC0, PC1, PC2 and PC6 do?
   *Since:* the resource hub (`REVERSE_ENGINEERING.md` §1.2, October 2026) reads an external codec with PC0 = MCLK,
   PC1 = BCLK, PC2 = LRCK, PC6 = the codec's power/reset, from photos and JieLi's reference schematics, but gives no
   codec part number ([Audio Output](#wiki-audio-output)).
   *Since:* two code sources contradict the hub on PC6. felucca-bsp's `boards/fm1/fm1_audio.h` says PC6 "is the I2S
   data line, not a codec reset or mute pin"; FM1 Open's `app/board/fm1_audio.h` calls it the DAC line. The part
   itself is still unknown ([Pinout](#wiki-pinout), November 2026).
   *Since:* FM-1-RE's later notes on stock V13 (`docs/io/03-audio-dac.md` §5.2, §5.3, marked med) find the synth
   sent through the `0x12E00` block (ALNK0), with set-up code configuring PC0, PC1, PC2 and PC6, while its overview still
   says "internal audio DAC". So stock firmware likely uses the same output as the open firmwares; the part on the
   other end is still unknown ([Audio Output](#wiki-audio-output)).
   *How:* a board photo with the part number; a datasheet; probe the lines.
2. **The true sample rate.** Open firmwares assume 44,100 Hz; FM-1-RE reports the stock audio server at 44,118 Hz.
   Is the rate the same under 360 and 320 MHz? *How:* record a long sine from the FM-1 and measure its frequency
   against the computer's clock, under each bootloader.
   *Since:* mostly answered under 360 MHz. One frame is 544 ticks of the 24 MHz crystal, so the rate is about
   44,117.6 Hz [CODE] (felucca-bsp `docs/BOARD_IO.md`); macOS clocked the FM-1's USB audio at 44,122 Hz [HW]
   (felucca-bsp [d18879b](https://github.com/hugelton/felucca-bsp/commit/d18879b)); FM1 Open sets
   `FM1_AUDIO_HARDWARE_RATE 44118U`. The audio PLL is a separate one from the CPU's, so the rate should not change
   at 320 MHz, but no one has measured it there yet ([Audio Output](#wiki-audio-output)).
3. **The instruction cache.** Size, ways, line size, replacement policy, and whether lines can be locked. DUB-1's
   notes say 32 KB, 8 ways × 4 KB, 32-byte lines; the SDK has `CACHE_LINE_COUNT 32` and `ICACHE_WAY`/`DCACHE_WAY`
   registers. *How:* time a loop over code of growing size from XIP; read the SDK's `cache.h` users.
   *Known so far:* running DUB-1's 55 KB audio path from SRAM instead of XIP cut its peaks by up to 35% and stopped
   its dropouts ([Performance](#wiki-performance)), so misses are costly; the size itself is still unmeasured.
   The **data** cache is now known: 8 ways of 4 KiB, which can be turned into RAM at `0x01F28000` (felucca-bsp
   `docs/EXPERIMENTAL.md`; [Performance](#wiki-performance)). The instruction cache is still open.
4. **The D-cache and DMA.** Must DMA buffers be flushed or kept out of the D-cache? Felucca-family firmware keeps DMA
   buffers in plain RAM and has worked, but no one has written down why.
5. **The cycle counter.** Resolved: see below.
6. **The stall counters** (`C0_IF_UACNT`, `C0_RD_UACNT`, `C0_WR_UACNT`): the SDK's `cpu_effic_calc` reads them.
   Do they count on the FM-1, and do they show I-cache misses?
   *Since:* like the cycle counter, they count once `DBG_CON` bits 0–2 are set
   ([Performance](#wiki-performance)). Whether they show cache misses is still unknown.
7. **SRAM in total.** The SDK says 578 KB; firmwares use 512 KB at `0x01C00000`. Where is the rest, and can a
   firmware use it?
8. **Subnormal floats.** Does the FPU slow down on subnormal numbers, or flush them? *How:* time a loop on
   subnormal and normal operands.
9. **Flash timing.** Sector erase and page program times of the stock part (`856014`), and whether XIP reads stall
   the other core during them.
   *Since:* the times are measured on the Puya part: a 4 KiB erase takes 17–18 ms, a page program 1.70 ms
   (felucca-bsp [#46](https://github.com/hugelton/felucca-bsp/pull/46); [Flash Storage](#wiki-flash-storage)). Still
   open: the same on the UC25HQ80 (`B36014`), whether erase-suspend works there, and the other core during an erase.
10. **Battery.** The ADC reading against the battery's voltage, and the battery cost of M-VAVE's voltage settings.
    *Since:* stock V13 turns a 256-reading average of ADC channel 3 into four levels at raw values of about 520,
    531, 550 and 591, and switches GPIO 149 around each reading (FM-1-RE `docs/io/07-input.md` §4.2;
    [Clocks and Power](#wiki-clocks-and-power)). **[RE]** The voltages those values stand for, and what
    GPIO 149 does, are still open.

11. **The chip's exact part.** The first r/MVaveFM1 thread says AC79118B; the resource hub reads AC7911B, QFN-48,
    marking `JL C156211-11A-B`, from board photos; mvave-fm1 repeats AC7911B. FM-1-RE reads its unit's marking as
    `C156211-11B8`, **LQFP48** (`docs/01-firmware-analysis.md`), against the hub's QFN-48. *How:* a sharp photo of
    the marking and the package's leads.
12. **Where the flash is.** The hub says the Puya P25Q80H die is inside the SoC package (SiP), on PD0–PD6;
    felucca-bsp's experimental notes speak of replacing "the stock SOIC-8". Is there an 8-pin flash on the board?
    *How:* a board photo; the AC7911B datasheet's package description.
13. **SDRAM in the package?** The hub says the AC7911B comes as AC7911BB with 8 MB of SDRAM inside, or AC7911BA
    with 2 MB. This wiki says there is no external RAM (`0x04000000` absent, [SDK] [RE]). Which variant is on the
    FM-1, and does anything answer at `0x04000000`? *How:* the marking's suffix; a careful read probe from a debug
    build (it may fault: read with the guards in mind).
14. **The TRS jack's circuit.** The hub says it only passes MIDI in, through an input buffer, and that PH7 (UART1
    TX) shares the package pin with PH8. *How:* trace the jack on a board photo.
    *Since:* the resource hub's `HARDWARE_MODS.md` lists a DIN-5 MIDI-out mod on pin 39 with a 74LVC1G07 buffer
    [?]; its firmware repository is gone and upstream Dinghy has no MIDI out ([Pinout](#wiki-pinout)).
    *Since:* stock V13 has a UART transmit path: it copies incoming MIDI into the UART's TX DMA as MIDI thru
    (FM-1-RE `docs/io/05-midi.md` §1, §2.1) **[RE]**. Whether that pin reaches the jack is the same question
    ([MIDI and USB](#wiki-midi-and-usb)).
36. **The V15 supply voltages.** Two readings disagree. A static reading of V15's code (fc79, fm1-x0x#21) gives
    I/O 3.2 V, VDC14 1.60 V and SYSVDD 1.38 V. m-bootloader's RAM-app probe read I/O 3.5 V, core 1.20 V while V15
    or V16 ran, and saw 3.2 V only from the 016 bootloader until its firmware starts. The two may have been read at
    different moments ([Clocks and Power](#wiki-clocks-and-power)). *How:* read the P33 registers from inside a running
    V15 build, under load, and measure the rails with a meter.

#### CPU

15. **Is there an FPU?** JieLi's SDK and Felucca, DUB-1 and FM1 Open compile with `-mfprev1` and use `float` on
    hardware. Dinghy's `docs/RULES.md` (the SLOOP line), and mvave-fm1's skills after it, say "there is no FPU and
    no libgcc", so floats fail to link. The likely reading is that Dinghy's build links no float support, not that
    the chip lacks an FPU, but no one has written that down. *How:* build a float test with `-mfprev1`, run it on
    a unit and time it against the same code built soft-float.
    *Since:* M-VAVE's V13 links software helpers for doubles only, none for single floats (FM-1-RE
    `docs/function-index.md`; [Performance](#wiki-performance)) **[RE]**, which fits single floats in hardware.

16. **The 64-bit multiply erratum.** Which exact instruction pairs fail? Is 320 MHz clear of it? Does it ever hit
    float code? (felucca-bsp `docs/CPU.md`.) A new case: the 48 kHz USB resampler `uac_tap48` had the pattern
    (felucca-bsp [#16](https://github.com/hugelton/felucca-bsp/issues/16), 2026-11-18). Is 396 MHz
    ([Clocks and Power](#wiki-clocks-and-power)) worse for it?
17. **The second core's misreads.** Why do some units' core 1 misread shared RAM? Is it the supply, the clock, the
    bus? Is it fixed by M-VAVE's voltages? (melodee#17, fm1-x0x#10.) Stock firmware starts core 1 too (V13 and V15:
    [Second Core](#wiki-second-core)), so a stock unit's core 1 runs under M-VAVE's voltages; whether stock code ever
    shows the fault is not known.
18. **Flag gains.** What do FM1 Open's flags (`-flto`, `-pi32v2-enable-simd=true`, `-pi32v2-large-program=true`,
    IPRA, `rep-memop`) gain on real DSP code, and do they change float results?

19. **The second core's idle polling.** On one unit, pacing the worker's idle loop (32 NOPs in RAM between
    mailbox polls) stopped invalid jobs that appeared even with an empty job (kmplngj/Felucca, 2026-10-22). Is
    this the same fault as the misreads above? Does it hold on other units, and why does polling rate matter?
    *How:* the same paired test on units known to misread.
37. **Two cores at 360 MHz under m-bootloader.** One user's Skiff unit crashed with both cores on at 360 MHz under
    m-bootloader, but not under the stock 015 or 016 bootloaders, and not at 320 MHz; another unit was unaffected
    (m-flasher [#55](https://github.com/jvitkauskas/m-flasher/issues/55), 2026-11-14/15). What differs between the
    bootloaders' hand-over that the second core cares about? *How:* compare the clock and supply registers each
    bootloader leaves; repeat on more units.
38. **`DBG_CON` left on.** Setting bits 0–2 starts the cycle and stall counters (Q5, Q6). Is it safe to leave them
    set while a firmware runs, or do they arm debug faults? *How:* run a firmware with them set for hours.
39. **Cache-RAM ways and the other masters.** Can the second core and DMA read and write data-cache ways turned
    into RAM at `0x01F28000`? *How:* a test from core 1 and a DMA transfer into a cache-RAM way.

#### Memory map

20. **The XIP offset in the stock image.** Resolved: see below.
21. **The stock clock in the app.** FM-1-RE reads a `pll_clock_init` → 240 MHz in V13's start-up; measurements under
    M-VAVE's bootloader, with an open firmware running, give 360 MHz. What does V15's own start-up set, and when?
    *Since:* the bootloaders' hand-over is now measured (015: 360 MHz, 016: 320 MHz; m-bootloader
    `docs/STOCK-V15-V16.md`), but neither probe sees what the stock app sets afterwards.
40. **m-bootloader 1.2: 320 or 360 MHz?** felucca-bsp read 320 MHz with PLL1 off under m-bootloader 1.2;
    m-bootloader's SPEC, its 1.3 notes and 1.2's source say 360 MHz ([Clocks and Power](#wiki-clocks-and-power)).
    Was the felucca-bsp reading taken on a unit with V16's boot area? *How:* read the clock registers under 1.2 on
    a unit with V15's boot area.

#### Installing

22. **Installs that stall half-way** ("the loader stopped answering" after ~half the requests). A USB drop, or the
    loader's poll falling behind? *How:* log the last request and its timing in the installer; a USB capture.
    *Since:* one cause is known for new hosts: the device drops an answer whose declared length is wrong, and a
    stock install stalled on its last 481-byte request that way (FM-1-RE `docs/io/12-v15-reflash-proof.md`, one unit,
    2026-09-04) **[HW]**. Felucca-family installers declare the length from the data, so it does not explain their
    stalls ([Update Protocol](#wiki-update-protocol-and-installers)).
23. **m-bootloader and full packages.** Which installers keep m-bootloader and which put the stock one back?
    (SLOOP's kept it; M-VAVE's and Baud Girl's restore stock.) *Since:* M-UPGRADE's V15→V16 update puts the stock
    016 bootloader back (m-bootloader [v3.0 notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0));
    m-bootloader's own MIDI mode writes only the app, never a bootloader ([Boot Chain](#wiki-boot-chain-and-bootloaders)).
    Other installers are still to be listed.
24. **The loader's watchdog.** How long can the update loader go without a request before it gives up, per base?
    *Since:* the host side of M-UPGRADE is known: it waits 2,000 ms after each upgrade command and 8,000 ms per
    receive, with no keep-alive (FM-1-RE `docs/io/11-ota-protocol.md`, decompiled) **[RE]**. The loaders' own
    limits are still open.

25. **USB IDs of the update loaders.** Resolved for M-VAVE's loader: see below.
26. **V16.** Since 2026-10-21 M-VAVE's download address serves V16. Mostly answered (November 2026): V16 answers
    `FM-1_016`; Felucca and fm1-base install over it and back (Felucca
    [#329](https://github.com/hugelton/Felucca/issues/329), felucca-bsp
    [#17](https://github.com/hugelton/felucca-bsp/issues/17)); where it stages its loader depends on the package's
    VM record (m-bootloader SPEC §11.7) ([Update Protocol](#wiki-update-protocol-and-installers)). Still open: does it
    answer the soft key `F0 22 24 35 7D F7`? And the file at the download address hashed `d017fb65…` on
    2026-10-29, while the hub lists `a21368e0…` for V16 (2026-10-21): has V16 been re-issued?
27. **The V15 region hash on real units.** One unit reporting `FM-1_015` had a firmware-region hash
    (`0x4000…0x92FFF`) of `8c1d13a5…`, not the official file's `6edf3c37…` (mvave-fm1, 2026-10-22). Was it an
    earlier V15 build, or does stock V15 write inside its own app area? *How:* compare dumps from several V15
    units sector by sector.
28. **Download-mode sessions that end.** On one Linux run, the chip reset back to normal after one tool run in
    download mode (`info`, then `backup`, failed). A timeout in the ROM, or the host re-probing the disk?
    *How:* time how long the ROM stays in download mode idle, on Linux and Windows.
29. **The watchdog's timeout codes.** Dinghy documents `0xA` = 1 s to `0xF` = 32 s for `P3_WDT_CON`; 8 s for
    `0x0D` assumes a doubling per step. *How:* time a reset with no feed.
30. **Can anything run stock firmware off the device?** RemoteFM1's README says no emulator exists for the FM-1's
    CPU, so stock firmware can't run on a computer; fm1-emu and fm1-emulator run community firmware images
    unchanged ([Simulators and Emulators](#wiki-simulators-and-emulators)). Do they run stock V15?

31. **The clock after a V16 install.** Resolved: see below.
32. **A GPL firmware with Bluetooth MIDI.** fm1-base's own BLE stack links nothing of JieLi's and its parts are
    MPL-2.0, Apache-2.0 and BSD-2-Clause. Can a GPL-3.0 firmware ship it, as this wiki reads the licences?
    fm1-base states the JieLi-library case, not this one ([fm1-base as a Base](#wiki-fm1-base)). *How:* ask the
    fm1-base maintainers to state it.
    *Since:* fm1-base's Ableton Link option is GPL-3.0-only and needs the own BLE and WiFi stacks; the build refuses
    it unless the firmware declares `licence = "GPL-3.0-only"`, and fm1-base ships `examples/link` that way
    (its README and LICENSING.md, November 2026). So fm1-base itself builds GPL firmware on its own stacks. An
    explicit statement for a GPL firmware without Link is still missing.
33. **m-bootloader on the UC25HQ80.** *Since (November 2026):* the sources still disagree. m-bootloader's README
    dropped its UC25HQ80 warning ([eb4f2c1](https://github.com/jvitkauskas/m-bootloader/commit/eb4f2c1),
    2026-11-23) and its author answered "Yes" when asked whether 2.4 was tested on a `B36014` unit
    (m-bootloader [#37](https://github.com/jvitkauskas/m-bootloader/issues/37)), but the
    [v3.0 notes](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.0) list only a Puya FM-1 as tested,
    and M-Flasher's dialog still warns. The earlier history:
    M-Flasher warns against installing m-bootloader on the newer flash
    (`B36014`; jvitkauskas/m-flasher#13), yet one UC25HQ80 unit reports m-bootloader `2.3-6bc8f45` installed and
    working (fm1-dub#14, 2026-11-22): installed with M-Flasher 0.12.1 (macOS), the unit rebooted normally, Device
    info "Firmware check: OK", and since then SHRUB v1.29, DUB-1 and stock V15 installed on it without trouble
    (M-Flasher and DUB-1's web installer). The owner calls it one unit, not proof: the failure in m-flasher#13
    (a UC25HQ80 that didn't boot after the same kind of install) used M-Flasher 0.7.0. Is the warning still needed
    with 0.12.1, and did something change between the versions? *How:* more UC25HQ80 installs with 0.12.1;
    M-Flasher's changelog between 0.7.0 and 0.12.1.

#### The SMK-37

34. Elite hardware behaviour is inferred from the Pro's (m-bootloader SPEC §13). Who has an Elite to test?
    m-bootloader 3.0 itself has not been tested on any SMK-37 yet (its v3.0 notes). fm1-to-smk37 builds Elite and
    MKE-P37 packages too, but checked its facts only on an SMK-37 Pro (its README, 54252ff, 2026-10-17).
41. **SMK37 Open and the calibration sector.** SMK37 Open keeps the FM-1's layout, so its USER region
    `[0x7C000, 0xFF000)` spans the SMK-37's calibration and Bluetooth sectors `0xC0000`–`0xC1FFF`. It doesn't read
    the factory calibration; does its firmware or updater ever write there? ([SMK-37](#wiki-smk-37)) *How:* dump
    `0xC0000`–`0xC1FFF` before and after an SMK37 Open install and use.
    *Since:* the region is wider than that. It starts inside the SMK's stock app area (which runs to `0x9CFFF`) and
    covers the stock VM, USRFLASH (presets and wheel values) and USR too; its VM and BTIF sit below `0x7C000`
    (`sdk/Package.cs`). fm1-to-smk37 reads stock 016's table and says an SMK package should carry that table, with
    the stock flags, so the official loader treats it the same way (02 §2.3). **[RE]** So also: does the stock
    loader or stock firmware act on SMK37 Open's table, and what does stock firmware do with USRFLASH afterwards
    (a blank USRFLASH has been seen to make it erase the calibration)? *How:* also dump `0xC2000`–`0xEAFFF`.
43. **Does stock SMK-37 016 answer the soft key?** m-bootloader's SPEC §4.2 says stock 016 on an SMK-37 Pro
    answered `F0 22 24 35 7D F7` on the first "… Private" port; fm1-to-smk37 (02 §2, §3.1) says only Felucca-family
    loaders and apps understand it, not the stock app, and stages its own loader first for a backup. Which port did
    each try? ([MIDI and USB](#wiki-midi-and-usb)) *How:* send the soft key from stock 016 on each of the SMK's MIDI
    ports and note which, if any, restarts into the loader.

#### Display

35. **The backlight off without losing the keys.** PA2 drives both. Can the ST7789's own brightness command
    (`0x51`) darken this panel, given that one experiment with `0x51`/`0x53` gave wrong colours? *How:* a minimal
    test sending only `0x51` after the normal start-up, colours checked.
    *Since:* M-VAVE's own panel set-up sends `51 FF` (Dinghy `docs/NEWER-FM1-SCREEN.md`; [Display](#wiki-display)), so
    the command is accepted by this panel; dimming with lower values is still untested.
    On the SMK-37 the question doesn't arise: it has no backlight pin, and the screen is on whenever the unit is
    (fm1-to-smk37 01 §3, verified).
42. **The newer panels at 60 MHz.** Dinghy's notes say the newer panels need the display clock at 12 MHz;
    fm1-base's `lcd_panel` option sends M-VAVE's set-up but keeps 60 MHz ([Display](#wiki-display)). Do newer panels
    work at 60 MHz once fully set up? *How:* run fm1-base with `lcd_panel = true` on a newer unit.
    For the SMK-37's panel, fm1-to-smk37 disagrees with itself: `BAUD` 4, about 12 MHz, verified (01 §3), against
    "the SMK's 20 MHz LCD clock" (10 §5).

#### Resolved

- **20. The XIP offset in the stock image** (2026-11-26, this wiki's reading). The stock app is linked at
  `0x02000120` like the open firmwares; FM-1-RE's addresses of code and data in `app.bin` are 0x120 low. Evidence
  from FM-1-RE's own data: the package's `entry-point` is `0x02000120`, the start-up's jump and core 1's entry land
  0x120 above the functions FM-1-RE finds, its tables sit 0x120 below the code's pointers, and its `.data` copy fits
  the file only at `0x02000120`. fm1-to-smk37 says the same for stock 016. FM-1-RE itself does not conclude **[RE]**.
  Now in [Memory Map](#wiki-memory-map).
- **25. USB IDs of the update loaders** (2026-09-04 capture). `4D4A:4155` is **M-VAVE's own loader**: it enumerated
  that way and answered `ota-FM-1_015` between the two steps of a stock V15 install (FM-1-RE
  `docs/io/12-v15-reflash-proof.md`, one unit) **[HW]**. ORBIT's and Felucca's loaders use `1209:0002` "Felucca
  Update" by their sources, and m-bootloader's MIDI mode `1209:0002` "FM-1 Update" (SPEC §11.6); mvave-fm1's skill,
  which put ORBIT's loader at `4D4A:4155`, has not been checked with `lsusb`. FM-1-RE's July notes say a shrunk test
  loader came back as `4C4A:C755` (`docs/ota-loader-shrinking.md`). Now in [MIDI and USB](#wiki-midi-and-usb).

- **5. The cycle counter** (2026-11-21). `C0_TL_CKCNT` counts only when bits 0–2 of `DBG_CON` (`0x1EEE344`) are
  set: 360,031 counts per ms with them, 0 without (felucca-bsp
  [#18](https://github.com/hugelton/felucca-bsp/issues/18), [dfa1648](https://github.com/hugelton/felucca-bsp/commit/dfa1648)).
  Now in [Clocks and Power](#wiki-clocks-and-power). Whether that is safe to leave on: Q38.
- **31. The clock after a V16 install** (2026-11-21). M-UPGRADE's V15→V16 update writes V16's boot area (JieLi SDK
  1.2.13's bootloader), which starts the app at 320 MHz with PLL2 off (m-bootloader `docs/STOCK-V15-V16.md`,
  [121cfbe](https://github.com/jvitkauskas/m-bootloader/commit/121cfbe); v3.0 notes). Now in
  [Clocks and Power](#wiki-clocks-and-power) and [Boot Chain](#wiki-boot-chain-and-bootloaders). What V16's app then
  sets for itself is part of Q21.

<sub>Source page: [Open-Questions.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Open-Questions.md)</sub>

---

<a id="wiki-glossary"></a>

### Glossary

| Term | Meaning |
| --- | --- |
| **AC791N / AC79 / WL82** | JieLi's chip family in the FM-1 and SMK-37. "AC79" in SDK names, "WL82" in the CPU directory and the ROM's USB name. |
| **ALNK0** | The chip's audio link (I2S-style) block; feeds the audio output by DMA. |
| **App slot** | The flash space for the application image: `0x8DFBC` bytes from flash `0x4120`. |
| **BTIF** | A small flash region for Bluetooth pairing data. |
| **Boot stub** | A small piece at the start of the app area (ChoralRoot's: flash `0x4120…0x4FFF`) that checks the firmware before starting it and falls back to update mode after a cut-off write. |
| **BSP** | Board support package: the code that drives one chip and board (clock, interrupts, flash, USB, pins). felucca-bsp is the FM-1's shared one. |
| **Cache RAM** | Data-cache ways (4 KiB each, at `0x01F28000`) switched to plain RAM. Fewer ways left as cache make big flash reads slower. |
| **Chip key** | A 16-bit key used to encrypt the app area in flash (`0x980F` on known FM-1s). |
| **Download mode / UBOOT** | The mask ROM's USB mode (`4C4A:8057`), for reading and writing flash with no firmware running. Its USB name reads "WL80UBOOT1.00"; as a disk it shows as "WL82 UBOOT1.00" (SCSI vendor `WL82`, product `UBOOT1.00`), seen so on an SMK-37 Pro. |
| **ENC** | JieLi's simple stream cipher (CRC16-based key schedule). |
| **Fast install** | felucca-bsp's update loader mode (2026-11): the installer sends a per-sector CRC table, and only the 4 KiB sectors that differ are sent and written; a cut-off install resumes. Loaders and hosts without it use the classic install. |
| **`.fwsc`** | The firmware package file. See [Firmware Package Format](#wiki-firmware-package-format). |
| **HSB / LSB** | The high-speed and low-speed bus clocks (180 and 60 MHz at stock). Peripheral dividers are set against LSB. |
| **Identity** | The `FM-1_nnn` string a firmware or loader answers in the update handshake; installers use it to tell firmwares apart. |
| **isd_config** | A config blob in the boot area that encodes the chip key. |
| **JLFS** | JieLi's flash directory format (32-byte entries with CRC16). |
| **M-UPGRADE** | M-VAVE's updater application, and the USB-MIDI SysEx update protocol it uses. |
| **Mask ROM** | Code fixed in the chip. It loads the bootloader, and offers download mode. |
| **MIDI mode** | m-bootloader's mode that takes a firmware package from a browser installer over USB MIDI, with no firmware running. |
| **NOINIT** | A RAM area not cleared at start-up, so it survives a reset (crash records, boot counters). |
| **Owner tag** | A firmware's own mark on its stored data (fm1-to-smk37's ports keep it at `0xAF000` on the SMK-37), so data without it is treated as another firmware's. |
| **P33** | The always-on power domain (power, reset, watchdog, analog settings), reached through a serial bridge. |
| **pi32v2** | JieLi's CPU architecture. Compiler target `-mcpu=r3`, FPU `-mfprev1`. |
| **PLL1** | The PLL whose 540 MHz × 2/3 gives the stock 360 MHz system clock. |
| **PRCT** | The region-table entry for the protected app area, starting at flash 0 (`0x9D000` long on the SMK-37). |
| **RAM app / RAM stage** | A program loaded into RAM and run there without writing the flash (m-bootloader SPEC §11.7–11.8): M-Unbricker, m-apps, and m-bootloader's helper started through a firmware's own update route. |
| **Skill** | A folder of instructions (`SKILL.md`) that an AI coding assistant loads for a task. See [AI Skills](#wiki-ai-skills). |
| **SFC** | The serial flash controller that maps flash into the XIP window and decrypts it. |
| **Sliced erase** | A flash sector erase split into windows of about 1 ms: the erase is suspended (`75h`), interrupts and XIP run for a moment, then it resumes (`7Ah`), so audio keeps playing. felucca-bsp `FL_ERASE_SLICED`, off by default. |
| **Soft key** | SysEx `F0 22 24 35 7D F7`: asks a running firmware to enter download mode. |
| **SPL / bootloader / `uboot.boot`** | The second stage after the mask ROM. It sets clocks and starts the app or the update loader. |
| **SYSVDD / VDC14** | The core-and-SRAM supply and the rail it is regulated from. See [Clocks and Power](#wiki-clocks-and-power). |
| **TransitFM1** | A silent stopover firmware for moving between two custom firmwares. |
| **`trimdat`** | The marker at the end of the SMK-37's calibration record (flash `0xC1224`); a quick check that the calibration is there. |
| **UC25HQ80** | The flash chip in many newer FM-1s (JEDEC ID `0xB36014`), beside the Puya P25Q80 (`0x856014`). Firmware that checks the ID must accept both. |
| **UFW** | JieLi's update container inside a `.fwsc`. |
| **UPDATA_PARM** | The 112-byte update record (RAM `0x01C7FD88` and flash) that makes the bootloader start the staged loader. |
| **USB_KEY** | A 16-bit signal on USB D+/D− at power-on that forces the mask ROM into download mode. |
| **USR / USRTRIM / USRFLASH** | User data regions in flash. On the SMK-37, USRTRIM (`0xC1000`) holds the factory calibration and USRFLASH (`0xC2000`) the presets, with the unit's wheel values; stock firmware has been seen to erase the calibration when USRFLASH is blank ([SMK-37](#wiki-smk-37)). |
| **VM** | JieLi's key/value config store region in flash. |
| **Workbench** | M-VAVE's web page for FM1 Open and SMK37 Open: updates, an in-browser preview, project, sample and DX7 managers, and the source + SDK download. |
| **XIP** | Execute in place: running code directly from flash through the cache. |
| **Xrun / dropout** | A block of audio not ready in time; heard as a click or a gap. |

<sub>Source page: [Glossary.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Glossary.md)</sub>

---

<a id="wiki-contributing"></a>

### Contributing

Anyone can improve this wiki. The rules exist for one reason: **a wrong fact, once written down, gets copied.**
The r/MVaveFM1 thread that started this wiki put it this way: a small hallucination or oversight leads to a
workaround that didn't need to be there, and "once it's there in code, comments, markdown, etc. it becomes almost
impossible for future agents to question it".

#### The rules

1. **Every technical fact has a source and a tag** ([HW], [SDK], [RE], [CODE], [?]; see [Home](#wiki-home)).
   - [HW]: say who measured it, on what (FM-1 or SMK-37, which bootloader, which firmware), and when.
   - [CODE]: link the file and, ideally, the commit.
   - [SDK]: give the SDK path.
   - Can't source it? Tag it [?] and add it to [Open Questions](#wiki-open-questions).
2. **Don't upgrade a tag without evidence.** "Everyone's code does it" is [CODE], not [HW].
3. **Disagreements stay visible.** If your source contradicts the page, add yours beside it and open an entry in
   [Open Questions](#wiki-open-questions). Don't delete the other.
4. **Write the date** on measurements and on anything about a project's status. Projects move fast.
5. **Plain English, short sentences.** Many readers use translation tools. Define terms in [Glossary](#wiki-glossary).
6. **No secrets, no binaries.** Don't paste M-VAVE's or JieLi's binaries or large parts of their code. Short
   register facts, addresses and protocol descriptions are fine.
7. **Credit people and projects.** Link the repository, issue or post.
8. **Unofficial and neutral.** No logos. Don't speak for M-VAVE or JieLi.

#### Using AI assistants

AI tools write a lot of FM-1 code. They are welcome here too, with these extra rules:

- **An AI's claim is [?] until someone checks it** on hardware, in the SDK, or in working code.
- Say in your edit summary that an AI helped, and which parts you checked yourself.
- Don't let an assistant "fill in" a table. Missing data stays missing.
- When you point an assistant at this wiki, point it at the tags too: [?] facts are not facts.

#### Code excerpts

- Keep excerpts short: the lines that show the point.
- Say where each excerpt comes from and its licence, in a comment or the line above it.
- Your own new snippets are under the wiki's licence ([License](#wiki-license)); mark them "a sketch".

#### Page layout

Each technical page ends with a **Sources** section. Use `[Page Name](Page-Name.md)` for links inside the wiki. Use tables
for registers and pins: address, value, meaning, tag.

#### How to edit

The pages are Markdown files in `docs/`. Fork the repository, edit, and open a pull request: each change is
reviewed before it's merged, so a second pair of eyes checks every new fact. Small fixes can be edited in the
browser (the pencil icon makes the fork and the pull request for you). New pages or big changes: open an issue
first, so others can comment.

<sub>Source page: [Contributing.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/Contributing.md)</sub>

---

<a id="wiki-license"></a>

### License

#### The wiki's text

The text of this wiki is under the **Creative Commons Attribution-ShareAlike 4.0 International** licence
([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)). You may copy and adapt it, including
commercially, if you credit the wiki and share your changes under the same licence.

Snippets written for the wiki (marked "a sketch") are also offered under
[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), so you can paste them into firmware under any
licence.

#### Code excerpts from projects

Excerpts from other projects **keep their own licence**, given next to each excerpt:

| From | Licence |
| --- | --- |
| Felucca and its forks (HAL headers, tools, storage, USB) | GPL-3.0-only (© Leo Kuroshita, Hügelton Instruments, and contributors) |
| felucca-bsp, fm1-base | MPL-2.0 |
| m-bootloader, M-Flasher, FM-1 Transporter, jl-uboot-tool | MIT |
| JieLi AC79 SDK | Apache-2.0 |

Short excerpts are quoted to explain how the hardware works. If you copy one into your firmware, its licence
applies to that code, not the wiki's.

#### Facts

Register addresses, pin assignments, protocol fields and measurements are facts. This wiki records where each
came from so you can check it, and credits the people who found it.

#### Names

"M-VAVE", "FM-1" and "SMK-37" are names of their owners, and "JieLi" of its owner. This wiki is not affiliated
with, endorsed by or supported by either. Project names belong to their authors.

#### No warranty

Everything here is provided as is. Installing firmware, writing flash and changing clocks or voltages can damage
data or hardware. You do it at your own risk.

<sub>Source page: [License.md](https://github.com/sbegueria/fm1-dev-wiki/blob/9e2d460/docs/License.md)</sub>
