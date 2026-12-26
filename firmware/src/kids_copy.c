/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: COPY ME, a listening game. Included by kids.c after kids_set.c, whose screen this is (KW_COPY, drawn by
 * kids_set_draw.c); the notes sound in seq.c's keyboard_block (kids_seq.c kg).
 *   ENV tapped   on the band screen or the drum grid: the band stops, the FM-1 plays a note and lights its keys, the kid
 *              plays it back. Each time it is right the tune gets one note longer
 *   SELECT     (KNOB 1..4 too) EASY four pads, four white keys each; HARD eight, two each; 2 PLAYERS four pads, each player
 *              copies the tune and then adds a note of their own, which the other one hears
 *   OCT+       hear it again, as often as wanted. Over: a new game, as PLAY and ENV always. OCT-, HOME back; EDIT Felucca's ENV
 * A wrong pad costs one of three hearts, shows the right one, and the tune is played again. No clock runs against the kid.
 * The sound is the one on the keys: its scale's notes, a kit's drums, the pieces of a sound; the FM-1's turn goes the way a
 * pressed key does, so both sound the same. Nothing in the song changes; the best tunes are remembered until power-off. */
#define KC_MAX 32u
enum { KCS_OFF, KCS_SHOW, KCS_TURN, KCS_GOOD, KCS_MISS, KCS_ADD, KCS_PASS, KCS_OVER };
static struct {
    uint8_t st, lv;                                    /* KCS_*; 0 EASY, 1 HARD, 2 2 PLAYERS */
    uint8_t n, at;                                     /* notes in the tune; the next to show or to copy */
    uint8_t lit;                                       /* the pad shown + 1 */
    uint8_t who, hearts[2];
    uint8_t best[2];                                   /* EASY, HARD: the longest tune copied */
    uint8_t hint;                                      /* (kids_set.c: which message comes next) */
    uint8_t seq[KC_MAX];
    uint32_t t, dur;                                   /* fm1_ms this began, how long it lasts */
} kc __attribute__((section(".pool")));

/* a surprise kept: what else there is to try, in turn */
static const char *kids_next_hint(void)
{
    static const char *const H[3] = {"[ARP] HOLD FOR A ROLL", "[ENV] PLAY A GAME", "[FX] SILLY VOICES"};
    return H[kc.hint++ % 3u];
}

