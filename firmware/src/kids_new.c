/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: SURPRISE ME, a new beat or tune made up by the FM-1. Included by kids.c; the screen's buttons are kids_set.c
 * (KW_NEW), drawn by kids_set_draw.c.
 *   LFO        on the band screen or the drum grid: a new loop for the track on the keys, and it plays. In a song with
 *              nothing in it the whole band gets one. LFO again: another
 *   the keys   each four white ones a part, as STOP AND GO: a new loop for that part. KNOB 1..4: right another, left back
 *   SELECT     who LFO is for: one part, or all of them
 *   OCT-       the one before, and the one before that, down to the kid's own loop     OCT+, HOME  keep it
 * Surprise n of a part comes from its seed and n alone, so going back needs no copies but the kid's own loop (kn.was).
 * That copy stays good until the part is changed by anything else (kn.sig); leaving the screen does not end it, and SAVE
 * held brings it back from the band screen.
 * The parts fit together: a half bar has one chord, the same for bass, chords and tune. A part made alone hears it from
 * the bass, or the chords (the first note there of each half bar), the kid's own too. All of it is in the song's NOTES. */
enum { KN_BASS, KN_CHORDS, KN_TUNE, KN_KICK, KN_SNARE, KN_HAT, KN_CHORD };
static const uint16_t KN_T[7][8] = {                   /* bit s: step s of the bar. Bass, chords: always one on 0 and 8 */
    {0x1111, 0x5555, 0x4949, 0x4141, 0x0909, 0x0501, 0x5151, 0x4541},
    {0x0101, 0x0101, 0x1111, 0x4141, 0x4949, 0x0909, 0x1101, 0x0141},
    {0x1515, 0x1149, 0x5151, 0x4D4D, 0x0591, 0x5454, 0x1041, 0x1155},
    {0x1111, 0x0101, 0x0141, 0x0909, 0x0441, 0x0501, 0x0449, 0x4181},
    {0x1010, 0x1010, 0x1010, 0x1010, 0x1010, 0x9010, 0x1090, 0x5010},
    {0x5555, 0x5555, 0xFFFF, 0x4444, 0x5D5D, 0x1111, 0xDDDD, 0xD555},
    {0x5500, 0x5900, 0x7590, 0x5970, 0x7050, 0x7059, 0x7700, 0x5533}};   /* the chords: semitones of half bars 1..4, a nibble each */
static const struct { uint8_t lane; uint16_t on; } KN_MORE[8] = {
    {DV_HATO, 0x4000}, {DV_HATO, 0x0404}, {DV_CLAP, 0x1010}, {DV_CLAP, 0x1000},
    {DV_TOM, 0xE000}, {DV_TOM, 0x8400}, {DV_RIM, 0x2448}, {DV_BELL, 0x1249}};
#define KN_LEN 32u                                     /* steps: 2 bars; the drums 1 */
#define KN_MAX 99u
_Static_assert(KN_LEN <= KV_HALF, "a surprise is one part's own (kids_verse.c)");
static struct {
    uint8_t all;                                       /* who LFO and OCT- are for: everybody, not the track on the keys */
    uint8_t n[NTRK];                                   /* the surprise each part plays, 0 its own loop */
    uint32_t seed[NTRK], sig[NTRK];                    /* sig: the part as left here (kn_sig) */
    struct {
        step_t step[NSTEP];
        motion_store_t mo;
        int16_t len[2], mute;                          /* P_SLEN P_SDIV, P_MUTE */
        uint8_t vlen, stop;                            /* kv.len, its bit of kp.want */
    } was[NTRK];
    step_t buf[KN_LEN];
} kn __attribute__((section(".pool")));
static uint32_t kn_x, kn_go;                           /* the numbers drawn; which rhythm (kn_make) */
static uint32_t kn_rnd(uint32_t n)
{
    kn_x ^= kn_x << 13;
    kn_x ^= kn_x >> 17;
    kn_x ^= kn_x << 5;
    return (kn_x >> 8) % n;
}
static int kw_engine_keys(const track_t *t);           /* kids_set.c */

