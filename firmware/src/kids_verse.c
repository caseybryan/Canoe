/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: a song's VERSE and CHORUS, the sequencer's half. Included by seq.c; the screen and its buttons are kids_set.c,
 * drawn by kids_set_draw.c.
 *
 * Both live in the tracks' own 64 steps, so a song is saved, kept and undone as before and the storage format is the
 * same: steps 1..32 are the part that plays (all of Felucca's pages and the recording work on those as ever), 33..64 the
 * other one, and a jump changes the two over (the automation of those steps with them). So a loop of 1 or 2 bars is each
 * part's own; one of 4 bars needs all 64 and is the same loop in both. The sounds are shared.
 * The jump is on the bar, in the audio ISR: every track starts from its step 1 there. Stopped: at once.
 * What the steps cannot say (kv) goes into five spare bytes of the project that were always 0 (kids_verse_put). */
#define KV_HALF 32u
static struct {
    volatile uint8_t on;                               /* there is a chorus */
    volatile uint8_t cur, want;                        /* the part that plays, the one asked for: 0 verse, 1 chorus */
    volatile uint8_t gen;                              /* +1 a jump (kids_verse_poll) */
    uint8_t len[NTRK];                                 /* the other part's LEN; 0: this loop is the same in both (one of 32
                                                        * steps or less gets its own copy at the next jump) */
    uint8_t out;                                       /* STOP AND GO's stopped parts (kp.want) in the other one */
    uint8_t seen, rec;                                 /* main loop: the gen seen; REC waits for the jump */
} kv;
/* track i has a loop of its own in each part */
static int kv_own(uint32_t i) { return kv.on && kv.len[i] && trk[i].p[P_SLEN] <= (int32_t)KV_HALF; }
/* part s of track i: its steps and how many */
static const step_t *kids_verse_steps(uint32_t i, uint32_t s) { return trk[i].step + (kv_own(i) && s != kv.cur ? KV_HALF : 0u); }
static uint32_t kids_verse_len(uint32_t i, uint32_t s)
{
    return kv_own(i) && s != kv.cur ? kv.len[i] : (uint32_t)clamp(trk[i].p[P_SLEN], 1, NSTEP);
}
static int kids_verse_empty(uint32_t i, uint32_t s)    /* nothing in it (bars past its end count, as seq_is_empty) */
{
    const step_t *p = kids_verse_steps(i, s);
    uint32_t j, n = kv_own(i) ? KV_HALF : NSTEP;
    for (j = 0; j < n && !p[j].n && !p[j].hit; j++)
        ;
    return j == n;
}

/* track k's automation of steps 33..64: gone (KV_DROP), then a copy of 1..32's (KV_COPY); or the two change over */
enum { KV_SWAP, KV_DROP, KV_COPY };
static void kv_motion(uint32_t k, uint32_t how)
{
    uint32_t i, n = 0, m;
    if (how == KV_SWAP) {
        for (i = 0; i < motion.count; i++)
            if ((motion.event[i].place >> 6) == k)
                motion.event[i].place ^= KV_HALF;
        return;
    }
    for (i = 0; i < motion.count; i++)
        if ((motion.event[i].place >> 6) != k || !(motion.event[i].place & KV_HALF))
            motion.event[n++] = motion.event[i];
    for (m = n, i = 0; how == KV_COPY && i < m && n < MOTION_MAX; i++)
        if ((motion.event[i].place >> 6) == k) {
            motion.event[n] = motion.event[i];
            motion.event[n++].place |= KV_HALF;
        }
    if (n < motion.count)
        memset(motion.event + n, 0, (motion.count - n) * sizeof motion.event[0]);
    motion.count = (uint8_t)n;
}
/* the jump itself (the ISR, or the main loop under its guard). The first one makes the chorus: a copy of the verse */
static __attribute__((noinline)) void kids_verse_flip(void)
{
    uint32_t i, j;
    uint8_t out = kp.want;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
        motion_restore(t);
        if (len > KV_HALF) {
            kv.len[i] = 0;
            continue;
        }
        if (kv_own(i)) {
            for (j = 0; j < KV_HALF; j++) {
                step_t s = t->step[j];
                t->step[j] = t->step[KV_HALF + j];
                t->step[KV_HALF + j] = s;
            }
            t->p[P_SLEN] = kv.len[i];
            kv_motion(i, KV_SWAP);
        } else {
            memcpy(t->step + KV_HALF, t->step, KV_HALF * sizeof t->step[0]);
            kv_motion(i, KV_COPY);
        }
        kv.len[i] = (uint8_t)len;
    }
    if (kv.on)
        kp.want = kv.out;
    kv.out = out;
    kp.out = kp.want;
    kv.on = 1;
    kv.cur ^= 1u;
    kv.want = kv.cur;
    kv.gen++;
}
/* events_block, before the tracks move, while a jump waits: does the next bar start in these n samples? Then every track
 * is at its top in the other part, as far into it as the metronome will be */
static __attribute__((noinline)) void kids_verse_bar(uint32_t n)
{
    uint32_t p = div_samples(2), i;
    if (song.g[G_CLOCK]) {
        midi_grid_t copy = midi_click_grid;
        n = midi_grid_advance(&copy, n, 2u);
    }
    if (clk_pos == CLK_START || (clk_step & 15u) != 15u || clk_pos + n < p)
        return;
    for (i = 0; i < NTRK; i++)
        seq_release(&trk[i]);
    kids_verse_flip();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        t->seq_idx = (uint16_t)(t->p[P_SLEN] - 1);
        t->seq_pos = 0x7FFFFFFFu;
        t->rh_n = t->rskip_n = t->rat_left = 0;
        t->nd_late = t->nd_early = ND_NONE;
        t->nd_fired = 0;
    }
    chain.carry = clk_pos + n - p;
    kl.bar = ~0u;                                      /* (the loops count their bars from here) */
}
static void kids_verse_stopped(void)                   /* seq_stop: a jump that waited is made now */
{
    if (kv.want != kv.cur)
        kids_verse_flip();
}
static void kids_verse_none(void) { memset((void *)&kv, 0, sizeof kv); }
