/* SPDX-License-Identifier: GPL-3.0-only */
/* PALEOTONE's SETS (ui_browse.c, paleo_sets.h from tools/gen_sets.py) on the UI harness: each set loads its sounds
 * (every entry a PRESETS list sound), its four bars and its tempo, plays (every track heard, the mix seldom clips)
 * and, with DIR, is written to DIR/set-<n>.wav (twice round the loop).   sets_test [DIR] */
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"
int main(int argc, char **argv)
{
    uint32_t i, k, f, j;
    outdir = argc > 1 ? argv[1] : 0;
    panel = PANEL_DEFAULT;
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    fm6_init();
    for (i = 0; i < NTRK; i++) {
        track_defaults(&trk[i]);
        if (i < NPART) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
        track_defaults_steps(&trk[i]);
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    song.master_q12 = 2048;
    layers_init();
    for (k = 0; k < NPSETS; k++) {
        const pset_t *ps = &PSETS[k];
        uint32_t n = (uint32_t)(8u * 4u * 60u * FS / ps->bpm), clips = 0, heard = 0, t;
        double e2[NTRK] = {0};
        char path[512];
        FILE *w = 0;
        int ok = strlen(ps->name) <= 12u && ps->kit < DRUM_KITS;
        for (t = 0; t < NPART; t++)
            ok &= ps->snd[t] < NBANK;
        transport_req = 2; frames(4);
        pset_load(k);
        frames(8);                                 /* (the engines switch) */
        ok &= song.g[G_BPM] == ps->bpm;
        if (outdir) {
            snprintf(path, sizeof path, "%s/set-%02u.wav", outdir, k + 1u);
            if ((w = fopen(path, "wb")))
                wav_hdr(w, n / CTL * CTL);
        }
        for (t = 0; t <= NTRK; t++) {              /* each track alone (heard?), then the mix (written) */
            song.solo = (uint8_t)(t < NTRK ? 1u << t : 0u);
            transport_req = 2; for (j = 0; j < 40u; j++) { int32_t o[2 * CTL]; mix_block(o, CTL); }
            transport_req = 1;
            for (f = 0; f + CTL <= (t < NTRK ? n / 2u : n); f += CTL) {
                int32_t o[2 * CTL];
                mix_block(o, CTL);
                for (j = 0; j < CTL; j++) {
                    if (t < NTRK)
                        e2[t] += (double)o[2 * j] * o[2 * j];
                    else {
                        clips += o[2 * j] >= 32700 || o[2 * j] <= -32700;
                        if (w)
                            wav_put(w, o[2 * j], o[2 * j + 1]);
                    }
                }
            }
        }
        song.solo = 0;
        if (w)
            fclose(w);
        printf("sets: %-12s %3u BPM  RMS by track", ps->name, ps->bpm);
        for (t = 0; t < NTRK; t++) {
            double r = sqrt(e2[t] / (n / 2u));
            heard += r > 60.0;
            printf(" %5.0f", r);
        }
        printf("  heard %u/6  clipped %u\n", heard, clips);
        ok &= heard == NTRK && clips < 400u;
        check(ok, ps->name);
    }
    transport_req = 2; frames(4);
    printf("sets: %s\n", fails ? "FAIL" : "ok");
    return fails != 0;
}
