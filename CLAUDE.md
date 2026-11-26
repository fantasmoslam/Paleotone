# Notes for coding agents

PALEOTONE is FM-1 firmware: SLOOP 2.8.4 (Felucca lineage, GPL-3.0-only) with its own copy of the hardware layer in
`firmware/hal/`. Build and test: see `BUILDING.md`.

Before touching the hardware layer, the boot path, flash storage, the update loader or the installers, read
[`FM1-DEV-REFERENCE.md`](FM1-DEV-REFERENCE.md). Its part 1 lists where this tree differs from the community's current
advice; part 2 is a quick reference; part 3 is the whole FM-1 Firmware Developers' Wiki. It is large: search it
rather than loading it whole.

Rules that are never worth breaking:

- Never write the flash boot area `[0x0, 0x4000)`, and never store data in the update staging area at `0xE0000`.
- Accept both FM-1 flash IDs, `0x856014` and `0xB36014` (and `0xEB6014` on the SMK-37).
- Code that runs while the flash is busy lives in RAM, calls nothing, and runs with interrupts off.
- Keep the firmware installable: answer the update handshake, the upgrade message and the soft key
  `F0 22 24 35 7D F7`.
- On the SMK-37, never write `0xC0000`–`0xC1FFF` (Bluetooth and factory calibration).
- A fact tagged **[?]** in the reference is not a fact. Don't upgrade it in code comments.
