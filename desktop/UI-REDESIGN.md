# NightClaw PC — interface rebuilt for play

Branch: `codex/nightclaw-pc-interface`. Base: `93f73ae7e87128e2c6051378b21e63d8cc415a69`.

## Scope and visual direction

This is a replacement of the desktop presentation, using the existing WinForms/.NET Framework 4.8 application and its current engine. No firmware, DSP, engine APIs, native implementation, voice numbering or project format changes are part of this patch. No features were removed and no instruments were added.

The near-black, warm plum, bone, crimson, violet and sulfur palette comes from the FM-1. Crimson marks active selection or holds. Sequence controls use violet, drums/calls sulfur and other parts bone. The controls no longer cycle through unrelated row colors. A quiet desert-at-night mark accompanies the title; there is no decorative animation.

Clayborn is embedded for all application text under its existing OFL, with its license included in the build. Labels, values, navigation, buttons, lists, status text and owner-drawn tooltips use the same FM-1 face, at a minimum of 12 pt. Font load failures fall back to Segoe UI. Buttons, cards, navigation, selectors, toggle switches, steps and faders use rounded custom drawing. The app remains a normal resizable Windows window, with standard native file/confirmation dialogs and keyboard behavior.

## What moved and why

| Earlier location / name | New location / name | Purpose |
|---|---|---|
| Master on Scene & effects | Beside Play and Silence, always visible | Immediate volume access |
| Composer | Conductor | Makes the page's job explicit |
| Lead bank on Scene & effects | Conductor, with Focus, Closing space and Development | Keeps musical decisions together |
| Original generator | Return to classic | Describes the reset action; same engine calls |
| Scene & effects | Scene & space | Splits scene/motion from room/output controls |
| One long Perform flow | Three cards: macros/actions, holds/mutes/solos, effects/moves | Distinguishes clicks, toggles and holds |
| All pattern lanes stacked | Lane selector and sixteen visible numbered steps | Makes every lane usable without scrolling the page |
| Sixteen mixed pads | Lead and creature pad groups | Separates held notes from one-shot calls |
| Heard macro value | Now value | Plain language for the effective setting |

All six tab indexes are retained for existing tests. The tree still contains every engine group and all 141 parameters. Individual pattern-lane tree leaves still work. The full group adds a lane selector; changing a lane preserves the other lanes' steps.

## Interaction and safety

- Faders support pointer dragging, capture release, focused wheel changes, arrow keys, Home and End; accessible slider values are exposed.
- Lead pads and held effects show a small hold marker; click actions and toggles have distinct appearances. The selected instrument has a filled card and a crimson edge, rather than text color alone.
- Mouse-up, lost capture, lost focus and app deactivation release held input. Solos and Lead pads also support keyboard holds.
- Background MIDI, held-note ownership and refresh/dirty guards are retained. Performance macros remain temporary. Reset scene still asks first.
- Plain-language tooltips cover transport, pads, sound shaping, conductor, scene, performance, MIDI and dynamic tools. Unavailable drum envelope controls are disabled with muted labels.
- Only the tools tree and MIDI map list scroll. The MIDI list has a custom dark scroll rail and retains keyboard/table navigation.
- Painting remains buffered and bounded: the conductor repaints on a visible bar change, not every audio update. Native synthesis never runs inside a paint handler.

## Validation

Builds use the stock .NET Framework C# compiler, System.Drawing and System.Windows.Forms only. Added sources are Theme.cs, Help.cs and UiTests.cs; build.ps1 and the Windows workflow include all three and the embedded font.

`NightClaw.exe --ui-test OUT` checks all six pages at 1008×729 client pixels (a 1024×768 outer window), 1280×820 and 1600×1000, then checks all tools groups, disabled drum envelopes, part/parameter synchronization, dirty guards, temporary macros, effect release and tooltip coverage. It also exercises simulated 150% and 200% layout scaling. Simulation is not a claim of testing every physical Windows DPI/monitor combination.

`NightClaw.exe --smoke OUT/instrument.png 1008 729` captures every page. The native engine self-tests, MIDI regression checks, existing live-form test_ui.ps1 and two-hour offline render remain in CI. Screenshots ship in interface-preview alongside the app.

The local pixel-layout probe used an older local DLL with temporary bank/expression stubs because the current generated model header exceeds the connector's file limit and artifact download could not reach this machine. That probe executable and its stubs are NOT part of the branch, build, package or functional validation. Current-engine behavior is checked in CI from the pinned current source. Do not distribute LayoutProbe.exe.

No merge, deployment, installation, controller purchase, sound approval or new live hardware validation is implied by this UI work.


## Typography follow-up — 15 November 2026

Dylan approved this interface direction and asked for unified FM-1 typography with readable words. Clayborn now covers the entire application (Segoe UI is only a font-load fallback; native OS dialog/window chrome stays system-managed). The minimum is 12 pt, including secondary text and map rows. Labels and value columns are wider, pads use two rows of four, and the sixteen held effects plus eight moves use three small banks, FX 1 / FX 2 / Moves, to keep every name readable without reducing the type size. Existing sounds, mappings, actions and main page indexes remain unchanged. The automated UI checks verify the embedded face, minimum font size and access to all three performance banks.
