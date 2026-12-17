/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of firmware/src/diag.c (fm1-diag): simulated GPIO ports and bus flags.
 *   cc -Wall -Ifirmware/hal -o /tmp/diag_test tests/diag_test.c && /tmp/diag_test
 * Checks: the pull test classifies float / high / low / odd pins, touches no known pin and no output, puts every
 * register back bit for bit, leaves interrupts on; the safe read flags what the bus refuses and restores the traps;
 * the report is one JSON line. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

/* ---- the console (console.c's helpers, into a buffer) ---- */
static char out[1 << 16];
static size_t outn;
static void con_putc(char c) { if (outn + 1 < sizeof out) out[outn++] = c, out[outn] = 0; }
static void con_puts(const char *s) { while (*s) con_putc(*s++); }
static void con_hex(uint32_t v, uint32_t d) { while (d--) con_putc("0123456789ABCDEF"[(v >> (d * 4u)) & 15u]); }
static void con_dec(int32_t v) { char b[16]; snprintf(b, sizeof b, "%d", v); con_puts(b); }
static void con_kv(const char *k, int32_t v) { con_puts(k); con_putc(' '); con_dec(v); con_puts("\r\n"); }
static void con_kx(const char *k, uint32_t v) { con_puts(k); con_puts(" 0x"); con_hex(v, 8); con_puts("\r\n"); }
static int con_word(const char **p, const char *w)
{
    const char *s = *p;
    while (*s == ' ') s++;
    while (*w && *s == *w) s++, w++;
    if (*w || (*s && *s != ' ')) return 0;
    *p = s;
    return 1;
}

static volatile uint32_t co_w, co_r, fm1_ms;
static struct { int dtr; } cdc = {1};
static struct { int stalled; } con;

/* ---- the chip ---- */
#define UI_SMALL
#define BOARD_SMK37 0
#define FELUCCA_VERSION "TEST"
enum { FM1_PA = 0, FM1_PB = 1, FM1_PC = 2, FM1_PH = 7 };
enum { FM1_OUT = 0x00, FM1_IN = 0x04, FM1_DIR = 0x08, FM1_DIE = 0x0C, FM1_PU = 0x10, FM1_PD = 0x14 };
static uint32_t gpio[8][6];
#define FM1_PR(p, r) (gpio[p][(r) / 4u])
#define FM1_PORT(p) (0x50000u + (p) * 0x40u)
enum { EXT_NONE = 0, EXT_FLOAT, EXT_HIGH, EXT_LOW, EXT_ODD };
static uint8_t ext[8][16];                     /* what is wired to each input pin */
static void sim_inputs(void)                   /* IN follows the pulls and the outside world */
{
    uint32_t p, b;
    for (p = 0; p < 8u; p++)
        for (b = 0; b < 16u; b++) {
            uint32_t m = 1u << b, v;
            switch (ext[p][b]) {
            case EXT_HIGH: v = 1; break;
            case EXT_LOW: v = 0; break;
            case EXT_ODD: v = !(gpio[p][FM1_PU / 4] & m); break;
            default: v = (gpio[p][FM1_PU / 4] & m) ? 1 : (gpio[p][FM1_PD / 4] & m) ? 0 : (uint32_t)(rand() & 1);
            }
            if (!(gpio[p][FM1_DIE / 4] & m))
                v = 0;                         /* digital input off: reads 0 */
            gpio[p][FM1_IN / 4] = (gpio[p][FM1_IN / 4] & ~m) | (v ? m : 0);
        }
}
static void fm1_delay_us(uint32_t us) { (void)us; sim_inputs(); }
static void fm1_wdt_feed(void) {}
static int irq_on = 1, irq_depth_bad;
static uint32_t irq_save(void) { if (!irq_on) irq_depth_bad = 1; irq_on = 0; return 0; }
static void irq_restore(uint32_t f) { (void)f; irq_on = 1; }