static uint32_t kids_copy_pads(void) { return kc.lv == 1u ? 8u : 4u; }
static uint32_t kc_pad(uint32_t k) { return kids_white_key(k) * kids_copy_pads() / 16u; }
static uint32_t kc_held(void)                          /* the pads with a key down, a bit each */
{
    uint32_t k, m = 0;
    for (k = 0; k < 27u; k++)
        m |= ((fm1_in.notes >> k) & 1u) << kc_pad(k);
    return m;
}
static uint32_t kids_copy_leds(uint32_t *br, uint32_t *glow)
{
    uint32_t k, j, lit = 0, held = kc_held();
    for (k = 0; k < 27u; k++) {
        j = kc_pad(k);
        if (kc.st == KCS_GOOD || (kc.st == KCS_SHOW ? kc.lit == j + 1u : (held >> j) & 1u))
            lit |= 1u << k;
        else if (kc.st == KCS_MISS && j == kc.seq[kc.at])   /* (it was this one) */
            *br |= 1u << k;
        else if (kc.st != KCS_SHOW)
            *glow |= 1u << k;
    }
    return lit;
}
static void kc_go(uint32_t st, uint32_t ms)
{
    if (st == KCS_OVER || kc.st == KCS_OVER)
        ui.force = 1;                                  /* (the keys along the bottom say something else) */
    kc.st = (uint8_t)st;
    kc.t = fm1_ms;
    kc.dur = ms;
    kc.lit = 0;
    if (st == KCS_SHOW)
        kc.at = 0;
    kg.keys = 0;
    if (kg.play && st != KCS_SHOW)
        kg.dead = fm1_in.notes;                        /* (held since the FM-1's turn: silent until pressed again) */
    kg.play = st == KCS_SHOW;
}
static void kc_more(void)                              /* a note more, never the same one three times */
{
    uint32_t x = (rng() >> 8) % kids_copy_pads();
    if (kc.n > 1u && kc.seq[kc.n - 1u] == x && kc.seq[kc.n - 2u] == x)
        x = (x + 1u) % kids_copy_pads();
    kc.seq[kc.n++] = (uint8_t)x;
}
static void kids_copy_new(void)
{
    static const uint8_t EASY[4] = {0, 2, 4, 7};
    const track_t *t = TSEL;
    uint32_t k, n;
    int32_t base = t->p[P_ROOT] % 12;
    uint8_t d[12];
    n = kn_scale(t, d);
    base += (base > 6 ? 48 : 60) + (song.sel < 2u ? (int32_t)song.sel - 1 : 1) * 12;   /* (as a surprise: kids_new.c) */
    for (k = 0; k < 27u; k++) {
        uint32_t j = kc_pad(k), q = kc.lv == 1u ? j : EASY[j] == 7u ? n : EASY[j];
        kg.note[k] = (uint8_t)(drum_track(t) ? DRUM_LANE_NOTE[j] : kw_engine_keys(t) ? 60 + t->p[P_ROOT] + (int32_t)j :
                               base + d[q % n] + 12 * (int32_t)(q / n));
    }
    kc.n = kc.who = 0;
    kc.hearts[0] = kc.hearts[1] = 3;
    kc_more();
    kc_go(KCS_SHOW, 900);
    ui.force = 1;
}
/* ENV tapped (ui_input.c page_tap). 1: done here */
static int kids_copy_tap(void)
{
    if (!kids_main())
        return 0;
    if (TSEL->p[P_MUTE] || !TSEL->p[P_LEVEL]) {
        ui_message("THIS ONE IS QUIET");
        return 1;
    }
    if (transport_busy())
        transport_req = 2;
    kids_set_open(KW_COPY);
    song.grid = (uint8_t)keys_mode();
    kids_copy_new();
    return 1;
}
static void kc_play(uint32_t notes)                    /* the keys that went down */
{
    uint32_t k, m = 0, x = kc.seq[kc.at % KC_MAX];
    for (k = 0; k < 27u; k++)
        if ((notes >> k) & 1u)
            m |= 1u << kc_pad(k);
    for (k = 0; k < 27u; k++)                          /* (more keys of one pad are one press) */
        if (((fm1_in.notes & ~notes) >> k) & 1u)
            m &= ~(1u << kc_pad(k));
    if (!m)
        return;
    if (kc.st == KCS_ADD) {
        kc.seq[kc.n++] = (uint8_t)__builtin_ctz(m);
        kc.who ^= 1u;
        kc_go(KCS_PASS, 900);
    } else if (kc.st == KCS_TURN && !((m >> x) & 1u)) {   /* (two pads at once: the right one counts) */
        kc.hearts[kc.who]--;
        kc_go(KCS_MISS, 1300);
    } else if (kc.st == KCS_TURN && ++kc.at == kc.n) {
        if (kc.lv < 2u && kc.n > kc.best[kc.lv])
            kc.best[kc.lv] = kc.n;
        kc_go(kc.n == KC_MAX ? KCS_OVER : kc.lv == 2u ? KCS_ADD : KCS_GOOD, 800);
    }
}
/* each pass while the screen is up: the keys pressed, a knob's turn, then what is due */
static void kids_copy_run(uint32_t notes, int32_t turn)
{
    uint32_t lv = (uint32_t)clamp((int32_t)kc.lv + turn, 0, 2);
    if (lv != kc.lv) {
        kc.lv = (uint8_t)lv;
        kids_copy_new();
        return;
    }
    if (notes)
        kc_play(notes);
    if (fm1_ms - kc.t < kc.dur)
        return;
    if (kc.st == KCS_SHOW) {
        uint32_t on = 460u - 8u * kc.n;                /* (a long tune a little faster) */
        kc.t = fm1_ms;
        if (kc.lit) {
            kc.lit = 0;
            kg.keys = 0;
            kc.dur = on / 3u;
        } else if (kc.at < kc.n) {
            uint32_t k = 0, x = kc.seq[kc.at++];
            while (kc_pad(k) != x)
                k++;
            kc.lit = (uint8_t)(x + 1u);
            kg.keys = 1u << k;
            kc.dur = on;
        } else {
            kc_go(KCS_TURN, 0);
            kc.at = 0;
        }
    } else if (kc.st == KCS_GOOD) {
        kc_more();
        kc_go(KCS_SHOW, 500);
    } else if (kc.st == KCS_MISS)
        kc_go(kc.hearts[kc.who] ? KCS_SHOW : KCS_OVER, 700);
    else if (kc.st == KCS_PASS) {
        kc_go(KCS_TURN, 0);
        kc.at = 0;
    }
}
static void kids_copy_again(void)                      /* OCT+ */
{
    if (kc.st == KCS_OVER)
        kids_copy_new();
    else if (kc.st == KCS_TURN)
        kc_go(KCS_SHOW, 300);
}
/* each pass, on every page (ui_input.c): the screen left, by any way there is */
static void kids_copy_poll(void)
{
    kg.dead &= fm1_in.notes;
    if (kw.open != KW_COPY && kc.st)
        kc_go(KCS_OFF, 0);
}
