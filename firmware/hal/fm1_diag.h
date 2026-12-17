/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1-diag's register access (src/diag.c, DIAG.md). Needs fm1_irq.h, fm1_guard.h, fm1_gpio.h, fm1_time.h and
 * fm1_sys.h first (felucca.c includes them all before src/).
 *
 *   fm1_diag_peek(a, &val)          one aligned word read with the bus-invalid traps off; returns DBG_MSG's
 *                                   bus-invalid bits after it (0 = something answered), traps put back as they were
 *   fm1_diag_pin(port, bit, all)    the pull test of one input pin (FM1_DIAG_PIN_*): pull-up, read, pull-down, read,
 *                                   every register of the port back as it was; outputs are only read, never touched;
 *                                   analog pins only with all = 1. Interrupts off for ~0.1 ms.
 *   FM1_DIAG_SRAM, FM1_DIAG_XIP     the two controls of the bus probe that must answer
 */
#pragma once
#include <stdint.h>

#define FM1_DIAG_SRAM 0x01C40000u              /* the middle of the internal SRAM */
#define FM1_DIAG_XIP 0x02000120u               /* the app's first word in the flash window */
#define FM1_DIAG_SETTLE_US 50u                 /* a weak pull charging a pin and its trace: far more than enough */
#ifndef FM1_DIAG_SYNC
#define FM1_DIAG_SYNC() __asm__ volatile("csync" ::: "memory")
#endif
#ifndef FM1_DIAG_READ32
#define FM1_DIAG_READ32(a) (*(volatile uint32_t *)(uintptr_t)(a))   /* (tests/diag_test.c replaces it) */
#endif

enum { FM1_DIAG_PIN_UNTESTED = 0, FM1_DIAG_PIN_KNOWN, FM1_DIAG_PIN_OUT_LO, FM1_DIAG_PIN_OUT_HI, FM1_DIAG_PIN_ANALOG,
       FM1_DIAG_PIN_FLOAT, FM1_DIAG_PIN_HIGH, FM1_DIAG_PIN_LOW, FM1_DIAG_PIN_ODD };

static uint32_t fm1_diag_peek(uint32_t a, uint32_t *val)
{
    uint32_t en, locked, flags, bus = FM1__DBG_BUS;
    volatile uint32_t spin;
    __asm__("" : "+r"(bus));                   /* (as fm1_cpu1_halt: ~bus not folded into a ROM-range constant) */
    a &= ~3u;
    fm1_irq_off();
    locked = !(FM1_DBG_WR_EN & 1u);
    fm1__dbg_unlock();
    en = FM1_DBG_EN;
    FM1_DBG_EN = en & ~bus;
    FM1_DBG_MSG_CLR = bus;
    FM1_DIAG_SYNC();
    *val = FM1_DIAG_READ32(a);
    FM1_DIAG_SYNC();
    for (spin = 0; spin < 256u; spin++)        /* the flag comes some instructions after the access */
        ;
    flags = FM1_DBG_MSG & bus;
    FM1_DBG_MSG_CLR = bus;
    FM1_DIAG_SYNC();
    FM1_DBG_EN = en;
    if (locked)
        fm1__dbg_lock();
    fm1_irq_on();
    return flags;
}

static uint8_t fm1_diag_pin(uint32_t p, uint32_t b, int all)
{
    uint32_t m = 1u << b, pu, pd, die, up, dn;
    if (!(FM1_PR(p, FM1_DIR) & m))             /* an output: its level only, never touched */
        return FM1_PR(p, FM1_OUT) & m ? FM1_DIAG_PIN_OUT_HI : FM1_DIAG_PIN_OUT_LO;
    die = FM1_PR(p, FM1_DIE);
    if (!(die & m) && !all)                    /* analog by configuration */
        return FM1_DIAG_PIN_ANALOG;
    fm1_irq_off();
    pu = FM1_PR(p, FM1_PU);
    pd = FM1_PR(p, FM1_PD);
    FM1_PR(p, FM1_DIE) = die | m;
    FM1_PR(p, FM1_PD) = pd & ~m;
    FM1_PR(p, FM1_PU) = pu | m;
    fm1_delay_us(FM1_DIAG_SETTLE_US);
    up = FM1_PR(p, FM1_IN) & m;
    FM1_PR(p, FM1_PU) = pu & ~m;
    FM1_PR(p, FM1_PD) = pd | m;
    fm1_delay_us(FM1_DIAG_SETTLE_US);
    dn = FM1_PR(p, FM1_IN) & m;
    FM1_PR(p, FM1_PD) = pd;
    FM1_PR(p, FM1_PU) = pu;
    FM1_PR(p, FM1_DIE) = die;
    fm1_irq_on();
    if (up && !dn)
        return FM1_DIAG_PIN_FLOAT;             /* follows the pull: unconnected, or wired to something high-Z */
    if (up && dn)
        return FM1_DIAG_PIN_HIGH;              /* held high by something stronger than the pull */
    if (!up && !dn)
        return FM1_DIAG_PIN_LOW;
    return FM1_DIAG_PIN_ODD;                   /* reads against the pull */
}

/* one register of port p (FM1_DIR, FM1_IN, ...) through fm1_diag_peek: ports that may not exist (E, F, G) */
static uint32_t fm1_diag_port_peek(uint32_t p, uint32_t reg, uint32_t *val)
{
    return fm1_diag_peek(FM1_PORT(p) + reg, val);
}
