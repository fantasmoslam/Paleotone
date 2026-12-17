# fm1-diag: hardware discovery for the FM-1

Console commands that ask the FM-1's hardware about itself: which flash chip it has, which pins nothing uses, and
whether anything answers where the AC7911B's built-in SDRAM should be. It is a build option of this firmware, not
a separate firmware: the synth, the web editor and the normal update path all stay as they are, so you can install
any other firmware afterwards the usual way.

Status: **untested on hardware**. It builds, and `tests/diag_test.c` checks its logic on simulated registers, but
nobody has run it on an FM-1 yet. Read *Safety* before the first run.

## Build and install

```
FELUCCA_CDC=1 FELUCCA_CDC_ON=1 FELUCCA_DIAG=1 ./build.sh
```

- `FELUCCA_CDC=1` builds the USB serial console back in (it is out of the normal FM-1 build to save flash).
- `FELUCCA_CDC_ON=1` turns the console on at every boot, without the menu.
- `FELUCCA_DIAG=1` adds the `diag` commands. It refuses to build without `FELUCCA_CDC=1`.

The console costs 6-8 KB of flash. If the build says the flash is full, it first retries with the boot logo as
text; if it is still full, turn something else off for this build (for example `FELUCCA_SLICE=0`).

Install `build/felucca.fwsc` with the usual installer. Then open the console:
`screen /dev/tty.usbmodem* 115200` (macOS), `screen /dev/ttyACM0 115200` (Linux), or PuTTY on the COM port (Windows).

## Commands

| Command | What it does | Writes anything? |
|---|---|---|
| `diag id` | Flash JEDEC id (old or new chip, its size), why the unit last reset | Nothing. (The flash is paused for a moment, interrupts off, as at every boot.) |
| `diag pins dry` | Lists the pins `diag pins` would test, without testing | Nothing |
| `diag pins` | Pull test on every GPIO pin that no driver uses (below) | Pull resistors only, for ~0.1 ms per pin, all put back |
| `diag pins all` | Same, and also the pins configured as analog | As above, plus the pin's digital-input bit, put back |
| `diag bus` | Stage 1 of the SDRAM search: reads 8 addresses (below), one at a time | Nothing (an address that stalls the bus resets the unit: see below) |
| `diag bus reset` | Forgets which addresses reset the unit, and tries them all again | Nothing |
| `diag report` | Everything above as one JSON line, to save and share | Nothing |

Run them in this order the first time: `diag id`, `diag bus` (again after each reset, until it says `done`),
`diag pins dry`, `diag pins`, `diag report`.

### Reading `diag pins`

For each pin, the chip's internal pull-up is switched on and the pin read, then the pull-down, then neither, and
every register is put back exactly. One pin at a time, with interrupts off.

