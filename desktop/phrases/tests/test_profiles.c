/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument profiles (phrase_profiles.h) against the engine: one for every voice on the Lead, Sequence and
 * Sequence 2 lists, in the lists' order and by their names; every modelled voice has its recorded range; every blown
 * or bowed model its longest note, breath or bow gap and the breath mark; nothing plucked or short slurs, and a
 * short voice has its fall; the octaves hold the middle one.
 *   gcc -std=c99 -Wall -DEN_HOST -DEN_DESKTOP -Ifirmware/src/dsp -o test_profiles desktop/phrases/tests/test_profiles.c \
 *       firmware/src/dsp/amb.c ptd.o -lm */
#include <stdio.h>
#include <string.h>
#include "amb.h"
#include "phrase_profiles.h"
void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static int blown_or_bowed(const char *s)
{
    static const char *const B[] = {"Trumpet", "Tpt Vib", "Tpt Mute", "Harmon", "Harmonica", "Special20", "Spec Vib",
                                    "Super 64", "Super Vib", "Cellos", "Tremolo", "SoloCello"};
    unsigned i;
    for (i = 0; i < sizeof B / sizeof B[0]; i++)
        if (!strcmp(s, B[i]))
            return 1;
    return 0;
}

static void list(const char *what, int p, const pb_profile_t *t, const char *const *names, int n, int first_model)
{
    const en_param_t *pi = en_param_info(p);
    int v, models = 0;
    char b[64];
    CHECK(n == pi->hi - pi->lo + 1 && pi->lo == 0, "%s: %d profiles for %d voices", what, n, pi->hi - pi->lo + 1);
    for (v = 0; v < n && v <= pi->hi; v++) {
        const pb_profile_t *r = &t[v];
        en_param_text(p, v, b);
        CHECK(!strcmp(b, names[v]), "%s %d: the profile is %s's, the list has %s", what, v, names[v], b);
        CHECK(r->cls <= PB_SHORTS, "%s %s: class %d", what, b, r->cls);
        CHECK(r->olo <= 0 && r->ohi >= 0, "%s %s: its octaves %d..%d leave out the middle", what, b, r->olo, r->ohi);
        CHECK(r->marks & PB_SHORT && r->marks & PB_ACCENT, "%s %s: every voice can play short and accented", what, b);
        if (r->cls == PB_SHORTS)
            CHECK(r->fall_ms > 0 && !(r->marks & PB_SLUR), "%s %s: a voice that dies away has its fall and no slur", what, b);
        if (v >= first_model) {
            models++;
            CHECK(r->lo > 0 && r->hi >= r->lo + 6, "%s %s: a model's recorded range (%d..%d)", what, b, r->lo, r->hi);
            if (blown_or_bowed(b))
                CHECK(r->longest_ms >= 4000 && r->gap_ms >= 50 && (r->marks & PB_BREATH),
                      "%s %s: blown or bowed: its longest note, gap and breath", what, b);
            else
                CHECK(!r->longest_ms && !r->gap_ms && !(r->marks & PB_SLUR), "%s %s: plucked or struck: no breath, no slur", what, b);
        } else
            CHECK(!r->lo && !r->hi && !r->longest_ms && !r->gap_ms, "%s %s: a synth voice has no recorded range or breath", what, b);
    }
    CHECK(models == 18, "%s: %d modelled voices, the list has 18", what, models);
    CHECK(p == P_LVOICE || !(t[0].marks & PB_SLUR), "%s: only the Lead slurs", what);
}

int main(void)
{
    en_init();
    list("Lead", P_LVOICE, PB_PROF_LEAD, PB_PROF_LEAD_NAME, PB_PROF_LEAD_N, 10 + 22);
    list("Sequence", P_SVOICE, PB_PROF_SEQ, PB_PROF_SEQ_NAME, PB_PROF_SEQ_N, 17 + 26);
    list("Sequence 2", P_S2VOICE, PB_PROF_SEQ2, PB_PROF_SEQ2_NAME, PB_PROF_SEQ2_N, 18 + 38);
    printf("%d checks, %s\n", checks, fails ? "FAILED" : "all passed");
    return fails != 0;
}
