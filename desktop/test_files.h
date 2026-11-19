/* SPDX-License-Identifier: GPL-3.0-only */
/* NightClaw PC's tests (test_models.c, test_saurus.c): the project files of the versions before today's written from
 * today's (pc_engine.c's layouts), to check pc_load opens each as it was saved: a v10 file as v9 (thirty scenes,
 * project30.h), v9 as v8, v8 as v7, v7 as the twenty-scene v6 (project20.h) */
#pragma once
#include <stdint.h>
#include <string.h>
#include "../firmware/src/pt/pt.h"
#include "project20.h"
#include "project30.h"
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24); }
static uint32_t fnv(const uint8_t *p, int n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static void seal(uint8_t *d, uint32_t ver, int len) { put32(d + 4, ver); put32(d + 8, (uint32_t)len); put32(d + 12, fnv(d + 16, len - 16)); }
/* the save's tail after the project, per scene: its cast (2 bytes), then Answers (4), then SAURUS's controls (seven
 * sets of PT_NSAU, 2 bytes each) */
#define SAU_BYTES (7 * PT_NSAU * 2)
/* a v10 file as v9 (project30.h): the first thirty scenes' slots and envelopes, their beats in rsv's nibbles (the 20
 * factory scenes' in rsv[0..9], the ten desktop scenes' in rsv[11..15]), their casts and SAURUS controls; the twelve
 * western scenes left out */
static int as_v9(const uint8_t *v10, int n10, uint8_t *out)
{
    static project_t P;
    static project30_t Q;
    const int mid = n10 - 16 - (int)sizeof P - (EN_NPIECES * 2 + 4) - EN_NPIECES * SAU_BYTES;   /* (the planner, gain,
                                                  * direction and Banks) */
    const uint8_t *t = v10 + 16 + sizeof P + mid;
    int i, o = 0;
    memcpy(&P, v10 + 16, sizeof P);
    memset(&Q, 0, sizeof Q);
    memcpy(&Q, &P, offsetof(project30_t, slot));
    for (i = 0; i < PROJECT30_N; i++) {
        unsigned b = i < 20 ? (unsigned)i / 2u : 11u + (unsigned)(i - 20) / 2u;
        Q.slot[i] = P.slot[i];
        memcpy(Q.envelope[i], P.envelope[i], sizeof Q.envelope[i]);
        Q.rsv[b] = (uint8_t)(Q.rsv[b] | (P.beat[i] & 15u) << ((i & 1) * 4));
    }
    Q.rsv[10] = P.rsv[10];
    memcpy(out, v10, 16), o = 16;
    memcpy(out + o, &Q, sizeof Q), o += (int)sizeof Q;
    memcpy(out + o, v10 + 16 + sizeof P, (size_t)mid), o += mid;
    memcpy(out + o, t, PROJECT30_N * 2), o += PROJECT30_N * 2;
    memcpy(out + o, t + EN_NPIECES * 2, 4), o += 4;
    memcpy(out + o, t + EN_NPIECES * 2 + 4, (size_t)(PROJECT30_N * SAU_BYTES)), o += PROJECT30_N * SAU_BYTES;
    seal(out, 9u, o);
    return o;
}
/* a v9 file as v8: SAURUS's controls (each of its thirty scenes', four tracks and three cast slots) left out */
static int as_v8(const uint8_t *v9, int n9, uint8_t *out)
{
    const int n8 = n9 - PROJECT30_N * SAU_BYTES;
    memmove(out, v9, (size_t)n8);
    seal(out, 8u, n8);
    return n8;
}
/* a v8 file as v7: the creatures (each scene's cast, 2 bytes, and Answers, 4) left out */
static int as_v7(const uint8_t *v8, int n8, uint8_t *out)
{
    const int n7 = n8 - (PROJECT30_N * 2 + 4);
    memmove(out, v8, (size_t)n7);
    seal(out, 7u, n7);
    return n7;
}
/* a v7 file as the 20-scene v6 (project20.h): the ten desktop scenes' slots and envelopes left out */
static int as_v6(const uint8_t *v7, int n7, uint8_t *out)
{
    const int P = 16, S = (int)offsetof(project30_t, slot), E = (int)offsetof(project30_t, envelope),
              R = (int)offsetof(project30_t, rsv), SL = (int)sizeof(slot_t), EN = EN_ENV_LAYERS * 4;
    int o = 0;
    memcpy(out, v7, (size_t)(P + S)), o = P + S;
    memcpy(out + o, v7 + P + S, (size_t)(20 * SL)), o += 20 * SL;
    memcpy(out + o, v7 + P + E, (size_t)(20 * EN)), o += 20 * EN;
    memcpy(out + o, v7 + P + R, (size_t)(n7 - (P + R))), o += n7 - (P + R);
    seal(out, 6u, o);
    return o;
}
