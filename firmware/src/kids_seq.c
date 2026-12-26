/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: a kids loop being recorded, the sequencer's half (the audio ISR). Included by seq.c; the screen and the
 * buttons are kids_loop.c, which sets kl up and reads it. Off (KL_OFF, always so until kids_boot) nothing here acts.
 *
 * A take: the 4-3-2-1 count-in, one time round the track's loop, then recording turns itself off and the loop plays.
 *   from stop          seq.c's own count-in (cin_*), always one bar; everything starts together on step 1.
 *   while playing      KL_WAIT until one bar before the track's loop comes round, KL_COUNT over that bar with the band
 *                      playing on, then KL_REC from the loop's top.
 * A note played up to an eighth early counts as the first step's (seq.c cin_keep). A time round with nothing played is
 * not a take: it goes round again. It ends in the middle of the last step: from there a note belongs to the next round,
 * and a key still held must not tie over step 1. */
enum { KL_OFF, KL_WAIT, KL_COUNT, KL_REC, KL_DONE };
static struct {
    volatile uint8_t st;                               /* KL_* */
    uint8_t trk;                                       /* the track recorded */
    uint8_t click;                                     /* the metronome sounds during the take (no drums to follow) */
    volatile uint8_t left;                             /* KL_COUNT while playing: the beats still to come, 4..1 */
    volatile uint8_t heard;                            /* a note went in (rec_note) */
    uint16_t last;                                     /* the step last seen */
    int16_t steps;                                     /* steps entered this time round */
    uint32_t bar;                                      /* the bar playing, from PLAY (kids_beat) */
} kl;
#define KL_BIT ((uint8_t)(1u << kl.trk))

/* STOP AND GO (kids_set.c): the parts stopped, a bit per track. The sequencer goes on under a stopped one and plays none
 * of its steps, so it comes back at its own place in the loop, in time; the keys still play its sound. Performance state:
 * not saved (but with a chorus, kids_verse.c), a song opened or a new one plays whole. want: main, what was asked for; out: the audio ISR, which follows
 * on the next beat (stopped: at once) */
static struct {
    volatile uint8_t want, out;
} kp;
/* BEAT FILL (kids_fill.c): a drum roll or a drum fill over the band while a key is held. It is played on the bar's own 1/16s
 * (click_tick), straight on the drums' sound, and the drums' loop goes on silent under it, as a stopped part's: let go, and
 * the beat is where it would have been. Nothing is recorded, no step changes */
enum { KF_BUILD = 5, KF_SMASH = 5 };                   /* want: 1..4 a roll, 5 one that gets faster; 6..9 the four fills */
static struct {
    volatile uint8_t want;                             /* main: the one asked for, 0 none */
    volatile uint8_t trk;                              /* main: the drums' track (changed while want is 0) */
    uint8_t on, step, sub, hits;                       /* the ISR: the one playing; the bar's 1/16 seen (0xFF: from the
                                                        * top); hits played in it; the lanes that sound, a bit each */
    uint8_t n;                                         /* 1/16s since it began */
} kf;
/* COPY ME (kids_copy.c), read by keyboard_block: main sets it. In the FM-1's turn its keys are pressed instead of the panel's */
static struct {
    volatile uint32_t keys, dead;                      /* the FM-1's keys down; the panel's that stay silent until let go */
    volatile uint8_t play;                             /* the FM-1's turn */
    uint8_t note[27];                                  /* each key's note on that screen (song.grid 4) */
} kg;
static const uint8_t KF_LANE[4] = {DV_KICK, DV_SNARE, DV_TOM, DV_CLAP};
static const uint16_t KF_FILL[4][4] = {                /* a bar each, bit s: step s. TOMS ROCK CLAPS WILD */
    {0x1111, 0x8000, 0xFD6D, 0x0000}, {0x0505, 0x1010, 0x0000, 0x1010},
    {0x1111, 0x0000, 0x0000, 0xF549}, {0x5151, 0x3333, 0xCCCC, 0x8080}};
