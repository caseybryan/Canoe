/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: what the HOME tiles open, in plain words. Included by kids.c; kids_set_draw.c draws these.
 *   SAVE       four places with pictures. SELECT the place, KNOB 1 the song's picture, OCT+ (or SAVE again) saves; over
 *              another song it asks first. SAVE tapped on the band screen opens it too
 *   MY SONGS   the same four, OCT+ opens one; it asks when the song now has changes that are not saved
 *   SPEED      KNOB 1 the speed, KNOB 2 BOUNCE (swing)
 *   NOTES      KNOB 1 the notes the band plays: HAPPY, SAD .., for every track together
 *   LOUDNESS   KNOB 1..4 the four tracks, in the band's order
 *   STOP AND GO   GLO on the band screen or the drum grid, not a tile: four columns, one a part, and the keys under each (four
 *              white ones and the black ones among them) stop it and start it again, on the next beat (kids_seq.c kp).
 *              KNOB 1..4 too: right plays, left stops. OCT+ everything plays, OCT- or HOME back; GLO again: the next one
 *   VERSE AND CHORUS   the keys' left half is the VERSE, the right one the CHORUS: a jump there on the next bar
 *              (kids_verse.c). The first jump makes the chorus, a copy of the verse to change. A knob too: left, right.
 *              OCT+ asks and makes the other part like this one again. GLO again: STOP AND GO. EDIT on the two: the mixer
 *   SURPRISE ME   LFO on the band screen or the drum grid: kids_new.c. EDIT there is Felucca's LFO page
 *   BEAT FILL   ARP tapped there: kids_fill.c. EDIT there is Felucca's ARP page
 *   SILLY VOICES   FX tapped there, not a tile: KNOB 1 (or FX again) the voice of a part's sound, SELECT the part; the keys play
 *              it (kids_silly.c). EDIT there is Felucca's FX page
 *   COPY ME   ENV tapped there: kids_copy.c. EDIT there is Felucca's ENV page
 *   EDIT on SPEED and LOUDNESS is Felucca's CLOCK and MIXER (another machine's clock, left and right). HOME tapped on the
 *   band screen opens LOUDNESS; SAVE on the drum grid opens SAVE.
 *   On SPEED, NOTES, LOUDNESS and SILLY VOICES OCT+ keeps, OCT- puts back what was there; HOME, or any other button, keeps.
 * A song's picture is its name: "ROCKET" is Felucca's project name, so nothing new is stored and an editor shows it too.
 * A song with another name keeps it, under the MY SONGS picture.
 * NOTES is Felucca's SCALE with QNT SEQ: the keys and the loops already made go onto the scale as they play; the loops
 * themselves are not changed, so another choice (or ALL) brings every note back. */
enum { KW_OFF, KW_SAVE, KW_SONGS, KW_SPEED, KW_NOTES, KW_LOUD, KW_SILLY, KW_PARTS, KW_VERSE, KW_NEW, KW_FILL, KW_COPY };
#define KW_PICS 8u
#define KW_OWN 255u                                    /* a name that is no picture's */
#define KW_NOTES_N 7u
static const char *const KW_PIC[KW_PICS] = {"CAT", "ROCKET", "STAR", "HEART", "SUN", "RAIN", "GHOST", "MOON"};
/* params.c N_SCALE; the last: every note, no scale */
static const struct { const char *name, *say; uint8_t scale, pic; } KW_SCL[KW_NOTES_N] = {
    {"HAPPY", "SUNNY AND BRIGHT", 1, 4}, {"SAD", "A RAINY DAY", 2, 5}, {"EASY", "JUST 5 NOTES", 5, 3},
    {"COOL", "THE BLUES", 12, 7}, {"SPOOKY", "LIKE A GHOST", 7, 6}, {"SPACE", "FLOATING AWAY", 13, 1},
    {"ALL", "EVERY NOTE THERE IS", 0, 2}};
