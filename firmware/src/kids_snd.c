/* SPDX-License-Identifier: GPL-3.0-only
 * Canoe: MY SOUNDS, the sample player. Included by kids.c; kids_draw.c draws it. Felucca has all of what plays here: the
 * three user slots a computer sends sounds to (web/EDITOR_PROTOCOL.md; the storage is Felucca's, unchanged), the SLICE
 * engine that cuts one in pieces and SAMPLE that plays it whole. This is one screen over them:
 *   EDIT       on the band screen: MY SOUNDS, the sound on the track the keys play (the drums on them: the TUNE). It
 *              opens by itself when a computer has sent a new sound
 *   KNOB 1     which sound: 1, 2, 3, or BEAT, the drum loop that is always there (SELECT and PRESETS too)
 *   KNOB 2     cut it: WHOLE (the keys play it high and low), 4, 8 or 16 pieces, HITS (a piece per loud start);
 *              MINE when a grown-up has set pieces by hand (Felucca's SLICES page)
 *   KNOB 3     a key: TAP (the piece plays to its end), HOLD (while held), AGAIN (round and round while held)
 *   KNOB 4     FLIP: the pieces play backwards
 *   the keys   the white ones play piece 1, 2, 3 .. from the left (eng_slice.c slc_white), the black ones 17 and up
 *   OCT+ keeps it    OCT- the old sound back    REC a loop with it    HOME leaves (looked only: the old sound back)
 *   EDIT       again: Felucca's EDIT pages, for grown-ups */
#define KS_BEAT 3u                                     /* after sounds 1..3 (SMP_USER_SLOTS) */
#define KS_SLICE 13u                                   /* engines.c ENGINES[] (append-only) */
enum { KSC_WHOLE, KSC_4, KSC_8, KSC_16, KSC_HITS, KSC_MINE };
static struct {
    uint8_t open;
    uint8_t set;                                       /* the choices below hold something */
    uint8_t pick, cut, how, back;                      /* the four knobs */
    uint8_t trk, sel0;                                 /* the track it is on, the one that was on the keys */
    uint8_t put;                                       /* the track's old sound is in the undo copy */
    uint8_t used;                                      /* a knob or a key: leaving keeps the sound */
    uint8_t mute;                                      /* the track was QUIET */
    uint8_t come;                                      /* a sound came: its slot + 1 */
} ks __attribute__((section(".pool")));

static int kids_over_on(void);                         /* kids_over.c */
static int kids_snd_on(void) { return ks.open != 0u; }
static const slc_src_t *kids_snd_src(void) { return slc_get(ks.pick == KS_BEAT ? 0u : ks.pick + 1u); }
/* SLICE's DIV for the cut (WHOLE: none) */
static uint32_t kids_snd_div(void)
{
    static const uint8_t DIV[6] = {0, 0, 1, 2, SLC_DIV_AUTO, SLC_DIV_MAN};
    return DIV[ks.cut % 6u];
}
static uint32_t kids_snd_pieces(void)                  /* 0 no sound there, 1 WHOLE */
{
    const slc_src_t *s = kids_snd_src();
    return !s ? 0u : ks.cut == KSC_WHOLE ? 1u : slc_count(s, kids_snd_div());
}
static uint32_t kids_snd_glow(void)                    /* the keys that do something, bit k = key k */
{
    uint32_t n = kids_snd_pieces(), k, m = 0;
    if (n && ks.cut == KSC_WHOLE)
        return (1u << 27) - 1u;
    for (k = 0; k < 27u; k++)
        m |= (uint32_t)(SLC_KEY[k] < n) << k;
    return m;
}
static uint32_t kids_snd_lit(void)                     /* the pieces that sound, bit j = piece j */
{
    const track_t *t = &trk[ks.trk];
    uint32_t i, m = 0;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active)
            m |= ks.cut == KSC_WHOLE || t->engine != KS_SLICE ? 1u : 1u << (((uint32_t)t->v[i].s[4] >> 8) & 31u);
    return m;
}