static uint32_t FM1_DBG_WR_EN, FM1_DBG_EN = 0x003F0030u, FM1_DBG_MSG, dbg_clr;
#define FM1_DBG_MSG_CLR dbg_clr
#define FM1__DBG_BUS 0x003F0030u
static void fm1__dbg_unlock(void) { if (!(FM1_DBG_WR_EN & 1u)) FM1_DBG_WR_EN = 1; }
static void fm1__dbg_lock(void) { if (FM1_DBG_WR_EN & 1u) FM1_DBG_WR_EN = 0; }
static int trap_taken;
static jmp_buf wdt_reset;
static uint32_t stall_at = 0xFFFFFFFFu;   /* an address whose read never returns: the watchdog resets */
static uint32_t sim_read(uint32_t a)           /* the bus: SRAM, XIP and 2 MiB at 0x04000000 answer */
{
    int ok;
    if (a == stall_at) {
        irq_on = 1;                            /* a reset: the CPU starts over */
        longjmp(wdt_reset, 1);
    }
    FM1_DBG_MSG &= ~dbg_clr;                   /* a write to DBG_MSG_CLR clears those bits */
    dbg_clr = 0;
    ok = (a >= 0x01C00000u && a < 0x01C80000u) || (a >= 0x02000000u && a < 0x02100000u) ||
             (a >= 0x04000000u && a < 0x04200000u);
    if (!ok) {
        if (FM1_DBG_EN & 0x30u)
            trap_taken = 1;                    /* a real chip would take the exception here */
        FM1_DBG_MSG |= 0x10u;
        return 0xDEADBEEFu;
    }
    return a ^ 0x5A5A5A5Au;
}
#define FM1_DIAG_READ32(a) sim_read(a)
#define FM1_DIAG_SYNC() ((void)0)
static void fm1_irq_off(void) { if (!irq_on) irq_depth_bad = 1; irq_on = 0; }
static void fm1_irq_on(void) { irq_on = 1; }
static struct { uint8_t p3_rst; uint32_t rst_src; } fm1_boot = {1, 0};
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
#define FL_FAR(fn) (fn)

#include "../firmware/src/diag.c"

static int fails;
static void check(const char *what, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }
static int has(const char *s) { return strstr(out, s) != 0; }

