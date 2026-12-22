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
/* seq_play: step idx of track t is about to play. 1: its part is stopped */
static __attribute__((noinline)) int kids_part_out(const track_t *t, uint32_t idx)
{
    uint8_t b = (uint8_t)(1u << trk_index(t));
    if (((kp.want ^ kp.out) & b) && (t->p[P_SDIV] != 2 || !(idx & 3u)))
        kp.out ^= b;                                   /* (steps that are no 1/16: on the next one) */
    return (kp.out & b) != 0;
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
    if (kl.st == KL_COUNT && (song.rec & KL_BIT))
        kids_rec_begin(0);
}
static void kids_verse_stopped(void);                  /* kids_verse.c */
static void kids_stopped(void)
{
    kids_verse_stopped();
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
