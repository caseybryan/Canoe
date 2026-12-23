/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: start over, and the one song it keeps. Included at the end of project.c; the buttons and the screens are
 * kids_over.c and kids_draw.c.
 *
 * Before everything is cleared the song goes into kk.song, packed as a saved one is but in RAM only: nothing in the
 * flash, no storage format of its own, gone at power-off. Bringing it back swaps it with the song made since, so
 * neither is lost. A song with no notes never takes the place of one with notes: starting over twice keeps the song. */
typedef struct {                                       /* what a saved song does not hold, and is put back with it */
    uint32_t kept;                                     /* proj_kept: were there changes not saved? MY SONGS asks then */
    uint32_t from_h[NTRK];                             /* pat_from_h, pat_from, proj_cur: the slots it came from */
    uint8_t from[NTRK], cur;
    uint8_t user[NTRK], mute[NTRK];                    /* the user presets, the drum lanes' mutes */
    int8_t oct;
} kids_more_t;
static struct {
    project_store_t song;
    kids_more_t more;
    uint32_t sig;                                      /* the song just after the last start over or swap (kids_over_undo) */
    uint8_t have;
} kk __attribute__((section(".pool")));

static int kids_song_kept(void) { return kk.have != 0u; }
static int kids_song_empty(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++)
        if (!seq_is_empty(&trk[i]))
            return 0;
    return 1;
}
/* the song now -> d, m; proven to load again. 0: it cannot be kept. Uses proj_scratch */
static int kids_song_copy(project_store_t *d, kids_more_t *m)
{
    uint32_t i;
    project_capture(&proj_scratch);
    if (!proj_pack(d, &proj_scratch) || !proj_import(&proj_scratch, d, sizeof *d))
        return 0;
    m->kept = proj_kept;
    m->cur = proj_cur;
    m->oct = (int8_t)song.octave;
    for (i = 0; i < NTRK; i++) {
        m->from[i] = pat_from[i];
        m->from_h[i] = pat_from_h[i];
        m->user[i] = trk[i].user;
        m->mute[i] = drum_mute[i];
    }
    return 1;
}
static uint32_t proj_cur_slot(void) { return proj_cur; }   /* the place the song came from or went to; 4 up: none */
static int kids_saves_stay(void)                       /* a save is still there after power-off */
{
#if FELUCCA_FLASH
    return flash_ok != 0u;
#else
    return 0;
#endif
}
/* a new song plays HAPPY notes (kids_set.c), so no key sounds wrong: only where nothing is written and no scale was ever
 * picked. A song that has notes stays as it was made */
static void kids_song_tuned(void)
{
    uint32_t i;
    int same = !proj_changed();
    if (!kids_song_empty())
        return;
    for (i = 0; i < NTRK; i++)
        if (trk[i].p[P_SCALE] || trk[i].p[P_QUANT])
            return;
    kids_notes_put(0);
    if (same)
        proj_kept_now();                               /* (nothing of the kid's to save) */
}
static void kids_song_first(void)                      /* power-on: .. and nothing to write to the flash either */
{
    int same = autosave_sig() == as.saved;
    kids_song_tuned();
    if (same)
        as.saved = as.seen = autosave_sig();
}
/* START OVER, YES: everything as at the first power-on (project_new). 0: refused, nothing changed */
static int kids_song_new(void)
{
    mom_restore();                                     /* (LFO held: its knobs go back first) */
    if (!kk.have || !kids_song_empty()) {
        proj_wire_gen++;                               /* (by way of proj_wire: a refusal leaves the kept song alone) */
        if (!kids_song_copy(&proj_wire, &kk.more))
            return 0;
        kk.song = proj_wire;
        kk.have = 1;
    }
    if (project_new())
        return 0;
    song.octave = 0;
    kids_song_tuned();
    kk.sig = autosave_sig();
    return 1;
}
/* the kept song back; the one it replaces is kept instead, unless it has no notes. 0: refused, nothing changed */
static int kids_song_back(void)
{
    kids_more_t now, was = kk.more;
    int keep = !kids_song_empty();
    uint32_t i;
    mom_restore();
    if (!kk.have)
        return 0;
    if (keep) {
        proj_wire_gen++;
        if (!kids_song_copy(&proj_wire, &now))
            return 0;
    }
    if (!proj_import(&proj_scratch, &kk.song, sizeof kk.song) || project_restore_runtime(&proj_scratch))
        return 0;
    proj_kept = was.kept;
    proj_cur = was.cur;
    song.octave = was.oct;
    for (i = 0; i < NTRK; i++) {
        pat_from[i] = was.from[i];
        pat_from_h[i] = was.from_h[i];
        trk[i].user = was.user[i];
        drum_mute[i] = was.mute[i];
    }
    if (keep) {
        kk.song = proj_wire;
        kk.more = now;
    }
    kk.have = (uint8_t)keep;
    kk.sig = autosave_sig();
    return 1;
}
/* nothing changed since the last start over or swap */
static int kids_song_same(void) { return kk.have && autosave_sig() == kk.sig; }