static struct {
    uint8_t open;                                      /* KW_* */
    uint8_t ask;                                       /* SAVE, MY SONGS, VERSE AND CHORUS: the question is up */
    uint8_t slot, pic;                                 /* the place picked; the picture the song is saved with */
    uint8_t wait;                                      /* SAVE while it plays: stopping first */
    uint8_t btn;                                       /* SAVE went down here: it acts when let go */
    uint8_t sel0;                                      /* NOTES: the track the keys played before */
    uint8_t used[4], pics[4];                          /* the places */
    char name[4][13];
    int16_t was[NTRK][4];                              /* OCT-: SPEED [0][0..1], NOTES root scale quant, LOUDNESS level mute; */
                                                       /* [3] SILLY VOICES */
} kw __attribute__((section(".pool")));

static int kids_set_on(void) { return kw.open != KW_OFF; }
/* .. VERSE AND CHORUS, SURPRISE ME: the keys are the screen's: song.grid 2, silent; COPY ME 4, its pads */
static int kids_parts_on(void) { return kw.open < KW_PARTS ? 0 : kw.open == KW_COPY ? 4 : 2; }
static uint32_t kw_pic_of(const char *n)
{
    uint32_t i;
    for (i = 0; i < KW_PICS && !str_eq(n, KW_PIC[i]); i++)
        ;
    return i < KW_PICS ? i : KW_OWN;
}
static void kw_read(void)                              /* the four places */
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        kw.used[i] = project_name(i, kw.name[i]) != 0;
        kw.pics[i] = (uint8_t)kw_pic_of(kw.name[i]);
    }
}
static int kw_engine_keys(const track_t *t)            /* drums, the pieces of a sound: their keys are no scale's */
{
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    return e->keys && e->keys(t, 0) >= 0;
}
/* the track whose notes the screen shows: the one on the keys, else the first with notes; NTRK none */
static uint32_t kw_note_trk(void)
{
    uint32_t i;
    if (!kw_engine_keys(TSEL))
        return song.sel;
    for (i = NTRK; i-- && kw_engine_keys(&trk[i]);)
        ;
    return i < NTRK ? i : NTRK;
}
/* the choice every track with notes has; KW_NOTES_N: something else (set on Felucca's own page, or an older song) */
static uint32_t kw_notes_now(void)
{
    uint32_t i, n = KW_NOTES_N, k;
    int32_t root = -1;
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        if (kw_engine_keys(t))
            continue;
        for (k = 0; k < KW_NOTES_N && KW_SCL[k].scale != t->p[P_SCALE]; k++)
            ;
        if (k == KW_NOTES_N - 1u ? 0 : t->p[P_QUANT] != QN_SEQ)
            return KW_NOTES_N;
        if (k >= KW_NOTES_N || (n < KW_NOTES_N && n != k) || (root >= 0 && root != t->p[P_ROOT] && k != KW_NOTES_N - 1u))
            return KW_NOTES_N;
        n = k;
        root = t->p[P_ROOT];
    }
    return n;
}
/* choice n on every track (drums too: they do not hear it, but a tune put there later does) */
static void kids_notes_put(uint32_t n)
{
    uint32_t i, from = kw_note_trk(), f = motion_guard();
    int16_t root = from < NTRK ? trk[from].p[P_ROOT] : 0;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        t->p[P_SCALE] = KW_SCL[n].scale;
        t->p[P_QUANT] = KW_SCL[n].scale ? QN_SEQ : QN_OFF;
        if (!kw_engine_keys(t))                        /* (SLICE counts its pieces from ROOT) */
            t->p[P_ROOT] = root;
    }
    motion_unguard(f);
}

