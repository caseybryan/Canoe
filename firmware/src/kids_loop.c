/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: REC makes a loop. Included by kids.c. One press of REC, on any page, records the track on the keys: 4 3 2 1,
 * play, and after one time round the recording turns itself off and the loop plays on (kids_seq.c keeps the time;
 * kids_draw.c draws it). The loop screen is over the page from REC until it is let go of:
 *   counting (or waiting for the loop to come round)
 *              KNOB 1   how long the loop is: SHORT MEDIUM LONG (1, 2, 4 bars)
 *              REC      stops it, nothing changed; REC still held from the start: the old loop goes, a new one begins
 *   recording  REC      done early
 *   after it   REC      again, adding on top      OCT-  takes it back      OCT+  keeps it
 *              SELECT   keeps it, the next track (the band screen)
 *   always     PLAY     stops / plays             HOME  the band screen
 * A song with a chorus (kids_verse.c): the loop is the part's that plays, but a LONG one is the same in both.
 * The keys play all along. Felucca's step recording is still there for grown-ups (SEQ held + REC). */
static struct {
    uint8_t open;                                      /* the loop screen is up */
    uint8_t shown;                                     /* the KL_* the last pass saw */
    uint8_t fresh;                                     /* REC held wiped the loop: stopping brings it back */
    uint32_t t0;                                       /* fm1_ms of the REC press that opened it, while held (0: let go) */
    uint8_t bars;                                      /* what an empty track gets (not the drums: 1) */
    uint8_t vlen, vout;                                /* a song with a chorus: kv.len of the track, kv.out, before REC */
} klu __attribute__((section(".pool")));
#define KLU_HOLD 700u                                  /* ms, as HOME's hold */

static int name_on(void);
/* a part that plays when the band does: not stopped (kids_seq.c kp), not QUIET */
static int kids_part_on(uint32_t c) { return !((kp.want >> c) & 1u) && !trk[c].p[P_MUTE]; }
static void kids_part_set(uint32_t c, int on)
{
    uint32_t f = motion_guard();
    if (on) {
        trk[c].p[P_MUTE] = 0;
        kp.want &= (uint8_t)~(1u << c);
    } else
        kp.want |= (uint8_t)(1u << c);
    if (!song.playing)
        kp.out = kp.want;
    motion_unguard(f);
}
static int kids_loop_on(void) { return klu.open != 0u; }
static int kids_loop_empty(uint32_t i) { return kids_verse_empty(i, kv.cur); }   /* in the part that plays */

/* a song with a chorus: may track i's loop be `bars` long? A LONG one is both parts' (kids_verse.c), so only where that
 * takes nothing away: the other part's is the same, or empty */
static int kids_len_ok(uint32_t i, uint32_t bars)
{
    return bars * 16u <= KV_HALF || !kv_own(i) || kids_verse_empty(i, !kv.cur) ||
           (kv.len[i] == trk[i].p[P_SLEN] && !memcmp(trk[i].step, trk[i].step + KV_HALF, KV_HALF * sizeof(step_t)));
}

/* playing: track t in the bar the band is in (its length changed) */
static void kids_in_step(track_t *t)
{
    uint32_t f = motion_guard(), len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
    if (song.playing && t->p[P_SDIV] == 2 && t->seq_pos < 0x7FFFFFFFu && len % 16u == 0u) {
        t->seq_idx = (uint16_t)(((kl.bar & 3u) * 16u + (t->seq_idx & 15u)) % len);
        t->nd_early = ND_NONE;                         /* (the next step is another one) */
        t->nd_fired = 0;
        t->rskip_n = 0;
    }
    motion_unguard(f);
}
/* track t's loop is `bars` bars from now. Longer: the new bars repeat what is there, unless they hold something (they
 * were there before a shorter length). While it plays it stays in step with the band */
static void kids_len_set(track_t *t, uint32_t bars)
{
    uint32_t old = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), len = bars * 16u, i, f;
    int empty = 1;
    f = motion_guard();
    if (len > KV_HALF && kv_own(trk_index(t))) {       /* (kids_len_ok) now it is both parts' */
        if (kids_verse_empty(trk_index(t), !kv.cur))
            kv.out |= (uint8_t)(1u << trk_index(t));   /* the other one had none: it stays silent there */
        for (i = KV_HALF; i < NSTEP; i++)
            step_clear(&t->step[i]);
        kv_motion(trk_index(t), KV_DROP);
        kv.len[trk_index(t)] = 0;
    }
    motion_unguard(f);
    for (i = old; i < len; i++)
        empty &= t->step[i].time == ST_REST || (!t->step[i].n && !t->step[i].hit);
    f = motion_guard();
    if (empty)
        for (i = old; i < len; i++)
            t->step[i] = t->step[i % old];
    t->p[P_SLEN] = (int16_t)len;
    if (old % 16u)
        t->seq_idx = (uint16_t)clk_step;               /* (a grown-up's odd length: the bar's own step) */
    kids_in_step(t);
    if (kl.st == KL_COUNT && song.playing && (kl.bar + 1u) % bars)
        kl.st = KL_WAIT;                               /* (its top is not the next bar now) */
    motion_unguard(f);
}

