/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1-diag: hardware discovery on the serial console (FELUCCA_DIAG=1, needs FELUCCA_CDC=1).
 * See DIAG.md. Included by console.c; console.c sends "diag ..." here. The register access is hal/fm1_diag.h.
 *
 *   diag                  help
 *   diag id               flash JEDEC id, reset sources
 *   diag pins [dry|all]   pin pull test on the GPIO pins no driver claims
 *   diag bus [reset]      which addresses answer: SDRAM candidates (stage 1, read-only). An address that stalls the bus
 *                         ends in a watchdog reset: it is remembered across the reset (diag_hang, .noinit.big) and
 *                         skipped as HANGS next time, so each run gets further. 'reset' forgets them.
 *   diag report           every result above as one JSON line, for sharing
 *
 * Safety rules (DIAG.md):
 *  - nothing here writes the flash, and no pin is ever driven: the pin test only switches the chip's own weak
 *    pull-up / pull-down, one pin at a time, for ~0.1 ms, with interrupts off, and puts every register back;
 *  - port D (PD0..PD6: the flash inside the package) is never written, PB1 (the battery divider: held low 8 s it
 *    resets the chip) and every pin a driver uses is never touched;
 *  - exploratory reads go through fm1_diag_peek(): the bus-invalid traps off for one read, so an address the bus
 *    refuses sets a flag instead of crashing. An address that stalls the bus instead (seen on the first FM-1: the
 *    watchdog resets it) is remembered across the reset and skipped next time. SFR space is never read. */
#include "fm1_diag.h"

/* ------------------------------------------------------------------------- id --- */

static uint32_t diag_jedec;                     /* 0: not read yet */

UI_SMALL static void diag_id(int quiet)
{
    uint32_t f = irq_save();                    /* the flash is off while it answers: nothing may run from XIP */
    diag_jedec = FL_FAR(fl_jedec_ram)();
    irq_restore(f);
    if (quiet)
        return;
    con_kx("jedec", diag_jedec);
    con_puts(diag_jedec == 0x856014u ? "flash old chip (Puya P25Q80H), 1 MiB\r\n"
             : diag_jedec == 0xB36014u ? "flash new chip (UC25HQ80), 1 MiB\r\n"
                                       : "flash unknown id\r\n");
    con_kv("flash_mib_log2", (int32_t)(diag_jedec & 0xFFu) - 20);   /* density code: 0x14 = 2^20 bytes */
    con_kx("p3_rst", fm1_boot.p3_rst);          /* bit0 power-on, 1 VDDIO low, 2 WDT, 3 VCM, 4 long press, 6 soft */
    con_kx("rst_src", fm1_boot.rst_src);
}

/* ----------------------------------------------------------------------- pins --- */

/* The ports tested and the pins a driver uses there (never touched). Port D is the flash bus: not in the list.
 * Ports E, F, G are only read (fm1_diag_port_peek), never written. */
typedef struct {
    uint8_t port;
    char name;
    uint16_t known;
} diag_port_t;
static const diag_port_t DIAG_PORTS[] = {
    {FM1_PA, 'A', 0x07FFu},                                     /* PA0..10: matrix rows, 595, backlight, LEDs */
    {FM1_PB, 'B', (1u << 1) | (1u << 6) | (1u << 7)},           /* PB1 battery, PB6 MASTER pot, PB7 row */
    {FM1_PC, 'C', (1u << 0) | (1u << 1) | (1u << 2) | (1u << 6) /* codec control */
                  | (1u << 7) | (1u << 8) | (1u << 9) | (1u << 10)},   /* LCD CS, D/C, CLK, DO */
    {FM1_PH, 'H', (1u << 6) | (1u << 8) | (1u << 9)},           /* PH6, PH9 LED lines, PH8 MIDI IN */
};
#define DIAG_NPORT (sizeof DIAG_PORTS / sizeof DIAG_PORTS[0])

static const char *const PIN_STATE[] = {"untested", "known", "output-low", "output-high", "analog",
                                        "float", "high", "low", "odd"};
static uint8_t diag_pin[DIAG_NPORT][16];

UI_SMALL static void diag_pins(int dry, int all, int quiet)
{
    uint32_t i, b;
    for (i = 0; i < DIAG_NPORT; i++)
        for (b = 0; b < 16u; b++) {
            uint8_t s;
            if (DIAG_PORTS[i].known & (1u << b))
                s = FM1_DIAG_PIN_KNOWN;
            else if (dry)
                s = FM1_DIAG_PIN_UNTESTED;
            else
                s = fm1_diag_pin(DIAG_PORTS[i].port, b, all);
            diag_pin[i][b] = s;
            if (quiet || s == FM1_DIAG_PIN_KNOWN)
                continue;
            con_putc('P');
            con_putc(DIAG_PORTS[i].name);
            con_dec((int32_t)b);
            con_putc(' ');
            con_puts(dry ? "would be tested" : PIN_STATE[s]);
            con_puts("\r\n");
        }
    if (!quiet)
        con_puts("not touched: port D (flash), and the pins drivers use (diag pins lists only the others)\r\n");
}