/* the old sound back on the track; 0: something else changed it since */
static int kids_snd_back(void)
{
    track_t *t = &trk[ks.trk];
    int ok = ks.put && undo.keep && undo.trk == ks.trk + 1u && (undo.what & UNDO_SOUND) && track_sig(t) == undo.after;
    ks.put = 0;
    if (!ok)
        return 0;
    undo_swap();
    t->p[P_MUTE] = ks.mute;
    ui.msg_t = 0;
    ui.msg2[0] = 0;
    return 1;
}
/* the track plays what the knobs say (an empty place: its old sound) */
static void kids_snd_put(void)
{
    track_t *t = &trk[ks.trk];
    uint32_t e;
    ks.set = 1;
    if (ks.pick == KS_BEAT && ks.cut == KSC_WHOLE)     /* (BEAT is SLICE's own material: SAMPLE has it not) */
        ks.cut = KSC_4;
    if (ks.cut == KSC_MINE && (ks.pick == KS_BEAT || !kids_snd_src() || !slc_man_of(kids_snd_src())))
        ks.cut = KSC_HITS;
    if (!kids_snd_src()) {
        (void)kids_snd_back();
        return;
    }
    if (!ks.put) {
        undo.keep = 0;                                 /* (the copy: the sound as it is now) */
        ks.mute = (uint8_t)t->p[P_MUTE];
    }
    e = ks.cut == KSC_WHOLE ? ENGI_SAMPLE : KS_SLICE;
    load_begin(t, UNDO_SOUND);
    if (t->eng_req != e)
        set_engine_of(t, e);
    fm1_irq_off();
    if (e == KS_SLICE) {
        t->p[P_E0] = (int16_t)(ks.pick == KS_BEAT ? 0u : ks.pick + 1u);
        t->p[P_E0 + 1u] = (int16_t)kids_snd_div();
        t->p[P_E0 + 2u] = 0;                           /* (START: the first white key is piece 1) */
        t->p[P_E0 + 4u] = (int16_t)ks.how;
        t->p[P_E0 + 5u] = (int16_t)ks.back;
    } else
        t->p[P_E0] = (int16_t)(SMP_NSETS + ks.pick);
    t->p[P_MUTE] = 0;                                  /* (a QUIET track is heard again, as with REC) */
    fm1_irq_on();
    load_end(t);
    ks.put = 1;
    sync_reload = 1;
}

/* the knobs as the track's sound has them; 0: it plays none of the sounds here */
static int kids_snd_read(const track_t *t)
{
    uint32_t src;
    if (t->eng_req == KS_SLICE && (src = slc_src_of(t->p)) != SLC_SRC_PIANO) {
        static const uint8_t CUT[6] = {KSC_4, KSC_8, KSC_16, KSC_16, KSC_HITS, KSC_MINE};
        ks.pick = (uint8_t)(src ? src - 1u : KS_BEAT);
        ks.cut = CUT[clamp(t->p[P_E0 + 1u], 0, 5)];
        ks.how = (uint8_t)clamp(t->p[P_E0 + 4u], 0, 2);
        ks.back = t->p[P_E0 + 5u] != 0;
    } else if (t->eng_req == ENGI_SAMPLE && t->p[P_E0] >= (int32_t)SMP_NSETS && t->p[P_E0] < (int32_t)SMP_NALL) {
        ks.pick = (uint8_t)(t->p[P_E0] - (int32_t)SMP_NSETS);
        ks.cut = KSC_WHOLE;
    } else
        return 0;
    ks.set = 1;
    return kids_snd_src() != 0;
}
/* the name of the sound track t plays, when it is one of these: SOUND 1 .. 3, BEAT; 0 another */
static const char *kids_snd_name(const track_t *t)
{
    static const char *const W[4] = {"SOUND 1", "SOUND 2", "SOUND 3", "BEAT"};
    uint32_t src;
    if (t->eng_req == KS_SLICE && (src = slc_src_of(t->p)) != SLC_SRC_PIANO)
        return W[src ? src - 1u : KS_BEAT];
    if (t->eng_req == ENGI_SAMPLE && t->p[P_E0] >= (int32_t)SMP_NSETS && t->p[P_E0] < (int32_t)SMP_NALL)
        return W[(uint32_t)t->p[P_E0] - SMP_NSETS];
    return 0;
}