static __attribute__((noinline)) void kids_fill_hit(uint32_t hits, uint32_t vel)   /* 0: the last ones let go */
{
    track_t *t = &trk[kf.trk];
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if ((kf.hits >> i) & 1u)
            trk_note_off(t, DRUM_LANE_NOTE[KF_LANE[i]]);
    for (i = 0; i < 4u; i++)
        if ((hits >> i) & 1u)
            trk_note_on(t, DRUM_LANE_NOTE[KF_LANE[i]], vel);
    kf.hits = (uint8_t)hits;
}
/* click_tick, each block while the transport runs: p samples a 1/16 */
static __attribute__((noinline)) void kids_fill_tick(uint32_t p)
{
    uint32_t w = kf.want, i, now, r, hits = 0, vel;
    if (kf.step != clk_step) {                         /* a 1/16 starts: so does a fill, or it changes */
        kf.step = (uint8_t)clk_step;
        kf.sub = 0;
        kf.n = (uint8_t)(w != kf.on ? 0u : kf.n < 255u ? kf.n + 1u : 255u);
        kf.on = (uint8_t)w;
    }
    if (!w)
        kf.on = 0;
    if (!kf.on) {
        if (kf.hits)
            kids_fill_hit(0, 0);
        return;
    }
    r = kf.on > KF_SMASH ? 1u : kf.on == KF_BUILD ? (kf.n < 4u ? 1u : kf.n < 8u ? 2u : 3u) : kf.on < 3u ? 1u : kf.on - 1u;
    now = clk_pos * r / p;                             /* r hits in the 1/16 */
    if (now < kf.sub)
        return;
    kf.sub = (uint8_t)(now + 1u);
    if (kf.on > KF_SMASH) {
        for (i = 0; i < 4u; i++)
            hits |= ((KF_FILL[kf.on - KF_SMASH - 1u][i] >> clk_step) & 1u) << i;
        vel = clk_step & 3u ? 104 : 124;
    } else {                                           /* the snare, louder and louder */
        hits = kf.on == 1u && (clk_step & 1u) ? 0u : 2u;
        vel = 72u + (kf.n < 16u ? 3u * kf.n : 48u) - (now ? 10u : 0u);
    }
    if (hits)
        kids_fill_hit(hits, vel);
}
/* seq_play: step idx of track t is about to play. 1: its part is stopped, or a fill plays the drums */
static __attribute__((noinline)) int kids_part_out(const track_t *t, uint32_t idx)
{
    uint8_t b = (uint8_t)(1u << trk_index(t));
    if (((kp.want ^ kp.out) & b) && (t->p[P_SDIV] != 2 || !(idx & 3u)))
        kp.out ^= b;                                   /* (steps that are no 1/16: on the next one) */
    return (kp.out & b) || (kf.want && kf.trk == trk_index(t));
}
static __attribute__((unused)) void kids_parts_all(void) { kp.want = kp.out = 0; }   /* another song (project.c) */
/* PLAY: when every part with a loop is stopped they all come in, so PLAY is never silent */
static void kids_parts_start(void)
{
    uint32_t i, j, some = 0;
    for (i = 0; i < NTRK && kp.want; i++)
        for (j = 0; j < (uint32_t)trk[i].p[P_SLEN] && j < NSTEP && !((kp.want >> i) & 1u) && !trk[i].p[P_MUTE]; j++)
            some |= trk[i].step[j].time == ST_NOTE && (trk[i].step[j].n || trk[i].step[j].hit);
    if (!some)
        kp.want = 0;
    kp.out = kp.want;
}

static int kids_counting(void) { return kl.st == KL_COUNT; }
static uint32_t kids_count_left(void) { return cin_left ? cin_left : kl.left; }   /* 4 3 2 1 */
/* bars in track t's loop; 1 for a pattern that is not whole bars of 1/16 (a grown-up's) */
static uint32_t kids_bars(const track_t *t)
{
    uint32_t len = (uint32_t)t->p[P_SLEN];
    return t->p[P_SDIV] == 2 && len >= 16u && len % 16u == 0u ? len / 16u : 1u;
}
/* the take starts: step 1 of the loop is the one playing (or about to, from PLAY) */
static void kids_rec_begin(uint32_t step)
{
    kl.last = (uint16_t)step;
    kl.steps = 0;
    kl.heard = 0;
    kl.st = KL_REC;
}
/* seq_start / seq_stop */
static void kids_started(void)
{
    kids_parts_start();
    if (!chain.running)
        chain.carry = 0;
    kl.bar = ~0u;                                      /* (the first beat makes it 0) */
    kf.step = 0xFF;
    if (kl.st == KL_COUNT && (song.rec & KL_BIT))
        kids_rec_begin(0);
}
static void kids_verse_stopped(void);                  /* kids_verse.c */
static void kids_stopped(void)
{
    kids_verse_stopped();
    kids_fill_hit(0, 0);
    kf.on = 0;
    kp.out = kp.want;
    if (kl.st == KL_OFF || kl.st == KL_DONE)
        return;
    song.rec &= (uint8_t)~KL_BIT;
    kl.st = kl.st == KL_REC && kl.heard ? KL_DONE : KL_OFF;
}
/* events_block, transport_req 4: count in from stop */
static __attribute__((noinline)) void kids_count_stopped(void)
{
    cin_total = cin_left = 4;
    cin_pos = 0;
    memset(cin_n, 0, sizeof cin_n);
    click_req = 2;
}
/* click_tick: a beat starts (2: the bar's first) */
static __attribute__((noinline)) void kids_beat(uint32_t beat)
{
    if (beat == 2u)
        kl.bar++;
    if (kl.st == KL_WAIT && beat == 2u && (kl.bar + 1u) % kids_bars(&trk[kl.trk]) == 0u) {
        kl.st = KL_COUNT;
        kl.left = 4;
        memset(cin_n, 0, sizeof cin_n);
        click_req = 2;
    } else if (kl.st == KL_COUNT) {
        if (--kl.left) {
            click_req = 1;
            return;
        }
        song.rec = KL_BIT;
        kids_rec_begin(trk[kl.trk].seq_idx);
        cin_flush = 1;                                 /* (the notes kept, in the next block) */
    }
}
/* a note now is kept for step 1: the last eighth of a count-in with the band playing (from stop: cin_keep itself) */
static int kids_cue(uint32_t i)
{
    return kl.st == KL_COUNT && song.playing && i == kl.trk && kl.left == 1u && (clk_step & 3u) >= 2u;
}
/* events_block, after the tracks moved: once round? */
static __attribute__((noinline)) void kids_take(void)
{
    track_t *t = &trk[kl.trk];
    if (t->seq_idx != kl.last) {
        kl.last = t->seq_idx;
        kl.steps++;
    }
    if (kl.steps < t->p[P_SLEN] - 1 ||
        t->seq_pos <= step_samples(t, div_samples((uint32_t)t->p[P_SDIV]), t->seq_idx) / 2u)
        return;
    if (!kl.heard) {
        kl.steps = -1;                                 /* (the next step is the top again) */
        return;
    }
    song.rec &= (uint8_t)~KL_BIT;
    kl.st = KL_DONE;
}
