/* SPDX-License-Identifier: GPL-3.0-only
 * PALEOTONE tiled screens: the browser build (web/emu/paleo_web.c) plus what the tile page needs to draw the pages
 * that are not on the screen.
 *
 * Two instances of this module run in the page:
 *   - the device, in the AudioWorklet: sound, sequencer and UI exactly as web/emu runs them; its live screen is the
 *     focused tile. Every few frames it hands over a copy of its state (web_state_base .. web_state_end).
 *   - the mirror, on the page's main thread: it never makes sound or reads input. It takes the copy into its own
 *     memory (the same build, so the same layout) and draws one page family at a time with web_tile_draw.
 * The mirror's drawing changes its own copy (timers, caches): that does not matter, the next copy replaces it.
 * The device is never written to by the mirror. */
#include "../emu/paleo_web.c"

extern unsigned char __data_end[];
extern unsigned char __global_base[];

/* the device's state: everything the linker placed (constant tables, then the variables), not the stack or heap */
EXPORT uint32_t web_state_base(void) { return (uint32_t)(uintptr_t)__global_base; }
EXPORT uint32_t web_state_end(void) { return (uint32_t)(uintptr_t)__data_end; }

EXPORT uint32_t web_fam_count(void) { return FAM_COUNT; }
EXPORT uint32_t web_cur_home(void) { return ui.home; }
/* the family of the page on the screen; the HOME screen counts as TRACKS, the page HOME opens in this build */
EXPORT uint32_t web_cur_fam(void) { return ui.home ? FAM_TRK : PAGES[ui.page].fam; }
/* anything drawn over the page right now (menu, held layer, confirm, record screen, ...): the live screen is not the
 * page of its family then */
EXPORT uint32_t web_overlay(void)
{
    return ui.menu || ui.layer != LY_PLAY || ui.hold_kind || rec_wait || ft_on || vis_shown();
}

/* Mirror only: draw family fam's page (the one its button opens: its last page) into web_fb, as if nothing were held
 * or open over it. fam = FAM_HOME draws the HOME screen. Returns 0 for a family with no page for this track. */
EXPORT uint32_t web_tile_draw(uint32_t fam)
{
    uint32_t p;
    if (fam >= FAM_COUNT)
        return 0;
    ui.menu = 0;
    ui.confirm = 0;
    ui.layer = LY_PLAY;
    ui.hold_kind = 0;
    ui.msg_t = 0;
    rec_wait = 0;
    ft_on = 0;
    vis_on = 0;
    layer_shown = rec_shown = vis_shown_last = 0;
    if (fam == FAM_HOME) {
        ui.home = 1;
    } else {
        p = ui.fam_last[fam];
        if (!(p && PAGES[p].fam == fam && page_shown(&PAGES[p])))
            p = page_first(fam);
        if (p >= NPAGES || PAGES[p].fam != fam || !page_shown(&PAGES[p]))
            return 0;
        ui.home = 0;
        ui.page = (uint8_t)p;
    }
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
    ui_draw();
    return 1;
}
EXPORT uint32_t web_cur_page(void) { return ui.page; }

/* Device only: a tile touched. Its family's page opens, the way its button opens it but without what the button
 * also does on some pages (EDIT on NOTES deletes the note, SAVE on TRACKS opens the song): a touch only moves the
 * screen. The live tile touched again: its next page, as its button tapped again. A menu open: it closes first. A
 * button held, a hold to confirm or the record screen: nothing (0), the hands are busy there. */
EXPORT uint32_t web_open_family(uint32_t fam)
{
    if (fam >= FAM_COUNT || fam == FAM_HOME)
        return 0;
    if (ui.layer != LY_PLAY || ui.hold_kind || rec_wait || ft_on)
        return 0;
    if (ui.menu)
        menu_close();
    ui.confirm = 0;
    open_family(fam);
    ui.force = 1;
    return 1;
}