static void kids_set_close(void)
{
    if (kw.open == KW_NOTES && song.sel != kw.sel0)
        track_select(kw.sel0);
    kw.open = KW_OFF;
    kw.wait = kw.btn = 0;
    ui.force = 1;
}
static void kids_set_open(uint32_t what)
{
    uint32_t i, j;
    kw.ask = kw.wait = kw.btn = 0;
    kw.sel0 = (uint8_t)song.sel;
    if (what <= KW_SONGS) {
        char b[13];
        kw_read();
        for (i = 0; i < 4u && !kw.used[i]; i++)
            ;
        if (what == KW_SONGS && i == 4u) {
            ui_message("NO SAVED SONGS YET");
            return;
        }
        if (what == KW_SAVE)                           /* the first free place */
            for (i = 0; i < 4u && kw.used[i]; i++)
                ;
        j = proj_cur_slot();                           /* the song's own place comes first */
        kw.slot = (uint8_t)(j < 4u && kw.used[j] ? j : i & 3u);
        project_cur_name(b);
        kw.pic = (uint8_t)kw_pic_of(b);
        if (!b[0])                                     /* no name yet: a picture no saved song has */
            for (kw.pic = 0, i = 0; i < 4u; i++)
                if (kw.used[i] && kw.pics[i] == kw.pic) {
                    kw.pic++;
                    i = (uint32_t)-1;
                }
    } else if (what == KW_NOTES) {
        if ((i = kw_note_trk()) >= NTRK) {
            ui_message("DRUMS HAVE NO NOTES");
            return;
        }
        if (i != song.sel)                             /* (drums on the keys: a track that has notes, meanwhile) */
            track_select(i);
    }
    for (i = 0; i < NTRK; i++) {
        kw.was[i][0] = what == KW_SPEED ? song.g[G_BPM] : what == KW_NOTES ? trk[i].p[P_ROOT] : trk[i].p[P_LEVEL];
        kw.was[i][1] = what == KW_SPEED ? song.g[G_SWING] : what == KW_NOTES ? trk[i].p[P_SCALE] : trk[i].p[P_MUTE];
        kw.was[i][2] = trk[i].p[P_QUANT];
        kw.was[i][3] = trk[i].p[P_ED_FX];
    }
    if (ui.menu)
        menu_close();
    go_home();
    kw.open = (uint8_t)what;
    ui.msg_t = 0;
    ui.msg2[0] = 0;
    ui.force = 1;
}
static void kw_put_back(void)
{
    uint32_t i, f = motion_guard();
    for (i = 0; i < NTRK; i++) {
        if (kw.open == KW_SPEED) {
            song.g[G_BPM] = kw.was[0][0];
            song.g[G_SWING] = kw.was[0][1];
        } else if (kw.open == KW_SILLY)
            trk[i].p[P_ED_FX] = kw.was[i][3];
        else {
            trk[i].p[kw.open == KW_NOTES ? P_ROOT : P_LEVEL] = kw.was[i][0];
            trk[i].p[kw.open == KW_NOTES ? P_SCALE : P_MUTE] = kw.was[i][1];
            if (kw.open == KW_NOTES)
                trk[i].p[P_QUANT] = kw.was[i][2];
        }
    }
    motion_unguard(f);
}
/* HOME tapped on the band screen (ui.c home_tap): LOUDNESS, where Felucca has its mixer. 1: done here */
static int kids_home_tap(void)
{
    if (!kids_band())
        return 0;
    kids_set_open(KW_LOUD);
    return 1;
}
/* SAVE tapped on the band screen or the drum grid (ui_input.c). 1: done here */
static int kids_save_tap(void)
{
    if (!kids_main())
        return 0;
    kids_set_open(KW_SAVE);
    return 1;
}

