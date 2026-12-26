/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: SILLY VOICES, the sound's half (the screen: kids_set.c KW_SILLY). Included by engines.c before the engines.
 * A part's voice is its P_ED_FX, a parameter Felucca stores with a song and nothing ever read: 0 as the sound is, so older
 * songs are as they were, and a song with a voice opens in stock Felucca as the plain sound. It is worked out while the part
 * is rendered: the sound's own settings, the loops and MIDI OUT never change, and NORMAL is the sound bit for bit.
 *   TINY    an octave up, no bass: a sound out of a tiny speaker
 *   GIANT   an octave down, driven: the harmonics are what the FM-1's small speaker can still play of it
 *   ROBOT   times a 70 Hz sine (a ring modulator), in coarse steps in time
 *   UNDERWATER   muffled, the muffling and the pitch slowly swaying
 * The pitch glides there, the rest fades (3 ms): turning the knob while a note sounds is part of the fun. The drums move by
 * their TUNE (eng_drum.c), at most an octave. State per part: each core renders its own. */
enum { SV_OFF, SV_TINY, SV_GIANT, SV_ROBOT, SV_WATER, SV_N };
#if CANOE_KIDS
typedef struct {
    int32_t pit, now;                                  /* 1/16 semitones: the glide; with the sway, as rendered */
    int32_t w, l1, l2, hold;                           /* the wet share (Q15), two low-passes, ROBOT's held sample */
    uint32_t ph;                                       /* ROBOT's sine, UNDERWATER's sway */
    uint8_t type, cnt;                                 /* the voice that runs (it fades out before the next one) */
} silly_t;
static silly_t sv_st[NTRK] __attribute__((section(".pool")));
#define SV_HZ(f) ((uint32_t)((f) * 4294967296.0 / FS))

static uint32_t silly_of(const track_t *t)
{
    uint32_t v = (uint32_t)t->p[P_ED_FX];
    return v < SV_N ? v : SV_OFF;
}
/* once a block, before the part's voices (voice.c track_render): what its pitch moves by */
static __attribute__((noinline)) int32_t silly_pitch(const track_t *t)
{
    silly_t *s = &sv_st[(uint32_t)(t - trk) % NTRK];
    uint32_t v = silly_of(t);
    int32_t to = v == SV_TINY ? 192 : v == SV_GIANT ? -192 : 0;
    s->pit += clamp(to - s->pit, -3, 3);
    s->now = s->pit;
    if (v == SV_WATER) {
        s->ph += SV_HZ(1.6) * CTL;
        s->now += (osc_sine(s->ph) * 9) >> 15;
    }
    return s->now;
}
#define SILLY_NOW(t) (sv_st[(uint32_t)((t) - trk) % NTRK].now)
/* the part's block, before its DIST (fx.c track_dist) */
static __attribute__((noinline)) void silly_run(const track_t *t, int32_t *b, uint32_t n)
{
    silly_t *s = &sv_st[(uint32_t)(t - trk) % NTRK];
    uint32_t v = silly_of(t), k, i;
    int32_t tw;
    if (s->type != v && !s->w) {
        s->type = (uint8_t)v;
        s->l1 = s->l2 = 0;
        s->cnt = 0;
    }
    tw = v && s->type == v ? 32768 : 0;
    v = s->type;
    if (!v)
        return;
    k = v == SV_TINY ? 4500u : v == SV_GIANT ? 16000u : 6500u + (uint32_t)((osc_sine(s->ph) * 5) >> 6);
    for (i = 0; i < n; i++) {
        int32_t x = b[i], y;
        s->w += clamp(tw - s->w, -256, 256);
        if (v == SV_ROBOT) {
            if (!s->cnt) {
                s->cnt = 10;
                s->hold = (x >> 2) + mulq15(clamp(x, -65535, 65535) >> 1, osc_sine(s->ph)) * 3;
            }
            s->cnt--;
            s->ph += SV_HZ(70.0);
            y = s->hold;
        } else {
            s->l1 += mulq16(x - s->l1, k);
            s->l2 += mulq16(s->l1 - s->l2, k);
            y = v == SV_TINY ? ((x - s->l1) * 3) >> 1 : v == SV_GIANT ? softclip(s->l2 * 2) : (s->l2 * 5) >> 2;
        }
        b[i] = x + mulq16(y - x, (uint32_t)s->w << 1);
    }
}
#define SILLY_RUN(t, b, n) do { if ((t)->p[P_ED_FX] | sv_st[(uint32_t)((t) - trk) % NTRK].type) silly_run(t, b, n); } while (0)
#else
#define silly_pitch(t) 0
#define SILLY_NOW(t) 0
#define SILLY_RUN(t, b, n) ((void)0)
#endif