static uint32_t kn_sig(uint32_t i)
{
    const track_t *t = &trk[i];
    return fnv(steps_sig(t) ^ motion_sig(t), &t->p[P_SLEN], 2u * sizeof t->p[0]) + kv.gen;
}
/* the track's scale (ALL: HAPPY's): its notes as semitones over ROOT -> d, how many */
static uint32_t kn_scale(const track_t *t, uint8_t *d)
{
    uint32_t m = t->p[P_SCALE] ? scale_mask(t) : SCALE_MASK[1], i, n = 0;
    for (i = 0; i < 12u; i++)
        if ((m >> i) & 1u)
            d[n++] = (uint8_t)i;
    return n;
}
static uint32_t kn_place(const uint8_t *d, uint32_t n, uint32_t semi)   /* the scale's note at or under semi 0..11 */
{
    while (--n && d[n] > semi)
        ;
    return n;
}
/* what part i plays on, a place in the scale each half bar -> r. From the bass or the chords before part lim, else the
 * ones drawn */
static void kn_chords(uint32_t i, uint32_t lim, const uint8_t *d, uint32_t n, uint8_t *r)
{
    uint32_t c = KN_T[KN_CHORD][kn_rnd(8)], j, h, s;
    for (h = 0; h < 4u; h++)
        r[h] = (uint8_t)kn_place(d, n, (c >> (4u * h)) & 15u);
    for (j = 0; j < 2u && j < lim; j++) {
        const track_t *t = &trk[j];
        uint32_t some = 0;
        if (j == i || kw_engine_keys(t) || t->p[P_SDIV] != 2)
            continue;
        for (h = 0; h < 4u; h++)
            for (s = 0; s < 8u; s++) {
                const step_t *p = &t->step[(h * 8u + s) % (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP)];
                if (p->time != ST_NOTE || !p->n)
                    continue;
                r[h] = (uint8_t)kn_place(d, n, (uint32_t)(p->note[0] - t->p[P_ROOT] + 120) % 12u);
                some = 1;
                break;
            }
        if (some)
            return;
    }
}
static uint32_t kn_beat(void)                          /* the drums -> kn.buf; the steps */
{
    uint32_t k = KN_T[KN_KICK][kn_go], sn = KN_T[KN_SNARE][kn_rnd(8)], h = KN_T[KN_HAT][kn_rnd(8)];
    uint32_t a = kn_rnd(8), b = kn_rnd(8), s;
    for (s = 0; s < 16u; s++) {
        step_t *p = &kn.buf[s];
#define KN_ON(m, l) ((((m) >> s) & 1u) << (l))
        p->hit = (uint8_t)(KN_ON(k, DV_KICK) | KN_ON(sn, DV_SNARE) | KN_ON(h, DV_HATC) |
                           KN_ON(KN_MORE[a].on, KN_MORE[a].lane) | KN_ON(KN_MORE[b].on, KN_MORE[b].lane));
#undef KN_ON
        if (!p->hit)
            continue;
        p->time = ST_NOTE;
        p->vel = s & 1u ? 64 : 100;
        if (!(s & 3u))
            p->acc = p->hit & (1u << DV_KICK | 1u << DV_SNARE);
    }
    return 16;
}
static uint32_t kn_tune(uint32_t i, uint32_t lim)      /* bass, chords, a tune, the pieces of a sound -> kn.buf */
{
    const track_t *t = &trk[i];
    uint32_t role = i < 2u ? i : KN_TUNE, x0 = 0, s, e, k, n, on, hold;
    int32_t at = 0, at0 = 0, base = t->p[P_ROOT] % 12, q;
    uint8_t d[12], r[4];
    n = kn_scale(t, d);
    kn_chords(i, lim, d, n, r);
    base += (base > 6 ? 48 : 60) + ((int32_t)role - 1) * 12;   /* the bass under C4, the chords round it, the tune over it */
    on = KN_T[role][kn_go];
    hold = kn_rnd(2);
    on |= on << 16;
    for (s = 0; s < KN_LEN; s++) {
        step_t *p = &kn.buf[s];
        uint32_t c = r[s / 8u];
        if (!s)
            x0 = kn_x;
        if (s == 16u) {                                /* bar 2 starts as bar 1 did, and ends another way */
            kn_x = x0;
            at = at0;
        } else if (s == 24u)
            kn_x += s;
        if (!((on >> s) & 1u))
            continue;
        k = kn_rnd(8);
        q = (int32_t)c;
        if (role == KN_BASS)                           /* the chord's own note, now and then its octave or its fifth */
            q += !(s & 7u) || k < 5u ? 0 : k == 5u ? (int32_t)n : k == 6u ? 4 : 0;
        else if (role == KN_TUNE) {
            if (!(s & 7u) || !(on >> (s + 1u))) {      /* a note of the chord, the nearest to the last one; the end: home */
                q += !(on >> (s + 1u)) ? 0 : 2 * (int32_t)(k % 3u);
                while (q - at > (int32_t)n / 2)
                    q -= (int32_t)n;
                while (at - q > (int32_t)n / 2)
                    q += (int32_t)n;
            } else                                     /* a step up or down, a small leap */
                q = at + (k < 3u ? 1 : k < 6u ? -1 : k == 6u ? 2 : -2);
            at = q = clamp(q, -2, (int32_t)n + 2);
        } else if (q > (int32_t)n / 2)
            q -= (int32_t)n;                           /* (high chords an octave down: the hand moves less) */
        p->time = ST_NOTE;
        p->vel = s & 7u ? 92 : 106;
        p->n = role == KN_CHORDS ? 3 : 1;
        for (k = 0; k < p->n; k++, q += 2) {
            uint32_t u = (uint32_t)(q + 24 * (int32_t)n);
            p->note[k] = (uint8_t)(base + d[u % n] + 12 * ((int32_t)(u / n) - 24));
        }
        if (kw_engine_keys(t)) {                       /* pieces: mostly in their order (eng_slice.c SLC_BASE) */
            p->n = 1;
            p->note[0] = (uint8_t)(60 + t->p[P_ROOT] + (int32_t)(kn_rnd(3) ? s / 2u & 7u : kn_rnd(8)));
        }
        for (e = s + 1u; e < KN_LEN && !((on >> e) & 1u); e++)
            if (role == KN_CHORDS || (hold && e < s + 3u))   /* the chords ring until the next one */
                kn.buf[e].time = ST_TIE;
    }
    return KN_LEN;
}

