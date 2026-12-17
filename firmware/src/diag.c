/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1-diag: hardware discovery on the serial console (FELUCCA_DIAG=1, needs FELUCCA_CDC=1).
 * See DIAG.md. Included by console.c; console.c sends "diag ..." here. The register access is hal/fm1_diag.h.
 *
 *   diag                  help
 *   diag id               flash JEDEC id, reset sources
 *   diag pins [dry|all]   pin pull test on the GPIO pins no driver claims
 *   diag bus [scan]       which addresses answer: SDRAM candidates (stage 1, read-only)
 *   diag report           every result above as one JSON line, for sharing
 *
 * Safety rules (DIAG.md):
 *  - nothing here writes the flash, and no pin is ever driven: the pin test only switches the chip's own weak
 *    pull-up / pull-down, one pin at a time, for ~0.1 ms, with interrupts off, and puts every register back;
 *  - port D (PD0..PD6: the flash inside the package) is never written, PB1 (the battery divider: held low 8 s it
 *    resets the chip) and every pin a driver uses is never touched;
 *  - exploratory reads go through fm1_diag_peek(): the bus-invalid traps off for one read, so an address that
 *    nothing answers sets a flag instead of crashing. Peripheral (SFR) space is never scanned. */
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

/* Stage 1 of the SDRAM search: read only. The controls say whether the method works on this unit: the SRAM and
 * the XIP window must answer, the NULL page must be flagged. If the NULL page is not flagged, a clean read
 * elsewhere proves nothing. */
typedef struct {
    uint32_t addr;
    const char *what;
} diag_addr_t;
static const diag_addr_t DIAG_BUS[] = {
    {FM1_DIAG_SRAM, "control: SRAM (must answer)"},
    {FM1_DIAG_XIP, "control: XIP (must answer)"},
    {0x00000000u, "control: NULL page (must be flagged)"},
    {0x02100000u, "XIP past 1 MiB (flag, or a mirror of 02000000?)"},
    {0x04000000u, "SDRAM candidate base (AC79 SDK links .data here)"},
    {0x04200000u, "SDRAM candidate +2 MiB (AC7911BA would end before here)"},
    {0x047FFFFCu, "SDRAM candidate last word of 8 MiB (AC7911BB)"},
    {0x04800000u, "SDRAM candidate +8 MiB (past either part)"},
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

UI_SMALL static void diag_read(uint32_t a, diag_peek_t *r)
{
    r->addr = a & ~3u;
    r->dbg = fm1_diag_peek(a, &r->val);
    fm1_wdt_feed();
}

UI_SMALL static void diag_bus(int scan, int quiet)
{
    uint32_t i, a;
    diag_peek_t r;
    for (i = 0; i < DIAG_NBUS; i++) {
        diag_read(DIAG_BUS[i].addr, &diag_bus_r[i]);
        if (!quiet)
            diag_bus_line(&diag_bus_r[i], DIAG_BUS[i].what);
    }
    diag_bus_done = 1;
    if (!quiet) {
        int ok = !diag_bus_r[0].dbg && !diag_bus_r[1].dbg && diag_bus_r[2].dbg;
        con_puts(ok ? "controls ok: a clean read means something answered\r\n"
                    : "controls NOT as expected: the flag method can't be trusted on this unit\r\n");
    }
    if (!scan)
        return;
    /* the memory windows between the XIP window and the SFRs, 1 MiB steps (0x1E000000 and up is never read) */
    for (a = 0x03000000u; a < 0x08000000u; a += 0x00100000u) {
        diag_read(a, &r);
        if (!r.dbg)
            diag_bus_line(&r, 0);
    }
    con_puts("scan 03000000-07F00000 done (only the addresses that answered are listed)\r\n");
}

/* --------------------------------------------------------------------- report --- */

UI_SMALL static void diag_report(void)
{
    uint32_t i, b, first = 1;
    if (!diag_jedec)
        diag_id(1);
    if (!diag_bus_done)
        diag_bus(0, 1);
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
    for (i = 0; i < DIAG_NBUS; i++) {
        if (i)
            con_putc(',');
        con_putc('"');
        con_hex(diag_bus_r[i].addr, 8);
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
        diag_bus(con_word(&p, "scan"), 0);
    else if (con_word(&p, "report"))
        diag_report();
    else
        con_puts("diag id | pins [dry|all] | bus [scan] | report   (read DIAG.md first)\r\n");
}