| Result | Meaning |
|---|---|
| `float` | Followed both pulls: not connected, or wired to something that is not driving it. **The interesting ones.** |
| `high` / `low` | Stayed put: something on the board holds it (a resistor, a chip's output, a supply) |
| `odd` | Read against the pull. Unusual: worth checking by hand |
| `output-high` / `output-low` | The firmware has it as an output: only its level is read, it is never touched |
| `analog` | Configured as an analog input: skipped unless you run `diag pins all` |

The pins the firmware uses are never touched and not listed: PA0-PA10 (key matrix, 74HC595, backlight, LEDs),
PB1 (battery), PB6 (MASTER pot), PB7, PC0-PC2 and PC6 (codec control), PC7-PC10 (LCD), PH6, PH8 (MIDI IN), PH9.
Port D (PD0-PD6) is the flash inside the chip's package and is never written. Ports E, F and G are only read: the
command prints their registers, or `none` where nothing answers.

The QFN-48 package has 28 GPIO pins, but the registers have 16 bits per port, so some of the listed pins do not
exist on this package. Those will mostly read `float` or `low`. Compare the list with the pinout in
`aroum/fm1-custom-fw`'s REVERSE_ENGINEERING.md, then check any surprises with a multimeter on an opened unit.

### Reading `diag bus`

Each address is read once with the chip's bus-error traps switched off. There are three possible answers:

| Answer | Meaning |
|---|---|
| `answers val=...` | Something is there and returned a value |
| `FLAGGED` | The bus refused the read and said so (DBG_MSG bits 4-5, 16-21) |
| `HANGS` | The read never came back: the bus stalled, the watchdog reset the unit |

**On the first FM-1 that ran it, an unmapped read stalled the bus** instead of raising the flag, and the watchdog
reset the unit (`diag id` then shows `p3_rst 0x00000004`, bit 2: watchdog). So `diag bus` writes down which address
it is about to read in memory that survives a reset (`.noinit.big`, the end of the NOINIT region), and announces it
(`reading...`) before each read. After a reset, run `diag bus` again: the address that hung is listed as `HANGS` and
skipped, and the run gets further. Repeat until it prints `done`. `diag bus reset` forgets the list.

| Address | Why (in the order they are read, safest first) |
|---|---|
| 01C40000 | Control: internal SRAM. Must answer |
| 02000120 | Control: the flash window. Must answer |
| 04000000 | Where JieLi's AC79 SDK links `.data`: the likely SDRAM base |
| 047FFFFC | The last word of 8 MiB: an AC7911BB (8 MB) |
| 04200000 | Past 2 MiB: an AC7911BA (2 MB) should stop before here |
| 04800000 | Past 8 MiB: past either part |
| 02100000 | Just past the 1 MiB flash: flagged, hangs, or a mirror of 02000000? |
| 00000000 | The NULL page |

**What the results can and can't tell you.** The SDRAM controller is probably off: the stock firmware never seems
to use it. So `04000000 HANGS` or `FLAGGED` most likely means "controller off", not "no SDRAM". Starting the
controller is stage 2 (below). A clean read there with the controller off would be a real surprise.

## Safety

- Nothing writes the flash. No pin is ever driven: only the chip's own weak pulls, one pin at a time, for ~0.1 ms.
- A pin the board leaves floating but that matters to some circuit (an enable line, say) could see a 50 µs pull.
  None is known on the FM-1, but it is the one way `diag pins` could do something visible: a click, a flicker, at
  worst a reset. Use `diag pins dry` first and read the list.
- A read that stalls the bus (seen on the first unit: see *Reading `diag bus`*) ends in a watchdog reset; the unit
  boots normally and nothing is lost but the console connection.
- If anything goes wrong, the chip's built-in USB recovery mode is untouched: M-Flasher or MvaveFM1Unbricker can
  put any firmware back.
- `diag pins` is disabled on the SMK-37: its drivers use other pins.

## What to send back

The output of `diag id`, `diag bus`, `diag pins` and the `diag report` line, plus: old or new FM-1 (M-VAVE logo
under the screen or not), and anything you noticed while it ran.

## Next steps

1. **SDRAM stage 2:** start the SDRAM controller (the sequence from JieLi's AC79 SDK, still to be found), first as a
   RAM program run through M-Flasher so a wrong clock setting can't leave a hanging firmware on the unit.
2. **SDRAM stage 3:** a write-and-read-back test of the whole range, and a marker every 1 MiB to tell 2 MB from 8 MB.
3. **Pin pairs:** with one pin pulled up and the rest pulled down, which pins follow: board connections between pins.
4. **Peripherals:** whether the Wi-Fi, the mic ADC channels, USB OTG host mode and the second SD controller respond,
   and which pins they can be routed to.
5. **On-device menu:** run the tests from MENU > SYSTEM without a computer, results on screen.
6. **A lean standalone build:** the HAL and the tests without the synth, for more room and a cleaner memory map.

## Files

- `firmware/src/diag.c`: the commands (included by `console.c` when `FELUCCA_DIAG=1`)
- `tests/diag_test.c`: host test on simulated GPIO registers and bus flags (`tests/run_tests.sh` runs it)

GPL-3.0-only, as the rest of this firmware.