static void kids_snd_open(uint32_t come)               /* come: the slot + 1 a sound came to, 0 EDIT */
{
    uint32_t t = song.sel, i;
    int is;
    if (drum_track(&trk[t]))                           /* the drums keep their kit */
        for (t = 2, i = 0; i < NTRK && drum_track(&trk[t]); i++)
            t = i;
    if (drum_track(&trk[t])) {
        ui_message("ONLY DRUMS HERE");
        return;
    }
    ks.sel0 = (uint8_t)song.sel;
    ks.trk = (uint8_t)t;
    ks.put = ks.used = 0;
    if (!ks.set)
        ks.cut = KSC_8;
    is = kids_snd_read(&trk[t]);
    if (come)
        ks.pick = (uint8_t)(come - 1u);
    else if (!is && (!ks.set || !kids_snd_src()))      /* the first there is */
        for (ks.pick = 0; ks.pick < KS_BEAT && !kids_snd_src(); ks.pick++)
            ;
    go_home();
    track_select(t);
    ks.open = 1;
    if (come || !is)
        kids_snd_put();
    ui.msg_t = 0;
    ui.msg2[0] = 0;
    ui.force = 1;
}
static void kids_snd_close(int keep)                   /* looked only: the track as it was */
{
    ks.open = 0;
    if (!keep && !ks.used && kids_snd_back())
        track_select(ks.sel0);
    ui.force = 1;
}
/* EDIT let go (ui_input.c page_tap). 1: done here */
static int kids_snd_tap(void)
{
    if (!kids_band())
        return 0;
    kids_snd_open(0);
    return 1;
}
static void kids_snd_come(uint32_t k) { ks.come = (uint8_t)(k + 1u); }   /* eng_sample.c smp_come: a computer sent one */

/* each pass, before the loop screen's buttons and Felucca's (ui_input.c). 1: taken, nothing else reads them */
static int kids_snd_input(uint32_t pressed, uint32_t notes, uint32_t now)
{
#define KP(b) ((pressed >> panel.btn[b]) & 1u)
    int32_t k1, k2, k3, k4, hi;
    int busy = ui.menu || ui.confirm || ui.uboot || name_on();
    if (!kids_ui)
        return 0;
    if (ks.come && !busy && !klu.open && !kids_over_on() && !ui.layer && !ui.ly && !ui.ml.on) {
        uint32_t come = ks.come;
        ks.come = 0;
        if (ks.open) {
            ks.pick = (uint8_t)(come - 1u);
            kids_snd_put();
            ui.force = 1;
        } else
            kids_snd_open(come);
        if (ks.open)
            ui_message("NEW SOUND");
    }
    if (!ks.open)
        return 0;
    if (busy || song.sel != ks.trk || !ui.home) {      /* (the editor opened something, or went elsewhere) */
        kids_snd_close(1);
        return 0;
    }
    k1 = panel_enc(EN_K1) + panel_enc(EN_SELECT) + panel_enc(EN_PRESET);
    k2 = panel_enc(EN_K2);
    k3 = panel_enc(EN_K3);
    k4 = panel_enc(EN_K4);
    enc_drop();
    if (ks.cut == KSC_WHOLE)                           /* (they are for pieces) */
        k3 = k4 = 0;
    if (!kids_snd_src())
        k2 = k3 = k4 = 0;
    if (k1 || k2 || k3 || k4) {
        ks.pick = (uint8_t)clamp((int32_t)ks.pick + k1, 0, (int32_t)KS_BEAT);
        hi = ks.pick != KS_BEAT && kids_snd_src() && slc_man_of(kids_snd_src()) ? KSC_MINE : KSC_HITS;
        ks.cut = (uint8_t)clamp((int32_t)ks.cut + k2, ks.pick == KS_BEAT ? KSC_4 : KSC_WHOLE, hi);
        ks.how = (uint8_t)clamp((int32_t)ks.how + k3, 0, 2);
        ks.back = (uint8_t)clamp((int32_t)ks.back + k4, 0, 1);
        ks.used = 1;
        kids_snd_put();
    }
    if (notes && kids_snd_src())
        ks.used = 1;
    if (KP(B_PLAY))
        transport_req = song.playing || seq_counting() ? 2u : 1u;
    else if (KP(B_OCTUP)) {
        int put = ks.put;
        kids_snd_close(1);
        if (put)
            ui_message("SOUND KEPT");
    } else if (KP(B_OCTDN)) {
        int put = ks.put, ok = kids_snd_back();
        kids_snd_close(1);
        if (ok)
            track_select(ks.sel0);
        if (put)
            ui_message(ok ? "OLD SOUND IS BACK" : "TOO LATE TO GO BACK");
    } else if (KP(B_HOME))
        kids_snd_close(0);
    else if (KP(B_EDIT)) {
        kids_snd_close(0);
        open_family(FAM_EDIT);
    } else if (pressed) {                              /* any other button does what it always does; REC: a loop with it */
        kids_snd_close(KP(B_REC) != 0u);
        return 0;
    }
    return kids_taken(now);
#undef KP
}