/* a song's verse and chorus (kids_verse.c) in the project: chain.rsv and motion.rsv, 0 in every project before and read by
 * no other firmware, which plays the part that was playing. chain.rsv: the other part's LEN, 6 bits a track; motion.rsv:
 * bit 0 the part playing, 1..4 the parts stopped in it, 5..8 in the other one, 9..15 KV_MARK */
#define KV_MARK 0x55u
static void kids_verse_put(project_t *p)
{
    uint32_t i, v = 0, m = kv.cur | (kp.want & 15u) << 1 | (kv.out & 15u) << 5 | KV_MARK << 9;
    if (!kv.on)
        return;
    for (i = 0; i < NTRK; i++)
        v |= (kv_own(i) ? (uint32_t)kv.len[i] : 0u) << (6u * i);
    for (i = 0; i < 3u; i++)
        p->chain.rsv[i] = (uint8_t)(v >> (8u * i));
    p->motion.rsv[0] = (uint8_t)m;
    p->motion.rsv[1] = (uint8_t)(m >> 8);
}
static void kids_verse_get(project_t *p)               /* IRQs off; p's bytes are 0 again after it */
{
    uint32_t i, v = p->chain.rsv[0] | (uint32_t)p->chain.rsv[1] << 8 | (uint32_t)p->chain.rsv[2] << 16;
    uint32_t m = p->motion.rsv[0] | (uint32_t)p->motion.rsv[1] << 8;
    uint8_t gen = kv.gen;
    kids_verse_none();
    kv.gen = kv.seen = gen;
    memset(p->chain.rsv, 0, sizeof p->chain.rsv);
    memset(p->motion.rsv, 0, sizeof p->motion.rsv);
    if (m >> 9 != KV_MARK)
        return;
    for (i = 0; i < NTRK; i++) {
        uint32_t n = (v >> (6u * i)) & 63u;
        kv.len[i] = (uint8_t)(n <= KV_HALF && p->t[i].p[P_SLEN] <= (int32_t)KV_HALF ? n : 0u);
    }
    kv.cur = kv.want = (uint8_t)(m & 1u);
    kp.want = kp.out = (uint8_t)((m >> 1) & 15u);
    kv.out = (uint8_t)((m >> 5) & 15u);
    kv.on = 1;
}
/* autosave_sig: the verse, then the chorus, whichever plays, so a jump alone is no change to save */
static uint32_t kids_verse_sig(uint32_t h)
{
    uint32_t i, s;
    uint8_t b[2] = {kv.cur ? kv.out : kp.want, kv.cur ? kp.want : kv.out};
    for (i = 0; i < NTRK; i++) {
        uint8_t n = (uint8_t)kids_verse_len(i, 1), own = (uint8_t)kv_own(i);
        h = as_mix(as_mix(h, &n, 1), &own, 1);
        for (s = 0; s <= own; s++)
            h = as_mix(h, kids_verse_steps(i, s), (own ? KV_HALF : NSTEP) * sizeof(step_t));
    }
    h = as_mix(as_mix(h, &motion.count, 1), &motion.on, 1);
    for (i = 0; i < motion.count; i++) {
        motion_event_t e = motion.event[i];
        if (kv.cur && kv_own(e.place >> 6))
            e.place ^= KV_HALF;
        h = as_mix(h, &e, sizeof e);
    }
    return as_mix(h, b, sizeof b);
}