int main(void)
{
    uint32_t saved[8][6];
    /* PA: 0..10 known (rows with pull-ups, outputs); PA11 float, PA12 high, PA13 low, PA14 odd, PA15 output high */
    gpio[FM1_PA][FM1_DIR / 4] = 0xFFFFu & ~((1u << 1) | (1u << 3) | (1u << 4) | (1u << 15));
    gpio[FM1_PA][FM1_DIE / 4] = 0xFFFFu;
    gpio[FM1_PA][FM1_PU / 4] = (1u << 0) | (0xFu << 5);
    gpio[FM1_PA][FM1_OUT / 4] = 1u << 15;
    ext[FM1_PA][11] = EXT_FLOAT; ext[FM1_PA][12] = EXT_HIGH; ext[FM1_PA][13] = EXT_LOW; ext[FM1_PA][14] = EXT_ODD;
    /* PB: PB1 known (analog), PB2 analog unknown, PB3 float with a pull-down already on */
    gpio[FM1_PB][FM1_DIR / 4] = 0xFFFFu;
    gpio[FM1_PB][FM1_DIE / 4] = 0xFFFFu & ~((1u << 1) | (1u << 2) | (1u << 6));
    gpio[FM1_PB][FM1_PD / 4] = 1u << 3;
    ext[FM1_PB][2] = EXT_HIGH; ext[FM1_PB][3] = EXT_FLOAT;
    gpio[FM1_PC][FM1_DIR / 4] = 0xFFFFu; gpio[FM1_PC][FM1_DIE / 4] = 0xFFFFu;
    gpio[FM1_PH][FM1_DIR / 4] = 0xFFFFu; gpio[FM1_PH][FM1_DIE / 4] = 0xFFFFu;
    sim_inputs();
    memcpy(saved, gpio, sizeof saved);

    diag_exec("pins dry");
    check("dry run writes nothing", memcmp(saved, gpio, sizeof saved) == 0 && has("PA11 would be tested"));
    outn = 0;
    diag_exec("pins");
    check("PA11 float", has("PA11 float"));
    check("PA12 high", has("PA12 high"));
    check("PA13 low", has("PA13 low"));
    check("PA14 odd", has("PA14 odd"));
    check("PA15 output reported, not tested", has("PA15 output-high"));
    check("PB2 analog skipped without 'all'", has("PB2 analog"));
    check("PB3 float (its own pull-down kept)", has("PB3 float"));
    check("known pins never listed", !has("PA0 ") && !has("PB1 ") && !has("PC7 ") && !has("PH8 "));
    {   /* every register but IN exactly as before */
        int same = 1;
        uint32_t p, r;
        for (p = 0; p < 8u; p++)
            for (r = 0; r < 6u; r++)
                if (r != FM1_IN / 4 && gpio[p][r] != saved[p][r])
                    same = 0, printf("  port %u reg %u: %08X -> %08X\n", p, r * 4, saved[p][r], gpio[p][r]);
        check("all port registers restored", same);
    }
    check("interrupts back on, never nested", irq_on && !irq_depth_bad);
    outn = 0;
    diag_exec("pins all");
    check("'all' tests analog pins (PB2 high) and puts DIE back", has("PB2 high") &&
          gpio[FM1_PB][FM1_DIE / 4] == saved[FM1_PB][FM1_DIE / 4]);

    outn = 0;
    diag_exec("bus");
    check("controls recognised", has("controls ok"));
    check("SDRAM base answers", has("04000000  answers"));
    check("+2 MiB flagged", has("04200000  FLAGGED"));
    check("no trap taken: the traps were off for each read", !trap_taken);
    check("traps restored", FM1_DBG_EN == 0x003F0030u && !(FM1_DBG_WR_EN & 1u));
    check("each read announced before it happens", has("04000000  reading..."));

    /* the NULL page stalls the bus: the unit resets in the middle of diag bus */
    stall_at = 0x00000000u;
    outn = 0;
    if (!setjmp(wdt_reset)) {
        diag_exec("bus");
        check("the stall reset the unit", 0);
    }
    check("the lines before the stall reached the computer", has("02100000  FLAGGED") && has("00000000  reading..."));
    memset(diag_bus_r, 0, sizeof diag_bus_r);   /* RAM after a reset; .noinit.big (diag_hang) is kept */
    diag_bus_done = 0;
    outn = 0;
    diag_exec("bus");
    check("after the reset: the NULL page reported as HANGS, skipped", has("00000000  HANGS") && !has("00000000  reading"));
    check("after the reset: the others read again, and the run finishes", has("04000000  answers") && has("done"));
    outn = 0;
    diag_exec("report");
    check("report says hangs", has("\"00000000\":\"hangs\""));
    stall_at = 0xFFFFFFFFu;
    outn = 0;
    diag_exec("bus reset");
    check("'bus reset' tries it again", has("forgot") && has("00000000  FLAGGED"));
    diag_hang.magic = 0x12345678u;                /* power-on garbage */
    diag_hang.hung = 0xFFu;
    outn = 0;
    diag_exec("bus");
    check("garbage after a power-off is ignored", !has("HANGS") && has("done"));

    outn = 0;
    diag_exec("id");
    check("id: old flash chip", has("jedec 0x00856014") && has("old chip") && has("flash_mib_log2 0"));
    outn = 0;
    diag_exec("report");
    check("report is one JSON line", out[0] == '{' && has("\"jedec\":\"856014\"") && has("\"PA11\":\"float\"") &&
          has("\"04200000\":\"flag:") && strchr(out, '\n') == out + outn - 1);
    printf("%s\n", out);
    outn = 0;
    diag_exec("nonsense");
    check("help on unknown", has("diag id | pins"));
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