/* ports E, F, G: whether they exist, and their registers as the boot left them (read only) */
UI_SMALL static void diag_ports_ro(void)
{
    static const char NAMES[] = "EFG";
    static const uint8_t REGS[] = {FM1_DIR, FM1_IN, FM1_DIE, FM1_PU, FM1_PD};
    static const char *const REGN[] = {"dir", "in", "die", "pu", "pd"};
    uint32_t i, k, v;
    for (i = 0; i < 3u; i++) {
        con_puts("P");
        con_putc(NAMES[i]);
        for (k = 0; k < sizeof REGS; k++) {
            uint32_t flag = fm1_diag_port_peek(4u + i, REGS[k], &v);
            con_putc(' ');
            con_puts(REGN[k]);
            con_putc('=');
            if (flag)
                con_puts("none");
            else
                con_hex(v & 0xFFFFu, 4);
        }
        con_puts("\r\n");
    }
}

/* ------------------------------------------------------------------------ bus --- */

/* Stage 1 of the SDRAM search: read only, one address at a time, safest first. On the first FM-1 that ran it, an
 * unmapped read stalled the bus (watchdog reset) instead of raising the bus-invalid flag, so each address has three
 * possible answers: answers (a value came back), FLAGGED (the bus refused it), HANGS (the watchdog reset the unit).
 * The SRAM and XIP controls must answer; if they don't, nothing else here means anything. */
typedef struct {
    uint32_t addr;
    const char *what;
} diag_addr_t;
static const diag_addr_t DIAG_BUS[] = {
    {FM1_DIAG_SRAM, "control: SRAM (must answer)"},
    {FM1_DIAG_XIP, "control: XIP (must answer)"},
    {0x04000000u, "SDRAM candidate base (AC79 SDK links .data here)"},
    {0x047FFFFCu, "SDRAM candidate last word of 8 MiB (AC7911BB)"},
    {0x04200000u, "SDRAM candidate +2 MiB (AC7911BA would end before here)"},
    {0x04800000u, "SDRAM candidate +8 MiB (past either part)"},
    {0x02100000u, "XIP past 1 MiB (flag, or a mirror of 02000000?)"},
    {0x00000000u, "NULL page"},
};
#define DIAG_NBUS (sizeof DIAG_BUS / sizeof DIAG_BUS[0])
typedef struct {
    uint32_t addr, val, dbg;                    /* dbg: the bus-invalid bits after the read, 0 = answered */
} diag_peek_t;
static diag_peek_t diag_bus_r[DIAG_NBUS];
static uint8_t diag_bus_done;

UI_SMALL static void diag_bus_line(const diag_peek_t *r, const char *what)
{
    con_hex(r->addr, 8);
    con_puts(r->dbg ? "  FLAGGED dbg=0x" : "  answers val=0x");
    con_hex(r->dbg ? r->dbg : r->val, 8);
    if (what) {
        con_puts("  ");
        con_puts(what);
    }
    con_puts("\r\n");
}

/* Which address the last run was reading when the unit reset, kept across a watchdog reset: .noinit.big is the
 * last thing in the NOINIT region (app.ld), so nothing else kept there moves. A power-on leaves garbage: the magic
 * and the check word reject it. */
#define DIAG_HANG_MAGIC 0x44484E47u            /* "DHNG" */
static struct {
    uint32_t magic, reading, hung, check;      /* reading: 1 + the DIAG_BUS index being read, 0 = none */
} diag_hang __attribute__((section(".noinit.big")));

static uint32_t diag_hang_sum(void) { return diag_hang.magic ^ diag_hang.reading ^ (diag_hang.hung * 0x9E3779B1u); }
static void diag_hang_save(void) { diag_hang.magic = DIAG_HANG_MAGIC; diag_hang.check = diag_hang_sum(); }
UI_SMALL static void diag_hang_load(void)      /* at the start of every diag bus: what the last run left */
{
    if (diag_hang.magic != DIAG_HANG_MAGIC || diag_hang.check != diag_hang_sum()) {
        diag_hang.reading = diag_hang.hung = 0;
        diag_hang_save();
    }
    if (diag_hang.reading && diag_hang.reading <= DIAG_NBUS) {   /* it reset while reading that one */
        diag_hang.hung |= 1u << (diag_hang.reading - 1u);
        diag_hang.reading = 0;
        diag_hang_save();
    }
}

/* let the console's ring drain to the computer before a read that may hang, so every line before it arrives */
UI_SMALL static void diag_flush(void)
{
    uint32_t t0 = fm1_ms;
    while (co_w != co_r && cdc.dtr && !con.stalled && fm1_ms - t0 < 300u)
        fm1_wdt_feed();
}