/* part i back to the loop it had */
static void kn_back(uint32_t i)
{
    track_t *t = &trk[i];
    uint32_t f = motion_guard();
    (void)motion_replace_track(t, &kn.was[i].mo);
    memcpy(t->step, kn.was[i].step, sizeof t->step);
    t->p[P_SLEN] = kn.was[i].len[0];
    t->p[P_SDIV] = kn.was[i].len[1];
    kv.len[i] = kn.was[i].vlen;
    kids_part_set(i, !kn.was[i].stop);
    t->p[P_MUTE] = kn.was[i].mute;
    kids_in_step(t);
    motion_unguard(f);
}
static void kn_make(uint32_t i, uint32_t lim)          /* part i: surprise kn.n[i] */
{
    track_t *t = &trk[i];
    uint32_t len, f;
    kn_go = (kn.seed[i] + 3u * kn.n[i]) & 7u;          /* (never the rhythm of the one before: always heard as new) */
    kn_x = (kn.seed[i] + kn.n[i]) * 2654435761u;
    kn_x ^= kn_x >> 15;
    kn_x += !kn_x;
    memset(kn.buf, 0, sizeof kn.buf);
    for (len = 0; len < KN_LEN; len++)
        step_clear(&kn.buf[len]);
    len = drum_track(t) ? kn_beat() : kn_tune(i, lim);
    f = motion_guard();
    if (kv.on && !kv.len[i] && t->p[P_SLEN] <= (int32_t)KV_HALF) {   /* the same in verse and chorus: the other keeps it */
        memcpy(t->step + KV_HALF, t->step, KV_HALF * sizeof t->step[0]);
        kv_motion(i, KV_COPY);
        kv.len[i] = (uint8_t)t->p[P_SLEN];
    }
    kids_loop_wipe(i);
    memcpy(t->step, kn.buf, len * sizeof t->step[0]);
    t->p[P_SDIV] = 2;
    t->p[P_SLEN] = (int16_t)len;
    kids_in_step(t);
    kids_part_set(i, 1);
    motion_unguard(f);
}
/* part i goes by surprises on (or back, d < 0). 0: nothing to go back to */
static int kn_roll(uint32_t i, int32_t d, uint32_t lim)
{
    const track_t *t = &trk[i];
    int same = kn.sig[i] == kn_sig(i);
    if (d < 0 && (!same || !kn.n[i]))
        return 0;
    if (!same || !kn.n[i]) {                           /* the kid's own loop: kept */
        motion_restore(&trk[i]);
        memcpy(kn.was[i].step, t->step, sizeof t->step);
        motion_snapshot_track(&trk[i], &kn.was[i].mo);
        kn.was[i].len[0] = t->p[P_SLEN];
        kn.was[i].len[1] = t->p[P_SDIV];
        kn.was[i].mute = t->p[P_MUTE];
        kn.was[i].vlen = kv.len[i];
        kn.was[i].stop = (kp.want >> i) & 1u;
        if (!same) {
            kn.n[i] = 0;
            kn.seed[i] = rng() ^ fm1_ticks();
        }
    }
    if (d > 0 && kn.n[i] >= KN_MAX)
        kn.seed[i] += 3u;
    else
        kn.n[i] = (uint8_t)clamp(kn.n[i] + d, 0, KN_MAX);
    if (kn.n[i])
        kn_make(i, lim);
    else
        kn_back(i);
    kn.sig[i] = kn_sig(i);
    undo.trk = undo.keep = 0;                          /* (Felucca's undo copy is of an older loop) */
    return 1;
}
/* everybody (all), or the track on the keys */
static void kids_new_go(int32_t d, int all)
{
    static const char *const SAY[4] = {"A NEW BASS", "NEW CHORDS", "A NEW TUNE", "A NEW TUNE"};
    uint32_t i, did = 0, own = 1;
    int had = 0;
    for (i = 0; i < NTRK; i++) {
        if (!all && i != song.sel)
            continue;
        had |= !kids_loop_empty(i) && (!kn.n[i] || kn.sig[i] != kn_sig(i));
        did |= (uint32_t)kn_roll(i, d, all ? i : 2u);
        own &= !kn.n[i];
    }
    ui.force = 1;
    ui_message(!did ? "NOTHING TO TAKE BACK" : d < 0 ? (own ? "YOUR OWN IS BACK" : "THE ONE BEFORE") :
               all ? "A NEW SONG" : drum_track(TSEL) ? "A NEW BEAT" : SAY[song.sel]);
    ui.msg2[0] = 0;
    if (had && d > 0)
        str_cpy(ui.msg2, "[OCT-] GET YOURS BACK", sizeof ui.msg2);
}
/* SAVE held (kids_over.c): every surprise not changed since goes. 0: there is none */
static int kids_new_undo(void)
{
    uint32_t i, did = 0;
    for (i = 0; i < NTRK; i++)
        did |= (uint32_t)kn_roll(i, -(int32_t)KN_MAX, 2);
    if (did)
        ui_message("YOUR OWN IS BACK");
    return (int)did;
}