/* GLO tapped there (ui_input.c page_tap). 1: done here */
static int kids_parts_tap(void)
{
    if (!kids_main())
        return 0;
    kids_set_open(KW_PARTS);
    song.grid = (uint8_t)keys_mode();                  /* (the keys are silent from now on) */
    ui_message("KEYS STOP AND START");
    return 1;
}
/* FX tapped there: SILLY VOICES. 1: done here */
static int kids_silly_tap(void)
{
    if (!kids_main())
        return 0;
    kids_set_open(KW_SILLY);
    return 1;
}
/* LFO tapped there: SURPRISE ME. 1: done here */
static int kids_new_tap(void)
{
    if (!kids_main())
        return 0;
    if (chain_busy() || kv.want != kv.cur) {
        ui_message(chain_busy() ? "PRESS PLAY TO STOP" : "WAIT FOR THE JUMP");
        return 1;
    }
    kids_set_open(KW_NEW);
    song.grid = (uint8_t)keys_mode();
    kn.all = (uint8_t)kids_song_empty();
    kids_new_go(1, kn.all);
    if (!song.playing && !seq_counting())
        transport_req = 1;
    return 1;
}
/* key k's white key, from the left; a black key goes with the white one on its left */
static uint32_t kids_white_key(uint32_t k)
{
    uint32_t i, n = 0;
    for (i = 0; i < k; i++)
        n += !key_black(i);
    return n - (uint32_t)key_black(k);
}
/* the column it is under, 0..3: four white keys each */
static uint32_t kids_part_key(uint32_t k) { return (kids_white_key(k) / 4u) & 3u; }
static int kids_fill_lit(uint32_t k);                  /* kids_fill.c */
static uint32_t kids_copy_leds(uint32_t *br, uint32_t *glow);   /* kids_copy.c */
static void kids_copy_run(uint32_t notes, int32_t turn);
static void kids_copy_new(void);
static void kids_copy_again(void);
static const char *kids_next_hint(void);
/* the keys: lit it plays, breathing (*br) it waits for the beat, glowing (*glow) stopped, dark no loop there */
static uint32_t kids_parts_leds(uint32_t *br, uint32_t *glow)
{
    uint32_t k, lit = 0, b = 0, g = 0, wait = song.playing ? kp.want ^ kp.out : 0u;
    for (k = 0; k < 27u && kw.open != KW_COPY; k++) {
        uint32_t c = kids_nth(kids_part_key(k));
        if (kw.open == KW_VERSE) {                     /* the part that plays, the one that waits, the other */
            c = kids_part_key(k) / 2u;
            if (c == kv.cur)
                lit |= 1u << k;
            else if (c == kv.want)
                b |= 1u << k;
            else
                g |= 1u << k;
            continue;
        }
        if (kw.open == KW_NEW) {                       /* who LFO is for */
            *(kn.all || c == song.sel ? &lit : &g) |= 1u << k;
            continue;
        }
        if (kw.open == KW_FILL) {                      /* the ones held */
            *(kids_fill_lit(k) ? &lit : &g) |= 1u << k;
            continue;
        }
        if (kids_loop_empty(c))
            continue;
        if ((wait >> c) & 1u)
            b |= 1u << k;
        else if (kids_part_on(c))
            lit |= 1u << k;
        else
            g |= 1u << k;
    }
    if (kw.open == KW_COPY)
        lit = kids_copy_leds(&b, &g);
    if (br)
        *br = b;
    if (glow)
        *glow = g;
    return lit;
}
/* VERSE AND CHORUS: part s from the next bar on (stopped: now) */
static const char *const KV_NAME[2] = {"VERSE", "CHORUS"};
static void kids_verse_go(uint32_t s)
{
    uint32_t f;
    int made = kv.on;
    if (!made && s && kids_song_empty()) {
        ui_message("MAKE A LOOP FIRST");
        return;
    }
    if (chain_busy()) {
        ui_message("PRESS PLAY TO STOP");
        return;
    }
    f = motion_guard();
    kv.want = (uint8_t)s;
    if (!song.playing && s != kv.cur)
        kids_verse_flip();
    motion_unguard(f);
    if (!made && s)
        ui_message("NOW CHANGE THE CHORUS");
}
/* the other part is a copy of this one from its next jump on (kv.len 0), with the same parts stopped */
static void kids_verse_same(void)
{
    uint32_t i, j, f = motion_guard();
    for (i = 0; i < NTRK; i++) {
        if (!kv_own(i))
            continue;
        for (j = KV_HALF; j < NSTEP; j++)
            step_clear(&trk[i].step[j]);
        kv_motion(i, KV_DROP);
    }
    memset(kv.len, 0, sizeof kv.len);
    kv.out = kp.want;
    motion_unguard(f);
}
/* each pass, first (ui_input.c): after a jump the undo copy and the held grid keys are the other part's */
static void kids_verse_poll(void)
{
    if (kv.seen == kv.gen)
        return;
    kv.seen = kv.gen;
    undo.trk = undo.keep = 0;
    ui.plk_rm = 0;
    ui.force = 1;
}
static void kids_parts_input(uint32_t notes, const int32_t *k)
{
    uint32_t i, j, was = 0, now = 0;
    for (j = 0; j < 27u; j++) {                        /* (more keys of one column at once are one press) */
        uint32_t b = 1u << kids_part_key(j);
        if ((notes >> j) & 1u)
            now |= b;
        else if ((fm1_in.notes >> j) & 1u)
            was |= b;
    }
    now &= ~was;
    if (kw.open == KW_VERSE) {
        int32_t s = k[0] + k[1] + k[2] + k[3];
        if (now || s)
            kids_verse_go(now ? now > 3u : s > 0);
        return;
    }
    for (i = 0; i < 4u; i++) {
        uint32_t c = kids_nth(i);
        if (!((now >> i) & 1u) && !k[i])
            continue;
        if (kw.open == KW_NEW) {
            kn.all = 0;
            track_select(c);
            kids_new_go(k[i] < 0 ? -1 : 1, 0);
            continue;
        }
        if (kids_loop_empty(c))
            ui_message("NO LOOP THERE YET");
        else
            kids_part_set(c, k[i] ? k[i] > 0 : !kids_part_on(c));
    }
}

