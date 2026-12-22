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