static void kids_loop_close(void)
{
    klu.open = 0;
    ui.force = 1;
}
/* what the last take did can go back (nothing else touched the track or the undo copy since) */
static int kids_back_ok(void)
{
    return undo.trk == kl.trk + 1u && undo.keep && (undo.what & UNDO_PAT) && edit_sig(&trk[kl.trk]) == undo.after;
}

/* REC: a take on the selected track */
static void kids_loop_go(void)
{
    track_t *t = TSEL;
    uint32_t i, f;
    if (chain_busy()) {
        ui_message("PRESS PLAY TO STOP");
        return;
    }
    if (kv.want != kv.cur) {                           /* a jump waits for its bar: first that, then the loop there */
        kv.rec = 1;
        return;
    }
    klu.vlen = kv.len[song.sel];
    klu.vout = kv.out;
    if (mom.n)
        mom_restore();                                 /* (LFO held: its knobs go back first) */
    step_undo_take(t, 0);                              /* one undo for all of it: the length too */
    if (kids_loop_empty(song.sel)) {                   /* an empty track: whole bars, the length last picked */
        uint32_t b = drum_track(t) ? 1u : klu.bars ? klu.bars : 2u;
        f = motion_guard();
        for (i = 0; i < (kv_own(song.sel) ? KV_HALF : NSTEP); i++)
            step_clear(&t->step[i]);
        t->p[P_SDIV] = 2;
        motion_unguard(f);
        kids_len_set(t, kids_len_ok(song.sel, b) ? b : 2u);
    }
    kids_part_set(song.sel, 1);                        /* (a QUIET track is heard again, a stopped one plays) */
    kl.click = 1;                                      /* the tick helps when no drums play along */
    for (i = 0; i < NTRK; i++)
        if (&trk[i] != t && drum_track(&trk[i]) && kids_part_on(i) && !kids_loop_empty(i))
            kl.click = 0;
    f = motion_guard();
    kl.trk = song.sel;
    kl.left = 0;
    step_record_mask = 0;
    t->rh_n = t->rskip_n = 0;
    if (song.playing || song.g[G_CLOCK]) {             /* (another machine's clock: from its first bar) */
        song.rec = 0;
        kl.st = KL_WAIT;
        if (!song.playing)
            transport_req = 1;
    } else {
        song.rec = KL_BIT;
        kl.st = KL_COUNT;
        transport_req = 4;
    }
    motion_unguard(f);
    klu.open = 1;
    klu.shown = kl.st;
    klu.fresh = 0;
    klu.t0 = fm1_ms | 1u;
    ui.entry_open = 0;
    ui.msg_t = 0;
    ui.force = 1;
}
/* track i's loop goes, with its automation; the other part's (kids_verse.c) stays */
static void kids_loop_wipe(uint32_t i)
{
    track_t *t = &trk[i];
    if (kv_own(i)) {
        uint32_t j, f = motion_guard();
        motion_restore(t);
        kv_motion(i, KV_SWAP);
        kv_motion(i, KV_DROP);
        kv_motion(i, KV_SWAP);
        for (j = 0; j < KV_HALF; j++)
            step_clear(&t->step[j]);
        motion_unguard(f);
    } else
        track_defaults_steps(t);
}
/* REC held on: the track's old loop goes, the count goes on (stopping, or OCT- after the take, brings it back) */
static void kids_loop_fresh(void)
{
    if (kids_loop_empty(kl.trk))
        return;
    kids_loop_wipe(kl.trk);
    klu.fresh = 1;
    ui_message("NEW LOOP");
}
static void kids_take_back(void)
{
    undo_swap();
    kv.len[kl.trk] = klu.vlen;
    kv.out = klu.vout;
    kids_in_step(&trk[kl.trk]);
    ui.msg2[0] = 0;
}
/* counting or waiting: no take after all */
static void kids_loop_cancel(void)
{
    uint32_t f = motion_guard();
    if (cin_left)
        transport_req = 2;                             /* (from stop: the count-in stops too) */
    song.rec = 0;
    kl.st = KL_OFF;
    motion_unguard(f);
    motion_undo_done(&trk[kl.trk]);
    kids_take_back();                                  /* the length and a wiped loop as they were */
    ui.msg_t = 0;
    kids_loop_close();
}
/* recording: done now. 1: there is a take */
static int kids_loop_finish(void)
{
    uint32_t f = motion_guard();
    if (kl.st == KL_REC) {
        song.rec = 0;
        kl.st = kl.heard ? KL_DONE : KL_OFF;
    }
    motion_unguard(f);
    motion_undo_done(&trk[kl.trk]);
    klu.shown = kl.st;
    ui.force = 1;
    if (kl.st == KL_DONE)
        return 1;
    kids_take_back();                                  /* nothing played: as it was */
    ui.msg_t = 0;
    kids_loop_close();
    return 0;
}

/* each pass, before Felucca's own buttons (ui_input.c). pressed: the buttons gone down. 1: taken, nothing else reads
 * them */