static void kw_say(const char *a, const char *b)       /* a then b in the header */
{
    char m[sizeof ui.msg];
    str_cpy(m, a, sizeof m);
    str_cpy(m + str_len(m), b, sizeof m - str_len(m));
    ui.msg2[0] = 0;
    ui_message(m);
}
static void kw_save_now(void)
{
    int rc = project_save_as(kw.slot, kw.pic < KW_PICS ? KW_PIC[kw.pic] : 0);
    if (rc) {
        ui_message("IT DID NOT SAVE");
        kw.ask = 0;
        ui.force = 1;
        return;
    }
    kids_set_close();
    kw_say(kw.pic < KW_PICS ? KW_PIC[kw.pic] : "SONG", kids_saves_stay() ? " IS SAVED" : " KEPT TILL OFF");
}
static void kw_load_now(void)
{
    uint32_t p;
    project_load(kw.slot);
    if (proj_cur_slot() != kw.slot) {                  /* (refused: the song as it was) */
        ui_message("IT DID NOT OPEN");
        kw.ask = 0;
        ui.force = 1;
        return;
    }
    p = kw.pics[kw.slot];
    kids_set_close();
    go_home();
    kw_say("HERE IS ", p < KW_PICS ? KW_PIC[p] : "YOUR SONG");
}
static void kw_yes(void)                               /* OCT+ */
{
    ui.force = 1;
    if (kw.open > KW_SONGS) {
        kids_set_close();
        return;
    }
    if (!kw.ask) {
        kw_read();                                     /* (a computer may have put a song there meanwhile) */
        if (kw.open == KW_SONGS && !kw.used[kw.slot]) {
            ui_message("NOTHING HERE YET");
            return;
        }
        if (kw.open == KW_SAVE ? kw.used[kw.slot] && proj_cur_slot() != kw.slot : proj_changed()) {
            kw.ask = 1;
            return;
        }
    }
    if (kw.open == KW_SONGS)
        kw_load_now();
    else if (transport_busy()) {                       /* saving needs the band to be still: it stops, then saves */
        transport_req = 2;
        kw.wait = 1;
    } else
        kw_save_now();
}