UI_SMALL static void diag_read(uint32_t a, diag_peek_t *r)
{
    r->addr = a & ~3u;
    r->dbg = fm1_diag_peek(a, &r->val);
    fm1_wdt_feed();
}

static uint8_t diag_bus_hung[DIAG_NBUS];

UI_SMALL static void diag_bus(int forget, int quiet)
{
    uint32_t i;
    diag_hang_load();
    if (forget) {
        diag_hang.hung = 0;
        diag_hang_save();
        if (!quiet)
            con_puts("forgot the addresses that hung\r\n");
    }
    if (!quiet && diag_hang.hung)
        con_puts("(addresses that reset the unit before are skipped: 'diag bus reset' tries them again)\r\n");
    for (i = 0; i < DIAG_NBUS; i++) {
        diag_bus_hung[i] = (uint8_t)((diag_hang.hung >> i) & 1u);
        if (diag_bus_hung[i]) {
            diag_bus_r[i].addr = DIAG_BUS[i].addr;
            if (!quiet) {
                con_hex(DIAG_BUS[i].addr, 8);
                con_puts("  HANGS (watchdog reset)  ");
                con_puts(DIAG_BUS[i].what);
                con_puts("\r\n");
            }
            continue;
        }
        if (!quiet) {
            con_hex(DIAG_BUS[i].addr, 8);
            con_puts("  reading...\r\n");
            diag_flush();
        }
        diag_hang.reading = i + 1u;            /* if this read never returns, the next run knows which one */
        diag_hang_save();
        diag_read(DIAG_BUS[i].addr, &diag_bus_r[i]);
        diag_hang.reading = 0;
        diag_hang_save();
        if (!quiet)
            diag_bus_line(&diag_bus_r[i], DIAG_BUS[i].what);
    }
    diag_bus_done = 1;
    if (!quiet) {
        int ok = !diag_bus_r[0].dbg && !diag_bus_hung[0] && !diag_bus_r[1].dbg && !diag_bus_hung[1];
        con_puts(ok ? "controls ok: SRAM and XIP answer\r\n"
                    : "controls NOT ok: SRAM or XIP did not answer, so nothing above can be trusted\r\n");
        con_puts("done\r\n");
    }
}

/* --------------------------------------------------------------------- report --- */

UI_SMALL static void diag_report(void)
{
    uint32_t i, b, first = 1;
    if (!diag_jedec)
        diag_id(1);
    con_puts("{\"fm1diag\":1,\"fw\":\"");
    con_puts(FELUCCA_VERSION);
    con_puts("\",\"jedec\":\"");
    con_hex(diag_jedec, 6);
    con_puts("\",\"p3_rst\":");
    con_dec(fm1_boot.p3_rst);
    con_puts(",\"pins\":{");
    for (i = 0; i < DIAG_NPORT; i++)
        for (b = 0; b < 16u; b++) {
            uint8_t s = diag_pin[i][b];
            if (s == FM1_DIAG_PIN_UNTESTED || s == FM1_DIAG_PIN_KNOWN)
                continue;
            if (!first)
                con_putc(',');
            first = 0;
            con_puts("\"P");
            con_putc(DIAG_PORTS[i].name);
            con_dec((int32_t)b);
            con_puts("\":\"");
            con_puts(PIN_STATE[s]);
            con_putc('"');
        }
    con_puts("},\"bus\":{");
    for (i = 0; i < DIAG_NBUS && diag_bus_done; i++) {
        if (i)
            con_putc(',');
        con_putc('"');
        con_hex(diag_bus_r[i].addr, 8);
        if (diag_bus_hung[i]) {
            con_puts("\":\"hangs\"");
            continue;
        }
        con_puts(diag_bus_r[i].dbg ? "\":\"flag:" : "\":\"val:");
        con_hex(diag_bus_r[i].dbg ? diag_bus_r[i].dbg : diag_bus_r[i].val, 8);
        con_putc('"');
    }
    con_puts("}}\r\n");
    if (first)
        con_puts("(no pin results: run 'diag pins' first)\r\n");
}

/* ----------------------------------------------------------------------- entry --- */

static void diag_exec(const char *p)
{
    if (con_word(&p, "id"))
        diag_id(0);
    else if (con_word(&p, "pins")) {
#if BOARD_SMK37
        con_puts("the pin table is the FM-1's: not on the SMK-37 (its drivers use other pins)\r\n");
#else
        int dry = con_word(&p, "dry"), all = !dry && con_word(&p, "all");
        diag_pins(dry, all, 0);
        if (!dry)
            diag_ports_ro();
#endif
    } else if (con_word(&p, "bus"))
        diag_bus(con_word(&p, "reset"), 0);
    else if (con_word(&p, "report"))
        diag_report();
    else
        con_puts("diag id | pins [dry|all] | bus [reset] | report   (read DIAG.md first)\r\n");
}