static int kids_loop_input(uint32_t pressed, uint32_t now)
{
#define KP(b) ((pressed >> panel.btn[b]) & 1u)
#define KD(b) ((fm1_in.buttons >> panel.btn[b]) & 1u)
    uint32_t st, k, late = 0;
    int32_t s;
    if (!kids_ui)
        return 0;
    if (!klu.open) {
        int late_rec = kv.rec && kv.want == kv.cur;    /* (REC while a jump waited) */
        if (late_rec)
            kv.rec = 0;
        if ((!KP(B_REC) && !late_rec) || ui.menu || ui.confirm || ui.uboot || name_on() || ui.layer || ui.ly || ui.ml.on || KD(B_SEQ))
            return 0;
        kids_loop_go();
        if (!klu.open) {
            ui.rec_t0 = now | 3u;                      /* (its let go is no tap) */
            return 0;
        }
        pressed &= ~(1u << panel.btn[B_REC]);
    }
    if (ui.menu || ui.confirm || name_on()) {          /* (the editor opened something) */
        kids_loop_finish();
        kids_loop_close();
        return 0;
    }
    st = kl.st;
    if (st != klu.shown) {                             /* the sequencer moved it on */
        klu.shown = (uint8_t)st;
        ui.force = 1;
        if (st == KL_DONE)
            motion_undo_done(&trk[kl.trk]);
        else if (st == KL_OFF) {                       /* stopped with nothing recorded */
            motion_undo_done(&trk[kl.trk]);
            kids_take_back();
            ui.msg_t = 0;
            kids_loop_close();
        }
    }
    if (klu.t0) {
        if (!KD(B_REC))
            klu.t0 = 0;
        else if ((int32_t)(fm1_ms - klu.t0) > (int32_t)KLU_HOLD) {
            klu.t0 = 0;
            if (st == KL_WAIT || st == KL_COUNT)
                kids_loop_fresh();
        }
    }
    s = panel_enc(EN_K1);
    if (s && klu.open && st != KL_REC) {               /* KNOB 1: how long */
        track_t *t = &trk[kl.trk];
        uint32_t b = kids_bars(t), n = s > 0 ? (b >= 2u ? 4u : 2u) : (b >= 4u ? 2u : 1u);
        int back = st == KL_DONE && kids_back_ok();
        if (!kids_len_ok(kl.trk, n)) {
            ui_message("2 BARS IS MOST HERE");         /* (the other part has another loop) */
            n = 2;
        } else if (kv.on && n == 4u && b != 4u)
            ui_message("LONG PLAYS IN BOTH");
        if (n * 16u != (uint32_t)t->p[P_SLEN] && t->p[P_SDIV] == 2)
            kids_len_set(t, n);
        if (!drum_track(t))
            klu.bars = (uint8_t)n;
        if (back)
            motion_undo_done(t);
    }
    if (st == KL_DONE) {                               /* SELECT, ALGORITHM: on to another track */
        s = panel_enc(EN_SELECT) + panel_enc(EN_ALGO);
        if (s && klu.open) {
            kids_loop_close();
            go_home();
            kids_track_turn(s);
        }
    }
    for (k = 0; k < NE; k++)
        (void)panel_enc(k);                            /* (the rest do nothing here) */
    if (KP(B_PLAY) && klu.open)
        transport_req = song.playing || seq_counting() ? 2u : 1u;
    else if (KP(B_HOME) && klu.open) {
        if (st == KL_WAIT || st == KL_COUNT)
            kids_loop_cancel();
        else if (st == KL_REC)
            (void)kids_loop_finish();
        kids_loop_close();
        go_home();
    } else if (KP(B_REC) && klu.open) {
        if (st == KL_WAIT || st == KL_COUNT)
            kids_loop_cancel();
        else if (st == KL_REC)
            (void)kids_loop_finish();
        else
            kids_loop_go();
    } else if (st == KL_DONE && klu.open) {
        if (KP(B_OCTDN)) {
            if (kids_back_ok()) {
                kids_take_back();
                ui_message("TOOK IT BACK");
            } else
                ui_message("TOO LATE TO TAKE BACK");
            kids_loop_close();
        } else if (KP(B_OCTUP)) {
            ui_message("LOOP KEPT");
            str_cpy(ui.msg2, "[GLO] STOP AND START", sizeof ui.msg2);   /* (kids_set.c, STOP AND GO) */
            kids_loop_close();
        } else if (pressed) {                          /* any other button: kept, and it does what it always does */
            kids_loop_close();
            late = 1;
        }
    } else if (klu.open && (KP(B_OCTDN) || KP(B_OCTUP))) {   /* counting, recording: the octave, as anywhere */
        if (KD(B_OCTDN) && KD(B_OCTUP))
            song.octave = 0;
        else
            song.octave = clamp(song.octave + (KP(B_OCTUP) ? 1 : -1), -3, 3);
    }
    if (late)
        return 0;
    return kids_taken(now);                            /* (the keys are notes, no layer's and no grid's) */
#undef KP
#undef KD
}