/* each pass, before the loop screen's buttons and Felucca's (ui_input.c). 1: taken, nothing else reads them */
static int kids_set_input(uint32_t pressed, uint32_t notes, uint32_t now)
{
#define KP(b) ((pressed >> panel.btn[b]) & 1u)
    int32_t k[4], s;
    uint32_t i, n;
    if (kw.open == KW_OFF)
        return 0;
    if (ui.menu || ui.confirm || ui.uboot || name_on() || !ui.home || ui.ml.on || klu.open || kids_snd_on() ||
        (kw.open == KW_NOTES && kw_engine_keys(TSEL))) {   /* (the editor opened something, or went elsewhere) */
        if (kw.open == KW_NOTES)
            kw.sel0 = (uint8_t)song.sel;
        kids_set_close();
        return 0;
    }
    if (kw.wait) {
        if (!transport_busy()) {
            kw.wait = 0;
            kw_save_now();
        }
        enc_drop();
        return kids_taken(now);
    }
    for (i = 0; i < 4u; i++)
        k[i] = panel_enc(EN_K1 + i);
    s = panel_enc(EN_SELECT) + panel_enc(EN_ALGO) + panel_enc(EN_PRESET);
    enc_drop();
    if (kw.open <= KW_SONGS && !kw.ask) {
        s += k[1] + k[2] + k[3] + (kw.open == KW_SONGS ? k[0] : 0);
        kw.slot = (uint8_t)clamp((int32_t)kw.slot + s, 0, 3);
        if (kw.open == KW_SAVE && k[0])
            kw.pic = (uint8_t)(kw.pic == KW_OWN ? (k[0] > 0 ? 0 : (int32_t)KW_PICS - 1)
                                                : clamp((int32_t)kw.pic + k[0], 0, (int32_t)KW_PICS - 1));
    } else if (kw.open == KW_SPEED) {
        s += k[0];
        if (s && !song.g[G_CLOCK])
            song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + accel(EN_K1, s, 200), GP[G_BPM].min, GP[G_BPM].max);
        if (k[1])
            song.g[G_SWING] = (int16_t)clamp(song.g[G_SWING] + accel(EN_K2, k[1], 100), GP[G_SWING].min, GP[G_SWING].max);
    } else if (kw.open == KW_NOTES) {
        s += k[0] + k[1] + k[2] + k[3];
        if (s) {
            n = kw_notes_now();
            kids_notes_put(n >= KW_NOTES_N ? 0u : (uint32_t)clamp((int32_t)n + s, 0, (int32_t)KW_NOTES_N - 1));
        }
    } else if (kw.open == KW_SILLY) {
        n = silly_of(TSEL);
        if (s)
            track_select(kids_nth((uint32_t)clamp((int32_t)kids_nth_of(song.sel) + s, 0, NTRK - 1)));
        else if (KP(B_FX) || (s = k[0] + k[1] + k[2] + k[3]) != 0)   /* (FX: round and round) */
            TSEL->p[P_ED_FX] = (int16_t)(s ? clamp((int32_t)n + s, 0, SV_N - 1) : (int32_t)((n + 1u) % SV_N));
    } else if (kw.open == KW_COPY)
        kids_copy_run(notes, s + k[0] + k[1] + k[2] + k[3]);
    else if (kw.open >= KW_PARTS) {
        if (!kw.ask && kw.open != KW_FILL) {           /* (BEAT FILL's keys: kids_fill_poll) */
            k[0] += kw.open == KW_VERSE ? s : 0;
            if (kw.open == KW_NEW && s) {              /* DRUMS BASS CHORDS TUNE, everybody */
                for (n = 0; n < NTRK && (kn.all || kids_nth(n) != song.sel); n++)
                    ;
                n = (uint32_t)clamp((int32_t)n + s, 0, NTRK);
                kn.all = n == NTRK;
                if (n < NTRK)
                    track_select(kids_nth(n));
                ui.force = 1;
            }
            kids_parts_input(notes, k);
        }
    } else if (kw.open == KW_LOUD) {
        for (i = 0; i < 4u; i++) {
            track_t *t = &trk[kids_nth(i)];
            if (!k[i])
                continue;
            if (t->p[P_MUTE] && k[i] > 0)              /* QUIET: turned up, it is heard again */
                t->p[P_MUTE] = 0;
            t->p[P_LEVEL] = (int16_t)clamp(t->p[P_LEVEL] + accel(EN_K1 + i, k[i], 127), 0, 127);
            motion_capture(t, P_LEVEL, t->p[P_LEVEL]);
        }
    }
    if (kw.btn && !((fm1_in.buttons >> panel.btn[B_SAVE]) & 1u)) {   /* SAVE pressed again: as OCT+ (let go: HOME may */
        kw.btn = 0;                                    /* join it for a start over) */
        kw_yes();
        return kids_taken(now);
    }
    if (kw.open == KW_COPY && (KP(B_PLAY) || KP(B_ENV)))
        kids_copy_new();
    else if (kw.open == KW_COPY && KP(B_OCTUP))
        kids_copy_again();
    else if (KP(B_PLAY))
        transport_req = song.playing || seq_counting() ? 2u : 1u;
    else if (KP(B_OCTUP) && kw.open == KW_PARTS) {
        for (i = 0; i < NTRK; i++)
            kids_part_set(i, 1);
        ui_message("EVERYBODY PLAYS");
    } else if (KP(B_OCTUP) && kw.open == KW_VERSE) {
        ui.force = 1;
        if (kw.ask) {
            kw.ask = 0;
            kids_verse_same();
            ui_message("NOW THEY ARE THE SAME");
        } else if (kv.on && kv.want == kv.cur)
            kw.ask = 1;
        else
            ui_message(kv.on ? "WAIT FOR THE JUMP" : "NO CHORUS YET");
    } else if (kw.open == KW_NEW && (KP(B_OCTDN) || KP(B_LFO)))
        kids_new_go(KP(B_LFO) ? 1 : -1, kn.all);
    else if (KP(B_OCTUP)) {
        int made = kw.open == KW_NEW;
        kw_yes();
        if (made)
            ui_message(kids_next_hint());
    } else if (KP(B_OCTDN)) {
        if (kw.ask) {
            kw.ask = 0;
            ui.force = 1;
        } else {
            if (kw.open > KW_SONGS && kw.open < KW_PARTS)
                kw_put_back();
            kids_set_close();
        }
    } else if (KP(B_HOME))
        kids_set_close();
    else if (KP(B_SAVE)) {
        if (kw.open == KW_SAVE)
            kw.btn = 1;
        else
            kids_set_open(KW_SAVE);
    } else if (KP(B_GLO) && kw.open >= KW_PARTS) {     /* the two take turns */
        kids_set_open(kw.open == KW_PARTS ? KW_VERSE : KW_PARTS);
    } else if (KP(B_EDIT) && (kw.open == KW_SPEED || kw.open >= KW_LOUD)) {
        int mix = kw.open != KW_SPEED, fam = kw.open == KW_NEW ? FAM_LFO : kw.open == KW_FILL ? FAM_ARP : kw.open == KW_COPY ? FAM_ENV :
                                                 kw.open == KW_SILLY ? FAM_FX : 0;
        kids_set_close();                              /* for grown-ups: Felucca's CLOCK, MIXER, LFO, ARP, ENV, FX */
        if (fam) {
            open_family((uint32_t)fam);
            return kids_taken(now);
        }
        ui.fam_last[FAM_TRK] = 0;
        open_family(FAM_TRK);
        if (!mix)
            open_family(FAM_TRK);
    } else if (KP(B_FX) && kw.open == KW_SILLY) {
        ;                                              /* (the next voice, above) */
    } else if (KP(B_ARP) && kw.open >= KW_PARTS && kw.open != KW_COPY && !kw.ask) {
        ;                                              /* (a roll, or BEAT FILL: kids_fill_poll) */
    } else if (pressed) {                              /* any other button does what it always does */
        kids_set_close();
        return 0;
    }
    return kids_taken(now);
#undef KP
}
